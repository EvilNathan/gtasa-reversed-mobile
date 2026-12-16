// RpMaterial.cpp — see RpMaterial.h. Bodies from the arm64
// disassembly of RWMBR/SDK/world/bamateri.cpp in the locked
// target (0x2BE3E4..0x2BECC0). Status: reversed, NOT verified.

#include "RpMaterial.h"

#include <cstring>

// --- externals (exact original mangling, TERAMATI via
// PLT/GOT relocations; reversed elsewhere where noted) -----
extern "C" void* RwEngineInstance; // 0x89A358, RwTexture.cpp
RwBool RwTextureDestroy(RwTexture* texture); // RwTexture.cpp
int32 RwTextureStreamGetSize(
    const RwTexture* texture);               // RwBinTex.cpp
const RwTexture* RwTextureStreamWrite(
    const RwTexture* texture, RwStream* stream); // RwBinTex.cpp
RwTexture* RwTextureStreamRead(RwStream* stream); // RwBinTex.cpp
int32 _rwPluginRegistryAddPlugin(
    RwPluginRegistry* registry, int32 size, uint32 pluginID,
    void* (*constructCB)(void*, int32, int32),
    void* (*destructCB)(void*, int32, int32),
    void* (*copyCB)(void*, const void*, int32, int32));
RwBool _rwPluginRegistryAddPluginStream(
    RwPluginRegistry* registry, uint32 pluginID,
    RwStream* (*readCB)(RwStream*, int32, void*, int32, int32),
    RwStream* (*writeCB)(RwStream*, int32, const void*, int32,
                         int32),
    int32 (*getSizeCB)(const void*, int32, int32));
RwBool _rwPluginRegistryAddPlgnStrmlwysCB(
    RwPluginRegistry* registry, uint32 pluginID,
    int32 (*alwaysCB)(void*, int32, int32));
RwBool _rwPluginRegistryAddPlgnStrmRightsCB(
    RwPluginRegistry* registry, uint32 pluginID,
    int32 (*rightsCB)(void*, int32, int32, uint32));
int32 _rwPluginRegistryGetPluginOffset(
    const RwPluginRegistry* registry, uint32 pluginID);
void _rwPluginRegistryInitObject(const RwPluginRegistry* registry,
                                 void* object);
void _rwPluginRegistryDeInitObject(const RwPluginRegistry* registry,
                                   void* object);
void _rwPluginRegistryCopyObject(const RwPluginRegistry* registry,
                                 void* dst, const void* src);
int32 _rwPluginRegistryGetSize(const RwPluginRegistry* registry,
                               const void* object);
RwStream* _rwPluginRegistryWriteDataChunks(
    const RwPluginRegistry* registry, RwStream* stream,
    const void* object);
RwStream* _rwPluginRegistryReadDataChunks(
    const RwPluginRegistry* registry, RwStream* stream,
    void* object);
RwBool RwStreamFindChunk(RwStream* stream, uint32 type,
                         uint32* length, uint32* version);
uint32 RwStreamRead(RwStream* stream, void* buffer,
                    uint32 length);
RwStream* RwStreamWrite(RwStream* stream, const void* buffer,
                        uint32 length);
RwStream* _rwStreamWriteVersionedChunkHeader(RwStream* stream,
                                             int32 type,
                                             int32 size,
                                             uint32 version,
                                             uint32 buildNum);
void* RwMemRealToFloat32(void* mem, uint32 size);
void* RwMemFloat32ToReal(void* mem, uint32 size);
void* RwMemLittleEndian32(void* mem, uint32 size);
void* RwMemNative32(void* mem, uint32 size);
void RwErrorSet(RwError* error);
int32 _rwerror(int32 code, ...);
RwFreeList* RwFreeListCreateAndPreallocateSpace(
    int32 entrySize, int32 entriesPerBlock, int32 alignment,
    int32 numBlocksToPrealloc, RwFreeList* freeList);
void RwFreeListDestroy(RwFreeList* freeList);

