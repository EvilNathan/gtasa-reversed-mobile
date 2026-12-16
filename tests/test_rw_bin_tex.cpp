// Host tests for RwBinTex (babintex.cpp). No device, no game
// process. Symbols already reversed elsewhere (batextur.cpp in
// RwTexture.cpp, incl. its globals) are stubbed weak at the front
// so this TU links standalone; the not-yet-reversed RenderWare
// externals (stream/plugin-registry/mem/error) get strong
// recording fakes with the original mangled names.
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "../source/game/Renderer/RwBinTex.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- weak stubs: already reversed (RwTexture.cpp) -----------------
extern "C" {
__attribute__((weak)) void* RwEngineInstance = nullptr;
__attribute__((weak)) RwPluginRegistry textureTKList = {104, 104, 0, 0,
                                                        nullptr, nullptr};
__attribute__((weak)) RwPluginRegistry texDictTKList = {48, 48, 0, 0,
                                                        nullptr, nullptr};
}

static std::vector<RwTexture*> g_dictTextures;
static std::vector<RwTexture*> g_added;
static std::vector<RwTexture*> g_destroyed;
static RwTexture* g_readTexture = nullptr;
static std::string g_readName, g_readMask;
static RwBool g_mip = 0, g_auto = 0;
static RwBool g_mipAtRead = -1, g_autoAtRead = -1;
static std::vector<std::string> g_mipLog;
static RwTexDictionary g_dictStorage;
static RwTexDictionary* g_createdDict = &g_dictStorage;
static int g_dictDestroyCount = 0;

__attribute__((weak)) RwTexture* RwTextureRead(const char* name,
                                               const char* maskName) {
    g_readName = name;
    g_readMask = maskName;
    g_mipAtRead = g_mip;
    g_autoAtRead = g_auto;
    return g_readTexture;
}
__attribute__((weak)) RwBool RwTextureDestroy(RwTexture* texture) {
    g_destroyed.push_back(texture);
    return 1;
}
__attribute__((weak)) RwTexDictionary* RwTexDictionaryCreate() {
    return g_createdDict;
}
__attribute__((weak)) RwBool
RwTexDictionaryDestroy(RwTexDictionary* /*dict*/) {
    ++g_dictDestroyCount;
    return 1;
}
__attribute__((weak)) RwTexture*
RwTexDictionaryAddTexture(RwTexDictionary* /*dict*/,
                          RwTexture* texture) {
    g_added.push_back(texture);
    return texture;
}
__attribute__((weak)) const RwTexDictionary*
RwTexDictionaryForAllTextures(
    const RwTexDictionary* dict,
    RwTexture* (*cb)(RwTexture* texture, void* data), void* data) {
    for (RwTexture* texture : g_dictTextures)
        if (!cb(texture, data))
            break;
    return dict;
}
__attribute__((weak)) RwBool RwTextureGetMipmapping() { return g_mip; }
__attribute__((weak)) RwBool RwTextureGetAutoMipmapping() {
    return g_auto;
}
__attribute__((weak)) RwBool RwTextureSetMipmapping(RwBool enable) {
    g_mip = enable;
    g_mipLog.push_back("mip:" + std::to_string(enable));
    return 1;
}
__attribute__((weak)) RwBool RwTextureSetAutoMipmapping(RwBool enable) {
    g_auto = enable;
    g_mipLog.push_back("auto:" + std::to_string(enable));
    return 1;
}

// ---- strong fakes: not yet reversed -------------------------------
struct FakeStream {
    std::vector<uint8> in;
    size_t pos = 0;
    std::vector<uint8> out;
    int writeCount = 0;
    int failWriteAt = -1;
    bool failSkip = false;
    std::vector<uint32> skips;
};
static RwStream* AsStream(FakeStream& s) {
    return reinterpret_cast<RwStream*>(&s);
}
static FakeStream* AsFake(RwStream* s) {
    return reinterpret_cast<FakeStream*>(s);
}

struct ChunkScript {
    bool result;
    uint32 type, length, version;
};
static std::vector<ChunkScript> g_findScripts, g_headerScripts;
static size_t g_findIdx = 0, g_headerIdx = 0;
struct HeaderWrite {
    int32 type, size;
    uint32 version, build;
};
static std::vector<HeaderWrite> g_headers;
static int g_failHeaderAt = -1;

