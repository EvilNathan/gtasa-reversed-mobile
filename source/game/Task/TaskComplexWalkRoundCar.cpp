#include "TaskComplexWalkRoundCar.h"

#include <cstdlib>
#include <cstring>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Ped/vehicle field
// offsets: +0x08 position (when no matrix), +0x18 matrix ptr
// (right vector at matrix+0x00, forwards at +0x10, position at
// +0x30); vehicle +0x568 flags qword (bit 10 = bIsBig, also
// byte +0x569 bit 2), +0x638 m_pTowingVehicle, +0x640
// m_pVehicleBeingTowed; ped +0x538 intelligence ptr (task
// manager at +0x08, primary task ptr at +0x20); enter-car task
// +0x68 start time (field names from Vehicle.h / INFERENSI
// where noted in the header).

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtFollowPointRouteCtor(void* self, int32 moveState,
                             const CPointRoute& route, int32 a,
                             float radius, float radius2, bool b,
                             bool c, bool d)
    asm("_ZN28CTaskComplexFollowPointRouteC1EiRK11CPointRouteiffbbb");
void ExtStandStillCtor(void* self, int32 time, bool a, bool b,
                       float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void ExtStandStillDtor(void* self)
    asm("_ZN21CTaskSimpleStandStillD1Ev");
void ExtStandStillProcessPed(void* self, CPed* ped)
    asm("_ZN21CTaskSimpleStandStill10ProcessPedEP4CPed");
void ExtAchieveHeadingCtor(void* self, float heading, float a,
                           float b)
    asm("_ZN25CTaskSimpleAchieveHeadingC1Efff");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
bool ExtIsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
void* ExtFindTaskByType(const void* taskManager, int32 a, int32 type)
    asm("_ZNK12CTaskManager14FindTaskByTypeEii");
bool ExtIsPlayerToQuitCarEnter(const void* ped, const void* vehicle,
                               int32 startTime, const void* task)
    asm("_ZN13CCarEnterExit22IsPlayerToQuitCarEnterERK4CPedRK8CVehicle"
        "iP5CTask");
int32 ExtHitSidePed(const void* ped, void* entity)
    asm("_ZN20CPedGeometryAnalyser20ComputeEntityHitSideERK4CPed"
        "R7CEntity");
int32 ExtHitSideVec(const CVector& vec, void* entity)
    asm("_ZN20CPedGeometryAnalyser20ComputeEntityHitSideERK7CVector"
        "R7CEntity");
void ExtClosestSurfacePointPed(const void* ped, void* entity,
                               CVector& point)
    asm("_ZN20CPedGeometryAnalyser26ComputeClosestSurfacePointERK4CPed"
        "R7CEntityR7CVector");
void ExtClosestSurfacePointVec(const CVector& vec, void* entity,
                               CVector& point)
    asm("_ZN20CPedGeometryAnalyser26ComputeClosestSurfacePoint"
        "ERK7CVectorR7CEntityRS0_");
void ExtBoundingBoxCorners(float z, void* entity, CVector* corners)
    asm("_ZN20CPedGeometryAnalyser31ComputeEntityBoundingBoxCorners"
        "EfR7CEntityP7CVector");
void ExtBoundingBoxPlanes(float z, void* entity, CVector* dirs,
                          float* planes)
    asm("_ZN20CPedGeometryAnalyser30ComputeEntityBoundingBoxPlanes"
        "EfR7CEntityP7CVectorPf");
int32 ExtRouteRoundBoundingBox(const void* ped, void* entity,
                               const CVector& target,
                               CPointRoute& route, int32 mode)
    asm("_ZN20CPedGeometryAnalyser34ComputeRouteRoundEntityBoundingBox"
        "ERK4CPedR7CEntityRK7CVectorR11CPointRoutei");
float ExtGetRadianAngle(float x1, float y1, float x2, float y2)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
float ExtLimitRadianAngle(float angle)
    asm("_ZN8CGeneral16LimitRadianAngleEf");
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
extern float pedNominalRadius
    asm("_ZN20CPedGeometryAnalyser20ms_fPedNominalRadiusE");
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

void SetEntityPos(void* entity, const CVector& pos) {
    void* matrix = At<void*>(entity, 0x18);
    if (matrix)
        At<CVector>(matrix, 0x30) = pos;
    else
        At<CVector>(entity, 0x8) = pos;
}

// Vehicle flags byte +0x569 bit 2 (bIsBig).
bool VehicleIsBig(const void* vehicle) {
    return (At<uint8>(vehicle, 0x569) & 0x4) != 0;
}

float Dot(const CVector& a, const CVector& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

// Inlined CPointRoute::AddPoint (TERAMATI): only the upper
// bound is checked, so a negative size would write before the
// array.
void AddPoint(CPointRoute* route, const CVector& point) {
    if (route->m_iRouteSize <= 7)
        route->m_routePoints[route->m_iRouteSize++] = point;
}

using Self = CTaskComplexWalkRoundCar;

CTask* MakeFollowRoute(const Self* self) {
    void* task = ExtTaskNew(0x50);
    ExtFollowPointRouteCtor(task, self->m_iMoveState,
                            *self->m_pPointRoute, 0,
                            followTargetRadius, 0.0f, true, false,
                            false);
    return static_cast<CTask*>(task);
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

const int32 Self::ms_iWalkRoundTimeWalking = 20000;
const int32 Self::ms_iWalkRoundTimeRunning = 15000;
const float Self::ms_fVehiclePosChangedThresholdSq = 0.0625f;
const float Self::ms_fVehicleDotAngleChangedThreshold = 0.9f;

Self::CTaskComplexWalkRoundCar(int32 moveState,
                               const CVector& targetPos,
                               const CVehicle* vehicle,
                               bool goingForDoor,
                               int32 forceThisDirection) {
    m_iMoveState = static_cast<int8>(moveState);
    m_bGoingForDoor = goingForDoor ? 1 : 0;
    m_bNewVehicle = 0;
    m_iForceThisDirectionRoundCar =
        static_cast<int8>(forceThisDirection);
    m_vTargetPos = targetPos;
    m_pVehicle = const_cast<CVehicle*>(vehicle);
    m_timer.m_iStartTime = 0;
    m_timer.m_iDuration = 0;
    m_timer.m_bIsActive = 0;
    m_timer.m_bIsStopped = 0;
    m_iEnterCarStartTime = -1;
    if (m_pVehicle)
        ExtRegisterReference(
            m_pVehicle, reinterpret_cast<void**>(&m_pVehicle));
    m_pPointRoute = static_cast<CPointRoute*>(
        CPointRoute::operator new(0x64));
    m_pPointRoute->m_iRouteSize = 0; // points uninitialised (quirk)
}

Self::~CTaskComplexWalkRoundCar() {
    if (m_pVehicle)
        ExtCleanUpOldReference(
            m_pVehicle, reinterpret_cast<void**>(&m_pVehicle));
    if (m_pPointRoute)
        CPointRoute::operator delete(m_pPointRoute);
}

CTask* Self::Clone() const {
    return new Self(static_cast<uint8>(m_iMoveState), m_vTargetPos,
                    m_pVehicle, m_bGoingForDoor != 0,
                    m_iForceThisDirectionRoundCar);
}

int32 Self::GetTaskType() const { return 508; }

bool Self::GoingForDoor() const {
    if (!m_bGoingForDoor || !m_pVehicle)
        return false;
    return VehicleIsBig(m_pVehicle);
}

void Self::SetNewVehicle(CVehicle* vehicle,
                         int32 forceThisDirection) {
    if (m_pVehicle)
        ExtCleanUpOldReference(
            m_pVehicle, reinterpret_cast<void**>(&m_pVehicle));
    m_pVehicle = vehicle;
    // Registered even when null, unlike the ctor (quirk).
    ExtRegisterReference(m_pVehicle,
                         reinterpret_cast<void**>(&m_pVehicle));
    m_bNewVehicle = 1;
    m_iForceThisDirectionRoundCar =
        static_cast<int8>(forceThisDirection);
    m_pPointRoute->m_iRouteSize = 0;
}

CTask* Self::CreateRouteTask(CPed*) {
    if (m_pPointRoute->m_iRouteSize == 0)
        return nullptr;
    return MakeFollowRoute(this);
}

CTask* Self::CreateNextSubTask(CPed* ped) {
    if (m_pSubTask->GetTaskType() != 902)
        return nullptr;
    return CreateRouteTask(ped);
}

CTask* Self::CreateFirstSubTask(CPed* ped) {
    m_pPointRoute->m_iRouteSize = 0;
    const bool big = VehicleIsBig(m_pVehicle);
    float routeDist;
    if (big) {
        ComputeRouteRoundBigCar(ped);
        routeDist = 0.0f; // big-car result discarded (quirk)
    } else {
        routeDist = ComputeRouteRoundSmallCar(ped);
    }
    if (m_pPointRoute->m_iRouteSize == 0)
        return nullptr;

    const uint8 moveState = static_cast<uint8>(m_iMoveState);
    int32 duration = moveState == 4 ? ms_iWalkRoundTimeWalking
                                    : ms_iWalkRoundTimeRunning;
    // Towing or being towed quarters the time (TERAMATI).
    if (At<void*>(m_pVehicle, 0x640) ||
        At<void*>(m_pVehicle, 0x638))
        duration = static_cast<int32>(static_cast<float>(duration) /
                                      4.0f);
    m_timer.m_iStartTime = timeInMilliseconds;
    m_timer.m_iDuration = duration;
    m_timer.m_bIsActive = 1; // m_bIsStopped not reset (quirk)

    m_VehiclePos = EntityPos(m_pVehicle);
    void* vehicleMatrix = At<void*>(m_pVehicle, 0x18);
    // Matrix dereferenced without a null check (quirk).
    m_VehicleForwardsVec = At<CVector>(vehicleMatrix, 0x10);
    m_VehicleRightVec = At<CVector>(vehicleMatrix, 0x0);

    const CVector& first = m_pPointRoute->m_routePoints[0];
    const CVector& pedPos = EntityPos(ped);
    CVector diff(first.x - pedPos.x, first.y - pedPos.y,
                 first.z - pedPos.z);
    const float distToFirst = diff.NormaliseAndMag();
    void* pedMatrix = At<void*>(ped, 0x18);
    const CVector& pedForwards = At<CVector>(pedMatrix, 0x10);
    const float threshold =
        moveState == 6 ? 4.0f : moveState == 4 ? 2.0f : 6.0f;

    if (ExtIsPlayer(ped)) {
        void* intelligence = At<void*>(ped, 0x538);
        void* enterTask = ExtFindTaskByType(
            static_cast<uint8*>(intelligence) + 0x8, 3, 701);
        if (enterTask)
            m_iEnterCarStartTime = At<int32>(enterTask, 0x68);
    }

    if (distToFirst > threshold && !big &&
        Dot(diff, pedForwards) > 0.0f && routeDist > threshold)
        return CreateRouteTask(ped);

    // Face the first route point: process a stand-still on the
    // ped, then achieve the heading towards it (TERAMATI).
    alignas(8) char standStill[0x28];
    ExtStandStillCtor(standStill, 0, false, false, 8.0f);
    ExtStandStillProcessPed(standStill, ped);
    const CVector& pos = EntityPos(ped);
    const float heading = ExtLimitRadianAngle(ExtGetRadianAngle(
        first.x - pos.x, first.y - pos.y, 0.0f, 0.0f));
    void* task = ExtTaskNew(0x20);
    ExtAchieveHeadingCtor(task, heading, 1.0f, 0.1f);
    ExtStandStillDtor(standStill);
    return static_cast<CTask*>(task);
}

CTask* Self::ControlSubTask(CPed* ped) {
    if (m_bNewVehicle) {
        m_bNewVehicle = 0;
        return CreateFirstSubTask(ped); // virtual in the original
    }

    bool quitCarEnter = false;
    int32 subTaskType; // 200 keeps the subtask, 1302 aborts it
    if (ExtIsPlayer(ped) && m_pVehicle &&
        m_iEnterCarStartTime != -1 &&
        ExtIsPlayerToQuitCarEnter(ped, m_pVehicle,
                                  m_iEnterCarStartTime, m_pSubTask) &&
        m_pSubTask->GetTaskType() == 905) {
        subTaskType = 1302;
        quitCarEnter = true;
    } else if (m_pSubTask->GetTaskType() == 905 &&
               m_timer.m_bIsActive) {
        int32 start;
        int32 now;
        if (m_timer.m_bIsStopped) {
            // Restart the timer from now (TERAMATI).
            now = timeInMilliseconds;
            m_timer.m_bIsStopped = 0;
            m_timer.m_iStartTime = now;
            start = now;
        } else {
            start = m_timer.m_iStartTime;
            now = timeInMilliseconds;
        }
        // Unsigned out-of-time comparison (quirk).
        subTaskType =
            static_cast<uint32>(start + m_timer.m_iDuration) <=
                    static_cast<uint32>(now)
                ? 1302
                : 200;
    } else {
        subTaskType = 200;
    }

    if (m_pVehicle) {
        const CVector& vehiclePos = EntityPos(m_pVehicle);
        const float dx = m_VehiclePos.x - vehiclePos.x;
        const float dy = m_VehiclePos.y - vehiclePos.y;
        const float dz = m_VehiclePos.z - vehiclePos.z;
        void* matrix = At<void*>(m_pVehicle, 0x18);
        if (!(dx * dx + dy * dy + dz * dz >
              ms_fVehiclePosChangedThresholdSq) &&
            Dot(m_VehicleForwardsVec, At<CVector>(matrix, 0x10)) >=
                ms_fVehicleDotAngleChangedThreshold &&
            subTaskType == 200 &&
            Dot(m_VehicleRightVec, At<CVector>(matrix, 0x0)) >=
                ms_fVehicleDotAngleChangedThreshold)
            return m_pSubTask;
    }

    if (m_pSubTask->MakeAbortable(ped, 1, nullptr)) {
        if (quitCarEnter) {
            void* intelligence = At<void*>(ped, 0x538);
            CTask* primary = At<CTask*>(intelligence, 0x20);
            if (primary && primary->GetTaskType() == 701)
                primary->MakeAbortable(ped, 0, nullptr);
        }
        return nullptr;
    }
    return m_pSubTask;
}

float Self::ComputeRoute(const CPed* ped) {
    if (VehicleIsBig(m_pVehicle)) {
        ComputeRouteRoundBigCar(ped);
        return 0.0f;
    }
    return ComputeRouteRoundSmallCar(ped);
}

float Self::ComputeRouteRoundSmallCar(const CPed* ped) {
    const CVector& pedPos = EntityPos(ped);
    CVector corners[4];
    // Computed but never read afterwards (quirk, TERAMATI).
    ExtBoundingBoxCorners(pedPos.z, m_pVehicle, corners);
    CVector dirs[4];
    float planes[4];
    ExtBoundingBoxPlanes(pedPos.z, m_pVehicle, dirs, planes);

    float dist = 0.0f;
    const int32 side = ExtHitSidePed(ped, m_pVehicle);
    if (side != -1)
        dist = planes[side] + Dot(dirs[side], pedPos);

    if (m_bGoingForDoor) {
        // Push the target out of the bounding box when it lies
        // inside every plane (TERAMATI).
        float targetDist[4];
        bool inside = true;
        for (int32 i = 0; i < 4; ++i) {
            targetDist[i] = planes[i] + Dot(dirs[i], m_vTargetPos);
            if (targetDist[i] >= 0.0f) {
                inside = false;
                break;
            }
        }
        if (inside) {
            const int32 targetSide =
                ExtHitSideVec(m_vTargetPos, m_pVehicle);
            if (targetSide != -1) {
                const float push = 0.05f - targetDist[targetSide];
                m_vTargetPos.x += dirs[targetSide].x * push;
                m_vTargetPos.y += dirs[targetSide].y * push;
                m_vTargetPos.z += dirs[targetSide].z * push;
            }
        }
    }

    const int32 direction = ExtRouteRoundBoundingBox(
        ped, m_pVehicle, m_vTargetPos, *m_pPointRoute,
        m_iForceThisDirectionRoundCar);
    m_iDirectionGoingRoundCar = static_cast<int8>(direction);
    return dist;
}

float Self::ComputeRouteRoundBigCar(const CPed* ped) {
    const int32 pedSide = ExtHitSidePed(ped, m_pVehicle);
    const int32 targetSide = ExtHitSideVec(m_vTargetPos, m_pVehicle);
    CVector point;
    if (pedSide == targetSide) {
        const float savedRadius = pedNominalRadius;
        pedNominalRadius = 0.7f;
        CVector first;
        ExtClosestSurfacePointPed(ped, m_pVehicle, first);
        ExtClosestSurfacePointVec(m_vTargetPos, m_pVehicle, point);
        pedNominalRadius = savedRadius;
        AddPoint(m_pPointRoute, first);
    } else {
        CVector pedPoint;
        CVector targetPoint;
        {
            const float savedRadius = pedNominalRadius;
            pedNominalRadius = 0.7f;
            ExtClosestSurfacePointPed(ped, m_pVehicle, pedPoint);
            ExtClosestSurfacePointVec(m_vTargetPos, m_pVehicle,
                                      targetPoint);
            pedNominalRadius = savedRadius;
        }
        // Route round the small-car way from the surface points
        // by swapping them into the ped/target, then restore
        // both (TERAMATI). The small-car distance is discarded.
        const CVector savedPedPos = EntityPos(ped);
        SetEntityPos(const_cast<CPed*>(ped), pedPoint);
        const CVector savedTarget = m_vTargetPos;
        m_vTargetPos = targetPoint;
        ComputeRouteRoundSmallCar(ped);
        m_vTargetPos = savedTarget;
        SetEntityPos(const_cast<CPed*>(ped), savedPedPos);

        // Prepend the ped surface point to the computed route.
        CPointRoute saved;
        saved.m_iRouteSize = m_pPointRoute->m_iRouteSize;
        for (int32 i = 0; i < saved.m_iRouteSize; ++i)
            saved.m_routePoints[i] = m_pPointRoute->m_routePoints[i];
        m_pPointRoute->m_iRouteSize = 0;
        AddPoint(m_pPointRoute, pedPoint);
        for (int32 i = 0; i < saved.m_iRouteSize; ++i)
            AddPoint(m_pPointRoute, saved.m_routePoints[i]);

        const float savedRadius = pedNominalRadius;
        pedNominalRadius = 0.7f;
        ExtClosestSurfacePointVec(m_vTargetPos, m_pVehicle, point);
        pedNominalRadius = savedRadius;
    }
    AddPoint(m_pPointRoute, point);
    return 0.0f;
}

void Self::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 508) {
        ExtClassSerializeError(508, GetTaskType());
        return;
    }
    // Called even when the vehicle is null (quirk).
    SaveValue<int32>(ExtGetVehicleRef(m_pVehicle));
    SaveValue<int8>(m_iMoveState);
    SaveValue<CVector>(m_vTargetPos);
    SaveValue<int32>(m_bGoingForDoor ? 1 : 0);
}

CTask* Self::CreateTask() {
    const int32 vehicleRef = LoadValue<int32>();
    void* vehicle =
        vehicleRef == -1 ? nullptr : ExtGetVehicle(vehicleRef);
    const int8 moveState = LoadValue<int8>();
    const CVector target = LoadValue<CVector>();
    const int32 goingForDoor = LoadValue<int32>();
    return new Self(moveState, target,
                    static_cast<const CVehicle*>(vehicle),
                    goingForDoor != 0, 0);
}
