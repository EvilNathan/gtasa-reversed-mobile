#pragma once

#include "../../core/Types.h"

// RxOpenGLMeshInstanceData — original RWMBR/SDK/world/pipe/p2/mbr/
// openglpipe.h:47 (DWARF), body DrawStored in openglpipe.cpp at
// 0x2CD634 (116 bytes) in the locked arm64 target (SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device
// (verified only by Farhan after a real-device test).
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// This is the canonical definition of the struct. CONFLICT for
// the coordinator: CustomBuildingPipeline.cpp,
// CustomBuildingDNPipeline.cpp and CustomCarEnvMapPipeline.cpp
// each carry a local minimal `struct RxOpenGLMeshInstanceData
// { void DrawStored(); };` and their headers only forward-
// declare it; those TUs should include this header instead
// (not edited here, worker scope is this file trio only).
// Their tests likewise define a local stub struct.
//
// Layout (TERAMATI, DWARF openglpipe.h:47-76, size 0x58):
//   primType       RwUInt32   0x00
//   vertexDesc     RwUInt32   0x04
//   vertexStride   RwUInt32   0x08
//   numVertices    RwUInt32   0x0C
//   vertexDataSize RwUInt32   0x10  (pad 0x14..0x17)
//   emuArrayRef    u_native   0x18
//   minVertexIdx   RwUInt32   0x20  (pad 0x24..0x27)
//   vertexBufferRef u_native  0x28
//   indexBufferRef u_native   0x30
//   indexOffset    RwUInt32   0x38
//   numIndices     RwUInt32   0x3C
//   indexData      RwUInt16*  0x40
//   material       RpMaterial* 0x48
//   vertexAlpha    RwBool     0x50  (pad 0x54..0x57)
// u_native is `long long unsigned int` (DWARF arch64define.h:25),
// RwUInt32 `unsigned int`, RwBool = RwInt32 (ostypes.h:28/36).

using RwUInt32 = uint32;
using RwUInt16 = uint16;
using RwBool = int32;
using u_native = unsigned long long;

struct RpMaterial; // RenderWare, incomplete here

struct RxOpenGLMeshInstanceData {
    RwUInt32 primType;       // 0x00
    RwUInt32 vertexDesc;     // 0x04
    RwUInt32 vertexStride;   // 0x08
    RwUInt32 numVertices;    // 0x0C
    RwUInt32 vertexDataSize; // 0x10
    u_native emuArrayRef;    // 0x18
    RwUInt32 minVertexIdx;   // 0x20
    u_native vertexBufferRef; // 0x28
    u_native indexBufferRef;  // 0x30
    RwUInt32 indexOffset;    // 0x38
    RwUInt32 numIndices;     // 0x3C
    RwUInt16* indexData;     // 0x40
    RpMaterial* material;    // 0x48
    RwBool vertexAlpha;      // 0x50

    // 0x2CD634: _ZN24RxOpenGLMeshInstanceData10DrawStoredEv
    // Behaviour (TERAMATI): two blend gates, then a tail call
    // into the emu array drawer. Returns without drawing when
    // (skipBlendRender && emu_InternalBlendEnabled) or when
    // (skipNonblendRender && !emu_InternalBlendEnabled); note
    // the quirk that skipNonblendRender is not even read on
    // the first gate, while skipBlendRender and
    // emu_InternalBlendEnabled are both read up front.
    // Draw paths (TERAMATI):
    // - vertexBufferRef == 0:
    //     emu_ArraysDrawStored(emuArrayRef, primType)
    // - vertexBufferRef != 0 && indexBufferRef == 0:
    //     emu_ArraysDrawStored(vertexBufferRef, primType)
    // - both refs non-zero:
    //     emu_ArraysDrawStoredSeparate(indexBufferRef,
    //         vertexBufferRef, primType, indexOffset,
    //         numIndices)
    // No other member is read; nothing is written.
    void DrawStored();
};

VALIDATE_SIZE(RxOpenGLMeshInstanceData, 0x58);
VALIDATE_OFFSET(RxOpenGLMeshInstanceData, primType, 0x00);
VALIDATE_OFFSET(RxOpenGLMeshInstanceData, vertexDesc, 0x04);
VALIDATE_OFFSET(RxOpenGLMeshInstanceData, vertexStride, 0x08);
VALIDATE_OFFSET(RxOpenGLMeshInstanceData, numVertices, 0x0C);
VALIDATE_OFFSET(RxOpenGLMeshInstanceData, vertexDataSize, 0x10);
VALIDATE_OFFSET(RxOpenGLMeshInstanceData, emuArrayRef, 0x18);
VALIDATE_OFFSET(RxOpenGLMeshInstanceData, minVertexIdx, 0x20);
VALIDATE_OFFSET(RxOpenGLMeshInstanceData, vertexBufferRef, 0x28);
VALIDATE_OFFSET(RxOpenGLMeshInstanceData, indexBufferRef, 0x30);
VALIDATE_OFFSET(RxOpenGLMeshInstanceData, indexOffset, 0x38);
VALIDATE_OFFSET(RxOpenGLMeshInstanceData, numIndices, 0x3C);
VALIDATE_OFFSET(RxOpenGLMeshInstanceData, indexData, 0x40);
VALIDATE_OFFSET(RxOpenGLMeshInstanceData, material, 0x48);
VALIDATE_OFFSET(RxOpenGLMeshInstanceData, vertexAlpha, 0x50);

// Externals (TERAMATI addresses/types from DWARF + GOT/PLT
// relocations; defined elsewhere, not in this TU):
extern bool skipBlendRender;       // 0x89B350, openglpipe.cpp:290
extern bool skipNonblendRender;    // 0x89B351 (adjacent byte)
extern bool emu_InternalBlendEnabled; // 0x891178, ImplInternal.cpp:34

// 0x2503B8: _Z20emu_ArraysDrawStoredyj
void emu_ArraysDrawStored(unsigned long long arrayRef,
                          unsigned int primType);
// 0x2504A0: _Z28emu_ArraysDrawStoredSeparateyyjjj
void emu_ArraysDrawStoredSeparate(unsigned long long indexRef,
                                  unsigned long long vertexRef,
                                  unsigned int primType,
                                  unsigned int indexOffset,
                                  unsigned int numIndices);
