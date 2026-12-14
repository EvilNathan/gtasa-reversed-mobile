#include "TaskComplexGoToCarDoorAndStandStill.h"

#include <cmath>
#include <cstdlib>
#include <cstring>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Entity position:
// +0x08, or matrix (+0x18) + 0x30 when a matrix is present.
// Vehicle: +0x5A0 driver, +0x5A8 passenger array. Ped:
// +0x54C state int, +0x584/+0x58C flag qwords, +0x587 flag
// byte (bit 5 tested on a passenger), +0x720 ped type int
// (field names INFERENSI from other reversed classes).
// Go-to-point subtask fields written by ControlSubTask:
// +0x14 target vector, +0x20 radius, +0x24 flag byte
// (masked with 0xD0, bit 5 set), +0x1C is both target z and
// the height compared in CreateNextSubTask.

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
bool ExtIsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
bool ExtIsPathBlocked(const void* ped, void* vehicle,
                      const CVector& target)
    asm("_ZN13CCarEnterExit42IsPathToDoorBlockedByVehicle"
        "CollisionModelERK4CPedR8CVehicleRK7CVector");
bool ExtGetNearestCarDoor(const void* ped, const void* vehicle,
                          CVector& target, int32& door)
    asm("_ZN13CCarEnterExit17GetNearestCarDoorERK4CPedRK8CVehicle"
        "R7CVectorRi");
bool ExtGetNearestCarPassengerDoor(const void* ped,
                                   const void* vehicle,
                                   CVector& target, int32& door,
                                   bool a, bool b, bool c)
    asm("_ZN13CCarEnterExit26GetNearestCarPassengerDoorERK4CPed"
        "RK8CVehicleR7CVectorRibbb");
int32 ExtComputePassengerIndex(const void* vehicle, int32 door)
    asm("_ZN13CCarEnterExit32ComputePassengerIndexFromCarDoor"
        "ERK8CVehiclei");
void ExtGoToPointCtor(void* self, int32 moveState,
                      const CVector& target, float radius,
                      bool a, bool b)
    asm("_ZN20CTaskSimpleGoToPointC1EiRK7CVectorfbb");
void ExtStandStillCtor(void* self, int32 time, bool a, bool b,
                       float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void ExtFollowPointRouteCtor(void* self, int32 moveState,
                             const CPointRoute& route, int32 a,
                             int32 b, float radius, float slow,
                             bool c, bool d, bool e)
    asm("_ZN28CTaskComplexFollowPointRouteC1EiRK11CPointRoute"
        "iiffbbb");
void ExtGoToPointNearDoorCtor(void* self, void* vehicle,
                              int32 door,
                              const CVector& target,
                              int32 moveState)
    asm("_ZN48CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUse"
        "C1EP8CVehicleiRK7CVectori");
int32 ExtHitSideVec(const CVector& vec, void* entity)
    asm("_ZN20CPedGeometryAnalyser20ComputeEntityHitSide"
        "ERK7CVectorR7CEntity");
void ExtBoundingBoxPlanes(float z, void* entity, CVector* dirs,
                          float* planes)
    asm("_ZN20CPedGeometryAnalyser30ComputeEntityBoundingBox"
        "PlanesEfR7CEntityP7CVectorPf");
int32 ExtRouteRoundBoundingBox(const void* ped,
                               const CVector& from, void* entity,
                               const CVector& to,
                               CPointRoute& route, int32 mode)
    asm("_ZN20CPedGeometryAnalyser34ComputeRouteRoundEntity"
        "BoundingBoxERK4CPedRK7CVectorR7CEntityS5_R11CPointRoute"
        "i");
void* ExtGetVehicle(int32 ref) asm("_ZN6CPools10GetVehicleEi");
int32 ExtGetVehicleRef(void* vehicle)
    asm("_Z18GettPoolVehicleRefP8CVehicle");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
extern int32 timeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern const float followTargetRadius
    asm("_ZN28CTaskComplexFollowPointRoute16ms_fTargetRadiusE");
extern const float followSlowDownDistance
    asm("_ZN28CTaskComplexFollowPointRoute20ms_fSlowDownDistance"
        "E");

// Weak vtable references for the inline-constructed
// subtasks, so host tests link with these null instead of
// stubbing vtables (pattern from the other task classes).
extern char vtPause[] asm("_ZTV16CTaskSimplePause")
    __attribute__((weak));
extern char vtWaitForDoor[]
    asm("_ZTV37CTaskSimpleCarWaitForDoorNotToBeInUse")
    __attribute__((weak));
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}
template <typename T>
const T& At(const void* base, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + off);
}

