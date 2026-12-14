#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask, CTaskSimple, fwd decls

// CTaskSimpleCarJumpOut — original in Task/TaskCarAccessories.cpp
// (DWARF decl Task/TaskCarAccessories.h:894, size 0x40). All 13
// ledger symbols reimplemented in TaskSimpleCarJumpOut.cpp from
// the arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd..., 0x611C38..0x61240C plus Clone/GetTaskType
// at 0x616C68/0x616D04). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI. Member names/types/
// offsets are DWARF (TaskCarAccessories.h:926-935).
//
// Task type 814 (0x32E). Quirks kept as read (TERAMATI):
// - Ctor caches m_fStartCarSpeed as the magnitude of the float
//   vector at vehicle+0x68 (INFERENSI move speed), computed
//   AFTER RegisterReference from the reloaded vehicle pointer;
//   null vehicle leaves it 0.0f. Clone copies only
//   vehicle/door/utility, so speed is recomputed and the two
//   clear-bytes reset. The utility pointer is not owned (dtor
//   never deletes it).
// - MakeAbortable: priority 2 always returns true, killing the
//   anim via -1000.0f at m_pAnim+0x34 (INFERENSI m_fBlendDelta)
//   when set; ped/event unused. Priority 1 needs a non-null
//   event whose vtable slot 2 (INFERENSI GetEventType) returns
//   33 or 66 (names BELUM TERBUKTI; the slot is called twice
//   when the first result is not 33), a non-null anim, and bit
//   0 of the byte at ped+0x585 clear (ped unchecked); then it
//   writes -2.0f to m_pAnim+0x34, sets m_bIsFinished and
//   returns true. Every other case returns false.
// - ProcessPed returns true at once when finished, and when
//   there is no vehicle (without setting m_bIsFinished).
//   Otherwise it may decay m_fStartCarSpeed by
//   powf(0.96f, CTimer::ms_fTimeStep) and add
//   ms_fTimeStep * decayed speed to the float at ped+0x638
//   (name BELUM TERBUKTI): decay runs when there is no anim,
//   or anim time (float at m_pAnim+0x38) is not >= 0.73333335f
//   and (vehicle+0x734 == 9 or vehicle+0x738 == 2), or anim
//   time is not >= 0.45f and vehicle+0x734 == 0 (field names
//   INFERENSI base/sub vehicle type; NaN anim time follows
//   those exact negated comparisons).
// - Then, while bit 8 of the qword at ped+0x584 is clear (the
//   same bit as ped+0x585 bit 0; name BELUM TERBUKTI), it
//   returns whether m_pAnim is null, first setting bit 3 of
//   the uint32 at ped+0x698 and bit 20 of the uint32 at
//   ped+0x58C when the vehicle exists and vehicle+0x734 == 0
//   (flag names BELUM TERBUKTI).
// - With that bit set and no anim, ProcessPed starts the anim
//   (StartAnim body inlined in the original) and returns
//   false. With an anim whose time is <= a threshold (0.35f
//   when vehicle+0x734 == 9 or vehicle+0x738 == 2, else 0.15f
//   when vehicle+0x738 == 4, else 0.07f) it calls vehicle
//   vtable slot 29 (INFERENSI ProcessOpenDoor) with (ped,
//   door, assoc group, jump anim id, anim time) — but only
//   when vehicle+0x734 == 0; any other type just returns
//   false. NaN anim time takes the past-threshold path.
// - Past the threshold it builds a CTaskSimpleCarSetPedOut
//   (vehicle, door, true) on the stack (ctor inlined in the
//   original), overwrites its bytes at +0x20/+0x21 with
//   m_nDoorFlagsToClear/m_nNumGettingInToClear, runs its
//   ProcessPed, then RemoveCarSitAnim(ped). It then derives a
//   heading: atan2f(-(matrix+0x10), matrix+0x14) from the
//   vehicle matrix pointer at vehicle+0x18, or the float at
//   vehicle+0x14 when that pointer is null — but the float at
//   matrix+0x28 is loaded BEFORE the null check (quirk), and
//   when it is not >= 0.0f the heading becomes
//   LimitRadianAngle(heading + pi). The heading is stored to
//   ped+0x6C4 and ped+0x6C8, applied via CMatrix::
//   SetRotateZOnly on the ped matrix at ped+0x18 (or stored
//   to ped+0x14 when null), the vehicle velocity vector at
//   +0x68 is copied to ped+0x68, the vehicle pointer to
//   ped+0x180, and bit 63 of ped+0x584 is set (names
//   INFERENSI/BELUM TERBUKTI). When vehicle+0x734 == 0 it then
//   bumps the door status in the damage manager at
//   vehicle+0x758: GetDoorStatus(door) is called up to three
//   times (quirk) and SetDoorStatus(door, status + 1) runs
//   only when the first result is 0 or the second is 2. The
//   stack task is destroyed last; returns false.
// - StartAnim does NOT remove the car-sit anim (unlike the
//   get-out sibling): anim id 384 for doors 10/11
//   ((door & ~1) == 10), 385 for every other door, assoc
//   group from the vehicle anim group, blend delta 8.0f.
//   Vehicle/handling/ped/anim pointers are unchecked and the
//   BlendAnimation result is not null-checked before
//   SetFinishCallback.
// - ComputeAnimID(assocGroup&, animId&) (parameter roles
//   INFERENSI from the stores; DWARF has no parameter names):
//   doors 8..11 write animId 385/385/384/384; any other door
//   leaves animId untouched and feeds its incoming value to
//   GetGroup (quirk). assocGroup gets the GetGroup result.
// - SetPedPosition returns false while ped+0x585 bit 0 is
//   clear (ped unchecked). Otherwise SetPedPositionInCar(ped);
//   with no anim it returns true. Else it copies the ped
//   position (matrix+0x30, or ped+0x08 when no matrix) to a
//   stack vector, sets CWorld::pIgnoreEntity to the vehicle,
//   calls CPedPlacement::FindZCoorForPed on the vector
//   (result ignored), clears pIgnoreEntity, and — only when
//   (int16 anim id at m_pAnim+0x44 & ~1) == 384 and the found
//   z is > the current ped z — writes matrix+0x38 =
//   base + (foundZ - base) * (animTime / divisor), where
//   base is the old matrix+0x38 (matrix dereferenced
//   unchecked on this path, quirk) and divisor is 0.27f when
//   vehicle+0x734 == 9 or vehicle+0x738 == 2, else 0.07f.
//   Returns true on every path past the first check.
// - FinishAnimCarJumpOutCB sets m_bIsFinished and clears
//   m_pAnim; it does not kill the anim blend and its
//   association argument is unused.
// - SetDoorFlagsToClear/SetNumGettingInToClear are declared
//   in DWARF (TaskCarAccessories.h:917-918) but have no
//   out-of-line symbol in the locked build (inlined at every
//   call site, TERAMATI from nm); they are inline here too.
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

