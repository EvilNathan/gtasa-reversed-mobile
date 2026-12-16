#pragma once

#include "../Peds/ClothesBuilder.h" // canonical (minimal) RpAtomic /
                                    // RpGeometry / RpHAnimHierarchy /
                                    // RwMatrixWeights layouts, reused

// RpSkin plugin — original RWMBR/SDK/plugin/skin2/rpskin.cpp
// (33 ledger functions, 0x25D3D8..0x25E2D4), reimplemented in
// RpSkin.cpp from the arm64 disassembly + DWARF of the locked
// target (libGTASA.so SHA-256 12527bfd...). Status: reversed,
// NOT yet verified on device (verified only by Farhan after a
// real-device test). Claims are TERAMATI (DWARF/disassembly of
// the locked build) unless marked INFERENSI / BELUM TERBUKTI.
//
// Layouts (TERAMATI, DWARF skin.h / rpskin.h): RpSkin is 0x68
// (boneData 0x00, vertexMaps 0x18, platformData 0x30,
// skinSplitData 0x38, unaligned 0x60); SkinGlobals
// (_rpSkinGlobals, 0x894798, defined in skinmbr.cpp) is 0x70.
// The atomic/geometry plugin slots hold RpHAnimHierarchy* /
// RpSkin* at (char*)obj + _rpSkinGlobals.{atomic,geometry}Offset
// (registered size 8, pluginId 0x116, TERAMATI).
//
// Quirks (TERAMATI, kept as-is):
// - RpSkinPluginAttach always returns true; registration
//   results other than the three offsets are ignored.
// - SkinCreate only stores vertexMaps.maxWeights when the
//   maxWeights argument is 0 (then it computes it from the
//   weights, dereferencing vertexWeights even if null); with a
//   nonzero argument the field stays 0 for the caller to fill
//   (SkinGeometryRead's split format does). Likewise, when
//   numBonesUsed is supplied nonzero, usedBoneList is memcpy'd
//   from an uninitialized stack buffer; when it is 0 but
//   maxWeights is supplied nonzero, no used bones are found
//   (the scan bound is the computed maxWeights, still 0).
// - Stream reads leak the half-built skin on failure, and
//   SkinGeometryRead calls RwMemNative32 on the indices before
//   checking whether the read succeeded. SkinAtomicRead (the
//   legacy atomic chunk) skips instead of reading when the
//   geometry already has a skin, and never byte-swaps indices.
// - SkinAtomicWrite/SkinGeometryCopy do nothing (return their
//   first argument); SkinAtomicGetSize returns 0.
// - SkinClose does not clear matrixCache.aligned; RpSkinDestroy
//   returns nullptr; RpSkinAtomicGetType dereferences
//   atomic->pipeline (0xA0) with no null check.
// - Type fallback (SetType/Always/Rights): requesting
//   rpSKINTYPEMATFX without the MatFX plugin (0x120) or
//   rpSKINTYPETOON without the Toon plugin (0x12E) attaches
//   rpSKINTYPEGENERIC instead; any other value passes through.
//
// CONFLICTS / DEDUPE for the coordinator:
// - ClothesBuilder.h forward-declares RpSkin (completed here)
//   and defines RpAtomic/RpGeometry/RpHAnimHierarchy/
//   RwMatrixWeights; Animation/RpAnimBlend.h and
//   Renderer/CarFXRenderer.h carry their own RpAtomic /
//   RpHAnimHierarchy definitions and must not be included next
//   to this header until deduped. RwFreeList (0x38) is defined
//   in Renderer/RpMatFx.h / RwWorldObj.h; only forward-declared
//   here. RwMatrixTag (0x40) is defined in Maths/Quaternion.h,
//   whose RwV3d collides with ClothesBuilder.h's, so it is
//   forward-declared here too.
// - ModelInfo/ClumpModelInfo.h and Peds/ClothesBuilder.cpp
//   declare RpSkin* entry points with void*/int32/float*
//   spellings (RpSkinGeometryGetSkin(void*),
//   RpSkinGetNumBones returning int32, RpSkinAtomicSetType
//   taking int32, ...); the C symbols match, but those
//   declarations should be replaced by an include of this
//   header. Animation/RpAnimBlend.cpp etc. asm-label the same
//   C symbols compatibly.
// - tests/collision_stubs.cpp may weak-stub some of these
//   names unmangled; the strong definitions here win where
//   linked.
//
// BELUM TERBUKTI: exact source spelling of the inlined
// maxWeights/used-bones scans and the SetSkin sequence shared
// by the two stream reads; return types of the external RW
// calls are INFERENSI from usage/mangling.

