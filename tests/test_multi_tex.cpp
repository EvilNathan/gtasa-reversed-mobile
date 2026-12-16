// Host tests for RpMultiTexture plugin (reversed, NOT
// verified on device). External RW functions are stubbed
// weak here so real definitions (MultiTexEffect.cpp /
// RpMatFx.cpp, already reversed) win when linked; the
// not-yet-reversed externals get the same weak inert
// stubs. Engine malloc/free are fakes in the
// RwEngineInstance table. No libc/libm/std::/new/delete/
// vtable/typeinfo stubs. The 8 file-static callbacks are
// reached through the captured RegisterPlugin pointers.

#undef NDEBUG
#include "../source/game/Renderer/MultiTex.h"

#include <cstdio>
#include <cstring>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

// ---- fake engine block ----------------------------------------

alignas(16) static char g_engine[0x400];
__attribute__((weak)) void* RwEngineInstance = g_engine;

alignas(16) static char g_pool[0x10000];
static uint32 g_poolNext;
static bool g_allocFail;
static int32 g_freeCalls;
static void* FakeMalloc(uint64 size) {
    if (g_allocFail)
        return nullptr;
    size = (size + 15) & ~uint64(15);
    void* p = g_pool + g_poolNext;
    g_poolNext += static_cast<uint32>(size);
    std::memset(p, 0xAA, size);
    return p;
}
static void FakeFree(void*) { g_freeCalls++; }

// ---- fake externals -------------------------------------------

static RwStream* const kStream =
    reinterpret_cast<RwStream*>(static_cast<uintptr_t>(0x1000));

static struct {
    int32 errorCode, errorSetCalls, lastErrorPlugin;
    RwBool systemInit = 1;
    int32 openCalls, closeCalls;
    int32 enginePluginOffset, materialPluginOffset;
    int32 streamPluginResult;
    int32 engineSize;
    uint32 enginePluginID, materialPluginID, streamPluginID;
    void* (*openCb)(void*, int32, int32);
    void* (*closeCb)(void*, int32, int32);
    void* (*ctorCb)(void*, int32, int32);
    void* (*dtorCb)(void*, int32, int32);
    void* (*copyCb)(void*, const void*, int32, int32);
    RwStream* (*readCb)(RwStream*, int32, void*, int32, int32);
    RwStream* (*writeCb)(RwStream*, int32, const void*, int32,
                         int32);
    int32 (*sizeCb)(const void*, int32, int32);
    int32 texDestroyCalls;
    RwTexture* lastTexDestroyed;
    int32 effectDestroyCalls, effectAddRefCalls;
    RpMTEffect* findResult;
    RpMTEffect dummy;
    bool dummyFail;
    char setName[32];
    // stream read queue (raw bytes)
    uint8 readBytes[256];
    int32 readPos, readLen;
    bool readIntFail, readFail;
    int32 readIntValue;
    // texture stream read queue
    RwTexture* texReadQueue[8];
    int32 texReadPos;
    bool texReadFail;
    // stream write log
    uint8 written[256];
    int32 writtenLen;
    bool writeFail, writeIntFail;
    int32 writtenInt;
    int32 texWriteCalls;
    bool texWriteFail;
    char stringWritten[64];
    bool stringWriteFail;
    char stringRead[64];
    bool stringReadFail;
} g;

