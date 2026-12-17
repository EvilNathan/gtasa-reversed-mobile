#pragma once

#include "../Scripts/RunningScript.h" // canonical CRunningScript layout
#include "Vector.h"                   // canonical CVector

// Script0Free — the 3 unmapped game functions of the original
// Control/script.cpp (ledger source_file_dwarf=
// 'Control/script.cpp', status != reversed, scope=game),
// reimplemented in Script0Free.cpp from the arm64
// disassembly/DWARF of the locked target (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11,
// verified on the merged_jni_libs copy in samptest build
// intermediates; the jniLibs copy hashes differently and was
// NOT used). Status: reversed, NOT verified on device. Claims
// are TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// The 3 functions (all CRunningScript members, already declared
// in the canonical RunningScript.h):
//   ProcessCommands0To99    0x3F44C8, 2500 B, script.cpp:4864
//     decl; dispatch cmp 0x63 + jump table 0x74101C covers
//     opcodes 0..99; implemented: 0..60, 66..70, 77..83,
//     88..99 (61..65, 71..76, 84..87 return 0xFF; 0 is a
//     no-op returning 0)
//   ProcessCommands100To199 0x3F4E8C, 5228 B, script.cpp:6186
//     decl; dispatch sub 100/cmp 0x60 + jump table 0x7411AC
//     covers 100..196 only (197..199 out of range);
//     implemented: 100..155, 160, 161, 163..171, 173..177,
//     186..188, 190..196 (195/196 no-ops returning 0; the
//     rest return 0xFF)
//   ProcessCommands200To299 0x3F62F8, 4032 B, script.cpp:7821
//     decl; dispatch sub 214/cmp 0x53 + jump table 0x741350
//     covers 214..297 only (200..213, 298, 299 out of range);
//     implemented: 214..217, 219, 221, 223, 225, 226,
//     236..244, 254..274, 276, 279..281, 290, 297 (268 no-op
//     returning 0; the rest return 0xFF)
//
// Handler contract (TERAMATI, all three): an out-of-range id
// or an in-range opcode with no case returns 0xFF (-1 as
// int8); implemented cases return 0 except 1 (wait, returns 1
// unless the parameter is 1234) and 78 (end script, returns
// 1). ScriptParams is the global int32 array; float
// parameters are its bit patterns unless a case converts
// (141..147, 152, noted per case). Pool lookups come in two
// flavours and both are kept: checked (handle < 0 or
// generation-byte mismatch -> nullptr, which several cases
// then dereference anyway — quirk kept) and unchecked
// (objects + (handle >> 8) * stride, no validation). Strides
// TERAMATI: ped 0x9C8, vehicle 0xC68, object 0x220,
// CWorld::Players element 0x1D8. The mission-cleanup list
// add/remove walks are inlined in the original (75 entries of
// {uint8 type, int32 handle}, count byte at +0x258) and are
// kept inline here; the remove walk also clears entity flag
// bit 18 and re-adds to the moving list when bit 2 is clear.
//
// CRunningScript layout/VALIDATE_* are the canonical
// RunningScript.h ones (size 0x130); no new struct mirroring
// an original is introduced except the pool/cleanup views in
// the .cpp. Entity fields are reached by raw offset; meanings
// are noted where known and left as offsets where not
// (BELUM TERBUKTI).
