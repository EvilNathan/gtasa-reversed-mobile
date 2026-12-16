#include "TaskComplexKillPedOnFootStealth.h"

#include <cmath>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw field offsets:
// ped+0x08 inline position (used when the matrix ptr at
// ped+0x18 is null; otherwise position at matrix+0x30 and the
// facing vector at matrix+0x10, dereferenced WITHOUT a null
// check in the direction test — quirk, TERAMATI), ped+0x538
// ped-intelligence ptr (CanSeeEntityWithLights receiver),
// ped+0x58C IK qword bit22 (cleared by AbortIK), ped+0x630
// anim-group int (RunAnim group in the scratch sequence; name
// INFERENSI), target+0x6AC health float (INFERENSI; loaded and
// compared against 1.0f in CreateNextSubTask with the result
// discarded — dead code, quirk TERAMATI).

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtSay(void* ped, uint16 id, uint32 a, float volume,
            uint8 b, uint8 c, uint8 d)
    asm("_ZN4CPed3SayEtjfhhh");
bool ExtCanPedTargetPed(void* ped, void* target, bool flag)
    asm("_ZN20CPedGeometryAnalyser15CanPedTargetPedER4CPedS1_b");
float ExtCanSeeEntityWithLights(const void* intelligence,
                                const void* entity, bool flag)
    asm("_ZNK16CPedIntelligence22CanSeeEntityWithLights"
        "EPK7CEntityb");
void ExtInvestigateDisturbanceCtor(void* self, const void* pos,
                                   void* entity)
    asm("_ZN34CTaskComplexInvestigateDisturbanceC1ERK7CVector"
        "P7CEntity");
void ExtSequenceCtor(void* self)
    asm("_ZN20CTaskComplexSequenceC1Ev");
void ExtSequenceAddTask(void* self, void* task)
    asm("_ZN20CTaskComplexSequence7AddTaskEP5CTask");
void ExtStandStillCtor(void* self, int32 time, bool a, bool b,
                       float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void ExtRunAnimCtor(void* self, int32 group, int32 anim,
                    float blend, bool flag)
    asm("_ZN18CTaskSimpleRunAnimC1E12AssocGroupId11AnimationId"
        "fb");
void ExtRunAnimCtorNamed(void* self, int32 group, int32 anim,
                         float blend, int32 type,
                         const char* name, bool flag)
    asm("_ZN18CTaskSimpleRunAnimC2E12AssocGroupId11AnimationId"
        "fiPKcb");

extern uint32 timeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern float thresholdDotProduct
    asm("_ZN23CPedAcquaintanceScanner23ms_fThresholdDotProductE");
// Weak: resolved from the original binary at integration; host
// tests link with this null instead of stubbing the vtable, so
// the inline scratch-head vtable pointer reads as 0x10 there.
extern char vtScratchHead[] asm("_ZTV22CTaskSimpleScratchHead")
    __attribute__((weak));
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

// Position via matrix ptr at +0x18 (matrix+0x30), else the
// inline vector at +0x08 (TERAMATI at every call site).
CVector GetPos(const void* ped) {
    const void* matrix = At<void*>(ped, 0x18);
    const uint8* base = static_cast<const uint8*>(
        matrix ? static_cast<const uint8*>(matrix) + 0x30
               : static_cast<const uint8*>(ped) + 0x08);
    CVector pos;
    pos.x = *reinterpret_cast<const float*>(base);
    pos.y = *reinterpret_cast<const float*>(base + 4);
    pos.z = *reinterpret_cast<const float*>(base + 8);
    return pos;
}

void AbortIKRaw(CPed* ped) {
    At<uint64>(ped, 0x58C) &= ~uint64(0x400000);
}

// z sentinel seeded by the ctor and compared in ControlSubTask
// (rodata float at 0x73EB10, TERAMATI).
constexpr float kNoPositionZ = -9999.9f;

} // namespace

CTaskComplexKillPedOnFootStealth::
    CTaskComplexKillPedOnFootStealth(CPed* target)
    : CTaskComplexKillPedOnFoot(target, -1, 0, 0, 0,
                                COMPETENCE_AVERAGE),
      m_vecLastPositionSeen(0.0f, 0.0f, kNoPositionZ),
      m_iCantSeePedStartTime(-1) {
    if (target)
        m_vecLastPositionSeen = GetPos(target);
}

CTaskComplexKillPedOnFootStealth::
    ~CTaskComplexKillPedOnFootStealth() = default;

CTask* CTaskComplexKillPedOnFootStealth::Clone() const {
    // Only the target survives; the last-seen position and the
    // can't-see timer reset through the ctor (TERAMATI).
    return new CTaskComplexKillPedOnFootStealth(m_pTargetPed);
}

int32 CTaskComplexKillPedOnFootStealth::GetTaskType() const {
    return 1028;
}

CTask* CTaskComplexKillPedOnFootStealth::CreateNextSubTask(
    CPed* ped) {
    // GetTaskType is called again for the 935 test when the
    // first test fails (TERAMATI, no caching).
    if (m_pSubTask &&
        (m_pSubTask->GetTaskType() == 244 ||
         m_pSubTask->GetTaskType() == 935) &&
        m_iCantSeePedStartTime == -1)
        return CTaskComplexKillPedOnFoot::CreateFirstSubTask(ped);
    if (m_pTargetPed) {
        // Dead load/compare in the original (quirk, TERAMATI).
        const float health = At<float>(m_pTargetPed, 0x6AC);
        (void)(health > 1.0f);
    }
    AbortIKRaw(ped);
    return nullptr;
}

