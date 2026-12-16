// Host tests for RwWorldObj (baworobj.cpp, reversed, NOT
// device-verified). RwEngineInstance is already reversed in
// Renderer/RwTexture.cpp, so its stub here is weak and
// out-of-line at the front (the strong definition there wins
// when linked together). Every other external is not reversed
// yet (ledger unmapped/wrapper-known; some have weak-inert
// stubs in tests/collision_stubs.cpp), so the recording stubs
// below are strong definitions that win over those.
// No libc/libm/std::/new/delete/vtable/typeinfo stubs.

#undef NDEBUG
#include "../source/game/Renderer/RwWorldObj.h"

#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

// ---- weak stub (already reversed elsewhere) -----------------
__attribute__((weak)) void* stub_RwEngineInstance asm("RwEngineInstance") = nullptr;

// ---- strong recording stubs (not yet reversed) --------------
using PluginCtor = void* (*)(void*, int32, int32);
using PluginDtor = void* (*)(void*, int32, int32);
using PluginCopy = void* (*)(void*, const void*, int32, int32);
using PluginStreamRead = RwStream* (*)(RwStream*, int32, void*,
                                       int32, int32);
using PluginStreamWrite = RwStream* (*)(RwStream*, int32,
                                        const void*, int32, int32);
using PluginStreamSize = int32 (*)(const void*, int32, int32);

struct RegCall {
    const char* name;
    int32 size;
    uint32 pluginId;
    PluginCtor ctor;
    PluginDtor dtor;
    PluginCopy copy;
    PluginStreamRead read;
    PluginStreamWrite write;
    PluginStreamSize getSize;
};
static std::vector<RegCall> g_regs;
static bool g_regFail = false;
static int32 Reg(const char* name, int32 size, uint32 id,
                 PluginCtor ctor, PluginDtor dtor, PluginCopy copy,
                 int32 offset) {
    g_regs.push_back({name, size, id, ctor, dtor, copy, nullptr,
                      nullptr, nullptr});
    return g_regFail ? -1 : offset;
}
static int32 RegStream(const char* name, uint32 id,
                       PluginStreamRead read, PluginStreamWrite write,
                       PluginStreamSize getSize) {
    g_regs.push_back({name, 0, id, nullptr, nullptr, nullptr, read,
                      write, getSize});
    return g_regFail ? -1 : 0;
}
int32 RwEngineRegisterPlugin(int32 size, uint32 id, PluginCtor ctor,
                             PluginDtor dtor) {
    return Reg("engine", size, id, ctor, dtor, nullptr, 0x200);
}
int32 RwCameraRegisterPlugin(int32 size, uint32 id, PluginCtor ctor,
                             PluginDtor dtor, PluginCopy copy) {
    return Reg("camera", size, id, ctor, dtor, copy,
               (int32)sizeof(RwCamera));
}
int32 RpAtomicRegisterPlugin(int32 size, uint32 id, PluginCtor ctor,
                             PluginDtor dtor, PluginCopy copy) {
    return Reg("atomic", size, id, ctor, dtor, copy,
               (int32)sizeof(RpAtomic));
}
int32 RpClumpRegisterPlugin(int32 size, uint32 id, PluginCtor ctor,
                            PluginDtor dtor, PluginCopy copy) {
    return Reg("clump", size, id, ctor, dtor, copy,
               (int32)sizeof(RpClump));
}
int32 RpLightRegisterPlugin(int32 size, uint32 id, PluginCtor ctor,
                            PluginDtor dtor, PluginCopy copy) {
    return Reg("light", size, id, ctor, dtor, copy,
               (int32)sizeof(RpLight));
}
int32 RpGeometryRegisterPlugin(int32 size, uint32 id, PluginCtor ctor,
                               PluginDtor dtor, PluginCopy copy) {
    return Reg("geometry", size, id, ctor, dtor, copy, 0);
}
int32 RpWorldSectorRegisterPlugin(int32 size, uint32 id,
                                  PluginCtor ctor, PluginDtor dtor,
                                  PluginCopy copy) {
    return Reg("sector", size, id, ctor, dtor, copy, 0);
}
int32 RpWorldRegisterPlugin(int32 size, uint32 id, PluginCtor ctor,
                            PluginDtor dtor, PluginCopy copy) {
    return Reg("world", size, id, ctor, dtor, copy, 0);
}
int32 RpGeometryRegisterPluginStream(uint32 id, PluginStreamRead r,
                                     PluginStreamWrite w,
                                     PluginStreamSize s) {
    return RegStream("geometryStream", id, r, w, s);
}
int32 RpWorldSectorRegisterPluginStream(uint32 id,
                                        PluginStreamRead r,
                                        PluginStreamWrite w,
                                        PluginStreamSize s) {
    return RegStream("sectorStream", id, r, w, s);
}
int32 RpAtomicRegisterPluginStream(uint32 id, PluginStreamRead r,
                                   PluginStreamWrite w,
                                   PluginStreamSize s) {
    return RegStream("atomicStream", id, r, w, s);
}
int32 RpWorldRegisterPluginStream(uint32 id, PluginStreamRead r,
                                  PluginStreamWrite w,
                                  PluginStreamSize s) {
    return RegStream("worldStream", id, r, w, s);
}
static RwStream* RightsRead(RwStream* s, int32, void*, int32, int32) {
    return s;
}
static RwStream* RightsWrite(RwStream* s, int32, const void*, int32,
                             int32) {
    return s;
}
RwStream* _rpReadAtomicRights(RwStream* s, int32 a, void* b, int32 c,
                              int32 d) {
    return RightsRead(s, a, b, c, d);
}
RwStream* _rpWriteAtomicRights(RwStream* s, int32 a, const void* b,
                               int32 c, int32 d) {
    return RightsWrite(s, a, b, c, d);
}
int32 _rpSizeAtomicRights(const void*, int32, int32) { return 11; }
RwStream* _rpReadWorldRights(RwStream* s, int32 a, void* b, int32 c,
                             int32 d) {
    return RightsRead(s, a, b, c, d);
}
RwStream* _rpWriteWorldRights(RwStream* s, int32 a, const void* b,
                              int32 c, int32 d) {
    return RightsWrite(s, a, b, c, d);
}
int32 _rpSizeWorldRights(const void*, int32, int32) { return 12; }
RwStream* _rpReadSectRights(RwStream* s, int32 a, void* b, int32 c,
                            int32 d) {
    return RightsRead(s, a, b, c, d);
}
RwStream* _rpWriteSectRights(RwStream* s, int32 a, const void* b,
                             int32 c, int32 d) {
    return RightsWrite(s, a, b, c, d);
}
int32 _rpSizeSectRights(const void*, int32, int32) { return 13; }

