// Host tests for the SaveLoad/savegame_overlay.cpp free functions
// (SaveGameOverlay, reversed, not device-verified). Weak
// out-of-line stubs first for already-reversed symbols
// (CGenericGameStorage work buffer, CPools getters, CText::Get —
// all reversed in the ledger); no not-yet-reversed externals are
// reached, so no strong inert stubs are needed. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs: malloc, free,
// strlen, sprintf and memcpy are the real ones.

#undef NDEBUG
#include "../source/game/Core/SaveGameOverlay.h"

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

// ---- work-buffer capture / feed (weak, reversed externals) ----
static std::vector<uint8> saved;
static std::vector<uint8> loadQueue;
static std::size_t loadPos;
static std::vector<int> saveSizes;
static std::vector<bool> fenceDuringSave;
static std::vector<bool> fenceDuringLoad;

__attribute__((weak)) bool
CGenericGameStorage::_SaveDataToWorkBuffer(void* data, int32 size) {
    const uint8* bytes = static_cast<const uint8*>(data);
    saved.insert(saved.end(), bytes, bytes + size);
    saveSizes.push_back(size);
    fenceDuringSave.push_back(UseDataFence);
    return true;
}

__attribute__((weak)) bool
CGenericGameStorage::_LoadDataFromWorkBuffer(void* data, int32 size) {
    std::memcpy(data, loadQueue.data() + loadPos,
                static_cast<std::size_t>(size));
    loadPos += static_cast<std::size_t>(size);
    fenceDuringLoad.push_back(UseDataFence);
    return true;
}

// ---- CPools getters (weak, reversed) ----
static int poolCalls;
__attribute__((weak)) int32 CPools::GetVehicleRef(CVehicle*) {
    poolCalls++;
    return 0x111;
}
__attribute__((weak)) CVehicle* CPools::GetVehicle(int32 ref) {
    poolCalls++;
    return reinterpret_cast<CVehicle*>(static_cast<uintptr_t>(ref + 0x1000));
}
__attribute__((weak)) int32 CPools::GetPedRef(CPed*) {
    poolCalls++;
    return 0x222;
}
__attribute__((weak)) CPed* CPools::GetPed(int32 ref) {
    poolCalls++;
    return reinterpret_cast<CPed*>(static_cast<uintptr_t>(ref + 0x2000));
}
__attribute__((weak)) int32 CPools::GetObjectRef(CObject*) {
    poolCalls++;
    return 0x333;
}
__attribute__((weak)) CObject* CPools::GetObject(int32 ref) {
    poolCalls++;
    return reinterpret_cast<CObject*>(static_cast<uintptr_t>(ref + 0x3000));
}

// ---- CText::Get (weak, reversed) + TheText storage ----
static uint16 fakeGxt[4] = {1, 2, 3, 0};
static std::string lastTextKey;
__attribute__((weak)) uint16* CText::Get(const char* key) {
    lastTextKey = key;
    return fakeGxt;
}
alignas(CText) char theTextStorage[sizeof(CText)] asm("TheText")
    __attribute__((used));

// ---- statics owned by other (reversed) TUs ----
CPreviousMessage CMessages::PreviousBriefs[20];
float CCarCtrl::CarDensityMultiplier;
bool CCarCtrl::bAllowEmergencyServicesToBeCreated;
float CPopulation::PedDensityMultiplier;

static void ResetCapture() {
    saved.clear();
    saveSizes.clear();
    fenceDuringSave.clear();
    fenceDuringLoad.clear();
    loadQueue.clear();
    loadPos = 0;
}

template <typename T>
static T SavedAt(std::size_t offset) {
    T value;
    std::memcpy(&value, saved.data() + offset, sizeof(T));
    return value;
}

