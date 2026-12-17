// Host tests for MiscFree5 (MatchModelStringUint16,
// IsGameResuming, GetPedAttractorManager,
// ResetDebugPedAICounters, GetSavedGameDateAndTime,
// CheckForTargetToPutHandsUp). No device. Stubs for symbols
// already reversed elsewhere are weak (attribute in front)
// so the real definitions win when linked together; the
// CTask base bodies are defined weak like the other task
// tests so FakeTask's vtable is compiler-emitted. No
// libc/libm/std::/global new/delete/vtable/typeinfo stubs,
// and no assertion on any vptr value. CPed/CPlayerPed are
// raw storage (never constructed); fields are poked at
// their canonical offsets. Reversed != verified.
#undef NDEBUG
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include "../source/game/Core/MiscFree5.h"
#include "../source/game/Events/EventGroup.h"
#include "../source/game/Events/EventGroupEvent.h"
#include "../source/game/Events/EventGunAimedAt.h"
#include "../source/game/Task/Task.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

namespace {

template <typename T>
void Put(void* p, std::ptrdiff_t offset, T value) {
    std::memcpy(static_cast<char*>(p) + offset, &value, sizeof(T));
}
template <typename T>
T Get(const void* p, std::ptrdiff_t offset) {
    T value;
    std::memcpy(&value, static_cast<const char*>(p) + offset,
                sizeof(T));
    return value;
}

struct State {
    std::string order;
    int32 fireType = 1;
    int weaponInfoCalls = 0;
    int32 weaponInfoType = -1;
    int32 weaponInfoSkill = -1;
    bool seeing = true;
    const void* seeingIntel = nullptr;
    const void* seeingPos = nullptr;
    float seen[3] = {0, 0, 0};
    int32 mutateWeaponTo = -1; // applied by seeing stub
    int sayCalls = 0;
    const void* sayThis = nullptr;
    uint16 sayId = 0;
    uint32 sayA = 0;
    float sayVol = 0;
    int sayBytes = -1;
    void* group = nullptr;
    bool sameGroup = false;
    const void* sameA = nullptr;
    const void* sameB = nullptr;
    std::size_t eventNewSize = 0;
    void* eventNewPtr = nullptr;
    int gunCtorCalls = 0;
    void* gunCtorThis = nullptr;
    void* gunAggressor = nullptr;
    int gunDtorCalls = 0;
    void* gunDtorThis = nullptr;
    int groupEventCtorCalls = 0;
    void* groupEventThis = nullptr;
    void* groupEventPed = nullptr;
    void* groupEventBase = nullptr;
    int groupEventDtorCalls = 0;
    void* groupEventDtorThis = nullptr;
    void* groupAddThis = nullptr;
    void* groupAddEvent = nullptr;
    void* eventGroupAddThis = nullptr;
    void* eventGroupAddEvent = nullptr;
    bool eventGroupAddPersistent = true;
};
State S;

// Raw ped storage with one weapon slot of leading padding
// so the unchecked negative-slot read stays in bounds.
alignas(16) char g_playerRaw[sizeof(CPlayerPed) + 0x20];
char* const g_player = g_playerRaw + 0x20;
alignas(16) char g_targetRaw[sizeof(CPed)];
char* const g_target = g_targetRaw;
alignas(16) char g_intelRaw[0x440];
alignas(16) char g_matrixRaw[0x40];
alignas(16) char g_groupRaw[0x100];

void SetWeaponType(int32 type) {
    const int8 slot = Get<int8>(g_player, 0x8DC);
    Put<int32>(g_player, 0x730 + slot * 0x20, type);
}

void ResetPeds() {
    std::memset(g_playerRaw, 0, sizeof(g_playerRaw));
    std::memset(g_targetRaw, 0, sizeof(g_targetRaw));
    std::memset(g_intelRaw, 0, sizeof(g_intelRaw));
    std::memset(g_matrixRaw, 0, sizeof(g_matrixRaw));
    std::memset(g_groupRaw, 0, sizeof(g_groupRaw));
    Put<void*>(g_target, 0x538, g_intelRaw);
    Put<int8>(g_player, 0x8DC, 0);
    SetWeaponType(22); // WEAPONTYPE_PISTOL
    // m_transform.m_translate at +0x08.
    Put<float>(g_player, 0x08, 1.0f);
    Put<float>(g_player, 0x0C, 2.0f);
    Put<float>(g_player, 0x10, 3.0f);
}

void ResetState() {
    if (S.eventNewPtr)
        std::free(S.eventNewPtr);
    S = State();
    ResetPeds();
}

void SetTask(int slot, void* task) {
    Put<void*>(g_intelRaw, 0x08 + slot * 8, task);
}

class FakeTask : public CTask {
public:
    int32 type;
    mutable int typeCalls = 0;
    explicit FakeTask(int32 t) : type(t) {}
    CTask* Clone() const override { return nullptr; }
    CTask* GetSubTask() const override { return nullptr; }
    bool IsSimpleTask() const override { return false; }
    int32 GetTaskType() const override {
        ++typeCalls;
        S.order += 'T';
        return type;
    }
    bool MakeAbortable(CPed*, int32, const CEvent*) override {
        return false;
    }
};

CPlayerPed* Player() {
    return reinterpret_cast<CPlayerPed*>(g_player);
}
CPed* Target() { return reinterpret_cast<CPed*>(g_target); }

} // namespace

