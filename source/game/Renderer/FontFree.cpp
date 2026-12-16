// FontFree reimplementation from the arm64 disassembly + DWARF of
// the locked libGTASA.so (SHA-256 12527bfd...). Status: reversed,
// NOT verified on device. Quirks of the original are kept as-is
// and marked "quirk"; uncertain claims are labelled INFERENSI /
// BELUM TERBUKTI.

#include "FontFree.h"

#include "../Core/FileMgr.h" // CFileMgr (reversed)

#include <cstdio>
#include <cstring>

// printingCredits (0xC43668, 1 byte TERAMATI; declared the same way
// in Renderer/Credits.cpp). Its DWARF type/owner TU is BELUM
// TERBUKTI; only the byte read in GetJapaneseWidth is TERAMATI.
extern uint8 printingCredits asm("printingCredits");

// ---- globals owned by this TU (original addresses in FontFree.h) --
int32 ForiegnCharFontStart asm("ForiegnCharFontStart") = 128;
int32 numOfPunctIndexes asm("numOfPunctIndexes");
int16 JPNIndexPunct[9] asm("JPNIndexPunct");
int32 FullWidthSpaceChar asm("FullWidthSpaceChar");
jChar_st JMet[1800] asm("JMet");
int32 jCount asm("jCount");
// .data initialiser TERAMATI from the locked build (note the
// duplicate 0x3002, kept as-is).
uint16 JPNUnicodePunct[9] asm("JPNUnicodePunct") = {
    0x3002, 0x0141, 0x3001, 0x3002, 0x30FB,
    0x300D, 0x003A, 0x003F, 0x0029,
};

namespace {

bool SpecialLanguage() {
    return (CFont::UsingJapaneseLanguage |
            CFont::UsingRussianLanguage |
            CFont::UsingKoreanLanguage) != 0;
}

// Shared tail of GetJIndex (TERAMATI): signed compare against
// jCount + 0x20, else the fixed index 0x20.
int32 IndexBelowCount(uint16 C) {
    return jCount + 0x20 > C ? C - 0x20 : 0x20;
}

} // namespace

int32 GetJIndex(uint16 C) {
    if (SpecialLanguage()) {
        // C in [0x80B4, 0x80B6] (TERAMATI unsigned wrap check).
        if (static_cast<uint16>(C + 0x7F4C) <= 2)
            return C + jCount - 0x80B7;
        if (C & 0x8000)
            return C & 0x7FFF;
        return IndexBelowCount(C);
    }
    // Dead in the original too (quirk, TERAMATI): reaching here
    // means all three language bytes were 0, Russian included, yet
    // the branch is still emitted. Kept for fidelity.
    if (CFont::UsingRussianLanguage)
        return IndexBelowCount(C);
    for (int32 i = 0; i < jCount; i++)
        if (JMet[i].unicode == C)
            return i;
    return 0x1F;
}

bool containsNonAscii(GxtChar* pCharacters, int32 length) {
    if (CFont::UsingJapaneseLanguage)
        return true;
    if (CFont::UsingRussianLanguage || CFont::UsingKoreanLanguage)
        return false;
    // Bound check runs before the character check each iteration,
    // and length == -1 disables it (TERAMATI); any other negative
    // length fails the bound at i == 0 (quirk).
    for (int64 i = 0; pCharacters[i]; i++) {
        if (length != -1 && static_cast<int32>(i) >= length)
            return false;
        if (pCharacters[i] > 0x7F)
            return true;
    }
    return false;
}

bool isJapanesePunctuation(GxtChar c) {
    // Entries are sign-extended, c zero-extended (TERAMATI), so an
    // entry >= 0x8000 can never match (quirk).
    for (int32 i = 0; i < numOfPunctIndexes; i++)
        if (JPNIndexPunct[i] == c)
            return true;
    return false;
}

bool IsPunctuation(GxtChar chr) {
    // Bitmask over (chr - 0x21), TERAMATI: ! $ , . / : ? backslash.
    // (HUD/Font.cpp's local IsPunctChar lists 0x4C instead of
    // 0x5C; the disassembly mask bit 59 is 0x5C.)
    const uint16 d = static_cast<uint16>(chr - 0x21);
    if (d <= 0x3C &&
        ((0x0800000042006809ULL >> d) & 1ULL) != 0)
        return true;
    if (!CFont::UsingJapaneseLanguage)
        return false;
    return isJapanesePunctuation(static_cast<GxtChar>(chr - 0x20));
}

float GetJapaneseWidth(GxtChar Character, bool UseFullSpacePuntuation) {
    const int32 Index = GetJIndex(Character); // inlined in original
    if (Character == 0x20)
        return 15.0f;
    if (Character - 0x20 == FullWidthSpaceChar)
        return 15.0f;
    if (UseFullSpacePuntuation) {
        // Two masks over (Character - 0x21), TERAMATI: the first
        // set (! , / ? backslash) gets the full 20.0f, the second
        // ($ . :) skips straight to the metric width; anything
        // else falls through to the Japanese punctuation check.
        const uint16 d = static_cast<uint16>(Character - 0x21);
        bool metricWidth = false;
        if (d <= 0x3B) {
            if (((0x0800000040004801ULL >> d) & 1ULL) != 0)
                return 20.0f;
            metricWidth = ((0x02002008ULL >> d) & 1ULL) != 0;
        }
        if (!metricWidth && CFont::UsingJapaneseLanguage &&
            isJapanesePunctuation(
                static_cast<GxtChar>(Character - 0x20)))
            return 20.0f;
    }
    // Index is used unchecked (quirk, TERAMATI): e.g. a high-bit
    // character under a special language reads far past JMet.
    float width = static_cast<float>(JMet[Index].width);
    if (printingCredits && CFont::UsingRussianLanguage &&
        Character < 0x80)
        width *= 1.5f;
    return width;
}

