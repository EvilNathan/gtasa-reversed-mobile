#pragma once

#include "../Core/Text.h" // canonical CText/GxtChar-as-uint16 types

// TextFree — free functions of original Text/text.cpp. All 3
// remaining unmapped ledger symbols of that file reimplemented
// in TextFree.cpp from the arm64 disassembly at
// 0x66D420..0x66D5B8 of the locked target (libGTASA.so
// SHA-256 12527bfd...c6af11, verified before starting).
// Status: reversed, NOT verified on device.
// Claims TERAMATI (ledger/DWARF/disassembly/nm) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// DWARF decl lines: GxtCharToAscii text.cpp:700 (Char*),
// GxtCharToAsciiForSaveLoad text.cpp:797 (char*), TextCopy
// text.cpp:851 (void). GxtChar is uint16 and the second
// GxtCharToAscii parameter is uint8 (mangles 't'/'h'; spelled
// as in Core/Text.h). Its name/purpose is INFERENSI: the
// disassembly advances the input pointer by that many GxtChars
// before converting, and every caller found in this repo
// passes 0. No struct is defined here, so there is no layout
// to VALIDATE; the two function-local aStr[256] buffers
// (0xCA1C02 and 0xCA1D02, nm size 0x100 each) are defined in
// TextFree.cpp under their original asm labels.
//
// NOTE (integration/dedupe, coordinator): PcSave.cpp,
// MenuManager.cpp, Font.cpp and MobileMenuImplFree.cpp carry
// local declarations of GxtCharToAscii, and
// SimpleVariablesSaveStructure.cpp a local TextCopy; these
// declarations mangle identically and can replace them.
// Core/Text.cpp already references GxtCharToAscii's aStr via
// its asm label, which TextFree.cpp now defines. Stats.cpp's
// _Z14GxtCharToAsciiPtt (uint16 second parameter) is a
// different symbol and is NOT one of these 3.

char* GxtCharToAscii(uint16* str, uint8 skip);     // 0x66D420
char* GxtCharToAsciiForSaveLoad(uint16* str);      // 0x66D528
void TextCopy(uint16* dst, const uint16* src);     // 0x66D598
