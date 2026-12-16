// Host tests for RpLight (balight.cpp, reversed, NOT
// device-verified). Symbols already reversed elsewhere
// (RwEngineInstance from RwTexture.cpp, RwFrameUpdateObjects
// from RwFrame.cpp) get weak out-of-line stubs at the front so
// the strong definitions win when linked together. Every other
// external is not reversed yet, so its recording stub below is
// strong. No libc/libm/std::/new/delete/vtable/typeinfo stubs.

#undef NDEBUG
#include "../source/game/Renderer/RpLight.h"

#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <vector>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

// ---- weak stubs (already reversed elsewhere) ----------------
alignas(16) static unsigned char g_engine[0x400];
__attribute__((weak)) void* stub_RwEngineInstance
    asm("RwEngineInstance") = g_engine;

static RwFrame* g_updatedFrame;
static int g_updateCount;
__attribute__((weak)) RwFrame* RwFrameUpdateObjects(
    RwFrame* frame) {
    g_updatedFrame = frame;
    g_updateCount++;
    return frame;
}

// ---- strong recording stubs (not yet reversed) --------------
static std::map<std::string, int> g_calls;
static void Call(const char* name) { g_calls[name]++; }
static int Calls(const char* name) { return g_calls[name]; }

static const RwPluginRegistry* g_registry;
static int32 g_pluginSize = 0x20;
static void* g_lastObject;
static int32 g_regSize, g_regOffset = 0x70;
static uint32 g_regPluginID;
static void* g_regCtor, *g_regDtor, *g_regCopy, *g_regRead,
    *g_regWrite, *g_regGetSize, *g_regAlways;
static bool g_readChunksOk = true, g_writeChunksOk = true;

void _rwObjectHasFrameReleaseFrame(void* object) {
    Call("releaseFrame");
    g_lastObject = object;
}
int32 _rwPluginRegistryAddPlugin(
    RwPluginRegistry* registry, int32 size, uint32 pluginID,
    void* (*constructCB)(void*, int32, int32),
    void* (*destructCB)(void*, int32, int32),
    void* (*copyCB)(void*, const void*, int32, int32)) {
    Call("addPlugin");
    g_registry = registry;
    g_regSize = size;
    g_regPluginID = pluginID;
    g_regCtor = reinterpret_cast<void*>(constructCB);
    g_regDtor = reinterpret_cast<void*>(destructCB);
    g_regCopy = reinterpret_cast<void*>(copyCB);
    return g_regOffset;
}
RwBool _rwPluginRegistryAddPluginStream(
    RwPluginRegistry* registry, uint32 pluginID,
    RwStream* (*readCB)(RwStream*, int32, void*, int32, int32),
    RwStream* (*writeCB)(RwStream*, int32, const void*, int32,
                         int32),
    int32 (*getSizeCB)(const void*, int32, int32)) {
    Call("addPluginStream");
    g_registry = registry;
    g_regPluginID = pluginID;
    g_regRead = reinterpret_cast<void*>(readCB);
    g_regWrite = reinterpret_cast<void*>(writeCB);
    g_regGetSize = reinterpret_cast<void*>(getSizeCB);
    return 1;
}
RwBool _rwPluginRegistryAddPlgnStrmlwysCB(
    RwPluginRegistry* registry, uint32 pluginID,
    int32 (*alwaysCB)(void*, int32, int32)) {
    Call("addAlways");
    g_registry = registry;
    g_regPluginID = pluginID;
    g_regAlways = reinterpret_cast<void*>(alwaysCB);
    return 1;
}
int32 _rwPluginRegistryGetPluginOffset(
    const RwPluginRegistry* registry, uint32 pluginID) {
    Call("getPluginOffset");
    g_registry = registry;
    g_regPluginID = pluginID;
    return g_regOffset;
}
void _rwPluginRegistryInitObject(const RwPluginRegistry* registry,
                                 void* object) {
    Call("initObject");
    g_registry = registry;
    g_lastObject = object;
}
void _rwPluginRegistryDeInitObject(
    const RwPluginRegistry* registry, void* object) {
    Call("deInitObject");
    g_registry = registry;
    g_lastObject = object;
}
int32 _rwPluginRegistryGetSize(const RwPluginRegistry* registry,
                               const void* object) {
    Call("getSize");
    g_registry = registry;
    g_lastObject = const_cast<void*>(object);
    return g_pluginSize;
}
RwStream* _rwPluginRegistryWriteDataChunks(
    const RwPluginRegistry* registry, RwStream* stream,
    const void* object) {
    Call("writeChunks");
    g_registry = registry;
    g_lastObject = const_cast<void*>(object);
    return g_writeChunksOk ? stream : nullptr;
}
RwStream* _rwPluginRegistryReadDataChunks(
    const RwPluginRegistry* registry, RwStream* stream,
    void* object) {
    Call("readChunks");
    g_registry = registry;
    g_lastObject = object;
    return g_readChunksOk ? stream : nullptr;
}

