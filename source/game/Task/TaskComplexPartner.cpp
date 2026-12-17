#include "TaskComplexPartner.h"

#include <cmath>
#include <cstddef>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Ped field offsets:
// +0x08 position (when no matrix), +0x14 heading float (name
// BELUM TERBUKTI), +0x18 matrix ptr (right at +0x00, forward
// at +0x10, position at +0x30), +0x538 intelligence ptr
// (task manager at +0x08, task ptr at +0x28 whose slot-13
// virtual must return 0 in the wander path — GetWanderType
// if it is a CTaskComplexWander, INFERENSI), +0x634/+0x638
// floats written by the fine-tune path (names BELUM
// TERBUKTI). Chat subclass bytes +0x86..+0x88 are named in
// the header.

namespace {

extern "C" {
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void* ExtFindActiveTaskByType(const void* manager, int32 type)
    asm("_ZNK12CTaskManager20FindActiveTaskByTypeEi");
void ExtSetTask(void* manager, void* task, int32 type, bool flag)
    asm("_ZN12CTaskManager7SetTaskEP5CTaskib");
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtStandStillCtor(void* self, int32 time, bool a, bool b,
                       float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void ExtGoToPointAndStandStillCtor(void* self, int32 moveState,
                                   const CVector& target,
                                   float radius, float a, bool b,
                                   bool c)
    asm("_ZN34CTaskComplexGoToPointAndStandStillC1EiRK7CVectorffbb");
void ExtTurnToFaceCtor(void* self, void* entity, float a, float b)
    asm("_ZN35CTaskComplexTurnToFaceEntityOrCoordC1EP7CEntityff");
void ExtWanderCtor(void* self, int32 moveState, uint8 dir,
                   bool sensibly, float radius)
    asm("_ZN18CTaskComplexWanderC2Eihbf");
void ExtWanderStandardSetNextScanTime(void* self, int32 time)
    asm("_ZN26CTaskComplexWanderStandard15SetNextScanTimeEi");
int32 ExtGetNodeHeadingFromVector(float x, float y)
    asm("_ZN8CGeneral24GetNodeHeadingFromVectorEff");
uint8 ExtRequestPedConversation(void* ped, void* partner)
    asm("_ZN23CAEPedSpeechAudioEntity22RequestPedConversationEP4CPedS1_");
void ExtStopPlayingHandSignal(void* ped)
    asm("_ZN4CPed21StopPlayingHandSignalEv");
void ExtDropHeldEntity(void* ped, uint8 flag)
    asm("_ZN4CPed30DropEntityThatThisPedIsHoldingEh");
uint8 ExtIkIsLooking(void* ik, void* ped)
    asm("_ZN16IKChainManager_c9IsLookingEP4CPed");
void ExtIkAbortLookAt(void* ik, void* ped, int32 time)
    asm("_ZN16IKChainManager_c11AbortLookAtEP4CPedi");
int32 ExtGetAnimBlockIndex(const char* name)
    asm("_ZN12CAnimManager22GetAnimationBlockIndexEPKc");
void ExtAddAnimBlockRef(int32 index)
    asm("_ZN12CAnimManager15AddAnimBlockRefEi");
void ExtRemoveAnimBlockRef(int32 index)
    asm("_ZN12CAnimManager18RemoveAnimBlockRefEi");
void ExtRequestModel(int32 model, int32 flags)
    asm("_ZN10CStreaming12RequestModelEii");

extern float headingChangeRateFrac
    asm("_ZN25CTaskSimpleAchieveHeading25ms_fHeadingChangeRateFracE");
extern float headingTolerance
    asm("_ZN25CTaskSimpleAchieveHeading20ms_fHeadingToleranceE");
extern float wanderTargetRadius
    asm("_ZN18CTaskComplexWander16ms_fTargetRadiusE");
extern int32 wanderScanFreeTime
    asm("_ZN26CTaskComplexWanderStandard16ms_iScanFreeTimeE");
extern int32 timeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern char animBlocks[] asm("_ZN12CAnimManager14ms_aAnimBlocksE");
extern char ikChainMan[] asm("g_ikChainMan");
// Weak: resolved from the original binary at integration; host
// tests link with this null instead of stubbing the vtable.
extern char vtWanderStandard[]
    asm("_ZTV26CTaskComplexWanderStandard")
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

// Partner's matching task via its intelligence task manager.
// No null checks, as in the original call sites that use it
// after checking m_pPartner (TERAMATI).
CTaskComplexPartner* PartnerTask(const CTaskComplexPartner* self) {
    void* intelligence = At<void*>(self->m_pPartner, 0x538);
    return static_cast<CTaskComplexPartner*>(
        ExtFindActiveTaskByType(
            static_cast<uint8*>(intelligence) + 8,
            self->m_taskType));
}

CTask* MakeStandStill() {
    void* task = ExtTaskNew(0x28);
    ExtStandStillCtor(task, 50, false, false, 8.0f);
    return static_cast<CTask*>(task);
}

} // namespace

CTaskComplexPartner::CTaskComplexPartner(char*, CPed* partner,
                                         uint8 isLeader,
                                         float meetDist,
                                         uint8 fineTune,
                                         int32 numLoops,
                                         CVector targetPos) {
    m_pPartner = partner;
    m_isLeader = isLeader;
    m_fineTune = fineTune;
    m_numLoops = static_cast<int8>(numLoops);
    m_meetDist = meetDist;
    m_targetPos = targetPos;
    m_state = PS_WAITING_TO_SYNC;
    m_firstToTarget = -1;
    m_abortTask = 0;
    m_animsReferenced = 0;
    m_animString[0] = 0;
    if (m_pPartner)
        ExtRegisterReference(m_pPartner,
                             reinterpret_cast<void**>(&m_pPartner));
}

CTaskComplexPartner::~CTaskComplexPartner() {
    if (m_pPartner)
        ExtCleanUpOldReference(
            m_pPartner, reinterpret_cast<void**>(&m_pPartner));
    RemoveStreamedAnims();
}

int32 CTaskComplexPartner::GetTaskType() const { return 256; }

CTask* CTaskComplexPartner::CreateNextSubTask(CPed* ped) {
    if (!m_pPartner)
        return nullptr;
    CTaskComplexPartner* partnerTask = PartnerTask(this);
    if (!partnerTask || partnerTask->m_pPartner != ped)
        return nullptr;

    switch (static_cast<uint8>(m_state)) {
    case PS_WAITING_TO_SYNC: {
        if (m_pSubTask->GetTaskType() != 203)
            return nullptr;
        if (m_isLeader) {
            CalcTargetPositions(
                ped, &m_targetPos,
                reinterpret_cast<CVector*>(&m_targetPosOther));
            // Re-found without a null check (TERAMATI).
            PartnerTask(this)->m_targetPos = m_targetPosOther;
        }
        m_state = PS_WAITING_FOR_TARGET_PT;
        return MakeStandStill();
    }
    case PS_WAITING_FOR_TARGET_PT: {
        if (m_pSubTask->GetTaskType() != 203)
            return nullptr;
        if (m_targetPos.x == 0.0f && m_targetPos.y == 0.0f)
            return MakeStandStill();
        m_state = PS_GOING_TO_TARGET;
        m_timeout = 0;
        void* task = ExtTaskNew(0x38);
        ExtGoToPointAndStandStillCtor(task, 4, m_targetPos, 0.1f,
                                      0.0f, false, true);
        return static_cast<CTask*>(task);
    }
    case PS_GOING_TO_TARGET: {
        int32 type = m_pSubTask->GetTaskType();
        if (type == 903) {
            void* task = ExtTaskNew(0x38);
            ExtTurnToFaceCtor(task, m_pPartner,
                              headingChangeRateFrac,
                              headingTolerance);
            return static_cast<CTask*>(task);
        }
        if (type != 920)
            return nullptr;
        m_state = PS_AT_TARGET;
        return MakeStandStill();
    }
    case PS_AT_TARGET: {
        partnerTask = PartnerTask(this);
        if (partnerTask &&
            (partnerTask->m_state | 1) == PS_FINE_TUNING) {
            if (static_cast<uint8>(m_firstToTarget) == 0xFF)
                m_firstToTarget = 0;
            partnerTask = PartnerTask(this);
            if (static_cast<uint8>(partnerTask->m_firstToTarget) ==
                0xFF)
                partnerTask->m_firstToTarget = 1;
            m_state = PS_FINE_TUNING;
        } else {
            if (static_cast<uint8>(m_firstToTarget) == 0xFF)
                m_firstToTarget = 1;
            // Dereferenced unchecked: a null partnerTask
            // crashes here in the original (TERAMATI).
            partnerTask = PartnerTask(this);
            if (static_cast<uint8>(partnerTask->m_firstToTarget) ==
                0xFF)
                partnerTask->m_firstToTarget = 0;
            partnerTask->m_targetPos = m_targetPosOther;
        }
        return MakeStandStill();
    }
    case PS_FINE_TUNING: {
        if (m_fineTune) {
            if (m_firstToTarget == 1) {
                partnerTask = PartnerTask(this);
                if (partnerTask &&
                    partnerTask->m_state == PS_DOING_PARTNER_SEQ)
                    m_state = PS_DOING_PARTNER_SEQ;
                return MakeStandStill();
            }
            // Nudge the ped to 1.0 from the partner, at most
            // 0.02 per call; already within (0.99, 1.01) means
            // done. The matrix is dereferenced unchecked at
            // the end (TERAMATI).
            const CVector& pedPos = EntityPos(ped);
            const CVector& partnerPos = EntityPos(m_pPartner);
            float dx = pedPos.x - partnerPos.x;
            float dy = pedPos.y - partnerPos.y;
            float dist2 = dx * dx + dy * dy;
            float dist = std::sqrt(dist2);
            if (dist > 0.99f && dist < 1.01f) {
                m_state = PS_DOING_PARTNER_SEQ;
                return MakeStandStill();
            }
            if (dist2 > 0.0f) {
                float inv = 1.0f / dist;
                dx *= inv;
                dy *= inv;
            } else {
                dx = 1.0f; // dy left as-is (quirk, TERAMATI)
            }
            float mx = partnerPos.x + dx - pedPos.x;
            float my = partnerPos.y + dy - pedPos.y;
            float len2 = mx * mx + my * my;
            float len = std::sqrt(len2);
            if (len > 0.02f) {
                if (len2 > 0.0f) {
                    mx = mx / len * 0.02f;
                    my = my / len * 0.02f;
                } else {
                    mx = 0.02f;
                    my *= 0.02f;
                }
            }
            const float* matrix = At<const float*>(ped, 0x18);
            At<float>(ped, 0x634) = my * matrix[1] + mx * matrix[0];
            At<float>(ped, 0x638) =
                my * matrix[5] + mx * matrix[4];
            return MakeStandStill();
        }
        partnerTask = PartnerTask(this);
        if (!partnerTask ||
            partnerTask->m_state < PS_FINE_TUNING)
            return MakeStandStill();
        void* intelligence = At<void*>(ped, 0x538);
        CTask* task = At<CTask*>(intelligence, 0x28);
        if (task && task->GetTaskType() == 912) {
            // Slot-13 virtual; nonzero keeps the state at 6
            // below without spawning the wander task.
            using Slot13 = int32 (*)(void*);
            void** vtable = At<void**>(task, 0);
            if (reinterpret_cast<Slot13>(vtable[13])(task) == 0) {
                float hx, hy;
                void* matrix = At<void*>(ped, 0x18);
                if (matrix) {
                    hx = -At<float>(matrix, 0x10);
                    hy = -At<float>(matrix, 0x14);
                } else {
                    float heading = At<float>(ped, 0x14);
                    hx = std::sin(heading);
                    hy = -std::cos(heading);
                }
                int32 dir = ExtGetNodeHeadingFromVector(hx, hy);
                void* wander = ExtTaskNew(0x48);
                ExtWanderCtor(wander, 4, static_cast<uint8>(dir),
                              true, wanderTargetRadius);
                At<int16>(wander, 0x3C) = 0;
                At<void*>(wander, 0x34) = nullptr;
                At<int32>(wander, 0x40) = 0;
                At<void*>(wander, 0) = vtWanderStandard + 0x10;
                ExtWanderStandardSetNextScanTime(
                    wander, wanderScanFreeTime + timeInMilliseconds);
                ExtSetTask(static_cast<uint8*>(intelligence) + 8,
                           wander, 4, false);
            }
        }
        m_state = PS_DOING_PARTNER_SEQ;
        return MakeStandStill();
    }
    case PS_DOING_PARTNER_SEQ: {
        if (!m_animsReferenced || !m_numLoops)
            return nullptr;
        --m_numLoops;
        return GetPartnerSequence();
    }
    default:
        return nullptr;
    }
}

uint8 CTaskComplexPartner::IsPartnerStillValid(CPed* ped) {
    if (!m_pPartner)
        return 0;
    CTaskComplexPartner* partnerTask = PartnerTask(this);
    return partnerTask && partnerTask->m_pPartner == ped ? 1 : 0;
}

int32 CTaskComplexPartner::GetPartnerState() {
    CTaskComplexPartner* partnerTask = PartnerTask(this);
    return partnerTask ? partnerTask->m_state : 0;
}

void CTaskComplexPartner::SetFirstToTargetFlag(uint8 flag) {
    if (static_cast<uint8>(m_firstToTarget) == 0xFF)
        m_firstToTarget = static_cast<int8>(flag);
}

void CTaskComplexPartner::SetTargetPos(CVector* pos) {
    m_targetPos = *pos;
}

void CTaskComplexPartner::CalcTargetPositions(CPed* ped,
                                              CVector* outThis,
                                              CVector* outOther) {
    const CVector& pedPos = EntityPos(ped);
    const CVector& partnerPos = EntityPos(m_pPartner);
    CVector diff(partnerPos.x - pedPos.x, partnerPos.y - pedPos.y,
                 partnerPos.z - pedPos.z);
    CVector mid(pedPos.x + m_meetDist * diff.x,
                pedPos.y + m_meetDist * diff.y,
                pedPos.z + m_meetDist * diff.z);
    diff.Normalise();
    if (GetTaskType() != 1204) {
        // Push the meet point at least 0.7 (2D) from both
        // peds, stepping to 0.75; 11 iterations, then abort
        // without writing the outputs (TERAMATI).
        for (int32 i = -1;;) {
            bool moved = false;
            float dx = mid.x - pedPos.x;
            float dy = mid.y - pedPos.y;
            float dist = std::sqrt(dx * dx + dy * dy);
            if (dist < 0.7f) {
                float step = 0.75f - dist;
                mid.x += step * diff.x;
                mid.y += step * diff.y;
                mid.z += step * diff.z;
                moved = true;
            }
            dx = mid.x - partnerPos.x;
            dy = mid.y - partnerPos.y;
            dist = std::sqrt(dx * dx + dy * dy);
            if (dist < 0.7f) {
                float step = 0.75f - dist;
                mid.x -= step * diff.x;
                mid.y -= step * diff.y;
                mid.z -= step * diff.z;
            } else if (!moved) {
                break;
            }
            if (++i > 9) {
                m_abortTask = 1;
                return;
            }
        }
    }
    CVector half(diff.x * 0.5f, diff.y * 0.5f, diff.z * 0.5f);
    *outThis = CVector(mid.x - half.x, mid.y - half.y,
                       mid.z - half.z);
    *outOther = CVector(mid.x + half.x, mid.y + half.y,
                        mid.z + half.z);
}

CTask* CTaskComplexPartner::CreateFirstSubTask(CPed* ped) {
    if (m_isLeader && m_taskType == 1204 &&
        At<uint8>(this, 0x86)) { // Chat m_useAudio
        if (ExtRequestPedConversation(ped, m_pPartner) & 0xFF) {
            At<uint8>(this, 0x88) = 1; // Chat m_chatStarted
        } else if (!At<uint8>(this, 0x87)) { // m_defaultToNonAudio
            return nullptr;
        } else {
            At<uint8>(this, 0x86) = 0;
        }
    }
    ExtStopPlayingHandSignal(ped);
    return MakeStandStill();
}

CTask* CTaskComplexPartner::ControlSubTask(CPed* ped) {
    bool abort;
    if (!m_pPartner) {
        abort = true;
    } else if (m_state <= PS_WAITING_TO_SYNC && !m_abortTask) {
        abort = false;
    } else {
        CTaskComplexPartner* partnerTask = PartnerTask(this);
        abort = !partnerTask || partnerTask->m_pPartner != ped ||
                m_abortTask;
    }
    if (abort && m_pSubTask->MakeAbortable(ped, 1, nullptr))
        return nullptr;
    if (m_pSubTask->GetTaskType() == 903) {
        m_timeout = static_cast<int16>(m_timeout + 1);
        if (m_timeout >= 151 &&
            m_pSubTask->MakeAbortable(ped, 1, nullptr))
            return nullptr;
    }
    ExtDropHeldEntity(ped, 1);
    StreamRequiredAnims();
    if (ExtIkIsLooking(ikChainMan, ped) & 0xFF)
        ExtIkAbortLookAt(ikChainMan, ped, 500);
    return m_pSubTask;
}

void CTaskComplexPartner::StreamRequiredAnims() {
    if (m_animsReferenced)
        return;
    if (!m_animString[0]) {
        m_animsReferenced = 1;
        return;
    }
    int32 index = ExtGetAnimBlockIndex(m_animString);
    // Anim block stride 0x20, flag byte at +0x10 (name BELUM
    // TERBUKTI).
    if (animBlocks[index * 0x20 + 0x10] == 1) {
        ExtAddAnimBlockRef(index);
        m_animsReferenced = 1;
    } else {
        ExtRequestModel(index + 25575, 8);
    }
}

void CTaskComplexPartner::RemoveStreamedAnims() {
    if (!m_animsReferenced)
        return;
    if (m_animString[0])
        ExtRemoveAnimBlockRef(ExtGetAnimBlockIndex(m_animString));
    m_animsReferenced = 0;
}
