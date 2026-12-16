// Host tests for RwBinFrame (babinfrm.cpp). No device, no game
// process. Symbols already reversed elsewhere (RwFrame.cpp,
// RwMatrix.cpp) are stubbed weak so this TU links standalone;
// the not-yet-reversed RenderWare externals (stream/plugin-
// registry/mem/error) get strong recording fakes with the
// original mangled names. No libc/libm/std::/new/delete/vtable
// stubs (the test itself may use the standard library).
#undef NDEBUG
#include "../source/game/Renderer/RwBinFrame.h"

#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <vector>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

template <typename T>
static T& At(void* base, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
static RwFrame*& Parent(RwFrame* f) { return At<RwFrame*>(f, 0x8); }
static RwFrame*& Child(RwFrame* f) { return At<RwFrame*>(f, 0xB0); }
static RwFrame*& Next(RwFrame* f) { return At<RwFrame*>(f, 0xB8); }
static float& Modelling(RwFrame* f, int32 i) {
    return At<float>(f, 0x20 + 4 * i);
}
static int32& ModellingFlags(RwFrame* f) { return At<int32>(f, 0x2C); }

struct FrameStorage {
    alignas(8) unsigned char bytes[0xC8];
    RwFrame* Get() { return reinterpret_cast<RwFrame*>(bytes); }
    FrameStorage() { std::memset(bytes, 0, sizeof(bytes)); }
};

// ---- globals owned by other TUs ------------------------------------
// frameTKList (0x20 RwPluginRegistry, {0xC8, 0xC8, 0, ...}) is
// owned by baframe.cpp; weak-stub it and RwEngineInstance here.
__attribute__((weak)) alignas(8) unsigned char stub_frameTKList[0x20]
    asm("frameTKList") = {0xC8, 0, 0, 0, 0xC8, 0, 0, 0};

alignas(16) static unsigned char g_engine[0x400];
__attribute__((weak)) void* stub_RwEngineInstance
    asm("RwEngineInstance") = g_engine;

static std::vector<uint64> g_mallocSizes;
static std::vector<void*> g_frees;
static bool g_failMalloc = false;
static void* FakeMalloc(uint64 size) {
    g_mallocSizes.push_back(size);
    return g_failMalloc ? nullptr : std::malloc(size ? size : 1);
}
static void FakeFree(void* ptr) {
    g_frees.push_back(ptr);
    std::free(ptr);
}
static void InstallEngine() {
    At<void*>(g_engine, 0x248) = reinterpret_cast<void*>(&FakeMalloc);
    At<void*>(g_engine, 0x250) = reinterpret_cast<void*>(&FakeFree);
}

// ---- weak stubs: already reversed (RwFrame.cpp / RwMatrix.cpp) -----
static int32 g_frameCount = 0;
__attribute__((weak)) int32 RwFrameCount(RwFrame*) {
    return g_frameCount;
}
static std::vector<FrameStorage> g_createdPool;
static size_t g_createdIdx = 0;
static bool g_failCreate = false;
__attribute__((weak)) RwFrame* RwFrameCreate() {
    if (g_failCreate || g_createdIdx >= g_createdPool.size())
        return nullptr;
    RwFrame* frame = g_createdPool[g_createdIdx++].Get();
    ModellingFlags(frame) = -1; // every bit set: mask must clear
    return frame;
}
static std::vector<std::pair<RwFrame*, RwFrame*>> g_addChild;
__attribute__((weak)) RwFrame* RwFrameAddChild(RwFrame* parent,
                                               RwFrame* child) {
    g_addChild.emplace_back(parent, child);
    Parent(child) = parent;
    return parent;
}
static float g_normalError = 0.0f, g_orthogonalError = 0.0f;
static float g_determinant = 1.0f;
static int g_normalCalls = 0, g_orthogonalCalls = 0, g_detCalls = 0;
__attribute__((weak)) float _rwMatrixNormalError(const RwMatrixTag*) {
    ++g_normalCalls;
    return g_normalError;
}
__attribute__((weak)) float
_rwMatrixOrthogonalError(const RwMatrixTag*) {
    ++g_orthogonalCalls;
    return g_orthogonalError;
}
__attribute__((weak)) float _rwMatrixDeterminant(const RwMatrixTag*) {
    ++g_detCalls;
    return g_determinant;
}

// ---- strong fakes: not yet reversed ---------------------------------
struct FakeStream {
    std::vector<uint8> in;
    size_t pos = 0;
    std::vector<uint8> out;
    int writeCount = 0;
    int failWriteAt = -1;
};
static RwStream* AsStream(FakeStream& s) {
    return reinterpret_cast<RwStream*>(&s);
}
static FakeStream* AsFake(RwStream* s) {
    return reinterpret_cast<FakeStream*>(s);
}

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
static bool g_findChunkResult = true;
static uint32 g_findChunkVersion = 0x36003;
RwBool RwStreamFindChunk(RwStream* /*stream*/, uint32 type,
                         uint32* length, uint32* version) {
    CHECK(type == 1);
    *length = 0x1234;
    *version = g_findChunkVersion;
    return g_findChunkResult ? 1 : 0;
}
struct HeaderWrite {
    int32 type, size;
    uint32 version, build;
};
static std::vector<HeaderWrite> g_headers;
static int g_failHeaderAt = -1;
RwStream* _rwStreamWriteVersionedChunkHeader(RwStream* stream,
                                             int32 type, int32 size,
                                             uint32 version,
                                             uint32 buildNum) {
    if (static_cast<int>(g_headers.size()) == g_failHeaderAt) {
        g_headers.push_back({type, size, version, buildNum});
        return nullptr;
    }
    g_headers.push_back({type, size, version, buildNum});
    return stream;
}
static std::vector<std::pair<std::string, uint32>> g_memCalls;
void* RwMemNative32(void* mem, uint32 size) {
    g_memCalls.emplace_back("native", size);
    return mem;
}
void* RwMemLittleEndian32(void* mem, uint32 size) {
    g_memCalls.emplace_back("little", size);
    return mem;
}
void* RwMemRealToFloat32(void* mem, uint32 size) {
    g_memCalls.emplace_back("real2float", size);
    return mem;
}
void* RwMemFloat32ToReal(void* mem, uint32 size) {
    g_memCalls.emplace_back("float2real", size);
    return mem;
}
static int32 g_rwerrorCode = 0;
static int64 g_rwerrorArg = -1;
int32 _rwerror(int32 code, ...) {
    g_rwerrorCode = code;
    if (code == static_cast<int32>(0x80000013u)) {
        va_list ap;
        va_start(ap, code);
        g_rwerrorArg = va_arg(ap, int64);
        va_end(ap);
    }
    return code;
}
static int32 g_errorPluginID = -1, g_errorCode = 0;
void RwErrorSet(RwError* error) {
    g_errorPluginID = At<int32>(error, 0x0);
    g_errorCode = At<int32>(error, 0x4);
}
static RwPluginRegistry* g_registrySeen = nullptr;
static uint32 g_pluginIDSeen = 0;
static RwBool g_addStreamResult = 1, g_alwaysResult = 1;
RwBool _rwPluginRegistryAddPluginStream(
    RwPluginRegistry* registry, uint32 pluginID,
    RwPluginDataChunkReadCallBack, RwPluginDataChunkWriteCallBack,
    RwPluginDataChunkGetSizeCallBack) {
    g_registrySeen = registry;
    g_pluginIDSeen = pluginID;
    return g_addStreamResult;
}
RwBool _rwPluginRegistryAddPlgnStrmlwysCB(
    RwPluginRegistry* registry, uint32 pluginID,
    RwPluginDataChunkAlwaysCallBack) {
    g_registrySeen = registry;
    g_pluginIDSeen = pluginID;
    return g_alwaysResult;
}
static std::map<const void*, int32> g_pluginSizes;
int32 _rwPluginRegistryGetSize(const RwPluginRegistry* registry,
                               const void* object) {
    CHECK(registry == &frameTKList);
    auto it = g_pluginSizes.find(object);
    return it == g_pluginSizes.end() ? 0 : it->second;
}
static std::vector<const void*> g_pluginWrites, g_pluginReads;
static int g_failPluginWriteAt = -1, g_failPluginReadAt = -1;
RwStream* _rwPluginRegistryWriteDataChunks(
    const RwPluginRegistry* registry, RwStream* stream,
    const void* object) {
    CHECK(registry == &frameTKList);
    if (static_cast<int>(g_pluginWrites.size()) ==
        g_failPluginWriteAt) {
        g_pluginWrites.push_back(object);
        return nullptr;
    }
    g_pluginWrites.push_back(object);
    return stream;
}
RwStream* _rwPluginRegistryReadDataChunks(
    const RwPluginRegistry* registry, RwStream* stream, void* object) {
    CHECK(registry == &frameTKList);
    if (static_cast<int>(g_pluginReads.size()) == g_failPluginReadAt) {
        g_pluginReads.push_back(object);
        return nullptr;
    }
    g_pluginReads.push_back(object);
    return stream;
}

static void Reset() {
    g_mallocSizes.clear();
    g_frees.clear();
    g_failMalloc = false;
    g_createdIdx = 0;
    g_failCreate = false;
    g_addChild.clear();
    g_normalCalls = g_orthogonalCalls = g_detCalls = 0;
    g_normalError = 0.0f;
    g_orthogonalError = 0.0f;
    g_determinant = 1.0f;
    g_findChunkResult = true;
    g_findChunkVersion = 0x36003;
    g_headers.clear();
    g_failHeaderAt = -1;
    g_memCalls.clear();
    g_rwerrorCode = 0;
    g_rwerrorArg = -1;
    g_errorPluginID = -1;
    g_errorCode = 0;
    g_registrySeen = nullptr;
    g_pluginSizes.clear();
    g_pluginWrites.clear();
    g_pluginReads.clear();
    g_failPluginWriteAt = -1;
    g_failPluginReadAt = -1;
}

static void AppendWord(std::vector<uint8>& v, int32 word) {
    const uint8* p = reinterpret_cast<const uint8*>(&word);
    v.insert(v.end(), p, p + 4);
}
static int32 WordAt(const std::vector<uint8>& v, size_t offset) {
    int32 word;
    std::memcpy(&word, v.data() + offset, 4);
    return word;
}
static float FloatAt(const std::vector<uint8>& v, size_t offset) {
    float f;
    std::memcpy(&f, v.data() + offset, 4);
    return f;
}

int main() {
    InstallEngine();
    g_createdPool.resize(8);

    // Registration forwards to frameTKList.
    Reset();
    CHECK(RwFrameRegisterPluginStream(0x11E, nullptr, nullptr,
                                      nullptr) == 1);
    CHECK(g_registrySeen == &frameTKList && g_pluginIDSeen == 0x11E);
    g_alwaysResult = 0;
    CHECK(RwFrameSetStreamAlwaysCallBack(0x42, nullptr) == 0);
    CHECK(g_registrySeen == &frameTKList && g_pluginIDSeen == 0x42);
    g_alwaysResult = 1;

    // Initialize: root -> child A (next B), A -> A1, B -> B1.
    // Breadth-first order TERAMATI: root, A, B, B1, A1.
    Reset();
    FrameStorage rootS, aS, bS, a1S, b1S;
    RwFrame *root = rootS.Get(), *a = aS.Get(), *b = bS.Get();
    RwFrame *a1 = a1S.Get(), *b1 = b1S.Get();
    Child(root) = a;
    Next(a) = b;
    Child(a) = a1;
    Child(b) = b1;
    g_frameCount = 5;
    rwFrameList list = {nullptr, 0, 0};
    CHECK(_rwFrameListInitialize(&list, root) == &list);
    CHECK(list.numFrames == 5);
    CHECK(g_mallocSizes.size() == 1 && g_mallocSizes[0] == 40);
    CHECK(list.frames[0] == root && list.frames[1] == a &&
          list.frames[2] == b && list.frames[3] == b1 &&
          list.frames[4] == a1);

    // FindFrame.
    int32 index = 777;
    CHECK(_rwFrameListFindFrame(&list, b1, &index) == 1 && index == 3);
    index = 777;
    FrameStorage strangerS;
    CHECK(_rwFrameListFindFrame(&list, strangerS.Get(), &index) == 0);
    CHECK(index == 777); // untouched on miss
    rwFrameList empty = {nullptr, 0, 0};
    CHECK(_rwFrameListFindFrame(&empty, root, &index) == 0);

    // GetSize: ((2*0x38)|4)+0xC + (0x10+0xC) + (0x20+0xC) = 0xC8.
    Reset();
    FrameStorage f0S, f1S;
    RwFrame* two[2] = {f0S.Get(), f1S.Get()};
    rwFrameList twoList = {two, 2, 0};
    g_pluginSizes[two[0]] = 0x10;
    g_pluginSizes[two[1]] = 0x20;
    CHECK(_rwFrameListStreamGetSize(&twoList) == 0xC8);
    CHECK(_rwFrameListStreamGetSize(&empty) == 0x10);

    // Deinitialize quirks.
    Reset();
    rwFrameList zeroList = {two, 0, 0};
    CHECK(_rwFrameListDeinitialize(&zeroList) == &zeroList);
    CHECK(g_frees.empty() && zeroList.frames == two);
    void* arrayPtr = list.frames;
    CHECK(_rwFrameListDeinitialize(&list) == &list);
    CHECK(g_frees.size() == 1 && g_frees[0] == arrayPtr);
    CHECK(list.frames == nullptr && list.numFrames == 5);
    CHECK(_rwFrameListDeinitialize(&list) == &list);
    CHECK(g_frees.size() == 2 && g_frees[1] == nullptr);

    // Initialize malloc failure: untouched list + error.
    Reset();
    g_failMalloc = true;
    rwFrameList sentinel = {two, 99, 0};
    CHECK(_rwFrameListInitialize(&sentinel, root) == nullptr);
    CHECK(sentinel.frames == two && sentinel.numFrames == 99);
    CHECK(g_rwerrorCode == static_cast<int32>(0x80000013u));
    CHECK(g_rwerrorArg == 40);
    CHECK(g_errorPluginID == 0 && g_errorCode == g_rwerrorCode);

    // StreamWrite success.
    Reset();
    Parent(f0S.Get()) = nullptr;
    Parent(f1S.Get()) = f0S.Get();
    for (int i = 0; i < 16; ++i) {
        Modelling(f0S.Get(), i) = 100.0f + i;
        Modelling(f1S.Get(), i) = 200.0f + i;
    }
    ModellingFlags(f0S.Get()) = 0x20003;
    ModellingFlags(f1S.Get()) = 0x1234;
    g_pluginSizes[two[0]] = 0x10;
    g_pluginSizes[two[1]] = 0x20;
    FakeStream stream;
    CHECK(_rwFrameListStreamWrite(&twoList, AsStream(stream)) ==
          &twoList);
    CHECK(g_headers.size() == 2);
    CHECK(g_headers[0].type == 0xE && g_headers[0].size == 0xC8);
    CHECK(g_headers[0].version == 0x36003 &&
          g_headers[0].build == 0xFFFF);
    CHECK(g_headers[1].type == 1 &&
          g_headers[1].size == ((2 * 0x38) | 4));
    CHECK(stream.out.size() == 4 + 2 * 0x38);
    CHECK(WordAt(stream.out, 0) == 2);
    // Chunk 0: right/up/at/pos from modelling rows, parent -1.
    CHECK(FloatAt(stream.out, 4 + 0x00) == 100.0f); // right.x
    CHECK(FloatAt(stream.out, 4 + 0x0C) == 104.0f); // up.x
    CHECK(FloatAt(stream.out, 4 + 0x18) == 108.0f); // at.x
    CHECK(FloatAt(stream.out, 4 + 0x24) == 112.0f); // pos.x
    CHECK(WordAt(stream.out, 4 + 0x30) == -1);
    CHECK(WordAt(stream.out, 4 + 0x34) == 0x20003);
    CHECK(FloatAt(stream.out, 4 + 0x38) == 200.0f);
    CHECK(WordAt(stream.out, 4 + 0x38 + 0x30) == 0);
    CHECK(WordAt(stream.out, 4 + 0x38 + 0x34) == 0x1234);
    CHECK(g_pluginWrites.size() == 2 &&
          g_pluginWrites[0] == two[0] && g_pluginWrites[1] == two[1]);
    int real2float = 0;
    for (auto& call : g_memCalls)
        if (call.first == "real2float" && call.second == 0xC)
            ++real2float;
    CHECK(real2float == 8);

    // StreamWrite failures.
    Reset();
    g_failHeaderAt = 0;
    FakeStream s2;
    CHECK(_rwFrameListStreamWrite(&twoList, AsStream(s2)) == nullptr);
    Reset();
    FakeStream s3;
    s3.failWriteAt = 0; // numFrames word
    CHECK(_rwFrameListStreamWrite(&twoList, AsStream(s3)) == nullptr);
    Reset();
    FakeStream s4;
    s4.failWriteAt = 1; // first chunk
    CHECK(_rwFrameListStreamWrite(&twoList, AsStream(s4)) == nullptr);
    Reset();
    Parent(f1S.Get()) = strangerS.Get(); // parent outside list
    FakeStream s5;
    CHECK(_rwFrameListStreamWrite(&twoList, AsStream(s5)) == nullptr);
    CHECK(s5.out.size() == 4 + 0x38); // numFrames + first chunk
    Parent(f1S.Get()) = f0S.Get();
    Reset();
    g_failPluginWriteAt = 1;
    FakeStream s6;
    CHECK(_rwFrameListStreamWrite(&twoList, AsStream(s6)) == nullptr);
    CHECK(g_pluginWrites.size() == 2);

    // StreamRead success, near-orthonormal: keep identity bits.
    Reset();
    FakeStream in;
    AppendWord(in.in, 2);
    for (int frame = 0; frame < 2; ++frame) {
        rwFrameChunkInfo chunk;
        chunk.right = {1.0f + frame, 2.0f, 3.0f};
        chunk.up = {4.0f, 5.0f, 6.0f};
        chunk.at = {7.0f, 8.0f, 9.0f};
        chunk.pos = {10.0f, 11.0f, 12.0f};
        chunk.parentIndex = frame - 1;
        chunk.matrixFlags = 0x777; // ignored on read
        const uint8* p = reinterpret_cast<const uint8*>(&chunk);
        in.in.insert(in.in.end(), p, p + 0x38);
    }
    g_normalError = 0.001f;
    g_orthogonalError = 0.001f;
    g_determinant = 1.0f;
    rwFrameList readList = {nullptr, 0, 0};
    CHECK(_rwFrameListStreamRead(AsStream(in), &readList) == &readList);
    CHECK(readList.numFrames == 2 && readList.frames != nullptr);
    CHECK(g_mallocSizes.size() == 1 && g_mallocSizes[0] == 16);
    RwFrame* created0 = readList.frames[0];
    RwFrame* created1 = readList.frames[1];
    CHECK(Modelling(created0, 0) == 1.0f);  // right.x
    CHECK(Modelling(created0, 4) == 4.0f);  // up.x
    CHECK(Modelling(created0, 8) == 7.0f);  // at.x
    CHECK(Modelling(created0, 12) == 10.0f); // pos.x
    CHECK(Modelling(created1, 0) == 2.0f);
    CHECK(ModellingFlags(created0) ==
          static_cast<int32>(0xFFFDFFFFu));
    CHECK(g_normalCalls == 2 && g_orthogonalCalls == 2 &&
          g_detCalls == 2);
    CHECK(g_addChild.size() == 1 && g_addChild[0].first == created0 &&
          g_addChild[0].second == created1);
    CHECK(g_pluginReads.size() == 2 &&
          g_pluginReads[0] == created0 && g_pluginReads[1] == created1);
    void* readArray = readList.frames;
    CHECK(_rwFrameListDeinitialize(&readList) == &readList);
    CHECK(g_frees.size() == 1 && g_frees[0] == readArray);

    // StreamRead: bad normal error short-circuits, clears 0x20003.
    Reset();
    g_normalError = 0.5f;
    FakeStream in2 = in;
    in2.pos = 0;
    rwFrameList readList2 = {nullptr, 0, 0};
    CHECK(_rwFrameListStreamRead(AsStream(in2), &readList2) ==
          &readList2);
    CHECK(ModellingFlags(readList2.frames[0]) ==
          static_cast<int32>(0xFFFDFFFCu));
    CHECK(g_orthogonalCalls == 0 && g_detCalls == 0);
    _rwFrameListDeinitialize(&readList2);

    // StreamRead failures.
    Reset();
    g_findChunkResult = false;
    FakeStream in3 = in;
    in3.pos = 0;
    rwFrameList rl3 = {two, 99, 0};
    CHECK(_rwFrameListStreamRead(AsStream(in3), &rl3) == nullptr);
    CHECK(g_rwerrorCode == 0); // no error set
    CHECK(rl3.frames == two && rl3.numFrames == 99);

    Reset();
    g_findChunkVersion = 0x36004; // ((v-0x34000)>>2) == 0x801
    FakeStream in4 = in;
    in4.pos = 0;
    rwFrameList rl4 = {nullptr, 0, 0};
    CHECK(_rwFrameListStreamRead(AsStream(in4), &rl4) == nullptr);
    CHECK(g_rwerrorCode == static_cast<int32>(0x80000004u));
    CHECK(g_errorPluginID == 0 && g_errorCode == g_rwerrorCode);

    Reset();
    FakeStream in5; // short numFrames read
    in5.in = {1, 2};
    rwFrameList rl5 = {nullptr, 0, 0};
    CHECK(_rwFrameListStreamRead(AsStream(in5), &rl5) == nullptr);

    Reset();
    g_failMalloc = true;
    FakeStream in6 = in;
    in6.pos = 0;
    rwFrameList rl6 = {two, 99, 0};
    CHECK(_rwFrameListStreamRead(AsStream(in6), &rl6) == nullptr);
    CHECK(rl6.numFrames == 2 && rl6.frames == nullptr); // quirk
    CHECK(g_rwerrorCode == static_cast<int32>(0x80000013u));
    CHECK(g_rwerrorArg == 16);

    Reset();
    FakeStream in7; // numFrames=1, chunk short
    AppendWord(in7.in, 1);
    in7.in.insert(in7.in.end(), 0x10, 0);
    rwFrameList rl7 = {nullptr, 0, 0};
    CHECK(_rwFrameListStreamRead(AsStream(in7), &rl7) == nullptr);
    CHECK(g_frees.size() == 1 && g_frees[0] == rl7.frames);
    CHECK(rl7.numFrames == 1); // dangling pointer kept (quirk)

    Reset();
    g_failCreate = true;
    FakeStream in8 = in;
    in8.pos = 0;
    rwFrameList rl8 = {nullptr, 0, 0};
    CHECK(_rwFrameListStreamRead(AsStream(in8), &rl8) == nullptr);
    CHECK(g_frees.size() == 1 && g_frees[0] == rl8.frames);

    Reset();
    g_failPluginReadAt = 0;
    FakeStream in9 = in;
    in9.pos = 0;
    rwFrameList rl9 = {nullptr, 0, 0};
    CHECK(_rwFrameListStreamRead(AsStream(in9), &rl9) == nullptr);
    CHECK(g_frees.empty()); // everything leaks (quirk)
    std::free(rl9.frames);

    if (failures == 0)
        std::printf("test_rw_bin_frame: all checks passed\n");
    return failures ? 1 : 0;
}