const CVector& EntityPos(const void* entity) {
    void* matrix = At<void*>(entity, 0x18);
    const uint8* base = matrix
        ? static_cast<const uint8*>(matrix) + 0x30
        : reinterpret_cast<const uint8*>(entity) + 0x8;
    return *reinterpret_cast<const CVector*>(base);
}

float DistSq(const CVector& a, const CVector& b) {
    const float dx = a.x - b.x;
    const float dy = a.y - b.y;
    const float dz = a.z - b.z;
    return dx * dx + dy * dy + dz * dz;
}

// Raw virtual call by vtable slot (event type, slot 2).
template <typename R, typename... Args>
R CallSlot(const void* obj, int slot, Args... args) {
    using Fn = R (*)(const void*, Args...);
    void* const* vtable = At<void* const*>(obj, 0);
    return reinterpret_cast<Fn>(vtable[slot])(obj, args...);
}

using Self = CTaskComplexGoToCarDoorAndStandStill;

// Inline CTaskSimplePause ctor (TERAMATI): +0x10 null,
// +0x18 halfword 0, +0x1C pause time 1.
CTask* MakePause() {
    void* task = ExtTaskNew(0x20);
    ExtTaskSimpleCtor(task);
    At<void*>(task, 0) =
        vtPause ? static_cast<void*>(vtPause + 0x10) : nullptr;
    At<void*>(task, 0x10) = nullptr;
    At<uint16>(task, 0x18) = 0;
    At<int32>(task, 0x1C) = 1;
    return static_cast<CTask*>(task);
}

// Inline CTaskSimpleCarWaitForDoorNotToBeInUse ctor
// (TERAMATI): +0x10 vehicle, +0x18 door, +0x1C 0.
CTask* MakeWaitForDoor(const Self* self) {
    void* task = ExtTaskNew(0x20);
    ExtTaskSimpleCtor(task);
    At<void*>(task, 0) = vtWaitForDoor
        ? static_cast<void*>(vtWaitForDoor + 0x10)
        : nullptr;
    At<void*>(task, 0x10) = self->m_pTargetVehicle;
    At<int32>(task, 0x18) = self->m_iTargetDoor;
    At<int32>(task, 0x1C) = 0;
    if (self->m_pTargetVehicle)
        ExtRegisterReference(
            self->m_pTargetVehicle,
            reinterpret_cast<void**>(
                static_cast<uint8*>(task) + 0x10));
    return static_cast<CTask*>(task);
}

CTask* MakeStandStill() {
    void* task = ExtTaskNew(0x28);
    ExtStandStillCtor(task, 1, false, false, 8.0f);
    return static_cast<CTask*>(task);
}

// The ped flag bit is set before the allocation (TERAMATI).
CTask* MakeGoToPoint(const Self* self, CPed* ped) {
    At<uint64>(ped, 0x58C) |= 8;
    void* task = ExtTaskNew(0x38);
    ExtGoToPointCtor(task, self->m_iMoveState, self->m_vTarget,
                     self->m_fTargetRadius, true, false);
    return static_cast<CTask*>(task);
}

// Dereferences m_RouteToDoor even when null (quirk).
CTask* MakeFollowRoute(const Self* self) {
    void* task = ExtTaskNew(0x50);
    ExtFollowPointRouteCtor(task, self->m_iMoveState,
                            *self->m_RouteToDoor, 0, 0,
                            followTargetRadius,
                            followSlowDownDistance, false, false,
                            false);
    return static_cast<CTask*>(task);
}

// Inlined CPointRoute::AddPoint (TERAMATI): only the upper
// bound is checked.
void AddPoint(CPointRoute* route, const CVector& point) {
    if (route->m_iRouteSize <= 7)
        route->m_routePoints[route->m_iRouteSize++] = point;
}

