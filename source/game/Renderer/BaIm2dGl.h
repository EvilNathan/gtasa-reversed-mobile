#pragma once

#include "RwDevice.h" // RwDevice / RwBool (canonical)
#include "Sprite2d.h" // RwOpenGLVertex (= RwIm2DVertex) /
                      // RwRaster / RwPrimitiveType (fwd,
                      // canonical)

// BaIm2dGl — original RWMBR/SDK/driver/mbr/baim2dgl.cpp.
// All 9 ledger symbols of that TU (0x23E9A0..0x23ED58) are
// reimplemented in BaIm2dGl.cpp from the arm64 disassembly /
// DWARF of the locked target (libGTASA.so SHA-256
// 12527bfd...c6af11, verified before starting). Status:
// reversed, NOT yet verified on device (verified only by
// Farhan after a real-device test). Claims are TERAMATI
// (DWARF/disassembly/.rodata of the locked build) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// TU statics (DWARF, defined in the .cpp): GlobalDevice
// (RwDevice*, 0x8900D0, :51) and PrimLookup (GLenum[7],
// 0x8900D8, :45), both BSS zero-initialised; PrimLookup is
// only filled by _rwOpenGLIm2DOpen, so rendering before Open
// draws with GL mode 0 for every primitive type (quirk).
// CleanUpScreenSpaceProjection (:130) is external inline in
// the original (DW_INL_inlined, no out-of-line symbol) and
// stays always_inline in the .cpp.
//
// RwPrimitiveType enumerators (baimmedi.h:447, DWARF values
// TERAMATI: NA 0, LINELIST 1, POLYLINE 2, TRILIST 3,
// TRISTRIP 4, TRIFAN 5, POINTLIST 6) are canonically defined
// in RwIm3D.h, but that header cannot be included next to
// RwDevice.h (RwLLLink/RwError redefinition via P2Core.h), so
// the .cpp casts the numeric values; dedupe at integration.
// dgGGlobals (RwRwDeviceGlobals, 0x8900F8, BaIntoGl.h) is
// likewise not includable here (RQRenderTarget conflicts);
// the .cpp reaches its curCamera field (+0x00) through an
// asm-labelled extern. RwRaster::cType (+0x2C, DWARF) sits in
// Sprite2d.h's pad and is reached by byte offset; width /
// height (+0x18/+0x1C) and parent (+0x00) are named there.
// RwCamera::frameBuffer is +0x80 (DWARF, cf. BaIntoGl.h),
// reached by byte offset.
//
// Quirks preserved (TERAMATI, details in BaIm2dGl.cpp):
// - _rwOpenGLIm2DSetVertexFuncs and _rwOpenGLIm2DClose are
//   empty; arguments ignored.
// - RenderLine/RenderTriangle truncate vertex indices to
//   uint16, call through GlobalDevice->fpIm2DRenderIndexed-
//   Primitive (no null check) and always return 1, discarding
//   the callee result.
// - SetupScreenSpaceProjection walks frameBuffer->parent to
//   the self-parented root and discards the result; a null
//   frameBuffer (or a parent chain ending in null) crashes —
//   only curCamera is null-checked. Width/height/cType are
//   read from frameBuffer itself, not the root.
// - Attribute setup order is index 0 (pos), 3 (colour),
//   1 (uv); PrimLookup has no bounds check on primType.
//
// BELUM TERBUKTI: nothing in the 9 bodies; the enumerator
// spelling rwPRIMTYPENAPRIMTYPE etc. is DWARF TERAMATI.

// RwImVertexIndex (drvmodel.h:182 via RxVertexIndex =
// RwUInt16, DWARF). Function-pointer typedefs from
// badevice.h (DWARF); RwDevice's fpIm2D* slots stay void* in
// the canonical RwDevice.h, so casts happen at the use site.
using RwImVertexIndex = uint16;
using RwIm2DRenderLineFunction = RwBool (*)(RwOpenGLVertex* verts,
                                            int32 numVerts,
                                            int32 vert1,
                                            int32 vert2);
using RwIm2DRenderTriangleFunction =
    RwBool (*)(RwOpenGLVertex* verts, int32 numVerts,
               int32 vert1, int32 vert2, int32 vert3);
using RwIm2DRenderPrimitiveFunction =
    RwBool (*)(RwPrimitiveType primType, RwOpenGLVertex* vertices,
               int32 numVertices);
using RwIm2DRenderIndexedPrimitiveFunction =
    RwBool (*)(RwPrimitiveType primType, RwOpenGLVertex* vertices,
               int32 numVertices, RwImVertexIndex* indices,
               int32 numIndices);

// ---- baim2dgl.cpp API (addresses TERAMATI) ------------------
// Installs the two submit functions into GlobalDevice
// (no null check). :259
void _rwOpenGLIm2DSetSubmitFuncs(); // 0x23E9A0
// Empty body. :280
void _rwOpenGLIm2DSetVertexFuncs(RwBool zTestOn, RwBool zWriteOn,
                                 RwBool alphaVertexOn); // 0x23EB78
// GlobalDevice = device; PrimLookup = {0,1,3,4,5,6,0}
// (GL_POINTS/LINES/LINE_STRIP/TRIANGLES/TRIANGLE_STRIP/
// TRIANGLE_FAN/POINTS by RwPrimitiveType); installs all four
// fpIm2D* slots on device. :298
void _rwOpenGLIm2DOpen(RwDevice* device); // 0x23EB7C
// Empty body. :333
void _rwOpenGLIm2DClose(); // 0x23EC78
// Projection push+identity; if a camera is current, scale
// (1,-1,1) for cType 5 rasters, then scaled(2/w,-2/h,1) and
// translated(-w/2,-h/2,0) in double. Texture and modelview
// push+identity unconditionally. :96
void SetupScreenSpaceProjection(); // 0x23EC7C