static int g_pipeAttachCalls;
static RwBool g_pipeAttachResult = 1;
RwBool _rpWorldPipeAttach() {
    g_pipeAttachCalls++;
    return g_pipeAttachResult;
}

static int g_freeListCreateCalls;
static int32 g_flArgs[2][4];
static RwFreeList* g_flStorage;
static int g_flFailAt = -1; // call index to fail
static RwFreeList g_tieFreeListObj, g_lightTieFreeListObj;
RwFreeList* RwFreeListCreateAndPreallocateSpace(int32 a, int32 b,
                                                int32 c, int32 d,
                                                RwFreeList* storage) {
    int32* args = g_flArgs[g_freeListCreateCalls & 1];
    args[0] = a;
    args[1] = b;
    args[2] = c;
    args[3] = d;
    g_flStorage = storage;
    if (g_freeListCreateCalls++ == g_flFailAt)
        return nullptr;
    return (g_freeListCreateCalls % 2) ? &g_tieFreeListObj
                                       : &g_lightTieFreeListObj;
}
static std::vector<RwFreeList*> g_flDestroyed;
RwBool RwFreeListDestroy(RwFreeList* fl) {
    g_flDestroyed.push_back(fl);
    return 1;
}

static int g_frameUpdateCalls;
RwFrame* RwFrameUpdateObjects(RwFrame* frame) {
    g_frameUpdateCalls++;
    return frame;
}
alignas(8) static char g_ltm[0x40];
RwMatrixTag* RwFrameGetLTM(RwFrame*) {
    return reinterpret_cast<RwMatrixTag*>(g_ltm);
}
static void SetLtmPos(float x, float y, float z) {
    RwV3d* pos = reinterpret_cast<RwV3d*>(g_ltm + 0x30);
    *pos = {x, y, z};
}

static RpMeshHeader* g_meshResult;
static const void* g_meshArg1;
static const RpMaterialList* g_meshMatList;
RpMeshHeader* _rpMeshRead(RwStream*, const void* object,
                          const RpMaterialList* matList) {
    g_meshArg1 = object;
    g_meshMatList = matList;
    return g_meshResult;
}
RwStream* _rpMeshWrite(const RpMeshHeader*, const void* object,
                       RwStream* stream,
                       const RpMaterialList* matList) {
    g_meshArg1 = object;
    g_meshMatList = matList;
    return stream;
}
int32 _rpMeshSize(const RpMeshHeader*, const void* object) {
    g_meshArg1 = object;
    return 42;
}
static bool g_nativeOk = true;
RpGeometry* _rpGeometryNativeRead(RwStream*, RpGeometry* g) {
    return g_nativeOk ? g : nullptr;
}
RwStream* _rpGeometryNativeWrite(RwStream* s, const RpGeometry*) {
    return s;
}
int32 _rpGeometryNativeSize(const RpGeometry*) { return 43; }
RpWorldSector* _rpWorldSectorNativeRead(RwStream*,
                                        RpWorldSector* sector) {
    return g_nativeOk ? sector : nullptr;
}
RwStream* _rpWorldSectorNativeWrite(RwStream* s,
                                    const RpWorldSector*) {
    return s;
}
int32 _rpWorldSectorNativeSize(const RpWorldSector*) { return 44; }

static RpWorld* g_sectorWorld;
RpWorld* RpWorldSectorGetWorld(const RpWorldSector*) {
    return g_sectorWorld;
}
static int g_freeResEntryCalls;
RwBool RwResourcesFreeResEntry(RwResEntry*) {
    g_freeResEntryCalls++;
    return 1;
}
static std::vector<RpAtomic*> g_clumpAtomics;
static std::vector<RpLight*> g_clumpLights;
static std::vector<RwCamera*> g_clumpCameras;
RpClump* RpClumpForAllAtomics(RpClump* clump, RpAtomicCallBack cb,
                              void* data) {
    for (RpAtomic* a : g_clumpAtomics)
        if (!cb(a, data))
            break;
    return clump;
}
RpClump* RpClumpForAllLights(RpClump* clump, RpLightCallBack cb,
                             void* data) {
    for (RpLight* l : g_clumpLights)
        if (!cb(l, data))
            break;
    return clump;
}
RpClump* RpClumpForAllCameras(RpClump* clump, RwCameraCallBack cb,
                              void* data) {
    for (RwCamera* c : g_clumpCameras)
        if (!cb(c, data))
            break;
    return clump;
}
static int g_matrixOptimizeCalls;
RwMatrixTag* RwMatrixOptimize(RwMatrixTag* m,
                              const RwMatrixTolerance*) {
    g_matrixOptimizeCalls++;
    return m;
}
static int32 g_lastErrorCode;
static int32 g_lastErrorArg;
int32 _rwerror(int32 code, ...) {
    g_lastErrorCode = code;
    va_list ap;
    va_start(ap, code);
    g_lastErrorArg = va_arg(ap, int32);
    va_end(ap);
    return code;
}
static RwError g_lastErrorSet;
void RwErrorSet(RwError* error) { g_lastErrorSet = *error; }

