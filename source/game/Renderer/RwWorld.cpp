// RwWorld.cpp — RWMBR/SDK/world/baworld.cpp in the original.
// All 32 ledger symbols (0x2C5ABC..0x2C6E94) from the arm64
// disassembly/DWARF of the locked target. Status: reversed,
// NOT yet verified on device. TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI (see RwWorld.h for layouts,
// quirks and integration conflicts).

#include "RwWorld.h"

#include <cstring>

// RwPluginRegistry (plcore/batkreg.h:212, size 0x20, DWARF;
// completed here because RwTexture.h, which defines it, cannot
// be included next to RwWorldObj.h — dedupe at integration).
struct RwPluginRegEntry;
struct RwPluginRegistry {
    int32 sizeOfStruct;     // 0x00
    int32 origSizeOfStruct; // 0x04
    int32 maxSizeOfStruct;  // 0x08
    int32 staticAlloc;      // 0x0C
    RwPluginRegEntry* firstRegEntry; // 0x10
    RwPluginRegEntry* lastRegEntry;  // 0x18
};
VALIDATE_SIZE(RwPluginRegistry, 0x20);
VALIDATE_OFFSET(RwPluginRegistry, firstRegEntry, 0x10);

// worldTKList (baworld.cpp:193, 0x85BF90; initial .data bytes
// TERAMATI). sectorTKList is defined by basector.cpp.
extern "C" {
RwPluginRegistry worldTKList = {0xA8, 0xA8, 0, 0, nullptr,
                                nullptr};
}

// ---- externals (owning TUs not reversed yet unless noted;
// return types INFERENSI from the call sites, mangling
// TERAMATI) --------------------------------------------------
using PluginCtor = void* (*)(void*, int32, int32);
using PluginDtor = void* (*)(void*, int32, int32);
using PluginCopy = void* (*)(void*, const void*, int32, int32);
using PluginStreamRead = RwStream* (*)(RwStream*, int32, void*,
                                       int32, int32);
using PluginStreamWrite = RwStream* (*)(RwStream*, int32,
                                        const void*, int32, int32);
using PluginStreamSize = int32 (*)(const void*, int32, int32);

extern "C" int32 _rxPipelineGlobalsOffset; // 0x89A778

RwBool RxPipelineExecute(RxPipeline*, void*, int32);
RwBBox* RwBBoxInitialize(RwBBox*, const RwV3d*);
RwBBox* RwBBoxAddPoint(RwBBox*, const RwV3d*);
RwBool _rpMeshDestroy(RpMeshHeader*);
RpBuildMesh* _rpBuildMeshCreate(uint32);
void _rpBuildMeshAddTriangle(RpBuildMesh*, RpMaterial*, int32,
                             int32, int32);
RpMeshHeader* _rpMeshOptimise(RpBuildMesh*, uint32);
void _rpBuildMeshDestroy(RpBuildMesh*);
RpWorldSector* RpWorldSectorRender(RpWorldSector*);
RwSphere* RpAtomicGetWorldBoundingSphere(RpAtomic*);
RwBool RwCameraFrustumTestSphere(const RwCamera*, const RwSphere*);
void _rpMaterialListInitialize(RpMaterialList*);
void _rpMaterialListDeinitialize(RpMaterialList*);
void* _rwPluginRegistryInitObject(const RwPluginRegistry*, void*);
void* _rwPluginRegistryDeInitObject(const RwPluginRegistry*,
                                    void*);
int32 _rwPluginRegistryAddPlugin(RwPluginRegistry*, int32, uint32,
                                 PluginCtor, PluginDtor,
                                 PluginCopy);
int32 _rwPluginRegistryAddPluginStream(RwPluginRegistry*, uint32,
                                       PluginStreamRead,
                                       PluginStreamWrite,
                                       PluginStreamSize);
int32 _rwPluginRegistryAddPlgnStrmlwysCB(
    RwPluginRegistry*, uint32, int32 (*)(void*, int32, int32));
int32 _rwPluginRegistryAddPlgnStrmRightsCB(
    RwPluginRegistry*, uint32,
    int32 (*)(void*, int32, int32, uint32));
int32 _rwPluginRegistryGetPluginOffset(const RwPluginRegistry*,
                                       uint32);
