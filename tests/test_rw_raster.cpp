// Host tests for RwRaster (baraster.cpp). No device, no game
// process. RwEngineInstance (already reversed in RwTexture.cpp)
// is stubbed weak at the front so this TU links standalone; the
// not-yet-reversed RenderWare externals (plugin registry,
// freelist, error, resources) get strong recording fakes with
// the original mangled names.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "../source/game/Renderer/RwRaster.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- weak stub: already reversed ----------------------------------
__attribute__((weak)) void* RwEngineInstance = nullptr;

// ---- recording state ----------------------------------------------
static std::vector<std::string> g_log;
static void Log(const std::string& s) { g_log.push_back(s); }
static bool Logged(const std::string& s) {
    for (auto& e : g_log)
        if (e == s)
            return true;
    return false;
}
static int LogCount(const std::string& prefix) {
    int n = 0;
    for (auto& e : g_log)
        if (e.rfind(prefix, 0) == 0)
            n++;
    return n;
}

// ---- strong fakes: not yet reversed -------------------------------
struct FakeFreeList {
    int32 entrySize;
    int32 entriesPerBlock;
    int32 alignment;
    int32 preallocBlocks;
};
static bool g_failFreeListCreate = false;
static bool g_failAlloc = false;

RwFreeList* RwFreeListCreateAndPreallocateSpace(int32 entrySize,
                                                int32 entriesPerBlock,
                                                int32 alignment,
                                                int32 preallocBlocks,
                                                RwFreeList* storage) {
    Log("freeListCreate:" + std::to_string(entrySize) + ":" +
        std::to_string(entriesPerBlock) + ":" +
        std::to_string(alignment) + ":" + std::to_string(preallocBlocks));
    if (g_failFreeListCreate)
        return nullptr;
    FakeFreeList* fl = reinterpret_cast<FakeFreeList*>(storage);
    *fl = {entrySize, entriesPerBlock, alignment, preallocBlocks};
    return storage;
}
RwBool RwFreeListDestroy(RwFreeList* freeList) {
    Log("freeListDestroy:" +
        std::to_string(
            reinterpret_cast<FakeFreeList*>(freeList)->entrySize));
    return 1;
}
void _rwPluginRegistryInitObject(const RwPluginRegistry* registry,
                                 void* /*object*/) {
    Log("pluginInit:" + std::to_string(registry->sizeOfStruct));
}
void _rwPluginRegistryDeInitObject(const RwPluginRegistry* registry,
                                   void* /*object*/) {
    Log("pluginDeInit:" + std::to_string(registry->sizeOfStruct));
}
int32 _rwPluginRegistryAddPlugin(RwPluginRegistry* registry, int32 size,
                                 uint32 pluginID,
                                 RwPluginObjectConstructor,
                                 RwPluginObjectDestructor,
                                 RwPluginObjectCopy) {
    Log("addPlugin:" + std::to_string(registry->sizeOfStruct) + ":" +
        std::to_string(size) + ":" + std::to_string(pluginID));
    return 0x48;
}
int32 _rwPluginRegistryGetPluginOffset(const RwPluginRegistry* registry,
                                       uint32 pluginID) {
    Log("pluginOffset:" + std::to_string(registry->sizeOfStruct) + ":" +
        std::to_string(pluginID));
    return 0x30;
}
int32 _rwerror(int32 code, ...) {
    Log("rwerror:" + std::to_string(code));
    return 777;
}
void RwErrorSet(RwError* error) {
    Log("errorSet:" + std::to_string(error->pluginID) + ":" +
        std::to_string(error->errorCode));
}
void _rwResourcesPurge() { Log("resourcesPurge"); }

// ---- fake engine ---------------------------------------------------
alignas(16) static uint8 g_engine[0x1000];
static const int32 kGlobalsOffset = 0x400;

template <typename Fn>
static void SetEngineFn(int32 offset, Fn fn) {
    *reinterpret_cast<Fn*>(g_engine + offset) = fn;
}
static rwRasterGlobals* Globals() {
    return reinterpret_cast<rwRasterGlobals*>(g_engine + kGlobalsOffset);
}

static RwBool g_engineResult = 1;
static uint8 g_pixels[64];
static uint8 g_palette[64];
static int32 g_numLevels = 5;

