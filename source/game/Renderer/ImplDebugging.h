#pragma once

#include "../../core/Types.h"

// ImplDebugging — original RWMBR/SDK/gl2toes2/ImplDebugging.cpp.
// All 7 ledger game symbols of that TU (0x250D70..0x252A40)
// are reimplemented in ImplDebugging.cpp from the arm64
// disassembly/DWARF of the locked target (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device (verified only by Farhan after a real-device test).
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// No TU globals and no _GLOBAL__sub_I_ImplDebugging.cpp exist
// in the locked build (TERAMATI via nm), and no struct layout
// is mirrored, so there is nothing for VALIDATE_SIZE /
// VALIDATE_OFFSET to pin. Parameter names are INFERENSI (the
// DWARF subprograms carry no parameter DIEs); parameter and
// return types are TERAMATI from the mangled names and, for
// EnumString, its DWARF return type `const char *`.
//
// Quirks preserved (TERAMATI, see ImplDebugging.cpp): the five
// debug hooks below are empty in the release build (a single
// ret each, arguments ignored, nullptr included — even
// AssertFailed does not abort); PerformanceWarning is the only
// hook that still prints; EnumString knows 495 GL enum values
// (0x0000..0x8093) and returns "UNKNOWN" for everything else,
// including values with the top bit set.

// :14, 0x250D70. Empty body; arguments ignored (quirk).
void IgnoredFunction(const char* file, const char* function,
                     int line);
// :18, 0x250D74. Empty body; arguments ignored (quirk).
void UnimplementedFunction(const char* file,
                           const char* function, int line);
// :22, 0x250D78. Empty body; arguments ignored (quirk).
void TodoFunction(const char* file, const char* function,
                  int line);
// :26, 0x250D7C. Empty body; does not abort (quirk).
void AssertFailed(const char* file, const char* function,
                  int line);
// :31, 0x250D80. Empty body; arguments ignored (quirk).
void FunctionCalled(const char* file, const char* function);
// :39, 0x250D84. Tail call to printf with the format
// "%s(%d): PERF WARNING: %s\n" (.rodata 0x70EA10) and the
// three arguments forwarded unchanged.
void PerformanceWarning(const char* file, int line,
                        const char* message);
// :44, 0x250DAC. Name of a GL enum value, or "UNKNOWN" for
// any value outside the 495 known cases.
const char* EnumString(uint32 value);
