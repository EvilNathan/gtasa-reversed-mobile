// Host tests for RpMaterial (bamateri.cpp, reversed, NOT
// device-verified). Symbols already reversed elsewhere
// (RwEngineInstance from RwTexture.cpp, RwTextureDestroy from
// RwTexture.cpp, RwTextureStream* from RwBinTex.cpp) get weak
// out-of-line stubs at the front so the strong definitions win
// when linked together. Every other external is not reversed
// yet, so its recording stub below is strong. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs.

#undef NDEBUG
#include "../source/game/Renderer/RpMaterial.h"

#include <cstdarg>
#include <cstdio>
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

static std::map<std::string, int> g_calls;
static void Call(const char* name) { g_calls[name]++; }
static int Calls(const char* name) { return g_calls[name]; }

static RwTexture* g_destroyedTexture;
__attribute__((weak)) RwBool RwTextureDestroy(RwTexture* texture) {
    Call("textureDestroy");
    g_destroyedTexture = texture;
    return 1;
}
static int32 g_textureStreamSize = 0x50;
__attribute__((weak)) int32
RwTextureStreamGetSize(const RwTexture* /*texture*/) {
    Call("textureStreamGetSize");
    return g_textureStreamSize;
}
static bool g_textureWriteOk = true;
__attribute__((weak)) const RwTexture*
RwTextureStreamWrite(const RwTexture* texture, RwStream*) {
    Call("textureStreamWrite");
    return g_textureWriteOk ? texture : nullptr;
}
static RwTexture* g_streamTexture;
__attribute__((weak)) RwTexture*
RwTextureStreamRead(RwStream* /*stream*/) {
    Call("textureStreamRead");
    return g_streamTexture;
}

// ---- strong recording stubs (not yet reversed) --------------
static const void* g_registry;
static void* g_lastObject;
static const void* g_copySrc;
static int32 g_regSize, g_regOffset = 0x30, g_pluginSize = 0x14;
static uint32 g_regPluginID;
static void* g_regCb[4];
static bool g_readChunksOk = true, g_writeChunksOk = true;

