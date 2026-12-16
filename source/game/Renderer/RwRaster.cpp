#include "RwRaster.h"

#include <cstring>

// baraster.cpp reimplementation; see RwRaster.h for status/labels.

// ---- externals (other TUs, mangling TERAMATI) --------------------
RwFreeList* RwFreeListCreateAndPreallocateSpace(int32 entrySize,
                                                int32 entriesPerBlock,
                                                int32 alignment,
                                                int32 preallocBlocks,
                                                RwFreeList* freeList);
RwBool RwFreeListDestroy(RwFreeList* freeList);
void _rwPluginRegistryInitObject(const RwPluginRegistry* registry,
                                 void* object);
void _rwPluginRegistryDeInitObject(const RwPluginRegistry* registry,
                                   void* object);
int32 _rwPluginRegistryAddPlugin(RwPluginRegistry* registry, int32 size,
                                 uint32 pluginID,
                                 RwPluginObjectConstructor ctor,
                                 RwPluginObjectDestructor dtor,
                                 RwPluginObjectCopy copy);
int32 _rwPluginRegistryGetPluginOffset(const RwPluginRegistry* registry,
                                       uint32 pluginID);
int32 _rwerror(int32 code, ...);
void RwErrorSet(RwError* error);
void _rwResourcesPurge();

// ---- file statics (initial values TERAMATI from .data) -----------
// RwModuleInfo split by the compiler into .0/.1 (TERAMATI).
struct RasterModule {
    int32 globalsOffset; // 0x89A6E0
    int32 numInstances;  // 0x89A6E4
};
static RasterModule rasterModule = {0, 0};
static RwPluginRegistry rasterTKList = {72, 72, 0, 0, nullptr,
                                        nullptr}; // 0x85A680
static int32 _rwRasterFreeListBlockSize = 128;    // 0x85A6A0
static int32 _rwRasterFreeListPreallocBlocks = 1; // 0x85A6A4
// Static RwFreeList storage, 0x38 bytes (TERAMATI address
// 0x89A6A8 and DWARF RwFreeList size).
alignas(8) static uint8 _rwRasterFreeList[0x38] = {};

static rwRasterGlobals* Module() {
    return reinterpret_cast<rwRasterGlobals*>(
        static_cast<char*>(RwEngineInstance) + rasterModule.globalsOffset);
}

template <typename Fn>
static Fn EngineFn(int32 offset) {
    return *reinterpret_cast<Fn*>(static_cast<char*>(RwEngineInstance) +
                                  offset);
}

using RasterFn = RwBool (*)(void* out, RwRaster* raster, int32 arg);
using SubRasterFn = RwBool (*)(RwRaster* raster, RwRaster* parent,
                               int32 arg);
using ClearRectFn = RwBool (*)(void* out, RwRect* rect, int32 colour);
using ClearFn = RwBool (*)(void* out, void* rect, int32 colour);
using LockFn = RwBool (*)(uint8** out, RwRaster* raster, int32 arg);
using NumLevelsFn = RwBool (*)(int32* out, RwRaster* raster, int32 arg);
using ShowRasterFn = RwBool (*)(RwRaster* raster, void* dev,
                                uint32 flags);
using FreeListAllocFn = void* (*)(RwFreeList* freeList);
using FreeListFreeFn = void (*)(RwFreeList* freeList, void* entry);

struct RasterPoint {
    int32 x;
    int32 y;
};
using RenderFn = RwBool (*)(RwRaster* raster, RasterPoint* point,
                            int32 arg);
using RenderScaledFn = RwBool (*)(RwRaster* raster, RwRect* rect,
                                  int32 arg);

// RwRaster fields past Sprite2d.h's pad (DWARF offsets TERAMATI).
static int16& RasterOffsetX(RwRaster* raster) {
    return *reinterpret_cast<int16*>(reinterpret_cast<char*>(raster) +
                                     0x28);
}
static int16& RasterOffsetY(RwRaster* raster) {
    return *reinterpret_cast<int16*>(reinterpret_cast<char*>(raster) +
                                     0x2A);
}
static uint8& RasterCType(RwRaster* raster) {
    return reinterpret_cast<uint8*>(raster)[0x2C];
}
static uint8& RasterCFlags(RwRaster* raster) {
    return reinterpret_cast<uint8*>(raster)[0x2D];
}
static uint8& RasterCFormat(RwRaster* raster) {
    return reinterpret_cast<uint8*>(raster)[0x2E];
}
static void*& RasterDbEntry(RwRaster* raster) {
    return *reinterpret_cast<void**>(reinterpret_cast<char*>(raster) +
                                     0x38);
}
static uint16& RasterPrivateFlags(RwRaster* raster) {
    return *reinterpret_cast<uint16*>(reinterpret_cast<char*>(raster) +
                                      0x40);
}

