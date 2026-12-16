// CMouseControllerState — see MouseControllerState.h.
// Reimplemented from the arm64 disassembly of the locked
// libGTASA.so. Status: reversed, NOT device-verified.
// Claims TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// No external calls, no globals, no vtable in any body.
//
// Quirks retained (TERAMATI):
// - Clear() 0x4DAC2C (16 bytes): strb wzr [x0,#6], strh wzr
//   [x0,#4], str wzr [x0] — zeroes only the seven button
//   bytes 0x00..0x06. The padding byte 0x07, m_fWheelMoved
//   and m_AmountMoved keep their old values, so a cleared
//   state can still report input via CheckForInput().
// - Ctor 0x4DAC7C (24 bytes, C1 and C2 share the body):
//   str xzr [x0,#8], str wzr [x0,#0x10], str wzr [x0],
//   strb wzr [x0,#6], strh wzr [x0,#4] — zeroes buttons,
//   m_fWheelMoved and m_AmountMoved, but never the padding
//   byte at 0x07, which keeps whatever was in the storage.
// - CheckForInput() 0x4DAC94 (148 bytes): returns true if
//   any button byte 0x00..0x06 is nonzero (any value, not
//   just 1), else compares m_AmountMoved.x then .y against
//   0.0f with fcmp/b.eq/cset ne. m_fWheelMoved (0x08) is
//   never read — wheel movement alone is not input. The
//   fcmp semantics make -0.0f count as no input and NaN
//   count as input; `!= 0.0f` below reproduces both.

#include "MouseControllerState.h"

void CMouseControllerState_Clear(CMouseControllerState* self) {
    self->m_bLeftButton = 0;
    self->m_bRightButton = 0;
    self->m_bMiddleButton = 0;
    self->m_bWheelMovedUp = 0;
    self->m_bWheelMovedDown = 0;
    self->m_bMsFirstXButton = 0;
    self->m_bMsSecondXButton = 0;
    // Quirk: m_fWheelMoved / m_AmountMoved untouched.
}

void CMouseControllerState_Ctor(CMouseControllerState* self) {
    CMouseControllerState_Clear(self);
    self->m_fWheelMoved = 0.0f;
    self->m_AmountMoved.x = 0.0f;
    self->m_AmountMoved.y = 0.0f;
    // Quirk: padding byte 0x07 untouched.
}

void CMouseControllerState_CtorBase(CMouseControllerState* self) {
    CMouseControllerState_Ctor(self);
}

bool CMouseControllerState_CheckForInput(CMouseControllerState* self) {
    if (self->m_bLeftButton || self->m_bRightButton ||
        self->m_bMiddleButton || self->m_bWheelMovedUp ||
        self->m_bWheelMovedDown || self->m_bMsFirstXButton ||
        self->m_bMsSecondXButton)
        return true;
    // Quirk: m_fWheelMoved is not checked.
    return self->m_AmountMoved.x != 0.0f ||
           self->m_AmountMoved.y != 0.0f;
}