using RwBool = int32; // RenderWare boolean

struct RwStream;    // incomplete here
struct RwMatrixTag; // bamatrix.h, size 0x40 (Maths/Quaternion.h)
struct RwFreeList;  // bamemory.h, size 0x38 (Renderer/RpMatFx.h)
struct RxPipeline;  // size 0x48; pluginId 0x40, pluginData 0x44
                    // (DWARF, offset-reached in the .cpp)

// rpskin.h:134 (DWARF values TERAMATI).
enum RpSkinType : int32 {
    rpNASKINTYPE = 0,
    rpSKINTYPEGENERIC = 1,
    rpSKINTYPEMATFX = 2,
    rpSKINTYPETOON = 3,
    rpSKINTYPEFORCEENUMSIZEINT = 2147483647,
};

// skin.h:69 (DWARF size 0x18).
struct SkinBoneData {
    uint32 numBones;              // 0x00
    uint32 numUsedBones;          // 0x04
    uint8* usedBoneList;          // 0x08
    RwMatrixTag* invBoneToSkinMat; // 0x10
};
VALIDATE_SIZE(SkinBoneData, 0x18);
VALIDATE_OFFSET(SkinBoneData, numUsedBones, 0x4);
VALIDATE_OFFSET(SkinBoneData, usedBoneList, 0x8);
VALIDATE_OFFSET(SkinBoneData, invBoneToSkinMat, 0x10);

// skin.h:78 (DWARF size 0x18).
struct SkinVertexMaps {
    uint32 maxWeights;            // 0x00
    uint8 pad04[4];
    uint32* matrixIndices;        // 0x08
    RwMatrixWeights* matrixWeights; // 0x10
};
VALIDATE_SIZE(SkinVertexMaps, 0x18);
VALIDATE_OFFSET(SkinVertexMaps, matrixIndices, 0x8);
VALIDATE_OFFSET(SkinVertexMaps, matrixWeights, 0x10);

// skin.h:30 (DWARF size 0x04; platform maxWeights, untouched
// by this TU).
struct SkinPlatformData {
    uint32 maxWeights; // 0x00
};
VALIDATE_SIZE(SkinPlatformData, 0x4);

// skin.h:58 (DWARF size 0x28; filled by bsplit.cpp).
struct SkinSplitData {
    uint32 boneLimit;           // 0x00
    uint32 numMeshes;           // 0x04
    uint32 numRLE;              // 0x08
    uint8 pad0C[4];
    uint8* matrixRemapIndices;  // 0x10
    uint8* meshRLECount;        // 0x18
    uint8* meshRLE;             // 0x20
};
VALIDATE_SIZE(SkinSplitData, 0x28);
VALIDATE_OFFSET(SkinSplitData, numMeshes, 0x4);
VALIDATE_OFFSET(SkinSplitData, matrixRemapIndices, 0x10);
VALIDATE_OFFSET(SkinSplitData, meshRLE, 0x20);

// skin.h:85 (DWARF size 0x68). `unaligned` is the single
// allocation backing usedBoneList/invBoneToSkinMat/
// matrixIndices/matrixWeights (SkinUnaligned is void* in the
// DWARF, skin.h:52).
struct RpSkin {
    SkinBoneData boneData;       // 0x00
    SkinVertexMaps vertexMaps;   // 0x18
    SkinPlatformData platformData; // 0x30
    uint8 pad34[4];
    SkinSplitData skinSplitData; // 0x38
    void* unaligned;             // 0x60
};
VALIDATE_SIZE(RpSkin, 0x68);
VALIDATE_OFFSET(RpSkin, vertexMaps, 0x18);
VALIDATE_OFFSET(RpSkin, platformData, 0x30);
VALIDATE_OFFSET(RpSkin, skinSplitData, 0x38);
VALIDATE_OFFSET(RpSkin, unaligned, 0x60);