// --- weak stubs: already reversed elsewhere ------------------
__attribute__((weak)) uint8 DoingCheckpointLoad = 0;
__attribute__((weak)) GxtChar
    CGenericGameStorage::ms_SlotSaveDate[9][70];

__attribute__((weak)) CTask::CTask() : m_pParent(nullptr) {}
__attribute__((weak)) CTask::~CTask() {}
__attribute__((weak)) void CTask::StopTimer(const CEvent*) {}
__attribute__((weak)) void CTask::Serialize() {}
__attribute__((weak)) void CTask::operator delete(void*) {}

extern "C" __attribute__((weak)) int32* StubGetWeaponInfo(
    int32 type, int8 skill)
    asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
extern "C" __attribute__((weak)) int32* StubGetWeaponInfo(
    int32 type, int8 skill) {
    S.order += 'W';
    ++S.weaponInfoCalls;
    S.weaponInfoType = type;
    S.weaponInfoSkill = skill;
    return &S.fireType;
}

extern "C" __attribute__((weak)) bool StubIsInSeeingRange(
    const void* intel, const CVector& pos)
    asm("_ZNK16CPedIntelligence15IsInSeeingRangeERK7CVector");
extern "C" __attribute__((weak)) bool StubIsInSeeingRange(
    const void* intel, const CVector& pos) {
    S.order += 'S';
    S.seeingIntel = intel;
    S.seeingPos = &pos;
    S.seen[0] = pos.x;
    S.seen[1] = pos.y;
    S.seen[2] = pos.z;
    if (S.mutateWeaponTo >= 0)
        SetWeaponType(S.mutateWeaponTo);
    return S.seeing;
}

__attribute__((weak)) int16 CPed::Say(uint16 id, uint32 a,
                                      float vol, uint8 b,
                                      uint8 c, uint8 d) {
    S.order += 'Y';
    ++S.sayCalls;
    S.sayThis = this;
    S.sayId = id;
    S.sayA = a;
    S.sayVol = vol;
    S.sayBytes = b + c + d;
    return 0;
}

extern "C" __attribute__((weak)) void* StubGetPedsGroup(
    const void* ped) asm("_ZN10CPedGroups12GetPedsGroupEPK4CPed");
extern "C" __attribute__((weak)) void* StubGetPedsGroup(
    const void*) {
    S.order += 'G';
    return S.group;
}

extern "C" __attribute__((weak)) bool StubAreInSameGroup(
    const void* a, const void* b)
    asm("_ZN10CPedGroups14AreInSameGroupEPK4CPedS2_");
