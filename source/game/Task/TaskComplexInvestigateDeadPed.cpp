#include "TaskComplexInvestigateDeadPed.h"

#include <cstddef>
#include <cstdlib>

#include "TaskComplexGoToPointAndStandStill.h" // 903 + statics
#include "TaskSimpleAchieveHeading.h"          // 902

// See header. All offsets/addresses/constants TERAMATI from
// the arm64 disassembly unless marked otherwise. Raw field
// offsets used here:
// - CEntity +0x08 position, +0x18 matrix ptr (position at
//   matrix +0x30 when present) — the inlined GetPosition
//   (name INFERENSI).
// - CPed +0x630 int32 passed as the AssocGroupId of the 400
//   run-anim subtask (name BELUM TERBUKTI).
// - CTaskComplexGoToPointAndStandStill subtask +0x1C target
//   CVector, +0x28 target radius, +0x2C slow-down distance,
//   +0x30 flag byte (bit2 set on retarget; the compare skips
//   the radius, so a radius-only change is dropped — the
//   same quirk its own header notes for SetTarget, but
//   unlike that inline version the original here does not
//   touch bit0, TERAMATI).
// Subtask/dead ped are dereferenced without null checks
// where noted, as in the original.

namespace {

extern "C" {
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void ExtLookAt(void* ik, const char* name, void* ped,
               void* entity, int32 time, int32 priority,
               void* pos, uint8 flag, float speed, int32 blend,
               int32 flags, uint8 keep)
    asm("_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3dhfiih");
float ExtGetRadianAngleBetweenPoints(float x1, float y1,
                                     float x2, float y2)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtStandStillCtor(void* self, int32 time, bool flag1,
                       bool flag2, float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void ExtRunAnimCtor(void* self, int32 group, int32 anim,
                    float speed, bool flag)
    asm("_ZN18CTaskSimpleRunAnimC1E12AssocGroupId11AnimationIdfb");
void ExtGoToPointCtor(void* self, int32 moveState,
                      const void* target, float radius,
                      bool flag1, bool flag2)
    asm("_ZN20CTaskSimpleGoToPointC1EiRK7CVectorfbb");
void ExtSignalAtPedCtor(void* self, void* ped, int32 flag,
                        uint8 signal)
    asm("_ZN23CTaskComplexSignalAtPedC1EP4CPedih");
void ExtSay(void* ped, uint16 phrase, uint32 flag, float volume,
            uint8 flag2, uint8 flag3, uint8 flag4)
    asm("_ZN4CPed3SayEtjfhhh");
int32 ExtGettPoolPedRef(void* ped) asm("_Z14GettPoolPedRefP4CPed");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern int32 timeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern uint8 useDataFence asm("UseDataFence");
extern char ikChainMan[] asm("g_ikChainMan");
extern float goToTargetRadius
    asm("_ZN15CTaskSimpleGoTo16ms_fTargetRadiusE");
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}
template <typename T>
T At(const void* base, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + off);
}

using Self = CTaskComplexInvestigateDeadPed;

// Inlined entity position (3 floats).
const float* EntityPos(const void* entity) {
    const void* matrix = At<const void*>(entity, 0x18);
    const uint8* base = static_cast<const uint8*>(
        matrix ? matrix : entity);
    return reinterpret_cast<const float*>(
        base + (matrix ? 0x30 : 0x08));
}

void LookAtDeadPed(Self* self, CPed* ped, int32 time) {
    ExtLookAt(ikChainMan, "TaskInvDeadPed", ped, self->m_pDeadPed,
              time, 5, nullptr, 0, 0.25f, 500, 3, 0);
}

// 203: stand still 1000 ms, looking at the dead ped for the
// same 1000 ms (order TERAMATI: ctor, then LookAt).
CTask* MakeStandStill(Self* self, CPed* ped) {
    void* task = ExtTaskNew(0x28);
    ExtStandStillCtor(task, 1000, false, false, 8.0f);
    LookAtDeadPed(self, ped, 1000);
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

} // namespace

const int32 Self::ms_iMaxSeekTime = 10000;
const int32 Self::ms_iMinLookTime = 5000;
const int32 Self::ms_iMaxLookTime = 7000;

Self::CTaskComplexInvestigateDeadPed(CPed* deadPed)
    : m_pDeadPed(deadPed), m_fTargetHeading(0.0f),
      m_iLookTime(0) {
    m_timer.m_iStartTime = 0;
    m_timer.m_iDuration = 0;
    m_timer.m_bIsActive = 0;
    m_timer.m_bIsStopped = 0;
    // m_timer pad bytes and m_pad4C deliberately untouched.
    if (m_pDeadPed)
        ExtRegisterReference(
            m_pDeadPed,
            reinterpret_cast<void**>(&m_pDeadPed));
}

Self::~CTaskComplexInvestigateDeadPed() {
    if (m_pDeadPed)
        ExtCleanUpOldReference(
            m_pDeadPed,
            reinterpret_cast<void**>(&m_pDeadPed));
}

CTask* Self::Clone() const {
    // Everything but the dead ped resets via the ctor
    // (quirk).
    return new Self(m_pDeadPed);
}

int32 Self::GetTaskType() const { return 600; }

void Self::ComputeTargetPos(CPed* ped, CVector& out) {
    const float* pedPos = EntityPos(ped);
    const float* deadPos = EntityPos(m_pDeadPed);
    CVector dir(pedPos[0] - deadPos[0], pedPos[1] - deadPos[1],
                0.0f);
    dir.Normalise();
    out.x = dir.x * 2.0f + deadPos[0];
    out.y = dir.y * 2.0f + deadPos[1];
    out.z = dir.z * 2.0f + deadPos[2];
}

CTask* Self::CreateNextSubTask(CPed* ped) {
    // m_pSubTask dereferenced unchecked (quirk, TERAMATI).
    switch (m_pSubTask->GetTaskType()) {
    case 203: // stand still finished
        return CreateSubTask(903, ped);
    case 400: // run anim finished
        return CreateSubTask(900, ped);
    case 900: // back at start pos
        return CreateSubTask(1302, ped);
    case 902: // heading achieved: look, then signal
        LookAtDeadPed(this, ped, m_iLookTime);
        return CreateSubTask(1210, ped);
    case 903: { // at target pos: face the dead ped
        const float* deadPos = EntityPos(m_pDeadPed);
        const float* pedPos = EntityPos(ped);
        m_fTargetHeading = ExtGetRadianAngleBetweenPoints(
            deadPos[0], deadPos[1], pedPos[0], pedPos[1]);
        return CreateSubTask(902, ped);
    }
    case 1210: // signal finished
        return CreateSubTask(400, ped);
    default:
        return nullptr;
    }
}

CTask* Self::CreateSubTask(int32 type, CPed* ped) {
    switch (type) {
    case 203:
        return MakeStandStill(this, ped);
    case 400: {
        void* task = ExtTaskNew(0x30);
        ExtRunAnimCtor(task, At<int32>(ped, 0x630), 4, 4.0f,
                       false);
        return static_cast<CTask*>(task);
    }
    case 900: {
        void* task = ExtTaskNew(0x38);
        ExtGoToPointCtor(task, 4, &m_vStartPos, goToTargetRadius,
                         false, false);
        return static_cast<CTask*>(task);
    }
    case 902:
        return new CTaskSimpleAchieveHeading(m_fTargetHeading,
                                             0.5f, 0.2f);
    case 903:
        ComputeTargetPos(ped, m_vTargetPos);
        return new CTaskComplexGoToPointAndStandStill(
            6, m_vTargetPos,
            CTaskComplexGoToPointAndStandStill::ms_fTargetRadius,
            CTaskComplexGoToPointAndStandStill::
                ms_fSlowDownDistance,
            false, false);
    case 1210: {
        void* task = ExtTaskNew(0x28);
        ExtSignalAtPedCtor(task, m_pDeadPed, -1, 0);
        return static_cast<CTask*>(task);
    }
    default:
        return nullptr;
    }
}

CTask* Self::CreateFirstSubTask(CPed* ped) {
    const float* pedPos = EntityPos(ped);
    m_vStartPos = CVector(pedPos[0], pedPos[1], pedPos[2]);
    // Inlined ms_iMinLookTime/ms_iMaxLookTime span (5000 +
    // fraction * 2000); the statics are not read (quirk).
    m_iLookTime =
        5000 + static_cast<int32>(
                   static_cast<float>(std::rand() & 0xFFFF) *
                   1.52587890625e-05f * 2000.0f);
    return MakeStandStill(this, ped);
}

CTask* Self::ControlSubTask(CPed* ped) {
    if (!m_pDeadPed)
        return nullptr;
    // m_pSubTask dereferenced unchecked (quirk, TERAMATI).
    if (m_pSubTask->GetTaskType() == 903) {
        if (m_timer.m_bIsActive) {
            const int32 now = timeInMilliseconds;
            int32 start;
            if (m_timer.m_bIsStopped) {
                // Restart instead of expiring (quirk).
                m_timer.m_bIsStopped = 0;
                start = now;
                m_timer.m_iStartTime = now;
            } else {
                start = m_timer.m_iStartTime;
            }
            if (static_cast<uint32>(start) +
                    static_cast<uint32>(m_timer.m_iDuration) <=
                static_cast<uint32>(now))
                return nullptr;
        }
        CVector newTarget;
        ComputeTargetPos(ped, newTarget);
        const float dx = newTarget.x - m_vTargetPos.x;
        const float dy = newTarget.y - m_vTargetPos.y;
        const float dz = newTarget.z - m_vTargetPos.z;
        if (dx * dx + dy * dy + dz * dz <= 1.0f)
            return m_pSubTask;
        m_vTargetPos = newTarget;
        const float slowDown =
            CTaskComplexGoToPointAndStandStill::
                ms_fSlowDownDistance;
        if (At<float>(m_pSubTask, 0x1C) != newTarget.x ||
            At<float>(m_pSubTask, 0x20) != newTarget.y ||
            At<float>(m_pSubTask, 0x24) != newTarget.z ||
            At<float>(m_pSubTask, 0x2C) != slowDown) {
            At<CVector>(m_pSubTask, 0x1C) = newTarget;
            At<float>(m_pSubTask, 0x28) =
                CTaskComplexGoToPointAndStandStill::
                    ms_fTargetRadius;
            At<float>(m_pSubTask, 0x2C) = slowDown;
            At<uint8>(m_pSubTask, 0x30) |= 4;
        }
        return m_pSubTask;
    }
    // GetTaskType called a second time (quirk, TERAMATI).
    if (m_pSubTask->GetTaskType() == 400)
        ExtSay(ped, 181, 0, 1.0f, 0, 0, 0);
    return m_pSubTask;
}

void Self::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 600) {
        ExtClassSerializeError(600, GetTaskType());
        return;
    }
    SaveValue<int32>(m_pDeadPed ? ExtGettPoolPedRef(m_pDeadPed)
                                : -1);
}