template <typename T>
void SaveValue(T value) {
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(T));
    *static_cast<T*>(buf) = value;
    ExtSaveData(buf, static_cast<int32>(sizeof(T)));
    std::free(buf);
}
template <typename T>
T LoadValue() {
    if (useDataFence) {
        const uint8 use = useDataFence;
        uint16 fence;
        useDataFence = 0;
        ExtLoadData(&fence, 2);
        useDataFence = use;
    }
    T value;
    ExtLoadData(&value, static_cast<int32>(sizeof(T)));
    return value;
}

} // namespace

// Outside extern "C"/anonymous namespace: returns CVector.
extern CVector ExtGetPositionToOpenCarDoor(const void* vehicle,
                                           int32 door)
    asm("_ZN13CCarEnterExit24GetPositionToOpenCarDoorERK8CVehicle"
        "i");

const float Self::ms_fTargetRadius = 0.5f;
const float Self::ms_fSlowDownDistance = 4.0f;
const float Self::ms_fMaxSeekDistance = 50.0f;
const int32 Self::ms_iMaxSeekTime = 30000;
const float Self::ms_fSmallDistSq = 0.01f;

Self::CTaskComplexGoToCarDoorAndStandStill(
    CVehicle* vehicle, int32 moveState, bool isDriver,
    int32 targetSeat, float targetRadius,
    float slowDownDistance, float maxSeekDistance,
    int32 maxSeekTime)
    : m_pTargetVehicle(vehicle), m_iMoveState(moveState),
      m_bIsDriver(isDriver), m_fTargetRadius(targetRadius),
      m_fSlowDownDistance(slowDownDistance),
      m_fMaxSeekDistance(maxSeekDistance),
      m_iMaxSeekTime(maxSeekTime), m_iTargetDoor(0),
      m_vTarget(0.0f, 0.0f, 0.0f), m_iTargetSeat(targetSeat),
      m_bTryingToEnterInWater(false),
      m_bAchievedTargetDoor(false), m_RouteToDoor(nullptr) {
    m_timer.m_iStartTime = 0;
    m_timer.m_iDuration = 0;
    m_timer.m_bIsActive = 0;
    m_timer.m_bIsStopped = 0;
    if (m_pTargetVehicle)
        ExtRegisterReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
}

Self::~CTaskComplexGoToCarDoorAndStandStill() {
    if (m_pTargetVehicle)
        ExtCleanUpOldReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
    if (m_RouteToDoor)
        CPointRoute::operator delete(m_RouteToDoor);
}

CTask* Self::Clone() const {
    return new Self(m_pTargetVehicle, m_iMoveState, m_bIsDriver,
                    m_iTargetSeat, m_fTargetRadius,
                    m_fSlowDownDistance, m_fMaxSeekDistance,
                    m_iMaxSeekTime);
}

int32 Self::GetTaskType() const { return 800; }

bool Self::MakeAbortable(CPed* ped, int32 priority,
                         const CEvent* event) {
    if (m_bTryingToEnterInWater && m_pSubTask &&
        m_pSubTask->GetTaskType() == 202 && event) {
        if (CallSlot<int32>(event, 2) == 66)
            return false;
        if (CallSlot<int32>(event, 2) == 33)
            return false;
    }
    return m_pSubTask->MakeAbortable(ped, priority, event);
}

CTask* Self::CreateSubTask(int32 type, CPed* ped) const {
    switch (type) {
    case 202:
        return MakePause();
    case 203:
        return MakeStandStill();
    case 810:
        return MakeWaitForDoor(this);
    case 828: {
        At<uint64>(ped, 0x58C) |= 8;
        void* task = ExtTaskNew(0x20);
        ExtGoToPointNearDoorCtor(task, m_pTargetVehicle,
                                 m_iTargetDoor, m_vTarget,
                                 m_iMoveState);
        return static_cast<CTask*>(task);
    }
    case 900:
        return MakeGoToPoint(this, ped);
    case 905:
        return MakeFollowRoute(this);
    default:
        return nullptr;
    }
}