// skin.h SkinMatrixCache (DWARF size 0x10).
struct SkinMatrixCache {
    RwMatrixTag* aligned; // 0x00
    void* unaligned;      // 0x08 (SkinUnaligned)
};
VALIDATE_SIZE(SkinMatrixCache, 0x10);
VALIDATE_OFFSET(SkinMatrixCache, unaligned, 0x8);

// RwModuleInfo (DWARF size 0x08).
struct RwModuleInfo {
    int32 globalsOffset; // 0x00
    int32 numInstances;  // 0x04
};
VALIDATE_SIZE(RwModuleInfo, 0x8);
VALIDATE_OFFSET(RwModuleInfo, numInstances, 0x4);

// skin.h SkinGlobalPlatform (DWARF size 0x30; pipelines[4] at
// 0x00, lastHierarchyUsed 0x20, lastRenderFrame 0x28 — owned
// by skinmbr*.cpp, opaque here).
struct SkinGlobalPlatform {
    RxPipeline* pipelines[4];   // 0x00
    const void* lastHierarchyUsed; // 0x20
    uint32 lastRenderFrame;     // 0x28
    uint8 pad2C[4];
};
VALIDATE_SIZE(SkinGlobalPlatform, 0x30);
VALIDATE_OFFSET(SkinGlobalPlatform, lastHierarchyUsed, 0x20);
VALIDATE_OFFSET(SkinGlobalPlatform, lastRenderFrame, 0x28);

// skin.h:108 SkinGlobals (DWARF size 0x70).
struct SkinGlobals {
    int32 engineOffset;    // 0x00
    int32 atomicOffset;    // 0x04
    int32 geometryOffset;  // 0x08
    uint8 pad0C[4];
    SkinMatrixCache matrixCache; // 0x10
    uint32 numMatrices;    // 0x20
    uint8 pad24[4];
    RwFreeList* freeList;  // 0x28
    RwModuleInfo module;   // 0x30
    SkinGlobalPlatform platform; // 0x38
    SkinSplitData* skinSplitData; // 0x68
};
VALIDATE_SIZE(SkinGlobals, 0x70);
VALIDATE_OFFSET(SkinGlobals, atomicOffset, 0x4);
VALIDATE_OFFSET(SkinGlobals, geometryOffset, 0x8);
VALIDATE_OFFSET(SkinGlobals, matrixCache, 0x10);
VALIDATE_OFFSET(SkinGlobals, numMatrices, 0x20);
VALIDATE_OFFSET(SkinGlobals, freeList, 0x28);
VALIDATE_OFFSET(SkinGlobals, module, 0x30);
VALIDATE_OFFSET(SkinGlobals, platform, 0x38);
VALIDATE_OFFSET(SkinGlobals, skinSplitData, 0x68);

// Defined in skinmbr.cpp (0x894798, TERAMATI); unmangled.
extern "C" SkinGlobals _rpSkinGlobals;

// ---- the 33 rpskin.cpp functions ----------------------------
// Public entry points are unmangled C symbols in the binary.