struct FakeStream {
    std::vector<unsigned char> in;
    size_t inPos = 0;
    std::vector<unsigned char> out;
    bool findOk = true;
    uint32 chunkLength = 0x18;
    uint32 chunkVersion = 0x36003;
    uint32 findType = 0;
    bool headerOk = true;
    bool writeOk = true;
    std::vector<std::vector<int32>> headers;
    uint32 skipped = 0;
};
static RwStream* AsStream(FakeStream& s) {
    return reinterpret_cast<RwStream*>(&s);
}
RwBool RwStreamFindChunk(RwStream* stream, uint32 type,
                         uint32* length, uint32* version) {
    Call("findChunk");
    auto* s = reinterpret_cast<FakeStream*>(stream);
    s->findType = type;
    if (!s->findOk)
        return 0;
    if (length)
        *length = s->chunkLength;
    if (version)
        *version = s->chunkVersion;
    return 1;
}
uint32 RwStreamRead(RwStream* stream, void* buffer,
                    uint32 length) {
    Call("streamRead");
    auto* s = reinterpret_cast<FakeStream*>(stream);
    size_t avail = s->in.size() - s->inPos;
    size_t n = avail < length ? avail : length;
    std::memcpy(buffer, s->in.data() + s->inPos, n);
    s->inPos += n;
    return static_cast<uint32>(n);
}
RwStream* RwStreamWrite(RwStream* stream, const void* buffer,
                        uint32 length) {
    Call("streamWrite");
    auto* s = reinterpret_cast<FakeStream*>(stream);
    if (!s->writeOk)
        return nullptr;
    const auto* p = static_cast<const unsigned char*>(buffer);
    s->out.insert(s->out.end(), p, p + length);
    return stream;
}
RwStream* RwStreamSkip(RwStream* stream, uint32 offset) {
    Call("streamSkip");
    reinterpret_cast<FakeStream*>(stream)->skipped = offset;
    return stream;
}
RwStream* _rwStreamWriteVersionedChunkHeader(RwStream* stream,
                                             int32 type,
                                             int32 size,
                                             uint32 version,
                                             uint32 buildNum) {
    Call("writeHeader");
    auto* s = reinterpret_cast<FakeStream*>(stream);
    s->headers.push_back({type, size,
                          static_cast<int32>(version),
                          static_cast<int32>(buildNum)});
    return s->headerOk ? stream : nullptr;
}
static uint32 g_memSizes[8];
static int g_memCount;
static void* MemStub(const char* name, void* mem, uint32 size) {
    Call(name);
    if (g_memCount < 8)
        g_memSizes[g_memCount] = size;
    g_memCount++;
    return mem;
}
void* RwMemRealToFloat32(void* mem, uint32 size) {
    return MemStub("realToFloat32", mem, size);
}
void* RwMemFloat32ToReal(void* mem, uint32 size) {
    return MemStub("float32ToReal", mem, size);
}
void* RwMemLittleEndian32(void* mem, uint32 size) {
    return MemStub("littleEndian32", mem, size);
}
void* RwMemNative32(void* mem, uint32 size) {
    return MemStub("native32", mem, size);
}
float _rwSqrt(float num) {
    Call("rwSqrt");
    return std::sqrt(num);
}
static RwError g_lastError;
void RwErrorSet(RwError* error) {
    Call("errorSet");
    g_lastError = *error;
}
int32 _rwerror(int32 code, ...) {
    Call("rwerror");
    return code;
}
static int32 g_flEntrySize, g_flBlockSize, g_flAlignment,
    g_flPrealloc;
