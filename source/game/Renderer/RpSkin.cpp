// RpSkin.cpp — see RpSkin.h. Bodies from the arm64 disassembly
// of RWMBR/SDK/plugin/skin2/rpskin.cpp in the locked target
// (0x25D3D8..0x25E2D4). Status: reversed, NOT verified.

#include "RpSkin.h"

#include <cstring>

// File-static forward declarations (moved from RpSkin.h;
// definitions below in this TU).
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

// --- externals (not yet reversed; exact original mangling) ---
extern "C" void* RwEngineInstance; // 0x89A358
extern "C" RwBool _rpSkinInitialize(RpGeometry* geometry);
extern "C" void _rpSkinDeinitialize(RpGeometry* geometry);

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
using RwPluginDataChunkRightsCallBack =
    int32 (*)(void*, int32, int32, uint32);

int32 RwEngineRegisterPlugin(int32 size, uint32 pluginID,
                             RwPluginObjectConstructor constructCB,
                             RwPluginObjectDestructor destructCB);
int32 RpAtomicRegisterPlugin(int32 size, uint32 pluginID,
                             RwPluginObjectConstructor constructCB,
                             RwPluginObjectDestructor destructCB,
                             RwPluginObjectCopy copyCB);
RwBool RpAtomicRegisterPluginStream(
    uint32 pluginID, RwPluginDataChunkReadCallBack readCB,
    RwPluginDataChunkWriteCallBack writeCB,
    RwPluginDataChunkGetSizeCallBack getSizeCB);
RwBool RpAtomicSetStreamAlwaysCallBack(
    uint32 pluginID, RwPluginDataChunkAlwaysCallBack alwaysCB);
RwBool RpAtomicSetStreamRightsCallBack(
    uint32 pluginID, RwPluginDataChunkRightsCallBack rightsCB);
int32 RpGeometryRegisterPlugin(int32 size, uint32 pluginID,
                               RwPluginObjectConstructor constructCB,
                               RwPluginObjectDestructor destructCB,
                               RwPluginObjectCopy copyCB);
RwBool RpGeometryRegisterPluginStream(
    uint32 pluginID, RwPluginDataChunkReadCallBack readCB,
    RwPluginDataChunkWriteCallBack writeCB,
    RwPluginDataChunkGetSizeCallBack getSizeCB);
int32 RwEngineGetPluginOffset(uint32 pluginID);
int32 RpAtomicGetPluginOffset(uint32 pluginID);
RwBool _rpSkinPipelinesCreate(uint32 flags);
void _rpSkinPipelinesDestroy();
RpAtomic* _rpSkinPipelinesAttach(RpAtomic* atomic, RpSkinType type);
RwFreeList* RwFreeListCreateAndPreallocateSpace(
    int32 entrySize, int32 entriesPerBlock, int32 alignment,
    int32 numBlocksToPrealloc, RwFreeList* freeList);
void RwFreeListDestroy(RwFreeList* freeList);
uint32 RwStreamRead(RwStream* stream, void* buffer, uint32 length);
RwStream* RwStreamWrite(RwStream* stream, const void* buffer,
                        uint32 length);
RwStream* RwStreamSkip(RwStream* stream, uint32 offset);
RwStream* RwStreamReadInt32(RwStream* stream, int32* ints,
                            uint32 numBytes);
RwStream* RwStreamWriteInt32(RwStream* stream, const int32* ints,
                             uint32 numBytes);
RwStream* RwStreamReadReal(RwStream* stream, float* reals,
                           uint32 numBytes);
RwStream* RwStreamWriteReal(RwStream* stream, const float* reals,
                            uint32 numBytes);
void* RwMemNative32(void* mem, uint32 size);
RwStream* _rpSkinGeometryNativeRead(RwStream* stream,
                                    RpGeometry* geometry);
RwStream* _rpSkinGeometryNativeWrite(RwStream* stream,
                                     const RpGeometry* geometry);
