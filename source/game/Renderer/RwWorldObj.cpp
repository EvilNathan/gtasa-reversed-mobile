// RwWorldObj.cpp — RWMBR/SDK/world/baworobj.cpp in the original.
// All 62 ledger symbols (0x2C6E94..0x2C8F00) from the arm64
// disassembly/DWARF of the locked target. Status: reversed,
// NOT yet verified on device. TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI (see RwWorldObj.h for layouts,
// quirks and integration conflicts).

#include "RwWorldObj.h"

// ---- externals (owning TUs not reversed yet; return types
// INFERENSI from the call sites, mangling TERAMATI) -----------
using PluginCtor = void* (*)(void*, int32, int32);
using PluginDtor = void* (*)(void*, int32, int32);
using PluginCopy = void* (*)(void*, const void*, int32, int32);
using PluginStreamRead = RwStream* (*)(RwStream*, int32, void*,
                                       int32, int32);
using PluginStreamWrite = RwStream* (*)(RwStream*, int32,
                                        const void*, int32, int32);
using PluginStreamSize = int32 (*)(const void*, int32, int32);

int32 RwEngineRegisterPlugin(int32, uint32, PluginCtor, PluginDtor);
int32 RwCameraRegisterPlugin(int32, uint32, PluginCtor, PluginDtor,
                             PluginCopy);
int32 RpAtomicRegisterPlugin(int32, uint32, PluginCtor, PluginDtor,
                             PluginCopy);
int32 RpClumpRegisterPlugin(int32, uint32, PluginCtor, PluginDtor,
                            PluginCopy);
int32 RpLightRegisterPlugin(int32, uint32, PluginCtor, PluginDtor,
                            PluginCopy);
int32 RpGeometryRegisterPlugin(int32, uint32, PluginCtor, PluginDtor,
                               PluginCopy);
int32 RpWorldSectorRegisterPlugin(int32, uint32, PluginCtor,
                                  PluginDtor, PluginCopy);
int32 RpWorldRegisterPlugin(int32, uint32, PluginCtor, PluginDtor,
                            PluginCopy);
int32 RpGeometryRegisterPluginStream(uint32, PluginStreamRead,
                                     PluginStreamWrite,
                                     PluginStreamSize);
int32 RpWorldSectorRegisterPluginStream(uint32, PluginStreamRead,
                                        PluginStreamWrite,
                                        PluginStreamSize);
int32 RpAtomicRegisterPluginStream(uint32, PluginStreamRead,
                                   PluginStreamWrite,
                                   PluginStreamSize);
int32 RpWorldRegisterPluginStream(uint32, PluginStreamRead,
                                  PluginStreamWrite,
                                  PluginStreamSize);
RwStream* _rpReadAtomicRights(RwStream*, int32, void*, int32, int32);
RwStream* _rpWriteAtomicRights(RwStream*, int32, const void*, int32,
                               int32);
int32 _rpSizeAtomicRights(const void*, int32, int32);
RwStream* _rpReadWorldRights(RwStream*, int32, void*, int32, int32);
RwStream* _rpWriteWorldRights(RwStream*, int32, const void*, int32,
                              int32);
int32 _rpSizeWorldRights(const void*, int32, int32);
RwStream* _rpReadSectRights(RwStream*, int32, void*, int32, int32);
RwStream* _rpWriteSectRights(RwStream*, int32, const void*, int32,
                             int32);
int32 _rpSizeSectRights(const void*, int32, int32);
RwBool _rpWorldPipeAttach();
RwFreeList* RwFreeListCreateAndPreallocateSpace(int32, int32, int32,
                                                int32, RwFreeList*);
RwBool RwFreeListDestroy(RwFreeList*);
RwFrame* RwFrameUpdateObjects(RwFrame*);
RwMatrixTag* RwFrameGetLTM(RwFrame*);
RpMeshHeader* _rpMeshRead(RwStream*, const void*,
                          const RpMaterialList*);
RwStream* _rpMeshWrite(const RpMeshHeader*, const void*, RwStream*,
                       const RpMaterialList*);
int32 _rpMeshSize(const RpMeshHeader*, const void*);
RpGeometry* _rpGeometryNativeRead(RwStream*, RpGeometry*);
RwStream* _rpGeometryNativeWrite(RwStream*, const RpGeometry*);
int32 _rpGeometryNativeSize(const RpGeometry*);
RpWorldSector* _rpWorldSectorNativeRead(RwStream*, RpWorldSector*);
RwStream* _rpWorldSectorNativeWrite(RwStream*, const RpWorldSector*);
int32 _rpWorldSectorNativeSize(const RpWorldSector*);
RpWorld* RpWorldSectorGetWorld(const RpWorldSector*);
RwBool RwResourcesFreeResEntry(RwResEntry*);
RpClump* RpClumpForAllAtomics(RpClump*, RpAtomicCallBack, void*);
RpClump* RpClumpForAllLights(RpClump*, RpLightCallBack, void*);
RpClump* RpClumpForAllCameras(RpClump*, RwCameraCallBack, void*);
RwMatrixTag* RwMatrixOptimize(RwMatrixTag*,
                              const RwMatrixTolerance*);
int32 _rwerror(int32, ...);
void RwErrorSet(RwError*);
RwSphere* RpAtomicGetWorldBoundingSphere(RpAtomic*);
RwBool RwCameraFrustumTestSphere(const RwCamera*, const RwSphere*);
RpWorld* RpWorldForAllWorldSectors(RpWorld*, RpWorldSectorCallBack,
                                   void*);

// ---- file statics (addresses/initial values TERAMATI) -------
static int32 _rpTieFreeListBlockSize = 256;       // 0x85BFB0
static int32 _rpTieFreeListPreallocBlocks = 1;    // 0x85BFB4
static int32 _rpLightTieFreeListBlockSize = 32;   // 0x85BFB8
static int32 _rpLightTieFreeListPreallocBlocks = 1; // 0x85BFBC
static int32 cameraExtOffset;                     // 0x89B200
static int32 atomicExtOffset;                     // 0x89B204
static int32 clumpExtOffset;                      // 0x89B208
static int32 lightExtOffset;                      // 0x89B20C
static RwFreeList _rpTieFreeList;                 // 0x89B210
static RwFreeList _rpLightTieFreeList;            // 0x89B248
static RwModuleInfo worldObjModule;               // 0x89B280

