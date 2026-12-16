#pragma once

#include "Pad.h" // CMouseControllerState (canonical layout)

// CMouseControllerState — Core/Pad.cpp in the original (DWARF
// Pad.h:50, byte_size 0x14, no vtable; ctor decl Pad.h:63,
// Clear :64, CheckForInput :65). All 4 ledger symbols
// reimplemented in MouseControllerState.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...c6af11, verified before starting):
// Clear 0x4DAC2C, ctor C1/C2 0x4DAC7C, CheckForInput
// 0x4DAC94. Status: reversed, NOT yet verified on device
// (verified only after Farhan's real-device test). Claims are
// TERAMATI (DWARF/disassembly of the locked build) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Layout (TERAMATI, DWARF): the canonical definition already
// lives in Pad.h and is reused here, not redefined — seven
// bool8 buttons at 0x00..0x06, padding at 0x07, float
// m_fWheelMoved at 0x08, RwV2d m_AmountMoved at 0x0C (spelled
// CVector2D in Pad.h, same 8-byte layout). bool8 is spelled
// uint8 (same ABI). Pad.h declares no methods and C++ cannot
// reopen the class, so the four methods are declared below as
// free functions with an explicit `self` and asm labels
// carrying the exact original mangled names (same pattern as
// KeyArray.h). CheckForInput returns bool (DWARF type bool,
// Pad.h:65); Clear returns void (no DWARF type).
//
// CONFLICT/integration note for the coordinator (outside this
// worker's 3 files): when Pad.h is deduped, move these
// declarations into CMouseControllerState as members
// (dropping `self`/asm labels) and adjust definitions/
// callers; the bodies do not change. Until then Pad.cpp's
// three statics still use the implicit ctor (which only runs
// CVector2D's member initialisers), and its local
// clearMouseState() helper duplicates Clear()'s 7-byte memset
// instead of calling it. CMakeLists.txt also needs
// MouseControllerState.cpp + the test added.
//
// Quirks retained (TERAMATI, detail in the .cpp): the ctor
// zeroes everything except the padding byte at 0x07; Clear()
// zeroes only the seven button bytes, leaving m_fWheelMoved
// and m_AmountMoved untouched; CheckForInput() ignores
// m_fWheelMoved entirely (buttons + m_AmountMoved only), and
// a NaN m_AmountMoved component counts as input.

VALIDATE_SIZE(CMouseControllerState, 0x14);
VALIDATE_OFFSET(CMouseControllerState, m_bLeftButton, 0x00);
VALIDATE_OFFSET(CMouseControllerState, m_bRightButton, 0x01);
VALIDATE_OFFSET(CMouseControllerState, m_bMiddleButton, 0x02);
VALIDATE_OFFSET(CMouseControllerState, m_bWheelMovedUp, 0x03);
VALIDATE_OFFSET(CMouseControllerState, m_bWheelMovedDown, 0x04);
VALIDATE_OFFSET(CMouseControllerState, m_bMsFirstXButton, 0x05);
VALIDATE_OFFSET(CMouseControllerState, m_bMsSecondXButton, 0x06);
VALIDATE_OFFSET(CMouseControllerState, m_fWheelMoved, 0x08);
VALIDATE_OFFSET(CMouseControllerState, m_AmountMoved, 0x0C);

// 0x4DAC2C, void CMouseControllerState::Clear()
void CMouseControllerState_Clear(CMouseControllerState* self)
    asm("_ZN21CMouseControllerState5ClearEv");
// 0x4DAC7C, CMouseControllerState::CMouseControllerState() (C1)
void CMouseControllerState_Ctor(CMouseControllerState* self)
    asm("_ZN21CMouseControllerStateC1Ev");
// 0x4DAC7C, CMouseControllerState::CMouseControllerState() (C2,
// same body/address as C1 in the locked build)
void CMouseControllerState_CtorBase(CMouseControllerState* self)
    asm("_ZN21CMouseControllerStateC2Ev");
// 0x4DAC94, bool CMouseControllerState::CheckForInput()
bool CMouseControllerState_CheckForInput(CMouseControllerState* self)
    asm("_ZN21CMouseControllerState13CheckForInputEv");
