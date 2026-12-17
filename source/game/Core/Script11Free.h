#pragma once

#include "../Scripts/RunningScript.h" // canonical CRunningScript layout
#include "Vector.h"                   // canonical CVector

// Script11Free — the 2 unmapped game functions of the original
// Control/script11.cpp (ledger source_file_dwarf=
// 'Control/script11.cpp', status != reversed, scope=game),
// reimplemented in Script11Free.cpp from the arm64
// disassembly/DWARF of the locked target (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11,
// verified on the merged_jni_libs copy; the jniLibs copy in
// samptest hashes differently and was NOT used). Status:
// reversed, NOT verified on device. Claims are TERAMATI unless
// marked INFERENSI / BELUM TERBUKTI.
//
// The 2 functions (the rest of script11.cpp is already
// reversed in Scripts/RunningScript.cpp, TheScripts.cpp,
// ScriptResourceManager.cpp and StreamedScripts.cpp):
//   CRunningScript::ProcessCommands2000To2099  0x3FFDFC,
//     8136 B, script11.cpp:872 (DWARF decl), switch at :950,
//     jump table 0x7418C0
//   CRunningScript::ProcessCommands2100To2199  0x401DC4,
//     6784 B, script11.cpp:3384 (DWARF decl), switch at
//     :3498, jump table 0x741A68
//
// Coordinator notes:
//  - _GLOBAL__sub_I_script11.cpp (ledger scope=library) is
//    not defined: compiler-generated initializer, as in
//    Script10Free/Script12Free.
//  - CRunningScript layout/VALIDATE_* are the canonical
//    RunningScript.h ones (size 0x130); the only new structs
//    mirroring originals are the pool header view, RwV3d,
//    CVector2D and CBoundBox in the .cpp, each VALIDATE-d.
//  - The 2100 handler contains an out-of-line veneer at
//    0x403848 (ldr x10,[x10]; b back) for opcode 2108's pool
//    dereference; it is part of the same case, not a third
//    function.
//
// Handler contract (TERAMATI, both): commandId outside the
// range returns 0xFF (-1 as int8); an in-range opcode with
// no case returns 0 without touching the PC/parameters (the
// default targets are the plain epilogues); implemented
// cases return 0 except 2008/2009/2050/2091..2095 and
// 2132/2149, which return 0xFF like an out-of-range id.
// ScriptParams is the global int32 array; float parameters
// are its bit patterns unless a case converts an int
// parameter with scvtf (noted per case). Pool lookups come
// in two flavours and both are kept: checked (handle < 0 or
// generation-byte mismatch -> nullptr, which several cases
// then dereference anyway — quirk kept) and unchecked
// (objects + (handle >> 8) * stride, no validation).