// ---- file-static forward declarations -----------------------
static void* WorldObjectOpen(void*, int32, int32);
static void* WorldObjectClose(void*, int32, int32);
static void* WorldInitCameraExt(void*, int32, int32);
static void* WorldDeInitCameraExt(void*, int32, int32);
static void* WorldCopyCameraExt(void*, const void*, int32, int32);
static void* WorldInitAtomicExt(void*, int32, int32);
static void* WorldDeInitAtomicExt(void*, int32, int32);
static void* WorldCopyAtomicExt(void*, const void*, int32, int32);
static void* WorldInitClumpExt(void*, int32, int32);
static void* WorldDeInitClumpExt(void*, int32, int32);
static void* WorldCopyClumpExt(void*, const void*, int32, int32);
static void* WorldInitLightExt(void*, int32, int32);
static void* WorldDeInitLightExt(void*, int32, int32);
static void* WorldCopyLightExt(void*, const void*, int32, int32);
static RwStream* readGeometryMesh(RwStream*, int32, void*, int32,
                                  int32);
static RwStream* writeGeometryMesh(RwStream*, int32, const void*,
                                   int32, int32);
static int32 sizeGeometryMesh(const void*, int32, int32);
static RwStream* readSectorMesh(RwStream*, int32, void*, int32,
                                int32);
static RwStream* writeSectorMesh(RwStream*, int32, const void*,
                                 int32, int32);
static int32 sizeSectorMesh(const void*, int32, int32);
static RwStream* readGeometryNative(RwStream*, int32, void*, int32,
                                    int32);
static RwStream* writeGeometryNative(RwStream*, int32, const void*,
                                     int32, int32);
static int32 sizeGeometryNative(const void*, int32, int32);
static RwStream* readWorldSectorNative(RwStream*, int32, void*,
                                       int32, int32);
static RwStream* writeWorldSectorNative(RwStream*, int32,
                                        const void*, int32, int32);
static int32 sizeWorldSectorNative(const void*, int32, int32);
static RpAtomic* WorldAddClumpAtomic(RpAtomic*, void*);
static RpLight* WorldAddClumpLight(RpLight*, void*);
static RwCamera* WorldAddClumpCamera(RwCamera*, void*);
static RpAtomic* WorldRemoveClumpAtomic(RpAtomic*, void*);
static RpLight* WorldRemoveClumpLight(RpLight*, void*);
static RwCamera* WorldRemoveClumpCamera(RwCamera*, void*);
static RwObjectHasFrame* WorldCameraSync(RwObjectHasFrame*);
static RwCamera* WorldCameraBeginUpdate(RwCamera*);
static RwCamera* WorldCameraEndUpdate(RwCamera*);
static RwObjectHasFrame* WorldAtomicSync(RwObjectHasFrame*);
static RwObjectHasFrame* WorldLightSync(RwObjectHasFrame*);