int32 _rpSkinGeometryNativeSize(const RpGeometry* geometry);
RwStream* _rpSkinSplitDataStreamRead(RwStream* stream, RpSkin* skin);
RwStream* _rpSkinSplitDataStreamWrite(RwStream* stream,
                                      const RpSkin* skin);
int32 _rpSkinSplitDataStreamGetSize(const RpSkin* skin);

// --- module state (TERAMATI addresses/initial values) ---
static int32 _rpSkinFreeListBlockSize = 20;      // 0x8521E8
static int32 _rpSkinFreeListPreallocBlocks = 1;  // 0x8521EC
namespace {
struct FreeListStorage { // RwFreeList, size 0x38
    alignas(8) uint8 bytes[0x38];
};
VALIDATE_SIZE(FreeListStorage, 0x38);
} // namespace
static FreeListStorage _rpSkinFreeList;          // 0x896010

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
// +0x248 malloc, +0x250 free, +0x268 freeListAlloc,
// +0x270 freeListFree.
template <typename Fn>
static Fn EngineFn(int32 offset) {
    return *reinterpret_cast<Fn*>(
        static_cast<char*>(RwEngineInstance) + offset);
}
using MallocFn = void* (*)(uint32 size);
using FreeFn = void (*)(void* mem);
using FreeListAllocFn = void* (*)(RwFreeList* freeList);
using FreeListFreeFn = void (*)(RwFreeList* freeList, void* entry);

static RpHAnimHierarchy*& AtomicHierarchySlot(RpAtomic* atomic) {
    return At<RpHAnimHierarchy*>(atomic,
                                 _rpSkinGlobals.atomicOffset);
}
static RpSkin*& GeometrySkinSlot(RpGeometry* geometry) {
    return At<RpSkin*>(geometry, _rpSkinGlobals.geometryOffset);
}
static const RpSkin* GeometrySkinSlot(const RpGeometry* geometry) {
    return At<RpSkin*>(geometry, _rpSkinGlobals.geometryOffset);
}
// rpGEOMETRYNATIVE: bit 0 of the flags byte at geometry+0x13
// (flags itself is at 0x10 in ClothesBuilder.h's RpGeometry).
static bool GeometryIsNative(const RpGeometry* geometry) {
    return (At<uint8>(geometry, 0x13) & 1) != 0;
}

// Inlined in SkinCreate/SkinAtomicRead/SkinGeometryRead
// (TERAMATI): maxWeights starts at 1 and only grows while
// weights[v][maxWeights] is nonzero (bit pattern), capped at
// 4; weight 0 is never inspected.
static uint32 ScanMaxWeights(RpSkin* skin, uint32 numVertices,
                             const RwMatrixWeights* weights) {
    const uint32* w = reinterpret_cast<const uint32*>(weights);
    uint32 maxWeights = 1;
    skin->vertexMaps.maxWeights = 1;
    for (uint32 v = 0; v < numVertices; v++) {
        if (maxWeights > 3)
            continue;
        while (w[v * 4 + maxWeights] != 0) {
            maxWeights++;
            skin->vertexMaps.maxWeights = maxWeights;
            if (maxWeights == 4)
                break;
        }
    }
    return maxWeights;
}

// Inlined likewise (TERAMATI): distinct bone indices among the
// first `bound` weights of each vertex (zero weights skipped),
// in first-seen order.
static uint32 ScanUsedBones(uint32 numVertices,
                            const RwMatrixWeights* weights,
                            const uint32* indices, uint32 bound,
                            uint8* usedBoneList) {
    const uint32* w = reinterpret_cast<const uint32*>(weights);
    uint32 numUsedBones = 0;
    for (uint32 v = 0; v < numVertices; v++) {
        for (uint32 k = 0; k < bound; k++) {
            if (w[v * 4 + k] == 0)
                continue;
            const uint8 bone =
                static_cast<uint8>(indices[v] >> (k * 8));
            uint32 i = 0;
            while (i < numUsedBones && usedBoneList[i] != bone)
                i++;
            if (i == numUsedBones)
                usedBoneList[numUsedBones++] = bone;
        }
    }
    return numUsedBones;
}

