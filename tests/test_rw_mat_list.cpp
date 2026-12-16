// Host tests for RwMatList (bamatlst.cpp, reversed, NOT
// device-verified). Symbols already reversed elsewhere
// (RwEngineInstance, RpMaterialDestroy/Stream* from
// RpMaterial.cpp, RwStream* from RwBinary.cpp) get weak
// recording stubs so strong definitions win when linked
// together; _rwerror/RwErrorSet are not reversed yet, so
// their stubs are strong. No libc/libm/std::/new/delete/
// vtable/typeinfo stubs.

#undef NDEBUG
#include "../source/game/Renderer/RwMatList.h"

#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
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

// ---- fake engine allocation table ----------------------------
static bool g_failMalloc, g_failRealloc;
static int g_mallocCalls, g_freeCalls, g_reallocCalls;
static uint64 g_lastMallocSize, g_lastReallocSize;
static void* FakeMalloc(uint64 size) {
    g_mallocCalls++;
    g_lastMallocSize = size;
    if (g_failMalloc)
        return nullptr;
    void* p = std::malloc(size ? size : 1);
    std::memset(p, 0xAB, size ? size : 1); // poison
    return p;
}
static void FakeFree(void* ptr) {
    g_freeCalls++;
    std::free(ptr);
}
static void* FakeRealloc(void* ptr, uint64 size) {
    g_reallocCalls++;
    g_lastReallocSize = size;
    if (g_failRealloc)
        return nullptr;
    return std::realloc(ptr, size);
}
alignas(16) static unsigned char g_engine[0x400];
__attribute__((weak)) void* stub_RwEngineInstance
    asm("RwEngineInstance") = g_engine;
static void InstallEngine() {
    auto put = [](int32 offset, void* fn) {
        *reinterpret_cast<void**>(g_engine + offset) = fn;
    };
    put(0x248, reinterpret_cast<void*>(&FakeMalloc));
    put(0x250, reinterpret_cast<void*>(&FakeFree));
    put(0x258, reinterpret_cast<void*>(&FakeRealloc));
}

// ---- strong baerr stubs (not yet reversed) -------------------
static int32 g_errorCode;
static int64 g_errorArg;
static int g_errorSetCalls;
static RwError g_lastError = {-1, -1};
int32 _rwerror(int32 code, ...) {
    std::va_list ap;
    va_start(ap, code);
    g_errorCode = code;
    g_errorArg = va_arg(ap, int64);
    va_end(ap);
    return code + 7;
}
void RwErrorSet(RwError* error) {
    g_errorSetCalls++;
    g_lastError = *error;
}

// ---- weak RpMaterial stubs (RpMaterial.cpp) ------------------
static std::vector<RpMaterial*> g_destroyed;
__attribute__((weak)) RwBool RpMaterialDestroy(RpMaterial* material) {
    g_destroyed.push_back(material);
    if (material)
        material->refCount--;
    return 1;
}
__attribute__((weak)) int32
RpMaterialStreamGetSize(const RpMaterial* material) {
    return material ? 0x34 : 0;
}
static std::vector<const RpMaterial*> g_writtenMaterials;
static bool g_materialWriteOk = true;
__attribute__((weak)) const RpMaterial*
RpMaterialStreamWrite(const RpMaterial* material, RwStream*) {
    g_writtenMaterials.push_back(material);
    return g_materialWriteOk ? material : nullptr;
}
static std::vector<RpMaterial*> g_readMaterials;
__attribute__((weak)) RpMaterial* RpMaterialStreamRead(RwStream*) {
    if (g_readMaterials.empty())
        return nullptr;
    RpMaterial* material = g_readMaterials.front();
    g_readMaterials.erase(g_readMaterials.begin());
    return material;
}

// ---- weak RwStream stubs (RwBinary.cpp) ----------------------
// Scripted input ints / chunk results; recorded output ints.
static std::vector<int32> g_inInts;
static size_t g_inPos;
static bool g_readIntOk = true;
static std::vector<int32> g_outInts;
static bool g_writeIntOk = true;
static int g_writeIntFailAt = -1; // absolute g_outInts size
static std::vector<uint32> g_findChunkTypes;
static std::vector<uint32> g_findChunkVersions;
static bool g_findChunkOk = true;
static int g_findChunkFailAt = -1;
struct Header {
    int32 type, size;
    uint32 version, build;
};
static std::vector<Header> g_headers;
static bool g_headerOk = true;
static int g_headerFailAt = -1;

