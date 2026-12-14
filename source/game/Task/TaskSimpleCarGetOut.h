#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask, CTaskSimple, fwd decls

// CTaskSimpleCarGetOut — original in Task/TaskCarAccessories.cpp
// (DWARF decl Task/TaskCarAccessories.h:846, size 0x40). All 13
// ledger symbols reimplemented in TaskSimpleCarGetOut.cpp from
// the arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd..., 0x611634..0x611C38 plus Clone/GetTaskType
// at 0x616BE4/0x616C60). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI. Member names/types/
// offsets are DWARF (TaskCarAccessories.h:875-884).
//
// Task type 813 (0x32D). Quirks kept as read (TERAMATI):
// - MakeAbortable returns true ONLY at priority 2 (killing the
//   anim via -1000.0f at m_pAnim+0x34, INFERENSI m_fBlendDelta,
//   when set); any other priority returns false and touches
//   nothing. Ped/event unused.
// - ProcessPed with no vehicle returns true without setting
//   m_bIsFinished. Once finished it still acts every call: only
//   if CCheat::m_aCheatsActive[0x3C] is set (cheat name BELUM
//   TERBUKTI) and the ped IsPlayer does it clear vehicle flag
//   bits 0x800000 and 0x40000 at vehicle+0x64 and set bit
//   0x200000 of the qword at vehicle+0x568 (flag names BELUM
//   TERBUKTI; the exact inverse of CTaskSimpleCarGetIn),
//   returning true either way. No weapon call on this path.
// - Unfinished ProcessPed with no anim starts the anim, then
//   ReplaceWeaponWhenExitingVehicle + SetPedPositionInCar on
//   the ped, caches m_bHasDoorToOpen from
//   CCarEnterExit::CarHasDoorToOpen(vehicle, door), returns
//   false. With an anim: if the float at m_pAnim+0x30 (name
//   BELUM TERBUKTI) is exactly 1.0f it sets bit 0x2000 of the
//   qword at ped+0x584 (name BELUM TERBUKTI); then, only when
//   m_bHasDoorToOpen and not m_bIsUpsideDown (cached value,
//   checked before any recompute), it may recompute the
//   upside-down state (below) and calls vehicle vtable slot 29
//   (INFERENSI ProcessOpenDoor) with (ped, door, assocGroup or
//   0 when upside down, int16 anim id at m_pAnim+0x44, float
//   time at m_pAnim+0x38). Returns false on every unfinished
//   path.
// - Upside-down state (StartAnim/ComputeAnimID/ProcessPed): it
//   is recomputed via CUpsideDownCarCheck::IsCarUpsideDown on
//   an uninitialised stack temporary (no ctor call TERAMATI)
//   ONLY when the int32 at vehicle+0x734 (INFERENSI
//   m_baseVehicleType, cf. close-door sibling) is 0; otherwise
//   the cached m_bIsUpsideDown is trusted. A cached/computed
//   true is then validated against the float at
//   (vehicle+0x18 matrix ptr)+0x08 (INFERENSI up vector z):
//   doors 10/11 ((door & ~1) == 10) stay upside down unless it
//   is < -0.5f, other doors stay upside down only while it is
//   <= 0.5f; failing validation clears m_bIsUpsideDown and
//   falls through to the normal anim. (NaN behaviour follows
//   those exact comparisons.)
// - StartAnim first RemoveCarSitAnim(ped) (vehicle/ped
//   unchecked). Upside down: anim id 108 for doors 10/11, 109
//   for every other door (no range check), assoc group 0.
//   Normal: door 8->374, 9->376, 10->373, everything else
//   (incl. 11) ->375, assoc group from the vehicle anim group.
//   Blend delta is +1000.0f. BlendAnimation result unchecked
//   before SetFinishCallback.
// - ComputeAnimID(assocGroup&, animId&) (parameter roles
//   INFERENSI from the stores; DWARF has no parameter names):
//   upside down and door 8..11 writes animId 109/109/108/108
//   and assocGroup 0; upside down with any other door writes
//   ONLY assocGroup 0, leaving animId untouched (quirk).
//   Normal: door 8..11 writes animId 374/376/373/375, any
//   other door leaves animId untouched and feeds its incoming
//   value to GetGroup; assocGroup gets the GetGroup result.
// - SetPedPosition: with no anim, or the float at m_pAnim+0x30
//   exactly 0.0f, it calls ped SetPedPositionInCar; otherwise
//   the utility's ProcessPed with the utility pointer
//   unchecked. Always returns true.
// - FinishAnimCarGetOutCB sets m_bIsFinished and clears
//   m_pAnim; it does NOT kill the anim blend (unlike the
//   get-in sibling) and its association argument is unused.
// - Clone copies only vehicle/door/utility; the three flags
//   and m_pAnim reset. The utility pointer is not owned (dtor
//   never deletes it).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h; CPed/CVehicle/
//   CEvent/CAnimBlendAssociation are forward-declared there,
//   CTaskUtilityLineUpPedWithCar below. The .cpp reaches
//   ped/vehicle/anim fields by raw offset (each offset noted)
//   and externals via asm labels with the original mangled
//   names.
// - TaskComplexLeaveCar.cpp reaches the ctor via an asm label
//   with the same mangled name; replace that with this header
//   at dedupe. tests/collision_stubs.cpp carries a weak stub
//   for the ctor; the real symbol wins at link.