static void ComputeVertexMaps(RpSkin* skin, uint32 numVertices) {
    ScanMaxWeights(skin, numVertices, skin->vertexMaps.matrixWeights);
    skin->boneData.numUsedBones = ScanUsedBones(
        numVertices, skin->vertexMaps.matrixWeights,
        skin->vertexMaps.matrixIndices, skin->vertexMaps.maxWeights,
        skin->boneData.usedBoneList);
}

// The SetSkin sequence inlined by both stream reads: the
// _rpSkinInitialize result is ignored here (TERAMATI).
static void SetSkinInline(RpGeometry* geometry, RpSkin* skin) {
    RpSkin* oldSkin = GeometrySkinSlot(geometry);
    if (oldSkin == skin)
        return;
    if (oldSkin)
        _rpSkinDeinitialize(geometry);
    GeometrySkinSlot(geometry) = skin;
    if (skin)
        _rpSkinInitialize(geometry);
}

// MatFX (0x120) / Toon (0x12E) plugin presence fallback shared
// by SetType/Always/Rights (TERAMATI, incl. query order).
static RpSkinType ResolveSkinType(RpSkinType type) {
    const int32 matFXOffset = RwEngineGetPluginOffset(0x120);
    if (type == rpSKINTYPEMATFX && matFXOffset == -1)
        return rpSKINTYPEGENERIC;
    const int32 toonOffset = RwEngineGetPluginOffset(0x12E);
    if (toonOffset == -1 && type == rpSKINTYPETOON)
        return rpSKINTYPEGENERIC;
    return type;
}

// --- rpskin.cpp --------------------------------------------------

extern "C" void RpSkinSetFreeListCreateParams(
    int32 blockSize, int32 numBlocksToPrealloc) { // 0x25D3D8
    _rpSkinFreeListBlockSize = blockSize;
    _rpSkinFreeListPreallocBlocks = numBlocksToPrealloc;
}

RwMatrixTag* _rpSkinGetAlignedMatrixCache() { // 0x25D3EC
    return _rpSkinGlobals.matrixCache.aligned;
}

extern "C" RwBool RpSkinPluginAttach() { // 0x25D3FC
    _rpSkinGlobals.engineOffset = RwEngineRegisterPlugin(
        0, 0x116, SkinOpen, SkinClose);
    _rpSkinGlobals.atomicOffset = RpAtomicRegisterPlugin(
        8, 0x116, SkinAtomicConstructor, SkinAtomicDestructor,
        SkinAtomicCopy);
    RpAtomicRegisterPluginStream(0x116, SkinAtomicRead,
                                 SkinAtomicWrite,
                                 SkinAtomicGetSize);
    RpAtomicSetStreamAlwaysCallBack(0x116, SkinAtomicAlways);
    RpAtomicSetStreamRightsCallBack(0x116, SkinAtomicRights);
    _rpSkinGlobals.geometryOffset = RpGeometryRegisterPlugin(
        8, 0x116, SkinGeometryConstructor, SkinGeometryDestructor,
        SkinGeometryCopy);
    RpGeometryRegisterPluginStream(0x116, SkinGeometryRead,
                                   SkinGeometryWrite,
                                   SkinGeometrySize);
    return 1;
}

