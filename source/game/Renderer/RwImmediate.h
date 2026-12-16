#pragma once

#include "BaIm2dGl.h"    // RwDevice / RwGlobals / RwOpenGLVertex /
                         // RwBool / RwIm2D*Function typedefs /
                         // RwPrimitiveType (fwd) (canonical)
#include "RwRenderState.h" // RwRenderState enumerators (canonical)

// RwImmediate — original RWMBR/SDK/src/plcore/baimmedi.cpp
// (baimmedi.h). All 8 ledger symbols of that TU
// (0x27D640..0x27D71C) are reimplemented in RwImmediate.cpp
// from the arm64 disassembly/DWARF. Status: reversed, NOT
// yet verified on device (verified only by Farhan after a
// real-device test). Claims are TERAMATI (DWARF/disassembly/
// nm of the binary read) unless marked INFERENSI / BELUM
// TERBUKTI.
//
// Hash caveat (TERAMATI 2026-12-17): the libGTASA.so on disk
// in samptest hashes ab39a4ce...3355 (49,783,136 bytes), NOT
// the locked target 12527bfd...c6af11 (49,784,160 bytes).
// All 8 symbols sit at exactly the ledger addresses/sizes
// of the locked target and the DWARF decl file is
// baimmedi.cpp, so the bodies below are read from that file;
// byte-identity of this TU against the locked build is
// BELUM TERBUKTI until the locked file is restored and
// re-checked.
//
// Every function is a thin dispatch through
// RwEngineInstance->dOpenDevice (RwGlobals +0x18, RwDevice
// layout canonical in RwDevice.h): Near/Far read
// zBufferNear/zBufferFar (+0x28/+0x2C from RwGlobals), the
// rest tail-call the fp* slot (+0x30/+0x38/+0x40/+0x48/
// +0x50/+0x58) with the arguments forwarded unchanged and
// return the callee result as-is.
//
// Quirks preserved (TERAMATI, details in RwImmediate.cpp):
// - Only RwRenderStateSet checks anything: with no current
//   camera (RwGlobals.curCamera == nullptr) it sets
//   RwError{0, _rwerror(0x10)} via RwErrorSet and returns 0
//   without calling the device slot. RwRenderStateGet and
//   all four RwIm2DRender* have NO such check and tail-call
//   their slot unconditionally (a null slot crashes).
// - No function null-checks RwEngineInstance itself.
// - RwRenderStateSet's error pluginID is stored as 0 before
//   _rwerror(0x10) is called, and _rwerror gets no varargs.
//
// Integration conflicts (do not edit those files from here):
// - RwPrimitiveType is only forward-declared via Sprite2d.h;
//   its enumerators are canonically defined in RwIm3D.h,
//   which cannot be included next to RwDevice.h (RwLLLink/
//   RwError redefinition via P2Core.h) — cast numeric values
//   or dedupe at integration (same note as BaIm2dGl.h).
// - Core/MainFree.h declares RwRenderStateSet with the same
//   signature; Vehicles/Automobile.h (int32 state) and
//   Vehicles/Bike.h (int32 return) declare it with matching
//   mangling but different spellings; Core/Entity.cpp and
//   Renderer/PostEffects.cpp declare RwRenderStateGet
//   locally. The definitions here are the real symbols.
//
// BELUM TERBUKTI: the original parameter names (spellings
// follow BaIm2dGl.h's DWARF function-pointer typedefs) and
// the enumerator name for error code 0x10.

// ---- baimmedi.cpp API (addresses + decl lines TERAMATI) ----
// dOpenDevice.zBufferNear as-is. :173
float RwIm2DGetNearScreenZ(); // 0x27D640
// dOpenDevice.zBufferFar as-is. :194
float RwIm2DGetFarScreenZ(); // 0x27D654
// curCamera == nullptr: RwErrorSet({0, _rwerror(0x10)}),
// return 0. Else tail-call fpRenderStateSet(state, value).
// decl :230, body :235
RwBool RwRenderStateSet(RwRenderState state, void* value); // 0x27D668
// Tail-call fpRenderStateGet(state, value), no camera check.
// :275
RwBool RwRenderStateGet(RwRenderState state, void* value); // 0x27D6B8
// Tail-call fpIm2DRenderLine(verts, numVerts, vert1, vert2).
// :362
RwBool RwIm2DRenderLine(RwOpenGLVertex* verts, int32 numVerts,
                        int32 vert1, int32 vert2); // 0x27D6CC
// Tail-call fpIm2DRenderTriangle(verts, numVerts, vert1,
// vert2, vert3). :462
RwBool RwIm2DRenderTriangle(RwOpenGLVertex* verts, int32 numVerts,
                            int32 vert1, int32 vert2,
                            int32 vert3); // 0x27D6E0
// Tail-call fpIm2DRenderPrimitive(primType, vertices,
// numVertices). :522
RwBool RwIm2DRenderPrimitive(RwPrimitiveType primType,
                             RwOpenGLVertex* vertices,
                             int32 numVertices); // 0x27D6F4
// Tail-call fpIm2DRenderIndexedPrimitive(primType, vertices,
// numVertices, indices, numIndices). decl :609, body :626
RwBool RwIm2DRenderIndexedPrimitive(RwPrimitiveType primType,
                                    RwOpenGLVertex* vertices,
                                    int32 numVertices,
                                    uint16* indices,
                                    int32 numIndices); // 0x27D708