uint32 RwStreamRead(RwStream* stream, void* buffer, uint32 length) {
    FakeStream* s = AsFake(stream);
    size_t avail = s->in.size() - s->pos;
    size_t n = avail < length ? avail : length;
    std::memcpy(buffer, s->in.data() + s->pos, n);
    s->pos += n;
    return static_cast<uint32>(n);
}
RwStream* RwStreamWrite(RwStream* stream, const void* buffer,
                        uint32 length) {
    FakeStream* s = AsFake(stream);
    if (s->writeCount++ == s->failWriteAt)
        return nullptr;
    const uint8* p = static_cast<const uint8*>(buffer);
    s->out.insert(s->out.end(), p, p + length);
    return stream;
}
RwStream* RwStreamSkip(RwStream* stream, uint32 length) {
    FakeStream* s = AsFake(stream);
    s->skips.push_back(length);
    if (s->failSkip)
        return nullptr;
    s->pos += length;
    return stream;
}
RwBool RwStreamFindChunk(RwStream* /*stream*/, uint32 /*type*/,
                         uint32* length, uint32* version) {
    if (g_findIdx >= g_findScripts.size())
        return 0;
    ChunkScript script = g_findScripts[g_findIdx++];
    if (length)
        *length = script.length;
    if (version)
        *version = script.version;
    return script.result ? 1 : 0;
}
RwBool _rwStreamReadChunkHeader(RwStream* /*stream*/, uint32* type,
                                uint32* length, uint32* version,
                                uint32* /*buildNum*/) {
    if (g_headerIdx >= g_headerScripts.size())
        return 0;
    ChunkScript script = g_headerScripts[g_headerIdx++];
    *type = script.type;
    *length = script.length;
    *version = script.version;
    return script.result ? 1 : 0;
}
RwStream* _rwStreamWriteVersionedChunkHeader(RwStream* stream,
                                             int32 type, int32 size,
                                             uint32 version,
                                             uint32 buildNum) {
    int index = static_cast<int>(g_headers.size());
    g_headers.push_back({type, size, version, buildNum});
    return index == g_failHeaderAt ? nullptr : stream;
}
static bool g_swapEndian = false;
static void* Swap32(void* mem, uint32 size) {
    if (g_swapEndian)
        for (uint32 i = 0; i + 4 <= size; i += 4) {
            uint8* p = static_cast<uint8*>(mem) + i;
            uint8 t0 = p[0], t1 = p[1];
            p[0] = p[3];
            p[1] = p[2];
            p[2] = t1;
            p[3] = t0;
        }
    return mem;
}
void* RwMemNative32(void* mem, uint32 size) { return Swap32(mem, size); }
void* RwMemLittleEndian32(void* mem, uint32 size) {
    return Swap32(mem, size);
}
static int32 g_errorCode = 0, g_errorArg = -1;
static int32 g_errorSetPlugin = -1, g_errorSetCode = -1;
int32 _rwerror(int32 code, ...) {
    g_errorCode = code;
    if (code == static_cast<int32>(0x80000013)) {
        va_list ap;
        va_start(ap, code);
        g_errorArg = va_arg(ap, int32);
        va_end(ap);
    }
    return 777;
}
void RwErrorSet(RwError* error) {
    g_errorSetPlugin = error->pluginID;
    g_errorSetCode = error->errorCode;
}
static const RwPluginRegistry* g_addStreamRegistry = nullptr;
static uint32 g_addStreamID = 0;
static void* g_addStreamReadCB = nullptr;
static RwBool g_addStreamResult = 1, g_alwaysResult = 1;
static const RwPluginRegistry* g_alwaysRegistry = nullptr;
static int32 g_pluginSizeTexture = 0, g_pluginSizeDict = 0;
static bool g_registryWriteOk = true, g_registryReadOk = true;
static std::vector<const RwPluginRegistry*> g_registryWrites,
    g_registryReads, g_registrySkips;
