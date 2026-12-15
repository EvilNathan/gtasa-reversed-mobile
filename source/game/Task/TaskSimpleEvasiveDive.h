#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask, CTaskSimple, CPed/CVehicle/CEvent/
                        // CAnimBlendAssociation fwd

// CTaskSimpleEvasiveDive — original in
// Task/TaskCollisionResponse.cpp (DWARF decl
// Task/TaskCollisionResponse.h:158, size 0x28). All 12 ledger
// symbols reimplemented in TaskSimpleEvasiveDive.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 503 (0x1F7). Clone/GetTaskType/Serialize are weak
// (W) in the original, i.e. inline in its header; they are
// defined weak out-of-line here to match. Quirks kept
// (TERAMATI): the ctor leaves the padding at 0x19..0x1F
// untouched; Clone copies only m_pTargetVehicle (finished/anim
// reset); the dtor cleans up the vehicle reference before
// re-pointing a live anim's finish callback at DefaultAnimCB
// and does not null m_pAnim; MakeAbortable priority 2 only
// forces the anim blend delta to -1000.0f (callback and
// m_pAnim untouched) and returns true; StartAnim passes the
// BlendAnimation result to SetFinishCallback without a null
// check. DWARF also declares a static CreateTask
// (TaskCollisionResponse.h:186) but no such symbol is emitted
// in the target or listed in the ledger, so it is not defined
// here (why it is absent: BELUM TERBUKTI).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h. CPed/CVehicle/
//   CEvent/CAnimBlendAssociation are forward-declared there;
//   the .cpp reaches their fields by raw offset (each offset
//   noted) and calls CEvent::GetEventType through vtable
//   slot 2. Externals are reached via asm labels with the
//   original mangled names.
// - TaskComplexEvasiveDiveAndGetUp.cpp builds this task inline
//   (ctor inlined there) from a weak extern reference to
//   _ZTV22CTaskSimpleEvasiveDive; that TU is untouched here.
// - Members are public here, matching the other task headers
//   in this tree (DWARF gives no accessibility for the ctor,
//   members or StartAnim; original access BELUM TERBUKTI).

class CTaskSimpleEvasiveDive : public CTaskSimple {
public:
    CVehicle* m_pTargetVehicle;     // 0x10
    bool m_bIsFinished;             // 0x18
    uint8 m_pad19[7];               // 0x19, untouched by ctor
    CAnimBlendAssociation* m_pAnim; // 0x20

    CTaskSimpleEvasiveDive(CVehicle* targetVehicle);
    // 0x61B9B4 (C1/C2)
    ~CTaskSimpleEvasiveDive() override;
    // 0x61BA0C (D1/D2) / D0 0x61BA64

    CTask* Clone() const override;      // 0x62092C (weak)
    int32 GetTaskType() const override; // 0x62098C (weak), 503
    // Priority 2: anim blend delta -1000.0f if an anim is live,
    // always true (ped/event unused). Otherwise true only for
    // a type-9 event (CEventDamage, INFERENSI) whose inflictor
    // (+0x18) has type bits (byte +0x5A & 7) == 2 and whose
    // weapon int (+0x24) is 49 or 50 (names BELUM TERBUKTI);
    // false in every other case (TERAMATI).
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x61BAC4
    // True once finished; otherwise starts the anim if missing
    // and returns false (TERAMATI).
    bool ProcessPed(CPed* ped) override; // 0x61BB48
    void Serialize() override;           // 0x620994 (weak)

    // Say(0x4A, 0, 1.0f, 0, 0, 0), blends group 0 / anim 0x7F
    // (names BELUM TERBUKTI) at delta 8.0f and installs
    // FinishAnimEvasiveDiveCB with this as data. Then, only if
    // there is a target vehicle, the ped type int (+0x720) is
    // 6 and the vehicle's driver (+0x5A0) IsPlayer, registers
    // crimes 8 and 9 (INFERENSI reckless driving / speeding)
    // on FindPlayerWanted(-1) at the ped position with the ped
    // pointer as crime id (TERAMATI).
    void StartAnim(CPed* ped); // 0x61BB80
    // data->m_bIsFinished = true, data->m_pAnim = nullptr; the
    // anim argument is unused, data is not null-checked.
    static void FinishAnimEvasiveDiveCB(
        CAnimBlendAssociation* anim, void* data); // 0x61BC68
};
VALIDATE_SIZE(CTaskSimpleEvasiveDive, 0x28);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleEvasiveDive, m_pTargetVehicle, 0x10);
VALIDATE_OFFSET(CTaskSimpleEvasiveDive, m_bIsFinished, 0x18);
VALIDATE_OFFSET(CTaskSimpleEvasiveDive, m_pAnim, 0x20);
#pragma GCC diagnostic pop
