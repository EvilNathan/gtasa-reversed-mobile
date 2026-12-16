#pragma once

#include "../../core/Types.h"
#include "TaskComplexUseEffect.h" // base (CTaskComplex via
                                  // TaskComplexFollowNodeRoute.h)

// CTaskComplexUseEffectSprinting -- original in
// Task/TaskBasic.h (DWARF decl line 1798, size 0x40; the
// DWARF copy is limited: no members/inheritance children,
// so the base is TERAMATI from the vtable relocations and
// the inlined base ctor/dtor bodies in Clone/D0). All 3
// ledger symbols reimplemented in
// TaskComplexUseEffectSprinting.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified
// on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 260. No members of its own; layout is the
// CTaskComplexUseEffect layout. The ctor (TaskBasic.h:1802)
// has no out-of-line symbol in the target -- DWARF marks it
// DW_INL_inlined (Clone at header line 1811, and
// TaskBasic.cpp:5854) -- so it is inline here: base ctor
// (which sets m_iMoveState 4 and registers a reference on a
// non-null entity), then m_iMoveState overwritten with 7.
//
// Quirks kept (TERAMATI): Clone carries over only
// m_pEffect/m_pEntity; the clone always sprints (7) with
// m_pAttractor/m_pPed null and m_bAbort false, whatever the
// source held. The allocation is not null-checked before
// the ctor writes through it. Pad bytes 0x3D..0x3F are
// untouched by the original ctor/Clone.
//
// Vtable _ZTV30CTaskComplexUseEffectSprinting @ 0x835D70
// (size 0x78, address point +0x10), 13 slots TERAMATI from
// relocations: 0 CTaskComplexUseEffect D2 (0x5F9ABC; no own
// D1/D2 symbol -- the empty derived dtor folds into the
// base one, INFERENSI), 1 own D0, 2 Clone,
// 3 CTaskComplex::GetSubTask, 4 CTaskComplex::IsSimpleTask,
// 5 GetTaskType, 6 CTask::StopTimer,
// 7 CTaskComplexUseEffect::MakeAbortable, 8 CTask::Serialize,
// 9 CTaskComplex::SetSubTask,
// 10 CTaskComplexUseEffect::CreateNextSubTask,
// 11 CTaskComplexUseEffect::CreateFirstSubTask,
// 12 CTaskComplexUseEffect::ControlSubTask. The target has
// no _ZTI/_ZTS for this class (TERAMATI from nm); defining
// the dtor out-of-line here also emits D1/D2 and typeinfo
// (known mismatch, as in the attractor Sprint sibling).
// BELUM TERBUKTI whether any TU relies on slot 0 being the
// base D2.
//
// Integration conflicts (do not edit those files from
// here; dedupe when integrating):
// - Base class comes from TaskComplexUseEffect.h, which
//   takes CTaskComplex from TaskComplexFollowNodeRoute.h;
//   the identical CTaskComplex copy in TaskManager.h (and
//   the pure-virtual one in TaskComplex.h) must not be
//   included in the same TU.
// - TaskComplexUseClosestFreeScriptedAttractor.cpp
//   inline-constructs this class by raw layout with a weak
//   extern reference to its vtable; that copy can use this
//   header at dedupe (layout agrees: size 0x40,
//   m_iMoveState at 0x38).

class CTaskComplexUseEffectSprinting
    : public CTaskComplexUseEffect {
public:
    // Inline in the original; see header note.
    CTaskComplexUseEffectSprinting(C2dEffect* effect,
                                  CEntity* entity)
        : CTaskComplexUseEffect(effect, entity) {
        m_iMoveState = 7;
    } // TaskBasic.h:1802
    // Weak in the original (implicit/header dtor); defined
    // weak out-of-line in the .cpp.
    ~CTaskComplexUseEffectSprinting() override; // D0 0x5FD6A8
    CTask* Clone() const override;              // 0x5FD70C
    int32 GetTaskType() const override; // 0x5FD798, 260
};
VALIDATE_SIZE(CTaskComplexUseEffectSprinting, 0x40);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
// No own members; inherited layout (see base header).
VALIDATE_OFFSET(CTaskComplexUseEffectSprinting, m_pSubTask,
                0x10);
VALIDATE_OFFSET(CTaskComplexUseEffectSprinting, m_pEffect,
                0x18);
VALIDATE_OFFSET(CTaskComplexUseEffectSprinting, m_pEntity,
                0x20);
VALIDATE_OFFSET(CTaskComplexUseEffectSprinting, m_pAttractor,
                0x28);
VALIDATE_OFFSET(CTaskComplexUseEffectSprinting, m_pPed, 0x30);
VALIDATE_OFFSET(CTaskComplexUseEffectSprinting, m_iMoveState,
                0x38);
VALIDATE_OFFSET(CTaskComplexUseEffectSprinting, m_bAbort, 0x3C);
#pragma GCC diagnostic pop