RwBool RwResourcesFreeResEntry(RwResEntry*);
int32 _rwerror(int32, ...);
void RwErrorSet(RwError*);
int32 RwEngineRegisterPlugin(int32, uint32, PluginCtor, PluginDtor);
RwBool _rpClumpRegisterExtensions();
RwBool _rxWorldDevicePluginAttach();
RwBool _rpWorldPipelineOpen();
void _rpWorldPipelineClose();
RwFreeList* RwFreeListCreateAndPreallocateSpace(int32, int32, int32,
                                                int32, RwFreeList*);
RwBool RwFreeListDestroy(RwFreeList*);
void* _rpMaterialOpen(void*, int32, int32);
void* _rpMaterialClose(void*, int32, int32);
void* _rpMeshOpen(void*, int32, int32);
void* _rpMeshClose(void*, int32, int32);
void* _rpGeometryOpen(void*, int32, int32);
void* _rpGeometryClose(void*, int32, int32);
void* _rpClumpOpen(void*, int32, int32);
void* _rpClumpClose(void*, int32, int32);
void* _rpLightOpen(void*, int32, int32);
void* _rpLightClose(void*, int32, int32);
void* _rpSectorOpen(void*, int32, int32);
void* _rpSectorClose(void*, int32, int32);
void* _rpBinaryWorldOpen(void*, int32, int32);
void* _rpBinaryWorldClose(void*, int32, int32);

// ---- file statics (addresses TERAMATI) ----------------------
static RwFreeList _rpWorldListFreeList; // 0x89B1C0
static RwModuleInfo worldModule;        // 0x89B1F8

// ---- file-static forward declarations -----------------------
static RpWorldSector* WorldSectorRender(RpWorldSector*, void*);
static void WorldSectorDeinstanceAll(RpSector*);
static void WorldSectorDestroyRecurse(RpSector*);
static void* WorldOpen(void*, int32, int32);
static void* WorldClose(void*, int32, int32);

// ---- helpers -------------------------------------------------
namespace {

template <typename T>
T& At(void* base, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}

char* Engine() { return static_cast<char*>(RwEngineInstance); }
RwCamera*& CurrentCamera() { return At<RwCamera*>(Engine(), 0x0); }
RpWorld*& CurrentWorld() { return At<RpWorld*>(Engine(), 0x8); }
uint16& EngineRenderFrame() { return At<uint16>(Engine(), 0x10); }

template <typename Fn>
Fn EngineFn(int32 offset) {
    return At<Fn>(Engine(), offset);
}
using MallocFn = void* (*)(int32);
using FreeFn = void (*)(void*);
using FreeListAllocFn = void* (*)(RwFreeList*);
using FreeListFreeFn = void (*)(RwFreeList*, void*);

RpWorldGlobals* Module() {
    return reinterpret_cast<RpWorldGlobals*>(
        Engine() + worldModule.globalsOffset);
}

void InitList(RwLinkList& list) {
    list.link.next = &list.link;
    list.link.prev = &list.link;
}

// Iterative BSP walk exactly as the original: left subtree
// first, right pushed on a fixed 64-entry stack (0x200 bytes
// of stack in the binary; deeper trees overrun there too).
// leafFn returns false to stop the walk early.
template <typename LeafFn>
bool ForAllLeaves(RpSector* sector, LeafFn leafFn) {
    RpSector* stack[64];
    int32 sp = 0;
    for (;;) {
        while (sector->type >= 0) {
            auto* plane = reinterpret_cast<RpPlaneSector*>(sector);
            stack[++sp] = plane->rightSubTree;
            sector = plane->leftSubTree;
        }
        if (!leafFn(reinterpret_cast<RpWorldSector*>(sector)))
            return false;
        if (sp == 0)
            return true;
        sector = stack[sp--];
    }
}

} // namespace

// ---- sector render callback ---------------------------------
RpWorldSector* _rpSectorDefaultRenderCallBack(
    RpWorldSector* sector) { // 0x2C5ABC
    if (sector->numPolygons != 0) {
        RxPipeline* pipeline = sector->pipeline;
        if (!pipeline)
            pipeline = CurrentWorld()->pipeline;
        if (!pipeline)
            pipeline = At<RxPipeline*>(
                Engine() + _rxPipelineGlobalsOffset, 0x58);
        if (!RxPipelineExecute(pipeline, sector, 1))
            return nullptr;
    }
    return sector;
}