RwBool _rwPluginRegistryAddPluginStream(
    RwPluginRegistry* registry, uint32 pluginID,
    RwPluginDataChunkReadCallBack readCB,
    RwPluginDataChunkWriteCallBack /*writeCB*/,
    RwPluginDataChunkGetSizeCallBack /*getSizeCB*/) {
    g_addStreamRegistry = registry;
    g_addStreamID = pluginID;
    g_addStreamReadCB = reinterpret_cast<void*>(readCB);
    return g_addStreamResult;
}
RwBool _rwPluginRegistryAddPlgnStrmlwysCB(
    RwPluginRegistry* registry, uint32 /*pluginID*/,
    RwPluginDataChunkAlwaysCallBack /*alwaysCB*/) {
    g_alwaysRegistry = registry;
    return g_alwaysResult;
}
int32 _rwPluginRegistryGetSize(const RwPluginRegistry* registry,
                               const void* /*object*/) {
    return registry == &textureTKList ? g_pluginSizeTexture
                                      : g_pluginSizeDict;
}
RwStream* _rwPluginRegistryWriteDataChunks(
    const RwPluginRegistry* registry, RwStream* stream,
    const void* /*object*/) {
    g_registryWrites.push_back(registry);
    return g_registryWriteOk ? stream : nullptr;
}
RwStream* _rwPluginRegistryReadDataChunks(
    const RwPluginRegistry* registry, RwStream* stream,
    void* /*object*/) {
    g_registryReads.push_back(registry);
    return g_registryReadOk ? stream : nullptr;
}
RwStream* _rwPluginRegistrySkipDataChunks(
    const RwPluginRegistry* registry, RwStream* stream) {
    g_registrySkips.push_back(registry);
    return stream;
}

// ---- engine function table ----------------------------------------
static int g_mallocCount = 0, g_freeCount = 0;
static bool g_failMalloc = false;
static int32 g_nativeSize = 0;
static RwTexture* g_nativeFailTexture = nullptr;
static std::vector<RwTexture*> g_nativeReadQueue;
static size_t g_nativeReadIdx = 0;
static bool g_nativeReadOk = true, g_nativeWriteOk = true;
struct NativeWrite {
    RwTexture* texture;
    int32 size;
};
static std::vector<NativeWrite> g_nativeWrites;
static int g_nativeGetSizeCalls = 0;

static uint64 FakeStrlen(const char* s) { return std::strlen(s); }
static void* FakeMalloc(uint32 size) {
    ++g_mallocCount;
    return g_failMalloc ? nullptr : std::malloc(size);
}
static void FakeFree(void* p) {
    ++g_freeCount;
    std::free(p);
}
static RwBool FakeNativeGetSize(int32* size, RwTexture* texture,
                                int32 version) {
    ++g_nativeGetSizeCalls;
    CHECK(version == 0);
    if (texture == g_nativeFailTexture)
        return 0;
    *size = g_nativeSize;
    return 1;
}
static RwBool FakeNativeRead(RwStream* /*stream*/, RwTexture** texture,
                             uint32 /*length*/) {
    if (!g_nativeReadOk)
        return 0;
    *texture = g_nativeReadIdx < g_nativeReadQueue.size()
                   ? g_nativeReadQueue[g_nativeReadIdx++]
                   : nullptr;
    return 1;
}
static RwBool FakeNativeWrite(RwStream* /*stream*/, RwTexture* texture,
                              int32 size) {
    g_nativeWrites.push_back({texture, size});
    return g_nativeWriteOk ? 1 : 0;
}
static void* g_engineTable[0x80];
static void InstallEngine() {
    std::memset(g_engineTable, 0, sizeof(g_engineTable));
    auto set = [](int32 offset, void* fn) {
        g_engineTable[offset / 8] = fn;
    };
    set(0x148, reinterpret_cast<void*>(&FakeNativeGetSize));
    set(0x150, reinterpret_cast<void*>(&FakeNativeRead));
    set(0x158, reinterpret_cast<void*>(&FakeNativeWrite));
    set(0x220, reinterpret_cast<void*>(&FakeStrlen));
    set(0x248, reinterpret_cast<void*>(&FakeMalloc));
    set(0x250, reinterpret_cast<void*>(&FakeFree));
    RwEngineInstance = g_engineTable;
}