extern "C" __attribute__((weak)) bool StubAreInSameGroup(
    const void* a, const void* b) {
    S.order += 'A';
    S.sameA = a;
    S.sameB = b;
    return S.sameGroup;
}

__attribute__((weak)) void* CEvent::operator new(
    std::size_t size) noexcept {
    S.order += 'N';
    S.eventNewSize = size;
    S.eventNewPtr = std::malloc(size);
    return S.eventNewPtr;
}

extern "C" __attribute__((weak)) void StubGunCtor(void* self,
                                                  void* ped)
    asm("_ZN16CEventGunAimedAtC1EP4CPed");
extern "C" __attribute__((weak)) void StubGunCtor(void* self,
                                                  void* ped) {
    S.order += 'g';
    ++S.gunCtorCalls;
    S.gunCtorThis = self;
    S.gunAggressor = ped;
    Put<void*>(self, 0x18, ped); // m_pAggressorPed
}

extern "C" __attribute__((weak)) void StubGunDtor(void* self)
    asm("_ZN16CEventGunAimedAtD1Ev");
extern "C" __attribute__((weak)) void StubGunDtor(void* self) {
    S.order += 'x';
    ++S.gunDtorCalls;
    S.gunDtorThis = self;
}

extern "C" __attribute__((weak)) void StubGroupEventCtor(
    void* self, void* ped, void* event)
    asm("_ZN16CEventGroupEventC1EP4CPedP6CEvent");
extern "C" __attribute__((weak)) void StubGroupEventCtor(
    void* self, void* ped, void* event) {
    S.order += 'E';
    ++S.groupEventCtorCalls;
    S.groupEventThis = self;
    S.groupEventPed = ped;
    S.groupEventBase = event;
    Put<void*>(self, 0x10, ped);   // m_pDistressedPed
    Put<void*>(self, 0x18, event); // m_pEvent
}

extern "C" __attribute__((weak)) void StubGroupEventDtor(
    void* self) asm("_ZN16CEventGroupEventD1Ev");
extern "C" __attribute__((weak)) void StubGroupEventDtor(
    void* self) {
    S.order += 'd';
    ++S.groupEventDtorCalls;
    S.groupEventDtorThis = self;
}

extern "C" __attribute__((weak)) bool StubGroupAddEvent(
    void* self, void* event)
    asm("_ZN21CPedGroupIntelligence8AddEventER6CEvent");
extern "C" __attribute__((weak)) bool StubGroupAddEvent(
    void* self, void* event) {
    S.order += 'D';
    S.groupAddThis = self;
    S.groupAddEvent = event;
    return true;
}

extern "C" __attribute__((weak)) void* StubEventGroupAdd(
    void* self, void* event, bool persistent)
    asm("_ZN11CEventGroup3AddER6CEventb");
extern "C" __attribute__((weak)) void* StubEventGroupAdd(
    void* self, void* event, bool persistent) {
    S.order += 'a';
    S.eventGroupAddThis = self;
    S.eventGroupAddEvent = event;
    S.eventGroupAddPersistent = persistent;
    return nullptr;
}

