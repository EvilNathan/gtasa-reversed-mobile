#include "TaskComplexPassObject.h"

#include <cstddef>
#include <cstring>

// See header. All offsets/addresses TERAMATI from the
// arm64 disassembly unless marked otherwise. Entity
// position (inlined GetPosition, TERAMATI): the matrix
// pointer at +0x18, position at matrix+0x30, or at
// entity+0x08 when there is no matrix. A ped's task
// manager is reached as *(ped+0x538) + 8 (TERAMATI; the
// field name is BELUM TERBUKTI). Neither ped nor the
// task-manager pointer is null-checked on those paths
// (quirk).

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
uint8 ExtIsArmPointing(void* ik, int32 arm, void* ped)
    asm("_ZN16IKChainManager_c13IsArmPointingEiP4CPed");
void ExtAbortPointArm(void* ik, int32 arm, void* ped,
                      int32 blendTime)
    asm("_ZN16IKChainManager_c13AbortPointArmEiP4CPedi");
void ExtPointArm(void* ik, const char* name, int32 arm,
                 void* ped, void* entity, int32 bone,
                 const void* pos, float speed, int32 arg,
                 float dist)
    asm("_ZN16IKChainManager_c8PointArmEPciP4CPedP7CEntity"
        "iP5RwV3dfif");
void ExtStandStillCtor(void* self, int32 time, bool a,
                       bool b, float blendRatio)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
uint8 ExtIsPlayer(const void* ped)
    asm("_ZNK4CPed8IsPlayerEv");
void* ExtGetHeldEntity(void* ped)
    asm("_ZN4CPed29GetEntityThatThisPedIsHoldingEv");
void ExtTurnToFaceCtor(void* self, void* entity,
                       float headingChangeRateFrac,
                       float headingTolerance)
    asm("_ZN35CTaskComplexTurnToFaceEntityOrCoordC1"
        "EP7CEntityff");
void* ExtFindActiveTaskByType(const void* manager,
                              int32 type)
    asm("_ZNK12CTaskManager20FindActiveTaskByTypeEi");
void ExtSetTaskSecondary(void* manager, void* task,
                         int32 slot)
    asm("_ZN12CTaskManager16SetTaskSecondaryEP5CTaski");
void ExtDropEntity(void* holdTask, void* ped, bool throwIt)
    asm("_ZN21CTaskSimpleHoldEntity10DropEntityEP4CPedb");
void ExtHoldEntityCtor(void* self, void* entity,
                       const void* pos, uint8 a, uint8 b,
                       int32 anim, int32 group, bool c)
    asm("_ZN21CTaskSimpleHoldEntityC1EP7CEntityPK7CVector"
        "hh11AnimationId12AssocGroupIdb");

extern char gIkChainMan[] asm("g_ikChainMan"); // 0xC98340
extern uint32 timerNow
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern float headingChangeRateFrac
    asm("_ZN25CTaskSimpleAchieveHeading"
        "25ms_fHeadingChangeRateFracE"); // 0x760A14, 0.5f
extern float headingTolerance
    asm("_ZN25CTaskSimpleAchieveHeading"
        "20ms_fHeadingToleranceE"); // 0x760A18, 0.2f
} // extern "C"

template <typename T>
T At(const void* base, std::size_t off) {
    T value;
    std::memcpy(&value,
                static_cast<const uint8*>(base) + off,
                sizeof(T));
    return value;
}

CVector Pos(const void* entity) {
    const void* matrix = At<const void*>(entity, 0x18);
    const uint8* pos =
        matrix ? static_cast<const uint8*>(matrix) + 0x30
               : static_cast<const uint8*>(entity) + 0x8;
    CVector result;
    std::memcpy(&result, pos, sizeof(result));
    return result;
}

// The AbortIK body, inlined at every finish path in the
// original (TERAMATI).
void AbortArm(CPed* ped) {
    if (ExtIsArmPointing(gIkChainMan, 0, ped))
        ExtAbortPointArm(gIkChainMan, 0, ped, 500);
}

using Self = CTaskComplexPassObject;

} // namespace

Self::CTaskComplexPassObject(CPed* ped, uint8 isPasser)
    : m_pPed(ped), m_isPasser(isPasser) {
    m_timer.m_iStartTime = 0;
    m_timer.m_iDuration = 0;
    m_timer.m_bIsActive = 0;
    m_timer.m_bIsStopped = 0;
    if (m_pPed)
        ExtRegisterReference(
            m_pPed, reinterpret_cast<void**>(&m_pPed));
}

Self::~CTaskComplexPassObject() {
    // m_pEntity's reference is never cleaned up (quirk).
    if (m_pPed)
        ExtCleanUpOldReference(
            m_pPed, reinterpret_cast<void**>(&m_pPed));
}

CTask* Self::Clone() const {
    // Inline ctor in the original: the clone registers
    // the same ped again (TERAMATI).
    return new Self(m_pPed, m_isPasser);
}