__attribute__((weak)) int32 _rwerror(int32 code, ...) {
    g.errorCode = code;
    return code + 1;
}
__attribute__((weak)) void RwErrorSet(RwError* error) {
    g.errorSetCalls++;
    g.lastErrorPlugin = error->pluginID;
    CHECK(error->errorCode == g.errorCode + 1);
}
__attribute__((weak)) RwBool _rpMTEffectSystemInit() {
    return g.systemInit;
}
__attribute__((weak)) RwBool _rpMTEffectOpen() {
    g.openCalls++;
    return 0; // ignored by caller (quirk)
}
__attribute__((weak)) RwBool _rpMTEffectClose() {
    g.closeCalls++;
    return 0;
}
__attribute__((weak)) int32 RwEngineRegisterPlugin(
    int32 size, uint32 pluginID,
    void* (*open)(void*, int32, int32),
    void* (*close)(void*, int32, int32)) {
    g.engineSize = size;
    g.enginePluginID = pluginID;
    g.openCb = open;
    g.closeCb = close;
    return g.enginePluginOffset;
}
__attribute__((weak)) int32 RpMaterialRegisterPlugin(
    int32, uint32 pluginID, void* (*ctor)(void*, int32, int32),
    void* (*dtor)(void*, int32, int32),
    void* (*copy)(void*, const void*, int32, int32)) {
    g.materialPluginID = pluginID;
    g.ctorCb = ctor;
    g.dtorCb = dtor;
    g.copyCb = copy;
    return g.materialPluginOffset;
}
__attribute__((weak)) int32 RpMaterialRegisterPluginStream(
    uint32 pluginID,
    RwStream* (*read)(RwStream*, int32, void*, int32, int32),
    RwStream* (*write)(RwStream*, int32, const void*, int32,
                       int32),
    int32 (*size)(const void*, int32, int32)) {
    g.streamPluginID = pluginID;
    g.readCb = read;
    g.writeCb = write;
    g.sizeCb = size;
    return g.streamPluginResult;
}
__attribute__((weak)) RwBool RwTextureDestroy(RwTexture* t) {
    g.texDestroyCalls++;
    g.lastTexDestroyed = t;
    return 1;
}
__attribute__((weak)) void RpMTEffectDestroy(RpMTEffect*) {
    g.effectDestroyCalls++;
}
__attribute__((weak)) RpMTEffect* RpMTEffectAddRef(
    RpMTEffect* e) {
    g.effectAddRefCalls++;
    return e;
}
__attribute__((weak)) RpMTEffect* RpMTEffectFind(char*) {
    return g.findResult;
}
__attribute__((weak)) RpMTEffect* RpMTEffectCreateDummy() {
    return g.dummyFail ? nullptr : &g.dummy;
}
__attribute__((weak)) RpMTEffect* RpMTEffectSetName(
    RpMTEffect* e, char* name) {
    std::strncpy(g.setName, name, sizeof(g.setName) - 1);
    return e;
}
__attribute__((weak)) RwStream* RwStreamReadInt32(
    RwStream* stream, int32* value, uint32) {
    if (g.readIntFail)
        return nullptr;
    *value = g.readIntValue;
    return stream;
}
__attribute__((weak)) RwStream* RwStreamWriteInt32(
    RwStream* stream, const int32* value, uint32) {
    if (g.writeIntFail)
        return nullptr;
    g.writtenInt = *value;
    return stream;
}
__attribute__((weak)) uint32 RwStreamRead(RwStream*, void* buf,
                                          uint32 length) {
    if (g.readFail)
        return 0;
    std::memcpy(buf, g.readBytes + g.readPos, length);
    g.readPos += static_cast<int32>(length);
    return length;
}
__attribute__((weak)) RwStream* RwStreamWrite(
    RwStream* stream, const void* buf, uint32 length) {
    if (g.writeFail)
        return nullptr;
    std::memcpy(g.written + g.writtenLen, buf, length);
    g.writtenLen += static_cast<int32>(length);
    return stream;
}
__attribute__((weak)) uint32 RwEngineGetVersion() {
    return 0x12345678u;
}
__attribute__((weak)) RwStream* _rpMatFXStreamReadTexture(
    RwStream* stream, RwTexture** texture) {
    if (g.texReadFail)
        return nullptr;
    *texture = g.texReadQueue[g.texReadPos++];
    return stream;
}
__attribute__((weak)) RwStream* _rpMatFXStreamWriteTexture(
    RwStream* stream, const RwTexture*) {
    g.texWriteCalls++;
    return g.texWriteFail ? nullptr : stream;
}
__attribute__((weak)) int32 _rpMatFXStreamSizeTexture(
    const RwTexture* t) {
    return t ? 10 : 4;
}
__attribute__((weak)) const char* _rwStringStreamWrite(
    const char* string, RwStream*) {
    if (g.stringWriteFail)
        return nullptr;
    std::strncpy(g.stringWritten, string,
                 sizeof(g.stringWritten) - 1);
    return string;
}
__attribute__((weak)) int32 _rwStringStreamGetSize(
    const char* string) {
    return static_cast<int32>(std::strlen(string)) + 8;
}
__attribute__((weak)) char* _rwStringStreamFindAndRead(
    char* string, RwStream*) {
    if (g.stringReadFail)
        return nullptr;
    std::strcpy(string, g.stringRead);
    return string;
}