static RwBool FakeRasterFn(const char* name, void* out, RwRaster* raster,
                           int32 arg) {
    Log(std::string(name) + ":" + (out ? "out" : "null") + ":" +
        (raster ? "raster" : "null") + ":" + std::to_string(arg));
    return g_engineResult;
}
static RwBool FakeCreate(void* out, RwRaster* raster, int32 arg) {
    return FakeRasterFn("engCreate", out, raster, arg);
}
static RwBool FakeDestroy(void* out, RwRaster* raster, int32 arg) {
    return FakeRasterFn("engDestroy", out, raster, arg);
}
static RwBool FakeSetContext(void* out, RwRaster* raster, int32 arg) {
    Log(std::string("engSetContext:") +
        (raster == &Globals()->dummyRaster ? "dummy" : "raster"));
    (void)out;
    (void)arg;
    return g_engineResult;
}
static RwBool FakeSubRaster(RwRaster* raster, RwRaster* parent,
                            int32 arg) {
    Log("engSubRaster:" + std::to_string(arg) + ":" +
        std::to_string(raster->width) + "x" +
        std::to_string(raster->height));
    (void)parent;
    return g_engineResult;
}
static RwBool FakeClearRect(void* out, RwRect* rect, int32 colour) {
    Log("engClearRect:" + std::string(out ? "out" : "null") + ":" +
        std::to_string(rect->x) + "," + std::to_string(rect->y) + "," +
        std::to_string(rect->w) + "," + std::to_string(rect->h) + ":" +
        std::to_string(colour));
    return g_engineResult;
}
static RwBool FakeClear(void* out, void* rect, int32 colour) {
    Log("engClear:" + std::string(out ? "out" : "null") + ":" +
        std::string(rect ? "rect" : "null") + ":" +
        std::to_string(colour));
    return g_engineResult;
}
static RwBool FakeLock(uint8** out, RwRaster* /*raster*/, int32 arg) {
    Log("engLock:" + std::to_string(arg));
    *out = g_pixels;
    return g_engineResult;
}
static RwBool FakeUnlock(void* out, RwRaster* raster, int32 arg) {
    return FakeRasterFn("engUnlock", out, raster, arg);
}
struct Point {
    int32 x, y;
};
static RwBool FakeRender(RwRaster* /*raster*/, Point* point, int32 arg) {
    Log("engRender:" + std::to_string(point->x) + "," +
        std::to_string(point->y) + ":" + std::to_string(arg));
    return g_engineResult;
}
static RwBool FakeRenderFast(RwRaster* /*raster*/, Point* point,
                             int32 arg) {
    Log("engRenderFast:" + std::to_string(point->x) + "," +
        std::to_string(point->y) + ":" + std::to_string(arg));
    return g_engineResult;
}
static RwBool FakeRenderScaled(RwRaster* /*raster*/, RwRect* rect,
                               int32 arg) {
    Log("engRenderScaled:" + std::to_string(rect->w) + "x" +
        std::to_string(rect->h) + ":" + std::to_string(arg));
    return g_engineResult;
}
static RwBool FakeShowRaster(RwRaster* /*raster*/, void* dev,
                             uint32 flags) {
    Log("engShowRaster:" + std::string(dev ? "dev" : "null") + ":" +
        std::to_string(flags));
    return g_engineResult;
}
static RwBool FakeLockPalette(uint8** out, RwRaster* /*raster*/,
                              int32 arg) {
    Log("engLockPalette:" + std::to_string(arg));
    *out = g_palette;
    return g_engineResult;
}
static RwBool FakeUnlockPalette(void* out, RwRaster* raster, int32 arg) {
    return FakeRasterFn("engUnlockPalette", out, raster, arg);
}
static RwBool FakeGetNumLevels(int32* out, RwRaster* /*raster*/,
                               int32 arg) {
    Log("engGetNumLevels:" + std::to_string(arg));
    *out = g_numLevels;
    return g_engineResult;
}
static void* FakeFreeListAlloc(RwFreeList* freeList) {
    Log("freeListAlloc:" +
        std::to_string(
            reinterpret_cast<FakeFreeList*>(freeList)->entrySize));
    if (g_failAlloc)
        return nullptr;
    void* mem = std::calloc(1, 0x48 + 16);
    std::memset(mem, 0xAB, 0x48); // untouched fields keep pattern
    return mem;
}
static void FakeFreeListFree(RwFreeList* freeList, void* entry) {
    Log("freeListFree:" +
        std::to_string(
            reinterpret_cast<FakeFreeList*>(freeList)->entrySize));
    std::free(entry);
}

