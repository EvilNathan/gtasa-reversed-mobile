// SkinMBR.cpp — see SkinMBR.h. Bodies from the arm64
// disassembly of RWMBR/SDK/plugin/skin2/mbr/skinmbr.cpp in
// the locked target (0x25BACC..0x25CA20). Status: reversed,
// NOT verified.

#include "SkinMBR.h"

#include <cmath>
#include <cstdlib>
#include <cstring>

// File-static forward declarations (moved from SkinMBR.h;
// definitions below in this TU).
static RwBool openglSkinAllInOneAtomicInstanceCB(
    void* object, RxOpenGLMeshInstanceData* instancedMesh,
    int32 instanceDLandVA, int32 reinstance); // 0x25BFE8
static RwBool openglSkinAllInOneAtomicReinstanceCB(
    void* object, RwResEntry* resEntry,
    const RpMeshHeader* meshHeader, int32 instanceDLandVA,
    RxOpenGLAllInOneInstanceCallBack instanceCB); // 0x25C690
static void SetBones(const RpHAnimHierarchy* hierarchy,
                     const RwMatrixTag* matrices); // 0x25C978

// --- externals (exact original mangling) ---
extern "C" void* RwEngineInstance; // 0x89A358
struct RwError; // baerr.h, size 0x08 (Renderer/RwTexture.h)
struct RxNodeDefinition; // name is the first field
struct RxPipelineNode;   // p2core.h, size 0x50 (P2Core.h)

RxPipeline* RxPipelineCreate();
void _rxPipelineDestroy(RxPipeline* pipeline);
RxPipeline* RxPipelineLock(RxPipeline* pipeline);
RxPipeline* RxLockedPipeUnlock(RxPipeline* pipeline);
RxPipeline* RxLockedPipeAddFragment(RxPipeline* pipeline,
                                    uint32* clusterSlots,
                                    RxNodeDefinition* node, ...);
RxNodeDefinition* RxNodeDefinitionGetOpenGLAtomicAllInOne();
RxPipelineNode* RxPipelineFindNodeByName(RxPipeline* pipeline,
                                         const char* name,
                                         RxPipelineNode* node,
                                         int32* index);
void RxOpenGLAllInOneSetInstanceCallBack(
    RxPipelineNode* node,
    RxOpenGLAllInOneInstanceCallBack instanceCB);
void RxOpenGLAllInOneSetReinstanceCallBack(
    RxPipelineNode* node,
    RxOpenGLAllInOneReinstanceCallBack reinstanceCB);
RxOpenGLAllInOneReinstanceCallBack
RxOpenGLAllInOneGetReinstanceCallBack(RxPipelineNode* node);
void RxOpenGLAllInOneSetRenderCallBack(
    RxPipelineNode* node,
    RxOpenGLAllInOneRenderCallBack renderCB);
RwBool RwStreamFindChunk(RwStream* stream, uint32 type,
                         uint32* length, uint32* version);
uint32 RwStreamRead(RwStream* stream, void* buffer, uint32 length);
RwStream* RwStreamWrite(RwStream* stream, const void* buffer,
                        uint32 length);
RwStream* RwStreamReadInt32(RwStream* stream, int32* ints,
                            uint32 numBytes);
RwStream* RwStreamWriteInt32(RwStream* stream, const int32* ints,
                             uint32 numBytes);
RwStream* _rwStreamWriteVersionedChunkHeader(RwStream* stream,
                                              int32 type,
                                              int32 size,
                                              uint32 version,
                                              uint32 buildNum);
void* RwMemNative32(void* mem, uint32 size);
int32 _rwerror(int32 code, ...);
void RwErrorSet(RwError* error);
void _rpSkinPrepareAtomicMatrix(RpAtomic* atomic, RpSkin* skin,
                                RpHAnimHierarchy* hierarchy);
void _rpSkinGenericMatrixBlend(int32 numVertices,
                               const RwMatrixWeights* weights,
                               const uint32* indices,
                               const RwMatrixTag* matrices,
                               uint8* dst, const RwV3d* verts,
                               uint8* dstNormals,
                               const RwV3d* normals,
                               uint32 stride);
