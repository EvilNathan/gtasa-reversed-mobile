#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"
#include "TaskComplexGoToPointAiming.h" // CTaskComplexGoToPointAiming
                                        // (CTaskComplex via
                                        // TaskComplexFollowNodeRoute.h,
                                        // CTask/CTaskSimple via
                                        // TaskAttack.h)

// CTaskComplexGoToPointShooting — original in
// Task/TaskGoTo.cpp (DWARF decl Task/TaskGoTo.h:333, size
// 0x50, ctor decl line 336, definition line 1137). All 7
// ledger symbols reimplemented in
// TaskComplexGoToPointShooting.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified
// on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Derived from CTaskComplexGoToPointAiming with no new
// members (same size 0x50, TERAMATI DWARF + vtable
// 0x839B98): CreateNextSubTask/CreateFirstSubTask/
// ControlSubTask slots point at the Aiming bodies, which is
// why those bodies branch on GetTaskType() == 901 — this
// class is the 901 case (gun command/burst 3, occasional
// command 2), while Aiming itself is 924. Only the ctor,
// dtor (D0; the D1 slot points at the Aiming D2, ICF),
// Clone, GetTaskType, Serialize and the static CreateTask
// are its own. The original ctor/Clone inline the Aiming
// ctor (CTaskComplex ctor call, Aiming vptr, field stores,
// then the Shooting vptr); delegating to the reversed
// Aiming ctor here is the same stores, including its
// SetTarget-against-uninitialised-members quirk.
//
// Serialize/CreateTask differ from Aiming (TERAMATI):
// stream order is task type (901 checked), move state,
// move position, aim-entity type + pool reference, aim
// position, move-target radius, slow-down distance —
// radius/slow-down ARE saved here, unlike Aiming, and
// CreateTask restores them from the stream instead of the
// Aiming class statics. Aim-entity types other than 2/3/4
// save the type but no pool reference, and CreateTask
// consumes no reference for them (quirk kept).
//
// Integration conflicts (do not edit those files from
// here; dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h
//   via TaskComplexGoToPointAiming.h; the identical copy in
//   TaskManager.h must not be included in the same TU.
//   CTask/CTaskSimple come from TaskAttack.h via the same
//   chain. No class is redefined here.
// - TaskComplexFleeAnyMeans.cpp reaches the ctor and
//   Task.cpp reaches CreateTask via asm labels;
//   tests/collision_stubs.cpp carries weak inert stubs for
//   both; the real definitions here must win at dedupe.
// - CEntity is forward-declared only (via the Aiming
//   header); the .cpp reaches the entity type byte by raw
//   offset and other externals via asm labels with the
//   original mangled names.

class CTaskComplexGoToPointShooting
    : public CTaskComplexGoToPointAiming {
public:
    CTaskComplexGoToPointShooting(int32 moveState,
                                  const CVector& movePos,
                                  CEntity* aimEntity,
                                  CVector aimPos,
                                  float moveTargetRadius,
                                  float slowDownDistance);
    // 0x633510 (C1/C2)
    ~CTaskComplexGoToPointShooting() override;
    // D0 0x640584; D1 slot = Aiming D2 0x63E110 (ICF)

    CTask* Clone() const override;      // 0x6405CC
    int32 GetTaskType() const override; // 0x6406E0, 901
    void Serialize() override;          // 0x6406E8

    static CTask* CreateTask(); // 0x58867C

    // No new members: layout is the Aiming layout
    // (m_iMoveState 0x18, m_pAimEntity 0x20, m_vecAimPos
    // 0x28, m_vecMovePos 0x34, m_fMoveTargetRadius 0x40,
    // m_fSlowDownDistance 0x44, m_bNewTarget 0x48 bit0).
};
VALIDATE_SIZE(CTaskComplexGoToPointShooting, 0x50);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexGoToPointShooting, m_iMoveState,
                0x18);
VALIDATE_OFFSET(CTaskComplexGoToPointShooting, m_pAimEntity,
                0x20);
VALIDATE_OFFSET(CTaskComplexGoToPointShooting, m_vecAimPos,
                0x28);
VALIDATE_OFFSET(CTaskComplexGoToPointShooting, m_vecMovePos,
                0x34);
VALIDATE_OFFSET(CTaskComplexGoToPointShooting,
                m_fMoveTargetRadius, 0x40);
VALIDATE_OFFSET(CTaskComplexGoToPointShooting,
                m_fSlowDownDistance, 0x44);
VALIDATE_OFFSET(CTaskComplexGoToPointShooting, m_pad49, 0x49);
#pragma GCC diagnostic pop
