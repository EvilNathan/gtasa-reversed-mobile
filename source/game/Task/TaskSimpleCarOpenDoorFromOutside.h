#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask, CTaskSimple, fwd decls

// CTaskSimpleCarOpenDoorFromOutside — original in
// Task/TaskCarAccessories.cpp (DWARF decl
// Task/TaskCarAccessories.h:181, size 0x40). All 13 ledger
// symbols reimplemented in
// TaskSimpleCarOpenDoorFromOutside.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd..., 0x60E1C8..0x60E864 plus Clone/
// GetTaskType at 0x616608/0x616698). Status: reversed, NOT
// yet verified on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
// Member names/types/offsets are DWARF
// (TaskCarAccessories.h:211-222).
//
// Task type 802 (0x322). Quirks kept as read (TERAMATI):
// - Door anim ids come from .rodata tables: doors 8/9/10 map
//   to 356/358/355, any other door to 357 (0x165) in
//   MakeAbortable/ProcessPed/StartAnim/FinishCB. ComputeAnimID
//   uses a wider table for doors 8..12 (356/358/355/357/3);
//   outside that range it leaves the caller's anim-id int
//   untouched and only writes the assoc-group int. Parameter
//   names are INFERENSI (DWARF has none).
// - MakeAbortable only acts at priority 2: it stores -1000.0f
//   at m_pAnim+0x34 (INFERENSI m_fBlendDelta), calls the
//   vehicle's ProcessOpenDoor (vtable slot 29) with time 1.0
//   when a vehicle is set, restores the player flag below,
//   and returns true; any other priority returns false and
//   touches nothing. The event argument is unused.
// - ProcessPed: if byte +0x08 of the vehicle anim group has
//   bit 6 set (name BELUM TERBUKTI) it calls ProcessOpenDoor
//   with time 1.0 and returns true without ever setting
//   m_bIsFinished. Otherwise, with no anim running, it stores
//   GetDooorAngleOpenRatio(door) (vtable slot 35) into
//   m_fDoorStartRatio, starts the anim (StartAnim inlined),
//   and falls through to the running-anim path in the same
//   call. That path either drives OpenDoor (slot 28, bool
//   false) with ratio start - (animTime/groupTime)*start
//   while animTime < the float at group+0x20 (name BELUM
//   TERBUKTI) and the int32 at vehicle+0x734 is 0 (name BELUM
//   TERBUKTI; INFERENSI vehicle type, 0 = car), or calls
//   ProcessOpenDoor with the int16 anim id at m_pAnim+0x44
//   and the float time at m_pAnim+0x38. A NaN animTime takes
//   the OpenDoor path when vehicle+0x734 is 0 (TERAMATI
//   b.ge not taken for unordered). The eDoors value for
//   OpenDoor comes from a .rodata table for doors 8..11
//   (3/5/2/4) and is 2 for any other door.
// - Can-player-exit flag (INFERENSI from the member name):
//   after starting the anim, if the driver pointer at
//   vehicle+0x5A0 (name INFERENSI) is a player ped,
//   m_bQuitAfterOpeningDoor is set and the ped type at
//   ped+0x720 is 6 (value name BELUM TERBUKTI), bit
//   0x4000000 of the qword at driver+0x58C is cleared (the
//   qword at driver+0x584 is first rewritten with itself,
//   TERAMATI) and m_bHasSetCanPlayerExitCarFlag is set. The
//   dtor and MakeAbortable restore the bit on
//   FindPlayerPed(-1) instead of on that driver (TERAMATI
//   asymmetry), clearing the member before the call and
//   dereferencing the result unchecked.
// - StartAnim/FinishAnimCarOpenDoorFromOutsideCB never
//   null-check the vehicle, its handling pointer
//   (vehicle+0x4A8, anim-group byte at +0xDE; names
//   INFERENSI), or the BlendAnimation result. The finish
//   callback clears m_pAnim, sets m_bIsFinished, and calls
//   ProcessOpenDoor with a null ped and time 1.0; its
//   association argument is unused.
// - Clone does not copy m_bIsFinished/m_pAnim/
//   m_bHasSetCanPlayerExitCarFlag/m_fDoorStartRatio; the
//   ctor resets all four. The utility pointer is not owned
//   (the dtor never deletes it) and SetPedPosition passes
//   it unchecked to the utility's ProcessPed, always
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
//   this header at dedupe.

class CTaskUtilityLineUpPedWithCar;

class CTaskSimpleCarOpenDoorFromOutside : public CTaskSimple {
public:
    bool m_bIsFinished;             // 0x10
    uint8 m_pad11[7];               // 0x11
    CAnimBlendAssociation* m_pAnim; // 0x18
    CVehicle* m_pTargetVehicle;     // 0x20
    int32 m_iTargetDoor;            // 0x28
    bool m_bQuitAfterOpeningDoor;   // 0x2C
    bool m_bHasSetCanPlayerExitCarFlag; // 0x2D
    uint8 m_pad2E[2];               // 0x2E
    CTaskUtilityLineUpPedWithCar* m_pUtility; // 0x30
    float m_fDoorStartRatio;        // 0x38
    uint8 m_pad3C[4];               // 0x3C

    // Registers a reference to the vehicle when non-null
    // (TERAMATI); the utility pointer is not owned.
    CTaskSimpleCarOpenDoorFromOutside(
        CVehicle* vehicle, int32 door,
        CTaskUtilityLineUpPedWithCar* utility,
        bool quitAfterOpeningDoor); // 0x60E1C8 (C1/C2)
    ~CTaskSimpleCarOpenDoorFromOutside() override;
    // 0x60E258 / D0 0x60E2D4

    CTask* Clone() const override;      // 0x616608
    int32 GetTaskType() const override; // 0x616698, returns 802
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x60E358
    bool ProcessPed(CPed* ped) override;              // 0x60E4AC
    bool SetPedPosition(CPed* ped) override;          // 0x60E7A8

    // Writes the assoc group for the door anim into
    // assocGroup; animId is overwritten only for doors
    // 8..12 (see header quirks). Vehicle unchecked.
    void ComputeAnimID(int32& assocGroup,
                       int32& animId) const; // 0x60E440
    // Starts the open-door anim and arms the finish callback.
    void StartAnim(const CPed* ped);         // 0x60E70C

    static void FinishAnimCarOpenDoorFromOutsideCB(
        CAnimBlendAssociation* anim, void* data); // 0x60E7CC
};
VALIDATE_SIZE(CTaskSimpleCarOpenDoorFromOutside, 0x40);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleCarOpenDoorFromOutside, m_bIsFinished,
                0x10);
VALIDATE_OFFSET(CTaskSimpleCarOpenDoorFromOutside, m_pAnim, 0x18);
VALIDATE_OFFSET(CTaskSimpleCarOpenDoorFromOutside, m_pTargetVehicle,
                0x20);
VALIDATE_OFFSET(CTaskSimpleCarOpenDoorFromOutside, m_iTargetDoor,
                0x28);
VALIDATE_OFFSET(CTaskSimpleCarOpenDoorFromOutside,
                m_bQuitAfterOpeningDoor, 0x2C);
VALIDATE_OFFSET(CTaskSimpleCarOpenDoorFromOutside,
                m_bHasSetCanPlayerExitCarFlag, 0x2D);
VALIDATE_OFFSET(CTaskSimpleCarOpenDoorFromOutside, m_pUtility, 0x30);
VALIDATE_OFFSET(CTaskSimpleCarOpenDoorFromOutside, m_fDoorStartRatio,
                0x38);
#pragma GCC diagnostic pop
