// Host tests for RpSector (basector.cpp, reversed, NOT
// device-verified). Symbols already reversed elsewhere
// (RwEngineInstance from RwTexture.cpp,
// _rpMeshHeaderForAllMeshes from RwMesh.cpp) get weak
// out-of-line stubs at the front so the strong definitions
// win when linked together. Every other external is not
// reversed yet, so its recording stub below is strong. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs.

#undef NDEBUG
#include "../source/game/Renderer/RpSector.h"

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

// ---- weak stubs (already reversed elsewhere) ----------------
alignas(16) static unsigned char g_engine[0x400];
__attribute__((weak)) void* stub_RwEngineInstance
    asm("RwEngineInstance") = g_engine;

static int g_meshCalls;
static RpMeshHeader* g_meshHeader;
static void* g_meshCallBack;
static void* g_meshData;
static RpMeshHeader* g_meshResult;
__attribute__((weak)) RpMeshHeader* _rpMeshHeaderForAllMeshes(
    RpMeshHeader* meshHeader,
    RpMesh* (*callBack)(RpMesh*, RpMeshHeader*, void*),
    void* data) {
    g_meshCalls++;
    g_meshHeader = meshHeader;
    g_meshCallBack = reinterpret_cast<void*>(callBack);
    g_meshData = data;
    return g_meshResult;
}

// ---- strong recording stubs (not yet reversed) --------------
static const RwPluginRegistry* g_registry;
static int32 g_regSize, g_regReturn = 0xE8;
static uint32 g_regPluginID;
static void *g_regCtor, *g_regDtor, *g_regCopy, *g_regRead,
    *g_regWrite, *g_regGetSize, *g_regAlways, *g_regRights;
static int g_addPluginCalls, g_addStreamCalls, g_alwaysCalls,
    g_rightsCalls, g_offsetCalls;

int32 _rwPluginRegistryAddPlugin(
    RwPluginRegistry* registry, int32 size, uint32 pluginID,
    void* (*constructCB)(void*, int32, int32),
    void* (*destructCB)(void*, int32, int32),
    void* (*copyCB)(void*, const void*, int32, int32)) {
    g_addPluginCalls++;
    g_registry = registry;
    g_regSize = size;
    g_regPluginID = pluginID;
    g_regCtor = reinterpret_cast<void*>(constructCB);
    g_regDtor = reinterpret_cast<void*>(destructCB);
    g_regCopy = reinterpret_cast<void*>(copyCB);
    return g_regReturn;
}
int32 _rwPluginRegistryAddPluginStream(
    RwPluginRegistry* registry, uint32 pluginID,
    RwStream* (*readCB)(RwStream*, int32, void*, int32, int32),
    RwStream* (*writeCB)(RwStream*, int32, const void*, int32,
                         int32),
    int32 (*getSizeCB)(const void*, int32, int32)) {
    g_addStreamCalls++;
    g_registry = registry;
    g_regPluginID = pluginID;
    g_regRead = reinterpret_cast<void*>(readCB);
    g_regWrite = reinterpret_cast<void*>(writeCB);
    g_regGetSize = reinterpret_cast<void*>(getSizeCB);
    return g_regReturn;
}
int32 _rwPluginRegistryAddPlgnStrmlwysCB(
    RwPluginRegistry* registry, uint32 pluginID,
    int32 (*alwaysCB)(void*, int32, int32)) {
    g_alwaysCalls++;
    g_registry = registry;
    g_regPluginID = pluginID;
    g_regAlways = reinterpret_cast<void*>(alwaysCB);
    return g_regReturn;
}
int32 _rwPluginRegistryAddPlgnStrmRightsCB(
    RwPluginRegistry* registry, uint32 pluginID,
    int32 (*rightsCB)(void*, int32, int32, uint32)) {
    g_rightsCalls++;
    g_registry = registry;
    g_regPluginID = pluginID;
    g_regRights = reinterpret_cast<void*>(rightsCB);
    return g_regReturn;
}
int32 _rwPluginRegistryGetPluginOffset(
    const RwPluginRegistry* registry, uint32 pluginID) {
    g_offsetCalls++;
    g_registry = registry;
    g_regPluginID = pluginID;
    return g_regReturn;
}

// ---- fakes ---------------------------------------------------
static RpWorldSector* g_renderArg;
static RpWorldSector* g_renderResult;
static RpWorldSector* FakeRender(RpWorldSector* sector) {
    g_renderArg = sector;
    return g_renderResult;
}
static void* FakeCtor(void* p, int32, int32) { return p; }
static void* FakeDtor(void* p, int32, int32) { return p; }
static void* FakeCopy(void* p, const void*, int32, int32) {
    return p;
}
static RwStream* FakeRead(RwStream* s, int32, void*, int32,
                          int32) {
    return s;
}
static RwStream* FakeWrite(RwStream* s, int32, const void*,
                           int32, int32) {
    return s;
}
static int32 FakeGetSize(const void*, int32, int32) { return 0; }
static int32 FakeAlways(void*, int32, int32) { return 1; }
static int32 FakeRights(void*, int32, int32, uint32) { return 1; }
static RpMesh* FakeMeshCB(RpMesh* m, RpMeshHeader*, void*) {
    return m;
}

