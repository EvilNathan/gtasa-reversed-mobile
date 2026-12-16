// Host tests for RwMesh (bamesh.cpp, reversed, NOT
// device-verified). RwEngineInstance is already reversed
// elsewhere, so it gets a weak out-of-line stub at the front.
// Every other external is not reversed yet, so its recording
// stub below is strong. No libc/libm/std::/new/delete/
// vtable/typeinfo stubs.

#undef NDEBUG
#include "../source/game/Renderer/RwMesh.h"

#include <cassert>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <unordered_set>

// ---- weak stub (already reversed elsewhere) -----------------
__attribute__((weak)) void* stub_RwEngineInstance
    asm("RwEngineInstance") = nullptr;

// ---- strong recording stubs (not yet reversed) --------------
static int g_errorSet = 0;
static RwError g_lastError = {0, 0};
void RwErrorSet(RwError* error) {
    ++g_errorSet;
    g_lastError = *error;
}
static int g_rwerror = 0;
static int32 g_rwerrorCode = 0;
static uint32 g_rwerrorSize = 0;
int32 _rwerror(int32 code, ...) {
    ++g_rwerror;
    g_rwerrorCode = code;
    va_list args;
    va_start(args, code);
    g_rwerrorSize = va_arg(args, uint32);
    va_end(args);
    return code;
}
static bool g_freeListCreateOk = true;
static int g_freeListCreate = 0;
static int g_freeListDestroy = 0;
static int32 g_freeListArgs[3] = {0, 0, 0};
RwFreeList* RwFreeListCreate(int32 entrySize, int32 entriesPerBlock,
                             int32 alignment) {
    ++g_freeListCreate;
    g_freeListArgs[0] = entrySize;
    g_freeListArgs[1] = entriesPerBlock;
    g_freeListArgs[2] = alignment;
    if (!g_freeListCreateOk)
        return nullptr;
    auto* list = static_cast<RwFreeList*>(
        std::calloc(1, sizeof(RwFreeList)));
    list->entrySize = static_cast<uint32>(entrySize);
    return list;
}
RwBool RwFreeListDestroy(RwFreeList* freeList) {
    ++g_freeListDestroy;
    std::free(freeList);
    return 1;
}

struct FakeStream {
    uint8 buffer[16384];
    size_t pos;
    size_t length;
    int writeInt32Calls;
    int failWriteInt32At; // 1-based call number, 0 = never
};
static FakeStream g_stream;
static void ResetStream() {
    std::memset(&g_stream, 0, sizeof(g_stream));
}
static RwStream* Stream() {
    return reinterpret_cast<RwStream*>(&g_stream);
}
RwStream* RwStreamWriteInt32(RwStream* stream, const int32* data,
                             uint32 length) {
    auto* fake = reinterpret_cast<FakeStream*>(stream);
    if (++fake->writeInt32Calls == fake->failWriteInt32At)
        return nullptr;
    std::memcpy(fake->buffer + fake->length, data, length);
    fake->length += length;
    return stream;
}
RwStream* RwStreamReadInt32(RwStream* stream, int32* data,
                            uint32 length) {
    auto* fake = reinterpret_cast<FakeStream*>(stream);
    if (fake->pos + length > fake->length)
        return nullptr;
    std::memcpy(data, fake->buffer + fake->pos, length);
    fake->pos += length;
    return stream;
}
RwStream* RwStreamWrite(RwStream* stream, const void* data,
                        uint32 length) {
    auto* fake = reinterpret_cast<FakeStream*>(stream);
    std::memcpy(fake->buffer + fake->length, data, length);
    fake->length += length;
    return stream;
}
uint32 RwStreamRead(RwStream* stream, void* data, uint32 length) {
    auto* fake = reinterpret_cast<FakeStream*>(stream);
    std::memcpy(data, fake->buffer + fake->pos, length);
    fake->pos += length;
    return length;
}
int32 _rpMaterialListFindMaterialIndex(const RpMaterialList* matList,
                                       const RpMaterial* material) {
    for (int32 i = 0; i < matList->numMaterials; ++i)
        if (matList->materials[i] == material)
            return i;
    return -1;
}
RpMaterial* _rpMaterialListGetMaterial(const RpMaterialList* matList,
                                       int32 index) {
    return matList->materials[index];
}
static int g_emuDelete = 0;
static unsigned long long g_emuDeleted = 0;
void emu_ArraysDelete(unsigned long long arrays) {
    ++g_emuDelete;
    g_emuDeleted = arrays;
}
static int g_emuReset = 0;
void emu_ArraysReset() { ++g_emuReset; }
static int g_emuIndices = 0;
static uint32 g_emuIndicesType = 0;
static uint32 g_emuIndicesCount = 0;
static uint16 g_emuIndicesFirst = 0;
void emu_ArraysIndices(void* indices, uint32 type, uint32 count) {
    ++g_emuIndices;
    g_emuIndicesType = type;
    g_emuIndicesCount = count;
    if (count)
        g_emuIndicesFirst = static_cast<uint16*>(indices)[0];
}
static int g_emuStore = 0;
void* emu_ArraysStore(uint8, uint8) {
    ++g_emuStore;
    return reinterpret_cast<void*>(static_cast<uintptr_t>(0xABC0));
}