// ---- helpers ----------------------------------------------------

static void Reset() {
    g = {};
    g.systemInit = 1;
    g_poolNext = 0;
    g_allocFail = false;
    g_freeCalls = 0;
    std::memset(RegEntries, 0xAA, sizeof(RegEntries));
    _rpMultiTextureModule = {};
    *reinterpret_cast<void**>(g_engine + 0x248) =
        reinterpret_cast<void*>(&FakeMalloc);
    *reinterpret_cast<void**>(g_engine + 0x250) =
        reinterpret_cast<void*>(&FakeFree);
}

alignas(16) static char g_material[0x100];
static RpMaterial* Material() {
    return reinterpret_cast<RpMaterial*>(g_material);
}
static RpMultiTexture*& SlotAt(int32 offset) {
    return *reinterpret_cast<RpMultiTexture**>(g_material +
                                               offset);
}

int main() {
    // Attach: system-init failure, then success + open/close.
    Reset();
    g.systemInit = 0;
    CHECK(_rpMultiTexturePluginAttach() == 0);
    CHECK(RegEntries[0].pluginID == 0xAAAAAAAAu); // untouched
    g.systemInit = 1;
    g.enginePluginOffset = 0x40;
    CHECK(_rpMultiTexturePluginAttach() == 1);
    CHECK(g.engineSize == 0x30 && g.enginePluginID == 0x12C);
    CHECK(RegEntries[8].pluginID == 0);
    CHECK(_rpMultiTextureModule.globalsOffset == 0x40);
    CHECK(g.openCb(g_material, 0, 0) == g_material);
    CHECK(_rpMultiTextureModule.numInstances == 1);
    CHECK(g.openCalls == 1);
    CHECK(g.closeCb(g_material, 0, 0) == g_material);
    CHECK(_rpMultiTextureModule.numInstances == 0);
    CHECK(g.closeCalls == 1);
    g.enginePluginOffset = -1;
    CHECK(_rpMultiTexturePluginAttach() == 0);
    CHECK(_rpMultiTextureModule.globalsOffset == -1);

    // Register: failure paths + half-registered quirk.
    // (Platform 8: RegEntries has 9 entries, so the
    // original's platform 9+ registration overruns into
    // _rpMultiTextureModule — quirk, not exercised here.)
    Reset();
    std::memset(RegEntries, 0, sizeof(RegEntries)); // attach
    g.materialPluginOffset = -1;
    CHECK(_rpMaterialRegisterMultiTexturePlugin(
              rwID_PCD3D8, 0x777, 0x20) == 0);
    g.materialPluginOffset = 0x30;
    g.streamPluginResult = -1;
    CHECK(_rpMaterialRegisterMultiTexturePlugin(
              rwID_PCD3D8, 0x777, 0x20) == 0);
    CHECK(RegEntries[rwID_PCD3D8].materialOffset == 0x30);
    CHECK(RegEntries[rwID_PCD3D8].pluginID == 0); // quirk
    CHECK(RpMaterialQueryMultiTexturePlatform(rwID_PCD3D8) ==
          0);
    g.streamPluginResult = 0;
    CHECK(_rpMaterialRegisterMultiTexturePlugin(
              rwID_PCD3D8, 0x777, 0x20) == 1);
    CHECK(g.materialPluginID == 0x777 &&
          g.streamPluginID == 0x777);
    CHECK(RegEntries[rwID_PCD3D8].platformID == rwID_PCD3D8);
    CHECK(RegEntries[rwID_PCD3D8].pluginID == 0x777);
    CHECK(RegEntries[rwID_PCD3D8].extensionSize == 0x20);
    CHECK(RpMaterialQueryMultiTexturePlatform(rwID_PCD3D8) ==
          1);
    CHECK(RpMaterialQueryMultiTexturePlatform(rwID_PCD3D7) ==
          0);

    // Constructor / Create / accessors / Get / Destroy.
    std::memset(g_material, 0xAA, sizeof(g_material));
    CHECK(g.ctorCb(g_material, 0x30, 8) == g_material);
    CHECK(SlotAt(0x30) == nullptr);
    CHECK(RpMaterialGetMultiTexture(Material(), rwID_PCD3D8) ==
          nullptr);
    CHECK(RpMaterialGetMultiTexture(Material(), rwID_PCD3D7) ==
          nullptr); // unregistered platform
    CHECK(RpMaterialCreateMultiTexture(Material(), rwID_PCD3D8,
                                       3) == Material());
    RpMultiTexture* mt =
        RpMaterialGetMultiTexture(Material(), rwID_PCD3D8);
    CHECK(mt != nullptr && mt == SlotAt(0x30));
    CHECK(RpMultiTextureGetNumTextures(mt) == 3);
    CHECK(mt->regEntry == &RegEntries[rwID_PCD3D8]);
    CHECK(mt->extension ==
          reinterpret_cast<char*>(mt) + sizeof(RpMultiTexture));
    CHECK(mt->textures[0] == nullptr && mt->effect == nullptr);
    RwTexture texA{}, texB{};
    texA.refCount = 1;
    texB.refCount = 5;
    CHECK(RpMultiTextureSetTexture(mt, 0, &texA) == mt);
    CHECK(texA.refCount == 2);
    CHECK(RpMultiTextureGetTexture(mt, 0) == &texA);
    RpMultiTextureSetTexture(mt, 0, &texB); // destroys texA
    CHECK(g.texDestroyCalls == 1 &&
          g.lastTexDestroyed == &texA);
    CHECK(texB.refCount == 6);
    RpMultiTextureSetTexture(mt, 1, nullptr);
    CHECK(RpMultiTextureSetCoords(mt, 2, 0x1AB) == mt);
    CHECK(RpMultiTextureGetCoords(mt, 2) == 0xAB); // byte
    RpMTEffect effect{};
    std::strcpy(effect.name, "fx");
    CHECK(RpMultiTextureSetEffect(mt, &effect) == mt);
    CHECK(g.effectAddRefCalls == 1);
    CHECK(RpMultiTextureGetEffect(mt) == &effect);
    RpMTEffect effect2{};
    RpMultiTextureSetEffect(mt, &effect2); // destroys old
    CHECK(g.effectDestroyCalls == 1);
    CHECK(g.effectAddRefCalls == 2);
    RpMultiTextureSetEffect(mt, &effect);

    // StreamGetSize / StreamWrite.
    CHECK(g.sizeCb(g_material, 0x30, 8) ==
          3 + 8 + 10 + 4 + 4 + (2 + 8) + 0xC);
    alignas(16) static char emptyMat[0x100];
    std::memset(emptyMat, 0, sizeof(emptyMat));
    CHECK(g.sizeCb(emptyMat, 0x30, 8) == 0);
    CHECK(g.writeCb(kStream, 0, emptyMat, 0x30, 8) == kStream);
    CHECK(g.writeCb(kStream, 0, g_material, 0x30, 8) ==
          kStream);
    CHECK(g.writtenInt == 0x12345678);
    CHECK(g.writtenLen == 4 + 3);
    CHECK(g.written[0] == rwID_PCD3D8 && g.written[1] == 3 &&
          g.written[2] == 1 && g.written[3] == 0);
    CHECK(g.written[4] == 0 && g.written[6] == 0xAB);
    CHECK(g.texWriteCalls == 3);
    CHECK(std::strcmp(g.stringWritten, "fx") == 0);
    g.texWriteFail = true; // ignored (quirk)
    g.writtenLen = 0;
    CHECK(g.writeCb(kStream, 0, g_material, 0x30, 8) ==
          kStream);
    g.texWriteFail = false;
    g.stringWriteFail = true;
    CHECK(g.writeCb(kStream, 0, g_material, 0x30, 8) ==
          nullptr);
    g.stringWriteFail = false;
    g.writeIntFail = true;
    CHECK(g.writeCb(kStream, 0, g_material, 0x30, 8) ==
          nullptr);
    g.writeIntFail = false;

    // Copy: null source leaves dst; real copy refs textures.
    alignas(16) static char dstMat[0x100];
    std::memset(dstMat, 0, sizeof(dstMat));
    auto& dstSlot = *reinterpret_cast<RpMultiTexture**>(
        dstMat + 0x30);
    dstSlot = reinterpret_cast<RpMultiTexture*>(
        static_cast<uintptr_t>(0xDEAD));
    CHECK(g.copyCb(dstMat, emptyMat, 0x30, 8) == dstMat);
    CHECK(dstSlot == reinterpret_cast<RpMultiTexture*>(
                         static_cast<uintptr_t>(0xDEAD)));
    dstSlot = nullptr;
    int32 addRefBefore = g.effectAddRefCalls;
    CHECK(g.copyCb(dstMat, g_material, 0x30, 8) == dstMat);
    CHECK(dstSlot != nullptr && dstSlot != mt);
    CHECK(dstSlot->numTextures == 3);
    CHECK(dstSlot->textures[0] == &texB &&
          texB.refCount == 7);
    CHECK(dstSlot->coordMap[2] == 0xAB);
    CHECK(dstSlot->effect == &effect);
    CHECK(g.effectAddRefCalls == addRefBefore + 1);
    CHECK(dstSlot->extension ==
          reinterpret_cast<char*>(dstSlot) +
              sizeof(RpMultiTexture));
    g_allocFail = true;
    CHECK(g.copyCb(dstMat, g_material, 0x30, 8) == nullptr);
    CHECK(g.errorSetCalls == 1 && g.lastErrorPlugin == 0);
    CHECK(g.errorCode == static_cast<int32>(0x80000013u));
    g_allocFail = false;

    // Destructor + DestroyMultiTexture.
    int32 freeBefore = g_freeCalls;
    int32 texDestroyBefore = g.texDestroyCalls;
    CHECK(g.dtorCb(dstMat, 0x30, 8) == dstMat);
    CHECK(dstSlot == nullptr);
    CHECK(g_freeCalls == freeBefore + 1);
    CHECK(g.texDestroyCalls == texDestroyBefore + 1);
    CHECK(g.dtorCb(dstMat, 0x30, 8) == dstMat); // null slot ok
    CHECK(RpMaterialDestroyMultiTexture(Material(),
                                        rwID_PCD3D8) ==
          Material());
    CHECK(SlotAt(0x30) == nullptr);
    CHECK(RpMaterialDestroyMultiTexture(Material(),
                                        rwID_PCD3D8) ==
          Material());

    // Create over existing destroys it; alloc fail stores
    // null and returns null (quirk vs Copy).
    CHECK(RpMaterialCreateMultiTexture(Material(), rwID_PCD3D8,
                                       1) == Material());
    RpMultiTexture* first = SlotAt(0x30);
    freeBefore = g_freeCalls;
    CHECK(RpMaterialCreateMultiTexture(Material(), rwID_PCD3D8,
                                       2) == Material());
    CHECK(g_freeCalls == freeBefore + 1);
    CHECK(SlotAt(0x30) != first);
    CHECK(SlotAt(0x30)->numTextures == 2);
    g_allocFail = true;
    CHECK(RpMaterialCreateMultiTexture(Material(), rwID_PCD3D8,
                                       2) == nullptr);
    CHECK(SlotAt(0x30) == nullptr);
    g_allocFail = false;

    // StreamRead: full path with found effect.
    Reset();
    std::memset(RegEntries, 0, sizeof(RegEntries)); // attach
    g.materialPluginOffset = 0x30;
    CHECK(_rpMaterialRegisterMultiTexturePlugin(
              rwID_PCD3D8, 0x777, 0) == 1);
    std::memset(g_material, 0, sizeof(g_material));
    uint8 header[4] = {rwID_PCD3D8, 2, 1, 0};
    std::memcpy(g.readBytes, header, 4);
    g.readBytes[4] = 7;
    g.readBytes[5] = 9;
    RwTexture texC{}, texD{};
    g.texReadQueue[0] = &texC;
    g.texReadQueue[1] = &texD;
    std::strcpy(g.stringRead, "fx");
    RpMTEffect found{};
    g.findResult = &found;
    CHECK(g.readCb(kStream, 0, g_material, 0x30, 8) ==
          kStream);
    mt = SlotAt(0x30);
    CHECK(mt != nullptr && mt->numTextures == 2);
    CHECK(mt->coordMap[0] == 7 && mt->coordMap[1] == 9);
    CHECK(mt->textures[0] == &texC &&
          mt->textures[1] == &texD);
    CHECK(mt->effect == &found);
    CHECK(mt->extension == nullptr); // extensionSize 0
    CHECK(g.effectAddRefCalls == 1);
    CHECK(g.effectDestroyCalls == 1); // balances find

    // StreamRead: dummy effect path.
    g.readPos = 0;
    g.texReadPos = 0;
    g.findResult = nullptr;
    std::memset(g_material, 0, sizeof(g_material));
    CHECK(g.readCb(kStream, 0, g_material, 0x30, 8) ==
          kStream);
    CHECK(SlotAt(0x30)->effect == &g.dummy);
    CHECK(std::strcmp(g.setName, "fx") == 0);

    // StreamRead failures destroy the block, slot untouched.
    auto expectReadFail = [&]() {
        std::memset(g_material, 0, sizeof(g_material));
        SlotAt(0x30) = reinterpret_cast<RpMultiTexture*>(
            static_cast<uintptr_t>(0xBEEF));
        int32 frees = g_freeCalls;
        CHECK(g.readCb(kStream, 0, g_material, 0x30, 8) ==
              nullptr);
        CHECK(SlotAt(0x30) ==
              reinterpret_cast<RpMultiTexture*>(
                  static_cast<uintptr_t>(0xBEEF)));
        return frees;
    };
    g.readPos = 0;
    g.texReadPos = 0;
    g.readIntFail = true;
    expectReadFail();
    g.readIntFail = false;
    g.readPos = 0;
    g.readFail = true;
    expectReadFail();
    g.readFail = false;
    g.readPos = 0;
    g.texReadPos = 0;
    g.texReadFail = true;
    CHECK(expectReadFail() < g_freeCalls); // block freed
    g.texReadFail = false;
    g.readPos = 0;
    g.texReadPos = 0;
    g.stringReadFail = true;
    expectReadFail();
    g.stringReadFail = false;
    g.readPos = 0;
    g.texReadPos = 0;
    g.dummyFail = true;
    expectReadFail();
    g.dummyFail = false;
    g.readPos = 0;
    g_allocFail = true;
    expectReadFail();
    g_allocFail = false;

    if (failures == 0)
        std::printf("test_multi_tex: all checks passed\n");
    return failures ? 1 : 0;
}
