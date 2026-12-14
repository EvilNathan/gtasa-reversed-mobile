#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask, CTaskSimple, CPed/CEntity/
                        // CEvent/CAnimBlendAssociation fwd

// CTaskSimpleEvasiveStep — original in
// Task/TaskCollisionResponse.cpp (DWARF decl
// Task/TaskCollisionResponse.h, size 0x28). All 13 ledger
// symbols reimplemented in TaskSimpleEvasiveStep.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 501. ProcessPed starts anim group 0 / anim 0x7E
// at blend 8.0 on the ped clump (ped+0x20); if the target
// entity's type tag (entity+0x5A, low 3 bits; 2 = vehicle)
// is a vehicle the ped first Says 0x4A. The finish callback
// sets m_bIsFinished, after which ProcessPed returns true.
//
// Quirks kept (TERAMATI): ctor leaves bytes +0x19..0x1F
// untouched; BlendAnimation's result is dereferenced
// (+0x46 flags &= ~4) with no null check; the finish
// callback ignores its association argument and operates on
// the task's m_pAnim instead; abort/finish write blendDelta
// (anim+0x34) = -4.0f (bits 0xC0800000); MakeAbortable only
// accepts priority 1 or 2; Serialize of a target whose tag
// is not 2/3/4 writes the tag and no pool ref, and
// CreateTask mirrors that by consuming no ref.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h (the identical
//   copies elsewhere must not be included in the same TU).
// - TaskComplexEvasiveStep.cpp still builds this task inline
//   with a weak extern vtable reference; it can switch to
//   this header/ctor at dedupe.
// - CPed/CEntity/CEvent/CAnimBlendAssociation are
//   forward-declared only; the .cpp reaches their fields by
//   raw offset (each offset noted). Externals are reached via
//   asm labels with the original mangled names.

class CTaskSimpleEvasiveStep : public CTaskSimple {
public:
    CTaskSimpleEvasiveStep(CEntity* targetEntity);
    // 0x61B480 (C1/C2)
    ~CTaskSimpleEvasiveStep() override;
    // 0x61B4D8 (D1/D2) / D0 0x61B530

    CTask* Clone() const override;      // 0x62051C
    int32 GetTaskType() const override; // 0x62057C, returns 501
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x61B590
    bool ProcessPed(CPed* ped) override;              // 0x61B5EC
    void Serialize() override;                        // 0x620584

    void StartAnim(CPed* ped); // 0x61B69C
    static void FinishAnimEvasiveStepCB(
        CAnimBlendAssociation* assoc, void* data); // 0x61B6F4
    static CTask* CreateTask();                    // 0x58604C

public: // protected in the original (DWARF order)
    CEntity* m_pTargetEntity;          // 0x10
    bool m_bIsFinished;                // 0x18 (name INFERENSI)
    uint8 m_pad19[7];                  // 0x19, untouched by ctor
    CAnimBlendAssociation* m_pAnim;    // 0x20
};
VALIDATE_SIZE(CTaskSimpleEvasiveStep, 0x28);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleEvasiveStep, m_pTargetEntity, 0x10);
VALIDATE_OFFSET(CTaskSimpleEvasiveStep, m_bIsFinished, 0x18);
VALIDATE_OFFSET(CTaskSimpleEvasiveStep, m_pAnim, 0x20);
#pragma GCC diagnostic pop
