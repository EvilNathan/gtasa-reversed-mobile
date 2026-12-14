#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask, CTaskSimple, fwd decls

// CTaskSimpleCarFallOut — original in Task/TaskCarAccessories.cpp
// (DWARF decl Task/TaskCarAccessories.h:1463, size 0x38). All 13
// ledger symbols reimplemented in TaskSimpleCarFallOut.cpp from
// the arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd..., 0x614DA4..0x61524C plus Clone/GetTaskType
// at 0x617170/0x6171E8). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI. Member names/types/
// offsets are DWARF (TaskCarAccessories.h:1489-1494).
//
// Task type 834 (0x342). Quirks kept as read (TERAMATI):
// - Ctor registers a reference to the vehicle when non-null;
//   the utility pointer is not owned (dtor never deletes it).
//   Clone copies only vehicle/door/utility, so m_bIsFinished
//   and m_pAnim reset.
// - Dtor cleans up the vehicle reference but, unlike the
//   get-out/jump-out siblings, does NOT re-arm the anim finish
//   callback to the default (m_pAnim untouched).
// - MakeAbortable only acts at priority 2 (every other
//   priority returns false; the event is never read). It kills
//   the anim when set (-1000.0f at m_pAnim+0x34, INFERENSI
//   m_fBlendDelta, then SetFinishCallback to the default
//   callback with null data, m_pAnim cleared), then, when a
//   vehicle exists, calls vehicle vtable slot 29 (INFERENSI
//   ProcessOpenDoor) with (ped, door, assoc group, fall-out
//   anim id, 1.0f). Returns true at priority 2 even with no
//   vehicle and no anim; ped is unchecked and m_bIsFinished
//   is not set.
// - Anim id is 387 for doors 10/11 ((door & ~1) == 10) and
//   388 for every other door, no range check (TERAMATI).
// - ProcessPed returns true when there is no vehicle or when
//   finished (vehicle tested first). With an anim it returns
//   true while bit 0 of the byte at ped+0x585 is clear (name
//   BELUM TERBUKTI, INFERENSI in-vehicle flag; ped unchecked),
//   otherwise it calls vehicle vtable slot 29 with (ped,
//   door, assoc group, anim id, anim time float at
//   m_pAnim+0x38) and returns false. With no anim it starts
//   the anim (StartAnim body inlined in the original) and
//   returns false.
// - StartAnim removes the car-sit anim first, then blends
//   with blend delta 1000.0f (.rodata float at 0x7338EC,
//   TERAMATI). Vehicle/handling/ped pointers are unchecked
//   and the BlendAnimation result is not null-checked before
//   SetFinishCallback.
// - ComputeAnimID(assocGroup&, animId&) const (parameter
//   roles INFERENSI from the stores; DWARF has no parameter
//   names): animId is always overwritten with 387/388 (unlike
//   the jump-out sibling, which leaves it for other doors),
//   assocGroup gets the vehicle anim group's GetGroup result;
//   the vehicle pointer is dereferenced unchecked.
// - SetPedPosition always returns true. With no vehicle it
//   does nothing. When finished, or when an anim exists whose
//   float at m_pAnim+0x30 is != 0.0f (name BELUM TERBUKTI;
//   NaN also takes this path), it forwards to
//   m_pUtility->ProcessPed(ped, vehicle, m_pAnim) with the
//   utility pointer unchecked. Otherwise it calls
//   CPed::SetPedPositionInCar(ped).
// - FinishAnimFallOutCB sets m_bIsFinished and clears
//   m_pAnim; it does not kill the anim blend and its
//   association argument is unused. When the vehicle exists
//   and vehicle+0x734 == 0 (INFERENSI m_baseVehicleType) it
//   bumps the door status in the damage manager at
//   vehicle+0x758: GetDoorStatus(door) is called up to three
//   times (quirk) and SetDoorStatus(door, status + 1) runs
//   only when the first result is 0 or the second is 2.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h; CPed/CVehicle/
//   CEvent/CAnimBlendAssociation are forward-declared there,
//   CTaskUtilityLineUpPedWithCar below. The .cpp reaches
//   ped/vehicle/anim fields by raw offset (each offset noted)
//   and externals via asm labels with the original mangled
//   names.
// - TaskComplexCarSlowBeDraggedOut.cpp constructs this task
//   inline with a weak reference to its vtable
//   (_ZTV21CTaskSimpleCarFallOut); the real vtable from this
//   TU wins at link, and that inline construction can be
//   replaced with this header at dedupe.

class CTaskUtilityLineUpPedWithCar;

class CTaskSimpleCarFallOut : public CTaskSimple {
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
    CTaskSimpleCarFallOut(CVehicle* vehicle, int32 door,
                          CTaskUtilityLineUpPedWithCar* utility);
    // 0x614DA4 (C1/C2)
    ~CTaskSimpleCarFallOut() override; // 0x614E18 / D0 0x614E58

    CTask* Clone() const override;      // 0x617170
    int32 GetTaskType() const override; // 0x6171E8, returns 834
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x614EA0
    bool ProcessPed(CPed* ped) override;              // 0x614FC4
    bool SetPedPosition(CPed* ped) override;          // 0x61517C

    void StartAnim(const CPed* ped); // 0x6150E8
    // Parameter roles INFERENSI (see header notes).
    void ComputeAnimID(int32& assocGroup,
                       int32& animId) const; // 0x614F68

    static void FinishAnimFallOutCB(
        CAnimBlendAssociation* anim, void* data); // 0x6151C8
};
VALIDATE_SIZE(CTaskSimpleCarFallOut, 0x38);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleCarFallOut, m_bIsFinished, 0x10);
VALIDATE_OFFSET(CTaskSimpleCarFallOut, m_pAnim, 0x18);
VALIDATE_OFFSET(CTaskSimpleCarFallOut, m_pTargetVehicle, 0x20);
VALIDATE_OFFSET(CTaskSimpleCarFallOut, m_iTargetDoor, 0x28);
VALIDATE_OFFSET(CTaskSimpleCarFallOut, m_pUtility, 0x30);
#pragma GCC diagnostic pop