static void Reset() {
    g_dictTextures.clear();
    g_added.clear();
    g_destroyed.clear();
    g_readTexture = nullptr;
    g_mip = g_auto = 0;
    g_mipAtRead = g_autoAtRead = -1;
    g_mipLog.clear();
    g_createdDict = &g_dictStorage;
    g_dictDestroyCount = 0;
    g_findScripts.clear();
    g_headerScripts.clear();
    g_findIdx = g_headerIdx = 0;
    g_headers.clear();
    g_failHeaderAt = -1;
    g_swapEndian = false;
    g_errorCode = 0;
    g_errorArg = -1;
    g_errorSetPlugin = g_errorSetCode = -1;
    g_addStreamRegistry = nullptr;
    g_alwaysRegistry = nullptr;
    g_addStreamResult = g_alwaysResult = 1;
    g_pluginSizeTexture = g_pluginSizeDict = 0;
    g_registryWriteOk = g_registryReadOk = true;
    g_registryWrites.clear();
    g_registryReads.clear();
    g_registrySkips.clear();
    g_mallocCount = g_freeCount = 0;
    g_failMalloc = false;
    g_nativeSize = 0;
    g_nativeFailTexture = nullptr;
    g_nativeReadQueue.clear();
    g_nativeReadIdx = 0;
    g_nativeReadOk = g_nativeWriteOk = true;
    g_nativeWrites.clear();
    g_nativeGetSizeCalls = 0;
}
static void AppendU32(FakeStream& s, uint32 v) {
    for (int i = 0; i < 4; ++i)
        s.in.push_back(static_cast<uint8>(v >> (8 * i)));
}
static void AppendPadded(FakeStream& s, const char* str, size_t total) {
    size_t len = std::strlen(str);
    for (size_t i = 0; i < total; ++i)
        s.in.push_back(i < len ? static_cast<uint8>(str[i]) : 0);
}
static uint32 OutU32(const FakeStream& s, size_t at) {
    uint32 v = 0;
    for (int i = 0; i < 4; ++i)
        v |= static_cast<uint32>(s.out[at + i]) << (8 * i);
    return v;
}
static RwTexture MakeTexture(const char* name, const char* mask,
                             uint32 filter, int32 refCount) {
    RwTexture texture{};
    std::strcpy(texture.name, name);
    std::strcpy(texture.mask, mask);
    texture.filterAddressing = filter;
    texture.refCount = refCount;
    return texture;
}