CTask* CTaskComplexKillPedOnFootStealth::CreateFirstSubTask(
    CPed* ped) {
    ExtSay(ped, 205, 0, 1.0f, 0, 0, 0);
    return CTaskComplexKillPedOnFoot::CreateFirstSubTask(ped);
}

CTask* CTaskComplexKillPedOnFootStealth::ControlSubTask(
    CPed* ped) {
    if (!m_pTargetPed)
        return CTaskComplexKillPedOnFoot::ControlSubTask(ped);

    const bool canTarget =
        ExtCanPedTargetPed(ped, m_pTargetPed, true);
    if (m_iCantSeePedStartTime == -1) {
        if (canTarget) {
            m_iCantSeePedStartTime = -1;
            m_vecLastPositionSeen = GetPos(m_pTargetPed);
            if (!m_pSubTask)
                return m_pSubTask;
            goto abortAndRestart;
        }
        m_iCantSeePedStartTime =
            static_cast<int32>(timeInMilliseconds);
        if (m_iCantSeePedStartTime == -1)
            goto cantSeeMinusOne;
        goto cantSeeTimeout;
    }
    if (!canTarget)
        goto cantSeeTimeout;
    {
        // Seen again after losing sight: only counts when the
        // target is in front (dot with the facing vector above
        // the scanner threshold) and visible with lights.
        const CVector targetPos = GetPos(m_pTargetPed);
        const CVector pedPos = GetPos(ped);
        CVector diff(targetPos.x - pedPos.x,
                     targetPos.y - pedPos.y,
                     targetPos.z - pedPos.z);
        diff.Normalise();
        // Facing vector at matrix+0x10; the matrix ptr is
        // dereferenced without a null check (quirk, TERAMATI).
        const void* matrix = At<void*>(ped, 0x18);
        const float fx = At<float>(matrix, 0x10);
        const float fy = At<float>(matrix, 0x14);
        const float fz = At<float>(matrix, 0x18);
        const float see = ExtCanSeeEntityWithLights(
            At<void*>(ped, 0x538), m_pTargetPed, true);
        // !(x > y) keeps the original's NaN behaviour (the
        // fcmp/b.le pair branches on NaN, TERAMATI).
        if (!(see > 0.0f))
            goto cantSeeTimeout;
        const float dot =
            std::fma(fx, diff.x, fy * diff.y) + fz * diff.z;
        if (!(dot > thresholdDotProduct))
            goto cantSeeTimeout;
        m_iCantSeePedStartTime = -1;
        m_vecLastPositionSeen = targetPos;
        goto cantSeeMinusOne;
    }

cantSeeMinusOne:
    if (!m_pSubTask)
        return m_pSubTask;
abortAndRestart:
    // 935 is tested before 244 here (TERAMATI).
    if (m_pSubTask->GetTaskType() == 935 ||
        m_pSubTask->GetTaskType() == 244) {
        if (m_pSubTask->MakeAbortable(ped, 1, nullptr))
            return CTaskComplexKillPedOnFoot::
                CreateFirstSubTask(ped);
    }
    return m_pSubTask;

cantSeeTimeout:
    // Signed elapsed test against 5001 ms (TERAMATI).
    if (static_cast<int32>(timeInMilliseconds -
                           static_cast<uint32>(
                               m_iCantSeePedStartTime)) < 5001)
        return m_pSubTask;
    ExtSay(ped, 206, 0, 1.0f, 0, 0, 0);
    if (m_vecLastPositionSeen.z > kNoPositionZ) {
        if (!m_pSubTask)
            return m_pSubTask;
        if (m_pSubTask->GetTaskType() == 935)
            return m_pSubTask;
        if (!m_pSubTask->MakeAbortable(ped, 1, nullptr))
            return m_pSubTask;
        void* task = ExtTaskNew(0x30);
        ExtInvestigateDisturbanceCtor(task,
                                      &m_vecLastPositionSeen,
                                      m_pTargetPed);
        return static_cast<CTask*>(task);
    }
    // The original re-tests z here (only reachable with
    // z <= sentinel or NaN, both fall through, TERAMATI).
    if (m_vecLastPositionSeen.z > kNoPositionZ)
        return m_pSubTask;
    if (!m_pSubTask)
        return m_pSubTask;
    if (m_pSubTask->GetTaskType() == 244)
        return m_pSubTask;
    if (!m_pSubTask->MakeAbortable(ped, 1, nullptr))
        return m_pSubTask;
    {
        void* sequence = ExtTaskNew(0x70);
        ExtSequenceCtor(sequence);
        void* standStill = ExtTaskNew(0x28);
        ExtStandStillCtor(standStill, 1000, false, false, 8.0f);
        ExtSequenceAddTask(sequence, standStill);
        void* runAnim = ExtTaskNew(0x30);
        ExtRunAnimCtor(runAnim, At<int32>(ped, 0x630), 4, 4.0f,
                       false);
        ExtSequenceAddTask(sequence, runAnim);
        // Inline CTaskSimpleScratchHead: RunAnim(group 0,
        // anim 135, blend 4, type 421, "ScratchHead", false),
        // vtable swapped (TERAMATI).
        void* scratchHead = ExtTaskNew(0x30);
        ExtRunAnimCtorNamed(scratchHead, 0, 135, 4.0f, 421,
                            "ScratchHead", false);
        At<void*>(scratchHead, 0) = vtScratchHead + 0x10;
        ExtSequenceAddTask(sequence, scratchHead);
        return static_cast<CTask*>(sequence);
    }
}
