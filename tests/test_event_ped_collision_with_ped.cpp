// Host test for CEventPedCollisionWithPed (reversed, not verified).
#undef NDEBUG // CHECK below must stay live under -DNDEBUG too
#include "../source/game/Events/EventPedCollisionWithPed.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>

// Every external this class calls is already reversed elsewhere,
// so all stubs are weak (attribute in front of the out-of-line
// definition) and the real definitions win when linked together.
// No libc/libm/std::/global new/delete stubs, and no
// vtable/typeinfo stubs for CEventPedCollisionWithPed itself:
// the base vtable comes from defining the base members below.

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

template <typename T>
static T& at(void* base, int offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
template <typename T>
static const T& at(const void* base, int offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

struct TaskSlot {
    void* ped = nullptr;
    int type = 0; // -1 = active task
    void* task = nullptr;
};

struct State {
    int registerRef = 0, cleanUpRef = 0;
    void* registerArg = nullptr;
    void** registerSlot = nullptr;
    uintptr_t isAliveVal = 1;
    uintptr_t isTemporaryVal = 0;
    uintptr_t threatenedVal = 0;
    const void* threatenedThis = nullptr;
    const void* threatenedArg = nullptr;
    void* group = nullptr;
    const void* groupArg = nullptr;
    uintptr_t isLeaderVal = 1;
    const void* leaderThis = nullptr;
    const void* leaderArg = nullptr;
    int getActiveCalls = 0;
    TaskSlot slots[32];
    int slotCount = 0;
    int eventNewCalls = 0, eventDeleteCalls = 0;
};
static State S;

static void setTask(void* ped, int type, void* task) {
    for (int i = 0; i < S.slotCount; ++i) {
        if (S.slots[i].ped == ped && S.slots[i].type == type) {
            S.slots[i].task = task;
            return;
        }
    }
    S.slots[S.slotCount++] = {ped, type, task};
}
static void* getTask(void* ped, int type) {
    for (int i = 0; i < S.slotCount; ++i)
        if (S.slots[i].ped == ped && S.slots[i].type == type)
            return S.slots[i].task;
    return nullptr;
}
// Fake ped layout: intelligence at +0x538; the intelligence
// block stores its owner ped at +0xF0 (test-only marker) so the
// task stubs can tell peds apart. Task manager = intelligence+8.
static void* ownerOfIntelligence(const void* intelligence) {
    return at<void*>(intelligence, 0xF0);
}
static void* ownerOfManager(const void* mgr) {
    return ownerOfIntelligence(static_cast<const char*>(mgr) - 8);
}

// ---- weak stubs: already reversed elsewhere ----------------------
extern "C" __attribute__((weak)) void* stub_register_ref(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
extern "C" __attribute__((weak)) void* stub_register_ref(void* e,
                                                          void* slot) {
    ++S.registerRef;
    S.registerArg = e;
    S.registerSlot = static_cast<void**>(slot);
    return nullptr;
}
extern "C" __attribute__((weak)) void* stub_cleanup_ref(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
extern "C" __attribute__((weak)) void* stub_cleanup_ref(void*, void*) {
    ++S.cleanUpRef;
    return nullptr;
}
extern "C" __attribute__((weak)) uintptr_t stub_is_alive(const void*)
    asm("_ZNK4CPed7IsAliveEv");
extern "C" __attribute__((weak)) uintptr_t stub_is_alive(const void*) {
    return S.isAliveVal;
}
extern "C" __attribute__((weak)) uintptr_t stub_is_temporary(
    const CEvent&) asm("_ZN13CEventHandler16IsTemporaryEventERK6CEvent");
extern "C" __attribute__((weak)) uintptr_t stub_is_temporary(
    const CEvent&) {
    return S.isTemporaryVal;
}
extern "C" __attribute__((weak)) uintptr_t stub_threatened(
    const void*, const void*)
    asm("_ZNK16CPedIntelligence14IsThreatenedByERK4CPed");
extern "C" __attribute__((weak)) uintptr_t stub_threatened(
    const void* self, const void* arg) {
    S.threatenedThis = self;
    S.threatenedArg = arg;
    return S.threatenedVal;
}
extern "C" __attribute__((weak)) void* stub_get_group(const void*)
    asm("_ZN10CPedGroups12GetPedsGroupEPK4CPed");
extern "C" __attribute__((weak)) void* stub_get_group(
    const void* ped) {
    S.groupArg = ped;
    return S.group;
}
extern "C" __attribute__((weak)) uintptr_t stub_is_leader(
    const void*, const void*)
    asm("_ZNK19CPedGroupMembership8IsLeaderEPK4CPed");
extern "C" __attribute__((weak)) uintptr_t stub_is_leader(
    const void* self, const void* ped) {
    S.leaderThis = self;
    S.leaderArg = ped;
    return S.isLeaderVal;
}
extern "C" __attribute__((weak)) void* stub_find_active(const void*,
                                                         int)
    asm("_ZNK12CTaskManager20FindActiveTaskByTypeEi");
extern "C" __attribute__((weak)) void* stub_find_active(
    const void* mgr, int type) {
    return getTask(ownerOfManager(mgr), type);
}
extern "C" __attribute__((weak)) void* stub_get_active(const void*)
    asm("_ZNK12CTaskManager13GetActiveTaskEv");
extern "C" __attribute__((weak)) void* stub_get_active(
    const void* mgr) {
    ++S.getActiveCalls;
    return getTask(ownerOfManager(mgr), -1);
}
// Reversed value in Peds/PedIntelligence.cpp is 30.
extern "C" __attribute__((weak)) const int32 stub_stuck_count
    asm("_ZN16CPedIntelligence27ms_iStaticCounterStuckCountE") = 30;

// CEvent is reversed in Events/Event.cpp: weak definitions here
// so this test links standalone, real ones win when linked
// together. Field values mimic the reversed original.
__attribute__((weak)) CEvent::CEvent()
    : m_iAccumulatedTime(0), m_bIsPersistent(false) {}
__attribute__((weak)) CEvent::~CEvent() = default;
__attribute__((weak)) void* CEvent::operator new(std::size_t size) noexcept {
    ++S.eventNewCalls;
    return std::calloc(1, size);
}
__attribute__((weak)) void CEvent::operator delete(void* ptr) {
    ++S.eventDeleteCalls;
    std::free(ptr);
}
__attribute__((weak)) int32 CEvent::GetEventType() const { return -1; }
__attribute__((weak)) int32 CEvent::GetEventPriority() const { return 0; }
__attribute__((weak)) int32 CEvent::GetLifeTime() const { return 0; }
__attribute__((weak)) CEvent* CEvent::Clone() const { return nullptr; }
__attribute__((weak)) bool CEvent::AffectsPed(CPed*) const { return true; }
__attribute__((weak)) bool CEvent::AffectsPedGroup(CPedGroup*) const {
    return true;
}
__attribute__((weak)) bool CEvent::IsCriminalEvent() const {
    return false;
}
__attribute__((weak)) void CEvent::ReportCriminalEvent(CPed*) const {}
__attribute__((weak)) bool CEvent::HasEditableResponse() const {
    return false;
}
__attribute__((weak)) CEntity* CEvent::GetSourceEntity() const {
    return nullptr;
}
__attribute__((weak)) bool CEvent::TakesPriorityOver(
    const CEvent& other) const {
    return GetEventPriority() >= other.GetEventPriority();
}
__attribute__((weak)) float CEvent::GetLocalSoundLevel() const {
    return 0.0f;
}
__attribute__((weak)) bool CEvent::DoInformVehicleOccupants(
    CPed*) const {
    return false;
}
__attribute__((weak)) bool CEvent::IsValid(CPed*) const { return true; }
__attribute__((weak)) bool CEvent::CanBeInterruptedBySameEvent() const {
    return false;
}

// ---- fake objects -------------------------------------------------
static char* fakeObj(std::size_t size = 0x1000) {
    return static_cast<char*>(std::calloc(1, size));
}
static char* fakePed() {
    char* ped = fakeObj();
    char* intelligence = fakeObj(0x500);
    at<void*>(ped, 0x538) = intelligence;
    at<void*>(intelligence, 0xF0) = ped; // test-only owner marker
    char* matrix = fakeObj(0x40);
    at<void*>(ped, 0x18) = matrix;
    at<float>(matrix, 0x10) = -1.0f; // forward row, dot -1 vs +x
    return ped;
}
static int32 fakeGetTaskType(const void* task) {
    return at<int32>(task, 0x10);
}
static char* fakeTask(int32 type) {
    static void* vtable[6] = {};
    vtable[5] = reinterpret_cast<void*>(&fakeGetTaskType);
    char* task = fakeObj(0x40);
    at<void*>(task, 0) = vtable;
    at<int32>(task, 0x10) = type;
    return task;
}

struct FakeEvent : CEvent {
    int32 priority;
    explicit FakeEvent(int32 p) : priority(p) {}
    ~FakeEvent() override = default;
    int32 GetEventType() const override { return 99; }
    int32 GetEventPriority() const override { return priority; }
    int32 GetLifeTime() const override { return 0; }
    CEvent* Clone() const override { return nullptr; }
};

int main() {
    char* ped = fakePed();
    char* other = fakePed();
    char* third = fakePed();
    auto* pedPtr = reinterpret_cast<CPed*>(ped);
    auto* otherPtr = reinterpret_cast<CPed*>(other);

    // Ctor / getters / dtor, int16 truncation of move states.
    {
        S = State();
        CEventPedCollisionWithPed event(7, 2.5f, otherPtr,
                                        CVector(1, 0, 0),
                                        CVector(4, 5, 6), 0x10003,
                                        -1);
        CHECK(event.m_iPieceType == 7);
        CHECK(event.m_fImpulseMagnitude == 2.5f);
        CHECK(event.m_pOtherPed == otherPtr);
        CHECK(event.m_vNormal.x == 1 && event.m_vPos.z == 6);
        CHECK(event.m_iPedMoveState == 3);
        CHECK(event.m_iOtherPedMoveState == -1);
        CHECK(event.m_iAccumulatedTime == 0 && !event.m_bIsPersistent);
        CHECK(S.registerRef == 1 && S.registerArg == other &&
              S.registerSlot ==
                  reinterpret_cast<void**>(&event.m_pOtherPed));
        CHECK(event.GetEventType() == 2);
        CHECK(event.GetEventPriority() == 60);
        CHECK(event.GetLifeTime() == 0);
        CHECK(CEventPedCollisionWithPed::ms_fPedBrushKnockdown ==
              1.5f);
    }
    CHECK(S.cleanUpRef == 1);

    // Null other ped: no register/cleanup, AffectsPed false.
    {
        S = State();
        CEventPedCollisionWithPed event(0, 0.0f, nullptr,
                                        CVector(1, 0, 0),
                                        CVector(0, 0, 0), 4, 4);
        CHECK(S.registerRef == 0);
        CHECK(!event.AffectsPed(pedPtr));
    }
    CHECK(S.cleanUpRef == 0);

    // Clone: fields copied, base fields reset, register again.
    {
        S = State();
        CEventPedCollisionWithPed event(9, 3.5f, otherPtr,
                                        CVector(1, 2, 3),
                                        CVector(4, 5, 6), 5, 6);
        event.m_iAccumulatedTime = 99;
        event.m_bIsPersistent = true;
        CEvent* raw = event.Clone();
        auto* clone =
            static_cast<CEventPedCollisionWithPed*>(raw);
        CHECK(clone != nullptr && clone != &event);
        CHECK(clone->m_iPieceType == 9 &&
              clone->m_fImpulseMagnitude == 3.5f &&
              clone->m_pOtherPed == otherPtr &&
              clone->m_vNormal.y == 2 && clone->m_vPos.x == 4 &&
              clone->m_iPedMoveState == 5 &&
              clone->m_iOtherPedMoveState == 6);
        CHECK(clone->m_iAccumulatedTime == 0 &&
              !clone->m_bIsPersistent);
        CHECK(S.eventNewCalls == 1 && S.registerRef == 2);
        delete raw;
        CHECK(S.eventDeleteCalls == 1 && S.cleanUpRef == 1);
    }

    // TakesPriorityOver: temporary (bit 0) wins, else >=.
    {
        S = State();
        CEventPedCollisionWithPed event(0, 0.0f, otherPtr,
                                        CVector(1, 0, 0),
                                        CVector(0, 0, 0), 4, 4);
        FakeEvent low(59), equal(60), high(61);
        CHECK(event.TakesPriorityOver(low));
        CHECK(event.TakesPriorityOver(equal));
        CHECK(!event.TakesPriorityOver(high));
        S.isTemporaryVal = 3;
        CHECK(event.TakesPriorityOver(high));
        S.isTemporaryVal = 2; // bit 0 clear: not temporary
        CHECK(!event.TakesPriorityOver(high));
    }

    // AffectsPed happy path (moveState 4 skips the group gate).
    auto makeEvent = [&](int32 moveState) {
        return CEventPedCollisionWithPed(0, 0.0f, otherPtr,
                                         CVector(1, 0, 0),
                                         CVector(0, 0, 0),
                                         moveState, 4);
    };
    {
        S = State();
        auto event = makeEvent(4);
        CHECK(event.AffectsPed(pedPtr));
        CHECK(S.threatenedThis == at<void*>(ped, 0x538));
        CHECK(S.threatenedArg == other);
        CHECK(S.getActiveCalls == 1); // no active task

        S.isAliveVal = 0;
        CHECK(!event.AffectsPed(pedPtr));
        S.isAliveVal = 2; // bit 0 only
        CHECK(!event.AffectsPed(pedPtr));
        S.isAliveVal = 3;
        CHECK(event.AffectsPed(pedPtr));

        at<void*>(ped, 0x150) = third;
        CHECK(!event.AffectsPed(pedPtr));
        at<void*>(ped, 0x150) = nullptr;

        at<uint8>(ped, 0x585) = 1;
        CHECK(!event.AffectsPed(pedPtr));
        at<uint8>(ped, 0x585) = 2; // bit 0 clear passes
        CHECK(event.AffectsPed(pedPtr));
        at<uint8>(ped, 0x585) = 0;
        at<uint8>(other, 0x585) = 1;
        CHECK(!event.AffectsPed(pedPtr));
        at<uint8>(other, 0x585) = 0;

        char* otherIntel = at<char*>(other, 0x538);
        at<int32>(otherIntel, 0x414) = 31; // past stuck count 30
        CHECK(!event.AffectsPed(pedPtr));
        at<int32>(otherIntel, 0x414) = 30; // equal passes
        CHECK(event.AffectsPed(pedPtr));
        at<int32>(otherIntel, 0x414) = 0;

        S.threatenedVal = 1;
        CHECK(!event.AffectsPed(pedPtr));
        S.threatenedVal = 2; // bit 0 only
        CHECK(event.AffectsPed(pedPtr));
        S.threatenedVal = 0;
    }

    // Group/leader gate only when m_iPedMoveState <= 3.
    {
        S = State();
        char* group = fakeObj(0x40);
        auto event = makeEvent(3);
        CHECK(!event.AffectsPed(pedPtr)); // no group
        CHECK(S.groupArg == other);
        S.group = group;
        S.isLeaderVal = 0;
        CHECK(!event.AffectsPed(pedPtr));
        CHECK(S.leaderThis == group + 0x10);
        CHECK(S.leaderArg == other);
        S.isLeaderVal = 2; // bit 0 only
        CHECK(!event.AffectsPed(pedPtr));
        S.isLeaderVal = 1;
        CHECK(event.AffectsPed(pedPtr));
        // Negative move state also takes the gate.
        S.group = nullptr;
        auto negEvent = makeEvent(-5);
        CHECK(!negEvent.AffectsPed(pedPtr));
    }

    // Facing dot: > -0.5 rejects, exactly -0.5 and NaN pass.
    {
        S = State();
        char* matrix = at<char*>(ped, 0x18);
        at<float>(matrix, 0x10) = 1.0f; // dot +1
        auto event = makeEvent(4);
        CHECK(!event.AffectsPed(pedPtr));
        at<float>(matrix, 0x10) = -0.5f; // dot exactly -0.5
        CHECK(event.AffectsPed(pedPtr));
        at<float>(matrix, 0x10) =
            std::numeric_limits<float>::quiet_NaN();
        CHECK(event.AffectsPed(pedPtr));
        at<float>(matrix, 0x10) = -1.0f;
    }

    // Partner tasks 1202/1203: both sides + equal type suppress.
    {
        S = State();
        auto event = makeEvent(4);
        setTask(ped, 1215, fakeTask(1215)); // never consulted
        CHECK(event.AffectsPed(pedPtr));
        setTask(ped, 1202, fakeTask(1202));
        CHECK(event.AffectsPed(pedPtr)); // one-sided
        setTask(other, 1203, fakeTask(1203));
        CHECK(event.AffectsPed(pedPtr)); // types differ
        setTask(other, 1203, fakeTask(1202));
        CHECK(!event.AffectsPed(pedPtr)); // equal GetTaskType
    }

    // Active task 917 targeting other ped; triple GetActiveTask.
    {
        S = State();
        auto event = makeEvent(4);
        char* active = fakeTask(917);
        at<void*>(active, 0x18) = other;
        setTask(ped, -1, active);
        CHECK(!event.AffectsPed(pedPtr));
        CHECK(S.getActiveCalls == 3);
        at<void*>(active, 0x18) = third;
        S.getActiveCalls = 0;
        CHECK(event.AffectsPed(pedPtr));
        CHECK(S.getActiveCalls == 3);
        at<int32>(active, 0x10) = 916;
        at<void*>(active, 0x18) = other;
        S.getActiveCalls = 0;
        CHECK(event.AffectsPed(pedPtr));
        CHECK(S.getActiveCalls == 2);
    }

    // Task 1000 on other ped suppresses only with 1019 active.
    {
        S = State();
        auto event = makeEvent(4);
        char* kill = fakeTask(1000);
        at<void*>(kill, 0x20) = other;
        setTask(ped, 1000, kill);
        CHECK(event.AffectsPed(pedPtr)); // no 1019 yet
        setTask(ped, 1019, fakeTask(1019));
        CHECK(!event.AffectsPed(pedPtr));
        at<void*>(kill, 0x20) = third;
        CHECK(event.AffectsPed(pedPtr));
    }

    if (failures == 0)
        std::printf("test_event_ped_collision_with_ped: OK\n");
    return failures ? 1 : 0;
}
