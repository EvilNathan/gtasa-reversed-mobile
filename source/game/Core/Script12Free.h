#pragma once

#include "../Scripts/RunningScript.h" // canonical CRunningScript layout
#include "Vector.h"                   // canonical CVector

// Script12Free — the 5 unmapped game functions of the original
// Control/script12.cpp (ledger source_file_dwarf=
// 'Control/script12.cpp', status != reversed, scope=game),
// reimplemented in Script12Free.cpp from the arm64
// disassembly/DWARF of the locked target (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11,
// verified on the merged_jni_libs copy; the jniLibs copy in
// samptest hashes differently and was NOT used). Status:
// reversed, NOT verified on device. Claims are TERAMATI unless
// marked INFERENSI / BELUM TERBUKTI.
//
// The 5 functions:
//   CRunningScript::ProcessCommands2200To2299  0x404AF0, 6912 B,
//     script12.cpp:210 (DWARF decl), body from line 211
//   CRunningScript::ProcessCommands2300To2399  0x4065F0, 6540 B,
//     script12.cpp:2176 decl (INFERENSI from body line 2177)
//   CRunningScript::ProcessCommands2400To2499  0x407F7C, 7772 B,
//     script12.cpp:4070 decl (INFERENSI from body line 4071)
//   IsVecIn2dAngledArea                        0x409DD8, 412 B,
//     script12.cpp:6126 (DWARF decl)
//   IsVecIn3dAngledArea                        0x409F74, 52 B,
//     script12.cpp (after 6126; exact decl line BELUM TERBUKTI)
//
// Coordinator notes:
//  - The 4 CTheScripts special-anim-group functions of
//    script12.cpp are already reversed in Scripts/TheScripts.cpp
//    and are not repeated here.
//  - _GLOBAL__sub_I_script12.cpp (0x23382C, 124 B, ledger
//    scope=library) is not defined: it is the compiler-generated
//    initializer constructing this TU's file-local const CRGBA
//    COLMISSIONMARKER/ARROW/TUBE/TORUS at 0xA00241..0xA00250
//    with ctor args (255,0,0,255), (255,255,0,255),
//    (255,0,0,100), (255,0,0,255) (TERAMATI; channel order
//    INFERENSI). Nothing in the 5 functions reads them.
//  - IsVecIn{2,3}dAngledArea also exist in Core/ScriptFree.cpp
//    (the script*.cpp free-function sweep); dedupe on
//    integration — the bodies here were re-derived from the
//    disassembly and agree with ScriptFree's.
//  - CRunningScript layout/VALIDATE_* are the canonical
//    RunningScript.h ones (size 0x130); no new struct mirroring
//    an original is introduced except the pool header view in
//    the .cpp (objects +0x00, flags +0x08, size +0x10,
//    TERAMATI at every pool walk).
//
// Handler contract (TERAMATI, all three): commandId outside the
// range returns 0xFF (-1 as int8); an in-range opcode with no
// case returns 0 without touching the PC/parameters (the
// default targets are the plain epilogue); implemented cases
// return 0 except 2208's attractor event path, which returns
// 1, and 2441, which returns 0xFF like an out-of-range id
// (2206/2277 store a -1 handle
// but still return 0). ScriptParams is the global int32 array
// at 0xA001AC; float parameters are its bit patterns unless a
// case converts an int parameter with scvtf (noted per case).
// Pool lookups come in two flavours and both are kept: checked
// (handle < 0 or generation-byte mismatch -> nullptr, which
// several cases then dereference anyway — quirk kept) and
// unchecked (objects + (handle >> 8) * stride, no validation).

// 0x409DD8. Tests whether vec's xy lies in the rectangle
// spanned by (x1,y1)->(x2,y2) extruded by `depth` along the
// direction perpendicular to that segment (angle =
// GetRadianAngleBetweenPoints(x1,y1,x2,y2) + pi/2, normalised
// to [0, 2pi]; extrusion vector (sin*depth, -cos*depth)).
// Parameter names INFERENSI. Quirks kept (TERAMATI): a
// zero-length segment/depth axis is replaced by (1, unchanged)
// instead of (1, 0); boundaries are inclusive; a NaN first
// projection enters the second test; when CTheScripts::DbgFlag
// is set the area is drawn with DrawDebugAngledSquare whether
// or not vec is inside.
bool IsVecIn2dAngledArea(CVector& vec, float x1, float y1,
                         float x2, float y2, float depth);

// 0x409F74. IsVecIn2dAngledArea plus an inclusive z range
// check between z1 and z2 (order does not matter, TERAMATI
// fminnm/fmaxnm); tail-calls the 2d test. A NaN vec.z passes
// the z check (quirk, TERAMATI fcmp lt/gt both false).
bool IsVecIn3dAngledArea(CVector& vec, float x1, float y1,
                         float z1, float x2, float y2, float z2,
                         float depth);
