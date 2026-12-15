#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask, CTaskSimple, fwd decls

// CTaskSimplePickUpBike — original in Task/TaskCarAccessories.cpp
// (DWARF decl Task/TaskCarAccessories.h:278, size 0x38, members
// at lines 307-313). All 12 ledger symbols reimplemented in
// TaskSimplePickUpBike.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256 12527bfd...,
// 0x60EB20..0x60EEA8 plus Clone/GetTaskType at
// 0x616720/0x616798). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 804 (0x324). Quirks kept as read (TERAMATI):
// - The ctor leaves the padding at 0x11..0x17 and 0x2C..0x2F
//   untouched. Clone copies only vehicle/door/utility;
//   m_bIsFinished/m_pAnim reset. The utility pointer is not
//   owned (dtor never deletes it) and the dtor does not null
//   m_pAnim after re-pointing its finish callback at
//   DefaultAnimCB.
// - MakeAbortable acts ONLY at priority 2: it kills the anim
//   (-1000.0f at m_pAnim+0x34, INFERENSI m_fBlendDelta) when
//   set, clears bit 3 of the byte at vehicle+0x800 (flag name
//   BELUM TERBUKTI) and returns true. The vehicle is
//   dereferenced unchecked there, so priority 2 with no
//   vehicle faults; m_pAnim is not nulled and its callback is
//   not reset. Any other priority returns false and touches
//   nothing. Ped/event unused.
// - ProcessPed returns true when finished, and also when
//   there is no vehicle (without setting m_bIsFinished).
//   Otherwise it starts the anim if none is running
//   (StartAnim inlined in the original), then: if bit 3 of
//   vehicle+0x800 is already set it returns false; else if
//   the anim id (int16 at m_pAnim+0x44) is 351..354 and the
//   anim time (float at m_pAnim+0x38) exceeds 0.4667f it sets
//   that bit. Every unfinished path returns false, including
//   when BlendAnimation returned null (its result is passed
//   to SetFinishCallback unchecked, then the null anim makes
//   ProcessPed return false).
// - StartAnim picks the anim id from the door and the sign of
//   the float at (vehicle+0x18 matrix ptr)+0x08 (INFERENSI
//   up-vector z, cf. TaskSimpleCarGetOut): door 10/11
//   (m_iTargetDoor & ~1 == 10) gives 351 when that float is
//   > 0 and 353 otherwise (zero/NaN included); any other door
//   gives 352 when it is < 0 and 354 otherwise (zero/NaN
//   included). Blend delta is 8.0f. Vehicle, handling
//   (vehicle+0x4A8, anim-group byte at +0xDE, names
//   INFERENSI), ped and the BlendAnimation result are all
//   unchecked, and an already-running anim is overwritten.
// - SetPedPosition passes the utility pointer unchecked to
//   the utility's ProcessPed(ped, vehicle, anim) and always
//   returns true. FinishAnimPickUpBikeCB clears m_pAnim and
//   sets m_bIsFinished on the data task; its association
//   argument is unused and data is not null-checked (the
//   anim blend is not killed).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h; CPed/CVehicle/
//   CEvent/CAnimBlendAssociation are forward-declared there,
//   CTaskUtilityLineUpPedWithCar below. The .cpp reaches
//   ped/vehicle/anim fields by raw offset (each offset noted)
//   and externals via asm labels with the original mangled
//   names. Members are public here, matching the other task
//   headers in this tree (DWARF shows no accessibility for
//   them, so the original access is BELUM TERBUKTI).
// - TaskComplexEnterCar.cpp reaches the ctor via an asm label
//   with the same mangled name; replace that with this header
//   at dedupe. tests/collision_stubs.cpp and
//   tests/test_task_complex_enter_car.cpp carry weak stubs
//   for the ctor; the real symbol wins at link.

class CTaskUtilityLineUpPedWithCar;

class CTaskSimplePickUpBike : public CTaskSimple {
public:
    bool m_bIsFinished;             // 0x10
    uint8 m_pad11[7];               // 0x11, untouched by ctor
    CAnimBlendAssociation* m_pAnim; // 0x18
    CVehicle* m_pTargetVehicle;     // 0x20
    int32 m_iTargetDoor;            // 0x28
    uint8 m_pad2C[4];               // 0x2C, untouched by ctor
    CTaskUtilityLineUpPedWithCar* m_pUtility; // 0x30

    // Registers a reference to the vehicle when non-null
    // (TERAMATI); the utility pointer is not owned.
    CTaskSimplePickUpBike(CVehicle* vehicle, int32 door,
                          CTaskUtilityLineUpPedWithCar* utility);
    // 0x60EB20 (C1/C2)
    ~CTaskSimplePickUpBike() override; // 0x60EB94 / D0 0x60EBEC

    CTask* Clone() const override;      // 0x616720
    int32 GetTaskType() const override; // 0x616798, returns 804
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x60EC4C
    bool ProcessPed(CPed* ped) override;              // 0x60EC88
    bool SetPedPosition(CPed* ped) override;          // 0x60EE74

    // Starts the pick-up-bike anim and arms the finish
    // callback (see header notes for the anim-id table).
    void StartAnim(const CPed* ped); // 0x60EDCC

    static void FinishAnimPickUpBikeCB(
        CAnimBlendAssociation* anim, void* data); // 0x60EE98
};
VALIDATE_SIZE(CTaskSimplePickUpBike, 0x38);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimplePickUpBike, m_bIsFinished, 0x10);
VALIDATE_OFFSET(CTaskSimplePickUpBike, m_pAnim, 0x18);
VALIDATE_OFFSET(CTaskSimplePickUpBike, m_pTargetVehicle, 0x20);
VALIDATE_OFFSET(CTaskSimplePickUpBike, m_iTargetDoor, 0x28);
VALIDATE_OFFSET(CTaskSimplePickUpBike, m_pUtility, 0x30);
#pragma GCC diagnostic pop
