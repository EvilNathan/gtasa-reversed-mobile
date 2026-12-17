#pragma once

#include "RwIm3D.h"   // rwIm3DRenderPipelines, RwPrimitiveType,
                      // RwIm3DSet*Pipeline (canonical)
#include "P2Define.h" // RxPipelineLock / RxLockedPipeUnlock /
                      // RxLockedPipeAddFragment + P2Core.h
                      // (RxPipeline, RxPipelineCreate,
                      // _rxPipelineDestroy), canonical

// Im3dPipe — original RWMBR/SDK/src/pipe/p2/mbr/im3dpipe.cpp.
// All 4 ledger symbols of that TU (0x276908..0x276B00)
// reimplemented in Im3dPipe.cpp from the arm64 disassembly /
// DWARF / PLT relocations of the locked target (libGTASA.so
// SHA-256 12527bfdb63889c02d24366629e808cb446d354a2b380348bd
// 661da4edc6af11, verified before starting on the merged_jni
// _libs copy; the samptest jniLibs working-tree copy hashes
// differently and was not used). Status: reversed, NOT
// verified on device (verified only by Farhan after a real-
// device test). Claims are TERAMATI (DWARF/disassembly/
// relocations of the locked build) unless marked INFERENSI /
// BELUM TERBUKTI. DWARF decl lines: CreateTransform 54,
// CreateRender 141, DestroyTransform 210, DestroyRender 241;
// DWARF carries no parameter names for these subprograms, so
// the names below follow the RwIm3D.cpp declarations.
//
// No new layouts: RxPipeline (0x48, pluginId 0x40) is
// canonical in P2Core.h and rwIm3DRenderPipelines (0x30,
// pointList 0x28) in RwIm3D.h, both VALIDATE-checked there.
//
// Behaviour (TERAMATI): each create builds ONE pipeline
// (RxPipelineCreate, pluginId = 1 stored before locking,
// RxPipelineLock, RxLockedPipeAddFragment(locked, nullptr,
// nodeDef, nullptr), RxLockedPipeUnlock) — the OpenGL imm-
// instance node for transform, the OpenGL submit-no-light
// node for render. The render pipelines struct gets that
// same pipeline in its first five slots, and both creates
// also install the result as the CURRENT pipeline(s) via
// RwIm3DSetTransformPipeline / RwIm3DSetRenderPipeline, so
// _rwIm3DOpen leaves current == platform, not null (the
// RwIm3D.h comment claiming otherwise was written against
// test fakes; coordinator to fix there, not edited here).
//
// Quirks preserved (TERAMATI, details in Im3dPipe.cpp):
// - pointList is never written by create or destroy, and
//   RwIm3DSetRenderPipeline is never called with
//   rwPRIMTYPEPOINTLIST: the slot keeps whatever it held.
//   The five Set calls run in prim-type order 3, 5, 4, 1, 2
//   (triList, triFan, triStrip, lineList, polyLine).
// - RxLockedPipeAddFragment's result is ignored; a failed
//   unlock calls _rxPipelineDestroy(nullptr) and leaks the
//   locked pipeline, leaving the out slot(s) untouched.
//   Create/lock failure likewise leaves the out slot(s)
//   untouched (lock failure destroys the created pipeline).
// - The destroys call RwIm3DSet*Pipeline(nullptr) FIRST,
//   which (per RwIm3D.cpp) restores the platform pipeline
//   into the current slot(s) — i.e. current is left pointing
//   at the pipeline about to be destroyed when destroying
//   the platform pipelines from _rwIm3DClose.
// - DestroyRender only destroys/clears when triList is
//   non-null; with triList null the other four slots keep
//   their stale values. DestroyTransform similarly leaves
//   a null slot alone (after the Set call).
//
// BELUM TERBUKTI: parameter names, and whether the original
// source shared a create helper (the two creates are
// instruction-identical apart from the node definition and
// the tail; one static helper here, INFERENSI).

// Node-definition getters, canonical in
// NodeOpenGLSubmitNoLight.h; declared here instead of
// including it (it pulls Mirrors.h and static node decls
// that warn in every including TU). Same mangling; dedupe
// at integration if that header is ever slimmed down.
RxNodeDefinition* RxNodeDefinitionGetOpenGLImmInstance();
    // 0x276B00, nodeOpenGLSubmitNoLight.cpp
RxNodeDefinition* RxNodeDefinitionGetOpenGLSubmitNoLight();
    // 0x276B20, nodeOpenGLSubmitNoLight.cpp

// The 4 im3dpipe.cpp functions (mangling TERAMATI).
RwBool _rwIm3DCreatePlatformTransformPipeline(
    RxPipeline** pipeline); // 0x276908, decl line 54
RwBool _rwIm3DCreatePlatformRenderPipelines(
    rwIm3DRenderPipelines* pipelines); // 0x276990, line 141
void _rwIm3DDestroyPlatformTransformPipeline(
    RxPipeline** pipeline); // 0x276A5C, decl line 210
void _rwIm3DDestroyPlatformRenderPipelines(
    rwIm3DRenderPipelines* pipelines); // 0x276A90, line 241
