#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex (via TaskAttack.h: CTask)

// CTaskComplexGetOnBoatSeat — original in
// Task/TaskCarAccessories.cpp (DWARF decl
// Task/TaskCarAccessories.h:1577, size 0x20, sole member at
// 0x18; the member name m_pTargetVehicle is INFERENSI from
// the sibling boat tasks, the offset/size are TERAMATI).
// All 11 ledger symbols (9 bodies; C1/C2 and D1/D2 share
// addresses) reimplemented in TaskComplexGetOnBoatSeat.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device. Claims are TERAMATI (read from
// the binary/DWARF) unless marked INFERENSI / BELUM
// TERBUKTI.
//
// Task type 831. Behaviour (TERAMATI): CreateFirstSubTask
// ignores the ped and builds a CTaskSimpleRunAnim (alloc
// 0x30, AssocGroupId 0, blend 1.0f, bool false) whose
// AnimationId is 60 (ANIM_STD_CAR_SIT, name INFERENSI from
// Animation/AnimManager.h) when bit 10 (0x400) of the
// handling flags int at vehicle+0x4A8 -> +0xCC is set, else
// 81 (ANIM_STD_BOAT_DRIVE, same INFERENSI); the flags are
// read before the allocation. The vehicle/handling
// pointers are dereferenced without a null check (quirk).
// CreateNextSubTask always returns nullptr (ped unused),
// ControlSubTask returns m_pSubTask unchanged, and
// MakeAbortable forwards to m_pSubTask only for priority
// exactly 2, returning false otherwise without touching
// the subtask; a null m_pSubTask is dereferenced on the
// priority-2 path (quirks). There is no Serialize or
// CreateSubTask override (not in the ledger), so the
// CTask/CTaskComplex slots are inherited (TERAMATI). The
// semantic name of handling-flag bit 10 is BELUM TERBUKTI
// (the same 0x400 test picks 60 vs 81 in
// CCarEnterExit::AddInCarAnim).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h;
//   the identical copy in TaskManager.h must not be
//   included in the same TU.
// - CPed/CVehicle/CEvent are forward-declared only; the
//   .cpp reaches vehicle/handling fields by raw offset
//   (each offset noted) and other externals via asm labels
//   with the original mangled names.
//   TaskComplexEnterBoatAsDriver.cpp already references
//   this ctor via an asm label; switch it to this
//   header/ctor at dedupe.

class CPed;
class CVehicle;
class CEvent;

class CTaskComplexGetOnBoatSeat : public CTaskComplex {
public:
    // The vehicle reference is registered only when
    // non-null (TERAMATI).
    CTaskComplexGetOnBoatSeat(CVehicle* vehicle);
    // 0x6159A4 (C1/C2)
    ~CTaskComplexGetOnBoatSeat() override;
    // 0x6159F4 (D1/D2) / D0 0x615A34

    CTask* Clone() const override;      // 0x6172C0
    int32 GetTaskType() const override; // 0x617318, returns 831
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override;
    // 0x615A7C; forwards only when priority == 2.
    CTask* CreateNextSubTask(CPed* ped) override;
    // 0x615A9C; always nullptr.
    CTask* CreateFirstSubTask(CPed* ped) override;
    // 0x615AA4; CTaskSimpleRunAnim, anim 60/81 (see above).
    CTask* ControlSubTask(CPed* ped) override;
    // 0x615AFC; returns m_pSubTask unchanged.

public: // protected in the original (DWARF order, INFERENSI)
    CVehicle* m_pTargetVehicle; // 0x18
};
VALIDATE_SIZE(CTaskComplexGetOnBoatSeat, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexGetOnBoatSeat, m_pTargetVehicle,
                0x18);
#pragma GCC diagnostic pop