static void* SkinOpen(void* instance, int32 /*offset*/,
                      int32 /*size*/) { // 0x25D4F0
    if (_rpSkinGlobals.module.numInstances == 0) {
        uint32 flags =
            RwEngineGetPluginOffset(0x120) != -1 ? 3 : 1;
        if (RwEngineGetPluginOffset(0x12E) != -1)
            flags |= 4;
        _rpSkinPipelinesCreate(flags);
        _rpSkinGlobals.freeList =
            RwFreeListCreateAndPreallocateSpace(
                sizeof(RpSkin), _rpSkinFreeListBlockSize, 4,
                _rpSkinFreeListPreallocBlocks,
                reinterpret_cast<RwFreeList*>(&_rpSkinFreeList));
        _rpSkinGlobals.matrixCache.unaligned =
            EngineFn<MallocFn>(0x248)(0x400F);
        std::memset(_rpSkinGlobals.matrixCache.unaligned, 0, 0x400F);
        _rpSkinGlobals.matrixCache.aligned =
            reinterpret_cast<RwMatrixTag*>(
                (reinterpret_cast<uintptr_t>(
                     _rpSkinGlobals.matrixCache.unaligned) +
                 0xF) &
                ~static_cast<uintptr_t>(0xF));
    }
    _rpSkinGlobals.module.numInstances++;
    return instance;
}

static void* SkinClose(void* instance, int32 /*offset*/,
                       int32 /*size*/) { // 0x25D5C0
    if (--_rpSkinGlobals.module.numInstances == 0) {
        _rpSkinPipelinesDestroy();
        RwFreeListDestroy(_rpSkinGlobals.freeList);
        _rpSkinGlobals.freeList = nullptr;
        EngineFn<FreeFn>(0x250)(
            _rpSkinGlobals.matrixCache.unaligned);
        _rpSkinGlobals.matrixCache.unaligned = nullptr;
        // matrixCache.aligned is left dangling (quirk).
    }
    return instance;
}

static void* SkinAtomicConstructor(void* object, int32 /*offset*/,
                                   int32 /*size*/) { // 0x25D624
    At<void*>(object, _rpSkinGlobals.atomicOffset) = nullptr;
    return object;
}

static void* SkinAtomicDestructor(void* object, int32 /*offset*/,
                                  int32 /*size*/) { // 0x25D638
    void*& slot = At<void*>(object, _rpSkinGlobals.atomicOffset);
    if (slot)
        slot = nullptr;
    return object;
}

static void* SkinAtomicCopy(void* dst, const void* src,
                            int32 /*offset*/,
                            int32 /*size*/) { // 0x25D654
    At<void*>(dst, _rpSkinGlobals.atomicOffset) =
        At<void*>(src, _rpSkinGlobals.atomicOffset);
    return dst;
}

static RwStream* SkinAtomicRead(RwStream* stream,
                                int32 /*binaryLength*/,
                                void* object, int32 /*offsetInObject*/,
                                int32 sizeInObject) { // 0x25D66C
    RpAtomic* atomic = static_cast<RpAtomic*>(object);
    RpGeometry* geometry = atomic->geometry;
    if (GeometrySkinSlot(geometry))
        return RwStreamSkip(stream, sizeInObject) ? stream : nullptr;

    const uint32 numVertices =
        static_cast<uint32>(geometry->numVertices);
    int32 numBones;
    if (!RwStreamReadInt32(stream, &numBones, 4))
        return nullptr;
    // No null check on the skin (quirk, unlike SkinGeometryRead).
    RpSkin* skin = SkinCreate(numVertices,
                              static_cast<uint32>(numBones),
                              static_cast<uint32>(numBones), 4,
                              nullptr, nullptr, nullptr);
    if (!RwStreamSkip(stream, 4))
        return nullptr;
    if (!RwStreamReadInt32(
            stream,
            reinterpret_cast<int32*>(skin->vertexMaps.matrixIndices),
            numVertices * 4))
        return nullptr;
    if (!RwStreamReadReal(
            stream,
            reinterpret_cast<float*>(skin->vertexMaps.matrixWeights),
            numVertices * 16))
        return nullptr;
    for (uint32 i = 0; i < skin->boneData.numBones; i++) {
        if (!RwStreamSkip(stream, 12))
            return nullptr;
        if (!RwStreamReadReal(
                stream,
                reinterpret_cast<float*>(
                    reinterpret_cast<char*>(
                        skin->boneData.invBoneToSkinMat) +
                    i * 0x40 /* sizeof(RwMatrixTag) */),
                0x40 /* sizeof(RwMatrixTag) */))
            return nullptr;
    }
    ComputeVertexMaps(skin, numVertices);
    SetSkinInline(geometry, skin);
    return stream;
}