// --- module state (TERAMATI addresses/initial values) -------
namespace {
struct PluginRegistryStorage { // RwPluginRegistry, size 0x20
    int32 sizeOfStruct;
    int32 origSizeOfStruct;
    int32 maxSizeOfStruct;
    int32 staticAlloc;
    void* firstRegEntry;
    void* lastRegEntry;
};
VALIDATE_SIZE(PluginRegistryStorage, 0x20);
struct MaterialGlobals {
    RwFreeList* materialFreeList; // 0x00
};
} // namespace
static RwSurfaceProperties defaultSurfaceProperties = {1.0f, 1.0f,
                                                       1.0f};
static int32 _rpMaterialFreeListBlockSize = 0x100;
static int32 _rpMaterialFreeListPreallocBlocks = 1;
static PluginRegistryStorage materialTKList = {0x28, 0x28, 0, 0,
                                               nullptr, nullptr};
alignas(8) static unsigned char _rpMaterialFreeList[0x38];
static RwModuleInfo materialModule;

static RwPluginRegistry* MaterialRegistry() {
    return reinterpret_cast<RwPluginRegistry*>(&materialTKList);
}
static char* Engine() {
    return static_cast<char*>(RwEngineInstance);
}
template <typename Fn>
static Fn EngineFn(int32 offset) {
    return *reinterpret_cast<Fn*>(Engine() + offset);
}
using FreeListAllocFn = void* (*)(RwFreeList* freeList);
using FreeListFreeFn = void (*)(RwFreeList* freeList,
                                void* entry);
static MaterialGlobals* ModuleGlobals() {
    return reinterpret_cast<MaterialGlobals*>(
        Engine() + materialModule.globalsOffset);
}
static RwSurfaceProperties* SurfaceProps(RpMaterial* material) {
    // surfaceProps sub-struct at +0x18 (TERAMATI); the
    // canonical RpMaterial spells its fields separately.
    return reinterpret_cast<RwSurfaceProperties*>(
        &material->ambient);
}

// Shared create/clone/stream-read allocation + init (INFERENSI
// spelling; the store sequence is TERAMATI in all three
// bodies). The pad half at +0x26 is never written.
static RpMaterial* CreateMaterial() {
    RpMaterial* material = static_cast<RpMaterial*>(
        EngineFn<FreeListAllocFn>(0x268)(
            ModuleGlobals()->materialFreeList));
    if (!material)
        return nullptr;
    material->refCount = 1;
    material->texture = nullptr;
    std::memset(&material->color, 0xFF, sizeof(material->color));
    material->diffuse = defaultSurfaceProperties.diffuse;
    material->pipeline = nullptr;
    material->ambient = defaultSurfaceProperties.ambient;
    material->specular = defaultSurfaceProperties.specular;
    _rwPluginRegistryInitObject(MaterialRegistry(), material);
    return material;
}

void _rpMaterialSetDefaultSurfaceProperties(
    const RwSurfaceProperties* surfaceProps) {
    if (surfaceProps)
        defaultSurfaceProperties = *surfaceProps;
    else
        defaultSurfaceProperties = {1.0f, 1.0f, 1.0f};
}

void RpMaterialSetFreeListCreateParams(int32 blockSize,
                                       int32 preallocBlocks) {
    _rpMaterialFreeListBlockSize = blockSize;
    _rpMaterialFreeListPreallocBlocks = preallocBlocks;
}

void* _rpMaterialOpen(void* instance, int32 offset, int32 /*size*/) {
    materialModule.globalsOffset = offset;
    RwFreeList* freeList = RwFreeListCreateAndPreallocateSpace(
        materialTKList.sizeOfStruct, _rpMaterialFreeListBlockSize,
        4, _rpMaterialFreeListPreallocBlocks,
        reinterpret_cast<RwFreeList*>(_rpMaterialFreeList));
    ModuleGlobals()->materialFreeList = freeList;
    if (!ModuleGlobals()->materialFreeList)
        return nullptr;
    materialModule.numInstances++;
    return instance;
}

