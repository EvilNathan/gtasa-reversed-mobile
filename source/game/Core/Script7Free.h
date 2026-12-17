#pragma once

#include "../Scripts/RunningScript.h" // canonical CRunningScript
#include "Vector.h"                   // canonical CVector

// Script7Free — the 2 unmapped game functions of the original
// Control/script7.cpp (ledger source_file_dwarf=
// 'Control/script7.cpp', status != reversed, scope=game),
// reimplemented in Script7Free.cpp from the arm64
// disassembly/DWARF line info of the locked target
// (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11,
// verified on the merged_jni_libs copy; the jniLibs copy in
// samptest hashes differently and was NOT used). Status:
// reversed, NOT verified on device. Claims are TERAMATI unless
// marked INFERENSI / BELUM TERBUKTI.
//
// The 2 functions (both declared in the canonical
// RunningScript.h; no free function is added here):
//   CRunningScript::ProcessCommands1200To1299  0x41CCD0,
//     5620 B, script7.cpp:43 (DWARF decl), switch at line 254,
//     jump table 0x743324
//   CRunningScript::ProcessCommands1300To1399  0x41E2C4,
//     4820 B, script7.cpp:2364 (DWARF decl), switch at line
//     2590, jump table 0x7434B4
//
// Coordinator notes:
//  - _GLOBAL__sub_I_script7.cpp (0x233A1C, 124 B, ledger
//    scope=library) is not defined: compiler-generated
//    initializer, as in Script6Free/Script10Free. Nothing in
//    the 2 functions depends on file-local statics beyond the
//    two CNodeAddress locals the 1200 handler presets to
//    first-half -1 at entry (pathfind.h:124, TERAMATI).
//  - CRunningScript layout/VALIDATE_* are the canonical
//    RunningScript.h ones (size 0x130); the only new structs
//    mirroring originals are the pool header view and the
//    4-byte CNodeAddress in the .cpp (objects +0x00, flags
//    +0x08, size +0x10, TERAMATI at the pool walks).
//
// Handler contract (TERAMATI, both): implemented cases return
// 0. 1200To1299 dispatches exactly 1200..1299; anything else
// returns 0xFF (-1 as int8). 1300To1399 dispatches only
// 1301..1397 (dispatch subtracts 1301, compares 96), so 1300
// and 1398+ also return 0xFF. In-range opcodes with no case
// split two ways (jump tables above): some return 0 untouched,
// the rest return 0xFF untouched (listed per handler in the
// .cpp). ScriptParams is the global int32 array; float
// parameters are its bit patterns unless a case converts an
// int parameter (noted per case). Pool lookups come in two
// flavours and both are kept: checked (handle < 0 or
// generation-byte mismatch -> nullptr, which several cases
// then dereference anyway — quirk kept) and unchecked
// (objects + (handle >> 8) * stride, no validation).