__attribute__((weak)) RwBool RwStreamFindChunk(RwStream*, uint32 type,
                                               uint32* length,
                                               uint32* version) {
    int call = static_cast<int>(g_findChunkTypes.size());
    g_findChunkTypes.push_back(type);
    if (!g_findChunkOk || call == g_findChunkFailAt)
        return 0;
    if (length)
        *length = 0x10;
    if (version)
        *version = call < static_cast<int>(g_findChunkVersions.size())
                       ? g_findChunkVersions[call]
                       : 0x36003;
    return 1;
}
__attribute__((weak)) RwStream*
RwStreamReadInt32(RwStream* stream, int32* data, uint32 length) {
    if (!g_readIntOk)
        return nullptr;
    for (uint32 i = 0; i < length / 4; i++)
        data[i] = g_inPos < g_inInts.size() ? g_inInts[g_inPos++] : 0;
    return stream;
}
__attribute__((weak)) RwStream*
RwStreamWriteInt32(RwStream* stream, const int32* data,
                   uint32 length) {
    if (!g_writeIntOk ||
        static_cast<int>(g_outInts.size()) == g_writeIntFailAt)
        return nullptr;
    for (uint32 i = 0; i < length / 4; i++)
        g_outInts.push_back(data[i]);
    return stream;
}
__attribute__((weak)) RwStream* _rwStreamWriteVersionedChunkHeader(
    RwStream* stream, int32 type, int32 size, uint32 version,
    uint32 buildNum) {
    int call = static_cast<int>(g_headers.size());
    g_headers.push_back({type, size, version, buildNum});
    return (g_headerOk && call != g_headerFailAt) ? stream : nullptr;
}

static RpMaterial MakeMaterial(int16 refCount) {
    RpMaterial material{};
    material.refCount = refCount;
    return material;
}
static void Reset() {
    g_failMalloc = g_failRealloc = false;
    g_mallocCalls = g_freeCalls = g_reallocCalls = 0;
    g_errorSetCalls = 0;
    g_destroyed.clear();
    g_writtenMaterials.clear();
    g_readMaterials.clear();
    g_inInts.clear();
    g_inPos = 0;
    g_readIntOk = true;
    g_outInts.clear();
    g_writeIntOk = true;
    g_writeIntFailAt = -1;
    g_findChunkTypes.clear();
    g_findChunkVersions.clear();
    g_findChunkOk = true;
    g_findChunkFailAt = -1;
    g_headers.clear();
    g_headerOk = true;
    g_headerFailAt = -1;
    g_materialWriteOk = true;
}