int main() {
    InstallEngine();

    // String destroy/size/write.
    Reset();
    char* allocated = static_cast<char*>(std::malloc(4));
    CHECK(_rwStringDestroy(allocated) == 1);
    CHECK(g_freeCount == 1);
    CHECK(_rwStringStreamGetSize(nullptr) == 8);
    CHECK(_rwStringStreamGetSize("abc") == 8);
    CHECK(_rwStringStreamGetSize("12345678") == 16);
    {
        FakeStream s;
        const char* result = _rwStringStreamWrite(nullptr, AsStream(s));
        CHECK(result != nullptr && result[0] == '\0');
        CHECK(g_headers.size() == 1 && g_headers[0].type == 2 &&
              g_headers[0].size == 8 && g_headers[0].version == 0x36003 &&
              g_headers[0].build == 0xFFFF);
        CHECK(s.out.size() == 8);
    }
    {
        FakeStream s;
        CHECK(_rwStringStreamWrite("hi", AsStream(s)) != nullptr);
        CHECK(s.out.size() == 8 && s.out[0] == 'h' && s.out[1] == 'i' &&
              s.out[2] == 0);
        g_failHeaderAt = static_cast<int>(g_headers.size());
        CHECK(_rwStringStreamWrite("hi", AsStream(s)) == nullptr);
    }
    {
        FakeStream s;
        s.failWriteAt = 0;
        CHECK(_rwStringStreamWrite("hi", AsStream(s)) == nullptr);
    }

    // FindAndRead: plain into provided buffer, skipping others.
    Reset();
    {
        FakeStream s;
        g_headerScripts = {{true, 9, 3, 0}, {true, 2, 6, 0}};
        s.in = {'x', 'x', 'x', 'h', 'e', 'l', 'l', 'o', 0};
        char buffer[16] = {};
        CHECK(_rwStringStreamFindAndRead(buffer, AsStream(s)) == buffer);
        CHECK(std::strcmp(buffer, "hello") == 0);
        CHECK(s.skips.size() == 1 && s.skips[0] == 3);
    }
    Reset();
    {
        FakeStream s;
        s.failSkip = true;
        g_headerScripts = {{true, 9, 3, 0}};
        char buffer[16];
        CHECK(_rwStringStreamFindAndRead(buffer, AsStream(s)) == nullptr);
        g_headerScripts = {{false, 2, 6, 0}};
        g_headerIdx = 0;
        CHECK(_rwStringStreamFindAndRead(buffer, AsStream(s)) == nullptr);
    }
    // FindAndRead: alloc plain (>0x40 chunking), alloc failure,
    // short-read leak quirk.
    Reset();
    {
        FakeStream s;
        g_headerScripts = {{true, 2, 100, 0}};
        for (int i = 0; i < 100; ++i)
            s.in.push_back(static_cast<uint8>('a' + i % 26));
        char* result = _rwStringStreamFindAndRead(nullptr, AsStream(s));
        CHECK(result != nullptr && result[99] == 'a' + 99 % 26);
        CHECK(g_mallocCount == 1);
        _rwStringDestroy(result);
        CHECK(g_freeCount == 1);
    }
    Reset();
    {
        FakeStream s;
        g_failMalloc = true;
        g_headerScripts = {{true, 2, 42, 0}};
        CHECK(_rwStringStreamFindAndRead(nullptr, AsStream(s)) ==
              nullptr);
        CHECK(g_errorCode == static_cast<int32>(0x80000013));
        CHECK(g_errorArg == 42);
        CHECK(g_errorSetPlugin == 0 && g_errorSetCode == 777);
    }
    Reset();
    {
        FakeStream s;
        g_headerScripts = {{true, 2, 5, 0}};
        s.in = {'a', 'b'};
        CHECK(_rwStringStreamFindAndRead(nullptr, AsStream(s)) ==
              nullptr);
        CHECK(g_freeCount == 0); // plain path leaks (quirk)
    }
    // FindAndRead: UTF-16 conversion, alloc short-read frees.
    Reset();
    {
        FakeStream s;
        g_headerScripts = {{true, 0x13, 6, 0}};
        s.in = {'h', 0, 'i', 0, '!', 0};
        char buffer[16] = {};
        CHECK(_rwStringStreamFindAndRead(buffer, AsStream(s)) == buffer);
        CHECK(std::strcmp(buffer, "hi!") == 0);
    }
    Reset();
    {
        FakeStream s;
        g_headerScripts = {{true, 0x13, 200, 0}};
        for (int i = 0; i < 100; ++i) {
            s.in.push_back(static_cast<uint8>('A' + i % 26));
            s.in.push_back(0);
        }
        char buffer[128] = {};
        CHECK(_rwStringStreamFindAndRead(buffer, AsStream(s)) == buffer);
        CHECK(buffer[99] == 'A' + 99 % 26);
    }
    Reset();
    {
        FakeStream s;
        g_headerScripts = {{true, 0x13, 10, 0}};
        s.in = {'a', 0};
        CHECK(_rwStringStreamFindAndRead(nullptr, AsStream(s)) ==
              nullptr);
        CHECK(g_freeCount == 1); // UTF-16 path frees its allocation
    }

    // Plugin-stream registration forwards the right registry.
    Reset();
    RwPluginDataChunkReadCallBack readCB =
        [](RwStream* stream, int32, void*, int32, int32) {
            return stream;
        };
    CHECK(RwTextureRegisterPluginStream(0x123, readCB, nullptr,
                                        nullptr) == 1);
    CHECK(g_addStreamRegistry == &textureTKList && g_addStreamID == 0x123);
    CHECK(g_addStreamReadCB == reinterpret_cast<void*>(readCB));
    CHECK(RwTexDictionaryRegisterPluginStream(7, nullptr, nullptr,
                                              nullptr) == 1);
    CHECK(g_addStreamRegistry == &texDictTKList);
    CHECK(RwTextureSetStreamAlwaysCallBack(1, nullptr) == 1);
    CHECK(g_alwaysRegistry == &textureTKList);
    CHECK(RwTexDictionarySetStreamAlwaysCallBack(1, nullptr) == 1);
    CHECK(g_alwaysRegistry == &texDictTKList);

    // Texture stream size/write.
    Reset();
    g_pluginSizeTexture = 20;
    RwTexture texture = MakeTexture("abcd", "", 0x1102, 1);
    CHECK(RwTextureStreamGetSize(&texture) == 8 + 20 + 8 + 0x34);
    {
        FakeStream s;
        RwRaster raster{};
        texture.raster = &raster; // cFormat 0: bit16 set
        CHECK(RwTextureStreamWrite(&texture, AsStream(s)) == &texture);
        CHECK(g_headers.size() == 4);
        CHECK(g_headers[0].type == 6 &&
              g_headers[0].size == 8 + 20 + 8 + 0x34);
        CHECK(g_headers[1].type == 1 && g_headers[1].size == 4);
        CHECK(g_headers[2].type == 2 && g_headers[3].type == 2);
        CHECK(OutU32(s, 0) == 0x11102);
        CHECK(std::memcmp(s.out.data() + 4, "abcd", 4) == 0);
        CHECK(g_registryWrites.size() == 1 &&
              g_registryWrites[0] == &textureTKList);
        reinterpret_cast<uint8*>(&raster)[0x2E] = 0x10; // no bit16
        FakeStream s2;
        g_headers.clear();
        CHECK(RwTextureStreamWrite(&texture, AsStream(s2)) == &texture);
        CHECK(OutU32(s2, 0) == 0x1102);
        texture.raster = nullptr;
        FakeStream s3;
        g_headers.clear();
        CHECK(RwTextureStreamWrite(&texture, AsStream(s3)) == &texture);
        CHECK(OutU32(s3, 0) == 0x1102);
        g_registryWriteOk = false;
        FakeStream s4;
        CHECK(RwTextureStreamWrite(&texture, AsStream(s4)) == nullptr);
        g_registryWriteOk = true;
        g_failHeaderAt = static_cast<int>(g_headers.size());
        FakeStream s5;
        CHECK(RwTextureStreamWrite(&texture, AsStream(s5)) == nullptr);
    }

    // Texture stream read: happy path, mip state, filter apply.
    Reset();
    {
        FakeStream s;
        g_findScripts = {{true, 1, 4, 0x36003}};
        AppendU32(s, 0x12304); // mode 4, U3 V2, bit16
        g_headerScripts = {{true, 2, 8, 0}, {true, 2, 8, 0}};
        AppendPadded(s, "name", 8);
        AppendPadded(s, "mask", 8);
        RwTexture read = MakeTexture("", "", 0x9999, 1);
        g_readTexture = &read;
        CHECK(RwTextureStreamRead(AsStream(s)) == &read);
        CHECK(g_readName == "name" && g_readMask == "mask");
        CHECK(g_mipAtRead == 1 && g_autoAtRead == 0); // bit16: no auto
        CHECK(g_mip == 0 && g_auto == 0);             // restored
        CHECK(read.filterAddressing == 0x2304);
        CHECK(g_registryReads.size() == 1 &&
              g_registryReads[0] == &textureTKList);
    }
    // Addressing nibble fix + non-mip filter mode + refCount != 1.
    Reset();
    {
        FakeStream s;
        g_findScripts = {{true, 1, 4, 0x36003}};
        AppendU32(s, 0x502); // mode 2, U5, V0
        g_headerScripts = {{true, 2, 8, 0}, {true, 2, 8, 0}};
        AppendPadded(s, "n", 8);
        AppendPadded(s, "m", 8);
        RwTexture read = MakeTexture("", "", 0x7777, 2);
        g_readTexture = &read;
        g_mip = g_auto = 1;
        CHECK(RwTextureStreamRead(AsStream(s)) == &read);
        CHECK(g_mipAtRead == 0 && g_autoAtRead == 0);
        CHECK(g_mip == 1 && g_auto == 1);
        CHECK(read.filterAddressing == 0x7777); // refCount != 1
    }
    Reset();
    {
        FakeStream s;
        g_findScripts = {{true, 1, 4, 0x36003}};
        AppendU32(s, 0x502);
        g_headerScripts = {{true, 2, 8, 0}, {true, 2, 8, 0}};
        AppendPadded(s, "n", 8);
        AppendPadded(s, "m", 8);
        RwTexture read = MakeTexture("", "", 0, 1);
        g_readTexture = &read;
        CHECK(RwTextureStreamRead(AsStream(s)) == &read);
        CHECK(read.filterAddressing == 0x5502); // U copied into V
    }
    // Texture read failures.
    Reset();
    {
        FakeStream s;
        g_findScripts = {{true, 1, 4, 0x36004}}; // version too new
        CHECK(RwTextureStreamRead(AsStream(s)) == nullptr);
        CHECK(g_errorCode == static_cast<int32>(0x80000004));
        CHECK(g_mipLog.empty());
        g_findScripts = {{false, 1, 4, 0}};
        g_findIdx = 0;
        CHECK(RwTextureStreamRead(AsStream(s)) == nullptr);
        g_findScripts = {{true, 1, 4, 0x36003}};
        g_findIdx = 0;
        s.in = {1, 2}; // short filter read
        CHECK(RwTextureStreamRead(AsStream(s)) == nullptr);
    }
    Reset();
    {
        FakeStream s;
        g_findScripts = {{true, 1, 4, 0x36003}};
        AppendU32(s, 0x1104);
        g_headerScripts = {{false, 2, 8, 0}}; // name chunk missing
        CHECK(RwTextureStreamRead(AsStream(s)) == nullptr);
        CHECK(g_registrySkips.empty());
        CHECK(g_mip == 0 && g_auto == 0); // restored
    }
    Reset();
    {
        FakeStream s;
        g_findScripts = {{true, 1, 4, 0x36003}};
        AppendU32(s, 0x1104);
        g_headerScripts = {{true, 2, 8, 0}, {true, 2, 8, 0}};
        AppendPadded(s, "n", 8);
        AppendPadded(s, "m", 8);
        g_readTexture = nullptr; // RwTextureRead fails: skip plugins
        CHECK(RwTextureStreamRead(AsStream(s)) == nullptr);
        CHECK(g_registrySkips.size() == 1 &&
              g_registrySkips[0] == &textureTKList);
    }
    Reset();
    {
        FakeStream s;
        g_findScripts = {{true, 1, 4, 0x36003}};
        AppendU32(s, 0x1104);
        g_headerScripts = {{true, 2, 8, 0}, {true, 2, 8, 0}};
        AppendPadded(s, "n", 8);
        AppendPadded(s, "m", 8);
        RwTexture read = MakeTexture("", "", 0, 1);
        g_readTexture = &read;
        g_registryReadOk = false;
        CHECK(RwTextureStreamRead(AsStream(s)) == nullptr);
        CHECK(g_destroyed.empty()); // not destroyed (quirk)
    }

    // TexDictionary size/write.
    Reset();
    {
        RwTexture a = MakeTexture("a", "", 0, 1);
        RwTexture b = MakeTexture("b", "", 0, 1);
        g_dictTextures = {&a, &b};
        g_nativeSize = 100;
        g_pluginSizeTexture = 10;
        g_pluginSizeDict = 7;
        // 0x10 + 2*(100+12+10+12) + 7+12
        CHECK(RwTexDictionaryStreamGetSize(&g_dictStorage) ==
              0x10 + 2 * 134 + 19);
        g_nativeFailTexture = &b;
        CHECK(RwTexDictionaryStreamGetSize(&g_dictStorage) == 0);
        g_nativeFailTexture = nullptr;

        FakeStream s;
        CHECK(RwTexDictionaryStreamWrite(&g_dictStorage, AsStream(s)) ==
              &g_dictStorage);
        CHECK(g_headers.size() == 4);
        CHECK(g_headers[0].type == 0x16 &&
              g_headers[0].size == 0x10 + 2 * 134 + 19);
        CHECK(g_headers[1].type == 1 && g_headers[1].size == 4);
        CHECK(OutU32(s, 0) == 2); // numTextures
        CHECK(g_headers[2].type == 0x15 && g_headers[2].size == 122);
        CHECK(g_headers[3].type == 0x15 && g_headers[3].size == 122);
        CHECK(g_nativeWrites.size() == 2 &&
              g_nativeWrites[0].texture == &a &&
              g_nativeWrites[0].size == 122);
        CHECK(g_registryWrites.size() == 3 &&
              g_registryWrites[2] == &texDictTKList);

        g_nativeWriteOk = false;
        FakeStream s2;
        g_headers.clear();
        g_registryWrites.clear();
        CHECK(RwTexDictionaryStreamWrite(&g_dictStorage, AsStream(s2)) ==
              nullptr);
        CHECK(g_registryWrites.size() == 1 &&
              g_registryWrites[0] == &texDictTKList); // still written
        g_nativeWriteOk = true;
        g_nativeFailTexture = &a;
        FakeStream s3;
        g_headers.clear();
        CHECK(RwTexDictionaryStreamWrite(&g_dictStorage, AsStream(s3)) ==
              nullptr);
        CHECK(g_headers.empty()); // size phase failed first
    }

    // TexDictionary read: happy, empty, failures.
    Reset();
    {
        FakeStream s;
        RwTexture a = MakeTexture("a", "", 0, 1);
        RwTexture b = MakeTexture("b", "", 0, 1);
        g_findScripts = {{true, 1, 4, 0x36003},
                         {true, 0x15, 111, 0x36003},
                         {true, 0x15, 222, 0x36003}};
        AppendU32(s, 2);
        g_nativeReadQueue = {&a, &b};
        CHECK(RwTexDictionaryStreamRead(AsStream(s)) == &g_dictStorage);
        CHECK(g_added.size() == 2 && g_added[0] == &a &&
              g_added[1] == &b);
        CHECK(g_registryReads.size() == 3 &&
              g_registryReads[2] == &texDictTKList);
        CHECK(g_dictDestroyCount == 0);
    }
    Reset();
    {
        FakeStream s;
        g_findScripts = {{true, 1, 4, 0x36003}};
        AppendU32(s, 0);
        CHECK(RwTexDictionaryStreamRead(AsStream(s)) == &g_dictStorage);
        CHECK(g_added.empty());
        g_createdDict = nullptr;
        FakeStream s2;
        g_findScripts = {{true, 1, 4, 0x36003}};
        g_findIdx = 0;
        AppendU32(s2, 3);
        CHECK(RwTexDictionaryStreamRead(AsStream(s2)) == nullptr);
    }
    Reset();
    {
        FakeStream s;
        RwTexture a = MakeTexture("a", "", 0, 1);
        g_dictTextures = {&a}; // already-added texture for destroy path
        g_findScripts = {{true, 1, 4, 0x36003},
                         {true, 0x15, 10, 0x36003},
                         {true, 0x15, 10, 0x36004}}; // 2nd version bad
        AppendU32(s, 2);
        g_nativeReadQueue = {&a};
        CHECK(RwTexDictionaryStreamRead(AsStream(s)) == nullptr);
        CHECK(g_destroyed.size() == 1 && g_destroyed[0] == &a);
        CHECK(g_dictDestroyCount == 1);
        CHECK(g_errorCode == static_cast<int32>(0x80000004));
    }
    Reset();
    {
        FakeStream s;
        RwTexture a = MakeTexture("a", "", 0, 1);
        g_findScripts = {{true, 1, 4, 0x36003}, {true, 0x15, 10, 0x36003}};
        AppendU32(s, 1);
        g_nativeReadQueue = {&a};
        g_registryReadOk = false; // texture plugin read fails: leak
        CHECK(RwTexDictionaryStreamRead(AsStream(s)) == nullptr);
        CHECK(g_added.empty());
        CHECK(g_destroyed.empty());
        CHECK(g_dictDestroyCount == 1);
    }
    Reset();
    {
        FakeStream s;
        g_findScripts = {{true, 1, 4, 0x36003}, {false, 0x15, 10, 0}};
        AppendU32(s, 1);
        CHECK(RwTexDictionaryStreamRead(AsStream(s)) == nullptr);
        CHECK(g_dictDestroyCount == 1);
        FakeStream s2;
        g_findScripts = {{true, 1, 4, 0x36004}};
        g_findIdx = 0;
        CHECK(RwTexDictionaryStreamRead(AsStream(s2)) == nullptr);
        CHECK(g_errorCode == static_cast<int32>(0x80000004));
    }

    // Chunk info read.
    Reset();
    {
        FakeStream s;
        g_findScripts = {{true, 1, 20, 0}};
        AppendU32(s, 0x12304);
        rpTextureChunkInfo info = {-1, -1, -1};
        int32 size = -1;
        CHECK(_rwTextureChunkInfoRead(AsStream(s), &info, &size) ==
              &info);
        CHECK(info.filterMode == 4 && info.addressingU == 3 &&
              info.addressingV == 2);
        CHECK(size == 32);
        CHECK(s.skips.size() == 1 && s.skips[0] == 16);
        g_findScripts = {{false, 1, 20, 0}};
        g_findIdx = 0;
        info = {-1, -1, -1};
        size = -1;
        CHECK(_rwTextureChunkInfoRead(AsStream(s), &info, &size) ==
              nullptr);
        CHECK(info.filterMode == -1 && size == -1);
        FakeStream s2;
        g_findScripts = {{true, 1, 20, 0}};
        g_findIdx = 0;
        s2.in = {1, 2};
        CHECK(_rwTextureChunkInfoRead(AsStream(s2), &info, &size) ==
              nullptr);
    }

    if (failures == 0)
        std::printf("test_rw_bin_tex: all checks passed\n");
    return failures ? 1 : 0;
}
