// Host test for CEventPotentialWalkIntoObject (reversed, not
// verified).
#undef NDEBUG // CHECK below must stay live under -DNDEBUG too
#include "../source/game/Events/EventPotentialWalkIntoObject.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <limits>

// Every external this class uses is already reversed elsewhere
// (CEntity Register/CleanUpOldReference, CPed IsPlayer/IsAlive,
// CTaskManager GetActiveTask, CModelInfo::ms_modelInfoPtrs), so
// all stubs are weak (attribute in front of the out-of-line
// definition) and the real definitions win when linked together.
// No libc/libm/std::/global new/delete stubs, and no
// vtable/typeinfo stubs for CEventPotentialWalkIntoObject
// itself: base vtables come from defining the base members below.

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

struct State {
    int registerRef = 0, cleanUpRef = 0;
    void* registerArg = nullptr;
    void** registerSlot = nullptr;
    uintptr_t isPlayerVal = 0;
    uintptr_t isAliveVal = 1;
    int isPlayerCalls = 0, isAliveCalls = 0;
    int getActiveTaskCalls = 0;
    void* activeTask = nullptr;
    int taskTypeCalls = 0;
    int eventNewCalls = 0, eventDeleteCalls = 0;
};
static State S;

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
extern "C" __attribute__((weak)) uintptr_t stub_is_player(const void*)
    asm("_ZNK4CPed8IsPlayerEv");
extern "C" __attribute__((weak)) uintptr_t stub_is_player(const void*) {
    ++S.isPlayerCalls;
    return S.isPlayerVal;
}
extern "C" __attribute__((weak)) uintptr_t stub_is_alive(const void*)
    asm("_ZNK4CPed7IsAliveEv");
extern "C" __attribute__((weak)) uintptr_t stub_is_alive(const void*) {
    ++S.isAliveCalls;
    return S.isAliveVal;
}
extern "C" __attribute__((weak)) void* stub_get_active_task(const void*)
    asm("_ZNK12CTaskManager13GetActiveTaskEv");
extern "C" __attribute__((weak)) void* stub_get_active_task(const void*) {
    ++S.getActiveTaskCalls;
    return S.activeTask;
}
__attribute__((weak)) void* stub_model_info_ptrs[20000]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE") = {};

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
    at<void*>(ped, 0x538) = fakeObj(0x200); // intelligence
    return ped;
}
// Object with model index 7; bounds are min xyz then max xyz in
// the col model reached via modelInfo+0x30.
static float g_bounds[6] = {-1, -1, -1, 1, 1, 1};
static char* fakeObject() {
    char* object = fakeObj(0x400);
    at<int16_t>(object, 0x32) = 7; // m_nModelIndex
    char* modelInfo = fakeObj(0x40);
    at<void*>(modelInfo, 0x30) = g_bounds;
    stub_model_info_ptrs[7] = modelInfo;
    return object;
}
static int32 fakeGetTaskType(const void* task) {
    ++S.taskTypeCalls;
    return at<int32>(const_cast<void*>(task), 0x10);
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
    ~FakeEvent() override = default;
    int32 GetEventType() const override { return 99; }
    int32 GetEventPriority() const override { return 1000; }
    int32 GetLifeTime() const override { return 0; }
    CEvent* CloneEditable() const override { return nullptr; }
};

