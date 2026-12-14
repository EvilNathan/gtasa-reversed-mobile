#include "TaskComplexTrackEntity.h"

#include <cmath>
#include <cstddef>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Entity/ped field
// offsets: +0x08 position (when no matrix), +0x18 matrix ptr
// (right vector at matrix+0x00, forward at matrix+0x10,
// position at matrix+0x30), +0x5A type bits, +0x68 velocity.
// Ped: +0x550 int read by CreateFirstSubTask (name
// INFERENSI). GoToPointFine subtask fields: +0x14 target,
// +0x20 radius, +0x24 flags, +0x28 move ratio.

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void ExtGoToCtor(void* self, int32 moveState,
                 const CVector& target, float radius)
    asm("_ZN15CTaskSimpleGoToC2EiRK7CVectorf");
void ExtStandStillCtor(void* self, int32 time, bool a, bool b,
                       float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void ExtFollowNodeRouteCtor(void* self, int32 moveState,
                            const CVector& target, float radius,
                            float slowDown, float threshold,
                            bool keepAway, int32 time,
                            bool useBlending)
    asm("_ZN27CTaskComplexFollowNodeRouteC1EiRK7CVectorfffbib");
void ExtAllocateMatrix(void* entity)
    asm("_ZN10CPlaceable14AllocateMatrixEv");
void ExtUpdateMatrix(const void* transform, void* matrix)
    asm("_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix");

extern int32 timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern float timerStep asm("_ZN6CTimer12ms_fTimeStepE");
extern const float goToTargetRadius
    asm("_ZN15CTaskSimpleGoTo16ms_fTargetRadiusE");
extern const float followThreshold
    asm("_ZN27CTaskComplexFollowNodeRoute"
        "35ms_fFollowNodeThresholdHeightChangeE");
// Weak: resolved from the original binary at integration; host
// tests link with this null instead of stubbing the vtable.
extern char vtGoToPointFine[] asm("_ZTV24CTaskSimpleGoToPointFine")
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

// The original checks/allocates twice in CalcTargetPos (the
// second check is dead unless the first allocation left the
// matrix null, in which case reading the right vector faults
// first — kept as written, quirk, TERAMATI).
void* EnsureMatrix(void* entity) {
    if (!At<void*>(entity, 0x18)) {
        ExtAllocateMatrix(entity);
        ExtUpdateMatrix(static_cast<uint8*>(entity) + 0x8,
                        At<void*>(entity, 0x18));
    }
    return At<void*>(entity, 0x18);
}

using Self = CTaskComplexTrackEntity;

// Shared by CalcMoveRatio and its inlined copy in
// ControlSubTask (TERAMATI identical arithmetic).
float UpdateMoveRatio(Self* self) {
    const float distSq = self->m_fDistToTargetSq;
    float ratio;
    if (distSq < 0.04f) {
        ratio = 0.0f;
    } else if (distSq > 25.0f) {
        ratio = 1.0f;
    } else if (distSq < 1.0f) {
        ratio = (std::sqrt(distSq) - 0.2f) * 1.25f * 0.5f;
    } else {
        ratio = std::fma(std::fma(std::sqrt(distSq), 0.25f, -0.25f),
                         0.5f, 0.5f);
    }
    float target = std::sqrt(ratio) * 3.0f;
    if (target > 2.0f && self->m_nMoveState == 0)
        target = 2.0f;
    float current = self->m_fMoveRatio;
    current = target - current > 0.2f ? current + 0.2f : target;
    self->m_fMoveRatio = current;
    self->m_fTargetMoveRatio = target;
    return current;
}

} // namespace

Self::CTaskComplexTrackEntity(CEntity* entity, CVector offsetPos,
                              uint8 moveState, int32 time,
                              float minDist, float maxDist,
                              uint8 trackHeading) {
    m_timer.m_iStartTime = 0;
    m_timer.m_iDuration = 0;
    m_timer.m_bIsActive = 0;
    m_timer.m_bIsStopped = 0;
    m_pEntity = entity;
    m_vOffsetPos = offsetPos;
    m_nMoveState = moveState;
    m_iTime = time;
    m_fMinDist = minDist;
    m_fMaxDist = maxDist;
    m_bTrackHeading = trackHeading;
    // No null check (quirk, TERAMATI).
    ExtRegisterReference(m_pEntity,
                         reinterpret_cast<void**>(&m_pEntity));
    m_fMoveRatio = -1.0f;
}

Self::~CTaskComplexTrackEntity() {
    if (m_pEntity)
        ExtCleanUpOldReference(
            m_pEntity, reinterpret_cast<void**>(&m_pEntity));
}

CTask* Self::Clone() const {
    const int32 time = m_timer.m_bIsActive
        ? m_timer.m_iStartTime + m_timer.m_iDuration - timerMs
        : m_iTime;
    Self* clone = new Self(m_pEntity, m_vOffsetPos, m_nMoveState,
                           time, m_fMinDist, m_fMaxDist,
                           m_bTrackHeading);
    clone->m_fMoveRatio = m_fMoveRatio;
    return clone;
}

int32 Self::GetTaskType() const { return 925; }

bool Self::MakeAbortable(CPed* ped, int32 priority,
                         const CEvent* event) {
    return m_pSubTask->MakeAbortable(ped, priority, event);
}