int32 Self::GetTaskType() const { return 1211; }

bool Self::MakeAbortable(CPed* ped, int32, const CEvent*) {
    AbortArm(ped);
    return true;
}

void Self::AbortIK(CPed* ped) { AbortArm(ped); }

CTask* Self::CreateNextSubTask(CPed* ped) {
    if (m_pPed) {
        // Subtask dereferenced unchecked (quirk).
        if (m_pSubTask->GetTaskType() == 920) {
            ExtPointArm(gIkChainMan,
                        "CTaskComplexPassObject", 0, ped,
                        nullptr, -1, &m_targetPos, 0.25f,
                        250, 30.0f);
            void* task = ExtTaskNew(0x28);
            ExtStandStillCtor(task, 999999, false, false,
                              8.0f);
            return static_cast<CTask*>(task);
        }
    }
    AbortArm(ped);
    return nullptr;
}

CTask* Self::CreateFirstSubTask(CPed* ped) {
    if (!m_pPed || (ExtIsPlayer(ped) & 1) ||
        (ExtIsPlayer(m_pPed) & 1)) {
        AbortArm(ped);
        return nullptr;
    }
    // The passer's held entity, recorded and registered
    // before the distance check (quirk: kept on failure).
    CPed* passer = m_isPasser ? ped : m_pPed;
    m_pEntity = static_cast<CEntity*>(
        ExtGetHeldEntity(passer));
    if (m_pEntity)
        ExtRegisterReference(
            m_pEntity,
            reinterpret_cast<void**>(&m_pEntity));

    const CVector otherPos = Pos(m_pPed);
    const CVector pedPos = Pos(ped);
    const float dx = otherPos.x - pedPos.x;
    const float dy = otherPos.y - pedPos.y;
    const float dz = otherPos.z - pedPos.z;
    float distSq = dy * dy;
    distSq = dx * dx + distSq;
    distSq = dz * dz + distSq;
    // b.le in the original: NaN also takes the close
    // branch (quirk).
    if (distSq > 2.25f) {
        AbortArm(ped);
        return nullptr;
    }

    // Timer start; m_bIsStopped is not cleared (quirk).
    m_timer.m_bIsActive = 1;
    m_timer.m_iStartTime = static_cast<int32>(timerNow);
    m_timer.m_iDuration = 1000;

    // Beyond the other ped, not the midpoint (quirk).
    const CVector otherPosAgain = Pos(m_pPed);
    m_targetPos.x = dx * 0.5f + otherPosAgain.x;
    m_targetPos.y = dy * 0.5f + otherPosAgain.y;
    m_targetPos.z = dz * 0.5f + otherPosAgain.z;

    void* task = ExtTaskNew(0x38);
    const float rate = headingChangeRateFrac;
    const float tolerance = headingTolerance;
    ExtTurnToFaceCtor(task, m_pPed, rate, tolerance);
    return static_cast<CTask*>(task);
}

CTask* Self::ControlSubTask(CPed* ped) {
    if (!m_pPed) {
        AbortArm(ped);
        return nullptr;
    }
    if (m_timer.m_bIsActive) {
        // Inlined IsOutOfTime (TERAMATI): a stopped timer
        // restarts from now and clears the stopped flag;
        // the comparison is unsigned.
        uint32 start;
        uint32 now;
        if (m_timer.m_bIsStopped) {
            m_timer.m_bIsStopped = 0;
            now = timerNow;
            m_timer.m_iStartTime = static_cast<int32>(now);
            start = now;
        } else {
            start =
                static_cast<uint32>(m_timer.m_iStartTime);
            now = timerNow;
        }
        if (start +
                static_cast<uint32>(m_timer.m_iDuration) <=
            now) {
            // Out of time: only the receiver takes the
            // entity, from the other ped's hold task.
            if (!m_isPasser && m_pEntity) {
                void* otherManager =
                    static_cast<uint8*>(
                        At<void*>(m_pPed, 0x538)) +
                    8;
                void* holdTask = ExtFindActiveTaskByType(
                    otherManager, 307);
                if (holdTask) {
                    // Held entity read before the drop
                    // (TERAMATI order).
                    void* held = At<void*>(holdTask, 0x10);
                    ExtDropEntity(holdTask, m_pPed, false);
                    const CVector zeroPos(0.0f, 0.0f, 0.0f);
                    void* ownManager =
                        static_cast<uint8*>(
                            At<void*>(ped, 0x538)) +
                        8;
                    void* task = ExtTaskNew(0x58);
                    ExtHoldEntityCtor(task, held, &zeroPos,
                                      6, 16, 191, 0, true);
                    ExtSetTaskSecondary(ownManager, task, 4);
                }
            }
            AbortArm(ped);
            return nullptr;
        }
    }
    return m_pSubTask;
}