CTask* Self::CreateNextSubTask(CPed* ped) {
    switch (m_pSubTask->GetTaskType()) {
    case 810:
        return CreateFirstSubTask(ped);
    case 828:
        return MakeWaitForDoor(this);
    case 900: {
        const float dz = At<float>(m_pSubTask, 0x1C) -
                         EntityPos(ped).z;
        const float absDz = dz < 0.0f ? -dz : dz;
        if (absDz < 3.0f &&
            (At<uint8>(m_pSubTask, 0x25) & 0x4))
            m_bAchievedTargetDoor = true;
        return nullptr;
    }
    case 905:
        m_vTarget = ExtGetPositionToOpenCarDoor(m_pTargetVehicle,
                                                m_iTargetDoor);
        return MakeGoToPoint(this, ped);
    case 202:
        if (m_bTryingToEnterInWater) {
            const CVector& pos = EntityPos(ped);
            const float dx = m_vTarget.x - pos.x;
            const float dy = m_vTarget.y - pos.y;
            // 2D distance only (TERAMATI).
            const float dist =
                std::sqrt(dx * dx + dy * dy);
            if (dist < 0.5f)
                m_bAchievedTargetDoor = true;
        }
        return nullptr;
    default:
        return nullptr;
    }
}

bool Self::IsVehicleInRange(const CPed& ped) const {
    return DistSq(EntityPos(m_pTargetVehicle), EntityPos(&ped)) <
           m_fMaxSeekDistance * m_fMaxSeekDistance;
}

void Self::ComputeRouteToDoor(const CPed& ped) {
    if (!m_RouteToDoor) {
        m_RouteToDoor = static_cast<CPointRoute*>(
            CPointRoute::operator new(0x64));
        m_RouteToDoor->m_iRouteSize = 0;
    }
    m_RouteToDoor->m_iRouteSize = 0;
    const CVector& pedPos = EntityPos(&ped);
    const int32 pedSide =
        ExtHitSideVec(pedPos, m_pTargetVehicle);
    const int32 doorSide =
        ExtHitSideVec(m_vTarget, m_pTargetVehicle);
    // Raw buffers: left uninitialised like the original
    // stack arrays (the repo CVector would zero them).
    alignas(CVector) char dirsBuf[sizeof(CVector) * 4];
    CVector* dirs = reinterpret_cast<CVector*>(dirsBuf);
    float planes[4];
    ExtBoundingBoxPlanes(pedPos.z, m_pTargetVehicle, dirs,
                         planes);
    // Closest point on the hit-side plane; a -1 side would
    // index before the arrays (quirk, TERAMATI).
    auto closest = [&](const CVector& pos, int32 side) {
        const CVector& dir = dirs[side];
        const float d = planes[side] + dir.y * pos.y +
                        dir.x * pos.x + dir.z * pos.z;
        return CVector(pos.x - dir.x * d, pos.y - dir.y * d,
                       pos.z - dir.z * d);
    };
    const CVector closestPed = closest(pedPos, pedSide);
    const CVector closestDoor = closest(m_vTarget, doorSide);
    alignas(CPointRoute) char routeBuf[sizeof(CPointRoute)];
    CPointRoute& route =
        *reinterpret_cast<CPointRoute*>(routeBuf);
    route.m_iRouteSize = 0;
    ExtRouteRoundBoundingBox(&ped, closestPed, m_pTargetVehicle,
                             closestDoor, route, 0);
    AddPoint(m_RouteToDoor, closestPed);
    for (int32 i = 0; i < route.m_iRouteSize; ++i)
        AddPoint(m_RouteToDoor, route.m_routePoints[i]);
    AddPoint(m_RouteToDoor, closestDoor);
}

namespace {
// Timer start inlined at the call sites (TERAMATI):
// m_bIsStopped is not cleared (quirk).
void StartTimer(Self* self) {
    self->m_timer.m_iStartTime = timeInMilliseconds;
    self->m_timer.m_iDuration = self->m_iMaxSeekTime;
    self->m_timer.m_bIsActive = 1;
}
} // namespace