static void* g_flStorage;
static bool g_flOk = true;
alignas(8) static unsigned char g_fakeFreeList[0x38];
RwFreeList* RwFreeListCreateAndPreallocateSpace(
    int32 entrySize, int32 entriesPerBlock, int32 alignment,
    int32 numBlocksToPrealloc, RwFreeList* freeList) {
    Call("freeListCreate");
    g_flEntrySize = entrySize;
    g_flBlockSize = entriesPerBlock;
    g_flAlignment = alignment;
    g_flPrealloc = numBlocksToPrealloc;
    g_flStorage = freeList;
    return g_flOk ? reinterpret_cast<RwFreeList*>(g_fakeFreeList)
                  : nullptr;
}
void RwFreeListDestroy(RwFreeList* freeList) {
    Call("freeListDestroy");
    CHECK(freeList ==
          reinterpret_cast<RwFreeList*>(g_fakeFreeList));
}
static std::vector<void*> g_usedLights;
void RwFreeListForAllUsed(RwFreeList* freeList,
                          void (*callBack)(void*, void*),
                          void* data) {
    Call("forAllUsed");
    CHECK(freeList ==
          reinterpret_cast<RwFreeList*>(g_fakeFreeList));
    CHECK(data == nullptr);
    for (void* light : g_usedLights)
        callBack(light, data);
}

// Engine free-list alloc/free function pointers.
static bool g_allocOk = true;
static std::vector<void*> g_freed;
static void* FakeAlloc(RwFreeList* freeList) {
    CHECK(freeList ==
          reinterpret_cast<RwFreeList*>(g_fakeFreeList));
    if (!g_allocOk)
        return nullptr;
    void* p = std::malloc(0x68);
    std::memset(p, 0xAB, 0x68);
    return p;
}
static void FakeFree(RwFreeList* freeList, void* entry) {
    CHECK(freeList ==
          reinterpret_cast<RwFreeList*>(g_fakeFreeList));
    g_freed.push_back(entry);
    std::free(entry);
}

static void* DummyCtor(void* o, int32, int32) { return o; }
static void* DummyCopy(void* d, const void*, int32, int32) {
    return d;
}
static RwStream* DummyRead(RwStream* s, int32, void*, int32,
                           int32) {
    return s;
}
static RwStream* DummyWrite(RwStream* s, int32, const void*,
                            int32, int32) {
    return s;
}
static int32 DummySize(const void*, int32, int32) { return 0; }
static int32 DummyAlways(void*, int32, int32) { return 1; }

