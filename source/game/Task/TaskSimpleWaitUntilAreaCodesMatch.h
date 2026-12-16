#pragma once

#include "../../core/Types.h"
#include "TaskSimpleStandStill.h" // CTaskSimpleStandStill
                                  // (+ CTask/CTaskSimple via
                                  // TaskAttack.h, CTaskTimer
                                  // via TaskComplexFollowNodeRoute.h)

// CTaskSimpleWaitUntilAreaCodesMatch — original in
// Task/TaskBasic.cpp (DWARF decl Task/TaskBasic.h:3282,
// size 0x30, public base CTaskSimpleStandStill). All 10
// ledger rows (C1/C2, D1/D2, D0, ProcessPed, Clone,
// GetTaskType, MakeAbortable, Serialize) reimplemented in
// TaskSimpleWaitUntilAreaCodesMatch.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified
// on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 1307 (0x51B). The ctor builds the base as
// CTaskSimpleStandStill(1000, true, false, 8.0f) (inlined
// in the original: m_iDuration 1000, timer zeroed,
// m_bForever/m_bTillStopped as one u16 0x0001,
// m_fIdleBlendDelta 8.0f) and registers a reference to the
// target ped. ProcessPed finishes (true) when there is no
// target ped, or when CEntryExitManager::ms_exitEnterState
// is 0 and the ped's area code (CEntity +0x4B m_areaCode)
// equals the target's; while waiting it returns false
// outright if the ped is in a vehicle (flag byte +0x585
// bit 0, bInVehicle INFERENSI from siblings), otherwise it
// tail-calls CTaskSimpleStandStill::ProcessPed.
//
// Quirks kept (TERAMATI): a nonzero ms_exitEnterState
// skips the area-code test entirely, so matching codes do
// not finish the task during entry/exit transitions;
// MakeAbortable returns true only at priority exactly 2
// (the base returns true always); Clone re-runs the ctor
// with the same target ped (registering a second
// reference) and resets all base fields instead of copying
// them; Serialize saves the task type plus the target's
// pool ref (GettPoolPedRef), or -1 with no target, and on
// a GetTaskType mismatch saves nothing more; the ped
// argument is dereferenced without a null check whenever
// a target ped exists. DWARF also declares a static
// CreateTask (TaskBasic.h:3307) but no such symbol is
// emitted in the target or listed in the ledger, so it is
// not defined here (why it is absent: BELUM TERBUKTI).
//
// Integration conflicts (do not edit those files from
// here; dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h and
//   CTaskTimer from TaskComplexFollowNodeRoute.h, both
//   pulled in by TaskSimpleStandStill.h; the identical
//   copies elsewhere must not be included in the same TU.
// - Task.cpp and Events/EventHandler.cpp construct this
//   class through asm-label extern ctors, and
//   Peds/GroupEventHandler.cpp through asm-label ctor/dtor;
//   those resolve to the definitions here.
// - CPed is forward-declared only; the .cpp reaches its
//   fields by raw offset and the CEntity reference helpers
//   by asm label.

class CPed;

class CTaskSimpleWaitUntilAreaCodesMatch
    : public CTaskSimpleStandStill {
public:
    explicit CTaskSimpleWaitUntilAreaCodesMatch(
        CPed* targetPed); // 0x5F92A8 (C1/C2)
    ~CTaskSimpleWaitUntilAreaCodesMatch() override;
                          // 0x5F9A7C / D0 0x5F9318

    CTask* Clone() const override;      // 0x5FD2F8
    int32 GetTaskType() const override; // 0x5FD370, 1307
    // True only at priority 2 (quirk, TERAMATI).
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override;
                                        // 0x5FD378
    void Serialize() override;          // 0x5FD384
    bool ProcessPed(CPed* ped) override; // 0x5F9360

public: // protected in the original (DWARF); public here
        // for the host tests, matching sibling headers.
    CPed* m_pTargetPed; // 0x28
};
VALIDATE_SIZE(CTaskSimpleWaitUntilAreaCodesMatch, 0x30);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleWaitUntilAreaCodesMatch,
                m_pTargetPed, 0x28);
#pragma GCC diagnostic pop