int32 _rwPluginRegistryAddPlugin(
    RwPluginRegistry* registry, int32 size, uint32 pluginID,
    void* (*ctor)(void*, int32, int32),
    void* (*dtor)(void*, int32, int32),
    void* (*copy)(void*, const void*, int32, int32)) {
    Call("addPlugin");
    g_registry = registry;
    g_regSize = size;
    g_regPluginID = pluginID;
    g_regCb[0] = reinterpret_cast<void*>(ctor);
    g_regCb[1] = reinterpret_cast<void*>(dtor);
    g_regCb[2] = reinterpret_cast<void*>(copy);
    return g_regOffset;
}
RwBool _rwPluginRegistryAddPluginStream(
    RwPluginRegistry* registry, uint32 pluginID,
    RwStream* (*read)(RwStream*, int32, void*, int32, int32),
    RwStream* (*write)(RwStream*, int32, const void*, int32,
                       int32),
    int32 (*getSize)(const void*, int32, int32)) {
    Call("addPluginStream");
    g_registry = registry;
    g_regPluginID = pluginID;
    g_regCb[0] = reinterpret_cast<void*>(read);
    g_regCb[1] = reinterpret_cast<void*>(write);
    g_regCb[2] = reinterpret_cast<void*>(getSize);
    return 1;
}
RwBool _rwPluginRegistryAddPlgnStrmlwysCB(
    RwPluginRegistry* registry, uint32 pluginID,
    int32 (*cb)(void*, int32, int32)) {
    Call("addAlwaysCB");
    g_registry = registry;
    g_regPluginID = pluginID;
    g_regCb[0] = reinterpret_cast<void*>(cb);
    return 1;
}
RwBool _rwPluginRegistryAddPlgnStrmRightsCB(
    RwPluginRegistry* registry, uint32 pluginID,
    int32 (*cb)(void*, int32, int32, uint32)) {
    Call("addRightsCB");
    g_registry = registry;
    g_regPluginID = pluginID;
    g_regCb[0] = reinterpret_cast<void*>(cb);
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
void _rwPluginRegistryDeInitObject(const RwPluginRegistry* registry,
                                   void* object) {
    Call("deInitObject");
    g_registry = registry;
    g_lastObject = object;
}
void _rwPluginRegistryCopyObject(const RwPluginRegistry* registry,
                                 void* dst, const void* src) {
    Call("copyObject");
    g_registry = registry;
    g_lastObject = dst;
    g_copySrc = src;
}
int32 _rwPluginRegistryGetSize(const RwPluginRegistry* registry,
                               const void* object) {
    Call("pluginGetSize");
    g_registry = registry;
    g_lastObject = const_cast<void*>(object);
    return g_pluginSize;
}
RwStream* _rwPluginRegistryWriteDataChunks(
    const RwPluginRegistry* registry, RwStream* stream,
    const void* object) {
    Call("writeDataChunks");
    g_registry = registry;
    g_lastObject = const_cast<void*>(object);
    return g_writeChunksOk ? stream : nullptr;
}
RwStream* _rwPluginRegistryReadDataChunks(
    const RwPluginRegistry* registry, RwStream* stream,
    void* object) {
    Call("readDataChunks");
    g_registry = registry;
    g_lastObject = object;
    return g_readChunksOk ? stream : nullptr;
}

// Stream script: queued FindChunk answers, one read payload.
struct FindAnswer {
    bool ok;
    uint32 length;
    uint32 version;
};
static std::vector<FindAnswer> g_findQueue;
static std::vector<uint32> g_findTypes;
static unsigned char g_readData[0x40];
static int32 g_readReturn = -1; // -1: full length
static std::vector<unsigned char> g_written;
static bool g_writeOk = true;
static int g_headerFailAt = -1; // 0-based header index
static std::vector<std::vector<int32>> g_headers;

RwBool RwStreamFindChunk(RwStream*, uint32 type, uint32* length,
                         uint32* version) {
    Call("findChunk");
    g_findTypes.push_back(type);
    if (g_findQueue.empty())
        return 0;
    FindAnswer a = g_findQueue.front();
    g_findQueue.erase(g_findQueue.begin());
    if (length)
        *length = a.length;
    if (version)
        *version = a.version;
    return a.ok ? 1 : 0;
}
uint32 RwStreamRead(RwStream*, void* buffer, uint32 length) {
    Call("streamRead");
    uint32 n = g_readReturn >= 0
                   ? static_cast<uint32>(g_readReturn)
                   : length;
    std::memcpy(buffer, g_readData,
                n < sizeof(g_readData) ? n : sizeof(g_readData));
    return n;
}
RwStream* RwStreamWrite(RwStream* stream, const void* buffer,
                        uint32 length) {
    Call("streamWrite");
    const unsigned char* p =
        static_cast<const unsigned char*>(buffer);
    g_written.insert(g_written.end(), p, p + length);
    return g_writeOk ? stream : nullptr;
}
RwStream* _rwStreamWriteVersionedChunkHeader(RwStream* stream,
                                             int32 type,
                                             int32 size,
                                             uint32 version,
                                             uint32 buildNum) {
    Call("chunkHeader");
    int index = static_cast<int>(g_headers.size());
    g_headers.push_back({type, size, static_cast<int32>(version),
                         static_cast<int32>(buildNum)});
    return index == g_headerFailAt ? nullptr : stream;
}
void* RwMemRealToFloat32(void* mem, uint32 size) {
    Call("realToFloat32");
    CHECK(size == 0xC);
    return mem;
}
void* RwMemFloat32ToReal(void* mem, uint32 size) {
    Call("float32ToReal");
    CHECK(size == 0xC);
    return mem;
}
void* RwMemLittleEndian32(void* mem, uint32 size) {
    Call("littleEndian32");
    CHECK(size == 0x1C);
    return mem;
}
static uint32 g_nativeSize;
void* RwMemNative32(void* mem, uint32 size) {
    Call("native32");
    g_nativeSize = size;
    return mem;
}
static RwError g_error;
void RwErrorSet(RwError* error) {
    Call("errorSet");
    g_error = *error;
}
static int32 g_rwerrorCode;
int32 _rwerror(int32 code, ...) {
    Call("rwerror");
    g_rwerrorCode = code;
    return 0x1234;
}
static int32 g_flEntrySize, g_flBlockSize, g_flAlign, g_flPrealloc;
static void* g_flStorage;
static bool g_flCreateOk = true;
static unsigned char g_fakeFreeList[0x38];
RwFreeList* RwFreeListCreateAndPreallocateSpace(
    int32 entrySize, int32 entriesPerBlock, int32 alignment,
    int32 numBlocksToPrealloc, RwFreeList* freeList) {
    Call("freeListCreate");
    g_flEntrySize = entrySize;
    g_flBlockSize = entriesPerBlock;
    g_flAlign = alignment;
    g_flPrealloc = numBlocksToPrealloc;
    g_flStorage = freeList;
    return g_flCreateOk
               ? reinterpret_cast<RwFreeList*>(g_fakeFreeList)
               : nullptr;
}
static RwFreeList* g_destroyedFreeList;
void RwFreeListDestroy(RwFreeList* freeList) {
    Call("freeListDestroy");
    g_destroyedFreeList = freeList;
}

// Engine free-list alloc/free reached via RwEngineInstance.
alignas(16) static unsigned char g_pool[0x28 * 64];
static int g_poolUsed;
static bool g_allocOk = true;
static void* g_freedEntry;
static RwFreeList* g_allocFreeList;
static void* FakeAlloc(RwFreeList* freeList) {
    Call("engineAlloc");
    g_allocFreeList = freeList;
    if (!g_allocOk)
        return nullptr;
    void* p = g_pool + g_poolUsed * 0x28;
    g_poolUsed++;
    std::memset(p, 0xA5, 0x28);
    return p;
}
static void FakeFree(RwFreeList* freeList, void* entry) {
    Call("engineFree");
    g_allocFreeList = freeList;
    g_freedEntry = entry;
}

static RwStream* Stream() {
    return reinterpret_cast<RwStream*>(g_engine);
}
static void ResetStream() {
    g_findQueue.clear();
    g_findTypes.clear();
    g_written.clear();
    g_headers.clear();
    g_headerFailAt = -1;
    g_writeOk = true;
    g_readReturn = -1;
    std::memset(g_readData, 0, sizeof(g_readData));
}

int main() {
    std::memset(g_engine, 0, sizeof(g_engine));
    *reinterpret_cast<void**>(g_engine + 0x268) =
        reinterpret_cast<void*>(&FakeAlloc);
    *reinterpret_cast<void**>(g_engine + 0x270) =
        reinterpret_cast<void*>(&FakeFree);
    int instance = 0;

    // Open: defaults 0x100/1, entry size 0x28, alignment 4.
    CHECK(_rpMaterialOpen(&instance, 0x100, 0) == &instance);
    CHECK(g_flEntrySize == 0x28 && g_flBlockSize == 0x100 &&
          g_flAlign == 4 && g_flPrealloc == 1);
    CHECK(g_flStorage != nullptr);
    CHECK(*reinterpret_cast<void**>(g_engine + 0x100) ==
          g_fakeFreeList);
    // SetFreeListCreateParams feeds the next Open.
    RpMaterialSetFreeListCreateParams(7, 3);
    CHECK(_rpMaterialOpen(&instance, 0x100, 0) == &instance);
    CHECK(g_flBlockSize == 7 && g_flPrealloc == 3);
    RpMaterialSetFreeListCreateParams(0x100, 1);
    // Open failure returns nullptr.
    g_flCreateOk = false;
    CHECK(_rpMaterialOpen(&instance, 0x100, 0) == nullptr);
    g_flCreateOk = true;
    CHECK(_rpMaterialOpen(&instance, 0x100, 0) == &instance);

    // Create: defaults, white color, refCount 1, plugin init.
    RpMaterial* m = RpMaterialCreate();
    CHECK(m != nullptr);
    CHECK(m->texture == nullptr && m->pipeline == nullptr);
    CHECK(m->color.r == 0xFF && m->color.a == 0xFF);
    CHECK(m->ambient == 1.0f && m->specular == 1.0f &&
          m->diffuse == 1.0f);
    CHECK(m->refCount == 1);
    CHECK(g_lastObject == m && g_registry != nullptr);
    CHECK(g_allocFreeList ==
          reinterpret_cast<RwFreeList*>(g_fakeFreeList));
    g_allocOk = false;
    CHECK(RpMaterialCreate() == nullptr);
    g_allocOk = true;

    // Default surface properties: set, then nullptr resets.
    RwSurfaceProperties sp = {0.1f, 0.2f, 0.3f};
    _rpMaterialSetDefaultSurfaceProperties(&sp);
    RpMaterial* m2 = RpMaterialCreate();
    CHECK(m2->ambient == 0.1f && m2->specular == 0.2f &&
          m2->diffuse == 0.3f);
    _rpMaterialSetDefaultSurfaceProperties(nullptr);
    RpMaterial* m3 = RpMaterialCreate();
    CHECK(m3->ambient == 1.0f && m3->diffuse == 1.0f);

    // SetTexture: bump new, destroy old, same is a no-op.
    RwTexture texA{}, texB{};
    texA.refCount = 5;
    texB.refCount = 2;
    CHECK(RpMaterialSetTexture(m, &texA) == m);
    CHECK(m->texture == &texA && texA.refCount == 6);
    int destroys = Calls("textureDestroy");
    CHECK(RpMaterialSetTexture(m, &texA) == m);
    CHECK(texA.refCount == 6 &&
          Calls("textureDestroy") == destroys);
    CHECK(RpMaterialSetTexture(m, &texB) == m);
    CHECK(texB.refCount == 3 && g_destroyedTexture == &texA);
    CHECK(RpMaterialSetTexture(m, nullptr) == m);
    CHECK(m->texture == nullptr && g_destroyedTexture == &texB);

    // Clone: copies fields, bumps texture, plugin-copies.
    m->color = {1, 2, 3, 4};
    m->pipeline = &instance;
    m->ambient = 0.4f;
    m->specular = 0.5f;
    m->diffuse = 0.6f;
    RpMaterialSetTexture(m, &texA); // refCount 7
    RpMaterial* clone = RpMaterialClone(m);
    CHECK(clone != nullptr && clone != m);
    CHECK(clone->texture == &texA && texA.refCount == 8);
    CHECK(clone->color.g == 2 && clone->pipeline == &instance);
    CHECK(clone->ambient == 0.4f && clone->diffuse == 0.6f);
    CHECK(clone->refCount == 1);
    CHECK(g_lastObject == clone && g_copySrc == m);
    // Clone of untextured: no texture step.
    RpMaterial* clone2 = RpMaterialClone(m3);
    CHECK(clone2->texture == nullptr && texA.refCount == 8);
    g_allocOk = false;
    CHECK(RpMaterialClone(m) == nullptr);
    g_allocOk = true;

    // Destroy: refCount > 1 decrements; 1 destroys; 0 wraps.
    clone->refCount = 3;
    CHECK(RpMaterialDestroy(clone) == 1);
    CHECK(clone->refCount == 2);
    CHECK(RpMaterialDestroy(clone) == 1);
    CHECK(clone->refCount == 1);
    int deinit = Calls("deInitObject");
    CHECK(RpMaterialDestroy(clone) == 1);
    CHECK(Calls("deInitObject") == deinit + 1);
    CHECK(g_destroyedTexture == &texA);
    CHECK(clone->texture == nullptr && g_freedEntry == clone);
    CHECK(clone->refCount == 1); // left at 1 on destroy path
    m3->refCount = 0;
    CHECK(RpMaterialDestroy(m3) == 1);
    CHECK(m3->refCount == -1); // quirk: 0 decrements, no destroy

    // Plugin registration forwards.
    auto ctor = [](void* o, int32, int32) { return o; };
    CHECK(RpMaterialRegisterPlugin(0x10, 0x123, ctor, ctor,
                                   nullptr) == 0x30);
    CHECK(g_regSize == 0x10 && g_regPluginID == 0x123);
    CHECK(g_regCb[0] == reinterpret_cast<void*>(+ctor));
    auto readCb = [](RwStream* s, int32, void*, int32, int32) {
        return s;
    };
    auto writeCb = [](RwStream* s, int32, const void*, int32,
                      int32) { return s; };
    auto sizeCb = [](const void*, int32, int32) { return 0; };
    CHECK(RpMaterialRegisterPluginStream(0x124, readCb, writeCb,
                                         sizeCb) == 1);
    CHECK(g_regPluginID == 0x124);
    auto alwaysCb = [](void*, int32, int32) { return 1; };
    CHECK(RpMaterialSetStreamAlwaysCallBack(0x125, alwaysCb) ==
          1);
    CHECK(g_regPluginID == 0x125);
    auto rightsCb = [](void*, int32, int32, uint32) { return 1; };
    CHECK(RpMaterialSetStreamRightsCallBack(0x126, rightsCb) ==
          1);
    CHECK(g_regPluginID == 0x126);
    CHECK(RpMaterialGetPluginOffset(0x127) == 0x30);
    CHECK(g_regPluginID == 0x127);
    CHECK(RpMaterialValidatePlugins(m) == 1);
    CHECK(RpMaterialValidatePlugins(nullptr) == 1);

    // ChunkInfoRead: full chunk, color restored, bytesRead.
    ResetStream();
    RpMaterialChunkInfo chunk;
    std::memset(&chunk, 0x5A, sizeof(chunk));
    RpMaterialChunkInfo* src =
        reinterpret_cast<RpMaterialChunkInfo*>(g_readData);
    src->flags = 9;
    src->color = {10, 20, 30, 40};
    src->textured = 1;
    src->surfaceProps = {0.7f, 0.8f, 0.9f};
    g_findQueue = {{true, 0x1C, 0}};
    int32 bytesRead = -1;
    CHECK(_rpMaterialChunkInfoRead(Stream(), &chunk, &bytesRead) ==
          &chunk);
    CHECK(bytesRead == 0x1C + 0xC);
    CHECK(chunk.color.g == 20 && chunk.textured == 1);
    CHECK(chunk.surfaceProps.diffuse == 0.9f);
    CHECK(g_nativeSize == 0x1C);
    CHECK(g_findTypes == std::vector<uint32>{1});
    // Short chunk: surface defaults to {1,1,1}, no float conv.
    ResetStream();
    int conv = Calls("float32ToReal");
    g_findQueue = {{true, 0x10, 0}};
    CHECK(_rpMaterialChunkInfoRead(Stream(), &chunk, &bytesRead) ==
          &chunk);
    CHECK(chunk.surfaceProps.ambient == 1.0f &&
          chunk.surfaceProps.diffuse == 1.0f);
    CHECK(Calls("float32ToReal") == conv);
    CHECK(bytesRead == 0x10 + 0xC);
    // Find failure and short read return nullptr.
    ResetStream();
    g_findQueue = {{false, 0, 0}};
    CHECK(_rpMaterialChunkInfoRead(Stream(), &chunk, &bytesRead) ==
          nullptr);
    ResetStream();
    g_findQueue = {{true, 0x1C, 0}};
    g_readReturn = 4;
    bytesRead = -1;
    CHECK(_rpMaterialChunkInfoRead(Stream(), &chunk, &bytesRead) ==
          nullptr);
    CHECK(bytesRead == -1);

    // StreamRead: textured, version ok, plugin chunks ok.
    ResetStream();
    src->color = {11, 22, 33, 44};
    src->textured = 1;
    src->surfaceProps = {0.11f, 0.22f, 0.33f};
    RwTexture streamTex{};
    g_streamTexture = &streamTex;
    g_findQueue = {{true, 0x1C, 0x36003}, {true, 0, 0x36003}};
    RpMaterial* read = RpMaterialStreamRead(Stream());
    CHECK(read != nullptr);
    CHECK(read->color.b == 33 && read->texture == &streamTex);
    CHECK(read->ambient == 0.11f && read->diffuse == 0.33f);
    CHECK(read->refCount == 1 && read->pipeline == nullptr);
    CHECK(g_nativeSize == 0x1C);
    CHECK(g_findTypes == (std::vector<uint32>{1, 6}));
    // Untextured: no texture chunk search.
    ResetStream();
    src->textured = 0;
    g_findQueue = {{true, 0x1C, 0x34000}};
    RpMaterial* read2 = RpMaterialStreamRead(Stream());
    CHECK(read2 != nullptr && read2->texture == nullptr);
    CHECK(g_findTypes == std::vector<uint32>{1});
    // Bad version: error reported, no material.
    ResetStream();
    g_findQueue = {{true, 0x1C, 0x33FFF}};
    CHECK(RpMaterialStreamRead(Stream()) == nullptr);
    CHECK(g_rwerrorCode == static_cast<int32>(0x80000004));
    CHECK(g_error.pluginID == 0 && g_error.errorCode == 0x1234);
    // Find failure: silent nullptr.
    ResetStream();
    int errors = Calls("rwerror");
    g_findQueue = {{false, 0, 0}};
    CHECK(RpMaterialStreamRead(Stream()) == nullptr);
    CHECK(Calls("rwerror") == errors);
    // Short read: nullptr.
    ResetStream();
    g_findQueue = {{true, 0x1C, 0x36003}};
    g_readReturn = 2;
    CHECK(RpMaterialStreamRead(Stream()) == nullptr);
    // Texture chunk missing: material destroyed, no error.
    ResetStream();
    src->textured = 1;
    g_findQueue = {{true, 0x1C, 0x36003}, {false, 0, 0}};
    int frees = Calls("engineFree");
    CHECK(RpMaterialStreamRead(Stream()) == nullptr);
    CHECK(Calls("engineFree") == frees + 1);
    CHECK(Calls("rwerror") == errors);
    // Texture chunk bad version: destroyed, then error.
    ResetStream();
    src->textured = 1;
    g_findQueue = {{true, 0x1C, 0x36003}, {true, 0, 0x40000}};
    CHECK(RpMaterialStreamRead(Stream()) == nullptr);
    CHECK(Calls("engineFree") == frees + 2);
    CHECK(Calls("rwerror") == errors + 1);
    // Plugin-read failure: destroyed.
    ResetStream();
    src->textured = 0;
    g_findQueue = {{true, 0x1C, 0x36003}};
    g_readChunksOk = false;
    CHECK(RpMaterialStreamRead(Stream()) == nullptr);
    CHECK(Calls("engineFree") == frees + 3);
    g_readChunksOk = true;
    // Alloc failure: nullptr.
    ResetStream();
    g_findQueue = {{true, 0x1C, 0x36003}};
    g_allocOk = false;
    CHECK(RpMaterialStreamRead(Stream()) == nullptr);
    g_allocOk = true;

    // StreamGetSize: textured +0x40, plain 0x34, plus plugins.
    CHECK(RpMaterialStreamGetSize(read) ==
          g_textureStreamSize + 0x40 + g_pluginSize);
    CHECK(RpMaterialStreamGetSize(read2) == 0x34 + g_pluginSize);

    // StreamWrite: headers, chunk bytes, texture, plugins.
    ResetStream();
    CHECK(RpMaterialStreamWrite(read, Stream()) == read);
    CHECK(g_headers.size() == 2);
    CHECK(g_headers[0] == (std::vector<int32>{
                              7, g_textureStreamSize + 0x40 +
                                     g_pluginSize,
                              0x36003, 0xFFFF}));
    CHECK(g_headers[1] ==
          (std::vector<int32>{1, 0x1C, 0x36003, 0xFFFF}));
    CHECK(g_written.size() == 0x1C);
    const RpMaterialChunkInfo* written =
        reinterpret_cast<const RpMaterialChunkInfo*>(
            g_written.data());
    CHECK(written->flags == 0 && written->unused == 0);
    CHECK(written->color.b == 33 && written->textured == 1);
    CHECK(written->surfaceProps.specular == 0.22f);
    // Untextured write.
    ResetStream();
    CHECK(RpMaterialStreamWrite(read2, Stream()) == read2);
    CHECK(g_headers[0][1] == 0x34 + g_pluginSize);
    written = reinterpret_cast<const RpMaterialChunkInfo*>(
        g_written.data());
    CHECK(written->textured == 0);
    // Failures: header 0, header 1, payload, texture, plugins.
    ResetStream();
    g_headerFailAt = 0;
    CHECK(RpMaterialStreamWrite(read, Stream()) == nullptr);
    ResetStream();
    g_headerFailAt = 1;
    CHECK(RpMaterialStreamWrite(read, Stream()) == nullptr);
    ResetStream();
    g_writeOk = false;
    CHECK(RpMaterialStreamWrite(read, Stream()) == nullptr);
    ResetStream();
    g_textureWriteOk = false;
    CHECK(RpMaterialStreamWrite(read, Stream()) == nullptr);
    g_textureWriteOk = true;
    ResetStream();
    g_writeChunksOk = false;
    CHECK(RpMaterialStreamWrite(read, Stream()) == nullptr);
    g_writeChunksOk = true;

    // Close: destroys free list, nulls slot, returns instance;
    // closing again still returns instance (quirk).
    CHECK(_rpMaterialClose(&instance, 0x100, 0) == &instance);
    CHECK(g_destroyedFreeList ==
          reinterpret_cast<RwFreeList*>(g_fakeFreeList));
    CHECK(*reinterpret_cast<void**>(g_engine + 0x100) == nullptr);
    int flDestroys = Calls("freeListDestroy");
    CHECK(_rpMaterialClose(&instance, 0x100, 0) == &instance);
    CHECK(Calls("freeListDestroy") == flDestroys);

    if (failures == 0)
        std::printf("test_rp_material: all checks passed\n");
    return failures ? 1 : 0;
}
