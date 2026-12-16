// Host tests for CObjectPotentialCollisionScanner
// (reversed, NOT verified on device). Stubs for
// already-reversed symbols are weak (front, out-of-line) so
// real definitions win when linked. The scanner vtables
// are referenced weakly by the implementation and never
// stubbed or asserted. No libc/libm/std::/new/delete/
// vtable/typeinfo stubs.
#undef NDEBUG
#include "../source/game/Peds/ObjectPotentialCollisionScanner.h"

#include <cstdint>
#include <cstdio>
#include <cstring>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)

struct Vec3 {
    float x, y, z;
};

// ---- controllable stub state ----
static void* stubTask[2] = {};
static uint8 stubGoTo[2] = {1, 1};
static int taskCalls = 0;
static int goToCalls = 0;
static uint8 stubIsPlayer = 0;
static int isPlayerCalls = 0;
static uint8 stubAlive = 1;
static int aliveCalls = 0;
static void* stubClosest = nullptr;
static void* stubSlotEntity = nullptr;
static int scanCalls = 0;
static int32 lastScanType = -1;
static bool scanInitOk = false;
static int cleanUpCalls = 0;
static void* lastCleaned[4] = {};
static Vec3 stubCentre = {0.0f, 0.0f, 0.0f};
static int boundCentreCalls = 0;
static uint8 stubClearPed = 0;
static float stubIntersection = 1.0f;
static int losPedCalls = 0;
static Vec3 lastLosTarget = {};
static uint8 stubClearVec = 0;
static int losVecCalls = 0;
static Vec3 lastLosStart = {};
static int eventCtorCalls = 0;
static void* lastEventObject = nullptr;
static int32 lastEventMoveState = -1;
static int eventAddCalls = 0;
static void* lastEventGroup = nullptr;
static bool lastEventPersistent = true;
static int eventDtorCalls = 0;

// ---- weak globals: defined by reversed TUs ----
extern "C" __attribute__((weak)) uint32 stubTimeMs
    asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 0;
extern "C" __attribute__((weak)) void* stubModelInfoPtrs[20000]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE") = {};

// ---- weak stubs: already-reversed symbols ----
extern "C" __attribute__((weak)) void*
stub_GetSimplestActiveTask(const void*)
    asm("_ZNK12CTaskManager21GetSimplestActiveTaskEv");
extern "C" __attribute__((weak)) void*
stub_GetSimplestActiveTask(const void*) {
    return stubTask[taskCalls++ & 1];
}
extern "C" __attribute__((weak)) uint8 stub_IsGoToTask(const void*)
    asm("_ZN5CTask10IsGoToTaskEPKS_");
extern "C" __attribute__((weak)) uint8
stub_IsGoToTask(const void*) {
    return stubGoTo[goToCalls++ & 1];
}
extern "C" __attribute__((weak)) uint8 stub_IsPlayer(const void*)
    asm("_ZNK4CPed8IsPlayerEv");
extern "C" __attribute__((weak)) uint8 stub_IsPlayer(const void*) {
    isPlayerCalls++;
    return stubIsPlayer;
}
extern "C" __attribute__((weak)) uint8 stub_IsAlive(const void*)
    asm("_ZNK4CPed7IsAliveEv");
extern "C" __attribute__((weak)) uint8 stub_IsAlive(const void*) {
    aliveCalls++;
    return stubAlive;
}
extern "C" __attribute__((weak)) void stub_ScanEntities(void*, int32,
                                                        const void*)
    asm("_ZN14CEntityScanner22ScanForEntitiesInRangeEiRK4CPed");
