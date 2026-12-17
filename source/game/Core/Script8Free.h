#pragma once

#include "../Scripts/RunningScript.h" // canonical CRunningScript
#include "Vector.h"                   // canonical CVector

// Script8Free — the 2 unmapped game functions of the original
// Control/script8.cpp (ledger source_file_dwarf=
// 'Control/script8.cpp', status != reversed, scope=game),
// reimplemented in Script8Free.cpp from the arm64
// disassembly/DWARF of the locked target (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11,
// verified on the merged_jni_libs copy; the jniLibs copy in
// samptest hashes differently and was NOT used). Status:
// reversed, NOT verified on device. Claims are TERAMATI unless
// marked INFERENSI / BELUM TERBUKTI.
//
// The 2 functions (both declared in RunningScript.h):
//   CRunningScript::ProcessCommands1400To1499  0x41F598,
//     8416 B, script8.cpp:73 (DWARF decl), switch at line 291
//   CRunningScript::ProcessCommands1500To1599  0x421678,
//     8404 B, script8.cpp:4015 (DWARF decl), switch at 4233
//
// Coordinator notes:
//  - _GLOBAL__sub_I_script8.cpp (0x233A98, 124 B, ledger
//    scope=library) is not defined: it is the compiler-generated
//    initializer constructing this TU's file-local const CRGBA
//    COLMISSIONMARKER/ARROW/TUBE/TORUS at 0xA00830..0xA0083F
//    with ctor args (255,0,0,255), (255,255,0,255),
//    (255,0,0,100), (255,0,0,255) (TERAMATI; channel order
//    INFERENSI, same as Script6Free). Nothing in the 2
//    functions reads them.
//  - CRunningScript layout/VALIDATE_* are the canonical
//    RunningScript.h ones (size 0x130); no new struct mirroring
//    an original is introduced except the pool header view in
//    the .cpp (objects +0x00, flags +0x08, TERAMATI at every
//    pool walk; the size field at +0x10 is not read here).
//
// Handler contract (TERAMATI, both): implemented cases return
// 0. The 1400 handler's dispatch subtracts 1403, so 1400-1402
// (and 1500+) return 0xFF (-1 as int8) like any out-of-range
// id; in-range opcodes with no case split two ways (jump table
// at 0x7438A0): 1404/1408/1412/1414/1417/1419/1423/1424/1427/
// 1432/1433/1451/1452/1455/1460 return 0xFF untouched, the
// rest return 0 untouched. The 1500 handler covers 1500-1593
// (1594+ return 0xFF); its no-case opcodes all return 0
// untouched (jump table at 0x743A24), and 1526-1537 delegate
// to CharInAngledAreaCheckCommand(commandId). ScriptParams is
// the global int32 array; float parameters are its bit
// patterns unless a case converts an int parameter with scvtf
// (noted per case). Pool lookups come in two flavours and both
// are kept: checked (handle < 0 or generation-byte mismatch ->
// nullptr, which several cases then dereference anyway — quirk
// kept) and unchecked (objects + (handle >> 8) * stride, no
// validation).