static RwSphere g_sphere;
RwSphere* RpAtomicGetWorldBoundingSphere(RpAtomic*) {
    return &g_sphere;
}
static RwBool g_frustumTest = 1;
RwBool RwCameraFrustumTestSphere(const RwCamera*, const RwSphere*) {
    return g_frustumTest;
}
static std::vector<RpWorldSector*> g_worldSectors;
RpWorld* RpWorldForAllWorldSectors(RpWorld* world,
                                   RpWorldSectorCallBack cb,
                                   void* data) {
    for (RpWorldSector* s : g_worldSectors)
        if (!cb(s, data))
            return nullptr;
    return world;
}

// ---- helpers -------------------------------------------------
static int failures;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)

alignas(16) static char g_engine[0x400];
static int g_engineMallocCalls, g_engineFreeCalls,
    g_engineReallocCalls, g_tieAllocCalls, g_tieFreeCalls;
static bool g_engineMallocFail = false;
static void* EngineMalloc(int32 size) {
    g_engineMallocCalls++;
    return g_engineMallocFail ? nullptr : std::malloc(size);
}
static void EngineFree(void* p) {
    g_engineFreeCalls++;
    std::free(p);
}
static void* EngineRealloc(void* p, int32 size) {
    g_engineReallocCalls++;
    return g_engineMallocFail ? nullptr : std::realloc(p, size);
}
static void* EngineFreeListAlloc(RwFreeList*) {
    g_tieAllocCalls++;
    void* p = std::malloc(0x30);
    std::memset(p, 0, 0x30);
    return p;
}
static void EngineFreeListFree(RwFreeList*, void* p) {
    g_tieFreeCalls++;
    std::free(p);
}
template <typename T>
static T& EAt(int32 offset) {
    return *reinterpret_cast<T*>(g_engine + offset);
}
static void InitEngine() {
    std::memset(g_engine, 0, sizeof(g_engine));
    RwEngineInstance = g_engine;
    EAt<void*>(0x248) = (void*)&EngineMalloc;
    EAt<void*>(0x250) = (void*)&EngineFree;
    EAt<void*>(0x258) = (void*)&EngineRealloc;
    EAt<void*>(0x268) = (void*)&EngineFreeListAlloc;
    EAt<void*>(0x270) = (void*)&EngineFreeListFree;
}
static RpWorldObjGlobals* Module() {
    return reinterpret_cast<RpWorldObjGlobals*>(g_engine + 0x200);
}

static void InitList(RwLinkList& list) {
    list.link.next = list.link.prev = &list.link;
}
static bool ListEmpty(RwLinkList& list) {
    return list.link.next == &list.link;
}
static int ListCount(RwLinkList& list) {
    int n = 0;
    for (RwLLLink* p = list.link.next; p != &list.link; p = p->next)
        n++;
    return n;
}