int main() {
    std::memset(g_engine, 0, sizeof(g_engine));
    *reinterpret_cast<uint16*>(g_engine + 0x12) = 7;
    *reinterpret_cast<void**>(g_engine + 0x268) =
        reinterpret_cast<void*>(&FakeAlloc);
    *reinterpret_cast<void**>(g_engine + 0x270) =
        reinterpret_cast<void*>(&FakeFree);
    int32 instance = 0;

    // _rpLightOpen: default params 32/1, entry size 0x68.
    CHECK(_rpLightOpen(&instance, 0x40, 8) == &instance);
    CHECK(g_flEntrySize == 0x68 && g_flBlockSize == 32 &&
          g_flAlignment == 4 && g_flPrealloc == 1);
    CHECK(g_flStorage != nullptr);

    // RpLightCreate defaults + untouched lFrame/pad.
    RpLight* light = RpLightCreate(rpLIGHTSPOT);
    CHECK(light != nullptr);
    CHECK(light->object.object.type == 3);
    CHECK(light->object.object.subType == rpLIGHTSPOT);
    CHECK(light->object.object.flags == 3);
    CHECK(light->object.object.privateFlags == 1);
    CHECK(light->object.object.parent == nullptr);
    CHECK(light->object.sync != nullptr);
    CHECK(light->object.sync(&light->object) == &light->object);
    CHECK(light->radius == 0.0f);
    CHECK(light->color[0] == 1.0f && light->color[1] == 1.0f &&
          light->color[2] == 1.0f && light->color[3] == 1.0f);
    CHECK(light->minusCosAngle == 1.0f);
    CHECK(light->WorldSectorsInLight.link.next ==
          &light->WorldSectorsInLight.link);
    CHECK(light->WorldSectorsInLight.link.prev ==
          &light->WorldSectorsInLight.link);
    CHECK(light->inWorld.next == nullptr &&
          light->inWorld.prev == nullptr);
    CHECK(light->lightFrame == 6); // renderFrame 7 - 1
    CHECK(light->isMainLight == 0);
    const auto* raw =
        reinterpret_cast<const unsigned char*>(light);
    CHECK(raw[0x10] == 0xAB && raw[0x1F] == 0xAB); // lFrame
    CHECK(raw[0x63] == 0xAB && raw[0x67] == 0xAB); // pad
    CHECK(Calls("initObject") == 1 && g_lastObject == light);
    const RwPluginRegistry* registry = g_registry;
    CHECK(registry != nullptr);

    // Create alloc failure.
    g_allocOk = false;
    CHECK(RpLightCreate(1) == nullptr);
    g_allocOk = true;

    // SetRadius without/with frame.
    CHECK(RpLightSetRadius(light, 5.0f) == light);
    CHECK(light->radius == 5.0f && g_updateCount == 0);
    alignas(8) static unsigned char frameBuf[0xC8];
    light->object.object.parent = frameBuf;
    RpLightSetRadius(light, 6.0f);
    CHECK(g_updateCount == 1 &&
          g_updatedFrame ==
              reinterpret_cast<RwFrame*>(frameBuf));
    light->object.object.parent = nullptr;

    // SetColor privateFlags quirk (alpha ignored).
    RwRGBAReal grey = {0.5f, 0.5f, 0.5f, 0.25f};
    CHECK(RpLightSetColor(light, &grey) == light);
    CHECK(light->color[3] == 0.25f);
    CHECK(light->object.object.privateFlags == 1);
    RwRGBAReal tint = {0.5f, 0.5f, 0.6f, 0.5f};
    RpLightSetColor(light, &tint);
    CHECK(light->object.object.privateFlags == 0);

    // Cone angle round-trip + range + NaN quirk.
    CHECK(RpLightSetConeAngle(light, 1.0f) == light);
    CHECK(std::fabs(RpLightGetConeAngle(light) - 1.0f) < 1e-5f);
    float stored = light->minusCosAngle;
    CHECK(RpLightSetConeAngle(light, -0.1f) == nullptr);
    CHECK(RpLightSetConeAngle(light, 3.2f) == nullptr);
    CHECK(light->minusCosAngle == stored);
    CHECK(RpLightSetConeAngle(light, 0.0f) == light);
    CHECK(light->minusCosAngle == -1.0f);
    CHECK(RpLightSetConeAngle(light, 3.1415927410125732f) ==
          light);
    CHECK(std::fabs(light->minusCosAngle - 1.0f) < 1e-6f);
    CHECK(RpLightSetConeAngle(
              light, std::nanf("")) == light);
    CHECK(std::isnan(light->minusCosAngle));
    light->minusCosAngle = 0.5f;

    // Plugin registration forwarding.
    CHECK(RpLightRegisterPlugin(0x10, 0x509, DummyCtor,
                                DummyCtor, DummyCopy) == 0x70);
    CHECK(g_registry == registry && g_regSize == 0x10 &&
          g_regPluginID == 0x509);
    CHECK(g_regCtor ==
          reinterpret_cast<void*>(&DummyCtor));
    CHECK(RpLightRegisterPluginStream(0x123, DummyRead,
                                      DummyWrite,
                                      DummySize) == 1);
    CHECK(g_regPluginID == 0x123 &&
          g_regRead == reinterpret_cast<void*>(&DummyRead));
    CHECK(RpLightSetStreamAlwaysCallBack(0x124, DummyAlways) ==
          1);
    CHECK(g_regAlways ==
          reinterpret_cast<void*>(&DummyAlways));
    CHECK(RpLightGetPluginOffset(0x509) == 0x70);
    CHECK(RpLightValidatePlugins(light) == 1);
    CHECK(RpLightValidatePlugins(nullptr) == 1);

    // StreamGetSize = plugin size + 0x30.
    CHECK(RpLightStreamGetSize(light) == 0x20 + 0x30);

    // StreamWrite: headers, chunk bytes, conversions.
    light->radius = 2.0f;
    light->object.object.flags = 3;
    light->object.object.subType = rpLIGHTPOINT;
    FakeStream out;
    g_memCount = 0;
    CHECK(RpLightStreamWrite(light, AsStream(out)) == light);
    CHECK(out.headers.size() == 2);
    CHECK(out.headers[0][0] == 0x12 &&
          out.headers[0][1] == 0x20 + 0x30 &&
          out.headers[0][2] == 0x36003 &&
          out.headers[0][3] == 0xFFFF);
    CHECK(out.headers[1][0] == 1 && out.headers[1][1] == 0x18);
    CHECK(out.out.size() == 0x18);
    RpLightChunkInfo written;
    std::memcpy(&written, out.out.data(), 0x18);
    CHECK(written.radius == 2.0f && written.red == 0.5f &&
          written.green == 0.5f && written.blue == 0.6f &&
          written.minusCosAngle == 0.5f);
    CHECK(written.typeAndFlags ==
          (3u | (static_cast<uint32>(rpLIGHTPOINT) << 16)));
    CHECK(Calls("realToFloat32") == 5 &&
          Calls("littleEndian32") == 1 &&
          Calls("writeChunks") == 1);
    FakeStream outFail;
    outFail.headerOk = false;
    CHECK(RpLightStreamWrite(light, AsStream(outFail)) ==
          nullptr);
    FakeStream outWriteFail;
    outWriteFail.writeOk = false;
    CHECK(RpLightStreamWrite(light, AsStream(outWriteFail)) ==
          nullptr);
    g_writeChunksOk = false;
    FakeStream outChunkFail;
    CHECK(RpLightStreamWrite(light, AsStream(outChunkFail)) ==
          nullptr);
    g_writeChunksOk = true;

    // StreamRead (current version).
    auto makeChunk = [](float minusCos, uint32 typeAndFlags) {
        RpLightChunkInfo info = {3.0f, 0.25f, 0.25f, 0.25f,
                                 minusCos, typeAndFlags};
        std::vector<unsigned char> bytes(0x18);
        std::memcpy(bytes.data(), &info, 0x18);
        return bytes;
    };
    FakeStream in;
    in.in = makeChunk(0.75f, 5u | (129u << 16));
    RpLight* read = RpLightStreamRead(AsStream(in));
    CHECK(read != nullptr);
    CHECK(in.findType == 1);
    CHECK(read->radius == 3.0f && read->color[0] == 0.25f &&
          read->color[3] == 1.0f);
    CHECK(read->minusCosAngle == 0.75f);
    CHECK(read->object.object.subType == 129);
    CHECK(read->object.object.flags == 5);
    CHECK(read->object.object.privateFlags == 1);
    CHECK(read->lightFrame == 6);
    CHECK(Calls("float32ToReal") == 5 &&
          Calls("native32") >= 1 && Calls("readChunks") == 1);

    // Old-version minusCos conversion is dead code: the range
    // check rejects version 0x30200 before it can run.
    FakeStream inOld;
    inOld.chunkVersion = 0x30200; // (version >> 8) == 0x302
    inOld.in = makeChunk(1.0f, 3u | (1u << 16));
    CHECK(RpLightStreamRead(AsStream(inOld)) == nullptr);
    CHECK(Calls("rwSqrt") == 0);
    RpLight* readOld = RpLightCreate(1);

    // Bad version -> _rwerror(0x80000004) + RwErrorSet.
    FakeStream inBad;
inBad.chunkVersion = 0x37000;
    inBad.in = makeChunk(0.0f, 0);
    CHECK(RpLightStreamRead(AsStream(inBad)) == nullptr);
    CHECK(g_lastError.pluginID == 0 &&
          g_lastError.errorCode ==
              static_cast<int32>(0x80000004));
    // FindChunk / short read / alloc / plugin failures.
    FakeStream inNoChunk;
    inNoChunk.findOk = false;
    CHECK(RpLightStreamRead(AsStream(inNoChunk)) == nullptr);
    FakeStream inShort;
    inShort.in = {1, 2, 3};
    CHECK(RpLightStreamRead(AsStream(inShort)) == nullptr);
    g_allocOk = false;
    FakeStream inAlloc;
    inAlloc.in = makeChunk(0.0f, 0);
    CHECK(RpLightStreamRead(AsStream(inAlloc)) == nullptr);
    g_allocOk = true;
    g_readChunksOk = false;
    FakeStream inPlugin;
    inPlugin.in = makeChunk(0.0f, 0);
    size_t freedBefore = g_freed.size();
    CHECK(RpLightStreamRead(AsStream(inPlugin)) == nullptr);
    CHECK(g_freed.size() == freedBefore); // leak quirk
    g_readChunksOk = true;

    // _rpLightChunkInfoRead.
    FakeStream inInfo;
    inInfo.chunkLength = 0x20;
    inInfo.in = makeChunk(0.5f, 7u | (2u << 16));
    inInfo.in.resize(0x20, 0);
    RpLightChunkInfo info;
    int32 bytesRead = 0;
    g_memCount = 0;
    CHECK(_rpLightChunkInfoRead(AsStream(inInfo), &info,
                                &bytesRead) == &info);
    CHECK(bytesRead == 0x20 + 0xC);
    CHECK(inInfo.skipped == 0x20 - 0x18);
    CHECK(info.radius == 3.0f && info.minusCosAngle == 0.5f);
    CHECK(g_memSizes[0] == 0x20); // native32 over chunk length
    FakeStream inInfoFail;
    inInfoFail.findOk = false;
    CHECK(_rpLightChunkInfoRead(AsStream(inInfoFail), &info,
                                &bytesRead) == nullptr);
    FakeStream inInfoShort;
    inInfoShort.in = {1, 2};
    CHECK(_rpLightChunkInfoRead(AsStream(inInfoShort), &info,
                                &bytesRead) == nullptr);

    // Destroy.
    CHECK(RpLightDestroy(readOld) == 1);
    CHECK(Calls("deInitObject") >= 1 &&
          Calls("releaseFrame") >= 1);
    CHECK(!g_freed.empty() && g_freed.back() == readOld);

    // SetFreeListCreateParams + reopen after close.
    g_usedLights = {light, read};
    CHECK(_rpLightClose(&instance, 0x40, 8) == &instance);
    CHECK(Calls("forAllUsed") == 1 &&
          Calls("freeListDestroy") == 1);
    CHECK(g_freed.size() >= 2);
    RpLightSetFreeListCreateParams(64, 2);
    CHECK(_rpLightOpen(&instance, 0x40, 8) == &instance);
    CHECK(g_flBlockSize == 64 && g_flPrealloc == 2);
    // Open failure returns nullptr.
    g_usedLights.clear();
    _rpLightClose(&instance, 0x40, 8);
    g_flOk = false;
    CHECK(_rpLightOpen(&instance, 0x40, 8) == nullptr);
    g_flOk = true;

    if (failures == 0)
        std::printf("test_rp_light: all checks passed\n");
    return failures ? 1 : 0;
}
