#include "VehiclePotentialCollisionScanner.h"

#include <cstddef>

// CVehiclePotentialCollisionScanner body; see
// VehiclePotentialCollisionScanner.h. External dependencies
// are declared with their original mangled names (TERAMATI
// via PLT/GOT relocations of the locked build). Fields are
// reached by raw offset because the canonical headers carry
// stand-ins that cannot be included together here:
//   CPed +0x08 placement position, +0x18 matrix pointer
//   (position at matrix+0x30, forward column at +0x20),
//   +0x538 m_pPedIntelligence, +0x58C CPedFlags word 2
//   byte (bit 3 bHasJustLeftCar; names/offsets from Ped.h).
//   CPedIntelligence +0x08 CTaskManager, +0xC8 CEventGroup,
//   +0x210 vehicle scanner (+0x180) m_pClosestEntity
//   (+0x90). CTaskSimpleGoTo +0x10 m_nMoveState, +0x14
//   m_vecTarget (TaskSimpleGoTo.h). CVehicle +0x738
//   m_vehicleType (Vehicle.h). CColModel +0x00 m_boxBound
//   m_vecMin, +0x0C m_vecMax (ColPrimitives.h).
// Bool-returning callees are declared returning uint8 so
// the original's bit-0-only tests (tbnz/tbz, TERAMATI) are
// reproduced exactly; real bool returns only yield 0/1.

// ---- external variables (original mangled names) ----
extern uint32 ext_timeMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");

// ---- external functions (original mangled names) ----
struct Vec3 {
    float x, y, z;
};
void* TaskManagerGetSimplestActiveTask(const void* taskManager)
    asm("_ZNK12CTaskManager21GetSimplestActiveTaskEv");
uint8 TaskIsGoToTask(const void* task)
    asm("_ZN5CTask10IsGoToTaskEPKS_");
void* EntityGetColModel(const void* entity)
    asm("_ZNK7CEntity11GetColModelEv");
// CVector::FromMultiply(CMatrix const&, CVector const&):
// this = matrix * v (translation included).
void VectorFromMultiply(Vec3* self, const void* matrix,
                        const Vec3& v)
    asm("_ZN7CVector12FromMultiplyERK7CMatrixRKS_");
uint8 GeometryLineOfSightClearPed(const CPed& ped,
                                  const Vec3& target,
                                  void* entity, float& dist)
    asm("_ZN20CPedGeometryAnalyser21GetIsLineOfSightClearERK4CPedRK7CVectorR7CEntityRf");
// Stack event (size 0x28, EventPotentialWalkIntoVehicle.h),
// constructed/destroyed exactly as the original calls them.
void EventWalkIntoVehicleCtor(void* self, void* vehicle,
                              int32 moveState)
    asm("_ZN30CEventPotentialWalkIntoVehicleC1EP8CVehiclei");
void EventWalkIntoVehicleDtor(void* self)
    asm("_ZN30CEventPotentialWalkIntoVehicleD1Ev");
void EventGroupAdd(void* group, void* event, bool persistent)
    asm("_ZN11CEventGroup3AddER6CEventb");

