#pragma once

#include "../Maths/Quaternion.h" // canonical RwV3d (0x0C)

// RwBBoxFree — original RWMBR/SDK/src/babbox.cpp (babbox.h).
// All 4 ledger symbols of that TU (0x26B2C8..0x26B4AC) are
// reimplemented in RwBBoxFree.cpp from the arm64 disassembly
// + DWARF of the locked target (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4ed
// c6af11, verified on the merged_jni_libs arm64 copy; the
// jniLibs copy no longer matches that hash). Status: reversed,
// NOT yet verified on device (verified only by Farhan after a
// real-device test). Claims are TERAMATI (ledger/DWARF/
// disassembly/nm of the locked build) unless marked INFERENSI
// / BELUM TERBUKTI.
//
// This header is the canonical RwBBox definition (babbox.h,
// size 0x18, DWARF via Renderer/RwWorldObj.h; member offsets
// TERAMATI from the disassembly below: sup +0x00, inf +0x0C).
// RwWorldObj.h carries an identical copy and several headers
// carry their own `using RwBool = int32;` — do not include two
// definitions in one TU; dedupe at integration. Return types
// are DWARF (RwBBox* / RwBool); Renderer/RwCamera.cpp declares
// RwBBoxCalculate as returning void (same mangling) — replace
// with this header at integration. tests/collision_stubs.cpp
// weak-stubs Calculate/Initialize/AddPoint; the strong
// definitions here win. ContainsPoint has no stub.
//
// Quirks preserved (TERAMATI, details in RwBBoxFree.cpp):
// - RwBBoxCalculate reads verts[0] unconditionally, then adds
//   verts[1..numVerts-1]. numVerts == 1 returns after the
//   initialize. numVerts <= 0 does NOT return: the countdown
//   (1 - numVerts, incremented to wrap) keeps adding points
//   out of bounds for (numVerts - 1) mod 2^32 iterations.
// - NaN asymmetry from the branch conditions: inf only moves
//   when inf > point (ordered), so a NaN point or NaN inf
//   leaves inf untouched; sup moves whenever !(sup >= point),
//   so a NaN point overwrites sup with NaN and a NaN sup is
//   overwritten by the point. RwBBoxContainsPoint mirrors it:
//   a NaN inf (or NaN point vs inf) passes the inf checks,
//   but any NaN reaching a sup check returns 0.
// - No null checks anywhere; every pointer is dereferenced
//   unchecked, and Calculate/Initialize/AddPoint return their
//   bbox argument verbatim.
//
// BELUM TERBUKTI: exact DWARF parameter names (spelled
// bbox/verts/numVerts/point here, INFERENSI).

using RwBool = int32; // RenderWare boolean

// RwBBox (babbox.h, size 0x18, DWARF).
struct RwBBox {
    RwV3d sup; // 0x00
    RwV3d inf; // 0x0C
};
VALIDATE_SIZE(RwBBox, 0x18);
VALIDATE_OFFSET(RwBBox, sup, 0x00);
VALIDATE_OFFSET(RwBBox, inf, 0x0C);

// ---- babbox.cpp API (addresses/decl lines TERAMATI) ------------
// Initialize from verts[0], then AddPoint verts[1..numVerts-1];
// returns bbox. numVerts <= 0 loops out of bounds (see above).
RwBBox* RwBBoxCalculate(RwBBox* bbox, const RwV3d* verts,
                        int32 numVerts); // 0x26B2C8, babbox.cpp:89
// sup = inf = *point; returns bbox.
RwBBox* RwBBoxInitialize(RwBBox* bbox,
                         const RwV3d* point); // 0x26B38C, babbox.cpp:161
// Grow bbox to include *point (NaN asymmetry above); returns bbox.
RwBBox* RwBBoxAddPoint(RwBBox* bbox,
                       const RwV3d* point); // 0x26B3B0, babbox.cpp:193
// 1 iff inf <= point <= sup on every axis (inclusive, NaN
// behaviour above), else 0.
RwBool RwBBoxContainsPoint(const RwBBox* bbox,
                           const RwV3d* point); // 0x26B42C, babbox.cpp:247
