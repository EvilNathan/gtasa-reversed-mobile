#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask, CTaskSimple, CPed/CEvent/... fwd

// CTaskSimpleGetUp — original in Task/TaskJumpFall.cpp (DWARF
// decl Task/TaskJumpFall.h:23, size 0x20). All 12 ledger
// symbols reimplemented in TaskSimpleGetUp.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (read from the binary/DWARF) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// GetTaskType returns 205 (0xCD).
//
// Quirks kept (TERAMATI): the ctor leaves padding 0x12..0x17
// untouched; Clone copies nothing (fresh ctor); the dtor
// re-points a live anim's finish callback at DefaultAnimCB
// but does not null m_pAnim; FinishAnimGetUpCB ignores its
// anim argument and dereferences data->m_pAnim with no null
// checks; MakeAbortable priority 2 only sets blend delta
// -1000 and clears ped flag bit 35 (no callback reset, anim
// kept), and its priority-1 timer-fail path can return true
// via m_bHasPedGotUp without killing the anim; ProcessPed
// sets ped u32 +0x698 bit 3 even when already finished;
// StartAnim's damage path passes the IsPositionClearOfCars
// result (possibly null) as inflictor even when the blocking
// vehicle came from ped+0x180, and blends at delta 1000.0f
// with no null check before SetFinishCallback. DWARF also
// declares HasPedGotUp/GetAnim/CreateTask but no such symbols
// are emitted in the target or listed in the ledger, so they
// are declared only (bodies BELUM TERBUKTI).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h; the .cpp also
//   includes Events/EventDamage.h (CEvent/CEventDamage layout)
//   and Core/Timer.h (CTimer statics). CPed/CAnimBlendAssociation
//   stay forward-declared; the .cpp reaches their fields by raw
//   offset (each offset noted). Other externals are reached via
//   asm labels with the original mangled names.
// - TaskComplexFallAndGetUp.cpp / TaskComplexInAirAndLand.cpp
//   build this class inline by raw offset and reference its
//   vtable weakly; TaskComplexEvasiveDiveAndGetUp.cpp calls the
//   real ctor via asm label — replace with this header at
//   dedupe. Members are public here, matching the other task
//   headers in this tree (original access BELUM TERBUKTI).

class CTaskSimpleGetUp : public CTaskSimple {
public:
    bool m_bHasPedGotUp;            // 0x10
    bool m_bIsFinished;             // 0x11
    uint8 m_pad12[6];               // 0x12, untouched by ctor
    CAnimBlendAssociation* m_pAnim; // 0x18

    CTaskSimpleGetUp();             // 0x6438AC (C1/C2)
    ~CTaskSimpleGetUp() override;   // 0x6438E4 / D0 0x64392C

    CTask* Clone() const override;      // 0x64CAD0
    int32 GetTaskType() const override; // 0x64CB14, returns 205
    // Priority 2: blend delta -1000 if anim, clear ped flag
    // bit 35 (qword +0x58C), true. Priority 1: depends on the
    // event (type 9 + bytes +0x48/+0x0D, else priority >= 61,
    // else a damage-time window); full abort resets the finish
    // callback, nulls m_pAnim and sets both bools. Other
    // priorities: false (TERAMATI).
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x64397C
    // True once finished; otherwise starts the anim if missing
    // and returns false, managing ped flag bits 35/20 by anim
    // progress (TERAMATI).
    bool ProcessPed(CPed* ped) override; // 0x643AF8
    void Serialize() override;           // 0x64CB1C

    // Declared in DWARF, no out-of-line symbol in the locked
    // build; declared only so the 12 ledger symbols stay exact.
    bool HasPedGotUp() const;
    CAnimBlendAssociation* GetAnim();
    static CTask* CreateTask();

    // data->m_bIsFinished = data->m_bHasPedGotUp = true,
    // data->m_pAnim blend delta -1000, data->m_pAnim = nullptr;
    // the anim argument is unused, nothing is null-checked.
    static void FinishAnimGetUpCB(CAnimBlendAssociation* anim,
                                  void* data); // 0x643E50
    // True when the get-up anim was started (anim 0x70, or
    // 0x73 if a 0x800-flag association exists; group 0, delta
    // 1000.0f). False when a vehicle blocks the spot: a damage
    // event (weapon 50, piece 3) is raised instead, gated on
    // player time step / pad state (TERAMATI).
    bool StartAnim(CPed* ped); // 0x643BB0
};
VALIDATE_SIZE(CTaskSimpleGetUp, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleGetUp, m_bHasPedGotUp, 0x10);
VALIDATE_OFFSET(CTaskSimpleGetUp, m_bIsFinished, 0x11);
VALIDATE_OFFSET(CTaskSimpleGetUp, m_pAnim, 0x18);
#pragma GCC diagnostic pop
