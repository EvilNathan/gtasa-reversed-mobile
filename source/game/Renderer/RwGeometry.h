#pragma once

#include "../Peds/ClothesBuilder.h" // canonical (minimal) RpGeometry /
                                    // RpMorphTarget / RpTriangle /
                                    // RpMaterial / RwSphere / RwV3d /
                                    // RwRGBA / RwTexCoords / RwObject
                                    // layouts, reused as-is

// RwGeometry — original RWMBR/SDK/world/bageomet.cpp (bageomet.h).
// All 29 ledger symbols of that TU (0x2BC29C..0x2BD900)
// reimplemented in RwGeometry.cpp from the arm64 disassembly/DWARF
// of the locked target (libGTASA.so SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device (verified only
// by Farhan after a real-device test). Claims are TERAMATI
// (DWARF/disassembly of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Layouts (TERAMATI, DWARF): RpGeometry size 0xA8 (object 0x00,
// flags 0x10, lockedSinceLastInst 0x14, refCount 0x16,
// numTriangles 0x18, numVertices 0x1C, numMorphTargets 0x20,
// numTexCoordSets 0x24, matList 0x28 {materials 0x28,
// numMaterials 0x30, space 0x34}, triangles 0x38, preLitLum
// 0x40, texCoords[8] 0x48, vertexBuffer 0x88, mesh 0x90,
// repEntry 0x98, morphTarget 0xA0) — pinned by ClothesBuilder.h.
// RpMorphTarget size 0x28 (parentGeom 0x00, boundingSphere
// 0x08, verts 0x18, normals 0x20), RpTriangle size 0x08
// (vertIndex[3] 0x00, matIndex 0x06) — also ClothesBuilder.h.
// RpMaterialList (size 0x10) and RwBBox (size 0x18, sup 0x00,
// inf 0x0C) are defined by Renderer/RwWorldObj.h, so they stay
// incomplete here and are reached by offset (dedupe at
// integration; do not include RwWorldObj.h next to this header
// until one definition wins). RwPluginRegistry (size 0x20) and
// RwError (size 0x08) live in Renderer/RwTexture.h, same deal.
//
// Module state (TERAMATI): geometryModule {globalsOffset,
// numInstances} (split .0/.1 in the binary; only numInstances
// is touched here); geometryTKList is an RwPluginRegistry
// static (sizeOfStruct = origSizeOfStruct = 0xA8, rest zero).
// Engine function pointers (TERAMATI offsets, INFERENSI names):
// +0x248 malloc, +0x250 free, +0x258 realloc.
//
// Quirks preserved verbatim (TERAMATI):
// - RpGeometryTransform/RpGeometryCreateSpace dereference or
//   unlock the geometry before any null check.
// - RpGeometryAddMorphTargets fixup loop covers morph targets
//   [0, numMorphTargets-1): the last entry's verts/normals are
//   never (re)computed, so a freshly created geometry's
//   morphTarget[0].verts/normals are uninitialized heap bytes.
// - RpGeometryCreate leaks the block when material-list init
//   fails; RpGeometryStreamRead leaks the geometry when the
//   material chunk (type 8) is missing.
// - RpGeometryStreamRead reads numVertices*24 bytes into verts
//   when both hasVerts and hasNormals are set, then reads
//   another numVertices*12 into normals.
// - RpGeometryDestroy returns whatever the engine free
//   returns; RpGeometryUnlock never clears lockedSinceLastInst.
//
// RpMorphTargetCalcBoundingSphere scales the radius by
// 1.001f (.rodata 0x71A1CC, TERAMATI).
//
// BELUM TERBUKTI: exact source spellings of the inlined
// struct-size computation and the RwGlobals field names at
// +0x248..+0x258.

using RwBool = int32; // RenderWare boolean

