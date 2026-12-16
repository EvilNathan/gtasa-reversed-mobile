#pragma once

#include "../../core/Types.h"

// RenderBuffer — original in Renderer/Shadows.cpp (DWARF decl
// Renderer/Shadows.h:299, size 0x01, all members static). All 4
// ledger RenderBuffer functions are reimplemented in
// RenderBuffer.cpp from the arm64 disassembly of the locked
// target: ClearRenderBuffer 0x6DF5CC, RenderStuffInBuffer
// 0x6DFBBC, StartStoring 0x6E0370, StopStoring 0x6E0428.
// Status: reversed, NOT yet verified on device (see ledger).
// Claims are TERAMATI (DWARF/disassembly/relocations of the
// locked build) unless marked INFERENSI / BELUM TERBUKTI.
//
// RxObjSpace3DVertex is only forward-declared here (as in
// Vehicles/Heli.h); its canonical definition (0x24 stride) is
// Renderer/Mirrors.h, which RenderBuffer.cpp includes. The
// shared temp buffers it operates on are the unmangled globals
// TempVertexBuffer (0xCFE6F8, RxObjSpace3DVertex[0x800]),
// TempBufferRenderIndexList (0xD1E6F8, uint16[0x1000]),
// TempBufferIndicesStored (0xD206F8) and
// TempBufferVerticesStored (0xD206FC); capacities INFERENSI
// from the StartStoring thresholds and the gaps to the next
// globals. RenderBuffer.cpp reaches them through asm-label
// externals, as Renderer/Shadows.cpp does.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Renderer/Shadows.cpp declares IndicesToBeStored /
//   VerticesToBeStored / RenderStuffInBuffer through asm-label
//   externals; this header is the canonical definition.
// - Renderer/Mirrors.h declares the Temp* globals without asm
//   labels, so they bind to mangled names, not the original
//   unmangled symbols other TUs use. Sprite.cpp/Sprite2d.cpp/
//   Shadows.cpp/WaterLevel.cpp declare TempVertexBuffer with
//   other vertex types (same address/stride).
// - tests/collision_stubs.cpp weak-stubs the two statics and
//   RenderStuffInBuffer (strong definitions here win) and the
//   RwIm3D* externals; tests/test_shadows.cpp strong-stubs
//   RenderStuffInBuffer and the two statics as plain variables.
//
// Quirks preserved (TERAMATI, details in RenderBuffer.cpp):
// - ClearRenderBuffer and RenderStuffInBuffer zero only the
//   TempBuffer*Stored counters, never Indices/VerticesToBeStored.
// - RenderStuffInBuffer with an empty buffer still transforms
//   1 (stale) vertex and draws a degenerate triangle with
//   local indices {0,0,0}; counters are zeroed even when
//   RwIm3DTransform fails and nothing is drawn.
// - StartStoring flushes at >= capacity (not >), checks
//   indices before vertices (re-reading after a flush, so an
//   oversized request can flush twice), and never clamps an
//   oversized or negative request.
// - StopStoring offsets the stored indices by the vertex base
//   with uint16 truncation, still advances both counters when
//   IndicesToBeStored <= 0, and does not reset the
//   *ToBeStored pair.

struct RxObjSpace3DVertex;

class RenderBuffer {
public:
    static int32 IndicesToBeStored;  // 0xCF7910, Shadows.h:308
    static int32 VerticesToBeStored; // 0xCF7914, Shadows.h:309

    static void ClearRenderBuffer();     // 0x6DF5CC
    // Parameter names INFERENSI (DWARF has types only:
    // int32, int32, RwImVertexIndex**, RwIm3DVertex**).
    static void StartStoring(int32 numIndices, int32 numVertices,
                             uint16** ppIndices,
                             RxObjSpace3DVertex** ppVertices); // 0x6E0370
    static void StopStoring();           // 0x6E0428
    static void RenderStuffInBuffer();   // 0x6DFBBC
};
VALIDATE_SIZE(RenderBuffer, 0x1);
