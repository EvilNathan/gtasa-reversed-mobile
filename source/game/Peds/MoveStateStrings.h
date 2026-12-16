#pragma once

#include "../../core/Types.h"

// CMoveStateStrings — original decl Peds/PedDebugVisualiser.h:9
// (DWARF, size 0x38, no vtable: first member at 0x00). The single
// ledger function, GetMoveStateString at 0x5A5808 (size 112), is
// reimplemented in MoveStateStrings.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...c6af11). Status: reversed, NOT verified on device.
// Claims TERAMATI (DWARF/disassembly of the locked build) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Conflict for coordinator: in the original this class lives in
// PedDebugVisualiser.h, but the reversed PedDebugVisualiser.h in
// this repo does not define it, so it is defined here (its only
// definition in the repo; do not duplicate it there on
// integration — include this header instead).
//
// DWARF also declares a static GetMoveStateStrings() returning
// CMoveStateStrings* (h:13), ~CMoveStateStrings (h:22) and a
// default constructor (h:28), but none has a symbol in this build
// (nm: only _ZN17CMoveStateStrings18GetMoveStateStringEi exists;
// the rest are inlined or dead). They are not declared here; the
// string values the constructor assigns are BELUM TERBUKTI (no
// move-state string table exists in .rodata — this function only
// returns the member pointers).

class CMoveStateStrings {
public:
    // Returns the member string for a move state (eMoveState
    // values, INFERENSI from member names: 0 None, 1 Still,
    // 2 TurnL, 3 TurnR, 4 Walk, 6 Run, 7 Sprint). Quirk
    // (TERAMATI jump table at 0x75D3F8): there is no Jog member,
    // so 5 (PEDMOVE_JOG) falls into the default and returns the
    // None string, as do negative values and values > 7 (the
    // original compares unsigned, b.hi).
    const char* GetMoveStateString(const int moveState); // 0x5A5808

    // Member access is not recorded in DWARF (BELUM TERBUKTI);
    // public here per repo VALIDATE_OFFSET convention.
    const char* m_sMoveStateNone;   // 0x00 (h:39)
    const char* m_sMoveStateStill;  // 0x08 (h:40)
    const char* m_sMoveStateTurnL;  // 0x10 (h:41)
    const char* m_sMoveStateTurnR;  // 0x18 (h:42)
    const char* m_sMoveStateWalk;   // 0x20 (h:43)
    const char* m_sMoveStateRun;    // 0x28 (h:44)
    const char* m_sMoveStateSprint; // 0x30 (h:45)
};

VALIDATE_SIZE(CMoveStateStrings, 0x38);
VALIDATE_OFFSET(CMoveStateStrings, m_sMoveStateNone, 0x00);
VALIDATE_OFFSET(CMoveStateStrings, m_sMoveStateStill, 0x08);
VALIDATE_OFFSET(CMoveStateStrings, m_sMoveStateTurnL, 0x10);
VALIDATE_OFFSET(CMoveStateStrings, m_sMoveStateTurnR, 0x18);
VALIDATE_OFFSET(CMoveStateStrings, m_sMoveStateWalk, 0x20);
VALIDATE_OFFSET(CMoveStateStrings, m_sMoveStateRun, 0x28);
VALIDATE_OFFSET(CMoveStateStrings, m_sMoveStateSprint, 0x30);