extern "C" __attribute__((weak)) void
stub_ScanEntities(void* scanner, int32 scanType, const void*) {
    scanCalls++;
    lastScanType = scanType;
    uint8* bytes = static_cast<uint8*>(scanner);
    int32 count = -1, period = -1;
    std::memcpy(&count, bytes + 0x8, 4);
    std::memcpy(&period, bytes + 0xC, 4);
    scanInitOk = count == 0 && period == 16;
    for (int i = 0; i < 16; i++) {
        void* slot = nullptr;
        std::memcpy(&slot, bytes + 0x10 + i * 8, 8);
        if (slot)
            scanInitOk = false;
    }
    std::memcpy(bytes + 0x10, &stubSlotEntity, 8);
    std::memcpy(bytes + 0x90, &stubClosest, 8);
}
extern "C" __attribute__((weak)) void stub_CleanUp(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
extern "C" __attribute__((weak)) void stub_CleanUp(void* entity,
                                                   void** ref) {
    if (cleanUpCalls < 4)
        lastCleaned[cleanUpCalls] = entity;
    cleanUpCalls++;
    CHECK(ref && *ref == entity);
}
extern "C" __attribute__((weak)) Vec3 stub_GetBoundCentre(const void*)
    asm("_ZNK7CEntity14GetBoundCentreEv");
extern "C" __attribute__((weak)) Vec3
stub_GetBoundCentre(const void*) {
    boundCentreCalls++;
    return stubCentre;
}
extern "C" __attribute__((weak)) uint8
stub_LosPed(const void*, const Vec3&, void*, float&)
    asm("_ZN20CPedGeometryAnalyser21GetIsLineOfSightClearERK4CPedRK7CVectorR7CEntityRf");
extern "C" __attribute__((weak)) uint8
stub_LosPed(const void*, const Vec3& target, void*, float& dist) {
    losPedCalls++;
    lastLosTarget = target;
    dist = stubIntersection;
    return stubClearPed;
}
extern "C" __attribute__((weak)) uint8
stub_LosVec(const Vec3&, const Vec3&, void*)
    asm("_ZN20CPedGeometryAnalyser21GetIsLineOfSightClearERK7CVectorS2_R7CEntity");
extern "C" __attribute__((weak)) uint8
stub_LosVec(const Vec3& start, const Vec3&, void*) {
    losVecCalls++;
    lastLosStart = start;
    return stubClearVec;
}
extern "C" __attribute__((weak)) void stub_EventCtor(void*, void*,
                                                     int32)
    asm("_ZN29CEventPotentialWalkIntoObjectC1EP7CObjecti");
extern "C" __attribute__((weak)) void
stub_EventCtor(void*, void* object, int32 moveState) {
    eventCtorCalls++;
    lastEventObject = object;
    lastEventMoveState = moveState;
}
extern "C" __attribute__((weak)) void stub_EventAdd(void*, void*, bool)
    asm("_ZN11CEventGroup3AddER6CEventb");
extern "C" __attribute__((weak)) void
stub_EventAdd(void* group, void*, bool persistent) {
    eventAddCalls++;
    lastEventGroup = group;
    lastEventPersistent = persistent;
}
extern "C" __attribute__((weak)) void stub_EventDtor(void*)
    asm("_ZN29CEventPotentialWalkIntoObjectD1Ev");
extern "C" __attribute__((weak)) void stub_EventDtor(void*) {
    eventDtorCalls++;
}

namespace {

// Fake ped/intelligence/task/object storage at the raw
// offsets the implementation reads (see the .cpp header).
struct Fixture {
    alignas(8) uint8 ped[0x718] = {};
    alignas(8) uint8 intelligence[0x440] = {};
    alignas(8) uint8 task[0x28] = {};
    alignas(8) uint8 object[0x1B0] = {};
    alignas(8) uint8 slotEntity[0x60] = {};
    alignas(8) uint8 modelInfo[0x38] = {};
    alignas(8) uint8 colModel[0x38] = {};
    CObjectPotentialCollisionScanner scanner;

    template <typename T>
    void Put(uint8* base, std::size_t off, T value) {
        std::memcpy(base + off, &value, sizeof(T));
    }
    void PutVec(uint8* base, std::size_t off, Vec3 v) {
        std::memcpy(base + off, &v, sizeof(v));
    }

    Fixture() { Reset(); }

    // Happy path: expired timer, go-to task move state 2,
    // closest object 3 units away blocking the LOS.
    void Reset() {
        std::memset(ped, 0, sizeof(ped));
        std::memset(intelligence, 0, sizeof(intelligence));
        std::memset(task, 0, sizeof(task));
        std::memset(object, 0, sizeof(object));
        PutVec(ped, 0x8, {0.0f, 0.0f, 10.0f});
        void* intel = intelligence;
        Put(ped, 0x538, intel);
        Put<int32>(task, 0x10, 2);
        PutVec(task, 0x14, {20.0f, 0.0f, 10.0f});
        PutVec(object, 0x8, {3.0f, 0.0f, 10.0f});
        object[0x28] = 1; // bUsesCollision
        Put<uint16>(object, 0x1A4, 0x2); // neither pickup nor shattered
        Put<int16>(object, 0x32, 7);
        void* col = colModel;
        Put(modelInfo, 0x30, col);
        Put<float>(colModel, 0x24, 2.0f); // sphere radius
        stubModelInfoPtrs[7] = modelInfo;

        std::memset(&scanner, 0, sizeof(scanner));
        scanner.m_timer.m_iStartTime = 0;
        scanner.m_timer.m_iDuration = 500;
        scanner.m_timer.m_bIsActive = 1;
        stubTimeMs = 1000;

        stubTask[0] = stubTask[1] = task;
        stubGoTo[0] = stubGoTo[1] = 1;
        taskCalls = goToCalls = 0;
        stubIsPlayer = 0;
        isPlayerCalls = 0;
        stubAlive = 1;
        aliveCalls = 0;
        stubClosest = object;
        stubSlotEntity = slotEntity;
        scanCalls = 0;
        lastScanType = -1;
        scanInitOk = false;
        cleanUpCalls = 0;
        stubCentre = {3.0f, 0.0f, 10.0f};
        boundCentreCalls = 0;
        stubClearPed = 0;
        stubIntersection = 1.0f;
        losPedCalls = 0;
        stubClearVec = 0;
        losVecCalls = 0;
        eventCtorCalls = eventAddCalls = eventDtorCalls = 0;
        lastEventObject = nullptr;
        lastEventMoveState = -1;
        lastEventGroup = nullptr;
        lastEventPersistent = true;
    }

    void Run() {
        scanner.ScanForObjectPotentialCollisionEvents(
            *reinterpret_cast<const CPed*>(ped));
    }
};

} // namespace

int main() {
    CHECK(sizeof(CObjectPotentialCollisionScanner) == 0xC);
    CHECK(CObjectPotentialCollisionScanner::
              ms_fObjectAvoidDistance == 7.5f);
    CHECK(CObjectPotentialCollisionScanner::
              ms_fMinIntersectionLength == 0.5f);
    CHECK(CObjectPotentialCollisionScanner::ms_iPeriod == 500);

    Fixture f;

    // Fresh timer: started, no scan this call (quirk).
    f.Reset();
    std::memset(&f.scanner, 0, sizeof(f.scanner));
    f.Run();
    CHECK(f.scanner.m_timer.m_bIsActive == 1);
    CHECK(f.scanner.m_timer.m_iStartTime == 1000);
    CHECK(f.scanner.m_timer.m_iDuration == 500);
    CHECK(taskCalls == 0);

    // Not yet expired, then expiry at equality.
    f.Reset();
    f.scanner.m_timer.m_iStartTime = 501;
    f.Run();
    CHECK(taskCalls == 0);
    stubTimeMs = 1001;
    stubTask[0] = nullptr;
    f.Run();
    CHECK(taskCalls == 1);
    CHECK(isPlayerCalls == 1); // called even with no task
    CHECK(f.scanner.m_timer.m_iStartTime == 1001);
    CHECK(scanCalls == 0);

    // Stopped timer: un-stopped by restarting start, no scan.
    f.Reset();
    f.scanner.m_timer.m_bIsStopped = 1;
    f.Run();
    CHECK(f.scanner.m_timer.m_bIsStopped == 0);
    CHECK(f.scanner.m_timer.m_iStartTime == 1000);
    CHECK(taskCalls == 0);

    // Non-go-to task and go-to move state 1 both return
    // before the second fetch.
    f.Reset();
    stubGoTo[0] = 0;
    f.Run();
    CHECK(taskCalls == 1 && scanCalls == 0);
    f.Reset();
    f.Put<int32>(f.task, 0x10, 1);
    f.Run();
    CHECK(taskCalls == 1 && scanCalls == 0);

    // Player returns; IsPlayer bit-0 only (2 = not player).
    f.Reset();
    stubIsPlayer = 1;
    f.Run();
    CHECK(taskCalls == 1 && scanCalls == 0);

    // Second fetch null / not go-to.
    f.Reset();
    stubTask[1] = nullptr;
    f.Run();
    CHECK(taskCalls == 2 && scanCalls == 0);
    f.Reset();
    stubGoTo[1] = 0;
    f.Run();
    CHECK(goToCalls == 2 && scanCalls == 0);

    // In-vehicle gate: vehicle + flag skips even IsAlive.
    f.Reset();
    void* vehicle = f.slotEntity;
    f.Put(f.ped, 0x708, vehicle);
    f.ped[0x585] = 1;
    f.Run();
    CHECK(aliveCalls == 0 && scanCalls == 0);
    // Dead (bit-0 only): alive 2 counts as dead.
    f.Reset();
    stubAlive = 2;
    f.Run();
    CHECK(scanCalls == 0);

    // No closest object: slot entity still cleaned up.
    f.Reset();
    stubClosest = nullptr;
    f.Run();
    CHECK(scanCalls == 1 && lastScanType == 2 && scanInitOk);
    CHECK(cleanUpCalls == 1 && lastCleaned[0] == f.slotEntity);
    CHECK(eventAddCalls == 0);

    // Pickup / shattered / no-collision objects rejected.
    const uint16 badFlags[2] = {0x1, 0x400};
    for (uint16 flags : badFlags) {
        f.Reset();
        f.Put<uint16>(f.object, 0x1A4, flags);
        f.Run();
        CHECK(boundCentreCalls == 0 && eventAddCalls == 0);
    }
    f.Reset();
    f.object[0x28] = 0;
    f.Run();
    CHECK(boundCentreCalls == 0 && eventAddCalls == 0);

    // Distance at exactly the avoid distance rejected.
    f.Reset();
    f.PutVec(f.object, 0x8, {7.5f, 0.0f, 10.0f});
    f.Run();
    CHECK(boundCentreCalls == 0 && eventAddCalls == 0);

    // Height band: ped z +/- 1 against centre z +/- radius.
    f.Reset();
    stubCentre.z = 6.9f; // 10-1 > 6.9+2
    f.Run();
    CHECK(losPedCalls == 0 && eventAddCalls == 0);
    f.Reset();
    stubCentre.z = 13.1f; // 10+1 < 13.1-2
    f.Run();
    CHECK(losPedCalls == 0 && eventAddCalls == 0);

    // Intersection at threshold, and clear LOS, rejected.
    f.Reset();
    stubIntersection = 0.5f;
    f.Run();
    CHECK(losPedCalls == 1 && losVecCalls == 0);
    CHECK(eventAddCalls == 0);
    f.Reset();
    stubClearPed = 1;
    f.Run();
    CHECK(losVecCalls == 0 && eventAddCalls == 0);

    // Second LOS clear: no event. Start is ped pos z-0.75.
    f.Reset();
    stubClearVec = 1;
    f.Run();
    CHECK(losVecCalls == 1 && eventAddCalls == 0);
    CHECK(lastLosStart.z == 9.25f);
    CHECK(lastLosTarget.x == 20.0f);

    // Happy path (IsPlayer/IsGoTo/LOS bit-0 only: 2 passes
    // as false, vehicle without flag does not skip).
    f.Reset();
    stubIsPlayer = 2;
    stubGoTo[0] = stubGoTo[1] = 3;
    stubClearPed = 2;
    f.Put(f.ped, 0x708, vehicle);
    f.Run();
    CHECK(scanCalls == 1 && scanInitOk);
    CHECK(eventCtorCalls == 1 && eventAddCalls == 1);
    CHECK(eventDtorCalls == 1);
    CHECK(lastEventObject == f.object);
    CHECK(lastEventMoveState == 2);
    CHECK(lastEventGroup == f.intelligence + 0xC8);
    CHECK(lastEventPersistent == false);
    CHECK(cleanUpCalls == 2);
    CHECK(lastCleaned[0] == f.slotEntity);
    CHECK(lastCleaned[1] == f.object);
    CHECK(f.scanner.m_timer.m_iStartTime == 1000);

    if (failures == 0)
        std::printf("test_object_potential_collision_scanner: "
                    "all checks passed\n");
    return failures == 0 ? 0 : 1;
}
