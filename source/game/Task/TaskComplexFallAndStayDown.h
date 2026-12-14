#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex; CTask and
                                        // AnimationId/AssocGroupId
                                        // fwd-decls via TaskAttack.h

// CTaskComplexFallAndStayDown — original in Task/TaskJumpFall.cpp
// (DWARF decl Task/TaskJumpFall.h:203, size 0x20). All 16 ledger
// symbols reimplemented in TaskComplexFallAndStayDown.cpp from
// the arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 209. The only subtask is CTaskSimpleFall (207, size
// 0x30), built inline (its ctor inlined, TERAMATI) with both
// down-time fields set to 99999999 (stay down). There is no
// get-up step: CreateNextSubTask always returns nullptr after
// calling GetTaskType() on the subtask and discarding the
// result (quirk, TERAMATI).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h (the
//   identical copy in TaskManager.h must not be included in the
//   same TU); CTask/AnimationId/AssocGroupId from TaskAttack.h.
// - CPed/CEvent are forward-declared only; externals are reached
//   via asm labels with the original mangled names. The inline
//   subtask gets its vtable pointer from a weak extern reference
//   to the original vtable symbol, so host tests link without
//   stubbing it.

class CPed;

class CTaskComplexFallAndStayDown : public CTaskComplex {
public:
    CTaskComplexFallAndStayDown(AnimationId animID,
                                AssocGroupId animGroup);
    // 0x644A54 (C1/C2)
    // fallDir (INFERENSI name) 0..3 selects m_animID =
    // AnimationId(24 + fallDir) (ANIM_STD_HIGHIMPACT_*); any
    // other value (unsigned compare, so negatives too) leaves
    // m_animID as whatever the allocation contained (quirk,
    // TERAMATI). m_animGroup is always 0 here.
    CTaskComplexFallAndStayDown(int32 fallDir); // 0x644A98 (C1/C2)
    ~CTaskComplexFallAndStayDown() override; // 0x644AE0 / D0 0x644AE4

    CTask* Clone() const override;      // 0x64CEAC
    int32 GetTaskType() const override; // 0x64CEFC, returns 209
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x644B08
    CTask* CreateNextSubTask(CPed* ped) override;     // 0x644BCC
    CTask* CreateFirstSubTask(CPed* ped) override;    // 0x644C64
    CTask* ControlSubTask(CPed* ped) override;        // 0x644CC8
    void Serialize() override;                        // 0x64CF04

    static CTask* CreateTask(); // 0x584AF0

public: // protected in the original (access BELUM TERBUKTI)
    AnimationId m_animID;     // 0x18
    AssocGroupId m_animGroup; // 0x1C

    // 207 -> Fall, anything else nullptr.
    CTask* CreateSubTask(int32 type); // 0x644BF0
};
VALIDATE_SIZE(CTaskComplexFallAndStayDown, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexFallAndStayDown, m_animID, 0x18);
VALIDATE_OFFSET(CTaskComplexFallAndStayDown, m_animGroup, 0x1C);
#pragma GCC diagnostic pop