extern "C" {
void RpSkinSetFreeListCreateParams(int32 blockSize,
                                   int32 numBlocksToPrealloc);
                                                        // 0x25D3D8
RwBool RpSkinPluginAttach();                            // 0x25D3FC
RpAtomic* RpSkinAtomicSetHAnimHierarchy(
    RpAtomic* atomic, RpHAnimHierarchy* hierarchy);     // 0x25DE78
RpHAnimHierarchy* RpSkinAtomicGetHAnimHierarchy(
    RpAtomic* atomic);                                  // 0x25DE8C
RpSkin* RpSkinGeometryGetSkin(RpGeometry* geometry);    // 0x25DEA0
RpGeometry* RpSkinGeometrySetSkin(RpGeometry* geometry,
                                  RpSkin* skin);        // 0x25DEB4
RpSkin* RpSkinCreate(uint32 numVertices, uint32 numBones,
                     RwMatrixWeights* vertexWeights,
                     uint32* vertexIndices,
                     RwMatrixTag* inverseMatrices);     // 0x25DF20
RpSkin* RpSkinDestroy(RpSkin* skin);                    // 0x25E1EC
uint32 RpSkinGetNumBones(RpSkin* skin);                 // 0x25E24C
RwMatrixWeights* RpSkinGetVertexBoneWeights(RpSkin* skin);
                                                        // 0x25E254
uint32* RpSkinGetVertexBoneIndices(RpSkin* skin);       // 0x25E25C
RwMatrixTag* RpSkinGetSkinToBoneMatrices(RpSkin* skin); // 0x25E264
RwBool RpSkinIsSplit(RpSkin* skin);                     // 0x25E26C
RpAtomic* RpSkinAtomicSetType(RpAtomic* atomic,
                              RpSkinType type);         // 0x25E27C
RpSkinType RpSkinAtomicGetType(RpAtomic* atomic);       // 0x25E2D4
} // extern "C"

RwMatrixTag* _rpSkinGetAlignedMatrixCache();            // 0x25D3EC

// File-static in the original (declared here like RwClump.h so
// the callback signatures are pinned; defined in RpSkin.cpp).
static void* SkinOpen(void* instance, int32 offset,
                      int32 size);                      // 0x25D4F0
static void* SkinClose(void* instance, int32 offset,
                       int32 size);                     // 0x25D5C0
static void* SkinAtomicConstructor(void* object, int32 offset,
                                   int32 size);         // 0x25D624
static void* SkinAtomicDestructor(void* object, int32 offset,
                                  int32 size);          // 0x25D638
static void* SkinAtomicCopy(void* dst, const void* src,
                            int32 offset, int32 size);  // 0x25D654
static RwStream* SkinAtomicRead(RwStream* stream,
                                int32 binaryLength, void* object,
                                int32 offsetInObject,
                                int32 sizeInObject);    // 0x25D66C
static RwStream* SkinAtomicWrite(RwStream* stream,
                                 int32 binaryLength,
                                 const void* object,
                                 int32 offsetInObject,
                                 int32 sizeInObject);   // 0x25D8A0
static int32 SkinAtomicGetSize(const void* object,
                               int32 offsetInObject,
                               int32 sizeInObject);     // 0x25D8A4
static int32 SkinAtomicAlways(void* object, int32 offset,
                              int32 size);              // 0x25D8AC
static int32 SkinAtomicRights(void* object, int32 offset,
                              int32 size,
                              uint32 extraData);        // 0x25D944
static void* SkinGeometryConstructor(void* object, int32 offset,
                                     int32 size);       // 0x25D9C0
static void* SkinGeometryDestructor(void* object, int32 offset,
                                    int32 size);        // 0x25D9D4
static void* SkinGeometryCopy(void* dst, const void* src,
                              int32 offset, int32 size); // 0x25DA58
static RwStream* SkinGeometryRead(RwStream* stream,
                                  int32 binaryLength, void* object,
                                  int32 offsetInObject,
                                  int32 sizeInObject);  // 0x25DA5C
static RwStream* SkinGeometryWrite(RwStream* stream,
                                   int32 binaryLength,
                                   const void* object,
                                   int32 offsetInObject,
                                   int32 sizeInObject); // 0x25DD1C
static int32 SkinGeometrySize(const void* object,
                              int32 offsetInObject,
                              int32 sizeInObject);      // 0x25DE10
static RpSkin* SkinCreate(uint32 numVertices, uint32 numBones,
                          uint32 numBonesUsed, uint32 maxWeights,
                          RwMatrixWeights* vertexWeights,
                          uint32* vertexIndices,
                          RwMatrixTag* inverseMatrices); // 0x25DF44
