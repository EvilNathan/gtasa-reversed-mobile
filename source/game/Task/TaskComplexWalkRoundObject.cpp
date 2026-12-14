#include "TaskComplexWalkRoundObject.h"

#include <cstdlib>
#include <cstring>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Ped/entity field
// offsets: +0x08 position (when no matrix), +0x18 matrix ptr
// (right vector at matrix+0x00, forwards at +0x10, position at
// +0x30); entity +0x5A type byte (low 3 bits: 2 vehicle,
// 3 ped, 4 object); ped +0x538 intelligence ptr (stuck counter
// int at +0x414, field name INFERENSI).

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
void ExtAchieveHeadingCtor(void* self, float heading, float a,
                           float b)
    asm("_ZN25CTaskSimpleAchieveHeadingC1Efff");
void ExtGoToPointAndStandStillCtor(void* self, int32 moveState,
                                   const CVector& target,
                                   float radius, float slowDown,
                                   bool a, bool b)
    asm("_ZN34CTaskComplexGoToPointAndStandStillC1EiRK7CVectorffbb");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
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
void ExtAllocateMatrix(void* entity)
    asm("_ZN10CPlaceable14AllocateMatrixEv");
void ExtUpdateMatrix(const void* transform, void* matrix)
    asm("_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix");
void* ExtGetPed(int32 ref) asm("_ZN6CPools6GetPedEi");
void* ExtGetVehicle(int32 ref) asm("_ZN6CPools10GetVehicleEi");
void* ExtGetObject(int32 ref) asm("_ZN6CPools9GetObjectEi");
int32 ExtGetPedRef(void* ped) asm("_Z14GettPoolPedRefP4CPed");
int32 ExtGetVehicleRef(void* vehicle)
    asm("_Z18GettPoolVehicleRefP8CVehicle");
int32 ExtGetObjectRef(void* object) asm("_Z14GettPoolObjRefP7CObject");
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
extern const float goToTargetRadius
    asm("_ZN34CTaskComplexGoToPointAndStandStill16ms_fTargetRadiusE");
extern const float goToSlowDownDistance
    asm("_ZN34CTaskComplexGoToPointAndStandStill20ms_fSlowDownDistanceE");
extern float pedNominalRadius
    asm("_ZN20CPedGeometryAnalyser20ms_fPedNominalRadiusE");
extern int32 stuckCounter
    asm("_ZN16CPedIntelligence27ms_iStaticCounterStuckCountE");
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

