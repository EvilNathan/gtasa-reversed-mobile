#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask, CTaskSimple, fwd decls

// CTaskSimpleCarCloseDoorFromOutside — original in
// Task/TaskCarAccessories.cpp (DWARF decl
// Task/TaskCarAccessories.h:368, size 0x38). All 13 ledger
// symbols reimplemented in
// TaskSimpleCarCloseDoorFromOutside.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd..., 0x60F3F4..0x60FA00 plus Clone/
// GetTaskType at 0x616820/0x616898). Status: reversed, NOT
// yet verified on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
// Member names/types/offsets are DWARF
// (TaskCarAccessories.h:397-403).
//
// Task type 806 (0x326). Quirks kept as read (TERAMATI):
// - Door anim ids come from .rodata tables: doors 8/9/10 map
//   to 381/383/380, any other door to 382 (0x17E) in
//   MakeAbortable/ProcessPed/StartAnim. ComputeAnimID uses a
//   wider table for doors 8..12 (381/383/380/382/109);
//   outside that range it leaves the caller's anim-id int
//   untouched and only writes the assoc-group int. Unlike
//   the Open/CloseFromInside siblings ComputeAnimID is
//   non-const here (mangled name has no K). Parameter names
//   are INFERENSI (DWARF has none).
// - MakeAbortable only acts at priority 2: it stores -1000.0f
//   at m_pAnim+0x34 (INFERENSI m_fBlendDelta) when an anim
//   is set, calls the vehicle's ProcessOpenDoor (vtable
//   slot 29) with time 1.0 when a vehicle is set, and
//   returns true; any other priority returns false and
//   touches nothing. The event argument is unused.
// - ProcessPed: if byte +0x08 of the vehicle anim group has
//   bit 0 set (name BELUM TERBUKTI) it returns true at once
//   WITHOUT calling ProcessOpenDoor and without setting
//   m_bIsFinished (the CloseFromInside sibling instead
//   calls ProcessOpenDoor on its bit). Otherwise, with no
//   anim running, it calls StartAnim (a real call, not
//   inlined) and returns true if that left m_pAnim null.
//   The running-anim path calls ProcessOpenDoor with the
//   table anim id (not the anim's own id) and the float
//   time at m_pAnim+0x38 (name INFERENSI), returning false.
// - StartAnim first copies the ped position (matrix at
//   ped+0x18, position at matrix+0x30; placement vector at
//   ped+0x08 when no matrix — names INFERENSI), runs
//   CPedPlacement::FindZCoorForPed on the copy, and if the
//   resulting z is not >= ped z - 1.0f (a NaN result also
//   takes this path, TERAMATI b.ge not taken for unordered)
//   sets m_bIsFinished and returns without touching the
//   vehicle. Otherwise it zeroes the byte at vehicle+0xE8
//   (INFERENSI m_nNoOfStaticFrames, cf. Vehicles/Vehicle.h)
//   and adds 0.001f to each of the six floats at
//   vehicle+0x68..0x7C (INFERENSI m_vecMoveSpeed /
//   m_vecTurnSpeed) — a nudge kept as read. The vehicle is
//   never null-checked in StartAnim.
// - StartAnim player path: when ped->IsPlayer() (bit 0 of
//   the result), the pad is CPad::GetPad(1) for ped type
//   (ped+0x720, INFERENSI m_nPedType) 1, GetPad(0) for
//   type 0, and null for any other type — and the null pad
//   is then dereferenced unchecked at pad+0x110 (INFERENSI
//   DisablePlayerControls, cf. Core/Pad.h). Engine status
//   (damage manager at vehicle+0x758, INFERENSI
//   CAutomobile::Damage) is read only when the int32 at
//   vehicle+0x734 (INFERENSI m_baseVehicleType) is 0, and
//   counts as "bad" when > 0xE0 unsigned. If
//   pad+0x110 != 0 or the int32 at vehicle+0x684
//   (INFERENSI m_eDoorLockState, value 6 name BELUM
//   TERBUKTI) is 6, the anim is skipped for the door-status
//   path below only when the engine is bad or the pointer
//   at vehicle+0x5F8 (INFERENSI m_pFire) is non-null;
//   otherwise the anim starts. If neither holds, a true
//   pad->GetTarget(false) (bit 0) or any non-zero int16 at
//   pad+0x00/0x02/0x10/0x12/0x14/0x16 (INFERENSI
//   LeftStickX/Y and DPad fields of the pad's controller
//   state) goes straight to the door-status path, skipping
//   the engine/fire test; all-zero falls back to that test.
// - Door-status path (player only, anim never started):
//   m_bIsFinished is set and StartAnim returns in every
//   sub-case. A non-zero vehicle+0x734 finishes at once.
//   Otherwise GetDoorStatus(door) is called up to three
//   times: a first status that is neither 0 nor 2 (checked
//   with a second call) finishes without writing; status 0
//   or 2 writes SetDoorStatus(door, freshStatus + 1) using
//   a third call, then finishes.
// - The anim itself is CAnimManager::AddAnimation (no blend
//   delta, unlike the siblings' BlendAnimation) on the
//   clump at ped+0x20 (name INFERENSI); neither the vehicle,
//   its handling pointer (vehicle+0x4A8, anim-group byte at
//   +0xDE; names INFERENSI), nor the AddAnimation result is
//   null-checked before SetFinishCallback.
// - FinishAnimCarCloseDoorFromOutsideCB only clears m_pAnim
//   and sets m_bIsFinished — no ProcessOpenDoor call, no
//   blend kill (unlike both siblings). Its association
//   argument is unused.
// - Clone does not copy m_bIsFinished/m_pAnim; the ctor
//   resets both. The utility pointer is not owned (the dtor
//   never deletes it) and SetPedPosition passes it
//   unchecked to the utility's ProcessPed, always
//   returning true.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h; CPed/CVehicle/
//   CEvent/CAnimBlendAssociation are forward-declared there,
//   CTaskUtilityLineUpPedWithCar below. The .cpp reaches
//   ped/vehicle/anim/pad fields by raw offset (each offset
//   noted) and externals via asm labels with the original
//   mangled names.
// - TaskComplexEnterCar.cpp / TaskComplexLeaveCar.cpp reach
//   the ctor/dtor/MakeAbortable via asm labels with the same
//   mangled names; replace those with this header at dedupe.
//   tests/collision_stubs.cpp and the enter/leave-car tests
//   carry weak stubs for those symbols; the real ones win
//   at link.

