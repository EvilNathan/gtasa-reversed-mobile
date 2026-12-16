// CKeyboardState — see KeyboardState.h.
// Reimplemented from the arm64 disassembly of the locked
// libGTASA.so. Status: reversed, NOT device-verified.
// Claims TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// External call: memset@LIBC only (PLT 0x21FFF0). No globals,
// no vtable.
//
// Clear() 0x4DABD0 (88 bytes): memset(this, 0, 0x23C), then
// zero stores covering 0x23E..0x26F — str q0 at +0x23E (16
// bytes), str xzr at +0x24E/+0x256/+0x25E/+0x266 (8 bytes
// each), strh wzr at +0x26E. So the whole 0x270-byte object
// is zeroed except bytes 0x23C..0x23D.
//
// Quirk retained (TERAMATI): those two bytes are
// kNUMPAD_ENTER (DWARF Pad.h:165, offset 0x23C) — the one
// key Clear() never resets, so a stale numpad-enter press
// survives a clear. INFERENSI: the original source likely
// assigned fields individually (or in groups) and simply
// forgot kNUMPAD_ENTER; the compiler merged the rest into
// the memset + tail stores. The two memsets below reproduce
// the observed byte coverage exactly, whatever the original
// spelling was.

#include "KeyboardState.h"

#include <cstring>

void CKeyboardState_Clear(CKeyboardState* self) {
    std::memset(self, 0, 0x23C);
    // Quirk: kNUMPAD_ENTER at 0x23C is skipped.
    std::memset(reinterpret_cast<char*>(self) + 0x23E, 0,
                sizeof(CKeyboardState) - 0x23E);
}