RwBool _rpWorldForAllGlobalLights(RpLightCallBack callBack,
                                  void* data) { // 0x2C5B2C
    RwLLLink* head = &CurrentWorld()->directionalLightList.link;
    for (RwLLLink* link = head->next; link != head;) {
        RwLLLink* next = link->next;
        auto* light = reinterpret_cast<RpLight*>(
            reinterpret_cast<char*>(link) - 0x50); // inWorld
        if (!callBack(light, data))
            break;
        link = next;
    }
    return 1; // quirk: always 1, even on early stop
}

RpWorldSector* _rpWorldSectorForAllLocalLights(
    RpWorldSector* sector, RpLightCallBack callBack,
    void* data) { // 0x2C5B8C
    RwLLLink* head = &sector->lightsInWorldSector.link;
    for (RwLLLink* link = head->next; link != head;) {
        auto* tie = reinterpret_cast<RpLightTie*>(link);
        link = link->next;
        if (tie->light && !callBack(tie->light, data))
            break;
    }
    return sector;
}

RwBool _rpWorldFindBBox(RpWorld* world, RwBBox* bbox) { // 0x2C5BF4
    bool first = true;
    ForAllLeaves(world->rootSector, [&](RpWorldSector* sector) {
        if (first) {
            RwBBoxInitialize(bbox, &sector->tightBoundingBox.inf);
            first = false;
        } else {
            RwBBoxAddPoint(bbox, &sector->tightBoundingBox.inf);
        }
        RwBBoxAddPoint(bbox, &sector->tightBoundingBox.sup);
        return true;
    });
    return 1;
}

RpWorld* _rpWorldSetupSectorBoundingBoxes(
    RpWorld* world) { // 0x2C5C98
    // Parallel fixed stacks as in the original: 64 boxes
    // (0x600 bytes) plus 64 sector pointers.
    RwBBox boxStack[64];
    RpSector* sectorStack[64];
    RwBBox box = world->boundingBox;
    RpSector* sector = world->rootSector;
    int32 sp = 0;
    for (;;) {
        while (sector->type >= 0) {
            auto* plane = reinterpret_cast<RpPlaneSector*>(sector);
            ++sp;
            sectorStack[sp] = plane->rightSubTree;
            boxStack[sp] = box;
            // type doubles as the byte offset of the split
            // axis inside RwV3d (0/4/8).
            At<float>(&boxStack[sp].inf, sector->type) =
                plane->rightValue;
            At<float>(&box.sup, sector->type) = plane->leftValue;
            sector = plane->leftSubTree;
        }
        reinterpret_cast<RpWorldSector*>(sector)->boundingBox =
            box;
        if (sp == 0)
            break;
        box = boxStack[sp];
        sector = sectorStack[sp];
        --sp;
    }
    return world;
}

// ---- registered-world list ----------------------------------
void _rpWorldRegisterWorld(RpWorld* world,
                           uint32 size) { // 0x2C5D5C
    auto* entry = static_cast<RpWorldListEntry*>(
        EngineFn<FreeListAllocFn>(0x268)(
            Module()->worldListFreeList));
    if (!entry)
        return;
    entry->world = world;
    entry->size = size;
    RwLLLink* head = &Module()->worldList.link;
    entry->link.next = head->next;
    entry->link.prev = head;
    head->next->prev = &entry->link;
    head->next = &entry->link;
}

void _rpWorldUnregisterWorld(RpWorld* world) { // 0x2C5DD8
    RwLLLink* head = &Module()->worldList.link;
    for (RwLLLink* link = head->next; link != head;
         link = link->next) {
        auto* entry = reinterpret_cast<RpWorldListEntry*>(
            reinterpret_cast<char*>(link) - 0x10);
        if (entry->world != world)
            continue;
        link->next->prev = link->prev;
        link->prev->next = link->next;
        EngineFn<FreeListFreeFn>(0x270)(
            Module()->worldListFreeList, entry);
        return;
    }
}

// ---- lock / unlock ------------------------------------------
RpWorld* RpWorldLock(RpWorld* world) { // 0x2C5E38
    ForAllLeaves(world->rootSector, [](RpWorldSector* sector) {
        if (sector->mesh) {
            _rpMeshDestroy(sector->mesh);
            sector->mesh = nullptr;
        }
        return true;
    });
    return world;
}