struct RwStream;         // incomplete here
struct RwMatrixTag;      // bamatrix.h, size 0x40 (Maths/Quaternion.h)
struct RwPluginRegistry; // batkreg.h, size 0x20 (Renderer/RwTexture.h)
struct RwError;          // baerr.h, size 0x08 (Renderer/RwTexture.h)
struct RwResEntry;       // incomplete here
struct RpMaterialList;   // bamatlst.h, size 0x10 (Renderer/RwWorldObj.h)
struct RwBBox;           // babbox.h, size 0x18 (Renderer/RwWorldObj.h)
struct RwSurfaceProperties; // batypes.h, size 0x0C, incomplete here
struct RpBuildMesh;      // bamesh.h, incomplete here

// RpMesh (bamesh.h:184, size 0x20, DWARF).
struct RpMesh {
    uint16* indices;      // 0x00
    uint32 numIndices;    // 0x08
    uint32 pad0C;         // 0x0C
    RpMaterial* material; // 0x10
    uint32 indexOffset;   // 0x18
    uint32 pad1C;         // 0x1C
};
VALIDATE_SIZE(RpMesh, 0x20);
VALIDATE_OFFSET(RpMesh, numIndices, 0x8);
VALIDATE_OFFSET(RpMesh, material, 0x10);
VALIDATE_OFFSET(RpMesh, indexOffset, 0x18);

// RpMeshHeader (bamesh.h:198, size 0x18, DWARF).
struct RpMeshHeader {
    uint32 flags;              // 0x00
    uint16 numMeshes;          // 0x04
    uint16 serialNum;          // 0x06
    uint32 totalIndicesInMesh; // 0x08
    uint32 firstMeshOffset;    // 0x0C
    void* indexBuffer;         // 0x10
};
VALIDATE_SIZE(RpMeshHeader, 0x18);
VALIDATE_OFFSET(RpMeshHeader, numMeshes, 0x4);
VALIDATE_OFFSET(RpMeshHeader, totalIndicesInMesh, 0x8);
VALIDATE_OFFSET(RpMeshHeader, indexBuffer, 0x10);

// RpGeometryChunkInfo (bageomet.h:217, size 0x10, DWARF).
struct RpGeometryChunkInfo {
    int32 format;          // 0x00
    int32 numTriangles;    // 0x04
    int32 numVertices;     // 0x08
    int32 numMorphTargets; // 0x0C
};
VALIDATE_SIZE(RpGeometryChunkInfo, 0x10);
VALIDATE_OFFSET(RpGeometryChunkInfo, numTriangles, 0x4);
VALIDATE_OFFSET(RpGeometryChunkInfo, numMorphTargets, 0xC);

using RpMaterialCallBack = RpMaterial* (*)(RpMaterial*, void*);
using RpMeshCallBack = RpMesh* (*)(RpMesh*, RpMeshHeader*, void*);
using RwPluginObjectConstructor = void* (*)(void*, int32, int32);
using RwPluginObjectDestructor = void* (*)(void*, int32, int32);
using RwPluginObjectCopy = void* (*)(void*, const void*, int32, int32);
using RwPluginDataChunkReadCallBack =
    RwStream* (*)(RwStream*, int32, void*, int32, int32);
using RwPluginDataChunkWriteCallBack =
    RwStream* (*)(RwStream*, int32, const void*, int32, int32);
using RwPluginDataChunkGetSizeCallBack =
    int32 (*)(const void*, int32, int32);
using RwPluginDataChunkAlwaysCallBack = int32 (*)(void*, int32, int32);

// --- bageomet.cpp ---------------------------------------------------
void* _rpGeometryOpen(void* instance, int32 offset,
                      int32 size);                    // 0x2BC29C
void* _rpGeometryClose(void* instance, int32 offset,
                       int32 size);                   // 0x2BC2B0
void* _rpGeometryGetTKListFirstRegEntry();            // 0x2BC2C4
RpGeometry* RpGeometryTransform(RpGeometry* geometry,
                                const RwMatrixTag* matrix); // 0x2BC2D4