// ---- helpers -------------------------------------------------
namespace {

template <typename T>
T& At(void* base, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
template <typename T>
const T& At(const void* base, int32 offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

char* Engine() { return static_cast<char*>(RwEngineInstance); }
RpWorld*& CurrentWorld() { return At<RpWorld*>(Engine(), 0x8); }
uint16& EngineRenderFrame() { return At<uint16>(Engine(), 0x10); }

template <typename Fn>
Fn EngineFn(int32 offset) {
    return At<Fn>(Engine(), offset);
}
using MallocFn = void* (*)(int32);
using FreeFn = void (*)(void*);
using ReallocFn = void* (*)(void*, int32);
using FreeListAllocFn = void* (*)(RwFreeList*);
using FreeListFreeFn = void (*)(RwFreeList*, void*);

RpWorldObjGlobals* Module() {
    return reinterpret_cast<RpWorldObjGlobals*>(
        Engine() + worldObjModule.globalsOffset);
}

RpWorldCameraExt* CameraExt(void* camera) {
    return reinterpret_cast<RpWorldCameraExt*>(
        static_cast<char*>(camera) + cameraExtOffset);
}
const RpWorldCameraExt* CameraExt(const void* camera) {
    return reinterpret_cast<const RpWorldCameraExt*>(
        static_cast<const char*>(camera) + cameraExtOffset);
}
RpWorldAtomicExt* AtomicExt(void* atomic) {
    return reinterpret_cast<RpWorldAtomicExt*>(
        static_cast<char*>(atomic) + atomicExtOffset);
}
const RpWorldAtomicExt* AtomicExt(const void* atomic) {
    return reinterpret_cast<const RpWorldAtomicExt*>(
        static_cast<const char*>(atomic) + atomicExtOffset);
}
RpWorldLightExt* LightExt(void* light) {
    return reinterpret_cast<RpWorldLightExt*>(
        static_cast<char*>(light) + lightExtOffset);
}
const RpWorldLightExt* LightExt(const void* light) {
    return reinterpret_cast<const RpWorldLightExt*>(
        static_cast<const char*>(light) + lightExtOffset);
}
RpWorld*& ClumpWorld(void* clump) {
    return *reinterpret_cast<RpWorld**>(static_cast<char*>(clump) +
                                        clumpExtOffset);
}
RpWorld* ClumpWorld(const void* clump) {
    return *reinterpret_cast<RpWorld* const*>(
        static_cast<const char*>(clump) + clumpExtOffset);
}

// Fields past the canonical minimal RpAtomic/RpClump/RwFrame.
RwFrame* FrameOf(void* object) { // object.object.parent
    return At<RwFrame*>(object, 0x8);
}
RwObjectHasFrameSyncFunction& SyncOf(void* object) {
    return At<RwObjectHasFrameSyncFunction>(object, 0x20);
}
RwResEntry* AtomicRepEntry(RpAtomic* atomic) {
    return At<RwResEntry*>(atomic, 0x28);
}
RpClump* AtomicClump(RpAtomic* atomic) {
    return At<RpClump*>(atomic, 0x58);
}
uint16& AtomicRenderFrame(RpAtomic* atomic) {
    return At<uint16>(atomic, 0x8C);
}
RwLinkList& AtomicSectors(RpAtomic* atomic) {
    return At<RwLinkList>(atomic, 0x90);
}
RwLLLink& ClumpInWorldLink(RpClump* clump) {
    return At<RwLLLink>(clump, 0x40);
}
RpClumpCallBack ClumpCallback(RpClump* clump) {
    return At<RpClumpCallBack>(clump, 0x50);
}
uint16& ClumpRenderFrame(RpClump* clump) {
    return At<uint16>(clump, 0x58);
}

void LinkRemove(RwLLLink* node) {
    node->next->prev = node->prev;
    node->prev->next = node->next;
}
void LinkAddHead(RwLinkList* list, RwLLLink* node) {
    node->next = list->link.next;
    node->prev = &list->link;
    list->link.next->prev = node;
    list->link.next = node;
}

// Sentinel-insertion list walk (TERAMATI in the ForAll*
// functions): a stack link is spliced after the current node
// before the callback so the callback may remove the node.
// fn returns false to stop early.
template <typename Fn>
inline bool ForAllNodes(RwLinkList* list, Fn fn) {
    RwLLLink iter;
    for (RwLLLink* node = list->link.next; node != &list->link;) {
        iter.next = node->next;
        iter.prev = node;
        node->next->prev = &iter;
        node->next = &iter;
        bool cont = fn(node);
        node = iter.next;
        iter.next->prev = iter.prev;
        iter.prev->next = iter.next;
        if (!cont)
            return false;
    }
    return true;
}

void FreeTie(RpTie* tie) {
    EngineFn<FreeListFreeFn>(0x270)(Module()->tieFreeList, tie);
}
void FreeLightTie(RpLightTie* tie) {
    EngineFn<FreeListFreeFn>(0x270)(Module()->lightTieFreeList, tie);
}

// _rpTieDestroy inlined (TERAMATI in deinit/remove/sync).
inline void DestroyAtomicTies(RpAtomic* atomic) {
    RwLinkList& list = AtomicSectors(atomic);
    for (RwLLLink* node = list.link.next; node != &list.link;) {
        RpTie* tie = reinterpret_cast<RpTie*>(
            reinterpret_cast<char*>(node) - 0x18);
        RwLLLink* next = node->next;
        if (tie->apAtom && tie->worldSector) {
            LinkRemove(&tie->lWorldSectorInAtomic);
            LinkRemove(&tie->lAtomicInWorldSector);
            FreeTie(tie);
        }
        node = next;
    }
}

// _rpLightTieDestroy inlined; no null checks (TERAMATI).
inline void DestroyLightTies(RpLight* light) {
    RwLinkList& list = light->WorldSectorsInLight;
    for (RwLLLink* node = list.link.next; node != &list.link;) {
        RpLightTie* tie = reinterpret_cast<RpLightTie*>(
            reinterpret_cast<char*>(node) - 0x18);
        RwLLLink* next = node->next;
        LinkRemove(&tie->WorldSectorInLight);
        LinkRemove(&tie->lightInWorldSector);
        FreeLightTie(tie);
        node = next;
    }
}

// Shared by RpWorldAddLight / WorldAddClumpLight /
// WorldCopyLightExt (TERAMATI identical bodies).
void AddLightToWorld(RpLight* light, RpWorld* world) {
    LightExt(light)->world = world;
    RwLinkList* list;
    if (static_cast<int8>(light->object.object.subType) >= 0) {
        list = &world->directionalLightList;
    } else {
        if (FrameOf(light))
            RwFrameUpdateObjects(FrameOf(light));
        list = &world->lightList;
    }
    LinkAddHead(list, &light->inWorld);
}

void ClearCameraExt(RwCamera* camera) {
    RpWorldCameraExt* ext = CameraExt(camera);
    if (ext->sectors)
        EngineFn<FreeFn>(0x250)(ext->sectors);
    ext->sectors = nullptr;
    ext->numSectorsAlloc = 0;
    ext->numSectors = 0;
    ext->world = nullptr;
}

void SetError(int32 code) {
    RwError error;
    error.pluginID = 0;
    error.errorCode = _rwerror(code);
    RwErrorSet(&error);
}

// BSP walk for WorldAtomicSync/WorldLightSync (TERAMATI):
// descend left when inf < leftValue, right when
// rightValue < sup, both when the box straddles.
template <typename Leaf>
inline void TraverseBBox(RpSector* root, const RwV3d& inf,
                  const RwV3d& sup, Leaf leaf) {
    RpSector* stack[64];
    int32 depth = 0;
    RpSector* sector = root;
    for (;;) {
        if (sector->type < 0) {
            leaf(reinterpret_cast<RpWorldSector*>(sector));
        } else {
            const RpPlaneSector* plane =
                reinterpret_cast<const RpPlaneSector*>(sector);
            int32 axis = sector->type >> 2;
            float infComp = reinterpret_cast<const float*>(&inf)[axis];
            float supComp = reinterpret_cast<const float*>(&sup)[axis];
            if (infComp < plane->leftValue) {
                if (plane->rightValue < supComp)
                    stack[++depth] = plane->rightSubTree;
                sector = plane->leftSubTree;
                continue;
            }
            if (plane->rightValue < supComp) {
                sector = plane->rightSubTree;
                continue;
            }
        }
        sector = stack[depth];
        if (--depth < 0)
            break;
    }
}

} // namespace

// ---- free-list create params --------------------------------
void RpTieSetFreeListCreateParams(int32 blockSize,
                                  int32 numBlocksToPrealloc) {
    _rpTieFreeListBlockSize = blockSize;
    _rpTieFreeListPreallocBlocks = numBlocksToPrealloc;
}

void RpLightTieSetFreeListCreateParams(int32 blockSize,
                                       int32 numBlocksToPrealloc) {
    _rpLightTieFreeListBlockSize = blockSize;
    _rpLightTieFreeListPreallocBlocks = numBlocksToPrealloc;
}

RwBool _rpLightTieDestroy(RpLightTie* tie) {
    LinkRemove(&tie->WorldSectorInLight);
    LinkRemove(&tie->lightInWorldSector);
    FreeLightTie(tie);
    return 1;
}

RwBool _rpTieDestroy(RpTie* tie) {
    // Null atom/sector: return 1 without unlink/free (quirk).
    if (!tie->apAtom || !tie->worldSector)
        return 1;
    LinkRemove(&tie->lWorldSectorInAtomic);
    LinkRemove(&tie->lAtomicInWorldSector);
    FreeTie(tie);
    return 1;
}

// ---- extension registration ---------------------------------
RwBool _rpWorldObjRegisterExtensions() {
    int32 result = RwEngineRegisterPlugin(0x10, 0x509,
                                          WorldObjectOpen,
                                          WorldObjectClose);
    cameraExtOffset = RwCameraRegisterPlugin(
        0x30, 0x509, WorldInitCameraExt, WorldDeInitCameraExt,
        WorldCopyCameraExt);
    result |= cameraExtOffset;
    atomicExtOffset = RpAtomicRegisterPlugin(
        0x10, 0x509, WorldInitAtomicExt, WorldDeInitAtomicExt,
        WorldCopyAtomicExt);
    result |= atomicExtOffset;
    clumpExtOffset = RpClumpRegisterPlugin(
        0x8, 0x509, WorldInitClumpExt, WorldDeInitClumpExt,
        WorldCopyClumpExt);
    result |= clumpExtOffset;
    lightExtOffset = RpLightRegisterPlugin(
        0x10, 0x509, WorldInitLightExt, WorldDeInitLightExt,
        WorldCopyLightExt);
    result |= lightExtOffset;
    result |= RpGeometryRegisterPlugin(0, 0x50E, nullptr, nullptr,
                                       nullptr);
    result |= RpWorldSectorRegisterPlugin(0, 0x50E, nullptr,
                                          nullptr, nullptr);
    result |= RpGeometryRegisterPluginStream(
        0x50E, readGeometryMesh, writeGeometryMesh,
        sizeGeometryMesh);
    result |= RpWorldSectorRegisterPluginStream(
        0x50E, readSectorMesh, writeSectorMesh, sizeSectorMesh);
    result |= RpGeometryRegisterPlugin(0, 0x510, nullptr, nullptr,
                                       nullptr);
    result |= RpWorldSectorRegisterPlugin(0, 0x510, nullptr,
                                          nullptr, nullptr);
    result |= RpGeometryRegisterPluginStream(
        0x510, readGeometryNative, writeGeometryNative,
        sizeGeometryNative);
    result |= RpWorldSectorRegisterPluginStream(
        0x510, readWorldSectorNative, writeWorldSectorNative,
        sizeWorldSectorNative);
    result |= RpAtomicRegisterPlugin(0, 0x1F, nullptr, nullptr,
                                     nullptr);
    result |= RpAtomicRegisterPluginStream(
        0x1F, _rpReadAtomicRights, _rpWriteAtomicRights,
        _rpSizeAtomicRights);
    result |= RpWorldRegisterPlugin(0, 0x1F, nullptr, nullptr,
                                    nullptr);
    result |= RpWorldRegisterPluginStream(
        0x1F, _rpReadWorldRights, _rpWriteWorldRights,
        _rpSizeWorldRights);
    result |= RpWorldSectorRegisterPlugin(0, 0x1F, nullptr,
                                          nullptr, nullptr);
    result |= RpWorldSectorRegisterPluginStream(
        0x1F, _rpReadSectRights, _rpWriteSectRights,
        _rpSizeSectRights);
    if (result < 0)
        return 0;
    return _rpWorldPipeAttach() != 0;
}

static void* WorldObjectOpen(void* instance, int32 offset,
                             int32 /*size*/) {
    worldObjModule.globalsOffset = offset;
    RpWorldObjGlobals* module =
        reinterpret_cast<RpWorldObjGlobals*>(
            static_cast<char*>(instance) + offset);
    module->tieFreeList = RwFreeListCreateAndPreallocateSpace(
        0x30, _rpTieFreeListBlockSize, 4,
        _rpTieFreeListPreallocBlocks, &_rpTieFreeList);
    if (!module->tieFreeList)
        return nullptr;
    module->lightTieFreeList = RwFreeListCreateAndPreallocateSpace(
        0x30, _rpLightTieFreeListBlockSize, 4,
        _rpLightTieFreeListPreallocBlocks, &_rpLightTieFreeList);
    if (!module->lightTieFreeList) {
        RwFreeListDestroy(module->tieFreeList);
        module->tieFreeList = nullptr;
        return nullptr;
    }
    At<uint16>(instance, 0x10) = 1; // renderFrame reset (quirk)
    worldObjModule.numInstances++;
    return instance;
}

static void* WorldObjectClose(void* instance, int32 /*offset*/,
                              int32 /*size*/) {
    // Uses the stored globalsOffset, not the argument (quirk).
    RpWorldObjGlobals* module = Module();
    if (module->lightTieFreeList) {
        RwFreeListDestroy(module->lightTieFreeList);
        module->lightTieFreeList = nullptr;
    }
    if (module->tieFreeList) {
        RwFreeListDestroy(module->tieFreeList);
        module->tieFreeList = nullptr;
    }
    worldObjModule.numInstances--;
    return instance;
}

// ---- camera extension ---------------------------------------
static void* WorldInitCameraExt(void* object, int32, int32) {
    RwCamera* camera = static_cast<RwCamera*>(object);
    RpWorldCameraExt* ext = CameraExt(camera);
    ext->sectors = nullptr;
    ext->numSectorsAlloc = 0;
    ext->numSectors = 0;
    ext->world = nullptr;
    ext->oldBeginUpdate = camera->beginUpdate;
    ext->oldEndUpdate = camera->endUpdate;
    ext->oldSync = camera->object.sync;
    camera->object.sync = WorldCameraSync;
    camera->beginUpdate = WorldCameraBeginUpdate;
    camera->endUpdate = WorldCameraEndUpdate;
    return object;
}

static void* WorldDeInitCameraExt(void* object, int32, int32) {
    RwCamera* camera = static_cast<RwCamera*>(object);
    RpWorldCameraExt* ext = CameraExt(camera);
    if (ext->sectors)
        EngineFn<FreeFn>(0x250)(ext->sectors);
    ext->sectors = nullptr;
    ext->numSectorsAlloc = 0;
    ext->numSectors = 0;
    // ext->world is not cleared (quirk).
    camera->beginUpdate = ext->oldBeginUpdate;
    camera->endUpdate = ext->oldEndUpdate;
    camera->object.sync = ext->oldSync;
    return object;
}

static void* WorldCopyCameraExt(void* dst, const void* src, int32,
                                int32) {
    RpWorldCameraExt* dstExt = CameraExt(dst);
    dstExt->sectors = nullptr;
    dstExt->numSectorsAlloc = 0;
    dstExt->numSectors = 0;
    RpWorld* world = CameraExt(src)->world;
    if (world) {
        if (FrameOf(dst))
            RwFrameUpdateObjects(FrameOf(dst));
        dstExt->world = world;
    }
    // Src world null: dst ext world untouched (quirk).
    return dst;
}

// ---- atomic extension ---------------------------------------
static void* WorldInitAtomicExt(void* object, int32, int32) {
    RpAtomic* atomic = static_cast<RpAtomic*>(object);
    RpWorldAtomicExt* ext = AtomicExt(atomic);
    ext->world = nullptr;
    AtomicRenderFrame(atomic) =
        static_cast<uint16>(EngineRenderFrame() - 1);
    ext->oldSync = SyncOf(atomic);
    SyncOf(atomic) = WorldAtomicSync;
    return object;
}

static void* WorldDeInitAtomicExt(void* object, int32, int32) {
    RpAtomic* atomic = static_cast<RpAtomic*>(object);
    DestroyAtomicTies(atomic);
    SyncOf(atomic) = AtomicExt(atomic)->oldSync;
    return object;
}

static void* WorldCopyAtomicExt(void* dst, const void*, int32,
                                int32) {
    return dst; // no-op (TERAMATI)
}

// ---- clump extension ----------------------------------------
static void* WorldInitClumpExt(void* object, int32, int32) {
    ClumpWorld(object) = nullptr;
    return object;
}

static void* WorldDeInitClumpExt(void* object, int32, int32) {
    return object; // no-op (TERAMATI)
}

static void* WorldCopyClumpExt(void* dst, const void* src, int32,
                               int32) {
    RpWorld* world = ClumpWorld(src);
    if (world)
        RpWorldAddClump(world, static_cast<RpClump*>(dst));
    return dst;
}

// ---- light extension ----------------------------------------
static void* WorldInitLightExt(void* object, int32, int32) {
    RpLight* light = static_cast<RpLight*>(object);
    RpWorldLightExt* ext = LightExt(light);
    ext->world = nullptr;
    ext->oldSync = light->object.sync;
    light->object.sync = WorldLightSync;
    return object;
}

static void* WorldDeInitLightExt(void* object, int32, int32) {
    RpLight* light = static_cast<RpLight*>(object);
    DestroyLightTies(light);
    // Old sync is NOT restored (quirk).
    return object;
}

static void* WorldCopyLightExt(void* dst, const void* src, int32,
                               int32) {
    RpWorld* world = LightExt(src)->world;
    if (world)
        AddLightToWorld(static_cast<RpLight*>(dst), world);
    return dst;
}

// ---- mesh / native stream plugins ---------------------------
static RwStream* readGeometryMesh(RwStream* stream, int32,
                                  void* object, int32, int32) {
    RpGeometry* geometry = static_cast<RpGeometry*>(object);
    RpMeshHeader* mesh = _rpMeshRead(
        stream, geometry,
        reinterpret_cast<const RpMaterialList*>(&geometry->materials));
    geometry->mesh = mesh;
    return mesh ? stream : nullptr;
}

static RwStream* writeGeometryMesh(RwStream* stream, int32,
                                   const void* object, int32,
                                   int32) {
    const RpGeometry* geometry =
        static_cast<const RpGeometry*>(object);
    return _rpMeshWrite(
        static_cast<const RpMeshHeader*>(geometry->mesh), geometry,
        stream,
        reinterpret_cast<const RpMaterialList*>(&geometry->materials));
}

static int32 sizeGeometryMesh(const void* object, int32, int32) {
    const RpGeometry* geometry =
        static_cast<const RpGeometry*>(object);
    return _rpMeshSize(
        static_cast<const RpMeshHeader*>(geometry->mesh), geometry);
}

static RwStream* readSectorMesh(RwStream* stream, int32,
                                void* object, int32, int32) {
    RpWorldSector* sector = static_cast<RpWorldSector*>(object);
    RpWorld* world = RpWorldSectorGetWorld(sector);
    RpMeshHeader* mesh = _rpMeshRead(stream, world, &world->matList);
    sector->mesh = mesh;
    return mesh ? stream : nullptr;
}

static RwStream* writeSectorMesh(RwStream* stream, int32,
                                 const void* object, int32, int32) {
    const RpWorldSector* sector =
        static_cast<const RpWorldSector*>(object);
    RpWorld* world = RpWorldSectorGetWorld(sector);
    return _rpMeshWrite(sector->mesh, world, stream,
                        &world->matList);
}

static int32 sizeSectorMesh(const void* object, int32, int32) {
    const RpWorldSector* sector =
        static_cast<const RpWorldSector*>(object);
    RpMeshHeader* mesh = sector->mesh;
    RpWorld* world = RpWorldSectorGetWorld(sector);
    return _rpMeshSize(mesh, world);
}

static RwStream* readGeometryNative(RwStream* stream, int32,
                                    void* object, int32, int32) {
    return _rpGeometryNativeRead(
               stream, static_cast<RpGeometry*>(object))
               ? stream
               : nullptr;
}

static RwStream* writeGeometryNative(RwStream* stream, int32,
                                     const void* object, int32,
                                     int32) {
    return _rpGeometryNativeWrite(
        stream, static_cast<const RpGeometry*>(object));
}

static int32 sizeGeometryNative(const void* object, int32, int32) {
    return _rpGeometryNativeSize(
        static_cast<const RpGeometry*>(object));
}

static RwStream* readWorldSectorNative(RwStream* stream, int32,
                                       void* object, int32,
                                       int32) {
    return _rpWorldSectorNativeRead(
               stream, static_cast<RpWorldSector*>(object))
               ? stream
               : nullptr;
}

static RwStream* writeWorldSectorNative(RwStream* stream, int32,
                                        const void* object, int32,
                                        int32) {
    return _rpWorldSectorNativeWrite(
        stream, static_cast<const RpWorldSector*>(object));
}

static int32 sizeWorldSectorNative(const void* object, int32,
                                   int32) {
    return _rpWorldSectorNativeSize(
        static_cast<const RpWorldSector*>(object));
}

// ---- camera in world ----------------------------------------
RpWorld* RpWorldAddCamera(RpWorld* world, RwCamera* camera) {
    if (FrameOf(camera))
        RwFrameUpdateObjects(FrameOf(camera));
    CameraExt(camera)->world = world;
    return world;
}

RpWorld* RpWorldRemoveCamera(RpWorld* world, RwCamera* camera) {
    if (!CameraExt(camera)->world)
        return nullptr;
    ClearCameraExt(camera);
    return world;
}

RpWorld* RwCameraGetWorld(const RwCamera* camera) {
    return CameraExt(camera)->world;
}

// ---- atomic in world ----------------------------------------
RpWorld* RpWorldAddAtomic(RpWorld* world, RpAtomic* atomic) {
    if (FrameOf(atomic))
        RwFrameUpdateObjects(FrameOf(atomic));
    AtomicExt(atomic)->world = world;
    return world;
}

RpWorld* RpWorldRemoveAtomic(RpWorld* world, RpAtomic* atomic) {
    if (AtomicRepEntry(atomic))
        RwResourcesFreeResEntry(AtomicRepEntry(atomic));
    DestroyAtomicTies(atomic);
    AtomicExt(atomic)->world = nullptr;
    return world;
}

RpWorld* RpAtomicGetWorld(const RpAtomic* atomic) {
    return AtomicExt(atomic)->world;
}

RpAtomic* RpAtomicForAllWorldSectors(RpAtomic* atomic,
                                     RpWorldSectorCallBack callBack,
                                     void* data) {
    RwLinkList& list = AtomicSectors(atomic);
    for (RwLLLink* node = list.link.next; node != &list.link;) {
        RpTie* tie = reinterpret_cast<RpTie*>(
            reinterpret_cast<char*>(node) - 0x18);
        RwLLLink* next = node->next;
        if (!callBack(tie->worldSector, data))
            break;
        node = next;
    }
    return atomic;
}

namespace {
bool ForAllSectorAtomics(RwLinkList* list, RpAtomicCallBack callBack,
                         void* data) {
    return ForAllNodes(list, [&](RwLLLink* node) {
        RpTie* tie = reinterpret_cast<RpTie*>(node);
        return !tie->apAtom || callBack(tie->apAtom, data);
    });
}
} // namespace

RpWorldSector* RpWorldSectorForAllAtomics(
    RpWorldSector* sector, RpAtomicCallBack callBack, void* data) {
    if (ForAllSectorAtomics(&sector->collAtomicsInWorldSector,
                            callBack, data))
        ForAllSectorAtomics(&sector->noCollAtomicsInWorldSector,
                            callBack, data);
    return sector;
}

RpWorldSector* RpWorldSectorForAllCollisionAtomics(
    RpWorldSector* sector, RpAtomicCallBack callBack, void* data) {
    ForAllSectorAtomics(&sector->collAtomicsInWorldSector, callBack,
                        data);
    return sector;
}

RpWorldSector* RpWorldSectorForAllLights(
    RpWorldSector* sector, RpLightCallBack callBack, void* data) {
    bool cont = ForAllNodes(
        &sector->lightsInWorldSector, [&](RwLLLink* node) {
            RpLightTie* tie = reinterpret_cast<RpLightTie*>(node);
            return !tie->light || callBack(tie->light, data);
        });
    if (!cont)
        return sector;
    RpWorld* world = RpWorldSectorGetWorld(sector);
    if (world) {
        ForAllNodes(&world->directionalLightList,
                    [&](RwLLLink* node) {
                        RpLight* light = reinterpret_cast<RpLight*>(
                            reinterpret_cast<char*>(node) - 0x50);
                        return callBack(light, data) != nullptr;
                    });
    }
    return sector;
}

// ---- clump in world -----------------------------------------
RpWorld* RpWorldAddClump(RpWorld* world, RpClump* clump) {
    if (ClumpWorld(clump)) {
        SetError(3);
        return nullptr;
    }
    LinkAddHead(&world->clumpList, &ClumpInWorldLink(clump));
    world->numClumpsInWorld++;
    ClumpWorld(clump) = world;
    RpClumpForAllAtomics(clump, WorldAddClumpAtomic, world);
    RpClumpForAllLights(clump, WorldAddClumpLight, world);
    RpClumpForAllCameras(clump, WorldAddClumpCamera, world);
    if (FrameOf(clump)) {
        RwMatrixOptimize(
            reinterpret_cast<RwMatrixTag*>(
                static_cast<char*>(static_cast<void*>(FrameOf(clump))) +
                0x20),
            nullptr);
        RwFrameUpdateObjects(FrameOf(clump));
    }
    return world;
}

static RpAtomic* WorldAddClumpAtomic(RpAtomic* atomic, void* data) {
    if (FrameOf(atomic))
        RwFrameUpdateObjects(FrameOf(atomic));
    AtomicExt(atomic)->world = static_cast<RpWorld*>(data);
    return atomic;
}

static RpLight* WorldAddClumpLight(RpLight* light, void* data) {
    AddLightToWorld(light, static_cast<RpWorld*>(data));
    return light;
}

static RwCamera* WorldAddClumpCamera(RwCamera* camera, void* data) {
    if (FrameOf(camera))
        RwFrameUpdateObjects(FrameOf(camera));
    CameraExt(camera)->world = static_cast<RpWorld*>(data);
    return camera;
}

RpWorld* RpWorldRemoveClump(RpWorld* world, RpClump* clump) {
    RpWorld* extWorld = ClumpWorld(clump);
    if (!extWorld) {
        SetError(4);
        return nullptr;
    }
    extWorld->numClumpsInWorld--;
    if (extWorld->currentClumpLink == &ClumpInWorldLink(clump))
        extWorld->currentClumpLink = ClumpInWorldLink(clump).next;
    LinkRemove(&ClumpInWorldLink(clump));
    RpClumpForAllAtomics(clump, WorldRemoveClumpAtomic, world);
    RpClumpForAllLights(clump, WorldRemoveClumpLight, world);
    RpClumpForAllCameras(clump, WorldRemoveClumpCamera, world);
    ClumpWorld(clump) = nullptr;
    return world;
}

static RpAtomic* WorldRemoveClumpAtomic(RpAtomic* atomic,
                                        void* data) {
    RpWorldAtomicExt* ext = AtomicExt(atomic);
    // Null check is on the extension pointer itself (quirk).
    if (!ext || ext->world != data)
        return atomic;
    if (AtomicRepEntry(atomic))
        RwResourcesFreeResEntry(AtomicRepEntry(atomic));
    DestroyAtomicTies(atomic);
    ext->world = nullptr;
    return atomic;
}

static RpLight* WorldRemoveClumpLight(RpLight* light, void* data) {
    RpWorldLightExt* ext = LightExt(light);
    if (!ext || ext->world != data)
        return light;
    ext->world = nullptr;
    DestroyLightTies(light);
    LinkRemove(&light->inWorld);
    return light;
}

static RwCamera* WorldRemoveClumpCamera(RwCamera* camera,
                                        void* data) {
    RpWorldCameraExt* ext = CameraExt(camera);
    if (!ext || !ext->world || ext->world != data)
        return camera;
    ClearCameraExt(camera);
    return camera;
}

// ---- frustum queries ----------------------------------------
RwCamera* RwCameraForAllSectorsInFrustum(
    RwCamera* camera, RpWorldSectorCallBack callBack, void* data) {
    RpWorldCameraExt* ext = CameraExt(camera);
    for (int32 i = 0; i < ext->numSectors; i++) {
        if (!callBack(ext->sectors[i], data))
            break;
    }
    return camera;
}

RpWorld* RpClumpGetWorld(const RpClump* clump) {
    return ClumpWorld(clump);
}

namespace {
bool ForAllClumpsInSectorList(RwLinkList* list, RwCamera* camera,
                              uint16 renderFrame, void* data,
                              bool nullCheckClump) {
    return ForAllNodes(list, [&](RwLLLink* node) {
        RpTie* tie = reinterpret_cast<RpTie*>(node);
        RpClump* clump = AtomicClump(tie->apAtom);
        if (nullCheckClump && !clump)
            return true;
        // noColl list dereferences clump unchecked (quirk).
        if (ClumpRenderFrame(clump) == renderFrame)
            return true;
        RwSphere* sphere =
            RpAtomicGetWorldBoundingSphere(tie->apAtom);
        if (!RwCameraFrustumTestSphere(camera, sphere))
            return true;
        RpClumpCallBack callBack = ClumpCallback(clump);
        ClumpRenderFrame(clump) = renderFrame;
        return callBack(clump, data) != nullptr;
    });
}
} // namespace

RwCamera* RwCameraForAllClumpsInFrustum(RwCamera* camera,
                                        void* data) {
    RpWorldCameraExt* ext = CameraExt(camera);
    if (!ext->world)
        return camera;
    uint16 renderFrame =
        static_cast<uint16>(EngineRenderFrame() + 1);
    EngineRenderFrame() = renderFrame;
    camera->renderFrame = renderFrame;
    for (int32 i = 0; i < ext->numSectors; i++) {
        RpWorldSector* sector = ext->sectors[i];
        if (!ForAllClumpsInSectorList(
                &sector->collAtomicsInWorldSector, camera,
                renderFrame, data, true))
            return camera;
        if (!ForAllClumpsInSectorList(
                &sector->noCollAtomicsInWorldSector, camera,
                renderFrame, data, false))
            return camera;
    }
    return camera;
}

RwCamera* RwCameraForAllClumpsNotInFrustum(RwCamera* camera,
                                           int32 count, void* data) {
    RpWorld* world = CameraExt(camera)->world;
    if (!world)
        return camera;
    int32 numClumps = world->numClumpsInWorld;
    RwLLLink* link = world->currentClumpLink;
    int32 todo = numClumps < count ? numClumps : count;
    if (todo != 0) {
        uint16 renderFrame = camera->renderFrame;
        for (int32 i = 0; i < todo; i++) {
            RwLLLink* next = link->next;
            if (link != &world->clumpList.link) {
                RpClump* clump = reinterpret_cast<RpClump*>(
                    reinterpret_cast<char*>(link) - 0x40);
                if (ClumpRenderFrame(clump) != renderFrame) {
                    world->currentClumpLink = next;
                    if (!ClumpCallback(clump)(clump, data))
                        return camera;
                }
            }
            link = next;
        }
    }
    world->currentClumpLink = link;
    return camera;
}

// ---- light in world -----------------------------------------
RpWorld* RpWorldAddLight(RpWorld* world, RpLight* light) {
    AddLightToWorld(light, world);
    return world;
}

RpWorld* RpWorldRemoveLight(RpWorld* world, RpLight* light) {
    LightExt(light)->world = nullptr;
    DestroyLightTies(light);
    LinkRemove(&light->inWorld);
    return world;
}

RpWorld* RpLightGetWorld(const RpLight* light) {
    return LightExt(light)->world;
}

RpLight* RpLightForAllWorldSectors(RpLight* light,
                                   RpWorldSectorCallBack callBack,
                                   void* data) {
    if (static_cast<int8>(light->object.object.subType) >= 0) {
        RpWorld* world = LightExt(light)->world;
        if (!world)
            return light;
        if (!RpWorldForAllWorldSectors(world, callBack, data))
            return nullptr;
        return light;
    }
    RwLinkList& list = light->WorldSectorsInLight;
    for (RwLLLink* node = list.link.next; node != &list.link;) {
        RpLightTie* tie = reinterpret_cast<RpLightTie*>(
            reinterpret_cast<char*>(node) - 0x18);
        RwLLLink* next = node->next;
        if (!callBack(tie->sect, data))
            break;
        node = next;
    }
    return light;
}

// ---- sync callbacks -----------------------------------------
static RwObjectHasFrame* WorldCameraSync(RwObjectHasFrame* object) {
    RwCamera* camera = reinterpret_cast<RwCamera*>(object);
    RpWorldCameraExt* ext = CameraExt(camera);
    if (!ext->oldSync(object))
        return nullptr;
    RpWorld* world = ext->world;
    if (!world)
        return object;
    RwMatrixTag* ltm = RwFrameGetLTM(FrameOf(camera));
    RwV3d camPos = At<RwV3d>(ltm, 0x30);
    RwBBox frustumBox = camera->frustumBoundBox;
    int32 renderOrder = world->renderOrder;
    int32 numSectors = 0;
    RpSector* stack[64];
    int32 depth = 0;
    RpSector* sector = world->rootSector;
    for (;;) {
        if (sector->type < 0) {
            RpWorldSector* worldSector =
                reinterpret_cast<RpWorldSector*>(sector);
            bool outside = false;
            for (int32 i = 0; i < 6; i++) {
                const RwFrustumPlane& plane =
                    camera->frustumPlanes[i];
                const float* bbox = &worldSector->boundingBox.sup.x;
                float cornerX = bbox[plane.closestX * 3];
                float cornerY = bbox[plane.closestY * 3 + 1];
                float cornerZ = bbox[plane.closestZ * 3 + 2];
                float dist =
                    plane.plane.normal.x * cornerX +
                    plane.plane.normal.y * cornerY +
                    plane.plane.normal.z * cornerZ -
                    plane.plane.distance;
                if (dist > 0.0f) {
                    outside = true;
                    break;
                }
            }
            if (!outside) {
                if (numSectors >= ext->numSectorsAlloc) {
                    int32 size = (ext->numSectorsAlloc + 0x32) * 8;
                    RpWorldSector** sectors;
                    if (ext->sectors)
                        sectors = static_cast<RpWorldSector**>(
                            EngineFn<ReallocFn>(0x258)(ext->sectors,
                                                       size));
                    else
                        sectors = static_cast<RpWorldSector**>(
                            EngineFn<MallocFn>(0x248)(size));
                    if (!sectors) {
                        RwError error;
                        error.pluginID = 0;
                        error.errorCode =
                            _rwerror(0x80000013, size);
                        RwErrorSet(&error);
                        break;
                    }
                    ext->sectors = sectors;
                    ext->numSectorsAlloc += 0x32;
                }
                ext->sectors[numSectors++] = worldSector;
            }
        } else {
            const RpPlaneSector* plane =
                reinterpret_cast<const RpPlaneSector*>(sector);
            int32 axis = sector->type >> 2;
            float infComp =
                reinterpret_cast<const float*>(&frustumBox.inf)[axis];
            float supComp =
                reinterpret_cast<const float*>(&frustumBox.sup)[axis];
            float diff1 = infComp - plane->leftValue;
            float diff2 = plane->rightValue - supComp;
            if (diff1 < 0.0f && diff2 < 0.0f) {
                float camComp =
                    reinterpret_cast<const float*>(&camPos)[axis];
                bool ne = (renderOrder == 2) !=
                          (camComp > plane->value);
                stack[++depth] =
                    ne ? plane->leftSubTree : plane->rightSubTree;
                sector =
                    ne ? plane->rightSubTree : plane->leftSubTree;
            } else {
                sector = diff1 < 0.0f ? plane->leftSubTree
                                      : plane->rightSubTree;
            }
            continue;
        }
        sector = stack[depth];
        if (--depth < 0)
            break;
    }
    ext->numSectors = numSectors;
    return object;
}

static RwCamera* WorldCameraBeginUpdate(RwCamera* camera) {
    RpWorldCameraExt* ext = CameraExt(camera);
    CurrentWorld() = ext->world;
    EngineRenderFrame() =
        static_cast<uint16>(EngineRenderFrame() + 1);
    return ext->oldBeginUpdate(camera);
}

static RwCamera* WorldCameraEndUpdate(RwCamera* camera) {
    CurrentWorld() = nullptr;
    return CameraExt(camera)->oldEndUpdate(camera);
}

static RwObjectHasFrame* WorldAtomicSync(RwObjectHasFrame* object) {
    RpAtomic* atomic = reinterpret_cast<RpAtomic*>(object);
    RpWorldAtomicExt* ext = AtomicExt(atomic);
    if (!ext->oldSync(object))
        return nullptr;
    RpWorld* world = ext->world;
    if (!world)
        return object;
    DestroyAtomicTies(atomic);
    RwSphere* sphere = RpAtomicGetWorldBoundingSphere(atomic);
    RwV3d inf = {sphere->center.x - sphere->radius,
                 sphere->center.y - sphere->radius,
                 sphere->center.z - sphere->radius};
    RwV3d sup = {sphere->center.x + sphere->radius,
                 sphere->center.y + sphere->radius,
                 sphere->center.z + sphere->radius};
    TraverseBBox(world->rootSector, inf, sup,
                 [&](RpWorldSector* sector) {
                     // Alloc failure unchecked (quirk).
                     RpTie* tie = static_cast<RpTie*>(
                         EngineFn<FreeListAllocFn>(0x268)(
                             Module()->tieFreeList));
                     tie->worldSector = sector;
                     tie->apAtom = atomic;
                     RwLinkList* list =
                         (At<uint8>(atomic, 0x2) & 1)
                             ? &sector->collAtomicsInWorldSector
                             : &sector->noCollAtomicsInWorldSector;
                     LinkAddHead(list, &tie->lAtomicInWorldSector);
                     LinkAddHead(&AtomicSectors(atomic),
                                 &tie->lWorldSectorInAtomic);
                 });
    return object;
}

static RwObjectHasFrame* WorldLightSync(RwObjectHasFrame* object) {
    RpLight* light = reinterpret_cast<RpLight*>(object);
    RpWorldLightExt* ext = LightExt(light);
    if (!ext->oldSync(object)) {
        // Error + return light, unlike camera/atomic (quirk).
        SetError(0x80000016);
        return object;
    }
    if (static_cast<int8>(light->object.object.subType) >= 0)
        return object;
    RpWorld* world = ext->world;
    if (!world)
        return object;
    RwFrame* frame = FrameOf(light);
    if (!frame)
        return object;
    DestroyLightTies(light);
    RwMatrixTag* ltm = RwFrameGetLTM(frame);
    RwV3d pos = At<RwV3d>(ltm, 0x30);
    float radius = light->radius;
    RwV3d inf = {pos.x - radius, pos.y - radius, pos.z - radius};
    RwV3d sup = {pos.x + radius, pos.y + radius, pos.z + radius};
    TraverseBBox(world->rootSector, inf, sup,
                 [&](RpWorldSector* sector) {
                     RpLightTie* tie = static_cast<RpLightTie*>(
                         EngineFn<FreeListAllocFn>(0x268)(
                             Module()->lightTieFreeList));
                     tie->sect = sector;
                     tie->light = light;
                     LinkAddHead(&sector->lightsInWorldSector,
                                 &tie->lightInWorldSector);
                     LinkAddHead(&light->WorldSectorsInLight,
                                 &tie->WorldSectorInLight);
                 });
    return object;
}