// Inlined CPlaceable::GetMatrix (TERAMATI): allocates and
// updates the matrix when the entity has none yet.
void* EntityMatrix(void* entity) {
    void* matrix = At<void*>(entity, 0x18);
    if (!matrix) {
        ExtAllocateMatrix(entity);
        ExtUpdateMatrix(static_cast<uint8*>(entity) + 0x8,
                        At<void*>(entity, 0x18));
        matrix = At<void*>(entity, 0x18);
    }
    return matrix;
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

using Self = CTaskComplexWalkRoundObject;

CTask* MakeFollowRoute(const Self* self) {
    void* task = ExtTaskNew(0x50);
    ExtFollowPointRouteCtor(task, self->m_iMoveState,
                            *self->m_pPointRoute, 0,
                            followTargetRadius, 0.0f, true, false,
                            false);
    return static_cast<CTask*>(task);
}

CTask* MakeStandStill() {
    void* task = ExtTaskNew(0x28);
    ExtStandStillCtor(task, 500, false, false, 8.0f);
    return static_cast<CTask*>(task);
}

// Shared head of CreateFirstSubTask/ComputeRoute (TERAMATI):
// route round the bounding box with the ped radius forced to
// 0.7, then the bounding-box planes at the ped's height and
// the ped's hit side. The route is NOT cleared here; the
// caller decides (CreateFirstSubTask clears, ComputeRoute
// does not — quirk).
int32 ComputeRouteAndPlanes(Self* self, CPed* ped, CVector* dirs,
                            float* planes) {
    const float savedRadius = pedNominalRadius;
    pedNominalRadius = 0.7f;
    ExtRouteRoundBoundingBox(ped, self->m_pObject,
                             self->m_vTargetPos,
                             *self->m_pPointRoute, 0);
    pedNominalRadius = savedRadius;
    const CVector& pedPos = EntityPos(ped);
    ExtBoundingBoxPlanes(pedPos.z, self->m_pObject, dirs, planes);
    return ExtHitSideVec(pedPos, self->m_pObject);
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

const int32 Self::ms_iWalkRoundTimeRunning = 4000;
const int32 Self::ms_iWalkRoundTimeWalking = 8000;
const float Self::ms_fObjectPosChangedThresholdSq = 0.0625f;
const float Self::ms_fObjectDotAngleChangedThreshold = 0.9f;

Self::CTaskComplexWalkRoundObject(int32 moveState,
                                  const CVector& targetPos,
                                  CEntity* object) {
    m_iMoveState = moveState;
    m_vTargetPos = targetPos;
    m_pObject = object;
    m_timer.m_iStartTime = 0;
    m_timer.m_iDuration = 0;
    m_timer.m_bIsActive = 0;
    m_timer.m_bIsStopped = 0;
    if (m_pObject)
        ExtRegisterReference(
            m_pObject, reinterpret_cast<void**>(&m_pObject));
    m_pPointRoute = static_cast<CPointRoute*>(
        CPointRoute::operator new(0x64));
    m_pPointRoute->m_iRouteSize = 0; // points uninitialised (quirk)
}

Self::~CTaskComplexWalkRoundObject() {
    if (m_pObject)
        ExtCleanUpOldReference(
            m_pObject, reinterpret_cast<void**>(&m_pObject));
    if (m_pPointRoute)
        CPointRoute::operator delete(m_pPointRoute);
}

CTask* Self::Clone() const {
    return new Self(m_iMoveState, m_vTargetPos, m_pObject);
}

int32 Self::GetTaskType() const { return 510; }

CTask* Self::CreateSubTask(int32 type, const CPed*) const {
    if (type == 203)
        return MakeStandStill();
    if (type == 905 && m_pPointRoute->m_iRouteSize != 0)
        return MakeFollowRoute(this);
    return nullptr;
}

CTask* Self::CreateRouteTask(const CPed*) const {
    if (m_pPointRoute->m_iRouteSize == 0)
        return nullptr;
    return MakeFollowRoute(this);
}

CTask* Self::CreateNextSubTask(CPed* ped) {
    if (!m_pObject)
        return nullptr;
    const int32 subTaskType = m_pSubTask->GetTaskType();
    if (subTaskType == 903)
        return CreateRouteTask(ped);
    if (subTaskType != 902)
        return nullptr;
    if (m_pPointRoute->m_iRouteSize != 0)
        return MakeFollowRoute(this);

    // Empty route: go via the closest surface points, unless
    // ped and target hit different sides of the object.
    CVector point;
    ExtClosestSurfacePointPed(ped, m_pObject, point);
    const int32 pedSide = ExtHitSideVec(point, m_pObject);
    const int32 targetSide = ExtHitSideVec(m_vTargetPos, m_pObject);
    if (pedSide != targetSide) {
        void* task = ExtTaskNew(0x38);
        ExtGoToPointAndStandStillCtor(task, 4, point,
                                      goToTargetRadius,
                                      goToSlowDownDistance, false,
                                      false);
        return static_cast<CTask*>(task);
    }
    AddPoint(m_pPointRoute, point);
    ExtClosestSurfacePointVec(m_vTargetPos, m_pObject, point);
    AddPoint(m_pPointRoute, point);
    return CreateRouteTask(ped);
}

float Self::ComputeRoute(CPed* ped) {
    CVector dirs[4];
    float planes[4];
    const int32 side = ComputeRouteAndPlanes(this, ped, dirs, planes);
    // Side used unchecked (quirk, see header).
    return planes[side] + Dot(dirs[side], EntityPos(ped));
}

CTask* Self::CreateFirstSubTask(CPed* ped) {
    if (!m_pObject)
        return nullptr;
    m_pPointRoute->m_iRouteSize = 0;
    CVector dirs[4];
    float planes[4];
    const int32 side = ComputeRouteAndPlanes(this, ped, dirs, planes);
    if (m_pPointRoute->m_iRouteSize == 0)
        return nullptr;
    const CVector& pedPos = EntityPos(ped);
    // Side used unchecked (quirk, see header).
    const float planeDist = planes[side] + Dot(dirs[side], pedPos);

    // Immediates in the original, equal to the statics.
    m_timer.m_iStartTime = timeInMilliseconds;
    m_timer.m_iDuration = m_iMoveState == 4
                              ? ms_iWalkRoundTimeWalking
                              : ms_iWalkRoundTimeRunning;
    m_timer.m_bIsActive = 1; // m_bIsStopped not reset (quirk)

    m_ObjectPos = EntityPos(m_pObject);
    // GetMatrix called once per vector in the original.
    m_ObjectForwardsVec = At<CVector>(EntityMatrix(m_pObject), 0x10);
    m_ObjectRightVec = At<CVector>(EntityMatrix(m_pObject), 0x0);

    const CVector& first = m_pPointRoute->m_routePoints[0];
    CVector diff(first.x - pedPos.x, first.y - pedPos.y,
                 first.z - pedPos.z);
    const float distToFirst = diff.NormaliseAndMag();
    const float threshold =
        m_iMoveState == 6 ? 4.0f : m_iMoveState == 4 ? 2.0f : 6.0f;

    if (distToFirst > threshold && planeDist > threshold) {
        // Ped matrix dereferenced without a null check (quirk).
        const CVector& pedForwards =
            At<CVector>(At<void*>(ped, 0x18), 0x10);
        if (Dot(diff, pedForwards) > 0.0f)
            return CreateRouteTask(ped);
    }

    // Face the first route point (TERAMATI).
    const float heading = ExtLimitRadianAngle(ExtGetRadianAngle(
        first.x - pedPos.x, first.y - pedPos.y, 0.0f, 0.0f));
    void* task = ExtTaskNew(0x20);
    ExtAchieveHeadingCtor(task, heading, 1.0f, 0.2f);
    return static_cast<CTask*>(task);
}

CTask* Self::ControlSubTask(CPed* ped) {
    bool abort = false;
    if (!m_pObject) {
        abort = true;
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
        abort = static_cast<uint32>(start + m_timer.m_iDuration) <=
                static_cast<uint32>(now);
    }

    if (!abort) {
        void* intelligence = At<void*>(ped, 0x538);
        if (At<int32>(intelligence, 0x414) > stuckCounter) {
            abort = true;
        } else if (m_pSubTask->GetTaskType() != 203) {
            void* matrix = EntityMatrix(m_pObject);
            const CVector& objectPos = EntityPos(m_pObject);
            const float dx = m_ObjectPos.x - objectPos.x;
            const float dy = m_ObjectPos.y - objectPos.y;
            const float dz = m_ObjectPos.z - objectPos.z;
            // Immediates in the original, equal to the statics.
            abort = dx * dx + dy * dy + dz * dz >
                        ms_fObjectPosChangedThresholdSq ||
                    Dot(m_ObjectForwardsVec,
                        At<CVector>(matrix, 0x10)) <
                        ms_fObjectDotAngleChangedThreshold ||
                    !(Dot(m_ObjectRightVec,
                          At<CVector>(matrix, 0x0)) >=
                      ms_fObjectDotAngleChangedThreshold);
        }
    }

    if (abort && m_pSubTask->MakeAbortable(ped, 1, nullptr))
        return CreateSubTask(203, ped);
    return m_pSubTask;
}

void Self::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 510) {
        ExtClassSerializeError(510, GetTaskType());
        return;
    }
    SaveValue<int32>(m_iMoveState);
    SaveValue<CVector>(m_vTargetPos);
    if (!m_pObject) {
        // Only the type 0 is saved, no reference (quirk).
        SaveValue<int32>(0);
        return;
    }
    SaveValue<int32>(At<uint8>(m_pObject, 0x5A) & 7);
    // The type byte is re-read for the switch (TERAMATI); an
    // unknown type saves no reference at all (quirk).
    switch (At<uint8>(m_pObject, 0x5A) & 7) {
    case 2:
        SaveValue<int32>(ExtGetVehicleRef(m_pObject));
        break;
    case 4:
        SaveValue<int32>(ExtGetObjectRef(m_pObject));
        break;
    case 3:
        SaveValue<int32>(ExtGetPedRef(m_pObject));
        break;
    default:
        break;
    }
}

CTask* Self::CreateTask() {
    const int32 moveState = LoadValue<int32>();
    const CVector target = LoadValue<CVector>();
    const int32 type = LoadValue<int32>();
    void* entity = nullptr;
    // A reference is loaded only for a known entity type
    // (quirk); -1 means no entity.
    if (type == 2 || type == 4 || type == 3) {
        const int32 ref = LoadValue<int32>();
        if (ref != -1)
            entity = type == 2   ? ExtGetVehicle(ref)
                     : type == 4 ? ExtGetObject(ref)
                                 : ExtGetPed(ref);
    }
    return new Self(moveState, target,
                    static_cast<CEntity*>(entity));
}
