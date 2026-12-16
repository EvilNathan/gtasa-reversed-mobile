// Host tests for RwMeshOp (bameshop.cpp, reversed, NOT
// device-verified). RwEngineInstance is already reversed
// elsewhere, so it gets a weak out-of-line stub at the front.
// Every other external is not reversed yet, so its recording
// stub below is strong. No libc/libm/std::/new/delete/
// vtable/typeinfo stubs.

#undef NDEBUG
#include "../source/game/Renderer/RwMeshOp.h"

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
RwModuleInfo meshModule = {0x100, 1};

static int g_errorSet = 0;
static RwError g_lastError = {0, 0};
void RwErrorSet(RwError* error) {
    ++g_errorSet;
    g_lastError = *error;
}
static int g_rwerror = 0;
int32 _rwerror(int32 code, ...) {
    ++g_rwerror;
    return code;
}
static int g_freeListCreate = 0;
static int g_freeListDestroy = 0;
RwFreeList* RwFreeListCreate(int32 entrySize, int32, int32) {
    ++g_freeListCreate;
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
static bool g_headerCreateOk = true;
RpMeshHeader* _rpMeshHeaderCreate(uint32 size) {
    if (!g_headerCreateOk)
        return nullptr;
    return static_cast<RpMeshHeader*>(std::malloc(size));
}
static int g_buildMeshDestroy = 0;
RwBool _rpBuildMeshDestroy(RpBuildMesh*) {
    ++g_buildMeshDestroy;
    return 1;
}
RpMeshHeader* _rpMeshHeaderForAllMeshes(RpMeshHeader* mesh,
                                        RpMeshCallBack callBack,
                                        void* data) {
    auto* meshEl = reinterpret_cast<RpMesh*>(mesh + 1);
    for (uint32 i = 0; i < mesh->numMeshes; i++)
        callBack(&meshEl[i], mesh, data);
    return mesh;
}

// ---- fake engine block ---------------------------------------
alignas(16) static unsigned char g_engine[0x400];

// The original frees interior pointers (outMesh->indices);
// only free exact allocation bases here.
static std::unordered_set<void*> g_allocations;
static void* FakeMalloc(uint64 size) {
    void* mem = std::malloc(size);
    g_allocations.insert(mem);
    return mem;
}
static void FakeFree(void* mem) {
    if (g_allocations.erase(mem))
        std::free(mem);
}
static void* FakeRealloc(void* mem, uint64 size) {
    g_allocations.erase(mem);
    void* result = std::realloc(mem, size);
    g_allocations.insert(result);
    return result;
}
static void* FakeFreeListAlloc(RwFreeList* list) {
    return std::calloc(1, list->entrySize);
}
static void FakeFreeListFree(RwFreeList*, void* entry) {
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
    // rpMeshGlobals at +0x100: nextSerialNum = 7.
    *reinterpret_cast<int16*>(g_engine + 0x100) = 7;
}

#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            return 1;                                                   \
        }                                                               \
    } while (0)

static RpBuildMesh MakeMesh(RpBuildMeshTriangle* tris, uint32 count) {
    RpBuildMesh mesh;
    mesh.triangleBufferSize = count;
    mesh.numTriangles = count;
    mesh.meshTriangles = tris;
    return mesh;
}

static void SetTri(RpBuildMeshTriangle& tri, uint16 a, uint16 b,
                   uint16 c, RpMaterial* material) {
    tri.vertIndex[0] = a;
    tri.vertIndex[1] = b;
    tri.vertIndex[2] = c;
    tri.material = material;
}

static RpMeshHeader* FakeMethod(RpBuildMesh*, void* data) {
    *static_cast<int*>(data) += 1;
    return reinterpret_cast<RpMeshHeader*>(static_cast<uintptr_t>(0x1234));
}
static RpMeshHeader* FailMethod(RpBuildMesh*, void*) {
    return nullptr;
}

