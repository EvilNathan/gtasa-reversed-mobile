#pragma once

#include "../HUD/Font.h" // canonical CFont / GxtChar (reused)

// FontFree — the 14 free functions of the original Renderer/font.cpp
// not yet reversed (ledger scope=game,
// source_file_dwarf='Renderer/font.cpp', status != reversed:
// 13 unmapped + AsciiToGxtChar wrapper-known), reimplemented in
// FontFree.cpp from the arm64 disassembly + DWARF of the locked
// target (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11,
// verified). Status: reversed, NOT verified on device. Claims are
// TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// The globals below are defined in FontFree.cpp (the original TU
// owns them) under their original unmangled symbols via asm labels
// (TERAMATI in .symtab). NOTE (integration, coordinator):
// HUD/Font.cpp currently declares `extern uint8 JMet[]`,
// `extern int32 jCount`, `extern int32 numOfPunctIndexes` and
// `extern int16 JPNIndexPunct[]` (mangled names, JMet as bytes);
// those declarations will NOT link against the definitions here
// until Font.cpp includes this header instead. tests/test_font.cpp
// likewise defines its own mangled copies. Font.cpp also declares
// GetJapaneseWidth/ReadMetFile locally with the same signatures as
// below, so no conflict there.

// jChar_st (DWARF font.cpp:113, byte_size 0x30 TERAMATI). Bytes
// 0x06..0x07 are padding. Index is never written by ReadMetFile
// (quirk, TERAMATI); who writes it is BELUM TERBUKTI.
struct jChar_st {
    int32 Index;    // 0x00
    uint16 unicode; // 0x04
    float tu1;      // 0x08
    float tv1;      // 0x0C
    float tu2;      // 0x10
    float tv2;      // 0x14
    float tu3;      // 0x18
    float tv3;      // 0x1C
    float tu4;      // 0x20
    float tv4;      // 0x24
    int32 width;    // 0x28
    int32 height;   // 0x2C
};
VALIDATE_SIZE(jChar_st, 0x30);
VALIDATE_OFFSET(jChar_st, Index, 0x0);
VALIDATE_OFFSET(jChar_st, unicode, 0x4);
VALIDATE_OFFSET(jChar_st, tu1, 0x8);
VALIDATE_OFFSET(jChar_st, tv4, 0x24);
VALIDATE_OFFSET(jChar_st, width, 0x28);
VALIDATE_OFFSET(jChar_st, height, 0x2C);

// Japanese/Russian metrics globals (DWARF font.cpp:107-130,
// addresses TERAMATI). JPNUnicodePunct/ForiegnCharFontStart carry
// .data initialisers in the original (values TERAMATI from the
// locked build); the rest are .bss.
extern int32 ForiegnCharFontStart asm("ForiegnCharFontStart"); // 0x88EB2C, init 128
extern int32 numOfPunctIndexes asm("numOfPunctIndexes");       // 0xCCC5CC
extern int16 JPNIndexPunct[9] asm("JPNIndexPunct");            // 0xCCC5D0
extern int32 FullWidthSpaceChar asm("FullWidthSpaceChar");     // 0xCCC5E4
extern jChar_st JMet[1800] asm("JMet");                        // 0xCCC5EC
extern int32 jCount asm("jCount");                             // 0xCE176C
extern uint16 JPNUnicodePunct[9] asm("JPNUnicodePunct");       // 0x88EB30

// 0x6CB4F4, size 272. DWARF int GetJIndex(uint16 C), font.cpp:144.
int32 GetJIndex(uint16 C);
// 0x6CB604, size 156. DWARF bool, font.cpp (decl in header TU).
bool containsNonAscii(GxtChar* pCharacters, int32 length);
// 0x6CB6A0, size 84. DWARF bool, font.cpp:202. No language-flag
// check inside (quirk): only numOfPunctIndexes gates the search.
bool isJapanesePunctuation(GxtChar c);
// 0x6CB6F4, size 148. DWARF bool, font.cpp:237.
bool IsPunctuation(GxtChar chr);
// 0x6CB788, size 512. DWARF float, font.cpp:259. Parameter name
// spelling "UseFullSpacePuntuation" is DWARF's (TERAMATI).
float GetJapaneseWidth(GxtChar Character, bool UseFullSpacePuntuation);
// 0x6CB988, size 744. DWARF void, font.cpp:275.
void ReadMetFile(char* filename, int32 textureSize);
// 0x6CBEF0, size 40. DWARF void. Null aStr writes nothing, not
// even the terminator (quirk, TERAMATI).
void AsciiToGxtChar(const char* aStr, GxtChar* pOutput);
// 0x6CBF18, size 64. DWARF returns GxtChar* (= Base).
GxtChar* GxtCharStrcat(GxtChar* Base, GxtChar* Tail);
// 0x6CBF58, size 40. DWARF returns GxtChar* (= Dest).
GxtChar* GxtCharStrcpy(GxtChar* Dest, const GxtChar* Src);
// 0x6CBF80, size 44. DWARF returns uint32.
uint32 GxtCharStrlen(const GxtChar* str);
// 0x6CBFAC, size 52. DWARF returns GxtChar* (= Base); Tail is
// copied at Base+place, or at Base when place <= 0 (TERAMATI).
GxtChar* GxtCharOvrStr(GxtChar* Base, GxtChar* Tail, int32 place);
// 0x6CBFE0, size 64. DWARF returns GxtChar* (= Dest); only
// 'a'..'z' are folded (TERAMATI).
GxtChar* GxtCharMakeUpperCase(GxtChar* Dest, const GxtChar* Src);
// 0x6CC020, size 48. DWARF void; in place, 'a'..'z' only.
void MakeUpperCase(char* pString);
// 0x6CC050, size 48. DWARF void; in place, 'A'..'Z' only.
void MakeLowerCase(char* pString);
