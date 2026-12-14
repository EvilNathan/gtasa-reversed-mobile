// Host test for CEventPotentialWalkIntoPed (reversed, not verified).
#undef NDEBUG // CHECK below must stay live under -DNDEBUG too
#include "../source/game/Events/EventPotentialWalkIntoPed.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

// Symbols already reversed elsewhere get weak stubs (attribute in
// front of the out-of-line definition) so the real definitions win
// when linked together; the one not-yet-reversed external
// (CTask::IsGoToTask, ledger unmapped) gets a strong test-only
// stub. No libc/libm/std::/global new/delete stubs, and no
// vtable/typeinfo stubs for CEventPotentialWalkIntoPed itself:
// base vtables come from defining the base members below.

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
    int type = 0; // -1 = simplest active task
    void* task = nullptr;
};

struct State {
    int registerRef = 0, cleanUpRef = 0;
    void* registerArg = nullptr;
    void** registerSlot = nullptr;
    uintptr_t isAliveVal = 1;
    uintptr_t isTemporaryVal = 0;
    uintptr_t isGoToVal = 1;
    int isGoToCalls = 0;
    const void* findTaskThis = nullptr; // CPedIntelligence::FindTaskByType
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
extern "C" __attribute__((weak)) void* stub_find_active(const void*, int)
    asm("_ZNK12CTaskManager20FindActiveTaskByTypeEi");
extern "C" __attribute__((weak)) void* stub_find_active(const void* mgr,
                                                         int type) {
    const char* intelligence = static_cast<const char*>(mgr) - 8;
    return getTask(ownerOfIntelligence(intelligence), type);
}
extern "C" __attribute__((weak)) void* stub_find_task(const void*, int)
    asm("_ZNK16CPedIntelligence14FindTaskByTypeEi");
extern "C" __attribute__((weak)) void* stub_find_task(
    const void* intelligence, int type) {
    S.findTaskThis = intelligence;
    return getTask(ownerOfIntelligence(intelligence), type);
}
extern "C" __attribute__((weak)) void* stub_simplest(const void*)
    asm("_ZNK12CTaskManager21GetSimplestActiveTaskEv");
extern "C" __attribute__((weak)) void* stub_simplest(const void* mgr) {
    const char* intelligence = static_cast<const char*>(mgr) - 8;
    return getTask(ownerOfIntelligence(intelligence), -1);
}
extern "C" __attribute__((weak)) uintptr_t stub_is_temporary(
    const CEvent&) asm("_ZN13CEventHandler16IsTemporaryEventERK6CEvent");
extern "C" __attribute__((weak)) uintptr_t stub_is_temporary(
    const CEvent&) {
    return S.isTemporaryVal;
}

// ---- strong stub: not yet reversed -------------------------------
extern "C" uintptr_t stub_is_go_to(const void*)
    asm("_ZN5CTask10IsGoToTaskEPKS_");
extern "C" uintptr_t stub_is_go_to(const void*) {
    ++S.isGoToCalls;
    return S.isGoToVal;
}

// CEvent / CEventEditableResponse are reversed in
// Events/Event.cpp and Events/EventEditableResponse.cpp: weak
// definitions here so this test links standalone, real ones win
// when linked together. Field values and Clone semantics mimic
// the reversed originals.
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
__attribute__((weak)) bool CEvent::IsCriminalEvent() const { return false; }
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
__attribute__((weak)) bool CEvent::DoInformVehicleOccupants(CPed*) const {
    return false;
}
__attribute__((weak)) bool CEvent::IsValid(CPed*) const { return true; }
__attribute__((weak)) bool CEvent::CanBeInterruptedBySameEvent() const {
    return false;
}
__attribute__((weak)) CEventEditableResponse::CEventEditableResponse()
    : m_bWitnessedFirstHand(true), m_iTaskType(200),
      m_iFacialTaskType(-1) {}
__attribute__((weak)) CEventEditableResponse::~CEventEditableResponse() =
    default;
__attribute__((weak)) CEvent* CEventEditableResponse::Clone() const {
    auto* clone = static_cast<CEventEditableResponse*>(CloneEditable());
    clone->m_iTaskType = m_iTaskType;
    clone->m_iFacialTaskType = m_iFacialTaskType;
    clone->m_bWitnessedFirstHand = m_bWitnessedFirstHand;
    return clone;
}
__attribute__((weak)) bool CEventEditableResponse::HasEditableResponse()
    const {
    return true;
}
__attribute__((weak)) CEvent* CEventEditableResponse::CloneEditable()
    const {
    return nullptr;
}

// ---- fake objects -------------------------------------------------
static char* fakeObj(std::size_t size = 0x1000) {
    return static_cast<char*>(std::calloc(1, size));
}
static char* fakePed() {
    char* ped = fakeObj();
    char* intelligence = fakeObj(0x200);
    at<void*>(ped, 0x538) = intelligence;
    at<void*>(intelligence, 0xF0) = ped; // test-only owner marker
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

struct FakeEvent : CEventEditableResponse {
    int32 priority;
    explicit FakeEvent(int32 p) : priority(p) {}
    ~FakeEvent() override = default;
    int32 GetEventType() const override { return 99; }
    int32 GetEventPriority() const override { return priority; }
    int32 GetLifeTime() const override { return 0; }
    CEvent* CloneEditable() const override { return nullptr; }
};

int main() {
    char* ped = fakePed();
    char* other = fakePed();
    char* third = fakePed();
    auto* pedPtr = reinterpret_cast<CPed*>(ped);
    auto* otherPtr = reinterpret_cast<CPed*>(other);

    // Ctor / getters / dtor.
    {
        S = State();
        CEventPotentialWalkIntoPed event(otherPtr, CVector(1, 2, 3), 2);
        CHECK(event.m_pOtherPed == otherPtr);
        CHECK(event.m_vTarget.x == 1 && event.m_vTarget.y == 2 &&
              event.m_vTarget.z == 3);
        CHECK(event.m_iMoveState == 2);
        CHECK(event.m_iAccumulatedTime == 0 && !event.m_bIsPersistent);
        CHECK(event.m_bWitnessedFirstHand && event.m_iTaskType == 200 &&
              event.m_iFacialTaskType == -1);
        CHECK(S.registerRef == 1 && S.registerArg == other &&
              S.registerSlot ==
                  reinterpret_cast<void**>(&event.m_pOtherPed));
        CHECK(event.GetEventType() == 13);
        CHECK(event.GetEventPriority() == 28);
        CHECK(event.GetLifeTime() == 0);
        CHECK(event.GetSourceEntity() ==
              reinterpret_cast<CEntity*>(otherPtr));
        CHECK(event.HasEditableResponse());
    }
    CHECK(S.cleanUpRef == 1);
    {
        // Null ped: RegisterReference still called (quirk),
        // destructor skips CleanUpOldReference.
        S = State();
        CEventPotentialWalkIntoPed event(nullptr, CVector(0, 0, 0), 0);
        CHECK(S.registerRef == 1 && S.registerArg == nullptr);
        CHECK(event.GetSourceEntity() == nullptr);
    }
    CHECK(S.cleanUpRef == 0);

    // CloneEditable resets base fields; Clone copies editable back.
    {
        S = State();
        CEventPotentialWalkIntoPed event(otherPtr, CVector(4, 5, 6), 3);
        event.m_iAccumulatedTime = 99;
        event.m_bIsPersistent = true;
        event.m_iTaskType = 7;
        event.m_iFacialTaskType = 8;
        event.m_bWitnessedFirstHand = false;
        auto* clone = static_cast<CEventPotentialWalkIntoPed*>(
            event.CloneEditable());
        CHECK(clone != nullptr && clone != &event);
        CHECK(clone->m_pOtherPed == otherPtr && clone->m_iMoveState == 3);
        CHECK(clone->m_vTarget.x == 4 && clone->m_vTarget.y == 5 &&
              clone->m_vTarget.z == 6);
        CHECK(clone->m_iAccumulatedTime == 0 && !clone->m_bIsPersistent);
        CHECK(clone->m_iTaskType == 200 && clone->m_iFacialTaskType == -1 &&
              clone->m_bWitnessedFirstHand);
        delete clone;
        auto* clone2 = static_cast<CEventPotentialWalkIntoPed*>(
            event.Clone());
        CHECK(clone2->m_iTaskType == 7 && clone2->m_iFacialTaskType == 8 &&
              !clone2->m_bWitnessedFirstHand);
        delete clone2;
        CHECK(S.eventNewCalls == 2 && S.eventDeleteCalls == 2);
    }

    // TakesPriorityOver: temporary wins, else priority >=.
    {
        S = State();
        CEventPotentialWalkIntoPed event(otherPtr, CVector(0, 0, 0), 0);
        FakeEvent higher(100), equal(28), lower(1);
        S.isTemporaryVal = 1;
        CHECK(event.TakesPriorityOver(higher));
        S.isTemporaryVal = 2; // bit 0 clear: not temporary
        CHECK(!event.TakesPriorityOver(higher));
        CHECK(event.TakesPriorityOver(equal)); // >= quirk
        CHECK(event.TakesPriorityOver(lower));
    }

    // AffectsPed baseline and gates.
    {
        S = State();
        CEventPotentialWalkIntoPed event(otherPtr, CVector(0, 0, 0), 0);
        setTask(ped, -1, fakeTask(900)); // simplest active task
        CHECK(event.AffectsPed(pedPtr));
        S.isGoToVal = 0;
        CHECK(!event.AffectsPed(pedPtr));
        S.isGoToVal = 0x100; // low byte zero
        CHECK(!event.AffectsPed(pedPtr));
        S.isGoToVal = 0x101;
        CHECK(event.AffectsPed(pedPtr));
        S.isAliveVal = 0;
        CHECK(!event.AffectsPed(pedPtr));
        S.isAliveVal = 2; // bit 0 clear
        CHECK(!event.AffectsPed(pedPtr));
        S.isAliveVal = 3;
        CHECK(event.AffectsPed(pedPtr));
        // No simplest task: false, IsGoToTask not consulted.
        setTask(ped, -1, nullptr);
        int calls = S.isGoToCalls;
        CHECK(!event.AffectsPed(pedPtr));
        CHECK(S.isGoToCalls == calls);
    }
    {
        S = State();
        CEventPotentialWalkIntoPed nullOther(nullptr, CVector(0, 0, 0), 0);
        setTask(ped, -1, fakeTask(900));
        CHECK(!nullOther.AffectsPed(pedPtr));
        CEventPotentialWalkIntoPed moveState1(otherPtr, CVector(0, 0, 0),
                                              1);
        CHECK(!moveState1.AffectsPed(pedPtr));
        CEventPotentialWalkIntoPed moveState2(otherPtr, CVector(0, 0, 0),
                                              2);
        CHECK(moveState2.AffectsPed(pedPtr));
    }

    // Partner/couple tasks: both sides, equal type suppresses.
    {
        S = State();
        CEventPotentialWalkIntoPed event(otherPtr, CVector(0, 0, 0), 0);
        setTask(ped, -1, fakeTask(900));
        setTask(ped, 1202, fakeTask(1202));
        CHECK(event.AffectsPed(pedPtr)); // one-sided only
        setTask(other, 1215, fakeTask(1215));
        CHECK(event.AffectsPed(pedPtr)); // different types
        setTask(other, 1202, fakeTask(1202));
        CHECK(!event.AffectsPed(pedPtr)); // equal types
        // Lookup order 1202, 1215, 1203: ped's first hit is
        // 1215 when 1202 is absent, even if 1203 also exists.
        setTask(ped, 1202, nullptr);
        setTask(ped, 1215, fakeTask(1215));
        setTask(ped, 1203, fakeTask(1203));
        setTask(other, 1202, nullptr);
        setTask(other, 1215, nullptr);
        setTask(other, 1203, fakeTask(1203));
        CHECK(event.AffectsPed(pedPtr)); // 1215 vs 1203
        setTask(other, 1215, fakeTask(1215));
        CHECK(!event.AffectsPed(pedPtr)); // 1215 vs 1215
    }

    // Task 936 (+0x18) and task 1000 (+0x20) ped comparisons.
    {
        S = State();
        CEventPotentialWalkIntoPed event(otherPtr, CVector(0, 0, 0), 0);
        setTask(ped, -1, fakeTask(900));
        char* task936 = fakeTask(936);
        at<void*>(task936, 0x18) = third;
        setTask(ped, 936, task936);
        CHECK(event.AffectsPed(pedPtr));
        at<void*>(task936, 0x18) = other;
        CHECK(!event.AffectsPed(pedPtr));
        setTask(ped, 936, nullptr);
        char* task1000 = fakeTask(1000);
        at<void*>(task1000, 0x20) = third;
        setTask(ped, 1000, task1000);
        CHECK(event.AffectsPed(pedPtr));
        // FindTaskByType receives the intelligence, not +8.
        CHECK(S.findTaskThis == at<void*>(ped, 0x538));
        at<void*>(task1000, 0x20) = other;
        CHECK(!event.AffectsPed(pedPtr));
    }

    if (failures == 0)
        std::printf("test_event_potential_walk_into_ped: OK\n");
    return failures ? 1 : 0;
}
