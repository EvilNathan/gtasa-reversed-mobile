// Host tests for RwWorld (baworld.cpp, reversed, NOT
// device-verified). Symbols already reversed elsewhere
// (RwEngineInstance, RwCameraForAllSectorsInFrustum,
// _rpTieDestroy, _rpLightTieDestroy,
// _rpWorldObjRegisterExtensions from RwWorldObj.cpp) get weak
// out-of-line stubs at the front so the strong definitions
// win when linked together. Every other external is not
// reversed yet, so its recording stub below is strong.
// No libc/libm/std::/new/delete/vtable/typeinfo stubs.

#undef NDEBUG
#include "../source/game/Renderer/RwWorld.h"

#include <cassert>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

// ---- weak stubs (already reversed elsewhere) ----------------
__attribute__((weak)) void* stub_RwEngineInstance
    asm("RwEngineInstance") = nullptr;

static int g_tieDestroy = 0;
static int g_lightTieDestroy = 0;
static bool g_worldObjExtOk = true;
static void* g_frustumData = nullptr;
static RpWorldSectorCallBack g_frustumCb = nullptr;
static RwCamera* g_frustumCamera = nullptr;

__attribute__((weak)) RwBool _rpTieDestroy(RpTie*) {
    ++g_tieDestroy;
    return 1;
}
__attribute__((weak)) RwBool _rpLightTieDestroy(RpLightTie*) {
    ++g_lightTieDestroy;
    return 1;
}
__attribute__((weak)) RwBool _rpWorldObjRegisterExtensions() {
    return g_worldObjExtOk;
}
__attribute__((weak)) RwCamera* RwCameraForAllSectorsInFrustum(
    RwCamera* camera, RpWorldSectorCallBack callBack, void* data) {
    g_frustumCamera = camera;
    g_frustumCb = callBack;
    g_frustumData = data;
    return camera;
}

// ---- strong recording stubs (not yet reversed) --------------
using PluginCtor = void* (*)(void*, int32, int32);
using PluginDtor = void* (*)(void*, int32, int32);
using PluginCopy = void* (*)(void*, const void*, int32, int32);
using PluginStreamRead = RwStream* (*)(RwStream*, int32, void*,
                                       int32, int32);
using PluginStreamWrite = RwStream* (*)(RwStream*, int32,
                                        const void*, int32, int32);
using PluginStreamSize = int32 (*)(const void*, int32, int32);
alignas(8) unsigned char stub_sectorTKList[0x20]
    asm("sectorTKList") = {0xE8, 0, 0, 0, 0xE8, 0, 0, 0};
int32 stub_rxPipelineGlobalsOffset
    asm("_rxPipelineGlobalsOffset") = 0x180;

