#pragma once

#include "RwMeshOp.h" // canonical RpMesh / RpMeshHeader /
                      // RpBuildMesh / RpMaterialList /
                      // RwFreeList / RwModuleInfo / RwError
                      // layouts, reused as-is

// RwMesh — original RWMBR/SDK/world/bamesh.cpp (bamesh.h).
// All 15 ledger symbols of that TU (0x2BF67C..0x2C02C4)
// reimplemented in RwMesh.cpp from the arm64 disassembly/DWARF
// of the locked target (libGTASA.so SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device (verified only
// by Farhan after a real-device test). Claims are TERAMATI
// (DWARF/disassembly of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Module state (TERAMATI): meshModule {globalsOffset,
// numInstances} at 0x89B1A8 (defined in RwMesh.cpp; the
// in-flight RwMeshOp.cpp/test_rw_mesh_op.cpp still declare /
// stub it — dedupe at integration) and a file-static
// RwFreeList* for RpBuildMesh at 0x89B1B0 (name INFERENSI).
// The globals block at RwEngineInstance +
// meshModule.globalsOffset is rpMeshGlobals (size 0x38,
// layout in RwMesh.cpp): int16 nextSerialNum at +0x00,
// meshFlagsToPrimType bytes at +0x10, primTypeToMeshFlags
// bytes at +0x2F. Engine function pointers (TERAMATI offsets,
// INFERENSI names): +0x248 malloc, +0x250 free, +0x258
// realloc, +0x268 freeListAlloc, +0x270 freeListFree.
//
// The void* object argument of _rpMeshRead/_rpMeshWrite/
// _rpMeshSize is an RpGeometry (type byte 7) or RpWorld
// (type byte 8); byte +0x13 bit 0 (top byte of the flags word
// at +0x10, INFERENSI) selects native index storage.
//
// Quirks preserved verbatim (TERAMATI, details in RwMesh.cpp):
// - _rpMeshHeaderCreate and _rpMeshRead store indexBuffer = 0
//   through the fresh allocation before any null check.
// - _rpMeshDestroy frees nothing when every header field is
//   zero (the shared null mesh header), yet returns 1.
// - _rpBuildMeshAddTriangle grows the triangle buffer by
//   exactly one triangle per call.
// - _rpMeshWrite iterates meshes at header+0x18, ignoring
//   firstMeshOffset; _rpMeshHeaderForAllMeshes honours it.
// - _rpMeshRead allocates 0x28 bytes per mesh (mesh is 0x20),
//   leaks the header on stream failure, and for non-native
//   objects of an unexpected type (or type 7 with the native
//   bit set) never reads nor advances past the indices.
// - _rpMeshOpen stores globalsOffset even when free-list
//   creation fails and returns null instead of the instance.

// --- bamesh.cpp ---------------------------------------------------
void _rpMeshHeaderDestroy(RpMeshHeader* meshHeader); // 0x2BF67C
RpMeshHeader* _rpMeshHeaderCreate(uint32 size);        // 0x2BF6BC
void* _rpMeshClose(void* instance, int32 offset,
                   int32 size);                        // 0x2BF6E8
void* _rpMeshOpen(void* instance, int32 offset,
                  int32 size);                         // 0x2BF734
RpBuildMesh* _rpBuildMeshCreate(uint32 numTriangles);  // 0x2BF88C
RwBool _rpBuildMeshDestroy(RpBuildMesh* buildMesh);    // 0x2BF978
RwBool _rpMeshDestroy(RpMeshHeader* meshHeader);       // 0x2BF9D8
RpBuildMesh* _rpBuildMeshAddTriangle(RpBuildMesh* buildMesh,
                                     RpMaterial* material,
                                     int32 vert1, int32 vert2,
                                     int32 vert3);     // 0x2BFA48
RpMeshHeader* _rpMeshHeaderForAllMeshes(
    RpMeshHeader* meshHeader, RpMeshCallBack callBack,
    void* data);                                       // 0x2BFB5C
RwStream* _rpMeshWrite(const RpMeshHeader* meshHeader,
                       const void* object, RwStream* stream,
                       const RpMaterialList* matList); // 0x2BFBCC
int32 GetMeshPriority(const RpMesh* mesh);             // 0x2BFDD8
int32 MeshSorter(const void* mesh1, const void* mesh2);// 0x2BFE40
RpMeshHeader* _rpMeshRead(RwStream* stream,
                          const void* object,
                          const RpMaterialList* matList);
                                                       // 0x2BFF1C
int32 _rpMeshSize(const RpMeshHeader* meshHeader,
                  const void* object);                 // 0x2C0258
int16 _rpMeshGetNextSerialNumber();                   // 0x2C02C4
