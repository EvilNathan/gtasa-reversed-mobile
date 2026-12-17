#pragma once

#include "../Scripts/RunningScript.h" // canonical CRunningScript layout
#include "Vector.h"                   // canonical CVector

// Script13Free — the 2 unmapped game functions of the original
// Control/script13.cpp (ledger source_file_dwarf=
// 'Control/script13.cpp', status != reversed, scope=game),
// reimplemented in Script13Free.cpp from the arm64
// disassembly/DWARF of the locked target (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11,
// verified on the merged_jni_libs copy; the jniLibs copy in
// samptest hashes differently and was NOT used). Status:
// reversed, NOT verified on device. Claims are TERAMATI unless
// marked INFERENSI / BELUM TERBUKTI.
//
// The 2 functions (declared in the canonical RunningScript.h):
//   CRunningScript::ProcessCommands2500To2599  0x409FA8, 7628 B,
//     script13.cpp:53 (DWARF decl/body), switch at line 65,
//     ends line 1823
//   CRunningScript::ProcessCommands2600To2699  0x40BD74, 6732 B,
//     script13.cpp:1826 (DWARF decl/body), switch at line 1847,
//     ends line 3573
//
// Coordinator notes:
//  - _GLOBAL__sub_I_script13.cpp (0x2338A8, 124 B, ledger
//    scope=library) is not defined: compiler-generated TU
//    initializer; nothing in the 2 functions depends on it
//    beyond the function-local statics below, which are
//    zero-initialised in .bss (TERAMATI symbols
//    _ZZN14CRunningScript25ProcessCommands2600To2699EiE11nDebugInt32
//    at 0xA0026C and ...E18currentMissionSlot at 0xA00270;
//    reproduced as same-named function-local statics so the
//    mangling matches).
//  - CRunningScript layout/VALIDATE_* are the canonical
//    RunningScript.h ones (size 0x130); no new struct mirroring
//    an original is introduced except the pool header view in
//    the .cpp (objects +0x00, flags +0x08, size +0x10,
//    TERAMATI at every pool walk).
//
// Handler contract (TERAMATI, both): commandId outside the
// range returns 0xFF (-1 as int8); an in-range opcode with no
// case returns 0 without touching the PC/parameters (default
// targets are the plain epilogue: 2502, 2515, 2524, 2538,
// 2547, 2553, 2560, 2564, 2565, 2573 and 2612, 2616, 2626);
// implemented cases return 0 except 2509, 2510 and 2527, which
// return 0xFF like an out-of-range id. QUIRK: the
// 2600 handler's range check is commandId-2600 <= 104
// (cmp #0x68), so it also implements 2700..2704; the
// 2500 handler's is exact (<= 99). ScriptParams is the global
// int32 array at 0xA001AC; float parameters are its bit
// patterns unless a case converts an int parameter with scvtf
// (noted per case). Pool lookups come in two flavours and
// both are kept: checked (handle < 0 or generation-byte
// mismatch -> nullptr, which several cases then dereference
// anyway — quirk kept) and unchecked (objects +
// (handle >> 8) * stride, no validation).
