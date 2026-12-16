#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex
#include "TaskComplexGoToPointAndStandStill.h" // base class

// CTaskComplexGoToPointUntilCollisionAndStandStill —
// original in Task/TaskGoTo.cpp (DWARF decl
// Task/TaskGoTo.h:514, size 0x38; DWARF is limited: no
// member/inheritance DIEs). All 3 ledger symbols
// reimplemented in
// TaskComplexGoToPointUntilCollisionAndStandStill.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed,
// NOT yet verified on device. Claims are TERAMATI (read
// from the binary/DWARF) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Direct base is CTaskComplexGoToPointAndStandStill with
// no new members (INFERENSI from the vtable relocations
// at 0x839868 and Clone inlining the base ctor: slots
// 0/5/8/10/11/12 are the base D2/GetTaskType (903)/
// Serialize/CreateNextSubTask/CreateFirstSubTask/
// ControlSubTask, slots 3/4/6/9 are CTaskComplex
// GetSubTask/IsSimpleTask, CTask StopTimer and
// CTaskComplex SetSubTask; only slot 1 D0, slot 2 Clone
// and slot 7 MakeAbortable are this class's own).
// Task type therefore stays 903.
//
// Quirks kept (TERAMATI): the ctor is inline-only in the
// original (DWARF TaskGoTo.h:517, no out-of-line symbol)
// and forwards mustOverShootTarget=false/
// stopExactly=false to the base; the flag-byte mask
// (0xE4) also clears the trackingEntity/wasSuccessful
// bits while keeping newTarget and bits 5..7 as the
// allocation contained them (the base header's bitfield
// assignments would preserve bits 3/4, so they are
// cleared explicitly below); Clone goes through the
// ctor, so tracking/wasSuccessful are dropped and the
// base SetTarget compare against uninitialised members
// can drop a radius-only change (see base header);
// MakeAbortable dereferences m_pSubTask even when null,
// and for event types 1/5/6/60 it aborts the subtask
// with priority forced to 0, discards the result and
// always returns false. The names of those event types
// are BELUM TERBUKTI (kept numeric).
//
// Integration conflicts (do not edit those files from
// here; dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h
//   via the base header; the identical copy in
//   TaskManager.h must not be included in the same TU.
//   CTask/CTaskSimple come from TaskAttack.h via it.
// - CPed/CEvent are forward-declared only (via the base
//   header); the .cpp calls their virtuals by raw
//   vtable slot (each slot noted).

class CPed;
class CEvent;

class CTaskComplexGoToPointUntilCollisionAndStandStill
    : public CTaskComplexGoToPointAndStandStill {
public:
    // Inline in the original (TaskGoTo.h:517); Clone's
    // inlined copy is at 0x63E318..0x63E3B8 (DWARF call
    // line 524).
    CTaskComplexGoToPointUntilCollisionAndStandStill(
        int32 moveState, const CVector& target,
        float targetRadius, float slowDownDistance)
        : CTaskComplexGoToPointAndStandStill(
              moveState, target, targetRadius,
              slowDownDistance, false, false) {
        // 0xE4 flag mask (TERAMATI in Clone): also clear
        // trackingEntity/wasSuccessful; newTarget and
        // bits 5..7 keep the allocation bytes (quirk).
        m_bTrackingEntity = false;
        m_bWasSuccessful = false;
    }
    // D0 0x63E2C4 (weak in the original, as here); the
    // original vtable slot 0 is the base D2 0x63E10C.
    ~CTaskComplexGoToPointUntilCollisionAndStandStill()
        override = default;

    // Weak in the original (inlined from TaskGoTo.h),
    // strong here. Goes through the ctor above with the
    // stored fields (TERAMATI).
    CTask* Clone() const override; // 0x63E2E8
    // Event types 1/5/6/60 (slot 2, unsigned <= 60 mask
    // 0x1000000000000062): subtask MakeAbortable(ped, 0,
    // event), result discarded, return false. Null event
    // or any other type: tail-forward (ped, priority,
    // event) to the subtask and return its result
    // unmasked. m_pSubTask is dereferenced even when
    // null (quirk, TERAMATI).
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override;
    // 0x632D9C

    // No new members: layout is the base's (0x18
    // m_iMoveState, 0x1C m_vTarget, 0x28 m_fTargetRadius,
    // 0x2C m_fSlowDownDistance, 0x30 flag byte, 0x31 pad).
};
VALIDATE_SIZE(
    CTaskComplexGoToPointUntilCollisionAndStandStill, 0x38);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(
    CTaskComplexGoToPointUntilCollisionAndStandStill,
    m_pSubTask, 0x10);
VALIDATE_OFFSET(
    CTaskComplexGoToPointUntilCollisionAndStandStill,
    m_iMoveState, 0x18);
VALIDATE_OFFSET(
    CTaskComplexGoToPointUntilCollisionAndStandStill,
    m_vTarget, 0x1C);
VALIDATE_OFFSET(
    CTaskComplexGoToPointUntilCollisionAndStandStill,
    m_fTargetRadius, 0x28);
VALIDATE_OFFSET(
    CTaskComplexGoToPointUntilCollisionAndStandStill,
    m_fSlowDownDistance, 0x2C);
VALIDATE_OFFSET(
    CTaskComplexGoToPointUntilCollisionAndStandStill,
    m_pad31, 0x31);
#pragma GCC diagnostic pop
