// Host tests for CCurrentVehicle. No device. The
// already-reversed dependencies (CWorld::Players /
// PlayerInFocus in World.cpp, CModelInfo::ms_modelInfoPtrs
// in ModelInfo.cpp, TheText / CText::Get in Text.cpp,
// CHud::SetVehicleName in Hud.cpp, CPlayerInfo/CText ctors)
// are stubbed weak below, first and out-of-line, so the
// strong real definitions win if they are ever linked in.
// The stubs only record calls; fake ped/vehicle/model-info
// objects are raw zeroed storage with fields poked at the
// canonical offsets (CPed m_nPedFlags byte +0x585 bit 0 =
// bInVehicle, m_pMyVehicle +0x708; CEntity m_nModelIndex
// +0x32; CVehicleModelInfo m_gameName +0x62), so no
// CPed/CVehicle/CVehicleModelInfo ctor or vtable is needed.
#undef NDEBUG
#include <cstdio>
#include <cstring>

#include "../source/game/Core/CurrentVehicle.h"
#include "../source/game/Core/PlayerInfo.h"
#include "../source/game/Core/Text.h"
#include "../source/game/ModelInfo/ModelInfo.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

#define WEAK __attribute__((weak))

static int g_getCalls = 0;
static char g_lastKey[32] = {};
static uint16 g_textResult[4] = {1, 2, 3, 0};
static int g_setCalls = 0;
static uint16* g_lastSetName = nullptr;

// --- weak stubs: already-reversed dependencies ----------------
WEAK CPlayerInfo::CPlayerInfo() {}
WEAK CPlayerInfo g_players[2] asm("_ZN6CWorld7PlayersE");
WEAK uint8 g_playerInFocus asm("_ZN6CWorld13PlayerInFocusE") = 0;

WEAK CBaseModelInfo* CModelInfo::ms_modelInfoPtrs[20000];

WEAK CText::CText() {}
WEAK CText::~CText() {}
WEAK CText TheText;
WEAK uint16* CText::Get(const char* key) {
    ++g_getCalls;
    std::strncpy(g_lastKey, key, sizeof(g_lastKey) - 1);
    g_lastKey[sizeof(g_lastKey) - 1] = '\0';
    return g_textResult;
}

WEAK void stub_SetVehicleName(uint16* name)
    asm("_ZN4CHud14SetVehicleNameEPt");
WEAK void stub_SetVehicleName(uint16* name) {
    ++g_setCalls;
    g_lastSetName = name;
}

namespace {

// Raw fake objects (see header comment for the offsets).
alignas(8) char g_ped[0x710];
alignas(8) char g_ped2[0x710];
alignas(8) char g_vehicle[0x40];
alignas(8) char g_vehicle2[0x40];
alignas(8) char g_modelInfo[sizeof(CVehicleModelInfo)];
alignas(8) char g_modelInfo2[sizeof(CVehicleModelInfo)];

template <typename T>
void Poke(char* base, std::size_t offset, T value) {
    std::memcpy(base + offset, &value, sizeof(T));
}

void ResetCalls() {
    g_getCalls = 0;
    g_lastKey[0] = '\0';
    g_setCalls = 0;
    g_lastSetName = nullptr;
}

// Read the stored vehicle as raw storage (offset 0x00).
CVehicle* Stored(const CCurrentVehicle& cv) {
    CVehicle* ptr = nullptr;
    std::memcpy(&ptr, &cv, sizeof(ptr));
    return ptr;
}

void SetupWorld() {
    std::memset(g_ped, 0, sizeof(g_ped));
    std::memset(g_ped2, 0, sizeof(g_ped2));
    std::memset(g_vehicle, 0, sizeof(g_vehicle));
    std::memset(g_vehicle2, 0, sizeof(g_vehicle2));
    std::memset(g_modelInfo, 0, sizeof(g_modelInfo));
    std::memset(g_modelInfo2, 0, sizeof(g_modelInfo2));
    std::memset(CModelInfo::ms_modelInfoPtrs, 0,
                sizeof(CModelInfo::ms_modelInfoPtrs));

    // Vehicle 1: model 411, game name "SULTAN".
    Poke<int16>(g_vehicle, 0x32, 411);
    std::strcpy(g_modelInfo + 0x62, "SULTAN");
    CModelInfo::ms_modelInfoPtrs[411] =
        reinterpret_cast<CBaseModelInfo*>(g_modelInfo);
    // Vehicle 2: model 412, game name "BANSHEE".
    Poke<int16>(g_vehicle2, 0x32, 412);
    std::strcpy(g_modelInfo2 + 0x62, "BANSHEE");
    CModelInfo::ms_modelInfoPtrs[412] =
        reinterpret_cast<CBaseModelInfo*>(g_modelInfo2);

    Poke<CVehicle*>(g_ped, 0x708,
                    reinterpret_cast<CVehicle*>(g_vehicle));
    Poke<CVehicle*>(g_ped2, 0x708,
                    reinterpret_cast<CVehicle*>(g_vehicle2));
    g_players[0].pPed = reinterpret_cast<CPlayerPed*>(g_ped);
    g_players[1].pPed = reinterpret_cast<CPlayerPed*>(g_ped2);
    g_playerInFocus = 0;
    ResetCalls();
}

} // namespace