int main() {
    InstallEngine();
    RwStream* stream = reinterpret_cast<RwStream*>(0x1000);

    // Initialize / Alloc / GetMaterial.
    Reset();
    RpMaterialList list{reinterpret_cast<RpMaterial**>(0x1), 5, 9};
    CHECK(_rpMaterialListInitialize(&list) == &list);
    CHECK(!list.materials && !list.numMaterials && !list.space);
    RpMaterial** alloc = _rpMaterialListAlloc(7);
    CHECK(alloc && g_lastMallocSize == 56);
    FakeFree(alloc);
    RpMaterial a = MakeMaterial(1), b = MakeMaterial(2),
               c = MakeMaterial(3);
    RpMaterial* abc[3] = {&a, &b, &c};
    list = {abc, 3, 3};
    CHECK(_rpMaterialListGetMaterial(&list, 1) == &b);

    // Append: grow by 20 from empty, then in place; refCount
    // uint16 wrap; failure returns -1 untouched.
    Reset();
    _rpMaterialListInitialize(&list);
    CHECK(_rpMaterialListAppendMaterial(&list, &a) == 0);
    CHECK(list.space == 20 && list.numMaterials == 1);
    CHECK(g_lastMallocSize == 160 && a.refCount == 2);
    CHECK(_rpMaterialListAppendMaterial(&list, &b) == 1);
    CHECK(g_mallocCalls == 1 && g_reallocCalls == 0);
    RpMaterial wrap = MakeMaterial(-1); // 0xFFFF
    CHECK(_rpMaterialListAppendMaterial(&list, &wrap) == 2);
    CHECK(wrap.refCount == 0);
    list.numMaterials = list.space; // force grow via realloc
    CHECK(_rpMaterialListAppendMaterial(&list, &c) == 20);
    CHECK(list.space == 40 && g_lastReallocSize == 320);
    list.numMaterials = list.space;
    g_failRealloc = true;
    RpMaterial** before = list.materials;
    CHECK(_rpMaterialListAppendMaterial(&list, &c) == -1);
    CHECK(list.materials == before && list.space == 40);
    CHECK(g_errorSetCalls == 1 && g_lastError.pluginID == 0);
    CHECK(g_errorCode == static_cast<int32>(0x80000013u));
    CHECK(g_errorArg == 60 * 8);
    FakeFree(list.materials);

    // SetSize: no-op when space >= size, malloc/realloc,
    // failure nullptr untouched.
    Reset();
    _rpMaterialListInitialize(&list);
    CHECK(_rpMaterialListSetSize(&list, 4) == &list);
    CHECK(list.space == 4 && g_lastMallocSize == 32);
    CHECK(_rpMaterialListSetSize(&list, 4) == &list);
    CHECK(_rpMaterialListSetSize(&list, 2) == &list);
    CHECK(g_mallocCalls == 1 && g_reallocCalls == 0);
    CHECK(_rpMaterialListSetSize(&list, 9) == &list);
    CHECK(list.space == 9 && g_lastReallocSize == 72);
    g_failRealloc = true;
    before = list.materials;
    CHECK(_rpMaterialListSetSize(&list, 30) == nullptr);
    CHECK(list.materials == before && list.space == 9);
    CHECK(g_errorArg == 30 * 8);
    FakeFree(list.materials);

    // Copy: entries + refCount++, tail zeroed; null source
    // array; allocation failure.
    Reset();
    a.refCount = 1;
    b.refCount = 2;
    RpMaterial* srcArr[5] = {&a, &b, &a, nullptr, nullptr};
    RpMaterialList src{srcArr, 3, 5}, dst{};
    CHECK(_rpMaterialListCopy(&dst, &src) == &dst);
    CHECK(dst.numMaterials == 3 && dst.space == 5);
    CHECK(dst.materials[0] == &a && dst.materials[2] == &a);
    CHECK(!dst.materials[3] && !dst.materials[4]);
    CHECK(a.refCount == 3 && b.refCount == 3);
    CHECK(g_lastMallocSize == 40);
    FakeFree(dst.materials);
    RpMaterialList nullSrc{nullptr, 4, 6};
    CHECK(_rpMaterialListCopy(&dst, &nullSrc) == &dst);
    CHECK(!dst.materials && dst.numMaterials == 4 && dst.space == 6);
    g_failMalloc = true;
    CHECK(_rpMaterialListCopy(&dst, &src) == nullptr);
    CHECK(!dst.materials && dst.numMaterials == 3 && dst.space == 5);
    CHECK(g_errorArg == 5 * 8);

    // FindMaterialIndex: last match, absent, empty quirk.
    RpMaterial* dup[4] = {&a, &b, &a, &c};
    list = {dup, 4, 4};
    CHECK(_rpMaterialListFindMaterialIndex(&list, &a) == 2);
    CHECK(_rpMaterialListFindMaterialIndex(&list, &c) == 3);
    RpMaterial other = MakeMaterial(1);
    CHECK(_rpMaterialListFindMaterialIndex(&list, &other) == -1);
    list = {nullptr, 0, 0};
    CHECK(_rpMaterialListFindMaterialIndex(&list, &a) == -1);
    list = {nullptr, -5, 0};
    CHECK(_rpMaterialListFindMaterialIndex(&list, &a) == -6);

    // Deinitialize: destroys all (incl. null), frees, zeroes
    // counts; null array still zeroes counts.
    Reset();
    RpMaterial** arr = static_cast<RpMaterial**>(FakeMalloc(24));
    arr[0] = &a;
    arr[1] = nullptr;
    arr[2] = &b;
    a.refCount = 5;
    b.refCount = 6;
    list = {arr, 3, 3};
    CHECK(_rpMaterialListDeinitialize(&list) == &list);
    CHECK(g_destroyed.size() == 3 && g_destroyed[1] == nullptr);
    CHECK(a.refCount == 4 && b.refCount == 5);
    CHECK(!list.materials && !list.numMaterials && !list.space);
    list = {nullptr, 7, 8};
    CHECK(_rpMaterialListDeinitialize(&list) == &list);
    CHECK(!list.numMaterials && !list.space);

    // StreamGetSize: distinct materials only.
    RpMaterial* streamArr[4] = {&a, &b, &a, &a};
    list = {streamArr, 4, 4};
    CHECK(_rpMaterialListStreamGetSize(&list) ==
          4 * 4 + 0x10 + 2 * (0x34 + 0xC));
    list = {nullptr, 0, 0};
    CHECK(_rpMaterialListStreamGetSize(&list) == 0x10);

    // StreamWrite: headers, count, wire indices, distinct
    // materials; failure paths.
    Reset();
    list = {streamArr, 4, 4};
    CHECK(_rpMaterialListStreamWrite(&list, stream) == &list);
    CHECK(g_headers.size() == 2);
    CHECK(g_headers[0].type == 8 &&
          g_headers[0].size == 4 * 4 + 0x10 + 2 * (0x34 + 0xC));
    CHECK(g_headers[0].version == 0x36003 &&
          g_headers[0].build == 0xFFFF);
    CHECK(g_headers[1].type == 1 && g_headers[1].size == 4 * 4 + 4);
    CHECK((g_outInts == std::vector<int32>{4, -1, -1, 0, 2}));
    CHECK(g_writtenMaterials.size() == 2 &&
          g_writtenMaterials[0] == &a && g_writtenMaterials[1] == &b);
    Reset();
    g_headerFailAt = 0;
    CHECK(!_rpMaterialListStreamWrite(&list, stream));
    Reset();
    g_headerFailAt = 1;
    CHECK(!_rpMaterialListStreamWrite(&list, stream));
    Reset();
    g_writeIntFailAt = 2;
    CHECK(!_rpMaterialListStreamWrite(&list, stream));
    Reset();
    g_materialWriteOk = false;
    CHECK(!_rpMaterialListStreamWrite(&list, stream));

    // StreamRead: two fresh materials + one duplicate index.
    Reset();
    RpMaterial m1 = MakeMaterial(1), m2 = MakeMaterial(1);
    g_readMaterials = {&m1, &m2};
    g_inInts = {3, -1, -1, 0};
    _rpMaterialListInitialize(&list);
    CHECK(_rpMaterialListStreamRead(stream, &list) == &list);
    CHECK(g_findChunkTypes ==
          (std::vector<uint32>{1, 7, 7}));
    CHECK(list.numMaterials == 3 && list.materials[0] == &m1);
    CHECK(list.materials[1] == &m2 && list.materials[2] == &m1);
    CHECK(m1.refCount == 2 && m2.refCount == 1);
    _rpMaterialListDeinitialize(&list);

    // StreamRead: zero count returns zeroed list.
    Reset();
    g_inInts = {0};
    list = {abc, 3, 3};
    CHECK(_rpMaterialListStreamRead(stream, &list) == &list);
    CHECK(!list.materials && !list.numMaterials && !list.space);

    // StreamRead early failures leave the list untouched.
    Reset();
    g_findChunkOk = false;
    list = {abc, 3, 3};
    CHECK(!_rpMaterialListStreamRead(stream, &list));
    CHECK(list.materials == abc && list.numMaterials == 3);
    Reset();
    g_findChunkVersions = {0x10000}; // bad version
    CHECK(!_rpMaterialListStreamRead(stream, &list));
    CHECK(list.materials == abc);
    CHECK(g_errorCode == static_cast<int32>(0x80000004u));
    Reset();
    g_readIntOk = false;
    CHECK(!_rpMaterialListStreamRead(stream, &list));
    CHECK(list.materials == abc);

    // StreamRead: array allocation failure reports + zeroes.
    Reset();
    g_inInts = {2};
    g_failMalloc = true;
    CHECK(!_rpMaterialListStreamRead(stream, &list));
    CHECK(!list.materials && !list.numMaterials && !list.space);
    CHECK(g_errorCode == static_cast<int32>(0x80000013u));
    CHECK(g_errorArg == 16);

    // StreamRead: material chunk failures deinitialize.
    Reset();
    g_inInts = {1, -1};
    g_findChunkFailAt = 1;
    CHECK(!_rpMaterialListStreamRead(stream, &list));
    CHECK(!list.materials && !list.numMaterials);
    Reset();
    g_inInts = {1, -1};
    g_findChunkVersions = {0x36003, 0x10000};
    CHECK(!_rpMaterialListStreamRead(stream, &list));
    CHECK(g_errorCode == static_cast<int32>(0x80000004u));
    CHECK(!list.materials);
    Reset();
    g_inInts = {1, -1}; // no material queued: read fails
    CHECK(!_rpMaterialListStreamRead(stream, &list));
    CHECK(!list.materials && !list.numMaterials);

    if (failures)
        std::printf("%d failures\n", failures);
    else
        std::printf("all ok\n");
    return failures ? 1 : 0;
}
