#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask, CTaskSimple, fwd decls

// CTaskSimpleBikeJacked — original in Task/TaskCarAccessories.cpp
// (DWARF decl Task/TaskCarAccessories.h:1426, size 0x50, members
// at lines 1450-1460). All 11 ledger symbols reimplemented in
// TaskSimpleBikeJacked.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256 12527bfd...,
// 0x614820..0x614DA4 plus Clone/GetTaskType at
// 0x6170B4/0x617168). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 826 (0x33A). Quirks kept as read (TERAMATI):
// - The ctor sets m_nFinishAnim to 191 (0xBF), m_pUtility to
//   null, and leaves the padding at 0x11..0x17, 0x24..0x27 and
//   0x41..0x47 untouched. It registers a reference for the
//   vehicle (when non-null) and then for the dragging ped
//   (reloaded from the member after the vehicle call, so a
//   RegisterReference side effect on it would be honoured).
//   Clone copies only vehicle/door/downTime/draggingPed/
//   wasDriver through the ctor; finished/anim/finishAnim/
//   utility reset. The utility is owned: the dtor deletes it
//   (utility dtor + global operator delete) after cleaning up
//   both references and before re-pointing the anim finish
//   callback at DefaultAnimCB; m_pAnim is not nulled.
// - MakeAbortable acts ONLY at priority 2: it kills the anim
//   (-1000.0f at m_pAnim+0x34, INFERENSI m_fBlendDelta) when
//   set and returns true. Unlike CTaskSimplePickUpBike it
//   touches no vehicle flag. Any other priority returns false
//   and touches nothing. Ped/event unused.
// - ProcessPed returns true when there is no vehicle, and also
//   when the ped is not in a vehicle (bit 0 of ped+0x585,
//   INFERENSI in-vehicle flag) and no anim is running; the ped
//   is dereferenced unchecked once a vehicle is set. When
//   finished it returns true only while m_nFinishAnim is still
//   191; otherwise it blends that anim on the ped (assoc group
//   0, delta 100.0f, result discarded, m_pAnim not set), posts
//   a stack CEventKnockOffBike (vehicle move speed / damage
//   normal vectors at vehicle+0x68/+0x130, INFERENSI names,
//   impulse/damage 0, weapon 55, dirn 0, m_iDownTime,
//   m_pDraggingPed, m_bWasDriver, force true) to the event
//   group at (*(ped+0x538))+0xC8 (INFERENSI ped intelligence)
//   with the event's force bit (byte +0x41 bit 1) OR-ed in
//   again after construction, resets m_nFinishAnim to 191,
//   destroys the stack event and returns false — so the call
//   after that returns true.
// - Unfinished, IsPlayer(ped) is called twice (TERAMATI): the
//   first time, a non-player driver (CVehicle::IsDriver) gets
//   SetRadioStation; the second, a player whose ped+0x708
//   vehicle pointer is set triggers
//   PlayerAboutToExitVehicleAsDriver on that vehicle's audio
//   entity (+0x198, INFERENSI). Only bit 0 of each result is
//   tested.
// - With no anim running and a dragging ped set, the dragging
//   ped's clump (dragging+0x20, INFERENSI) is searched for
//   associations 365, then 364, then 363 (each lookup reloads
//   the dragging ped). If one is found and its time float
//   (+0x38, INFERENSI) is not > 0.3f (NaN included), ProcessPed
//   skips speech and the hit anim entirely that call. If none
//   is found, or the time is past 0.3f, the jacked/jacking
//   speech runs (inlined SayJacked/SayJacking, INFERENSI cf.
//   0x613110/0x613070): (rand() & 0x3FF) < 513 makes the ped
//   speak first (id 118, or 119 when the vehicle audio type
//   low 16 bits are non-zero), otherwise the dragging ped
//   speaks first (id 121 for audio type 1, else 124 when a
//   second audio-type query is non-zero, else 122/123 by
//   IsPedFemaleForAudio on ped+0x340, INFERENSI speech audio
//   entity; only the low byte is tested). The second speaker
//   only speaks when the first Say's low 16 bits are all set
//   (INFERENSI -1 failure), and GetVehicleTypeForAudio is
//   re-queried for every decision (no caching, TERAMATI). No
//   dragging ped (or it vanishing during the lookups) skips
//   speech altogether.
// - The hit anim is then started unchecked: the vehicle
//   vtable slot at +0x180 (INFERENSI GetRideAnimData) is
//   called and its result dereferenced for the assoc group
//   (a null ride-data pointer faults), BlendAnimation(ped
//   clump, group, 201, 8.0f) is stored in m_pAnim and armed
//   with FinishAnimBikeHitCB even when null, and ped audio
//   event 72 is added (ped+0x198, INFERENSI). Every
//   unfinished path ends by creating the line-up utility
//   (operator new 0x1C, zero vector, 0, 0, m_iTargetDoor) when
//   m_pUtility is still null — including calls where an anim
//   was already running — and returns false. The utility is
//   never used by SetPedPosition here.
// - FinishAnimBikeHitCB clears m_pAnim, sets m_bIsFinished and
//   sets m_nFinishAnim to 105 when (m_iTargetDoor | 2) == 10
//   (doors 8 and 10), else 106; its association argument is
//   unused and data is not null-checked.
// - SetPedPosition ignores the task's own fields: when
//   ped+0x708 is set and bit 0 of ped+0x585 is set it calls
//   CPed::SetPedPositionInCar(ped); it always returns true.
//   The ped is dereferenced unchecked.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h; CPed/CVehicle/
//   CEvent/CAnimBlendAssociation are forward-declared there,
//   CTaskUtilityLineUpPedWithCar below. The .cpp also includes
//   TaskComplexFollowNodeRoute.h (CVector) and reaches
//   ped/vehicle/anim fields by raw offset (each offset noted);
//   externals via asm labels with the original mangled names.
//   TaskManager.h must not be included in the same TU (its
//   CTask copy would clash). Members are public here, matching
//   the other task headers in this tree (DWARF shows no
//   accessibility for them, so the original access is BELUM
//   TERBUKTI).
// - TaskComplexEnterCar.cpp reaches the ctor via an asm label
//   with the same mangled name; replace that with this header
//   at dedupe. tests/collision_stubs.cpp and
//   tests/test_task_complex_enter_car.cpp carry weak stubs
//   for the ctor; the real symbol wins at link.

