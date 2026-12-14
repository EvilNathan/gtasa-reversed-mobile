#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask, CTaskSimple, fwd decls, CVector

// CTaskSimpleCarGetIn — original in Task/TaskCarAccessories.cpp
// (DWARF decl Task/TaskCarAccessories.h:417, size 0x48). All 13
// ledger symbols reimplemented in TaskSimpleCarGetIn.cpp from
// the arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd..., 0x60FA00..0x60FE20 plus Clone/GetTaskType
// at 0x6168A0/0x616918). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI. Member names/types/
// offsets are DWARF (TaskCarAccessories.h:448-456).
//
// Task type 807 (0x327). Quirks kept as read (TERAMATI):
// - The ctor does NOT initialise m_cb (0x20, DWARF type
//   CAnimBlendAssocationCallback [sic]) or m_pCallbackTask
//   (0x28); both are left uninitialised and no function in
//   this class reads them. Clone likewise copies only
//   vehicle/door/utility; m_bIsFinished/m_pAnim reset.
// - MakeAbortable returns true ONLY at priority 2 (killing
//   the anim via -1000.0f at m_pAnim+0x34, INFERENSI
//   m_fBlendDelta, when set); any other priority returns
//   false and touches nothing. Ped/event unused. (Unlike the
//   close-door siblings, which always return false.)
// - ProcessPed with no vehicle returns true without setting
//   m_bIsFinished. Once finished it still acts every call:
//   RemoveWeaponWhenEnteringVehicle(ped, 0), then only if
//   CCheat::m_aCheatsActive[0x3C] is set (cheat name BELUM
//   TERBUKTI) and ped IsPlayer does it set vehicle flag bits
//   0x800000 and 0x40000 at vehicle+0x64 and clear bit
//   0x200000 of the qword at vehicle+0x568 (flag names BELUM
//   TERBUKTI), returning true either way.
// - Unfinished ProcessPed starts the anim if none is running
//   (StartAnim, not inlined here), then a BMX push-off
//   (INFERENSI from the BMX_PUSHOFF_* globals): only when
//   vehicle+0x738 int == 10 (INFERENSI m_vehicleType/BMX),
//   the anim byte +0x46 bit 0 is set, the int16 anim id at
//   m_pAnim+0x44 is 359..362, and anim time m_pAnim+0x38
//   exceeds BMX_PUSHOFF_START_FRAME/30 does it ApplyMoveForce
//   on the vehicle, scaled by BMX_PUSHOFF_FORCE_MULT *
//   vehicle+0xB0 float (name BELUM TERBUKTI) *
//   CTimer::ms_fTimeStep along the three floats at
//   (vehicle+0x18 matrix ptr)+0x10..0x18. Returns false on
//   every unfinished path, including after the force.
// - StartAnim door->anim id: 8->360, 9->362, 11->361,
//   18->363, everything else (incl. 10, 12..17) ->359.
//   Blend delta is +4.0f (not the siblings' 1000.0f). If the
//   vehicle anim group resolves to assoc group 107 and the
//   door is 10, assoc group becomes 88 unless the vehicle
//   vtable slot 39 (INFERENSI IsDoorMissing(uint32), cf.
//   Vehicles/Vehicle.h) is false AND slot 38 (INFERENSI
//   IsDoorClosed(uint32)) is true; for other doors 107 is
//   kept. Vehicle/handling/BlendAnimation result unchecked.
// - FinishAnimCarGetInCB sets m_bIsFinished, kills the anim
//   (-1000.0f at +0x34) if set, then clears m_pAnim; its
//   association argument is unused. GetPositionInAnim:
//   finished -> 1.0f, no anim -> 0.0f, else anim time
//   (+0x38) over the float at (m_pAnim+0x28 ptr)+0x18
//   (names INFERENSI).
// - SetPedPosition passes the utility pointer unchecked to
//   the utility's ProcessPed and always returns true. The
//   utility pointer is not owned (dtor never deletes it).
// - GetTargetVehicle is declared in DWARF (line 439) but has
//   no ledger symbol (inline in the original header,
//   INFERENSI); defined inline below, non-const as mangled.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h; CPed/CVehicle/
//   CEvent/CAnimBlendAssociation are forward-declared there,
//   CTaskUtilityLineUpPedWithCar below. The .cpp reaches
//   ped/vehicle/anim fields by raw offset (each offset
//   noted) and externals via asm labels with the original
//   mangled names.
// - TaskComplexEnterCar.cpp reaches the ctor via an asm label
//   with the same mangled name; replace that with this header
//   at dedupe. tests/collision_stubs.cpp and
//   tests/test_task_complex_enter_car.cpp carry weak stubs
//   for the ctor; the real symbol wins at link.

class CTaskUtilityLineUpPedWithCar;

class CTaskSimpleCarGetIn : public CTaskSimple {
public:
    bool m_bIsFinished;             // 0x10
    uint8 m_pad11[7];               // 0x11
    CAnimBlendAssociation* m_pAnim; // 0x18
    // DWARF type CAnimBlendAssocationCallback; neither this
    // nor m_pCallbackTask is initialised by the ctor
    // (TERAMATI quirk).
    void (*m_cb)(CAnimBlendAssociation*, void*); // 0x20
    CTask* m_pCallbackTask;                      // 0x28
    CVehicle* m_pTargetVehicle;                  // 0x30
    int32 m_iTargetDoor;                         // 0x38
    uint8 m_pad3C[4];                            // 0x3C
    CTaskUtilityLineUpPedWithCar* m_pUtility;    // 0x40

    // Registers a reference to the vehicle when non-null
    // (TERAMATI); the utility pointer is not owned.
    CTaskSimpleCarGetIn(CVehicle* vehicle, int32 door,
                        CTaskUtilityLineUpPedWithCar* utility);
    // 0x60FA00 (C1/C2)
    ~CTaskSimpleCarGetIn() override; // 0x60FA74 / D0 0x60FACC

    CTask* Clone() const override;      // 0x6168A0
    int32 GetTaskType() const override; // 0x616918, returns 807
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x60FB2C
    bool ProcessPed(CPed* ped) override;              // 0x60FB54
    bool SetPedPosition(CPed* ped) override;          // 0x60FDA4

    CVehicle* GetTargetVehicle() { return m_pTargetVehicle; }

    float GetPositionInAnim(); // 0x60FDEC
    // Starts the get-in anim and arms the finish callback.
    void StartAnim(const CPed* ped); // 0x60FC98

    static void FinishAnimCarGetInCB(
        CAnimBlendAssociation* anim, void* data); // 0x60FDCC
};
VALIDATE_SIZE(CTaskSimpleCarGetIn, 0x48);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleCarGetIn, m_bIsFinished, 0x10);
VALIDATE_OFFSET(CTaskSimpleCarGetIn, m_pAnim, 0x18);
VALIDATE_OFFSET(CTaskSimpleCarGetIn, m_cb, 0x20);
VALIDATE_OFFSET(CTaskSimpleCarGetIn, m_pCallbackTask, 0x28);
VALIDATE_OFFSET(CTaskSimpleCarGetIn, m_pTargetVehicle, 0x30);
VALIDATE_OFFSET(CTaskSimpleCarGetIn, m_iTargetDoor, 0x38);
VALIDATE_OFFSET(CTaskSimpleCarGetIn, m_pUtility, 0x40);
#pragma GCC diagnostic pop