static int g_pipelineExecute = 0;
static RxPipeline* g_lastPipeline = nullptr;
static bool g_pipelineOk = true;
RwBool RxPipelineExecute(RxPipeline* pipeline, void*, int32) {
    ++g_pipelineExecute;
    g_lastPipeline = pipeline;
    return g_pipelineOk;
}
RwBBox* RwBBoxInitialize(RwBBox* bbox, const RwV3d* point) {
    bbox->sup = *point;
    bbox->inf = *point;
    return bbox;
}
RwBBox* RwBBoxAddPoint(RwBBox* bbox, const RwV3d* point) {
    float* sup = &bbox->sup.x;
    float* inf = &bbox->inf.x;
    const float* p = &point->x;
    for (int i = 0; i < 3; ++i) {
        if (p[i] > sup[i]) sup[i] = p[i];
        if (p[i] < inf[i]) inf[i] = p[i];
    }
    return bbox;
}
static int g_meshDestroy = 0;
RwBool _rpMeshDestroy(RpMeshHeader*) {
    ++g_meshDestroy;
    return 1;
}
static bool g_buildMeshOk = true;
static bool g_optimiseOk = true;
static std::vector<int32> g_triangles;
static RpMaterial* g_triMaterial = nullptr;
static uint32 g_optimiseFlags = 99;
RpBuildMesh* _rpBuildMeshCreate(uint32) {
    return g_buildMeshOk
               ? reinterpret_cast<RpBuildMesh*>(0xB0)
               : nullptr;
}
void _rpBuildMeshAddTriangle(RpBuildMesh*, RpMaterial* material,
                             int32 a, int32 b, int32 c) {
    g_triMaterial = material;
    g_triangles = {a, b, c};
}
RpMeshHeader* _rpMeshOptimise(RpBuildMesh*, uint32 flags) {
    g_optimiseFlags = flags;
    return g_optimiseOk
               ? reinterpret_cast<RpMeshHeader*>(0xC0)
               : nullptr;
}
static int g_buildMeshDestroy = 0;
void _rpBuildMeshDestroy(RpBuildMesh*) { ++g_buildMeshDestroy; }
static bool g_sectorRenderOk = true;
static int g_sectorRender = 0;
RpWorldSector* RpWorldSectorRender(RpWorldSector* sector) {
    ++g_sectorRender;
    return g_sectorRenderOk ? sector : nullptr;
}
static RwSphere g_sphere{};
RwSphere* RpAtomicGetWorldBoundingSphere(RpAtomic*) {
    return &g_sphere;
}
static bool g_frustumTestOk = true;
RwBool RwCameraFrustumTestSphere(const RwCamera*,
                                 const RwSphere*) {
    return g_frustumTestOk;
}
static int g_matListInit = 0;
static int g_matListDeinit = 0;
void _rpMaterialListInitialize(RpMaterialList* list) {
    ++g_matListInit;
    list->materials = nullptr;
    list->numMaterials = 0;
    list->space = 0;
}
void _rpMaterialListDeinitialize(RpMaterialList*) {
    ++g_matListDeinit;
}
static std::vector<void*> g_pluginInit;
static std::vector<void*> g_pluginDeinit;
void* _rwPluginRegistryInitObject(const RwPluginRegistry*,
                                  void* object) {
    g_pluginInit.push_back(object);
    return object;
}
void* _rwPluginRegistryDeInitObject(const RwPluginRegistry*,
                                    void* object) {
    g_pluginDeinit.push_back(object);
    return object;
}
static int g_registryCalls = 0;
int32 _rwPluginRegistryAddPlugin(RwPluginRegistry*, int32,
                                 uint32 pluginID, PluginCtor,
                                 PluginDtor, PluginCopy) {
    ++g_registryCalls;
    return (int32)pluginID;
}
int32 _rwPluginRegistryAddPluginStream(RwPluginRegistry*,
                                       uint32 pluginID,
                                       PluginStreamRead,
                                       PluginStreamWrite,
                                       PluginStreamSize) {
    ++g_registryCalls;
    return (int32)pluginID;
}
int32 _rwPluginRegistryAddPlgnStrmlwysCB(
    RwPluginRegistry*, uint32 pluginID,
    int32 (*)(void*, int32, int32)) {
    ++g_registryCalls;
    return (int32)pluginID;
}
int32 _rwPluginRegistryAddPlgnStrmRightsCB(
    RwPluginRegistry*, uint32 pluginID,
    int32 (*)(void*, int32, int32, uint32)) {
    ++g_registryCalls;
    return (int32)pluginID;
}
int32 _rwPluginRegistryGetPluginOffset(const RwPluginRegistry*,
                                       uint32 pluginID) {
    ++g_registryCalls;
    return (int32)pluginID;
}
static int g_freeResEntry = 0;
RwBool RwResourcesFreeResEntry(RwResEntry*) {
    ++g_freeResEntry;
    return 1;
}
static int32 g_rwerrorCode = 0;
static int32 g_rwerrorArg = 0;
int32 _rwerror(int32 code, ...) {
    va_list args;
    va_start(args, code);
    g_rwerrorArg = va_arg(args, int32);
    va_end(args);
    g_rwerrorCode = code;
    return code + 1;
}
static RwError g_lastError{};
void RwErrorSet(RwError* error) { g_lastError = *error; }

