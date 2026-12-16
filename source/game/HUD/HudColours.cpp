// CHudColours reimplemented from the arm64 disassembly of the
// locked libGTASA.so (0x51FE10..0x51FF50). Status: reversed,
// NOT verified on device (that needs Farhan's real-device A/B
// test).
//
// Claims are labelled TERAMATI (read from DWARF/disassembly/
// .rodata of the locked build), INFERENSI or BELUM TERBUKTI.
// Original quirks are preserved on purpose; see per-function
// notes. CRGBA comes from Renderer/Sprite2d.h (canonical); its
// 4-byte ctor at 0x6C5998 is the tail-call target of GetRGBA/
// GetRGB in the original (TERAMATI via the PLT relocation).

#include "HudColours.h"

// 0x51FE10. The 16 default colours below are TERAMATI: the
// ctor stores two 16-byte .rodata blocks (0x7544D0, 0x7544E0)
// plus immediate byte/halfword/word stores, some overlapping
// (e.g. a 0xFFFFFFFF word at +0x13, then +0x10 and +0x17
// rewritten), which decode to exactly this table. Every alpha
// is 255. Colour meanings (red/green/...) are INFERENSI from
// the values only; no enum exists in DWARF (BELUM TERBUKTI
// names), so indices stay numeric.
CHudColours::CHudColours() {
    SetRGBAValue(0, 180, 25, 29, 255);
    SetRGBAValue(1, 54, 104, 44, 255);
    SetRGBAValue(2, 50, 60, 127, 255);
    SetRGBAValue(3, 172, 203, 241, 255);
    SetRGBAValue(4, 100, 156, 204, 255);
    SetRGBAValue(5, 255, 255, 255, 255);
    SetRGBAValue(6, 0, 0, 0, 255);
    SetRGBAValue(7, 144, 98, 16, 255);
    SetRGBAValue(8, 168, 110, 252, 255);
    SetRGBAValue(9, 150, 150, 150, 255);
    SetRGBAValue(10, 104, 15, 17, 255);
    SetRGBAValue(11, 38, 71, 31, 255);
    SetRGBAValue(12, 226, 192, 99, 255);
    SetRGBAValue(13, 74, 90, 107, 255);
    SetRGBAValue(14, 20, 25, 200, 255);
    SetRGBAValue(15, 255, 255, 0, 255);
}

// 0x51FF4C (D2, weak in the original, body is a bare ret).
// No D1 symbol exists (TERAMATI), so the dtor is defined as
// D2 only through an asm label (InteriorManager_c pattern);
// destroying a CHudColours by scope in another TU references
// the missing D1 exactly as in the original. The array
// member's CRGBA destructors are inlined empty there.
__attribute__((used)) void DestructHudColours(CHudColours* self)
    asm("_ZN11CHudColoursD2Ev");
void DestructHudColours(CHudColours*) {}

// 0x51FEB4. No bounds check (TERAMATI): index is taken mod
// 256 by the uint8 parameter and scaled by 4 unchecked.
void CHudColours::SetRGBAValue(uint8 index, uint8 r, uint8 g,
                               uint8 b, uint8 a) {
    value[index].r = r;
    value[index].g = g;
    value[index].b = b;
    value[index].a = a;
}

// 0x51FED0. Returns a copy built through CRGBA(r,g,b,a)
// (tail call in the original, TERAMATI). No bounds check.
CRGBA CHudColours::GetRGBA(uint8 index) {
    return CRGBA(value[index].r, value[index].g, value[index].b,
                 value[index].a);
}

// 0x51FF28. Like GetRGBA but the stored alpha is replaced by
// the argument (TERAMATI: value[index].a is never loaded).
CRGBA CHudColours::GetRGB(uint8 index, uint8 alpha) {
    return CRGBA(value[index].r, value[index].g, value[index].b,
                 alpha);
}

// 0x51FEF0. Quirk (TERAMATI): the stored alpha is ignored and
// each channel term is ORed with 0xFF before the three terms
// are ADDED, so the result is (r<<24)+(g<<16)+(b<<8)+765 with
// carries — the low byte is 0xFD and b (then g, then r) is
// bumped by the carry, wrapping in uint32. Preserved exactly;
// do not "fix" to a plain RGBA pack.
uint32 CHudColours::GetIntColour(uint8 index) {
    return ((static_cast<uint32>(value[index].r) << 24) | 0xFFu) +
           ((static_cast<uint32>(value[index].g) << 16) | 0xFFu) +
           ((static_cast<uint32>(value[index].b) << 8) | 0xFFu);
}
