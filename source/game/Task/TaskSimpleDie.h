#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask, CTaskSimple, CPed/CEvent/... fwd

// CTaskSimpleDie — original in Task/TaskBasic.cpp (DWARF decl
// Task/TaskBasic.h:440, size 0x38). All 15 ledger symbols
// reimplemented in TaskSimpleDie.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// GetTaskType returns 212 (0xD4). The hierarchy ctors store
// m_animGroup=0 / m_animID=15 (TERAMATI); Clone picks the
// hierarchy form iff m_pAnimHierarchy is non-null, so a cloned
// task loses the original group/id in that case (quirk kept).
// ProcessPed always returns false (TERAMATI). Anim id 0xBF
// (191) takes the finished path even before the finish
// callback fires, and the CEventDeath it sends carries
// (m_animID == 0x8C) as its bool (names of those ids
// BELUM TERBUKTI).
//
// Quirks kept (TERAMATI): the ctors clear only bits 0-1 of the
// 0x2C byte (upper bits of the fresh allocation survive);
// StartAnim dereferences the BlendAnimation result without a
// null check; the finished path sets ped flag bit 37 of the
// +0x58C qword and only clears it again when the death event
// is actually sent, so the already-sent and gated-out paths
// leave it set.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h. CPed/CEvent/
//   CAnimBlendAssociation are forward-declared there;
//   CAnimBlendHierarchy is forward-declared below. The .cpp
//   reaches their fields by raw offset (each offset noted).
//   Externals are reached via asm labels with the original
//   mangled names. Members are public here (DWARF:
//   m_animGroup/m_animID protected), matching the other task
//   headers in this tree.

class CAnimBlendHierarchy;

class CTaskSimpleDie : public CTaskSimple {
public:
    AssocGroupId m_animGroup;              // 0x10
    AnimationId m_animID;                  // 0x14
    CAnimBlendHierarchy* m_pAnimHierarchy; // 0x18
    int32 m_flags;                         // 0x20
    float m_fBlendDelta;                   // 0x24
    float m_fAnimSpeed;                    // 0x28
    uint8 m_bIsFinished : 1;               // 0x2C bit0
    uint8 m_bSentDeathEvent : 1;           // 0x2C bit1
    uint8 m_pad2D[3];                      // 0x2D
    CAnimBlendAssociation* m_pAnim;        // 0x30

    CTaskSimpleDie(AssocGroupId animGroup, AnimationId animID,
                   float blendDelta, float animSpeed); // 0x5EFD40
    // Second string is the block, first the anim in it
    // (GetAnimationBlock(blockName) then
    // GetAnimation(animName, block), TERAMATI order; the
    // parameter names are INFERENSI).
    CTaskSimpleDie(const char* animName, const char* blockName,
                   int32 flags, float blendDelta,
                   float animSpeed);                   // 0x5EFDB0
    CTaskSimpleDie(CAnimBlendHierarchy* hierarchy, int32 flags,
                   float blendDelta, float animSpeed); // 0x5EFE3C
    ~CTaskSimpleDie() override; // 0x5EFEAC / D0 0x5EFEF4

    CTask* Clone() const override;      // 0x5FA7AC
    int32 GetTaskType() const override; // 0x5FA860, returns 212
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x5EFF44
    bool ProcessPed(CPed* ped) override;              // 0x5EFFEC

    static void FinishAnimDieCB(CAnimBlendAssociation* anim,
                                void* data); // 0x5F01AC
    void StartAnim(CPed* ped);               // 0x5F0104
};
VALIDATE_SIZE(CTaskSimpleDie, 0x38);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleDie, m_animGroup, 0x10);
VALIDATE_OFFSET(CTaskSimpleDie, m_animID, 0x14);
VALIDATE_OFFSET(CTaskSimpleDie, m_pAnimHierarchy, 0x18);
VALIDATE_OFFSET(CTaskSimpleDie, m_flags, 0x20);
VALIDATE_OFFSET(CTaskSimpleDie, m_fBlendDelta, 0x24);
VALIDATE_OFFSET(CTaskSimpleDie, m_fAnimSpeed, 0x28);
VALIDATE_OFFSET(CTaskSimpleDie, m_pAnim, 0x30);
#pragma GCC diagnostic pop