int main() {
    // Open/Close return the instance unchanged; offset/size
    // ignored (quirk), count itself is not observable.
    int instance = 0;
    CHECK(_rpSectorOpen(&instance, 0x1234, 0x40) == &instance);
    CHECK(_rpSectorOpen(nullptr, 0, 0) == nullptr);
    CHECK(_rpSectorClose(&instance, 0x1234, 0x40) == &instance);
    CHECK(_rpSectorClose(nullptr, -1, -1) == nullptr);

    RpWorldSector sector;
    std::memset(&sector, 0, sizeof(sector));
    sector.numVertices = 0xFFFF;
    sector.numPolygons = 7;
    CHECK(RpWorldSectorGetNumVertices(&sector) == 0xFFFF);
    CHECK(RpWorldSectorGetNumPolygons(&sector) == 7);
    sector.numVertices = 0;
    sector.numPolygons = 0xFFFF;
    CHECK(RpWorldSectorGetNumVertices(&sector) == 0);
    CHECK(RpWorldSectorGetNumPolygons(&sector) == 0xFFFF);

    // Render tail-calls currentWorld->renderCallBack.
    RpWorld world;
    std::memset(&world, 0, sizeof(world));
    world.renderCallBack =
        reinterpret_cast<void*>(&FakeRender);
    *reinterpret_cast<RpWorld**>(g_engine + 0x08) = &world;
    g_renderResult = &sector;
    CHECK(RpWorldSectorRender(&sector) == &sector);
    CHECK(g_renderArg == &sector);
    g_renderResult = nullptr; // null result propagates
    CHECK(RpWorldSectorRender(&sector) == nullptr);

    // ForAllMeshes: null mesh short-circuits (quirk).
    int data = 0;
    sector.mesh = nullptr;
    g_meshCalls = 0;
    CHECK(RpWorldSectorForAllMeshes(&sector, &FakeMeshCB,
                                    &data) == nullptr);
    CHECK(g_meshCalls == 0);
    // Non-null mesh: args forwarded, result collapses to
    // sector-or-nullptr (quirk).
    alignas(8) unsigned char meshStorage[0x18] = {};
    sector.mesh =
        reinterpret_cast<RpMeshHeader*>(meshStorage);
    g_meshResult = sector.mesh;
    CHECK(RpWorldSectorForAllMeshes(&sector, &FakeMeshCB,
                                    &data) == &sector);
    CHECK(g_meshCalls == 1);
    CHECK(g_meshHeader == sector.mesh);
    CHECK(g_meshCallBack ==
          reinterpret_cast<void*>(&FakeMeshCB));
    CHECK(g_meshData == &data);
    g_meshResult = nullptr;
    CHECK(RpWorldSectorForAllMeshes(&sector, &FakeMeshCB,
                                    &data) == nullptr);
    CHECK(g_meshCalls == 2);

    // sectorTKList initial state {0xE8, 0xE8}, rest zero.
    const int32* tkWords =
        reinterpret_cast<const int32*>(&sectorTKList);
    CHECK(tkWords[0] == 0xE8);
    CHECK(tkWords[1] == 0xE8);
    CHECK(tkWords[2] == 0);
    CHECK(tkWords[3] == 0);

    // Plugin wrappers forward to &sectorTKList verbatim.
    g_regReturn = 0xF0;
    CHECK(RpWorldSectorRegisterPlugin(0x10, 0x50E, &FakeCtor,
                                      &FakeDtor,
                                      &FakeCopy) == 0xF0);
    CHECK(g_addPluginCalls == 1);
    CHECK(g_registry == &sectorTKList);
    CHECK(g_regSize == 0x10);
    CHECK(g_regPluginID == 0x50E);
    CHECK(g_regCtor == reinterpret_cast<void*>(&FakeCtor));
    CHECK(g_regDtor == reinterpret_cast<void*>(&FakeDtor));
    CHECK(g_regCopy == reinterpret_cast<void*>(&FakeCopy));

    CHECK(RpWorldSectorRegisterPluginStream(
              0x50E, &FakeRead, &FakeWrite, &FakeGetSize) ==
          0xF0);
    CHECK(g_addStreamCalls == 1);
    CHECK(g_registry == &sectorTKList);
    CHECK(g_regPluginID == 0x50E);
    CHECK(g_regRead == reinterpret_cast<void*>(&FakeRead));
    CHECK(g_regWrite == reinterpret_cast<void*>(&FakeWrite));
    CHECK(g_regGetSize ==
          reinterpret_cast<void*>(&FakeGetSize));

    CHECK(RpWorldSectorSetStreamAlwaysCallBack(0x123,
                                               &FakeAlways) ==
          0xF0);
    CHECK(g_alwaysCalls == 1);
    CHECK(g_registry == &sectorTKList);
    CHECK(g_regPluginID == 0x123);
    CHECK(g_regAlways == reinterpret_cast<void*>(&FakeAlways));

    CHECK(RpWorldSectorSetStreamRightsCallBack(0x124,
                                               &FakeRights) ==
          0xF0);
    CHECK(g_rightsCalls == 1);
    CHECK(g_registry == &sectorTKList);
    CHECK(g_regPluginID == 0x124);
    CHECK(g_regRights == reinterpret_cast<void*>(&FakeRights));

    g_regReturn = -1;
    CHECK(RpWorldSectorGetPluginOffset(0x125) == -1);
    CHECK(g_offsetCalls == 1);
    CHECK(g_registry == &sectorTKList);
    CHECK(g_regPluginID == 0x125);

    // ValidatePlugins always 1, even nullptr (quirk).
    CHECK(RpWorldSectorValidatePlugins(&sector) == 1);
    CHECK(RpWorldSectorValidatePlugins(nullptr) == 1);

    if (failures) {
        std::printf("%d failures\n", failures);
        return 1;
    }
    std::printf("all RpSector tests passed\n");
    return 0;
}
