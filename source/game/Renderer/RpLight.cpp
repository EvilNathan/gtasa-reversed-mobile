// RpLight.cpp — see RpLight.h. Bodies from the arm64
// disassembly of RWMBR/SDK/world/balight.cpp in the locked
// target (0x2BD900..0x2BE3E4). Status: reversed, NOT verified.

#include "RpLight.h"

#include <cmath>

// File-static forward declarations (moved from RpLight.h;
// definitions below in this TU).
static RwObjectHasFrame* LightSync(RwObjectHasFrame* object);
                                                        // 0x2BE26C
static void LightTidyDestroyLight(void* light, void* data);
                                                        // 0x2BE2F0

// --- externals (not yet reversed unless noted; exact
// original mangling, TERAMATI via PLT/GOT relocations) ---
extern "C" void* RwEngineInstance; // 0x89A358, RwTexture.cpp
RwFrame* RwFrameUpdateObjects(RwFrame* frame); // RwFrame.cpp
void _rwObjectHasFrameReleaseFrame(void* object);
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
int32 _rwPluginRegistryGetPluginOffset(
    const RwPluginRegistry* registry, uint32 pluginID);
void _rwPluginRegistryInitObject(const RwPluginRegistry* registry,
                                 void* object);
void _rwPluginRegistryDeInitObject(const RwPluginRegistry* registry,
                                   void* object);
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
RwStream* RwStreamSkip(RwStream* stream, uint32 offset);
RwStream* _rwStreamWriteVersionedChunkHeader(RwStream* stream,
                                             int32 type,
                                             int32 size,
                                             uint32 version,
                                             uint32 buildNum);
void* RwMemRealToFloat32(void* mem, uint32 size);
void* RwMemFloat32ToReal(void* mem, uint32 size);
void* RwMemLittleEndian32(void* mem, uint32 size);
void* RwMemNative32(void* mem, uint32 size);
float _rwSqrt(float num);
void RwErrorSet(RwError* error);
int32 _rwerror(int32 code, ...);
RwFreeList* RwFreeListCreateAndPreallocateSpace(
    int32 entrySize, int32 entriesPerBlock, int32 alignment,
    int32 numBlocksToPrealloc, RwFreeList* freeList);
void RwFreeListDestroy(RwFreeList* freeList);
void RwFreeListForAllUsed(RwFreeList* freeList,
                          void (*callBack)(void*, void*),
                          void* data);

// --- module state (TERAMATI addresses/initial values) ---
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
struct LightGlobals {
    RwFreeList* lightFreeList; // 0x00
};
} // namespace
static PluginRegistryStorage lightTKList = {0x68, 0x68, 0, 0,
                                            nullptr, nullptr};
static int32 _rpLightFreeListBlockSize = 32;
static int32 _rpLightFreeListPreallocBlocks = 1;
alignas(8) static unsigned char _rpLightFreeList[0x38];
static RwModuleInfo lightModule;