CTask* Self::CreateFirstSubTask(CPed* ped) {
    if (!IsVehicleInRange(*ped))
        return MakeStandStill();
    if (m_bTryingToEnterInWater)
        return MakePause();
    if (m_bIsDriver) {
        if (m_iTargetSeat != 0) {
            // No timer start in this branch (quirk).
            m_iTargetDoor = m_iTargetSeat;
            m_vTarget = ExtGetPositionToOpenCarDoor(
                m_pTargetVehicle, m_iTargetSeat);
            if (ExtIsPathBlocked(ped, m_pTargetVehicle,
                                 m_vTarget)) {
                ComputeRouteToDoor(*ped);
                return CreateSubTask(905, ped);
            }
            return CreateSubTask(900, ped);
        }
        if (!ExtGetNearestCarDoor(ped, m_pTargetVehicle,
                                  m_vTarget, m_iTargetDoor))
            return MakeStandStill();
        StartTimer(this);
        if (!ExtIsPathBlocked(ped, m_pTargetVehicle, m_vTarget))
            return MakeGoToPoint(this, ped);
        ComputeRouteToDoor(*ped);
        return MakeFollowRoute(this);
    }
    if (m_iTargetSeat != 0) {
        const int32 index = ExtComputePassengerIndex(
            m_pTargetVehicle, m_iTargetSeat);
        void* occupant = At<void*>(
            m_pTargetVehicle,
            0x5A8 + static_cast<std::size_t>(index) * 8);
        if (occupant && (At<uint8>(occupant, 0x587) & 0x20))
            return MakeStandStill();
        m_iTargetDoor = m_iTargetSeat;
        m_vTarget = ExtGetPositionToOpenCarDoor(m_pTargetVehicle,
                                                m_iTargetSeat);
        StartTimer(this);
        if (ExtIsPathBlocked(ped, m_pTargetVehicle, m_vTarget)) {
            ComputeRouteToDoor(*ped);
            return CreateSubTask(905, ped);
        }
        return CreateSubTask(900, ped);
    }
    if (ExtGetNearestCarPassengerDoor(ped, m_pTargetVehicle,
                                      m_vTarget, m_iTargetDoor,
                                      true, true, true)) {
        StartTimer(this);
        if (ExtIsPathBlocked(ped, m_pTargetVehicle, m_vTarget)) {
            ComputeRouteToDoor(*ped);
            return CreateSubTask(905, ped);
        }
        return CreateSubTask(900, ped);
    }
    // Second attempt: no timer start (quirk).
    if (!ExtGetNearestCarPassengerDoor(ped, m_pTargetVehicle,
                                       m_vTarget, m_iTargetDoor,
                                       true, false, true))
        return CreateSubTask(203, ped);
    if (ExtIsPathBlocked(ped, m_pTargetVehicle, m_vTarget)) {
        ComputeRouteToDoor(*ped);
        return CreateSubTask(905, ped);
    }
    return CreateSubTask(828, ped);
}

namespace {
// Retarget the type-900 subtask in place when the target or
// radius changed (exact float compares, TERAMATI).
CTask* RetargetGoToPoint(Self* self, CPed* ped) {
    CTask* sub = self->m_pSubTask;
    if (At<float>(sub, 0x14) != self->m_vTarget.x ||
        At<float>(sub, 0x18) != self->m_vTarget.y ||
        At<float>(sub, 0x1C) != self->m_vTarget.z ||
        At<float>(sub, 0x20) != self->m_fTargetRadius) {
        At<float>(sub, 0x1C) = self->m_vTarget.z;
        uint8& flags = At<uint8>(sub, 0x24);
        flags = static_cast<uint8>((flags & 0xD0) | 0x20);
        At<float>(sub, 0x20) = self->m_fTargetRadius;
        At<float>(sub, 0x14) = self->m_vTarget.x;
        At<float>(sub, 0x18) = self->m_vTarget.y;
    }
    At<uint64>(ped, 0x58C) |= 0x80000000;
    return sub;
}
} // namespace