using PluginCtorT = void* (*)(void*, int32, int32);
struct EngineReg {
    int32 size;
    uint32 id;
    PluginCtorT ctor;
    PluginCtorT dtor;
};
static std::vector<EngineReg> g_engineRegs;
static bool g_engineRegFail = false;
int32 RwEngineRegisterPlugin(int32 size, uint32 id,
                             PluginCtorT ctor, PluginCtorT dtor) {
    g_engineRegs.push_back({size, id, ctor, dtor});
    return g_engineRegFail ? -1 : (int32)id;
}
static bool g_clumpExtOk = true;
static bool g_deviceAttachOk = true;
RwBool _rpClumpRegisterExtensions() { return g_clumpExtOk; }
RwBool _rxWorldDevicePluginAttach() { return g_deviceAttachOk; }
static bool g_pipelineOpenOk = true;
static int g_pipelineClose = 0;
RwBool _rpWorldPipelineOpen() { return g_pipelineOpenOk; }
void _rpWorldPipelineClose() { ++g_pipelineClose; }
static RwFreeList g_fakeFreeList{};
static bool g_freeListCreateOk = true;
static int g_freeListDestroy = 0;
RwFreeList* RwFreeListCreateAndPreallocateSpace(int32, int32,
                                                int32, int32,
                                                RwFreeList*) {
    return g_freeListCreateOk ? &g_fakeFreeList : nullptr;
}
RwBool RwFreeListDestroy(RwFreeList*) {
    ++g_freeListDestroy;
    return 1;
}
#define OPEN_CLOSE(name)                                       \
    void* name(void* instance, int32, int32) {                 \
        return instance;                                       \
    }
OPEN_CLOSE(_rpMaterialOpen)
OPEN_CLOSE(_rpMaterialClose)
OPEN_CLOSE(_rpMeshOpen)
OPEN_CLOSE(_rpMeshClose)
OPEN_CLOSE(_rpGeometryOpen)
OPEN_CLOSE(_rpGeometryClose)
OPEN_CLOSE(_rpClumpOpen)
OPEN_CLOSE(_rpClumpClose)
OPEN_CLOSE(_rpLightOpen)
OPEN_CLOSE(_rpLightClose)
OPEN_CLOSE(_rpSectorOpen)
OPEN_CLOSE(_rpSectorClose)
OPEN_CLOSE(_rpBinaryWorldOpen)
OPEN_CLOSE(_rpBinaryWorldClose)
#undef OPEN_CLOSE

// ---- fake engine ---------------------------------------------
alignas(16) static unsigned char g_engine[0x300];
template <typename T>
static T& EngineAt(int32 offset) {
    return *reinterpret_cast<T*>(g_engine + offset);
}
static bool g_mallocFail = false;
static int g_mallocCalls = 0;
static int g_mallocFailAt = -1;
static std::vector<void*> g_freed;
static void* FakeMalloc(int32 size) {
    ++g_mallocCalls;
    if (g_mallocFail || g_mallocCalls == g_mallocFailAt)
        return nullptr;
    return std::calloc(1, (size_t)size);
}
static void FakeFree(void* ptr) {
    g_freed.push_back(ptr);
    std::free(ptr);
}
static bool g_entryAllocFail = false;
static void* FakeFreeListAlloc(RwFreeList*) {
    if (g_entryAllocFail)
        return nullptr;
    return std::calloc(1, sizeof(RpWorldListEntry));
}
static void FakeFreeListFree(RwFreeList*, void* ptr) {
    std::free(ptr);
}
static PluginCtorT g_worldOpen = nullptr;
static PluginCtorT g_worldClose = nullptr;

static void SetupEngine() {
    std::memset(g_engine, 0, sizeof(g_engine));
    RwEngineInstance = g_engine;
    EngineAt<void* (*)(int32)>(0x248) = FakeMalloc;
    EngineAt<void (*)(void*)>(0x250) = FakeFree;
    EngineAt<void* (*)(RwFreeList*)>(0x268) = FakeFreeListAlloc;
    EngineAt<void (*)(RwFreeList*, void*)>(0x270) =
        FakeFreeListFree;
    EngineAt<uint16>(0x10) = 7; // renderFrame
    // PluginAttach captures WorldOpen/WorldClose (id 0x507).
    g_engineRegs.clear();
    assert(RpWorldPluginAttach() == 1);
    assert(g_engineRegs.size() == 8);
    for (const EngineReg& reg : g_engineRegs) {
        if (reg.id == 0x507) {
            g_worldOpen = reg.ctor;
            g_worldClose = reg.dtor;
        }
    }
    assert(g_worldOpen && g_worldClose);
    assert(g_worldOpen(g_engine, 0x100, 0x18) == g_engine);
}

