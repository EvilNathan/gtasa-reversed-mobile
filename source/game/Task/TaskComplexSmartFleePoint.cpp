#include "TaskComplexSmartFleePoint.h"

#include <cstddef>
#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Ped field offsets:
// +0x08 position (when no matrix), +0x18 matrix ptr (position
// at matrix+0x30), +0x538 intelligence ptr (current primary
// task at +0x28, name INFERENSI), +0x585 flag byte (bit 0 = in
// vehicle, INFERENSI), +0x708 vehicle ptr. Subtask field
// offsets: wander move state at +0x18; leave-any-car int at
// +0x18 and int16 0x100 at +0x1C (names BELUM TERBUKTI).

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void ExtWanderContinueFrom(void* wander, const void* other)
    asm("_ZN18CTaskComplexWander12ContinueFromERKS_");
uint16 ExtGetNodeHeadingFromVector(float x, float y)
    asm("_ZN8CGeneral24GetNodeHeadingFromVectorEff");
void ExtSequenceCtor(void* self)
    asm("_ZN20CTaskComplexSequenceC1Ev");
void ExtRunAnimCtor(void* self, int32 group, int32 anim,
                    float blend, bool flag)
    asm("_ZN18CTaskSimpleRunAnimC1E12AssocGroupId11AnimationIdfb");
void ExtSequenceAddTask(void* sequence, void* task)
    asm("_ZN20CTaskComplexSequence7AddTaskEP5CTask");
void ExtTiredCtor(void* self, int32 time)
    asm("_ZN16CTaskSimpleTiredC1Ei");
void ExtStandStillCtor(void* self, int32 time, bool a, bool b,
                       float blend)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void ExtWanderCtor(void* self, int32 moveState, uint8 dir,
                   bool sensibly, float targetRadius)
    asm("_ZN18CTaskComplexWanderC2Eihbf");
void ExtPedSay(void* ped, uint16 phrase, uint32 arg, float volume,
               uint8 a, uint8 b, uint8 c)
    asm("_ZN4CPed3SayEtjfhhh");
void ExtWanderSetDir(void* wander, int32 dir)
    asm("_ZN18CTaskComplexWander6SetDirEi");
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
extern const float wanderTargetRadius
    asm("_ZN18CTaskComplexWander16ms_fTargetRadiusE");
// Weak: resolved from the original binary at integration; host
// tests link with these null instead of stubbing vtables.
extern char vtLeaveAnyCar[] asm("_ZTV23CTaskComplexLeaveAnyCar")
    __attribute__((weak));
extern char vtWanderFlee[] asm("_ZTV22CTaskComplexWanderFlee")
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

const CVector& PedPos(const void* ped) {
    void* matrix = At<void*>(ped, 0x18);
    const uint8* base = matrix
        ? static_cast<const uint8*>(matrix) + 0x30
        : reinterpret_cast<const uint8*>(ped) + 0x8;
    return *reinterpret_cast<const CVector*>(base);
}

using Self = CTaskComplexSmartFleePoint;

// CTaskTimer::Start inlined: m_bIsStopped is NOT cleared
// (quirk, TERAMATI at every call site here).
void StartTimer(Self* self, int32 duration) {
    self->m_timer.m_bIsActive = 1;
    self->m_timer.m_iStartTime = timeInMilliseconds;
    self->m_timer.m_iDuration = duration;
}

CTask* MakeStandStill() {
    void* task = ExtTaskNew(0x28);
    ExtStandStillCtor(task, 0, false, false, 8.0f);
    return static_cast<CTask*>(task);
}

float DistSqr(const CVector& a, const CVector& b) {
    const float dx = a.x - b.x;
    const float dy = a.y - b.y;
    const float dz = a.z - b.z;
    // Original accumulates y, then x, then z (TERAMATI).
    return dz * dz + (dx * dx + dy * dy);
}

} // namespace

const float Self::ms_fSafeDistance = 60.0f;
const int32 Self::ms_iFleeTime = 1000000;
const int32 Self::ms_iRecoveryTime = 2000;

Self::CTaskComplexSmartFleePoint(const CVector& fleePos, bool scream,
                                 float safeDistance, int32 fleeTime) {
    m_vFleePos = fleePos;
    m_bScream = scream;
    m_iFleeTime = fleeTime;
    m_fSafeDistance = safeDistance;
    m_iMoveState = 7;
    m_timer.m_iStartTime = 0;
    m_timer.m_iDuration = 0;
    m_timer.m_bIsActive = 0;
    m_timer.m_bIsStopped = 0;
    m_iFleeDir = 0;
    m_bNewFleePoint = false;
    if (fleeTime != -1)
        StartTimer(this, fleeTime);
}

Self::~CTaskComplexSmartFleePoint() = default;

CTask* Self::Clone() const {
    return new Self(m_vFleePos, m_bScream, m_fSafeDistance,
                    m_iFleeTime);
}

int32 Self::GetTaskType() const { return 910; }

bool Self::MakeAbortable(CPed* ped, int32 priority,
                         const CEvent* event) {
    if (priority == 0) {
        m_iFleeTime = -1;
        StartTimer(this, -1);
    }
    // No null check on the subtask (quirk, TERAMATI).
    return m_pSubTask->MakeAbortable(ped, priority, event);
}

