#pragma once

#include "Occlusion.h" // COccluder / CActiveOccluder / COcclusionLine

// COccluder — Renderer/occlusion.cpp in the original (DWARF
// occlusion.h:24, byte_size 0x12). The class layout, member
// offsets and the three method declarations already live in
// Occlusion.h (COcclusion batch, VALIDATE_SIZE/OFFSET there);
// this header only adds the file-scope globals the three
// bodies use. All 3 ledger COccluder symbols are
// reimplemented in Occluder.cpp from the arm64 disassembly
// at 0x6D3754..0x6D4A78 of the locked target build
// (SHA-256 12527bfd...): NearCamera 0x6D3754,
// ProcessOneOccluder 0x6D37FC, ProcessLineSegment 0x6D4658.
// Status: reversed, NOT yet verified on device.
// Claims are TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Quirks preserved (TERAMATI, details in Occluder.cpp):
// - ProcessOneOccluder rejects centre depth z <= 1, z < -150
//   (unreachable after the first test except for NaN, which
//   passes all three) and z > 300; gCenterOnScreen is
//   written before every reject.
// - A zero dimension selects a flat 4-corner occluder
//   (which axis pair depends on which dimension is zero);
//   all-nonzero is the 8-corner box with stricter minimum
//   screen size (0.15/0.10 of the screen vs 0.10/0.07).
// - ProcessLineSegment returns true to reject the whole
//   occluder (both endpoints behind the camera, failed
//   near-plane clip, or the infinite line misses the screen
//   with the screen centre on the far side); a line that is
//   kept returns false, and a missed line on the near side
//   also returns false without being added.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Occlusion.h's header comment says the COccluder bodies
//   are not defined yet; that is now stale. The layout there
//   is canonical, this header does not repeat it.
// - tests/test_occlusion.cpp strong-stubs
//   COccluder::ProcessOneOccluder (scripted); linking it
//   with Occluder.cpp needs that stub removed.
//   tests/collision_stubs.cpp weak-stubs ProcessOneOccluder;
//   the strong definition here wins.
// - Occlusion.cpp and Occluder.cpp each declare RsGlobal
//   through a local struct (no canonical header yet); the
//   extern symbol is the same, dedupe with CDraw/RsGlobal
//   when a canonical header appears.

// COccVector — DWARF typedef for CVector (occlusion.cpp:38,
// TERAMATI).
using COccVector = CVector;

extern COccVector gOccluderCoors[8];         // 0xCE9AF0
extern COccVector gCenterOnScreen;           // 0xCE9B50
extern COccVector gOccluderCoorsOnScreen[8]; // 0xCE9B5C
extern bool gOccluderCoorsValid[8];          // 0xCE9BBC
extern float gMinXInOccluder;                // 0xCE9BC4
extern float gMaxXInOccluder;                // 0xCE9BC8
extern float gMinYInOccluder;                // 0xCE9BCC
extern float gMaxYInOccluder;                // 0xCE9BD0
