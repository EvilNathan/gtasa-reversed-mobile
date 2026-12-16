// Host tests for CVehiclePotentialCollisionScanner
// (reversed, NOT verified on device). Stubs for
// already-reversed symbols are weak (front, out-of-line) so
// real definitions win when linked. No libc/libm/std::
// new/delete/vtable/typeinfo stubs, no vptr asserts.
#undef NDEBUG
#include "../source/game/Peds/VehiclePotentialCollisionScanner.h"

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
static void* stubColModel = nullptr;
static int colModelCalls = 0;
static int fromMultiplyCalls = 0;
static uint8 stubClear = 0;
static float stubIntersection = 1.0f;
static int losCalls = 0;
static Vec3 lastLosTarget = {};
static void* lastLosEntity = nullptr;
static int eventCtorCalls = 0;
static void* lastEventVehicle = nullptr;
static int32 lastEventMoveState = -1;
static int eventAddCalls = 0;
static void* lastEventGroup = nullptr;
static bool lastEventPersistent = true;
static int eventDtorCalls = 0;

// ---- weak globals: defined by reversed TUs ----
extern "C" __attribute__((weak)) uint32 stubTimeMs
    asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 0;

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
extern "C" __attribute__((weak)) void*
stub_GetColModel(const void*)
    asm("_ZNK7CEntity11GetColModelEv");
extern "C" __attribute__((weak)) void*
stub_GetColModel(const void*) {
    colModelCalls++;
    return stubColModel;
}
// Real CVector::FromMultiply semantics (Vector.cpp).
extern "C" __attribute__((weak)) void
stub_FromMultiply(Vec3*, const void*, const Vec3&)
    asm("_ZN7CVector12FromMultiplyERK7CMatrixRKS_");
extern "C" __attribute__((weak)) void
stub_FromMultiply(Vec3* self, const void* matrix,
                  const Vec3& v) {
    fromMultiplyCalls++;
    const float* m = static_cast<const float*>(matrix);
    // Columns at +0x00/+0x10/+0x20, translation at +0x30.
    self->x = m[12] + m[0] * v.x + m[4] * v.y + m[8] * v.z;
    self->y = m[13] + m[1] * v.x + m[5] * v.y + m[9] * v.z;
    self->z = m[14] + m[2] * v.x + m[6] * v.y + m[10] * v.z;
}
extern "C" __attribute__((weak)) uint8
stub_LosPed(const void*, const Vec3&, void*, float&)
    asm("_ZN20CPedGeometryAnalyser21GetIsLineOfSightClearERK4CPedRK7CVectorR7CEntityRf");
extern "C" __attribute__((weak)) uint8
stub_LosPed(const void*, const Vec3& target, void* entity,
            float& dist) {
    losCalls++;
    lastLosTarget = target;
    lastLosEntity = entity;
    dist = stubIntersection;
    return stubClear;
}
extern "C" __attribute__((weak)) void stub_EventCtor(void*, void*,
                                                     int32)
    asm("_ZN30CEventPotentialWalkIntoVehicleC1EP8CVehiclei");