void _rxOpenGLAllInOneAtomicInstanceVertexArray(
    RxOpenGLMeshInstanceData* instancedMesh,
    const RpAtomic* atomic, const RpGeometry* geometry,
    int32 flags, int32 numTexCoordSets, int32 reinstance,
    uint8* vertexData, RwRGBA* nightColours, RwRGBA* dayColours)
    asm("_Z42_rxOpenGLAllInOneAtomicInstanceVertexArrayP24RxOpenGL"
        "MeshInstanceDataPK8RpAtomicPK10RpGeometry14RpGeometryFlag"
        "iiPhP6RwRGBASA_");
void emu_ArraysReset();
void* emu_ArraysLock(unsigned long long arrayRef);
void emu_ArraysUnlock(unsigned long long arrayRef);
void emu_ArraysVertexAttrib(uint32 index, int32 size, uint32 type,
                            uint8 normalized, int32 offset);
void emu_ArraysVertex(void* vertexData, uint32 numVertices,
                      uint32 vertexDataSize, uint32 vertexStride);
void emu_ArraysIndices(void* indexData, uint32 type,
                       uint32 numIndices);
unsigned long long emu_ArraysStore(uint8 skipGPU,
                                   uint8 shareVertex);
void emu_SkinSetMatrices(float* matrices, int32 numBones);

// --- module state (TERAMATI addresses/initial values) ---
SkinGlobals _rpSkinGlobals asm("_rpSkinGlobals"); // 0x894798
int32 UseGpuSkinning = 1;              // 0x8521E4
static RxOpenGLAllInOneReinstanceCallBack
    openglDefaultReinstanceCB; // 0x894808