int main() {
    // --- empty functions -------------------------------------
    char name[] = "pistol";
    MatchModelStringUint16(name, 22);
    MatchModelStringUint16(nullptr, 0);
    CHECK(std::strcmp(name, "pistol") == 0);
    ResetDebugPedAICounters();
    ResetDebugPedAICounters();

    // --- IsGameResuming truth table --------------------------
    for (int old : {0, 1, 2, 255}) {
        DoingCheckpointLoad = static_cast<uint8>(old);
        CHECK(IsGameResuming(false) == (old != 0));
        CHECK(DoingCheckpointLoad == old); // untouched
        CHECK(IsGameResuming(true) == (old != 0));
        CHECK(DoingCheckpointLoad == 0); // cleared after read
    }

    // --- GetSavedGameDateAndTime -----------------------------
    GxtChar* base = &CGenericGameStorage::ms_SlotSaveDate[0][0];
    CHECK(GetSavedGameDateAndTime(0) == base);
    CHECK(GetSavedGameDateAndTime(1) == base + 70);
    CHECK(GetSavedGameDateAndTime(8) == base + 8 * 70);
    // No bounds check (pointer only, never dereferenced).
    CHECK(GetSavedGameDateAndTime(9) == base + 9 * 70);
    CHECK(GetSavedGameDateAndTime(-1) == base - 70);

    // --- GetPedAttractorManager singleton --------------------
    CPedAttractorManager* mgr = GetPedAttractorManager();
    CHECK(mgr != nullptr);
    const unsigned char* bytes =
        reinterpret_cast<const unsigned char*>(mgr);
    bool allZero = true;
    for (std::size_t i = 0; i < sizeof(CPedAttractorManager); ++i)
        allZero = allZero && bytes[i] == 0;
    CHECK(allZero); // memset only, no ctor ran
    CHECK(GetPedAttractorManager() == mgr);
    Put<uint8>(mgr, 0x10, 0xAB);
    CHECK(GetPedAttractorManager() == mgr);
    CHECK(Get<uint8>(mgr, 0x10) == 0xAB); // not re-zeroed

    // --- CheckForTarget: null target, weapon info first ------
    ResetState();
    S.fireType = 0; // null check precedes fire-type check
    CheckForTargetToPutHandsUp(Player(), nullptr);
    CHECK(S.order == "W");
    CHECK(S.weaponInfoType == 22);
    CHECK(S.weaponInfoSkill == 1);

    // Unchecked int8 slot: -1 and 13 read neighbouring slots.
    ResetState();
    Put<int8>(g_player, 0x8DC, -1);
    Put<int32>(g_player, 0x730 - 0x20, 30); // AK47 at slot -1
    CheckForTargetToPutHandsUp(Player(), nullptr);
    CHECK(S.weaponInfoType == 30);
    ResetState();
    Put<int8>(g_player, 0x8DC, 13);
    Put<int32>(g_player, 0x730 + 13 * 0x20, 31); // M4 past end
    CheckForTargetToPutHandsUp(Player(), nullptr);
    CHECK(S.weaponInfoType == 31);

    // --- fire type gate --------------------------------------
    for (int32 fire : {0, 2, 3, 4, 5}) {
        ResetState();
        S.fireType = fire;
        CheckForTargetToPutHandsUp(Player(), Target());
        CHECK(S.order == "W");
    }

    // --- seeing range gate + position source -----------------
    ResetState();
    S.seeing = false;
    CheckForTargetToPutHandsUp(Player(), Target());
    CHECK(S.order == "WS");
    CHECK(S.seeingIntel == g_intelRaw);
    CHECK(S.seeingPos == g_player + 0x08); // m_translate
    CHECK(S.seen[0] == 1.0f && S.seen[1] == 2.0f &&
          S.seen[2] == 3.0f);

    ResetState();
    S.seeing = false;
    Put<void*>(g_player, 0x18, g_matrixRaw); // m_pMat
    Put<float>(g_matrixRaw, 0x30, 7.0f);
    Put<float>(g_matrixRaw, 0x34, 8.0f);
    Put<float>(g_matrixRaw, 0x38, 9.0f);
    CheckForTargetToPutHandsUp(Player(), Target());
    CHECK(S.order == "WS");
    CHECK(S.seeingPos == g_matrixRaw + 0x30); // matrix t
    CHECK(S.seen[0] == 7.0f && S.seen[1] == 8.0f &&
          S.seen[2] == 9.0f);

    // --- task type 601 gate: first non-null of slots 0..2 ----
    {
        ResetState();
        FakeTask t(601);
        SetTask(0, &t);
        CheckForTargetToPutHandsUp(Player(), Target());
        CHECK(S.order == "WST");
        CHECK(t.typeCalls == 1);
    }
    {
        ResetState();
        FakeTask t(601);
        SetTask(2, &t); // slots 0,1 null
        CheckForTargetToPutHandsUp(Player(), Target());
        CHECK(S.order == "WST");
    }
    {
        // Slot 0 non-601 wins; slot 1's 601 never asked.
        ResetState();
        FakeTask t0(600), t1(601);
        SetTask(0, &t0);
        SetTask(1, &t1);
        CheckForTargetToPutHandsUp(Player(), Target());
        CHECK(t0.typeCalls == 1);
        CHECK(t1.typeCalls == 0);
        CHECK(S.order == "WSTYGgax");
    }

    // --- no group: stack event into target's event group -----
    ResetState();
    CheckForTargetToPutHandsUp(Player(), Target());
    CHECK(S.order == "WSYGgax");
    CHECK(S.sayCalls == 1);
    CHECK(S.sayThis == g_player);
    CHECK(S.sayId == 176);
    CHECK(S.sayA == 0);
    CHECK(S.sayVol == 1.0f);
    CHECK(S.sayBytes == 0);
    CHECK(S.gunCtorCalls == 1);
    CHECK(S.gunAggressor == g_player);
    CHECK(S.eventGroupAddThis == g_intelRaw + 0xC8);
    CHECK(S.eventGroupAddEvent == S.gunCtorThis);
    CHECK(S.eventGroupAddPersistent == false);
    CHECK(S.gunDtorCalls == 1);
    CHECK(S.gunDtorThis == S.gunCtorThis);
    CHECK(S.eventNewSize == 0); // stack, no heap event

    // --- silenced pistol: no Say -----------------------------
    ResetState();
    SetWeaponType(23);
    CheckForTargetToPutHandsUp(Player(), Target());
    CHECK(S.order == "WSGgax");
    CHECK(S.sayCalls == 0);

    // Weapon type is re-read after IsInSeeingRange.
    ResetState();
    S.mutateWeaponTo = 23; // pistol -> silenced during seeing
    CheckForTargetToPutHandsUp(Player(), Target());
    CHECK(S.sayCalls == 0);
    ResetState();
    SetWeaponType(23);
    S.mutateWeaponTo = 22; // silenced -> pistol during seeing
    CheckForTargetToPutHandsUp(Player(), Target());
    CHECK(S.sayCalls == 1);
    CHECK(S.weaponInfoType == 23); // first read was silenced

    // --- group path ------------------------------------------
    ResetState();
    S.group = g_groupRaw;
    CheckForTargetToPutHandsUp(Player(), Target());
    CHECK(S.order == "WSYGANgEDd");
    CHECK(S.sameA == g_target);
    CHECK(S.sameB == g_player);
    CHECK(S.eventNewSize == sizeof(CEventGunAimedAt));
    CHECK(S.gunCtorThis == S.eventNewPtr);
    CHECK(S.gunAggressor == g_player);
    CHECK(S.groupEventPed == g_target);
    CHECK(S.groupEventBase == S.eventNewPtr);
    CHECK(S.groupAddThis == g_groupRaw + 0x60);
    CHECK(S.groupAddEvent == S.groupEventThis);
    CHECK(S.groupEventDtorCalls == 1);
    CHECK(S.groupEventDtorThis == S.groupEventThis);
    CHECK(S.gunDtorCalls == 0); // owned by the group event
    CHECK(S.eventGroupAddThis == nullptr);

    // Same group: abort, but Say already happened.
    ResetState();
    S.group = g_groupRaw;
    S.sameGroup = true;
    CheckForTargetToPutHandsUp(Player(), Target());
    CHECK(S.order == "WSYGA");
    CHECK(S.sayCalls == 1);
    CHECK(S.eventNewSize == 0);

    ResetState(); // frees the heap event buffer
    if (failures == 0)
        std::printf("test_misc_free5: OK\n");
    return failures ? 1 : 0;
}