static void SetupEngine() {
    std::memset(g_engine, 0, sizeof(g_engine));
    RwEngineInstance = g_engine;
    SetEngineFn(0xA0, &FakeCreate);
    SetEngineFn(0xA8, &FakeDestroy);
    SetEngineFn(0xD8, &FakeSetContext);
    SetEngineFn(0xE0, &FakeSubRaster);
    SetEngineFn(0xE8, &FakeClearRect);
    SetEngineFn(0xF0, &FakeClear);
    SetEngineFn(0xF8, &FakeLock);
    SetEngineFn(0x100, &FakeUnlock);
    SetEngineFn(0x108, &FakeRender);
    SetEngineFn(0x110, &FakeRenderScaled);
    SetEngineFn(0x118, &FakeRenderFast);
    SetEngineFn(0x120, &FakeShowRaster);
    SetEngineFn(0x138, &FakeLockPalette);
    SetEngineFn(0x140, &FakeUnlockPalette);
    SetEngineFn(0x160, &FakeGetNumLevels);
    SetEngineFn(0x268, &FakeFreeListAlloc);
    SetEngineFn(0x270, &FakeFreeListFree);
}

static uint8& ByteAt(RwRaster* raster, int32 offset) {
    return reinterpret_cast<uint8*>(raster)[offset];
}
static int16& ShortAt(RwRaster* raster, int32 offset) {
    return *reinterpret_cast<int16*>(reinterpret_cast<char*>(raster) +
                                     offset);
}