class CTaskUtilityLineUpPedWithCar;

class CTaskSimpleBikeJacked : public CTaskSimple {
public:
    bool m_bIsFinished;             // 0x10
    uint8 m_pad11[7];               // 0x11, untouched by ctor
    CAnimBlendAssociation* m_pAnim; // 0x18
    AnimationId m_nFinishAnim;      // 0x20, ctor sets 191
    uint8 m_pad24[4];               // 0x24, untouched by ctor
    CVehicle* m_pTargetVehicle;     // 0x28
    int32 m_iTargetDoor;            // 0x30
    int32 m_iDownTime;              // 0x34
    CPed* m_pDraggingPed;           // 0x38
    bool m_bWasDriver;              // 0x40
    uint8 m_pad41[7];               // 0x41, untouched by ctor
    CTaskUtilityLineUpPedWithCar* m_pUtility; // 0x48, owned

    // Param names INFERENSI from the members they set.
    // Registers references to vehicle and dragging ped when
    // non-null (TERAMATI).
    CTaskSimpleBikeJacked(CVehicle* vehicle, int32 door,
                          int32 downTime, CPed* draggingPed,
                          bool wasDriver); // 0x614820 (C1/C2)
    ~CTaskSimpleBikeJacked() override; // 0x6148DC / D0 0x61495C

    CTask* Clone() const override;      // 0x6170B4
    int32 GetTaskType() const override; // 0x617168, returns 826
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x614980
    bool ProcessPed(CPed* ped) override;              // 0x6149A8
    bool SetPedPosition(CPed* ped) override;          // 0x614D78

    static void FinishAnimBikeHitCB(CAnimBlendAssociation* anim,
                                    void* data); // 0x614D44
};
VALIDATE_SIZE(CTaskSimpleBikeJacked, 0x50);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleBikeJacked, m_bIsFinished, 0x10);
VALIDATE_OFFSET(CTaskSimpleBikeJacked, m_pAnim, 0x18);
VALIDATE_OFFSET(CTaskSimpleBikeJacked, m_nFinishAnim, 0x20);
VALIDATE_OFFSET(CTaskSimpleBikeJacked, m_pTargetVehicle, 0x28);
VALIDATE_OFFSET(CTaskSimpleBikeJacked, m_iTargetDoor, 0x30);
VALIDATE_OFFSET(CTaskSimpleBikeJacked, m_iDownTime, 0x34);
VALIDATE_OFFSET(CTaskSimpleBikeJacked, m_pDraggingPed, 0x38);
VALIDATE_OFFSET(CTaskSimpleBikeJacked, m_bWasDriver, 0x40);
VALIDATE_OFFSET(CTaskSimpleBikeJacked, m_pUtility, 0x48);
#pragma GCC diagnostic pop