class CTaskUtilityLineUpPedWithCar;

class CTaskSimpleCarGetOut : public CTaskSimple {
public:
    bool m_bIsFinished;             // 0x10
    bool m_bHasDoorToOpen;          // 0x11
    uint8 m_pad12[6];               // 0x12
    CAnimBlendAssociation* m_pAnim; // 0x18
    bool m_bIsUpsideDown;           // 0x20
    uint8 m_pad21[7];               // 0x21
    CVehicle* m_pTargetVehicle;     // 0x28
    int32 m_iTargetDoor;            // 0x30
    uint8 m_pad34[4];               // 0x34
    CTaskUtilityLineUpPedWithCar* m_pUtility; // 0x38

    // Registers a reference to the vehicle when non-null
    // (TERAMATI); the utility pointer is not owned.
    CTaskSimpleCarGetOut(CVehicle* vehicle, int32 door,
                         CTaskUtilityLineUpPedWithCar* utility);
    // 0x611634 (C1/C2)
    ~CTaskSimpleCarGetOut() override; // 0x6116AC / D0 0x611704

    CTask* Clone() const override;      // 0x616BE4
    int32 GetTaskType() const override; // 0x616C60, returns 813
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x611764
    bool ProcessPed(CPed* ped) override;              // 0x61178C
    bool SetPedPosition(CPed* ped) override;          // 0x611BE4

    void StartAnim(const CPed* ped); // 0x61198C
    // Parameter roles INFERENSI (see header notes).
    void ComputeAnimID(int32& assocGroup,
                       int32& animId); // 0x611AC0

    static void FinishAnimCarGetOutCB(
        CAnimBlendAssociation* anim, void* data); // 0x611C28
};
VALIDATE_SIZE(CTaskSimpleCarGetOut, 0x40);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleCarGetOut, m_bIsFinished, 0x10);
VALIDATE_OFFSET(CTaskSimpleCarGetOut, m_bHasDoorToOpen, 0x11);
VALIDATE_OFFSET(CTaskSimpleCarGetOut, m_pAnim, 0x18);
VALIDATE_OFFSET(CTaskSimpleCarGetOut, m_bIsUpsideDown, 0x20);
VALIDATE_OFFSET(CTaskSimpleCarGetOut, m_pTargetVehicle, 0x28);
VALIDATE_OFFSET(CTaskSimpleCarGetOut, m_iTargetDoor, 0x30);
VALIDATE_OFFSET(CTaskSimpleCarGetOut, m_pUtility, 0x38);
#pragma GCC diagnostic pop