static void InitList(RwLinkList& list) {
    list.link.next = &list.link;
    list.link.prev = &list.link;
}
static void PushBack(RwLinkList& list, RwLLLink& link) {
    link.next = &list.link;
    link.prev = list.link.prev;
    list.link.prev->next = &link;
    list.link.prev = &link;
}
static RpWorldSector* MakeSector() {
    auto* sector = (RpWorldSector*)std::calloc(
        1, sizeof(RpWorldSector));
    sector->type = -1;
    InitList(sector->collAtomicsInWorldSector);
    InitList(sector->noCollAtomicsInWorldSector);
    InitList(sector->lightsInWorldSector);
    return sector;
}
static RpWorld* MakeWorld(RpSector* root) {
    auto* world = (RpWorld*)std::calloc(1, sizeof(RpWorld));
    world->rootSector = root;
    InitList(world->clumpList);
    InitList(world->lightList);
    InitList(world->directionalLightList);
    return world;
}
static RpPlaneSector* MakePlane(int32 type, RpSector* left,
                                RpSector* right) {
    auto* plane =
        (RpPlaneSector*)std::calloc(1, sizeof(RpPlaneSector));
    plane->type = type;
    plane->leftSubTree = left;
    plane->rightSubTree = right;
    return plane;
}

int main() {
    SetupEngine();

    // PluginAttach registration table + failure paths.
    const int32 sizes[8] = {0x8, 0x38, 0x8, 0x10,
                            0x8, 0,    0x18, 0};
    const uint32 ids[8] = {0x501, 0x502, 0x503, 0x504,
                           0x505, 0x50A, 0x507, 0x50B};
    for (int i = 0; i < 8; ++i) {
        assert(g_engineRegs[i].size == sizes[i]);
        assert(g_engineRegs[i].id == ids[i]);
    }
    g_engineRegFail = true;
    assert(RpWorldPluginAttach() == 0);
    g_engineRegFail = false;
    g_worldObjExtOk = false;
    assert(RpWorldPluginAttach() == 0);
    g_worldObjExtOk = true;
    g_clumpExtOk = false;
    assert(RpWorldPluginAttach() == 0);
    g_clumpExtOk = true;
    g_deviceAttachOk = false;
    assert(RpWorldPluginAttach() == 0);
    g_deviceAttachOk = true;
    g_engineRegs.clear();

    // WorldOpen/Close failure paths.
    g_pipelineOpenOk = false;
    assert(g_worldOpen(g_engine, 0x100, 0x18) == nullptr);
    g_pipelineOpenOk = true;
    g_freeListCreateOk = false;
    assert(g_worldOpen(g_engine, 0x100, 0x18) == nullptr);
    g_freeListCreateOk = true;
    assert(g_worldOpen(g_engine, 0x100, 0x18) == g_engine);
    int closeBefore = g_pipelineClose;
    assert(g_worldClose(g_engine, 0x100, 0x18) == g_engine);
    assert(g_pipelineClose == closeBefore + 1);
    assert(g_worldOpen(g_engine, 0x100, 0x18) == g_engine);

    // Default render callback: pipeline fallback chain.
    RpWorldSector* sector = MakeSector();
    assert(_rpSectorDefaultRenderCallBack(sector) == sector);
    assert(g_pipelineExecute == 0); // no polygons
    sector->numPolygons = 3;
    auto* worldPipe = reinterpret_cast<RxPipeline*>(0x11);
    auto* sectorPipe = reinterpret_cast<RxPipeline*>(0x22);
    auto* defaultPipe = reinterpret_cast<RxPipeline*>(0x33);
    RpWorld* current = MakeWorld(nullptr);
    current->pipeline = worldPipe;
    EngineAt<RpWorld*>(0x8) = current;
    EngineAt<RxPipeline*>(0x180 + 0x58) = defaultPipe;
    assert(_rpSectorDefaultRenderCallBack(sector) == sector);
    assert(g_lastPipeline == worldPipe);
    current->pipeline = nullptr;
    assert(_rpSectorDefaultRenderCallBack(sector) == sector);
    assert(g_lastPipeline == defaultPipe);
    sector->pipeline = sectorPipe;
    assert(_rpSectorDefaultRenderCallBack(sector) == sector);
    assert(g_lastPipeline == sectorPipe);
    g_pipelineOk = false;
    assert(_rpSectorDefaultRenderCallBack(sector) == nullptr);
    g_pipelineOk = true;

    // Global lights: early stop still returns 1 (quirk).
    RpLight lights[3]{};
    for (RpLight& light : lights)
        PushBack(current->directionalLightList, light.inWorld);
    int seen = 0;
    auto countLight = [](RpLight*, void* data) -> RpLight* {
        int& n = *static_cast<int*>(data);
        ++n;
        return n < 2 ? reinterpret_cast<RpLight*>(1) : nullptr;
    };
    assert(_rpWorldForAllGlobalLights(countLight, &seen) == 1);
    assert(seen == 2);

    // Local lights: null tie light skipped.
    RpLightTie ties[3]{};
    ties[0].light = &lights[0];
    ties[1].light = nullptr;
    ties[2].light = &lights[1];
    for (RpLightTie& tie : ties)
        PushBack(sector->lightsInWorldSector, tie.lightInWorldSector);
    seen = 0;
    auto allLights = [](RpLight* light, void* data) -> RpLight* {
        ++*static_cast<int*>(data);
        return light;
    };
    assert(_rpWorldSectorForAllLocalLights(sector, allLights,
                                           &seen) == sector);
    assert(seen == 2);

    // BSP tree: plane(x) { left, plane(y) { mid, right } }.
    RpWorldSector* left = MakeSector();
    RpWorldSector* mid = MakeSector();
    RpWorldSector* right = MakeSector();
    left->tightBoundingBox = {{1, 2, 3}, {-1, -2, -3}};
    mid->tightBoundingBox = {{5, 1, 1}, {0, -9, 0}};
    right->tightBoundingBox = {{2, 8, 2}, {-4, 0, -1}};
    RpPlaneSector* inner = MakePlane(
        4, (RpSector*)mid, (RpSector*)right);
    inner->leftValue = 10.0f;
    inner->rightValue = -10.0f;
    RpPlaneSector* root = MakePlane(0, (RpSector*)left,
                                    (RpSector*)inner);
    root->leftValue = 100.0f;
    root->rightValue = -100.0f;
    RpWorld* world = MakeWorld((RpSector*)root);
    world->boundingBox = {{1000, 1000, 1000},
                          {-1000, -1000, -1000}};

    RwBBox bbox{};
    assert(_rpWorldFindBBox(world, &bbox) == 1);
    assert(bbox.sup.x == 5 && bbox.sup.y == 8 &&
           bbox.sup.z == 3);
    assert(bbox.inf.x == -4 && bbox.inf.y == -9 &&
           bbox.inf.z == -3);

    assert(_rpWorldSetupSectorBoundingBoxes(world) == world);
    assert(left->boundingBox.sup.x == 100.0f);
    assert(left->boundingBox.inf.x == -1000.0f);
    assert(mid->boundingBox.inf.x == -100.0f);
    assert(mid->boundingBox.sup.y == 10.0f);
    assert(right->boundingBox.inf.y == -10.0f);
    assert(right->boundingBox.sup.x == 1000.0f);

    // ForAllWorldSectors order + early stop.
    std::vector<RpWorldSector*> order;
    auto collect = [](RpWorldSector* s, void* data)
        -> RpWorldSector* {
        static_cast<std::vector<RpWorldSector*>*>(data)
            ->push_back(s);
        return s;
    };
    assert(RpWorldForAllWorldSectors(world, collect, &order) ==
           world);
    assert((order ==
            std::vector<RpWorldSector*>{left, mid, right}));
    order.clear();
    auto stopFirst = [](RpWorldSector* s, void* data)
        -> RpWorldSector* {
        static_cast<std::vector<RpWorldSector*>*>(data)
            ->push_back(s);
        return nullptr;
    };
    RpWorldForAllWorldSectors(world, stopFirst, &order);
    assert(order.size() == 1);

    // Register / GetWorld (tree) / unregister.
    _rpWorldRegisterWorld(world, sizeof(RpWorld));
    assert(RpWorldSectorGetWorld(mid) == world);
    RpWorldSector* stray = MakeSector();
    assert(RpWorldSectorGetWorld(stray) == nullptr);
    _rpWorldUnregisterWorld(world);
    assert(RpWorldSectorGetWorld(mid) == nullptr);
    _rpWorldUnregisterWorld(world); // not found: no-op

    // Contiguous world (privateFlags bit 0), inclusive end.
    alignas(16) static unsigned char block[0x200];
    auto* contig = reinterpret_cast<RpWorld*>(block);
    std::memset(block, 0, sizeof(block));
    contig->object.privateFlags = 1;
    _rpWorldRegisterWorld(contig, 0x100);
    assert(RpWorldSectorGetWorld(
               reinterpret_cast<RpWorldSector*>(block + 0x100)) ==
           contig);
    assert(RpWorldSectorGetWorld(
               reinterpret_cast<RpWorldSector*>(block + 0x101)) ==
           nullptr);
    _rpWorldUnregisterWorld(contig);

    // Lock destroys meshes; Unlock rebuilds them.
    left->mesh = reinterpret_cast<RpMeshHeader*>(0x44);
    int meshDestroyBefore = g_meshDestroy;
    assert(RpWorldLock(world) == world);
    assert(g_meshDestroy == meshDestroyBefore + 1);
    assert(left->mesh == nullptr);
    RpPolygon polygon{1, {10, 20, 30}};
    RpMaterial materials[2]{};
    RpMaterial* materialPtrs[2] = {&materials[0], &materials[1]};
    world->matList.materials = materialPtrs;
    world->matList.numMaterials = 2;
    world->flags = 1;
    left->polygons = &polygon;
    left->numPolygons = 1;
    assert(RpWorldUnlock(world) == world);
    assert(left->mesh != nullptr && mid->mesh != nullptr);
    assert(g_triMaterial == &materials[1]);
    assert((g_triangles == std::vector<int32>{10, 20, 30}));
    assert(g_optimiseFlags == 1);
    // Unlock failures return null.
    RpWorldLock(world);
    g_buildMeshOk = false;
    assert(RpWorldUnlock(world) == nullptr);
    g_buildMeshOk = true;
    g_optimiseOk = false;
    int buildDestroyBefore = g_buildMeshDestroy;
    assert(RpWorldUnlock(world) == nullptr);
    assert(g_buildMeshDestroy == buildDestroyBefore + 1);
    g_optimiseOk = true;
    assert(RpWorldUnlock(world) == world);

    // ForAllClumps / Materials / Lights.
    RpClump clumps[2]{};
    for (RpClump& clump : clumps)
        PushBack(world->clumpList,
                 *reinterpret_cast<RwLLLink*>(
                     reinterpret_cast<char*>(&clump) + 0x40));
    seen = 0;
    auto countClump = [](RpClump* clump, void* data) -> RpClump* {
        ++*static_cast<int*>(data);
        return clump;
    };
    assert(RpWorldForAllClumps(world, countClump, &seen) ==
           world);
    assert(seen == 2);
    seen = 0;
    auto countMaterial = [](RpMaterial* material,
                            void* data) -> RpMaterial* {
        ++*static_cast<int*>(data);
        return material;
    };
    assert(RpWorldForAllMaterials(world, countMaterial, &seen) ==
           world);
    assert(seen == 2);
    RpLight localLight{};
    PushBack(world->lightList, localLight.inWorld);
    PushBack(world->directionalLightList, lights[0].inWorld);
    seen = 0;
    assert(RpWorldForAllLights(world, allLights, &seen) == world);
    assert(seen == 2);
    // Directional callback stop skips the local list (quirk).
    seen = 0;
    auto stopLight = [](RpLight*, void* data) -> RpLight* {
        ++*static_cast<int*>(data);
        return nullptr;
    };
    RpWorldForAllLights(world, stopLight, &seen);
    assert(seen == 1);

    // Render: camera frustum walk + atomic rendering.
    auto* camera = (RwCamera*)std::calloc(1, sizeof(RwCamera));
    EngineAt<RwCamera*>(0x0) = camera;
    assert(RpWorldRender(world) == world);
    assert(g_frustumCamera == camera && g_frustumData == world);
    assert(g_frustumCb != nullptr);
    RpAtomic atomic{};
    auto* atomicBytes = reinterpret_cast<unsigned char*>(&atomic);
    atomicBytes[0x2] = 4; // renderable flag
    *reinterpret_cast<uint16*>(atomicBytes + 0x8C) = 3;
    static int atomicRenders = 0;
    RpAtomic* (*renderCb)(RpAtomic*) =
        [](RpAtomic* a) -> RpAtomic* {
        ++atomicRenders;
        return a;
    };
    std::memcpy(atomicBytes + 0x70, &renderCb, sizeof(renderCb));
    RpTie tie{};
    tie.apAtom = &atomic;
    PushBack(left->collAtomicsInWorldSector,
             tie.lAtomicInWorldSector);
    g_frustumCb(left, world);
    assert(atomicRenders == 1);
    assert(*reinterpret_cast<uint16*>(atomicBytes + 0x8C) == 7);
    g_frustumCb(left, world); // same frame: skipped
    assert(atomicRenders == 1);
    *reinterpret_cast<uint16*>(atomicBytes + 0x8C) = 3;
    g_frustumTestOk = false;
    g_frustumCb(left, world); // outside frustum, frame stamped
    assert(atomicRenders == 1);
    assert(*reinterpret_cast<uint16*>(atomicBytes + 0x8C) == 7);
    g_frustumTestOk = true;
    g_sectorRenderOk = false;
    *reinterpret_cast<uint16*>(atomicBytes + 0x8C) = 3;
    g_frustumCb(left, world); // sector render fails: no atomics
    assert(atomicRenders == 1);
    g_sectorRenderOk = true;

    // Sector render callback accessors.
    assert(RpWorldSetSectorRenderCallBack(world, nullptr) ==
           world);
    assert(RpWorldGetSectorRenderCallBack(world) ==
           _rpSectorDefaultRenderCallBack);
    auto custom = [](RpWorldSector* s) -> RpWorldSector* {
        return s;
    };
    RpWorldSetSectorRenderCallBack(world, custom);
    assert(RpWorldGetSectorRenderCallBack(world) == custom);

    // Instance.
    left->repEntry = reinterpret_cast<RwResEntry*>(0x55);
    int freeResBefore = g_freeResEntry;
    int sectorRenderBefore = g_sectorRender;
    world->flags = 0;
    assert(RpWorldInstance(world) == 1);
    assert(world->flags == 0x1000000);
    assert(g_freeResEntry == freeResBefore + 1);
    assert(g_sectorRender == sectorRenderBefore + 3);
    assert(RpWorldInstance(world) == 1); // already instanced
    assert(g_sectorRender == sectorRenderBefore + 3);
    left->repEntry = nullptr;

    // Plugin registry wrappers + validate.
    int registryBefore = g_registryCalls;
    assert(RpWorldRegisterPlugin(8, 0x999, nullptr, nullptr,
                                 nullptr) == 0x999);
    assert(RpWorldRegisterPluginStream(0x998, nullptr, nullptr,
                                       nullptr) == 0x998);
    assert(RpWorldSetStreamAlwaysCallBack(0x997, nullptr) ==
           0x997);
    assert(RpWorldSetStreamRightsCallBack(0x996, nullptr) ==
           0x996);
    assert(RpWorldGetPluginOffset(0x995) == 0x995);
    assert(g_registryCalls == registryBefore + 5);
    assert(RpWorldValidatePlugins(world) == 1);
    assert(RpWorldValidatePlugins(nullptr) == 1);

    // Create: success path.
    RwBBox createBox{{10, 20, 30}, {-10, -20, -30}};
    g_pluginInit.clear();
    RpWorld* created = RpWorldCreate(&createBox);
    assert(created != nullptr);
    assert(created->object.type == 7);
    assert(created->renderOrder == 2 && created->flags == 0);
    assert(created->boundingBox.sup.x == 10);
    assert(created->currentClumpLink == &created->clumpList.link);
    assert(RpWorldGetSectorRenderCallBack(created) ==
           _rpSectorDefaultRenderCallBack);
    auto* createdSector = reinterpret_cast<RpWorldSector*>(
        created->rootSector);
    assert(createdSector->type == -1);
    assert(createdSector->tightBoundingBox.inf.z == -30);
    assert(createdSector->mesh != nullptr); // Unlock ran
    assert(g_pluginInit.size() == 2);
    assert(RpWorldSectorGetWorld(createdSector) == created);

    // Destroy (non-contiguous): recursive sector free.
    int matDeinitBefore = g_matListDeinit;
    g_freed.clear();
    assert(RpWorldDestroy(created) == 1);
    assert(g_matListDeinit == matDeinitBefore + 1);
    assert(g_freed.size() == 2); // sector + world
    assert(RpWorldSectorGetWorld(createdSector) == nullptr);

    // Create: world allocation failure.
    g_mallocFail = true;
    assert(RpWorldCreate(&createBox) == nullptr);
    assert(g_rwerrorCode == (int32)0x80000013);
    assert(g_rwerrorArg == 0xA8);
    assert(g_lastError.pluginID == 0);
    g_mallocFail = false;
    // Create: sector allocation failure reports size 4 (quirk).
    g_mallocCalls = 0;
    g_mallocFailAt = 2;
    g_freed.clear();
    assert(RpWorldCreate(&createBox) == nullptr);
    assert(g_rwerrorArg == 4);
    assert(g_freed.size() == 1);
    g_mallocFailAt = -1;
    // Create: entry allocation failure is ignored (quirk).
    g_entryAllocFail = true;
    created = RpWorldCreate(&createBox);
    assert(created != nullptr);
    g_entryAllocFail = false;
    assert(RpWorldDestroy(created) == 1);
    // Create: Unlock failure destroys the world.
    g_buildMeshOk = false;
    g_freed.clear();
    assert(RpWorldCreate(&createBox) == nullptr);
    assert(g_freed.size() == 2);
    g_buildMeshOk = true;

    // Destroy (contiguous): deinstance only, no sector frees.
    RpWorldSector* contigSector = MakeSector();
    RpTie contigTie{};
    PushBack(contigSector->collAtomicsInWorldSector,
             contigTie.lAtomicInWorldSector);
    RpLightTie contigLightTie{};
    PushBack(contigSector->lightsInWorldSector,
             contigLightTie.lightInWorldSector);
    RpWorld* contigWorld =
        MakeWorld((RpSector*)contigSector);
    contigWorld->object.privateFlags = 1;
    _rpWorldRegisterWorld(contigWorld, sizeof(RpWorld));
    int tieBefore = g_tieDestroy;
    int lightTieBefore = g_lightTieDestroy;
    g_freed.clear();
    assert(RpWorldDestroy(contigWorld) == 1);
    assert(g_tieDestroy == tieBefore + 1);
    assert(g_lightTieDestroy == lightTieBefore + 1);
    assert(g_freed.size() == 1); // world only
    std::free(contigSector);

    // DestroyRecurse frees leaf arrays.
    RpWorldSector* leaf = MakeSector();
    leaf->vertices = (RwV3d*)std::calloc(1, 12);
    leaf->normals = (RwV3d*)std::calloc(1, 12);
    leaf->preLitLum = (RwRGBA*)std::calloc(1, 4);
    leaf->polygons = std::calloc(1, 8);
    leaf->texCoords[0] = (RwTexCoords*)std::calloc(1, 8);
    leaf->texCoords[7] = (RwTexCoords*)std::calloc(1, 8);
    RpWorld* leafWorld = MakeWorld((RpSector*)leaf);
    g_freed.clear();
    assert(RpWorldDestroy(leafWorld) == 1);
    assert(g_freed.size() == 8); // 6 arrays + sector + world

    std::printf("test_rw_world: OK\n");
    return 0;
}