static RwStream* SkinAtomicWrite(RwStream* stream,
                                 int32 /*binaryLength*/,
                                 const void* /*object*/,
                                 int32 /*offsetInObject*/,
                                 int32 /*sizeInObject*/) { // 0x25D8A0
    return stream;
}

static int32 SkinAtomicGetSize(const void* /*object*/,
                               int32 /*offsetInObject*/,
                               int32 /*sizeInObject*/) { // 0x25D8A4
    return 0;
}

static int32 SkinAtomicAlways(void* object, int32 /*offset*/,
                              int32 /*size*/) { // 0x25D8AC
    RpAtomic* atomic = static_cast<RpAtomic*>(object);
    RpSkinType type = rpSKINTYPEGENERIC;
    if (RwEngineGetPluginOffset(0x120) != -1) {
        const int32 matFXOffset = RpAtomicGetPluginOffset(0x120);
        if (At<uint8>(atomic, matFXOffset) != 0)
            type = rpSKINTYPEMATFX;
    }
    RpGeometry* geometry = atomic->geometry;
    if (geometry && GeometrySkinSlot(geometry))
        _rpSkinPipelinesAttach(atomic, ResolveSkinType(type));
    return 1;
}

static int32 SkinAtomicRights(void* object, int32 /*offset*/,
                              int32 /*size*/,
                              uint32 extraData) { // 0x25D944
    RpAtomic* atomic = static_cast<RpAtomic*>(object);
    RpGeometry* geometry = atomic->geometry;
    if (geometry && GeometrySkinSlot(geometry)) {
        _rpSkinPipelinesAttach(
            atomic,
            ResolveSkinType(static_cast<RpSkinType>(extraData)));
    }
    return 1;
}

static void* SkinGeometryConstructor(void* object, int32 /*offset*/,
                                     int32 /*size*/) { // 0x25D9C0
    At<void*>(object, _rpSkinGlobals.geometryOffset) = nullptr;
    return object;
}

static void* SkinGeometryDestructor(void* object, int32 /*offset*/,
                                    int32 /*size*/) { // 0x25D9D4
    RpGeometry* geometry = static_cast<RpGeometry*>(object);
    RpSkin* skin = GeometrySkinSlot(geometry);
    if (skin) {
        _rpSkinDeinitialize(geometry);
        if (skin->unaligned)
            EngineFn<FreeFn>(0x250)(skin->unaligned);
        EngineFn<FreeListFreeFn>(0x270)(_rpSkinGlobals.freeList,
                                        skin);
        GeometrySkinSlot(geometry) = nullptr;
    }
    return object;
}

static void* SkinGeometryCopy(void* dst, const void* /*src*/,
                              int32 /*offset*/,
                              int32 /*size*/) { // 0x25DA58
    return dst; // quirk: the skin is not copied
}

