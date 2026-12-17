#pragma once

#include "../Scripts/RunningScript.h" // canonical CRunningScript layout
#include "Vector.h"                   // canonical CVector

// Script2Free — the 2 unmapped game functions of the original
// Control/script2.cpp (ledger source_file_dwarf=
// 'Control/script2.cpp', status != reversed, scope=game),
// reimplemented in Script2Free.cpp from the arm64
// disassembly/DWARF of the locked target (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11,
// verified on the merged_jni_libs copy; the jniLibs copy in
// samptest hashes differently and was NOT used). Status:
// reversed, NOT verified on device. Claims are TERAMATI unless
// marked INFERENSI / BELUM TERBUKTI.
//
// The 2 functions (both CRunningScript members, already declared
// in the canonical RunningScript.h; no free function of
// script2.cpp is in the ledger):
//   ProcessCommands300To399  0x40D7C0, 4088 B, script2.cpp:90
//     decl; dispatch sub/cmp + jump table 0x7424AC covers
//     opcodes 311..399 only (300..310 fall to the out-of-range
//     return), implemented cases listed in the .cpp
//   ProcessCommands400To499  0x40E7B8, 3252 B, script2.cpp:2846
//     decl; dispatch + jump table 0x742610 covers 400..499
//
// Handler contract (TERAMATI, both): an out-of-range id or an
// in-range opcode with no case returns 0xFF (-1 as int8), except
// the explicit no-op cases 354/358/385/393 in the 300 handler,
// which return 0 without touching the PC/parameters (the 400
// handler has no no-op case). Implemented cases return 0;
// several set the compare flag via UpdateCompareFlag.
// ScriptParams is the global int32 array at 0xA001AC; float
// parameters are its bit patterns unless a case converts an int
// parameter with scvtf (388/389, noted per case). Pool lookups
// come in two flavours and both are kept: checked (handle < 0
// or generation-byte mismatch -> nullptr, which several cases
// then dereference anyway — quirk kept) and unchecked
// (objects + (handle >> 8) * stride, no validation). Strides
// TERAMATI: ped 0x9C8, vehicle 0xC68, object 0x220,
// CWorld::Players element 0x1D8, CarGeneratorArray element
// 0x20. Discarded-result calls are kept as calls (340
// IsPlayer, 353/359/390/391/392/394 GetActualBlipArrayIndex).
//
// CRunningScript layout/VALIDATE_* are the canonical
// RunningScript.h ones (size 0x130); no new struct mirroring
// an original is introduced except the pool header view in the
// .cpp (objects +0x00, flags +0x08, size +0x10, TERAMATI at
// every pool walk). Entity fields are reached by raw offset;
// meanings are noted where known and left as offsets where not
// (BELUM TERBUKTI).
