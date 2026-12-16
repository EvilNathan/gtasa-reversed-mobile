#pragma once

#include "../../core/Types.h"
#include "TaskSimpleDuck.h" // CTaskSimpleDuck (CTask/CTaskSimple
                            // via TaskAttack.h, CPed/CEvent fwd)

// CTaskSimpleDuckWhileShotsWhizzing — original in
// Task/TaskSecondary.cpp (DWARF decl Task/TaskSecondary.h:643,
// size 0x38, public CTaskSimpleDuck base, no members of its
// own). All 10 ledger symbols (8 unique addresses; C1/C2 share
// 0x661598, D1/D2 share 0x660978 — the latter is ICF-folded
// with CTaskSimpleDuck's destructor in the original) are
// reimplemented in TaskSimpleDuckWhileShotsWhizzing.cpp from
// the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device. Claims are TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// GetTaskType returns 311 (0x137). The ctor is the Duck ctor
// inlined with (controlType 0, lengthOfDuck, shotWhizzing
// Counter -1) — control type 0 is what makes the base
// ProcessPed use anim 0x8D. ProcessPed pre-blends that anim
// itself when m_pDuckAnim is null, then tail-calls the base.
//
// Quirks kept (TERAMATI): MakeAbortable's event path (any
// priority except 2, event vtable slot 2 == 0x31) returns
// false and touches nothing when m_pDuckAnim is null — the
// move anim is only detached inside the duck-anim branch,
// the ped duck flag (bit 26 at +0x584) is only cleared on
// the true path, and m_bNeedToSetDuckFlag is never set here
// (unlike the base event path); ProcessPed calls
// SetDeleteCallback even when BlendAnimation returned null.
// The original ctor zeroes m_vecMoveCommand.x (the 8-byte
// store at +0x28 covers it); the host CTaskSimpleDuck ctor
// leaves .x indeterminate, so the derived ctor zeroes it
// explicitly to match the original.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Base class and layout come from TaskSimpleDuck.h;
//   CTask/CTaskSimple from TaskAttack.h (via that header).
//   No CTaskTimer member exists in this class (DWARF), so
//   TaskComplexFollowNodeRoute.h is not included. CPed/CEvent
//   are forward-declared only; the .cpp reaches their fields
//   by raw offset (each offset noted). Externals are reached
//   via asm labels with the original mangled names.
// - CreateTask is declared in DWARF (TaskSecondary.h:660)
//   but has no out-of-line symbol in the locked build
//   (inlined in the original, INFERENSI); declared only so
//   the 10 ledger symbols stay exact.

class CTaskSimpleDuckWhileShotsWhizzing
    : public CTaskSimpleDuck {
public:
    // lengthOfDuck is the only state Clone/Serialize keep.
    CTaskSimpleDuckWhileShotsWhizzing(
        uint16 lengthOfDuck); // 0x661598 (C1/C2)
    ~CTaskSimpleDuckWhileShotsWhizzing() override; // 0x660978
                                                   // / D0 0x661610

    CTask* Clone() const override;      // 0x662150
    int32 GetTaskType() const override; // 0x6621D8, returns 311
    // Priority 2, a null event, or an event whose type
    // (vtable slot 2) is not 0x31 delegate to the base.
    // Otherwise detach both anims (finish callback reset to
    // the default), clear the ped duck flag, return true —
    // or return false untouched if there is no duck anim.
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x661634
    // Pre-blends anim 0x8D (group 0, delta 4) with
    // DeleteDuckAnimCB as delete callback when m_pDuckAnim
    // is null, then returns the base ProcessPed result.
    bool ProcessPed(CPed* ped) override; // 0x661700
    void Serialize() override;           // 0x6621E0

    static CTask* CreateTask(); // declared only, see above
};
VALIDATE_SIZE(CTaskSimpleDuckWhileShotsWhizzing, 0x38);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleDuckWhileShotsWhizzing, m_pParent,
                0x8);
VALIDATE_OFFSET(CTaskSimpleDuckWhileShotsWhizzing,
                m_nStartTime, 0x10);
VALIDATE_OFFSET(CTaskSimpleDuckWhileShotsWhizzing,
                m_nLengthOfDuck, 0x14);
VALIDATE_OFFSET(CTaskSimpleDuckWhileShotsWhizzing,
                m_nShotWhizzingCounter, 0x16);
VALIDATE_OFFSET(CTaskSimpleDuckWhileShotsWhizzing,
                m_pDuckAnim, 0x18);
VALIDATE_OFFSET(CTaskSimpleDuckWhileShotsWhizzing,
                m_pMoveAnim, 0x20);
VALIDATE_OFFSET(CTaskSimpleDuckWhileShotsWhizzing,
                m_bIsFinished, 0x28);
VALIDATE_OFFSET(CTaskSimpleDuckWhileShotsWhizzing,
                m_bIsAborting, 0x29);
VALIDATE_OFFSET(CTaskSimpleDuckWhileShotsWhizzing,
                m_bNeedToSetDuckFlag, 0x2A);
VALIDATE_OFFSET(CTaskSimpleDuckWhileShotsWhizzing,
                m_bIsInControl, 0x2B);
VALIDATE_OFFSET(CTaskSimpleDuckWhileShotsWhizzing,
                m_vecMoveCommand, 0x2C);
VALIDATE_OFFSET(CTaskSimpleDuckWhileShotsWhizzing,
                m_nDuckControlType, 0x34);
VALIDATE_OFFSET(CTaskSimpleDuckWhileShotsWhizzing,
                m_nCountDownFrames, 0x35);
#pragma GCC diagnostic pop