static RwStream* SkinGeometryRead(RwStream* stream,
                                  int32 /*binaryLength*/,
                                  void* object,
                                  int32 /*offsetInObject*/,
                                  int32 /*sizeInObject*/) { // 0x25DA5C
    RpGeometry* geometry = static_cast<RpGeometry*>(object);
    if (GeometryIsNative(geometry)) {
        return _rpSkinGeometryNativeRead(stream, geometry) ? stream
                                                            : nullptr;
    }
    int32 header;
    if (!RwStreamReadInt32(stream, &header, 4))
        return nullptr;
    const uint32 numVertices =
        static_cast<uint32>(geometry->numVertices);
    const uint32 numBones = static_cast<uint32>(header) & 0xFF;
    const uint32 numBonesUsed =
        (static_cast<uint32>(header) >> 8) & 0xFF;
    const uint32 maxWeights =
        (static_cast<uint32>(header) >> 16) & 0xFF;
    RpSkin* skin;
    if (maxWeights != 0) { // split format
        skin = SkinCreate(numVertices, numBones, numBonesUsed,
                          maxWeights, nullptr, nullptr, nullptr);
        if (!skin)
            return nullptr;
        if (RwStreamRead(stream, skin->boneData.usedBoneList,
                         numBonesUsed) != numBonesUsed)
            return nullptr;
    } else { // legacy format
        skin = SkinCreate(numVertices, numBones, numBones, 4,
                          nullptr, nullptr, nullptr);
        if (!skin)
            return nullptr;
    }
    RwStream* read = RwStreamReadInt32(
        stream,
        reinterpret_cast<int32*>(skin->vertexMaps.matrixIndices),
        numVertices * 4);
    // Byte-swap runs before the read result is checked (quirk).
    RwMemNative32(skin->vertexMaps.matrixIndices, numVertices * 4);
    if (!read)
        return nullptr;
    if (!RwStreamReadReal(
            stream,
            reinterpret_cast<float*>(skin->vertexMaps.matrixWeights),
            numVertices * 16))
        return nullptr;
    if (maxWeights != 0) {
        skin->vertexMaps.maxWeights = maxWeights;
        if (!RwStreamReadReal(
                stream,
                reinterpret_cast<float*>(
                    skin->boneData.invBoneToSkinMat),
                skin->boneData.numBones * 0x40 /* sizeof(RwMatrixTag) */))
            return nullptr;
        if (!_rpSkinSplitDataStreamRead(stream, skin))
            return nullptr;
    } else {
        for (uint32 i = 0; i < skin->boneData.numBones; i++) {
            // Skip 4, not 12 (TERAMATI 0x25DBA8 w1=4; the
            // atomic legacy reader at 0x25D734 skips 12 --
            // asymmetry is the original quirk, batch36).
            if (!RwStreamSkip(stream, 4))
                return nullptr;
            if (!RwStreamReadReal(
                    stream,
                    reinterpret_cast<float*>(
                        reinterpret_cast<char*>(
                            skin->boneData.invBoneToSkinMat) +
                        i * 0x40 /* sizeof(RwMatrixTag) */),
                    0x40 /* sizeof(RwMatrixTag) */))
                return nullptr;
        }
        ComputeVertexMaps(skin, numVertices);
    }
    SetSkinInline(geometry, skin);
    return stream;
}

static RwStream* SkinGeometryWrite(RwStream* stream,
                                   int32 /*binaryLength*/,
                                   const void* object,
                                   int32 /*offsetInObject*/,
                                   int32 /*sizeInObject*/) { // 0x25DD1C
    const RpGeometry* geometry =
        static_cast<const RpGeometry*>(object);
    const RpSkin* skin = GeometrySkinSlot(geometry);
    if (!skin)
        return stream;
    if (GeometryIsNative(geometry)) {
        return _rpSkinGeometryNativeWrite(stream, geometry)
                   ? stream
                   : nullptr;
    }
    int32 header = static_cast<int32>(
        (skin->boneData.numBones & 0xFF) |
        ((skin->boneData.numUsedBones & 0xFF) << 8) |
        ((skin->vertexMaps.maxWeights & 0xFF) << 16));
    if (!RwStreamWriteInt32(stream, &header, 4))
        return nullptr;
    if (!RwStreamWrite(stream, skin->boneData.usedBoneList,
                       skin->boneData.numUsedBones))
        return nullptr;
    const uint32 numVertices =
        static_cast<uint32>(geometry->numVertices);
    if (!RwStreamWriteInt32(
            stream,
            reinterpret_cast<const int32*>(
                skin->vertexMaps.matrixIndices),
            numVertices * 4))
        return nullptr;
    if (!RwStreamWriteReal(
            stream,
            reinterpret_cast<const float*>(
                skin->vertexMaps.matrixWeights),
            numVertices * 16))
        return nullptr;
    if (!RwStreamWriteReal(
            stream,
            reinterpret_cast<const float*>(
                skin->boneData.invBoneToSkinMat),
            skin->boneData.numBones * 0x40 /* sizeof(RwMatrixTag) */))
        return nullptr;
    return _rpSkinSplitDataStreamWrite(stream, skin) ? stream
                                                      : nullptr;
}

