#pragma once

#include "FxEmitter.h" // canonical Fx header: RwRaster (fwd),
                       // RwV3d, RwMatrixTag, VALIDATE_*

// FxEmitterFree — the 5 free functions of the original
// Effects/fxEmitter.cpp (ledger source_file_dwarf=
// 'Effects/fxEmitter.cpp', status unmapped before this batch),
// reimplemented in FxEmitterFree.cpp from the arm64
// disassembly of the locked target (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11,
// verified). Status: reversed, NOT verified on device.
// Claims are TERAMATI (DWARF/disassembly/relocations of the
// locked build) unless marked INFERENSI / BELUM TERBUKTI.
// Parameter names are INFERENSI from use (DWARF has no
// formal-parameter DIEs for these); types/return-void are
// from the mangled names + DWARF (no DW_AT_type).
//
// Globals below are defined in FxEmitterFree.cpp (DWARF decl
// fxEmitter.cpp:80-85, .bss 0xA06358..0xA06378), except
// TempVertexBuffer (0xCFE6F8, 0x20000 bytes, Sprite.cpp TU,
// only externed here).
//
// CONFLICTS / DEDUPE for the coordinator (do not include
// together): Renderer/Mirrors.h also defines
// RxObjSpace3DVertex + TempVertexBuffer (same 0x24 layout);
// Core/Rope.cpp defines it TU-locally. FxEmitter.cpp /
// Objects/ProcObjects.cpp declare RenderBegin/RenderEnd/
// RenderAddTri TU-locally with asm labels (same signatures).

// RxObjSpace3DVertex (DWARF size 0x24; RwIm3DVertex is its
// typedef, pip2model.h:173). normal is never written by
// RenderAddTri (TERAMATI).
struct RxObjSpace3DVertex {
    RwV3d pos;     // 0x00
    RwV3d normal;  // 0x0C
    uint32 colour; // 0x18, packed r|g<<8|b<<16|a<<24
    float u;       // 0x1C
    float v;       // 0x20
};
VALIDATE_SIZE(RxObjSpace3DVertex, 0x24);
VALIDATE_OFFSET(RxObjSpace3DVertex, normal, 0xC);
VALIDATE_OFFSET(RxObjSpace3DVertex, colour, 0x18);
VALIDATE_OFFSET(RxObjSpace3DVertex, u, 0x1C);
using RwIm3DVertex = RxObjSpace3DVertex;

extern RwRaster* g_pRaster;          // 0xA06358
extern RwMatrixTag* g_pMatrix;       // 0xA06360
extern RwIm3DVertex* g_pVertex3d;    // 0xA06368
extern uint32 g_rwFlags;             // 0xA06370
extern int32 g_numTris;              // 0xA06374
extern int32 g_numVertices;          // 0xA06378
extern RxObjSpace3DVertex TempVertexBuffer[]; // 0xCFE6F8

// 0x436C48, size 144, decl fxEmitter.cpp:103. Stores
// matrix/flags/raster, zeroes both counters, rewinds
// g_pVertex3d to TempVertexBuffer, then sets render state 1
// (texture raster, INFERENSI) only if RwRenderStateGet(1)
// differs from raster (TERAMATI).
void RenderBegin(RwRaster* raster, RwMatrixTag* matrix,
                 uint32 flags);

// 0x436CD8, size 328, decl fxEmitter.cpp:137. Appends one
// triangle at g_pVertex3d (pos+colour always, u/v only when
// g_pRaster is non-null; normals untouched), advances the
// pointer by 3 vertices and both counters, then flushes
// (RwIm3DTransform + primitive 3 + RwIm3DEnd, counters/ptr
// reset) iff the OLD g_numTris > 4093 or the OLD
// g_numVertices >= 2042 — the check runs after the write
// and increment (TERAMATI quirk). Colour bytes are the low
// byte of each int argument.
void RenderAddTri(float x1, float y1, float z1, float x2,
                  float y2, float z2, float x3, float y3,
                  float z3, float u1, float v1, float u2,
                  float v2, float u3, float v3, int32 r1,
                  int32 g1, int32 b1, int32 a1, int32 r2,
                  int32 g2, int32 b2, int32 a2, int32 r3,
                  int32 g3, int32 b3, int32 a3);

// 0x436E20, size 128, decl fxEmitter.cpp:222. Flushes like
// RenderAddTri and resets counters/ptr, but only when
// g_numTris != 0; with zero tris it returns leaving the
// counters and g_pVertex3d untouched (TERAMATI quirk). The
// reset happens even when RwIm3DTransform returns null.
void RenderEnd();

// 0x436EA0, size 312, decl fxEmitter.cpp:255. Builds a
// basis matrix from a pooled g_fxMan matrix: right =
// normalize(cross({0.4243f, 0.5657f, 0.7071f}, *b))
// (constants TERAMATI; the vector spelling is INFERENSI),
// up = *b verbatim (not normalised), at = cross(*b, right),
// pos = 0; flags/pads of the pooled matrix are left
// untouched. Then RwMatrixUpdate, RwV3dTransformVectors
// (dst, a, 1, matrix), and the matrix is returned to the
// pool (TERAMATI).
void RotateVecIntoVec(RwV3d* dst, RwV3d* a, RwV3d* b);

// 0x436FD8, size 232, decl fxEmitter.cpp:301. Rodrigues
// rotation of *vec about *axis by angle radians, with
// sin/cos from CMaths::ms_SinTable at indices
// (uint32)(angle * 256 / 2pi) & 0xFF and that + 64
// (TERAMATI constants 256.0f / 6.2831855f / 64.0f). The
// axis is NOT normalised. The fcvtzu conversion saturates:
// negative/NaN scaled angles index 0 (sin 0, cos table[64])
// instead of wrapping (TERAMATI quirk). vec is re-read
// per row, so dst == vec feeds the new x into the y/z
// rows and the new y into the z row (TERAMATI).
void RotateVecAboutVec(RwV3d* dst, RwV3d* vec, RwV3d* axis,
                       float angle);