int32 RwRasterGetPluginOffset(uint32 pluginID) {
    return _rwPluginRegistryGetPluginOffset(&rasterTKList, pluginID);
}

RwRaster* RwRasterGetCurrentContext() {
    rwRasterGlobals* globals = Module();
    return globals->rasterStack[globals->rasterSP];
}

RwRaster* RwRasterRenderScaled(RwRaster* raster, RwRect* rect) {
    EngineFn<RenderScaledFn>(0x110)(raster, rect, 0);
    return raster;
}

RwRaster* RwRasterGetOffset(RwRaster* raster, int16* x, int16* y) {
    *x = RasterOffsetX(raster);
    *y = RasterOffsetY(raster);
    return raster;
}

RwRaster* RwRasterUnlock(RwRaster* raster) {
    EngineFn<RasterFn>(0x100)(nullptr, raster, 0);
    return raster;
}

RwBool RwRasterClear(int32 colour) {
    rwRasterGlobals* globals = Module();
    RwBool result = globals->rasterSP > 0;
    if (globals->rasterSP >= 1) {
        EngineFn<ClearFn>(0xF0)(nullptr, nullptr, colour);
    } else {
        RwError error;
        error.pluginID = 0;
        error.errorCode = _rwerror(0x15);
        RwErrorSet(&error);
    }
    return result;
}

RwBool RwRasterValidatePlugins(const RwRaster* /*raster*/) {
    return 1;
}

RwRaster* RwRasterRenderFast(RwRaster* raster, int32 x, int32 y) {
    RasterPoint point = {x, y};
    EngineFn<RenderFn>(0x118)(raster, &point, 0);
    return raster;
}

RwBool RwRasterClearRect(RwRect* rect, int32 colour) {
    EngineFn<ClearRectFn>(0xE8)(nullptr, rect, colour);
    return 1;
}

RwRaster* RwRasterRender(RwRaster* raster, int32 x, int32 y) {
    RasterPoint point = {x, y};
    EngineFn<RenderFn>(0x108)(raster, &point, 0);
    return raster;
}

RwRaster* RwRasterUnlockPalette(RwRaster* raster) {
    EngineFn<RasterFn>(0x140)(nullptr, raster, 0);
    return raster;
}

RwBool RwRasterDestroy(RwRaster* raster) {
    _rwPluginRegistryDeInitObject(&rasterTKList, raster);
    EngineFn<RasterFn>(0xA8)(nullptr, raster, 0);
    EngineFn<FreeListFreeFn>(0x270)(Module()->rasterFreeList, raster);
    return 1;
}

RwRaster* RwRasterPushContext(RwRaster* raster) {
    if (!EngineFn<RasterFn>(0xD8)(nullptr, raster, 0))
        return nullptr;
    rwRasterGlobals* globals = Module();
    globals->rasterStack[++globals->rasterSP] = raster;
    return raster;
}

int32 RwRasterRegisterPlugin(int32 size, uint32 pluginID,
                             RwPluginObjectConstructor ctor,
                             RwPluginObjectDestructor dtor,
                             RwPluginObjectCopy copy) {
    return _rwPluginRegistryAddPlugin(&rasterTKList, size, pluginID, ctor,
                                      dtor, copy);
}

uint8* RwRasterLockPalette(RwRaster* raster, int32 lockMode) {
    uint8* palette = nullptr;
    if (!EngineFn<LockFn>(0x138)(&palette, raster, lockMode))
        return nullptr;
    return palette;
}

RwRaster* RwRasterPopContext() {
    rwRasterGlobals* globals = Module();
    RwRaster* popped = globals->rasterStack[globals->rasterSP--];
    if (!EngineFn<RasterFn>(0xD8)(
            nullptr, globals->rasterStack[globals->rasterSP], 0))
        return nullptr;
    return popped;
}