static int32 SkinGeometrySize(const void* object,
                              int32 /*offsetInObject*/,
                              int32 /*sizeInObject*/) { // 0x25DE10
    const RpGeometry* geometry =
        static_cast<const RpGeometry*>(object);
    const RpSkin* skin = GeometrySkinSlot(geometry);
    if (!skin)
        return 0;
    if (GeometryIsNative(geometry))
        return _rpSkinGeometryNativeSize(geometry);
    const uint32 size =
        4 + skin->boneData.numUsedBones +
        static_cast<uint32>(geometry->numVertices) * 20 +
        skin->boneData.numBones * 0x40 /* sizeof(RwMatrixTag) */ +
        static_cast<uint32>(_rpSkinSplitDataStreamGetSize(skin));
    return static_cast<int32>(size);
}

extern "C" RpAtomic* RpSkinAtomicSetHAnimHierarchy(
    RpAtomic* atomic, RpHAnimHierarchy* hierarchy) { // 0x25DE78
    AtomicHierarchySlot(atomic) = hierarchy;
    return atomic;
}

extern "C" RpHAnimHierarchy* RpSkinAtomicGetHAnimHierarchy(
    RpAtomic* atomic) { // 0x25DE8C
    return AtomicHierarchySlot(atomic);
}

extern "C" RpSkin* RpSkinGeometryGetSkin(
    RpGeometry* geometry) { // 0x25DEA0
    return GeometrySkinSlot(geometry);
}

extern "C" RpGeometry* RpSkinGeometrySetSkin(
    RpGeometry* geometry, RpSkin* skin) { // 0x25DEB4
    RpSkin* oldSkin = GeometrySkinSlot(geometry);
    if (oldSkin == skin)
        return geometry;
    if (oldSkin)
        _rpSkinDeinitialize(geometry);
    GeometrySkinSlot(geometry) = skin;
    if (skin && !_rpSkinInitialize(geometry))
        return nullptr;
    return geometry;
}

extern "C" RpSkin* RpSkinCreate(
    uint32 numVertices, uint32 numBones,
    RwMatrixWeights* vertexWeights, uint32* vertexIndices,
    RwMatrixTag* inverseMatrices) { // 0x25DF20
    return SkinCreate(numVertices, numBones, 0, 0, vertexWeights,
                      vertexIndices, inverseMatrices);
}

