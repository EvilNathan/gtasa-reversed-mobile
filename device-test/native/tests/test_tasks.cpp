// Differential A/B: Tasks subsystem, isolated subset.
//
// Coverage strategy (all layouts/offsets from source/game/Task/*.h
// VALIDATE pins; mangled names verbatim from
// ledger/functions-arm64.csv, subsystem=Tasks):
//  - GetTaskType (290, all 8-byte constant returns in the original),
//    IsInterruptable/GetWanderType/GetType/constant ProcessPed,
//    nullptr CreateNextSubTask, m_pSubTask-returning ControlSubTask,
//    vtable-slot-10 CreateFirstSubTask: called on sentinel buffers /
//    fake-vtable objects, outputs compared exactly.
//  - MakeAbortable: constant/priority-only bodies; subtask-forwarding
//    bodies (fake subtask vtable records the forwarded call);
//    CTaskSimpleAnim family with m_pAnim null or a fake association
//    (blend flag 0x10 set so no BlendAnimation call is reached) and a
//    fake CEvent (vtable slot 2 = event type); CTaskSimplePause with
//    the CTimer global seeded identically on both sides.
//  - CTask/CTaskSimple/CTaskComplex base bodies incl. SetSubTask and
//    destructors deleting a fake subtask through vtable slot 1.
//  - Pool allocation: CPools::ms_pTaskPool / ms_pTaskAllocatorPool
//    globals are resolved on both sides and pointed at identical fake
//    pools (stride 0xA8 / 0x30), so operator new/delete, IsTaskPtr
//    and Clone (which allocates from the task pool) run isolated.
//    Returned slot index, pool flags and free-index are compared.
//  - Leaf task ctor/Clone/dtor for classes whose bodies only store
//    scalar fields (verified in source): ctor on sentinel buffers,
//    Clone from random-filled source objects into the fake pool,
//    dtor with a fake subtask / null anim. Object bytes are compared
//    excluding the vtable pointer at +0x00 (different libraries);
//    guard bytes past the class size are compared too.
//  - CTaskComplexSequence + CTaskManager containers over fake tasks,
//    CPointList/CPedList/CFormation (statics seeded identically),
//    CTaskCategories, CPlayerRelationshipRecorder, CCover helpers.
//  - Wave 3 (495 more symbols, see tables at file end): generic
//    ctor/Clone/dtor drivers for the next leaf classes,
//    MakeAbortable subtask/event bodies, SaveValue-only
//    Serialize, anim finish/delete callbacks, and a clean
//    CreateNext/Control/ProcessPed subset.
//  - Wave 5 triage of the wave-4 clone/dtor/ctor/MakeAbortable
//    failures: all were adapter bugs (pool restore inside the
//    chunk loop, invalid bool/sequence-id ctor args, per-side
//    event pointer compared raw, null intelligence/event
//    derefs, no pool for allocating ctors); those families are
//    now one entry per case so a residual crash blocks only
//    its own symbols.
//
// NOT tested here (needs live CPed/CVehicle/entity/anim/audio/script
// state or the save work buffer): ProcessPed/ControlSubTask/
// Create{First,Next}SubTask/CreateSubTask bodies that drive a ped,
// Serialize/CreateTask (save buffer), StartAnim/IK paths, the bulk of
// Clone for tasks holding entity references or subtask trees, and
// MakeAbortable bodies that touch the ped/anim association beyond the
// fakeable subset above. Those stay `reversed` with this reason.
#include "../framework.h"

#include <initializer_list>
#include <limits>

namespace {

// ------------------------------------------------------------------
// generic buffer helpers
struct Buf {
    alignas(16) unsigned char b[0x400];
};
void fillPat(unsigned char* p, size_t n, unsigned seed) {
    for (size_t i = 0; i < n; ++i)
        p[i] = static_cast<unsigned char>(seed + i * 37 + (i >> 3));
}
void fillRand(dt::Ctx& c, unsigned char* p, size_t n) {
    for (size_t i = 0; i < n; ++i) p[i] = static_cast<unsigned char>(c.rng());
}
template <typename T> void put(unsigned char* p, size_t off, T v) {
    std::memcpy(p + off, &v, sizeof(T));
}
template <typename T> T get(const unsigned char* p, size_t off) {
    T v;
    std::memcpy(&v, p + off, sizeof(T));
    return v;
}
// Compare object bytes excluding the vtable pointer at +0x00.
void expectObj(dt::Ctx& c, const unsigned char* o, const unsigned char* r,
               size_t n, const char* what) {
    if (n > 8) c.expectMem(o + 8, r + 8, n - 8, what);
}
void expectBool(dt::Ctx& c, int o, int r, const char* what) {
    c.expectEq<int>(o, r, what);
}
struct Vec { float x, y, z; };
Vec rv(dt::Ctx& c, float lo, float hi) {
    return {c.frand(lo, hi), c.frand(lo, hi), c.frand(lo, hi)};
}
void* pedSentinel() {
    static unsigned char sentinel[16] = {};
    return sentinel;
}

// ------------------------------------------------------------------
// fake task / event objects with a recording vtable.
// Layout: vptr +0x00, m_pParent +0x08, subtask +0x10, type +0x18,
// simple +0x1C, cloneRet +0x20, abortRet +0x28.
struct Rec {
    int d0Calls = 0;
    void* d0Seq[16] = {};
    int cloneCalls = 0;
    int typeCalls = 0;
    int subCalls = 0;
    int stopCalls = 0;
    void* stopSeq[16] = {};
    const void* stopEvent = nullptr;
    int abortCalls = 0;
    void* abortThis = nullptr;
    void* abortPed = nullptr;
    int abortPrio = 0;
    const void* abortEvent = nullptr;
    int createNextCalls = 0;
    void* createNextPed = nullptr;
    void reset() { *this = Rec{}; }
};
Rec g_rec;

void fakeD1(void*) {}
void fakeD0(void* self) {
    if (g_rec.d0Calls < 16) g_rec.d0Seq[g_rec.d0Calls] = self;
    ++g_rec.d0Calls;
}
void* fakeClone(void* self) {
    ++g_rec.cloneCalls;
    return get<void*>(static_cast<unsigned char*>(self), 0x20);
}
void* fakeGetSubTask(void* self) {
    ++g_rec.subCalls;
    return get<void*>(static_cast<unsigned char*>(self), 0x10);
}
int fakeIsSimple(void* self) {
    return get<int>(static_cast<unsigned char*>(self), 0x1C);
}
int fakeGetTaskType(void* self) {
    ++g_rec.typeCalls;
    return get<int>(static_cast<unsigned char*>(self), 0x18);
}
void fakeStopTimer(void* self, const void* event) {
    if (g_rec.stopCalls < 16) g_rec.stopSeq[g_rec.stopCalls] = self;
    ++g_rec.stopCalls;
    g_rec.stopEvent = event;
}
int fakeMakeAbortable(void* self, void* ped, int prio, const void* event) {
    ++g_rec.abortCalls;
    g_rec.abortThis = self;
    g_rec.abortPed = ped;
    g_rec.abortPrio = prio;
    g_rec.abortEvent = event;
    return get<int>(static_cast<unsigned char*>(self), 0x28);
}
void* fakeCreateNext(void* self, void* ped) {
    ++g_rec.createNextCalls;
    g_rec.createNextPed = ped;
    return get<void*>(static_cast<unsigned char*>(self), 0x20);
}
int fakeEventType(void* self) {
    return get<int>(static_cast<unsigned char*>(self), 0x10);
}
int fakeEventPriority(void* self) {
    return get<int>(static_cast<unsigned char*>(self), 0x14);
}
// CTask vtable slots: 0 D1, 1 D0, 2 Clone, 3 GetSubTask, 4 IsSimple,
// 5 GetTaskType, 6 StopTimer, 7 MakeAbortable, 8 Serialize,
// 9 SetSubTask/ProcessPed, 10 CreateNextSubTask, 11 CreateFirstSubTask,
// 12 ControlSubTask. CEvent slot 2 is its type getter (also filled).
void* g_fakeVtable[16] = {
    reinterpret_cast<void*>(&fakeD1),          // 0
    reinterpret_cast<void*>(&fakeD0),          // 1
    reinterpret_cast<void*>(&fakeClone),       // 2 (event: type, see below)
    reinterpret_cast<void*>(&fakeGetSubTask),  // 3
    reinterpret_cast<void*>(&fakeIsSimple),    // 4
    reinterpret_cast<void*>(&fakeGetTaskType), // 5
    reinterpret_cast<void*>(&fakeStopTimer),   // 6
    reinterpret_cast<void*>(&fakeMakeAbortable), // 7
    reinterpret_cast<void*>(&fakeD1),          // 8
    reinterpret_cast<void*>(&fakeD1),          // 9
    reinterpret_cast<void*>(&fakeCreateNext),  // 10
    reinterpret_cast<void*>(&fakeCreateNext),  // 11
    reinterpret_cast<void*>(&fakeGetSubTask),  // 12
    reinterpret_cast<void*>(&fakeD1),
    reinterpret_cast<void*>(&fakeD1),
    reinterpret_cast<void*>(&fakeD1),
};
void* g_fakeEventVtable[8] = {
    reinterpret_cast<void*>(&fakeD1), reinterpret_cast<void*>(&fakeD0),
    reinterpret_cast<void*>(&fakeEventType), reinterpret_cast<void*>(&fakeD1),
    reinterpret_cast<void*>(&fakeD1), reinterpret_cast<void*>(&fakeD1),
    reinterpret_cast<void*>(&fakeD1), reinterpret_cast<void*>(&fakeD1),
};
// runMa variant: slot 3 is GetEventPriority (Choking/InAir/Climb/
// BeHit read it); the legacy table above keeps slot 3 inert so the
// already-passing anim driver keeps its exact inputs.
void* g_fakeEventVtablePrio[8] = {
    reinterpret_cast<void*>(&fakeD1), reinterpret_cast<void*>(&fakeD0),
    reinterpret_cast<void*>(&fakeEventType),
    reinterpret_cast<void*>(&fakeEventPriority),
    reinterpret_cast<void*>(&fakeD1), reinterpret_cast<void*>(&fakeD1),
    reinterpret_cast<void*>(&fakeD1), reinterpret_cast<void*>(&fakeD1),
};

struct FakeTask {
    alignas(16) unsigned char b[0x80];
    void init(int type = 0, void* sub = nullptr, int simple = 1,
              void* cloneRet = nullptr, int abortRet = 1) {
        std::memset(b, 0, sizeof b);
        put<void*>(b, 0x00, g_fakeVtable);
        put<void*>(b, 0x10, sub);
        put<int>(b, 0x18, type);
        put<int>(b, 0x1C, simple);
        put<void*>(b, 0x20, cloneRet);
        put<int>(b, 0x28, abortRet);
    }
    void* ptr() { return b; }
};
void expectRecEq(dt::Ctx& c, const Rec& o, const Rec& r, const char* what) {
    bool ok = o.d0Calls == r.d0Calls && o.cloneCalls == r.cloneCalls &&
              o.typeCalls == r.typeCalls && o.subCalls == r.subCalls &&
              o.stopCalls == r.stopCalls && o.stopEvent == r.stopEvent &&
              o.abortCalls == r.abortCalls && o.abortThis == r.abortThis &&
              // Twin ped buffers: addresses differ by design (r3
              // makeabortable_forward 448 fails); compare nullness.
              (o.abortPed == nullptr) == (r.abortPed == nullptr) &&
              o.abortPrio == r.abortPrio &&
              o.abortEvent == r.abortEvent &&
              o.createNextCalls == r.createNextCalls &&
              (o.createNextPed == nullptr) ==
                  (r.createNextPed == nullptr);
    for (int i = 0; i < 16 && ok; ++i)
        ok = o.d0Seq[i] == r.d0Seq[i] && o.stopSeq[i] == r.stopSeq[i];
    c.check(ok, what);
}

// ------------------------------------------------------------------
// fake CPool (layout: storage +0x00, flags +0x08, size +0x10,
// freeIndex +0x14, owns/deal bytes +0x18/+0x19).
struct Pool {
    void* storage;
    unsigned char* flags;
    int size;
    int freeIndex;
    unsigned char owns;
    unsigned char deal;
    unsigned char pad[6];
};
static_assert(sizeof(Pool) == 0x20, "pool layout");

struct FakePool {
    static constexpr int kMaxSlots = 16;
    static constexpr int kMaxStride = 0xA8;
    alignas(16) unsigned char storage[kMaxSlots * kMaxStride];
    unsigned char flags[64];
    Pool pool{};
    void** globalSlot = nullptr;
    void* saved = nullptr;
    int stride = 0;
    int n = 0;

    void reset(int stride_, int n_, int freeIndex,
               const unsigned char* flagInit, unsigned seed) {
        stride = stride_;
        n = n_;
        fillPat(storage, sizeof storage, seed);
        std::memset(flags, 0xEE, sizeof flags);
        if (flagInit) std::memcpy(flags, flagInit, n);
        pool.storage = storage;
        pool.flags = flags;
        pool.size = n;
        pool.freeIndex = freeIndex;
        pool.owns = 0x5A;
        pool.deal = 0xA5;
        std::memset(pool.pad, 0x3C, sizeof pool.pad);
    }
    bool install(dt::Ctx& c, const char* globalMangled, bool origSide) {
        globalSlot = origSide ? c.orig<void**>(globalMangled)
                              : c.rev<void**>(globalMangled);
        if (!globalSlot) {
            c.check(false, globalMangled);
            return false;
        }
        saved = *globalSlot;
        *globalSlot = &pool;
        return true;
    }
    void restore() {
        if (globalSlot) *globalSlot = saved;
        globalSlot = nullptr;
    }
    int indexOf(const void* p) const {
        if (!p) return -1;
        return static_cast<int>(
            (static_cast<const unsigned char*>(p) - storage) / stride);
    }
};
void expectPoolEq(dt::Ctx& c, const FakePool& o, const FakePool& r,
                  const char* what) {
    c.expectEq<int>(o.pool.freeIndex, r.pool.freeIndex, what);
    c.expectMem(o.flags, r.flags, 64, what);
}

// Resolve a data global on both sides (seeded state).
template <typename T>
bool dataPair(dt::Ctx& c, const char* mangled, T*& o, T*& r) {
    return c.pair<T*>(mangled, o, r);
}

const char* const kGetTaskTypeA[] = {
    "_ZNK26CTaskSimpleUninterruptable11GetTaskTypeEv",
    "_ZNK24CTaskSimpleCarDriveTimed11GetTaskTypeEv",
    "_ZNK23CTaskSimpleRunTimedAnim11GetTaskTypeEv",
    "_ZNK46CTaskComplexUseClosestFreeScriptedAttractorRun11GetTaskTypeEv",
    "_ZNK22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorXYOffsetE11GetTaskTypeEv",
    "_ZNK22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorFixedPosE11GetTaskTypeEv",
    "_ZNK29CTaskSimplePlayHandSignalAnim11GetTaskTypeEv",
    "_ZNK26CTaskSimpleFightingControl11GetTaskTypeEv",
    "_ZNK23CTaskSimpleThrowControl11GetTaskTypeEv",
    "_ZNK16CTaskSimpleBeHit11GetTaskTypeEv",
    "_ZNK30CTaskComplexKillPedOnFootMelee11GetTaskTypeEv",
    "_ZNK27CTaskComplexDestroyCarMelee11GetTaskTypeEv",
    "_ZNK30CTaskComplexKillPedGroupOnFoot11GetTaskTypeEv",
    "_ZNK20CTaskComplexSequence11GetTaskTypeEv",
    "_ZNK23CTaskSimpleTriggerEvent11GetTaskTypeEv",
    "_ZNK21CTaskSimpleStandStill11GetTaskTypeEv",
    "_ZNK14CTaskSimpleDie11GetTaskTypeEv",
    "_ZNK21CTaskSimpleDrownInCar11GetTaskTypeEv",
    "_ZNK18CTaskSimpleSitDown11GetTaskTypeEv",
    "_ZNK32CTaskComplexObserveTrafficLights11GetTaskTypeEv",
    "_ZNK23CTaskComplexHitResponse11GetTaskTypeEv",
    "_ZNK27CTaskComplexWaitAtAttractor11GetTaskTypeEv",
    "_ZNK21CTaskSimpleWaitForBus11GetTaskTypeEv",
    "_ZNK32CTaskComplexAttractorPartnerWait11GetTaskTypeEv",
    "_ZNK23CTaskSimplePlayerOnFire11GetTaskTypeEv",
    "_ZNK24CTaskSimpleTriggerLookAt11GetTaskTypeEv",
    "_ZNK22CTaskComplexUseGoggles11GetTaskTypeEv",
    "_ZNK28CTaskComplexUseScriptedBrain11GetTaskTypeEv",
    "_ZNK23CTaskComplexLeaveAnyCar11GetTaskTypeEv",
    "_ZNK29CTaskComplexOpenPassengerDoor11GetTaskTypeEv",
    "_ZNK35CTaskComplexEnterCarAsPassengerWait11GetTaskTypeEv",
    "_ZNK20CTaskComplexLeaveCar11GetTaskTypeEv",
    "_ZNK32CTaskComplexScreamInCarThenLeave11GetTaskTypeEv",
    "_ZNK27CTaskComplexCarDriveMission11GetTaskTypeEv",
    "_ZNK24CTaskComplexShuffleSeats11GetTaskTypeEv",
    "_ZNK33CTaskSimpleCarOpenDoorFromOutside11GetTaskTypeEv",
    "_ZNK34CTaskSimpleCarCloseDoorFromOutside11GetTaskTypeEv",
    "_ZNK37CTaskSimpleCarWaitForDoorNotToBeInUse11GetTaskTypeEv",
    "_ZNK20CTaskSimpleCarGetOut11GetTaskTypeEv",
    "_ZNK28CTaskSimpleCarSlowDragPedOut11GetTaskTypeEv",
    "_ZNK41CTaskComplexCarSlowBeDraggedOutAndStandUp11GetTaskTypeEv",
    "_ZNK33CTaskComplexGoToBoatSteeringWheel11GetTaskTypeEv",
    "_ZNK30CTaskSimpleWaitUntilPedIsInCar11GetTaskTypeEv",
    "_ZNK23CTaskComplexEvasiveStep11GetTaskTypeEv",
    "_ZNK25CTaskSimpleKillPedWithCar11GetTaskTypeEv",
    "_ZNK27CTaskComplexWalkRoundObject11GetTaskTypeEv",
    "_ZNK18CTaskSimpleGiveCPR11GetTaskTypeEv",
    "_ZNK26CTaskComplexDriveFireTruck11GetTaskTypeEv",
    "_ZNK18CTaskComplexWander11GetTaskTypeEv",
    "_ZNK27CTaskComplexSmartFleeEntity11GetTaskTypeEv",
    "_ZNK24CTaskComplexGangFollower11GetTaskTypeEv",
    "_ZNK18CTaskGangHasslePed11GetTaskTypeEv",
    "_ZNK23CTaskGoToVehicleAndLean11GetTaskTypeEv",
    "_ZNK29CTaskComplexProstituteSolicit11GetTaskTypeEv",
    "_ZNK20CTaskSimpleGoToPoint11GetTaskTypeEv",
    "_ZNK28CTaskComplexFollowPointRoute11GetTaskTypeEv",
    "_ZNK25CTaskComplexGoToAttractor11GetTaskTypeEv",
    "_ZNK27CTaskComplexGotoDoorAndOpen11GetTaskTypeEv",
    "_ZNK22CTaskInteriorBeInHouse11GetTaskTypeEv",
    "_ZNK21CTaskInteriorGoToInfo11GetTaskTypeEv",
    "_ZNK22CTaskInteriorSitAtDesk11GetTaskTypeEv",
    "_ZNK24CTaskComplexFallAndGetUp11GetTaskTypeEv",
    "_ZNK15CTaskSimpleLand11GetTaskTypeEv",
    "_ZNK16CTaskSimpleClimb11GetTaskTypeEv",
    "_ZNK23CTaskComplexPartnerDeal11GetTaskTypeEv",
    "_ZNK24CTaskComplexPartnerShove11GetTaskTypeEv",
    "_ZNK23CTaskSimplePlayerOnFoot11GetTaskTypeEv",
    "_ZNK25CTaskComplexPolicePursuit11GetTaskTypeEv",
    "_ZNK17CTaskSimpleFacial11GetTaskTypeEv",
    "_ZNK26CTaskComplexGoPickUpEntity11GetTaskTypeEv",
    "_ZNK24CTaskSimplePutDownEntity11GetTaskTypeEv",
    "_ZNK30CTaskComplexFollowPedFootsteps11GetTaskTypeEv",
    "_ZNK25CTaskComplexWaitForBackup11GetTaskTypeEv",
};
constexpr int kNumGetTaskTypeA = 73;
const char* const kGetTaskTypeB[] = {
    "_ZNK22CTaskSimpleFinishBrain11GetTaskTypeEv",
    "_ZNK16CTaskSimplePause11GetTaskTypeEv",
    "_ZNK22CTaskComplexSeekEntityI41CEntitySeekPosCalculatorRadiusAngleOffsetE11GetTaskTypeEv",
    "_ZNK49CTaskComplexUseClosestFreeScriptedAttractorSprint11GetTaskTypeEv",
    "_ZNK22CTaskComplexSeekEntityI37CEntitySeekPosCalculatorEntitySurfaceE11GetTaskTypeEv",
    "_ZNK15CTaskSimpleNone11GetTaskTypeEv",
    "_ZNK30CTaskComplexPlayHandSignalAnim11GetTaskTypeEv",
    "_ZNK17CTaskSimpleUseGun11GetTaskTypeEv",
    "_ZNK27CTaskSimpleBeKickedOnGround11GetTaskTypeEv",
    "_ZNK25CTaskComplexReactToAttack11GetTaskTypeEv",
    "_ZNK30CTaskComplexKillPedOnFootArmed11GetTaskTypeEv",
    "_ZNK27CTaskComplexDestroyCarArmed11GetTaskTypeEv",
    "_ZNK22CTaskSimpleStealthKill11GetTaskTypeEv",
    "_ZNK22CTaskSimpleOnEscalator11GetTaskTypeEv",
    "_ZNK18CTaskSimpleIKChain11GetTaskTypeEv",
    "_ZNK29CTaskSimpleSetStayInSamePlace11GetTaskTypeEv",
    "_ZNK19CTaskSimpleDieInCar11GetTaskTypeEv",
    "_ZNK15CTaskComplexDie11GetTaskTypeEv",
    "_ZNK18CTaskSimpleSitIdle11GetTaskTypeEv",
    "_ZNK49CTaskComplexObserveTrafficLightsAndAchieveHeading11GetTaskTypeEv",
    "_ZNK28CTaskComplexHitByGunResponse11GetTaskTypeEv",
    "_ZNK24CTaskComplexUseAttractor11GetTaskTypeEv",
    "_ZNK23CTaskSimpleWaitForPizza11GetTaskTypeEv",
    "_ZNK31CTaskComplexUseAttractorPartner11GetTaskTypeEv",
    "_ZNK20CTaskSimpleIKManager11GetTaskTypeEv",
    "_ZNK22CTaskSimpleClearLookAt11GetTaskTypeEv",
    "_ZNK19CTaskComplexInWater11GetTaskTypeEv",
    "_ZNK28CTaskComplexUseEffectRunning11GetTaskTypeEv",
    "_ZNK28CTaskComplexEnterCarAsDriver11GetTaskTypeEv",
    "_ZNK26CTaskComplexDragPedFromCar11GetTaskTypeEv",
    "_ZNK35CTaskComplexLeaveCarAsPassengerWait11GetTaskTypeEv",
    "_ZNK21CTaskComplexLeaveBoat11GetTaskTypeEv",
    "_ZNK19CTaskSimpleCarDrive11GetTaskTypeEv",
    "_ZNK24CTaskComplexDriveToPoint11GetTaskTypeEv",
    "_ZNK27CTaskSimpleCarSetTempAction11GetTaskTypeEv",
    "_ZNK39CTaskSimpleCarOpenLockedDoorFromOutside11GetTaskTypeEv",
    "_ZNK19CTaskSimpleCarGetIn11GetTaskTypeEv",
    "_ZNK48CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUse11GetTaskTypeEv",
    "_ZNK21CTaskSimpleCarJumpOut11GetTaskTypeEv",
    "_ZNK30CTaskSimpleCarSlowBeDraggedOut11GetTaskTypeEv",
    "_ZNK21CTaskSimpleBikeJacked11GetTaskTypeEv",
    "_ZNK25CTaskComplexGetOnBoatSeat11GetTaskTypeEv",
    "_ZNK42CTaskComplexDiveFromAttachedEntityAndGetUp11GetTaskTypeEv",
    "_ZNK22CTaskSimpleEvasiveDive11GetTaskTypeEv",
    "_ZNK25CTaskSimpleHurtPedWithCar11GetTaskTypeEv",
    "_ZNK27CTaskComplexMoveBackAndJump11GetTaskTypeEv",
    "_ZNK25CTaskComplexTreatAccident11GetTaskTypeEv",
    "_ZNK23CTaskComplexUseSwatRope11GetTaskTypeEv",
    "_ZNK21CTaskComplexFleePoint11GetTaskTypeEv",
    "_ZNK24CTaskComplexFleeShooting11GetTaskTypeEv",
    "_ZNK24CTaskSimpleGoToPointFine11GetTaskTypeEv",
    "_ZNK22CTaskComplexStareAtPed11GetTaskTypeEv",
    "_ZNK18CTaskLeanOnVehicle11GetTaskTypeEv",
    "_ZNK34CTaskComplexGoToPointAndStandStill11GetTaskTypeEv",
    "_ZNK25CTaskSimpleAchieveHeading11GetTaskTypeEv",
    "_ZNK27CTaskComplexFollowNodeRoute11GetTaskTypeEv",
    "_ZNK29CTaskComplexGoToPointAnyMeans11GetTaskTypeEv",
    "_ZNK23CTaskSimpleSlideToCoord11GetTaskTypeEv",
    "_ZNK23CTaskInteriorBeInOffice11GetTaskTypeEv",
    "_ZNK20CTaskInteriorUseInfo11GetTaskTypeEv",
    "_ZNK16CTaskSimpleGetUp11GetTaskTypeEv",
    "_ZNK27CTaskComplexFallAndStayDown11GetTaskTypeEv",
    "_ZNK23CTaskComplexFallToDeath11GetTaskTypeEv",
    "_ZNK18CTaskSimpleJetPack11GetTaskTypeEv",
    "_ZNK24CTaskComplexPartnerGreet11GetTaskTypeEv",
    "_ZNK28CTaskComplexWalkAlongsidePed11GetTaskTypeEv",
    "_ZNK15CTaskSimpleSwim11GetTaskTypeEv",
    "_ZNK24CTaskComplexKillCriminal11GetTaskTypeEv",
    "_ZNK18CTaskComplexFacial11GetTaskTypeEv",
    "_ZNK15CTaskSimpleDuck11GetTaskTypeEv",
    "_ZNK35CTaskComplexFollowLeaderInFormation11GetTaskTypeEv",
    "_ZNK30CTaskComplexSeekEntityAnyMeansI32CEntitySeekPosCalculatorXYOffsetE11GetTaskTypeEv",
    "_ZNK27CTaskComplexExtinguishFires11GetTaskTypeEv",
};
constexpr int kNumGetTaskTypeB = 73;
const char* const kGetTaskTypeC[] = {
    "_ZNK17CTaskComplexClimb11GetTaskTypeEv",
    "_ZNK14CTaskSimpleSay11GetTaskTypeEv",
    "_ZNK17CTaskComplexBeCop11GetTaskTypeEv",
    "_ZNK34CTaskComplexCarDriveMissionKillPed11GetTaskTypeEv",
    "_ZNK22CTaskComplexSeekEntityI33CEntitySeekPosCalculatorVehicleIdE11GetTaskTypeEv",
    "_ZNK23CTaskSimpleRunNamedAnim11GetTaskTypeEv",
    "_ZNK39CTaskSimpleSetCharIgnoreWeaponRangeFlag11GetTaskTypeEv",
    "_ZNK21CTaskSimpleGunControl11GetTaskTypeEv",
    "_ZNK27CTaskSimpleBeHitWhileMoving11GetTaskTypeEv",
    "_ZNK25CTaskComplexKillPedOnFoot11GetTaskTypeEv",
    "_ZNK22CTaskSimpleGangDriveBy11GetTaskTypeEv",
    "_ZNK20CTaskComplexRoadRage11GetTaskTypeEv",
    "_ZNK27CTaskComplexKillPedFromBoat11GetTaskTypeEv",
    "_ZNK19CTaskComplexBeStill11GetTaskTypeEv",
    "_ZNK31CTaskSimpleSetCharDecisionMaker11GetTaskTypeEv",
    "_ZNK34CTaskSimpleSetKindaStayInSamePlace11GetTaskTypeEv",
    "_ZNK20CTaskComplexDieInCar11GetTaskTypeEv",
    "_ZNK15CTaskSimpleDead11GetTaskTypeEv",
    "_ZNK18CTaskSimpleStandUp11GetTaskTypeEv",
    "_ZNK42CTaskComplexCrossRoadLookAndAchieveHeading11GetTaskTypeEv",
    "_ZNK20CTaskComplexSunbathe11GetTaskTypeEv",
    "_ZNK29CTaskComplexWaitForDryWeather11GetTaskTypeEv",
    "_ZNK21CTaskComplexBeInGroup11GetTaskTypeEv",
    "_ZNK32CTaskComplexUseScriptedAttractor11GetTaskTypeEv",
    "_ZNK19CTaskSimpleIKLookAt11GetTaskTypeEv",
    "_ZNK43CTaskComplexUseClosestFreeScriptedAttractor11GetTaskTypeEv",
    "_ZNK23CTaskComplexUseSequence11GetTaskTypeEv",
    "_ZNK30CTaskComplexUseEffectSprinting11GetTaskTypeEv",
    "_ZNK31CTaskComplexEnterCarAsPassenger11GetTaskTypeEv",
    "_ZNK33CTaskComplexEnterCarAsDriverTimed11GetTaskTypeEv",
    "_ZNK29CTaskComplexEnterBoatAsDriver11GetTaskTypeEv",
    "_ZNK29CTaskComplexLeaveCarAndWander11GetTaskTypeEv",
    "_ZNK20CTaskComplexCarDrive11GetTaskTypeEv",
    "_ZNK27CTaskComplexDrivePointRoute11GetTaskTypeEv",
    "_ZNK36CTaskComplexGoToCarDoorAndStandStill11GetTaskTypeEv",
    "_ZNK21CTaskSimplePickUpBike11GetTaskTypeEv",
    "_ZNK21CTaskSimpleCarShuffle11GetTaskTypeEv",
    "_ZNK33CTaskSimpleCarSetPedInAsPassenger11GetTaskTypeEv",
    "_ZNK25CTaskSimpleCarForcePedOut11GetTaskTypeEv",
    "_ZNK34CTaskSimpleCarSetPedSlowDraggedOut11GetTaskTypeEv",
    "_ZNK21CTaskSimpleCarFallOut11GetTaskTypeEv",
    "_ZNK28CTaskSimpleCreateCarAndGetIn11GetTaskTypeEv",
    "_ZNK18CTaskSimpleHitHead11GetTaskTypeEv",
    "_ZNK31CTaskComplexEvasiveDiveAndGetUp11GetTaskTypeEv",
    "_ZNK24CTaskComplexWalkRoundCar11GetTaskTypeEv",
    "_ZNK24CTaskComplexEvasiveCower11GetTaskTypeEv",
    "_ZNK32CTaskComplexMedicTreatInjuredPed11GetTaskTypeEv",
    "_ZNK26CTaskComplexUseWaterCannon11GetTaskTypeEv",
    "_ZNK22CTaskComplexFleeEntity11GetTaskTypeEv",
    "_ZNK24CTaskComplexFleeAnyMeans11GetTaskTypeEv",
    "_ZNK23CTaskComplexTrackEntity11GetTaskTypeEv",
    "_ZNK23CTaskSimpleDoHandSignal11GetTaskTypeEv",
    "_ZNK22CTaskComplexPassObject11GetTaskTypeEv",
    "_ZNK24CTaskComplexUseEntryExit11GetTaskTypeEv",
    "_ZNK27CTaskComplexGoToPointAiming11GetTaskTypeEv",
    "_ZNK39CTaskComplexAvoidOtherPedWhileWandering11GetTaskTypeEv",
    "_ZNK35CTaskComplexTurnToFaceEntityOrCoord11GetTaskTypeEv",
    "_ZNK34CTaskComplexInvestigateDisturbance11GetTaskTypeEv",
    "_ZNK21CTaskInteriorBeInShop11GetTaskTypeEv",
    "_ZNK23CTaskInteriorSitInChair11GetTaskTypeEv",
    "_ZNK30CTaskComplexGetUpAndStandStill11GetTaskTypeEv",
    "_ZNK24CTaskComplexInAirAndLand11GetTaskTypeEv",
    "_ZNK15CTaskSimpleJump11GetTaskTypeEv",
    "_ZNK22CTaskComplexStuckInAir11GetTaskTypeEv",
    "_ZNK23CTaskComplexPartnerChat11GetTaskTypeEv",
    "_ZNK22CTaskComplexWaitForPed11GetTaskTypeEv",
    "_ZNK20CTaskSimpleArrestPed11GetTaskTypeEv",
    "_ZNK20CTaskComplexCopInCar11GetTaskTypeEv",
    "_ZNK35CTaskSimpleAffectSecondaryBehaviour11GetTaskTypeEv",
    "_ZNK33CTaskSimpleDuckWhileShotsWhizzing11GetTaskTypeEv",
    "_ZNK32CTaskComplexFollowLeaderAnyMeans11GetTaskTypeEv",
    "_ZNK30CTaskComplexInvestigateDeadPed11GetTaskTypeEv",
};
constexpr int kNumGetTaskTypeC = 72;
const char* const kGetTaskTypeD[] = {
    "_ZNK22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorStandardE11GetTaskTypeEv",
    "_ZNK18CTaskSimpleRunAnim11GetTaskTypeEv",
    "_ZNK36CTaskComplexCarDriveMissionFleeScene11GetTaskTypeEv",
    "_ZNK22CTaskComplexSeekEntityI24CEntitySeekPosCalculatorE11GetTaskTypeEv",
    "_ZNK22CTaskComplexSeekEntityI31CEntitySeekPosCalculatorDrivingE11GetTaskTypeEv",
    "_ZNK30CTaskSimpleRunAnimLoopedMiddle11GetTaskTypeEv",
    "_ZNK16CTaskSimpleFight11GetTaskTypeEv",
    "_ZNK26CTaskSimpleThrowProjectile11GetTaskTypeEv",
    "_ZNK18CTaskSimpleChoking11GetTaskTypeEv",
    "_ZNK32CTaskComplexKillPedOnFootStealth11GetTaskTypeEv",
    "_ZNK22CTaskComplexDestroyCar11GetTaskTypeEv",
    "_ZNK26CTaskComplexKillAllThreats11GetTaskTypeEv",
    "_ZNK36CTaskComplexSeekCoverUntilTargetDead11GetTaskTypeEv",
    "_ZNK33CTaskSimpleTogglePedThreatScanner11GetTaskTypeEv",
    "_ZNK40CTaskSimpleWaitUntilLeaderAreaCodesMatch11GetTaskTypeEv",
    "_ZNK21CTaskSimpleDuckToggle11GetTaskTypeEv",
    "_ZNK16CTaskSimpleDrown11GetTaskTypeEv",
    "_ZNK16CTaskSimpleTired11GetTaskTypeEv",
    "_ZNK38CTaskComplexSitDownThenIdleThenStandUp11GetTaskTypeEv",
    "_ZNK18CTaskSimpleTurn18011GetTaskTypeEv",
    "_ZNK21CTaskComplexUseEffect11GetTaskTypeEv",
    "_ZNK22CTaskComplexWaitForBus11GetTaskTypeEv",
    "_ZNK30CTaskComplexUsePairedAttractor11GetTaskTypeEv",
    "_ZNK18CTaskComplexOnFire11GetTaskTypeEv",
    "_ZNK21CTaskSimpleIKPointArm11GetTaskTypeEv",
    "_ZNK26CTaskComplexUseMobilePhone11GetTaskTypeEv",
    "_ZNK34CTaskSimpleWaitUntilAreaCodesMatch11GetTaskTypeEv",
    "_ZNK26CTaskComplexLeaveCarAndDie11GetTaskTypeEv",
    "_ZNK26CTaskComplexOpenDriverDoor11GetTaskTypeEv",
    "_ZNK36CTaskComplexEnterCarAsPassengerTimed11GetTaskTypeEv",
    "_ZNK20CTaskComplexStealCar11GetTaskTypeEv",
    "_ZNK27CTaskComplexLeaveCarAndFlee11GetTaskTypeEv",
    "_ZNK26CTaskComplexCarDriveWander11GetTaskTypeEv",
    "_ZNK31CTaskComplexEnterAnyCarAsDriver11GetTaskTypeEv",
    "_ZNK19CTaskSimpleCarAlign11GetTaskTypeEv",
    "_ZNK33CTaskSimpleCarCloseDoorFromInside11GetTaskTypeEv",
    "_ZNK28CTaskSimpleCarWaitToSlowDown11GetTaskTypeEv",
    "_ZNK30CTaskSimpleCarSetPedInAsDriver11GetTaskTypeEv",
    "_ZNK23CTaskSimpleCarSetPedOut11GetTaskTypeEv",
    "_ZNK31CTaskComplexCarSlowBeDraggedOut11GetTaskTypeEv",
    "_ZNK29CTaskSimpleSetPedAsAutoDriver11GetTaskTypeEv",
    "_ZNK31CTaskSimpleWaitUntilPedIsOutCar11GetTaskTypeEv",
    "_ZNK22CTaskSimpleEvasiveStep11GetTaskTypeEv",
    "_ZNK25CTaskComplexHitPedWithCar11GetTaskTypeEv",
    "_ZNK36CTaskComplexWalkRoundBuildingAttempt11GetTaskTypeEv",
    "_ZNK25CTaskComplexWalkRoundFire11GetTaskTypeEv",
    "_ZNK26CTaskComplexPresentIDToCop11GetTaskTypeEv",
    "_ZNK32CTaskComplexExtinguishFireOnFoot11GetTaskTypeEv",
    "_ZNK26CTaskComplexSmartFleePoint11GetTaskTypeEv",
    "_ZNK22CTaskComplexGangLeader11GetTaskTypeEv",
    "_ZNK22CTaskGangHassleVehicle11GetTaskTypeEv",
    "_ZNK23CTaskComplexSignalAtPed11GetTaskTypeEv",
    "_ZNK27CTaskComplexGangJoinRespond11GetTaskTypeEv",
    "_ZNK35CTaskComplexFollowNodeRouteShooting11GetTaskTypeEv",
    "_ZNK51CTaskComplexGoToPointAndStandStillAndAchieveHeading11GetTaskTypeEv",
    "_ZNK23CTaskComplexAvoidEntity11GetTaskTypeEv",
    "_ZNK29CTaskComplexFollowPatrolRoute11GetTaskTypeEv",
    "_ZNK29CTaskComplexGoToPointShooting11GetTaskTypeEv",
    "_ZNK23CTaskInteriorShopKeeper11GetTaskTypeEv",
    "_ZNK21CTaskInteriorLieInBed11GetTaskTypeEv",
    "_ZNK15CTaskSimpleFall11GetTaskTypeEv",
    "_ZNK16CTaskSimpleInAir11GetTaskTypeEv",
    "_ZNK16CTaskComplexJump11GetTaskTypeEv",
    "_ZNK19CTaskComplexPartner11GetTaskTypeEv",
    "_ZNK16CTaskComplexChat11GetTaskTypeEv",
    "_ZNK22CTaskComplexBeInCouple11GetTaskTypeEv",
    "_ZNK21CTaskComplexArrestPed11GetTaskTypeEv",
    "_ZNK20CTaskSimpleShakeFist11GetTaskTypeEv",
    "_ZNK21CTaskSimpleHoldEntity11GetTaskTypeEv",
    "_ZNK23CTaskSimplePickUpEntity11GetTaskTypeEv",
    "_ZNK28CTaskComplexSeekEntityAiming11GetTaskTypeEv",
    "_ZNK29CTaskComplexReactToGunAimedAt11GetTaskTypeEv",
};
constexpr int kNumGetTaskTypeD = 72;
const char* const kIsInterruptable[] = {
    "_ZNK16CTaskSimpleCower15IsInterruptableEPK4CPed",
    "_ZNK18CTaskSimpleHandsUp15IsInterruptableEPK4CPed",
    "_ZNK17CTaskSimpleUseAtm15IsInterruptableEPK4CPed",
    "_ZNK22CTaskSimpleScratchHead15IsInterruptableEPK4CPed",
    "_ZNK20CTaskSimpleLookAbout15IsInterruptableEPK4CPed",
    "_ZNK19CTaskSimpleHailTaxi15IsInterruptableEPK4CPed",
    "_ZNK27CTaskSimpleHailTaxiAndPause15IsInterruptableEPK4CPed",
    "_ZNK22CTaskSimpleHitFromBack15IsInterruptableEPK4CPed",
    "_ZNK23CTaskSimpleHitFromFront15IsInterruptableEPK4CPed",
    "_ZNK22CTaskSimpleHitFromLeft15IsInterruptableEPK4CPed",
    "_ZNK23CTaskSimpleHitFromRight15IsInterruptableEPK4CPed",
    "_ZNK27CTaskSimpleHitByGunFromRear15IsInterruptableEPK4CPed",
    "_ZNK28CTaskSimpleHitByGunFromFront15IsInterruptableEPK4CPed",
    "_ZNK27CTaskSimpleHitByGunFromLeft15IsInterruptableEPK4CPed",
    "_ZNK28CTaskSimpleHitByGunFromRight15IsInterruptableEPK4CPed",
    "_ZNK18CTaskSimpleHitWall15IsInterruptableEPK4CPed",
    "_ZNK24CTaskSimpleHitFromBehind15IsInterruptableEPK4CPed",
    "_ZNK15CTaskSimpleChat15IsInterruptableEPK4CPed",
    "_ZNK19CTaskSimpleDetonate15IsInterruptableEPK4CPed",
    "_ZNK17CTaskSimpleAbseil15IsInterruptableEPK4CPed",
    "_ZNK23CTaskComplexUseSwatRope15IsInterruptableEPK4CPed",
};
constexpr int kNumIsInterruptable = 21;
const char* const kGetWanderType[] = {
    "_ZNK21CTaskComplexWanderCop13GetWanderTypeEv",
    "_ZNK23CTaskComplexWanderMedic13GetWanderTypeEv",
    "_ZNK22CTaskComplexWanderFlee13GetWanderTypeEv",
    "_ZNK26CTaskComplexWanderStandard13GetWanderTypeEv",
    "_ZNK26CTaskComplexWanderCriminal13GetWanderTypeEv",
    "_ZNK28CTaskComplexWanderProstitute13GetWanderTypeEv",
    "_ZNK22CTaskComplexWanderGang13GetWanderTypeEv",
    "_ZNK21CTaskInteriorBeInShop13GetWanderTypeEv",
};
constexpr int kNumGetWanderType = 8;
const char* const kGetType[] = {
    "_ZNK21CTaskAllocatorRetreat7GetTypeEv",
    "_ZNK33CTaskAllocatorPlayerCommandAttack7GetTypeEv",
    "_ZNK34CTaskAllocatorPlayerCommandRetreat7GetTypeEv",
    "_ZNK41CTaskAllocatorKillThreatsBasicRandomGroup7GetTypeEv",
    "_ZNK24CTaskAllocatorKillOnFoot7GetTypeEv",
    "_ZNK20CTaskAllocatorAttack7GetTypeEv",
    "_ZNK30CTaskAllocatorKillThreatsBasic7GetTypeEv",
    "_ZNK32CTaskAllocatorKillThreatsDriveby7GetTypeEv",
};
constexpr int kNumGetType = 8;
const char* const kProcessPedConst[] = {
    "_ZN26CTaskSimpleUninterruptable10ProcessPedEP4CPed",
    "_ZN15CTaskSimpleNone10ProcessPedEP4CPed",
};
constexpr int kNumProcessPedConst = 2;
const char* const kCreateNextNull[] = {
    "_ZN30CTaskComplexPlayHandSignalAnim17CreateNextSubTaskEP4CPed",
    "_ZN23CTaskComplexHitResponse17CreateNextSubTaskEP4CPed",
    "_ZN28CTaskComplexHitByGunResponse17CreateNextSubTaskEP4CPed",
    "_ZN27CTaskComplexWaitAtAttractor17CreateNextSubTaskEP4CPed",
    "_ZN32CTaskComplexAttractorPartnerWait17CreateNextSubTaskEP4CPed",
    "_ZN31CTaskComplexUseAttractorPartner17CreateNextSubTaskEP4CPed",
    "_ZN32CTaskComplexUseScriptedAttractor17CreateNextSubTaskEP4CPed",
    "_ZN43CTaskComplexUseClosestFreeScriptedAttractor17CreateNextSubTaskEP4CPed",
    "_ZN33CTaskComplexEnterCarAsDriverTimed17CreateNextSubTaskEP4CPed",
    "_ZN36CTaskComplexEnterCarAsPassengerTimed17CreateNextSubTaskEP4CPed",
    "_ZN21CTaskComplexLeaveBoat17CreateNextSubTaskEP4CPed",
    "_ZN23CTaskComplexLeaveAnyCar17CreateNextSubTaskEP4CPed",
    "_ZN31CTaskComplexEnterAnyCarAsDriver17CreateNextSubTaskEP4CPed",
    "_ZN25CTaskComplexGetOnBoatSeat17CreateNextSubTaskEP4CPed",
    "_ZN25CTaskComplexWalkRoundFire17CreateNextSubTaskEP4CPed",
    "_ZN35CTaskComplexTurnToFaceEntityOrCoord17CreateNextSubTaskEP4CPed",
    "_ZN16CTaskComplexChat17CreateNextSubTaskEP4CPed",
    "_ZN22CTaskComplexWaitForPed17CreateNextSubTaskEP4CPed",
    "_ZN25CTaskComplexPolicePursuit17CreateNextSubTaskEP4CPed",
    "_ZN30CTaskComplexSeekEntityAnyMeansI32CEntitySeekPosCalculatorXYOffsetE17CreateNextSubTaskEP4CPed",
};
constexpr int kNumCreateNextNull = 20;
const char* const kControlSub[] = {
    "_ZN26CTaskComplexKillAllThreats14ControlSubTaskEP4CPed",
    "_ZN30CTaskComplexKillPedGroupOnFoot14ControlSubTaskEP4CPed",
    "_ZN19CTaskComplexBeStill14ControlSubTaskEP4CPed",
    "_ZN15CTaskComplexDie14ControlSubTaskEP4CPed",
    "_ZN49CTaskComplexObserveTrafficLightsAndAchieveHeading14ControlSubTaskEP4CPed",
    "_ZN42CTaskComplexCrossRoadLookAndAchieveHeading14ControlSubTaskEP4CPed",
    "_ZN23CTaskComplexHitResponse14ControlSubTaskEP4CPed",
    "_ZN28CTaskComplexHitByGunResponse14ControlSubTaskEP4CPed",
    "_ZN27CTaskComplexWaitAtAttractor14ControlSubTaskEP4CPed",
    "_ZN29CTaskComplexWaitForDryWeather14ControlSubTaskEP4CPed",
    "_ZN22CTaskComplexWaitForBus14ControlSubTaskEP4CPed",
    "_ZN20CTaskComplexSequence14ControlSubTaskEP4CPed",
    "_ZN32CTaskComplexAttractorPartnerWait14ControlSubTaskEP4CPed",
    "_ZN31CTaskComplexUseAttractorPartner14ControlSubTaskEP4CPed",
    "_ZN32CTaskComplexUseScriptedAttractor14ControlSubTaskEP4CPed",
    "_ZN43CTaskComplexUseClosestFreeScriptedAttractor14ControlSubTaskEP4CPed",
    "_ZN19CTaskComplexInWater14ControlSubTaskEP4CPed",
    "_ZN23CTaskComplexUseSequence14ControlSubTaskEP4CPed",
    "_ZN29CTaskComplexEnterBoatAsDriver14ControlSubTaskEP4CPed",
    "_ZN21CTaskComplexLeaveBoat14ControlSubTaskEP4CPed",
    "_ZN23CTaskComplexLeaveAnyCar14ControlSubTaskEP4CPed",
    "_ZN29CTaskComplexLeaveCarAndWander14ControlSubTaskEP4CPed",
    "_ZN27CTaskComplexLeaveCarAndFlee14ControlSubTaskEP4CPed",
    "_ZN27CTaskComplexDrivePointRoute14ControlSubTaskEP4CPed",
    "_ZN31CTaskComplexEnterAnyCarAsDriver14ControlSubTaskEP4CPed",
    "_ZN31CTaskComplexCarSlowBeDraggedOut14ControlSubTaskEP4CPed",
    "_ZN41CTaskComplexCarSlowBeDraggedOutAndStandUp14ControlSubTaskEP4CPed",
    "_ZN25CTaskComplexGetOnBoatSeat14ControlSubTaskEP4CPed",
    "_ZN23CTaskComplexEvasiveStep14ControlSubTaskEP4CPed",
    "_ZN31CTaskComplexEvasiveDiveAndGetUp14ControlSubTaskEP4CPed",
    "_ZN25CTaskComplexHitPedWithCar14ControlSubTaskEP4CPed",
    "_ZN27CTaskComplexMoveBackAndJump14ControlSubTaskEP4CPed",
    "_ZN24CTaskComplexEvasiveCower14ControlSubTaskEP4CPed",
    "_ZN42CTaskComplexDiveFromAttachedEntityAndGetUp14ControlSubTaskEP4CPed",
    "_ZN25CTaskComplexTreatAccident14ControlSubTaskEP4CPed",
    "_ZN32CTaskComplexExtinguishFireOnFoot14ControlSubTaskEP4CPed",
    "_ZN25CTaskComplexGoToAttractor14ControlSubTaskEP4CPed",
    "_ZN24CTaskComplexUseEntryExit14ControlSubTaskEP4CPed",
    "_ZN34CTaskComplexInvestigateDisturbance14ControlSubTaskEP4CPed",
    "_ZN22CTaskInteriorBeInHouse14ControlSubTaskEP4CPed",
    "_ZN23CTaskInteriorBeInOffice14ControlSubTaskEP4CPed",
    "_ZN30CTaskComplexGetUpAndStandStill14ControlSubTaskEP4CPed",
    "_ZN24CTaskComplexFallAndGetUp14ControlSubTaskEP4CPed",
    "_ZN27CTaskComplexFallAndStayDown14ControlSubTaskEP4CPed",
    "_ZN16CTaskComplexJump14ControlSubTaskEP4CPed",
    "_ZN25CTaskComplexWaitForBackup14ControlSubTaskEP4CPed",
};
constexpr int kNumControlSub = 46;
const char* const kCreateFirstVSlot[] = {
    "_ZN32CTaskComplexObserveTrafficLights18CreateFirstSubTaskEP4CPed",
    "_ZN22CTaskComplexGangLeader18CreateFirstSubTaskEP4CPed",
    "_ZN22CTaskComplexBeInCouple18CreateFirstSubTaskEP4CPed",
};
constexpr int kNumCreateFirstVSlot = 3;
const char* const kMakeAbortableConst[] = {
    "_ZN26CTaskSimpleUninterruptable13MakeAbortableEP4CPediPK6CEvent",
    "_ZN15CTaskSimpleNone13MakeAbortableEP4CPediPK6CEvent",
    "_ZN14CTaskSimpleSay13MakeAbortableEP4CPediPK6CEvent",
    "_ZN39CTaskSimpleSetCharIgnoreWeaponRangeFlag13MakeAbortableEP4CPediPK6CEvent",
    "_ZN32CTaskComplexObserveTrafficLights13MakeAbortableEP4CPediPK6CEvent",
    "_ZN24CTaskSimpleTriggerLookAt13MakeAbortableEP4CPediPK6CEvent",
    "_ZN22CTaskSimpleClearLookAt13MakeAbortableEP4CPediPK6CEvent",
    "_ZN33CTaskSimpleTogglePedThreatScanner13MakeAbortableEP4CPediPK6CEvent",
    "_ZN23CTaskSimpleTriggerEvent13MakeAbortableEP4CPediPK6CEvent",
    "_ZN31CTaskSimpleSetCharDecisionMaker13MakeAbortableEP4CPediPK6CEvent",
    "_ZN29CTaskSimpleSetStayInSamePlace13MakeAbortableEP4CPediPK6CEvent",
    "_ZN34CTaskSimpleSetKindaStayInSamePlace13MakeAbortableEP4CPediPK6CEvent",
    "_ZN21CTaskSimpleDuckToggle13MakeAbortableEP4CPediPK6CEvent",
    "_ZN21CTaskSimpleDrownInCar13MakeAbortableEP4CPediPK6CEvent",
    "_ZN15CTaskSimpleDead13MakeAbortableEP4CPediPK6CEvent",
    "_ZN18CTaskSimpleTurn18013MakeAbortableEP4CPediPK6CEvent",
    "_ZN21CTaskSimpleWaitForBus13MakeAbortableEP4CPediPK6CEvent",
    "_ZN23CTaskSimpleWaitForPizza13MakeAbortableEP4CPediPK6CEvent",
    "_ZN23CTaskSimplePlayerOnFire13MakeAbortableEP4CPediPK6CEvent",
    "_ZN34CTaskSimpleWaitUntilAreaCodesMatch13MakeAbortableEP4CPediPK6CEvent",
    "_ZN37CTaskSimpleCarWaitForDoorNotToBeInUse13MakeAbortableEP4CPediPK6CEvent",
    "_ZN48CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUse13MakeAbortableEP4CPediPK6CEvent",
    "_ZN33CTaskSimpleCarSetPedInAsPassenger13MakeAbortableEP4CPediPK6CEvent",
    "_ZN30CTaskSimpleCarSetPedInAsDriver13MakeAbortableEP4CPediPK6CEvent",
    "_ZN25CTaskSimpleCarForcePedOut13MakeAbortableEP4CPediPK6CEvent",
    "_ZN23CTaskSimpleCarSetPedOut13MakeAbortableEP4CPediPK6CEvent",
    "_ZN34CTaskSimpleCarSetPedSlowDraggedOut13MakeAbortableEP4CPediPK6CEvent",
    "_ZN29CTaskSimpleSetPedAsAutoDriver13MakeAbortableEP4CPediPK6CEvent",
    "_ZN28CTaskSimpleCreateCarAndGetIn13MakeAbortableEP4CPediPK6CEvent",
    "_ZN31CTaskSimpleWaitUntilPedIsOutCar13MakeAbortableEP4CPediPK6CEvent",
    "_ZN30CTaskSimpleWaitUntilPedIsInCar13MakeAbortableEP4CPediPK6CEvent",
    "_ZN25CTaskSimpleKillPedWithCar13MakeAbortableEP4CPediPK6CEvent",
    "_ZN25CTaskSimpleHurtPedWithCar13MakeAbortableEP4CPediPK6CEvent",
    "_ZN23CTaskSimpleDoHandSignal13MakeAbortableEP4CPediPK6CEvent",
    "_ZN27CTaskComplexGangJoinRespond13MakeAbortableEP4CPediPK6CEvent",
    "_ZN22CTaskComplexWaitForPed13MakeAbortableEP4CPediPK6CEvent",
    "_ZN35CTaskSimpleAffectSecondaryBehaviour13MakeAbortableEP4CPediPK6CEvent",
};
constexpr int kNumMakeAbortableConst = 37;
const char* const kMakeAbortableForward[] = {
    "_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent",
    "_ZN30CTaskComplexKillPedOnFootMelee13MakeAbortableEP4CPediPK6CEvent",
    "_ZN20CTaskComplexRoadRage13MakeAbortableEP4CPediPK6CEvent",
    "_ZN22CTaskComplexUseGoggles13MakeAbortableEP4CPediPK6CEvent",
    "_ZN20CTaskComplexSequence13MakeAbortableEP4CPediPK6CEvent",
    "_ZN23CTaskComplexTrackEntity13MakeAbortableEP4CPediPK6CEvent",
    "_ZN25CTaskComplexGoToAttractor13MakeAbortableEP4CPediPK6CEvent",
    "_ZN28CTaskComplexWalkAlongsidePed13MakeAbortableEP4CPediPK6CEvent",
    "_ZN21CTaskComplexArrestPed13MakeAbortableEP4CPediPK6CEvent",
    "_ZN25CTaskComplexPolicePursuit13MakeAbortableEP4CPediPK6CEvent",
    "_ZN30CTaskComplexFollowPedFootsteps13MakeAbortableEP4CPediPK6CEvent",
    "_ZN22CTaskComplexDestroyCar13MakeAbortableEP4CPediPK6CEvent",
    "_ZN27CTaskComplexDestroyCarArmed13MakeAbortableEP4CPediPK6CEvent",
    "_ZN15CTaskComplexDie13MakeAbortableEP4CPediPK6CEvent",
    "_ZN20CTaskComplexDieInCar13MakeAbortableEP4CPediPK6CEvent",
    "_ZN49CTaskComplexObserveTrafficLightsAndAchieveHeading13MakeAbortableEP4CPediPK6CEvent",
    "_ZN42CTaskComplexCrossRoadLookAndAchieveHeading13MakeAbortableEP4CPediPK6CEvent",
    "_ZN28CTaskComplexHitByGunResponse13MakeAbortableEP4CPediPK6CEvent",
    "_ZN32CTaskComplexScreamInCarThenLeave13MakeAbortableEP4CPediPK6CEvent",
    "_ZN24CTaskComplexShuffleSeats13MakeAbortableEP4CPediPK6CEvent",
    "_ZN41CTaskComplexCarSlowBeDraggedOutAndStandUp13MakeAbortableEP4CPediPK6CEvent",
    "_ZN25CTaskComplexGetOnBoatSeat13MakeAbortableEP4CPediPK6CEvent",
    "_ZN27CTaskComplexGotoDoorAndOpen13MakeAbortableEP4CPediPK6CEvent",
    "_ZN24CTaskComplexUseEntryExit13MakeAbortableEP4CPediPK6CEvent",
    "_ZN18CTaskComplexFacial13MakeAbortableEP4CPediPK6CEvent",
    "_ZN34CTaskComplexInvestigateDisturbance13MakeAbortableEP4CPediPK6CEvent",
    "_ZN20CTaskInteriorUseInfo13MakeAbortableEP4CPediPK6CEvent",
    "_ZN40CTaskSimpleWaitUntilLeaderAreaCodesMatch13MakeAbortableEP4CPediPK6CEvent",
};
constexpr int kNumMakeAbortableForward = 28;
const char* const kMakeAbortableAnim[] = {
    "_ZN15CTaskSimpleAnim13MakeAbortableEP4CPediPK6CEvent",
    "_ZN29CTaskSimplePlayHandSignalAnim13MakeAbortableEP4CPediPK6CEvent",
    "_ZN23CTaskSimpleSlideToCoord13MakeAbortableEP4CPediPK6CEvent",
    "_ZN15CTaskSimpleJump13MakeAbortableEP4CPediPK6CEvent",
    "_ZN16CTaskSimplePause13MakeAbortableEP4CPediPK6CEvent",
    "_ZN19CTaskSimpleCarAlign13MakeAbortableEP4CPediPK6CEvent",
    "_ZN39CTaskSimpleCarOpenLockedDoorFromOutside13MakeAbortableEP4CPediPK6CEvent",
    "_ZN19CTaskSimpleCarGetIn13MakeAbortableEP4CPediPK6CEvent",
    "_ZN21CTaskSimpleCarShuffle13MakeAbortableEP4CPediPK6CEvent",
    "_ZN20CTaskSimpleCarGetOut13MakeAbortableEP4CPediPK6CEvent",
    "_ZN21CTaskSimpleBikeJacked13MakeAbortableEP4CPediPK6CEvent",
};
constexpr int kNumMakeAbortableAnim = 11;

using IntFn = int (*)(void*);
using IntPedFn = int (*)(void*, void*);
using PtrPedFn = void* (*)(void*, void*);
using AbortFn = int (*)(void*, void*, int, const void*);
using VoidFn = void (*)(void*);

void runGetTaskType(dt::Ctx& c, const char* const* syms, int n) {
    const unsigned seeds[] = {0x00, 0xA5, 0xFF, 0x3C};
    for (int i = 0; i < n; ++i) {
        IntFn o, r;
        if (!c.pair(syms[i], o, r)) continue;
        for (unsigned seed : seeds) {
            Buf ob, rb;
            fillPat(ob.b, 0xA8, seed + i);
            std::memcpy(rb.b, ob.b, 0xA8);
            c.expectEq<int>(o(ob.b), r(rb.b), syms[i]);
            c.expectMem(ob.b, rb.b, 0xA8, syms[i]);
        }
    }
}

} // namespace

// ------------------------------------------------------------------
DT_TEST(tasks, tasks_gettasktype_a,
        "_ZNK26CTaskSimpleUninterruptable11GetTaskTypeEv",
        "_ZNK24CTaskSimpleCarDriveTimed11GetTaskTypeEv",
        "_ZNK23CTaskSimpleRunTimedAnim11GetTaskTypeEv",
        "_ZNK46CTaskComplexUseClosestFreeScriptedAttractorRun11GetTaskTypeEv",
        "_ZNK22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorXYOffsetE11GetTaskTypeEv",
        "_ZNK22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorFixedPosE11GetTaskTypeEv",
        "_ZNK29CTaskSimplePlayHandSignalAnim11GetTaskTypeEv",
        "_ZNK26CTaskSimpleFightingControl11GetTaskTypeEv",
        "_ZNK23CTaskSimpleThrowControl11GetTaskTypeEv",
        "_ZNK16CTaskSimpleBeHit11GetTaskTypeEv",
        "_ZNK30CTaskComplexKillPedOnFootMelee11GetTaskTypeEv",
        "_ZNK27CTaskComplexDestroyCarMelee11GetTaskTypeEv",
        "_ZNK30CTaskComplexKillPedGroupOnFoot11GetTaskTypeEv",
        "_ZNK20CTaskComplexSequence11GetTaskTypeEv",
        "_ZNK23CTaskSimpleTriggerEvent11GetTaskTypeEv",
        "_ZNK21CTaskSimpleStandStill11GetTaskTypeEv",
        "_ZNK14CTaskSimpleDie11GetTaskTypeEv",
        "_ZNK21CTaskSimpleDrownInCar11GetTaskTypeEv",
        "_ZNK18CTaskSimpleSitDown11GetTaskTypeEv",
        "_ZNK32CTaskComplexObserveTrafficLights11GetTaskTypeEv",
        "_ZNK23CTaskComplexHitResponse11GetTaskTypeEv",
        "_ZNK27CTaskComplexWaitAtAttractor11GetTaskTypeEv",
        "_ZNK21CTaskSimpleWaitForBus11GetTaskTypeEv",
        "_ZNK32CTaskComplexAttractorPartnerWait11GetTaskTypeEv",
        "_ZNK23CTaskSimplePlayerOnFire11GetTaskTypeEv",
        "_ZNK24CTaskSimpleTriggerLookAt11GetTaskTypeEv",
        "_ZNK22CTaskComplexUseGoggles11GetTaskTypeEv",
        "_ZNK28CTaskComplexUseScriptedBrain11GetTaskTypeEv",
        "_ZNK23CTaskComplexLeaveAnyCar11GetTaskTypeEv",
        "_ZNK29CTaskComplexOpenPassengerDoor11GetTaskTypeEv",
        "_ZNK35CTaskComplexEnterCarAsPassengerWait11GetTaskTypeEv",
        "_ZNK20CTaskComplexLeaveCar11GetTaskTypeEv",
        "_ZNK32CTaskComplexScreamInCarThenLeave11GetTaskTypeEv",
        "_ZNK27CTaskComplexCarDriveMission11GetTaskTypeEv",
        "_ZNK24CTaskComplexShuffleSeats11GetTaskTypeEv",
        "_ZNK33CTaskSimpleCarOpenDoorFromOutside11GetTaskTypeEv",
        "_ZNK34CTaskSimpleCarCloseDoorFromOutside11GetTaskTypeEv",
        "_ZNK37CTaskSimpleCarWaitForDoorNotToBeInUse11GetTaskTypeEv",
        "_ZNK20CTaskSimpleCarGetOut11GetTaskTypeEv",
        "_ZNK28CTaskSimpleCarSlowDragPedOut11GetTaskTypeEv",
        "_ZNK41CTaskComplexCarSlowBeDraggedOutAndStandUp11GetTaskTypeEv",
        "_ZNK33CTaskComplexGoToBoatSteeringWheel11GetTaskTypeEv",
        "_ZNK30CTaskSimpleWaitUntilPedIsInCar11GetTaskTypeEv",
        "_ZNK23CTaskComplexEvasiveStep11GetTaskTypeEv",
        "_ZNK25CTaskSimpleKillPedWithCar11GetTaskTypeEv",
        "_ZNK27CTaskComplexWalkRoundObject11GetTaskTypeEv",
        "_ZNK18CTaskSimpleGiveCPR11GetTaskTypeEv",
        "_ZNK26CTaskComplexDriveFireTruck11GetTaskTypeEv",
        "_ZNK18CTaskComplexWander11GetTaskTypeEv",
        "_ZNK27CTaskComplexSmartFleeEntity11GetTaskTypeEv",
        "_ZNK24CTaskComplexGangFollower11GetTaskTypeEv",
        "_ZNK18CTaskGangHasslePed11GetTaskTypeEv",
        "_ZNK23CTaskGoToVehicleAndLean11GetTaskTypeEv",
        "_ZNK29CTaskComplexProstituteSolicit11GetTaskTypeEv",
        "_ZNK20CTaskSimpleGoToPoint11GetTaskTypeEv",
        "_ZNK28CTaskComplexFollowPointRoute11GetTaskTypeEv",
        "_ZNK25CTaskComplexGoToAttractor11GetTaskTypeEv",
        "_ZNK27CTaskComplexGotoDoorAndOpen11GetTaskTypeEv",
        "_ZNK22CTaskInteriorBeInHouse11GetTaskTypeEv",
        "_ZNK21CTaskInteriorGoToInfo11GetTaskTypeEv",
        "_ZNK22CTaskInteriorSitAtDesk11GetTaskTypeEv",
        "_ZNK24CTaskComplexFallAndGetUp11GetTaskTypeEv",
        "_ZNK15CTaskSimpleLand11GetTaskTypeEv",
        "_ZNK16CTaskSimpleClimb11GetTaskTypeEv",
        "_ZNK23CTaskComplexPartnerDeal11GetTaskTypeEv",
        "_ZNK24CTaskComplexPartnerShove11GetTaskTypeEv",
        "_ZNK23CTaskSimplePlayerOnFoot11GetTaskTypeEv",
        "_ZNK25CTaskComplexPolicePursuit11GetTaskTypeEv",
        "_ZNK17CTaskSimpleFacial11GetTaskTypeEv",
        "_ZNK26CTaskComplexGoPickUpEntity11GetTaskTypeEv",
        "_ZNK24CTaskSimplePutDownEntity11GetTaskTypeEv",
        "_ZNK30CTaskComplexFollowPedFootsteps11GetTaskTypeEv",
        "_ZNK25CTaskComplexWaitForBackup11GetTaskTypeEv") {
    runGetTaskType(c, kGetTaskTypeA, kNumGetTaskTypeA);
}
DT_TEST(tasks, tasks_gettasktype_b,
        "_ZNK22CTaskSimpleFinishBrain11GetTaskTypeEv",
        "_ZNK16CTaskSimplePause11GetTaskTypeEv",
        "_ZNK22CTaskComplexSeekEntityI41CEntitySeekPosCalculatorRadiusAngleOffsetE11GetTaskTypeEv",
        "_ZNK49CTaskComplexUseClosestFreeScriptedAttractorSprint11GetTaskTypeEv",
        "_ZNK22CTaskComplexSeekEntityI37CEntitySeekPosCalculatorEntitySurfaceE11GetTaskTypeEv",
        "_ZNK15CTaskSimpleNone11GetTaskTypeEv",
        "_ZNK30CTaskComplexPlayHandSignalAnim11GetTaskTypeEv",
        "_ZNK17CTaskSimpleUseGun11GetTaskTypeEv",
        "_ZNK27CTaskSimpleBeKickedOnGround11GetTaskTypeEv",
        "_ZNK25CTaskComplexReactToAttack11GetTaskTypeEv",
        "_ZNK30CTaskComplexKillPedOnFootArmed11GetTaskTypeEv",
        "_ZNK27CTaskComplexDestroyCarArmed11GetTaskTypeEv",
        "_ZNK22CTaskSimpleStealthKill11GetTaskTypeEv",
        "_ZNK22CTaskSimpleOnEscalator11GetTaskTypeEv",
        "_ZNK18CTaskSimpleIKChain11GetTaskTypeEv",
        "_ZNK29CTaskSimpleSetStayInSamePlace11GetTaskTypeEv",
        "_ZNK19CTaskSimpleDieInCar11GetTaskTypeEv",
        "_ZNK15CTaskComplexDie11GetTaskTypeEv",
        "_ZNK18CTaskSimpleSitIdle11GetTaskTypeEv",
        "_ZNK49CTaskComplexObserveTrafficLightsAndAchieveHeading11GetTaskTypeEv",
        "_ZNK28CTaskComplexHitByGunResponse11GetTaskTypeEv",
        "_ZNK24CTaskComplexUseAttractor11GetTaskTypeEv",
        "_ZNK23CTaskSimpleWaitForPizza11GetTaskTypeEv",
        "_ZNK31CTaskComplexUseAttractorPartner11GetTaskTypeEv",
        "_ZNK20CTaskSimpleIKManager11GetTaskTypeEv",
        "_ZNK22CTaskSimpleClearLookAt11GetTaskTypeEv",
        "_ZNK19CTaskComplexInWater11GetTaskTypeEv",
        "_ZNK28CTaskComplexUseEffectRunning11GetTaskTypeEv",
        "_ZNK28CTaskComplexEnterCarAsDriver11GetTaskTypeEv",
        "_ZNK26CTaskComplexDragPedFromCar11GetTaskTypeEv",
        "_ZNK35CTaskComplexLeaveCarAsPassengerWait11GetTaskTypeEv",
        "_ZNK21CTaskComplexLeaveBoat11GetTaskTypeEv",
        "_ZNK19CTaskSimpleCarDrive11GetTaskTypeEv",
        "_ZNK24CTaskComplexDriveToPoint11GetTaskTypeEv",
        "_ZNK27CTaskSimpleCarSetTempAction11GetTaskTypeEv",
        "_ZNK39CTaskSimpleCarOpenLockedDoorFromOutside11GetTaskTypeEv",
        "_ZNK19CTaskSimpleCarGetIn11GetTaskTypeEv",
        "_ZNK48CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUse11GetTaskTypeEv",
        "_ZNK21CTaskSimpleCarJumpOut11GetTaskTypeEv",
        "_ZNK30CTaskSimpleCarSlowBeDraggedOut11GetTaskTypeEv",
        "_ZNK21CTaskSimpleBikeJacked11GetTaskTypeEv",
        "_ZNK25CTaskComplexGetOnBoatSeat11GetTaskTypeEv",
        "_ZNK42CTaskComplexDiveFromAttachedEntityAndGetUp11GetTaskTypeEv",
        "_ZNK22CTaskSimpleEvasiveDive11GetTaskTypeEv",
        "_ZNK25CTaskSimpleHurtPedWithCar11GetTaskTypeEv",
        "_ZNK27CTaskComplexMoveBackAndJump11GetTaskTypeEv",
        "_ZNK25CTaskComplexTreatAccident11GetTaskTypeEv",
        "_ZNK23CTaskComplexUseSwatRope11GetTaskTypeEv",
        "_ZNK21CTaskComplexFleePoint11GetTaskTypeEv",
        "_ZNK24CTaskComplexFleeShooting11GetTaskTypeEv",
        "_ZNK24CTaskSimpleGoToPointFine11GetTaskTypeEv",
        "_ZNK22CTaskComplexStareAtPed11GetTaskTypeEv",
        "_ZNK18CTaskLeanOnVehicle11GetTaskTypeEv",
        "_ZNK34CTaskComplexGoToPointAndStandStill11GetTaskTypeEv",
        "_ZNK25CTaskSimpleAchieveHeading11GetTaskTypeEv",
        "_ZNK27CTaskComplexFollowNodeRoute11GetTaskTypeEv",
        "_ZNK29CTaskComplexGoToPointAnyMeans11GetTaskTypeEv",
        "_ZNK23CTaskSimpleSlideToCoord11GetTaskTypeEv",
        "_ZNK23CTaskInteriorBeInOffice11GetTaskTypeEv",
        "_ZNK20CTaskInteriorUseInfo11GetTaskTypeEv",
        "_ZNK16CTaskSimpleGetUp11GetTaskTypeEv",
        "_ZNK27CTaskComplexFallAndStayDown11GetTaskTypeEv",
        "_ZNK23CTaskComplexFallToDeath11GetTaskTypeEv",
        "_ZNK18CTaskSimpleJetPack11GetTaskTypeEv",
        "_ZNK24CTaskComplexPartnerGreet11GetTaskTypeEv",
        "_ZNK28CTaskComplexWalkAlongsidePed11GetTaskTypeEv",
        "_ZNK15CTaskSimpleSwim11GetTaskTypeEv",
        "_ZNK24CTaskComplexKillCriminal11GetTaskTypeEv",
        "_ZNK18CTaskComplexFacial11GetTaskTypeEv",
        "_ZNK15CTaskSimpleDuck11GetTaskTypeEv",
        "_ZNK35CTaskComplexFollowLeaderInFormation11GetTaskTypeEv",
        "_ZNK30CTaskComplexSeekEntityAnyMeansI32CEntitySeekPosCalculatorXYOffsetE11GetTaskTypeEv",
        "_ZNK27CTaskComplexExtinguishFires11GetTaskTypeEv") {
    runGetTaskType(c, kGetTaskTypeB, kNumGetTaskTypeB);
}
DT_TEST(tasks, tasks_gettasktype_c,
        "_ZNK17CTaskComplexClimb11GetTaskTypeEv",
        "_ZNK14CTaskSimpleSay11GetTaskTypeEv",
        "_ZNK17CTaskComplexBeCop11GetTaskTypeEv",
        "_ZNK34CTaskComplexCarDriveMissionKillPed11GetTaskTypeEv",
        "_ZNK22CTaskComplexSeekEntityI33CEntitySeekPosCalculatorVehicleIdE11GetTaskTypeEv",
        "_ZNK23CTaskSimpleRunNamedAnim11GetTaskTypeEv",
        "_ZNK39CTaskSimpleSetCharIgnoreWeaponRangeFlag11GetTaskTypeEv",
        "_ZNK21CTaskSimpleGunControl11GetTaskTypeEv",
        "_ZNK27CTaskSimpleBeHitWhileMoving11GetTaskTypeEv",
        "_ZNK25CTaskComplexKillPedOnFoot11GetTaskTypeEv",
        "_ZNK22CTaskSimpleGangDriveBy11GetTaskTypeEv",
        "_ZNK20CTaskComplexRoadRage11GetTaskTypeEv",
        "_ZNK27CTaskComplexKillPedFromBoat11GetTaskTypeEv",
        "_ZNK19CTaskComplexBeStill11GetTaskTypeEv",
        "_ZNK31CTaskSimpleSetCharDecisionMaker11GetTaskTypeEv",
        "_ZNK34CTaskSimpleSetKindaStayInSamePlace11GetTaskTypeEv",
        "_ZNK20CTaskComplexDieInCar11GetTaskTypeEv",
        "_ZNK15CTaskSimpleDead11GetTaskTypeEv",
        "_ZNK18CTaskSimpleStandUp11GetTaskTypeEv",
        "_ZNK42CTaskComplexCrossRoadLookAndAchieveHeading11GetTaskTypeEv",
        "_ZNK20CTaskComplexSunbathe11GetTaskTypeEv",
        "_ZNK29CTaskComplexWaitForDryWeather11GetTaskTypeEv",
        "_ZNK21CTaskComplexBeInGroup11GetTaskTypeEv",
        "_ZNK32CTaskComplexUseScriptedAttractor11GetTaskTypeEv",
        "_ZNK19CTaskSimpleIKLookAt11GetTaskTypeEv",
        "_ZNK43CTaskComplexUseClosestFreeScriptedAttractor11GetTaskTypeEv",
        "_ZNK23CTaskComplexUseSequence11GetTaskTypeEv",
        "_ZNK30CTaskComplexUseEffectSprinting11GetTaskTypeEv",
        "_ZNK31CTaskComplexEnterCarAsPassenger11GetTaskTypeEv",
        "_ZNK33CTaskComplexEnterCarAsDriverTimed11GetTaskTypeEv",
        "_ZNK29CTaskComplexEnterBoatAsDriver11GetTaskTypeEv",
        "_ZNK29CTaskComplexLeaveCarAndWander11GetTaskTypeEv",
        "_ZNK20CTaskComplexCarDrive11GetTaskTypeEv",
        "_ZNK27CTaskComplexDrivePointRoute11GetTaskTypeEv",
        "_ZNK36CTaskComplexGoToCarDoorAndStandStill11GetTaskTypeEv",
        "_ZNK21CTaskSimplePickUpBike11GetTaskTypeEv",
        "_ZNK21CTaskSimpleCarShuffle11GetTaskTypeEv",
        "_ZNK33CTaskSimpleCarSetPedInAsPassenger11GetTaskTypeEv",
        "_ZNK25CTaskSimpleCarForcePedOut11GetTaskTypeEv",
        "_ZNK34CTaskSimpleCarSetPedSlowDraggedOut11GetTaskTypeEv",
        "_ZNK21CTaskSimpleCarFallOut11GetTaskTypeEv",
        "_ZNK28CTaskSimpleCreateCarAndGetIn11GetTaskTypeEv",
        "_ZNK18CTaskSimpleHitHead11GetTaskTypeEv",
        "_ZNK31CTaskComplexEvasiveDiveAndGetUp11GetTaskTypeEv",
        "_ZNK24CTaskComplexWalkRoundCar11GetTaskTypeEv",
        "_ZNK24CTaskComplexEvasiveCower11GetTaskTypeEv",
        "_ZNK32CTaskComplexMedicTreatInjuredPed11GetTaskTypeEv",
        "_ZNK26CTaskComplexUseWaterCannon11GetTaskTypeEv",
        "_ZNK22CTaskComplexFleeEntity11GetTaskTypeEv",
        "_ZNK24CTaskComplexFleeAnyMeans11GetTaskTypeEv",
        "_ZNK23CTaskComplexTrackEntity11GetTaskTypeEv",
        "_ZNK23CTaskSimpleDoHandSignal11GetTaskTypeEv",
        "_ZNK22CTaskComplexPassObject11GetTaskTypeEv",
        "_ZNK24CTaskComplexUseEntryExit11GetTaskTypeEv",
        "_ZNK27CTaskComplexGoToPointAiming11GetTaskTypeEv",
        "_ZNK39CTaskComplexAvoidOtherPedWhileWandering11GetTaskTypeEv",
        "_ZNK35CTaskComplexTurnToFaceEntityOrCoord11GetTaskTypeEv",
        "_ZNK34CTaskComplexInvestigateDisturbance11GetTaskTypeEv",
        "_ZNK21CTaskInteriorBeInShop11GetTaskTypeEv",
        "_ZNK23CTaskInteriorSitInChair11GetTaskTypeEv",
        "_ZNK30CTaskComplexGetUpAndStandStill11GetTaskTypeEv",
        "_ZNK24CTaskComplexInAirAndLand11GetTaskTypeEv",
        "_ZNK15CTaskSimpleJump11GetTaskTypeEv",
        "_ZNK22CTaskComplexStuckInAir11GetTaskTypeEv",
        "_ZNK23CTaskComplexPartnerChat11GetTaskTypeEv",
        "_ZNK22CTaskComplexWaitForPed11GetTaskTypeEv",
        "_ZNK20CTaskSimpleArrestPed11GetTaskTypeEv",
        "_ZNK20CTaskComplexCopInCar11GetTaskTypeEv",
        "_ZNK35CTaskSimpleAffectSecondaryBehaviour11GetTaskTypeEv",
        "_ZNK33CTaskSimpleDuckWhileShotsWhizzing11GetTaskTypeEv",
        "_ZNK32CTaskComplexFollowLeaderAnyMeans11GetTaskTypeEv",
        "_ZNK30CTaskComplexInvestigateDeadPed11GetTaskTypeEv") {
    runGetTaskType(c, kGetTaskTypeC, kNumGetTaskTypeC);
}
DT_TEST(tasks, tasks_gettasktype_d,
        "_ZNK22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorStandardE11GetTaskTypeEv",
        "_ZNK18CTaskSimpleRunAnim11GetTaskTypeEv",
        "_ZNK36CTaskComplexCarDriveMissionFleeScene11GetTaskTypeEv",
        "_ZNK22CTaskComplexSeekEntityI24CEntitySeekPosCalculatorE11GetTaskTypeEv",
        "_ZNK22CTaskComplexSeekEntityI31CEntitySeekPosCalculatorDrivingE11GetTaskTypeEv",
        "_ZNK30CTaskSimpleRunAnimLoopedMiddle11GetTaskTypeEv",
        "_ZNK16CTaskSimpleFight11GetTaskTypeEv",
        "_ZNK26CTaskSimpleThrowProjectile11GetTaskTypeEv",
        "_ZNK18CTaskSimpleChoking11GetTaskTypeEv",
        "_ZNK32CTaskComplexKillPedOnFootStealth11GetTaskTypeEv",
        "_ZNK22CTaskComplexDestroyCar11GetTaskTypeEv",
        "_ZNK26CTaskComplexKillAllThreats11GetTaskTypeEv",
        "_ZNK36CTaskComplexSeekCoverUntilTargetDead11GetTaskTypeEv",
        "_ZNK33CTaskSimpleTogglePedThreatScanner11GetTaskTypeEv",
        "_ZNK40CTaskSimpleWaitUntilLeaderAreaCodesMatch11GetTaskTypeEv",
        "_ZNK21CTaskSimpleDuckToggle11GetTaskTypeEv",
        "_ZNK16CTaskSimpleDrown11GetTaskTypeEv",
        "_ZNK16CTaskSimpleTired11GetTaskTypeEv",
        "_ZNK38CTaskComplexSitDownThenIdleThenStandUp11GetTaskTypeEv",
        "_ZNK18CTaskSimpleTurn18011GetTaskTypeEv",
        "_ZNK21CTaskComplexUseEffect11GetTaskTypeEv",
        "_ZNK22CTaskComplexWaitForBus11GetTaskTypeEv",
        "_ZNK30CTaskComplexUsePairedAttractor11GetTaskTypeEv",
        "_ZNK18CTaskComplexOnFire11GetTaskTypeEv",
        "_ZNK21CTaskSimpleIKPointArm11GetTaskTypeEv",
        "_ZNK26CTaskComplexUseMobilePhone11GetTaskTypeEv",
        "_ZNK34CTaskSimpleWaitUntilAreaCodesMatch11GetTaskTypeEv",
        "_ZNK26CTaskComplexLeaveCarAndDie11GetTaskTypeEv",
        "_ZNK26CTaskComplexOpenDriverDoor11GetTaskTypeEv",
        "_ZNK36CTaskComplexEnterCarAsPassengerTimed11GetTaskTypeEv",
        "_ZNK20CTaskComplexStealCar11GetTaskTypeEv",
        "_ZNK27CTaskComplexLeaveCarAndFlee11GetTaskTypeEv",
        "_ZNK26CTaskComplexCarDriveWander11GetTaskTypeEv",
        "_ZNK31CTaskComplexEnterAnyCarAsDriver11GetTaskTypeEv",
        "_ZNK19CTaskSimpleCarAlign11GetTaskTypeEv",
        "_ZNK33CTaskSimpleCarCloseDoorFromInside11GetTaskTypeEv",
        "_ZNK28CTaskSimpleCarWaitToSlowDown11GetTaskTypeEv",
        "_ZNK30CTaskSimpleCarSetPedInAsDriver11GetTaskTypeEv",
        "_ZNK23CTaskSimpleCarSetPedOut11GetTaskTypeEv",
        "_ZNK31CTaskComplexCarSlowBeDraggedOut11GetTaskTypeEv",
        "_ZNK29CTaskSimpleSetPedAsAutoDriver11GetTaskTypeEv",
        "_ZNK31CTaskSimpleWaitUntilPedIsOutCar11GetTaskTypeEv",
        "_ZNK22CTaskSimpleEvasiveStep11GetTaskTypeEv",
        "_ZNK25CTaskComplexHitPedWithCar11GetTaskTypeEv",
        "_ZNK36CTaskComplexWalkRoundBuildingAttempt11GetTaskTypeEv",
        "_ZNK25CTaskComplexWalkRoundFire11GetTaskTypeEv",
        "_ZNK26CTaskComplexPresentIDToCop11GetTaskTypeEv",
        "_ZNK32CTaskComplexExtinguishFireOnFoot11GetTaskTypeEv",
        "_ZNK26CTaskComplexSmartFleePoint11GetTaskTypeEv",
        "_ZNK22CTaskComplexGangLeader11GetTaskTypeEv",
        "_ZNK22CTaskGangHassleVehicle11GetTaskTypeEv",
        "_ZNK23CTaskComplexSignalAtPed11GetTaskTypeEv",
        "_ZNK27CTaskComplexGangJoinRespond11GetTaskTypeEv",
        "_ZNK35CTaskComplexFollowNodeRouteShooting11GetTaskTypeEv",
        "_ZNK51CTaskComplexGoToPointAndStandStillAndAchieveHeading11GetTaskTypeEv",
        "_ZNK23CTaskComplexAvoidEntity11GetTaskTypeEv",
        "_ZNK29CTaskComplexFollowPatrolRoute11GetTaskTypeEv",
        "_ZNK29CTaskComplexGoToPointShooting11GetTaskTypeEv",
        "_ZNK23CTaskInteriorShopKeeper11GetTaskTypeEv",
        "_ZNK21CTaskInteriorLieInBed11GetTaskTypeEv",
        "_ZNK15CTaskSimpleFall11GetTaskTypeEv",
        "_ZNK16CTaskSimpleInAir11GetTaskTypeEv",
        "_ZNK16CTaskComplexJump11GetTaskTypeEv",
        "_ZNK19CTaskComplexPartner11GetTaskTypeEv",
        "_ZNK16CTaskComplexChat11GetTaskTypeEv",
        "_ZNK22CTaskComplexBeInCouple11GetTaskTypeEv",
        "_ZNK21CTaskComplexArrestPed11GetTaskTypeEv",
        "_ZNK20CTaskSimpleShakeFist11GetTaskTypeEv",
        "_ZNK21CTaskSimpleHoldEntity11GetTaskTypeEv",
        "_ZNK23CTaskSimplePickUpEntity11GetTaskTypeEv",
        "_ZNK28CTaskComplexSeekEntityAiming11GetTaskTypeEv",
        "_ZNK29CTaskComplexReactToGunAimedAt11GetTaskTypeEv") {
    runGetTaskType(c, kGetTaskTypeD, kNumGetTaskTypeD);
}

// ------------------------------------------------------------------
DT_TEST(tasks, tasks_const_queries,
        "_ZNK16CTaskSimpleCower15IsInterruptableEPK4CPed",
        "_ZNK18CTaskSimpleHandsUp15IsInterruptableEPK4CPed",
        "_ZNK17CTaskSimpleUseAtm15IsInterruptableEPK4CPed",
        "_ZNK22CTaskSimpleScratchHead15IsInterruptableEPK4CPed",
        "_ZNK20CTaskSimpleLookAbout15IsInterruptableEPK4CPed",
        "_ZNK19CTaskSimpleHailTaxi15IsInterruptableEPK4CPed",
        "_ZNK27CTaskSimpleHailTaxiAndPause15IsInterruptableEPK4CPed",
        "_ZNK22CTaskSimpleHitFromBack15IsInterruptableEPK4CPed",
        "_ZNK23CTaskSimpleHitFromFront15IsInterruptableEPK4CPed",
        "_ZNK22CTaskSimpleHitFromLeft15IsInterruptableEPK4CPed",
        "_ZNK23CTaskSimpleHitFromRight15IsInterruptableEPK4CPed",
        "_ZNK27CTaskSimpleHitByGunFromRear15IsInterruptableEPK4CPed",
        "_ZNK28CTaskSimpleHitByGunFromFront15IsInterruptableEPK4CPed",
        "_ZNK27CTaskSimpleHitByGunFromLeft15IsInterruptableEPK4CPed",
        "_ZNK28CTaskSimpleHitByGunFromRight15IsInterruptableEPK4CPed",
        "_ZNK18CTaskSimpleHitWall15IsInterruptableEPK4CPed",
        "_ZNK24CTaskSimpleHitFromBehind15IsInterruptableEPK4CPed",
        "_ZNK15CTaskSimpleChat15IsInterruptableEPK4CPed",
        "_ZNK19CTaskSimpleDetonate15IsInterruptableEPK4CPed",
        "_ZNK17CTaskSimpleAbseil15IsInterruptableEPK4CPed",
        "_ZNK23CTaskComplexUseSwatRope15IsInterruptableEPK4CPed",
        "_ZNK21CTaskComplexWanderCop13GetWanderTypeEv",
        "_ZNK23CTaskComplexWanderMedic13GetWanderTypeEv",
        "_ZNK22CTaskComplexWanderFlee13GetWanderTypeEv",
        "_ZNK26CTaskComplexWanderStandard13GetWanderTypeEv",
        "_ZNK26CTaskComplexWanderCriminal13GetWanderTypeEv",
        "_ZNK28CTaskComplexWanderProstitute13GetWanderTypeEv",
        "_ZNK22CTaskComplexWanderGang13GetWanderTypeEv",
        "_ZNK21CTaskInteriorBeInShop13GetWanderTypeEv",
        "_ZNK21CTaskAllocatorRetreat7GetTypeEv",
        "_ZNK33CTaskAllocatorPlayerCommandAttack7GetTypeEv",
        "_ZNK34CTaskAllocatorPlayerCommandRetreat7GetTypeEv",
        "_ZNK41CTaskAllocatorKillThreatsBasicRandomGroup7GetTypeEv",
        "_ZNK24CTaskAllocatorKillOnFoot7GetTypeEv",
        "_ZNK20CTaskAllocatorAttack7GetTypeEv",
        "_ZNK30CTaskAllocatorKillThreatsBasic7GetTypeEv",
        "_ZNK32CTaskAllocatorKillThreatsDriveby7GetTypeEv",
        "_ZN26CTaskSimpleUninterruptable10ProcessPedEP4CPed",
        "_ZN15CTaskSimpleNone10ProcessPedEP4CPed",
        "_ZN30CTaskComplexPlayHandSignalAnim17CreateNextSubTaskEP4CPed",
        "_ZN23CTaskComplexHitResponse17CreateNextSubTaskEP4CPed",
        "_ZN28CTaskComplexHitByGunResponse17CreateNextSubTaskEP4CPed",
        "_ZN27CTaskComplexWaitAtAttractor17CreateNextSubTaskEP4CPed",
        "_ZN32CTaskComplexAttractorPartnerWait17CreateNextSubTaskEP4CPed",
        "_ZN31CTaskComplexUseAttractorPartner17CreateNextSubTaskEP4CPed",
        "_ZN32CTaskComplexUseScriptedAttractor17CreateNextSubTaskEP4CPed",
        "_ZN43CTaskComplexUseClosestFreeScriptedAttractor17CreateNextSubTaskEP4CPed",
        "_ZN33CTaskComplexEnterCarAsDriverTimed17CreateNextSubTaskEP4CPed",
        "_ZN36CTaskComplexEnterCarAsPassengerTimed17CreateNextSubTaskEP4CPed",
        "_ZN21CTaskComplexLeaveBoat17CreateNextSubTaskEP4CPed",
        "_ZN23CTaskComplexLeaveAnyCar17CreateNextSubTaskEP4CPed",
        "_ZN31CTaskComplexEnterAnyCarAsDriver17CreateNextSubTaskEP4CPed",
        "_ZN25CTaskComplexGetOnBoatSeat17CreateNextSubTaskEP4CPed",
        "_ZN25CTaskComplexWalkRoundFire17CreateNextSubTaskEP4CPed",
        "_ZN35CTaskComplexTurnToFaceEntityOrCoord17CreateNextSubTaskEP4CPed",
        "_ZN16CTaskComplexChat17CreateNextSubTaskEP4CPed",
        "_ZN22CTaskComplexWaitForPed17CreateNextSubTaskEP4CPed",
        "_ZN25CTaskComplexPolicePursuit17CreateNextSubTaskEP4CPed",
        "_ZN30CTaskComplexSeekEntityAnyMeansI32CEntitySeekPosCalculatorXYOffsetE17CreateNextSubTaskEP4CPed",
        "_ZN26CTaskComplexKillAllThreats14ControlSubTaskEP4CPed",
        "_ZN30CTaskComplexKillPedGroupOnFoot14ControlSubTaskEP4CPed",
        "_ZN19CTaskComplexBeStill14ControlSubTaskEP4CPed",
        "_ZN15CTaskComplexDie14ControlSubTaskEP4CPed",
        "_ZN49CTaskComplexObserveTrafficLightsAndAchieveHeading14ControlSubTaskEP4CPed",
        "_ZN42CTaskComplexCrossRoadLookAndAchieveHeading14ControlSubTaskEP4CPed",
        "_ZN23CTaskComplexHitResponse14ControlSubTaskEP4CPed",
        "_ZN28CTaskComplexHitByGunResponse14ControlSubTaskEP4CPed",
        "_ZN27CTaskComplexWaitAtAttractor14ControlSubTaskEP4CPed",
        "_ZN29CTaskComplexWaitForDryWeather14ControlSubTaskEP4CPed",
        "_ZN22CTaskComplexWaitForBus14ControlSubTaskEP4CPed",
        "_ZN20CTaskComplexSequence14ControlSubTaskEP4CPed",
        "_ZN32CTaskComplexAttractorPartnerWait14ControlSubTaskEP4CPed",
        "_ZN31CTaskComplexUseAttractorPartner14ControlSubTaskEP4CPed",
        "_ZN32CTaskComplexUseScriptedAttractor14ControlSubTaskEP4CPed",
        "_ZN43CTaskComplexUseClosestFreeScriptedAttractor14ControlSubTaskEP4CPed",
        "_ZN19CTaskComplexInWater14ControlSubTaskEP4CPed",
        "_ZN23CTaskComplexUseSequence14ControlSubTaskEP4CPed",
        "_ZN29CTaskComplexEnterBoatAsDriver14ControlSubTaskEP4CPed",
        "_ZN21CTaskComplexLeaveBoat14ControlSubTaskEP4CPed",
        "_ZN23CTaskComplexLeaveAnyCar14ControlSubTaskEP4CPed",
        "_ZN29CTaskComplexLeaveCarAndWander14ControlSubTaskEP4CPed",
        "_ZN27CTaskComplexLeaveCarAndFlee14ControlSubTaskEP4CPed",
        "_ZN27CTaskComplexDrivePointRoute14ControlSubTaskEP4CPed",
        "_ZN31CTaskComplexEnterAnyCarAsDriver14ControlSubTaskEP4CPed",
        "_ZN31CTaskComplexCarSlowBeDraggedOut14ControlSubTaskEP4CPed",
        "_ZN41CTaskComplexCarSlowBeDraggedOutAndStandUp14ControlSubTaskEP4CPed",
        "_ZN25CTaskComplexGetOnBoatSeat14ControlSubTaskEP4CPed",
        "_ZN23CTaskComplexEvasiveStep14ControlSubTaskEP4CPed",
        "_ZN31CTaskComplexEvasiveDiveAndGetUp14ControlSubTaskEP4CPed",
        "_ZN25CTaskComplexHitPedWithCar14ControlSubTaskEP4CPed",
        "_ZN27CTaskComplexMoveBackAndJump14ControlSubTaskEP4CPed",
        "_ZN24CTaskComplexEvasiveCower14ControlSubTaskEP4CPed",
        "_ZN42CTaskComplexDiveFromAttachedEntityAndGetUp14ControlSubTaskEP4CPed",
        "_ZN25CTaskComplexTreatAccident14ControlSubTaskEP4CPed",
        "_ZN32CTaskComplexExtinguishFireOnFoot14ControlSubTaskEP4CPed",
        "_ZN25CTaskComplexGoToAttractor14ControlSubTaskEP4CPed",
        "_ZN24CTaskComplexUseEntryExit14ControlSubTaskEP4CPed",
        "_ZN34CTaskComplexInvestigateDisturbance14ControlSubTaskEP4CPed",
        "_ZN22CTaskInteriorBeInHouse14ControlSubTaskEP4CPed",
        "_ZN23CTaskInteriorBeInOffice14ControlSubTaskEP4CPed",
        "_ZN30CTaskComplexGetUpAndStandStill14ControlSubTaskEP4CPed",
        "_ZN24CTaskComplexFallAndGetUp14ControlSubTaskEP4CPed",
        "_ZN27CTaskComplexFallAndStayDown14ControlSubTaskEP4CPed",
        "_ZN16CTaskComplexJump14ControlSubTaskEP4CPed",
        "_ZN25CTaskComplexWaitForBackup14ControlSubTaskEP4CPed",
        "_ZN32CTaskComplexObserveTrafficLights18CreateFirstSubTaskEP4CPed",
        "_ZN22CTaskComplexGangLeader18CreateFirstSubTaskEP4CPed",
        "_ZN22CTaskComplexBeInCouple18CreateFirstSubTaskEP4CPed") {
    Buf buf, ped;
    fillPat(ped.b, sizeof ped.b, 0x77);
    FakeTask sub;
    sub.init(4242);
    auto setup = [&](unsigned seed) {
        fillPat(buf.b, 0xA8, seed);
        put<void*>(buf.b, 0x10, sub.ptr()); // m_pSubTask
    };
    // int(void*) and int(void*, ped) constant queries.
    for (int i = 0; i < kNumIsInterruptable; ++i) {
        IntPedFn o, r;
        if (!c.pair(kIsInterruptable[i], o, r)) continue;
        for (unsigned seed : {0u, 0xA5u, 0xFFu}) {
            setup(seed);
            expectBool(c, o(buf.b, nullptr), r(buf.b, nullptr), kIsInterruptable[i]);
            expectBool(c, o(buf.b, ped.b), r(buf.b, ped.b), kIsInterruptable[i]);
        }
    }
    for (int i = 0; i < kNumGetWanderType; ++i) {
        IntFn o, r;
        if (!c.pair(kGetWanderType[i], o, r)) continue;
        for (unsigned seed : {0u, 0xA5u, 0xFFu}) {
            setup(seed);
            c.expectEq<int>(o(buf.b), r(buf.b), kGetWanderType[i]);
        }
    }
    for (int i = 0; i < kNumGetType; ++i) {
        IntFn o, r;
        if (!c.pair(kGetType[i], o, r)) continue;
        for (unsigned seed : {0u, 0xA5u, 0xFFu}) {
            setup(seed);
            c.expectEq<int>(o(buf.b), r(buf.b), kGetType[i]);
        }
    }
    for (int i = 0; i < kNumProcessPedConst; ++i) {
        IntPedFn o, r;
        if (!c.pair(kProcessPedConst[i], o, r)) continue;
        for (unsigned seed : {0u, 0xA5u}) {
            setup(seed);
            expectBool(c, o(buf.b, nullptr), r(buf.b, nullptr), kProcessPedConst[i]);
            expectBool(c, o(buf.b, ped.b), r(buf.b, ped.b), kProcessPedConst[i]);
        }
    }
    // Pointer-returning: nullptr / m_pSubTask bodies. Both sides get the
    // same input pointers, so the returned pointer must be identical.
    auto ptrCase = [&](const char* const* syms, int n) {
        for (int i = 0; i < n; ++i) {
            PtrPedFn o, r;
            if (!c.pair(syms[i], o, r)) continue;
            for (unsigned seed : {0u, 0xA5u, 0xFFu}) {
                setup(seed);
                c.check(o(buf.b, nullptr) == r(buf.b, nullptr), syms[i]);
                setup(seed + 1);
                c.check(o(buf.b, ped.b) == r(buf.b, ped.b), syms[i]);
            }
            // Null subtask variant.
            setup(0x11);
            put<void*>(buf.b, 0x10, nullptr);
            c.check(o(buf.b, ped.b) == r(buf.b, ped.b), syms[i]);
        }
    };
    ptrCase(kCreateNextNull, kNumCreateNextNull);
    ptrCase(kControlSub, kNumControlSub);
    // CreateFirstSubTask: tail-jump through vtable slot 10.
    {
        Buf sentinel;
        FakeTask self;
        self.init(777, nullptr, 0, sentinel.b);
        for (int i = 0; i < kNumCreateFirstVSlot; ++i) {
            PtrPedFn o, r;
            if (!c.pair(kCreateFirstVSlot[i], o, r)) continue;
            for (void* pedArg : {static_cast<void*>(nullptr),
                                 static_cast<void*>(ped.b)}) {
                g_rec.reset();
                void* oret = o(self.ptr(), pedArg);
                Rec orec = g_rec;
                g_rec.reset();
                void* rret = r(self.ptr(), pedArg);
                c.check(oret == rret, kCreateFirstVSlot[i]);
                expectRecEq(c, orec, g_rec, kCreateFirstVSlot[i]);
            }
        }
    }
}

// ------------------------------------------------------------------
DT_TEST(tasks, tasks_makeabortable_const,
        "_ZN26CTaskSimpleUninterruptable13MakeAbortableEP4CPediPK6CEvent",
        "_ZN15CTaskSimpleNone13MakeAbortableEP4CPediPK6CEvent",
        "_ZN14CTaskSimpleSay13MakeAbortableEP4CPediPK6CEvent",
        "_ZN39CTaskSimpleSetCharIgnoreWeaponRangeFlag13MakeAbortableEP4CPediPK6CEvent",
        "_ZN32CTaskComplexObserveTrafficLights13MakeAbortableEP4CPediPK6CEvent",
        "_ZN24CTaskSimpleTriggerLookAt13MakeAbortableEP4CPediPK6CEvent",
        "_ZN22CTaskSimpleClearLookAt13MakeAbortableEP4CPediPK6CEvent",
        "_ZN33CTaskSimpleTogglePedThreatScanner13MakeAbortableEP4CPediPK6CEvent",
        "_ZN23CTaskSimpleTriggerEvent13MakeAbortableEP4CPediPK6CEvent",
        "_ZN31CTaskSimpleSetCharDecisionMaker13MakeAbortableEP4CPediPK6CEvent",
        "_ZN29CTaskSimpleSetStayInSamePlace13MakeAbortableEP4CPediPK6CEvent",
        "_ZN34CTaskSimpleSetKindaStayInSamePlace13MakeAbortableEP4CPediPK6CEvent",
        "_ZN21CTaskSimpleDuckToggle13MakeAbortableEP4CPediPK6CEvent",
        "_ZN21CTaskSimpleDrownInCar13MakeAbortableEP4CPediPK6CEvent",
        "_ZN15CTaskSimpleDead13MakeAbortableEP4CPediPK6CEvent",
        "_ZN18CTaskSimpleTurn18013MakeAbortableEP4CPediPK6CEvent",
        "_ZN21CTaskSimpleWaitForBus13MakeAbortableEP4CPediPK6CEvent",
        "_ZN23CTaskSimpleWaitForPizza13MakeAbortableEP4CPediPK6CEvent",
        "_ZN23CTaskSimplePlayerOnFire13MakeAbortableEP4CPediPK6CEvent",
        "_ZN34CTaskSimpleWaitUntilAreaCodesMatch13MakeAbortableEP4CPediPK6CEvent",
        "_ZN37CTaskSimpleCarWaitForDoorNotToBeInUse13MakeAbortableEP4CPediPK6CEvent",
        "_ZN48CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUse13MakeAbortableEP4CPediPK6CEvent",
        "_ZN33CTaskSimpleCarSetPedInAsPassenger13MakeAbortableEP4CPediPK6CEvent",
        "_ZN30CTaskSimpleCarSetPedInAsDriver13MakeAbortableEP4CPediPK6CEvent",
        "_ZN25CTaskSimpleCarForcePedOut13MakeAbortableEP4CPediPK6CEvent",
        "_ZN23CTaskSimpleCarSetPedOut13MakeAbortableEP4CPediPK6CEvent",
        "_ZN34CTaskSimpleCarSetPedSlowDraggedOut13MakeAbortableEP4CPediPK6CEvent",
        "_ZN29CTaskSimpleSetPedAsAutoDriver13MakeAbortableEP4CPediPK6CEvent",
        "_ZN28CTaskSimpleCreateCarAndGetIn13MakeAbortableEP4CPediPK6CEvent",
        "_ZN31CTaskSimpleWaitUntilPedIsOutCar13MakeAbortableEP4CPediPK6CEvent",
        "_ZN30CTaskSimpleWaitUntilPedIsInCar13MakeAbortableEP4CPediPK6CEvent",
        "_ZN25CTaskSimpleKillPedWithCar13MakeAbortableEP4CPediPK6CEvent",
        "_ZN25CTaskSimpleHurtPedWithCar13MakeAbortableEP4CPediPK6CEvent",
        "_ZN23CTaskSimpleDoHandSignal13MakeAbortableEP4CPediPK6CEvent",
        "_ZN27CTaskComplexGangJoinRespond13MakeAbortableEP4CPediPK6CEvent",
        "_ZN22CTaskComplexWaitForPed13MakeAbortableEP4CPediPK6CEvent",
        "_ZN35CTaskSimpleAffectSecondaryBehaviour13MakeAbortableEP4CPediPK6CEvent") {
    Buf ped, event;
    fillPat(ped.b, sizeof ped.b, 0x51);
    fillPat(event.b, sizeof event.b, 0x52);
    const int prios[] = {-100, -2, -1, 0, 1, 2, 3, 4, 100,
                         2147483647, -2147483647 - 1};
    for (int i = 0; i < kNumMakeAbortableConst; ++i) {
        AbortFn o, r;
        if (!c.pair(kMakeAbortableConst[i], o, r)) continue;
        for (int prio : prios) {
            for (unsigned seed : {0u, 0xA5u}) {
                Buf ob, rb, op, rp;
                fillPat(ob.b, 0xA8, seed + i);
                std::memcpy(rb.b, ob.b, 0xA8);
                std::memcpy(op.b, ped.b, sizeof op.b);
                std::memcpy(rp.b, ped.b, sizeof rp.b);
                int oret = o(ob.b, op.b, prio, event.b);
                int rret = r(rb.b, rp.b, prio, event.b);
                expectBool(c, oret, rret, kMakeAbortableConst[i]);
                c.expectMem(ob.b, rb.b, 0xA8, kMakeAbortableConst[i]);
                c.expectMem(op.b, rp.b, sizeof op.b, kMakeAbortableConst[i]);
            }
        }
        // Null ped/event.
        Buf ob, rb;
        fillPat(ob.b, 0xA8, 0x99);
        std::memcpy(rb.b, ob.b, 0xA8);
        expectBool(c, o(ob.b, nullptr, 2, nullptr),
                   r(rb.b, nullptr, 2, nullptr), kMakeAbortableConst[i]);
        c.expectMem(ob.b, rb.b, 0xA8, kMakeAbortableConst[i]);
    }
}

// ------------------------------------------------------------------
DT_TEST(tasks, tasks_makeabortable_forward,
        "_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent",
        "_ZN30CTaskComplexKillPedOnFootMelee13MakeAbortableEP4CPediPK6CEvent",
        "_ZN20CTaskComplexRoadRage13MakeAbortableEP4CPediPK6CEvent",
        "_ZN22CTaskComplexUseGoggles13MakeAbortableEP4CPediPK6CEvent",
        "_ZN20CTaskComplexSequence13MakeAbortableEP4CPediPK6CEvent",
        "_ZN23CTaskComplexTrackEntity13MakeAbortableEP4CPediPK6CEvent",
        "_ZN25CTaskComplexGoToAttractor13MakeAbortableEP4CPediPK6CEvent",
        "_ZN28CTaskComplexWalkAlongsidePed13MakeAbortableEP4CPediPK6CEvent",
        "_ZN21CTaskComplexArrestPed13MakeAbortableEP4CPediPK6CEvent",
        "_ZN25CTaskComplexPolicePursuit13MakeAbortableEP4CPediPK6CEvent",
        "_ZN30CTaskComplexFollowPedFootsteps13MakeAbortableEP4CPediPK6CEvent",
        "_ZN22CTaskComplexDestroyCar13MakeAbortableEP4CPediPK6CEvent",
        "_ZN27CTaskComplexDestroyCarArmed13MakeAbortableEP4CPediPK6CEvent",
        "_ZN15CTaskComplexDie13MakeAbortableEP4CPediPK6CEvent",
        "_ZN20CTaskComplexDieInCar13MakeAbortableEP4CPediPK6CEvent",
        "_ZN49CTaskComplexObserveTrafficLightsAndAchieveHeading13MakeAbortableEP4CPediPK6CEvent",
        "_ZN42CTaskComplexCrossRoadLookAndAchieveHeading13MakeAbortableEP4CPediPK6CEvent",
        "_ZN28CTaskComplexHitByGunResponse13MakeAbortableEP4CPediPK6CEvent",
        "_ZN32CTaskComplexScreamInCarThenLeave13MakeAbortableEP4CPediPK6CEvent",
        "_ZN24CTaskComplexShuffleSeats13MakeAbortableEP4CPediPK6CEvent",
        "_ZN41CTaskComplexCarSlowBeDraggedOutAndStandUp13MakeAbortableEP4CPediPK6CEvent",
        "_ZN25CTaskComplexGetOnBoatSeat13MakeAbortableEP4CPediPK6CEvent",
        "_ZN27CTaskComplexGotoDoorAndOpen13MakeAbortableEP4CPediPK6CEvent",
        "_ZN24CTaskComplexUseEntryExit13MakeAbortableEP4CPediPK6CEvent",
        "_ZN18CTaskComplexFacial13MakeAbortableEP4CPediPK6CEvent",
        "_ZN34CTaskComplexInvestigateDisturbance13MakeAbortableEP4CPediPK6CEvent",
        "_ZN20CTaskInteriorUseInfo13MakeAbortableEP4CPediPK6CEvent",
        "_ZN40CTaskSimpleWaitUntilLeaderAreaCodesMatch13MakeAbortableEP4CPediPK6CEvent") {
    Buf ped, event, interior;
    const int prios[] = {-2, -1, 0, 1, 2, 3, 100};
    for (int i = 0; i < kNumMakeAbortableForward; ++i) {
        AbortFn o, r;
        if (!c.pair(kMakeAbortableForward[i], o, r)) continue;
        for (int prio : prios) {
            for (int abortRet : {0, 1}) {
                for (int interiorUsed : {0, 1}) {
                    FakeTask sub;
                    sub.init(555, nullptr, 1, nullptr, abortRet);
                    auto setup = [&](Buf& buf, Buf& p) {
                        fillPat(buf.b, 0xA8, 0x40 + i);
                        put<void*>(buf.b, 0x10, sub.ptr()); // m_pSubTask
                        fillPat(interior.b, sizeof interior.b, 0x60);
                        put<void*>(interior.b, 0x20,
                                   interiorUsed ? static_cast<void*>(ped.b)
                                                : nullptr);
                        put<void*>(buf.b, 0x18, interior.b); // m_pInteriorInfo
                        fillPat(p.b, sizeof p.b, 0x51);
                        fillPat(event.b, sizeof event.b, 0x52);
                    };
                    Buf ob, rb, op, rp;
                    setup(ob, op);
                    setup(rb, rp);
                    g_rec.reset();
                    int oret = o(ob.b, op.b, prio, event.b);
                    Rec orec = g_rec;
                    g_rec.reset();
                    int rret = r(rb.b, rp.b, prio, event.b);
                    expectBool(c, oret, rret, kMakeAbortableForward[i]);
                    expectRecEq(c, orec, g_rec, kMakeAbortableForward[i]);
                    c.expectMem(ob.b, rb.b, 0xA8, kMakeAbortableForward[i]);
                    c.expectMem(op.b, rp.b, sizeof op.b, kMakeAbortableForward[i]);
                }
            }
        }
        // Null subtask ONLY for bodies that gate on priority
        // (1/2 or ==2) or null-check the subtask: the rest
        // forward unconditionally and dereference it (r2 crash:
        // first symbol CTaskComplex at prio -1). Indices into
        // kMakeAbortableForward, verified from source bodies.
        static const bool kNullSafe[] = {
            false, // CTaskComplex (unconditional)
            false, // KillPedOnFootMelee
            false, // RoadRage
            false, // UseGoggles
            false, // Sequence
            false, // TrackEntity
            false, // GoToAttractor
            false, // WalkAlongsidePed
            false, // ArrestPed
            false, // PolicePursuit
            false, // FollowPedFootsteps
            true,  // DestroyCar (prio 1/2)
            true,  // DestroyCarArmed (prio 1/2)
            true,  // Die (prio 1/2)
            true,  // DieInCar (prio 1/2)
            true,  // ObserveTrafficLightsAndAchieveHeading (1/2)
            true,  // CrossRoadLookAndAchieveHeading (1/2)
            true,  // HitByGunResponse (1/2)
            true,  // ScreamInCarThenLeave (==2)
            true,  // ShuffleSeats (==2)
            true,  // CarSlowBeDraggedOutAndStandUp (==2)
            true,  // GetOnBoatSeat (==2)
            true,  // GotoDoorAndOpen (==2)
            true,  // UseEntryExit (==2)
            true,  // Facial (==2)
            true,  // InvestigateDisturbance (null-checks)
            false, // InteriorUseInfo (unconditional)
            true,  // WaitUntilLeaderAreaCodesMatch (no subtask)
        };
        if (!kNullSafe[i]) continue;
        for (int prio : {-1, 0, 3}) {
            Buf ob, rb, op, rp;
            fillPat(ob.b, 0xA8, 0x42);
            put<void*>(ob.b, 0x10, nullptr);
            fillPat(interior.b, sizeof interior.b, 0x60);
            put<void*>(interior.b, 0x20, nullptr);
            put<void*>(ob.b, 0x18, interior.b);
            std::memcpy(rb.b, ob.b, 0xA8);
            fillPat(op.b, sizeof op.b, 0x51);
            std::memcpy(rp.b, op.b, sizeof rp.b);
            g_rec.reset();
            int oret = o(ob.b, op.b, prio, event.b);
            Rec orec = g_rec;
            g_rec.reset();
            int rret = r(rb.b, rp.b, prio, event.b);
            expectBool(c, oret, rret, kMakeAbortableForward[i]);
            expectRecEq(c, orec, g_rec, kMakeAbortableForward[i]);
            c.expectMem(op.b, rp.b, sizeof op.b, kMakeAbortableForward[i]);
        }
    }
}

// ------------------------------------------------------------------
DT_TEST(tasks, tasks_makeabortable_anim,
        "_ZN15CTaskSimpleAnim13MakeAbortableEP4CPediPK6CEvent",
        "_ZN29CTaskSimplePlayHandSignalAnim13MakeAbortableEP4CPediPK6CEvent",
        "_ZN23CTaskSimpleSlideToCoord13MakeAbortableEP4CPediPK6CEvent",
        "_ZN15CTaskSimpleJump13MakeAbortableEP4CPediPK6CEvent",
        "_ZN16CTaskSimplePause13MakeAbortableEP4CPediPK6CEvent",
        "_ZN19CTaskSimpleCarAlign13MakeAbortableEP4CPediPK6CEvent",
        "_ZN39CTaskSimpleCarOpenLockedDoorFromOutside13MakeAbortableEP4CPediPK6CEvent",
        "_ZN19CTaskSimpleCarGetIn13MakeAbortableEP4CPediPK6CEvent",
        "_ZN21CTaskSimpleCarShuffle13MakeAbortableEP4CPediPK6CEvent",
        "_ZN20CTaskSimpleCarGetOut13MakeAbortableEP4CPediPK6CEvent",
        "_ZN21CTaskSimpleBikeJacked13MakeAbortableEP4CPediPK6CEvent") {
    // Seed CTimer::m_snTimeInMilliseconds identically (Pause reads it).
    unsigned* oTime = nullptr;
    unsigned* rTime = nullptr;
    if (!dataPair(c, "_ZN6CTimer22m_snTimeInMillisecondsE", oTime, rTime))
        return;
    const unsigned savedOTime = *oTime, savedRTime = *rTime;

    Buf ped;
    fillPat(ped.b, sizeof ped.b, 0x51);
    const int prios[] = {-1, 0, 1, 2, 3};
    // m_pAnim offset per class (header VALIDATE pins): anim base
    // 0x10, Jump 0x38, Car*/BikeJacked 0x18, Pause has a timer at
    // 0x10 instead (-1 = no anim pointer to plant).
    const int animOffsets[] = {0x10, 0x10, 0x10, 0x38, -1,
                               0x18, 0x18, 0x18, 0x18, 0x18, 0x18};
    for (int i = 0; i < kNumMakeAbortableAnim; ++i) {
        const int animOff = animOffsets[i];
        AbortFn o, r;
        if (!c.pair(kMakeAbortableAnim[i], o, r)) continue;
        for (int iter = 0; iter < 220; ++iter) {
            const int prio = prios[iter % 5];
            const bool hasAnim = (iter % 3) != 0;
            const unsigned char flags18 =
                static_cast<unsigned char>(c.irand(0, 255));
            const unsigned char flags88 =
                static_cast<unsigned char>(c.irand(0, 255));
            const int eventKind = iter % 4; // 0 null, 1 type!=32, 2 type32+401, 3 type32+other
            const unsigned timeVal = static_cast<unsigned>(c.rng());
            auto setup = [&](Buf& buf, Buf& anim, Buf& event, FakeTask& evTask) {
                fillPat(buf.b, 0xA8, 0x30 + iter);
                fillPat(anim.b, sizeof anim.b, 0x70 + iter);
                // CAnimBlendAssociation: blendDelta +0x34, flags +0x46.
                // Flag 0x10 set: blend-out path, no BlendAnimation call.
                put<float>(anim.b, 0x30, c.frand(-2, 2));
                put<float>(anim.b, 0x34, c.frand(-2, 2));
                put<unsigned short>(anim.b, 0x46,
                                    static_cast<unsigned short>(
                                        0x10 | c.irand(0, 0xFFEF)));
                if (animOff >= 0)
                    put<void*>(buf.b, animOff,
                               hasAnim ? static_cast<void*>(anim.b)
                                       : nullptr); // m_pAnim
                if (animOff == 0x10)
                    buf.b[0x18] = flags18; // anim flag bits
                buf.b[0x88] = flags88; // SlideToCoord flag byte
                // Timer fields (Pause): start +0x10 overlaps m_pAnim slot;
                // both sides see identical bytes either way.
                evTask.init(eventKind == 2 ? 401 : 999);
                fillPat(event.b, sizeof event.b, 0x52);
                put<void*>(event.b, 0x00, g_fakeEventVtable);
                put<int>(event.b, 0x10, eventKind >= 2 ? 32 : 7);
                put<void*>(event.b, 0x18,
                           eventKind >= 2 ? evTask.ptr() : nullptr);
            };
            Buf ob, rb, oa, ra, oe, re;
            FakeTask oTask, rTask;
            // Identical inputs: build once, copy (anim/event pointers in
            // the object must point at each side's own copy, so rebuild
            // with the same rng state by reseeding).
            auto rngState = c.rng;
            setup(ob, oa, oe, oTask);
            c.rng = rngState;
            setup(rb, ra, re, rTask);
            // evTask pointers differ per side; the event task pointer
            // field itself is not compared, only behaviour.
            *oTime = timeVal;
            *rTime = timeVal;
            int oret = o(ob.b, ped.b, prio, eventKind ? oe.b : nullptr);
            int rret = r(rb.b, ped.b, prio, eventKind ? re.b : nullptr);
            expectBool(c, oret, rret, kMakeAbortableAnim[i]);
            // m_pAnim points at each side's own anim copy;
            // null-ness must match, then normalise the pointer out.
            if (animOff >= 0) {
                c.check((get<void*>(ob.b, animOff) == nullptr) ==
                            (get<void*>(rb.b, animOff) == nullptr),
                        kMakeAbortableAnim[i]);
                put<void*>(ob.b, animOff, nullptr);
                put<void*>(rb.b, animOff, nullptr);
            }
            c.expectMem(ob.b, rb.b, 0xA8, kMakeAbortableAnim[i]);
            // Anim association: m_cb (+0x50) is a per-library function
            // pointer; check null-ness matches, then normalise it out.
            void* ocb = get<void*>(oa.b, 0x50);
            void* rcb = get<void*>(ra.b, 0x50);
            // Only meaningful when SetFinishCallback ran; sentinel bytes
            // otherwise. Compare changed-vs-sentinel state instead:
            Buf sentinel;
            fillPat(sentinel.b, sizeof sentinel.b, 0x70 + iter);
            void* scb = get<void*>(sentinel.b, 0x50);
            c.check((ocb == scb) == (rcb == scb), kMakeAbortableAnim[i]);
            put<void*>(oa.b, 0x50, nullptr);
            put<void*>(ra.b, 0x50, nullptr);
            c.expectMem(oa.b, ra.b, sizeof oa.b, kMakeAbortableAnim[i]);
        }
    }
    *oTime = savedOTime;
    *rTime = savedRTime;
}

// ------------------------------------------------------------------
DT_TEST(tasks, tasks_base,
        "_ZN5CTaskC2Ev",
        "_ZN5CTaskD1Ev",
        "_ZN5CTaskD2Ev",
        "_ZN5CTask9StopTimerEPK6CEvent",
        "_ZN5CTask10IsGoToTaskEPKS_",
        "_ZN11CTaskSimpleC2Ev",
        "_ZN11CTaskSimpleD1Ev",
        "_ZN11CTaskSimpleD2Ev",
        "_ZNK11CTaskSimple10GetSubTaskEv",
        "_ZNK11CTaskSimple12IsSimpleTaskEv",
        "_ZN11CTaskSimple14SetPedPositionEP4CPed",
        "_ZN12CTaskComplexC2Ev",
        "_ZN12CTaskComplexD1Ev",
        "_ZN12CTaskComplexD2Ev",
        "_ZNK12CTaskComplex10GetSubTaskEv",
        "_ZNK12CTaskComplex12IsSimpleTaskEv",
        "_ZN12CTaskComplex10SetSubTaskEP5CTask") {
    Buf ped, event;
    fillPat(ped.b, sizeof ped.b, 0x51);
    fillPat(event.b, sizeof event.b, 0x52);

    // CTask C2 / D1 / D2 / StopTimer
    {
        VoidFn oC, rC, oD1, rD1, oD2, rD2;
        using StopFn = void (*)(void*, const void*);
        StopFn oStop, rStop;
        if (!c.pair("_ZN5CTaskC2Ev", oC, rC)) return;
        if (!c.pair("_ZN5CTaskD1Ev", oD1, rD1)) return;
        if (!c.pair("_ZN5CTaskD2Ev", oD2, rD2)) return;
        if (!c.pair("_ZN5CTask9StopTimerEPK6CEvent", oStop, rStop)) return;
        for (unsigned seed : {0u, 0xA5u, 0xFFu}) {
            Buf ob, rb;
            fillPat(ob.b, 0xA8, seed);
            std::memcpy(rb.b, ob.b, 0xA8);
            oC(ob.b); rC(rb.b);
            expectObj(c, ob.b, rb.b, 0xA8, "CTask C2");
            fillPat(ob.b, 0xA8, seed + 1);
            std::memcpy(rb.b, ob.b, 0xA8);
            oD1(ob.b); rD1(rb.b);
            expectObj(c, ob.b, rb.b, 0xA8, "CTask D1");
            fillPat(ob.b, 0xA8, seed + 2);
            std::memcpy(rb.b, ob.b, 0xA8);
            oD2(ob.b); rD2(rb.b);
            expectObj(c, ob.b, rb.b, 0xA8, "CTask D2");
            fillPat(ob.b, 0xA8, seed + 3);
            std::memcpy(rb.b, ob.b, 0xA8);
            oStop(ob.b, event.b); rStop(rb.b, event.b);
            c.expectMem(ob.b, rb.b, 0xA8, "CTask::StopTimer");
            oStop(ob.b, nullptr); rStop(rb.b, nullptr);
            c.expectMem(ob.b, rb.b, 0xA8, "CTask::StopTimer null");
        }
    }
    // CTask::IsGoToTask (GetTaskType called once for 900, twice else)
    {
        using GoToFn = int (*)(const void*);
        GoToFn o, r;
        if (!c.pair("_ZN5CTask10IsGoToTaskEPKS_", o, r)) return;
        const int types[] = {899, 900, 901, 925, 926, 927, 0, -1, 200};
        for (int t : types) {
            FakeTask task;
            task.init(t);
            g_rec.reset();
            int oret = o(task.ptr());
            Rec orec = g_rec;
            g_rec.reset();
            int rret = r(task.ptr());
            expectBool(c, oret, rret, "CTask::IsGoToTask");
            expectRecEq(c, orec, g_rec, "CTask::IsGoToTask calls");
        }
        for (int i = 0; i < 200; ++i) {
            FakeTask task;
            task.init(c.irand(-100, 2000));
            g_rec.reset();
            int oret = o(task.ptr());
            Rec orec = g_rec;
            g_rec.reset();
            int rret = r(task.ptr());
            expectBool(c, oret, rret, "CTask::IsGoToTask random");
            expectRecEq(c, orec, g_rec, "CTask::IsGoToTask random calls");
        }
    }
    // CTaskSimple
    {
        VoidFn oC, rC, oD1, rD1, oD2, rD2;
        using GetSubFn = void* (*)(const void*);
        GetSubFn oSub, rSub;
        IntFn oSimple, rSimple;
        IntPedFn oSetPos, rSetPos;
        if (!c.pair("_ZN11CTaskSimpleC2Ev", oC, rC)) return;
        if (!c.pair("_ZN11CTaskSimpleD1Ev", oD1, rD1)) return;
        if (!c.pair("_ZN11CTaskSimpleD2Ev", oD2, rD2)) return;
        if (!c.pair("_ZNK11CTaskSimple10GetSubTaskEv", oSub, rSub)) return;
        if (!c.pair("_ZNK11CTaskSimple12IsSimpleTaskEv", oSimple, rSimple)) return;
        if (!c.pair("_ZN11CTaskSimple14SetPedPositionEP4CPed", oSetPos, rSetPos))
            return;
        for (unsigned seed : {0u, 0xA5u, 0xFFu}) {
            Buf ob, rb;
            fillPat(ob.b, 0xA8, seed);
            std::memcpy(rb.b, ob.b, 0xA8);
            oC(ob.b); rC(rb.b);
            expectObj(c, ob.b, rb.b, 0xA8, "CTaskSimple C2");
            fillPat(ob.b, 0xA8, seed + 1);
            std::memcpy(rb.b, ob.b, 0xA8);
            oD1(ob.b); rD1(rb.b);
            expectObj(c, ob.b, rb.b, 0xA8, "CTaskSimple D1");
            fillPat(ob.b, 0xA8, seed + 2);
            std::memcpy(rb.b, ob.b, 0xA8);
            oD2(ob.b); rD2(rb.b);
            expectObj(c, ob.b, rb.b, 0xA8, "CTaskSimple D2");
            fillPat(ob.b, 0xA8, seed + 3);
            c.check(oSub(ob.b) == rSub(ob.b), "CTaskSimple::GetSubTask");
            expectBool(c, oSimple(ob.b), rSimple(ob.b),
                       "CTaskSimple::IsSimpleTask");
            std::memcpy(rb.b, ob.b, 0xA8);
            expectBool(c, oSetPos(ob.b, ped.b), rSetPos(rb.b, ped.b),
                       "CTaskSimple::SetPedPosition");
            expectBool(c, oSetPos(ob.b, nullptr), rSetPos(rb.b, nullptr),
                       "CTaskSimple::SetPedPosition null");
            c.expectMem(ob.b, rb.b, 0xA8, "CTaskSimple::SetPedPosition mem");
        }
    }
    // CTaskComplex
    {
        VoidFn oC, rC, oD1, rD1, oD2, rD2;
        using GetSubFn = void* (*)(const void*);
        GetSubFn oSub, rSub;
        IntFn oSimple, rSimple;
        using SetSubFn = void (*)(void*, void*);
        SetSubFn oSet, rSet;
        if (!c.pair("_ZN12CTaskComplexC2Ev", oC, rC)) return;
        if (!c.pair("_ZN12CTaskComplexD1Ev", oD1, rD1)) return;
        if (!c.pair("_ZN12CTaskComplexD2Ev", oD2, rD2)) return;
        if (!c.pair("_ZNK12CTaskComplex10GetSubTaskEv", oSub, rSub)) return;
        if (!c.pair("_ZNK12CTaskComplex12IsSimpleTaskEv", oSimple, rSimple))
            return;
        if (!c.pair("_ZN12CTaskComplex10SetSubTaskEP5CTask", oSet, rSet)) return;
        for (unsigned seed : {0u, 0xA5u, 0xFFu}) {
            Buf ob, rb;
            fillPat(ob.b, 0xA8, seed);
            std::memcpy(rb.b, ob.b, 0xA8);
            oC(ob.b); rC(rb.b);
            expectObj(c, ob.b, rb.b, 0xA8, "CTaskComplex C2");
            // D1/D2 with fake subtask and with null subtask.
            for (int withSub : {0, 1}) {
                FakeTask sub;
                sub.init(31337);
                fillPat(ob.b, 0xA8, seed + 1);
                put<void*>(ob.b, 0x10, withSub ? sub.ptr() : nullptr);
                std::memcpy(rb.b, ob.b, 0xA8);
                g_rec.reset(); oD1(ob.b); Rec orec = g_rec;
                g_rec.reset(); rD1(rb.b);
                expectObj(c, ob.b, rb.b, 0xA8, "CTaskComplex D1");
                expectRecEq(c, orec, g_rec, "CTaskComplex D1 delete");
                fillPat(ob.b, 0xA8, seed + 2);
                put<void*>(ob.b, 0x10, withSub ? sub.ptr() : nullptr);
                std::memcpy(rb.b, ob.b, 0xA8);
                g_rec.reset(); oD2(ob.b); orec = g_rec;
                g_rec.reset(); rD2(rb.b);
                expectObj(c, ob.b, rb.b, 0xA8, "CTaskComplex D2");
                expectRecEq(c, orec, g_rec, "CTaskComplex D2 delete");
            }
            fillPat(ob.b, 0xA8, seed + 3);
            FakeTask sub;
            sub.init(1);
            put<void*>(ob.b, 0x10, sub.ptr());
            c.check(oSub(ob.b) == rSub(ob.b), "CTaskComplex::GetSubTask");
            expectBool(c, oSimple(ob.b), rSimple(ob.b),
                       "CTaskComplex::IsSimpleTask");
        }
        // SetSubTask scenarios.
        for (int scen = 0; scen < 5; ++scen) {
            FakeTask oldSub, newSub;
            oldSub.init(100);
            newSub.init(200);
            put<void*>(newSub.b, 0x08, ped.b); // parent sentinel
            auto setup = [&](Buf& buf) {
                fillPat(buf.b, 0xA8, 0x20 + scen);
                void* oldPtr = (scen == 0 || scen == 4) ? nullptr
                                                        : oldSub.ptr();
                put<void*>(buf.b, 0x10, oldPtr);
            };
            void* arg = scen == 0 ? newSub.ptr()
                        : scen == 1 ? newSub.ptr()
                        : scen == 2 ? oldSub.ptr()   // same-pointer no-op
                        : scen == 3 ? nullptr
                                    : nullptr;       // null -> null
            Buf ob, rb;
            setup(ob);
            setup(rb);
            g_rec.reset(); oSet(ob.b, arg); Rec orec = g_rec;
            // Parent field of newSub may have been set to ob; record and
            // reset before the rev call so both see the same start.
            void* oParent = get<void*>(newSub.b, 0x08);
            put<void*>(newSub.b, 0x08, ped.b);
            g_rec.reset(); rSet(rb.b, arg);
            void* rParent = get<void*>(newSub.b, 0x08);
            expectObj(c, ob.b, rb.b, 0xA8, "CTaskComplex::SetSubTask");
            expectRecEq(c, orec, g_rec, "CTaskComplex::SetSubTask delete");
            // Parent must be `this` (per-side buffer) or untouched.
            c.check((oParent == ob.b) == (rParent == rb.b),
                    "CTaskComplex::SetSubTask parent");
            if (oParent != ob.b)
                c.check(oParent == rParent, "CTaskComplex::SetSubTask parent val");
        }
    }
}

// ------------------------------------------------------------------
DT_TEST(tasks, tasks_pools,
        "_ZN5CTasknwEm",
        "_ZN5CTaskdlEPv",
        "_ZN5CTask9IsTaskPtrEPv",
        "_ZN14CTaskAllocatornwEm",
        "_ZN14CTaskAllocatordlEPv",
        "_ZN14CTaskAllocator10IsFinishedEP21CPedGroupIntelligence",
        "_ZN14CTaskAllocator12ProcessGroupEP21CPedGroupIntelligence",
        "_ZN14CTaskAllocator5AbortEv",
        "_ZN14CTaskAllocatorD2Ev") {
    using NewFn = void* (*)(size_t);
    using DeleteFn = void (*)(void*);
    struct PoolKind {
        const char* name;
        const char* global;
        const char* newSym;
        const char* deleteSym;
        int stride;
    };
    const PoolKind kinds[] = {
        {"CTask", "_ZN6CPools12ms_pTaskPoolE", "_ZN5CTasknwEm",
         "_ZN5CTaskdlEPv", 0xA8},
        {"CTaskAllocator", "_ZN6CPools21ms_pTaskAllocatorPoolE",
         "_ZN14CTaskAllocatornwEm", "_ZN14CTaskAllocatordlEPv", 0x30},
    };
    for (const auto& kind : kinds) {
        NewFn oNew, rNew;
        DeleteFn oDel, rDel;
        if (!c.pair(kind.newSym, oNew, rNew)) continue;
        if (!c.pair(kind.deleteSym, oDel, rDel)) continue;
        FakePool op, rp;
        if (!op.install(c, kind.global, true)) continue;
        if (!rp.install(c, kind.global, false)) { op.restore(); continue; }
        // Scenario sweep: pool size / free index / occupancy pattern,
        // then a fixed op sequence of new/delete on both sides.
        for (int scen = 0; scen < 60; ++scen) {
            const int n = 1 + (scen % 8);
            unsigned char flagInit[16];
            for (int i = 0; i < n; ++i) {
                bool freeSlot = ((scen >> (i % 5)) & 1) || i == scen % n;
                if (scen % 7 == 6) freeSlot = false; // full pool
                flagInit[i] = static_cast<unsigned char>(
                    (freeSlot ? 0x80 : 0x00) | ((i * 13 + scen) & 0x7F));
            }
            const int freeIndex = (scen % (n + 2)) - 1; // -1 .. n
            if (freeIndex >= n && scen % 3) continue;   // keep some wrap cases sane
            op.reset(kind.stride, n, freeIndex, flagInit, 0x10 + scen);
            rp.reset(kind.stride, n, freeIndex, flagInit, 0x10 + scen);
            int oSlots[16], rSlots[16];
            int nAlloc = 0;
            for (int step = 0; step < 24; ++step) {
                if (step % 5 == 4 && nAlloc > 0) {
                    // Delete the oldest live allocation.
                    int oi = oSlots[0], ri = rSlots[0];
                    if (oi >= 0)
                        oDel(op.storage + oi * kind.stride);
                    if (ri >= 0)
                        rDel(rp.storage + ri * kind.stride);
                    for (int i = 1; i < nAlloc; ++i) {
                        oSlots[i - 1] = oSlots[i];
                        rSlots[i - 1] = rSlots[i];
                    }
                    --nAlloc;
                } else {
                    size_t sz = step % 4 == 0 ? 0 : step % 4 == 1 ? 1
                                : step % 4 == 2 ? 0xA8 : 9999;
                    void* oRet = oNew(sz);
                    void* rRet = rNew(sz);
                    int oi = op.indexOf(oRet), ri = rp.indexOf(rRet);
                    c.expectEq<int>(oi, ri, kind.newSym);
                    if (nAlloc < 16) {
                        oSlots[nAlloc] = oi;
                        rSlots[nAlloc] = ri;
                        ++nAlloc;
                    }
                }
                expectPoolEq(c, op, rp, kind.name);
            }
            // Storage must be untouched by alloc/free bookkeeping.
            c.expectMem(op.storage, rp.storage,
                        static_cast<size_t>(n) * kind.stride, kind.name);
        }
        op.restore();
        rp.restore();
    }
    // CTask::IsTaskPtr over a fake task pool.
    {
        using IsPtrFn = int (*)(void*);
        IsPtrFn o, r;
        if (c.pair("_ZN5CTask9IsTaskPtrEPv", o, r)) {
            FakePool op, rp;
            if (op.install(c, "_ZN6CPools12ms_pTaskPoolE", true) &&
                rp.install(c, "_ZN6CPools12ms_pTaskPoolE", false)) {
                for (int scen = 0; scen < 40; ++scen) {
                    const int n = 1 + (scen % 8);
                    unsigned char flagInit[16];
                    for (int i = 0; i < n; ++i)
                        flagInit[i] = static_cast<unsigned char>(
                            (((scen >> (i % 4)) & 1) ? 0x80 : 0x00) |
                            ((i * 7 + scen) & 0x7F));
                    op.reset(0xA8, n, 0, flagInit, 0x20);
                    rp.reset(0xA8, n, 0, flagInit, 0x20);
                    auto probe = [&](int off) {
                        void* oPtr = off < 0 ? nullptr
                                             : static_cast<void*>(op.storage + off);
                        void* rPtr = off < 0 ? nullptr
                                             : static_cast<void*>(rp.storage + off);
                        expectBool(c, o(oPtr), r(rPtr), "CTask::IsTaskPtr");
                    };
                    probe(-1);
                    for (int i = 0; i <= n; ++i) {
                        probe(i * 0xA8);       // slot starts (+ past end)
                        probe(i * 0xA8 + 8);   // interior
                        probe(i * 0xA8 + 0xA7);
                    }
                    Buf outside;
                    expectBool(c, o(outside.b), r(outside.b),
                               "CTask::IsTaskPtr outside");
                }
            }
            op.restore();
            rp.restore();
        }
    }
    // CTaskAllocator misc: IsFinished / ProcessGroup / Abort / D2.
    {
        using IsFinFn = int (*)(void*, void*);
        using ProcGrpFn = void* (*)(void*, void*);
        IsFinFn oFin, rFin;
        ProcGrpFn oGrp, rGrp;
        VoidFn oAbort, rAbort, oD2, rD2;
        if (c.pair("_ZN14CTaskAllocator10IsFinishedEP21CPedGroupIntelligence",
                   oFin, rFin) &&
            c.pair("_ZN14CTaskAllocator12ProcessGroupEP21CPedGroupIntelligence",
                   oGrp, rGrp) &&
            c.pair("_ZN14CTaskAllocator5AbortEv", oAbort, rAbort) &&
            c.pair("_ZN14CTaskAllocatorD2Ev", oD2, rD2)) {
            Buf self, intel;
            for (int iter = 0; iter < 200; ++iter) {
                fillPat(self.b, 0xA8, iter);
                std::memset(intel.b, 0, sizeof intel.b);
                // CPedTaskPair[8] at +0x18, stride 0x20, m_pTask +0x08.
                for (int i = 0; i < 8; ++i)
                    if (c.irand(0, 2) == 0)
                        put<void*>(intel.b, 0x18 + i * 0x20 + 0x08, self.b);
                expectBool(c, oFin(self.b, intel.b), rFin(self.b, intel.b),
                           "CTaskAllocator::IsFinished");
                c.check(oGrp(self.b, intel.b) == rGrp(self.b, intel.b),
                        "CTaskAllocator::ProcessGroup");
                Buf ob, rb;
                fillPat(ob.b, 0xA8, iter + 1);
                std::memcpy(rb.b, ob.b, 0xA8);
                oAbort(ob.b); rAbort(rb.b);
                c.expectMem(ob.b, rb.b, 0xA8, "CTaskAllocator::Abort");
                fillPat(ob.b, 0xA8, iter + 2);
                std::memcpy(rb.b, ob.b, 0xA8);
                oD2(ob.b); rD2(rb.b);
                expectObj(c, ob.b, rb.b, 0xA8, "CTaskAllocator D2");
            }
        }
    }
}

// ------------------------------------------------------------------
// leaf ctor / Clone / dtor driver (tables generated from the ledger)
namespace {
struct Leaf {
    const char* name;
    int size;
    int ctorKind; // 0 none,1 void,2 bool,3 int,4 uchar,5 int+bool,6 standstill
    int dtorKind; // 0 none,1 fake subtask at +0x10,2 zero +0x10..0x20
    const char* ctor1;
    const char* ctor2;
    const char* clone;
    const char* d1;
    const char* d2;
};
const Leaf kLeafA[] = {
    {"CTaskSimpleNone", 16, 0, 0, nullptr, nullptr, "_ZNK15CTaskSimpleNone5CloneEv", nullptr, nullptr},
    {"CTaskSimpleUninterruptable", 16, 0, 0, nullptr, nullptr, "_ZNK26CTaskSimpleUninterruptable5CloneEv", nullptr, nullptr},
    {"CTaskSimplePause", 32, 0, 0, nullptr, nullptr, "_ZNK16CTaskSimplePause5CloneEv", nullptr, nullptr},
    {"CTaskSimpleStandStill", 40, 6, 1, "_ZN21CTaskSimpleStandStillC1Eibbf", "_ZN21CTaskSimpleStandStillC2Eibbf", "_ZNK21CTaskSimpleStandStill5CloneEv", "_ZN21CTaskSimpleStandStillD1Ev", "_ZN21CTaskSimpleStandStillD2Ev"},
    {"CTaskComplexBeStill", 24, 0, 0, nullptr, nullptr, "_ZNK19CTaskComplexBeStill5CloneEv", nullptr, nullptr},
    {"CTaskSimpleSetStayInSamePlace", 24, 2, 1, "_ZN29CTaskSimpleSetStayInSamePlaceC1Eb", "_ZN29CTaskSimpleSetStayInSamePlaceC2Eb", "_ZNK29CTaskSimpleSetStayInSamePlace5CloneEv", "_ZN29CTaskSimpleSetStayInSamePlaceD1Ev", "_ZN29CTaskSimpleSetStayInSamePlaceD2Ev"},
    {"CTaskSimpleSetKindaStayInSamePlace", 24, 2, 1, "_ZN34CTaskSimpleSetKindaStayInSamePlaceC1Eb", "_ZN34CTaskSimpleSetKindaStayInSamePlaceC2Eb", "_ZNK34CTaskSimpleSetKindaStayInSamePlace5CloneEv", "_ZN34CTaskSimpleSetKindaStayInSamePlaceD1Ev", "_ZN34CTaskSimpleSetKindaStayInSamePlaceD2Ev"},
    {"CTaskSimpleDuckToggle", 24, 3, 1, "_ZN21CTaskSimpleDuckToggleC1Ei", "_ZN21CTaskSimpleDuckToggleC2Ei", "_ZNK21CTaskSimpleDuckToggle5CloneEv", "_ZN21CTaskSimpleDuckToggleD1Ev", "_ZN21CTaskSimpleDuckToggleD2Ev"},
    {"CTaskSimpleDrownInCar", 16, 1, 1, "_ZN21CTaskSimpleDrownInCarC1Ev", "_ZN21CTaskSimpleDrownInCarC2Ev", "_ZNK21CTaskSimpleDrownInCar5CloneEv", "_ZN21CTaskSimpleDrownInCarD1Ev", "_ZN21CTaskSimpleDrownInCarD2Ev"},
    {"CTaskSimpleDead", 24, 5, 1, "_ZN15CTaskSimpleDeadC1Eib", "_ZN15CTaskSimpleDeadC2Eib", "_ZNK15CTaskSimpleDead5CloneEv", "_ZN15CTaskSimpleDeadD1Ev", "_ZN15CTaskSimpleDeadD2Ev"},
    {"CTaskComplexObserveTrafficLights", 40, 1, 1, "_ZN32CTaskComplexObserveTrafficLightsC1Ev", "_ZN32CTaskComplexObserveTrafficLightsC2Ev", "_ZNK32CTaskComplexObserveTrafficLights5CloneEv", "_ZN32CTaskComplexObserveTrafficLightsD1Ev", "_ZN32CTaskComplexObserveTrafficLightsD2Ev"},
    {"CTaskComplexWaitForDryWeather", 24, 1, 1, "_ZN29CTaskComplexWaitForDryWeatherC1Ev", "_ZN29CTaskComplexWaitForDryWeatherC2Ev", "_ZNK29CTaskComplexWaitForDryWeather5CloneEv", "_ZN29CTaskComplexWaitForDryWeatherD1Ev", "_ZN29CTaskComplexWaitForDryWeatherD2Ev"},
    {"CTaskComplexWaitForBus", 32, 1, 1, "_ZN22CTaskComplexWaitForBusC1Ev", "_ZN22CTaskComplexWaitForBusC2Ev", "_ZNK22CTaskComplexWaitForBus5CloneEv", "_ZN22CTaskComplexWaitForBusD1Ev", "_ZN22CTaskComplexWaitForBusD2Ev"},
    {"CTaskSimpleWaitForBus", 24, 1, 1, "_ZN21CTaskSimpleWaitForBusC1Ev", "_ZN21CTaskSimpleWaitForBusC2Ev", "_ZNK21CTaskSimpleWaitForBus5CloneEv", "_ZN21CTaskSimpleWaitForBusD1Ev", "_ZN21CTaskSimpleWaitForBusD2Ev"},
    {"CTaskSimpleWaitForPizza", 32, 1, 1, "_ZN23CTaskSimpleWaitForPizzaC1Ev", "_ZN23CTaskSimpleWaitForPizzaC2Ev", "_ZNK23CTaskSimpleWaitForPizza5CloneEv", "_ZN23CTaskSimpleWaitForPizzaD1Ev", "_ZN23CTaskSimpleWaitForPizzaD2Ev"},
};
const Leaf kLeafB[] = {
    {"CTaskComplexOnFire", 24, 1, 1, "_ZN18CTaskComplexOnFireC1Ev", "_ZN18CTaskComplexOnFireC2Ev", "_ZNK18CTaskComplexOnFire5CloneEv", "_ZN18CTaskComplexOnFireD1Ev", "_ZN18CTaskComplexOnFireD2Ev"},
    {"CTaskSimpleClearLookAt", 16, 1, 1, "_ZN22CTaskSimpleClearLookAtC1Ev", "_ZN22CTaskSimpleClearLookAtC2Ev", "_ZNK22CTaskSimpleClearLookAt5CloneEv", "_ZN22CTaskSimpleClearLookAtD1Ev", "_ZN22CTaskSimpleClearLookAtD2Ev"},
    {"CTaskComplexUseGoggles", 24, 1, 1, "_ZN22CTaskComplexUseGogglesC1Ev", "_ZN22CTaskComplexUseGogglesC2Ev", "_ZNK22CTaskComplexUseGoggles5CloneEv", "_ZN22CTaskComplexUseGogglesD1Ev", "_ZN22CTaskComplexUseGogglesD2Ev"},
    {"CTaskComplexInWater", 24, 1, 1, "_ZN19CTaskComplexInWaterC1Ev", "_ZN19CTaskComplexInWaterC2Ev", "_ZNK19CTaskComplexInWater5CloneEv", "_ZN19CTaskComplexInWaterD1Ev", "_ZN19CTaskComplexInWaterD2Ev"},
    {"CTaskComplexEnterAnyCarAsDriver", 24, 1, 1, "_ZN31CTaskComplexEnterAnyCarAsDriverC1Ev", "_ZN31CTaskComplexEnterAnyCarAsDriverC2Ev", "_ZNK31CTaskComplexEnterAnyCarAsDriver5CloneEv", "_ZN31CTaskComplexEnterAnyCarAsDriverD1Ev", "_ZN31CTaskComplexEnterAnyCarAsDriverD2Ev"},
    {"CTaskComplexMoveBackAndJump", 24, 1, 1, "_ZN27CTaskComplexMoveBackAndJumpC1Ev", "_ZN27CTaskComplexMoveBackAndJumpC2Ev", "_ZNK27CTaskComplexMoveBackAndJump5CloneEv", "_ZN27CTaskComplexMoveBackAndJumpD1Ev", "_ZN27CTaskComplexMoveBackAndJumpD2Ev"},
    {"CTaskComplexGetUpAndStandStill", 24, 1, 1, "_ZN30CTaskComplexGetUpAndStandStillC1Ev", "_ZN30CTaskComplexGetUpAndStandStillC2Ev", "_ZNK30CTaskComplexGetUpAndStandStill5CloneEv", "_ZN30CTaskComplexGetUpAndStandStillD1Ev", "_ZN30CTaskComplexGetUpAndStandStillD2Ev"},
    {"CTaskComplexStuckInAir", 24, 1, 1, "_ZN22CTaskComplexStuckInAirC1Ev", "_ZN22CTaskComplexStuckInAirC2Ev", "_ZNK22CTaskComplexStuckInAir5CloneEv", "_ZN22CTaskComplexStuckInAirD1Ev", "_ZN22CTaskComplexStuckInAirD2Ev"},
    {"CTaskSimpleDoHandSignal", 24, 1, 1, "_ZN23CTaskSimpleDoHandSignalC1Ev", "_ZN23CTaskSimpleDoHandSignalC2Ev", "_ZNK23CTaskSimpleDoHandSignal5CloneEv", "_ZN23CTaskSimpleDoHandSignalD1Ev", "_ZN23CTaskSimpleDoHandSignalD2Ev"},
    {"CTaskComplexGangJoinRespond", 32, 4, 0, "_ZN27CTaskComplexGangJoinRespondC1Eh", "_ZN27CTaskComplexGangJoinRespondC2Eh", "_ZNK27CTaskComplexGangJoinRespond5CloneEv", nullptr, nullptr},
    {"CTaskSimpleTurn180", 32, 1, 2, "_ZN18CTaskSimpleTurn180C1Ev", "_ZN18CTaskSimpleTurn180C2Ev", "_ZNK18CTaskSimpleTurn1805CloneEv", "_ZN18CTaskSimpleTurn180D1Ev", "_ZN18CTaskSimpleTurn180D2Ev"},
    {"CTaskSimpleGetUp", 32, 1, 2, "_ZN16CTaskSimpleGetUpC1Ev", "_ZN16CTaskSimpleGetUpC2Ev", "_ZNK16CTaskSimpleGetUp5CloneEv", "_ZN16CTaskSimpleGetUpD1Ev", "_ZN16CTaskSimpleGetUpD2Ev"},
    {"CTaskSimpleShakeFist", 32, 1, 2, "_ZN20CTaskSimpleShakeFistC1Ev", "_ZN20CTaskSimpleShakeFistC2Ev", "_ZNK20CTaskSimpleShakeFist5CloneEv", "_ZN20CTaskSimpleShakeFistD1Ev", "_ZN20CTaskSimpleShakeFistD2Ev"},
    {"CTaskComplexExtinguishFires", 32, 1, 1, "_ZN27CTaskComplexExtinguishFiresC1Ev", "_ZN27CTaskComplexExtinguishFiresC2Ev", "_ZNK27CTaskComplexExtinguishFires5CloneEv", "_ZN27CTaskComplexExtinguishFiresD1Ev", "_ZN27CTaskComplexExtinguishFiresD2Ev"},
    {"CTaskSimpleTired", 40, 3, 1, "_ZN16CTaskSimpleTiredC1Ei", "_ZN16CTaskSimpleTiredC2Ei", "_ZNK16CTaskSimpleTired5CloneEv", "_ZN16CTaskSimpleTiredD1Ev", "_ZN16CTaskSimpleTiredD2Ev"},
    {"CTaskComplexHitResponse", 32, 3, 1, "_ZN23CTaskComplexHitResponseC1Ei", "_ZN23CTaskComplexHitResponseC2Ei", "_ZNK23CTaskComplexHitResponse5CloneEv", "_ZN23CTaskComplexHitResponseD1Ev", "_ZN23CTaskComplexHitResponseD2Ev"},
    {"CTaskComplexHitByGunResponse", 32, 3, 1, "_ZN28CTaskComplexHitByGunResponseC1Ei", "_ZN28CTaskComplexHitByGunResponseC2Ei", "_ZNK28CTaskComplexHitByGunResponse5CloneEv", "_ZN28CTaskComplexHitByGunResponseD1Ev", "_ZN28CTaskComplexHitByGunResponseD2Ev"},
};

void runLeaf(dt::Ctx& c, const Leaf& leaf, FakePool& op, FakePool& rp) {
    // --- ctor (C1 and C2) on sentinel buffers
    if (leaf.ctorKind) {
        const char* ctors[2] = {leaf.ctor1, leaf.ctor2};
        for (const char* sym : ctors) {
            void* oFn = c.origFn(sym);
            void* rFn = c.revFn(sym);
            if (!oFn || !rFn) { c.check(false, sym); continue; }
            for (int iter = 0; iter < 60; ++iter) {
                Buf ob, rb;
                fillPat(ob.b, 0xA8, iter * 3 + leaf.size);
                std::memcpy(rb.b, ob.b, 0xA8);
                const int a = iter == 0 ? 0 : iter == 1 ? 1 : iter == 2 ? -1
                              : iter == 3 ? 2147483647 : c.irand(-100000, 100000);
                const int bArg = iter % 2; // bool arg: 0/1 (out-of-range is ABI UB;
                // stored-byte quirks are probed via Clone instead)
                const float f = iter == 0 ? 0.0f : iter == 1 ? -0.0f
                                : c.frand(-100, 100);
                auto call = [&](void* fn, unsigned char* buf) {
                    switch (leaf.ctorKind) {
                    case 1: reinterpret_cast<void (*)(void*)>(fn)(buf); break;
                    case 2: reinterpret_cast<void (*)(void*, int)>(fn)(buf, bArg); break;
                    case 3: reinterpret_cast<void (*)(void*, int)>(fn)(buf, a); break;
                    case 4: reinterpret_cast<void (*)(void*, int)>(fn)(buf, a & 0xFF); break;
                    case 5: reinterpret_cast<void (*)(void*, int, int)>(fn)(buf, a, bArg); break;
                    case 6: reinterpret_cast<void (*)(void*, int, int, int, float)>(fn)(
                                buf, a, bArg, (iter + 1) % 2, f); break;
                    }
                };
                call(oFn, ob.b);
                call(rFn, rb.b);
                expectObj(c, ob.b, rb.b, 0xA8, sym);
            }
        }
    }
    // --- Clone from random-filled source into the fake pool
    {
        using CloneFn = void* (*)(const void*);
        CloneFn o, r;
        if (c.pair(leaf.clone, o, r)) {
            for (int iter = 0; iter < 60; ++iter) {
                Buf src;
                if (iter < 3)
                    fillPat(src.b, 0xA8, iter * 0x55);
                else
                    fillRand(c, src.b, 0xA8);
                const int n = 8;
                unsigned char flagInit[16];
                for (int i = 0; i < n; ++i)
                    flagInit[i] = static_cast<unsigned char>(
                        0x80 | ((i * 11 + iter) & 0x7F));
                const int freeIndex = (iter % (n + 1)) - 1;
                op.reset(0xA8, n, freeIndex, flagInit, 0x33 + iter);
                rp.reset(0xA8, n, freeIndex, flagInit, 0x33 + iter);
                void* oRet = o(src.b);
                void* rRet = r(src.b);
                int oi = op.indexOf(oRet), ri = rp.indexOf(rRet);
                c.expectEq<int>(oi, ri, leaf.clone);
                expectPoolEq(c, op, rp, leaf.clone);
                if (oi >= 0 && ri >= 0)
                    expectObj(c, op.storage + oi * 0xA8,
                              rp.storage + ri * 0xA8, 0xA8, leaf.clone);
            }
        }
    }
    // --- dtor D1/D2
    if (leaf.dtorKind) {
        const char* dtors[2] = {leaf.d1, leaf.d2};
        for (const char* sym : dtors) {
            VoidFn o, r;
            if (!c.pair(sym, o, r)) continue;
            for (int iter = 0; iter < 12; ++iter) {
                FakeTask sub;
                sub.init(2222);
                Buf ob, rb;
                fillPat(ob.b, 0xA8, iter * 7 + 1);
                if (leaf.dtorKind == 1)
                    put<void*>(ob.b, 0x10, (iter % 3) ? sub.ptr() : nullptr);
                else
                    std::memset(ob.b + 0x10, 0, 0x10); // null m_pAnim area
                std::memcpy(rb.b, ob.b, 0xA8);
                g_rec.reset(); o(ob.b); Rec orec = g_rec;
                g_rec.reset(); r(rb.b);
                expectObj(c, ob.b, rb.b, 0xA8, sym);
                expectRecEq(c, orec, g_rec, sym);
            }
        }
    }
}
bool installTaskPools(dt::Ctx& c, FakePool& op, FakePool& rp) {
    if (!op.install(c, "_ZN6CPools12ms_pTaskPoolE", true)) return false;
    if (!rp.install(c, "_ZN6CPools12ms_pTaskPoolE", false)) {
        op.restore();
        return false;
    }
    return true;
}
} // namespace

DT_TEST(tasks, tasks_leaf_ctor_clone_a,
        "_ZNK15CTaskSimpleNone5CloneEv",
        "_ZNK26CTaskSimpleUninterruptable5CloneEv",
        "_ZNK16CTaskSimplePause5CloneEv",
        "_ZN21CTaskSimpleStandStillC1Eibbf",
        "_ZN21CTaskSimpleStandStillC2Eibbf",
        "_ZNK21CTaskSimpleStandStill5CloneEv",
        "_ZN21CTaskSimpleStandStillD1Ev",
        "_ZN21CTaskSimpleStandStillD2Ev",
        "_ZNK19CTaskComplexBeStill5CloneEv",
        "_ZN29CTaskSimpleSetStayInSamePlaceC1Eb",
        "_ZN29CTaskSimpleSetStayInSamePlaceC2Eb",
        "_ZNK29CTaskSimpleSetStayInSamePlace5CloneEv",
        "_ZN29CTaskSimpleSetStayInSamePlaceD1Ev",
        "_ZN29CTaskSimpleSetStayInSamePlaceD2Ev",
        "_ZN34CTaskSimpleSetKindaStayInSamePlaceC1Eb",
        "_ZN34CTaskSimpleSetKindaStayInSamePlaceC2Eb",
        "_ZNK34CTaskSimpleSetKindaStayInSamePlace5CloneEv",
        "_ZN34CTaskSimpleSetKindaStayInSamePlaceD1Ev",
        "_ZN34CTaskSimpleSetKindaStayInSamePlaceD2Ev",
        "_ZN21CTaskSimpleDuckToggleC1Ei",
        "_ZN21CTaskSimpleDuckToggleC2Ei",
        "_ZNK21CTaskSimpleDuckToggle5CloneEv",
        "_ZN21CTaskSimpleDuckToggleD1Ev",
        "_ZN21CTaskSimpleDuckToggleD2Ev",
        "_ZN21CTaskSimpleDrownInCarC1Ev",
        "_ZN21CTaskSimpleDrownInCarC2Ev",
        "_ZNK21CTaskSimpleDrownInCar5CloneEv",
        "_ZN21CTaskSimpleDrownInCarD1Ev",
        "_ZN21CTaskSimpleDrownInCarD2Ev",
        "_ZN15CTaskSimpleDeadC1Eib",
        "_ZN15CTaskSimpleDeadC2Eib",
        "_ZNK15CTaskSimpleDead5CloneEv",
        "_ZN15CTaskSimpleDeadD1Ev",
        "_ZN15CTaskSimpleDeadD2Ev",
        "_ZN32CTaskComplexObserveTrafficLightsC1Ev",
        "_ZN32CTaskComplexObserveTrafficLightsC2Ev",
        "_ZNK32CTaskComplexObserveTrafficLights5CloneEv",
        "_ZN32CTaskComplexObserveTrafficLightsD1Ev",
        "_ZN32CTaskComplexObserveTrafficLightsD2Ev",
        "_ZN29CTaskComplexWaitForDryWeatherC1Ev",
        "_ZN29CTaskComplexWaitForDryWeatherC2Ev",
        "_ZNK29CTaskComplexWaitForDryWeather5CloneEv",
        "_ZN29CTaskComplexWaitForDryWeatherD1Ev",
        "_ZN29CTaskComplexWaitForDryWeatherD2Ev",
        "_ZN22CTaskComplexWaitForBusC1Ev",
        "_ZN22CTaskComplexWaitForBusC2Ev",
        "_ZNK22CTaskComplexWaitForBus5CloneEv",
        "_ZN22CTaskComplexWaitForBusD1Ev",
        "_ZN22CTaskComplexWaitForBusD2Ev",
        "_ZN21CTaskSimpleWaitForBusC1Ev",
        "_ZN21CTaskSimpleWaitForBusC2Ev",
        "_ZNK21CTaskSimpleWaitForBus5CloneEv",
        "_ZN21CTaskSimpleWaitForBusD1Ev",
        "_ZN21CTaskSimpleWaitForBusD2Ev",
        "_ZN23CTaskSimpleWaitForPizzaC1Ev",
        "_ZN23CTaskSimpleWaitForPizzaC2Ev",
        "_ZNK23CTaskSimpleWaitForPizza5CloneEv",
        "_ZN23CTaskSimpleWaitForPizzaD1Ev",
        "_ZN23CTaskSimpleWaitForPizzaD2Ev") {
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    for (const auto& leaf : kLeafA) runLeaf(c, leaf, op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_leaf_ctor_clone_b,
        "_ZN18CTaskComplexOnFireC1Ev",
        "_ZN18CTaskComplexOnFireC2Ev",
        "_ZNK18CTaskComplexOnFire5CloneEv",
        "_ZN18CTaskComplexOnFireD1Ev",
        "_ZN18CTaskComplexOnFireD2Ev",
        "_ZN22CTaskSimpleClearLookAtC1Ev",
        "_ZN22CTaskSimpleClearLookAtC2Ev",
        "_ZNK22CTaskSimpleClearLookAt5CloneEv",
        "_ZN22CTaskSimpleClearLookAtD1Ev",
        "_ZN22CTaskSimpleClearLookAtD2Ev",
        "_ZN22CTaskComplexUseGogglesC1Ev",
        "_ZN22CTaskComplexUseGogglesC2Ev",
        "_ZNK22CTaskComplexUseGoggles5CloneEv",
        "_ZN22CTaskComplexUseGogglesD1Ev",
        "_ZN22CTaskComplexUseGogglesD2Ev",
        "_ZN19CTaskComplexInWaterC1Ev",
        "_ZN19CTaskComplexInWaterC2Ev",
        "_ZNK19CTaskComplexInWater5CloneEv",
        "_ZN19CTaskComplexInWaterD1Ev",
        "_ZN19CTaskComplexInWaterD2Ev",
        "_ZN31CTaskComplexEnterAnyCarAsDriverC1Ev",
        "_ZN31CTaskComplexEnterAnyCarAsDriverC2Ev",
        "_ZNK31CTaskComplexEnterAnyCarAsDriver5CloneEv",
        "_ZN31CTaskComplexEnterAnyCarAsDriverD1Ev",
        "_ZN31CTaskComplexEnterAnyCarAsDriverD2Ev",
        "_ZN27CTaskComplexMoveBackAndJumpC1Ev",
        "_ZN27CTaskComplexMoveBackAndJumpC2Ev",
        "_ZNK27CTaskComplexMoveBackAndJump5CloneEv",
        "_ZN27CTaskComplexMoveBackAndJumpD1Ev",
        "_ZN27CTaskComplexMoveBackAndJumpD2Ev",
        "_ZN30CTaskComplexGetUpAndStandStillC1Ev",
        "_ZN30CTaskComplexGetUpAndStandStillC2Ev",
        "_ZNK30CTaskComplexGetUpAndStandStill5CloneEv",
        "_ZN30CTaskComplexGetUpAndStandStillD1Ev",
        "_ZN30CTaskComplexGetUpAndStandStillD2Ev",
        "_ZN22CTaskComplexStuckInAirC1Ev",
        "_ZN22CTaskComplexStuckInAirC2Ev",
        "_ZNK22CTaskComplexStuckInAir5CloneEv",
        "_ZN22CTaskComplexStuckInAirD1Ev",
        "_ZN22CTaskComplexStuckInAirD2Ev",
        "_ZN23CTaskSimpleDoHandSignalC1Ev",
        "_ZN23CTaskSimpleDoHandSignalC2Ev",
        "_ZNK23CTaskSimpleDoHandSignal5CloneEv",
        "_ZN23CTaskSimpleDoHandSignalD1Ev",
        "_ZN23CTaskSimpleDoHandSignalD2Ev",
        "_ZN27CTaskComplexGangJoinRespondC1Eh",
        "_ZN27CTaskComplexGangJoinRespondC2Eh",
        "_ZNK27CTaskComplexGangJoinRespond5CloneEv",
        "_ZN18CTaskSimpleTurn180C1Ev",
        "_ZN18CTaskSimpleTurn180C2Ev",
        "_ZNK18CTaskSimpleTurn1805CloneEv",
        "_ZN18CTaskSimpleTurn180D1Ev",
        "_ZN18CTaskSimpleTurn180D2Ev",
        "_ZN16CTaskSimpleGetUpC1Ev",
        "_ZN16CTaskSimpleGetUpC2Ev",
        "_ZNK16CTaskSimpleGetUp5CloneEv",
        "_ZN16CTaskSimpleGetUpD1Ev",
        "_ZN16CTaskSimpleGetUpD2Ev",
        "_ZN20CTaskSimpleShakeFistC1Ev",
        "_ZN20CTaskSimpleShakeFistC2Ev",
        "_ZNK20CTaskSimpleShakeFist5CloneEv",
        "_ZN20CTaskSimpleShakeFistD1Ev",
        "_ZN20CTaskSimpleShakeFistD2Ev",
        "_ZN27CTaskComplexExtinguishFiresC1Ev",
        "_ZN27CTaskComplexExtinguishFiresC2Ev",
        "_ZNK27CTaskComplexExtinguishFires5CloneEv",
        "_ZN27CTaskComplexExtinguishFiresD1Ev",
        "_ZN27CTaskComplexExtinguishFiresD2Ev",
        "_ZN16CTaskSimpleTiredC1Ei",
        "_ZN16CTaskSimpleTiredC2Ei",
        "_ZNK16CTaskSimpleTired5CloneEv",
        "_ZN16CTaskSimpleTiredD1Ev",
        "_ZN16CTaskSimpleTiredD2Ev",
        "_ZN23CTaskComplexHitResponseC1Ei",
        "_ZN23CTaskComplexHitResponseC2Ei",
        "_ZNK23CTaskComplexHitResponse5CloneEv",
        "_ZN23CTaskComplexHitResponseD1Ev",
        "_ZN23CTaskComplexHitResponseD2Ev",
        "_ZN28CTaskComplexHitByGunResponseC1Ei",
        "_ZN28CTaskComplexHitByGunResponseC2Ei",
        "_ZNK28CTaskComplexHitByGunResponse5CloneEv",
        "_ZN28CTaskComplexHitByGunResponseD1Ev",
        "_ZN28CTaskComplexHitByGunResponseD2Ev",
        "_ZN20CFollowLeaderOffSetsC1Ev",
        "_ZN20CFollowLeaderOffSetsC2Ev") {
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    for (const auto& leaf : kLeafB) runLeaf(c, leaf, op, rp);
    op.restore();
    rp.restore();
    // CFollowLeaderOffSets: pure table fill, no vtable (compare all).
    VoidFn o1, r1, o2, r2;
    if (c.pair("_ZN20CFollowLeaderOffSetsC1Ev", o1, r1) &&
        c.pair("_ZN20CFollowLeaderOffSetsC2Ev", o2, r2)) {
        for (unsigned seed : {0u, 0xA5u, 0xFFu}) {
            Buf ob, rb;
            fillPat(ob.b, 0x100, seed);
            std::memcpy(rb.b, ob.b, 0x100);
            o1(ob.b); r1(rb.b);
            c.expectMem(ob.b, rb.b, 0x100, "CFollowLeaderOffSets C1");
            fillPat(ob.b, 0x100, seed + 1);
            std::memcpy(rb.b, ob.b, 0x100);
            o2(ob.b); r2(rb.b);
            c.expectMem(ob.b, rb.b, 0x100, "CFollowLeaderOffSets C2");
        }
    }
}

// ------------------------------------------------------------------
DT_TEST(tasks, tasks_sequence_manager,
        "_ZN20CTaskComplexSequence8ContainsEi",
        "_ZN20CTaskComplexSequence5FlushEv",
        "_ZN20CTaskComplexSequence17CreateNextSubTaskEP4CPed",
        "_ZN20CTaskComplexSequence17CreateNextSubTaskEP4CPedRiS2_",
        "_ZN20CTaskComplexSequence18CreateFirstSubTaskEP4CPed",
        "_ZN20CTaskComplexSequence18CreateFirstSubTaskEP4CPedRiS2_",
        "_ZN20CTaskComplexSequence7AddTaskEP5CTask",
        "_ZN20CTaskComplexSequence7AddTaskEiP5CTask",
        "_ZNK20CTaskComplexSequence5CloneEv",
        "_ZN12CTaskManager15GetSimplestTaskEP5CTask",
        "_ZNK12CTaskManager13GetActiveTaskEv",
        "_ZNK12CTaskManager21GetSimplestActiveTaskEv",
        "_ZNK12CTaskManager15GetSimplestTaskEi",
        "_ZNK12CTaskManager20FindActiveTaskByTypeEi",
        "_ZNK12CTaskManager14FindTaskByTypeEii",
        "_ZNK12CTaskManager16GetTaskSecondaryEi",
        "_ZNK12CTaskManager16HasTaskSecondaryEPK5CTask",
        "_ZN12CTaskManager22ClearTaskEventResponseEv",
        "_ZN12CTaskManager10StopTimersEPK6CEvent",
        "_ZN20CTaskComplexSequenceC1Ev",
        "_ZN20CTaskComplexSequenceC2Ev",
        "_ZN20CTaskComplexSequenceD1Ev",
        "_ZN20CTaskComplexSequenceD2Ev",
        "_ZN12CTaskManagerC1EP4CPed",
        "_ZN12CTaskManagerC2EP4CPed") {
    Buf ped;
    fillPat(ped.b, sizeof ped.b, 0x51);
    // Sequence layout: progress +0x18, tasks[8] +0x20, repeatMode +0x60,
    // repeatProgress +0x64, canBeEmptied +0x68, refCount +0x6C, size 0x70.
    auto seqSetup = [&](Buf& buf, FakeTask* tasks, const int* which,
                        int progress, int repeatMode, int repeatProgress) {
        fillPat(buf.b, 0xA8, 0x44);
        put<void*>(buf.b, 0x10, nullptr); // m_pSubTask
        put<int>(buf.b, 0x18, progress);
        for (int i = 0; i < 8; ++i)
            put<void*>(buf.b, 0x20 + i * 8,
                       which[i] ? tasks[i].ptr() : nullptr);
        put<int>(buf.b, 0x60, repeatMode);
        put<int>(buf.b, 0x64, repeatProgress);
    };
    FakeTask tasks[8];
    Buf cloneRets[8];
    for (int i = 0; i < 8; ++i)
        tasks[i].init(1000 + i, nullptr, 1, cloneRets[i].b, 1);

    // ctor C1/C2
    {
        VoidFn o1, r1, o2, r2;
        if (c.pair("_ZN20CTaskComplexSequenceC1Ev", o1, r1) &&
            c.pair("_ZN20CTaskComplexSequenceC2Ev", o2, r2)) {
            for (unsigned seed : {0u, 0xA5u, 0xFFu}) {
                Buf ob, rb;
                fillPat(ob.b, 0xA8, seed);
                std::memcpy(rb.b, ob.b, 0xA8);
                o1(ob.b); r1(rb.b);
                expectObj(c, ob.b, rb.b, 0xA8, "CTaskComplexSequence C1");
                fillPat(ob.b, 0xA8, seed + 1);
                std::memcpy(rb.b, ob.b, 0xA8);
                o2(ob.b); r2(rb.b);
                expectObj(c, ob.b, rb.b, 0xA8, "CTaskComplexSequence C2");
            }
        }
    }
    // Clone (fake subtask Clone returns a sentinel per slot)
    {
        using CloneFn = void* (*)(const void*);
        CloneFn o, r;
        FakePool op, rp;
        if (c.pair("_ZNK20CTaskComplexSequence5CloneEv", o, r) &&
            installTaskPools(c, op, rp)) {
            for (int iter = 0; iter < 60; ++iter) {
                int which[8];
                for (int i = 0; i < 8; ++i) which[i] = c.irand(0, 1);
                Buf src;
                seqSetup(src, tasks, which, c.irand(-5, 20),
                         c.irand(-2, 5), c.irand(-5, 20));
                src.b[0x68] = static_cast<unsigned char>(c.irand(0, 255));
                put<int>(src.b, 0x6C, c.irand(-100, 100));
                unsigned char flagInit[16];
                for (int i = 0; i < 8; ++i)
                    flagInit[i] = static_cast<unsigned char>(0x80 | i);
                op.reset(0xA8, 8, iter % 8, flagInit, 0x55);
                rp.reset(0xA8, 8, iter % 8, flagInit, 0x55);
                g_rec.reset();
                void* oRet = o(src.b);
                Rec orec = g_rec;
                g_rec.reset();
                void* rRet = r(src.b);
                int oi = op.indexOf(oRet), ri = rp.indexOf(rRet);
                c.expectEq<int>(oi, ri, "CTaskComplexSequence::Clone");
                expectRecEq(c, orec, g_rec, "CTaskComplexSequence::Clone calls");
                expectPoolEq(c, op, rp, "CTaskComplexSequence::Clone pool");
                if (oi >= 0 && ri >= 0)
                    expectObj(c, op.storage + oi * 0xA8,
                              rp.storage + ri * 0xA8, 0xA8,
                              "CTaskComplexSequence::Clone mem");
            }
            op.restore();
            rp.restore();
        }
    }
    // Contains / AddTask / Flush / D1 / D2
    {
        using ContainsFn = int (*)(void*, int);
        using AddFn = int (*)(void*, void*);
        using AddIdxFn = void (*)(void*, int, void*);
        ContainsFn oContains, rContains;
        AddFn oAdd, rAdd;
        AddIdxFn oAddIdx, rAddIdx;
        VoidFn oFlush, rFlush, oD1, rD1, oD2, rD2;
        bool ok = c.pair("_ZN20CTaskComplexSequence8ContainsEi",
                         oContains, rContains);
        ok = c.pair("_ZN20CTaskComplexSequence7AddTaskEP5CTask", oAdd, rAdd) && ok;
        ok = c.pair("_ZN20CTaskComplexSequence7AddTaskEiP5CTask",
                    oAddIdx, rAddIdx) && ok;
        ok = c.pair("_ZN20CTaskComplexSequence5FlushEv", oFlush, rFlush) && ok;
        ok = c.pair("_ZN20CTaskComplexSequenceD1Ev", oD1, rD1) && ok;
        ok = c.pair("_ZN20CTaskComplexSequenceD2Ev", oD2, rD2) && ok;
        if (ok) {
            for (int iter = 0; iter < 120; ++iter) {
                int which[8];
                for (int i = 0; i < 8; ++i)
                    which[i] = iter % 5 == 0 ? 1 : c.irand(0, 1);
                auto fresh = [&](Buf& buf) {
                    seqSetup(buf, tasks, which, c.irand(0, 8),
                             c.irand(0, 3), c.irand(0, 3));
                };
                // Contains (same buffer both sides; read-only + recorder)
                {
                    Buf buf;
                    auto rngState = c.rng;
                    fresh(buf);
                    c.rng = rngState;
                    const int type = iter % 3 == 0 ? 1000 + (iter % 8)
                                                   : c.irand(0, 2000);
                    g_rec.reset();
                    int oret = oContains(buf.b, type);
                    Rec orec = g_rec;
                    g_rec.reset();
                    int rret = rContains(buf.b, type);
                    expectBool(c, oret, rret, "CTaskComplexSequence::Contains");
                    expectRecEq(c, orec, g_rec, "Contains calls");
                }
                // AddTask / AddTask(index) / Flush / D1 / D2
                FakeTask extra;
                extra.init(7777);
                const int idx = iter % 6 == 0 ? 8 : iter % 6 == 1 ? 100
                                                        : c.irand(0, 7);
                auto runOp = [&](int opKind, const char* what) {
                    Buf ob, rb;
                    auto rngState = c.rng;
                    fresh(ob);
                    c.rng = rngState;
                    fresh(rb);
                    g_rec.reset();
                    int oret = 0;
                    if (opKind == 0) oret = oAdd(ob.b, extra.ptr());
                    else if (opKind == 1) oAddIdx(ob.b, idx, extra.ptr());
                    else if (opKind == 2) oFlush(ob.b);
                    else if (opKind == 3) oD1(ob.b);
                    else oD2(ob.b);
                    Rec orec = g_rec;
                    g_rec.reset();
                    int rret = 0;
                    if (opKind == 0) rret = rAdd(rb.b, extra.ptr());
                    else if (opKind == 1) rAddIdx(rb.b, idx, extra.ptr());
                    else if (opKind == 2) rFlush(rb.b);
                    else if (opKind == 3) rD1(rb.b);
                    else rD2(rb.b);
                    expectBool(c, oret, rret, what);
                    expectObj(c, ob.b, rb.b, 0xA8, what);
                    expectRecEq(c, orec, g_rec, what);
                };
                runOp(0, "CTaskComplexSequence::AddTask");
                runOp(1, "CTaskComplexSequence::AddTask idx");
                runOp(2, "CTaskComplexSequence::Flush");
                runOp(3, "CTaskComplexSequence D1");
                runOp(4, "CTaskComplexSequence D2");
            }
        }
    }
    // CreateFirstSubTask / CreateNextSubTask (both overloads)
    {
        using CreateFn = void* (*)(void*, void*);
        using CreateRefFn = void* (*)(void*, void*, int*, int*);
        CreateFn oFirst, rFirst, oNext, rNext;
        CreateRefFn oFirstRef, rFirstRef, oNextRef, rNextRef;
        bool ok = c.pair("_ZN20CTaskComplexSequence18CreateFirstSubTaskEP4CPed",
                         oFirst, rFirst);
        ok = c.pair("_ZN20CTaskComplexSequence18CreateFirstSubTaskEP4CPedRiS2_",
                    oFirstRef, rFirstRef) && ok;
        ok = c.pair("_ZN20CTaskComplexSequence17CreateNextSubTaskEP4CPed",
                    oNext, rNext) && ok;
        ok = c.pair("_ZN20CTaskComplexSequence17CreateNextSubTaskEP4CPedRiS2_",
                    oNextRef, rNextRef) && ok;
        if (ok) {
            for (int iter = 0; iter < 300; ++iter) {
                int which[8];
                for (int i = 0; i < 8; ++i) which[i] = c.irand(0, 1);
                const int progress = c.irand(0, 7); // CreateFirst indexes m_tasks[progress] unchecked
                const int repeatMode = iter % 4; // 0,1,2,3
                const int repeatProgress = c.irand(0, 3);
                // Avoid the repeat-path null Clone dereference: slot 0
                // and the post-increment slot must be occupied when the
                // repeat path can reach Clone.
                if (repeatMode != 0) {
                    which[0] = 1;
                    int np = progress + 1;
                    if (np >= 0 && np < 8) which[np] = 1;
                }
                auto runBoth = [&](int kind, const char* what) {
                    Buf ob, rb;
                    seqSetup(ob, tasks, which, progress, repeatMode,
                             repeatProgress);
                    seqSetup(rb, tasks, which, progress, repeatMode,
                             repeatProgress);
                    int oProg = progress, oRep = repeatProgress;
                    int rProg = progress, rRep = repeatProgress;
                    g_rec.reset();
                    void* oret = kind == 0 ? oFirst(ob.b, ped.b)
                                 : kind == 1 ? oFirstRef(ob.b, ped.b, &oProg, &oRep)
                                 : kind == 2 ? oNext(ob.b, ped.b)
                                             : oNextRef(ob.b, ped.b, &oProg, &oRep);
                    Rec orec = g_rec;
                    g_rec.reset();
                    void* rret = kind == 0 ? rFirst(rb.b, ped.b)
                                 : kind == 1 ? rFirstRef(rb.b, ped.b, &rProg, &rRep)
                                 : kind == 2 ? rNext(rb.b, ped.b)
                                             : rNextRef(rb.b, ped.b, &rProg, &rRep);
                    c.check(oret == rret, what);
                    expectObj(c, ob.b, rb.b, 0xA8, what);
                    c.expectEq<int>(oProg, rProg, what);
                    c.expectEq<int>(oRep, rRep, what);
                    expectRecEq(c, orec, g_rec, what);
                };
                runBoth(0, "Sequence CreateFirst");
                runBoth(1, "Sequence CreateFirst ref");
                runBoth(2, "Sequence CreateNext");
                runBoth(3, "Sequence CreateNext ref");
            }
        }
    }
    // CTaskManager: tasks[5] +0x00, secondary[6] +0x28, ped +0x58.
    {
        using CtorFn = void (*)(void*, void*);
        CtorFn oC1, rC1, oC2, rC2;
        if (c.pair("_ZN12CTaskManagerC1EP4CPed", oC1, rC1) &&
            c.pair("_ZN12CTaskManagerC2EP4CPed", oC2, rC2)) {
            for (unsigned seed : {0u, 0xA5u}) {
                Buf ob, rb;
                fillPat(ob.b, 0xA8, seed);
                std::memcpy(rb.b, ob.b, 0xA8);
                oC1(ob.b, ped.b); rC1(rb.b, ped.b);
                c.expectMem(ob.b, rb.b, 0xA8, "CTaskManager C1");
                fillPat(ob.b, 0xA8, seed + 1);
                std::memcpy(rb.b, ob.b, 0xA8);
                oC2(ob.b, nullptr); rC2(rb.b, nullptr);
                c.expectMem(ob.b, rb.b, 0xA8, "CTaskManager C2");
            }
        }
        // Fake chains: primary slots -> subtask chains with types.
        FakeTask chain[12];
        for (int i = 0; i < 12; ++i)
            chain[i].init(2000 + i, nullptr, i % 2);
        auto linkChains = [&](int iter) {
            for (int i = 0; i < 12; ++i)
                put<void*>(chain[i].b, 0x10, nullptr);
            // chain 0->1->2, 3->4, 5 alone, 6->7->8->9, 10, 11
            put<void*>(chain[0].b, 0x10, chain[1].ptr());
            put<void*>(chain[1].b, 0x10, chain[2].ptr());
            put<void*>(chain[3].b, 0x10, chain[4].ptr());
            put<void*>(chain[6].b, 0x10, chain[7].ptr());
            put<void*>(chain[7].b, 0x10, chain[8].ptr());
            put<void*>(chain[8].b, 0x10, chain[9].ptr());
            (void)iter;
        };
        auto mgrSetup = [&](Buf& buf, int iter) {
            fillPat(buf.b, 0xA8, 0x66);
            const int prim[5] = {0, 3, 5, 6, 10};
            for (int i = 0; i < 5; ++i)
                put<void*>(buf.b, i * 8,
                           ((iter >> i) & 1) ? chain[prim[i]].ptr() : nullptr);
            for (int i = 0; i < 6; ++i)
                put<void*>(buf.b, 0x28 + i * 8,
                           ((iter >> (i % 4)) & 1) ? chain[6 + i].ptr()
                                                   : nullptr);
            put<void*>(buf.b, 0x58, ped.b);
        };
        using PtrFn = void* (*)(const void*);
        using PtrIntFn = void* (*)(const void*, int);
        using PtrIntIntFn = void* (*)(const void*, int, int);
        using HasFn = int (*)(const void*, const void*);
        PtrFn oActive, rActive, oSimplestActive, rSimplestActive;
        PtrIntFn oSimplestSlot, rSimplestSlot, oFindActive, rFindActive,
            oSecondary, rSecondary;
        PtrIntIntFn oFind, rFind;
        HasFn oHas, rHas;
        using SimplestFn = void* (*)(void*);
        SimplestFn oSimplest, rSimplest;
        VoidFn oClear, rClear;
        using StopTimersFn = void (*)(void*, const void*);
        StopTimersFn oStopT, rStopT;
        bool ok = c.pair("_ZNK12CTaskManager13GetActiveTaskEv", oActive, rActive);
        ok = c.pair("_ZNK12CTaskManager21GetSimplestActiveTaskEv",
                    oSimplestActive, rSimplestActive) && ok;
        ok = c.pair("_ZNK12CTaskManager15GetSimplestTaskEi",
                    oSimplestSlot, rSimplestSlot) && ok;
        ok = c.pair("_ZN12CTaskManager15GetSimplestTaskEP5CTask",
                    oSimplest, rSimplest) && ok;
        ok = c.pair("_ZNK12CTaskManager20FindActiveTaskByTypeEi",
                    oFindActive, rFindActive) && ok;
        ok = c.pair("_ZNK12CTaskManager14FindTaskByTypeEii", oFind, rFind) && ok;
        ok = c.pair("_ZNK12CTaskManager16GetTaskSecondaryEi",
                    oSecondary, rSecondary) && ok;
        ok = c.pair("_ZNK12CTaskManager16HasTaskSecondaryEPK5CTask",
                    oHas, rHas) && ok;
        ok = c.pair("_ZN12CTaskManager22ClearTaskEventResponseEv",
                    oClear, rClear) && ok;
        ok = c.pair("_ZN12CTaskManager10StopTimersEPK6CEvent",
                    oStopT, rStopT) && ok;
        if (ok) {
            Buf event;
            fillPat(event.b, sizeof event.b, 0x52);
            for (int iter = 0; iter < 160; ++iter) {
                linkChains(iter);
                Buf buf;
                mgrSetup(buf, iter);
                auto cmpPtr = [&](void* oRet, const Rec& orec, void* rRet,
                                  const char* what) {
                    c.check(oRet == rRet, what);
                    expectRecEq(c, orec, g_rec, what);
                };
                g_rec.reset(); void* oRet = oActive(buf.b); Rec orec = g_rec;
                g_rec.reset(); cmpPtr(oRet, orec, rActive(buf.b),
                                      "CTaskManager::GetActiveTask");
                g_rec.reset(); oRet = oSimplestActive(buf.b); orec = g_rec;
                g_rec.reset(); cmpPtr(oRet, orec, rSimplestActive(buf.b),
                                      "CTaskManager::GetSimplestActiveTask");
                for (int slot = 0; slot < 5; ++slot) {
                    g_rec.reset(); oRet = oSimplestSlot(buf.b, slot); orec = g_rec;
                    g_rec.reset(); cmpPtr(oRet, orec, rSimplestSlot(buf.b, slot),
                                          "CTaskManager::GetSimplestTask slot");
                    for (int type : {2000, 2001, 2006, 2009, 9999}) {
                        g_rec.reset(); oRet = oFind(buf.b, slot, type); orec = g_rec;
                        g_rec.reset(); cmpPtr(oRet, orec, rFind(buf.b, slot, type),
                                              "CTaskManager::FindTaskByType");
                    }
                }
                for (int type : {2000, 2002, 2007, 2011, 9999}) {
                    g_rec.reset(); oRet = oFindActive(buf.b, type); orec = g_rec;
                    g_rec.reset(); cmpPtr(oRet, orec, rFindActive(buf.b, type),
                                          "CTaskManager::FindActiveTaskByType");
                }
                for (int slot = 0; slot < 6; ++slot)
                    c.check(oSecondary(buf.b, slot) == rSecondary(buf.b, slot),
                            "CTaskManager::GetTaskSecondary");
                for (int i = 0; i < 12; ++i)
                    expectBool(c, oHas(buf.b, chain[i].ptr()),
                               rHas(buf.b, chain[i].ptr()),
                               "CTaskManager::HasTaskSecondary");
                expectBool(c, oHas(buf.b, nullptr), rHas(buf.b, nullptr),
                           "CTaskManager::HasTaskSecondary null");
                for (int i = 0; i < 12; ++i) {
                    g_rec.reset(); oRet = oSimplest(chain[i].ptr()); orec = g_rec;
                    g_rec.reset(); cmpPtr(oRet, orec, rSimplest(chain[i].ptr()),
                                          "CTaskManager::GetSimplestTask");
                }
                g_rec.reset(); oRet = oSimplest(nullptr); orec = g_rec;
                g_rec.reset(); cmpPtr(oRet, orec, rSimplest(nullptr),
                                      "CTaskManager::GetSimplestTask null");
                // ClearTaskEventResponse / StopTimers mutate: two copies.
                Buf ob, rb;
                mgrSetup(ob, iter);
                mgrSetup(rb, iter);
                g_rec.reset(); oClear(ob.b); orec = g_rec;
                g_rec.reset(); rClear(rb.b);
                c.expectMem(ob.b, rb.b, 0xA8, "CTaskManager::ClearTaskEventResponse");
                expectRecEq(c, orec, g_rec, "ClearTaskEventResponse delete");
                mgrSetup(ob, iter);
                mgrSetup(rb, iter);
                g_rec.reset(); oStopT(ob.b, event.b); orec = g_rec;
                g_rec.reset(); rStopT(rb.b, event.b);
                c.expectMem(ob.b, rb.b, 0xA8, "CTaskManager::StopTimers");
                expectRecEq(c, orec, g_rec, "CTaskManager::StopTimers calls");
            }
        }
    }
}

// ------------------------------------------------------------------
DT_TEST(tasks, tasks_lists_formation,
        "_ZN10CPointList5EmptyEv",
        "_ZN10CPointList8AddPointE7CVector",
        "_ZN10CPointList25MergeListsRemovingDoublesEPS_S0_",
        "_ZN8CPedList5EmptyEv",
        "_ZN8CPedList9AddMemberEP4CPed",
        "_ZN8CPedList11FillUpHolesEv",
        "_ZN8CPedList32RemovePedsThatDontListenToPlayerEv",
        "_ZN10CFormation31FindNearestAvailableDestinationE7CVectorRf",
        "_ZN10CFormation21ReturnTargetPedForPedEP4CPedPS1_",
        "_ZN10CFormation23ReturnDestinationForPedEP4CPedR7CVector",
        "_ZN15CTaskCategories19ComputeTaskCategoryEPK5CTask",
        "_ZN15CTaskCategories13IsKillPedTaskEPK5CTaskRbS3_",
        "_ZN15CTaskCategories15IsFollowPedTaskEPK5CTaskRbS3_",
        "_ZN15CTaskCategories13IsFleePedTaskEPK5CTaskRbS3_",
        "_ZN27CPlayerRelationshipRecorder5FlushEv",
        "_ZN27CPlayerRelationshipRecorder15AddRelationshipEPK4CPedi",
        "_ZNK27CPlayerRelationshipRecorder25GetRelationshipWithPlayerEPK4CPed",
        "_ZN27CPlayerRelationshipRecorder27ClearRelationshipWithPlayerEPK4CPed",
        "_ZN27CPlayerRelationshipRecorderC1Ev",
        "_ZN27CPlayerRelationshipRecorderC2Ev",
        "_ZN27CPlayerRelationshipRecorderD1Ev",
        "_ZN27CPlayerRelationshipRecorderD2Ev") {
    // CPointList: count +0x00, points[24] +0x04, claimed[24] +0x124,
    // size 0x13C. Buffers carry a 64-byte guard prefix (negative-count
    // quirk writes before the points array).
    struct ListBuf {
        alignas(16) unsigned char b[0x200];
        unsigned char* list() { return b + 0x40; }
    };
    auto pointListSeed = [&](ListBuf& lb, int count, dt::Ctx& cc) {
        fillPat(lb.b, sizeof lb.b, 0x21);
        put<int>(lb.list(), 0, count);
        for (int i = 0; i < 24; ++i) {
            Vec p = rv(cc, -20, 20);
            std::memcpy(lb.list() + 4 + i * 12, &p, sizeof p);
            lb.list()[0x124 + i] = static_cast<unsigned char>(cc.irand(0, 1));
        }
    };
    {
        using EmptyFn = void (*)(void*);
        using AddPointFn = void (*)(void*, Vec);
        using MergeFn = void (*)(void*, void*, void*);
        EmptyFn oEmpty, rEmpty;
        AddPointFn oAdd, rAdd;
        MergeFn oMerge, rMerge;
        bool ok = c.pair("_ZN10CPointList5EmptyEv", oEmpty, rEmpty);
        ok = c.pair("_ZN10CPointList8AddPointE7CVector", oAdd, rAdd) && ok;
        ok = c.pair("_ZN10CPointList25MergeListsRemovingDoublesEPS_S0_",
                    oMerge, rMerge) && ok;
        if (ok) {
            const int counts[] = {-2, -1, 0, 1, 5, 23, 24, 25, 100};
            for (int count : counts) {
                for (int iter = 0; iter < 30; ++iter) {
                    ListBuf ol, rl;
                    auto rngState = c.rng;
                    pointListSeed(ol, count, c);
                    c.rng = rngState;
                    pointListSeed(rl, count, c);
                    oEmpty(ol.list()); rEmpty(rl.list());
                    c.expectMem(ol.b, rl.b, sizeof ol.b, "CPointList::Empty");
                    rngState = c.rng;
                    pointListSeed(ol, count, c);
                    c.rng = rngState;
                    pointListSeed(rl, count, c);
                    Vec p = rv(c, -20, 20);
                    if (iter == 0) p = {0, 0, 0};
                    oAdd(ol.list(), p); rAdd(rl.list(), p);
                    c.expectMem(ol.b, rl.b, sizeof ol.b, "CPointList::AddPoint");
                }
            }
            // Merge: doubles at exactly 1.5, NaN points, aliasing, full A.
            for (int iter = 0; iter < 300; ++iter) {
                ListBuf oa, ra, ob, rb;
                const int countA = iter % 6 == 0 ? 24 : c.irand(0, 10);
                const int countB = iter % 7 == 0 ? 0 : c.irand(0, 12);
                auto rngState = c.rng;
                pointListSeed(oa, countA, c);
                pointListSeed(ob, countB, c);
                c.rng = rngState;
                pointListSeed(ra, countA, c);
                pointListSeed(rb, countB, c);
                if (iter % 5 == 0 && countA > 0 && countB > 0) {
                    // Make B[0] an exact double / 1.5 away / NaN.
                    Vec a0;
                    std::memcpy(&a0, oa.list() + 4, sizeof a0);
                    Vec b0 = a0;
                    if (iter % 15 == 5) b0.x += 1.5f;
                    if (iter % 15 == 10) {
                        unsigned nanBits = 0x7FC00001u;
                        std::memcpy(&b0.x, &nanBits, 4);
                    }
                    std::memcpy(ob.list() + 4, &b0, sizeof b0);
                    std::memcpy(rb.list() + 4, &b0, sizeof b0);
                }
                oMerge(oa.list(), oa.list(), ob.list());
                rMerge(ra.list(), ra.list(), rb.list());
                c.expectMem(oa.b, ra.b, sizeof oa.b, "CPointList::Merge A");
                c.expectMem(ob.b, rb.b, sizeof ob.b, "CPointList::Merge B");
                // Aliased A == B.
                rngState = c.rng;
                pointListSeed(oa, c.irand(1, 6), c);
                c.rng = rngState;
                // rebuild ra identically from oa copy
                std::memcpy(ra.b, oa.b, sizeof ra.b);
                oMerge(oa.list(), oa.list(), oa.list());
                rMerge(ra.list(), ra.list(), ra.list());
                c.expectMem(oa.b, ra.b, sizeof oa.b, "CPointList::Merge alias");
            }
            // Deterministic threshold edges (r2 triage): exactly
            // 1.5 kept, NaN skipped as double (ARM fcmp/b.lt is
            // taken for unordered), alias NaN unchanged.
            {
                const float nan = std::numeric_limits<float>::quiet_NaN();
                const Vec edges[][2] = {
                    {{0, 0, 0}, {1.5f, 0, 0}},
                    {{0, 0, 0}, {1.49f, 0, 0}},
                    {{0, 0, 0}, {nan, 0, 0}},
                    {{nan, 0, 0}, {5, 0, 0}},
                    {{0, 0, 0}, {0.9f, 1.2f, 0}},
                };
                const char* names[] = {"Merge exact1.5", "Merge 1.49",
                                       "Merge NaN", "Merge NaN-in-A",
                                       "Merge 0.9/1.2"};
                for (int e = 0; e < 5; ++e) {
                    ListBuf oa, ra, ob, rb;
                    auto seedEdge = [&](ListBuf& a, ListBuf& b) {
                        fillPat(a.b, sizeof a.b, 0x21);
                        fillPat(b.b, sizeof b.b, 0x21);
                        put<int>(a.list(), 0, 1);
                        put<int>(b.list(), 0, 1);
                        std::memcpy(a.list() + 4, &edges[e][0], sizeof(Vec));
                        std::memcpy(b.list() + 4, &edges[e][1], sizeof(Vec));
                    };
                    seedEdge(oa, ob);
                    seedEdge(ra, rb);
                    oMerge(oa.list(), oa.list(), ob.list());
                    rMerge(ra.list(), ra.list(), rb.list());
                    c.expectMem(oa.b, ra.b, sizeof oa.b, names[e]);
                    c.expectMem(ob.b, rb.b, sizeof ob.b, names[e]);
                }
                ListBuf oa, ra;
                fillPat(oa.b, sizeof oa.b, 0x21);
                put<int>(oa.list(), 0, 1);
                Vec nanPt{nan, 0, 0};
                std::memcpy(oa.list() + 4, &nanPt, sizeof(Vec));
                std::memcpy(ra.b, oa.b, sizeof ra.b);
                oMerge(oa.list(), oa.list(), oa.list());
                rMerge(ra.list(), ra.list(), ra.list());
                c.expectMem(oa.b, ra.b, sizeof oa.b, "Merge alias NaN");
            }
        }
    }
    // CPedList: count +0x00, members[30] +0x08, size 0xF8.
    {
        static unsigned char fakePedMem[30][0x800];
        struct FakePedRef { unsigned char* b; };
        FakePedRef fakePeds[30];
        for (int i = 0; i < 30; ++i) {
            fakePeds[i].b = fakePedMem[i];
            fillPat(fakePeds[i].b, 0x800, 0x80 + i);
            fakePeds[i].b[0x58C] = static_cast<unsigned char>(i % 3 ? 0x20 : 0);
        }
        auto pedListSeed = [&](Buf& buf, int count, int iter) {
            fillPat(buf.b, sizeof buf.b, 0x31);
            put<int>(buf.b, 0, count);
            for (int i = 0; i < 30; ++i)
                put<void*>(buf.b, 0x08 + i * 8,
                           ((iter + i) % 3) ? static_cast<void*>(fakePeds[i].b)
                                            : nullptr);
        };
        using EmptyFn = void (*)(void*);
        using AddMemberFn = void (*)(void*, void*);
        EmptyFn oEmpty, rEmpty, oFill, rFill, oRemove, rRemove;
        AddMemberFn oAdd, rAdd;
        bool ok = c.pair("_ZN8CPedList5EmptyEv", oEmpty, rEmpty);
        ok = c.pair("_ZN8CPedList9AddMemberEP4CPed", oAdd, rAdd) && ok;
        ok = c.pair("_ZN8CPedList11FillUpHolesEv", oFill, rFill) && ok;
        ok = c.pair("_ZN8CPedList32RemovePedsThatDontListenToPlayerEv",
                    oRemove, rRemove) && ok;
        if (ok) {
            const int counts[] = {-1, 0, 1, 15, 29, 30, 31};
            for (int count : counts) {
                for (int iter = 0; iter < 20; ++iter) {
                    Buf ob, rb;
                    pedListSeed(ob, count, iter);
                    pedListSeed(rb, count, iter);
                    oEmpty(ob.b); rEmpty(rb.b);
                    c.expectMem(ob.b, rb.b, sizeof ob.b, "CPedList::Empty");
                    pedListSeed(ob, count, iter);
                    pedListSeed(rb, count, iter);
                    oAdd(ob.b, fakePeds[iter % 30].b);
                    rAdd(rb.b, fakePeds[iter % 30].b);
                    c.expectMem(ob.b, rb.b, sizeof ob.b, "CPedList::AddMember");
                    pedListSeed(ob, count, iter);
                    pedListSeed(rb, count, iter);
                    oFill(ob.b); rFill(rb.b);
                    c.expectMem(ob.b, rb.b, sizeof ob.b, "CPedList::FillUpHoles");
                    if (count >= 0 && count <= 30) {
                        // Remove... dereferences members[0..count).
                        auto seedFull = [&](Buf& buf) {
                            fillPat(buf.b, sizeof buf.b, 0x31);
                            put<int>(buf.b, 0, count);
                            for (int i = 0; i < 30; ++i)
                                put<void*>(buf.b, 0x08 + i * 8, fakePeds[i].b);
                        };
                        seedFull(ob);
                        seedFull(rb);
                        oRemove(ob.b); rRemove(rb.b);
                        c.expectMem(ob.b, rb.b, sizeof ob.b,
                                    "CPedList::RemovePedsThatDontListen");
                    }
                }
            }
        }
    }
    // CFormation statics, seeded identically on both sides.
    {
        unsigned char *oDest, *rDest, *oDestPeds, *rDestPeds, *oPeds, *rPeds;
        int *oLinks, *rLinks;
        bool ok = dataPair(c, "_ZN10CFormation14m_DestinationsE", oDest, rDest);
        ok = dataPair(c, "_ZN10CFormation17m_DestinationPedsE",
                      oDestPeds, rDestPeds) && ok;
        ok = dataPair(c, "_ZN10CFormation6m_PedsE", oPeds, rPeds) && ok;
        ok = dataPair(c, "_ZN10CFormation29m_aFinalPedLinkToDestinationsE",
                      oLinks, rLinks) && ok;
        using NearestFn = int (*)(Vec, float*);
        using ReturnTargetFn = void (*)(void*, void**);
        using ReturnDestFn = int (*)(void*, Vec*);
        NearestFn oNearest, rNearest;
        ReturnTargetFn oTarget, rTarget;
        ReturnDestFn oDestFn, rDestFn;
        ok = c.pair("_ZN10CFormation31FindNearestAvailableDestinationE7CVectorRf",
                    oNearest, rNearest) && ok;
        ok = c.pair("_ZN10CFormation21ReturnTargetPedForPedEP4CPedPS1_",
                    oTarget, rTarget) && ok;
        ok = c.pair("_ZN10CFormation23ReturnDestinationForPedEP4CPedR7CVector",
                    oDestFn, rDestFn) && ok;
        if (ok) {
            Buf fakePeds[8], fakeTargets[30];
            for (int iter = 0; iter < 200; ++iter) {
                // Build one seed image, copy to both sides' statics.
                unsigned char destImg[0x13C], destPedsImg[0xF8],
                    pedsImg[0xF8];
                int linksImg[8];
                fillPat(destImg, sizeof destImg, 0x41);
                const int nDest = iter % 9 == 0 ? 0 : c.irand(0, 24);
                put<int>(destImg, 0, nDest);
                for (int i = 0; i < 24; ++i) {
                    Vec p = rv(c, -30, 30);
                    std::memcpy(destImg + 4 + i * 12, &p, sizeof p);
                    destImg[0x124 + i] =
                        static_cast<unsigned char>(c.irand(0, 1));
                }
                fillPat(destPedsImg, sizeof destPedsImg, 0x42);
                put<int>(destPedsImg, 0, 30);
                for (int i = 0; i < 30; ++i)
                    put<void*>(destPedsImg, 0x08 + i * 8, fakeTargets[i].b);
                fillPat(pedsImg, sizeof pedsImg, 0x43);
                const int nPeds = c.irand(0, 8);
                put<int>(pedsImg, 0, nPeds);
                for (int i = 0; i < 30; ++i)
                    put<void*>(pedsImg, 0x08 + i * 8,
                               i < 8 ? static_cast<void*>(fakePeds[i].b)
                                     : nullptr);
                for (int i = 0; i < 8; ++i)
                    linksImg[i] = iter % 4 == 0 ? -1 : c.irand(0, 23);
                auto seedAll = [&]() {
                    std::memcpy(oDest, destImg, sizeof destImg);
                    std::memcpy(rDest, destImg, sizeof destImg);
                    std::memcpy(oDestPeds, destPedsImg, sizeof destPedsImg);
                    std::memcpy(rDestPeds, destPedsImg, sizeof destPedsImg);
                    std::memcpy(oPeds, pedsImg, sizeof pedsImg);
                    std::memcpy(rPeds, pedsImg, sizeof pedsImg);
                    std::memcpy(oLinks, linksImg, sizeof linksImg);
                    std::memcpy(rLinks, linksImg, sizeof linksImg);
                };
                Vec pos = rv(c, -30, 30);
                const float distInit = iter % 3 == 0 ? 0.0f : c.frand(-5, 5);
                seedAll();
                float oDist = distInit, rDist = distInit;
                int oIdx = oNearest(pos, &oDist);
                int rIdx = rNearest(pos, &rDist);
                c.expectEq<int>(oIdx, rIdx, "CFormation::FindNearest");
                c.expectF32(oDist, rDist, "CFormation::FindNearest dist");
                for (int i = 0; i < 8; ++i) {
                    seedAll();
                    void* oOut = pedSentinel();
                    void* rOut = pedSentinel();
                    oTarget(fakePeds[i].b, &oOut);
                    rTarget(fakePeds[i].b, &rOut);
                    c.check(oOut == rOut, "CFormation::ReturnTargetPedForPed");
                    seedAll();
                    Vec oVec{111, 222, 333}, rVec{111, 222, 333};
                    int oOk = oDestFn(fakePeds[i].b, &oVec);
                    int rOk = rDestFn(fakePeds[i].b, &rVec);
                    expectBool(c, oOk, rOk, "CFormation::ReturnDestinationForPed");
                    c.expectMem(&oVec, &rVec, sizeof(Vec),
                                "CFormation::ReturnDestinationForPed vec");
                }
                // Unknown ped.
                seedAll();
                void* oOut = pedSentinel();
                void* rOut = pedSentinel();
                Buf stranger;
                oTarget(stranger.b, &oOut);
                rTarget(stranger.b, &rOut);
                c.check(oOut == rOut, "CFormation::ReturnTarget stranger");
                Vec oVec{1, 2, 3}, rVec{1, 2, 3};
                expectBool(c, oDestFn(stranger.b, &oVec),
                           rDestFn(stranger.b, &rVec),
                           "CFormation::ReturnDestination stranger");
                c.expectMem(&oVec, &rVec, sizeof(Vec),
                            "CFormation::ReturnDestination stranger vec");
            }
        }
    }
    // CTaskCategories over a fake task.
    {
        using ComputeFn = unsigned char (*)(const void*);
        using IsFn = void (*)(const void*, unsigned char*, unsigned char*);
        ComputeFn oCompute, rCompute;
        IsFn oKill, rKill, oFollow, rFollow, oFlee, rFlee;
        bool ok = c.pair("_ZN15CTaskCategories19ComputeTaskCategoryEPK5CTask",
                         oCompute, rCompute);
        ok = c.pair("_ZN15CTaskCategories13IsKillPedTaskEPK5CTaskRbS3_",
                    oKill, rKill) && ok;
        ok = c.pair("_ZN15CTaskCategories15IsFollowPedTaskEPK5CTaskRbS3_",
                    oFollow, rFollow) && ok;
        ok = c.pair("_ZN15CTaskCategories13IsFleePedTaskEPK5CTaskRbS3_",
                    oFlee, rFlee) && ok;
        if (ok) {
            static unsigned char entityMem[0x800];
            struct EntityRef { unsigned char* b; } entity{entityMem};
            const int types[] = {0, 200, 908, 909, 910, 911, 912,
                                 1018, 1019, 1020, 1021, 1022, -1};
            for (int type : types) {
                for (int entKind = 0; entKind < 4; ++entKind) {
                    FakeTask task;
                    task.init(type);
                    fillPat(entity.b, 0x800, 0x90);
                    entity.b[0x5A] = static_cast<unsigned char>(
                        entKind == 1 ? 3 : entKind == 2 ? 0xFB
                        : entKind == 3 ? 3 : 5);
                    put<int>(entity.b, 0x720, entKind == 3 ? 1 : 7);
                    put<void*>(task.b, 0x18,
                               entKind ? static_cast<void*>(entity.b)
                                       : nullptr);
                    auto runIs = [&](IsFn o, IsFn r, const char* what) {
                        unsigned char oA = 0xA5, oB = 0x5A;
                        unsigned char rA = 0xA5, rB = 0x5A;
                        g_rec.reset(); o(task.ptr(), &oA, &oB); Rec orec = g_rec;
                        g_rec.reset(); r(task.ptr(), &rA, &rB);
                        c.check(oA == rA && oB == rB, what);
                        expectRecEq(c, orec, g_rec, what);
                    };
                    runIs(oKill, rKill, "CTaskCategories::IsKillPedTask");
                    runIs(oFollow, rFollow, "CTaskCategories::IsFollowPedTask");
                    runIs(oFlee, rFlee, "CTaskCategories::IsFleePedTask");
                    g_rec.reset();
                    unsigned char oCat = oCompute(task.ptr());
                    Rec orec = g_rec;
                    g_rec.reset();
                    unsigned char rCat = rCompute(task.ptr());
                    c.expectEq<int>(oCat, rCat,
                                    "CTaskCategories::ComputeTaskCategory");
                    expectRecEq(c, orec, g_rec, "ComputeTaskCategory calls");
                }
            }
        }
    }
    // CPlayerRelationshipRecorder (16 records x 0x10, size 0x100).
    {
        VoidFn oC1, rC1, oC2, rC2, oFlush, rFlush, oD1, rD1, oD2, rD2;
        using AddFn = void (*)(void*, const void*, int);
        using GetFn = unsigned char (*)(const void*, const void*);
        using ClearFn = void (*)(void*, const void*);
        AddFn oAdd, rAdd;
        GetFn oGet, rGet;
        ClearFn oClear, rClear;
        bool ok = c.pair("_ZN27CPlayerRelationshipRecorderC1Ev", oC1, rC1);
        ok = c.pair("_ZN27CPlayerRelationshipRecorderC2Ev", oC2, rC2) && ok;
        ok = c.pair("_ZN27CPlayerRelationshipRecorder5FlushEv",
                    oFlush, rFlush) && ok;
        ok = c.pair("_ZN27CPlayerRelationshipRecorderD1Ev", oD1, rD1) && ok;
        ok = c.pair("_ZN27CPlayerRelationshipRecorderD2Ev", oD2, rD2) && ok;
        ok = c.pair("_ZN27CPlayerRelationshipRecorder15AddRelationshipEPK4CPedi",
                    oAdd, rAdd) && ok;
        ok = c.pair("_ZNK27CPlayerRelationshipRecorder25GetRelationshipWithPlayerEPK4CPed",
                    oGet, rGet) && ok;
        ok = c.pair("_ZN27CPlayerRelationshipRecorder27ClearRelationshipWithPlayerEPK4CPed",
                    oClear, rClear) && ok;
        if (ok) {
            Buf fakePeds[16];
            for (int iter = 0; iter < 120; ++iter) {
                auto seed = [&](Buf& buf) {
                    fillPat(buf.b, sizeof buf.b, 0xA0 + iter);
                    for (int i = 0; i < 16; ++i) {
                        put<void*>(buf.b, i * 0x10,
                                   c.irand(0, 2) ? static_cast<void*>(fakePeds[i].b)
                                                 : nullptr);
                        buf.b[i * 0x10 + 8] =
                            static_cast<unsigned char>(c.irand(0, 255));
                    }
                };
                Buf ob, rb;
                auto rngState = c.rng;
                seed(ob);
                c.rng = rngState;
                seed(rb);
                const int slot = c.irand(0, 15);
                const int type = iter % 4 == 0 ? 256 : iter % 4 == 1 ? -1
                                                              : c.irand(0, 300);
                oAdd(ob.b, fakePeds[slot].b, type);
                rAdd(rb.b, fakePeds[slot].b, type);
                c.expectMem(ob.b, rb.b, sizeof ob.b,
                            "CPlayerRelationshipRecorder::AddRelationship");
                c.expectEq<int>(oGet(ob.b, fakePeds[slot].b),
                                rGet(rb.b, fakePeds[slot].b),
                                "CPlayerRelationshipRecorder::GetRelationship");
                Buf stranger;
                c.expectEq<int>(oGet(ob.b, stranger.b),
                                rGet(rb.b, stranger.b),
                                "CPlayerRelationshipRecorder::Get stranger");
                oClear(ob.b, fakePeds[slot].b);
                rClear(rb.b, fakePeds[slot].b);
                c.expectMem(ob.b, rb.b, sizeof ob.b,
                            "CPlayerRelationshipRecorder::ClearRelationship");
                // ctor / Flush / dtor on sentinel buffers.
                fillPat(ob.b, sizeof ob.b, iter);
                std::memcpy(rb.b, ob.b, sizeof rb.b);
                oC1(ob.b); rC1(rb.b);
                c.expectMem(ob.b, rb.b, sizeof ob.b,
                            "CPlayerRelationshipRecorder C1");
                fillPat(ob.b, sizeof ob.b, iter + 1);
                std::memcpy(rb.b, ob.b, sizeof rb.b);
                oC2(ob.b); rC2(rb.b);
                c.expectMem(ob.b, rb.b, sizeof ob.b,
                            "CPlayerRelationshipRecorder C2");
                rngState = c.rng;
                seed(ob);
                c.rng = rngState;
                seed(rb);
                oFlush(ob.b); rFlush(rb.b);
                c.expectMem(ob.b, rb.b, sizeof ob.b,
                            "CPlayerRelationshipRecorder::Flush");
                rngState = c.rng;
                seed(ob);
                c.rng = rngState;
                seed(rb);
                oD1(ob.b); rD1(rb.b);
                c.expectMem(ob.b, rb.b, sizeof ob.b,
                            "CPlayerRelationshipRecorder D1");
                rngState = c.rng;
                seed(ob);
                c.rng = rngState;
                seed(rb);
                oD2(ob.b); rD2(rb.b);
                c.expectMem(ob.b, rb.b, sizeof ob.b,
                            "CPlayerRelationshipRecorder D2");
            }
        }
    }
}

// ------------------------------------------------------------------
DT_TEST(tasks, tasks_cover_helpers,
        "_ZN6CCover17FindDirFromVectorE7CVector",
        "_ZN6CCover34FindVectorFromFirstToMissingVertexEP12CColTrianglePiP7CVector",
        "_ZN6CCover23CalculateHorizontalSizeEP12CColTriangleP7CVector",
        "_ZN6CCover18Find2HighestPointsEP12CColTriangleP7CVectorRiS4_",
        "_ZN6CCover28RemoveCoverPointIfEntityLostEP11CCoverPoint",
        "_ZN6CCover17FindVectorFromDirEh") {
    using FindDirFn = unsigned char (*)(Vec);
    using FindVecFn = Vec (*)(unsigned char);
    using MissingFn = Vec (*)(void*, int*, Vec*);
    using HorizFn = float (*)(void*, Vec*);
    using HighestFn = void (*)(void*, Vec*, int*, int*);
    FindDirFn oDir, rDir;
    FindVecFn oVec, rVec;
    MissingFn oMissing, rMissing;
    HorizFn oHoriz, rHoriz;
    HighestFn oHighest, rHighest;
    bool ok = c.pair("_ZN6CCover17FindDirFromVectorE7CVector", oDir, rDir);
    ok = c.pair("_ZN6CCover17FindVectorFromDirEh", oVec, rVec) && ok;
    ok = c.pair("_ZN6CCover34FindVectorFromFirstToMissingVertexEP12CColTrianglePiP7CVector",
                oMissing, rMissing) && ok;
    ok = c.pair("_ZN6CCover23CalculateHorizontalSizeEP12CColTriangleP7CVector",
                oHoriz, rHoriz) && ok;
    ok = c.pair("_ZN6CCover18Find2HighestPointsEP12CColTriangleP7CVectorRiS4_",
                oHighest, rHighest) && ok;
    if (ok) {
        // FindVectorFromDir: every direction byte.
        for (int d = 0; d < 256; ++d) {
            Vec o = oVec(static_cast<unsigned char>(d));
            Vec r = rVec(static_cast<unsigned char>(d));
            c.expectMem(&o, &r, sizeof(Vec), "CCover::FindVectorFromDir");
        }
        // FindDirFromVector: structured + random directions.
        const Vec edge[] = {{0, 0, 0}, {0, 1, 0}, {0, -1, 0}, {1, 0, 0},
                            {-1, 0, 0}, {1, 1, 5}, {-1, 1, -5}, {1, -1, 0},
                            {-1, -1, 0}, {1e30f, 1e30f, 0}, {1e-30f, -1e-30f, 0},
                            {0, 1e-45f, 0}, {-0.0f, -0.0f, 0}};
        for (Vec v : edge)
            c.expectEq<int>(oDir(v), rDir(v), "CCover::FindDirFromVector edge");
        for (int i = 0; i < 3000; ++i) {
            Vec v = rv(c, -10, 10);
            c.expectEq<int>(oDir(v), rDir(v), "CCover::FindDirFromVector");
        }
        // Triangle helpers.
        for (int iter = 0; iter < 1500; ++iter) {
            Vec verts[6];
            for (auto& v : verts) v = rv(c, -20, 20);
            if (iter % 7 == 0) { // z ties
                verts[1].z = verts[0].z;
                verts[2].z = verts[0].z;
            }
            if (iter % 11 == 0) { // NaN / inf coordinates
                unsigned nanBits = 0x7FC00001u;
                std::memcpy(&verts[1].x, &nanBits, 4);
                verts[2].y = 1e30f;
            }
            int idx[3] = {c.irand(0, 5), c.irand(0, 5), c.irand(0, 5)};
            if (iter % 3 == 0) { idx[0] = 0; idx[1] = 1; idx[2] = 2; }
            unsigned char tri[0x10];
            fillPat(tri, sizeof tri, 0x99);
            std::memcpy(tri, idx, sizeof idx);
            int pair[2] = {idx[iter % 3], idx[(iter + 1) % 3]};
            Vec oMiss = oMissing(tri, pair, verts);
            Vec rMiss = rMissing(tri, pair, verts);
            c.expectMem(&oMiss, &rMiss, sizeof(Vec),
                        "CCover::FindVectorFromFirstToMissingVertex");
            c.expectF32(oHoriz(tri, verts), rHoriz(tri, verts),
                        "CCover::CalculateHorizontalSize");
            int o1 = 111, o2 = 222, r1 = 111, r2 = 222;
            oHighest(tri, verts, &o1, &o2);
            rHighest(tri, verts, &r1, &r2);
            c.check(o1 == r1 && o2 == r2, "CCover::Find2HighestPoints");
        }
    }
    // RemoveCoverPointIfEntityLost with m_NumPoints seeded both sides.
    {
        int *oNum, *rNum;
        using RemoveFn = void (*)(void*);
        RemoveFn o, r;
        if (dataPair(c, "_ZN6CCover11m_NumPointsE", oNum, rNum) &&
            c.pair("_ZN6CCover28RemoveCoverPointIfEntityLostEP11CCoverPoint",
                   o, r)) {
            const int savedO = *oNum, savedR = *rNum;
            Buf entity;
            const int types[] = {-128, -1, 0, 1, 2, 3, 4, 127};
            for (int type : types) {
                for (int hasEntity : {0, 1}) {
                    for (int num : {0, 1, 100, -5}) {
                        Buf ob, rb;
                        fillPat(ob.b, 0xA8, 0x77);
                        ob.b[0] = static_cast<unsigned char>(type);
                        put<void*>(ob.b, 0x10,
                                   hasEntity ? static_cast<void*>(entity.b)
                                             : nullptr);
                        std::memcpy(rb.b, ob.b, 0xA8);
                        *oNum = num;
                        *rNum = num;
                        o(ob.b);
                        r(rb.b);
                        c.expectMem(ob.b, rb.b, 0xA8,
                                    "CCover::RemoveCoverPointIfEntityLost");
                        c.expectEq<int>(*oNum, *rNum,
                                        "CCover::m_NumPoints");
                    }
                }
            }
            *oNum = savedO;
            *rNum = savedR;
        }
    }
}


// ==================================================================
// Wave-3 expansion (r2 triage follow-up): generic drivers over
// source-classified isolated bodies. Tables below were generated
// from ledger/functions-arm64.csv (subsystem=Tasks, uncovered
// symbols) cross-checked against source/game/Task/*.cpp bodies:
//  - ctor: pure field stores, optionally RegisterReference on a
//    null entity argument; called through a generic AAPCS slot
//    signature (int/pointer args in x-regs, float/HFA args in
//    s-regs, allocated independently per class of argument).
//  - clone: `new Self(field args)` + field copies; source pointer
//    fields zeroed (header VALIDATE_OFFSET pins), fake task pool.
//  - dtor: CleanUpOldReference / anim-callback setters only;
//    pointer fields zeroed, fake subtask / fake anim planted,
//    D0 run on an object inside the fake pool.
//  - MakeAbortable: subtask/event/ped-field bodies only (no
//    BlendAnimation/IK/vehicle helpers); fake subtask + event.
//  - Serialize: SaveValue-only bodies; real vtables planted,
//    work-buffer globals seeded on both sides (rev may write
//    through the original SaveData or its own globals).
//  - anim callbacks: field stores on task/anim buffers.
//  - CreateNext/Control/ProcessPed clean subset: nullptr /
//    m_pSubTask returns and timer/flag ProcessPed bodies.
// Excluded (stay reversed): bodies allocating route/utility
// objects, rand() in ctor, entity-ref Serialize, IK/vehicle
// MakeAbortable helpers, Create* helpers constructing subtasks
// from live ped/entity state.
namespace {

struct BigBuf {
    alignas(16) unsigned char b[0x1000];
};
struct TimerSeed {
    unsigned* o = nullptr;
    unsigned* r = nullptr;
    unsigned so = 0, sr = 0;
    bool ok = false;
    explicit TimerSeed(dt::Ctx& c) {
        ok = dataPair(c, "_ZN6CTimer22m_snTimeInMillisecondsE", o, r);
        if (ok) { so = *o; sr = *r; *o = *r = 123456789u; }
    }
    ~TimerSeed() { if (ok) { *o = so; *r = sr; } }
};
void zeroPtrs(unsigned char* buf, unsigned mask) {
    for (int i = 0; i < 21; ++i)
        if (mask & (1u << i)) put<void*>(buf, i * 8, nullptr);
}
// Anim association callback slots (m_cb +0x50, m_pCBData +0x58)
// hold per-library function / per-side this pointers: verify
// changed-vs-pattern agreement, then normalise out.
void expectAnim(dt::Ctx& c, unsigned char* oa, unsigned char* ra,
                const unsigned char* pattern, const char* what) {
    for (size_t off : {0x50u, 0x58u}) {
        void* op = get<void*>(oa, off);
        void* rp = get<void*>(ra, off);
        void* pp = get<void*>(pattern, off);
        c.check((op == pp) == (rp == pp), what);
        put<void*>(oa, off, nullptr);
        put<void*>(ra, off, nullptr);
    }
    c.expectMem(oa, ra, 0x100, what);
}

struct CtorCase { const char* name; const char* c1; const char* c2; const char* args; };
struct CloneCase { const char* name; const char* sym; unsigned ptrMask;
                   int entityOff = -1; };
struct DtorCase { const char* name; const char* d0; const char* d1; const char* d2;
                  unsigned ptrMask; int animOff; int complex; };
struct MaCase { const char* name; const char* sym; unsigned ptrMask; int animOff; int complex;
                int eventRequired = 0; };
struct SerCase { const char* name; const char* sym; const char* vtable; unsigned ptrMask; };
struct CbCase { const char* name; const char* sym; unsigned ptrMask; int animOff; };
struct CleanCase { const char* name; const char* sym; unsigned ptrMask; int boolRet; };

using CtorFn = void (*)(void*, uint64_t, uint64_t, uint64_t, uint64_t,
                        uint64_t, float, float, float, float, float, float);

// Fake entity whose RegisterReference returns immediately
// (type 1 building, no 0x440 flag bits, m_iplIndex 0: Entity.cpp
// early-out), for ctors/clones that register unguarded
// (PresentIDToCop). Same address on both sides, so a stored
// pointer compares equal.
void* fakeEntity() {
    static BigBuf ent;
    std::memset(ent.b, 0, sizeof ent.b);
    ent.b[0x5A] = 1; // CEntityInfo nType = building
    return ent.b;
}

void runCtor(dt::Ctx& c, const CtorCase& tc) {
    static BigBuf sentinel;
    const char* syms[2] = {tc.c1, tc.c2};
    const int intVals[] = {0, 1, -1, 2, 3, 7, 100, -100, 127, 255,
                           1000, -1000, 65535, 42, 5, 9};
    const float floatVals[] = {0.0f, -0.0f, 1.0f, -1.0f, 0.5f, -2.25f,
                               3.5f, 100.0f, -100.0f, 1e-5f, 6.2831855f,
                               0.1f, 2.0f, -0.5f, 45.0f, 1e30f};
    // Some ctors allocate subtasks from the task pool
    // (CarGoToPointNearDoorUntilDoorNotInUse: two `new`s); with
    // no pool installed ms_pTaskPool is null and the ctor
    // crashes on either side. Install identical fake pools and
    // normalise stored pool pointers to slot indices.
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    auto normPoolPtrs = [](unsigned char* buf, FakePool& pool) {
        for (int i = 0; i < 0xA8 / 8; ++i) {
            void* v = get<void*>(buf, i * 8);
            const uintptr_t addr = reinterpret_cast<uintptr_t>(v);
            const uintptr_t base =
                reinterpret_cast<uintptr_t>(pool.storage);
            if (addr >= base && addr < base + sizeof pool.storage)
                put<uint64_t>(buf, i * 8,
                              (addr - base) / 0xA8 + 1);
        }
    };
    for (const char* sym : syms) {
        if (!sym) continue;
        CtorFn o, r;
        if (!c.pair(sym, o, r)) continue;
        for (int iter = 0; iter < 24; ++iter) {
            uint64_t islot[5] = {};
            float fslot[6] = {};
            int ni = 0, nf = 0;
            fillPat(sentinel.b, sizeof sentinel.b, 0x66);
            std::memcpy(sentinel.b, "TaskTest", 9);
            for (const char* a = tc.args; *a; ++a) {
                switch (*a) {
                case 'i': islot[ni] = static_cast<uint64_t>(static_cast<int64_t>(
                              intVals[(iter + ni * 5) % 16])); ++ni; break;
                // Valid bool only: original normalises (and #1 /
                // cmp), reversed stores the low byte of an
                // assumed-valid bool; 7/-1/42 are out of domain
                // (r4 InAirAndLand @0x19, Jump @0x34).
                case 'b': islot[ni] = (iter >> (ni % 3)) & 1; ++ni; break;
                // Task-sequence id: ctor does
                // ++msTaskSequence[id].m_iRefCount with no range
                // check (array is 64); keep id in domain.
                case 'q': islot[ni] = static_cast<uint64_t>(
                              (iter * 7 + ni * 13) % 64); ++ni; break;
                case 'e': islot[ni++] = reinterpret_cast<uint64_t>(
                              fakeEntity()); break;
                case 'n': islot[ni++] = 0; break;
                case 'p': islot[ni++] = reinterpret_cast<uint64_t>(sentinel.b); break;
                case 's': islot[ni++] = reinterpret_cast<uint64_t>("Brain"); break;
                case 'f': fslot[nf] = floatVals[(iter + nf * 3) % 16]; ++nf; break;
                case 'v': for (int k = 0; k < 3; ++k) {
                              fslot[nf] = floatVals[(iter + nf * 3) % 16];
                              ++nf;
                          } break;
                case 'w': for (int k = 0; k < 2; ++k) {
                              fslot[nf] = floatVals[(iter + nf * 3) % 16];
                              ++nf;
                          } break;
                }
            }
            Buf ob, rb;
            fillPat(ob.b, 0xA8, iter * 7 + 3);
            std::memcpy(rb.b, ob.b, 0xA8);
            unsigned char flagInit[16];
            for (int i = 0; i < 8; ++i)
                flagInit[i] = static_cast<unsigned char>(0x80 | (i * 11 & 0x7F));
            op.reset(0xA8, 8, 0, flagInit, 0x44 + iter);
            o(ob.b, islot[0], islot[1], islot[2], islot[3], islot[4],
              fslot[0], fslot[1], fslot[2], fslot[3], fslot[4], fslot[5]);
            fillPat(sentinel.b, sizeof sentinel.b, 0x66);
            std::memcpy(sentinel.b, "TaskTest", 9);
            if (std::strchr(tc.args, 'e')) fakeEntity();
            rp.reset(0xA8, 8, 0, flagInit, 0x44 + iter);
            r(rb.b, islot[0], islot[1], islot[2], islot[3], islot[4],
              fslot[0], fslot[1], fslot[2], fslot[3], fslot[4], fslot[5]);
            normPoolPtrs(ob.b, op);
            normPoolPtrs(rb.b, rp);
            // Bytes orig left at the prefill pattern are
            // unwritten padding/uninit (r3 Facial @18); rev
            // zeroing them is not a behaviour difference.
            for (int i = 0; i < 0xA8; ++i) {
                unsigned char pat = static_cast<unsigned char>(
                    (iter * 7 + 3) + i * 37 + (i >> 3));
                if (ob.b[i] == pat) rb.b[i] = pat;
            }
            expectObj(c, ob.b, rb.b, 0xA8, sym);
            expectPoolEq(c, op, rp, sym);
        }
    }
    op.restore();
    rp.restore();
}

void runClone(dt::Ctx& c, const CloneCase& tc, FakePool& op, FakePool& rp) {
    using CloneFn = void* (*)(const void*);
    CloneFn o, r;
    if (!c.pair(tc.sym, o, r)) return;
    for (int iter = 0; iter < 40; ++iter) {
        Buf src;
        if (iter < 3) fillPat(src.b, 0xA8, iter * 0x55);
        else fillRand(c, src.b, 0xA8);
        zeroPtrs(src.b, tc.ptrMask);
        if (tc.entityOff >= 0)
            put<void*>(src.b, tc.entityOff, fakeEntity());
        src.b[0x20] = 0; // terminate any inline name[8] at +0x19
        const int n = 8;
        unsigned char flagInit[16];
        for (int i = 0; i < n; ++i)
            flagInit[i] = static_cast<unsigned char>(0x80 | ((i * 11 + iter) & 0x7F));
        const int freeIndex = (iter % (n + 1)) - 1;
        op.reset(0xA8, n, freeIndex, flagInit, 0x33 + iter);
        rp.reset(0xA8, n, freeIndex, flagInit, 0x33 + iter);
        void* oRet = o(src.b);
        void* rRet = r(src.b);
        int oi = op.indexOf(oRet), ri = rp.indexOf(rRet);
        c.expectEq<int>(oi, ri, tc.sym);
        expectPoolEq(c, op, rp, tc.sym);
        if (oi >= 0 && ri >= 0) {
            // Mask bytes orig clone left at pool pattern
            // (padding/tail past class size, r3 Swim @72).
            unsigned char* os = op.storage + oi * 0xA8;
            unsigned char* rs = rp.storage + ri * 0xA8;
            for (int i = 0; i < 0xA8; ++i) {
                size_t idx = static_cast<size_t>(oi) * 0xA8 + i;
                unsigned char pat = static_cast<unsigned char>(
                    (0x33 + iter) + idx * 37 + (idx >> 3));
                if (os[i] == pat) rs[i] = pat;
            }
            expectObj(c, os, rs, 0xA8, tc.sym);
        }
        else
            c.check((oRet == nullptr) == (rRet == nullptr), tc.sym);
    }
}

void runDtor(dt::Ctx& c, const DtorCase& tc, FakePool& op, FakePool& rp) {
    const char* syms[3] = {tc.d0, tc.d1, tc.d2};
    for (int which = 0; which < 3; ++which) {
        const char* sym = syms[which];
        if (!sym) continue;
        // CTaskSimple is abstract: D0 is the pure-virtual trap
        // (r3 dtor_w3_a signal 5 on first entry).
        if (which == 0 && std::strcmp(tc.name, "CTaskSimple") == 0)
            continue;
        VoidFn o, r;
        if (!c.pair(sym, o, r)) continue;
        for (int iter = 0; iter < 12; ++iter) {
            const bool withSub = tc.complex && (iter & 1);
            const bool withAnim = tc.animOff >= 0 && (iter & 2);
            FakeTask sub;
            sub.init(2222);
            Buf oa, ra;
            fillPat(oa.b, 0x100, 0x70 + iter);
            std::memcpy(ra.b, oa.b, 0x100);
            unsigned char animPat[0x100];
            std::memcpy(animPat, oa.b, 0x100);
            auto setup = [&](unsigned char* buf, unsigned char* anim) {
                fillPat(buf, 0xA8, iter * 7 + 1);
                // Tail fields are strings/flags gating global
                // calls in some dtors (Partner m_animString
                // +0x72 / m_animsReferenced +0x82 ->
                // GetAnimationBlockIndex on pattern bytes);
                // zero them: dtors do not read tail scalars.
                std::memset(buf + 0x60, 0, 0xA8 - 0x60);
                zeroPtrs(buf, tc.ptrMask);
                if (tc.complex)
                    put<void*>(buf, 0x10, withSub ? sub.ptr() : nullptr);
                if (tc.animOff >= 0)
                    put<void*>(buf, tc.animOff,
                               withAnim ? static_cast<void*>(anim) : nullptr);
            };
            if (which == 0) {
                // Deleting destructor: object inside the fake pool.
                unsigned char flagInit[16];
                for (int i = 0; i < 8; ++i)
                    flagInit[i] = static_cast<unsigned char>(0x80 | (i * 11 & 0x7F));
                op.reset(0xA8, 8, 0, flagInit, 0x44);
                rp.reset(0xA8, 8, 0, flagInit, 0x44);
                unsigned char* ob = op.storage + 3 * 0xA8;
                unsigned char* rb = rp.storage + 3 * 0xA8;
                setup(ob, oa.b);
                setup(rb, ra.b);
                g_rec.reset(); o(ob); Rec orec = g_rec;
                g_rec.reset(); r(rb);
                expectObj(c, ob, rb, 0xA8, sym);
                expectRecEq(c, orec, g_rec, sym);
                expectPoolEq(c, op, rp, sym);
            } else {
                Buf ob, rb;
                setup(ob.b, oa.b);
                setup(rb.b, ra.b);
                g_rec.reset(); o(ob.b); Rec orec = g_rec;
                g_rec.reset(); r(rb.b);
                expectObj(c, ob.b, rb.b, 0xA8, sym);
                expectRecEq(c, orec, g_rec, sym);
            }
            if (withAnim) expectAnim(c, oa.b, ra.b, animPat, sym);
        }
    }
}

void runMa(dt::Ctx& c, const MaCase& tc) {
    AbortFn o, r;
    if (!c.pair(tc.sym, o, r)) return;
    const int prios[] = {-1, 0, 1, 2, 3};
    const int eventTypes[] = {9, 10, 32, 52, 58, 66, 999, 2,
                              3, 41, 64, 73, 31, 33, 93};
    const int eventPrios[] = {0, 56, 57, 62, 70, 71, 100};
    const int subTypes[] = {202, 207, 915, 999, 1603, 912, 233};
    const short animIds[] = {350, 348, 0, 127};
    const int weapons[] = {54, 49, 50, 0};
    const float healths[] = {0.0f, 5.0f, 50.0f, 100.0f, -10.0f};
    for (int iter = 0; iter < 120; ++iter) {
        const int prio = prios[iter % 5];
        const bool withAnim = tc.animOff >= 0 && (iter % 3) != 0;
        // GiveCPR dereferences the event unguarded at
        // priority != 2 (r4 makeabortable_w3_b_3 crash).
        const bool withEvent = tc.eventRequired || (iter % 7) != 0;
        FakeTask sub;
        sub.init(subTypes[(iter * 3) % 7], nullptr, 1, nullptr,
                 iter & 1);
        // Inflictor entity type byte (EvasiveDive reads +0x5A
        // of event+0x18, here the fake subtask).
        sub.b[0x5A] = static_cast<unsigned char>(iter % 3 == 0 ? 2 : 3);
        static BigBuf ptrSentinel;
        auto setup = [&](Buf& buf, BigBuf& ped, BigBuf& intel,
                         Buf& anim, Buf& event) {
            fillPat(buf.b, 0xA8, 0x30 + iter);
            zeroPtrs(buf.b, tc.ptrMask);
            // Non-anim/subtask pointer fields (target vehicle/ped)
            // point at a zeroed sentinel: some bodies dereference
            // them unguarded (e.g. PickUpBike vehicle flag).
            for (int i = 0; i < 21; ++i)
                if ((tc.ptrMask & (1u << i)) && i * 8 != 0x10 &&
                    i * 8 != tc.animOff)
                    put<void*>(buf.b, i * 8, ptrSentinel.b);
            if (tc.complex) put<void*>(buf.b, 0x10, sub.ptr());
            fillPat(anim.b, 0x100, 0x70 + iter);
            put<float>(anim.b, 0x30, 0.5f);
            put<float>(anim.b, 0x34, 0.25f);
            put<unsigned short>(anim.b, 0x46,
                                static_cast<unsigned short>(iter & 1 ? 0x14 : 0x04));
            put<short>(anim.b, 0x44, animIds[iter % 4]);
            if (tc.animOff >= 0)
                put<void*>(buf.b, tc.animOff,
                           withAnim ? static_cast<void*>(anim.b) : nullptr);
            std::memset(ped.b, 0, sizeof ped.b);
            put<float>(ped.b, 0x6AC, healths[iter % 5]);
            ped.b[0x585] = static_cast<unsigned char>(iter & 1);
            ped.b[0x586] = static_cast<unsigned char>((iter >> 1) & 1);
            ped.b[0x587] = static_cast<unsigned char>((iter >> 2) & 1);
            put<int>(ped.b, 0x54C,
                     iter % 4 == 0 ? 6 : iter % 4 == 1 ? 22
                     : iter % 4 == 2 ? 63 : 0);
            ped.b[0x58C] =
                static_cast<unsigned char>((iter >> 3) & 1 ? 0x40 : 0);
            // Intelligence pointer: LieInBed writes through
            // ped+0x538 unguarded (r4 makeabortable_w3_a_4
            // crash with the zeroed ped).
            std::memset(intel.b, 0, sizeof intel.b);
            put<void*>(ped.b, 0x538, intel.b);
            put<float>(ped.b, 0x8, 10.0f);
            put<float>(ped.b, 0xC, 20.0f);
            put<float>(ped.b, 0x10, 30.0f);
            fillPat(event.b, 0x100, 0x52);
            put<void*>(event.b, 0x00, g_fakeEventVtablePrio);
            put<int>(event.b, 0x10, eventTypes[iter % 15]);
            put<int>(event.b, 0x14, eventPrios[iter % 7]);
            put<void*>(event.b, 0x18, sub.ptr());
            event.b[0x0D] = static_cast<unsigned char>(iter & 1);
            event.b[0x48] = static_cast<unsigned char>((iter >> 1) & 1);
            put<unsigned short>(event.b, 0x0E, 0x137);
            put<int>(event.b, 0x24, weapons[iter % 4]);
        };
        Buf ob, rb, oa, ra, oe, re;
        BigBuf op, rp, oi, ri;
        setup(ob, op, oi, oa, oe);
        setup(rb, rp, ri, ra, re);
        unsigned char animPat[0x100];
        std::memcpy(animPat, oa.b, 0x100);
        std::memset(ptrSentinel.b, 0, sizeof ptrSentinel.b);
        g_rec.reset();
        int oret = o(ob.b, op.b, prio, withEvent ? oe.b : nullptr);
        Rec orec = g_rec;
        static BigBuf sentinelCap;
        std::memcpy(sentinelCap.b, ptrSentinel.b, sizeof sentinelCap.b);
        std::memset(ptrSentinel.b, 0, sizeof ptrSentinel.b);
        g_rec.reset();
        int rret = r(rb.b, rp.b, prio, withEvent ? re.b : nullptr);
        c.expectMem(sentinelCap.b, ptrSentinel.b, sizeof sentinelCap.b, tc.sym);
        expectBool(c, oret, rret, tc.sym);
        // Forwarded event pointer is per-side (oe vs re);
        // remap the recorded original pointer to the reversed
        // side's buffer before the strict record compare.
        // (r4: every complex forwarder failed this check.)
        if (orec.abortEvent == oe.b) orec.abortEvent = re.b;
        if (orec.stopEvent == oe.b) orec.stopEvent = re.b;
        expectRecEq(c, orec, g_rec, tc.sym);
        if (tc.animOff >= 0) {
            c.check((get<void*>(ob.b, tc.animOff) == nullptr) ==
                        (get<void*>(rb.b, tc.animOff) == nullptr), tc.sym);
            put<void*>(ob.b, tc.animOff, nullptr);
            put<void*>(rb.b, tc.animOff, nullptr);
        }
        c.expectMem(ob.b, rb.b, 0xA8, tc.sym);
        put<void*>(op.b, 0x538, nullptr);
        put<void*>(rp.b, 0x538, nullptr);
        c.expectMem(op.b, rp.b, sizeof op.b, tc.sym);
        c.expectMem(oi.b, ri.b, sizeof oi.b, tc.sym);
        if (withAnim) expectAnim(c, oa.b, ra.b, animPat, tc.sym);
    }
}

struct WorkBuf {
    unsigned char** buf = nullptr;
    unsigned* pos = nullptr;
    unsigned* size = nullptr;
    unsigned char* fence = nullptr;
    unsigned char* savedBuf = nullptr;
    unsigned savedPos = 0, savedSize = 0;
    unsigned char savedFence = 0;
    bool ok = false;
    void init(dt::Ctx& c, bool origSide) {
        auto get = [&](const char* m) -> void* {
            return origSide ? c.origFn(m) : c.revFn(m);
        };
        buf = static_cast<unsigned char**>(
            get("_ZN19CGenericGameStorage14_ms_WorkBufferE"));
        pos = static_cast<unsigned*>(
            get("_ZN19CGenericGameStorage16ms_WorkBufferPosE"));
        size = static_cast<unsigned*>(
            get("_ZN19CGenericGameStorage17ms_WorkBufferSizeE"));
        fence = static_cast<unsigned char*>(get("UseDataFence"));
        ok = buf && pos && size;
        if (ok) {
            savedBuf = *buf; savedPos = *pos; savedSize = *size;
            if (fence) savedFence = *fence;
        }
    }
    void seed(unsigned char* b, unsigned char fenceVal) {
        if (!ok) return;
        *buf = b; *pos = 0; *size = 0x800;
        if (fence) *fence = fenceVal;
    }
    void restore() {
        if (!ok) return;
        *buf = savedBuf; *pos = savedPos; *size = savedSize;
        if (fence) *fence = savedFence;
    }
};

void runSer(dt::Ctx& c, const SerCase& tc, WorkBuf& wo, WorkBuf& wr) {
    VoidFn o, r;
    if (!c.pair(tc.sym, o, r)) return;
    void* ovt = c.origFn(tc.vtable);
    void* rvt = c.revFn(tc.vtable);
    if (!ovt || !rvt) { c.check(false, tc.vtable); return; }
    static unsigned char bufO[0x800], bufR[0x800], capO[0x800];
    for (int iter = 0; iter < 16; ++iter) {
        Buf ob, rb;
        fillPat(ob.b, 0xA8, iter * 13 + 5);
        zeroPtrs(ob.b, tc.ptrMask);
        std::memcpy(rb.b, ob.b, 0xA8);
        put<void*>(ob.b, 0, static_cast<unsigned char*>(ovt) + 0x10);
        put<void*>(rb.b, 0, static_cast<unsigned char*>(rvt) + 0x10);
        const unsigned char fenceVal = static_cast<unsigned char>(iter & 1);
        fillPat(bufO, sizeof bufO, 0x91);
        fillPat(bufR, sizeof bufR, 0x91);
        wo.seed(bufO, fenceVal);
        wr.seed(bufR, fenceVal);
        o(ob.b);
        const unsigned oPos = wo.ok ? *wo.pos : 0;
        std::memcpy(capO, bufO, sizeof capO);
        fillPat(bufO, sizeof bufO, 0x91);
        fillPat(bufR, sizeof bufR, 0x91);
        wo.seed(bufO, fenceVal);
        wr.seed(bufR, fenceVal);
        r(rb.b);
        const unsigned rPosO = wo.ok ? *wo.pos : 0;
        const unsigned rPosR = wr.ok ? *wr.pos : 0;
        // Rev writes via original SaveData (bufO) or its own
        // globals (bufR); compare whichever stream it used.
        const bool revOwn = rPosR > 0;
        c.expectEq<unsigned>(oPos, revOwn ? rPosR : rPosO, tc.sym);
        c.expectMem(capO, revOwn ? bufR : bufO, sizeof capO, tc.sym);
        expectObj(c, ob.b, rb.b, 0xA8, tc.sym);
    }
}

void runCb(dt::Ctx& c, const CbCase& tc) {
    using CbFn = void (*)(void*, void*);
    CbFn o, r;
    if (!c.pair(tc.sym, o, r)) return;
    const short animIds[] = {0, 1, 0x2F, 0x37, 0x38, 0x39, 0x3A, 0x3B,
                             0x8D, 0xE2, 0xE3, 127, 191, 255, -1, 54};
    for (int iter = 0; iter < 32; ++iter) {
        Buf oa, ra, ob, rb;
        auto setup = [&](Buf& task, Buf& anim) {
            fillPat(task.b, 0xA8, iter * 3 + 1);
            zeroPtrs(task.b, tc.ptrMask);
            fillPat(anim.b, 0x100, 0x70 + iter);
            put<short>(anim.b, 0x44, animIds[iter % 16]);
            put<float>(anim.b, 0x30, iter & 1 ? 0.5f : -0.5f);
            put<float>(anim.b, 0x34, 0.25f);
            if (tc.animOff >= 0)
                // Always planted: some callbacks dereference
                // m_pAnim unguarded (GetUp, EvasiveStep).
                put<void*>(task.b, tc.animOff, static_cast<void*>(anim.b));
        };
        setup(ob, oa);
        setup(rb, ra);
        o(oa.b, ob.b);
        r(ra.b, rb.b);
        if (tc.animOff >= 0) {
            c.check((get<void*>(ob.b, tc.animOff) == nullptr) ==
                        (get<void*>(rb.b, tc.animOff) == nullptr), tc.sym);
            put<void*>(ob.b, tc.animOff, nullptr);
            put<void*>(rb.b, tc.animOff, nullptr);
        }
        c.expectMem(ob.b, rb.b, 0xA8, tc.sym);
        c.expectMem(oa.b, ra.b, 0x100, tc.sym);
    }
}

void runClean(dt::Ctx& c, const CleanCase& tc) {
    PtrPedFn o, r;
    if (!c.pair(tc.sym, o, r)) return;
    for (int iter = 0; iter < 40; ++iter) {
        FakeTask sub;
        sub.init(912, nullptr, 1, nullptr, iter & 1);
        auto setup = [&](Buf& buf, BigBuf& ped, BigBuf& intel,
                         BigBuf& target) {
            fillPat(buf.b, 0xA8, iter * 11 + 2);
            zeroPtrs(buf.b, tc.ptrMask);
            put<void*>(buf.b, 0x10, sub.ptr()); // m_pSubTask / first ptr field
            std::memset(ped.b, 0, sizeof ped.b);
            std::memset(intel.b, 0, sizeof intel.b);
            std::memset(target.b, 0, sizeof target.b);
            // entity slot read by InteriorUseInfo: same sentinel
            // address on both sides; attractor entity slot +0x10
            // stays null so no entity deref is reached.
            static unsigned char entitySentinel[16] = {};
            put<void*>(target.b, 0x20, entitySentinel);
            put<void*>(ped.b, 0x538, intel.b);
            ped.b[0x585] = static_cast<unsigned char>(iter & 1);
            ped.b[0x4B] = static_cast<unsigned char>(iter * 7);
            target.b[0x4B] = ped.b[0x4B];
            // Interior/attractor info pointer fields, when the
            // class has one at +0x18, point at the target buffer
            // on alternating iterations.
            if (iter & 1) {
                put<void*>(buf.b, 0x18, target.b);
                put<void*>(buf.b, 0x28, target.b);
            }
        };
        Buf ob, rb;
        BigBuf op, rp, oi, ri, ot, rt;
        setup(ob, op, oi, ot);
        setup(rb, rp, ri, rt);
        // Per-side intelligence/target pointers inside ped/object
        // differ; normalise the ped intelligence slot out.
        g_rec.reset();
        void* oret = o(ob.b, op.b);
        Rec orec = g_rec;
        g_rec.reset();
        void* rret = r(rb.b, rp.b);
        if (tc.boolRet) {
            expectBool(c, static_cast<int>(reinterpret_cast<uintptr_t>(oret) & 0xFF),
                       static_cast<int>(reinterpret_cast<uintptr_t>(rret) & 0xFF),
                       tc.sym);
        } else {
            auto norm = [&](void* p, Buf& buf) -> int {
                if (!p) return 0;
                if (p == sub.ptr()) return 1;
                if (p == buf.b) return 2;
                return 3;
            };
            c.expectEq<int>(norm(oret, ob), norm(rret, rb), tc.sym);
        }
        expectRecEq(c, orec, g_rec, tc.sym);
        put<void*>(ob.b, 0x18, nullptr);
        put<void*>(rb.b, 0x18, nullptr);
        put<void*>(ob.b, 0x28, nullptr);
        put<void*>(rb.b, 0x28, nullptr);
        c.expectMem(ob.b, rb.b, 0xA8, tc.sym);
        put<void*>(op.b, 0x538, nullptr);
        put<void*>(rp.b, 0x538, nullptr);
        c.expectMem(op.b, rp.b, sizeof op.b, tc.sym);
        c.expectMem(oi.b, ri.b, sizeof oi.b, tc.sym);
    }
}

const CtorCase kCtor0[] = {
    {"CTaskSimpleDieInCar", "_ZN19CTaskSimpleDieInCarC1E12AssocGroupId11AnimationId", "_ZN19CTaskSimpleDieInCarC2E12AssocGroupId11AnimationId", "ii"},
    {"CTaskComplexSitDownThenIdleThenStandUp", "_ZN38CTaskComplexSitDownThenIdleThenStandUpC1Eihh", "_ZN38CTaskComplexSitDownThenIdleThenStandUpC2Eihh", "iii"},
    {"CTaskComplexCrossRoadLookAndAchieveHeading", "_ZN42CTaskComplexCrossRoadLookAndAchieveHeadingC1Eif", "_ZN42CTaskComplexCrossRoadLookAndAchieveHeadingC2Eif", "if"},
    {"CTaskComplexInAirAndLand", "_ZN24CTaskComplexInAirAndLandC1Ebb", "_ZN24CTaskComplexInAirAndLandC2Ebb", "bb"},
    {"CTaskComplexBeInGroup", "_ZN21CTaskComplexBeInGroupC1Eib", "_ZN21CTaskComplexBeInGroupC2Eib", "ib"},
    {"CTaskSimplePlayHandSignalAnim", "_ZN29CTaskSimplePlayHandSignalAnimC1E11AnimationIdfhb", "_ZN29CTaskSimplePlayHandSignalAnimC2E11AnimationIdfhb", "ifib"},
    {"CTaskSimpleAchieveHeading", "_ZN25CTaskSimpleAchieveHeadingC1Efff", "_ZN25CTaskSimpleAchieveHeadingC2Efff", "fff"},
    {"CTaskSimpleBeKickedOnGround", "_ZN27CTaskSimpleBeKickedOnGroundC1Ev", "_ZN27CTaskSimpleBeKickedOnGroundC2Ev", ""},
    {"CTaskComplexKillAllThreats", "_ZN26CTaskComplexKillAllThreatsC1Ejjj", "_ZN26CTaskComplexKillAllThreatsC2Ejjj", "iii"},
    {"CTaskSimpleDrown", "_ZN16CTaskSimpleDrownC1Ev", "_ZN16CTaskSimpleDrownC2Ev", ""},
    {"CTaskComplexUseClosestFreeScriptedAttractor", "_ZN43CTaskComplexUseClosestFreeScriptedAttractorC1Eb", "_ZN43CTaskComplexUseClosestFreeScriptedAttractorC2Eb", "b"},
    {"CTaskComplexWanderFlee", "_ZN22CTaskComplexWanderFleeC1Eih", "_ZN22CTaskComplexWanderFleeC2Eih", "ii"},
    {"CTaskSimpleJump", "_ZN15CTaskSimpleJumpC1Eb", "_ZN15CTaskSimpleJumpC2Eb", "b"},
    {"CTaskComplexJump", "_ZN16CTaskComplexJumpC1Ei", "_ZN16CTaskComplexJumpC2Ei", "i"},
    {"CTaskSimpleBeHitWhileMoving", "_ZN27CTaskSimpleBeHitWhileMovingC1Eii", "_ZN27CTaskSimpleBeHitWhileMovingC2Eii", "ii"},
    {"CTaskSimpleSitDown", "_ZN18CTaskSimpleSitDownC1Eh", "_ZN18CTaskSimpleSitDownC2Eh", "i"},
    {"CTaskSimpleStandUp", "_ZN18CTaskSimpleStandUpC1Eh", "_ZN18CTaskSimpleStandUpC2Eh", "i"},
    {"CTaskSimpleHitHead", "_ZN18CTaskSimpleHitHeadC1Ev", "_ZN18CTaskSimpleHitHeadC2Ev", ""},
    {"CTaskSimpleFall", "_ZN15CTaskSimpleFallC1E11AnimationId12AssocGroupIdj", "_ZN15CTaskSimpleFallC2E11AnimationId12AssocGroupIdj", "iii"},
    {"CTaskSimpleRunAnim", "_ZN18CTaskSimpleRunAnimC1E12AssocGroupId11AnimationIdfb", "_ZN18CTaskSimpleRunAnimC2E12AssocGroupId11AnimationIdfb", "iifb"},
    {"CTaskSimpleDuck", "_ZN15CTaskSimpleDuckC1Ehts", "_ZN15CTaskSimpleDuckC2Ehts", "iii"},
    {"CTaskSimpleIKManager", "_ZN20CTaskSimpleIKManagerC1Ev", "_ZN20CTaskSimpleIKManagerC2Ev", ""},
    {"CTaskComplexUseSequence", "_ZN23CTaskComplexUseSequenceC1Ei", "_ZN23CTaskComplexUseSequenceC2Ei", "q"},
    {"CTaskComplexObserveTrafficLightsAndAchieveHeading", "_ZN49CTaskComplexObserveTrafficLightsAndAchieveHeadingC1Eif", "_ZN49CTaskComplexObserveTrafficLightsAndAchieveHeadingC2Eif", "if"},
    {"CTaskComplexWanderProstitute", "_ZN28CTaskComplexWanderProstituteC1Eihb", "_ZN28CTaskComplexWanderProstituteC2Eihb", "iib"},
    {"CTaskComplexPlayHandSignalAnim", "_ZN30CTaskComplexPlayHandSignalAnimC1E11AnimationIdf", "_ZN30CTaskComplexPlayHandSignalAnimC2E11AnimationIdf", "if"},
    {"CTaskComplexDieInCar", "_ZN20CTaskComplexDieInCarC1E11eWeaponType", "_ZN20CTaskComplexDieInCarC2E11eWeaponType", "i"},
    {"CTaskComplexPolicePursuit", "_ZN25CTaskComplexPolicePursuitC1Ev", "_ZN25CTaskComplexPolicePursuitC2Ev", ""},
    {"CTaskSimpleLand", "_ZN15CTaskSimpleLandC1E11AnimationId", "_ZN15CTaskSimpleLandC2E11AnimationId", "i"},
    {"CTaskSimpleAnim", "_ZN15CTaskSimpleAnimC2Eb", nullptr, "b"},
};
const CtorCase kCtor1[] = {
    {"CTaskComplexFallAndGetUp", "_ZN24CTaskComplexFallAndGetUpC1E11AnimationId12AssocGroupIdi", "_ZN24CTaskComplexFallAndGetUpC2E11AnimationId12AssocGroupIdi", "iii"},
    {"CTaskComplexFallAndStayDown", "_ZN27CTaskComplexFallAndStayDownC1E11AnimationId12AssocGroupId", "_ZN27CTaskComplexFallAndStayDownC2E11AnimationId12AssocGroupId", "ii"},
    {"CTaskSimpleSitIdle", "_ZN18CTaskSimpleSitIdleC1Eih", "_ZN18CTaskSimpleSitIdleC2Eih", "ii"},
    {"CTaskSimpleRunTimedAnim", "_ZN23CTaskSimpleRunTimedAnimC1E12AssocGroupId11AnimationIdffib", "_ZN23CTaskSimpleRunTimedAnimC2E12AssocGroupId11AnimationIdffib", "iiffib"},
    {"CTaskSimplePlayerOnFire", "_ZN23CTaskSimplePlayerOnFireC1Ev", "_ZN23CTaskSimplePlayerOnFireC2Ev", ""},
    {"CTaskSimpleFacial", "_ZN17CTaskSimpleFacialC1Eii", "_ZN17CTaskSimpleFacialC2Eii", "ii"},
    {"CTaskComplexWander", "_ZN18CTaskComplexWanderC2Eihbf", nullptr, "iibf"},
    {"CTaskComplexUseMobilePhone", "_ZN26CTaskComplexUseMobilePhoneC1Ei", "_ZN26CTaskComplexUseMobilePhoneC2Ei", "i"},
    {"CTaskComplexWanderGang", "_ZN22CTaskComplexWanderGangC1Eihibf", "_ZN22CTaskComplexWanderGangC2Eihibf", "iiibf"},
    {"CTaskSimpleInAir", "_ZN16CTaskSimpleInAirC1Ebbb", "_ZN16CTaskSimpleInAirC2Ebbb", "bbb"},
    {"CTaskComplexTreatAccident", "_ZN25CTaskComplexTreatAccidentC1EP9CAccident", "_ZN25CTaskComplexTreatAccidentC2EP9CAccident", "n"},
    {"CTaskComplexCarDriveWander", "_ZN26CTaskComplexCarDriveWanderC1EP8CVehicleif", "_ZN26CTaskComplexCarDriveWanderC2EP8CVehicleif", "nif"},
    {"CTaskComplexWaitAtAttractor", "_ZN27CTaskComplexWaitAtAttractorC1EP13CPedAttractori", "_ZN27CTaskComplexWaitAtAttractorC2EP13CPedAttractori", "ni"},
    {"CTaskComplexUseAttractor", "_ZN24CTaskComplexUseAttractorC1EP13CPedAttractor", "_ZN24CTaskComplexUseAttractorC2EP13CPedAttractor", "n"},
    {"CTaskComplexUsePairedAttractor", "_ZN30CTaskComplexUsePairedAttractorC1EP13CPedAttractor", "_ZN30CTaskComplexUsePairedAttractorC2EP13CPedAttractor", "n"},
    {"CTaskComplexUseAttractorPartner", "_ZN31CTaskComplexUseAttractorPartnerC1EbPK19CScriptedEffectPair", "_ZN31CTaskComplexUseAttractorPartnerC2EbPK19CScriptedEffectPair", "bn"},
    {"CTaskComplexEnterCarAsDriver", "_ZN28CTaskComplexEnterCarAsDriverC1EP8CVehicle", "_ZN28CTaskComplexEnterCarAsDriverC2EP8CVehicle", "n"},
    {"CTaskUtilityLineUpPedWithCar", "_ZN28CTaskUtilityLineUpPedWithCarC1ERK7CVectoriii", "_ZN28CTaskUtilityLineUpPedWithCarC2ERK7CVectoriii", "piii"},
    {"CTaskComplexUseWaterCannon", "_ZN26CTaskComplexUseWaterCannonC1EP5CFire", "_ZN26CTaskComplexUseWaterCannonC2EP5CFire", "n"},
    {"CTaskComplexExtinguishFireOnFoot", "_ZN32CTaskComplexExtinguishFireOnFootC1ERK7CVector", "_ZN32CTaskComplexExtinguishFireOnFootC2ERK7CVector", "p"},
    {"CTaskSimpleGoToPointFine", "_ZN24CTaskSimpleGoToPointFineC1Ef7CVectorfP7CEntity", "_ZN24CTaskSimpleGoToPointFineC2Ef7CVectorfP7CEntity", "fvfn"},
    {"CTaskInteriorBeInHouse", "_ZN22CTaskInteriorBeInHouseC1EP15InteriorGroup_c", "_ZN22CTaskInteriorBeInHouseC2EP15InteriorGroup_c", "n"},
    {"CTaskInteriorBeInOffice", "_ZN23CTaskInteriorBeInOfficeC1EP15InteriorGroup_c", "_ZN23CTaskInteriorBeInOfficeC2EP15InteriorGroup_c", "n"},
    {"CTaskInteriorShopKeeper", "_ZN23CTaskInteriorShopKeeperC1EP15InteriorGroup_ch", "_ZN23CTaskInteriorShopKeeperC2EP15InteriorGroup_ch", "ni"},
    {"CTaskSimpleFight", "_ZN16CTaskSimpleFightC1EP7CEntityij", "_ZN16CTaskSimpleFightC2EP7CEntityij", "nii"},
    {"CTaskSimpleUseGun", "_ZN17CTaskSimpleUseGunC1EP7CEntity7CVectorash", "_ZN17CTaskSimpleUseGunC2EP7CEntity7CVectorash", "nviii"},
    {"CTaskComplexKillPedOnFootArmed", "_ZN30CTaskComplexKillPedOnFootArmedC1EP4CPedjjji", "_ZN30CTaskComplexKillPedOnFootArmedC2EP4CPedjjji", "niiii"},
    {"CTaskComplexOpenDriverDoor", "_ZN26CTaskComplexOpenDriverDoorC1EP8CVehicle", "_ZN26CTaskComplexOpenDriverDoorC2EP8CVehicle", "n"},
    {"CTaskSimpleCarSetTempAction", "_ZN27CTaskSimpleCarSetTempActionC1EP8CVehicleii", "_ZN27CTaskSimpleCarSetTempActionC2EP8CVehicleii", "nii"},
    {"CTaskComplexUseScriptedBrain", "_ZN28CTaskComplexUseScriptedBrainC1EPKc", "_ZN28CTaskComplexUseScriptedBrainC2EPKc", "s"},
};
const CtorCase kCtor2[] = {
    {"CTaskComplexEnterCarAsPassenger", "_ZN31CTaskComplexEnterCarAsPassengerC1EP8CVehicleib", "_ZN31CTaskComplexEnterCarAsPassengerC2EP8CVehicleib", "nib"},
    {"CTaskComplexOpenPassengerDoor", "_ZN29CTaskComplexOpenPassengerDoorC1EP8CVehiclei", "_ZN29CTaskComplexOpenPassengerDoorC2EP8CVehiclei", "ni"},
    {"CTaskSimpleGoTo", "_ZN15CTaskSimpleGoToC2EiRK7CVectorf", nullptr, "ipf"},
    {"CTaskSimpleGiveCPR", "_ZN18CTaskSimpleGiveCPRC1EP9CAccident", "_ZN18CTaskSimpleGiveCPRC2EP9CAccident", "n"},
    {"CTaskSimpleCreateCarAndGetIn", "_ZN28CTaskSimpleCreateCarAndGetInC1ERK7CVectori", "_ZN28CTaskSimpleCreateCarAndGetInC2ERK7CVectori", "pi"},
    {"CTaskInteriorSitInChair", "_ZN23CTaskInteriorSitInChairC1EiP14InteriorInfo_th", "_ZN23CTaskInteriorSitInChairC2EiP14InteriorInfo_th", "ini"},
    {"CTaskInteriorLieInBed", "_ZN21CTaskInteriorLieInBedC1EiP14InteriorInfo_thh", "_ZN21CTaskInteriorLieInBedC2EiP14InteriorInfo_thh", "inii"},
    {"CTaskComplexFallToDeath", "_ZN23CTaskComplexFallToDeathC1EiRK7CVectorbb", "_ZN23CTaskComplexFallToDeathC2EiRK7CVectorbb", "ipbb"},
    {"CTaskSimpleGoToPoint", "_ZN20CTaskSimpleGoToPointC1EiRK7CVectorfbb", "_ZN20CTaskSimpleGoToPointC2EiRK7CVectorfbb", "ipfbb"},
    {"CTaskInteriorSitAtDesk", "_ZN22CTaskInteriorSitAtDeskC1EiP14InteriorInfo_th", "_ZN22CTaskInteriorSitAtDeskC2EiP14InteriorInfo_th", "ini"},
    {"CTaskSimpleSlideToCoord", "_ZN23CTaskSimpleSlideToCoordC1ERK7CVectorff", "_ZN23CTaskSimpleSlideToCoordC2ERK7CVectorff", "pff"},
    {"CTaskComplexGoToPointAndStandStillTimed", "_ZN39CTaskComplexGoToPointAndStandStillTimedC1EiRK7CVectorffi", "_ZN39CTaskComplexGoToPointAndStandStillTimedC2EiRK7CVectorffi", "ipffi"},
    {"CTaskComplexFleePoint", "_ZN21CTaskComplexFleePointC1ERK7CVectorbfi", "_ZN21CTaskComplexFleePointC2ERK7CVectorbfi", "pbfi"},
    {"CTaskComplexSmartFleePoint", "_ZN26CTaskComplexSmartFleePointC1ERK7CVectorbfi", "_ZN26CTaskComplexSmartFleePointC2ERK7CVectorbfi", "pbfi"},
    {"CTaskComplexGangLeader", "_ZN22CTaskComplexGangLeaderC1EP9CPedGroup", "_ZN22CTaskComplexGangLeaderC2EP9CPedGroup", "n"},
    {"CTaskComplexGoToPointAndStandStill", "_ZN34CTaskComplexGoToPointAndStandStillC1EiRK7CVectorffbb", "_ZN34CTaskComplexGoToPointAndStandStillC2EiRK7CVectorffbb", "ipffbb"},
    {"CTaskComplexGoToPointShooting", "_ZN29CTaskComplexGoToPointShootingC1EiRK7CVectorP7CEntityS0_ff", "_ZN29CTaskComplexGoToPointShootingC2EiRK7CVectorP7CEntityS0_ff", "ipnvff"},
    {"CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUse", "_ZN48CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUseC1EP8CVehicleiRK7CVectori", "_ZN48CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUseC2EP8CVehicleiRK7CVectori", "nipi"},
    {"CTaskComplexGoToAttractor", "_ZN25CTaskComplexGoToAttractorC1EP13CPedAttractorRK7CVectorffii", "_ZN25CTaskComplexGoToAttractorC2EP13CPedAttractorRK7CVectorffii", "npffii"},
    {"CTaskComplexWalkRoundFire", "_ZN25CTaskComplexWalkRoundFireC1EiRK7CVectorfS2_", "_ZN25CTaskComplexWalkRoundFireC2EiRK7CVectorfS2_", "ipfp"},
    {"CTaskInteriorGoToInfo", "_ZN21CTaskInteriorGoToInfoC1EP14InteriorInfo_tP10Interior_ch", "_ZN21CTaskInteriorGoToInfoC2EP14InteriorInfo_tP10Interior_ch", "nni"},
    {"CTaskInteriorUseInfo", "_ZN20CTaskInteriorUseInfoC1EP14InteriorInfo_tP10Interior_cih", "_ZN20CTaskInteriorUseInfoC2EP14InteriorInfo_tP10Interior_cih", "nnii"},
    {"CTaskComplexPartnerShove", "_ZN24CTaskComplexPartnerShoveC1EPcP4CPedhfi7CVector", "_ZN24CTaskComplexPartnerShoveC2EPcP4CPedhfi7CVector", "snifiv"},
    {"CTaskComplexPartnerDeal", "_ZN23CTaskComplexPartnerDealC1EPcP4CPedhf7CVector", "_ZN23CTaskComplexPartnerDealC2EPcP4CPedhf7CVector", "snifv"},
    {"CTaskComplexPartnerGreet", "_ZN24CTaskComplexPartnerGreetC1EPcP4CPedhfi7CVector", "_ZN24CTaskComplexPartnerGreetC2EPcP4CPedhfi7CVector", "snifiv"},
    {"CTaskComplexUseSwatRope", "_ZN23CTaskComplexUseSwatRopeC1Ei", "_ZN23CTaskComplexUseSwatRopeC2Ei", "i"},
    {"CTaskComplexPresentIDToCop", "_ZN26CTaskComplexPresentIDToCopC1EP4CPed", "_ZN26CTaskComplexPresentIDToCopC2EP4CPed", "e"},
    {"CTaskSimpleKillPedWithCar", "_ZN25CTaskSimpleKillPedWithCarC1EP8CVehiclef", "_ZN25CTaskSimpleKillPedWithCarC2EP8CVehiclef", "nf"},
    {"CTaskSimpleHurtPedWithCar", "_ZN25CTaskSimpleHurtPedWithCarC1EP8CVehiclef", "_ZN25CTaskSimpleHurtPedWithCarC2EP8CVehiclef", "nf"},
    {"CTaskComplexHitPedWithCar", "_ZN25CTaskComplexHitPedWithCarC1EP8CVehiclef", "_ZN25CTaskComplexHitPedWithCarC2EP8CVehiclef", "nf"},
};
const CloneCase kClone0[] = {
    {"CTaskSimpleHitHead", "_ZNK18CTaskSimpleHitHead5CloneEv", 0xau},
    {"CTaskComplexUseScriptedBrain", "_ZNK28CTaskComplexUseScriptedBrain5CloneEv", 0x26u},
    {"CTaskComplexUseClosestFreeScriptedAttractor", "_ZNK43CTaskComplexUseClosestFreeScriptedAttractor5CloneEv", 0x6u},
    {"CTaskComplexTreatAccident", "_ZNK25CTaskComplexTreatAccident5CloneEv", 0xeu},
    {"CTaskSimpleSitDown", "_ZNK18CTaskSimpleSitDown5CloneEv", 0xau},
    {"CTaskSimpleStandUp", "_ZNK18CTaskSimpleStandUp5CloneEv", 0xau},
    {"CTaskSimpleEvasiveStep", "_ZNK22CTaskSimpleEvasiveStep5CloneEv", 0x16u},
    {"CTaskComplexUseMobilePhone", "_ZNK26CTaskComplexUseMobilePhone5CloneEv", 0x6u},
    {"CTaskComplexRoadRage", "_ZNK20CTaskComplexRoadRage5CloneEv", 0xeu},
    {"CTaskComplexProstituteSolicit", "_ZNK29CTaskComplexProstituteSolicit5CloneEv", 0xeu, 0x18}, // target entity at +0x18 registered unguarded (r5 clone crash)
    {"CTaskComplexLeaveCarAsPassengerWait", "_ZNK35CTaskComplexLeaveCarAsPassengerWait5CloneEv", 0xeu},
    {"CTaskComplexEnterBoatAsDriver", "_ZNK29CTaskComplexEnterBoatAsDriver5CloneEv", 0xeu},
    {"CTaskComplexStealCar", "_ZNK20CTaskComplexStealCar5CloneEv", 0x4eu},
    {"CTaskComplexShuffleSeats", "_ZNK24CTaskComplexShuffleSeats5CloneEv", 0x8eu},
    {"CTaskComplexGetOnBoatSeat", "_ZNK25CTaskComplexGetOnBoatSeat5CloneEv", 0xeu},
    {"CTaskInteriorBeInHouse", "_ZNK22CTaskInteriorBeInHouse5CloneEv", 0x3eu},
    {"CTaskInteriorBeInOffice", "_ZNK23CTaskInteriorBeInOffice5CloneEv", 0x3eu},
    {"CTaskComplexKillPedOnFootMelee", "_ZNK30CTaskComplexKillPedOnFootMelee5CloneEv", 0xeu},
    {"CTaskSimpleDrown", "_ZNK16CTaskSimpleDrown5CloneEv", 0x4au},
    {"CTaskSimpleWaitUntilPedIsInCar", "_ZNK30CTaskSimpleWaitUntilPedIsInCar5CloneEv", 0x6u},
    {"CTaskSimpleFacial", "_ZNK17CTaskSimpleFacial5CloneEv", 0x2u},
    {"CTaskComplexObserveTrafficLightsAndAchieveHeading", "_ZNK49CTaskComplexObserveTrafficLightsAndAchieveHeading5CloneEv", 0x6u},
    {"CTaskSimplePlayerOnFire", "_ZNK23CTaskSimplePlayerOnFire5CloneEv", 0x2u},
    {"CTaskSimpleLand", "_ZNK15CTaskSimpleLand5CloneEv", 0x6u},
    {"CTaskSimpleBeHitWhileMoving", "_ZNK27CTaskSimpleBeHitWhileMoving5CloneEv", 0x12u},
    {"CTaskComplexDieInCar", "_ZNK20CTaskComplexDieInCar5CloneEv", 0x6u},
    {"CTaskComplexUseEffect", "_ZNK21CTaskComplexUseEffect5CloneEv", 0x7eu},
    {"CTaskComplexInvestigateDeadPed", "_ZNK30CTaskComplexInvestigateDeadPed5CloneEv", 0xeu},
    {"CTaskComplexFallAndStayDown", "_ZNK27CTaskComplexFallAndStayDown5CloneEv", 0x6u},
    {"CTaskComplexDestroyCarMelee", "_ZNK27CTaskComplexDestroyCarMelee5CloneEv", 0x16u},
    {"CTaskComplexPresentIDToCop", "_ZNK26CTaskComplexPresentIDToCop5CloneEv", 0xeu, 0x18},
    {"CTaskComplexArrestPed", "_ZNK21CTaskComplexArrestPed5CloneEv", 0x96u},
    {"CTaskComplexBeInGroup", "_ZNK21CTaskComplexBeInGroup5CloneEv", 0xb6u},
    {"CTaskComplexPlayHandSignalAnim", "_ZNK30CTaskComplexPlayHandSignalAnim5CloneEv", 0x6u},
    {"CTaskSimpleBeKickedOnGround", "_ZNK27CTaskSimpleBeKickedOnGround5CloneEv", 0xau},
};
const CloneCase kClone1[] = {
    {"CTaskSimpleSitIdle", "_ZNK18CTaskSimpleSitIdle5CloneEv", 0xau},
    {"CTaskSimpleGiveCPR", "_ZNK18CTaskSimpleGiveCPR5CloneEv", 0x1au},
    {"CTaskSimpleSetPedAsAutoDriver", "_ZNK29CTaskSimpleSetPedAsAutoDriver5CloneEv", 0x6u},
    {"CTaskComplexGoToBoatSteeringWheel", "_ZNK33CTaskComplexGoToBoatSteeringWheel5CloneEv", 0x26u},
    {"CTaskComplexEvasiveStep", "_ZNK23CTaskComplexEvasiveStep5CloneEv", 0x26u},
    {"CTaskComplexEvasiveCower", "_ZNK24CTaskComplexEvasiveCower5CloneEv", 0x26u},
    {"CTaskSimpleWaitUntilAreaCodesMatch", "_ZNK34CTaskSimpleWaitUntilAreaCodesMatch5CloneEv", 0x22u},
    {"CTaskComplexCrossRoadLookAndAchieveHeading", "_ZNK42CTaskComplexCrossRoadLookAndAchieveHeading5CloneEv", 0x6u},
    {"CTaskComplexPassObject", "_ZNK22CTaskComplexPassObject5CloneEv", 0x10eu},
    {"CTaskComplexGangLeader", "_ZNK22CTaskComplexGangLeader5CloneEv", 0xeu},
    {"CTaskComplexInvestigateDisturbance", "_ZNK34CTaskComplexInvestigateDisturbance5CloneEv", 0x26u},
    {"CTaskComplexScreamInCarThenLeave", "_ZNK32CTaskComplexScreamInCarThenLeave5CloneEv", 0xeu},
    {"CTaskComplexLeaveBoat", "_ZNK21CTaskComplexLeaveBoat5CloneEv", 0xeu},
    {"CTaskSimpleThrowProjectile", "_ZNK26CTaskSimpleThrowProjectile5CloneEv", 0x1au},
    {"CTaskComplexCarSlowBeDraggedOutAndStandUp", "_ZNK41CTaskComplexCarSlowBeDraggedOutAndStandUp5CloneEv", 0xeu},
    {"CTaskSimpleThrowControl", "_ZNK23CTaskSimpleThrowControl5CloneEv", 0xau},
    {"CTaskComplexFallAndGetUp", "_ZNK24CTaskComplexFallAndGetUp5CloneEv", 0x6u},
    {"CTaskComplexAvoidEntity", "_ZNK23CTaskComplexAvoidEntity5CloneEv", 0xeu},
    {"CTaskComplexDragPedFromCar", "_ZNK26CTaskComplexDragPedFromCar5CloneEv", 0x4a0eu},
    {"CTaskComplexKillPedFromBoat", "_ZNK27CTaskComplexKillPedFromBoat5CloneEv", 0xeu},
    {"CTaskComplexUseAttractor", "_ZNK24CTaskComplexUseAttractor5CloneEv", 0xeu},
    {"CTaskSimpleWaitUntilPedIsOutCar", "_ZNK31CTaskSimpleWaitUntilPedIsOutCar5CloneEv", 0x6u},
    {"CTaskSimpleFall", "_ZNK15CTaskSimpleFall5CloneEv", 0x12u},
    {"CTaskComplexWanderFlee", "_ZNK22CTaskComplexWanderFlee5CloneEv", 0x6u},
    {"CTaskComplexMedicTreatInjuredPed", "_ZNK32CTaskComplexMedicTreatInjuredPed5CloneEv", 0x5eu},
    {"CTaskSimpleCarWaitToSlowDown", "_ZNK28CTaskSimpleCarWaitToSlowDown5CloneEv", 0x6u},
    {"CTaskSimpleCreateCarAndGetIn", "_ZNK28CTaskSimpleCreateCarAndGetIn5CloneEv", 0x12u},
    {"CTaskSimpleSwim", "_ZNK15CTaskSimpleSwim5CloneEv", 0xc222u},
    {"CTaskSimpleArrestPed", "_ZNK20CTaskSimpleArrestPed5CloneEv", 0x16u},
    {"CTaskSimpleDieInCar", "_ZNK19CTaskSimpleDieInCar5CloneEv", 0x4au},
    {"CTaskComplexUsePairedAttractor", "_ZNK30CTaskComplexUsePairedAttractor5CloneEv", 0x5eu},
    {"CTaskGoToVehicleAndLean", "_ZNK23CTaskGoToVehicleAndLean5CloneEv", 0xeu},
    {"CTaskInteriorSitInChair", "_ZNK23CTaskInteriorSitInChair5CloneEv", 0x6au},
    {"CTaskInteriorSitAtDesk", "_ZNK22CTaskInteriorSitAtDesk5CloneEv", 0x6au},
    {"CTaskSimplePickUpBike", "_ZNK21CTaskSimplePickUpBike5CloneEv", 0x5au},
};
const DtorCase kDtor0[] = {
    {"CTaskSimple", "_ZN11CTaskSimpleD0Ev", nullptr, nullptr, 0x2u, -1, 0},
    {"CTaskComplexTreatAccident", "_ZN25CTaskComplexTreatAccidentD0Ev", "_ZN25CTaskComplexTreatAccidentD1Ev", "_ZN25CTaskComplexTreatAccidentD2Ev", 0xeu, -1, 1},
    {"CTaskComplexFallAndGetUp", "_ZN24CTaskComplexFallAndGetUpD0Ev", "_ZN24CTaskComplexFallAndGetUpD1Ev", "_ZN24CTaskComplexFallAndGetUpD2Ev", 0x6u, -1, 1},
    {"CTaskComplexFallAndStayDown", "_ZN27CTaskComplexFallAndStayDownD0Ev", "_ZN27CTaskComplexFallAndStayDownD1Ev", "_ZN27CTaskComplexFallAndStayDownD2Ev", 0x6u, -1, 1},
    {"CTaskSimpleDieInCar", "_ZN19CTaskSimpleDieInCarD0Ev", "_ZN19CTaskSimpleDieInCarD1Ev", "_ZN19CTaskSimpleDieInCarD2Ev", 0x4au, 48, 0},
    {"CTaskComplexDie", "_ZN15CTaskComplexDieD0Ev", "_ZN15CTaskComplexDieD1Ev", "_ZN15CTaskComplexDieD2Ev", 0x6u, -1, 1},
    {"CTaskSimpleSitIdle", "_ZN18CTaskSimpleSitIdleD0Ev", "_ZN18CTaskSimpleSitIdleD1Ev", "_ZN18CTaskSimpleSitIdleD2Ev", 0xau, 24, 0},
    {"CTaskComplexObserveTrafficLightsAndAchieveHeading", "_ZN49CTaskComplexObserveTrafficLightsAndAchieveHeadingD0Ev", "_ZN49CTaskComplexObserveTrafficLightsAndAchieveHeadingD1Ev", "_ZN49CTaskComplexObserveTrafficLightsAndAchieveHeadingD2Ev", 0x6u, -1, 1},
    {"CTaskComplexInAirAndLand", "_ZN24CTaskComplexInAirAndLandD0Ev", "_ZN24CTaskComplexInAirAndLandD1Ev", "_ZN24CTaskComplexInAirAndLandD2Ev", 0x6u, -1, 1},
    {"CTaskComplexBeInGroup", "_ZN21CTaskComplexBeInGroupD0Ev", "_ZN21CTaskComplexBeInGroupD1Ev", "_ZN21CTaskComplexBeInGroupD2Ev", 0xb6u, -1, 1},
    {"CTaskComplexFallToDeath", "_ZN23CTaskComplexFallToDeathD0Ev", "_ZN23CTaskComplexFallToDeathD1Ev", "_ZN23CTaskComplexFallToDeathD2Ev", 0x6u, -1, 1},
    {"CTaskComplexWalkRoundFire", "_ZN25CTaskComplexWalkRoundFireD0Ev", "_ZN25CTaskComplexWalkRoundFireD1Ev", "_ZN25CTaskComplexWalkRoundFireD2Ev", 0x6u, -1, 1},
    {"CTaskComplexEnterCarAsPassenger", "_ZN31CTaskComplexEnterCarAsPassengerD0Ev", "_ZN31CTaskComplexEnterCarAsPassengerD1Ev", "_ZN31CTaskComplexEnterCarAsPassengerD2Ev", 0xa0eu, -1, 1},
    {"CTaskComplexOpenPassengerDoor", "_ZN29CTaskComplexOpenPassengerDoorD0Ev", "_ZN29CTaskComplexOpenPassengerDoorD1Ev", "_ZN29CTaskComplexOpenPassengerDoorD2Ev", 0xa0eu, -1, 1},
    {"CTaskSimpleStandStill", "_ZN21CTaskSimpleStandStillD0Ev", nullptr, nullptr, 0x2u, -1, 0},
};
const DtorCase kDtor1[] = {
    {"CTaskSimpleDuckToggle", "_ZN21CTaskSimpleDuckToggleD0Ev", nullptr, nullptr, 0x2u, -1, 0},
    {"CTaskComplexDieInCar", "_ZN20CTaskComplexDieInCarD0Ev", "_ZN20CTaskComplexDieInCarD1Ev", "_ZN20CTaskComplexDieInCarD2Ev", 0x6u, -1, 1},
    {"CTaskSimpleTired", "_ZN16CTaskSimpleTiredD0Ev", nullptr, nullptr, 0x12u, 32, 0},
    {"CTaskComplexObserveTrafficLights", "_ZN32CTaskComplexObserveTrafficLightsD0Ev", nullptr, nullptr, 0x6u, -1, 1},
    {"CTaskComplexOnFire", "_ZN18CTaskComplexOnFireD0Ev", nullptr, nullptr, 0x6u, -1, 1},
    {"CTaskComplexInWater", "_ZN19CTaskComplexInWaterD0Ev", nullptr, nullptr, 0x6u, -1, 1},
    {"CTaskComplexOpenDriverDoor", "_ZN26CTaskComplexOpenDriverDoorD0Ev", "_ZN26CTaskComplexOpenDriverDoorD1Ev", "_ZN26CTaskComplexOpenDriverDoorD2Ev", 0xa0eu, -1, 1},
    {"CTaskComplexEnterCarAsDriver", "_ZN28CTaskComplexEnterCarAsDriverD0Ev", "_ZN28CTaskComplexEnterCarAsDriverD1Ev", "_ZN28CTaskComplexEnterCarAsDriverD2Ev", 0xa0eu, -1, 1},
    {"CTaskComplexEnterAnyCarAsDriver", "_ZN31CTaskComplexEnterAnyCarAsDriverD0Ev", nullptr, nullptr, 0x6u, -1, 1},
    {"CTaskUtilityLineUpPedWithCar", nullptr, "_ZN28CTaskUtilityLineUpPedWithCarD1Ev", "_ZN28CTaskUtilityLineUpPedWithCarD2Ev", 0x0u, -1, 0},
    {"CTaskSimpleDoHandSignal", "_ZN23CTaskSimpleDoHandSignalD0Ev", nullptr, nullptr, 0x2u, -1, 0},
    {"CTaskInteriorBeInOffice", "_ZN23CTaskInteriorBeInOfficeD0Ev", "_ZN23CTaskInteriorBeInOfficeD1Ev", "_ZN23CTaskInteriorBeInOfficeD2Ev", 0x3eu, -1, 1},
    {"CTaskComplexGetUpAndStandStill", "_ZN30CTaskComplexGetUpAndStandStillD0Ev", nullptr, nullptr, 0x6u, -1, 1},
    {"CTaskComplexJump", "_ZN16CTaskComplexJumpD0Ev", "_ZN16CTaskComplexJumpD1Ev", "_ZN16CTaskComplexJumpD2Ev", 0x6u, -1, 1},
    {"CTaskSimplePlayerOnFoot", "_ZN23CTaskSimplePlayerOnFootD0Ev", "_ZN23CTaskSimplePlayerOnFootD1Ev", "_ZN23CTaskSimplePlayerOnFootD2Ev", 0x122u, -1, 0},
};
const DtorCase kDtor2[] = {
    {"CTaskComplexPartnerGreet", "_ZN24CTaskComplexPartnerGreetD0Ev", "_ZN24CTaskComplexPartnerGreetD1Ev", "_ZN24CTaskComplexPartnerGreetD2Ev", 0x206u, -1, 1},
    {"CTaskComplexPartnerShove", "_ZN24CTaskComplexPartnerShoveD0Ev", "_ZN24CTaskComplexPartnerShoveD1Ev", "_ZN24CTaskComplexPartnerShoveD2Ev", 0x206u, -1, 1},
    {"CTaskComplexPartnerDeal", "_ZN23CTaskComplexPartnerDealD0Ev", "_ZN23CTaskComplexPartnerDealD1Ev", "_ZN23CTaskComplexPartnerDealD2Ev", 0x206u, -1, 1},
    {"CTaskInteriorShopKeeper", "_ZN23CTaskInteriorShopKeeperD0Ev", "_ZN23CTaskInteriorShopKeeperD1Ev", "_ZN23CTaskInteriorShopKeeperD2Ev", 0xd6u, -1, 1},
    {"CTaskInteriorUseInfo", "_ZN20CTaskInteriorUseInfoD0Ev", "_ZN20CTaskInteriorUseInfoD1Ev", "_ZN20CTaskInteriorUseInfoD2Ev", 0x1eu, -1, 1},
    {"CTaskSimpleGiveCPR", "_ZN18CTaskSimpleGiveCPRD0Ev", "_ZN18CTaskSimpleGiveCPRD1Ev", "_ZN18CTaskSimpleGiveCPRD2Ev", 0x1au, 32, 0},
    {"CTaskSimpleDie", "_ZN14CTaskSimpleDieD0Ev", "_ZN14CTaskSimpleDieD1Ev", "_ZN14CTaskSimpleDieD2Ev", 0x4au, 48, 0},
    {"CTaskSimpleGetUp", "_ZN16CTaskSimpleGetUpD0Ev", nullptr, nullptr, 0xau, 24, 0},
    {"CTaskSimpleLand", "_ZN15CTaskSimpleLandD0Ev", "_ZN15CTaskSimpleLandD1Ev", "_ZN15CTaskSimpleLandD2Ev", 0x6u, 16, 0},
    {"CTaskSimpleFall", "_ZN15CTaskSimpleFallD0Ev", "_ZN15CTaskSimpleFallD1Ev", "_ZN15CTaskSimpleFallD2Ev", 0x12u, 32, 0},
    {"CTaskSimpleShakeFist", "_ZN20CTaskSimpleShakeFistD0Ev", nullptr, nullptr, 0xau, 24, 0},
    {"CTaskComplexBeInCouple", "_ZN22CTaskComplexBeInCoupleD0Ev", "_ZN22CTaskComplexBeInCoupleD1Ev", "_ZN22CTaskComplexBeInCoupleD2Ev", 0x56u, -1, 1},
    {"CTaskComplexGotoDoorAndOpen", "_ZN27CTaskComplexGotoDoorAndOpenD0Ev", "_ZN27CTaskComplexGotoDoorAndOpenD1Ev", "_ZN27CTaskComplexGotoDoorAndOpenD2Ev", 0xeu, -1, 1},
    {"CTaskComplexPassObject", "_ZN22CTaskComplexPassObjectD0Ev", "_ZN22CTaskComplexPassObjectD1Ev", "_ZN22CTaskComplexPassObjectD2Ev", 0x10eu, -1, 1},
    {"CTaskComplexWaitForPed", "_ZN22CTaskComplexWaitForPedD0Ev", "_ZN22CTaskComplexWaitForPedD1Ev", "_ZN22CTaskComplexWaitForPedD2Ev", 0xeu, -1, 1},
};
const MaCase kMa0[] = {
    {"CTaskComplexWalkRoundBuildingAttempt", "_ZN36CTaskComplexWalkRoundBuildingAttempt13MakeAbortableEP4CPediPK6CEvent", 0x41eu, -1, 1},
    {"CTaskComplexFleePoint", "_ZN21CTaskComplexFleePoint13MakeAbortableEP4CPediPK6CEvent", 0x6u, -1, 1},
    {"CTaskComplexSmartFleePoint", "_ZN26CTaskComplexSmartFleePoint13MakeAbortableEP4CPediPK6CEvent", 0x6u, -1, 1},
    {"CTaskComplexProstituteSolicit", "_ZN29CTaskComplexProstituteSolicit13MakeAbortableEP4CPediPK6CEvent", 0xeu, -1, 1},
    {"CTaskComplexGangLeader", "_ZN22CTaskComplexGangLeader13MakeAbortableEP4CPediPK6CEvent", 0xeu, -1, 1},
    {"CTaskComplexSitDownThenIdleThenStandUp", "_ZN38CTaskComplexSitDownThenIdleThenStandUp13MakeAbortableEP4CPediPK6CEvent", 0x6u, -1, 1},
    {"CTaskSimpleStandStill", "_ZN21CTaskSimpleStandStill13MakeAbortableEP4CPediPK6CEvent", 0x2u, -1, 0},
    {"CTaskComplexGangFollower", "_ZN24CTaskComplexGangFollower13MakeAbortableEP4CPediPK6CEvent", 0x1eu, -1, 1},
    {"CTaskSimplePickUpBike", "_ZN21CTaskSimplePickUpBike13MakeAbortableEP4CPediPK6CEvent", 0x5au, 24, 0},
    {"CTaskComplexReactToAttack", "_ZN25CTaskComplexReactToAttack13MakeAbortableEP4CPediPK6CEvent", 0x16u, -1, 1},
    {"CTaskSimpleCarWaitToSlowDown", "_ZN28CTaskSimpleCarWaitToSlowDown13MakeAbortableEP4CPediPK6CEvent", 0x6u, -1, 0},
    {"CTaskSimpleEvasiveStep", "_ZN22CTaskSimpleEvasiveStep13MakeAbortableEP4CPediPK6CEvent", 0x16u, 32, 0},
    {"CTaskComplexGoToCarDoorAndStandStill", "_ZN36CTaskComplexGoToCarDoorAndStandStill13MakeAbortableEP4CPediPK6CEvent", 0x100eu, -1, 1},
    {"CTaskComplexFallAndStayDown", "_ZN27CTaskComplexFallAndStayDown13MakeAbortableEP4CPediPK6CEvent", 0x6u, -1, 1},
    {"CTaskSimpleShakeFist", "_ZN20CTaskSimpleShakeFist13MakeAbortableEP4CPediPK6CEvent", 0xau, 24, 0},
    {"CTaskInteriorSitAtDesk", "_ZN22CTaskInteriorSitAtDesk13MakeAbortableEP4CPediPK6CEvent", 0x6au, 40, 0},
    {"CTaskSimpleClimb", "_ZN16CTaskSimpleClimb13MakeAbortableEP4CPediPK6CEvent", 0x142u, 64, 0},
    {"CTaskLeanOnVehicle", "_ZN18CTaskLeanOnVehicle13MakeAbortableEP4CPediPK6CEvent", 0x36u, 32, 0},
    {"CTaskSimpleLand", "_ZN15CTaskSimpleLand13MakeAbortableEP4CPediPK6CEvent", 0x6u, 16, 0},
    {"CTaskInteriorLieInBed", "_ZN21CTaskInteriorLieInBed13MakeAbortableEP4CPediPK6CEvent", 0x6au, 40, 0},
};
const MaCase kMa1[] = {
    {"CTaskSimpleBeKickedOnGround", "_ZN27CTaskSimpleBeKickedOnGround13MakeAbortableEP4CPediPK6CEvent", 0xau, 24, 0},
    {"CTaskSimpleBeHitWhileMoving", "_ZN27CTaskSimpleBeHitWhileMoving13MakeAbortableEP4CPediPK6CEvent", 0x12u, 32, 0},
    {"CTaskSimpleHitHead", "_ZN18CTaskSimpleHitHead13MakeAbortableEP4CPediPK6CEvent", 0xau, 24, 0},
    {"CTaskComplexFallAndGetUp", "_ZN24CTaskComplexFallAndGetUp13MakeAbortableEP4CPediPK6CEvent", 0x6u, -1, 1},
    {"CTaskComplexKillPedOnFootArmed", "_ZN30CTaskComplexKillPedOnFootArmed13MakeAbortableEP4CPediPK6CEvent", 0xeu, -1, 1},
    {"CTaskComplexSunbathe", "_ZN20CTaskComplexSunbathe13MakeAbortableEP4CPediPK6CEvent", 0x2c6u, -1, 1},
    {"CTaskSimpleSitDown", "_ZN18CTaskSimpleSitDown13MakeAbortableEP4CPediPK6CEvent", 0xau, 24, 0},
    {"CTaskSimpleStandUp", "_ZN18CTaskSimpleStandUp13MakeAbortableEP4CPediPK6CEvent", 0xau, 24, 0},
    {"CTaskSimpleBeHit", "_ZN16CTaskSimpleBeHit13MakeAbortableEP4CPediPK6CEvent", 0x46u, 48, 0},
    {"CTaskComplexUseScriptedBrain", "_ZN28CTaskComplexUseScriptedBrain13MakeAbortableEP4CPediPK6CEvent", 0x26u, -1, 1},
    {"CTaskComplexJump", "_ZN16CTaskComplexJump13MakeAbortableEP4CPediPK6CEvent", 0x6u, -1, 1},
    {"CTaskSimpleCarJumpOut", "_ZN21CTaskSimpleCarJumpOut13MakeAbortableEP4CPediPK6CEvent", 0x9au, 24, 0},
    {"CTaskSimpleChoking", "_ZN18CTaskSimpleChoking13MakeAbortableEP4CPediPK6CEvent", 0xeu, 24, 0},
    {"CTaskSimpleInAir", "_ZN16CTaskSimpleInAir13MakeAbortableEP4CPediPK6CEvent", 0x222u, 40, 0},
    {"CTaskSimpleEvasiveDive", "_ZN22CTaskSimpleEvasiveDive13MakeAbortableEP4CPediPK6CEvent", 0x16u, 32, 0},
    {"CTaskSimpleGiveCPR", "_ZN18CTaskSimpleGiveCPR13MakeAbortableEP4CPediPK6CEvent", 0x1au, 32, 0, 1},
    {"CTaskSimpleThrowProjectile", "_ZN26CTaskSimpleThrowProjectile13MakeAbortableEP4CPediPK6CEvent", 0x1au, 24, 0},
    {"CTaskSimpleStealthKill", "_ZN22CTaskSimpleStealthKill13MakeAbortableEP4CPediPK6CEvent", 0x2au, 40, 0},
};
const SerCase kSer0[] = {
    {"CTaskSimplePlayerOnFoot", "_ZN23CTaskSimplePlayerOnFoot9SerializeEv", "_ZTV23CTaskSimplePlayerOnFoot", 0x122u},
    {"CTaskComplexWaitForDryWeather", "_ZN29CTaskComplexWaitForDryWeather9SerializeEv", "_ZTV29CTaskComplexWaitForDryWeather", 0x6u},
    {"CTaskComplexUseClosestFreeScriptedAttractor", "_ZN43CTaskComplexUseClosestFreeScriptedAttractor9SerializeEv", "_ZTV43CTaskComplexUseClosestFreeScriptedAttractor", 0x6u},
    {"CTaskComplexEnterAnyCarAsDriver", "_ZN31CTaskComplexEnterAnyCarAsDriver9SerializeEv", "_ZTV31CTaskComplexEnterAnyCarAsDriver", 0x6u},
    {"CTaskSimpleUseAtm", "_ZN17CTaskSimpleUseAtm9SerializeEv", "_ZTV17CTaskSimpleUseAtm", 0x6u},
    {"CTaskSimpleStandStill", "_ZN21CTaskSimpleStandStill9SerializeEv", "_ZTV21CTaskSimpleStandStill", 0x2u},
    {"CTaskSimpleTurn180", "_ZN18CTaskSimpleTurn1809SerializeEv", "_ZTV18CTaskSimpleTurn180", 0xau},
    {"CTaskSimpleHitHead", "_ZN18CTaskSimpleHitHead9SerializeEv", "_ZTV18CTaskSimpleHitHead", 0xau},
    {"CTaskComplexGetUpAndStandStill", "_ZN30CTaskComplexGetUpAndStandStill9SerializeEv", "_ZTV30CTaskComplexGetUpAndStandStill", 0x6u},
    {"CTaskSimpleOnEscalator", "_ZN22CTaskSimpleOnEscalator9SerializeEv", "_ZTV22CTaskSimpleOnEscalator", 0x2u},
    {"CTaskSimpleLand", "_ZN15CTaskSimpleLand9SerializeEv", "_ZTV15CTaskSimpleLand", 0x6u},
    {"CTaskComplexUseMobilePhone", "_ZN26CTaskComplexUseMobilePhone9SerializeEv", "_ZTV26CTaskComplexUseMobilePhone", 0x6u},
    {"CTaskComplexDiveFromAttachedEntityAndGetUp", "_ZN42CTaskComplexDiveFromAttachedEntityAndGetUp9SerializeEv", "_ZTV42CTaskComplexDiveFromAttachedEntityAndGetUp", 0xeu},
    {"CTaskSimpleHandsUp", "_ZN18CTaskSimpleHandsUp9SerializeEv", "_ZTV18CTaskSimpleHandsUp", 0x6u},
    {"CTaskSimpleHailTaxiAndPause", "_ZN27CTaskSimpleHailTaxiAndPause9SerializeEv", "_ZTV27CTaskSimpleHailTaxiAndPause", 0x6u},
    {"CTaskSimpleDetonate", "_ZN19CTaskSimpleDetonate9SerializeEv", "_ZTV19CTaskSimpleDetonate", 0x6u},
    {"CTaskSimpleLookAbout", "_ZN20CTaskSimpleLookAbout9SerializeEv", "_ZTV20CTaskSimpleLookAbout", 0x6u},
    {"CTaskComplexHitResponse", "_ZN23CTaskComplexHitResponse9SerializeEv", "_ZTV23CTaskComplexHitResponse", 0x6u},
    {"CTaskComplexHitByGunResponse", "_ZN28CTaskComplexHitByGunResponse9SerializeEv", "_ZTV28CTaskComplexHitByGunResponse", 0x6u},
    {"CTaskSimpleTired", "_ZN16CTaskSimpleTired9SerializeEv", "_ZTV16CTaskSimpleTired", 0x12u},
    {"CTaskSimpleDuckToggle", "_ZN21CTaskSimpleDuckToggle9SerializeEv", "_ZTV21CTaskSimpleDuckToggle", 0x2u},
    {"CTaskSimpleSetCharDecisionMaker", "_ZN31CTaskSimpleSetCharDecisionMaker9SerializeEv", "_ZTV31CTaskSimpleSetCharDecisionMaker", 0x2u},
    {"CTaskSimpleDuckWhileShotsWhizzing", "_ZN33CTaskSimpleDuckWhileShotsWhizzing9SerializeEv", "_ZTV33CTaskSimpleDuckWhileShotsWhizzing", 0x1au},
};
const SerCase kSer1[] = {
    {"CTaskComplexJump", "_ZN16CTaskComplexJump9SerializeEv", "_ZTV16CTaskComplexJump", 0x6u},
    {"CTaskSimpleDieInCar", "_ZN19CTaskSimpleDieInCar9SerializeEv", "_ZTV19CTaskSimpleDieInCar", 0x4au},
    {"CTaskSimplePause", "_ZN16CTaskSimplePause9SerializeEv", "_ZTV16CTaskSimplePause", 0x2u},
    {"CTaskComplexObserveTrafficLightsAndAchieveHeading", "_ZN49CTaskComplexObserveTrafficLightsAndAchieveHeading9SerializeEv", "_ZTV49CTaskComplexObserveTrafficLightsAndAchieveHeading", 0x6u},
    {"CTaskComplexFallAndStayDown", "_ZN27CTaskComplexFallAndStayDown9SerializeEv", "_ZTV27CTaskComplexFallAndStayDown", 0x6u},
    {"CTaskComplexPlayHandSignalAnim", "_ZN30CTaskComplexPlayHandSignalAnim9SerializeEv", "_ZTV30CTaskComplexPlayHandSignalAnim", 0x6u},
    {"CTaskComplexInAirAndLand", "_ZN24CTaskComplexInAirAndLand9SerializeEv", "_ZTV24CTaskComplexInAirAndLand", 0x6u},
    {"CTaskComplexCrossRoadLookAndAchieveHeading", "_ZN42CTaskComplexCrossRoadLookAndAchieveHeading9SerializeEv", "_ZTV42CTaskComplexCrossRoadLookAndAchieveHeading", 0x6u},
    {"CTaskSimpleDead", "_ZN15CTaskSimpleDead9SerializeEv", "_ZTV15CTaskSimpleDead", 0x2u},
    {"CTaskSimpleSay", "_ZN14CTaskSimpleSay9SerializeEv", "_ZTV14CTaskSimpleSay", 0x2u},
    {"CTaskSimpleFacial", "_ZN17CTaskSimpleFacial9SerializeEv", "_ZTV17CTaskSimpleFacial", 0x2u},
    {"CTaskComplexGangJoinRespond", "_ZN27CTaskComplexGangJoinRespond9SerializeEv", "_ZTV27CTaskComplexGangJoinRespond", 0x6u},
    {"CTaskComplexSitDownThenIdleThenStandUp", "_ZN38CTaskComplexSitDownThenIdleThenStandUp9SerializeEv", "_ZTV38CTaskComplexSitDownThenIdleThenStandUp", 0x6u},
    {"CTaskSimpleSitDown", "_ZN18CTaskSimpleSitDown9SerializeEv", "_ZTV18CTaskSimpleSitDown", 0xau},
    {"CTaskSimpleStandUp", "_ZN18CTaskSimpleStandUp9SerializeEv", "_ZTV18CTaskSimpleStandUp", 0xau},
    {"CTaskComplexFallAndGetUp", "_ZN24CTaskComplexFallAndGetUp9SerializeEv", "_ZTV24CTaskComplexFallAndGetUp", 0x6u},
    {"CTaskComplexUseSequence", "_ZN23CTaskComplexUseSequence9SerializeEv", "_ZTV23CTaskComplexUseSequence", 0x6u},
    {"CTaskSimpleSetStayInSamePlace", "_ZN29CTaskSimpleSetStayInSamePlace9SerializeEv", "_ZTV29CTaskSimpleSetStayInSamePlace", 0x2u},
    {"CTaskComplexUseScriptedBrain", "_ZN28CTaskComplexUseScriptedBrain9SerializeEv", "_ZTV28CTaskComplexUseScriptedBrain", 0x26u},
    {"CTaskSimpleSetKindaStayInSamePlace", "_ZN34CTaskSimpleSetKindaStayInSamePlace9SerializeEv", "_ZTV34CTaskSimpleSetKindaStayInSamePlace", 0x2u},
    {"CTaskComplexLeaveAnyCar", "_ZN23CTaskComplexLeaveAnyCar9SerializeEv", "_ZTV23CTaskComplexLeaveAnyCar", 0x6u},
    {"CTaskSimpleSitIdle", "_ZN18CTaskSimpleSitIdle9SerializeEv", "_ZTV18CTaskSimpleSitIdle", 0xau},
};
const CbCase kCb0[] = {
    {"CTaskSimpleClimb", "_ZN16CTaskSimpleClimb17DeleteAnimClimbCBEP21CAnimBlendAssociationPv", 0x142u, 64},
    {"CTaskSimpleSitDown", "_ZN18CTaskSimpleSitDown19FinishAnimSitDownCBEP21CAnimBlendAssociationPv", 0xau, 24},
    {"CTaskSimpleStandUp", "_ZN18CTaskSimpleStandUp19FinishAnimStandUpCBEP21CAnimBlendAssociationPv", 0xau, 24},
    {"CTaskSimpleTurn180", "_ZN18CTaskSimpleTurn18019FinishAnimTurn180CBEP21CAnimBlendAssociationPv", 0xau, 24},
    {"CTaskSimpleCarAlign", "_ZN19CTaskSimpleCarAlign20FinishAnimCarAlignCBEP21CAnimBlendAssociationPv", 0x9au, 24},
    {"CTaskSimpleCarOpenLockedDoorFromOutside", "_ZN39CTaskSimpleCarOpenLockedDoorFromOutside40FinishAnimCarOpenLockedDoorFromOutsideCBEP21CAnimBlendAssociationPv", 0x5au, 24},
    {"CTaskSimplePickUpBike", "_ZN21CTaskSimplePickUpBike22FinishAnimPickUpBikeCBEP21CAnimBlendAssociationPv", 0x5au, 24},
    {"CTaskSimpleCarSlowBeDraggedOut", "_ZN30CTaskSimpleCarSlowBeDraggedOut31FinishAnimCarSlowBeDraggedOutCBEP21CAnimBlendAssociationPv", 0x5au, 24},
    {"CTaskSimpleEvasiveDive", "_ZN22CTaskSimpleEvasiveDive23FinishAnimEvasiveDiveCBEP21CAnimBlendAssociationPv", 0x16u, 32},
    {"CTaskSimpleFall", "_ZN15CTaskSimpleFall16FinishAnimFallCBEP21CAnimBlendAssociationPv", 0x12u, 32},
    {"CTaskSimpleAnim", "_ZN15CTaskSimpleAnim15FinishRunAnimCBEP21CAnimBlendAssociationPv", 0x6u, 16},
    {"CTaskSimpleBeHitWhileMoving", "_ZN27CTaskSimpleBeHitWhileMoving28FinishAnimBeHitWhileMovingCBEP21CAnimBlendAssociationPv", 0x12u, 32},
    {"CTaskSimpleHitHead", "_ZN18CTaskSimpleHitHead19FinishAnimHitHeadCBEP21CAnimBlendAssociationPv", 0xau, 24},
    {"CTaskSimpleCarGetOut", "_ZN20CTaskSimpleCarGetOut21FinishAnimCarGetOutCBEP21CAnimBlendAssociationPv", 0xaau, 24},
    {"CTaskSimpleCarJumpOut", "_ZN21CTaskSimpleCarJumpOut22FinishAnimCarJumpOutCBEP21CAnimBlendAssociationPv", 0x9au, 24},
    {"CTaskSimpleCarCloseDoorFromOutside", "_ZN34CTaskSimpleCarCloseDoorFromOutside35FinishAnimCarCloseDoorFromOutsideCBEP21CAnimBlendAssociationPv", 0x5au, 24},
    {"CTaskSimpleShakeFist", "_ZN20CTaskSimpleShakeFist21FinishAnimShakeFistCBEP21CAnimBlendAssociationPv", 0xau, 24},
    {"CTaskSimpleChoking", "_ZN18CTaskSimpleChoking17DeleteAnimChokeCBEP21CAnimBlendAssociationPv", 0xeu, 24},
};
const CbCase kCb1[] = {
    {"CTaskSimpleGangDriveBy", "_ZN22CTaskSimpleGangDriveBy23FinishAnimGangDriveByCBEP21CAnimBlendAssociationPv", 0x382u, 56},
    {"CTaskSimpleBeKickedOnGround", "_ZN27CTaskSimpleBeKickedOnGround28FinishAnimBeKickedOnGroundCBEP21CAnimBlendAssociationPv", 0xau, 24},
    {"CTaskSimpleBeHit", "_ZN16CTaskSimpleBeHit17FinishAnimBeHitCBEP21CAnimBlendAssociationPv", 0x46u, 48},
    {"CTaskSimpleJump", "_ZN15CTaskSimpleJump18FinishAnimLaunchCBEP21CAnimBlendAssociationPv", 0xa2u, 56},
    {"CTaskSimpleArrestPed", "_ZN20CTaskSimpleArrestPed21FinishAnimArrestPedCBEP21CAnimBlendAssociationPv", 0x16u, 32},
    {"CTaskSimpleInAir", "_ZN16CTaskSimpleInAir17DeleteInAirAnimCBEP21CAnimBlendAssociationPv", 0x222u, 40},
    {"CTaskSimpleCarGetIn", "_ZN19CTaskSimpleCarGetIn20FinishAnimCarGetInCBEP21CAnimBlendAssociationPv", 0x16au, 24},
    {"CTaskSimpleCarShuffle", "_ZN21CTaskSimpleCarShuffle22FinishAnimCarShuffleCBEP21CAnimBlendAssociationPv", 0x5au, 24},
    {"CTaskSimpleStealthKill", "_ZN22CTaskSimpleStealthKill23FinishAnimStealthKillCBEP21CAnimBlendAssociationPv", 0x2au, 40},
    {"CTaskSimpleThrowProjectile", "_ZN26CTaskSimpleThrowProjectile27FinishAnimThrowProjectileCBEP21CAnimBlendAssociationPv", 0x1au, 24},
    {"CTaskSimpleBikeJacked", "_ZN21CTaskSimpleBikeJacked19FinishAnimBikeHitCBEP21CAnimBlendAssociationPv", 0x2aau, 24},
    {"CTaskSimpleGetUp", "_ZN16CTaskSimpleGetUp17FinishAnimGetUpCBEP21CAnimBlendAssociationPv", 0xau, 24},
    {"CTaskSimpleEvasiveStep", "_ZN22CTaskSimpleEvasiveStep23FinishAnimEvasiveStepCBEP21CAnimBlendAssociationPv", 0x16u, 32},
    {"CTaskSimpleUseGun", "_ZN17CTaskSimpleUseGun15FinishGunAnimCBEP21CAnimBlendAssociationPv", 0x322u, 64},
    {"CTaskSimpleLand", "_ZN15CTaskSimpleLand16FinishAnimLandCBEP21CAnimBlendAssociationPv", 0x6u, 16},
    {"CTaskLeanOnVehicle", "_ZN18CTaskLeanOnVehicle12FinishAnimCBEP21CAnimBlendAssociationPv", 0x36u, 32},
    {"CTaskSimpleFight", "_ZN16CTaskSimpleFight17FinishMeleeAnimCBEP21CAnimBlendAssociationPv", 0x72u, 40},
};
const CleanCase kClean[] = {
    {"CTaskComplexFallAndStayDown", "_ZN27CTaskComplexFallAndStayDown17CreateNextSubTaskEP4CPed", 0x6u, 0},
    {"CTaskComplexGoToPointAiming", "_ZN27CTaskComplexGoToPointAiming17CreateNextSubTaskEP4CPed", 0x16u, 0},
    {"CTaskComplexReactToAttack", "_ZN25CTaskComplexReactToAttack17CreateNextSubTaskEP4CPed", 0x16u, 0},
    {"CTaskComplexOnFire", "_ZN18CTaskComplexOnFire17CreateNextSubTaskEP4CPed", 0x6u, 0},
    {"CTaskComplexGoToBoatSteeringWheel", "_ZN33CTaskComplexGoToBoatSteeringWheel17CreateNextSubTaskEP4CPed", 0x26u, 0},
    {"CTaskComplexUseWaterCannon", "_ZN26CTaskComplexUseWaterCannon17CreateNextSubTaskEP4CPed", 0xeu, 0},
    {"CTaskComplexFleeEntity", "_ZN22CTaskComplexFleeEntity17CreateNextSubTaskEP4CPed", 0xeu, 0},
    {"CTaskComplexUseAttractor", "_ZN24CTaskComplexUseAttractor14ControlSubTaskEP4CPed", 0xeu, 0},
    {"CTaskComplexPresentIDToCop", "_ZN26CTaskComplexPresentIDToCop14ControlSubTaskEP4CPed", 0xeu, 0},
    {"CTaskInteriorGoToInfo", "_ZN21CTaskInteriorGoToInfo14ControlSubTaskEP4CPed", 0x1eu, 0},
    {"CTaskInteriorUseInfo", "_ZN20CTaskInteriorUseInfo14ControlSubTaskEP4CPed", 0x1eu, 0},
    {"CTaskComplexReactToGunAimedAt", "_ZN29CTaskComplexReactToGunAimedAt14ControlSubTaskEP4CPed", 0xeu, 0},
    {"CTaskSimplePause", "_ZN16CTaskSimplePause10ProcessPedEP4CPed", 0x2u, 1},
    {"CTaskSimpleTogglePedThreatScanner", "_ZN33CTaskSimpleTogglePedThreatScanner10ProcessPedEP4CPed", 0x2u, 1},
    {"CTaskSimpleSetCharIgnoreWeaponRangeFlag", "_ZN39CTaskSimpleSetCharIgnoreWeaponRangeFlag10ProcessPedEP4CPed", 0x2u, 1},
    {"CTaskSimpleSetStayInSamePlace", "_ZN29CTaskSimpleSetStayInSamePlace10ProcessPedEP4CPed", 0x2u, 1},
    {"CTaskSimpleSetKindaStayInSamePlace", "_ZN34CTaskSimpleSetKindaStayInSamePlace10ProcessPedEP4CPed", 0x2u, 1},
    {"CTaskSimpleWaitForPizza", "_ZN23CTaskSimpleWaitForPizza10ProcessPedEP4CPed", 0x2u, 1},
    {"CTaskSimpleWaitForBus", "_ZN21CTaskSimpleWaitForBus10ProcessPedEP4CPed", 0x6u, 1},
    {"CTaskSimpleWaitUntilAreaCodesMatch", "_ZN34CTaskSimpleWaitUntilAreaCodesMatch10ProcessPedEP4CPed", 0x22u, 1},
};
} // namespace

DT_TEST(tasks, tasks_ctor_w3_a_1_0,
        "_ZN19CTaskSimpleDieInCarC1E12AssocGroupId11AnimationId",
        "_ZN19CTaskSimpleDieInCarC2E12AssocGroupId11AnimationId") {
    TimerSeed timer(c);
    runCtor(c, kCtor0[0]);
}
DT_TEST(tasks, tasks_ctor_w3_a_1_1,
        "_ZN38CTaskComplexSitDownThenIdleThenStandUpC1Eihh",
        "_ZN38CTaskComplexSitDownThenIdleThenStandUpC2Eihh") {
    TimerSeed timer(c);
    runCtor(c, kCtor0[1]);
}
DT_TEST(tasks, tasks_ctor_w3_a_1_2,
        "_ZN42CTaskComplexCrossRoadLookAndAchieveHeadingC1Eif",
        "_ZN42CTaskComplexCrossRoadLookAndAchieveHeadingC2Eif") {
    TimerSeed timer(c);
    runCtor(c, kCtor0[2]);
}
DT_TEST(tasks, tasks_ctor_w3_a_1_3,
        "_ZN24CTaskComplexInAirAndLandC1Ebb",
        "_ZN24CTaskComplexInAirAndLandC2Ebb") {
    TimerSeed timer(c);
    runCtor(c, kCtor0[3]);
}
DT_TEST(tasks, tasks_ctor_w3_a_1_4,
        "_ZN21CTaskComplexBeInGroupC1Eib",
        "_ZN21CTaskComplexBeInGroupC2Eib") {
    TimerSeed timer(c);
    runCtor(c, kCtor0[4]);
}
DT_TEST(tasks, tasks_ctor_w3_a_1_5,
        "_ZN29CTaskSimplePlayHandSignalAnimC1E11AnimationIdfhb",
        "_ZN29CTaskSimplePlayHandSignalAnimC2E11AnimationIdfhb") {
    TimerSeed timer(c);
    runCtor(c, kCtor0[5]);
}


DT_TEST(tasks, tasks_ctor_w3_a_2,
        "_ZN25CTaskSimpleAchieveHeadingC1Efff",
        "_ZN25CTaskSimpleAchieveHeadingC2Efff",
        "_ZN27CTaskSimpleBeKickedOnGroundC1Ev",
        "_ZN27CTaskSimpleBeKickedOnGroundC2Ev",
        "_ZN26CTaskComplexKillAllThreatsC1Ejjj",
        "_ZN26CTaskComplexKillAllThreatsC2Ejjj",
        "_ZN16CTaskSimpleDrownC1Ev",
        "_ZN16CTaskSimpleDrownC2Ev",
        "_ZN43CTaskComplexUseClosestFreeScriptedAttractorC1Eb",
        "_ZN43CTaskComplexUseClosestFreeScriptedAttractorC2Eb",
        "_ZN22CTaskComplexWanderFleeC1Eih",
        "_ZN22CTaskComplexWanderFleeC2Eih") {
    TimerSeed timer(c);
    for (int ti = 6; ti < 12; ++ti) { const auto& tc = kCtor0[ti]; runCtor(c, tc); }
}

DT_TEST(tasks, tasks_ctor_w3_a_3_0,
        "_ZN15CTaskSimpleJumpC1Eb",
        "_ZN15CTaskSimpleJumpC2Eb") {
    TimerSeed timer(c);
    runCtor(c, kCtor0[12]);
}
DT_TEST(tasks, tasks_ctor_w3_a_3_1,
        "_ZN16CTaskComplexJumpC1Ei",
        "_ZN16CTaskComplexJumpC2Ei") {
    TimerSeed timer(c);
    runCtor(c, kCtor0[13]);
}
DT_TEST(tasks, tasks_ctor_w3_a_3_2,
        "_ZN27CTaskSimpleBeHitWhileMovingC1Eii",
        "_ZN27CTaskSimpleBeHitWhileMovingC2Eii") {
    TimerSeed timer(c);
    runCtor(c, kCtor0[14]);
}
DT_TEST(tasks, tasks_ctor_w3_a_3_3,
        "_ZN18CTaskSimpleSitDownC1Eh",
        "_ZN18CTaskSimpleSitDownC2Eh") {
    TimerSeed timer(c);
    runCtor(c, kCtor0[15]);
}
DT_TEST(tasks, tasks_ctor_w3_a_3_4,
        "_ZN18CTaskSimpleStandUpC1Eh",
        "_ZN18CTaskSimpleStandUpC2Eh") {
    TimerSeed timer(c);
    runCtor(c, kCtor0[16]);
}
DT_TEST(tasks, tasks_ctor_w3_a_3_5,
        "_ZN18CTaskSimpleHitHeadC1Ev",
        "_ZN18CTaskSimpleHitHeadC2Ev") {
    TimerSeed timer(c);
    runCtor(c, kCtor0[17]);
}


DT_TEST(tasks, tasks_ctor_w3_a_4_0,
        "_ZN15CTaskSimpleFallC1E11AnimationId12AssocGroupIdj",
        "_ZN15CTaskSimpleFallC2E11AnimationId12AssocGroupIdj") {
    TimerSeed timer(c);
    runCtor(c, kCtor0[18]);
}
DT_TEST(tasks, tasks_ctor_w3_a_4_1,
        "_ZN18CTaskSimpleRunAnimC1E12AssocGroupId11AnimationIdfb",
        "_ZN18CTaskSimpleRunAnimC2E12AssocGroupId11AnimationIdfb") {
    TimerSeed timer(c);
    runCtor(c, kCtor0[19]);
}
DT_TEST(tasks, tasks_ctor_w3_a_4_2,
        "_ZN15CTaskSimpleDuckC1Ehts",
        "_ZN15CTaskSimpleDuckC2Ehts") {
    TimerSeed timer(c);
    runCtor(c, kCtor0[20]);
}
DT_TEST(tasks, tasks_ctor_w3_a_4_3,
        "_ZN20CTaskSimpleIKManagerC1Ev",
        "_ZN20CTaskSimpleIKManagerC2Ev") {
    TimerSeed timer(c);
    runCtor(c, kCtor0[21]);
}
DT_TEST(tasks, tasks_ctor_w3_a_4_4,
        "_ZN23CTaskComplexUseSequenceC1Ei",
        "_ZN23CTaskComplexUseSequenceC2Ei") {
    TimerSeed timer(c);
    runCtor(c, kCtor0[22]);
}
DT_TEST(tasks, tasks_ctor_w3_a_4_5,
        "_ZN49CTaskComplexObserveTrafficLightsAndAchieveHeadingC1Eif",
        "_ZN49CTaskComplexObserveTrafficLightsAndAchieveHeadingC2Eif") {
    TimerSeed timer(c);
    runCtor(c, kCtor0[23]);
}


DT_TEST(tasks, tasks_ctor_w3_a_5,
        "_ZN28CTaskComplexWanderProstituteC1Eihb",
        "_ZN28CTaskComplexWanderProstituteC2Eihb",
        "_ZN30CTaskComplexPlayHandSignalAnimC1E11AnimationIdf",
        "_ZN30CTaskComplexPlayHandSignalAnimC2E11AnimationIdf",
        "_ZN20CTaskComplexDieInCarC1E11eWeaponType",
        "_ZN20CTaskComplexDieInCarC2E11eWeaponType",
        "_ZN25CTaskComplexPolicePursuitC1Ev",
        "_ZN25CTaskComplexPolicePursuitC2Ev",
        "_ZN15CTaskSimpleLandC1E11AnimationId",
        "_ZN15CTaskSimpleLandC2E11AnimationId",
        "_ZN15CTaskSimpleAnimC2Eb") {
    TimerSeed timer(c);
    for (int ti = 24; ti < 30; ++ti) { const auto& tc = kCtor0[ti]; runCtor(c, tc); }
}
DT_TEST(tasks, tasks_ctor_w3_b_1,
        "_ZN24CTaskComplexFallAndGetUpC1E11AnimationId12AssocGroupIdi",
        "_ZN24CTaskComplexFallAndGetUpC2E11AnimationId12AssocGroupIdi",
        "_ZN27CTaskComplexFallAndStayDownC1E11AnimationId12AssocGroupId",
        "_ZN27CTaskComplexFallAndStayDownC2E11AnimationId12AssocGroupId",
        "_ZN18CTaskSimpleSitIdleC1Eih",
        "_ZN18CTaskSimpleSitIdleC2Eih",
        "_ZN23CTaskSimpleRunTimedAnimC1E12AssocGroupId11AnimationIdffib",
        "_ZN23CTaskSimpleRunTimedAnimC2E12AssocGroupId11AnimationIdffib",
        "_ZN23CTaskSimplePlayerOnFireC1Ev",
        "_ZN23CTaskSimplePlayerOnFireC2Ev",
        "_ZN17CTaskSimpleFacialC1Eii",
        "_ZN17CTaskSimpleFacialC2Eii") {
    TimerSeed timer(c);
    for (int ti = 0; ti < 6; ++ti) { const auto& tc = kCtor1[ti]; runCtor(c, tc); }
}

DT_TEST(tasks, tasks_ctor_w3_b_2,
        "_ZN18CTaskComplexWanderC2Eihbf",
        "_ZN26CTaskComplexUseMobilePhoneC1Ei",
        "_ZN26CTaskComplexUseMobilePhoneC2Ei",
        "_ZN22CTaskComplexWanderGangC1Eihibf",
        "_ZN22CTaskComplexWanderGangC2Eihibf",
        "_ZN16CTaskSimpleInAirC1Ebbb",
        "_ZN16CTaskSimpleInAirC2Ebbb",
        "_ZN25CTaskComplexTreatAccidentC1EP9CAccident",
        "_ZN25CTaskComplexTreatAccidentC2EP9CAccident",
        "_ZN26CTaskComplexCarDriveWanderC1EP8CVehicleif",
        "_ZN26CTaskComplexCarDriveWanderC2EP8CVehicleif") {
    TimerSeed timer(c);
    for (int ti = 6; ti < 12; ++ti) { const auto& tc = kCtor1[ti]; runCtor(c, tc); }
}

DT_TEST(tasks, tasks_ctor_w3_b_3_0,
        "_ZN27CTaskComplexWaitAtAttractorC1EP13CPedAttractori",
        "_ZN27CTaskComplexWaitAtAttractorC2EP13CPedAttractori") {
    TimerSeed timer(c);
    runCtor(c, kCtor1[12]);
}
DT_TEST(tasks, tasks_ctor_w3_b_3_1,
        "_ZN24CTaskComplexUseAttractorC1EP13CPedAttractor",
        "_ZN24CTaskComplexUseAttractorC2EP13CPedAttractor") {
    TimerSeed timer(c);
    runCtor(c, kCtor1[13]);
}
DT_TEST(tasks, tasks_ctor_w3_b_3_2,
        "_ZN30CTaskComplexUsePairedAttractorC1EP13CPedAttractor",
        "_ZN30CTaskComplexUsePairedAttractorC2EP13CPedAttractor") {
    TimerSeed timer(c);
    runCtor(c, kCtor1[14]);
}
DT_TEST(tasks, tasks_ctor_w3_b_3_3,
        "_ZN31CTaskComplexUseAttractorPartnerC1EbPK19CScriptedEffectPair",
        "_ZN31CTaskComplexUseAttractorPartnerC2EbPK19CScriptedEffectPair") {
    TimerSeed timer(c);
    runCtor(c, kCtor1[15]);
}
DT_TEST(tasks, tasks_ctor_w3_b_3_4,
        "_ZN28CTaskComplexEnterCarAsDriverC1EP8CVehicle",
        "_ZN28CTaskComplexEnterCarAsDriverC2EP8CVehicle") {
    TimerSeed timer(c);
    runCtor(c, kCtor1[16]);
}
DT_TEST(tasks, tasks_ctor_w3_b_3_5,
        "_ZN28CTaskUtilityLineUpPedWithCarC1ERK7CVectoriii",
        "_ZN28CTaskUtilityLineUpPedWithCarC2ERK7CVectoriii") {
    TimerSeed timer(c);
    runCtor(c, kCtor1[17]);
}


DT_TEST(tasks, tasks_ctor_w3_b_4,
        "_ZN26CTaskComplexUseWaterCannonC1EP5CFire",
        "_ZN26CTaskComplexUseWaterCannonC2EP5CFire",
        "_ZN32CTaskComplexExtinguishFireOnFootC1ERK7CVector",
        "_ZN32CTaskComplexExtinguishFireOnFootC2ERK7CVector",
        "_ZN24CTaskSimpleGoToPointFineC1Ef7CVectorfP7CEntity",
        "_ZN24CTaskSimpleGoToPointFineC2Ef7CVectorfP7CEntity",
        "_ZN22CTaskInteriorBeInHouseC1EP15InteriorGroup_c",
        "_ZN22CTaskInteriorBeInHouseC2EP15InteriorGroup_c",
        "_ZN23CTaskInteriorBeInOfficeC1EP15InteriorGroup_c",
        "_ZN23CTaskInteriorBeInOfficeC2EP15InteriorGroup_c",
        "_ZN23CTaskInteriorShopKeeperC1EP15InteriorGroup_ch",
        "_ZN23CTaskInteriorShopKeeperC2EP15InteriorGroup_ch") {
    TimerSeed timer(c);
    for (int ti = 18; ti < 24; ++ti) { const auto& tc = kCtor1[ti]; runCtor(c, tc); }
}

DT_TEST(tasks, tasks_ctor_w3_b_5,
        "_ZN16CTaskSimpleFightC1EP7CEntityij",
        "_ZN16CTaskSimpleFightC2EP7CEntityij",
        "_ZN17CTaskSimpleUseGunC1EP7CEntity7CVectorash",
        "_ZN17CTaskSimpleUseGunC2EP7CEntity7CVectorash",
        "_ZN30CTaskComplexKillPedOnFootArmedC1EP4CPedjjji",
        "_ZN30CTaskComplexKillPedOnFootArmedC2EP4CPedjjji",
        "_ZN26CTaskComplexOpenDriverDoorC1EP8CVehicle",
        "_ZN26CTaskComplexOpenDriverDoorC2EP8CVehicle",
        "_ZN27CTaskSimpleCarSetTempActionC1EP8CVehicleii",
        "_ZN27CTaskSimpleCarSetTempActionC2EP8CVehicleii",
        "_ZN28CTaskComplexUseScriptedBrainC1EPKc",
        "_ZN28CTaskComplexUseScriptedBrainC2EPKc") {
    TimerSeed timer(c);
    for (int ti = 24; ti < 30; ++ti) { const auto& tc = kCtor1[ti]; runCtor(c, tc); }
}
DT_TEST(tasks, tasks_ctor_w3_c_1,
        "_ZN31CTaskComplexEnterCarAsPassengerC1EP8CVehicleib",
        "_ZN31CTaskComplexEnterCarAsPassengerC2EP8CVehicleib",
        "_ZN29CTaskComplexOpenPassengerDoorC1EP8CVehiclei",
        "_ZN29CTaskComplexOpenPassengerDoorC2EP8CVehiclei",
        "_ZN15CTaskSimpleGoToC2EiRK7CVectorf",
        "_ZN18CTaskSimpleGiveCPRC1EP9CAccident",
        "_ZN18CTaskSimpleGiveCPRC2EP9CAccident",
        "_ZN28CTaskSimpleCreateCarAndGetInC1ERK7CVectori",
        "_ZN28CTaskSimpleCreateCarAndGetInC2ERK7CVectori",
        "_ZN23CTaskInteriorSitInChairC1EiP14InteriorInfo_th",
        "_ZN23CTaskInteriorSitInChairC2EiP14InteriorInfo_th") {
    TimerSeed timer(c);
    for (int ti = 0; ti < 6; ++ti) { const auto& tc = kCtor2[ti]; runCtor(c, tc); }
}

DT_TEST(tasks, tasks_ctor_w3_c_2_0,
        "_ZN21CTaskInteriorLieInBedC1EiP14InteriorInfo_thh",
        "_ZN21CTaskInteriorLieInBedC2EiP14InteriorInfo_thh") {
    TimerSeed timer(c);
    runCtor(c, kCtor2[6]);
}
DT_TEST(tasks, tasks_ctor_w3_c_2_1,
        "_ZN23CTaskComplexFallToDeathC1EiRK7CVectorbb",
        "_ZN23CTaskComplexFallToDeathC2EiRK7CVectorbb") {
    TimerSeed timer(c);
    runCtor(c, kCtor2[7]);
}
DT_TEST(tasks, tasks_ctor_w3_c_2_2,
        "_ZN20CTaskSimpleGoToPointC1EiRK7CVectorfbb",
        "_ZN20CTaskSimpleGoToPointC2EiRK7CVectorfbb") {
    TimerSeed timer(c);
    runCtor(c, kCtor2[8]);
}
DT_TEST(tasks, tasks_ctor_w3_c_2_3,
        "_ZN22CTaskInteriorSitAtDeskC1EiP14InteriorInfo_th",
        "_ZN22CTaskInteriorSitAtDeskC2EiP14InteriorInfo_th") {
    TimerSeed timer(c);
    runCtor(c, kCtor2[9]);
}
DT_TEST(tasks, tasks_ctor_w3_c_2_4,
        "_ZN23CTaskSimpleSlideToCoordC1ERK7CVectorff",
        "_ZN23CTaskSimpleSlideToCoordC2ERK7CVectorff") {
    TimerSeed timer(c);
    runCtor(c, kCtor2[10]);
}
DT_TEST(tasks, tasks_ctor_w3_c_2_5,
        "_ZN39CTaskComplexGoToPointAndStandStillTimedC1EiRK7CVectorffi",
        "_ZN39CTaskComplexGoToPointAndStandStillTimedC2EiRK7CVectorffi") {
    TimerSeed timer(c);
    runCtor(c, kCtor2[11]);
}


DT_TEST(tasks, tasks_ctor_w3_c_3_0,
        "_ZN21CTaskComplexFleePointC1ERK7CVectorbfi",
        "_ZN21CTaskComplexFleePointC2ERK7CVectorbfi") {
    TimerSeed timer(c);
    runCtor(c, kCtor2[12]);
}
DT_TEST(tasks, tasks_ctor_w3_c_3_1,
        "_ZN26CTaskComplexSmartFleePointC1ERK7CVectorbfi",
        "_ZN26CTaskComplexSmartFleePointC2ERK7CVectorbfi") {
    TimerSeed timer(c);
    runCtor(c, kCtor2[13]);
}
DT_TEST(tasks, tasks_ctor_w3_c_3_2,
        "_ZN22CTaskComplexGangLeaderC1EP9CPedGroup",
        "_ZN22CTaskComplexGangLeaderC2EP9CPedGroup") {
    TimerSeed timer(c);
    runCtor(c, kCtor2[14]);
}
DT_TEST(tasks, tasks_ctor_w3_c_3_3,
        "_ZN34CTaskComplexGoToPointAndStandStillC1EiRK7CVectorffbb",
        "_ZN34CTaskComplexGoToPointAndStandStillC2EiRK7CVectorffbb") {
    TimerSeed timer(c);
    runCtor(c, kCtor2[15]);
}
DT_TEST(tasks, tasks_ctor_w3_c_3_4,
        "_ZN29CTaskComplexGoToPointShootingC1EiRK7CVectorP7CEntityS0_ff",
        "_ZN29CTaskComplexGoToPointShootingC2EiRK7CVectorP7CEntityS0_ff") {
    TimerSeed timer(c);
    runCtor(c, kCtor2[16]);
}
DT_TEST(tasks, tasks_ctor_w3_c_3_5,
        "_ZN48CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUseC1EP8CVehicleiRK7CVectori",
        "_ZN48CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUseC2EP8CVehicleiRK7CVectori") {
    TimerSeed timer(c);
    runCtor(c, kCtor2[17]);
}


DT_TEST(tasks, tasks_ctor_w3_c_4,
        "_ZN25CTaskComplexGoToAttractorC1EP13CPedAttractorRK7CVectorffii",
        "_ZN25CTaskComplexGoToAttractorC2EP13CPedAttractorRK7CVectorffii",
        "_ZN25CTaskComplexWalkRoundFireC1EiRK7CVectorfS2_",
        "_ZN25CTaskComplexWalkRoundFireC2EiRK7CVectorfS2_",
        "_ZN21CTaskInteriorGoToInfoC1EP14InteriorInfo_tP10Interior_ch",
        "_ZN21CTaskInteriorGoToInfoC2EP14InteriorInfo_tP10Interior_ch",
        "_ZN20CTaskInteriorUseInfoC1EP14InteriorInfo_tP10Interior_cih",
        "_ZN20CTaskInteriorUseInfoC2EP14InteriorInfo_tP10Interior_cih",
        "_ZN24CTaskComplexPartnerShoveC1EPcP4CPedhfi7CVector",
        "_ZN24CTaskComplexPartnerShoveC2EPcP4CPedhfi7CVector",
        "_ZN23CTaskComplexPartnerDealC1EPcP4CPedhf7CVector",
        "_ZN23CTaskComplexPartnerDealC2EPcP4CPedhf7CVector") {
    TimerSeed timer(c);
    for (int ti = 18; ti < 24; ++ti) { const auto& tc = kCtor2[ti]; runCtor(c, tc); }
}

DT_TEST(tasks, tasks_ctor_w3_c_5_0,
        "_ZN24CTaskComplexPartnerGreetC1EPcP4CPedhfi7CVector",
        "_ZN24CTaskComplexPartnerGreetC2EPcP4CPedhfi7CVector") {
    TimerSeed timer(c);
    runCtor(c, kCtor2[24]);
}
DT_TEST(tasks, tasks_ctor_w3_c_5_1,
        "_ZN23CTaskComplexUseSwatRopeC1Ei",
        "_ZN23CTaskComplexUseSwatRopeC2Ei") {
    TimerSeed timer(c);
    runCtor(c, kCtor2[25]);
}
DT_TEST(tasks, tasks_ctor_w3_c_5_2,
        "_ZN26CTaskComplexPresentIDToCopC1EP4CPed",
        "_ZN26CTaskComplexPresentIDToCopC2EP4CPed") {
    TimerSeed timer(c);
    runCtor(c, kCtor2[26]);
}
DT_TEST(tasks, tasks_ctor_w3_c_5_3,
        "_ZN25CTaskSimpleKillPedWithCarC1EP8CVehiclef",
        "_ZN25CTaskSimpleKillPedWithCarC2EP8CVehiclef") {
    TimerSeed timer(c);
    runCtor(c, kCtor2[27]);
}
DT_TEST(tasks, tasks_ctor_w3_c_5_4,
        "_ZN25CTaskSimpleHurtPedWithCarC1EP8CVehiclef",
        "_ZN25CTaskSimpleHurtPedWithCarC2EP8CVehiclef") {
    TimerSeed timer(c);
    runCtor(c, kCtor2[28]);
}
DT_TEST(tasks, tasks_ctor_w3_c_5_5,
        "_ZN25CTaskComplexHitPedWithCarC1EP8CVehiclef",
        "_ZN25CTaskComplexHitPedWithCarC2EP8CVehiclef") {
    TimerSeed timer(c);
    runCtor(c, kCtor2[29]);
}

DT_TEST(tasks, tasks_clone_w3_a_e0,
        "_ZNK18CTaskSimpleHitHead5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone0[0], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_a_e1,
        "_ZNK28CTaskComplexUseScriptedBrain5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone0[1], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_a_e2,
        "_ZNK43CTaskComplexUseClosestFreeScriptedAttractor5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone0[2], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_a_e3,
        "_ZNK25CTaskComplexTreatAccident5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone0[3], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_a_e4,
        "_ZNK18CTaskSimpleSitDown5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone0[4], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_a_e5,
        "_ZNK18CTaskSimpleStandUp5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone0[5], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_a_e6,
        "_ZNK22CTaskSimpleEvasiveStep5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone0[6], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_a_e7,
        "_ZNK26CTaskComplexUseMobilePhone5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone0[7], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_a_e8,
        "_ZNK20CTaskComplexRoadRage5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone0[8], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_a_e9,
        "_ZNK29CTaskComplexProstituteSolicit5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone0[9], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_a_e10,
        "_ZNK35CTaskComplexLeaveCarAsPassengerWait5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone0[10], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_a_e11,
        "_ZNK29CTaskComplexEnterBoatAsDriver5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone0[11], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_a_e12,
        "_ZNK20CTaskComplexStealCar5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone0[12], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_a_e13,
        "_ZNK24CTaskComplexShuffleSeats5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone0[13], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_a_e14,
        "_ZNK25CTaskComplexGetOnBoatSeat5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone0[14], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_a_e15,
        "_ZNK22CTaskInteriorBeInHouse5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone0[15], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_a_e16,
        "_ZNK23CTaskInteriorBeInOffice5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone0[16], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_a_e17,
        "_ZNK30CTaskComplexKillPedOnFootMelee5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone0[17], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_a_e18,
        "_ZNK16CTaskSimpleDrown5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone0[18], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_a_e19,
        "_ZNK30CTaskSimpleWaitUntilPedIsInCar5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone0[19], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_a_e20,
        "_ZNK17CTaskSimpleFacial5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone0[20], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_a_e21,
        "_ZNK49CTaskComplexObserveTrafficLightsAndAchieveHeading5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone0[21], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_a_e22,
        "_ZNK23CTaskSimplePlayerOnFire5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone0[22], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_a_e23,
        "_ZNK15CTaskSimpleLand5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone0[23], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_a_e24,
        "_ZNK27CTaskSimpleBeHitWhileMoving5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone0[24], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_a_e25,
        "_ZNK20CTaskComplexDieInCar5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone0[25], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_a_e26,
        "_ZNK21CTaskComplexUseEffect5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone0[26], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_a_e27,
        "_ZNK30CTaskComplexInvestigateDeadPed5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone0[27], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_a_e28,
        "_ZNK27CTaskComplexFallAndStayDown5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone0[28], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_a_e29,
        "_ZNK27CTaskComplexDestroyCarMelee5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone0[29], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_a_e30,
        "_ZNK26CTaskComplexPresentIDToCop5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone0[30], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_a_e31,
        "_ZNK21CTaskComplexArrestPed5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone0[31], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_a_e32,
        "_ZNK21CTaskComplexBeInGroup5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone0[32], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_a_e33,
        "_ZNK30CTaskComplexPlayHandSignalAnim5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone0[33], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_a_e34,
        "_ZNK27CTaskSimpleBeKickedOnGround5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone0[34], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_b_e0,
        "_ZNK18CTaskSimpleSitIdle5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone1[0], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_b_e1,
        "_ZNK18CTaskSimpleGiveCPR5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone1[1], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_b_e2,
        "_ZNK29CTaskSimpleSetPedAsAutoDriver5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone1[2], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_b_e3,
        "_ZNK33CTaskComplexGoToBoatSteeringWheel5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone1[3], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_b_e4,
        "_ZNK23CTaskComplexEvasiveStep5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone1[4], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_b_e5,
        "_ZNK24CTaskComplexEvasiveCower5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone1[5], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_b_e6,
        "_ZNK34CTaskSimpleWaitUntilAreaCodesMatch5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone1[6], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_b_e7,
        "_ZNK42CTaskComplexCrossRoadLookAndAchieveHeading5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone1[7], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_b_e8,
        "_ZNK22CTaskComplexPassObject5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone1[8], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_b_e9,
        "_ZNK22CTaskComplexGangLeader5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone1[9], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_b_e10,
        "_ZNK34CTaskComplexInvestigateDisturbance5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone1[10], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_b_e11,
        "_ZNK32CTaskComplexScreamInCarThenLeave5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone1[11], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_b_e12,
        "_ZNK21CTaskComplexLeaveBoat5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone1[12], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_b_e13,
        "_ZNK26CTaskSimpleThrowProjectile5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone1[13], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_b_e14,
        "_ZNK41CTaskComplexCarSlowBeDraggedOutAndStandUp5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone1[14], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_b_e15,
        "_ZNK23CTaskSimpleThrowControl5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone1[15], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_b_e16,
        "_ZNK24CTaskComplexFallAndGetUp5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone1[16], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_b_e17,
        "_ZNK23CTaskComplexAvoidEntity5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone1[17], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_b_e18,
        "_ZNK26CTaskComplexDragPedFromCar5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone1[18], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_b_e19,
        "_ZNK27CTaskComplexKillPedFromBoat5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone1[19], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_b_e20,
        "_ZNK24CTaskComplexUseAttractor5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone1[20], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_b_e21,
        "_ZNK31CTaskSimpleWaitUntilPedIsOutCar5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone1[21], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_b_e22,
        "_ZNK15CTaskSimpleFall5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone1[22], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_b_e23,
        "_ZNK22CTaskComplexWanderFlee5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone1[23], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_b_e24,
        "_ZNK32CTaskComplexMedicTreatInjuredPed5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone1[24], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_b_e25,
        "_ZNK28CTaskSimpleCarWaitToSlowDown5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone1[25], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_b_e26,
        "_ZNK28CTaskSimpleCreateCarAndGetIn5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone1[26], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_b_e27,
        "_ZNK15CTaskSimpleSwim5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone1[27], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_b_e28,
        "_ZNK20CTaskSimpleArrestPed5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone1[28], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_b_e29,
        "_ZNK19CTaskSimpleDieInCar5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone1[29], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_b_e30,
        "_ZNK30CTaskComplexUsePairedAttractor5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone1[30], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_b_e31,
        "_ZNK23CTaskGoToVehicleAndLean5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone1[31], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_b_e32,
        "_ZNK23CTaskInteriorSitInChair5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone1[32], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_b_e33,
        "_ZNK22CTaskInteriorSitAtDesk5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone1[33], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_clone_w3_b_e34,
        "_ZNK21CTaskSimplePickUpBike5CloneEv") {
    TimerSeed timer(c);
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runClone(c, kClone1[34], op, rp);
    op.restore();
    rp.restore();
}

// CTaskSimple D0 is the pure-virtual trap and runDtor
// skips it; no case, so it cannot be marked verified
// without being called.
DT_TEST(tasks, tasks_dtor_w3_a_e1,
        "_ZN25CTaskComplexTreatAccidentD0Ev",
        "_ZN25CTaskComplexTreatAccidentD1Ev",
        "_ZN25CTaskComplexTreatAccidentD2Ev") {
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runDtor(c, kDtor0[1], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_dtor_w3_a_e2,
        "_ZN24CTaskComplexFallAndGetUpD0Ev",
        "_ZN24CTaskComplexFallAndGetUpD1Ev",
        "_ZN24CTaskComplexFallAndGetUpD2Ev") {
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runDtor(c, kDtor0[2], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_dtor_w3_a_e3,
        "_ZN27CTaskComplexFallAndStayDownD0Ev",
        "_ZN27CTaskComplexFallAndStayDownD1Ev",
        "_ZN27CTaskComplexFallAndStayDownD2Ev") {
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runDtor(c, kDtor0[3], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_dtor_w3_a_e4,
        "_ZN19CTaskSimpleDieInCarD0Ev",
        "_ZN19CTaskSimpleDieInCarD1Ev",
        "_ZN19CTaskSimpleDieInCarD2Ev") {
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runDtor(c, kDtor0[4], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_dtor_w3_a_e5,
        "_ZN15CTaskComplexDieD0Ev",
        "_ZN15CTaskComplexDieD1Ev",
        "_ZN15CTaskComplexDieD2Ev") {
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runDtor(c, kDtor0[5], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_dtor_w3_a_e6,
        "_ZN18CTaskSimpleSitIdleD0Ev",
        "_ZN18CTaskSimpleSitIdleD1Ev",
        "_ZN18CTaskSimpleSitIdleD2Ev") {
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runDtor(c, kDtor0[6], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_dtor_w3_a_e7,
        "_ZN49CTaskComplexObserveTrafficLightsAndAchieveHeadingD0Ev",
        "_ZN49CTaskComplexObserveTrafficLightsAndAchieveHeadingD1Ev",
        "_ZN49CTaskComplexObserveTrafficLightsAndAchieveHeadingD2Ev") {
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runDtor(c, kDtor0[7], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_dtor_w3_a_e8,
        "_ZN24CTaskComplexInAirAndLandD0Ev",
        "_ZN24CTaskComplexInAirAndLandD1Ev",
        "_ZN24CTaskComplexInAirAndLandD2Ev") {
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runDtor(c, kDtor0[8], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_dtor_w3_a_e9,
        "_ZN21CTaskComplexBeInGroupD0Ev",
        "_ZN21CTaskComplexBeInGroupD1Ev",
        "_ZN21CTaskComplexBeInGroupD2Ev") {
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runDtor(c, kDtor0[9], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_dtor_w3_a_e10,
        "_ZN23CTaskComplexFallToDeathD0Ev",
        "_ZN23CTaskComplexFallToDeathD1Ev",
        "_ZN23CTaskComplexFallToDeathD2Ev") {
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runDtor(c, kDtor0[10], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_dtor_w3_a_e11,
        "_ZN25CTaskComplexWalkRoundFireD0Ev",
        "_ZN25CTaskComplexWalkRoundFireD1Ev",
        "_ZN25CTaskComplexWalkRoundFireD2Ev") {
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runDtor(c, kDtor0[11], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_dtor_w3_a_e12,
        "_ZN31CTaskComplexEnterCarAsPassengerD0Ev",
        "_ZN31CTaskComplexEnterCarAsPassengerD1Ev",
        "_ZN31CTaskComplexEnterCarAsPassengerD2Ev") {
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runDtor(c, kDtor0[12], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_dtor_w3_a_e13,
        "_ZN29CTaskComplexOpenPassengerDoorD0Ev",
        "_ZN29CTaskComplexOpenPassengerDoorD1Ev",
        "_ZN29CTaskComplexOpenPassengerDoorD2Ev") {
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runDtor(c, kDtor0[13], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_dtor_w3_a_e14,
        "_ZN21CTaskSimpleStandStillD0Ev") {
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runDtor(c, kDtor0[14], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_dtor_w3_b_e0,
        "_ZN21CTaskSimpleDuckToggleD0Ev") {
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runDtor(c, kDtor1[0], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_dtor_w3_b_e1,
        "_ZN20CTaskComplexDieInCarD0Ev",
        "_ZN20CTaskComplexDieInCarD1Ev",
        "_ZN20CTaskComplexDieInCarD2Ev") {
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runDtor(c, kDtor1[1], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_dtor_w3_b_e2,
        "_ZN16CTaskSimpleTiredD0Ev") {
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runDtor(c, kDtor1[2], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_dtor_w3_b_e3,
        "_ZN32CTaskComplexObserveTrafficLightsD0Ev") {
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runDtor(c, kDtor1[3], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_dtor_w3_b_e4,
        "_ZN18CTaskComplexOnFireD0Ev") {
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runDtor(c, kDtor1[4], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_dtor_w3_b_e5,
        "_ZN19CTaskComplexInWaterD0Ev") {
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runDtor(c, kDtor1[5], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_dtor_w3_b_e6,
        "_ZN26CTaskComplexOpenDriverDoorD0Ev",
        "_ZN26CTaskComplexOpenDriverDoorD1Ev",
        "_ZN26CTaskComplexOpenDriverDoorD2Ev") {
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runDtor(c, kDtor1[6], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_dtor_w3_b_e7,
        "_ZN28CTaskComplexEnterCarAsDriverD0Ev",
        "_ZN28CTaskComplexEnterCarAsDriverD1Ev",
        "_ZN28CTaskComplexEnterCarAsDriverD2Ev") {
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runDtor(c, kDtor1[7], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_dtor_w3_b_e8,
        "_ZN31CTaskComplexEnterAnyCarAsDriverD0Ev") {
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runDtor(c, kDtor1[8], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_dtor_w3_b_e9,
        "_ZN28CTaskUtilityLineUpPedWithCarD1Ev",
        "_ZN28CTaskUtilityLineUpPedWithCarD2Ev") {
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runDtor(c, kDtor1[9], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_dtor_w3_b_e10,
        "_ZN23CTaskSimpleDoHandSignalD0Ev") {
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runDtor(c, kDtor1[10], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_dtor_w3_b_e11,
        "_ZN23CTaskInteriorBeInOfficeD0Ev",
        "_ZN23CTaskInteriorBeInOfficeD1Ev",
        "_ZN23CTaskInteriorBeInOfficeD2Ev") {
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runDtor(c, kDtor1[11], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_dtor_w3_b_e12,
        "_ZN30CTaskComplexGetUpAndStandStillD0Ev") {
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runDtor(c, kDtor1[12], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_dtor_w3_b_e13,
        "_ZN16CTaskComplexJumpD0Ev",
        "_ZN16CTaskComplexJumpD1Ev",
        "_ZN16CTaskComplexJumpD2Ev") {
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runDtor(c, kDtor1[13], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_dtor_w3_b_e14,
        "_ZN23CTaskSimplePlayerOnFootD0Ev",
        "_ZN23CTaskSimplePlayerOnFootD1Ev",
        "_ZN23CTaskSimplePlayerOnFootD2Ev") {
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runDtor(c, kDtor1[14], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_dtor_w3_c_e0,
        "_ZN24CTaskComplexPartnerGreetD0Ev",
        "_ZN24CTaskComplexPartnerGreetD1Ev",
        "_ZN24CTaskComplexPartnerGreetD2Ev") {
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runDtor(c, kDtor2[0], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_dtor_w3_c_e1,
        "_ZN24CTaskComplexPartnerShoveD0Ev",
        "_ZN24CTaskComplexPartnerShoveD1Ev",
        "_ZN24CTaskComplexPartnerShoveD2Ev") {
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runDtor(c, kDtor2[1], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_dtor_w3_c_e2,
        "_ZN23CTaskComplexPartnerDealD0Ev",
        "_ZN23CTaskComplexPartnerDealD1Ev",
        "_ZN23CTaskComplexPartnerDealD2Ev") {
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runDtor(c, kDtor2[2], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_dtor_w3_c_e3,
        "_ZN23CTaskInteriorShopKeeperD0Ev",
        "_ZN23CTaskInteriorShopKeeperD1Ev",
        "_ZN23CTaskInteriorShopKeeperD2Ev") {
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runDtor(c, kDtor2[3], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_dtor_w3_c_e4,
        "_ZN20CTaskInteriorUseInfoD0Ev",
        "_ZN20CTaskInteriorUseInfoD1Ev",
        "_ZN20CTaskInteriorUseInfoD2Ev") {
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runDtor(c, kDtor2[4], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_dtor_w3_c_e5,
        "_ZN18CTaskSimpleGiveCPRD0Ev",
        "_ZN18CTaskSimpleGiveCPRD1Ev",
        "_ZN18CTaskSimpleGiveCPRD2Ev") {
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runDtor(c, kDtor2[5], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_dtor_w3_c_e6,
        "_ZN14CTaskSimpleDieD0Ev",
        "_ZN14CTaskSimpleDieD1Ev",
        "_ZN14CTaskSimpleDieD2Ev") {
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runDtor(c, kDtor2[6], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_dtor_w3_c_e7,
        "_ZN16CTaskSimpleGetUpD0Ev") {
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runDtor(c, kDtor2[7], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_dtor_w3_c_e8,
        "_ZN15CTaskSimpleLandD0Ev",
        "_ZN15CTaskSimpleLandD1Ev",
        "_ZN15CTaskSimpleLandD2Ev") {
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runDtor(c, kDtor2[8], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_dtor_w3_c_e9,
        "_ZN15CTaskSimpleFallD0Ev",
        "_ZN15CTaskSimpleFallD1Ev",
        "_ZN15CTaskSimpleFallD2Ev") {
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runDtor(c, kDtor2[9], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_dtor_w3_c_e10,
        "_ZN20CTaskSimpleShakeFistD0Ev") {
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runDtor(c, kDtor2[10], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_dtor_w3_c_e11,
        "_ZN22CTaskComplexBeInCoupleD0Ev",
        "_ZN22CTaskComplexBeInCoupleD1Ev",
        "_ZN22CTaskComplexBeInCoupleD2Ev") {
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runDtor(c, kDtor2[11], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_dtor_w3_c_e12,
        "_ZN27CTaskComplexGotoDoorAndOpenD0Ev",
        "_ZN27CTaskComplexGotoDoorAndOpenD1Ev",
        "_ZN27CTaskComplexGotoDoorAndOpenD2Ev") {
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runDtor(c, kDtor2[12], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_dtor_w3_c_e13,
        "_ZN22CTaskComplexPassObjectD0Ev",
        "_ZN22CTaskComplexPassObjectD1Ev",
        "_ZN22CTaskComplexPassObjectD2Ev") {
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runDtor(c, kDtor2[13], op, rp);
    op.restore();
    rp.restore();
}
DT_TEST(tasks, tasks_dtor_w3_c_e14,
        "_ZN22CTaskComplexWaitForPedD0Ev",
        "_ZN22CTaskComplexWaitForPedD1Ev",
        "_ZN22CTaskComplexWaitForPedD2Ev") {
    FakePool op, rp;
    if (!installTaskPools(c, op, rp)) return;
    runDtor(c, kDtor2[14], op, rp);
    op.restore();
    rp.restore();
}

DT_TEST(tasks, tasks_makeabortable_w3_a_e0,
        "_ZN36CTaskComplexWalkRoundBuildingAttempt13MakeAbortableEP4CPediPK6CEvent") {
    TimerSeed timer(c);
    runMa(c, kMa0[0]);
}
DT_TEST(tasks, tasks_makeabortable_w3_a_e1,
        "_ZN21CTaskComplexFleePoint13MakeAbortableEP4CPediPK6CEvent") {
    TimerSeed timer(c);
    runMa(c, kMa0[1]);
}
DT_TEST(tasks, tasks_makeabortable_w3_a_e2,
        "_ZN26CTaskComplexSmartFleePoint13MakeAbortableEP4CPediPK6CEvent") {
    TimerSeed timer(c);
    runMa(c, kMa0[2]);
}
DT_TEST(tasks, tasks_makeabortable_w3_a_e3,
        "_ZN29CTaskComplexProstituteSolicit13MakeAbortableEP4CPediPK6CEvent") {
    TimerSeed timer(c);
    runMa(c, kMa0[3]);
}
DT_TEST(tasks, tasks_makeabortable_w3_a_e4,
        "_ZN22CTaskComplexGangLeader13MakeAbortableEP4CPediPK6CEvent") {
    TimerSeed timer(c);
    runMa(c, kMa0[4]);
}
DT_TEST(tasks, tasks_makeabortable_w3_a_e5,
        "_ZN38CTaskComplexSitDownThenIdleThenStandUp13MakeAbortableEP4CPediPK6CEvent") {
    TimerSeed timer(c);
    runMa(c, kMa0[5]);
}
DT_TEST(tasks, tasks_makeabortable_w3_a_e6,
        "_ZN21CTaskSimpleStandStill13MakeAbortableEP4CPediPK6CEvent") {
    TimerSeed timer(c);
    runMa(c, kMa0[6]);
}
DT_TEST(tasks, tasks_makeabortable_w3_a_e7,
        "_ZN24CTaskComplexGangFollower13MakeAbortableEP4CPediPK6CEvent") {
    TimerSeed timer(c);
    runMa(c, kMa0[7]);
}
DT_TEST(tasks, tasks_makeabortable_w3_a_e8,
        "_ZN21CTaskSimplePickUpBike13MakeAbortableEP4CPediPK6CEvent") {
    TimerSeed timer(c);
    runMa(c, kMa0[8]);
}
DT_TEST(tasks, tasks_makeabortable_w3_a_e9,
        "_ZN25CTaskComplexReactToAttack13MakeAbortableEP4CPediPK6CEvent") {
    TimerSeed timer(c);
    runMa(c, kMa0[9]);
}
DT_TEST(tasks, tasks_makeabortable_w3_a_e10,
        "_ZN28CTaskSimpleCarWaitToSlowDown13MakeAbortableEP4CPediPK6CEvent") {
    TimerSeed timer(c);
    runMa(c, kMa0[10]);
}
DT_TEST(tasks, tasks_makeabortable_w3_a_e11,
        "_ZN22CTaskSimpleEvasiveStep13MakeAbortableEP4CPediPK6CEvent") {
    TimerSeed timer(c);
    runMa(c, kMa0[11]);
}
DT_TEST(tasks, tasks_makeabortable_w3_a_e12,
        "_ZN36CTaskComplexGoToCarDoorAndStandStill13MakeAbortableEP4CPediPK6CEvent") {
    TimerSeed timer(c);
    runMa(c, kMa0[12]);
}
DT_TEST(tasks, tasks_makeabortable_w3_a_e13,
        "_ZN27CTaskComplexFallAndStayDown13MakeAbortableEP4CPediPK6CEvent") {
    TimerSeed timer(c);
    runMa(c, kMa0[13]);
}
DT_TEST(tasks, tasks_makeabortable_w3_a_e14,
        "_ZN20CTaskSimpleShakeFist13MakeAbortableEP4CPediPK6CEvent") {
    TimerSeed timer(c);
    runMa(c, kMa0[14]);
}
DT_TEST(tasks, tasks_makeabortable_w3_a_e15,
        "_ZN22CTaskInteriorSitAtDesk13MakeAbortableEP4CPediPK6CEvent") {
    TimerSeed timer(c);
    runMa(c, kMa0[15]);
}
DT_TEST(tasks, tasks_makeabortable_w3_a_e16,
        "_ZN16CTaskSimpleClimb13MakeAbortableEP4CPediPK6CEvent") {
    TimerSeed timer(c);
    runMa(c, kMa0[16]);
}
DT_TEST(tasks, tasks_makeabortable_w3_a_e17,
        "_ZN18CTaskLeanOnVehicle13MakeAbortableEP4CPediPK6CEvent") {
    TimerSeed timer(c);
    runMa(c, kMa0[17]);
}
DT_TEST(tasks, tasks_makeabortable_w3_a_e18,
        "_ZN15CTaskSimpleLand13MakeAbortableEP4CPediPK6CEvent") {
    TimerSeed timer(c);
    runMa(c, kMa0[18]);
}
DT_TEST(tasks, tasks_makeabortable_w3_a_e19,
        "_ZN21CTaskInteriorLieInBed13MakeAbortableEP4CPediPK6CEvent") {
    TimerSeed timer(c);
    runMa(c, kMa0[19]);
}
DT_TEST(tasks, tasks_makeabortable_w3_b_e0,
        "_ZN27CTaskSimpleBeKickedOnGround13MakeAbortableEP4CPediPK6CEvent") {
    TimerSeed timer(c);
    runMa(c, kMa1[0]);
}
DT_TEST(tasks, tasks_makeabortable_w3_b_e1,
        "_ZN27CTaskSimpleBeHitWhileMoving13MakeAbortableEP4CPediPK6CEvent") {
    TimerSeed timer(c);
    runMa(c, kMa1[1]);
}
DT_TEST(tasks, tasks_makeabortable_w3_b_e2,
        "_ZN18CTaskSimpleHitHead13MakeAbortableEP4CPediPK6CEvent") {
    TimerSeed timer(c);
    runMa(c, kMa1[2]);
}
DT_TEST(tasks, tasks_makeabortable_w3_b_e3,
        "_ZN24CTaskComplexFallAndGetUp13MakeAbortableEP4CPediPK6CEvent") {
    TimerSeed timer(c);
    runMa(c, kMa1[3]);
}
DT_TEST(tasks, tasks_makeabortable_w3_b_e4,
        "_ZN30CTaskComplexKillPedOnFootArmed13MakeAbortableEP4CPediPK6CEvent") {
    TimerSeed timer(c);
    runMa(c, kMa1[4]);
}
DT_TEST(tasks, tasks_makeabortable_w3_b_e5,
        "_ZN20CTaskComplexSunbathe13MakeAbortableEP4CPediPK6CEvent") {
    TimerSeed timer(c);
    runMa(c, kMa1[5]);
}
DT_TEST(tasks, tasks_makeabortable_w3_b_e6,
        "_ZN18CTaskSimpleSitDown13MakeAbortableEP4CPediPK6CEvent") {
    TimerSeed timer(c);
    runMa(c, kMa1[6]);
}
DT_TEST(tasks, tasks_makeabortable_w3_b_e7,
        "_ZN18CTaskSimpleStandUp13MakeAbortableEP4CPediPK6CEvent") {
    TimerSeed timer(c);
    runMa(c, kMa1[7]);
}
DT_TEST(tasks, tasks_makeabortable_w3_b_e8,
        "_ZN16CTaskSimpleBeHit13MakeAbortableEP4CPediPK6CEvent") {
    TimerSeed timer(c);
    runMa(c, kMa1[8]);
}
DT_TEST(tasks, tasks_makeabortable_w3_b_e9,
        "_ZN28CTaskComplexUseScriptedBrain13MakeAbortableEP4CPediPK6CEvent") {
    TimerSeed timer(c);
    runMa(c, kMa1[9]);
}
DT_TEST(tasks, tasks_makeabortable_w3_b_e10,
        "_ZN16CTaskComplexJump13MakeAbortableEP4CPediPK6CEvent") {
    TimerSeed timer(c);
    runMa(c, kMa1[10]);
}
DT_TEST(tasks, tasks_makeabortable_w3_b_e11,
        "_ZN21CTaskSimpleCarJumpOut13MakeAbortableEP4CPediPK6CEvent") {
    TimerSeed timer(c);
    runMa(c, kMa1[11]);
}
DT_TEST(tasks, tasks_makeabortable_w3_b_e12,
        "_ZN18CTaskSimpleChoking13MakeAbortableEP4CPediPK6CEvent") {
    TimerSeed timer(c);
    runMa(c, kMa1[12]);
}
DT_TEST(tasks, tasks_makeabortable_w3_b_e13,
        "_ZN16CTaskSimpleInAir13MakeAbortableEP4CPediPK6CEvent") {
    TimerSeed timer(c);
    runMa(c, kMa1[13]);
}
DT_TEST(tasks, tasks_makeabortable_w3_b_e14,
        "_ZN22CTaskSimpleEvasiveDive13MakeAbortableEP4CPediPK6CEvent") {
    TimerSeed timer(c);
    runMa(c, kMa1[14]);
}
DT_TEST(tasks, tasks_makeabortable_w3_b_e15,
        "_ZN18CTaskSimpleGiveCPR13MakeAbortableEP4CPediPK6CEvent") {
    TimerSeed timer(c);
    runMa(c, kMa1[15]);
}
DT_TEST(tasks, tasks_makeabortable_w3_b_e16,
        "_ZN26CTaskSimpleThrowProjectile13MakeAbortableEP4CPediPK6CEvent") {
    TimerSeed timer(c);
    runMa(c, kMa1[16]);
}
DT_TEST(tasks, tasks_makeabortable_w3_b_e17,
        "_ZN22CTaskSimpleStealthKill13MakeAbortableEP4CPediPK6CEvent") {
    TimerSeed timer(c);
    runMa(c, kMa1[17]);
}

DT_TEST(tasks, tasks_serialize_w3_a,
        "_ZN23CTaskSimplePlayerOnFoot9SerializeEv",
        "_ZN29CTaskComplexWaitForDryWeather9SerializeEv",
        "_ZN43CTaskComplexUseClosestFreeScriptedAttractor9SerializeEv",
        "_ZN31CTaskComplexEnterAnyCarAsDriver9SerializeEv",
        "_ZN17CTaskSimpleUseAtm9SerializeEv",
        "_ZN21CTaskSimpleStandStill9SerializeEv",
        "_ZN18CTaskSimpleTurn1809SerializeEv",
        "_ZN18CTaskSimpleHitHead9SerializeEv",
        "_ZN30CTaskComplexGetUpAndStandStill9SerializeEv",
        "_ZN22CTaskSimpleOnEscalator9SerializeEv",
        "_ZN15CTaskSimpleLand9SerializeEv",
        "_ZN26CTaskComplexUseMobilePhone9SerializeEv",
        "_ZN42CTaskComplexDiveFromAttachedEntityAndGetUp9SerializeEv",
        "_ZN18CTaskSimpleHandsUp9SerializeEv",
        "_ZN27CTaskSimpleHailTaxiAndPause9SerializeEv",
        "_ZN19CTaskSimpleDetonate9SerializeEv",
        "_ZN20CTaskSimpleLookAbout9SerializeEv",
        "_ZN23CTaskComplexHitResponse9SerializeEv",
        "_ZN28CTaskComplexHitByGunResponse9SerializeEv",
        "_ZN16CTaskSimpleTired9SerializeEv",
        "_ZN21CTaskSimpleDuckToggle9SerializeEv",
        "_ZN31CTaskSimpleSetCharDecisionMaker9SerializeEv",
        "_ZN33CTaskSimpleDuckWhileShotsWhizzing9SerializeEv") {
    WorkBuf wo, wr;
    wo.init(c, true);
    wr.init(c, false);
    if (!wo.ok) { c.check(false, "work buffer globals"); return; }
    for (const auto& tc : kSer0) runSer(c, tc, wo, wr);
    wo.restore();
    wr.restore();
}
DT_TEST(tasks, tasks_serialize_w3_b,
        "_ZN16CTaskComplexJump9SerializeEv",
        "_ZN19CTaskSimpleDieInCar9SerializeEv",
        "_ZN16CTaskSimplePause9SerializeEv",
        "_ZN49CTaskComplexObserveTrafficLightsAndAchieveHeading9SerializeEv",
        "_ZN27CTaskComplexFallAndStayDown9SerializeEv",
        "_ZN30CTaskComplexPlayHandSignalAnim9SerializeEv",
        "_ZN24CTaskComplexInAirAndLand9SerializeEv",
        "_ZN42CTaskComplexCrossRoadLookAndAchieveHeading9SerializeEv",
        "_ZN15CTaskSimpleDead9SerializeEv",
        "_ZN14CTaskSimpleSay9SerializeEv",
        "_ZN17CTaskSimpleFacial9SerializeEv",
        "_ZN27CTaskComplexGangJoinRespond9SerializeEv",
        "_ZN38CTaskComplexSitDownThenIdleThenStandUp9SerializeEv",
        "_ZN18CTaskSimpleSitDown9SerializeEv",
        "_ZN18CTaskSimpleStandUp9SerializeEv",
        "_ZN24CTaskComplexFallAndGetUp9SerializeEv",
        "_ZN23CTaskComplexUseSequence9SerializeEv",
        "_ZN29CTaskSimpleSetStayInSamePlace9SerializeEv",
        "_ZN28CTaskComplexUseScriptedBrain9SerializeEv",
        "_ZN34CTaskSimpleSetKindaStayInSamePlace9SerializeEv",
        "_ZN23CTaskComplexLeaveAnyCar9SerializeEv",
        "_ZN18CTaskSimpleSitIdle9SerializeEv") {
    WorkBuf wo, wr;
    wo.init(c, true);
    wr.init(c, false);
    if (!wo.ok) { c.check(false, "work buffer globals"); return; }
    for (const auto& tc : kSer1) runSer(c, tc, wo, wr);
    wo.restore();
    wr.restore();
}
DT_TEST(tasks, tasks_anim_cb_w3_a,
        "_ZN16CTaskSimpleClimb17DeleteAnimClimbCBEP21CAnimBlendAssociationPv",
        "_ZN18CTaskSimpleSitDown19FinishAnimSitDownCBEP21CAnimBlendAssociationPv",
        "_ZN18CTaskSimpleStandUp19FinishAnimStandUpCBEP21CAnimBlendAssociationPv",
        "_ZN18CTaskSimpleTurn18019FinishAnimTurn180CBEP21CAnimBlendAssociationPv",
        "_ZN19CTaskSimpleCarAlign20FinishAnimCarAlignCBEP21CAnimBlendAssociationPv",
        "_ZN39CTaskSimpleCarOpenLockedDoorFromOutside40FinishAnimCarOpenLockedDoorFromOutsideCBEP21CAnimBlendAssociationPv",
        "_ZN21CTaskSimplePickUpBike22FinishAnimPickUpBikeCBEP21CAnimBlendAssociationPv",
        "_ZN30CTaskSimpleCarSlowBeDraggedOut31FinishAnimCarSlowBeDraggedOutCBEP21CAnimBlendAssociationPv",
        "_ZN22CTaskSimpleEvasiveDive23FinishAnimEvasiveDiveCBEP21CAnimBlendAssociationPv",
        "_ZN15CTaskSimpleFall16FinishAnimFallCBEP21CAnimBlendAssociationPv",
        "_ZN15CTaskSimpleAnim15FinishRunAnimCBEP21CAnimBlendAssociationPv",
        "_ZN27CTaskSimpleBeHitWhileMoving28FinishAnimBeHitWhileMovingCBEP21CAnimBlendAssociationPv",
        "_ZN18CTaskSimpleHitHead19FinishAnimHitHeadCBEP21CAnimBlendAssociationPv",
        "_ZN20CTaskSimpleCarGetOut21FinishAnimCarGetOutCBEP21CAnimBlendAssociationPv",
        "_ZN21CTaskSimpleCarJumpOut22FinishAnimCarJumpOutCBEP21CAnimBlendAssociationPv",
        "_ZN34CTaskSimpleCarCloseDoorFromOutside35FinishAnimCarCloseDoorFromOutsideCBEP21CAnimBlendAssociationPv",
        "_ZN20CTaskSimpleShakeFist21FinishAnimShakeFistCBEP21CAnimBlendAssociationPv",
        "_ZN18CTaskSimpleChoking17DeleteAnimChokeCBEP21CAnimBlendAssociationPv") {
    for (const auto& tc : kCb0) runCb(c, tc);
}
DT_TEST(tasks, tasks_anim_cb_w3_b,
        "_ZN22CTaskSimpleGangDriveBy23FinishAnimGangDriveByCBEP21CAnimBlendAssociationPv",
        "_ZN27CTaskSimpleBeKickedOnGround28FinishAnimBeKickedOnGroundCBEP21CAnimBlendAssociationPv",
        "_ZN16CTaskSimpleBeHit17FinishAnimBeHitCBEP21CAnimBlendAssociationPv",
        "_ZN15CTaskSimpleJump18FinishAnimLaunchCBEP21CAnimBlendAssociationPv",
        "_ZN20CTaskSimpleArrestPed21FinishAnimArrestPedCBEP21CAnimBlendAssociationPv",
        "_ZN16CTaskSimpleInAir17DeleteInAirAnimCBEP21CAnimBlendAssociationPv",
        "_ZN19CTaskSimpleCarGetIn20FinishAnimCarGetInCBEP21CAnimBlendAssociationPv",
        "_ZN21CTaskSimpleCarShuffle22FinishAnimCarShuffleCBEP21CAnimBlendAssociationPv",
        "_ZN22CTaskSimpleStealthKill23FinishAnimStealthKillCBEP21CAnimBlendAssociationPv",
        "_ZN26CTaskSimpleThrowProjectile27FinishAnimThrowProjectileCBEP21CAnimBlendAssociationPv",
        "_ZN21CTaskSimpleBikeJacked19FinishAnimBikeHitCBEP21CAnimBlendAssociationPv",
        "_ZN16CTaskSimpleGetUp17FinishAnimGetUpCBEP21CAnimBlendAssociationPv",
        "_ZN22CTaskSimpleEvasiveStep23FinishAnimEvasiveStepCBEP21CAnimBlendAssociationPv",
        "_ZN17CTaskSimpleUseGun15FinishGunAnimCBEP21CAnimBlendAssociationPv",
        "_ZN15CTaskSimpleLand16FinishAnimLandCBEP21CAnimBlendAssociationPv",
        "_ZN18CTaskLeanOnVehicle12FinishAnimCBEP21CAnimBlendAssociationPv",
        "_ZN16CTaskSimpleFight17FinishMeleeAnimCBEP21CAnimBlendAssociationPv") {
    for (const auto& tc : kCb1) runCb(c, tc);
}
DT_TEST(tasks, tasks_create_process_clean_w3,
        "_ZN27CTaskComplexFallAndStayDown17CreateNextSubTaskEP4CPed",
        "_ZN27CTaskComplexGoToPointAiming17CreateNextSubTaskEP4CPed",
        "_ZN25CTaskComplexReactToAttack17CreateNextSubTaskEP4CPed",
        "_ZN18CTaskComplexOnFire17CreateNextSubTaskEP4CPed",
        "_ZN33CTaskComplexGoToBoatSteeringWheel17CreateNextSubTaskEP4CPed",
        "_ZN26CTaskComplexUseWaterCannon17CreateNextSubTaskEP4CPed",
        "_ZN22CTaskComplexFleeEntity17CreateNextSubTaskEP4CPed",
        "_ZN24CTaskComplexUseAttractor14ControlSubTaskEP4CPed",
        "_ZN26CTaskComplexPresentIDToCop14ControlSubTaskEP4CPed",
        "_ZN21CTaskInteriorGoToInfo14ControlSubTaskEP4CPed",
        "_ZN20CTaskInteriorUseInfo14ControlSubTaskEP4CPed",
        "_ZN16CTaskSimplePause10ProcessPedEP4CPed",
        "_ZN33CTaskSimpleTogglePedThreatScanner10ProcessPedEP4CPed",
        "_ZN39CTaskSimpleSetCharIgnoreWeaponRangeFlag10ProcessPedEP4CPed",
        "_ZN29CTaskSimpleSetStayInSamePlace10ProcessPedEP4CPed",
        "_ZN34CTaskSimpleSetKindaStayInSamePlace10ProcessPedEP4CPed",
        "_ZN23CTaskSimpleWaitForPizza10ProcessPedEP4CPed",
        "_ZN21CTaskSimpleWaitForBus10ProcessPedEP4CPed",
        "_ZN34CTaskSimpleWaitUntilAreaCodesMatch10ProcessPedEP4CPed") {
    TimerSeed timer(c);
    for (int ti = 0; ti < 20; ++ti)
        if (ti != 11) runClean(c, kClean[ti]); // ReactToGun isolated
}
DT_TEST(tasks, tasks_react_gun_aimed_at,
        "_ZN29CTaskComplexReactToGunAimedAt14ControlSubTaskEP4CPed") {
    TimerSeed timer(c);
    runClean(c, kClean[11]);
}
