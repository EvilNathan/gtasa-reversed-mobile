#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask, CTaskSimple, CVector, fwd decls

// CTaskSimpleCarAlign — original in Task/TaskCarAccessories.cpp
// (DWARF decl Task/TaskCarAccessories.h:132, size 0x40). All 13
// ledger symbols reimplemented in TaskSimpleCarAlign.cpp from
// the arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd..., 0x60DCCC..0x60E1C8 plus Clone/GetTaskType
// at 0x616570/0x616600). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI. Member names/types/
// offsets are DWARF (TaskCarAccessories.h:157-170).
//
// Task type 801. Quirks kept as read (TERAMATI):
// - ProcessPed inlines StartAnim's body after FixHeading; the
//   standalone StartAnim does not call FixHeading. DWARF also
//   declares SetUpAnim(const CPed*) (line 172) but the locked
//   build has no symbol for it (inlined / not compiled in,
//   INFERENSI); declared only below. BELUM TERBUKTI: its body
//   and the access specifiers of SetUpAnim/StartAnim/FixHeading.
// - StartAnim never null-checks the BlendAnimation result
//   before SetFinishCallback, nor the vehicle handling pointer
//   (vehicle+0x4A8) before reading the anim-group byte at +0xDE
//   (names INFERENSI from TaskCarUtils.cpp).
// - SetPedPosition computes GetPositionToOpenCarDoor and
//   discards the result, then always returns true.
// - FixHeading recomputes the ped forward vector three times,
//   scales only the x/y of the vehicle right vector by the dot
//   product (z is dropped), and writes the reflected heading to
//   both ped+0x6C4 and ped+0x6C8 (names INFERENSI: current /
//   desired heading). It does nothing unless the dot product
//   is in (0, 0.1) and the int32 at vehicle+0x734 is 0 (name
//   BELUM TERBUKTI; INFERENSI vehicle type, 0 = car).
// - MakeAbortable only acts at priority 2: it stores -1000.0f
//   at m_pAnim+0x34 (INFERENSI m_fBlendDelta) if an anim is
//   running and returns true; any other priority returns false
//   and touches nothing. The ped/event arguments are unused.
// - Clone does not copy m_bIsFinished/m_pAnim; the ctor clears
//   both. m_vTargetDoorPos is stored and cloned but never read
//   by any function of this class (TERAMATI).
// - Anim ids 351..354 are selected by door (10/11 vs other)
//   and by door-height above the ped vs ms_fMinHeightForJump
//   (4.4f, TERAMATI .rodata at 0x75FC4C); the anim names are
//   BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple/CVector come from TaskAttack.h /
//   Core/Vector.h; CPed/CVehicle/CEvent/CAnimBlendAssociation
//   are forward-declared there, CTaskUtilityLineUpPedWithCar
//   below. The .cpp reaches ped/vehicle/anim fields by raw
//   offset (each offset noted) and externals via asm labels
//   with the original mangled names.
// - ms_fMinHeightForJump is declared but NOT defined here
//   (original is const float in .rodata, 4.4f TERAMATI), so
//   the 13 ledger symbols stay exact; define it once at
//   integration. TaskComplexEnterCar.cpp reaches the ctor via
//   an asm label with the same mangled name; replace that with
//   this header at dedupe.

class CTaskUtilityLineUpPedWithCar;

class CTaskSimpleCarAlign : public CTaskSimple {
public:
    static const float ms_fMinHeightForJump; // 0x75FC4C, 4.4f

    bool m_bIsFinished;             // 0x10
    uint8 m_pad11[7];               // 0x11
    CAnimBlendAssociation* m_pAnim; // 0x18
    CVehicle* m_pTargetVehicle;     // 0x20
    CVector m_vTargetDoorPos;       // 0x28
    int32 m_iTargetDoor;            // 0x34
    CTaskUtilityLineUpPedWithCar* m_pUtility; // 0x38

    // Registers a reference to the vehicle when non-null
    // (TERAMATI); the utility pointer is not owned (the dtor
    // never deletes it).
    CTaskSimpleCarAlign(CVehicle* vehicle,
                        const CVector& targetDoorPos, int32 door,
                        CTaskUtilityLineUpPedWithCar* utility);
    // 0x60DCCC (C1/C2)
    ~CTaskSimpleCarAlign() override; // 0x60DD60 / D0 0x60DDB8

    CTask* Clone() const override;      // 0x616570
    int32 GetTaskType() const override; // 0x616600, returns 801
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x60DE18
    bool ProcessPed(CPed* ped) override;              // 0x60DE40
    bool SetPedPosition(CPed* ped) override;          // 0x60E174

    // Declared in DWARF, no symbol in the locked build.
    void SetUpAnim(const CPed* ped);
    // Starts the align anim and arms FinishAnimCarAlignCB.
    void StartAnim(const CPed* ped); // 0x60E098
    // Reflects the ped heading when it faces slightly into
    // the car side (see header quirks).
    void FixHeading(CPed* ped); // 0x60DF4C

    // Clears m_pAnim and sets m_bIsFinished on the task passed
    // as data; the association argument is unused (TERAMATI).
    static void FinishAnimCarAlignCB(CAnimBlendAssociation* anim,
                                     void* data); // 0x60E1B8
};
VALIDATE_SIZE(CTaskSimpleCarAlign, 0x40);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleCarAlign, m_bIsFinished, 0x10);
VALIDATE_OFFSET(CTaskSimpleCarAlign, m_pAnim, 0x18);
VALIDATE_OFFSET(CTaskSimpleCarAlign, m_pTargetVehicle, 0x20);
VALIDATE_OFFSET(CTaskSimpleCarAlign, m_vTargetDoorPos, 0x28);
VALIDATE_OFFSET(CTaskSimpleCarAlign, m_iTargetDoor, 0x34);
VALIDATE_OFFSET(CTaskSimpleCarAlign, m_pUtility, 0x38);
#pragma GCC diagnostic pop
