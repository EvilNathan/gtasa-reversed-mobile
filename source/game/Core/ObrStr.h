#pragma once

#include "../../core/Types.h"

// ObrStr — original Core/obrstr.cpp (DWARF decl_file
// ../Core/obrstr.cpp), all 7 ledger functions of that TU
// reimplemented in ObrStr.cpp from the arm64
// disassembly/DWARF/relocations of the locked target
// (libGTASA.so SHA-256 12527bfd...c6af11 per docs/TARGET.md;
// see the hash note in ObrStr.cpp). Status: reversed, NOT
// verified on device. Claims are TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Layout: no struct/class in this TU. The only storage is the
// two globals below (DWARF: char[128], obrstr.cpp:9/10;
// nm: obrstr 0xBC288C size 0x80, obrstr2 0xBC290C size 0x80,
// adjacent .bss). VALIDATE_SIZE pins the array size; there is
// no member offset to pin (VALIDATE_OFFSET n/a).
extern char obrstr[128];  // 0xBC288C
extern char obrstr2[128]; // 0xBC290C
VALIDATE_SIZE(obrstr, 128);
VALIDATE_SIZE(obrstr2, 128);

// 0x4D9534 (obrstr.cpp:12, DWARF DW_INL_inlined: inlined into
// every ObrInt* below, TERAMATI). Writes the decimal form of n
// plus NUL into str; no bounds check (caller buffer assumed
// big enough). QUIRK (TERAMATI in disasm, source spelling
// INFERENSI): the digit count is computed from a 16-bit
// truncation of |n| (lsl #16 / cmp #0x90000 gate, and #0xffff
// in the count loop, sxth on the counter), while the digits
// written come from the full int. So |n| >= 32768 truncates:
// 32768 -> "8", 40000 -> "0", 70000 -> "0000" (low 16 bits
// 4464 count 4 digits), 100000 -> "0", INT_MAX -> "7",
// -32768 -> "-8", and INT_MIN -> "-(" (negation wraps, the
// single remainder is -8, -8 + '0' == '('). Kept as-is.
void IntToStr(int32 n, char* str);

// 0x4D95E8 (obrstr.cpp:44): IntToStr(a, obrstr), then
// CDebug::DebugAddText(obrstr) (tail call via PLT, reloc
// _ZN6CDebug12DebugAddTextEPKc; already reversed in
// Core/Debug.cpp, where it is a bare ret in this build).
void ObrInt(int32 a);

// 0x4D96B4 (obrstr.cpp:51), 0x4D9894 (:60), 0x4D9B4C (:73),
// 0x4D9EE0 (:89), 0x4DA348 (:106): IntToStr(first, obrstr);
// for each further value: strcat(obrstr, "  ") — exactly two
// spaces, TERAMATI (strlen@LIBC + strh 0x2020 + NUL, the
// inlined strcat of a literal) — IntToStr(value, obrstr2),
// strcat(obrstr, obrstr2) (strcat@LIBC via PLT). Finally
// CDebug::DebugAddText(obrstr). No bounds check against the
// 128-byte obrstr (max real output is far below it).
// Parameter names are INFERENSI (DWARF carries none here).
void ObrInt2(int32 a, int32 b);
void ObrInt3(int32 a, int32 b, int32 c);
void ObrInt4(int32 a, int32 b, int32 c, int32 d);
void ObrInt5(int32 a, int32 b, int32 c, int32 d, int32 e);
void ObrInt6(int32 a, int32 b, int32 c, int32 d, int32 e, int32 f);
