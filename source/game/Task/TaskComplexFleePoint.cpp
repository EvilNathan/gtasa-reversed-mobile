#include "TaskComplexFleePoint.h"

#include <cmath>
#include <cstddef>
#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Ped field offsets:
// +0x08 position (when no matrix), +0x18 matrix ptr (position
// at matrix+0x30), +0x585 flag byte (bit 0 = in vehicle,
// INFERENSI), +0x708 vehicle ptr. Leave-any-car subtask field
// offsets: int at +0x18 and int16 1 at +0x1C (names BELUM
// TERBUKTI).

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void ExtVectorNormalise(CVector* vec) asm("_ZN7CVector9NormaliseEv");
void ExtSequenceCtor(void* self)
    asm("_ZN20CTaskComplexSequenceC1Ev");
void ExtRunAnimCtor(void* self, int32 group, int32 anim,
                    float blend, bool flag)
    asm("_ZN18CTaskSimpleRunAnimC1E12AssocGroupId11AnimationIdfb");
void ExtSequenceAddTask(void* sequence, void* task)
    asm("_ZN20CTaskComplexSequence7AddTaskEP5CTask");
void ExtTiredCtor(void* self, int32 time)
    asm("_ZN16CTaskSimpleTiredC1Ei");
void ExtGoToPointCtor(void* self, int32 moveState,
                      const CVector& target, float targetRadius,
                      bool a, bool b)
    asm("_ZN20CTaskSimpleGoToPointC1EiRK7CVectorfbb");
void ExtGoToPointAndStandStillCtor(void* self, int32 moveState,
                                   const CVector& target,
                                   float targetRadius,
                                   float slowDownDistance, bool a,
                                   bool b)
    asm("_ZN34CTaskComplexGoToPointAndStandStillC1EiRK7CVectorffbb");
void ExtPedSay(void* ped, uint16 phrase, uint32 arg, float volume,
               uint8 a, uint8 b, uint8 c)
    asm("_ZN4CPed3SayEtjfhhh");
bool ExtIsLooking(void* ik, void* ped)
    asm("_ZN16IKChainManager_c9IsLookingEP4CPed");
void ExtAbortLookAt(void* ik, void* ped, int32 time)
    asm("_ZN16IKChainManager_c11AbortLookAtEP4CPedi");
void ExtLookAt(void* ik, const char* name, void* ped, void* entity,
               int32 a, int32 b, CVector* vec, uint8 c, float d,
               int32 e, int32 f, uint8 g)
    asm("_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3dhfiih");

extern int32 timeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern char ikChainMan[] asm("g_ikChainMan");
extern const float goToTargetRadius
    asm("_ZN15CTaskSimpleGoTo16ms_fTargetRadiusE");
extern const float goToStandStillTargetRadius
    asm("_ZN34CTaskComplexGoToPointAndStandStill16ms_fTargetRadiusE");
extern const float goToStandStillSlowDownDistance
    asm("_ZN34CTaskComplexGoToPointAndStandStill20ms_fSlowDownDistanceE");
// Weak: resolved from the original binary at integration; host
// tests link with this null instead of stubbing the vtable.
extern char vtLeaveAnyCar[] asm("_ZTV23CTaskComplexLeaveAnyCar")
    __attribute__((weak));
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}

const CVector& PedPos(const void* ped) {
    void* matrix = At<void*>(const_cast<void*>(ped), 0x18);
    const uint8* base = matrix
        ? static_cast<const uint8*>(matrix) + 0x30
        : reinterpret_cast<const uint8*>(ped) + 0x8;
    return *reinterpret_cast<const CVector*>(base);
}

using Self = CTaskComplexFleePoint;

// CTaskTimer::Start inlined: m_bIsStopped is NOT cleared
// (quirk, TERAMATI at every call site here).
void StartTimer(Self* self, int32 duration) {
    self->m_timer.m_bIsActive = 1;
    self->m_timer.m_iStartTime = timeInMilliseconds;
    self->m_timer.m_iDuration = duration;
}

