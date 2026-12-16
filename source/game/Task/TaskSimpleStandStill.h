#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask, CTaskSimple, CPed/CEvent fwd
#include "TaskComplexFollowNodeRoute.h" // CTaskTimer

// CTaskSimpleStandStill — original in Task/TaskBasic.cpp
// (DWARF decl Task/TaskBasic.h:315, size 0x28). All 10 ledger
// symbols reimplemented in TaskSimpleStandStill.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 203 (0xCB). Quirks kept (TERAMATI): the ctor leaves
// the padding at 0x1E..0x1F and 0x22..0x23 untouched; Clone
// copies the two bool bytes at 0x20 as one u16 (no bool
// re-masking) and resets the timer; MakeAbortable always
// returns true and, at priority 0 only, restarts the timer
// with duration -1 without touching m_bIsStopped; Serialize
// saves only the task type, none of the fields; ProcessPed
// with a negative m_iDuration never arms the timer, so it can
// then only finish via the m_bTillStopped anim check. DWARF
// also declares a static CreateTask (TaskBasic.h:350) but no
// such symbol is emitted in the target or listed in the
// ledger, so it is not defined here (why it is absent: BELUM
// TERBUKTI).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h, CTaskTimer from
//   TaskComplexFollowNodeRoute.h. CPed/CEvent are
//   forward-declared in TaskAttack.h; the .cpp reaches their
//   fields by raw offset (each offset noted). Externals are
//   reached via asm labels with the original mangled names.
// - Many TUs still construct this class inline or through
//   local stand-ins (Core/World.cpp, Peds/Population.cpp,
//   Task/TaskComplexSitDownThenIdleThenStandUp.cpp,
//   Task/TaskComplexObserveTrafficLights.cpp,
//   Task/TaskComplexUseMobilePhone.cpp, and asm-label ctor
//   calls in ~30 more); their layouts agree with this header
//   (size 0x28, fields below). Replace them with this header
//   at dedupe. TaskComplexFollowPointRoute.cpp and
//   TaskComplexKillPedOnFootArmed.cpp reference
//   ms_iStandStillTime by asm label; the definition below
//   satisfies both.
// - Members are public here, matching the other task headers
//   in this tree (DWARF says protected).

class CTaskSimpleStandStill : public CTaskSimple {
public:
    static const int32 ms_iStandStillTime; // 0x75F0C8, 20000

    int32 m_iDuration;       // 0x10
    CTaskTimer m_timer;      // 0x14, pad 0x1E..0x1F untouched
    bool m_bForever;         // 0x20
    bool m_bTillStopped;     // 0x21, pad 0x22..0x23 untouched
    float m_fIdleBlendDelta; // 0x24

    // Parameter names INFERENSI from the member names; DWARF
    // gives only (const int, const bool, const bool, float).
    CTaskSimpleStandStill(int32 duration, bool forever,
                          bool tillStopped,
                          float idleBlendDelta); // 0x5EF660
    ~CTaskSimpleStandStill() override; // 0x5F9A78 / D0 0x5EF6C8

    CTask* Clone() const override;      // 0x5FA340
    int32 GetTaskType() const override; // 0x5FA3A8, returns 203
    // Always true. Priority 0 restarts the timer at
    // (now, -1, active) leaving m_bIsStopped as-is; any other
    // priority does nothing (TERAMATI; ped/event unused).
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x5F9B98
    bool ProcessPed(CPed* ped) override;              // 0x5EF6EC
    // Saves only the (virtual) task type; no fields (quirk).
    void Serialize() override; // 0x5FA3B0
};
VALIDATE_SIZE(CTaskSimpleStandStill, 0x28);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleStandStill, m_iDuration, 0x10);
VALIDATE_OFFSET(CTaskSimpleStandStill, m_timer, 0x14);
VALIDATE_OFFSET(CTaskSimpleStandStill, m_bForever, 0x20);
VALIDATE_OFFSET(CTaskSimpleStandStill, m_bTillStopped, 0x21);
VALIDATE_OFFSET(CTaskSimpleStandStill, m_fIdleBlendDelta, 0x24);
#pragma GCC diagnostic pop