RpWorld* RpWorldUnlock(RpWorld* world) { // 0x2C5EBC
    bool ok = ForAllLeaves(
        world->rootSector, [&](RpWorldSector* sector) {
            if (sector->mesh)
                return true;
            RpBuildMesh* buildMesh =
                _rpBuildMeshCreate(sector->numPolygons);
            if (!buildMesh)
                return false;
            auto* polygons =
                static_cast<RpPolygon*>(sector->polygons);
            RpMaterial** materials = world->matList.materials +
                                     sector->matListWindowBase;
            for (int32 i = 0; i < sector->numPolygons; ++i) {
                const RpPolygon& polygon = polygons[i];
                _rpBuildMeshAddTriangle(
                    buildMesh, materials[polygon.matIndex],
                    polygon.vertIndex[0], polygon.vertIndex[1],
                    polygon.vertIndex[2]);
            }
            RpMeshHeader* mesh =
                _rpMeshOptimise(buildMesh, world->flags & 1);
            if (!mesh) {
                _rpBuildMeshDestroy(buildMesh);
                return false;
            }
            sector->mesh = mesh;
            return true;
        });
    return ok ? world : nullptr;
}

RpWorld* RpWorldSectorGetWorld(
    const RpWorldSector* sector) { // 0x2C5FD4
    RwLLLink* head = &Module()->worldList.link;
    for (RwLLLink* link = head->next; link != head;
         link = link->next) {
        auto* entry = reinterpret_cast<RpWorldListEntry*>(
            reinterpret_cast<char*>(link) - 0x10);
        RpWorld* world = entry->world;
        if (world->object.privateFlags & 1) {
            // Contiguous world: sector storage follows the
            // world block; the end check is inclusive (quirk).
            const char* begin =
                reinterpret_cast<const char*>(world);
            const char* ptr =
                reinterpret_cast<const char*>(sector);
            if (ptr >= begin && ptr <= begin + entry->size)
                return world;
            continue;
        }
        bool found = false;
        ForAllLeaves(world->rootSector,
                     [&](RpWorldSector* leaf) {
                         if (leaf == sector)
                             found = true;
                         // A null leaf aborts this world's
                         // walk in the original.
                         return !found && leaf != nullptr;
                     });
        if (found)
            return world;
    }
    return nullptr;
}

RpWorld* RpWorldForAllWorldSectors(
    RpWorld* world, RpWorldSectorCallBack callBack,
    void* data) { // 0x2C608C
    ForAllLeaves(world->rootSector, [&](RpWorldSector* sector) {
        return callBack(sector, data) != nullptr;
    });
    return world;
}

// ---- render --------------------------------------------------
RpWorld* RpWorldRender(RpWorld* world) { // 0x2C6114
    RwCameraForAllSectorsInFrustum(CurrentCamera(),
                                   WorldSectorRender, world);
    return world;
}

static RpWorldSector* WorldSectorRender(RpWorldSector* sector,
                                        void* /*data*/) {
    // 0x2C6158; data (the world) is never read (quirk).
    if (!RpWorldSectorRender(sector))
        return sector;
    RwLinkList* lists[2] = {&sector->collAtomicsInWorldSector,
                            &sector->noCollAtomicsInWorldSector};
    for (RwLinkList* list : lists) {
        RwLLLink* head = &list->link;
        for (RwLLLink* link = head->next; link != head;
             link = link->next) {
            RpAtomic* atomic =
                reinterpret_cast<RpTie*>(link)->apAtom;
            // object.flags bit 2 (renderable), renderFrame
            // +0x8C, renderCallBack +0x70 (TERAMATI offsets
            // past the canonical minimal RpAtomic).
            if (!(At<uint8>(atomic, 0x2) & 4))
                continue;
            if (At<uint16>(atomic, 0x8C) == EngineRenderFrame())
                continue;
            RwSphere* sphere =
                RpAtomicGetWorldBoundingSphere(atomic);
            if (RwCameraFrustumTestSphere(CurrentCamera(),
                                          sphere)) {
                auto renderCallBack =
                    At<RpAtomic* (*)(RpAtomic*)>(atomic, 0x70);
                renderCallBack(atomic);
            }
            At<uint16>(atomic, 0x8C) = EngineRenderFrame();
        }
    }
    return sector;
}

