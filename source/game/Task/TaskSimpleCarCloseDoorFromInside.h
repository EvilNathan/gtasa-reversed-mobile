#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask, CTaskSimple, fwd decls

// CTaskSimpleCarCloseDoorFromInside — original in
// Task/TaskCarAccessories.cpp (DWARF decl
// Task/TaskCarAccessories.h:323, size 0x38). All 13 ledger
// symbols reimplemented in
// TaskSimpleCarCloseDoorFromInside.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd..., 0x60EEA8..0x60F3F4 plus Clone/
// GetTaskType at 0x6167A0/0x616818). Status: reversed, NOT
// yet verified on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
// Member names/types/offsets are DWARF
// (TaskCarAccessories.h:352-358).
//
// Task type 805 (0x325). Quirks kept as read (TERAMATI):
// - Door anim ids come from .rodata tables: doors 8/9/10 map
//   to 368/370/367, any other door to 369 (0x171) in
//   MakeAbortable/ProcessPed/StartAnim/FinishCB.
//   ComputeAnimID uses a wider table for doors 8..12
//   (368/370/367/369/381); outside that range it leaves the
//   caller's anim-id int untouched and only writes the
//   assoc-group int. Parameter names are INFERENSI (DWARF
//   has none).
// - MakeAbortable ALWAYS returns false. At priority 2 it
//   still acts: stores -1000.0f at m_pAnim+0x34 (INFERENSI
//   m_fBlendDelta) when an anim is set, and calls the
//   vehicle's ProcessOpenDoor (vtable slot 29) with time
//   1.0 when a vehicle is set — then returns false anyway.
//   Any other priority touches nothing. The event argument
//   is unused.
// - ProcessPed: if byte +0x08 of the vehicle anim group has
//   bit 1 set (name BELUM TERBUKTI) it calls ProcessOpenDoor
//   with time 1.0 and returns true without ever setting
//   m_bIsFinished. Otherwise, with no anim running, a ped
//   state int32 at ped+0x54C equal to 63 (INFERENSI
//   m_nPedState/PED_ARRESTED, cf. Peds/Ped.h) returns true
//   without starting the anim or setting m_bIsFinished; any
//   other state starts the anim (StartAnim inlined) and
//   falls through to the running-anim path in the same
//   call. That path calls ProcessOpenDoor with the int16
//   anim id at m_pAnim+0x44 and the float time at
//   m_pAnim+0x38 (names INFERENSI) and returns false.
// - StartAnim blends with delta +1000.0f (TERAMATI float at
//   0x7338EC) and never null-checks the vehicle, its
//   handling pointer (vehicle+0x4A8, anim-group byte at
//   +0xDE; names INFERENSI), or the BlendAnimation result.
// - FinishAnimCarCloseDoorFromInsideCB sets m_bIsFinished
//   first, then (vehicle non-null) calls ProcessOpenDoor
//   with a null ped and time 1.0, then stores -1000.0f at
//   m_pAnim+0x34 when an anim is set, and only then clears
//   m_pAnim. Its association argument is unused.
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
//   ped/vehicle/anim fields by raw offset (each offset
//   noted) and externals via asm labels with the original
//   mangled names.
// - TaskComplexEnterCar.cpp reaches the ctor via an asm
//   label with the same mangled name; replace that with
//   this header at dedupe. tests/collision_stubs.cpp and
//   tests/test_task_complex_enter_car.cpp carry weak stubs
//   for the ctor; the real symbol wins at link.

class CTaskUtilityLineUpPedWithCar;

class CTaskSimpleCarCloseDoorFromInside : public CTaskSimple {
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
    CTaskSimpleCarCloseDoorFromInside(
        CVehicle* vehicle, int32 door,
        CTaskUtilityLineUpPedWithCar* utility); // 0x60EEA8 (C1/C2)
    ~CTaskSimpleCarCloseDoorFromInside() override;
    // 0x60EF1C / D0 0x60EF74

    CTask* Clone() const override;      // 0x6167A0
    int32 GetTaskType() const override; // 0x616818, returns 805
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x60EFD4
    bool ProcessPed(CPed* ped) override;              // 0x60F0FC
    bool SetPedPosition(CPed* ped) override;          // 0x60F320

    // Writes the assoc group for the door anim into
    // assocGroup; animId is overwritten only for doors
    // 8..12 (see header quirks). Vehicle unchecked.
    void ComputeAnimID(int32& assocGroup,
                       int32& animId) const; // 0x60F090
    // Starts the close-door anim and arms the finish callback.
    void StartAnim(const CPed* ped);         // 0x60F280

    static void FinishAnimCarCloseDoorFromInsideCB(
        CAnimBlendAssociation* anim, void* data); // 0x60F344
};
VALIDATE_SIZE(CTaskSimpleCarCloseDoorFromInside, 0x38);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleCarCloseDoorFromInside, m_bIsFinished,
                0x10);
VALIDATE_OFFSET(CTaskSimpleCarCloseDoorFromInside, m_pAnim, 0x18);
VALIDATE_OFFSET(CTaskSimpleCarCloseDoorFromInside, m_pTargetVehicle,
                0x20);
VALIDATE_OFFSET(CTaskSimpleCarCloseDoorFromInside, m_iTargetDoor,
                0x28);
VALIDATE_OFFSET(CTaskSimpleCarCloseDoorFromInside, m_pUtility, 0x30);
#pragma GCC diagnostic pop
