#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask, CTaskSimple, fwd decls

// CTaskSimpleCarOpenLockedDoorFromOutside — original in
// Task/TaskCarAccessories.cpp (DWARF decl
// Task/TaskCarAccessories.h:232, size 0x38). All 12 ledger
// symbols reimplemented in
// TaskSimpleCarOpenLockedDoorFromOutside.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd..., 0x60E864..0x60EB20 plus Clone/
// GetTaskType at 0x6166A0/0x616718). Status: reversed, NOT
// yet verified on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
// Member names/types/offsets are DWARF
// (TaskCarAccessories.h:262-268).
//
// Task type 803 (0x323). Quirks kept as read (TERAMATI):
// - Door anim id is pure arithmetic, no table: doors whose
//   value with bit 0 cleared equals 10 (i.e. 10 and 11) use
//   anim 389 (0x185), every other door value uses 390.
// - MakeAbortable only acts at priority 2: it stores
//   -1000.0f at m_pAnim+0x34 (INFERENSI m_fBlendDelta) when
//   an anim is set and returns true; unlike the unlocked
//   sibling it never touches the vehicle. Any other
//   priority returns false. Ped/event arguments are unused.
// - ProcessPed returns true when m_bIsFinished or when no
//   vehicle is set (without setting m_bIsFinished in the
//   latter case), false when an anim is already running,
//   and otherwise starts the anim (StartAnim inlined in the
//   original) and returns false in the same call.
// - StartAnim never null-checks the vehicle, its handling
//   pointer (vehicle+0x4A8, anim-group byte at +0xDE; names
//   INFERENSI), the ped, or the BlendAnimation result: the
//   finish callback is armed on whatever it returned.
// - FinishAnimCarOpenLockedDoorFromOutsideCB only clears
//   m_pAnim and sets m_bIsFinished; it does not touch the
//   vehicle (unlike the unlocked sibling). Its association
//   argument is unused and the data pointer is unchecked.
// - Clone does not copy m_bIsFinished/m_pAnim; the ctor
//   resets both. The utility pointer is not owned (the dtor
//   never deletes it) and SetPedPosition passes it unchecked
//   to the utility's ProcessPed, always returning true.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h; CPed/CVehicle/
//   CEvent/CAnimBlendAssociation are forward-declared there,
//   CTaskUtilityLineUpPedWithCar below. The .cpp reaches
//   ped/vehicle/anim fields by raw offset (each offset
//   noted) and externals via asm labels with the original
//   mangled names.
// - TaskComplexEnterCar.cpp reaches the ctor via an asm
//   label with the same mangled name, and
//   tests/collision_stubs.cpp carries a weak inert stub of
//   it; replace both with this header at dedupe.

class CTaskUtilityLineUpPedWithCar;

class CTaskSimpleCarOpenLockedDoorFromOutside
    : public CTaskSimple {
public:
    bool m_bIsFinished;             // 0x10
    uint8 m_pad11[7];               // 0x11
    CAnimBlendAssociation* m_pAnim; // 0x18
    CVehicle* m_pTargetVehicle;     // 0x20
    int32 m_iTargetDoor;            // 0x28
    uint8 m_pad2C[4];               // 0x2C
    CTaskUtilityLineUpPedWithCar* m_pUtility; // 0x30

    // Registers a reference to the vehicle when non-null
    // (TERAMATI); the utility pointer is not owned.
    CTaskSimpleCarOpenLockedDoorFromOutside(
        CVehicle* vehicle, int32 door,
        CTaskUtilityLineUpPedWithCar* utility); // 0x60E864
    ~CTaskSimpleCarOpenLockedDoorFromOutside() override;
    // 0x60E8D8 / D0 0x60E930

    CTask* Clone() const override;      // 0x6166A0
    int32 GetTaskType() const override; // 0x616718, returns 803
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x60E990
    bool ProcessPed(CPed* ped) override;              // 0x60E9B8
    bool SetPedPosition(CPed* ped) override;          // 0x60EAEC

    // Starts the locked-door anim and arms the finish
    // callback. Vehicle/ped unchecked (see header quirks).
    void StartAnim(const CPed* ped); // 0x60EA64

    static void FinishAnimCarOpenLockedDoorFromOutsideCB(
        CAnimBlendAssociation* anim, void* data); // 0x60EB10
};
VALIDATE_SIZE(CTaskSimpleCarOpenLockedDoorFromOutside, 0x38);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleCarOpenLockedDoorFromOutside,
                m_bIsFinished, 0x10);
VALIDATE_OFFSET(CTaskSimpleCarOpenLockedDoorFromOutside, m_pAnim,
                0x18);
VALIDATE_OFFSET(CTaskSimpleCarOpenLockedDoorFromOutside,
                m_pTargetVehicle, 0x20);
VALIDATE_OFFSET(CTaskSimpleCarOpenLockedDoorFromOutside,
                m_iTargetDoor, 0x28);
VALIDATE_OFFSET(CTaskSimpleCarOpenLockedDoorFromOutside, m_pUtility,
                0x30);
#pragma GCC diagnostic pop