// ---- fake engine block ---------------------------------------
alignas(16) static unsigned char g_engine[0x400];
static std::unordered_set<void*> g_allocations;
static bool g_mallocOk = true;
static bool g_reallocOk = true;
static bool g_freeListAllocOk = true;
static void* FakeMalloc(uint64 size) {
    if (!g_mallocOk)
        return nullptr;
    void* mem = std::malloc(size);
    g_allocations.insert(mem);
    return mem;
}
static void FakeFree(void* mem) {
    if (g_allocations.erase(mem))
        std::free(mem);
}
static void* FakeRealloc(void* mem, uint64 size) {
    if (!g_reallocOk)
        return nullptr;
    g_allocations.erase(mem);
    void* result = std::realloc(mem, size);
    g_allocations.insert(result);
    return result;
}
static void* FakeFreeListAlloc(RwFreeList* list) {
    if (!g_freeListAllocOk)
        return nullptr;
    void* mem = std::calloc(1, list->entrySize);
    g_allocations.insert(mem);
    return mem;
}
static void FakeFreeListFree(RwFreeList*, void* entry) {
    if (g_allocations.erase(entry))
        std::free(entry);
}
template <typename Fn>
static void SetEngineFn(int32 offset, Fn fn) {
    *reinterpret_cast<Fn*>(g_engine + offset) = fn;
}
static void SetupEngine() {
    std::memset(g_engine, 0, sizeof(g_engine));
    SetEngineFn(0x248, &FakeMalloc);
    SetEngineFn(0x250, &FakeFree);
    SetEngineFn(0x258, &FakeRealloc);
    SetEngineFn(0x268, &FakeFreeListAlloc);
    SetEngineFn(0x270, &FakeFreeListFree);
    stub_RwEngineInstance = g_engine;
}

#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            return 1;                                                   \
        }                                                               \
    } while (0)

static int g_callbackCount = 0;
static RpMesh* CountingCallback(RpMesh* mesh, RpMeshHeader*, void*) {
    ++g_callbackCount;
    return g_callbackCount == 2 ? nullptr : mesh;
}

