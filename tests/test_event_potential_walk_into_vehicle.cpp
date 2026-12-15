// Host test for CEventPotentialWalkIntoVehicle (reversed, not
// verified).
#undef NDEBUG // CHECK below must stay live under -DNDEBUG too
#include "../source/game/Events/EventPotentialWalkIntoVehicle.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>

// Symbols already reversed elsewhere get weak stubs (attribute in
// front of the out-of-line definition) so the real definitions win
// when linked together; the one not-yet-reversed external
// (CTask::IsGoToTask, ledger unmapped) gets a strong test-only
// stub. No libc/libm/std::/global new/delete stubs, and no
// vtable/typeinfo stubs for CEventPotentialWalkIntoVehicle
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
template <typename T>
static const T& at(const void* base, int offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

struct Vec {
    float x, y, z;
};

struct TaskSlot {
    void* ped = nullptr;
    int type = 0; // -1 = simplest active task
    void* task = nullptr;
};

struct State {
    int registerRef = 0, cleanUpRef = 0;
    void* registerArg = nullptr;
    void** registerSlot = nullptr;
    uintptr_t isPlayerVal = 0;
    uintptr_t isAliveVal = 1;
    uintptr_t isGoToVal = 1;
    int isPlayerCalls = 0, isAliveCalls = 0, isGoToCalls = 0;
    int findActiveCalls = 0, simplestCalls = 0;
    int setNewVehicleCalls = 0;
    void* setNewVehicleThis = nullptr;
    void* setNewVehicleArg = nullptr;
    int setNewVehicleDir = 0;
    int getTargetPosCalls = 0;
    Vec targetPos{0, 0, 0};
    int closestCalls = 0;
    const void* closestPed = nullptr;
    void* closestEntity = nullptr;
    Vec closest{0, 0, 0};
    int hitSideCalls = 0;
    float hitSideX[4] = {};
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
static void* ownerOfMgr(const void* mgr) {
    const char* intelligence = static_cast<const char*>(mgr) - 8;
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
extern "C" __attribute__((weak)) void* stub_find_active(const void*, int)
    asm("_ZNK12CTaskManager20FindActiveTaskByTypeEi");
extern "C" __attribute__((weak)) void* stub_find_active(const void* mgr,
                                                         int type) {
    ++S.findActiveCalls;
    return getTask(ownerOfMgr(mgr), type);
}
extern "C" __attribute__((weak)) void* stub_simplest(const void*)
    asm("_ZNK12CTaskManager21GetSimplestActiveTaskEv");
extern "C" __attribute__((weak)) void* stub_simplest(const void* mgr) {
    ++S.simplestCalls;
    return getTask(ownerOfMgr(mgr), -1);
}
extern "C" __attribute__((weak)) void stub_set_new_vehicle(void*, void*,
                                                            int)
    asm("_ZN24CTaskComplexWalkRoundCar13SetNewVehicleEP8CVehiclei");
extern "C" __attribute__((weak)) void stub_set_new_vehicle(void* task,
                                                            void* veh,
                                                            int dir) {
    ++S.setNewVehicleCalls;
    S.setNewVehicleThis = task;
    S.setNewVehicleArg = veh;
    S.setNewVehicleDir = dir;
}
extern "C" __attribute__((weak)) Vec stub_get_target_pos(void*)
    asm("_ZN20CTaskComplexEnterCar12GetTargetPosEv");
extern "C" __attribute__((weak)) Vec stub_get_target_pos(void*) {
    ++S.getTargetPosCalls;
    return S.targetPos;
}
extern "C" __attribute__((weak)) void stub_closest(const void*, void*,
                                                    Vec&)
    asm("_ZN20CPedGeometryAnalyser26ComputeClosestSurfacePointERK4CPedR7CEntityR7CVector");
extern "C" __attribute__((weak)) void stub_closest(const void* ped,
                                                    void* entity,
                                                    Vec& point) {
    ++S.closestCalls;
    S.closestPed = ped;
    S.closestEntity = entity;
    point = S.closest;
}
extern "C" __attribute__((weak)) int stub_hit_side(const Vec&, void*)
    asm("_ZN20CPedGeometryAnalyser20ComputeEntityHitSideERK7CVectorR7CEntity");
extern "C" __attribute__((weak)) int stub_hit_side(const Vec& vec,
                                                    void*) {
    if (S.hitSideCalls < 4)
        S.hitSideX[S.hitSideCalls] = vec.x;
    ++S.hitSideCalls;
    return static_cast<int>(vec.x); // side == x, test-only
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
static char* fakeVehicle(int32 type = 0) {
    char* vehicle = fakeObj(0x800);
    at<int32>(vehicle, 0x738) = type; // m_vehicleType
    return vehicle;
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
    explicit FakeEvent(int32 p) { (void)p; }
    ~FakeEvent() override = default;
    int32 GetEventType() const override { return 99; }
    int32 GetEventPriority() const override { return 1000; }
    int32 GetLifeTime() const override { return 0; }
    CEvent* CloneEditable() const override { return nullptr; }
};

int main() {
    char* ped = fakePed();
    char* vehicle = fakeVehicle();
    char* otherVehicle = fakeVehicle();
    auto* pedPtr = reinterpret_cast<CPed*>(ped);
    auto* vehiclePtr = reinterpret_cast<CVehicle*>(vehicle);

    // Ctor / getters / dtor.
    {
        S = State();
        CEventPotentialWalkIntoVehicle event(vehiclePtr, 2);
        CHECK(event.m_pThreatVehicle == vehiclePtr);
        CHECK(event.m_iMoveState == 2);
        CHECK(event.m_iAccumulatedTime == 0 && !event.m_bIsPersistent);
        CHECK(event.m_bWitnessedFirstHand && event.m_iTaskType == 200 &&
              event.m_iFacialTaskType == -1);
        CHECK(S.registerRef == 1 && S.registerArg == vehicle &&
              S.registerSlot ==
                  reinterpret_cast<void**>(&event.m_pThreatVehicle));
        CHECK(event.GetEventType() == 56);
        CHECK(event.GetEventPriority() == 29);
        CHECK(event.GetLifeTime() == 0);
        CHECK(event.GetSourceEntity() == nullptr); // base, not own
        CHECK(event.HasEditableResponse());
    }
    CHECK(S.cleanUpRef == 1);
    {
        // Null vehicle: no RegisterReference, no cleanup
        // (unlike CEventPotentialWalkIntoPed).
        S = State();
        CEventPotentialWalkIntoVehicle event(nullptr, 0);
        CHECK(S.registerRef == 0);
    }
    CHECK(S.cleanUpRef == 0);

    // CloneEditable resets base fields; Clone copies editable back.
    {
        S = State();
        CEventPotentialWalkIntoVehicle event(vehiclePtr, 3);
        event.m_iAccumulatedTime = 99;
        event.m_bIsPersistent = true;
        event.m_iTaskType = 7;
        event.m_iFacialTaskType = 8;
        event.m_bWitnessedFirstHand = false;
        auto* clone = static_cast<CEventPotentialWalkIntoVehicle*>(
            event.CloneEditable());
        CHECK(clone != nullptr && clone != &event);
        CHECK(clone->m_pThreatVehicle == vehiclePtr &&
              clone->m_iMoveState == 3);
        CHECK(clone->m_iAccumulatedTime == 0 && !clone->m_bIsPersistent);
        CHECK(clone->m_iTaskType == 200 && clone->m_iFacialTaskType == -1 &&
              clone->m_bWitnessedFirstHand);
        delete clone;
        auto* clone2 = static_cast<CEventPotentialWalkIntoVehicle*>(
            event.Clone());
        CHECK(clone2->m_iTaskType == 7 && clone2->m_iFacialTaskType == 8 &&
              !clone2->m_bWitnessedFirstHand);
        delete clone2;
        CHECK(S.eventNewCalls == 2 && S.eventDeleteCalls == 2);
    }

    // TakesPriorityOver: always true (quirk).
    {
        S = State();
        CEventPotentialWalkIntoVehicle event(vehiclePtr, 0);
        FakeEvent higher(1000);
        CHECK(event.TakesPriorityOver(higher));
        CHECK(event.TakesPriorityOver(event));
    }

    // AffectsPed baseline: no 701/508, simplest not 900 => true,
    // no geometry consulted, IsGoToTask not consulted.
    {
        S = State();
        CEventPotentialWalkIntoVehicle event(vehiclePtr, 0);
        setTask(ped, -1, fakeTask(123));
        CHECK(event.AffectsPed(pedPtr));
        CHECK(S.isGoToCalls == 0 && S.closestCalls == 0 &&
              S.hitSideCalls == 0);
        // Gates.
        S.isAliveVal = 0;
        CHECK(!event.AffectsPed(pedPtr));
        S.isAliveVal = 2; // bit 0 clear
        CHECK(!event.AffectsPed(pedPtr));
        S.isAliveVal = 3;
        CHECK(event.AffectsPed(pedPtr));
        at<uint8_t>(ped, 0x585) = 1; // bInVehicle
        CHECK(!event.AffectsPed(pedPtr));
        at<uint8_t>(ped, 0x585) = 2; // other bit: still affects
        CHECK(event.AffectsPed(pedPtr));
        at<uint8_t>(ped, 0x585) = 0;
        at<void*>(ped, 0x150) = otherVehicle; // m_pAttachToEntity
        CHECK(!event.AffectsPed(pedPtr));
        at<void*>(ped, 0x150) = nullptr;
        // Vehicle-type mask: -1, 7, 8 rejected only.
        for (int32 type : {-2, 0, 4, 6, 9, 100}) {
            at<int32>(vehicle, 0x738) = type;
            CHECK(event.AffectsPed(pedPtr));
        }
        for (int32 type : {-1, 7, 8}) {
            at<int32>(vehicle, 0x738) = type;
            CHECK(!event.AffectsPed(pedPtr));
        }
        at<int32>(vehicle, 0x738) = 0;
    }
    {
        S = State();
        CEventPotentialWalkIntoVehicle moveState1(vehiclePtr, 1);
        setTask(ped, -1, fakeTask(123));
        CHECK(!moveState1.AffectsPed(pedPtr));
        CEventPotentialWalkIntoVehicle nullThreat(nullptr, 0);
        CHECK(!nullThreat.AffectsPed(pedPtr));
    }

    // Lookups run before the gates: even a dead ped gets the
    // 701/simplest lookups and IsPlayer.
    {
        S = State();
        S.isAliveVal = 0;
        CEventPotentialWalkIntoVehicle event(vehiclePtr, 0);
        setTask(ped, -1, fakeTask(123));
        CHECK(!event.AffectsPed(pedPtr));
        CHECK(S.findActiveCalls >= 1 && S.simplestCalls == 1 &&
              S.isPlayerCalls == 1);
    }

    // Player gate: player + no 701 + simplest not go-to => false
    // before IsAlive; low byte of IsGoToTask only.
    {
        S = State();
        S.isPlayerVal = 1;
        S.isGoToVal = 0;
        CEventPotentialWalkIntoVehicle event(vehiclePtr, 0);
        char* goTo = fakeTask(900);
        at<Vec>(goTo, 0x14) = {1, 0, 0};
        setTask(ped, -1, goTo);
        CHECK(!event.AffectsPed(pedPtr));
        CHECK(S.isGoToCalls == 1 && S.isAliveCalls == 0);
        S.isGoToVal = 0x100; // low byte zero
        CHECK(!event.AffectsPed(pedPtr));
        S.isGoToVal = 0x101;
        S.closest = {2, 0, 0}; // different side from target x=1
        CHECK(event.AffectsPed(pedPtr));
        // With a 701 task IsGoToTask is not consulted.
        S.isGoToVal = 0;
        int calls = S.isGoToCalls;
        char* enter = fakeTask(701);
        at<void*>(enter, 0x18) = otherVehicle;
        setTask(ped, 701, enter);
        S.targetPos = {3, 0, 0};
        CHECK(event.AffectsPed(pedPtr));
        CHECK(S.isGoToCalls == calls);
        setTask(ped, 701, nullptr);
        // IsPlayer bit 0 only: 2 is not a player.
        S.isPlayerVal = 2;
        CHECK(event.AffectsPed(pedPtr));
        CHECK(S.isGoToCalls == calls);
    }

    // Walk-round-car task (508): never affects; retargets only
    // for towing partners, keeping direction bits 2..5.
    {
        S = State();
        CEventPotentialWalkIntoVehicle event(vehiclePtr, 0);
        setTask(ped, -1, fakeTask(123));
        char* walk = fakeTask(508);
        setTask(ped, 508, walk);
        // Already walking round the threat vehicle.
        at<void*>(walk, 0x28) = vehicle;
        CHECK(!event.AffectsPed(pedPtr));
        CHECK(S.setNewVehicleCalls == 0);
        // Unrelated vehicle, no towing partners.
        at<void*>(walk, 0x28) = otherVehicle;
        CHECK(!event.AffectsPed(pedPtr));
        CHECK(S.setNewVehicleCalls == 0);
        // Towed partner (+0x640): retarget, direction 5.
        at<void*>(vehicle, 0x640) = otherVehicle;
        at<uint8_t>(walk, 0x19) = (5 << 2) | 3;
        CHECK(!event.AffectsPed(pedPtr));
        CHECK(S.setNewVehicleCalls == 1 &&
              S.setNewVehicleThis == walk &&
              S.setNewVehicleArg == vehicle &&
              S.setNewVehicleDir == 5);
        // Towing partner (+0x638) only, direction -6 (bits 1010).
        at<void*>(vehicle, 0x640) = nullptr;
        at<void*>(vehicle, 0x638) = otherVehicle;
        at<uint8_t>(walk, 0x19) = (10 << 2) | 1;
        CHECK(!event.AffectsPed(pedPtr));
        CHECK(S.setNewVehicleCalls == 2 && S.setNewVehicleDir == -6);
        // 508 branch runs before attach/vehicle-type gates.
        at<void*>(ped, 0x150) = otherVehicle;
        at<int32>(vehicle, 0x738) = 7;
        CHECK(!event.AffectsPed(pedPtr));
        CHECK(S.setNewVehicleCalls == 3);
        at<void*>(ped, 0x150) = nullptr;
        at<int32>(vehicle, 0x738) = 0;
        at<void*>(vehicle, 0x638) = nullptr;
        setTask(ped, 508, nullptr);
    }

    // Hit-side comparison via simplest type-900 target.
    {
        S = State();
        CEventPotentialWalkIntoVehicle event(vehiclePtr, 0);
        char* goTo = fakeTask(900);
        at<Vec>(goTo, 0x14) = {1, 0, 0};
        setTask(ped, -1, goTo);
        S.closest = {1, 0, 0}; // same side
        CHECK(!event.AffectsPed(pedPtr));
        CHECK(S.closestCalls == 1 && S.closestPed == ped &&
              S.closestEntity == vehicle);
        // Closest side evaluated before target side.
        CHECK(S.hitSideCalls == 2 && S.hitSideX[0] == 1 &&
              S.hitSideX[1] == 1);
        S.closest = {2, 0, 0};
        S.hitSideCalls = 0;
        CHECK(event.AffectsPed(pedPtr));
        CHECK(S.hitSideX[0] == 2 && S.hitSideX[1] == 1);
    }

    // Enter-car task (701) overrides the 900 target; entering
    // the threat vehicle of type 4 is rejected outright.
    {
        S = State();
        CEventPotentialWalkIntoVehicle event(vehiclePtr, 0);
        char* goTo = fakeTask(900);
        at<Vec>(goTo, 0x14) = {1, 0, 0};
        setTask(ped, -1, goTo);
        char* enter = fakeTask(701);
        at<void*>(enter, 0x18) = otherVehicle;
        setTask(ped, 701, enter);
        S.targetPos = {1, 0, 0};
        S.closest = {1, 0, 0};
        CHECK(!event.AffectsPed(pedPtr)); // 701 target x=1
        S.targetPos = {5, 0, 0};
        CHECK(event.AffectsPed(pedPtr));
        CHECK(S.getTargetPosCalls == 2);
        // Entering the threat vehicle itself, type 4: rejected,
        // GetTargetPos not called.
        at<void*>(enter, 0x18) = vehicle;
        at<int32>(vehicle, 0x738) = 4;
        CHECK(!event.AffectsPed(pedPtr));
        CHECK(S.getTargetPosCalls == 2);
        // Same but type != 4: proceeds.
        at<int32>(vehicle, 0x738) = 0;
        CHECK(event.AffectsPed(pedPtr));
        CHECK(S.getTargetPosCalls == 3);
        setTask(ped, 701, nullptr);
    }

    if (failures == 0)
        std::printf("test_event_potential_walk_into_vehicle: OK\n");
    return failures ? 1 : 0;
}