void* _rpMaterialClose(void* instance, int32 /*offset*/,
                       int32 /*size*/) {
    if (ModuleGlobals()->materialFreeList) {
        RwFreeListDestroy(ModuleGlobals()->materialFreeList);
        ModuleGlobals()->materialFreeList = nullptr;
    }
    materialModule.numInstances--;
    return instance;
}

RpMaterial* RpMaterialCreate() {
    return CreateMaterial();
}

RwBool RpMaterialDestroy(RpMaterial* material) {
    // Unsigned-half compare (TERAMATI): only exactly 1
    // destroys; anything else decrements and stores.
    uint32 refCount =
        static_cast<uint16>(material->refCount);
    if (refCount - 1 != 0) {
        material->refCount = static_cast<int16>(refCount - 1);
        return 1;
    }
    _rwPluginRegistryDeInitObject(MaterialRegistry(), material);
    if (material->texture) {
        RwTextureDestroy(material->texture);
        material->texture = nullptr;
    }
    EngineFn<FreeListFreeFn>(0x270)(
        ModuleGlobals()->materialFreeList, material);
    return 1;
}

RpMaterial* RpMaterialSetTexture(RpMaterial* material,
                                 RwTexture* texture) {
    if (material->texture != texture) {
        if (texture)
            texture->refCount++;
        if (material->texture)
            RwTextureDestroy(material->texture);
        material->texture = texture;
    }
    return material;
}

RpMaterial* RpMaterialClone(RpMaterial* material) {
    RpMaterial* clone = CreateMaterial();
    if (!clone)
        return nullptr;
    if (material->texture) {
        // Inlined RpMaterialSetTexture (TERAMATI); clone
        // texture is null, so no destroy can happen.
        material->texture->refCount++;
        clone->texture = material->texture;
    }
    clone->color = material->color;
    clone->pipeline = material->pipeline;
    *SurfaceProps(clone) = *SurfaceProps(material);
    _rwPluginRegistryCopyObject(MaterialRegistry(), clone,
                                material);
    return clone;
}

int32 RpMaterialRegisterPlugin(
    int32 size, uint32 pluginID,
    void* (*constructCB)(void*, int32, int32),
    void* (*destructCB)(void*, int32, int32),
    void* (*copyCB)(void*, const void*, int32, int32)) {
    return _rwPluginRegistryAddPlugin(MaterialRegistry(), size,
                                      pluginID, constructCB,
                                      destructCB, copyCB);
}

RwBool RpMaterialRegisterPluginStream(
    uint32 pluginID,
    RwStream* (*readCB)(RwStream*, int32, void*, int32, int32),
    RwStream* (*writeCB)(RwStream*, int32, const void*, int32,
                         int32),
    int32 (*getSizeCB)(const void*, int32, int32)) {
    return _rwPluginRegistryAddPluginStream(
        MaterialRegistry(), pluginID, readCB, writeCB, getSizeCB);
}

RwBool RpMaterialSetStreamAlwaysCallBack(
    uint32 pluginID, int32 (*alwaysCB)(void*, int32, int32)) {
    return _rwPluginRegistryAddPlgnStrmlwysCB(MaterialRegistry(),
                                              pluginID, alwaysCB);
}

RwBool RpMaterialSetStreamRightsCallBack(
    uint32 pluginID,
    int32 (*rightsCB)(void*, int32, int32, uint32)) {
    return _rwPluginRegistryAddPlgnStrmRightsCB(
        MaterialRegistry(), pluginID, rightsCB);
}

int32 RpMaterialGetPluginOffset(uint32 pluginID) {
    return _rwPluginRegistryGetPluginOffset(MaterialRegistry(),
                                            pluginID);
}

RwBool RpMaterialValidatePlugins(const RpMaterial* /*material*/) {
    return 1;
}