struct CamObj {
    RwCamera cam;
    RpWorldCameraExt ext;
};
struct AtomicObj {
    RpAtomic atomic;
    RpWorldAtomicExt ext;
};
struct ClumpObj {
    RpClump clump;
    RpWorld* world;
};
struct LightObj {
    RpLight light;
    RpWorldLightExt ext;
};
template <typename T>
static T& At(void* base, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
static RwFrame g_frame;
static RwObjectHasFrame* OldSync(RwObjectHasFrame* o) { return o; }
static RwObjectHasFrame* OldSyncFail(RwObjectHasFrame*) {
    return nullptr;
}
static RwCamera* OldBegin(RwCamera* c) { return c; }
static RwCamera* OldEnd(RwCamera* c) { return c; }

static const RegCall* FindReg(const char* name, uint32 id) {
    for (auto& r : g_regs)
        if (std::strcmp(r.name, name) == 0 && r.pluginId == id)
            return &r;
    return nullptr;
}

static void InitWorld(RpWorld& world) {
    std::memset(&world, 0, sizeof(world));
    InitList(world.clumpList);
    InitList(world.lightList);
    InitList(world.directionalLightList);
    world.currentClumpLink = &world.clumpList.link;
}
static void InitSector(RpWorldSector& sector) {
    std::memset(&sector, 0, sizeof(sector));
    sector.type = -1;
    InitList(sector.collAtomicsInWorldSector);
    InitList(sector.noCollAtomicsInWorldSector);
    InitList(sector.lightsInWorldSector);
    sector.boundingBox = {{10, 10, 10}, {-10, -10, -10}};
}
static void InitAtomic(AtomicObj& o) {
    std::memset(&o, 0, sizeof(o));
    InitList(At<RwLinkList>(&o.atomic, 0x90));
    At<RwObjectHasFrameSyncFunction>(&o.atomic, 0x20) = OldSync;
    FindReg("atomic", 0x509)->ctor(&o.atomic, 0, 0);
}
static void InitLight(LightObj& o, uint8 subType) {
    std::memset(&o, 0, sizeof(o));
    InitList(o.light.WorldSectorsInLight);
    o.light.object.object.subType = subType;
    o.light.object.sync = OldSync;
    FindReg("light", 0x509)->ctor(&o.light, 0, 0);
}
static void InitCamera(CamObj& o) {
    std::memset(&o, 0, sizeof(o));
    o.cam.beginUpdate = OldBegin;
    o.cam.endUpdate = OldEnd;
    o.cam.object.sync = OldSync;
    FindReg("camera", 0x509)->ctor(&o.cam, 0, 0);
}
static void InitClump(ClumpObj& o) {
    std::memset(&o, 0, sizeof(o));
    FindReg("clump", 0x509)->ctor(&o.clump, 0, 0);
}

static std::vector<void*> g_seen;
static RpWorldSector* SectorCb(RpWorldSector* s, void*) {
    g_seen.push_back(s);
    return s;
}
static RpWorldSector* SectorCbStop(RpWorldSector* s, void*) {
    g_seen.push_back(s);
    return nullptr;
}
static RpAtomic* AtomicCb(RpAtomic* a, void*) {
    g_seen.push_back(a);
    return a;
}
static RpAtomic* AtomicCbStop(RpAtomic* a, void*) {
    g_seen.push_back(a);
    return nullptr;
}
static RpLight* LightCb(RpLight* l, void*) {
    g_seen.push_back(l);
    return l;
}
static RpClump* ClumpCb(RpClump* c, void*) {
    g_seen.push_back(c);
    return c;
}
static RpClump* ClumpCbStop(RpClump* c, void*) {
    g_seen.push_back(c);
    return nullptr;
}

int main() {
    InitEngine();

    // RegisterExtensions: success path + registration table.
    CHECK(_rpWorldObjRegisterExtensions() == 1);
    CHECK(g_pipeAttachCalls == 1);
    CHECK(g_regs.size() == 19);
    CHECK(FindReg("engine", 0x509)->size == 0x10);
    CHECK(FindReg("camera", 0x509)->size == 0x30);
    CHECK(FindReg("atomic", 0x509)->size == 0x10);
    CHECK(FindReg("clump", 0x509)->size == 0x8);
    CHECK(FindReg("light", 0x509)->size == 0x10);
    CHECK(FindReg("geometry", 0x50E)->ctor == nullptr);
    CHECK(FindReg("geometryStream", 0x50E)->read != nullptr);
    CHECK(FindReg("sectorStream", 0x510)->write != nullptr);
    CHECK(FindReg("atomicStream", 0x1F)->getSize != nullptr);
    CHECK(FindReg("worldStream", 0x1F)->read != nullptr);
    CHECK(FindReg("sectorStream", 0x1F)->read != nullptr);

    // WorldObjectOpen/Close + free-list params.
    EAt<uint16>(0x10) = 77;
    CHECK(FindReg("engine", 0x509)->ctor(g_engine, 0x200, 0x10) ==
          g_engine);
    CHECK(g_flArgs[0][0] == 0x30 && g_flArgs[0][1] == 256 &&
          g_flArgs[0][2] == 4 && g_flArgs[0][3] == 1);
    CHECK(g_flArgs[1][1] == 32 && g_flArgs[1][3] == 1);
    CHECK(Module()->tieFreeList == &g_tieFreeListObj);
    CHECK(Module()->lightTieFreeList == &g_lightTieFreeListObj);
    CHECK(EAt<uint16>(0x10) == 1); // renderFrame reset
    RpTieSetFreeListCreateParams(111, 2);
    RpLightTieSetFreeListCreateParams(222, 3);
    CHECK(FindReg("engine", 0x509)->dtor(g_engine, 0, 0x10) ==
          g_engine);
    CHECK(g_flDestroyed.size() == 2);
    CHECK(Module()->tieFreeList == nullptr);
    CHECK(Module()->lightTieFreeList == nullptr);
    g_freeListCreateCalls = 0;
    FindReg("engine", 0x509)->ctor(g_engine, 0x200, 0x10);
    CHECK(g_flArgs[0][1] == 111 && g_flArgs[1][1] == 222);
    CHECK(g_flArgs[0][3] == 2 && g_flArgs[1][3] == 3);
    // Open failure on second free list destroys the first.
    FindReg("engine", 0x509)->dtor(g_engine, 0, 0x10);
    g_freeListCreateCalls = 0;
    g_flFailAt = 1;
    CHECK(FindReg("engine", 0x509)->ctor(g_engine, 0x200, 0x10) ==
          nullptr);
    CHECK(Module()->tieFreeList == nullptr);
    g_flFailAt = -1;
    g_freeListCreateCalls = 0;
    FindReg("engine", 0x509)->ctor(g_engine, 0x200, 0x10);
    RpTieSetFreeListCreateParams(256, 1);
    RpLightTieSetFreeListCreateParams(32, 1);

    RpWorld world;
    InitWorld(world);
    g_sectorWorld = &world;

    // Camera ext init/copy/deinit + add/remove/get.
    CamObj cam, cam2;
    InitCamera(cam);
    CHECK(cam.cam.beginUpdate != OldBegin);
    CHECK(cam.ext.oldBeginUpdate == OldBegin);
    CHECK(cam.ext.world == nullptr);
    At<RwFrame*>(&cam.cam, 0x8) = &g_frame;
    g_frameUpdateCalls = 0;
    CHECK(RpWorldAddCamera(&world, &cam.cam) == &world);
    CHECK(g_frameUpdateCalls == 1);
    CHECK(RwCameraGetWorld(&cam.cam) == &world);
    InitCamera(cam2);
    cam2.ext.world = reinterpret_cast<RpWorld*>(0x1234);
    FindReg("camera", 0x509)->copy(&cam2.cam, &cam.cam, 0, 0);
    CHECK(cam2.ext.world == &world);
    CamObj cam3;
    InitCamera(cam3);
    cam3.ext.world = reinterpret_cast<RpWorld*>(0x1234);
    FindReg("camera", 0x509)->copy(&cam3.cam, &cam3.cam, 0, 0);
    // Src world is the sentinel itself here; use a null-world src:
    CamObj camNull;
    InitCamera(camNull);
    FindReg("camera", 0x509)->copy(&cam3.cam, &camNull.cam, 0, 0);
    CHECK(cam3.ext.world == reinterpret_cast<RpWorld*>(0x1234));
    cam.ext.sectors = (RpWorldSector**)std::malloc(16);
    cam.ext.numSectorsAlloc = 2;
    cam.ext.numSectors = 1;
    g_engineFreeCalls = 0;
    CHECK(RpWorldRemoveCamera(&world, &cam.cam) == &world);
    CHECK(g_engineFreeCalls == 1);
    CHECK(cam.ext.world == nullptr && cam.ext.sectors == nullptr);
    CHECK(RpWorldRemoveCamera(&world, &cam.cam) == nullptr);
    FindReg("camera", 0x509)->dtor(&cam.cam, 0, 0);
    CHECK(cam.cam.beginUpdate == OldBegin);
    CHECK(cam.cam.object.sync == OldSync);

    // Atomic ext init (renderFrame = engine-1), copy no-op.
    EAt<uint16>(0x10) = 10;
    AtomicObj atomic;
    InitAtomic(atomic);
    CHECK(At<uint16>(&atomic.atomic, 0x8C) == 9);
    CHECK(atomic.ext.oldSync == OldSync);
    CHECK(FindReg("atomic", 0x509)->copy(&atomic.atomic,
                                         &atomic.atomic, 0, 0) ==
          &atomic.atomic);
    CHECK(RpWorldAddAtomic(&world, &atomic.atomic) == &world);
    CHECK(RpAtomicGetWorld(&atomic.atomic) == &world);
    At<RwResEntry*>(&atomic.atomic, 0x28) =
        reinterpret_cast<RwResEntry*>(0x99);
    g_freeResEntryCalls = 0;
    CHECK(RpWorldRemoveAtomic(&world, &atomic.atomic) == &world);
    CHECK(g_freeResEntryCalls == 1);
    CHECK(RpAtomicGetWorld(&atomic.atomic) == nullptr);
    FindReg("atomic", 0x509)->dtor(&atomic.atomic, 0, 0);
    CHECK(At<RwObjectHasFrameSyncFunction>(&atomic.atomic, 0x20) ==
          OldSync);

    // Light ext: directional vs point list, deinit quirk.
    LightObj dirLight, pointLight;
    InitLight(dirLight, 1);
    InitLight(pointLight, 0x80);
    At<RwFrame*>(&pointLight.light, 0x8) = &g_frame;
    g_frameUpdateCalls = 0;
    CHECK(RpWorldAddLight(&world, &dirLight.light) == &world);
    CHECK(RpWorldAddLight(&world, &pointLight.light) == &world);
    CHECK(ListCount(world.directionalLightList) == 1);
    CHECK(ListCount(world.lightList) == 1);
    CHECK(g_frameUpdateCalls == 1); // point light only
    CHECK(RpLightGetWorld(&dirLight.light) == &world);
    CHECK(RpWorldRemoveLight(&world, &pointLight.light) == &world);
    CHECK(ListEmpty(world.lightList));
    CHECK(RpLightGetWorld(&pointLight.light) == nullptr);
    FindReg("light", 0x509)->dtor(&dirLight.light, 0, 0);
    CHECK(dirLight.light.object.sync != OldSync); // not restored
    RpWorldRemoveLight(&world, &dirLight.light);

    // Tie destroy: null-atom leak quirk + normal path.
    RpWorldSector sector;
    InitSector(sector);
    RpTie* tie = (RpTie*)std::calloc(1, sizeof(RpTie));
    InitList(At<RwLinkList>(&atomic.atomic, 0x90));
    tie->apAtom = nullptr;
    tie->worldSector = &sector;
    g_tieFreeCalls = 0;
    CHECK(_rpTieDestroy(tie) == 1);
    CHECK(g_tieFreeCalls == 0);
    tie->apAtom = &atomic.atomic;
    // Splice into both lists manually.
    RwLinkList& aList = At<RwLinkList>(&atomic.atomic, 0x90);
    tie->lAtomicInWorldSector.next = &sector.collAtomicsInWorldSector.link;
    tie->lAtomicInWorldSector.prev = &sector.collAtomicsInWorldSector.link;
    sector.collAtomicsInWorldSector.link.next =
        &tie->lAtomicInWorldSector;
    sector.collAtomicsInWorldSector.link.prev =
        &tie->lAtomicInWorldSector;
    tie->lWorldSectorInAtomic.next = &aList.link;
    tie->lWorldSectorInAtomic.prev = &aList.link;
    aList.link.next = &tie->lWorldSectorInAtomic;
    aList.link.prev = &tie->lWorldSectorInAtomic;
    CHECK(_rpTieDestroy(tie) == 1);
    CHECK(g_tieFreeCalls == 1);
    CHECK(ListEmpty(sector.collAtomicsInWorldSector));
    CHECK(ListEmpty(aList));

    // Atomic sync: BSP with one plane sector + two leaves.
    RpWorldSector leafL, leafR;
    InitSector(leafL);
    InitSector(leafR);
    RpPlaneSector plane;
    std::memset(&plane, 0, sizeof(plane));
    plane.type = 0; // x axis
    plane.value = 0;
    plane.leftSubTree = reinterpret_cast<RpSector*>(&leafL);
    plane.rightSubTree = reinterpret_cast<RpSector*>(&leafR);
    plane.leftValue = 5;  // left subtree far bound
    plane.rightValue = -5; // right subtree near bound
    world.rootSector = reinterpret_cast<RpSector*>(&plane);
    InitAtomic(atomic); // deinit above restored the old sync
    RpWorldAddAtomic(&world, &atomic.atomic);
    g_sphere = {{0, 0, 0}, 1};
    At<uint8>(&atomic.atomic, 0x2) = 1; // coll list
    g_tieAllocCalls = 0;
    auto* syncFn = At<RwObjectHasFrameSyncFunction>(&atomic.atomic,
                                                    0x20);
    CHECK(syncFn(reinterpret_cast<RwObjectHasFrame*>(&atomic.atomic)) !=
          nullptr);
    CHECK(g_tieAllocCalls == 2); // straddles both leaves
    CHECK(ListCount(leafL.collAtomicsInWorldSector) == 1);
    CHECK(ListCount(leafR.collAtomicsInWorldSector) == 1);
    g_seen.clear();
    CHECK(RpAtomicForAllWorldSectors(&atomic.atomic, SectorCb,
                                     nullptr) == &atomic.atomic);
    CHECK(g_seen.size() == 2);
    g_seen.clear();
    RpAtomicForAllWorldSectors(&atomic.atomic, SectorCbStop, nullptr);
    CHECK(g_seen.size() == 1);
    // Sector ForAllAtomics / collision / early stop.
    g_seen.clear();
    CHECK(RpWorldSectorForAllAtomics(&leafL, AtomicCb, nullptr) ==
          &leafL);
    CHECK(g_seen.size() == 1);
    g_seen.clear();
    RpWorldSectorForAllCollisionAtomics(&leafL, AtomicCbStop, nullptr);
    CHECK(g_seen.size() == 1);
    // Re-sync destroys old ties first; noColl when flag clear.
    At<uint8>(&atomic.atomic, 0x2) = 0;
    g_sphere = {{-100, 0, 0}, 1};
    g_tieFreeCalls = 0;
    syncFn(reinterpret_cast<RwObjectHasFrame*>(&atomic.atomic));
    CHECK(g_tieFreeCalls == 2);
    CHECK(ListCount(leafL.noCollAtomicsInWorldSector) == 1);
    CHECK(ListEmpty(leafR.collAtomicsInWorldSector));
    // Old sync failure returns nullptr.
    atomic.ext.oldSync = OldSyncFail;
    CHECK(syncFn(reinterpret_cast<RwObjectHasFrame*>(&atomic.atomic)) ==
          nullptr);
    atomic.ext.oldSync = OldSync;
    RpWorldRemoveAtomic(&world, &atomic.atomic);
    CHECK(ListEmpty(leafL.noCollAtomicsInWorldSector));

    // Light sync: point light ties, directional skip, error quirk.
    world.rootSector = reinterpret_cast<RpSector*>(&leafL);
    RpWorldAddLight(&world, &pointLight.light);
    pointLight.light.radius = 2;
    SetLtmPos(0, 0, 0);
    auto* lightSync = pointLight.light.object.sync;
    CHECK(lightSync(reinterpret_cast<RwObjectHasFrame*>(
              &pointLight.light)) != nullptr);
    CHECK(ListCount(leafL.lightsInWorldSector) == 1);
    g_seen.clear();
    CHECK(RpLightForAllWorldSectors(&pointLight.light, SectorCb,
                                    nullptr) == &pointLight.light);
    CHECK(g_seen.size() == 1);
    g_seen.clear();
    RpWorldSectorForAllLights(&leafL, LightCb, nullptr);
    CHECK(g_seen.size() == 1); // sector light; no directional in world
    RpWorldAddLight(&world, &dirLight.light);
    g_seen.clear();
    RpWorldSectorForAllLights(&leafL, LightCb, nullptr);
    CHECK(g_seen.size() == 2); // + directional
    g_worldSectors = {&leafL, &leafR};
    g_seen.clear();
    CHECK(RpLightForAllWorldSectors(&dirLight.light, SectorCb,
                                    nullptr) == &dirLight.light);
    CHECK(g_seen.size() == 2);
    CHECK(RpLightForAllWorldSectors(&dirLight.light, SectorCbStop,
                                    nullptr) == nullptr);
    pointLight.ext.oldSync = OldSyncFail;
    g_lastErrorCode = 0;
    CHECK(lightSync(reinterpret_cast<RwObjectHasFrame*>(
              &pointLight.light)) != nullptr);
    CHECK(g_lastErrorCode == (int32)0x80000016);
    pointLight.ext.oldSync = OldSync;
    RpWorldRemoveLight(&world, &pointLight.light);
    RpWorldRemoveLight(&world, &dirLight.light);
    CHECK(ListEmpty(leafL.lightsInWorldSector));

    // Clump add/remove with children + error paths.
    ClumpObj clump;
    InitClump(clump);
    At<RwFrame*>(&clump.clump, 0x8) = &g_frame;
    AtomicObj clumpAtomic;
    InitAtomic(clumpAtomic);
    LightObj clumpLight;
    InitLight(clumpLight, 1);
    CamObj clumpCam;
    InitCamera(clumpCam);
    g_clumpAtomics = {&clumpAtomic.atomic};
    g_clumpLights = {&clumpLight.light};
    g_clumpCameras = {&clumpCam.cam};
    g_matrixOptimizeCalls = 0;
    CHECK(RpWorldAddClump(&world, &clump.clump) == &world);
    CHECK(world.numClumpsInWorld == 1);
    CHECK(RpClumpGetWorld(&clump.clump) == &world);
    CHECK(RpAtomicGetWorld(&clumpAtomic.atomic) == &world);
    CHECK(RpLightGetWorld(&clumpLight.light) == &world);
    CHECK(RwCameraGetWorld(&clumpCam.cam) == &world);
    CHECK(g_matrixOptimizeCalls == 1);
    g_lastErrorCode = 0;
    CHECK(RpWorldAddClump(&world, &clump.clump) == nullptr);
    CHECK(g_lastErrorCode == 3);
    CHECK(g_lastErrorSet.pluginID == 0 && g_lastErrorSet.errorCode == 3);
    // Copy clump ext adds dst to src world.
    ClumpObj clump2;
    InitClump(clump2);
    g_clumpAtomics.clear();
    g_clumpLights.clear();
    g_clumpCameras.clear();
    FindReg("clump", 0x509)->copy(&clump2.clump, &clump.clump, 0, 0);
    CHECK(RpClumpGetWorld(&clump2.clump) == &world);
    CHECK(world.numClumpsInWorld == 2);
    world.currentClumpLink = &At<RwLLLink>(&clump2.clump, 0x40);
    CHECK(RpWorldRemoveClump(&world, &clump2.clump) == &world);
    CHECK(world.numClumpsInWorld == 1);
    CHECK(world.currentClumpLink !=
          &At<RwLLLink>(&clump2.clump, 0x40));
    g_clumpAtomics = {&clumpAtomic.atomic};
    g_clumpLights = {&clumpLight.light};
    g_clumpCameras = {&clumpCam.cam};
    CHECK(RpWorldRemoveClump(&world, &clump.clump) == &world);
    CHECK(world.numClumpsInWorld == 0);
    CHECK(RpAtomicGetWorld(&clumpAtomic.atomic) == nullptr);
    CHECK(RpLightGetWorld(&clumpLight.light) == nullptr);
    CHECK(RwCameraGetWorld(&clumpCam.cam) == nullptr);
    g_lastErrorCode = 0;
    CHECK(RpWorldRemoveClump(&world, &clump.clump) == nullptr);
    CHECK(g_lastErrorCode == 4);
    CHECK(FindReg("clump", 0x509)->dtor(&clump.clump, 0, 0) ==
          &clump.clump);

    // Camera sync over BSP + begin/end update chaining.
    InitCamera(cam);
    RpWorldAddCamera(&world, &cam.cam);
    world.rootSector = reinterpret_cast<RpSector*>(&plane);
    world.renderOrder = 2;
    cam.cam.frustumBoundBox = {{10, 10, 10}, {-10, -10, -10}};
    for (int i = 0; i < 6; i++) {
        cam.cam.frustumPlanes[i].plane = {{0, 0, 0}, 100};
        cam.cam.frustumPlanes[i].closestX = 0;
        cam.cam.frustumPlanes[i].closestY = 0;
        cam.cam.frustumPlanes[i].closestZ = 0;
    }
    At<RwFrame*>(&cam.cam, 0x8) = &g_frame;
    SetLtmPos(1, 0, 0); // cam x > plane value, renderOrder 2
    g_engineMallocCalls = 0;
    CHECK(cam.cam.object.sync(
              reinterpret_cast<RwObjectHasFrame*>(&cam.cam)) !=
          nullptr);
    CHECK(cam.ext.numSectors == 2);
    CHECK(cam.ext.numSectorsAlloc == 50);
    CHECK(g_engineMallocCalls == 1);
    // renderOrder 2 + camPos > value: left first, right pushed.
    CHECK(cam.ext.sectors[0] == &leafL);
    CHECK(cam.ext.sectors[1] == &leafR);
    g_seen.clear();
    CHECK(RwCameraForAllSectorsInFrustum(&cam.cam, SectorCb,
                                         nullptr) == &cam.cam);
    CHECK(g_seen.size() == 2);
    // Outside frustum plane: no sectors.
    cam.cam.frustumPlanes[0].plane = {{1, 0, 0}, -100};
    cam.cam.object.sync(reinterpret_cast<RwObjectHasFrame*>(&cam.cam));
    CHECK(cam.ext.numSectors == 0);
    cam.cam.frustumPlanes[0].plane = {{0, 0, 0}, 100};
    // Alloc failure: error 0x80000013 with size arg, abort.
    std::free(cam.ext.sectors);
    cam.ext.sectors = nullptr;
    cam.ext.numSectorsAlloc = 0;
    g_engineMallocFail = true;
    g_lastErrorCode = 0;
    cam.cam.object.sync(reinterpret_cast<RwObjectHasFrame*>(&cam.cam));
    CHECK(g_lastErrorCode == (int32)0x80000013);
    CHECK(g_lastErrorArg == 50 * 8);
    g_engineMallocFail = false;
    // Begin/end update.
    EAt<uint16>(0x10) = 5;
    CHECK(cam.cam.beginUpdate(&cam.cam) == &cam.cam);
    CHECK(EAt<RpWorld*>(0x8) == &world);
    CHECK(EAt<uint16>(0x10) == 6);
    CHECK(cam.cam.endUpdate(&cam.cam) == &cam.cam);
    CHECK(EAt<RpWorld*>(0x8) == nullptr);
    // Old sync failure / no world.
    cam.ext.oldSync = OldSyncFail;
    CHECK(cam.cam.object.sync(
              reinterpret_cast<RwObjectHasFrame*>(&cam.cam)) ==
          nullptr);
    cam.ext.oldSync = OldSync;
    RpWorldRemoveCamera(&world, &cam.cam);
    CHECK(cam.cam.object.sync(
              reinterpret_cast<RwObjectHasFrame*>(&cam.cam)) !=
          nullptr);

    // Clumps in frustum: dedupe + renderFrame bump.
    InitClump(clump);
    At<RpClumpCallBack>(&clump.clump, 0x50) = ClumpCb;
    AtomicObj frustumAtomic;
    InitAtomic(frustumAtomic);
    At<RpClump*>(&frustumAtomic.atomic, 0x58) = &clump.clump;
    world.rootSector = reinterpret_cast<RpSector*>(&leafL);
    RpWorldAddCamera(&world, &cam.cam);
    cam.ext.sectors = (RpWorldSector**)std::malloc(
        sizeof(RpWorldSector*) * 2);
    cam.ext.sectors[0] = &leafL;
    cam.ext.sectors[1] = &leafL; // same sector twice: dedupe
    cam.ext.numSectorsAlloc = 2;
    cam.ext.numSectors = 2;
    RpWorldAddAtomic(&world, &frustumAtomic.atomic);
    At<uint8>(&frustumAtomic.atomic, 0x2) = 1;
    g_sphere = {{0, 0, 0}, 1};
    At<RwObjectHasFrameSyncFunction>(&frustumAtomic.atomic, 0x20)(
        reinterpret_cast<RwObjectHasFrame*>(&frustumAtomic.atomic));
    EAt<uint16>(0x10) = 20;
    g_frustumTest = 1;
    g_seen.clear();
    CHECK(RwCameraForAllClumpsInFrustum(&cam.cam, nullptr) ==
          &cam.cam);
    CHECK(g_seen.size() == 1);
    CHECK(cam.cam.renderFrame == 21);
    CHECK(At<uint16>(&clump.clump, 0x58) == 21);
    g_frustumTest = 0;
    g_seen.clear();
    RwCameraForAllClumpsInFrustum(&cam.cam, nullptr);
    CHECK(g_seen.empty());
    g_frustumTest = 1;
    RpWorldRemoveAtomic(&world, &frustumAtomic.atomic);

    // Clumps not in frustum: rotation over clump list.
    InitWorld(world);
    g_sectorWorld = &world;
    ClumpObj c1, c2, c3;
    InitClump(c1);
    InitClump(c2);
    InitClump(c3);
    for (ClumpObj* c : {&c1, &c2, &c3}) {
        At<RpClumpCallBack>(&c->clump, 0x50) = ClumpCb;
        RpWorldAddClump(&world, &c->clump);
    }
    g_clumpAtomics.clear();
    g_clumpLights.clear();
    g_clumpCameras.clear();
    cam.cam.renderFrame = 99;
    At<uint16>(&c2.clump, 0x58) = 99; // in frustum: skipped
    world.currentClumpLink = &At<RwLLLink>(&c3.clump, 0x40);
    g_seen.clear();
    CHECK(RwCameraForAllClumpsNotInFrustum(&cam.cam, 10, nullptr) ==
          &cam.cam);
    CHECK(g_seen.size() == 2);
    // Count limits the walk (min(numClumps, count) links).
    world.currentClumpLink = &At<RwLLLink>(&c3.clump, 0x40);
    g_seen.clear();
    RwCameraForAllClumpsNotInFrustum(&cam.cam, 1, nullptr);
    CHECK(g_seen.size() <= 1);
    // Early stop leaves currentClumpLink at next link.
    At<RpClumpCallBack>(&c3.clump, 0x50) = ClumpCbStop;
    At<uint16>(&c2.clump, 0x58) = 0;
    world.currentClumpLink = &At<RwLLLink>(&c3.clump, 0x40);
    g_seen.clear();
    RwCameraForAllClumpsNotInFrustum(&cam.cam, 10, nullptr);
    CHECK(g_seen.size() == 1);
    RpWorldRemoveCamera(&world, &cam.cam);

    // Stream mesh/native wrappers via captured callbacks.
    RpGeometry geometry;
    std::memset(&geometry, 0, sizeof(geometry));
    RwStream* stream = reinterpret_cast<RwStream*>(0x777);
    const RegCall* geomMesh = FindReg("geometryStream", 0x50E);
    g_meshResult = reinterpret_cast<RpMeshHeader*>(0x888);
    CHECK(geomMesh->read(stream, 0, &geometry, 0, 0) == stream);
    CHECK(geometry.mesh == (void*)0x888);
    CHECK(g_meshArg1 == &geometry);
    CHECK(g_meshMatList ==
          reinterpret_cast<RpMaterialList*>(&geometry.materials));
    g_meshResult = nullptr;
    CHECK(geomMesh->read(stream, 0, &geometry, 0, 0) == nullptr);
    CHECK(geomMesh->write(stream, 0, &geometry, 0, 0) == stream);
    CHECK(geomMesh->getSize(&geometry, 0, 0) == 42);
    const RegCall* sectMesh = FindReg("sectorStream", 0x50E);
    g_meshResult = reinterpret_cast<RpMeshHeader*>(0x999);
    CHECK(sectMesh->read(stream, 0, &leafL, 0, 0) == stream);
    CHECK(leafL.mesh == (RpMeshHeader*)0x999);
    CHECK(g_meshArg1 == &world);
    CHECK(g_meshMatList == &world.matList);
    CHECK(sectMesh->write(stream, 0, &leafL, 0, 0) == stream);
    CHECK(sectMesh->getSize(&leafL, 0, 0) == 42);
    const RegCall* geomNative = FindReg("geometryStream", 0x510);
    const RegCall* sectNative = FindReg("sectorStream", 0x510);
    g_nativeOk = true;
    CHECK(geomNative->read(stream, 0, &geometry, 0, 0) == stream);
    CHECK(sectNative->read(stream, 0, &leafL, 0, 0) == stream);
    g_nativeOk = false;
    CHECK(geomNative->read(stream, 0, &geometry, 0, 0) == nullptr);
    CHECK(sectNative->read(stream, 0, &leafL, 0, 0) == nullptr);
    CHECK(geomNative->write(stream, 0, &geometry, 0, 0) == stream);
    CHECK(sectNative->write(stream, 0, &leafL, 0, 0) == stream);
    CHECK(geomNative->getSize(&geometry, 0, 0) == 43);
    CHECK(sectNative->getSize(&leafL, 0, 0) == 44);

    // RegisterExtensions failure: sign bit set, pipe not called.
    g_regs.clear();
    g_regFail = true;
    g_pipeAttachCalls = 0;
    CHECK(_rpWorldObjRegisterExtensions() == 0);
    CHECK(g_pipeAttachCalls == 0);
    g_regFail = false;
    g_regs.clear();
    CHECK(_rpWorldObjRegisterExtensions() == 1);

    if (failures == 0)
        std::printf("test_rw_world_obj: all checks passed\n");
    return failures ? 1 : 0;
}
