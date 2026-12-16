// CMousePointerStateHelper — see MousePointerStateHelper.h.
// Reimplemented from the arm64 disassembly of the locked
// libGTASA.so. Status: reversed, NOT device-verified.
// Claims TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// GetMouseSetUp() 0x4DAD28 (24 bytes, Pad.cpp:412):
//   str xzr [x8,#0x8]; str wzr [x8,#0x10]; str wzr [x8];
//   strb wzr [x8,#0x6]; strh wzr [x8,#0x4]; ret
// x8 is the sret pointer for the CMouseControllerState return
// value (0x14 bytes, DWARF return type TERAMATI); x0 (`this`)
// is never read, and there are no calls and no globals touched.
// The stores are byte-for-byte the CMouseControllerState ctor
// body at 0x4DAC7C with x8 in place of x0, i.e. the original
// most likely default-constructed and returned a fresh state
// (INFERENSI); whatever the source was, the observable result
// is a fully zeroed mouse setup on every call.
//
// Quirks retained (TERAMATI):
// - Both inverted flags are ignored: the result is identical
//   whatever m_bLeftAndRightInverted/m_bUpAndDownInverted hold,
//   and `this` is not modified. On this build the helper never
//   reports any actual mouse buttons/wheel/movement.
// - The padding byte at offset 0x07 of the returned
//   CMouseControllerState is never written, so it keeps
//   whatever was in the caller's return storage (same quirk
//   as the CMouseControllerState ctor). The explicit field
//   assignments below preserve that; do not replace them with
//   a memset/value-initialisation of the whole struct.

#include "MousePointerStateHelper.h"

// Global instance at libGTASA+0xC1DE3C (.bss, zero-initialised).
CMousePointerStateHelper MousePointerStateHelper
    asm("MousePointerStateHelper");

CMouseControllerState CMousePointerStateHelper::GetMouseSetUp() {
    CMouseControllerState result;
    result.m_bLeftButton = 0;
    result.m_bRightButton = 0;
    result.m_bMiddleButton = 0;
    result.m_bWheelMovedUp = 0;
    result.m_bWheelMovedDown = 0;
    result.m_bMsFirstXButton = 0;
    result.m_bMsSecondXButton = 0;
    result.m_fWheelMoved = 0.0f;
    result.m_AmountMoved.x = 0.0f;
    result.m_AmountMoved.y = 0.0f;
    // Quirk: padding byte 0x07 of `result` untouched, and the
    // inverted flags on `this` are not consulted.
    return result;
}