CTask* Self::CreateNextSubTask(CPed* ped) {
    (void)ped;
    if (!m_pEntity)
        return nullptr;
    if (m_pSubTask && m_pSubTask->GetTaskType() == 203) {
        if (m_fDistToTargetSq < m_fMinDist * m_fMinDist) {
            // Inline CTaskSimpleGoToPointFine: GoTo ctor, then
            // ratio field, then the Fine vtable (TERAMATI).
            void* task = ExtTaskNew(0x30);
            ExtGoToCtor(task, 4, m_vTargetPos, 0.25f);
            At<float>(task, 0x28) = m_fMoveRatio;
            At<void*>(task, 0) = vtGoToPointFine + 0x10;
            return static_cast<CTask*>(task);
        }
        void* task = ExtTaskNew(0x78);
        ExtFollowNodeRouteCtor(task, 6, EntityPos(m_pEntity), 0.5f,
                               0.2f, followThreshold, false, -1,
                               true);
        return static_cast<CTask*>(task);
    }
    void* task = ExtTaskNew(0x28);
    ExtStandStillCtor(task, 50, false, false, 8.0f);
    return static_cast<CTask*>(task);
}

CTask* Self::CreateFirstSubTask(CPed* ped) {
    if (m_fMoveRatio < 0.0f) {
        const int32 state = At<int32>(ped, 0x550);
        m_fMoveRatio = state == 1   ? 0.0f
                       : state == 4 ? 1.0f
                       : state == 6 ? 2.0f
                                    : 3.0f;
    }
    return CreateNextSubTask(ped);
}

CTask* Self::ControlSubTask(CPed* ped) {
    bool abortSubTask = !m_pEntity;
    if (m_pEntity && m_timer.m_bIsActive) {
        if (m_timer.m_bIsStopped) {
            m_timer.m_bIsStopped = 0;
            m_timer.m_iStartTime = timerMs;
        }
        abortSubTask =
            static_cast<uint32>(m_timer.m_iStartTime +
                                m_timer.m_iDuration) <=
            static_cast<uint32>(timerMs);
    }
    if (abortSubTask)
        return m_pSubTask->MakeAbortable(ped, 1, nullptr)
                   ? nullptr
                   : m_pSubTask;

    CalcTargetPos(ped);
    const int32 subType = m_pSubTask->GetTaskType();
    if (subType == 906) {
        if (m_fDistToTargetSq > m_fMaxDist * m_fMaxDist)
            return nullptr;
        if (m_fDistToTargetSq >= m_fMinDist * m_fMinDist)
            return m_pSubTask;
        return m_pSubTask->MakeAbortable(ped, 1, nullptr)
                   ? CreateNextSubTask(ped)
                   : m_pSubTask;
    }
    if (subType != 926)
        return m_pSubTask;
    if (m_fDistToTargetSq >= m_fMinDist * m_fMinDist &&
        m_pSubTask->MakeAbortable(ped, 1, nullptr))
        return CreateNextSubTask(ped);

    const float ratio = UpdateMoveRatio(this);
    void* sub = m_pSubTask;
    if (At<float>(sub, 0x14) != m_vTargetPos.x ||
        At<float>(sub, 0x18) != m_vTargetPos.y ||
        At<float>(sub, 0x1C) != m_vTargetPos.z ||
        At<float>(sub, 0x20) != goToTargetRadius) {
        At<CVector>(sub, 0x14) = m_vTargetPos;
        At<float>(sub, 0x20) = goToTargetRadius;
        At<uint8>(sub, 0x24) =
            (At<uint8>(sub, 0x24) & 0xD0) | 0x20;
    }
    At<float>(sub, 0x28) = ratio;
    return m_pSubTask;
}

void Self::CalcTargetPos(CPed* ped) {
    m_vTargetPos = EntityPos(m_pEntity);
    if (!m_bTrackHeading) {
        m_vTargetPos.x += m_vOffsetPos.x;
        m_vTargetPos.y += m_vOffsetPos.y;
    } else {
        const CVector right = At<CVector>(EnsureMatrix(m_pEntity), 0);
        const CVector forward =
            At<CVector>(EnsureMatrix(m_pEntity), 0x10);
        m_vTargetPos.z = std::fma(right.z, m_vOffsetPos.x,
                                  m_vTargetPos.z);
        const float x = std::fma(right.x, m_vOffsetPos.x,
                                 m_vTargetPos.x);
        const float y = std::fma(right.y, m_vOffsetPos.x,
                                 m_vTargetPos.y);
        m_vTargetPos.x = std::fma(forward.x, m_vOffsetPos.y, x);
        m_vTargetPos.y = std::fma(forward.y, m_vOffsetPos.y, y);
        m_vTargetPos.z = std::fma(forward.z, m_vOffsetPos.y,
                                  m_vTargetPos.z);
    }
    // Vehicle-type entity: lead the target by one time step
    // of its velocity (type bits at +0x5A, TERAMATI).
    if ((At<uint8>(m_pEntity, 0x5A) & 6) == 2) {
        const CVector& velocity = At<CVector>(m_pEntity, 0x68);
        m_vTargetPos.x =
            std::fma(timerStep, velocity.x, m_vTargetPos.x);
        m_vTargetPos.y =
            std::fma(timerStep, velocity.y, m_vTargetPos.y);
        m_vTargetPos.z =
            std::fma(timerStep, velocity.z, m_vTargetPos.z);
    }
    const CVector& pedPos = EntityPos(ped);
    const float dx = m_vTargetPos.x - pedPos.x;
    const float dy = m_vTargetPos.y - pedPos.y;
    m_fDistToTargetSq = std::fma(dx, dx, dy * dy) + 0.0f;
}

void Self::CalcMoveRatio(CPed*) { UpdateMoveRatio(this); }

void Self::SetOffsetPos(CVector offsetPos) {
    m_vOffsetPos = offsetPos;
}

float Self::GetDistToTargetSq() { return m_fDistToTargetSq; }
