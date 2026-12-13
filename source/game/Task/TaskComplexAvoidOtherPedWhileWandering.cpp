#include "TaskComplexAvoidOtherPedWhileWandering.h"

#include <cmath>
#include <cstdlib>
#include <cstring>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Ped field offsets:
// +0x08 position (when no matrix), +0x18 matrix ptr (position at
// matrix+0x30, forward vector at matrix+0x10), +0x68 velocity
// xy, +0x538 intelligence ptr (task manager at +0x08, nearby-ped
// array of 16 at +0x228, stuck counter int at +0x414), +0x58C
// flags qword (bit 38 set while avoiding). Gang follower task:
// leader ped ptr at +0x20 (field names BELUM TERBUKTI).

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void ExtStandStillCtor(void* self, int32 time, bool a, bool b,
                       float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
bool ExtGetIsOnScreen(void* entity)
    asm("_ZN7CEntity13GetIsOnScreenEv");
bool ExtComputeRouteRoundSphere(const void* ped,
                                const CColSphere& sphere,
                                const CVector& start,
                                const CVector& target,
                                CVector& newTarget,
                                CVector& detourTarget)
    asm("_ZN20CPedGeometryAnalyser23ComputeRouteRoundSphere"
        "ERK4CPedRK10CColSphereRK7CVectorS8_RS6_S9_");
bool ExtAreInSameGroup(const void* ped, const void* other)
    asm("_ZN10CPedGroups14AreInSameGroupEPK4CPedS2_");
bool ExtIsLooking(void* ik, void* ped)
    asm("_ZN16IKChainManager_c9IsLookingEP4CPed");
void ExtAbortLookAt(void* ik, void* ped, int32 time)
    asm("_ZN16IKChainManager_c11AbortLookAtEP4CPedi");
void* ExtGetLookAtEntity(void* ik, void* ped)
    asm("_ZN16IKChainManager_c15GetLookAtEntityEP4CPed");
void ExtLookAt(void* ik, const char* name, void* ped, void* entity,
               int32 a, int32 b, CVector* vec, uint8 c, float d,
               int32 e, int32 f, uint8 g)
    asm("_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3dhfiih");
void* ExtGetPad(int32 pad) asm("_ZN4CPad6GetPadEi");
void* ExtFindPlayerPed(int32 id) asm("_Z13FindPlayerPedi");
void* ExtGetTaskSecondary(const void* taskManager, int32 slot)
    asm("_ZNK12CTaskManager16GetTaskSecondaryEi");
void* ExtGetSimplestActiveTask(const void* taskManager)
    asm("_ZNK12CTaskManager21GetSimplestActiveTaskEv");
void* ExtFindTaskByType(const void* intelligence, int32 type)
    asm("_ZNK16CPedIntelligence14FindTaskByTypeEi");
void ExtCalculateOffsetPosition(void* task, CVector& offset)
    asm("_ZN24CTaskComplexGangFollower23CalculateOffsetPosition"
        "ER7CVector");
bool ExtIsGoToTask(const void* task) asm("_ZN5CTask10IsGoToTaskEPKS_");
void* ExtGetPed(int32 ref) asm("_ZN6CPools6GetPedEi");
int32 ExtGetPedRef(void* ped) asm("_Z14GettPoolPedRefP4CPed");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern char ikChainMan[] asm("g_ikChainMan");
extern float pedIkDiffDot asm("_ZL14g_PedIkDiffDot");
extern const float pedAvoidDistance
    asm("_ZN29CPedPotentialCollisionScanner20ms_fPedAvoidDistanceE");
extern uint8 useDataFence asm("UseDataFence");
extern uint32 timeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern int32 stuckCounter
    asm("_ZN16CPedIntelligence27ms_iStaticCounterStuckCountE");
// Weak: resolved from the original binary at integration; host
// tests link with these null instead of stubbing vtables.
extern char vtGoTo[] asm("_ZTV15CTaskSimpleGoTo")
    __attribute__((weak));
extern char vtGoToPoint[] asm("_ZTV20CTaskSimpleGoToPoint")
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

void ClearPedFlag(CPed* ped) {
    At<uint64>(ped, 0x58C) &= ~0x4000000000ULL;
}

// Inlined CTaskTimer::Start / IsOutOfTime (TERAMATI): Start
// leaves m_bIsStopped untouched; the out-of-time comparison is
// unsigned and a stopped timer restarts its start time.
void TimerStart(CTaskTimer& timer, int32 duration) {
    timer.m_bIsActive = 1;
    timer.m_iStartTime = static_cast<int32>(timeInMilliseconds);
    timer.m_iDuration = duration;
}
bool TimerOutOfTime(CTaskTimer& timer) {
    const uint32 now = timeInMilliseconds;
    if (timer.m_bIsStopped) {
        timer.m_bIsStopped = 0;
        timer.m_iStartTime = static_cast<int32>(now);
    }
    return static_cast<uint32>(timer.m_iStartTime +
                               timer.m_iDuration) <= now;
}

using Self = CTaskComplexAvoidOtherPedWhileWandering;

// Inline CTaskSimpleGoToPoint(moveState, detour, 0.5, false,
// false): GoTo vtable first, then the GoToPoint vtable; the top
// bits of both flag bytes are left untouched (quirk, TERAMATI).
CTask* MakeGoToPoint(const Self* self) {
    void* task = ExtTaskNew(0x38);
    ExtTaskSimpleCtor(task);
    At<void*>(task, 0) = vtGoTo + 0x10;
    At<int32>(task, 0x10) = self->m_iMoveState;
    At<CVector>(task, 0x14) = self->m_vDetourTarget;
    At<float>(task, 0x20) = 0.5f;
    At<uint8>(task, 0x24) &= 0xC0;
    At<void*>(task, 0) = vtGoToPoint + 0x10;
    At<uint8>(task, 0x25) &= 0xE0;
    return static_cast<CTask*>(task);
}

// Route round the sphere from m_vStartPoint to m_vTarget, both
// flattened to the ped's z (TERAMATI).
bool ComputeRoute(Self* self, const CPed& ped,
                  const CColSphere& sphere) {
    const float pedZ = EntityPos(&ped).z;
    const CVector start(self->m_vStartPoint.x, self->m_vStartPoint.y,
                        pedZ);
    const CVector target(self->m_vTarget.x, self->m_vTarget.y, pedZ);
    return ExtComputeRouteRoundSphere(&ped, sphere, start, target,
                                      self->m_vNewTarget,
                                      self->m_vDetourTarget);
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

const float Self::ms_fPedAvoidRadius = 1.05f;
const int32 Self::ms_iPeriod = 200;

Self::CTaskComplexAvoidOtherPedWhileWandering(CPed* otherPed,
                                              const CVector& target,
                                              int32 moveState) {
    m_pOtherPed = otherPed;
    m_vTarget = target;
    m_vDetourTarget = target;
    m_Timer.m_iStartTime = 0;
    m_Timer.m_iDuration = 0;
    m_Timer.m_bIsActive = 0;
    m_Timer.m_bIsStopped = 0;
    m_DontQuitYetTimer.m_iStartTime = 0;
    m_DontQuitYetTimer.m_iDuration = 0;
    m_DontQuitYetTimer.m_bIsActive = 0;
    m_DontQuitYetTimer.m_bIsStopped = 0;
    m_iMoveState = moveState;
    m_bDoingIK = 0;
    m_bWantsToQuit = 0;
    m_bMovingTarget = 0;
    if (m_pOtherPed)
        ExtRegisterReference(
            m_pOtherPed, reinterpret_cast<void**>(&m_pOtherPed));
}

Self::~CTaskComplexAvoidOtherPedWhileWandering() {
    if (m_pOtherPed)
        ExtCleanUpOldReference(
            m_pOtherPed, reinterpret_cast<void**>(&m_pOtherPed));
}

CTask* Self::Clone() const {
    Self* clone = new Self(m_pOtherPed, m_vTarget, m_iMoveState);
    if (m_bMovingTarget)
        clone->m_bMovingTarget = 1;
    return clone;
}

int32 Self::GetTaskType() const { return 917; }

void Self::QuitIK(CPed* ped) {
    if (m_bDoingIK && ExtIsLooking(ikChainMan, ped))
        ExtAbortLookAt(ikChainMan, ped, 250);
}

bool Self::MakeAbortable(CPed* ped, int32 priority,
                         const CEvent* event) {
    if (!m_pSubTask->MakeAbortable(ped, priority, event))
        return false;
    QuitIK(ped);
    ClearPedFlag(ped);
    return true;
}

CTask* Self::CreateNextSubTask(CPed* ped) {
    if (m_pSubTask->GetTaskType() == 203)
        return CreateFirstSubTask(ped);
    QuitIK(ped);
    ClearPedFlag(ped);
    return nullptr;
}

CTask* Self::CreateFirstSubTask(CPed* ped) {
    if (!m_pOtherPed) { // no QuitIK on this path (quirk)
        ClearPedFlag(ped);
        return nullptr;
    }
    m_vStartPoint = EntityPos(ped);
    CColSphere sphere;
    ComputeAvoidSphere(*ped, sphere);
    if (!ComputeRoute(this, *ped, sphere)) {
        QuitIK(ped);
        ClearPedFlag(ped);
        return nullptr;
    }
    At<uint64>(ped, 0x58C) |= 0x4000000000ULL;
    CTask* subTask = MakeGoToPoint(this);
    TimerStart(m_DontQuitYetTimer, 2000);
    return subTask;
}

bool Self::ComputeDetourTarget(const CPed& ped) {
    CColSphere sphere;
    ComputeAvoidSphere(ped, sphere);
    return ComputeRoute(this, ped, sphere);
}

bool Self::ComputeDetourTarget(const CPed& ped, CColSphere& sphere) {
    sphere.m_vecCentre.z = EntityPos(&ped).z; // mutates input
    return ComputeRoute(this, ped, sphere);
}

bool Self::NearbyPedsInSphere(const CPed& ped,
                              const CColSphere& sphere,
                              CPed** nearby, CPed** out) {
    (void)ped;
    bool found = false;
    for (int32 i = 0; i < 16; ++i) {
        CPed* candidate = nearby[i];
        if (!candidate)
            continue;
        CColSphere candidateSphere;
        candidateSphere.Set(ms_fPedAvoidRadius, EntityPos(candidate),
                            0, 0, 255);
        if (!sphere.IntersectSphere(candidateSphere))
            continue;
        for (int32 j = 0; j < 16; ++j) {
            if (!out[j]) {
                found = true;
                nearby[i] = nullptr;
                out[j] = candidate;
                break;
            }
        }
    }
    return found;
}

void Self::ComputeSphere(CColSphere& sphere, CPed** peds) {
    CVector centre(0.0f, 0.0f, 0.0f);
    int32 count = 0;
    for (int32 i = 0; i < 16; ++i) {
        if (!peds[i])
            continue;
        const CVector& pos = EntityPos(peds[i]);
        centre.x += pos.x;
        centre.y += pos.y;
        centre.z += pos.z;
        ++count;
    }
    // count 0: 1/0 is inf and 0*inf makes the centre NaN (quirk).
    const float invCount = 1.0f / static_cast<float>(count);
    centre.x *= invCount;
    centre.y *= invCount;
    centre.z *= invCount;
    float maxDistSqr = 0.0f;
    for (int32 i = 0; i < 16; ++i) {
        if (!peds[i])
            continue;
        const CVector& pos = EntityPos(peds[i]);
        const float dx = pos.x - centre.x;
        const float dy = pos.y - centre.y;
        const float distSqr = dx * dx + dy * dy; // z ignored
        if (distSqr > maxDistSqr)
            maxDistSqr = distSqr;
    }
    sphere.Set(std::sqrt(maxDistSqr) + ms_fPedAvoidRadius, centre, 0,
               0, 255);
}

void Self::ComputeAvoidSphere(const CPed& ped, CColSphere& sphere) {
    // m_pOtherPed is dereferenced without a null check (quirk).
    sphere.Set(ms_fPedAvoidRadius, EntityPos(m_pOtherPed), 0, 0, 255);
    void* intelligence = At<void*>(&ped, 0x538);
    CPed** nearbySource =
        reinterpret_cast<CPed**>(static_cast<uint8*>(intelligence) +
                                 0x228);
    CPed* nearby[16];
    CPed* out[16];
    for (int32 i = 0; i < 16; ++i) {
        CPed* candidate = nearbySource[i];
        // AreInSameGroup is also called with a null candidate.
        nearby[i] = (candidate == m_pOtherPed ||
                     ExtAreInSameGroup(&ped, candidate))
            ? nullptr
            : candidate;
        out[i] = nullptr;
    }
    out[0] = m_pOtherPed;
    while (NearbyPedsInSphere(ped, sphere, nearby, out))
        ComputeSphere(sphere, out);
}

void Self::SetUpIK(CPed* ped) {
    void* pad = ExtGetPad(0);
    if (ExtFindPlayerPed(-1) == ped && At<uint16>(pad, 0x110) == 0)
        return;
    if (!ExtGetIsOnScreen(ped))
        return;
    if (m_bDoingIK)
        return;
    if (ExtGetLookAtEntity(ikChainMan, ped))
        return;
    void* intelligence = At<void*>(ped, 0x538);
    if (ExtGetTaskSecondary(static_cast<uint8*>(intelligence) + 0x8,
                            5))
        return;
    if (m_pParent) {
        if (m_pParent->GetTaskType() == 917)
            return;
        if (m_pParent->GetTaskType() == 939)
            return;
    }
    const CVector& pos = EntityPos(ped);
    CVector dir(m_vTarget.x - pos.x, m_vTarget.y - pos.y,
                m_vTarget.z - pos.z);
    if (dir.x * dir.x + dir.y * dir.y + dir.z * dir.z <= 9.0f)
        return;
    dir.Normalise();
    // Matrix forward vector, dereferenced without a null check.
    const CVector& forward = At<CVector>(At<void*>(ped, 0x18), 0x10);
    const float dot =
        dir.x * forward.x + dir.y * forward.y + dir.z * forward.z;
    if (dot >= pedIkDiffDot)
        return;
    CVector lookPos(m_vTarget.x + dir.x * 2.0f,
                    m_vTarget.y + dir.y * 2.0f,
                    pos.z + dir.z * 2.0f + 0.61f);
    ExtLookAt(ikChainMan, "TaskAvoidOthPed", ped, nullptr, 5000, -1,
              &lookPos, 0, 0.25f, 500, 3, 0);
    m_bDoingIK = 1;
}

CTask* Self::ControlSubTask(CPed* ped) {
    if (!m_pOtherPed) {
        QuitIK(ped);
        ClearPedFlag(ped);
        return nullptr;
    }
    if (m_bWantsToQuit &&
        m_pSubTask->MakeAbortable(ped, 1, nullptr)) {
        QuitIK(ped);
        ClearPedFlag(ped);
        return nullptr;
    }
    if (!m_Timer.m_bIsActive)
        TimerStart(m_Timer, ms_iPeriod);
    SetUpIK(ped);
    if (m_pSubTask->GetTaskType() == 203)
        return m_pSubTask;

    void* intelligence = At<void*>(ped, 0x538);
    if (At<int32>(intelligence, 0x414) > stuckCounter) {
        QuitIK(ped);
        void* task = ExtTaskNew(0x28);
        const int32 time =
            500 + static_cast<int32>(
                      (std::rand() & 0xFFFF) * (1.0f / 65536.0f) *
                      2000.0f);
        ExtStandStillCtor(task, time, false, false, 8.0f);
        return static_cast<CTask*>(task);
    }

    const CVector& pos = EntityPos(ped);
    const CVector& otherPos = EntityPos(m_pOtherPed);
    if (std::fabs(pos.z - otherPos.z) > 3.0f) {
        QuitIK(ped);
        ClearPedFlag(ped);
        return nullptr;
    }
    const float dx = pos.x - otherPos.x;
    const float dy = pos.y - otherPos.y;
    const float distSqr = dx * dx + dy * dy;

    void* otherIntelligence = At<void*>(m_pOtherPed, 0x538);
    void* otherTask = ExtGetSimplestActiveTask(
        static_cast<uint8*>(otherIntelligence) + 0x8);
    if (otherTask && m_DontQuitYetTimer.m_bIsActive &&
        TimerOutOfTime(m_DontQuitYetTimer) &&
        ExtIsGoToTask(otherTask)) {
        // Both matrices dereferenced without a null check.
        const CVector& forward =
            At<CVector>(At<void*>(ped, 0x18), 0x10);
        const CVector& otherForward =
            At<CVector>(At<void*>(m_pOtherPed, 0x18), 0x10);
        const float dot = forward.x * otherForward.x +
                          forward.y * otherForward.y +
                          forward.z * otherForward.z;
        if (dot >= 0.923f && distSqr > 1.0f) {
            const float otherVx = At<float>(m_pOtherPed, 0x68) * 50.0f;
            const float otherVy = At<float>(m_pOtherPed, 0x6C) * 50.0f;
            const float vx = At<float>(ped, 0x68) * 50.0f;
            const float vy = At<float>(ped, 0x6C) * 50.0f;
            const float otherSpeedSqr =
                otherVx * otherVx + otherVy * otherVy;
            const float speedSqr = vx * vx + vy * vy;
            if (otherSpeedSqr + 0.25f >= speedSqr) {
                QuitIK(ped);
                ClearPedFlag(ped);
                return nullptr;
            }
        }
    }

    static const float fMinAvoidDistAndABit =
        std::fma(pedAvoidDistance, pedAvoidDistance, 1.0f);
    if (distSqr > fMinAvoidDistAndABit) {
        QuitIK(ped);
        ClearPedFlag(ped);
        return nullptr;
    }
    if (!m_Timer.m_bIsActive)
        return m_pSubTask;
    if (!TimerOutOfTime(m_Timer))
        return m_pSubTask;
    TimerStart(m_Timer, ms_iPeriod);

    if (m_bMovingTarget) {
        void* gangTask = ExtFindTaskByType(intelligence, 1207);
        if (gangTask) {
            void* leader = At<void*>(gangTask, 0x20);
            if (leader) {
                CVector offset;
                ExtCalculateOffsetPosition(gangTask, offset);
                const CVector& leaderPos = EntityPos(leader);
                m_vTarget = CVector(leaderPos.x + offset.x,
                                    leaderPos.y + offset.y,
                                    leaderPos.z + offset.z);
            }
        }
    }

    CColSphere sphere;
    ComputeAvoidSphere(*ped, sphere);
    if (!ComputeRoute(this, *ped, sphere)) {
        QuitIK(ped);
        ClearPedFlag(ped);
        return nullptr;
    }
    CTask* subTask = m_pSubTask;
    const CVector& subTarget = At<CVector>(subTask, 0x14);
    if (subTarget.x == m_vDetourTarget.x &&
        subTarget.y == m_vDetourTarget.y &&
        subTarget.z == m_vDetourTarget.z &&
        At<float>(subTask, 0x20) == 0.5f)
        return subTask;
    At<CVector>(subTask, 0x14) = m_vDetourTarget;
    At<float>(subTask, 0x20) = 0.5f;
    At<uint8>(subTask, 0x24) = (At<uint8>(subTask, 0x24) & 0xD0) | 0x20;
    return subTask;
}

void Self::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 917) {
        ExtClassSerializeError(917, GetTaskType());
        return;
    }
    // Unconditional, even when m_pOtherPed is null (quirk).
    SaveValue<int32>(ExtGetPedRef(m_pOtherPed));
    SaveValue<int32>(m_iMoveState);
    SaveValue<CVector>(m_vTarget);
}

CTask* Self::CreateTask() {
    const int32 pedRef = LoadValue<int32>();
    void* ped = pedRef == -1 ? nullptr : ExtGetPed(pedRef);
    const int32 moveState = LoadValue<int32>();
    const CVector target = LoadValue<CVector>();
    return new Self(static_cast<CPed*>(ped), target, moveState);
}
