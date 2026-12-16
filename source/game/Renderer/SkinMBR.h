#pragma once

#include "OpenGLPipe.h" // RwResEntry / RpMeshHeader /
                        // RxOpenGLMeshInstanceData / callback
                        // types (canonical)
#include "RpSkin.h"     // RpSkin / SkinGlobals / RpSkinType /
                        // RpAtomic / RpGeometry /
                        // RpHAnimHierarchy (canonical)

// SkinMBR — original RWMBR/SDK/plugin/skin2/mbr/skinmbr.cpp
// (13 ledger functions, 0x25BACC..0x25CA20), reimplemented in
// SkinMBR.cpp from the arm64 disassembly + DWARF of the locked
// target (libGTASA.so SHA-256 12527bfd...). Status: reversed,
// NOT yet verified on device (verified only by Farhan after a
// real-device test). Claims are TERAMATI (DWARF/disassembly of
// the locked build) unless marked INFERENSI / BELUM TERBUKTI.
//
// This TU also owns _rpSkinGlobals (0x894798, SkinGlobals
// 0x70, declared in RpSkin.h) and the file statics
// openglDefaultReinstanceCB (0x894808) and SetBones'
// staticMatrices float[128][12] (0x894810, DWARF).
// UseGpuSkinning (int, 0x8521E4, DWARF decl skinmbr.cpp:26)
// is defined here; RQMaxBones (int, 0x896140) and
// RwHackNoCompressedTexCoords (uint8, 0x85C058) are external.
//
// Quirks (TERAMATI, kept as-is):
// - UseSkinning compares numBones signed against RQMaxBones
//   and returns UseGpuSkinning != 0; no skin means false.
// - _rpSkinInitialize/_rpSkinDeinitialize return the geometry
//   pointer itself (DWARF type RpGeometry*), even when there
//   is no skin or the geometry is native. Initialize sets
//   platformData.maxWeights = 1, then per vertex whose w0 bit
//   pattern is <= 0x3F7FFFFF (just under 1.0f) bubble-sorts
//   the four weights descending by signed bit pattern
//   (swapping index bytes along) and raises maxWeights to at
//   least 2 — even if w1..w3 are all zero — 3 if w2 > 0,
//   4 if w3 > 0. Vertices with w0 ~ 1 are skipped entirely
//   (no sort, no raise). maxWeights never decreases.
// - _rpSkinDeinitialize only acts on native geometries: it
//   libc-free()s skin->boneData.invBoneToSkinMat and nulls
//   it, with no skin null check.
// - Native stream format is just {version 2, numBones,
//   numBones RwMatrixTag}: size 0x14 + (numBones << 6) with
//   the shift truncated to 26 bits (bfi). NativeRead leaks
//   the half-built skin on failure, allocates the matrices
//   with libc malloc (not the engine allocator), and leaves
//   every other RpSkin field zero (platformData.maxWeights
//   stays 0 because Initialize early-outs on native).
// - _rpSkinOpenGLPipelineCreate does not null-check the
//   node found by name; a null renderCB leaves the default
//   render callback in place. PipelinesDestroy returns 1.
// - InstanceCB: native geometries (flags bit 24) only copy
//   vertexBuffer into the mesh and skip to the bone upload;
//   a reinstance with (lockedSinceLastInst & 0xFFF) == 0
//   skips instancing the same way. The byte-weight path
//   renormalizes by 255/(w0+w1+w2) when w3 != 0 (w3 itself
//   is dropped, dst[3] = 0); the ushort path (maxWeights
//   == 4 and some w3 >= 0.07f) stores all four weights
//   * 65535. Reinstance always takes the byte path at
//   vertexStride - 8. emu_ArraysStore gets
//   (!UseSkinning(geometry), 1).
// - ReinstanceCB ignores the default reinstance callback's
//   result and always returns 1; CPU blending runs only
//   when NOT UseSkinning, GPU SetBones only when it is.
// - SetBones transposes each RwMatrixTag into 12 floats
//   (dropping the pad words) with no bound check against
//   the 128-matrix static buffer, and still calls
//   emu_SkinSetMatrices when numNodes < 1.
//
// CONFLICTS / DEDUPE for the coordinator:
// - RpSkin.cpp declares _rpSkinInitialize as
//   RwBool(RpGeometry*) and _rpSkinDeinitialize as
//   void(RpGeometry*), and _rpSkinPipelinesDestroy as void;
//   DWARF/disassembly here give RpGeometry* / RpGeometry* /
//   RwBool. The C/C++ symbols match; those declarations
//   should be replaced by an include of this header.
//   RpSkin.cpp also declares the native read/write/size
//   helpers compatibly (same mangling).
// - RxPipeline's canonical layout is in Renderer/P2Core.h,
//   which cannot be included next to RwGeometry.h (both
//   define RwLLLink), so pluginId/pluginData are reached by
//   offset 0x40/0x44 here (as in RpSkin.cpp/OpenGLPipe.h).
// - tests/collision_stubs.cpp may weak-stub some of these
//   names; the strong definitions here win where linked.
//
// BELUM TERBUKTI: UseSkinning's exact return type (bool vs
// RwBool; mangling identical), the GL/RW enum names for the
// numeric constants (values TERAMATI, names INFERENSI), and
// the parameter names of the emu_* externals.

extern int32 UseGpuSkinning; // 0x8521E4, int (DWARF)
extern int32 RQMaxBones;     // 0x896140, int (DWARF)
extern uint8 RwHackNoCompressedTexCoords; // 0x85C058

// ---- the 13 skinmbr.cpp functions ---------------------------

bool UseSkinning(const RpGeometry* geometry); // 0x25BACC
RwBool _rpSkinPipelinesDestroy();             // 0x25BB1C
extern "C" RpGeometry* _rpSkinInitialize(RpGeometry* geometry);
                                              // 0x25BB80
extern "C" RpGeometry* _rpSkinDeinitialize(RpGeometry* geometry);
                                              // 0x25BCC4
int32 _rpSkinGeometryNativeSize(const RpGeometry* geometry);
                                              // 0x25BD08
RwStream* _rpSkinGeometryNativeWrite(RwStream* stream,
                                     const RpGeometry* geometry);
                                              // 0x25BD28
RwStream* _rpSkinGeometryNativeRead(RwStream* stream,
                                    RpGeometry* geometry);
                                              // 0x25BDDC
RxPipeline* _rpSkinOpenGLPipelineCreate(
    RpSkinType type,
    void (*renderCB)(RwResEntry*, void*, uint8, uint32));
                                              // 0x25BF10
RwMatrixTag* _rpSkinOpenGLPrepareAtomicMatrix(
    RpAtomic* atomic, RpSkin* skin,
    RpHAnimHierarchy* hierarchy);             // 0x25C8D4
uint32 _rpSkinOpenGLSkinPlatformGetMaxWeights(const RpSkin* skin);
                                              // 0x25C970

// File-static in the original (declared here so the callback
// signatures are pinned; defined in SkinMBR.cpp).
static RwBool openglSkinAllInOneAtomicInstanceCB(
    void* object, RxOpenGLMeshInstanceData* instancedMesh,
    int32 instanceDLandVA, int32 reinstance); // 0x25BFE8
static RwBool openglSkinAllInOneAtomicReinstanceCB(
    void* object, RwResEntry* resEntry,
    const RpMeshHeader* meshHeader, int32 instanceDLandVA,
    RxOpenGLAllInOneInstanceCallBack instanceCB); // 0x25C690
static void SetBones(const RpHAnimHierarchy* hierarchy,
                     const RwMatrixTag* matrices); // 0x25C978