// ---- destroy -------------------------------------------------
RwBool RpWorldDestroy(RpWorld* world) { // 0x2C6288
    _rpWorldUnregisterWorld(world); // inlined in the original
    ForAllLeaves(world->rootSector, [](RpWorldSector* sector) {
        if (sector->mesh) {
            _rpMeshDestroy(sector->mesh);
            sector->mesh = nullptr;
        }
        return true;
    });
    _rpMaterialListDeinitialize(&world->matList);
    if (world->object.privateFlags & 1)
        WorldSectorDeinstanceAll(world->rootSector);
    else
        WorldSectorDestroyRecurse(world->rootSector);
    _rwPluginRegistryDeInitObject(&worldTKList, world);
    EngineFn<FreeFn>(0x250)(world);
    return 1;
}

namespace {

// Shared leaf teardown of DeinstanceAll/DestroyRecurse:
// repEntry, both atomic tie lists, light ties, plugin deinit.
void DeinstanceLeaf(RpWorldSector* sector) {
    if (sector->repEntry)
        RwResourcesFreeResEntry(sector->repEntry);
    RwLinkList* tieLists[2] = {
        &sector->collAtomicsInWorldSector,
        &sector->noCollAtomicsInWorldSector};
    for (RwLinkList* list : tieLists) {
        RwLLLink* head = &list->link;
        for (RwLLLink* link = head->next; link != head;) {
            RwLLLink* next = link->next;
            _rpTieDestroy(reinterpret_cast<RpTie*>(link));
            link = next;
        }
    }
    RwLLLink* head = &sector->lightsInWorldSector.link;
    for (RwLLLink* link = head->next; link != head;) {
        RwLLLink* next = link->next;
        _rpLightTieDestroy(reinterpret_cast<RpLightTie*>(link));
        link = next;
    }
    _rwPluginRegistryDeInitObject(&sectorTKList, sector);
}

void FreeField(void*& field) {
    if (field) {
        EngineFn<FreeFn>(0x250)(field);
        field = nullptr;
    }
}

} // namespace

static void WorldSectorDeinstanceAll(RpSector* sector) {
    // 0x2C63A8; type -2 is an empty sector, -1 a world sector.
    for (;;) {
        if (sector->type == -2)
            return;
        if (sector->type == -1) {
            DeinstanceLeaf(
                reinterpret_cast<RpWorldSector*>(sector));
            return;
        }
        auto* plane = reinterpret_cast<RpPlaneSector*>(sector);
        WorldSectorDeinstanceAll(plane->leftSubTree);
        sector = plane->rightSubTree;
    }
}

static void WorldSectorDestroyRecurse(RpSector* sector) {
    // 0x2C6484
    if (sector->type == -1) {
        auto* worldSector =
            reinterpret_cast<RpWorldSector*>(sector);
        DeinstanceLeaf(worldSector);
        FreeField(reinterpret_cast<void*&>(worldSector->vertices));
        FreeField(reinterpret_cast<void*&>(worldSector->normals));
        FreeField(
            reinterpret_cast<void*&>(worldSector->preLitLum));
        FreeField(worldSector->polygons);
        for (RwTexCoords*& texCoords : worldSector->texCoords)
            FreeField(reinterpret_cast<void*&>(texCoords));
    } else if (sector->type != -2) {
        auto* plane = reinterpret_cast<RpPlaneSector*>(sector);
        WorldSectorDestroyRecurse(plane->leftSubTree);
        plane->leftSubTree = nullptr;
        WorldSectorDestroyRecurse(plane->rightSubTree);
        plane->rightSubTree = nullptr;
    }
    EngineFn<FreeFn>(0x250)(sector);
}

// ---- sector render callback accessors -----------------------
RpWorld* RpWorldSetSectorRenderCallBack(
    RpWorld* world, RpSectorRenderCallBack callBack) {
    // 0x2C66F4; null restores the default.
    world->renderCallBack = reinterpret_cast<void*>(
        callBack ? callBack : _rpSectorDefaultRenderCallBack);
    return world;
}

RpSectorRenderCallBack RpWorldGetSectorRenderCallBack(
    const RpWorld* world) { // 0x2C670C
    return reinterpret_cast<RpSectorRenderCallBack>(
        world->renderCallBack);
}