void Self::SetDefaultTaskWanderDir(CPed* ped) const {
    void* intelligence = At<void*>(ped, 0x538);
    CTask* primary = At<CTask*>(intelligence, 0x28);
    if (primary && primary->GetTaskType() == 912)
        ExtWanderContinueFrom(primary, m_pSubTask);
}

uint8 Self::ComputeFleeDir(CPed* ped) const {
    const CVector& pos = PedPos(ped);
    return static_cast<uint8>(ExtGetNodeHeadingFromVector(
        pos.x - m_vFleePos.x, pos.y - m_vFleePos.y));
}

CTask* Self::CreateSubTask(int32 type, CPed* ped) {
    switch (type) {
    case 203: {
        SetDefaultTaskWanderDir(ped);
        return MakeStandStill();
    }
    case 244: {
        if (m_iMoveState != 6)
            return nullptr;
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
    case 714: {
        void* task = ExtTaskNew(0x20);
        ExtComplexCtor(task);
        At<int32>(task, 0x18) = 0;
        At<int16>(task, 0x1C) = 0x100;
        At<void*>(task, 0) = vtLeaveAnyCar + 0x10;
        return static_cast<CTask*>(task);
    }
    case 912: {
        void* task = ExtTaskNew(0x38);
        ExtWanderCtor(task, m_iMoveState, m_iFleeDir, false,
                      wanderTargetRadius);
        At<void*>(task, 0) = vtWanderFlee + 0x10;
        return static_cast<CTask*>(task);
    }
    default:
        return nullptr;
    }
}

CTask* Self::CreateNextSubTask(CPed* ped) {
    // No null check on the subtask (quirk, TERAMATI).
    switch (m_pSubTask->GetTaskType()) {
    case 203:
        return CreateSubTask(244, ped);
    case 244:
        return CreateSubTask(1302, ped); // yields nullptr
    case 714:
        m_iFleeDir = ComputeFleeDir(ped);
        return CreateSubTask(912, ped);
    default:
        return nullptr;
    }
}

CTask* Self::CreateFirstSubTask(CPed* ped) {
    m_vStartPos = PedPos(ped);
    if ((At<uint8>(ped, 0x585) & 1) && At<void*>(ped, 0x708))
        return CreateSubTask(714, ped);
    m_iFleeDir = ComputeFleeDir(ped);
    return CreateSubTask(912, ped);
}

CTask* Self::ControlSubTask(CPed* ped) {
    CTask* result;
    if (m_pSubTask->GetTaskType() == 912) {
        if (m_bScream)
            ExtPedSay(ped, 347, 0, 0.1f, 0, 0, 0);
        At<int32>(m_pSubTask, 0x18) = m_iMoveState;
        if (m_bNewFleePoint) {
            m_bNewFleePoint = false;
            if (m_timer.m_bIsActive)
                StartTimer(this, m_iFleeTime);
            const uint8 dir = ComputeFleeDir(ped);
            if (dir != m_iFleeDir) {
                m_iFleeDir = dir;
                ExtWanderSetDir(m_pSubTask, dir);
            }
            result = m_pSubTask;
        } else {
            bool finished = false;
            if (m_timer.m_bIsActive) {
                // CTaskTimer::IsOutOfTime inlined: a stopped
                // timer is restarted from now and unstopped,
                // the comparison is unsigned (quirks, TERAMATI).
                if (m_timer.m_bIsStopped) {
                    m_timer.m_bIsStopped = 0;
                    m_timer.m_iStartTime = timeInMilliseconds;
                }
                finished =
                    static_cast<uint32>(m_timer.m_iStartTime +
                                        m_timer.m_iDuration) <=
                    static_cast<uint32>(timeInMilliseconds);
            }
            if (!finished) {
                const CVector& pos = PedPos(ped);
                const float safeSqr =
                    m_fSafeDistance * m_fSafeDistance;
                finished = DistSqr(m_vFleePos, pos) > safeSqr &&
                           DistSqr(m_vStartPos, pos) > safeSqr;
            }
            if (finished) {
                SetDefaultTaskWanderDir(ped);
                result = MakeStandStill();
            } else {
                result = m_pSubTask;
            }
        }
    } else {
        if (ExtIsLooking(ikChainMan, ped))
            ExtAbortLookAt(ikChainMan, ped, 250);
        result = m_pSubTask;
    }
    if (m_iMoveState == 6 && !ExtIsLooking(ikChainMan, ped)) {
        // (rand() & 0xFFFF) * 2^-16 * 100 truncated; look at the
        // flee point only when that lands at 5 or below.
        const int32 roll = static_cast<int32>(
            static_cast<float>(std::rand() & 0xFFFF) *
            1.52587890625e-05f * 100.0f);
        if (roll <= 5)
            ExtLookAt(ikChainMan, "TaskSmartFleePoint", ped,
                      nullptr, 2000, -1, &m_vFleePos, 0, 0.25f, 500,
                      3, 0);
    }
    return result;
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