class CTaskSimpleCarJumpOut : public CTaskSimple {
public:
    bool m_bIsFinished;             // 0x10
    uint8 m_pad11[7];               // 0x11
    CAnimBlendAssociation* m_pAnim; // 0x18
    CVehicle* m_pTargetVehicle;     // 0x20
    float m_fStartCarSpeed;         // 0x28
    int32 m_iTargetDoor;            // 0x2C
    uint8 m_nDoorFlagsToClear;      // 0x30
    uint8 m_nNumGettingInToClear;   // 0x31
    uint8 m_pad32[6];               // 0x32
    CTaskUtilityLineUpPedWithCar* m_pUtility; // 0x38

    // Registers a reference to the vehicle when non-null and
    // caches its speed magnitude (TERAMATI); the utility
    // pointer is not owned.
    CTaskSimpleCarJumpOut(CVehicle* vehicle, int32 door,
                          CTaskUtilityLineUpPedWithCar* utility);
    // 0x611C38 (C1/C2)
    ~CTaskSimpleCarJumpOut() override; // 0x611CC4 / D0 0x611D1C

    CTask* Clone() const override;      // 0x616C68
    int32 GetTaskType() const override; // 0x616D04, returns 814
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x611D7C
    bool ProcessPed(CPed* ped) override;              // 0x611E38
    bool SetPedPosition(CPed* ped) override;          // 0x6122E0

    // Inline in the original (no out-of-line symbol).
    void SetDoorFlagsToClear(uint8 flags) {
        m_nDoorFlagsToClear = flags;
    }
    void SetNumGettingInToClear(uint8 num) {
        m_nNumGettingInToClear = num;
    }

    void StartAnim(const CPed* ped); // 0x6121EC
    // Parameter roles INFERENSI (see header notes).
    void ComputeAnimID(int32& assocGroup,
                       int32& animId); // 0x612274

    static void FinishAnimCarJumpOutCB(
        CAnimBlendAssociation* anim, void* data); // 0x6123FC
};
VALIDATE_SIZE(CTaskSimpleCarJumpOut, 0x40);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleCarJumpOut, m_bIsFinished, 0x10);
VALIDATE_OFFSET(CTaskSimpleCarJumpOut, m_pAnim, 0x18);
VALIDATE_OFFSET(CTaskSimpleCarJumpOut, m_pTargetVehicle, 0x20);
VALIDATE_OFFSET(CTaskSimpleCarJumpOut, m_fStartCarSpeed, 0x28);
VALIDATE_OFFSET(CTaskSimpleCarJumpOut, m_iTargetDoor, 0x2C);
VALIDATE_OFFSET(CTaskSimpleCarJumpOut, m_nDoorFlagsToClear, 0x30);
VALIDATE_OFFSET(CTaskSimpleCarJumpOut, m_nNumGettingInToClear, 0x31);
VALIDATE_OFFSET(CTaskSimpleCarJumpOut, m_pUtility, 0x38);
#pragma GCC diagnostic pop