static RpSkin* SkinCreate(uint32 numVertices, uint32 numBones,
                          uint32 numBonesUsed, uint32 maxWeights,
                          RwMatrixWeights* vertexWeights,
                          uint32* vertexIndices,
                          RwMatrixTag* inverseMatrices) { // 0x25DF44
    RpSkin* skin = static_cast<RpSkin*>(
        EngineFn<FreeListAllocFn>(0x268)(_rpSkinGlobals.freeList));
    std::memset(skin, 0, sizeof(RpSkin)); // no null check (quirk)

    uint32 computedMaxWeights = 0;
    if (maxWeights == 0) {
        computedMaxWeights =
            ScanMaxWeights(skin, numVertices, vertexWeights);
    }
    // Uninitialized when numBonesUsed is supplied (quirk: it is
    // still memcpy'd into the skin below).
    uint8 usedBoneList[256];
    if (numBonesUsed == 0 && numVertices != 0) {
        numBonesUsed = ScanUsedBones(numVertices, vertexWeights,
                                     vertexIndices,
                                     computedMaxWeights,
                                     usedBoneList);
    }

    const uint32 allocSize =
        (((numBones & 0x3FFFFFF) << 6) | 0xF) + numVertices * 20 +
        numBonesUsed;
    void* unaligned = EngineFn<MallocFn>(0x248)(allocSize);
    skin->unaligned = unaligned;
    if (!unaligned) {
        EngineFn<FreeListFreeFn>(0x270)(_rpSkinGlobals.freeList,
                                        skin);
        return nullptr;
    }
    std::memset(unaligned, 0, allocSize);
    skin->boneData.numBones = numBones;
    skin->boneData.numUsedBones = numBonesUsed;
    skin->boneData.usedBoneList = static_cast<uint8*>(unaligned);
    skin->boneData.invBoneToSkinMat =
        reinterpret_cast<RwMatrixTag*>(
            (reinterpret_cast<uintptr_t>(unaligned) + numBonesUsed +
             0xF) &
            ~static_cast<uintptr_t>(0xF));
    skin->vertexMaps.matrixIndices = reinterpret_cast<uint32*>(
        reinterpret_cast<char*>(skin->boneData.invBoneToSkinMat) +
        numBones * 0x40 /* sizeof(RwMatrixTag) */);
    skin->vertexMaps.matrixWeights =
        reinterpret_cast<RwMatrixWeights*>(
            reinterpret_cast<char*>(skin->vertexMaps.matrixIndices) +
            numVertices * 4);
    if (numBonesUsed != 0) {
        std::memcpy(skin->boneData.usedBoneList, usedBoneList,
                    numBonesUsed);
    }
    if (inverseMatrices && numBones != 0) {
        std::memcpy(skin->boneData.invBoneToSkinMat,
                    inverseMatrices,
                    numBones * 0x40 /* sizeof(RwMatrixTag) */);
    }
    if (vertexIndices) {
        std::memcpy(skin->vertexMaps.matrixIndices, vertexIndices,
                    numVertices * 4);
    }
    if (vertexWeights) {
        std::memcpy(skin->vertexMaps.matrixWeights, vertexWeights,
                    numVertices * sizeof(RwMatrixWeights));
    }
    return skin;
}

extern "C" RpSkin* RpSkinDestroy(RpSkin* skin) { // 0x25E1EC
    if (skin->unaligned)
        EngineFn<FreeFn>(0x250)(skin->unaligned);
    EngineFn<FreeListFreeFn>(0x270)(_rpSkinGlobals.freeList, skin);
    return nullptr;
}

extern "C" uint32 RpSkinGetNumBones(RpSkin* skin) { // 0x25E24C
    return skin->boneData.numBones;
}

extern "C" RwMatrixWeights* RpSkinGetVertexBoneWeights(
    RpSkin* skin) { // 0x25E254
    return skin->vertexMaps.matrixWeights;
}

extern "C" uint32* RpSkinGetVertexBoneIndices(
    RpSkin* skin) { // 0x25E25C
    return skin->vertexMaps.matrixIndices;
}

extern "C" RwMatrixTag* RpSkinGetSkinToBoneMatrices(
    RpSkin* skin) { // 0x25E264
    return skin->boneData.invBoneToSkinMat;
}

extern "C" RwBool RpSkinIsSplit(RpSkin* skin) { // 0x25E26C
    return skin->skinSplitData.numMeshes != 0;
}

extern "C" RpAtomic* RpSkinAtomicSetType(
    RpAtomic* atomic, RpSkinType type) { // 0x25E27C
    return _rpSkinPipelinesAttach(atomic, ResolveSkinType(type));
}

extern "C" RpSkinType RpSkinAtomicGetType(
    RpAtomic* atomic) { // 0x25E2D4
    const void* pipeline = At<void*>(atomic, 0xA0);
    if (At<int32>(pipeline, 0x40) != 0x116)
        return rpNASKINTYPE;
    return static_cast<RpSkinType>(At<int32>(pipeline, 0x44));
}
