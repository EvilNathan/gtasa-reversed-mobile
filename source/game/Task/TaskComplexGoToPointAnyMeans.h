#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex, CTaskTimer

// CTaskComplexGoToPointAnyMeans — original in Task/TaskGoTo.cpp
// (DWARF decl Task/TaskGoTo.h:1446, size 0x48). All 15 ledger
// symbols reimplemented in TaskComplexGoToPointAnyMeans.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT yet
// verified on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 918. Subtask types created here: 701 enter car as
// driver, 704 leave car, 710 drive to point, 832 create car
// and get in, 903 go to point and stand still (inline ctor),
// 906 follow node route (inline ctor), 1302 (finished; passed
// to CreateSubTask, which returns nullptr for it).
//
// Quirks kept (TERAMATI): Clone/Serialize do not copy or save
// the force-make-car timer (Clone zeroes it via the ctor);
// ControlSubTask replaces m_pTargetVehicle with a stolen car
// without cleaning up the old reference first; the timer is
// only started when m_iDesiredCarModel != -1, but an already
// active timer can still force a car (even model -1) once out
// of time; the pad at 0x2C and the timer pad at 0x46 are left
// as whatever the allocation contained.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex/CTaskTimer come from
//   TaskComplexFollowNodeRoute.h; the identical CTaskComplex
//   copy in TaskManager.h must not be included in the same
//   TU. CTask comes from TaskAttack.h via it.
// - CPed/CVehicle/CEvent are forward-declared only; the .cpp
//   reaches their fields by raw offset (each offset noted)
//   and other externals via asm labels with the original
//   mangled names. The inline-constructed subtasks (903/906)
//   get their vtable pointers from weak extern references to
//   the original vtable symbols, so host tests link without
//   stubbing them.

class CPed;
class CVehicle;
class CEvent;

class CTaskComplexGoToPointAnyMeans : public CTaskComplex {
public:
    static const float ms_fTargetRadius;   // 0x760A9C, 0.5
    static const float ms_fOnFootDistance; // 0x760AA0, 50

    CTaskComplexGoToPointAnyMeans(int32 moveState,
                                  const CVector& target,
                                  float targetRadius,
                                  int32 desiredCarModel);
    // 0x63B45C (C1/C2), vehicle null
    // Registers the vehicle reference only when non-null.
    CTaskComplexGoToPointAnyMeans(int32 moveState,
                                  const CVector& target,
                                  CVehicle* vehicle,
                                  float targetRadius,
                                  int32 desiredCarModel);
    // 0x63B4D4 (C1/C2)
    // Cleans up the vehicle reference when non-null.
    ~CTaskComplexGoToPointAnyMeans() override;
    // 0x63B578 / D0 0x63B5B8

    CTask* Clone() const override;        // 0x63FD5C
    int32 GetTaskType() const override;   // 0x63FDEC, 918
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x63B600
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x63B944
    CTask* ControlSubTask(CPed* ped) override;     // 0x63B9B8
    void Serialize() override;                     // 0x63FDF4

    static CTask* CreateTask(); // 0x589E68

    // Declared in the original header (DWARF TaskGoTo.h:1472)
    // but only ever inlined — no out-of-line symbol in the
    // ledger, so the body is inline here too (semantics
    // INFERENSI from the name/field).
    void SetTarget(const CVector& target) { m_vTarget = target; }

public: // protected in the original (DWARF)
    CVector m_vTarget;          // 0x18
    int32 m_iMoveState;         // 0x24
    float m_fTargetRadius;      // 0x28
    uint8 m_pad2C[4];           // 0x2C, untouched by the ctors
    CVehicle* m_pTargetVehicle; // 0x30
    int32 m_iDesiredCarModel;   // 0x38
    CTaskTimer m_forceMakeCarTimer; // 0x3C

    // Unknown types (incl. 1302) return nullptr (TERAMATI).
    CTask* CreateSubTask(int32 type, CPed* ped) const;
    // 0x63B6CC
};
VALIDATE_SIZE(CTaskComplexGoToPointAnyMeans, 0x48);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexGoToPointAnyMeans, m_vTarget, 0x18);
VALIDATE_OFFSET(CTaskComplexGoToPointAnyMeans, m_iMoveState, 0x24);
VALIDATE_OFFSET(CTaskComplexGoToPointAnyMeans, m_fTargetRadius,
                0x28);
VALIDATE_OFFSET(CTaskComplexGoToPointAnyMeans, m_pTargetVehicle,
                0x30);
VALIDATE_OFFSET(CTaskComplexGoToPointAnyMeans, m_iDesiredCarModel,
                0x38);
VALIDATE_OFFSET(CTaskComplexGoToPointAnyMeans, m_forceMakeCarTimer,
                0x3C);
#pragma GCC diagnostic pop