int main() {
    CHECK(sizeof(CCurrentVehicle) == 0x8);

    // Ctor: stored vehicle is nullptr; Display pushes nullptr
    // to the HUD without touching TheText.
    SetupWorld();
    CCurrentVehicle cv;
    CHECK(Stored(cv) == nullptr);
    cv.Display();
    CHECK(g_setCalls == 1);
    CHECK(g_lastSetName == nullptr);
    CHECK(g_getCalls == 0);

    // Process, not in vehicle (bInVehicle bit clear, other
    // flag bits set): stored vehicle resets to nullptr even
    // though m_pMyVehicle is set; nullptr name pushed.
    Poke<uint8>(g_ped, 0x585, 0xFE);
    ResetCalls();
    cv.Process();
    CHECK(Stored(cv) == nullptr);
    CHECK(g_setCalls == 1);
    CHECK(g_lastSetName == nullptr);
    CHECK(g_getCalls == 0);

    // Process, in vehicle: vehicle stored, its game name goes
    // through TheText.Get into SetVehicleName.
    Poke<uint8>(g_ped, 0x585, 0xFF); // bit 0 set, rest noise
    ResetCalls();
    cv.Process();
    CHECK(Stored(cv) ==
          reinterpret_cast<CVehicle*>(g_vehicle));
    CHECK(g_getCalls == 1);
    CHECK(std::strcmp(g_lastKey, "SULTAN") == 0);
    CHECK(g_setCalls == 1);
    CHECK(g_lastSetName == g_textResult);

    // Display re-pushes the stored vehicle without re-reading
    // the ped: flag now clear, name still pushed.
    Poke<uint8>(g_ped, 0x585, 0x00);
    ResetCalls();
    cv.Display();
    CHECK(Stored(cv) ==
          reinterpret_cast<CVehicle*>(g_vehicle));
    CHECK(g_getCalls == 1);
    CHECK(std::strcmp(g_lastKey, "SULTAN") == 0);
    CHECK(g_lastSetName == g_textResult);

    // Init clears the stored vehicle; Display then pushes
    // nullptr again.
    cv.Init();
    CHECK(Stored(cv) == nullptr);
    ResetCalls();
    cv.Display();
    CHECK(g_setCalls == 1);
    CHECK(g_lastSetName == nullptr);
    CHECK(g_getCalls == 0);

    // Quirk: bInVehicle set but m_pMyVehicle nullptr — the
    // nullptr is stored as-is and pushed, no consistency fix.
    Poke<uint8>(g_ped, 0x585, 0x01);
    Poke<CVehicle*>(g_ped, 0x708, nullptr);
    ResetCalls();
    cv.Process();
    CHECK(Stored(cv) == nullptr);
    CHECK(g_setCalls == 1);
    CHECK(g_lastSetName == nullptr);
    CHECK(g_getCalls == 0);

    // PlayerInFocus selects the Players[] slot (stride
    // 0x1D8): slot 1's ped/vehicle/model are used, not
    // slot 0's.
    SetupWorld();
    Poke<uint8>(g_ped, 0x585, 0x01);
    Poke<uint8>(g_ped2, 0x585, 0x01);
    g_playerInFocus = 1;
    ResetCalls();
    cv.Process();
    CHECK(Stored(cv) ==
          reinterpret_cast<CVehicle*>(g_vehicle2));
    CHECK(g_getCalls == 1);
    CHECK(std::strcmp(g_lastKey, "BANSHEE") == 0);
    CHECK(g_lastSetName == g_textResult);

    // Switching focus back to a ped on foot clears it again.
    Poke<uint8>(g_ped, 0x585, 0x00);
    g_playerInFocus = 0;
    ResetCalls();
    cv.Process();
    CHECK(Stored(cv) == nullptr);
    CHECK(g_lastSetName == nullptr);
    CHECK(g_getCalls == 0);

    if (failures == 0)
        std::printf("test_current_vehicle: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