CTask* MakeTiredSequence() {
    void* sequence = ExtTaskNew(0x70);
    ExtSequenceCtor(sequence);
    void* runAnim = ExtTaskNew(0x30);
    // Group 0, anim 165, blend 4 (names BELUM TERBUKTI).
    ExtRunAnimCtor(runAnim, 0, 165, 4.0f, false);
    ExtSequenceAddTask(sequence, runAnim);
    void* tired = ExtTaskNew(0x28);
    // 2000 read as an immediate; that it names
    // ms_iRecoveryTime is INFERENSI.
    ExtTiredCtor(tired, 2000);
    ExtSequenceAddTask(sequence, tired);
    return static_cast<CTask*>(sequence);
}

CTask* MakeGoToPoint(const CVector& target) {
    void* task = ExtTaskNew(0x38);
    ExtGoToPointCtor(task, 7, target, goToTargetRadius, false,
                     false);
    return static_cast<CTask*>(task);
}

} // namespace

const float Self::ms_fSafeDistance = 60.0f;
const int32 Self::ms_iFleeTime = 1000000;
const float Self::ms_fThetaRange = 0.33f;
const float Self::ms_fMinDist = 3.0f;
const float Self::ms_fMaxDist = 6.0f;
const int32 Self::ms_iRecoveryTime = 2000;

Self::CTaskComplexFleePoint(const CVector& fleePos, bool scream,
                            float safeDistance, int32 fleeTime) {
    m_vFleePos = fleePos;
    m_iFleeTime = fleeTime;
    m_timer.m_iStartTime = 0;
    m_timer.m_iDuration = 0;
    m_timer.m_bIsActive = 0;
    m_timer.m_bIsStopped = 0;
    m_fSafeDistance = safeDistance;
    m_bScream = scream;
    m_bNewFleePoint = false;
    if (fleeTime != -1)
        StartTimer(this, fleeTime);
}

Self::~CTaskComplexFleePoint() = default;

CTask* Self::Clone() const {
    return new Self(m_vFleePos, m_bScream, m_fSafeDistance,
                    m_iFleeTime);
}

int32 Self::GetTaskType() const { return 908; }

bool Self::MakeAbortable(CPed* ped, int32 priority,
                         const CEvent* event) {
    if (priority == 0) {
        m_iFleeTime = -1;
        StartTimer(this, -1);
    }
    // No null check on the subtask (quirk, TERAMATI).
    return m_pSubTask->MakeAbortable(ped, priority, event);
}

void Self::ComputeTargetPoint(const CPed* ped) {
    const CVector& pos = PedPos(ped);
    CVector dir(pos.x - m_vFleePos.x, pos.y - m_vFleePos.y, 0.0f);
    ExtVectorNormalise(&dir);
    // Literals, not loads of ms_fThetaRange/ms_fMinDist/
    // ms_fMaxDist (TERAMATI); rand() scaled by 2^-31.
    const float theta =
        static_cast<float>(std::rand()) * 4.656612873077393e-10f *
            0.66f -
        0.33f;
    const float cosTheta = std::cos(theta);
    const float sinTheta = std::sin(theta);
    const float dist =
        static_cast<float>(std::rand()) * 4.656612873077393e-10f *
            3.0f +
        3.0f;
    const float cosDx = cosTheta * dir.x;
    const float sinDy = sinTheta * dir.y;
    m_vTargetPos.x = pos.x + dist * (cosDx + sinDy);
    // Not a rotation: y reuses cos*dx - sin*dy (quirk).
    m_vTargetPos.y = pos.y + dist * (cosDx - sinDy);
    m_vTargetPos.z = pos.z + 0.0f;
}

CTask* Self::CreateSubTask(int32 type) {
    switch (type) {
    case 244:
        return MakeTiredSequence();
    case 714: {
        void* task = ExtTaskNew(0x20);
        ExtComplexCtor(task);
        At<int32>(task, 0x18) = 0;
        At<int16>(task, 0x1C) = 1;
        At<void*>(task, 0) = vtLeaveAnyCar + 0x10;
        return static_cast<CTask*>(task);
    }
    case 900:
        return MakeGoToPoint(m_vTargetPos);
    case 903: {
        void* task = ExtTaskNew(0x38);
        ExtGoToPointAndStandStillCtor(
            task, 7, m_vTargetPos, goToStandStillTargetRadius,
            goToStandStillSlowDownDistance, false, false);
        return static_cast<CTask*>(task);
    }
    default:
        return nullptr;
    }
}

