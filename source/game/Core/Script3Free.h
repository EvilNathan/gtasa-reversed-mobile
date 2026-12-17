#pragma once

#include "../Scripts/RunningScript.h" // canonical CRunningScript layout
#include "Vector.h"                   // canonical CVector

// Script3Free — the 3 unmapped game functions of the original
// Control/script3.cpp (ledger source_file_dwarf=
// 'Control/script3.cpp', status != reversed, scope=game),
// reimplemented in Script3Free.cpp from the arm64
// disassembly/DWARF of the locked target (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11,
// verified on the merged_jni_libs copy; the jniLibs copy in
// samptest hashes differently and was NOT used). Status:
// reversed, NOT verified on device. Claims are TERAMATI unless
// marked INFERENSI / BELUM TERBUKTI.
//
// The 3 functions (all CRunningScript members, already declared
// in the canonical RunningScript.h; no free function of
// script3.cpp is in the ledger):
//   ProcessCommands500To599  0x40F46C, 3920 B, script3.cpp:99
//     decl, switch at line 151; handles opcodes 500..598
//   ProcessCommands600To699  0x4103BC, 1660 B, script3.cpp:2382
//     decl, switch at line 2428; handles opcodes 659..697
//   ProcessCommands700To799  0x410A38, 5352 B, script3.cpp:4316
//     decl, switch at line 4403; handles opcodes 703..798
// The handled ranges are narrower/shifted against the names
// (TERAMATI from the sub/cmp dispatch and the jump tables at
// 0x7427B0/0x74293C/0x7429D8): e.g. 599, 600..658 and 699..702
// fall to the out-of-range return.
//
// Handler contract (TERAMATI, all three): an out-of-range id or
// an in-range opcode with no case returns 0xFF (-1 as int8),
// except the explicit no-op cases 540/561/592, 676/677 and
// 741/742/755/793, which return 0 without touching the
// PC/parameters. Implemented cases return 0; several set the
// compare flag via UpdateCompareFlag. ScriptParams is the
// global int32 array at 0xA001AC; float parameters are its bit
// patterns unless a case converts an int parameter with scvtf
// (noted per case). Pool lookups come in two flavours and both
// are kept: checked (handle < 0 or generation-byte mismatch ->
// nullptr, which several cases then dereference anyway — quirk
// kept) and unchecked (objects + (handle >> 8) * stride, no
// validation). Strides TERAMATI: ped 0x9C8, vehicle 0xC68,
// object 0x220, CWorld::Players element 0x1D8,
// UsedObjectArray element 0x1C (model index at +0x18).
//
// CRunningScript layout/VALIDATE_* are the canonical
// RunningScript.h ones (size 0x130); no new struct mirroring
// an original is introduced except the pool header view in the
// .cpp (objects +0x00, flags +0x08, size +0x10, TERAMATI at
// every pool walk). Entity fields are reached by raw offset;
// meanings are noted where known and left as offsets where not
// (BELUM TERBUKTI).