int main() {
    // Fence globals: initial DataFence, reset.
    CHECK(DataFence == 0x4000);
    currentSaveFenceCount = 7;
    currentLoadFenceCount = 9;
    ResetFenceCount();
    CHECK(currentSaveFenceCount == 0 && currentLoadFenceCount == 0);

    // AddDataFence writes even with UseDataFence off, value uses
    // the pre-increment count, fence suppressed during the write.
    ResetCapture();
    UseDataFence = false;
    AddDataFence();
    CHECK(saved.size() == 2 && SavedAt<uint16>(0) == 0x4000);
    CHECK(currentSaveFenceCount == 1);
    CHECK(UseDataFence == false);
    CHECK(fenceDuringSave.size() == 1 && fenceDuringSave[0] == false);
    UseDataFence = true;
    AddDataFence();
    CHECK(SavedAt<uint16>(2) == 0x4001);
    CHECK(currentSaveFenceCount == 2);
    CHECK(UseDataFence == true); // restored

    // ReadDataFence discards 2 bytes, load counter untouched.
    ResetCapture();
    loadQueue = {0x34, 0x12, 0x99};
    currentLoadFenceCount = 5;
    ReadDataFence();
    CHECK(loadPos == 2);
    CHECK(currentLoadFenceCount == 5);
    CHECK(UseDataFence == true);
    CHECK(fenceDuringLoad.size() == 1 && fenceDuringLoad[0] == false);

    // ClassSerializeError: dead sprintf, must not crash/print.
    ClassSerializeError(1017, 42);
    ClassSerializeError(-1, -2);

    // Pool wrappers: null/-1 short-circuit, else forward.
    poolCalls = 0;
    CHECK(GettPoolVehicleRef(nullptr) == -1);
    CHECK(GettPoolPedRef(nullptr) == -1);
    CHECK(GettPoolObjRef(nullptr) == -1);
    CHECK(GetPoolVehicle(-1) == nullptr);
    CHECK(GetPoolPed(-1) == nullptr);
    CHECK(GetPoolObj(-1) == nullptr);
    CHECK(poolCalls == 0);
    auto* vehicle = reinterpret_cast<CVehicle*>(uintptr_t(0x10));
    auto* ped = reinterpret_cast<CPed*>(uintptr_t(0x20));
    auto* object = reinterpret_cast<CObject*>(uintptr_t(0x30));
    CHECK(GettPoolVehicleRef(vehicle) == 0x111);
    CHECK(GettPoolPedRef(ped) == 0x222);
    CHECK(GettPoolObjRef(object) == 0x333);
    CHECK(GetPoolVehicle(5) ==
          reinterpret_cast<CVehicle*>(uintptr_t(0x1005)));
    CHECK(GetPoolPed(6) == reinterpret_cast<CPed*>(uintptr_t(0x2006)));
    CHECK(GetPoolObj(7) == reinterpret_cast<CObject*>(uintptr_t(0x3007)));
    CHECK(poolCalls == 6);

    // Static settings: 4+1+4 bytes, no fences even when enabled.
    ResetCapture();
    ResetFenceCount();
    UseDataFence = true;
    CCarCtrl::CarDensityMultiplier = 0.5f;
    CCarCtrl::bAllowEmergencyServicesToBeCreated = false;
    CPopulation::PedDensityMultiplier = 2.25f;
    SaveSomeStaticSettings();
    CHECK(saved.size() == 9);
    CHECK(SavedAt<float>(0) == 0.5f);
    CHECK(saved[4] == 0);
    CHECK(SavedAt<float>(5) == 2.25f);
    CHECK(currentSaveFenceCount == 0);
    loadQueue = saved;
    CCarCtrl::CarDensityMultiplier = 0.0f;
    CCarCtrl::bAllowEmergencyServicesToBeCreated = true;
    CPopulation::PedDensityMultiplier = 0.0f;
    LoadSomeStaticSettings();
    CHECK(CCarCtrl::CarDensityMultiplier == 0.5f);
    CHECK(CCarCtrl::bAllowEmergencyServicesToBeCreated == false);
    CHECK(CPopulation::PedDensityMultiplier == 2.25f);
    CHECK(loadPos == 9);

    // Copy{From,To}SerializedScript: name + 0xC8 tail only.
    {
        CRunningScript script;
        CRunningScriptSerialize serialized;
        std::memset(&script, 0xAA, sizeof(script));
        std::memset(&serialized, 0xBB, sizeof(serialized));
        std::memcpy(serialized.ScriptName, "MISSION", 8);
        serialized.StackDepth = 3;
        serialized.Locals[41] = 12345;
        serialized.ThisMustBeTheOnlyMissionRunning = 1;
        CopyFromSerializedScript(&script, serialized);
        CHECK(std::memcmp(script.ScriptName, "MISSION", 8) == 0);
        CHECK(script.StackDepth == 3);
        CHECK(script.Locals[41] == 12345);
        CHECK(script.ThisMustBeTheOnlyMissionRunning == 1);
        // Pointer fields untouched (still 0xAA pattern).
        CHECK(reinterpret_cast<uintptr_t>(script.pNext) ==
              uintptr_t(0xAAAAAAAAAAAAAAAAULL));
        CHECK(script.BaseAddressOfThisScript ==
              reinterpret_cast<uint8*>(uintptr_t(0xAAAAAAAAAAAAAAAAULL)));

        std::memset(&serialized, 0xCC, sizeof(serialized));
        CopyToSerializedScript(&script, serialized);
        CHECK(std::memcmp(serialized.ScriptName, "MISSION", 8) == 0);
        CHECK(serialized.StackDepth == 3);
        CHECK(serialized.Locals[41] == 12345);
        CHECK(serialized.pNext == 0xCCCCCCCCu); // fakePtr not copied
        CHECK(serialized.PCStack[7] == 0xCCCCCCCCu);
    }

    // Briefs round-trip with fences: entry 0 full, entry 1 null
    // pMessage, entry 2 pMessage but empty label (numbers
    // skipped), rest null.
    for (auto& brief : CMessages::PreviousBriefs) {
        std::memset(&brief, 0, sizeof(brief));
        brief.pShortMessage = fakeGxt;
    }
    auto& b0 = CMessages::PreviousBriefs[0];
    std::strcpy(b0.TextLabel, "BRIEF1");
    b0.pMessage = fakeGxt;
    b0.NumberToInsert = 10;
    b0.NumberToInsert2 = 20;
    b0.NumberToInsert3 = 30;
    b0.NumberToInsert4 = 40;
    b0.NumberToInsert5 = 50;
    b0.NumberToInsert6 = 60;
    auto& b2 = CMessages::PreviousBriefs[2];
    b2.pMessage = fakeGxt; // empty label
    b2.NumberToInsert = 777;

    ResetCapture();
    ResetFenceCount();
    UseDataFence = true;
    SaveBriefs();
    // Entry 0: 8 fences + len + text + 6 numbers.
    // Entries 1..19: fence + zero length each (entry 2 too).
    CHECK(currentSaveFenceCount == 8 + 19);
    CHECK(saved.size() == 8 * 2 + 4 + 6 + 6 * 4 + 19 * (2 + 4));
    CHECK(SavedAt<uint16>(0) == 0x4000);       // first fence
    CHECK(SavedAt<int32>(2) == 6);             // label length
    CHECK(SavedAt<uint16>(6) == 0x4001);       // fence before text
    CHECK(std::memcmp(saved.data() + 8, "BRIEF1", 6) == 0);
    CHECK(SavedAt<int32>(16) == 10);           // after fence at 14
    CHECK(SavedAt<int32>(16 + 5 * 6) == 60);   // fence+value pairs
    // Only the 2-byte fence writes suppress UseDataFence; value
    // writes run with it still set (TERAMATI).
    for (std::size_t i = 0; i < saveSizes.size(); i++)
        CHECK(fenceDuringSave[i] == (saveSizes[i] != 2));

    // Load it back into cleared entries.
    loadQueue = saved;
    for (auto& brief : CMessages::PreviousBriefs) {
        std::memset(brief.TextLabel, 'X', 8);
        brief.pMessage = nullptr;
        brief.NumberToInsert = -1;
    }
    CMessages::PreviousBriefs[0].pShortMessage = fakeGxt;
    LoadBriefs();
    CHECK(loadPos == loadQueue.size());
    CHECK(std::strcmp(b0.TextLabel, "BRIEF1") == 0);
    CHECK(b0.pMessage == fakeGxt);
    CHECK(lastTextKey == "BRIEF1");
    CHECK(b0.NumberToInsert == 10 && b0.NumberToInsert6 == 60);
    CHECK(b0.pShortMessage == fakeGxt); // untouched
    CHECK(CMessages::PreviousBriefs[1].pMessage == nullptr);
    CHECK(CMessages::PreviousBriefs[1].TextLabel[0] == '\0');
    CHECK(b2.pMessage == nullptr);      // empty label clears it
    CHECK(b2.NumberToInsert == -1);     // numbers not loaded

    // Briefs without fences: bare values only.
    ResetCapture();
    ResetFenceCount();
    UseDataFence = false;
    for (auto& brief : CMessages::PreviousBriefs)
        std::memset(&brief, 0, sizeof(brief));
    SaveBriefs();
    CHECK(saved.size() == 20 * 4);
    CHECK(currentSaveFenceCount == 0);
    loadQueue = saved;
    LoadBriefs();
    CHECK(loadPos == loadQueue.size());

    if (failures == 0)
        std::printf("test_save_game_overlay: all checks passed\n");
    return failures ? 1 : 0;
}
