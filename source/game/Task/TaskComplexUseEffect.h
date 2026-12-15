#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex (via TaskAttack.h)

// CTaskComplexUseEffect -- original in Task/TaskBasic.cpp
// (DWARF decl Task/TaskBasic.h:1706, size 0x40). All 11
// ledger symbols reimplemented in TaskComplexUseEffect.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device. Claims are TERAMATI (read from
// the binary/DWARF) unless marked INFERENSI / BELUM
// TERBUKTI.
//
// Task type 233. The ctor always stores m_iMoveState 4 and
// m_bAbort false (the Running/Sprinting subclasses write
// 6/7 over m_iMoveState after this ctor, INFERENSI from
// TaskComplexUseClosestFreeScriptedAttractor; their own
// ledger rows are separate). Clone therefore resets the
// move state to 4 and drops m_pAttractor/m_pPed/m_bAbort
// (quirk, TERAMATI).
//
// Quirks kept (TERAMATI): MakeAbortable and ControlSubTask
// dereference m_pSubTask with no null check;
// MakeAbortable deregisters from the attractor manager
// unconditionally once the subtask aborts (even with a
// null attractor) and clears m_pAttractor/m_pPed without
// CleanUpOldReference on m_pPed; ControlSubTask's cop
// path deregisters without clearing either pointer, and
// its no-attractor fallback is a virtual CreateFirstSubTask
// call (vtable slot 11), so subclass overrides run.
// CreateFirstSubTask's m_bAbort path overwrites
// m_pAttractor with nullptr without deregistering and
// leaves m_bAbort set, so every later call also yields
// CTaskSimpleNone. The scripted-effect index is only
// consulted when m_pEntity is null.
//
// Integration conflicts (do not edit those files from
// here; dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h
//   (which includes TaskAttack.h for CTask/CTaskSimple);
//   the identical copy in TaskManager.h must not be
//   included in the same TU.
// - C2dEffect/CEntity/CPedAttractor/CPed/CEvent are
//   forward-declared only; the .cpp reaches their fields
//   by raw offset (each offset noted) and other externals
//   via asm labels with the original mangled names.
//   CTaskSimpleNone has no header; the inline-constructed
//   subtask gets its vtable pointer from a weak extern
//   reference to the original vtable symbol, so host
//   tests link without stubbing it.
// - TaskComplexUseClosestFreeScriptedAttractor.cpp
//   inline-constructs this class (and the Running/
//   Sprinting subclasses) by raw layout; that copy can
//   use this header at dedupe.

class CPed;
class C2dEffect;
class CEntity;
class CPedAttractor;
class CEvent;

class CTaskComplexUseEffect : public CTaskComplex {
public:
    // Registers a reference on entity when non-null
    // (TERAMATI); effect is stored unchecked.
    CTaskComplexUseEffect(C2dEffect* effect,
                          CEntity* entity); // 0x5F3E64 (C1/C2)
    ~CTaskComplexUseEffect() override; // 0x5F9ABC / D0 0x5F3ED8

    CTask* Clone() const override; // 0x5FBEBC
    int32 GetTaskType() const override; // 0x5FBF30, returns 233
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x5F3F3C
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x5F4070
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x5F40C8
    CTask* ControlSubTask(CPed* ped) override;     // 0x5F41A8

public: // protected in the original (DWARF)
    C2dEffect* m_pEffect;       // 0x18
    CEntity* m_pEntity;         // 0x20
    CPedAttractor* m_pAttractor; // 0x28
    CPed* m_pPed;               // 0x30
    int32 m_iMoveState;         // 0x38, 4 from the ctor
    bool m_bAbort;              // 0x3C
    uint8 m_pad3D[3];           // 0x3D, untouched by the ctor
};
VALIDATE_SIZE(CTaskComplexUseEffect, 0x40);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexUseEffect, m_pEffect, 0x18);
VALIDATE_OFFSET(CTaskComplexUseEffect, m_pEntity, 0x20);
VALIDATE_OFFSET(CTaskComplexUseEffect, m_pAttractor, 0x28);
VALIDATE_OFFSET(CTaskComplexUseEffect, m_pPed, 0x30);
VALIDATE_OFFSET(CTaskComplexUseEffect, m_iMoveState, 0x38);
VALIDATE_OFFSET(CTaskComplexUseEffect, m_bAbort, 0x3C);
#pragma GCC diagnostic pop
