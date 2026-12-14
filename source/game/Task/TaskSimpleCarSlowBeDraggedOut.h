#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask, CTaskSimple, fwd decls

// CTaskSimpleCarSlowBeDraggedOut — original in
// Task/TaskCarAccessories.cpp (DWARF decl
// Task/TaskCarAccessories.h:1215, size 0x38). All 13 ledger
// symbols reimplemented in TaskSimpleCarSlowBeDraggedOut.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd..., 0x61329C..0x613840 plus
// Clone/GetTaskType at 0x616ECC/0x616F48). Status: reversed,
// NOT yet verified on device. Claims are TERAMATI (read from
// the binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
// Member names/types/offsets are DWARF
// (TaskCarAccessories.h:1246-1254).
//
// Task type 821 (0x335). Quirks kept as read (TERAMATI):
// - Anim id by door everywhere except ComputeAnimID: doors
//   10/11 (door & ~1 == 10) -> 378, every other door -> 379
//   (no range check).
// - ComputeAnimID(assocGroup&, animId&) const (parameter
//   roles INFERENSI from the stores; DWARF has no parameter
//   names): only doors 8..12 write animId, from the .rodata
//   table at 0x75FD28 = {379, 379, 378, 378, 0} — door 12
//   writes 0 (quirk). Any other door leaves animId untouched
//   and feeds its incoming value to GetGroup. assocGroup
//   always gets the GetGroup result; the vehicle is
//   dereferenced unchecked.
// - Clone does NOT copy m_bDraggedBySelf (or m_bFrontAnim):
//   the inline ctor stores a zero halfword at 0x2C, so the
//   clone always has both false (quirk). m_bIsFinished /
//   m_pAnim also reset.
// - MakeAbortable returns true ONLY at priority 2: kills the
//   anim blend (-1000.0f at m_pAnim+0x34, INFERENSI
//   m_fBlendDelta, when set), then, when a vehicle is set,
//   calls vehicle vtable slot 29 (INFERENSI ProcessOpenDoor)
//   with (ped, door, assocGroup, animId, 1.0f). Any other
//   priority returns false and touches nothing. Event
//   unused.
// - ProcessPed checks the vehicle BEFORE m_bIsFinished: no
//   vehicle -> true. Finished: if the ped clump still has
//   association 39 or 36 -> true; otherwise it blends
//   association 39 (m_bFrontAnim) or 36 in group 0 with
//   +1000.0f, discards the result (m_pAnim untouched), and
//   returns false. Not finished with an anim: ped byte
//   +0x585 bit 0 clear -> true; anim time (m_pAnim+0x38)
//   > 1.7f writes 2 to the int32 at m_pUtility+0x14
//   (utility unchecked); then only m_bDraggedBySelf runs
//   ProcessOpenDoor with the anim time; returns false
//   either way. Not finished without an anim: StartAnim
//   body inlined (not a call), returns false.
// - StartAnim removes the car-sit anim first, dereferences
//   vehicle/ped unchecked, and does not null-check the
//   blended anim before SetFinishCallback / reading its
//   flags halfword at +0x46 (bit 11 -> m_bFrontAnim).
// - SetPedPosition always returns true. No vehicle -> true.
//   Finished with an anim, or not finished with an anim
//   whose float at +0x30 is != 0.0f: utility
//   ProcessPed(ped, vehicle, anim), utility unchecked.
//   Finished without an anim: looks the door anim up on the
//   ped clump, stores it in m_pAnim, runs the utility when
//   found, then clears m_pAnim unconditionally. Otherwise
//   CPed::SetPedPositionInCar(ped).
// - FinishAnimCarSlowBeDraggedOutCB only sets m_bIsFinished
//   and clears m_pAnim (association argument unused, blend
//   not killed, no door handling — unlike the drag-out
//   sibling).
// - DWARF also declares DeleteAnimCarSlowBeDraggedOutCB
//   (TaskCarAccessories.h:1240), but it has no symbol in
//   the binary/ledger, so it is declared only, not defined.
// - The utility pointer is not owned (dtor never deletes
//   it); the dtor only cleans up the vehicle reference and
//   resets the anim finish callback to DefaultAnimCB.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h; CPed/CVehicle/
//   CEvent/CAnimBlendAssociation are forward-declared there,
//   CTaskUtilityLineUpPedWithCar below. The .cpp reaches
//   ped/vehicle/anim fields by raw offset (each offset
//   noted) and externals via asm labels with the original
//   mangled names.
// - Other TUs (e.g. TaskComplexCarSlowBeDraggedOut.cpp)
//   reach this ctor via an asm label with the same mangled
//   name; replace those with this header at dedupe.

class CTaskUtilityLineUpPedWithCar;

class CTaskSimpleCarSlowBeDraggedOut : public CTaskSimple {
public:
    bool m_bIsFinished;             // 0x10
    uint8 m_pad11[7];               // 0x11
    CAnimBlendAssociation* m_pAnim; // 0x18
    CVehicle* m_pTargetVehicle;     // 0x20
    int32 m_iTargetDoor;            // 0x28
    bool m_bDraggedBySelf;          // 0x2C
    bool m_bFrontAnim;              // 0x2D
    uint8 m_pad2E[2];               // 0x2E
    CTaskUtilityLineUpPedWithCar* m_pUtility; // 0x30

    // Registers a reference to the vehicle when non-null
    // (TERAMATI); the utility pointer is not owned.
    CTaskSimpleCarSlowBeDraggedOut(
        CVehicle* vehicle, int32 door,
        CTaskUtilityLineUpPedWithCar* utility,
        bool draggedBySelf);
    // 0x61329C (C1/C2)
    ~CTaskSimpleCarSlowBeDraggedOut() override; // 0x613328 / D0 0x613380

    CTask* Clone() const override;      // 0x616ECC
    int32 GetTaskType() const override; // 0x616F48, returns 821
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x6133E0
    bool ProcessPed(CPed* ped) override;              // 0x6134FC
    bool SetPedPosition(CPed* ped) override;          // 0x61375C

    // Parameter roles INFERENSI (see header notes).
    void ComputeAnimID(int32& assocGroup,
                       int32& animId) const; // 0x613490
    void StartAnim(const CPed* ped);         // 0x6136B4

    static void FinishAnimCarSlowBeDraggedOutCB(
        CAnimBlendAssociation* anim, void* data); // 0x613830
    // Declared in DWARF only; no symbol in the binary.
    static void DeleteAnimCarSlowBeDraggedOutCB(
        CAnimBlendAssociation* anim, void* data);
};
VALIDATE_SIZE(CTaskSimpleCarSlowBeDraggedOut, 0x38);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleCarSlowBeDraggedOut, m_bIsFinished,
                0x10);
VALIDATE_OFFSET(CTaskSimpleCarSlowBeDraggedOut, m_pAnim, 0x18);
VALIDATE_OFFSET(CTaskSimpleCarSlowBeDraggedOut, m_pTargetVehicle,
                0x20);
VALIDATE_OFFSET(CTaskSimpleCarSlowBeDraggedOut, m_iTargetDoor,
                0x28);
VALIDATE_OFFSET(CTaskSimpleCarSlowBeDraggedOut, m_bDraggedBySelf,
                0x2C);
VALIDATE_OFFSET(CTaskSimpleCarSlowBeDraggedOut, m_bFrontAnim,
                0x2D);
VALIDATE_OFFSET(CTaskSimpleCarSlowBeDraggedOut, m_pUtility, 0x30);
#pragma GCC diagnostic pop
