// TextFree — free functions of original Text/text.cpp.
// Reversed from the arm64 disassembly of the locked target;
// NOT verified on device.
//
// Quirks preserved (TERAMATI):
// - Both converters return their own static aStr[256] (two
//   distinct buffers, 0xCA1C02 / 0xCA1D02), so a later call to
//   the same function overwrites the previous result. A null
//   or empty input yields "".
// - GxtCharToAscii first advances str by `skip` GxtChars
//   (before the null check, so null with skip != 0 dereferences
//   a near-null pointer exactly like the original). It copies
//   at most 255 chars and always NUL-terminates inside aStr.
//   Mapping, by unsigned GxtChar value: <0x80 identity;
//   0x80-0x83 +0x40; 0x84-0x8D +0x42; 0x8E-0x91 +0x44;
//   0x92-0x95 +0x47; 0x96-0x9A +0x49; 0x9B-0xA4 +0x4B;
//   0xA5-0xA8 +0x4D; 0xA9-0xCC +0x50 (truncated to a byte, so
//   0xB0 becomes an embedded NUL and 0xB1-0xCC become
//   0x01-0x1C); 0xCD/0xCE/0xCF become 0xD1/0xF1/0xBF (bytes of
//   0x00BFF1D1); everything else (0xD0 and up) becomes '#'.
// - GxtCharToAsciiForSaveLoad does no accent mapping: '*',
//   '/', '?' and every value >= 0x7F become a space, all other
//   values (including control chars below 0x20 and '~') are
//   truncated to a byte as-is. It copies at most 256 chars —
//   one more than GxtCharToAscii — so a 256+ char input writes
//   its terminating NUL one byte past aStr[256], exactly like
//   the original (0x66D568 cmp #0xFF, terminator at index 256).
// - TextCopy copies up to and including the terminating zero,
//   with no null check on either pointer and no length limit.
#include "TextFree.h"

namespace {

// Function-local statics of the original, asm-labelled with
// the original mangling but global binding (repo convention,
// cf. CloudSavesFree.cpp). Distinct C++ names: both were
// called aStr in the original.
char gxtAsciiStr[256] asm("_ZZ14GxtCharToAsciiPthE4aStr");
char gxtSaveLoadStr[256]
    asm("_ZZ25GxtCharToAsciiForSaveLoadPtE4aStr");

} // namespace

// 0x66D420, text.cpp:700
char* GxtCharToAscii(uint16* str, uint8 skip) {
    if (skip)
        str += skip;
    int32 i = 0;
    if (str) {
        for (;; i++) {
            uint16 c = str[i];
            if (!c)
                break;
            uint32 mapped;
            if (c < 0x80)
                mapped = c;
            else if (c <= 0x83)
                mapped = c + 0x40;
            else if (c <= 0x8D)
                mapped = c + 0x42;
            else if (c <= 0x91)
                mapped = c + 0x44;
            else if (c <= 0x95)
                mapped = c + 0x47;
            else if (c <= 0x9A)
                mapped = c + 0x49;
            else if (c <= 0xA4)
                mapped = c + 0x4B;
            else if (c <= 0xA8)
                mapped = c + 0x4D;
            else if (c <= 0xCC)
                mapped = c + 0x50;
            else if (c <= 0xCF)
                mapped = 0x00BFF1D1u >> ((c - 0xCD) * 8);
            else
                mapped = '#';
            gxtAsciiStr[i] = static_cast<char>(mapped);
            if (i == 254) {
                i = 255;
                break;
            }
        }
    }
    gxtAsciiStr[i] = '\0';
    return gxtAsciiStr;
}

// 0x66D528, text.cpp:797
char* GxtCharToAsciiForSaveLoad(uint16* str) {
    int32 i = 0;
    if (str) {
        for (;; i++) {
            uint16 c = str[i];
            if (!c)
                break;
            gxtSaveLoadStr[i] =
                (c == '*' || c == '/' || c == '?' || c >= 0x7F)
                    ? ' '
                    : static_cast<char>(c);
            if (i == 255) {
                i = 256;
                break;
            }
        }
    }
    gxtSaveLoadStr[i] = '\0'; // index 256 on long input (quirk)
    return gxtSaveLoadStr;
}

// 0x66D598, text.cpp:851
void TextCopy(uint16* dst, const uint16* src) {
    while (*src)
        *dst++ = *src++;
    *dst = 0;
}