namespace {

template <typename T>
T& FieldAt(const void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(
        reinterpret_cast<uintptr_t>(base) + offset);
}

// CPlaceable::GetPosition inlined (TERAMATI): matrix
// position when a matrix exists, placement otherwise.
const Vec3& PositionOf(const void* entity) {
    const void* matrix = FieldAt<void* const>(entity, 0x18);
    const void* pos = matrix
                          ? static_cast<const uint8*>(matrix) + 0x30
                          : static_cast<const uint8*>(entity) + 0x8;
    return *static_cast<const Vec3*>(pos);
}

float Dot(const Vec3& a, const Vec3& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

} // namespace

const float CVehiclePotentialCollisionScanner::
    ms_fVehiclePotentialRunOverDistance = 4.0f; // 0x75D754
const float CVehiclePotentialCollisionScanner::
    ms_fVehicleThreatMultiplier = 2.0f; // 0x75D758
const float CVehiclePotentialCollisionScanner::
    ms_fMinAvoidSpeed = 0.05f; // 0x75D75C
const float CVehiclePotentialCollisionScanner::
    ms_fMinAvoidScaredSpeed = 0.3f; // 0x75D760
const float CVehiclePotentialCollisionScanner::
    ms_fSlowDiveDist = -0.5f; // 0x75D764
const float CVehiclePotentialCollisionScanner::
    ms_fFastDiveDist = 0.1f; // 0x75D768
const float CVehiclePotentialCollisionScanner::
    ms_fVehicleAvoidDistance = 5.0f; // 0x75D76C
const float CVehiclePotentialCollisionScanner::
    ms_fMinIntersectionLength = 0.5f; // 0x75D770
const int32 CVehiclePotentialCollisionScanner::ms_iPeriod =
    500; // 0x75D774

// 0x5B77E0. The statics above are folded into the body by
// the original compiler (period 500, avoid distance 5/10,
// threshold 0.5; TERAMATI). entities/count are never read
// (quirk TERAMATI).
void CVehiclePotentialCollisionScanner::
    ScanForVehiclePotentialCollisionEvents(const CPed& ped,
                                           CEntity**,
                                           int) {
    // CTaskTimer gate inlined (TERAMATI): start when
    // inactive, un-stop by restarting the start time, then
    // scan only once start + duration <= now (unsigned).
    if (!m_timer.m_bIsActive) {
        m_timer.m_bIsActive = 1;
        m_timer.m_iStartTime = static_cast<int32>(ext_timeMs);
        m_timer.m_iDuration = ms_iPeriod;
    }
    if (m_timer.m_bIsStopped) {
        m_timer.m_bIsStopped = 0;
        m_timer.m_iStartTime = static_cast<int32>(ext_timeMs);
    }
    const uint32 now = ext_timeMs;
    if (static_cast<uint32>(m_timer.m_iStartTime +
                            m_timer.m_iDuration) > now)
        return;
    m_timer.m_iStartTime = static_cast<int32>(now);
    m_timer.m_iDuration = ms_iPeriod;
    m_timer.m_bIsActive = 1;

    void* intelligence = FieldAt<void* const>(&ped, 0x538);
    void* taskManager =
        static_cast<uint8*>(intelligence) + 0x8;

    void* task = TaskManagerGetSimplestActiveTask(taskManager);
    if (!task)
        return;
    if ((TaskIsGoToTask(task) & 1) == 0)
        return;

    // Closest vehicle from the vehicle scanner, not from
    // the entities argument (quirk TERAMATI).
    void* vehicle = FieldAt<void* const>(intelligence, 0x210);
    if (!vehicle)
        return;

    const Vec3 pedPos = PositionOf(&ped);
    const Vec3 vehPos = PositionOf(vehicle);
    const void* colModel = EntityGetColModel(vehicle);
    // No null check on the vehicle matrix (quirk TERAMATI).
    const void* vehMatrix = FieldAt<void* const>(vehicle, 0x18);
    Vec3 boundMinWorld, boundMaxWorld;
    VectorFromMultiply(&boundMinWorld, vehMatrix,
                       FieldAt<const Vec3>(colModel, 0x0));
    VectorFromMultiply(&boundMaxWorld, vehMatrix,
                       FieldAt<const Vec3>(colModel, 0xC));

    // Forward column of the vehicle matrix (+0x20).
    const Vec3& forward = FieldAt<const Vec3>(vehMatrix, 0x20);
    const float pedAlong = Dot(forward, PositionOf(&ped));
    if (pedAlong - Dot(forward, boundMaxWorld) >=
        ms_fMinIntersectionLength)
        return;
    const Vec3 negForward{-forward.x, -forward.y, -forward.z};
    if (Dot(negForward, pedPos) -
            Dot(negForward, boundMinWorld) >=
        ms_fMinIntersectionLength)
        return;

    const float avoidDistance =
        FieldAt<int32>(vehicle, 0x738) == 6
            ? 2.0f * ms_fVehicleAvoidDistance
            : ms_fVehicleAvoidDistance;
    // bHasJustLeftCar skips the distance test (TERAMATI).
    if ((FieldAt<uint8>(&ped, 0x58C) & 0x8) == 0) {
        const float dx = pedPos.x - vehPos.x;
        const float dy = pedPos.y - vehPos.y;
        const float dz = pedPos.z - vehPos.z;
        if (dx * dx + dy * dy + dz * dz >=
            avoidDistance * avoidDistance)
            return;
    }

    const Vec3& target = FieldAt<const Vec3>(task, 0x14);
    float intersection = 0.0f;
    const uint8 clear = GeometryLineOfSightClearPed(
        ped, target, vehicle, intersection);
    if (intersection <= ms_fMinIntersectionLength)
        return;
    if (clear & 1)
        return;

    // Fetched and tested a second time (quirk TERAMATI);
    // move state defaults to 1.
    int32 moveState = 1;
    task = TaskManagerGetSimplestActiveTask(taskManager);
    if (task && (TaskIsGoToTask(task) & 1))
        moveState = FieldAt<int32>(task, 0x10);

    alignas(8) uint8 event[0x28];
    EventWalkIntoVehicleCtor(event, vehicle, moveState);
    EventGroupAdd(static_cast<uint8*>(intelligence) + 0xC8,
                  event, false);
    EventWalkIntoVehicleDtor(event);
}