RpMaterialChunkInfo* _rpMaterialChunkInfoRead(
    RwStream* stream, RpMaterialChunkInfo* chunkInfo,
    int32* bytesRead) {
    uint32 length;
    if (!RwStreamFindChunk(stream, 1, &length, nullptr))
        return nullptr;
    std::memset(chunkInfo, 0, sizeof(*chunkInfo));
    if (RwStreamRead(stream, chunkInfo, length) != length)
        return nullptr;
    *bytesRead = static_cast<int32>(length + 0xC);
    RwRGBA color = chunkInfo->color;
    RwMemNative32(chunkInfo, length);
    chunkInfo->color = color; // color word not swapped (quirk)
    if (length <= 0x10)
        chunkInfo->surfaceProps = {1.0f, 1.0f, 1.0f};
    else
        RwMemFloat32ToReal(&chunkInfo->surfaceProps, 0xC);
    return chunkInfo;
}

static void ReportVersionError() {
    RwError error = {0, _rwerror(0x80000004)};
    RwErrorSet(&error);
}
static bool VersionOk(uint32 version) {
    return ((version - 0x34000) >> 2) <= 0x800;
}

RpMaterial* RpMaterialStreamRead(RwStream* stream) {
    uint32 length;
    uint32 version;
    if (!RwStreamFindChunk(stream, 1, &length, &version))
        return nullptr;
    if (!VersionOk(version)) {
        ReportVersionError();
        return nullptr;
    }
    RpMaterialChunkInfo chunkInfo;
    std::memset(&chunkInfo, 0, sizeof(chunkInfo));
    if (RwStreamRead(stream, &chunkInfo, length) != length)
        return nullptr;
    // Fixed-size conversion, color not restored (quirk,
    // unlike _rpMaterialChunkInfoRead).
    RwMemNative32(&chunkInfo, 0x1C);
    RpMaterial* material = CreateMaterial();
    if (!material)
        return nullptr;
    material->color = chunkInfo.color;
    RwMemFloat32ToReal(&chunkInfo.surfaceProps, 0xC);
    *SurfaceProps(material) = chunkInfo.surfaceProps;
    material->texture = nullptr;
    if (chunkInfo.textured) {
        if (!RwStreamFindChunk(stream, 6, nullptr, &version)) {
            RpMaterialDestroy(material);
            return nullptr;
        }
        if (!VersionOk(version)) {
            RpMaterialDestroy(material);
            ReportVersionError();
            return nullptr;
        }
        material->texture = RwTextureStreamRead(stream);
    }
    if (!_rwPluginRegistryReadDataChunks(MaterialRegistry(),
                                         stream, material)) {
        RpMaterialDestroy(material);
        return nullptr;
    }
    return material;
}

int32 RpMaterialStreamGetSize(const RpMaterial* material) {
    int32 size = material->texture
                     ? RwTextureStreamGetSize(material->texture) +
                           0x40
                     : 0x34;
    return size + _rwPluginRegistryGetSize(MaterialRegistry(),
                                           material);
}

const RpMaterial* RpMaterialStreamWrite(
    const RpMaterial* material, RwStream* stream) {
    int32 size = material->texture
                     ? RwTextureStreamGetSize(material->texture) +
                           0x40
                     : 0x34;
    size += _rwPluginRegistryGetSize(MaterialRegistry(), material);
    if (!_rwStreamWriteVersionedChunkHeader(stream, 7, size,
                                            0x36003, 0xFFFF))
        return nullptr;
    if (!_rwStreamWriteVersionedChunkHeader(stream, 1, 0x1C,
                                            0x36003, 0xFFFF))
        return nullptr;
    RpMaterialChunkInfo chunkInfo;
    chunkInfo.flags = 0;
    chunkInfo.color = material->color;
    chunkInfo.unused = 0; // unwritten in the original (quirk)
    chunkInfo.textured = material->texture ? 1 : 0;
    chunkInfo.surfaceProps = *SurfaceProps(
        const_cast<RpMaterial*>(material));
    RwMemRealToFloat32(&chunkInfo.surfaceProps, 0xC);
    RwMemLittleEndian32(&chunkInfo, 0x1C);
    if (!RwStreamWrite(stream, &chunkInfo, 0x1C))
        return nullptr;
    if (material->texture &&
        !RwTextureStreamWrite(material->texture, stream))
        return nullptr;
    if (!_rwPluginRegistryWriteDataChunks(MaterialRegistry(),
                                          stream, material))
        return nullptr;
    return material;
}