int main() {
    SetupEngine();

    // Method registry: null resets to the default generator.
    RpTriStripMeshCallBack cb = nullptr;
    void* cbData = reinterpret_cast<void*>(static_cast<uintptr_t>(1));
    CHECK(RpMeshSetTriStripMethod(nullptr, cbData) == 1);
    CHECK(RpMeshGetTriStripMethod(&cb, &cbData) == 1);
    CHECK(cb == RpBuildMeshGenerateDefaultTriStrip);
    CHECK(cbData == nullptr);
    int methodCalls = 0;
    CHECK(RpMeshSetTriStripMethod(FakeMethod, &methodCalls) == 1);
    CHECK(RpMeshGetTriStripMethod(&cb, &cbData) == 1);
    CHECK(cb == FakeMethod && cbData == &methodCalls);
    CHECK(RpMeshGetTriStripMethod(nullptr, nullptr) == 1);

    // _rpMeshOptimise routing.
    CHECK(_rpMeshOptimise(nullptr, 1) == nullptr);
    RpBuildMeshTriangle quad[2];
    SetTri(quad[0], 0, 1, 2, nullptr);
    SetTri(quad[1], 2, 1, 3, nullptr);
    RpBuildMesh empty = MakeMesh(quad, 0);
    RpMeshHeader* nullHeader = _rpMeshOptimise(&empty, 1);
    CHECK(nullHeader != nullptr);
    CHECK(g_buildMeshDestroy == 1);
    RpBuildMesh mesh = MakeMesh(quad, 2);
    CHECK(_rpMeshOptimise(&mesh, 1) ==
          reinterpret_cast<RpMeshHeader*>(static_cast<uintptr_t>(0x1234)));
    CHECK(methodCalls == 1);
    CHECK(g_buildMeshDestroy == 2);
    RpMeshSetTriStripMethod(FailMethod, nullptr);
    CHECK(_rpMeshOptimise(&mesh, 1) == nullptr);
    CHECK(g_buildMeshDestroy == 2); // failure: not destroyed
    RpMeshSetTriStripMethod(nullptr, nullptr);

    // Trivial tristrip keeps the 0xCD fill quirk.
    RpMeshHeader* trivial =
        RpBuildMeshGenerateTrivialTriStrip(&mesh, nullptr);
    CHECK(trivial->flags == 1 && trivial->numMeshes == 2);
    CHECK(trivial->totalIndicesInMesh == 6);
    auto* trivialMeshes = reinterpret_cast<RpMesh*>(trivial + 1);
    CHECK(trivialMeshes[0].indexOffset == 0xCDCDCDCDu);
    CHECK(trivialMeshes[0].indices[0] == 0 &&
          trivialMeshes[0].indices[2] == 2);
    CHECK(trivialMeshes[1].indices[0] == 2 &&
          trivialMeshes[1].indices[2] == 3);
    std::free(trivial);

    // Default / preprocess / exhaustive generate a joined strip.
    RpMeshHeader* (*generators[])(RpBuildMesh*, void*) = {
        RpBuildMeshGenerateDefaultTriStrip,
        RpBuildMeshGenerateDefaultIgnoreWindingTriStrip,
        RpBuildMeshGeneratePreprocessTriStrip,
        RpBuildMeshGeneratePreprocessIgnoreWindingTriStrip,
        RpBuildMeshGenerateExhaustiveTriStrip,
        RpBuildMeshGenerateExhaustiveIgnoreWindingTriStrip,
    };
    for (auto* generate : generators) {
        RpMeshHeader* header = generate(&mesh, nullptr);
        CHECK(header != nullptr);
        CHECK(header->flags == 1 && header->numMeshes == 1);
        auto* meshEl = reinterpret_cast<RpMesh*>(header + 1);
        CHECK(meshEl->numIndices >= 4);
        CHECK(header->totalIndicesInMesh == meshEl->numIndices);
        bool seen[4] = {};
        for (uint32 i = 0; i < meshEl->numIndices; i++)
            if (meshEl->indices[i] < 4)
                seen[meshEl->indices[i]] = true;
        CHECK(seen[0] && seen[1] && seen[2] && seen[3]);
        std::free(header);
    }
    CHECK(g_freeListCreate > 0 && g_freeListDestroy > 0);

    // Tri-list generate splits by material and sorts.
    RpMaterial matA{};
    RpMaterial matB{};
    matA.color.a = 0xFF;
    matB.color.a = 0xFF;
    RpBuildMeshTriangle twoMats[2];
    SetTri(twoMats[0], 0, 1, 2, &matA);
    SetTri(twoMats[1], 3, 4, 5, &matB);
    RpBuildMesh mesh2 = MakeMesh(twoMats, 2);
    RpMeshHeader* triList = _rpTriListMeshGenerate(&mesh2, nullptr);
    CHECK(triList->flags == 0 && triList->numMeshes == 2);
    CHECK(triList->totalIndicesInMesh == 6);
    CHECK(triList->serialNum >= 7); // nextSerialNum post-increment
    std::free(triList);
    // Optimise with flags&1 == 0 routes to the tri-list path.
    RpMeshHeader* optimised = _rpMeshOptimise(&mesh2, 0);
    CHECK(optimised != nullptr && optimised->flags == 0);
    std::free(optimised);

    // GenerateTriStrip with Quick and Tunnel callbacks.
    RpTriStripData quickData{0, 0, RpTriStripMeshQuick, nullptr};
    RpMeshHeader* quick =
        RpBuildMeshGenerateTriStrip(&mesh, &quickData);
    CHECK(quick->flags == 1 && quick->numMeshes == 1);
    auto* quickMesh = reinterpret_cast<RpMesh*>(quick + 1);
    CHECK(quickMesh->numIndices >= 3);
    std::free(quick);

    RpTriStripTunnelData tunnelData{1.0f, 4, RpTriStripDefaultCost,
                                    nullptr};
    RpTriStripData tunnelStrip{1, 0, RpTriStripMeshTunnel,
                               &tunnelData};
    // Tunnel needs strips first: run Quick, then Tunnel.
    auto chain = [](RpTriStripMesh* m, void* d) {
        RpTriStripMeshQuick(m, nullptr);
        return RpTriStripMeshTunnel(m, d);
    };
    tunnelStrip.stripCB = chain;
    RpMeshHeader* tunnel =
        RpBuildMeshGenerateTriStrip(&mesh, &tunnelStrip);
    CHECK(tunnel->flags == 1 && tunnel->numMeshes == 1);
    std::free(tunnel);
    // lengthLimit 0 is a no-op returning the mesh.
    RpTriStripTunnelData zeroLimit{1.0f, 0, RpTriStripDefaultCost,
                                   nullptr};
    CHECK(RpTriStripMeshTunnel(nullptr, &zeroLimit) == nullptr);

    // FollowStrip / DefaultCost on hand-built polygons.
    RpTriStripPolygon polyA{};
    RpTriStripPolygon polyB{};
    RpTriStripEdge edge{};
    polyA.numEdges = 1;
    polyA.edges[0] = &edge;
    polyA.vertIndex[0] = 0;
    polyA.vertIndex[1] = 1;
    polyA.vertIndex[2] = 2;
    polyB.numEdges = 1;
    polyB.edges[0] = &edge;
    edge.poly1 = &polyA;
    edge.poly2 = &polyB;
    edge.strip = 0;
    CHECK(RpTriStripPolygonFollowStrip(&polyA, nullptr) == nullptr);
    edge.strip = 1;
    CHECK(RpTriStripPolygonFollowStrip(&polyA, nullptr) == &polyB);
    CHECK(RpTriStripPolygonFollowStrip(&polyA, &polyB) == nullptr);
    CHECK(RpTriStripDefaultCost(&polyA, 42, nullptr) == 40000);
    CHECK(polyA.testFrame == 42 && polyB.testFrame == 42);

    std::printf("test_rw_mesh_op: all checks passed\n");
    return 0;
}
