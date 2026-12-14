#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask, CTaskSimple, fwd decls

// CTaskSimpleCarSlowDragPedOut — original in
// Task/TaskCarAccessories.cpp (DWARF decl
// Task/TaskCarAccessories.h:1169, size 0x40). All 13 ledger
// symbols reimplemented in TaskSimpleCarSlowDragPedOut.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd..., 0x612A44..0x61329C plus
// Clone/GetTaskType at 0x616E3C/0x616EC4). Status: reversed,
// NOT yet verified on device. Claims are TERAMATI (read from
// the binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
// Member names/types/offsets are DWARF
// (TaskCarAccessories.h:1199-1205).
//
// Task type 820 (0x334). Quirks kept as read (TERAMATI):
// - Anim id by door everywhere except ComputeAnimID: doors
//   10/11 -> 364, door 18 -> 366, every other door -> 365
//   (no range check).
// - ComputeAnimID(assocGroup&, animId&) const (parameter
//   roles INFERENSI from the stores; DWARF has no parameter
//   names): only doors 8/9/10/11/18 write animId
//   (365/365/364/364/366, .rodata table 0x75FC80 + mask
//   0x40F); any other door leaves animId untouched and feeds
//   its incoming value to GetGroup. assocGroup always gets
//   the GetGroup result; the vehicle is dereferenced
//   unchecked.
// - MakeAbortable returns true ONLY at priority 2: kills the
//   anim blend (-1000.0f at m_pAnim+0x34, INFERENSI
//   m_fBlendDelta, when set), then, when a vehicle is set,
//   calls vehicle vtable slot 29 (INFERENSI ProcessOpenDoor)
//   with (ped, door, assocGroup, animId, 1.0f). Any other
//   priority returns false and touches nothing. Event
//   unused.
// - ProcessPed: finished -> true. No vehicle -> true without
//   setting m_bIsFinished. Handling anim-group byte
//   (vehicle+0x4A8 -> +0xDE, names INFERENSI) 0x0F or 0x18
//   -> true; 0x10 with door 8 -> true. With an anim:
//   ProcessOpenDoor(ped, door, assocGroup, animId, float
//   time at m_pAnim+0x38), returns false. Without an anim it
//   starts one inline (duplicated StartAnim body, NOT a
//   call: BlendAnimation on ped+0x20 clump, blend +1000.0f,
//   result unchecked before SetFinishCallback), then speech
//   (below), then falls into the same ProcessOpenDoor tail
//   and returns false — even when the vehicle/occupant
//   lookup found nothing (the tail then dereferences the
//   vehicle unchecked).
// - Speech after starting the anim (SayJacking/SayJacked
//   bodies inlined, INFERENSI from the standalone functions
//   at 0x613070/0x613110; the unsigned arg is 0): occupant
//   is *(vehicle+0x5A0) for door 10, else
//   *(vehicle+0x5A8 + ComputePassengerIndexFromCarDoor*8);
//   no occupant -> no speech. Otherwise rand() decides the
//   order: (rand() & 0x3FF) < 0x201 tries SayJacked
//   (occupant speaks 0x77/0x76 by vehicle audio type) first
//   and SayJacking (ped speaks 0x79/0x7C, or 0x7A/0x7B by
//   occupant female-for-audio) only if it failed; otherwise
//   the reverse. "Failed" is (~Say(...) & 0xFFFF) == 0, i.e.
//   Say returned low bits all set (INFERENSI -1). Vehicle
//   audio type (vehicle+0x198) is re-queried between checks,
//   never cached across them (TERAMATI call order).
// - StartAnim does NOT remove the car-sit anim (unlike the
//   get-out sibling) and dereferences vehicle/ped unchecked.
// - SetPedPosition calls the utility's ProcessPed(ped,
//   vehicle, anim) with the utility pointer unchecked and
//   always returns true.
// - FinishAnimCarSlowDragPedOutCB sets m_bIsFinished, clears
//   m_pAnim (association argument unused, blend not killed),
//   then ProcessOpenDoor(nullptr, door, assocGroup, animId,
//   1.0f) when a vehicle is set. Then, only when the int32
//   at vehicle+0x734 (INFERENSI m_baseVehicleType) is 0, it
//   bumps the door status: GetDoorStatus(vehicle+0x758,
//   door) is called up to three times (quirk) — proceed
//   when the first call returns 0, or the second returns 2;
//   SetDoorStatus gets (third call result + 1).
// - m_bQuitAfterDraggingPedOut is stored (ctor masks the
//   bool to 1 bit) and copied raw by Clone (a poked byte
//   > 1 survives Clone, quirk), but no function of this
//   class ever reads it (TERAMATI). Clone resets
//   m_bIsFinished/m_pAnim. The utility pointer is not owned
//   (dtor never deletes it).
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
//   label with the same mangled name; replace that with this
//   header at dedupe. tests/collision_stubs.cpp carries a
//   weak stub for the ctor; the real symbol wins at link.

class CTaskUtilityLineUpPedWithCar;

class CTaskSimpleCarSlowDragPedOut : public CTaskSimple {
public:
    bool m_bIsFinished;             // 0x10
    uint8 m_pad11[7];               // 0x11
    CAnimBlendAssociation* m_pAnim; // 0x18
    CVehicle* m_pTargetVehicle;     // 0x20
    int32 m_iTargetDoor;            // 0x28
    uint8 m_pad2C[4];               // 0x2C
    CTaskUtilityLineUpPedWithCar* m_pUtility; // 0x30
    bool m_bQuitAfterDraggingPedOut;          // 0x38
    uint8 m_pad39[7];                         // 0x39

    // Registers a reference to the vehicle when non-null
    // (TERAMATI); the utility pointer is not owned.
    CTaskSimpleCarSlowDragPedOut(
        CVehicle* vehicle, int32 door,
        CTaskUtilityLineUpPedWithCar* utility,
        bool quitAfterDraggingPedOut);
    // 0x612A44 (C1/C2)
    ~CTaskSimpleCarSlowDragPedOut() override; // 0x612ACC / D0 0x612B24

    CTask* Clone() const override;      // 0x616E3C
    int32 GetTaskType() const override; // 0x616EC4, returns 820
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x612B84
    bool ProcessPed(CPed* ped) override;              // 0x612CCC
    bool SetPedPosition(CPed* ped) override;          // 0x61316C

    // Parameter roles INFERENSI (see header notes).
    void ComputeAnimID(int32& assocGroup,
                       int32& animId) const; // 0x612C50
    void StartAnim(const CPed* ped);         // 0x612FC8

    static void FinishAnimCarSlowDragPedOutCB(
        CAnimBlendAssociation* anim, void* data); // 0x613190
};
VALIDATE_SIZE(CTaskSimpleCarSlowDragPedOut, 0x40);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleCarSlowDragPedOut, m_bIsFinished, 0x10);
VALIDATE_OFFSET(CTaskSimpleCarSlowDragPedOut, m_pAnim, 0x18);
VALIDATE_OFFSET(CTaskSimpleCarSlowDragPedOut, m_pTargetVehicle,
                0x20);
VALIDATE_OFFSET(CTaskSimpleCarSlowDragPedOut, m_iTargetDoor, 0x28);
VALIDATE_OFFSET(CTaskSimpleCarSlowDragPedOut, m_pUtility, 0x30);
VALIDATE_OFFSET(CTaskSimpleCarSlowDragPedOut,
                m_bQuitAfterDraggingPedOut, 0x38);
#pragma GCC diagnostic pop