static RwPluginRegistry* LightRegistry() {
    return reinterpret_cast<RwPluginRegistry*>(&lightTKList);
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
static LightGlobals* ModuleGlobals() {
    return reinterpret_cast<LightGlobals*>(
        Engine() + lightModule.globalsOffset);
}

// Shared create/stream-read initialisation (INFERENSI
// spelling; the store sequence is TERAMATI in both bodies).
// lFrame (+0x10) and pad (+0x63) are never written.
static void InitLight(RpLight* light, uint8 subType) {
    light->object.object.subType = subType;
    light->object.sync = LightSync;
    light->object.object.privateFlags = 1;
    light->object.object.flags = 0;
    light->object.object.parent = nullptr;
    light->isMainLight = 0;
    light->inWorld.next = nullptr;
    light->inWorld.prev = nullptr;
    light->object.object.type = 3; // rpLIGHT
    light->color[3] = 1.0f;
    light->minusCosAngle = 1.0f;
    light->WorldSectorsInLight.link.next =
        &light->WorldSectorsInLight.link;
    light->WorldSectorsInLight.link.prev =
        &light->WorldSectorsInLight.link;
    light->radius = 0.0f;
    light->color[0] = 1.0f;
    light->color[1] = 1.0f;
    light->color[2] = 1.0f;
    light->object.object.flags = 3;
    light->lightFrame = static_cast<uint16>(
        *reinterpret_cast<uint16*>(Engine() + 0x12) - 1);
    _rwPluginRegistryInitObject(LightRegistry(), light);
}

RpLight* RpLightSetRadius(RpLight* light, float radius) {
    RwFrame* frame =
        static_cast<RwFrame*>(light->object.object.parent);
    light->radius = radius;
    if (frame)
        RwFrameUpdateObjects(frame);
    return light;
}

RpLight* RpLightSetColor(RpLight* light,
                         const RwRGBAReal* color) {
    light->color[0] = color->red;
    light->color[1] = color->green;
    light->color[2] = color->blue;
    light->color[3] = color->alpha;
    light->object.object.privateFlags =
        (color->red == color->green &&
         color->red == color->blue)
            ? 1
            : 0;
    return light;
}

float RpLightGetConeAngle(const RpLight* light) {
    // Inlined acosf in the original (TERAMATI polynomial).
    return std::acos(-light->minusCosAngle);
}

RpLight* RpLightSetConeAngle(RpLight* light, float angle) {
    if (angle < 0.0f || angle > 3.1415927410125732f)
        return nullptr;
    light->minusCosAngle = -std::cos(angle);
    return light;
}

int32 RpLightRegisterPlugin(
    int32 size, uint32 pluginID,
    void* (*constructCB)(void*, int32, int32),
    void* (*destructCB)(void*, int32, int32),
    void* (*copyCB)(void*, const void*, int32, int32)) {
    return _rwPluginRegistryAddPlugin(LightRegistry(), size,
                                      pluginID, constructCB,
                                      destructCB, copyCB);
}

RwBool RpLightRegisterPluginStream(
    uint32 pluginID,
    RwStream* (*readCB)(RwStream*, int32, void*, int32, int32),
    RwStream* (*writeCB)(RwStream*, int32, const void*, int32,
                         int32),
    int32 (*getSizeCB)(const void*, int32, int32)) {
    return _rwPluginRegistryAddPluginStream(
        LightRegistry(), pluginID, readCB, writeCB, getSizeCB);
}

RwBool RpLightSetStreamAlwaysCallBack(
    uint32 pluginID, int32 (*alwaysCB)(void*, int32, int32)) {
    return _rwPluginRegistryAddPlgnStrmlwysCB(
        LightRegistry(), pluginID, alwaysCB);
}

int32 RpLightGetPluginOffset(uint32 pluginID) {
    return _rwPluginRegistryGetPluginOffset(LightRegistry(),
                                            pluginID);
}

RwBool RpLightValidatePlugins(const RpLight* /*light*/) {
    return 1;
}

int32 RpLightStreamGetSize(const RpLight* light) {
    return _rwPluginRegistryGetSize(LightRegistry(), light) +
           0x30;
}

const RpLight* RpLightStreamWrite(const RpLight* light,
                                  RwStream* stream) {
    int32 pluginSize =
        _rwPluginRegistryGetSize(LightRegistry(), light);
    if (!_rwStreamWriteVersionedChunkHeader(
            stream, 0x12, pluginSize + 0x30, 0x36003, 0xFFFF))
        return nullptr;
    if (!_rwStreamWriteVersionedChunkHeader(stream, 1, 0x18,
                                            0x36003, 0xFFFF))
        return nullptr;
    RpLightChunkInfo chunkInfo;
    chunkInfo.radius = light->radius;
    chunkInfo.red = light->color[0];
    chunkInfo.green = light->color[1];
    chunkInfo.blue = light->color[2];
    chunkInfo.minusCosAngle = light->minusCosAngle;
    chunkInfo.typeAndFlags =
        light->object.object.flags |
        (static_cast<uint32>(light->object.object.subType)
         << 16);
    RwMemRealToFloat32(&chunkInfo.radius, 4);
    RwMemRealToFloat32(&chunkInfo.red, 4);
    RwMemRealToFloat32(&chunkInfo.green, 4);
    RwMemRealToFloat32(&chunkInfo.blue, 4);
    RwMemRealToFloat32(&chunkInfo.minusCosAngle, 4);
    RwMemLittleEndian32(&chunkInfo, 0x18);
    if (!RwStreamWrite(stream, &chunkInfo, 0x18))
        return nullptr;
    if (!_rwPluginRegistryWriteDataChunks(LightRegistry(),
                                          stream, light))
        return nullptr;
    return light;
}

RpLight* RpLightStreamRead(RwStream* stream) {
    uint32 length;
    uint32 version;
    if (!RwStreamFindChunk(stream, 1, &length, &version))
        return nullptr;
    if (((version - 0x34000) >> 2) > 0x800) {
        RwError error;
        error.pluginID = 0;
        error.errorCode = _rwerror(0x80000004);
        RwErrorSet(&error);
        return nullptr;
    }
    RpLightChunkInfo chunkInfo = {};
    if (RwStreamRead(stream, &chunkInfo, length) != length)
        return nullptr;
    RwMemNative32(&chunkInfo, 0x18);
    RpLight* light = static_cast<RpLight*>(
        EngineFn<FreeListAllocFn>(0x268)(
            ModuleGlobals()->lightFreeList));
    if (!light)
        return nullptr;
    InitLight(light,
              static_cast<uint8>(chunkInfo.typeAndFlags >> 16));
    RwMemFloat32ToReal(&chunkInfo.radius, 4);
    RwMemFloat32ToReal(&chunkInfo.red, 4);
    RwMemFloat32ToReal(&chunkInfo.green, 4);
    RwMemFloat32ToReal(&chunkInfo.blue, 4);
    RwMemFloat32ToReal(&chunkInfo.minusCosAngle, 4);
    light->radius = chunkInfo.radius;
    light->color[0] = chunkInfo.red;
    light->color[1] = chunkInfo.green;
    light->color[2] = chunkInfo.blue;
    if ((version >> 8) <= 0x302) {
        float v = chunkInfo.minusCosAngle;
        light->minusCosAngle =
            -_rwSqrt(1.0f / (1.0f + v * v));
    } else {
        light->minusCosAngle = chunkInfo.minusCosAngle;
    }
    light->object.object.privateFlags =
        (light->color[0] == light->color[1] &&
         light->color[0] == light->color[2])
            ? 1
            : 0;
    light->object.object.flags =
        static_cast<uint8>(chunkInfo.typeAndFlags);
    if (!_rwPluginRegistryReadDataChunks(LightRegistry(), stream,
                                         light))
        return nullptr; // light leaks, as in the original
    return light;
}

RpLight* RpLightCreate(int32 type) {
    RpLight* light = static_cast<RpLight*>(
        EngineFn<FreeListAllocFn>(0x268)(
            ModuleGlobals()->lightFreeList));
    if (light)
        InitLight(light, static_cast<uint8>(type));
    return light;
}

RpLightChunkInfo* _rpLightChunkInfoRead(
    RwStream* stream, RpLightChunkInfo* chunkInfo,
    int32* bytesRead) {
    uint32 length;
    if (!RwStreamFindChunk(stream, 1, &length, nullptr))
        return nullptr;
    *chunkInfo = {};
    if (RwStreamRead(stream, chunkInfo, 0x18) != 0x18)
        return nullptr;
    *bytesRead = static_cast<int32>(length) + 0xC;
    RwStreamSkip(stream, length - 0x18);
    RwMemNative32(chunkInfo, length);
    RwMemFloat32ToReal(&chunkInfo->radius, 4);
    RwMemFloat32ToReal(&chunkInfo->red, 4);
    RwMemFloat32ToReal(&chunkInfo->green, 4);
    RwMemFloat32ToReal(&chunkInfo->blue, 4);
    RwMemFloat32ToReal(&chunkInfo->minusCosAngle, 4);
    return chunkInfo;
}

RwBool RpLightDestroy(RpLight* light) {
    _rwPluginRegistryDeInitObject(LightRegistry(), light);
    _rwObjectHasFrameReleaseFrame(light);
    EngineFn<FreeListFreeFn>(0x270)(
        ModuleGlobals()->lightFreeList, light);
    return 1;
}

static RwObjectHasFrame* LightSync(RwObjectHasFrame* object) {
    return object;
}

void* _rpLightClose(void* instance, int32 /*offset*/,
                    int32 /*size*/) {
    RwFreeListForAllUsed(ModuleGlobals()->lightFreeList,
                         LightTidyDestroyLight, nullptr);
    RwFreeListDestroy(ModuleGlobals()->lightFreeList);
    ModuleGlobals()->lightFreeList = nullptr;
    lightModule.numInstances--;
    return instance;
}

static void LightTidyDestroyLight(void* light, void* /*data*/) {
    _rwPluginRegistryDeInitObject(LightRegistry(), light);
    _rwObjectHasFrameReleaseFrame(light);
    EngineFn<FreeListFreeFn>(0x270)(
        ModuleGlobals()->lightFreeList, light);
}

void RpLightSetFreeListCreateParams(int32 blockSize,
                                    int32 numBlocksToPrealloc) {
    _rpLightFreeListBlockSize = blockSize;
    _rpLightFreeListPreallocBlocks = numBlocksToPrealloc;
}

void* _rpLightOpen(void* instance, int32 offset,
                   int32 /*size*/) {
    lightModule.globalsOffset = offset;
    ModuleGlobals()->lightFreeList =
        RwFreeListCreateAndPreallocateSpace(
            lightTKList.sizeOfStruct, _rpLightFreeListBlockSize,
            4, _rpLightFreeListPreallocBlocks,
            reinterpret_cast<RwFreeList*>(_rpLightFreeList));
    if (!ModuleGlobals()->lightFreeList)
        return nullptr;
    lightModule.numInstances++;
    return instance;
}