RpGeometry* RpGeometryLock(RpGeometry* geometry,
                           int32 lockMode);           // 0x2BC3C0
const RpMorphTarget* RpMorphTargetCalcBoundingSphere(
    const RpMorphTarget* morphTarget,
    RwSphere* boundingSphere);                        // 0x2BC400
RpGeometry* RpGeometryUnlock(RpGeometry* geometry);   // 0x2BC590
RwBool RpGeometryDestroy(RpGeometry* geometry);       // 0x2BC668
RpGeometry* RpGeometryCreateSpace(float radius);      // 0x2BC740
RpGeometry* RpGeometryCreate(int32 numVertices, int32 numTriangles,
                             uint32 format);          // 0x2BC7A8
int32 RpGeometryAddMorphTargets(RpGeometry* geometry,
                                int32 numToAdd);      // 0x2BC9E4
int32 RpGeometryAddMorphTarget(RpGeometry* geometry); // 0x2BCBAC
RpGeometry* RpGeometryRemoveMorphTarget(RpGeometry* geometry,
                                        int32 morphTarget); // 0x2BCBB4
void RpGeometryTriangleSetVertexIndices(
    const RpGeometry* geometry, RpTriangle* triangle,
    uint16 vert1, uint16 vert2, uint16 vert3);        // 0x2BCDB8
RpGeometry* RpGeometryTriangleSetMaterial(
    RpGeometry* geometry, RpTriangle* triangle,
    RpMaterial* material);                            // 0x2BCDC8
void RpGeometryTriangleGetVertexIndices(
    const RpGeometry* geometry, const RpTriangle* triangle,
    uint16* vert1, uint16* vert2, uint16* vert3);     // 0x2BCE30
RpMaterial* RpGeometryTriangleGetMaterial(
    const RpGeometry* geometry,
    const RpTriangle* triangle);                      // 0x2BCE58
RpGeometry* RpGeometryForAllMaterials(
    RpGeometry* geometry, RpMaterialCallBack callBack,
    void* data);                                      // 0x2BCE78
const RpGeometry* RpGeometryForAllMeshes(
    const RpGeometry* geometry, RpMeshCallBack callBack,
    void* data);                                      // 0x2BCEE0
RpGeometry* _rpGeometryAddRef(RpGeometry* geometry);  // 0x2BCF14
int32 RpGeometryRegisterPlugin(
    int32 size, uint32 pluginID,
    RwPluginObjectConstructor constructCB,
    RwPluginObjectDestructor destructCB,
    RwPluginObjectCopy copyCB);                       // 0x2BCF24
RwBool RpGeometryRegisterPluginStream(
    uint32 pluginID, RwPluginDataChunkReadCallBack readCB,
    RwPluginDataChunkWriteCallBack writeCB,
    RwPluginDataChunkGetSizeCallBack getSizeCB);      // 0x2BCF5C
RwBool RpGeometrySetStreamAlwaysCallBack(
    uint32 pluginID,
    RwPluginDataChunkAlwaysCallBack alwaysCB);        // 0x2BCF8C
int32 RpGeometryGetPluginOffset(uint32 pluginID);     // 0x2BCFAC
RwBool RpGeometryValidatePlugins(
    const RpGeometry* geometry);                      // 0x2BCFC4
int32 RpGeometryStreamGetSize(
    const RpGeometry* geometry);                      // 0x2BCFCC
const RpGeometry* RpGeometryStreamWrite(
    const RpGeometry* geometry, RwStream* stream);    // 0x2BD130
RpGeometry* RpGeometryStreamRead(RwStream* stream);   // 0x2BD4F8
RpGeometryChunkInfo* _rpGeometryChunkInfoRead(
    RwStream* stream, RpGeometryChunkInfo* chunkInfo,
    int32* size);                                     // 0x2BD870