class CTaskUtilityLineUpPedWithCar;

class CTaskSimpleCarCloseDoorFromOutside : public CTaskSimple {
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
    CTaskSimpleCarCloseDoorFromOutside(
        CVehicle* vehicle, int32 door,
        CTaskUtilityLineUpPedWithCar* utility); // 0x60F3F4 (C1/C2)
    ~CTaskSimpleCarCloseDoorFromOutside() override;
    // 0x60F468 / D0 0x60F4C0

    CTask* Clone() const override;      // 0x616820
    int32 GetTaskType() const override; // 0x616898, returns 806
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x60F520
    bool ProcessPed(CPed* ped) override;              // 0x60F650
    bool SetPedPosition(CPed* ped) override;          // 0x60F9CC

    // Writes the assoc group for the door anim into
    // assocGroup; animId is overwritten only for doors
    // 8..12 (see header quirks). Vehicle unchecked.
    // Non-const in the original (TERAMATI mangling).
    void ComputeAnimID(int32& assocGroup,
                       int32& animId); // 0x60F5E4
    // Ground-checks the ped, maybe bumps the door status
    // for a player instead, else starts the close-door anim
    // and arms the finish callback.
    void StartAnim(const CPed* ped); // 0x60F740

    static void FinishAnimCarCloseDoorFromOutsideCB(
        CAnimBlendAssociation* anim, void* data); // 0x60F9F0
};
VALIDATE_SIZE(CTaskSimpleCarCloseDoorFromOutside, 0x38);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleCarCloseDoorFromOutside, m_bIsFinished,
                0x10);
VALIDATE_OFFSET(CTaskSimpleCarCloseDoorFromOutside, m_pAnim, 0x18);
VALIDATE_OFFSET(CTaskSimpleCarCloseDoorFromOutside, m_pTargetVehicle,
                0x20);
VALIDATE_OFFSET(CTaskSimpleCarCloseDoorFromOutside, m_iTargetDoor,
                0x28);
VALIDATE_OFFSET(CTaskSimpleCarCloseDoorFromOutside, m_pUtility, 0x30);
#pragma GCC diagnostic pop