int main() {
    SetupEngine();
    int32 instance = 0;

    // Plugin registry forwarding (rasterTKList size 72).
    CHECK(RwRasterGetPluginOffset(0x1234) == 0x30);
    CHECK(Logged("pluginOffset:72:4660"));
    CHECK(RwRasterRegisterPlugin(16, 0x99, nullptr, nullptr, nullptr) ==
          0x48);
    CHECK(Logged("addPlugin:72:16:153"));

    // Open: dummy raster + stack[0], freelist params honoured.
    RwRasterSetFreeListCreateParams(64, 3);
    Globals()->rasterStack[5] =
        reinterpret_cast<RwRaster*>(static_cast<uintptr_t>(0xDEAD));
    CHECK(_rwRasterOpen(&instance, kGlobalsOffset, 0xA8) == &instance);
    CHECK(Logged("freeListCreate:72:64:4:3"));
    CHECK(Globals()->rasterSP == 0);
    CHECK(Globals()->rasterStack[0] == &Globals()->dummyRaster);
    // stack[1..9] not cleared (quirk).
    CHECK(Globals()->rasterStack[5] ==
          reinterpret_cast<RwRaster*>(static_cast<uintptr_t>(0xDEAD)));
    CHECK(RwRasterGetCurrentContext() == &Globals()->dummyRaster);
    CHECK(Globals()->dummyRaster.width == 0);
    CHECK(Globals()->dummyRaster.height == 0);
    CHECK(Globals()->dummyRaster.depth == 0);
    CHECK(Globals()->dummyRaster.cpPixels == nullptr);
    CHECK(Globals()->dummyRaster.palette == nullptr);
    CHECK(ByteAt(&Globals()->dummyRaster, 0x2C) == 0);    // cType
    CHECK(ByteAt(&Globals()->dummyRaster, 0x2D) == 0x80); // cFlags

    // Clear with SP == 0: error path, returns 0.
    CHECK(RwRasterClear(0x11223344) == 0);
    CHECK(Logged("rwerror:21"));
    CHECK(Logged("errorSet:0:777"));
    CHECK(LogCount("engClear:") == 0);

    // Create: fields initialised, untouched ones keep 0xAB.
    RwRaster* raster = RwRasterCreate(64, 32, 32, 0x1504);
    CHECK(raster != nullptr);
    CHECK(Logged("engCreate:null:raster:5380"));
    CHECK(Logged("pluginInit:72"));
    CHECK(raster->parent == raster);
    CHECK(raster->cpPixels == nullptr && raster->palette == nullptr);
    CHECK(raster->width == 64 && raster->height == 32);
    CHECK(raster->depth == 32);
    CHECK(ShortAt(raster, 0x28) == 0 && ShortAt(raster, 0x2A) == 0);
    CHECK(ByteAt(raster, 0x2D) == 0); // cFlags
    CHECK(*reinterpret_cast<void**>(reinterpret_cast<char*>(raster) +
                                    0x38) == nullptr); // dbEntry
    CHECK(*reinterpret_cast<uint16*>(reinterpret_cast<char*>(raster) +
                                     0x40) == 0); // privateFlags
    CHECK(raster->stride == static_cast<int32>(0xABABABAB)); // untouched
    CHECK(ByteAt(raster, 0x2C) == 0xAB);                     // cType
    CHECK(ByteAt(raster, 0x2E) == 0xAB);                     // cFormat

    // Create failure in engine: freed, nullptr, no plugin init.
    int initsBefore = LogCount("pluginInit:");
    g_engineResult = 0;
    CHECK(RwRasterCreate(8, 8, 8, 0) == nullptr);
    CHECK(LogCount("pluginInit:") == initsBefore);
    CHECK(Logged("freeListFree:72"));
    g_engineResult = 1;
    // Alloc failure: nullptr, engine not called.
    int createsBefore = LogCount("engCreate:");
    g_failAlloc = true;
    CHECK(RwRasterCreate(8, 8, 8, 0) == nullptr);
    CHECK(LogCount("engCreate:") == createsBefore);
    g_failAlloc = false;

    // Push / current / clear / pop.
    CHECK(RwRasterPushContext(raster) == raster);
    CHECK(Logged("engSetContext:raster"));
    CHECK(Globals()->rasterSP == 1);
    CHECK(RwRasterGetCurrentContext() == raster);
    CHECK(RwRasterClear(0xAABBCC) == 1);
    CHECK(Logged("engClear:null:null:11189196"));
    // Push failure: SP unchanged, nullptr.
    g_engineResult = 0;
    CHECK(RwRasterPushContext(raster) == nullptr);
    CHECK(Globals()->rasterSP == 1);
    g_engineResult = 1;
    CHECK(RwRasterPopContext() == raster);
    CHECK(Logged("engSetContext:dummy"));
    CHECK(Globals()->rasterSP == 0);
    CHECK(RwRasterGetCurrentContext() == &Globals()->dummyRaster);
    // Pop failure: SP still decremented (quirk), nullptr returned.
    CHECK(RwRasterPushContext(raster) == raster);
    g_engineResult = 0;
    CHECK(RwRasterPopContext() == nullptr);
    CHECK(Globals()->rasterSP == 0);
    g_engineResult = 1;

    // Render family: raster returned regardless of engine result.
    RwRect rect = {1, 2, 30, 40};
    CHECK(RwRasterRender(raster, 10, 20) == raster);
    CHECK(Logged("engRender:10,20:0"));
    CHECK(RwRasterRenderFast(raster, -3, 7) == raster);
    CHECK(Logged("engRenderFast:-3,7:0"));
    CHECK(RwRasterRenderScaled(raster, &rect) == raster);
    CHECK(Logged("engRenderScaled:30x40:0"));
    CHECK(RwRasterClearRect(&rect, 0x55) == 1);
    CHECK(Logged("engClearRect:null:1,2,30,40:85"));
    g_engineResult = 0;
    CHECK(RwRasterRender(raster, 0, 0) == raster);
    CHECK(RwRasterClearRect(&rect, 0) == 1);
    g_engineResult = 1;

    // Offset get/set via fields.
    ShortAt(raster, 0x28) = -5;
    ShortAt(raster, 0x2A) = 9;
    int16 ox = 0, oy = 0;
    CHECK(RwRasterGetOffset(raster, &ox, &oy) == raster);
    CHECK(ox == -5 && oy == 9);
    CHECK(RwRasterValidatePlugins(raster) == 1);
    CHECK(RwRasterValidatePlugins(nullptr) == 1);

    // Lock / unlock / palette.
    CHECK(RwRasterLock(raster, 2, 5) == g_pixels);
    CHECK(Logged("engLock:517")); // 5 | (2 << 8)
    g_engineResult = 0;
    CHECK(RwRasterLock(raster, 0, 1) == nullptr);
    CHECK(RwRasterUnlock(raster) == raster); // regardless (quirk)
    g_engineResult = 1;
    CHECK(Logged("engUnlock:null:raster:0"));
    CHECK(RwRasterLockPalette(raster, 3) == g_palette);
    CHECK(Logged("engLockPalette:3"));
    g_engineResult = 0;
    CHECK(RwRasterLockPalette(raster, 3) == nullptr);
    CHECK(RwRasterUnlockPalette(raster) == raster);
    g_engineResult = 1;
    CHECK(Logged("engUnlockPalette:null:raster:0"));

    // NumLevels: cFormat high bit gates the engine call.
    ByteAt(raster, 0x2E) = 0x07;
    int levelsBefore = LogCount("engGetNumLevels:");
    CHECK(RwRasterGetNumLevels(raster) == 1);
    CHECK(LogCount("engGetNumLevels:") == levelsBefore);
    ByteAt(raster, 0x2E) = 0x87;
    CHECK(RwRasterGetNumLevels(raster) == 5);
    g_engineResult = 0;
    CHECK(RwRasterGetNumLevels(raster) == -1);
    g_engineResult = 1;

    // ShowRaster: purge first, conditional return.
    int purgesBefore = LogCount("resourcesPurge");
    CHECK(RwRasterShowRaster(raster, &instance, 7) == raster);
    CHECK(LogCount("resourcesPurge") == purgesBefore + 1);
    CHECK(Logged("engShowRaster:dev:7"));
    g_engineResult = 0;
    CHECK(RwRasterShowRaster(raster, nullptr, 0) == nullptr);
    g_engineResult = 1;

    // SubRaster: cFlags high bit gates; fields written pre-call.
    RwRaster parent{};
    RwRaster grandparent{};
    parent.parent = &grandparent;
    ShortAt(&parent, 0x28) = 100;
    ShortAt(&parent, 0x2A) = 200;
    RwRaster sub{};
    RwRect subRect = {3, 4, 50, 60};
    ByteAt(&sub, 0x2D) = 0x00;
    int subBefore = LogCount("engSubRaster:");
    CHECK(RwRasterSubRaster(&sub, &parent, &subRect) == nullptr);
    CHECK(LogCount("engSubRaster:") == subBefore);
    CHECK(sub.width == 0); // untouched
    ByteAt(&sub, 0x2D) = 0x80;
    CHECK(RwRasterSubRaster(&sub, &parent, &subRect) == &sub);
    CHECK(Logged("engSubRaster:0:50x60"));
    CHECK(sub.width == 50 && sub.height == 60);
    CHECK(ShortAt(&sub, 0x28) == 103 && ShortAt(&sub, 0x2A) == 204);
    CHECK(sub.parent == &grandparent);
    // Engine failure: nullptr but fields stay mutated (quirk).
    sub.parent = nullptr;
    RwRect subRect2 = {1, 1, 11, 22};
    g_engineResult = 0;
    CHECK(RwRasterSubRaster(&sub, &parent, &subRect2) == nullptr);
    CHECK(sub.width == 11 && sub.height == 22);
    CHECK(sub.parent == nullptr);
    g_engineResult = 1;

    // Destroy: deinit + engine + free, returns 1.
    CHECK(RwRasterDestroy(raster) == 1);
    CHECK(Logged("pluginDeInit:72"));
    CHECK(Logged("engDestroy:null:raster:0"));

    // Close: freelist destroyed + nulled; second close is a no-op
    // for the freelist but still returns instance.
    CHECK(_rwRasterClose(&instance, kGlobalsOffset, 0xA8) == &instance);
    CHECK(Logged("freeListDestroy:72"));
    CHECK(Globals()->rasterFreeList == nullptr);
    int destroysBefore = LogCount("freeListDestroy:");
    CHECK(_rwRasterClose(&instance, kGlobalsOffset, 0xA8) == &instance);
    CHECK(LogCount("freeListDestroy:") == destroysBefore);

    // Open failure: nullptr, but globals already reset (quirk).
    Globals()->rasterSP = 7;
    g_failFreeListCreate = true;
    CHECK(_rwRasterOpen(&instance, kGlobalsOffset, 0xA8) == nullptr);
    CHECK(Globals()->rasterSP == 0);
    CHECK(Globals()->rasterStack[0] == &Globals()->dummyRaster);
    CHECK(Globals()->rasterFreeList == nullptr);
    g_failFreeListCreate = false;
    CHECK(_rwRasterOpen(&instance, kGlobalsOffset, 0xA8) == &instance);
    CHECK(_rwRasterClose(&instance, kGlobalsOffset, 0xA8) == &instance);

    if (failures == 0)
        std::printf("test_rw_raster: all checks passed\n");
    return failures ? 1 : 0;
}