void ReadMetFile(char* filename, int32 textureSize) {
    char jStr[200]; // DWARF char[200]
    // u_native handle (unsigned long long, mangling 'y' TERAMATI).
    const unsigned long long fd = CFileMgr::OpenFile(filename, "r");
    ForiegnCharFontStart = 0;
    numOfPunctIndexes = 0;
    FullWidthSpaceChar = 0;
    bool doIt = false;
    int32 index = 0;
    while (CFileMgr::ReadLine(fd, jStr, 200)) {
        if (!doIt) {
            // Header lines are skipped; the line that flips doIt
            // on is itself consumed unparsed (quirk, TERAMATI).
            // Source form of the last test is INFERENSI; the
            // boolean result is TERAMATI.
            if (std::strncmp(jStr, "METRICS1", 8) == 0)
                continue;
            if (std::strncmp(jStr, "JapaneseFont", 12) == 0)
                continue;
            doIt = std::strncmp(jStr, "RussianFont", 11) != 0 &&
                   jStr[0] == '5';
            continue;
        }
        // A short line ends the whole read (quirk, TERAMATI).
        if (std::strlen(jStr) < 10)
            break;
        int32 jmetval, x1, y1, x2, y2;
        std::sscanf(jStr, "%d %d %d %d %d", &jmetval, &x1, &y1, &x2,
                    &y2);
        jChar_st& entry = JMet[index];
        entry.unicode = static_cast<uint16>(jmetval);
        const float size = static_cast<float>(textureSize);
        entry.tu1 = x1 / size;
        entry.tv1 = y1 / size;
        entry.tu2 = x2 / size;
        entry.tv2 = y1 / size;
        entry.tu3 = x1 / size;
        entry.tv3 = y2 / size;
        entry.tu4 = x2 / size;
        entry.tv4 = y2 / size;
        entry.width = x2 - x1;
        entry.height = y2 - y1;
        // entry.Index is never written here (quirk, TERAMATI).
        if (CFont::UsingJapaneseLanguage) {
            for (int32 i = 0; i < 9; i++) {
                if (JPNUnicodePunct[i] ==
                    static_cast<uint16>(jmetval)) {
                    JPNIndexPunct[numOfPunctIndexes++] =
                        static_cast<int16>(index);
                    break;
                }
            }
        }
        if (static_cast<uint16>(jmetval) == 0x3000)
            FullWidthSpaceChar = index;
        if (ForiegnCharFontStart <= 0 &&
            static_cast<uint16>(jmetval) >= 0x80)
            ForiegnCharFontStart = index;
        index++;
        if (index > 1799) // JMet capacity (TERAMATI cap 1800)
            break;
    }
    jCount = index;
    CFileMgr::CloseFile(fd);
}

void AsciiToGxtChar(const char* aStr, GxtChar* pOutput) {
    if (!aStr)
        return; // not even the terminator is written (quirk)
    while (*aStr)
        *pOutput++ = static_cast<uint8>(*aStr++);
    *pOutput = 0;
}

GxtChar* GxtCharStrcat(GxtChar* Base, GxtChar* Tail) {
    GxtChar* ptr = Base;
    while (*ptr)
        ptr++;
    while (*Tail)
        *ptr++ = *Tail++;
    *ptr = 0;
    return Base;
}

GxtChar* GxtCharStrcpy(GxtChar* Dest, const GxtChar* Src) {
    GxtChar* dest = Dest;
    while (*Src)
        *dest++ = *Src++;
    *dest = 0;
    return Dest;
}

uint32 GxtCharStrlen(const GxtChar* str) {
    uint32 i = 0;
    while (str[i])
        i++;
    return i;
}

GxtChar* GxtCharOvrStr(GxtChar* Base, GxtChar* Tail, int32 place) {
    GxtChar* ptr = place > 0 ? Base + place : Base;
    while (*Tail)
        *ptr++ = *Tail++;
    *ptr = 0;
    return Base;
}

GxtChar* GxtCharMakeUpperCase(GxtChar* Dest, const GxtChar* Src) {
    GxtChar* dest = Dest;
    while (*Src) {
        GxtChar c = *Src++;
        if (static_cast<uint16>(c - 0x61) < 0x1A)
            c = static_cast<GxtChar>(c - 0x20);
        *dest++ = c;
    }
    *dest = 0;
    return Dest;
}

void MakeUpperCase(char* pString) {
    while (*pString) {
        const uint8 c = static_cast<uint8>(*pString);
        if (static_cast<uint8>(c - 0x61) <= 0x19)
            *pString = static_cast<char>(c - 0x20);
        pString++;
    }
}

void MakeLowerCase(char* pString) {
    while (*pString) {
        const uint8 c = static_cast<uint8>(*pString);
        if (static_cast<uint8>(c - 0x41) <= 0x19)
            *pString = static_cast<char>(c + 0x20);
        pString++;
    }
}