extern "C" __attribute__((weak)) void
stub_EventCtor(void*, void* vehicle, int32 moveState) {
    eventCtorCalls++;
    lastEventVehicle = vehicle;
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
    asm("_ZN30CEventPotentialWalkIntoVehicleD1Ev");
extern "C" __attribute__((weak)) void stub_EventDtor(void*) {
    eventDtorCalls++;
}

namespace {

// Fake ped/intelligence/task/vehicle storage at the raw
// offsets the implementation reads (see the .cpp header).
struct Fixture {
    alignas(8) uint8 ped[0x600] = {};
    alignas(8) uint8 intelligence[0x440] = {};
    alignas(8) uint8 task[0x28] = {};
    alignas(8) uint8 vehicle[0x740] = {};
    alignas(8) uint8 vehMatrix[0x50] = {};
    alignas(8) uint8 colModel[0x38] = {};
    CVehiclePotentialCollisionScanner scanner;

    template <typename T>
    void Put(uint8* base, std::size_t off, T value) {
        std::memcpy(base + off, &value, sizeof(T));
    }
    void PutVec(uint8* base, std::size_t off, Vec3 v) {
        std::memcpy(base + off, &v, sizeof(v));
    }

    Fixture() { Reset(); }

    // Happy path: expired timer, go-to task move state 2,
    // identity vehicle matrix at the origin (forward +z),
    // collision box z in [-1, 1], ped at the origin.
    void Reset() {
        std::memset(ped, 0, sizeof(ped));
        std::memset(intelligence, 0, sizeof(intelligence));
        std::memset(task, 0, sizeof(task));
        std::memset(vehicle, 0, sizeof(vehicle));
        std::memset(vehMatrix, 0, sizeof(vehMatrix));
        std::memset(colModel, 0, sizeof(colModel));
        PutVec(ped, 0x8, {0.0f, 0.0f, 0.0f});
        void* intel = intelligence;
        Put(ped, 0x538, intel);
        void* veh = vehicle;
        Put(intelligence, 0x210, veh); // closest vehicle
        Put<int32>(task, 0x10, 2);
        PutVec(task, 0x14, {0.0f, 20.0f, 0.0f});
        void* mat = vehMatrix;
        Put(vehicle, 0x18, mat);
        Put<int32>(vehicle, 0x738, 0); // vehicle type
        // Identity basis: xx, yy, zz.
        Put<float>(vehMatrix, 0x00, 1.0f);
        Put<float>(vehMatrix, 0x14, 1.0f);
        Put<float>(vehMatrix, 0x28, 1.0f);
        PutVec(colModel, 0x0, {-1.0f, -1.0f, -1.0f});
        PutVec(colModel, 0xC, {1.0f, 1.0f, 1.0f});
        stubColModel = colModel;

        std::memset(&scanner, 0, sizeof(scanner));
        scanner.m_timer.m_iStartTime = 0;
        scanner.m_timer.m_iDuration = 500;
        scanner.m_timer.m_bIsActive = 1;
        stubTimeMs = 1000;

        stubTask[0] = stubTask[1] = task;
        stubGoTo[0] = stubGoTo[1] = 1;
        taskCalls = goToCalls = 0;
        colModelCalls = fromMultiplyCalls = 0;
        stubClear = 0;
        stubIntersection = 1.0f;
        losCalls = 0;
        lastLosTarget = {};
        lastLosEntity = nullptr;
        eventCtorCalls = eventAddCalls = eventDtorCalls = 0;
        lastEventVehicle = nullptr;
        lastEventMoveState = -1;
        lastEventGroup = nullptr;
        lastEventPersistent = true;
    }

    // entities/count are ignored by the original (quirk).
    void Run() {
        scanner.ScanForVehiclePotentialCollisionEvents(
            *reinterpret_cast<const CPed*>(ped), nullptr, 0);
    }
};

} // namespace

int main() {
    CHECK(sizeof(CVehiclePotentialCollisionScanner) == 0xC);
    CHECK(CVehiclePotentialCollisionScanner::
              ms_fVehiclePotentialRunOverDistance == 4.0f);
    CHECK(CVehiclePotentialCollisionScanner::
              ms_fVehicleThreatMultiplier == 2.0f);
    CHECK(CVehiclePotentialCollisionScanner::ms_fMinAvoidSpeed ==
          0.05f);
    CHECK(CVehiclePotentialCollisionScanner::
              ms_fMinAvoidScaredSpeed == 0.3f);
    CHECK(CVehiclePotentialCollisionScanner::ms_fSlowDiveDist ==
          -0.5f);
    CHECK(CVehiclePotentialCollisionScanner::ms_fFastDiveDist ==
          0.1f);
    CHECK(CVehiclePotentialCollisionScanner::
              ms_fVehicleAvoidDistance == 5.0f);
    CHECK(CVehiclePotentialCollisionScanner::
              ms_fMinIntersectionLength == 0.5f);
    CHECK(CVehiclePotentialCollisionScanner::ms_iPeriod == 500);

    Fixture f;

    // Happy path: event queued once, move state 2, group at
    // intelligence+0xC8, not persistent, dtor runs.
    f.Reset();
    f.Run();
    CHECK(taskCalls == 2 && goToCalls == 2);
    CHECK(colModelCalls == 1 && fromMultiplyCalls == 2);
    CHECK(losCalls == 1 && lastLosEntity == f.vehicle);
    CHECK(lastLosTarget.y == 20.0f);
    CHECK(eventCtorCalls == 1 && eventAddCalls == 1 &&
          eventDtorCalls == 1);
    CHECK(lastEventVehicle == f.vehicle);
    CHECK(lastEventMoveState == 2);
    CHECK(lastEventGroup == f.intelligence + 0xC8);
    CHECK(lastEventPersistent == false);
    CHECK(f.scanner.m_timer.m_iStartTime == 1000);
    CHECK(f.scanner.m_timer.m_iDuration == 500);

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
    CHECK(taskCalls == 1 && goToCalls == 0);
    CHECK(f.scanner.m_timer.m_iStartTime == 1001);
    CHECK(eventCtorCalls == 0);

    // Stopped timer: un-stopped by restarting start, no scan.
    f.Reset();
    f.scanner.m_timer.m_bIsStopped = 1;
    f.Run();
    CHECK(f.scanner.m_timer.m_bIsStopped == 0);
    CHECK(f.scanner.m_timer.m_iStartTime == 1000);
    CHECK(taskCalls == 0);

    // Non-go-to task returns; IsGoToTask bit-0 only
    // (2 = not go-to, 3 = go-to).
    f.Reset();
    stubGoTo[0] = 2;
    f.Run();
    CHECK(taskCalls == 1 && colModelCalls == 0);
    f.Reset();
    stubGoTo[0] = stubGoTo[1] = 3;
    f.Run();
    CHECK(eventCtorCalls == 1);

    // No closest vehicle: return before GetColModel, even
    // though a bogus entities array is passed (ignored).
    f.Reset();
    f.Put<void*>(f.intelligence, 0x210, nullptr);
    f.scanner.ScanForVehiclePotentialCollisionEvents(
        *reinterpret_cast<const CPed*>(f.ped),
        reinterpret_cast<CEntity**>(f.vehicle), -1);
    CHECK(colModelCalls == 0 && eventCtorCalls == 0);

    // Projection beyond either box end + 0.5 returns;
    // exactly at the extension boundary also returns.
    f.Reset();
    f.PutVec(f.ped, 0x8, {0.0f, 0.0f, 1.5f});
    f.Run();
    CHECK(losCalls == 0 && eventCtorCalls == 0);
    f.Reset();
    f.PutVec(f.ped, 0x8, {0.0f, 0.0f, -1.5f});
    f.Run();
    CHECK(losCalls == 0 && eventCtorCalls == 0);
    f.Reset();
    f.PutVec(f.ped, 0x8, {0.0f, 0.0f, 1.25f});
    f.Run();
    CHECK(eventCtorCalls == 1);

    // Distance: 6 units sideways fails at avoid distance 5,
    // passes for vehicle type 6 (10) and when the ped has
    // just left a car (flag word 2 bit 3).
    f.Reset();
    f.PutVec(f.ped, 0x8, {6.0f, 0.0f, 0.0f});
    f.Run();
    CHECK(losCalls == 0 && eventCtorCalls == 0);
    f.Reset();
    f.PutVec(f.ped, 0x8, {6.0f, 0.0f, 0.0f});
    f.Put<int32>(f.vehicle, 0x738, 6);
    f.Run();
    CHECK(eventCtorCalls == 1);
    f.Reset();
    f.PutVec(f.ped, 0x8, {6.0f, 0.0f, 0.0f});
    f.ped[0x58C] = 0x8; // bHasJustLeftCar
    f.Run();
    CHECK(eventCtorCalls == 1);

    // LOS: intersection at/below 0.5 or a clear line of
    // sight returns; clear bit-0 only (2 = blocked).
    f.Reset();
    stubIntersection = 0.5f;
    f.Run();
    CHECK(losCalls == 1 && eventCtorCalls == 0);
    f.Reset();
    stubClear = 1;
    f.Run();
    CHECK(eventCtorCalls == 0);
    f.Reset();
    stubClear = 2;
    f.Run();
    CHECK(eventCtorCalls == 1);

    // Second fetch null / not go-to: move state defaults
    // to 1, event still queued.
    f.Reset();
    stubTask[1] = nullptr;
    f.Run();
    CHECK(eventCtorCalls == 1 && lastEventMoveState == 1);
    f.Reset();
    stubGoTo[1] = 0;
    f.Run();
    CHECK(eventCtorCalls == 1 && lastEventMoveState == 1);

    if (failures == 0)
        std::printf("all vehicle potential collision scanner "
                    "tests passed\n");
    return failures ? 1 : 0;
}