CTask* Self::CreateFirstSubTask(CPed* ped) {
    if ((At<uint8>(ped, 0x585) & 1) && At<void*>(ped, 0x708))
        return CreateSubTask(714);
    ComputeTargetPoint(ped);
    return CreateSubTask(900);
}

CTask* Self::CreateNextSubTask(CPed* ped) {
    // First result discarded, subtask not null-checked
    // (quirks, TERAMATI).
    (void)m_pSubTask->GetTaskType();
    switch (m_pSubTask->GetTaskType()) {
    case 903:
        return CreateSubTask(244);
    case 900: {
        ComputeTargetPoint(ped);
        const float dx = m_vTargetPos.x - m_vFleePos.x;
        const float dy = m_vTargetPos.y - m_vFleePos.y;
        const float dz = m_vTargetPos.z - m_vFleePos.z;
        // Original accumulates y, then x, then z (TERAMATI).
        const float distSqr = dz * dz + (dy * dy + dx * dx);
        const float safeSqr = m_fSafeDistance * m_fSafeDistance;
        return CreateSubTask(distSqr > safeSqr ? 903 : 900);
    }
    case 714:
        ComputeTargetPoint(ped);
        return MakeGoToPoint(m_vTargetPos);
    default:
        return nullptr;
    }
}

CTask* Self::ControlSubTask(CPed* ped) {
    CTask* result = m_pSubTask;
    const int32 type = m_pSubTask->GetTaskType();
    if (type == 900 || m_pSubTask->GetTaskType() == 903) {
        if (m_bScream)
            ExtPedSay(ped, 347, 0, 0.1f, 0, 0, 0);
        if (m_bNewFleePoint) {
            m_bNewFleePoint = false;
            // Restarted unconditionally, even when the timer
            // was inactive (TERAMATI; SmartFleePoint checks).
            StartTimer(this, m_iFleeTime);
            result = CreateFirstSubTask(ped);
        } else if (m_timer.m_bIsActive) {
            // CTaskTimer::IsOutOfTime inlined: a stopped timer
            // is restarted from now and unstopped, the
            // comparison is unsigned (quirks, TERAMATI).
            if (m_timer.m_bIsStopped) {
                m_timer.m_bIsStopped = 0;
                m_timer.m_iStartTime = timeInMilliseconds;
            }
            if (static_cast<uint32>(m_timer.m_iStartTime +
                                    m_timer.m_iDuration) <=
                static_cast<uint32>(timeInMilliseconds))
                result = MakeTiredSequence();
        }
        if (!ExtIsLooking(ikChainMan, ped)) {
            // (rand() & 0xFFFF) * 2^-16 * 100 truncated; look
            // at the flee point only when that lands at 5 or
            // below.
            const int32 roll = static_cast<int32>(
                static_cast<float>(std::rand() & 0xFFFF) *
                1.52587890625e-05f * 100.0f);
            if (roll <= 5)
                ExtLookAt(ikChainMan, "TaskFleePoint", ped, nullptr,
                          2000, -1, &m_vFleePos, 0, 0.25f, 500, 3,
                          0);
        }
        return result;
    }
    if (ExtIsLooking(ikChainMan, ped))
        ExtAbortLookAt(ikChainMan, ped, 250);
    return m_pSubTask;
}

void Self::SetFleePosition(const CVector& fleePos,
                           float safeDistance, bool scream) {
    if (m_vFleePos.x != fleePos.x || m_vFleePos.y != fleePos.y ||
        m_vFleePos.z != fleePos.z ||
        m_fSafeDistance != safeDistance) {
        m_vFleePos = fleePos;
        m_fSafeDistance = safeDistance;
        m_bNewFleePoint = true;
    }
    m_bScream = scream;
}
