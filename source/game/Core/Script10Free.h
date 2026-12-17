#pragma once

#include "../Scripts/RunningScript.h" // canonical CRunningScript layout
#include "Vector.h"                   // canonical CVector

// Script10Free — the 3 unmapped game functions of the original
// Control/script10.cpp (ledger source_file_dwarf=
// 'Control/script10.cpp', status != reversed, scope=game),
// reimplemented in Script10Free.cpp from the arm64
// disassembly/DWARF of the locked target (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11,
// verified on the merged_jni_libs copy; the jniLibs copy in
// samptest hashes differently and was NOT used). Status:
// reversed, NOT verified on device. Claims are TERAMATI unless
// marked INFERENSI / BELUM TERBUKTI.
//
// The 3 functions:
//   CorrectAspect                              0x3F891C, 288 B,
//     script10.cpp:52 (DWARF decl)
//   CRunningScript::ProcessCommands1800To1899  0x3F9F0C, 9264 B,
//     script10.cpp:989 (DWARF decl), switch at line 1240
//   CRunningScript::ProcessCommands1900To1999  0x3FC33C, 6740 B,
//     script10.cpp:4106 (DWARF decl), switch at line 4170
//
// Coordinator notes:
//  - CorrectAspect also exists in Core/ScriptFree.cpp (the
//    script*.cpp free-function sweep); dedupe on integration —
//    the body here was re-derived from the disassembly and
//    agrees with ScriptFree's. Opcode 1867 inlines it.
//  - _GLOBAL__sub_I_script10.cpp (ledger scope=library) is not
//    defined: compiler-generated initializer, as in
//    Script12Free.
//  - CRunningScript layout/VALIDATE_* are the canonical
//    RunningScript.h ones (size 0x130); the only new struct
//    mirroring an original is the pool header view in the .cpp
//    (objects +0x00, flags +0x08, size +0x10, TERAMATI at every
//    pool walk).
//
// Handler contract (TERAMATI, both): commandId outside the
// range returns 0xFF (-1 as int8); an in-range opcode with no
// case returns 0 without touching the PC/parameters (the
// default targets are the plain epilogue); implemented cases
// return 0 except 1875/1878/1879/1896/1897 and 1977, which
// return 0xFF like an out-of-range id. ScriptParams is the
// global int32 array at 0xA001AC; float parameters are its bit
// patterns unless a case converts an int parameter with scvtf
// (noted per case). Pool lookups come in two flavours and both
// are kept: checked (handle < 0 or generation-byte mismatch ->
// nullptr, which several cases then dereference anyway — quirk
// kept) and unchecked (objects + (handle >> 8) * stride, no
// validation).

// 0x3F891C. Scales a script-drawn rectangle from the 640x448
// script space to the screen, correcting x/sizeX for aspect.
// Parameter names INFERENSI. Quirks kept (TERAMATI):
// OS_ScreenGetWidth/Height are called three times and the
// first pair's results are discarded; the aspect/centering
// use the OS screen size while the scale factors use
// RsGlobal.maximumWidth/Height; the centering offset
// (width - 4*height/3) / 2 is computed in unsigned
// arithmetic, so a screen narrower than 4:3 wraps to a huge
// positive offset instead of going negative.
void CorrectAspect(float& x, float& y, float& sizeX, float& sizeY);
