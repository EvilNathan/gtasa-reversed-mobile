#include "TaskComplexWalkRoundBuildingAttempt.h"

#include <cstdlib>
#include <cstring>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Ped/entity field offsets:
// +0x08 position (when no matrix), +0x18 matrix ptr (position at
// matrix+0x30, right vector at matrix+0x00), +0x5A entity type
// bits (Serialize: (byte & 7) == 3 means ped), ped +0x538
// intelligence ptr (stuck counter int at +0x414), ped +0x58C
// flags qword (bit 38 set while walking round, cleared when
// aborting/finishing; field names BELUM TERBUKTI).

// Outside extern "C"/anonymous namespace: returns CVector.
CVector ExtCrossProduct(const CVector& a, const CVector& b)
    asm("_Z12CrossProductRK7CVectorS1_");

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtRunAnimCtor(void* self, int32 group, int32 anim, float blend,
                    int32 taskType, const char* name, bool flag)
    asm("_ZN18CTaskSimpleRunAnimC2E12AssocGroupId11AnimationIdfiPKcb");
void ExtRunTimedAnimCtor(void* self, int32 group, int32 anim,
                         float blend, float speed, int32 time,
                         int32 taskType, const char* name, bool flag)
    asm("_ZN23CTaskSimpleRunTimedAnimC2E12AssocGroupId11AnimationId"
        "ffiiPKcb");
