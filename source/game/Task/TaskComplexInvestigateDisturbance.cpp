#include "TaskComplexInvestigateDisturbance.h"

#include <cstddef>
#include <cstdlib>

// See header. All offsets/addresses/constants TERAMATI from
// the arm64 disassembly unless marked otherwise. Raw field
// offsets used here:
// - CEntity/CPed +0x08 position, +0x18 matrix ptr (position
//   at matrix +0x30 when present; matrix vector at +0x10
//   for the facing dot) — the inlined GetPosition (name
//   INFERENSI).
// - CPed +0x538 intelligence (event history at +0x70),
//   +0x630 int32 passed as the AssocGroupId of the 400
//   run-anim subtask (name BELUM TERBUKTI).
// - Inline subtask layouts: 903 (move state +0x18, target
//   +0x1C, radius +0x28, slow-down +0x2C, flags +0x30),
//   907 FixedPos seek (entity +0x18, times +0x20/+0x24,
//   radii +0x28..+0x34, timers +0x38..+0x4D, calculator
//   vptr +0x50, fixed pos +0x58, move state +0x68, flags
//   +0x6C), 920 (entity +0x18, facing-entity byte +0x20,
//   target +0x24, rate/tolerance +0x30/+0x34).

namespace {

extern "C" {
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void ExtSay(void* ped, uint16 phrase, uint32 flag, float volume,
            uint8 flag2, uint8 flag3, uint8 flag4)
    asm("_ZN4CPed3SayEtjfhhh");
void ExtRunAnimCtor(void* self, int32 group, int32 anim,
                    float speed, bool flag)
    asm("_ZN18CTaskSimpleRunAnimC1E12AssocGroupId11AnimationIdfb");
void ExtRunAnimCtorFull(void* self, int32 group, int32 anim,
                        float speed, int32 time,
                        const char* name, bool flag)
    asm("_ZN18CTaskSimpleRunAnimC2E12AssocGroupId11AnimationId"
        "fiPKcb");
void ExtLookAt(void* ik, const char* name, void* ped,
               void* entity, int32 time, int32 priority,
               void* pos, uint8 flag, float speed, int32 blend,
               int32 flags, uint8 keep)
    asm("_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityii"
        "P5RwV3dhfiih");
void* ExtGetCurrentEvent(const void* history)
    asm("_ZNK20CEventHandlerHistory15GetCurrentEventEv");
void ExtSetTaskDuckSecondary(void* intelligence, uint16 duration)
    asm("_ZN16CPedIntelligence20SetTaskDuckSecondaryEt");

extern char ikChainMan[] asm("g_ikChainMan");
// Weak: resolved from the original binary at integration;
// host tests link with these null instead of stubbing
// vtables, so inline subtask vtable pointers read as 0x10
// there.
extern char vtScratchHead[]
    asm("_ZTV22CTaskSimpleScratchHead")
    __attribute__((weak));
extern char vtSeekEntityFixedPos[]
    asm("_ZTV22CTaskComplexSeekEntityI32CEntitySeekPos"
        "CalculatorFixedPosE")
    __attribute__((weak));
extern char vtFixedPosCalc[]
    asm("_ZTV32CEntitySeekPosCalculatorFixedPos")
    __attribute__((weak));
extern char vtGoToPointAndStandStill[]
    asm("_ZTV34CTaskComplexGoToPointAndStandStill")
    __attribute__((weak));
extern char vtTurnToFace[]
    asm("_ZTV35CTaskComplexTurnToFaceEntityOrCoord")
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

using Self = CTaskComplexInvestigateDisturbance;

// 400 with the ScratchHead vtable swapped in (inline
// derived ctor, TERAMATI).
CTask* MakeScratchHead() {
    void* task = ExtTaskNew(0x30);
    ExtRunAnimCtorFull(task, 0, 135, 4.0f, 421, "ScratchHead",
                       false);
    At<void*>(task, 0) = vtScratchHead + 0x10;
    return static_cast<CTask*>(task);
}

// Inline CTaskComplexSeekEntity<FixedPos> construction
// (size 0x70): radius 0.5, slow-down 2, go-to distance 0,
// threshold height change 2, max seek 50000, period 1000,
// both timers zeroed, calculator fixed pos = targetPos,
// move state 6, flag byte low nibble 3 with the high
// nibble left as allocation garbage (quirk). The fixed
// pos is copied after RegisterReference (order TERAMATI).
CTask* MakeSeekEntity(CEntity* entity, const CVector& targetPos) {
    void* seek = ExtTaskNew(0x70);
    ExtTaskComplexCtor(seek);
    At<void*>(seek, 0) = vtSeekEntityFixedPos + 0x10;
    At<void*>(seek, 0x18) = entity;
    At<int32>(seek, 0x20) = 50000;
    At<int32>(seek, 0x24) = 1000;
    At<float>(seek, 0x28) = 0.5f;
    At<float>(seek, 0x2C) = 2.0f;
    At<float>(seek, 0x30) = 0.0f;
    At<float>(seek, 0x34) = 2.0f;
    At<uint64>(seek, 0x38) = 0;
    At<uint16>(seek, 0x40) = 0;
    At<uint64>(seek, 0x44) = 0;
    At<uint16>(seek, 0x4C) = 0;
    At<void*>(seek, 0x50) = vtFixedPosCalc + 0x10;
    At<uint64>(seek, 0x58) = 0; // overwritten by the pos copy
    At<int32>(seek, 0x60) = 0;  // overwritten by pos.z
    At<int32>(seek, 0x68) = 6;
    At<uint8>(seek, 0x6C) =
        static_cast<uint8>((At<uint8>(seek, 0x6C) & 0xF0) | 3);
    if (entity)
        ExtRegisterReference(entity, &At<void*>(seek, 0x18));
    At<float>(seek, 0x58) = targetPos.x;
    At<float>(seek, 0x5C) = targetPos.y;
    At<float>(seek, 0x60) = targetPos.z;
    return static_cast<CTask*>(seek);
}

// Inline CTaskComplexGoToPointAndStandStill construction
// (size 0x38) with inlined SetTarget: move state 4, flag
// bits 0,1,3,4 cleared, then target/slow-down compared
// against the uninitialised contents (radius not compared
// — quirk); only on a mismatch are target, radius 0.5 and
// slow-down 2 stored and flag bit2 set.
CTask* MakeGoToPointAndStandStill(const CVector& target) {
    void* task = ExtTaskNew(0x38);
    ExtTaskComplexCtor(task);
    At<void*>(task, 0) = vtGoToPointAndStandStill + 0x10;
    At<int32>(task, 0x18) = 4;
    uint8 flags =
        static_cast<uint8>(At<uint8>(task, 0x30) & 0xE4);
    At<uint8>(task, 0x30) = flags;
    if (At<float>(task, 0x1C) != target.x ||
        At<float>(task, 0x20) != target.y ||
        At<float>(task, 0x24) != target.z ||
        At<float>(task, 0x2C) != 2.0f) {
        At<float>(task, 0x1C) = target.x;
        At<float>(task, 0x20) = target.y;
        At<float>(task, 0x24) = target.z;
        At<float>(task, 0x28) = 0.5f;
        At<float>(task, 0x2C) = 2.0f;
        At<uint8>(task, 0x30) =
            static_cast<uint8>(flags | 0x04);
    }
    return static_cast<CTask*>(task);
}

// Inline CTaskComplexTurnToFaceEntityOrCoord construction
// (size 0x38): rate 3.0, tolerance 0.2; in entity mode the
// target vector is left uninitialised (quirk).
CTask* MakeTurnToFace(CEntity* entity, const CVector& target) {
    void* task = ExtTaskNew(0x38);
    ExtTaskComplexCtor(task);
    At<void*>(task, 0) = vtTurnToFace + 0x10;
    if (entity) {
        At<void*>(task, 0x18) = entity;
        At<uint8>(task, 0x20) = 1;
        ExtRegisterReference(entity, &At<void*>(task, 0x18));
    } else {
        At<void*>(task, 0x18) = nullptr;
        At<uint8>(task, 0x20) = 0;
        At<float>(task, 0x24) = target.x;
        At<float>(task, 0x28) = target.y;
        At<float>(task, 0x2C) = target.z;
    }
    At<float>(task, 0x30) = 3.0f;
    At<float>(task, 0x34) = 0.2f;
    return static_cast<CTask*>(task);
}

} // namespace

Self::CTaskComplexInvestigateDisturbance(
    const CVector& targetPos, CEntity* sourceEntity)
    : m_vTargetPos(targetPos), m_pSourceEntity(sourceEntity) {
    if (m_pSourceEntity)
        ExtRegisterReference(
            m_pSourceEntity,
            reinterpret_cast<void**>(&m_pSourceEntity));
}

Self::~CTaskComplexInvestigateDisturbance() {
    if (m_pSourceEntity)
        ExtCleanUpOldReference(
            m_pSourceEntity,
            reinterpret_cast<void**>(&m_pSourceEntity));
}

CTask* Self::Clone() const {
    return new Self(m_vTargetPos, m_pSourceEntity);
}

int32 Self::GetTaskType() const { return 935; }

bool Self::MakeAbortable(CPed* ped, int32 priority,
                         const CEvent* event) {
    if (m_pSubTask)
        return m_pSubTask->MakeAbortable(ped, priority, event);
    return true;
}

CTask* Self::CreateNextSubTask(CPed* ped) {
    // m_pSubTask dereferenced unchecked (quirk, TERAMATI).
    switch (m_pSubTask->GetTaskType()) {
    case 400:
        ExtSay(ped, 206, 0, 1.0f, 0, 0, 0);
        return MakeScratchHead();
    case 903:
    case 907: {
        void* task = ExtTaskNew(0x30);
        ExtRunAnimCtor(task, At<int32>(ped, 0x630), 4, 4.0f,
                       false);
        return static_cast<CTask*>(task);
    }
    case 920:
        if (m_pSourceEntity)
            return MakeSeekEntity(m_pSourceEntity, m_vTargetPos);
        return MakeGoToPointAndStandStill(m_vTargetPos);
    default:
        return nullptr;
    }
}

CTask* Self::CreateFirstSubTask(CPed* ped) {
    void* intelligence = At<void*>(ped, 0x538);
    void* event = ExtGetCurrentEvent(
        static_cast<uint8*>(intelligence) + 0x70);
    if (event) {
        // Type getter is vtable slot 2; called again when
        // the first answer is not 62 (quirk, TERAMATI).
        using GetEventType = int32 (*)(void*);
        void** vtable = At<void**>(event, 0);
        auto getType =
            reinterpret_cast<GetEventType>(vtable[2]);
        int32 phrase = -1;
        if (getType(event) == 62) {
            const float frac =
                static_cast<float>(std::rand()) *
                (1.0f / 2147483648.0f);
            phrase = frac < 0.2f ? 204 : 202;
        } else if (getType(event) == 63) {
            const float frac =
                static_cast<float>(std::rand()) *
                (1.0f / 2147483648.0f);
            phrase = frac < 0.2f ? 204 : 203;
        }
        if (phrase >= 0)
            ExtSay(ped, static_cast<uint16>(phrase), 0, 1.0f, 0,
                   0, 0);
    }

    const void* matrix = At<const void*>(ped, 0x18);
    const uint8* posBase = static_cast<const uint8*>(
        matrix ? matrix : static_cast<const void*>(ped));
    const float* pedPos = reinterpret_cast<const float*>(
        posBase + (matrix ? 0x30 : 0x08));
    CVector dir(m_vTargetPos.x - pedPos[0],
                m_vTargetPos.y - pedPos[1],
                m_vTargetPos.z - pedPos[2]);
    dir.Normalise();
    // Matrix dereferenced unchecked here (quirk, TERAMATI).
    const float* forward = reinterpret_cast<const float*>(
        static_cast<const uint8*>(matrix) + 0x10);
    const float dot = dir.x * forward[0] + dir.y * forward[1] +
                      dir.z * forward[2];
    if (dot < 0.707f) {
        ExtLookAt(ikChainMan, "TaskInvDisturb", ped, nullptr,
                  5000, -1, &m_vTargetPos, 0, 0.25f, 500, 3, 0);
    } else {
        ExtSetTaskDuckSecondary(At<void*>(ped, 0x538), 5000);
    }
    return MakeTurnToFace(m_pSourceEntity, m_vTargetPos);
}

CTask* Self::ControlSubTask(CPed* /*ped*/) { return m_pSubTask; }