CTask* Self::ControlSubTask(CPed* ped) {
    if (!m_pTargetVehicle)
        return nullptr;
    if (At<int32>(ped, 0x720) != 6) {
        void* driver = At<void*>(m_pTargetVehicle, 0x5A0);
        if (driver && ExtIsPlayer(driver) &&
            At<int32>(driver, 0x54C) == 63)
            return MakeStandStill();
    }
    switch (m_pSubTask->GetTaskType()) {
    case 202:
    case 203:
    case 810:
    case 828:
        if (m_iTargetDoor != 0)
            m_vTarget = ExtGetPositionToOpenCarDoor(
                m_pTargetVehicle, m_iTargetDoor);
        return m_pSubTask;
    case 905: {
        const CVector doorPos = ExtGetPositionToOpenCarDoor(
            m_pTargetVehicle, m_iTargetDoor);
        if (!IsVehicleInRange(*ped)) {
            m_vTarget = doorPos;
            return MakeStandStill();
        }
        if (!ExtIsPathBlocked(ped, m_pTargetVehicle, doorPos)) {
            m_vTarget = doorPos;
            // The original also load/stores ped+0x584
            // unchanged here (no-op, TERAMATI).
            return MakeGoToPoint(this, ped);
        }
        if (DistSq(m_vTarget, doorPos) <= ms_fSmallDistSq)
            return m_pSubTask;
        m_vTarget = doorPos;
        return CreateFirstSubTask(ped);
    }
    case 900: {
        CVector doorPos = ExtGetPositionToOpenCarDoor(
            m_pTargetVehicle, m_iTargetDoor);
        if (!IsVehicleInRange(*ped)) {
            m_vTarget = doorPos;
            return MakeStandStill();
        }
        if (m_iTargetSeat != 0) {
            // Door position recomputed (TERAMATI).
            m_vTarget = ExtGetPositionToOpenCarDoor(
                m_pTargetVehicle, m_iTargetDoor);
            return RetargetGoToPoint(this, ped);
        }
        int32 door = 0;
        const bool found =
            m_bIsDriver
                ? ExtGetNearestCarDoor(ped, m_pTargetVehicle,
                                       doorPos, door)
                : ExtGetNearestCarPassengerDoor(
                      ped, m_pTargetVehicle, doorPos, door,
                      true, true, true);
        if (found) {
            m_vTarget = doorPos;
            m_iTargetDoor = door;
            return RetargetGoToPoint(this, ped);
        }
        if (m_bIsDriver) {
            m_vTarget = doorPos;
            return MakeStandStill();
        }
        const bool foundSecond = ExtGetNearestCarPassengerDoor(
            ped, m_pTargetVehicle, doorPos, door, true, false,
            true);
        if (foundSecond)
            m_iTargetDoor = door;
        m_vTarget = doorPos;
        CTask* task =
            CreateSubTask(foundSecond ? 828 : 203, ped);
        At<uint64>(ped, 0x58C) |= 0x80000000;
        return task;
    }
    default:
        return nullptr;
    }
}

void Self::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 800) {
        ExtClassSerializeError(800, GetTaskType());
        return;
    }
    SaveValue<int32>(m_pTargetVehicle
                         ? ExtGetVehicleRef(m_pTargetVehicle)
                         : -1);
    SaveValue<int32>(m_iMoveState);
    // Saved directly from the member, no malloc (TERAMATI).
    if (useDataFence)
        ExtAddDataFence();
    ExtSaveData(&m_bIsDriver, 1);
    SaveValue<int32>(m_iTargetSeat);
    SaveValue<float>(m_fTargetRadius);
    SaveValue<float>(m_fSlowDownDistance);
    // m_iMaxSeekTime, not m_fMaxSeekDistance (quirk).
    SaveValue<int32>(m_iMaxSeekTime);
}

CTask* Self::CreateTask() {
    const int32 vehicleRef = LoadValue<int32>();
    void* vehicle =
        vehicleRef == -1 ? nullptr : ExtGetVehicle(vehicleRef);
    const int32 moveState = LoadValue<int32>();
    const bool isDriver = LoadValue<bool>();
    const int32 targetSeat = LoadValue<int32>();
    const float targetRadius = LoadValue<float>();
    const float slowDownDistance = LoadValue<float>();
    // Loaded as int, converted to float (quirk, TERAMATI).
    const float maxSeekDistance =
        static_cast<float>(LoadValue<int32>());
    return new Self(static_cast<CVehicle*>(vehicle), moveState,
                    isDriver, targetSeat, targetRadius,
                    slowDownDistance, maxSeekDistance,
                    ms_iMaxSeekTime);
}