void ExtStandStillCtor(void* self, int32 time, bool a, bool b,
                       float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void ExtAchieveHeadingCtor(void* self, float heading, float a,
                           float b)
    asm("_ZN25CTaskSimpleAchieveHeadingC1Efff");
void ExtGoToPointCtor(void* self, int32 moveState,
                      const CVector& target, float radius, bool a,
                      bool b)
    asm("_ZN20CTaskSimpleGoToPointC1EiRK7CVectorfbb");
void ExtFollowPointRouteCtor(void* self, int32 moveState,
                             const CPointRoute& route, int32 a,
                             float radius, float radius2, bool b,
                             bool c, bool d)
    asm("_ZN28CTaskComplexFollowPointRouteC1EiRK11CPointRouteiffbbb");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void ExtAllocateMatrix(void* entity)
    asm("_ZN10CPlaceable14AllocateMatrixEv");
void ExtUpdateMatrix(const void* transform, void* matrix)
    asm("_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix");
float ExtGetRadianAngle(float x1, float y1, float x2, float y2)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
float ExtLimitRadianAngle(float angle)
    asm("_ZN8CGeneral16LimitRadianAngleEf");
bool ExtIsLineOfSightClear(const CVector& start, const CVector& end,
                           bool a, bool b, bool c, bool d, bool e,
                           bool f, bool g)
    asm("_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb");
bool ExtProcessLineOfSight(const CVector& start, const CVector& end,
                           void* colPoint, void** entity, bool a,
                           bool b, bool c, bool d, bool e, bool f,
                           bool g, bool h)
    asm("_ZN6CWorld18ProcessLineOfSightERK7CVectorS2_R9CColPoint"
        "RP7CEntitybbbbbbbb");
void* ExtGetPed(int32 ref) asm("_ZN6CPools6GetPedEi");
int32 ExtGetPedRef(void* ped) asm("_Z14GettPoolPedRefP4CPed");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
extern const float goToTargetRadius
    asm("_ZN15CTaskSimpleGoTo16ms_fTargetRadiusE");
extern const float followTargetRadius
    asm("_ZN28CTaskComplexFollowPointRoute16ms_fTargetRadiusE");
extern int32 stuckCounter
    asm("_ZN16CPedIntelligence27ms_iStaticCounterStuckCountE");
// Weak: resolved from the original binary at integration; host
// tests link with these null instead of stubbing vtables.
extern char vtLookAbout[] asm("_ZTV20CTaskSimpleLookAbout")
    __attribute__((weak));
extern char vtScratchHead[] asm("_ZTV22CTaskSimpleScratchHead")
    __attribute__((weak));
extern char vtHitWall[] asm("_ZTV18CTaskSimpleHitWall")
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

void SetPedFlag(CPed* ped) {
    At<uint64>(ped, 0x58C) |= 0x4000000000ULL;
}
void ClearPedFlag(CPed* ped) {
    At<uint64>(ped, 0x58C) &= ~0x4000000000ULL;
}

// Inlined CPointRoute::AddPoint (TERAMATI): only the upper bound
// is checked, so a negative size would write before the array.
void AddPoint(CPointRoute* route, const CVector& point) {
    if (route->m_iRouteSize <= 7)
        route->m_routePoints[route->m_iRouteSize++] = point;
}

CPointRoute* NewRoute() {
    auto* route = static_cast<CPointRoute*>(
        CPointRoute::operator new(0x64));
    route->m_iRouteSize = 0; // points left uninitialised (quirk)
    return route;
}

// Inline CTaskSimpleScratchHead / CTaskSimpleHitWall: RunAnim
// with the subclass vtable swapped in afterwards.
CTask* MakeScratchHead() {
    void* task = ExtTaskNew(0x30);
    ExtRunAnimCtor(task, 0, 135, 4.0f, 421, "ScratchHead", false);
    At<void*>(task, 0) = vtScratchHead + 0x10;
    return static_cast<CTask*>(task);
}
CTask* MakeHitWall() {
    void* task = ExtTaskNew(0x30);
    ExtRunAnimCtor(task, 0, 38, 4.0f, 411, "HitWall", false);
    At<void*>(task, 0) = vtHitWall + 0x10;
    return static_cast<CTask*>(task);
}
// Inline CTaskSimpleLookAbout.
CTask* MakeLookAbout() {
    void* task = ExtTaskNew(0x40);
    ExtRunTimedAnimCtor(task, 0, 9, 4.0f, -4.0f, 1000, 422,
                        "LookAbout", false);
    At<void*>(task, 0) = vtLookAbout + 0x10;
    return static_cast<CTask*>(task);
}
CTask* MakeStandStill() {
    void* task = ExtTaskNew(0x28);
    ExtStandStillCtor(task, 1000, false, false, 8.0f);
    return static_cast<CTask*>(task);
}

using Self = CTaskComplexWalkRoundBuildingAttempt;

CTask* MakeFollowRoute(const Self* self) {
    void* task = ExtTaskNew(0x50);
    ExtFollowPointRouteCtor(task, self->m_iMoveState, *self->m_pRoute,
                            0, followTargetRadius, followTargetRadius,
                            false, false, true);
    return static_cast<CTask*>(task);
}

// Heading towards the first route point (no size check, quirk).
CTask* MakeAchieveHeading(const Self* self, const CPed* ped) {
    const CVector& pos = EntityPos(ped);
    CVector dir(self->m_pRoute->m_routePoints[0].x - pos.x,
                self->m_pRoute->m_routePoints[0].y - pos.y,
                self->m_pRoute->m_routePoints[0].z - pos.z);
    dir.Normalise();
    const float heading = ExtLimitRadianAngle(
        ExtGetRadianAngle(dir.x, dir.y, 0.0f, 0.0f));
    void* task = ExtTaskNew(0x20);
    ExtAchieveHeadingCtor(task, heading, 1.0f, 0.1f);
    return static_cast<CTask*>(task);
}

// m_vTarget = entity matrix * m_OffsetVector, allocating the
// matrix first when missing (TERAMATI).
void ComputeEntityTarget(const Self* self, CVector& out) {
    void* entity = self->m_TargetEntity;
    void* matrix = At<void*>(entity, 0x18);
    if (!matrix) {
        ExtAllocateMatrix(entity);
        matrix = At<void*>(entity, 0x18);
        ExtUpdateMatrix(static_cast<uint8*>(entity) + 0x8, matrix);
        matrix = At<void*>(entity, 0x18);
    }
    out.FromMultiply(*static_cast<const CMatrix*>(matrix),
                     self->m_OffsetVector);
}

bool LineOfSightClear(const CVector& start, const CVector& end) {
    return ExtIsLineOfSightClear(start, end, true, false, false,
                                 false, false, false, false);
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

const int32 Self::ms_iMaxAttempts = 20;
const float Self::ms_SmallMovedEpsSqr = 4.0f;
const float Self::ms_LargeMovedEpsSqr = 16.0f;

Self::CTaskComplexWalkRoundBuildingAttempt(
    int32 moveState, const CVector& target, const CVector& pos,
    const CVector& normal, bool isHeadOnCollision) {
    m_vTarget = target;
    m_vPos = pos;
    m_vNormal = normal;
    m_vNormal.z = 0.0f; // forced before Normalise (quirk)
    m_TargetEntity = nullptr;
    m_iMoveState = static_cast<int8>(moveState);
    m_bIsHeadOnCollision = isHeadOnCollision ? 1 : 0;
    m_bRouteComplete = 0;
    m_bTrackingEntity = 0;
    m_bCrapRouteComplete = 0;
    m_bGivingUp = 0;
    m_bRouteTaskHasBeenSet = 0;
    m_iAttempts = 0;
    m_vNormal.Normalise();
    m_pRoute = NewRoute();
    m_pCrapRoute = NewRoute();
}

Self::CTaskComplexWalkRoundBuildingAttempt(
    int32 moveState, CEntity* entity, const CVector& offset,
    const CVector& pos, const CVector& normal,
    bool isHeadOnCollision) {
    m_vPos = pos;
    m_vNormal = normal;
    m_vNormal.z = 0.0f;
    m_TargetEntity = entity;
    m_OffsetVector = offset;
    m_iMoveState = static_cast<int8>(moveState);
    m_bIsHeadOnCollision = isHeadOnCollision ? 1 : 0;
    m_bRouteComplete = 0;
    m_bTrackingEntity = 1;
    m_bCrapRouteComplete = 0;
    m_bGivingUp = 0;
    m_bRouteTaskHasBeenSet = 0;
    m_iAttempts = 0;
    m_vNormal.Normalise();
    m_pRoute = NewRoute();
    m_pCrapRoute = NewRoute();
    ExtRegisterReference(m_TargetEntity,
                         reinterpret_cast<void**>(&m_TargetEntity));
}

Self::~CTaskComplexWalkRoundBuildingAttempt() {
    if (m_pRoute)
        CPointRoute::operator delete(m_pRoute);
    if (m_pCrapRoute)
        CPointRoute::operator delete(m_pCrapRoute);
    if (m_TargetEntity)
        ExtCleanUpOldReference(
            m_TargetEntity,
            reinterpret_cast<void**>(&m_TargetEntity));
}

CTask* Self::Clone() const {
    return new Self(static_cast<uint8>(m_iMoveState), m_vTarget,
                    m_vPos, m_vNormal, m_bIsHeadOnCollision != 0);
}

int32 Self::GetTaskType() const { return 509; }

bool Self::MakeAbortable(CPed* ped, int32 priority,
                         const CEvent* event) {
    const bool aborted =
        m_pSubTask->MakeAbortable(ped, priority, event);
    if (aborted)
        ClearPedFlag(ped);
    return aborted;
}

CTask* Self::CreateNextSubTask(CPed* ped) {
    if (m_bGivingUp) {
        ClearPedFlag(ped);
        return nullptr;
    }
    switch (m_pSubTask->GetTaskType()) {
    case 411:
    case 421:
    case 422:
    case 900:
        return m_bRouteComplete ? MakeAchieveHeading(this, ped)
                                : MakeLookAbout();
    case 902:
        return MakeFollowRoute(this);
    case 905: // finishes without clearing the ped flag (quirk)
        return nullptr;
    default: // includes 203
        ClearPedFlag(ped);
        return nullptr;
    }
}

CTask* Self::CreateSubTask(int32 type, CPed* ped) const {
    switch (type) {
    case 203:
        return MakeStandStill();
    case 411:
        return MakeHitWall();
    case 421:
        return MakeScratchHead();
    case 422:
        return MakeLookAbout();
    case 900: {
        void* task = ExtTaskNew(0x38);
        ExtGoToPointCtor(task, m_iMoveState, m_vTarget,
                         goToTargetRadius, false, false);
        return static_cast<CTask*>(task);
    }
    case 902:
        return MakeAchieveHeading(this, ped);
    case 905:
        return MakeFollowRoute(this);
    default:
        return nullptr;
    }
}

CTask* Self::CreateFirstSubTask(CPed* ped) {
    if (m_bTrackingEntity) {
        if (!m_TargetEntity) {
            ClearPedFlag(ped);
            return nullptr;
        }
        ComputeEntityTarget(this, m_vTarget);
    }
    SetPedFlag(ped);
    if (m_iMoveState >= 1 && m_iMoveState <= 4)
        return MakeScratchHead();
    if (m_iMoveState == 6 || m_iMoveState == 7)
        return MakeHitWall();
    ClearPedFlag(ped); // move state 0/5/>=8: no subtask (quirk)
    return nullptr;
}

void Self::ComputeMoveDir(const CPed& ped, CVector& moveDir) const {
    moveDir = m_vNormal;
    const CVector& pos = EntityPos(&ped);
    const float dx = m_vTarget.x - pos.x;
    const float dy = m_vTarget.y - pos.y;
    // The z term of the dot product is multiplied by 0 (quirk).
    const float dot = dx * m_vNormal.x + dy * m_vNormal.y;
    moveDir.x = dx - m_vNormal.x * dot;
    moveDir.y = dy - m_vNormal.y * dot;
    moveDir.z = 0.0f;
    const float lenSqr =
        moveDir.x * moveDir.x + moveDir.y * moveDir.y;
    if (!(lenSqr >= 1e-8f)) {
        // Matrix right vector, dereferenced without a null
        // check (quirk).
        moveDir = At<CVector>(At<void*>(&ped, 0x18), 0);
    } else {
        moveDir.Normalise();
    }
}

void Self::AddNormalToMoveDir(CVector& moveDir) const {
    moveDir.x += m_vNormal.x * 0.35f;
    moveDir.y += m_vNormal.y * 0.35f;
    moveDir.z += m_vNormal.z * 0.35f;
}

void Self::ComputeRoute(const CPed& ped) {
    m_pRoute->m_iRouteSize = 0;
    m_iAttempts = static_cast<int8>(
        static_cast<uint8>(m_iAttempts) + 1);
    if (m_iAttempts > ms_iMaxAttempts - 1) {
        if (!m_bCrapRouteComplete)
            ComputeCrapRoute(ped);
        m_pRoute->m_iRouteSize = m_pCrapRoute->m_iRouteSize;
        for (int32 i = 0; i < m_pRoute->m_iRouteSize; ++i)
            m_pRoute->m_routePoints[i] =
                m_pCrapRoute->m_routePoints[i];
        m_bRouteComplete = 1;
        return;
    }

    int32 failures = 0;
    const int32 maxFailures = m_bIsHeadOnCollision + 1;
    int32 dir = 1;
    for (;;) {
        CVector moveDir;
        ComputeMoveDir(ped, moveDir);
        const float scale =
            std::rand() * (1.0f / 2147483648.0f) * 0.4f - 0.2f +
            static_cast<float>(m_iAttempts);
        CVector vec(moveDir.x * scale * static_cast<float>(dir),
                    moveDir.y * scale * static_cast<float>(dir),
                    moveDir.z * scale * static_cast<float>(dir));
        AddNormalToMoveDir(vec);
        vec.Normalise();
        const CVector end(m_vPos.x + vec.x, m_vPos.y + vec.y,
                          m_vPos.z + vec.z - 0.5f);
        const CVector start(end.x - vec.x * 0.7f,
                            end.y - vec.y * 0.7f,
                            end.z - vec.z * 0.7f);
        CVector pedStart = EntityPos(&ped);
        pedStart.z -= 0.5f;
        // Head-on collisions try both directions (+1, then -1);
        // otherwise a single +1 attempt (TERAMATI).
        const int32 nextDir = dir + m_bIsHeadOnCollision - 3;

        if (!LineOfSightClear(pedStart, end)) {
            ++failures;
            dir = nextDir;
            if (dir > -2)
                continue;
            break;
        }
        if (LineOfSightClear(end, m_vTarget)) {
            AddPoint(m_pRoute, end);
            m_bRouteComplete = 1;
            return;
        }
        const CVector end2(end.x - 2.0f * m_vNormal.x,
                           end.y - 2.0f * m_vNormal.y,
                           end.z - 2.0f * m_vNormal.z);
        const CVector start2(start.x - 2.0f * m_vNormal.x,
                             start.y - 2.0f * m_vNormal.y,
                             start.z - 2.0f * m_vNormal.z);
        if (LineOfSightClear(end, end2) &&
            LineOfSightClear(start, start2)) {
            if (!m_bCrapRouteComplete) {
                m_pCrapRoute->m_iRouteSize = 0;
                AddPoint(m_pCrapRoute, end);
                AddPoint(m_pCrapRoute, end2);
                m_bCrapRouteComplete = 1;
            }
            if (LineOfSightClear(end2, m_vTarget)) {
                AddPoint(m_pRoute, end);
                AddPoint(m_pRoute, end2);
                m_bRouteComplete = 1;
                // Falls through to the next direction instead of
                // returning (quirk, TERAMATI).
            }
        }
        dir = nextDir;
        if (dir > -2)
            continue;
        break;
    }
    // Every direction blocked on the first attempt: jump
    // straight to the crap route next time.
    if (failures == maxFailures && m_iAttempts == 1)
        m_iAttempts = static_cast<int8>(ms_iMaxAttempts);
}

void Self::ComputeCrapRoute(const CPed& ped) {
    const float normalScale =
        std::rand() * (1.0f / 2147483648.0f) + 1.0f;
    const CVector cross =
        ExtCrossProduct(m_vNormal, CVector(0.0f, 0.0f, 1.0f));
    const float crossScale =
        std::rand() * (1.0f / 2147483648.0f) * 2.0f - 1.0f;
    const CVector& pos = EntityPos(&ped);
    CVector point(pos.x + cross.x * crossScale +
                      m_vNormal.x * normalScale,
                  pos.y + cross.y * crossScale +
                      m_vNormal.y * normalScale,
                  pos.z - 0.5f + cross.z * crossScale +
                      m_vNormal.z * normalScale);
    CVector start = pos;
    start.z -= 0.5f;
    alignas(8) char colPoint[0x30]; // CColPoint, position at +0
    void* hitEntity = nullptr;
    if (ExtProcessLineOfSight(start, point, colPoint, &hitEntity,
                              true, false, false, false, false,
                              false, false, false)) {
        const CVector& hitPos =
            *reinterpret_cast<const CVector*>(colPoint);
        CVector diff(hitPos.x - start.x, hitPos.y - start.y,
                     hitPos.z - start.z);
        if (diff.NormaliseAndMag() < 0.35f)
            return; // no point, crap route stays incomplete
        point = CVector(hitPos.x - diff.x * 0.35f,
                        hitPos.y - diff.y * 0.35f,
                        hitPos.z - diff.z * 0.35f);
    }
    AddPoint(m_pCrapRoute, point);
    m_bCrapRouteComplete = 1;
}

CTask* Self::ControlSubTask(CPed* ped) {
    if (m_bGivingUp)
        return m_pSubTask;
    if (m_bTrackingEntity) {
        if (!m_TargetEntity) {
            m_bGivingUp = 1;
            return MakeStandStill();
        }
        CVector target;
        ComputeEntityTarget(this, target);
        const float dx = target.x - m_vTarget.x;
        const float dy = target.y - m_vTarget.y;
        const float dz = target.z - m_vTarget.z;
        // m_vTarget itself is not updated here (quirk).
        if (!(dx * dx + dy * dy + dz * dz <= ms_LargeMovedEpsSqr)) {
            m_bGivingUp = 1;
            return MakeStandStill();
        }
    }
    if (!m_bRouteComplete) {
        ComputeRoute(*ped);
    } else if (!m_bRouteTaskHasBeenSet) {
        if (m_pSubTask->MakeAbortable(ped, 1, nullptr)) {
            m_bRouteTaskHasBeenSet = 1;
            if (m_pRoute->m_iRouteSize == 0) {
                m_bGivingUp = 1;
                return MakeHitWall();
            }
            return MakeFollowRoute(this);
        }
    }
    CTask* subTask = m_pSubTask;
    if (subTask->GetTaskType() != 905)
        return subTask;
    void* intelligence = At<void*>(ped, 0x538);
    if (At<int32>(intelligence, 0x414) <= stuckCounter)
        return subTask;
    if (subTask->MakeAbortable(ped, 1, nullptr)) {
        m_bGivingUp = 1;
        return MakeHitWall();
    }
    return subTask;
}

void Self::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 509) {
        ExtClassSerializeError(509, GetTaskType());
        return;
    }
    int32 entityRef = -1;
    if (m_TargetEntity &&
        (At<uint8>(m_TargetEntity, 0x5A) & 7) == 3)
        entityRef = ExtGetPedRef(m_TargetEntity);
    SaveValue<int32>(entityRef);
    SaveValue<int8>(m_iMoveState);
    SaveValue<CVector>(m_vTarget);
    SaveValue<CVector>(m_vPos);
    SaveValue<CVector>(m_vNormal);
    SaveValue<CVector>(m_OffsetVector);
    SaveValue<uint8>(static_cast<uint8>(m_bIsHeadOnCollision));
}

CTask* Self::CreateTask() {
    const int32 entityRef = LoadValue<int32>();
    void* entity = entityRef == -1 ? nullptr : ExtGetPed(entityRef);
    const int8 moveState = LoadValue<int8>();
    const CVector target = LoadValue<CVector>();
    const CVector pos = LoadValue<CVector>();
    const CVector normal = LoadValue<CVector>();
    const CVector offset = LoadValue<CVector>();
    const uint8 isHeadOnCollision = LoadValue<uint8>();
    if (entity)
        return new Self(moveState, static_cast<CEntity*>(entity),
                        offset, pos, normal,
                        isHeadOnCollision != 0);
    // The loaded offset is discarded on this path (quirk).
    return new Self(moveState, target, pos, normal,
                    isHeadOnCollision != 0);
}
