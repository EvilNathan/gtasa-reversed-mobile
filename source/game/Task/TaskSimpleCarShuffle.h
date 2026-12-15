#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask, CTaskSimple, fwd decls

// CTaskSimpleCarShuffle — original in Task/TaskCarAccessories.cpp
// (DWARF decl Task/TaskCarAccessories.h:465, size 0x38). All 12
// ledger symbols reimplemented in TaskSimpleCarShuffle.cpp from
// the arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd..., 0x60FE20..0x610100 plus Clone/GetTaskType
// at 0x616920/0x616998). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI. Member names/types/
// offsets are DWARF (TaskCarAccessories.h:495-501).
//
// Task type 808. Quirks kept as read (TERAMATI):
// - m_iTargetDoor is stored and cloned but never read by any
//   function of this class: the shuffle anim id is always 372,
//   whatever the door.
// - StartAnim blends with delta 1000.0f (.rodata 0x7338EC) and
//   never null-checks the vehicle, its handling pointer
//   (vehicle+0x4A8, anim-group byte at +0xDE; names INFERENSI
//   from TaskCarUtils.cpp), or the BlendAnimation result before
//   SetFinishCallback. ProcessPed inlines StartAnim's body
//   after its finished/vehicle/anim checks.
// - MakeAbortable only acts at priority 2: it stores -1000.0f
//   at m_pAnim+0x34 (m_fBlendDelta, AnimBlendAssociation.h) if
//   an anim is running and returns true; any other priority
//   returns false and touches nothing. Ped/event are unused.
// - FinishAnimCarShuffleCB also kills the blend (-1000.0f at
//   +0x34) before clearing m_pAnim and setting m_bIsFinished;
//   the association argument is unused and data is unchecked.
// - SetPedPosition always returns true and checks neither
//   m_bIsFinished nor the vehicle. If the ped in-vehicle flag
//   (ped+0x585 bit 0, name INFERENSI) is clear it always runs
//   the utility; if set, the utility runs only while an anim
//   exists with m_fBlendAmount (anim+0x30) > 0.9f (.rodata
//   0x73A944; NaN takes the other branch, TERAMATI fcmp/b.le),
//   otherwise CPed::SetPedPositionInCar. Utility pointer and
//   ped are unchecked.
// - Clone does not copy m_bIsFinished/m_pAnim; the ctor clears
//   both. The utility pointer is not owned (dtor never deletes
//   it).
// - BELUM TERBUKTI: access specifiers of the ctor/StartAnim
//   (DWARF records none, unlike the public virtuals/CB) and the
//   name of anim 372.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h; CPed/CVehicle/
//   CEvent/CAnimBlendAssociation are forward-declared there,
//   CTaskUtilityLineUpPedWithCar below. The .cpp reaches
//   ped/vehicle/anim fields by raw offset (each offset noted)
//   and externals via asm labels with the original mangled
//   names.
// - TaskComplexEnterCar.cpp and TaskComplexShuffleSeats.cpp
//   reach this ctor via asm labels with the same mangled name,
//   and tests/collision_stubs.cpp carries a weak inert stub
//   for it; replace those with this header / drop the stub at
//   dedupe.

class CTaskUtilityLineUpPedWithCar;

class CTaskSimpleCarShuffle : public CTaskSimple {
public:
    bool m_bIsFinished;             // 0x10
    uint8 m_pad11[7];               // 0x11
    CAnimBlendAssociation* m_pAnim; // 0x18
    CVehicle* m_pTargetVehicle;     // 0x20
    int32 m_iTargetDoor;            // 0x28
    uint8 m_pad2C[4];               // 0x2C
    CTaskUtilityLineUpPedWithCar* m_pUtility; // 0x30

    // Registers a reference to the vehicle when non-null
    // (TERAMATI).
    CTaskSimpleCarShuffle(CVehicle* vehicle, int32 door,
                          CTaskUtilityLineUpPedWithCar* utility);
    // 0x60FE20 (C1/C2)
    ~CTaskSimpleCarShuffle() override; // 0x60FE94 / D0 0x60FEEC

    CTask* Clone() const override;      // 0x616920
    int32 GetTaskType() const override; // 0x616998, returns 808
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x60FF4C
    bool ProcessPed(CPed* ped) override;              // 0x60FF74
    bool SetPedPosition(CPed* ped) override;          // 0x610080

    // Starts anim 372 and arms FinishAnimCarShuffleCB; no null
    // checks at all (TERAMATI quirk).
    void StartAnim(const CPed* ped); // 0x61000C

    // Kills the blend, clears m_pAnim, sets m_bIsFinished on
    // the task passed as data (TERAMATI).
    static void FinishAnimCarShuffleCB(CAnimBlendAssociation* anim,
                                       void* data); // 0x6100E0
};
VALIDATE_SIZE(CTaskSimpleCarShuffle, 0x38);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleCarShuffle, m_bIsFinished, 0x10);
VALIDATE_OFFSET(CTaskSimpleCarShuffle, m_pAnim, 0x18);
VALIDATE_OFFSET(CTaskSimpleCarShuffle, m_pTargetVehicle, 0x20);
VALIDATE_OFFSET(CTaskSimpleCarShuffle, m_iTargetDoor, 0x28);
VALIDATE_OFFSET(CTaskSimpleCarShuffle, m_pUtility, 0x30);
#pragma GCC diagnostic pop