// ---- create --------------------------------------------------
RpWorld* RpWorldCreate(RwBBox* bbox) { // 0x2C6714
    auto* world = static_cast<RpWorld*>(EngineFn<MallocFn>(0x248)(
        worldTKList.sizeOfStruct));
    if (!world) {
        RwError error{0, _rwerror(0x80000013,
                                  worldTKList.sizeOfStruct)};
        RwErrorSet(&error);
        return nullptr;
    }
    *reinterpret_cast<uint32*>(&world->object) = 7; // type
    world->object.parent = nullptr;
    _rpMaterialListInitialize(&world->matList);
    world->flags = 0;
    world->renderOrder = 2;

    auto* sector = static_cast<RpWorldSector*>(
        EngineFn<MallocFn>(0x248)(sectorTKList.sizeOfStruct));
    if (!sector) {
        // Quirk: the reported size is 4, not the sector size.
        RwError error{0, _rwerror(0x80000013, 4)};
        RwErrorSet(&error);
        EngineFn<FreeFn>(0x250)(world);
        return nullptr;
    }
    sector->type = -1;
    sector->mesh = nullptr;
    sector->matListWindowBase = 0;
    sector->numVertices = 0;
    sector->numPolygons = 0;
    sector->repEntry = nullptr;
    InitList(sector->collAtomicsInWorldSector);
    InitList(sector->noCollAtomicsInWorldSector);
    InitList(sector->lightsInWorldSector);
    std::memset(&sector->polygons, 0, 0x60);
    sector->boundingBox = *bbox;
    sector->tightBoundingBox = *bbox;
    sector->pipeline = nullptr;

    world->rootSector =
        reinterpret_cast<RpSector*>(sector);
    world->numTexCoordSets = 0;
    world->worldOrigin = {0.0f, 0.0f, 0.0f};
    world->boundingBox = *bbox;
    world->currentClumpLink = &world->clumpList.link;
    world->numClumpsInWorld = 0;
    InitList(world->clumpList);
    InitList(world->lightList);
    InitList(world->directionalLightList);
    world->renderCallBack = reinterpret_cast<void*>(
        _rpSectorDefaultRenderCallBack);
    world->pipeline = nullptr;

    // Inlined _rpWorldRegisterWorld; a failed entry allocation
    // is silently ignored (quirk).
    _rpWorldRegisterWorld(
        world, static_cast<uint32>(worldTKList.sizeOfStruct));
    _rwPluginRegistryInitObject(&worldTKList, world);
    _rwPluginRegistryInitObject(&sectorTKList, sector);
    if (!RpWorldUnlock(world)) {
        RpWorldDestroy(world);
        return nullptr;
    }
    return world;
}

RwBool RpWorldInstance(RpWorld* world) { // 0x2C696C
    if (world->flags & 0x1000000)
        return 1;
    world->flags |= 0x2000000;
    ForAllLeaves(world->rootSector, [](RpWorldSector* sector) {
        if (sector->repEntry)
            RwResourcesFreeResEntry(sector->repEntry);
        RpWorldSectorRender(sector);
        return true;
    });
    world->flags = (world->flags & ~0x3000000u) | 0x1000000;
    return 1;
}

// ---- ForAll --------------------------------------------------
RpWorld* RpWorldForAllClumps(RpWorld* world,
                             RpClumpCallBack callBack,
                             void* data) { // 0x2C6A14
    RwLLLink* head = &world->clumpList.link;
    for (RwLLLink* link = head->next; link != head;) {
        RwLLLink* next = link->next;
        auto* clump = reinterpret_cast<RpClump*>(
            reinterpret_cast<char*>(link) - 0x40); // inWorldLink
        if (!callBack(clump, data))
            break;
        link = next;
    }
    return world;
}

RpWorld* RpWorldForAllMaterials(RpWorld* world,
                                RpMaterialCallBack callBack,
                                void* data) { // 0x2C6A7C
    for (int32 i = 0; i < world->matList.numMaterials; ++i) {
        if (!callBack(world->matList.materials[i], data))
            break;
    }
    return world;
}