int32 RwRasterGetNumLevels(RwRaster* raster) {
    if (!(RasterCFormat(raster) & 0x80))
        return 1;
    int32 levels = 0;
    if (!EngineFn<NumLevelsFn>(0x160)(&levels, raster, 0))
        return -1;
    return levels;
}

RwRaster* RwRasterShowRaster(RwRaster* raster, void* dev, uint32 flags) {
    _rwResourcesPurge();
    if (!EngineFn<ShowRasterFn>(0x120)(raster, dev, flags))
        return nullptr;
    return raster;
}

RwRaster* RwRasterSubRaster(RwRaster* raster, RwRaster* parent,
                            RwRect* rect) {
    if (!(RasterCFlags(raster) & 0x80))
        return nullptr;
    raster->width = rect->w;
    raster->height = rect->h;
    RasterOffsetX(raster) =
        static_cast<int16>(rect->x + RasterOffsetX(parent));
    RasterOffsetY(raster) =
        static_cast<int16>(rect->y + RasterOffsetY(parent));
    if (!EngineFn<SubRasterFn>(0xE0)(raster, parent, 0))
        return nullptr;
    raster->parent = parent->parent;
    return raster;
}

RwRaster* RwRasterCreate(int32 width, int32 height, int32 depth,
                         int32 flags) {
    RwRaster* raster = static_cast<RwRaster*>(
        EngineFn<FreeListAllocFn>(0x268)(Module()->rasterFreeList));
    if (!raster)
        return nullptr;
    RasterPrivateFlags(raster) = 0;
    RasterCFlags(raster) = 0;
    raster->width = width;
    raster->height = height;
    RasterOffsetX(raster) = 0;
    RasterOffsetY(raster) = 0;
    raster->depth = depth;
    RasterDbEntry(raster) = nullptr;
    raster->cpPixels = nullptr;
    raster->palette = nullptr;
    raster->parent = raster;
    if (!EngineFn<RasterFn>(0xA0)(nullptr, raster, flags)) {
        EngineFn<FreeListFreeFn>(0x270)(Module()->rasterFreeList, raster);
        return nullptr;
    }
    _rwPluginRegistryInitObject(&rasterTKList, raster);
    return raster;
}

uint8* RwRasterLock(RwRaster* raster, uint8 level, int32 lockMode) {
    uint8* pixels = nullptr;
    if (!EngineFn<LockFn>(0xF8)(&pixels, raster,
                                lockMode + (level << 8)))
        return nullptr;
    return pixels;
}

void* _rwRasterClose(void* instance, int32 /*offset*/, int32 /*size*/) {
    rwRasterGlobals* globals = Module();
    if (globals->rasterFreeList) {
        RwFreeListDestroy(globals->rasterFreeList);
        globals->rasterFreeList = nullptr;
    }
    rasterModule.numInstances--;
    return instance;
}

void RwRasterSetFreeListCreateParams(int32 blockSize,
                                     int32 preallocBlocks) {
    _rwRasterFreeListBlockSize = blockSize;
    _rwRasterFreeListPreallocBlocks = preallocBlocks;
}

void* _rwRasterOpen(void* instance, int32 offset, int32 /*size*/) {
    rasterModule.globalsOffset = offset;
    rwRasterGlobals* globals = Module();
    std::memset(&globals->dummyRaster, 0, sizeof(RwRaster));
    globals->dummyRaster.width = 0;
    globals->dummyRaster.height = 0;
    globals->dummyRaster.depth = 0;
    RasterCFlags(&globals->dummyRaster) = 0x80;
    globals->dummyRaster.cpPixels = nullptr;
    globals->dummyRaster.palette = nullptr;
    RasterCType(&globals->dummyRaster) = 0;
    globals->rasterSP = 0;
    globals->rasterStack[0] = &globals->dummyRaster;
    globals->rasterFreeList = RwFreeListCreateAndPreallocateSpace(
        rasterTKList.sizeOfStruct, _rwRasterFreeListBlockSize, 4,
        _rwRasterFreeListPreallocBlocks,
        reinterpret_cast<RwFreeList*>(_rwRasterFreeList));
    if (!globals->rasterFreeList)
        return nullptr;
    rasterModule.numInstances++;
    return instance;
}