int main() {
    char* ped = fakePed();
    char* object = fakeObject();
    char* otherObject = fakeObject();
    auto* pedPtr = reinterpret_cast<CPed*>(ped);
    auto* objectPtr = reinterpret_cast<CObject*>(object);

    // Ctor / getters / dtor.
    {
        S = State();
        CEventPotentialWalkIntoObject event(objectPtr, 2);
        CHECK(event.m_pObject == objectPtr);
        CHECK(event.m_iMoveState == 2);
        CHECK(event.m_iAccumulatedTime == 0 && !event.m_bIsPersistent);
        CHECK(event.m_bWitnessedFirstHand && event.m_iTaskType == 200 &&
              event.m_iFacialTaskType == -1);
        CHECK(S.registerRef == 1 && S.registerArg == object &&
              S.registerSlot ==
                  reinterpret_cast<void**>(&event.m_pObject));
        CHECK(event.GetEventType() == 44);
        CHECK(event.GetEventPriority() == 27);
        CHECK(event.GetLifeTime() == 0);
        CHECK(event.GetSourceEntity() == nullptr); // base, not own
        CHECK(event.HasEditableResponse());
    }
    CHECK(S.cleanUpRef == 1);
    {
        // Null object: no RegisterReference, no cleanup.
        S = State();
        CEventPotentialWalkIntoObject event(nullptr, 0);
        CHECK(S.registerRef == 0);
        // ...and AffectsPed rejects it (after player/alive).
        CHECK(!event.AffectsPed(pedPtr));
        CHECK(S.isPlayerCalls == 1 && S.isAliveCalls == 1);
    }
    CHECK(S.cleanUpRef == 0);

    // CloneEditable resets base fields; Clone copies editable back.
    {
        S = State();
        CEventPotentialWalkIntoObject event(objectPtr, 3);
        event.m_iAccumulatedTime = 99;
        event.m_bIsPersistent = true;
        event.m_iTaskType = 7;
        event.m_iFacialTaskType = 8;
        event.m_bWitnessedFirstHand = false;
        auto* clone = static_cast<CEventPotentialWalkIntoObject*>(
            event.CloneEditable());
        CHECK(clone != nullptr && clone != &event);
        CHECK(clone->m_pObject == objectPtr &&
              clone->m_iMoveState == 3);
        CHECK(clone->m_iAccumulatedTime == 0 && !clone->m_bIsPersistent);
        CHECK(clone->m_iTaskType == 200 && clone->m_iFacialTaskType == -1 &&
              clone->m_bWitnessedFirstHand);
        delete clone;
        auto* clone2 = static_cast<CEventPotentialWalkIntoObject*>(
            event.Clone());
        CHECK(clone2->m_iTaskType == 7 && clone2->m_iFacialTaskType == 8 &&
              !clone2->m_bWitnessedFirstHand);
        delete clone2;
        CHECK(S.eventNewCalls == 2 && S.eventDeleteCalls == 2);
    }

    // TakesPriorityOver: always true (quirk).
    {
        S = State();
        CEventPotentialWalkIntoObject event(objectPtr, 0);
        FakeEvent higher;
        CHECK(event.TakesPriorityOver(higher));
        CHECK(event.TakesPriorityOver(event));
    }

    // AffectsPed baseline: big enough object, no active task.
    {
        S = State();
        CEventPotentialWalkIntoObject event(objectPtr, 0);
        CHECK(event.AffectsPed(pedPtr));
        CHECK(S.getActiveTaskCalls == 1 && S.taskTypeCalls == 0);
        // Player ped rejected outright, IsAlive not consulted;
        // bit 0 only.
        S.isPlayerVal = 1;
        int aliveCalls = S.isAliveCalls;
        CHECK(!event.AffectsPed(pedPtr));
        CHECK(S.isAliveCalls == aliveCalls);
        S.isPlayerVal = 2; // bit 0 clear: not a player
        CHECK(event.AffectsPed(pedPtr));
        S.isPlayerVal = 3;
        CHECK(!event.AffectsPed(pedPtr));
        S.isPlayerVal = 0;
        // Dead ped; bit 0 only.
        S.isAliveVal = 0;
        CHECK(!event.AffectsPed(pedPtr));
        S.isAliveVal = 2;
        CHECK(!event.AffectsPed(pedPtr));
        S.isAliveVal = 3;
        CHECK(event.AffectsPed(pedPtr));
        S.isAliveVal = 1;
        // Ped attached to something.
        at<void*>(ped, 0x150) = otherObject;
        CHECK(!event.AffectsPed(pedPtr));
        at<void*>(ped, 0x150) = nullptr;
        // Object attached to this ped vs to something else.
        at<void*>(object, 0x150) = ped;
        CHECK(!event.AffectsPed(pedPtr));
        at<void*>(object, 0x150) = otherObject;
        CHECK(event.AffectsPed(pedPtr));
        at<void*>(object, 0x150) = nullptr;
        // Door-physics flag bit 5 at +0x64; other bits pass.
        at<uint8_t>(object, 0x64) = 0x20;
        CHECK(!event.AffectsPed(pedPtr));
        at<uint8_t>(object, 0x64) = 0xDF;
        CHECK(event.AffectsPed(pedPtr));
        at<uint8_t>(object, 0x64) = 0;
    }
    {
        // m_iMoveState == 1 rejects; other states pass.
        S = State();
        CEventPotentialWalkIntoObject moveState1(objectPtr, 1);
        CHECK(!moveState1.AffectsPed(pedPtr));
        CHECK(S.getActiveTaskCalls == 0);
        CEventPotentialWalkIntoObject moveStateNeg(objectPtr, -1);
        CHECK(moveStateNeg.AffectsPed(pedPtr));
    }

    // Bounding-box extents: each axis >= 0.01f, no fabs, NaN
    // rejects.
    {
        S = State();
        CEventPotentialWalkIntoObject event(objectPtr, 0);
        for (int axis = 0; axis < 3; ++axis) {
            float savedMin = g_bounds[axis], savedMax = g_bounds[axis + 3];
            g_bounds[axis] = 0.0f;
            g_bounds[axis + 3] = 0.009f; // too thin
            CHECK(!event.AffectsPed(pedPtr));
            g_bounds[axis + 3] = 0.01f; // exactly the threshold
            CHECK(event.AffectsPed(pedPtr));
            g_bounds[axis] = 1.0f;
            g_bounds[axis + 3] = -1.0f; // inverted: no fabs
            CHECK(!event.AffectsPed(pedPtr));
            g_bounds[axis] = 0.0f;
            g_bounds[axis + 3] =
                std::numeric_limits<float>::quiet_NaN();
            CHECK(!event.AffectsPed(pedPtr));
            g_bounds[axis] = savedMin;
            g_bounds[axis + 3] = savedMax;
        }
        CHECK(event.AffectsPed(pedPtr));
    }

    // Active task: 939 (avoid entity, +0x18) and 510 (walk round
    // object, +0x28) against this object reject; GetTaskType is
    // called twice unless the first check rejects.
    {
        S = State();
        CEventPotentialWalkIntoObject event(objectPtr, 0);
        char* avoid = fakeTask(939);
        at<void*>(avoid, 0x18) = object;
        S.activeTask = avoid;
        CHECK(!event.AffectsPed(pedPtr));
        CHECK(S.taskTypeCalls == 1);
        at<void*>(avoid, 0x18) = otherObject;
        S.taskTypeCalls = 0;
        CHECK(event.AffectsPed(pedPtr));
        CHECK(S.taskTypeCalls == 2);
        char* walkRound = fakeTask(510);
        at<void*>(walkRound, 0x28) = object;
        S.activeTask = walkRound;
        S.taskTypeCalls = 0;
        CHECK(!event.AffectsPed(pedPtr));
        CHECK(S.taskTypeCalls == 2);
        at<void*>(walkRound, 0x28) = otherObject;
        CHECK(event.AffectsPed(pedPtr));
        // Any other task type passes.
        S.activeTask = fakeTask(123);
        CHECK(event.AffectsPed(pedPtr));
        S.activeTask = nullptr;
        CHECK(event.AffectsPed(pedPtr));
    }

    if (failures == 0)
        std::printf("test_event_potential_walk_into_object: OK\n");
    return failures ? 1 : 0;
}