RpWorld* RpWorldForAllLights(RpWorld* world,
                             RpLightCallBack callBack,
                             void* data) { // 0x2C6AE4
    RwLinkList* lists[2] = {&world->directionalLightList,
                            &world->lightList};
    for (RwLinkList* list : lists) {
        RwLLLink* head = &list->link;
        for (RwLLLink* link = head->next; link != head;) {
            RwLLLink* next = link->next;
            auto* light = reinterpret_cast<RpLight*>(
                reinterpret_cast<char*>(link) - 0x50); // inWorld
            // Quirk: a null return stops the whole walk,
            // including the second list.
            if (!callBack(light, data))
                return world;
            link = next;
        }
    }
    return world;
}

// ---- plugin registry wrappers --------------------------------
int32 RpWorldRegisterPlugin(int32 size, uint32 pluginID,
                            PluginCtor ctor, PluginDtor dtor,
                            PluginCopy copy) { // 0x2C6B80
    return _rwPluginRegistryAddPlugin(&worldTKList, size, pluginID,
                                      ctor, dtor, copy);
}

int32 RpWorldRegisterPluginStream(
    uint32 pluginID, PluginStreamRead read,
    PluginStreamWrite write,
    PluginStreamSize getSize) { // 0x2C6BB8
    return _rwPluginRegistryAddPluginStream(
        &worldTKList, pluginID, read, write, getSize);
}

int32 RpWorldSetStreamAlwaysCallBack(
    uint32 pluginID,
    int32 (*callBack)(void*, int32, int32)) { // 0x2C6BE8
    return _rwPluginRegistryAddPlgnStrmlwysCB(&worldTKList,
                                              pluginID, callBack);
}

int32 RpWorldSetStreamRightsCallBack(
    uint32 pluginID,
    int32 (*callBack)(void*, int32, int32, uint32)) { // 0x2C6C08
    return _rwPluginRegistryAddPlgnStrmRightsCB(
        &worldTKList, pluginID, callBack);
}

int32 RpWorldGetPluginOffset(uint32 pluginID) { // 0x2C6C28
    return _rwPluginRegistryGetPluginOffset(&worldTKList,
                                            pluginID);
}

RwBool RpWorldValidatePlugins(RpWorld* /*world*/) { // 0x2C6C40
    return 1;
}

RwBool RpWorldPluginAttach() { // 0x2C6C48
    int32 result = RwEngineRegisterPlugin(
        0x8, 0x501, _rpMaterialOpen, _rpMaterialClose);
    result |= RwEngineRegisterPlugin(0x38, 0x502, _rpMeshOpen,
                                     _rpMeshClose);
    result |= RwEngineRegisterPlugin(0x8, 0x503, _rpGeometryOpen,
                                     _rpGeometryClose);
    result |= RwEngineRegisterPlugin(0x10, 0x504, _rpClumpOpen,
                                     _rpClumpClose);
    result |= RwEngineRegisterPlugin(0x8, 0x505, _rpLightOpen,
                                     _rpLightClose);
    result |= RwEngineRegisterPlugin(0, 0x50A, _rpSectorOpen,
                                     _rpSectorClose);
    result |= RwEngineRegisterPlugin(0x18, 0x507, WorldOpen,
                                     WorldClose);
    result |= RwEngineRegisterPlugin(0, 0x50B, _rpBinaryWorldOpen,
                                     _rpBinaryWorldClose);
    if (result < 0)
        return 0;
    if (!_rpWorldObjRegisterExtensions())
        return 0;
    if (!_rpClumpRegisterExtensions())
        return 0;
    return _rxWorldDevicePluginAttach() != 0;
}

// ---- module open/close ---------------------------------------
static void* WorldOpen(void* instance, int32 offset,
                       int32 /*size*/) { // 0x2C6D88
    worldModule.globalsOffset = offset;
    if (!_rpWorldPipelineOpen())
        return nullptr;
    RwFreeList* freeList = RwFreeListCreateAndPreallocateSpace(
        0x20, 8, 4, 1, &_rpWorldListFreeList);
    Module()->worldListFreeList = freeList;
    if (!freeList)
        return nullptr;
    InitList(Module()->worldList);
    ++worldModule.numInstances;
    return instance;
}

static void* WorldClose(void* instance, int32 /*offset*/,
                        int32 /*size*/) { // 0x2C6E28
    if (Module()->worldListFreeList) {
        RwFreeListDestroy(Module()->worldListFreeList);
        Module()->worldListFreeList = nullptr;
    }
    _rpWorldPipelineClose();
    --worldModule.numInstances;
    return instance;
}