int main() {
    SetupEngine();
    int instance = 0;
    CHECK(_rpMeshOpen(&instance, 0x100, 0x38) == &instance);
    CHECK(g_freeListCreate == 1);
    CHECK(g_freeListArgs[0] == 0x10 && g_freeListArgs[1] == 0x32 &&
          g_freeListArgs[2] == 4);
    const uint8* globals = g_engine + 0x100;
    CHECK(globals[0x10] == 3 && globals[0x11] == 4 &&
          globals[0x12] == 5 && globals[0x14] == 1 &&
          globals[0x18] == 2 && globals[0x20] == 6);
    CHECK(globals[0x30] == 4 && globals[0x31] == 8 &&
          globals[0x32] == 0 && globals[0x33] == 1 &&
          globals[0x34] == 2 && globals[0x35] == 0x10);
    CHECK(_rpMeshGetNextSerialNumber() == 1);
    CHECK(_rpMeshGetNextSerialNumber() == 2);
    // Second open: no new free list, serial reset to 1.
    CHECK(_rpMeshOpen(&instance, 0x100, 0x38) == &instance);
    CHECK(g_freeListCreate == 1);
    CHECK(_rpMeshGetNextSerialNumber() == 1);

    // Build mesh: zero-capacity create, grow-by-one adds.
    RpMaterial materialA{};
    materialA.color.a = 0xFF;
    RpBuildMesh* buildMesh = _rpBuildMeshCreate(0);
    CHECK(buildMesh && buildMesh->numTriangles == 0 &&
          buildMesh->triangleBufferSize == 0 &&
          buildMesh->meshTriangles == nullptr);
    CHECK(_rpBuildMeshAddTriangle(buildMesh, &materialA, 1, 0x10002,
                                  3) == buildMesh);
    CHECK(buildMesh->triangleBufferSize == 1 &&
          buildMesh->numTriangles == 1);
    CHECK(buildMesh->meshTriangles[0].vertIndex[1] == 2 &&
          buildMesh->meshTriangles[0].material == &materialA);
    CHECK(_rpBuildMeshAddTriangle(buildMesh, nullptr, 4, 5, 6) ==
          buildMesh);
    CHECK(buildMesh->triangleBufferSize == 2);
    // Realloc failure: error reported, mesh untouched.
    g_reallocOk = false;
    CHECK(_rpBuildMeshAddTriangle(buildMesh, nullptr, 7, 8, 9) ==
          nullptr);
    g_reallocOk = true;
    CHECK(buildMesh->numTriangles == 2);
    CHECK(g_lastError.pluginID == 0 &&
          g_lastError.errorCode == static_cast<int32>(0x80000013) &&
          g_rwerrorSize == 3 * sizeof(RpBuildMeshTriangle));
    CHECK(_rpBuildMeshDestroy(buildMesh) == 1);
    // Allocation failures.
    g_freeListAllocOk = false;
    CHECK(_rpBuildMeshCreate(4) == nullptr && g_rwerrorSize == 0x10);
    g_freeListAllocOk = true;
    g_mallocOk = false;
    CHECK(_rpBuildMeshCreate(4) == nullptr &&
          g_rwerrorSize == 4 * sizeof(RpBuildMeshTriangle));
    g_mallocOk = true;

    // Header create/destroy; zero header is never freed.
    RpMeshHeader* header = _rpMeshHeaderCreate(0x40);
    CHECK(header && header->indexBuffer == nullptr);
    std::memset(header, 0, sizeof(RpMeshHeader));
    CHECK(_rpMeshDestroy(header) == 1);
    CHECK(g_allocations.count(header) == 1); // still allocated
    header->flags = 1;
    header->indexBuffer =
        reinterpret_cast<void*>(static_cast<uintptr_t>(0x1234));
    CHECK(_rpMeshDestroy(header) == 1);
    CHECK(g_emuDelete == 1 && g_emuDeleted == 0x1234);
    CHECK(g_allocations.count(header) == 0);
    header = _rpMeshHeaderCreate(sizeof(RpMeshHeader));
    header->indexBuffer =
        reinterpret_cast<void*>(static_cast<uintptr_t>(0x5678));
    _rpMeshHeaderDestroy(header);
    CHECK(g_emuDeleted == 0x5678);

    // ForAllMeshes honours firstMeshOffset and early stop.
    auto* block = static_cast<char*>(std::calloc(
        1, sizeof(RpMeshHeader) + 0x10 + 3 * sizeof(RpMesh)));
    auto* offsetHeader = reinterpret_cast<RpMeshHeader*>(block);
    offsetHeader->numMeshes = 3;
    offsetHeader->firstMeshOffset = 0x10;
    CHECK(_rpMeshHeaderForAllMeshes(offsetHeader, CountingCallback,
                                    nullptr) == offsetHeader);
    CHECK(g_callbackCount == 2);
    std::free(block);

    // Priorities and sorter.
    RpMaterial materialB{};
    materialB.color.a = 128;
    RwRaster raster6{};
    raster6.cFormat = 6;
    RwTexture texture6{};
    texture6.raster = &raster6;
    RpMaterial materialC{};
    materialC.color.a = 0xFF;
    materialC.texture = &texture6;
    RpMaterial materialD{};
    materialD.color.a = 10;
    materialD.texture = &texture6;
    RwRaster raster1{};
    raster1.cFormat = 1;
    RwTexture texture1{};
    texture1.raster = &raster1;
    RpMaterial materialE{};
    materialE.color.a = 0xFF;
    materialE.texture = &texture1;
    RpMaterial materialF{};
    materialF.color.a = 0;
    materialF.texture = &texture1;
    RpMesh mesh{};
    CHECK(GetMeshPriority(&mesh) == 0);
    mesh.material = &materialA;
    CHECK(GetMeshPriority(&mesh) == 2);
    mesh.material = &materialB;
    CHECK(GetMeshPriority(&mesh) == 4);
    mesh.material = &materialC;
    CHECK(GetMeshPriority(&mesh) == 0);
    mesh.material = &materialD;
    CHECK(GetMeshPriority(&mesh) == 4);
    mesh.material = &materialE;
    CHECK(GetMeshPriority(&mesh) == 5);
    mesh.material = &materialF;
    CHECK(GetMeshPriority(&mesh) == 6);
    RpMesh meshA{};
    meshA.material = &materialA;
    RpMesh meshE{};
    meshE.material = &materialE;
    CHECK(MeshSorter(&meshA, &meshE) == -3);
    CHECK(MeshSorter(&meshE, &meshA) == 3);
    RpMesh meshNull{};
    CHECK(MeshSorter(&meshNull, &meshA) == -2);
    CHECK(MeshSorter(&meshA, &meshNull) == 2);

    // Sizes for each object kind.
    uint8 object[0x20] = {};
    RpMeshHeader sized{};
    sized.numMeshes = 2;
    sized.totalIndicesInMesh = 10;
    object[0] = 7;
    CHECK(_rpMeshSize(&sized, object) == 12 + 16 + 40);
    object[0x13] = 1;
    CHECK(_rpMeshSize(&sized, object) == 12 + 16);
    object[0] = 8;
    CHECK(_rpMeshSize(&sized, object) == 12 + 16 + 20);
    object[0x13] = 0;
    CHECK(_rpMeshSize(&sized, object) == 12 + 16 + 40);
    object[0] = 9;
    object[0x13] = 1;
    CHECK(_rpMeshSize(&sized, object) == 12 + 16 + 40);

    // Write/read round trip, non-native geometry (type 7),
    // 300 indices to cross the 256 chunk boundary.
    RpMaterial* materials[2] = {&materialA, &materialB};
    RpMaterialList matList{materials, 2, 2};
    static uint16 indicesA[300];
    for (int i = 0; i < 300; ++i)
        indicesA[i] = static_cast<uint16>(i * 7);
    uint16 indicesB[3] = {9, 8, 7};
    auto* writeBlock = static_cast<char*>(std::calloc(
        1, sizeof(RpMeshHeader) + 2 * sizeof(RpMesh)));
    auto* writeHeader = reinterpret_cast<RpMeshHeader*>(writeBlock);
    writeHeader->flags = 5;
    writeHeader->numMeshes = 2;
    writeHeader->totalIndicesInMesh = 303;
    auto* writeMeshes = reinterpret_cast<RpMesh*>(writeHeader + 1);
    writeMeshes[0].indices = indicesA;
    writeMeshes[0].numIndices = 300;
    writeMeshes[0].material = &materialB;
    writeMeshes[1].indices = indicesB;
    writeMeshes[1].numIndices = 3;
    writeMeshes[1].material = &materialE; // not in list -> index 0
    object[0] = 7;
    object[0x13] = 0;
    ResetStream();
    CHECK(_rpMeshWrite(writeHeader, object, Stream(), &matList) ==
          Stream());
    CHECK(g_stream.length ==
          static_cast<size_t>(_rpMeshSize(writeHeader, object)));
    g_stream.pos = 0;
    RpMeshHeader* readHeader = _rpMeshRead(Stream(), object, &matList);
    CHECK(readHeader && readHeader->flags == 5 &&
          readHeader->numMeshes == 2 &&
          readHeader->totalIndicesInMesh == 303 &&
          readHeader->firstMeshOffset == 0 &&
          readHeader->indexBuffer == nullptr);
    CHECK(readHeader->serialNum == 2); // next was 2 after opens
    auto* readMeshes = reinterpret_cast<RpMesh*>(readHeader + 1);
    CHECK(readMeshes[0].material == &materialB &&
          readMeshes[0].numIndices == 300 &&
          readMeshes[0].indices[299] == indicesA[299]);
    CHECK(readMeshes[1].material == &materialA &&
          readMeshes[1].indices[0] == 9 &&
          readMeshes[1].indices[2] == 7);
    CHECK(_rpMeshDestroy(readHeader) == 1);
    std::free(writeBlock);

    // Write failure propagates as null.
    ResetStream();
    g_stream.failWriteInt32At = 1;
    CHECK(_rpMeshWrite(&sized, object, Stream(), &matList) ==
          nullptr);

    // Native world (type 8 + bit): raw indices on write;
    // sorted meshes + emu arrays on read.
    object[0] = 8;
    object[0x13] = 1;
    auto* nativeBlock = static_cast<char*>(std::calloc(
        1, sizeof(RpMeshHeader) + 2 * sizeof(RpMesh)));
    auto* nativeHeader = reinterpret_cast<RpMeshHeader*>(nativeBlock);
    nativeHeader->numMeshes = 2;
    nativeHeader->totalIndicesInMesh = 6;
    auto* nativeMeshes = reinterpret_cast<RpMesh*>(nativeHeader + 1);
    uint16 nativeA[3] = {1, 2, 3};
    uint16 nativeB[3] = {4, 5, 6};
    nativeMeshes[0].indices = nativeA;
    nativeMeshes[0].numIndices = 3;
    nativeMeshes[0].material = &materialA; // priority 2
    nativeMeshes[1].indices = nativeB;
    nativeMeshes[1].numIndices = 3;
    nativeMeshes[1].material = &materialC; // priority 0, not in list
    ResetStream();
    CHECK(_rpMeshWrite(nativeHeader, object, Stream(), &matList) ==
          Stream());
    CHECK(g_stream.length ==
          static_cast<size_t>(_rpMeshSize(nativeHeader, object)));
    g_stream.pos = 0;
    RpMeshHeader* nativeRead =
        _rpMeshRead(Stream(), object, &matList);
    CHECK(nativeRead && nativeRead->indexBuffer ==
                            reinterpret_cast<void*>(
                                static_cast<uintptr_t>(0xABC0)));
    auto* sortedMeshes = reinterpret_cast<RpMesh*>(nativeRead + 1);
    // Material index 0 (materialA, priority 2) for both after
    // the not-found clamp; order may stay, offsets are 0 and 3.
    CHECK(sortedMeshes[0].indices == nullptr &&
          sortedMeshes[1].indices == nullptr);
    CHECK(sortedMeshes[0].indexOffset + sortedMeshes[1].indexOffset ==
          3);
    CHECK(g_emuReset == 1 && g_emuIndices == 1 &&
          g_emuIndicesType == 0x1403 && g_emuIndicesCount == 6 &&
          g_emuIndicesFirst == 1 && g_emuStore == 1);
    _rpMeshHeaderDestroy(nativeRead);
    std::free(nativeBlock);

    // Type 7 with native bit: indices neither written nor read.
    object[0] = 7;
    object[0x13] = 1;
    ResetStream();
    int32 rawHeader[3] = {0, 2, 6};
    RwStreamWriteInt32(Stream(), rawHeader, sizeof(rawHeader));
    int32 rawPair[2] = {3, 1};
    RwStreamWriteInt32(Stream(), rawPair, sizeof(rawPair));
    RwStreamWriteInt32(Stream(), rawPair, sizeof(rawPair));
    g_stream.pos = 0;
    RpMeshHeader* skipped = _rpMeshRead(Stream(), object, &matList);
    CHECK(skipped && g_stream.pos == g_stream.length);
    auto* skippedMeshes = reinterpret_cast<RpMesh*>(skipped + 1);
    CHECK(skippedMeshes[0].indices == skippedMeshes[1].indices);
    CHECK(_rpMeshDestroy(skipped) == 1);

    // Close twice destroys the free list once; reopen works;
    // failed reopen returns null but stores the offset.
    CHECK(_rpMeshClose(&instance, 0x100, 0x38) == &instance);
    CHECK(g_freeListDestroy == 0);
    CHECK(_rpMeshClose(&instance, 0x100, 0x38) == &instance);
    CHECK(g_freeListDestroy == 1);
    g_freeListCreateOk = false;
    CHECK(_rpMeshOpen(&instance, 0x180, 0x38) == nullptr);
    g_freeListCreateOk = true;
    CHECK(_rpMeshOpen(&instance, 0x100, 0x38) == &instance);
    CHECK(_rpMeshClose(&instance, 0x100, 0x38) == &instance);
    CHECK(g_freeListDestroy == 2);
    CHECK(g_allocations.empty());

    std::printf("test_rw_mesh: all checks passed\n");
    return 0;
}
