// CZone::GetTranslatedName — see Zone.h. Reimplemented from
// the arm64 disassembly (0x512058-0x512068, 16 bytes) of the
// locked libGTASA.so (SHA-256 12527bfd...c6af11). Status:
// reversed, NOT device-verified.
//
// Disassembly (TERAMATI):
//   512058: add x1, x0, #0x8        ; &this->TextLabel
//   51205c: adrp x0, 0x84c000
//   512060: ldr x0, [x0, #0x1a0]    ; GOT 0x84C1A0 -> TheText
//   512064: b 0x219730              ; PLT -> CText::Get
// Externals (TERAMATI via GOT/PLT relocations): TheText
// 0xCA0888 (R_AARCH64_GLOB_DAT at GOT 0x84C1A0) and
// CText::Get(const char*) 0x66DB9C (R_AARCH64_JUMP_SLOT at
// GOT 0x83DC48, PLT 0x219730), both reversed in Text.cpp
// and reached through the canonical Core/Text.h. No other
// calls, no vtable/typeinfo, no state of its own.
//
// Quirks retained (TERAMATI):
// - The key handed to CText::Get is the raw address of the
//   8-byte TextLabel field reinterpreted as char*, not a
//   copied/terminated string: lookup relies on the label's
//   NUL padding inside those 8 bytes. INFERENSI: a label
//   filling all 8 bytes with no NUL makes Get keep reading
//   into x1/y1/... as key bytes. BELUM TERBUKTI whether
//   any shipped zone label actually does that.
// - No null check on `this`: a null zone passes key
//   (char*)0x8 into CText::Get (and faults there, if at
//   all — BELUM TERBUKTI, not exercised on device).
// - InfoLabel (+0x00) is never read; only TextLabel (+0x08)
//   names the GXT entry. The Get result is returned
//   untouched (tail call in the original).

#include "Zone.h"

#include "Text.h" // CText, TheText (canonical)

uint16* CZone_GetTranslatedName(CZone* self) {
    return TheText.Get(reinterpret_cast<char*>(&self->TextLabel));
}