template <typename T>
static T& At(void* base, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
template <typename T>
static const T& At(const void* base, int32 offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

// Engine function pointers (TERAMATI offsets, INFERENSI names):
// +0x248 malloc, +0x268 freeListAlloc. renderFrame is the
// uint16 at +0x10.
template <typename Fn>
static Fn EngineFn(int32 offset) {
    return *reinterpret_cast<Fn*>(
        static_cast<char*>(RwEngineInstance) + offset);
}
using MallocFn = void* (*)(uint32 size);
using FreeListAllocFn = void* (*)(RwFreeList* freeList);

static RpSkin* GeometrySkinSlot(const RpGeometry* geometry) {
    return At<RpSkin*>(geometry, _rpSkinGlobals.geometryOffset);
}
// rpGEOMETRYNATIVE: bit 0 of the flags byte at geometry+0x13.
static bool GeometryIsNative(const RpGeometry* geometry) {
    return (At<uint8>(geometry, 0x13) & 1) != 0;
}

// --- skinmbr.cpp -------------------------------------------------

bool UseSkinning(const RpGeometry* geometry) { // 0x25BACC
    RpSkin* skin = RpSkinGeometryGetSkin(
        const_cast<RpGeometry*>(geometry));
    if (!skin)
        return false;
    if (static_cast<int32>(skin->boneData.numBones) > RQMaxBones)
        return false;
    return UseGpuSkinning != 0;
}

RwBool _rpSkinPipelinesDestroy() { // 0x25BB1C
    for (int32 i = 0; i < 4; i++) {
        RxPipeline*& pipeline = _rpSkinGlobals.platform.pipelines[i];
        if (pipeline) {
            _rxPipelineDestroy(pipeline);
            pipeline = nullptr;
        }
    }
    return 1;
}

extern "C" RpGeometry* _rpSkinInitialize(
    RpGeometry* geometry) { // 0x25BB80
    RpSkin* skin = GeometrySkinSlot(geometry);
    if (!skin || GeometryIsNative(geometry))
        return geometry;
    skin->platformData.maxWeights = 1;
    uint32* indices = skin->vertexMaps.matrixIndices;
    RwMatrixWeights* weights = skin->vertexMaps.matrixWeights;
    for (int32 v = 0; v < geometry->numVertices; v++) {
        float* w = &weights[v].w0;
        int32* bits = reinterpret_cast<int32*>(w);
        if (bits[0] > 0x3F7FFFFF)
            continue; // w0 ~ 1: no sort, no raise (quirk)
        // Bubble-sort descending by signed bit pattern,
        // swapping the index bytes along.
        uint8* indexBytes =
            reinterpret_cast<uint8*>(&indices[v]);
        bool swapped;
        do {
            swapped = false;
            for (int32 k = 0; k < 3; k++) {
                if (bits[k] < bits[k + 1]) {
                    const int32 tmpBits = bits[k];
                    bits[k] = bits[k + 1];
                    bits[k + 1] = tmpBits;
                    const uint8 tmpIndex = indexBytes[k];
                    indexBytes[k] = indexBytes[k + 1];
                    indexBytes[k + 1] = tmpIndex;
                    swapped = true;
                }
            }
        } while (swapped);
        uint32 raise = 2; // even if w1..w3 are all zero
        if (bits[2] >= 1)
            raise = 3;
        if (bits[3] >= 1)
            raise = 4;
        if (skin->platformData.maxWeights < raise)
            skin->platformData.maxWeights = raise;
    }
    return geometry;
}

extern "C" RpGeometry* _rpSkinDeinitialize(
    RpGeometry* geometry) { // 0x25BCC4
    if (GeometryIsNative(geometry)) {
        RpSkin* skin = GeometrySkinSlot(geometry);
        std::free(skin->boneData.invBoneToSkinMat);
        skin->boneData.invBoneToSkinMat = nullptr;
    }
    return geometry;
}

static int32 NativeSize(const RpSkin* skin) {
    // 0x14 | (numBones << 6), shift truncated to 26 bits.
    return static_cast<int32>(
        0x14 | ((skin->boneData.numBones & 0x3FFFFFF) << 6));
}

int32 _rpSkinGeometryNativeSize(
    const RpGeometry* geometry) { // 0x25BD08
    return NativeSize(GeometrySkinSlot(geometry));
}

RwStream* _rpSkinGeometryNativeWrite(
    RwStream* stream, const RpGeometry* geometry) { // 0x25BD28
    const RpSkin* skin = GeometrySkinSlot(geometry);
    const int32 size = NativeSize(skin);
    if (!_rwStreamWriteVersionedChunkHeader(stream, 1, size - 12,
                                            0x36003, 0xFFFF))
        return nullptr;
    int32 version = 2;
    if (!RwStreamWriteInt32(stream, &version, 4))
        return nullptr;
    if (!RwStreamWriteInt32(
            stream, reinterpret_cast<const int32*>(skin), 4))
        return nullptr;
    return RwStreamWrite(stream, skin->boneData.invBoneToSkinMat,
                         skin->boneData.numBones << 6)
               ? stream
               : nullptr;
}

RwStream* _rpSkinGeometryNativeRead(RwStream* stream,
                                    RpGeometry* geometry) {
    // 0x25BDDC
    uint32 length, version;
    if (!RwStreamFindChunk(stream, 1, &length, &version))
        return nullptr;
    if (((version - 0x34000) >> 2) >= 0x801) {
        int32 error[2] = {0, _rwerror(
                                 static_cast<int32>(0x80000004))};
        RwErrorSet(reinterpret_cast<RwError*>(error));
        return nullptr;
    }
    int32 nativeVersion;
    if (!RwStreamReadInt32(stream, &nativeVersion, 4) ||
        nativeVersion != 2)
        return nullptr;
    RpSkin* skin = static_cast<RpSkin*>(
        EngineFn<FreeListAllocFn>(0x268)(_rpSkinGlobals.freeList));
    std::memset(skin, 0, sizeof(RpSkin));
    if (!RwStreamReadInt32(stream, reinterpret_cast<int32*>(skin),
                           4))
        return nullptr; // skin leaked (quirk)
    skin->boneData.invBoneToSkinMat =
        static_cast<RwMatrixTag*>(std::malloc(
            static_cast<size_t>(skin->boneData.numBones) << 6));
    if (!RwStreamRead(stream, skin->boneData.invBoneToSkinMat,
                      skin->boneData.numBones << 6))
        return nullptr;
    RwMemNative32(skin->boneData.invBoneToSkinMat,
                  skin->boneData.numBones << 6);
    RpSkinGeometrySetSkin(geometry, skin);
    return stream;
}

RxPipeline* _rpSkinOpenGLPipelineCreate(
    RpSkinType type,
    void (*renderCB)(RwResEntry*, void*, uint8,
                     uint32)) { // 0x25BF10
    RxPipeline* pipeline = RxPipelineCreate();
    if (!pipeline)
        return nullptr;
    At<int32>(pipeline, 0x40) = 0x116; // pluginId
    At<int32>(pipeline, 0x44) = type;  // pluginData
    RxPipeline* locked = RxPipelineLock(pipeline);
    if (!locked) {
        _rxPipelineDestroy(pipeline);
        return nullptr;
    }
    RxNodeDefinition* nodeDef =
        RxNodeDefinitionGetOpenGLAtomicAllInOne();
    RxLockedPipeAddFragment(locked, nullptr, nodeDef, nullptr);
    if (!RxLockedPipeUnlock(locked)) {
        _rxPipelineDestroy(pipeline);
        return nullptr;
    }
    RxPipelineNode* node = RxPipelineFindNodeByName(
        pipeline, At<const char*>(nodeDef, 0), nullptr, nullptr);
    RxOpenGLAllInOneSetInstanceCallBack(
        node, openglSkinAllInOneAtomicInstanceCB);
    openglDefaultReinstanceCB =
        RxOpenGLAllInOneGetReinstanceCallBack(node);
    RxOpenGLAllInOneSetReinstanceCallBack(
        node, openglSkinAllInOneAtomicReinstanceCB);
    if (renderCB)
        RxOpenGLAllInOneSetRenderCallBack(node, renderCB);
    return pipeline;
}

static RwBool openglSkinAllInOneAtomicInstanceCB(
    void* object, RxOpenGLMeshInstanceData* instancedMesh,
    int32 /*instanceDLandVA*/, int32 reinstance) { // 0x25BFE8
    RpAtomic* atomic = static_cast<RpAtomic*>(object);
    RpGeometry* geometry = atomic->geometry;
    const uint32 flags = geometry->flags;
    const int32 numTexCoordSets = geometry->numTexCoordSets;
    instancedMesh->vertexDesc = flags;

    if (flags & 0x1000000) { // native geometry
        instancedMesh->emuArrayRef = 0;
        instancedMesh->vertexBufferRef =
            reinterpret_cast<u_native>(geometry->vertexBuffer);
    } else if (reinstance &&
               (geometry->lockedSinceLastInst & 0xFFF) == 0) {
        // Skip instancing, still upload bones below.
    } else {
        uint8* vertexData;
        uint32 skinOffset = 0;
        int32 useShortWeights = 0;
        if (reinstance) {
            vertexData = static_cast<uint8*>(
                emu_ArraysLock(instancedMesh->emuArrayRef));
            if (UseSkinning(geometry))
                skinOffset = instancedMesh->vertexStride - 8;
        } else {
            emu_ArraysReset();
            emu_ArraysVertexAttrib(0, 3, 0x1406, 0, 0);
            instancedMesh->vertexStride = 12;
            if (flags & 0x10) { // normals
                emu_ArraysVertexAttrib(2, 3, 0x1406, 0, 12);
                instancedMesh->vertexStride += 12;
            }
            if (flags & 0x8) { // prelit colours
                emu_ArraysVertexAttrib(
                    3, 4, 0x1401, 1, instancedMesh->vertexStride);
                instancedMesh->vertexStride += 4;
            }
            int32 texCoordShift;
            if (RwHackNoCompressedTexCoords) {
                emu_ArraysVertexAttrib(
                    1, 2, 0x1406, 0, instancedMesh->vertexStride);
                texCoordShift = 3;
            } else {
                emu_ArraysVertexAttrib(
                    1, 2, 0x1403, 0, instancedMesh->vertexStride);
                texCoordShift = 2;
            }
            instancedMesh->vertexStride +=
                static_cast<uint32>(numTexCoordSets
                                    << texCoordShift);
            if (UseSkinning(geometry)) {
                RpSkin* skin = RpSkinGeometryGetSkin(geometry);
                if (skin->vertexMaps.maxWeights == 4) {
                    const RwMatrixWeights* weights =
                        RpSkinGetVertexBoneWeights(skin);
                    float maxW3 = 0.0f;
                    for (uint32 i = 0;
                         i < instancedMesh->numVertices; i++)
                        maxW3 = std::fmax(weights[i].w3, maxW3);
                    useShortWeights = maxW3 >= 0.07f;
                }
                const int32 components = 3 + useShortWeights;
                emu_ArraysVertexAttrib(
                    4, components,
                    0x1401 | (useShortWeights << 1), 1,
                    instancedMesh->vertexStride);
                skinOffset = instancedMesh->vertexStride;
                instancedMesh->vertexStride +=
                    4 + (useShortWeights << 2);
                emu_ArraysVertexAttrib(
                    5, components, 0x1401, 0,
                    instancedMesh->vertexStride);
                instancedMesh->vertexStride += 4;
            }
            instancedMesh->vertexDataSize =
                instancedMesh->vertexStride *
                instancedMesh->numVertices;
            vertexData = static_cast<uint8*>(
                EngineFn<MallocFn>(0x248)(
                    instancedMesh->vertexDataSize));
        }

        _rxOpenGLAllInOneAtomicInstanceVertexArray(
            instancedMesh, atomic, geometry,
            static_cast<int32>(flags), numTexCoordSets, reinstance,
            vertexData, nullptr, nullptr);

        if (UseSkinning(geometry)) {
            RpSkin* skin = RpSkinGeometryGetSkin(geometry);
            const RwMatrixWeights* weights =
                RpSkinGetVertexBoneWeights(skin) +
                instancedMesh->minVertexIdx;
            const uint32* indices =
                RpSkinGetVertexBoneIndices(skin) +
                instancedMesh->minVertexIdx;
            uint8* dst = vertexData + skinOffset;
            for (uint32 i = 0; i < instancedMesh->numVertices;
                 i++) {
                const float* w = &weights[i].w0;
                const uint8* indexBytes =
                    reinterpret_cast<const uint8*>(&indices[i]);
                if (useShortWeights) {
                    uint16* dstWeights =
                        reinterpret_cast<uint16*>(dst);
                    for (int32 k = 0; k < 4; k++)
                        dstWeights[k] = static_cast<uint16>(
                            static_cast<int32>(w[k] * 65535.0f));
                    std::memcpy(dst + 8, indexBytes, 4);
                } else {
                    // w3 is dropped; renormalize the rest.
                    const float scale =
                        w[3] != 0.0f
                            ? 255.0f / (w[0] + w[1] + w[2])
                            : 255.0f;
                    for (int32 k = 0; k < 3; k++)
                        dst[k] = static_cast<uint8>(
                            static_cast<int32>(w[k] * scale));
                    dst[3] = 0;
                    std::memcpy(dst + 4, indexBytes, 4);
                }
                dst += instancedMesh->vertexStride;
            }
        }

        if (reinstance) {
            emu_ArraysUnlock(instancedMesh->emuArrayRef);
        } else {
            emu_ArraysVertex(vertexData,
                             instancedMesh->numVertices,
                             instancedMesh->vertexDataSize,
                             instancedMesh->vertexStride);
            emu_ArraysIndices(instancedMesh->indexData, 0x1403,
                              instancedMesh->numIndices);
            instancedMesh->emuArrayRef =
                emu_ArraysStore(!UseSkinning(geometry), 1);
        }
    }

    if (UseSkinning(geometry)) {
        RpHAnimHierarchy* hierarchy =
            RpSkinAtomicGetHAnimHierarchy(atomic);
        RpSkin* skin = RpSkinGeometryGetSkin(geometry);
        _rpSkinOpenGLPrepareAtomicMatrix(atomic, skin, hierarchy);
        SetBones(hierarchy, _rpSkinGlobals.matrixCache.aligned);
    }
    return 1;
}

static RwBool openglSkinAllInOneAtomicReinstanceCB(
    void* object, RwResEntry* resEntry,
    const RpMeshHeader* meshHeader, int32 instanceDLandVA,
    RxOpenGLAllInOneInstanceCallBack instanceCB) { // 0x25C690
    RpAtomic* atomic = static_cast<RpAtomic*>(object);
    RpGeometry* geometry = atomic->geometry;
    // CPU-blend mesh array, only when not GPU skinning; it
    // sits after the RwResEntry + RxOpenGLResEntryHeader.
    RxOpenGLMeshInstanceData* meshes =
        UseSkinning(geometry)
            ? nullptr
            : reinterpret_cast<RxOpenGLMeshInstanceData*>(
                  reinterpret_cast<char*>(resEntry) + 0x34);
    openglDefaultReinstanceCB(object, resEntry, meshHeader,
                              instanceDLandVA, instanceCB);

    RpSkin* skin = RpSkinGeometryGetSkin(geometry);
    if (!skin)
        return 1;
    RpHAnimHierarchy* hierarchy =
        RpSkinAtomicGetHAnimHierarchy(atomic);
    if (!hierarchy)
        return 1;
    RwMatrixTag* aligned =
        _rpSkinOpenGLPrepareAtomicMatrix(atomic, skin, hierarchy);
    if (UseSkinning(geometry)) {
        SetBones(hierarchy, aligned);
        return 1;
    }

    const RwMatrixWeights* weights =
        RpSkinGetVertexBoneWeights(skin);
    const uint32* indices = RpSkinGetVertexBoneIndices(skin);
    for (uint32 i = 0; i < meshHeader->numMeshes; i++) {
        RxOpenGLMeshInstanceData* mesh = &meshes[i];
        const RwV3d* verts = geometry->morphTarget->verts;
        const RwV3d* normals = geometry->morphTarget->normals;
        const uint32 minVertexIdx = mesh->minVertexIdx;
        const RwV3d* srcNormals =
            normals ? normals + minVertexIdx : nullptr;
        uint8* locked =
            static_cast<uint8*>(emu_ArraysLock(mesh->emuArrayRef));
        _rpSkinGenericMatrixBlend(
            static_cast<int32>(mesh->numVertices),
            weights + minVertexIdx, indices + minVertexIdx, aligned,
            locked, verts + minVertexIdx,
            srcNormals ? locked + 12 : nullptr, srcNormals,
            mesh->vertexStride);
        emu_ArraysUnlock(mesh->emuArrayRef);
    }
    return 1;
}

RwMatrixTag* _rpSkinOpenGLPrepareAtomicMatrix(
    RpAtomic* atomic, RpSkin* skin,
    RpHAnimHierarchy* hierarchy) { // 0x25C8D4
    if (_rpSkinGlobals.platform.lastHierarchyUsed != hierarchy ||
        _rpSkinGlobals.platform.lastRenderFrame !=
            At<uint16>(RwEngineInstance, 0x10)) {
        _rpSkinPrepareAtomicMatrix(atomic, skin, hierarchy);
        for (int32 i = 0; i < hierarchy->numNodes; i++) {
            At<float>(_rpSkinGlobals.matrixCache.aligned,
                      i * 0x40 + 0xC) = 0.0f;
        }
        _rpSkinGlobals.platform.lastHierarchyUsed = hierarchy;
        _rpSkinGlobals.platform.lastRenderFrame =
            At<uint16>(RwEngineInstance, 0x10);
    }
    return _rpSkinGlobals.matrixCache.aligned;
}

uint32 _rpSkinOpenGLSkinPlatformGetMaxWeights(
    const RpSkin* skin) { // 0x25C970
    return skin->platformData.maxWeights;
}

__attribute__((noinline)) static void SetBones(
    const RpHAnimHierarchy* hierarchy,
                     const RwMatrixTag* matrices) { // 0x25C978
    static float staticMatrices[128][12]; // 0x894810
    const uint32* src =
        reinterpret_cast<const uint32*>(matrices);
    for (int32 i = 0; i < hierarchy->numNodes; i++) {
        // Transpose the 4x3 matrix, dropping the pad words.
        uint32* dst =
            reinterpret_cast<uint32*>(staticMatrices[i]);
        const uint32* m = src + i * 16;
        dst[0] = m[0];
        dst[1] = m[4];
        dst[2] = m[8];
        dst[3] = m[12];
        dst[4] = m[1];
        dst[5] = m[5];
        dst[6] = m[9];
        dst[7] = m[13];
        dst[8] = m[2];
        dst[9] = m[6];
        dst[10] = m[10];
        dst[11] = m[14];
    }
    emu_SkinSetMatrices(&staticMatrices[0][0],
                        hierarchy->numNodes);
}
