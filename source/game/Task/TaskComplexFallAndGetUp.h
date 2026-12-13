#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex; CTask and
                                        // AnimationId/AssocGroupId
                                        // fwd-decls via TaskAttack.h

// CTaskComplexFallAndGetUp — original in Task/TaskJumpFall.cpp
// (DWARF decl Task/TaskJumpFall.h:150, size 0x28). All 18 ledger
// symbols reimplemented in TaskComplexFallAndGetUp.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 208. Subtasks are built inline (their ctors inlined,
// TERAMATI): CTaskSimpleFall (207, size 0x30) first, then
// CTaskSimpleGetUp (205, size 0x20) from CreateNextSubTask.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h (the
//   identical copy in TaskManager.h must not be included in the
//   same TU); CTask/AnimationId/AssocGroupId from TaskAttack.h.
// - CPed/CEvent are forward-declared only; the .cpp reaches ped
//   fields by raw offset (each offset noted) and other externals
//   via asm labels with the original mangled names. The inline
//   subtasks get their vtable pointers from weak extern
//   references to the original vtable symbols, so host tests
//   link without stubbing them.

class CPed;

class CTaskComplexFallAndGetUp : public CTaskComplex {
public:
    CTaskComplexFallAndGetUp(AnimationId animID,
                             AssocGroupId animGroup,
                             int32 downTime); // 0x6446E8 (C1/C2)
    // fallDir (INFERENSI name) 0..3 selects m_animID =
    // AnimationId(24 + fallDir) (ANIM_STD_HIGHIMPACT_*); any
    // other value (unsigned compare, so negatives too) leaves
    // m_animID as whatever the allocation contained (quirk,
    // TERAMATI). m_animGroup is always 0 here.
    CTaskComplexFallAndGetUp(int32 fallDir, int32 downTime);
    // 0x644734 (C1/C2)
    ~CTaskComplexFallAndGetUp() override; // 0x64478C / D0 0x644790

    CTask* Clone() const override;      // 0x64CD18
    int32 GetTaskType() const override; // 0x64CD70, returns 208
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x644824
    CTask* CreateNextSubTask(CPed* ped) override;     // 0x6448E4
    CTask* CreateFirstSubTask(CPed* ped) override;    // 0x6449EC
    CTask* ControlSubTask(CPed* ped) override;        // 0x644A4C
    void Serialize() override;                        // 0x64CD78

    static CTask* CreateTask(); // 0x584A34

    // Stores downTime, then mirrors it into both down-time
    // fields (+0x28/+0x2C) of the subtask when it is a Fall
    // (207). No null check on the subtask (quirk, TERAMATI).
    void SetDownTime(int32 downTime); // 0x6447B4
    // Subtask exists and is a Fall (207).
    bool IsFalling() const;           // 0x6447F8

public: // protected in the original (DWARF order; access
        // BELUM TERBUKTI)
    AnimationId m_animID;     // 0x18
    AssocGroupId m_animGroup; // 0x1C
    int32 m_iDownTime;        // 0x20
    uint8 m_pad24[4];         // 0x24

    // 205 -> GetUp, 207 -> Fall, anything else nullptr.
    CTask* CreateSubTask(int32 type); // 0x644948
};
VALIDATE_SIZE(CTaskComplexFallAndGetUp, 0x28);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexFallAndGetUp, m_animID, 0x18);
VALIDATE_OFFSET(CTaskComplexFallAndGetUp, m_animGroup, 0x1C);
VALIDATE_OFFSET(CTaskComplexFallAndGetUp, m_iDownTime, 0x20);
#pragma GCC diagnostic pop
