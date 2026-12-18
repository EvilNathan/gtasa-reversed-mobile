// RwClump.cpp — see RwClump.h. Bodies from the arm64
// disassembly of RWMBR/SDK/world/baclump.cpp in the locked
// target (0x2B9A3C..0x2BC29C). Status: reversed, NOT verified.

#include "RwClump.h"

// File-static forward declarations (moved from RwClump.h;
// definitions below in this TU).
static void ClumpTidyDestroyClump(void* clump, void* data);  // 0x2B9E28
static void ClumpTidyDestroyAtomic(void* atomic, void* data); // 0x2B9E2C
static void* ClumpInitCameraExt(void* object, int32 offset,
                                int32 size);            // 0x2B9FC8
static void* ClumpDeInitCameraExt(void* object, int32 offset,
                                  int32 size);          // 0x2B9FE0
static void* ClumpInitLightExt(void* object, int32 offset,
                               int32 size);             // 0x2B9FE4
static void* ClumpDeInitLightExt(void* object, int32 offset,
                                 int32 size);           // 0x2B9FFC
static RwObjectHasFrame* AtomicSync(RwObjectHasFrame* object);
                                                        // 0x2BA710
static RpClump* ClumpCallBack(RpClump* clump, void* data); // 0x2BAC78
static rpGeometryList* GeometryListInitialize(
    rpGeometryList* geometryList, RpClump* clump);      // 0x2BAF5C
static RpAtomic* ClumpAtomicStreamWrite(RpAtomic* atomic,
                                        void* data);    // 0x2BB0C4
static RpAtomic* ClumpAtomicStreamRead(
    RwStream* stream, rwFrameList* frameList,
    rpGeometryList* geometryList);                      // 0x2BB6E8

#if defined(__GNUC__) && !defined(__clang__)
#define RWCLUMP_NOINLINE __attribute__((noinline, noclone))
#else
#define RWCLUMP_NOINLINE __attribute__((noinline))
#endif

// --- externals (not yet reversed; exact original mangling) ---
extern "C" void* RwEngineInstance;          // 0x89A358
extern "C" int32 _rxPipelineGlobalsOffset;  // 0x89A778

struct RpWorld;
RwBool RpGeometryDestroy(RpGeometry* geometry);
RpGeometry* _rpGeometryAddRef(RpGeometry* geometry);
RpGeometry* RpGeometryCreateSpace(float radius);
int32 RpGeometryStreamGetSize(const RpGeometry* geometry);
const RpGeometry* RpGeometryStreamWrite(const RpGeometry* geometry,
                                        RwStream* stream);
RpGeometry* RpGeometryStreamRead(RwStream* stream);
void RwResourcesFreeResEntry(RwResEntry* entry);
RwFrame* RwFrameCreate();
RwBool RwFrameDestroy(RwFrame* frame);
RwBool RwFrameDestroyHierarchy(RwFrame* frame);
RwFrame* _rwFrameCloneAndLinkClones(RwFrame* frame);
void _rwFramePurgeClone(RwFrame* frame);
void RwFrameUpdateObjects(RwFrame* frame);
RwMatrixTag* RwFrameGetLTM(RwFrame* frame);
RwBool RwFrameDirty(const RwFrame* frame);
void _rwObjectHasFrameSetFrame(void* object, RwFrame* frame);
void _rwObjectHasFrameReleaseFrame(void* object);
RpWorld* RpAtomicGetWorld(const RpAtomic* atomic);
RwBool RpLightDestroy(RpLight* light);
int32 RpLightStreamGetSize(const RpLight* light);
const RpLight* RpLightStreamWrite(const RpLight* light,
                                  RwStream* stream);
RpLight* RpLightStreamRead(RwStream* stream);
int32 RpLightRegisterPlugin(int32 size, uint32 pluginID,
                            RwPluginObjectConstructor constructCB,
                            RwPluginObjectDestructor destructCB,
                            RwPluginObjectCopy copyCB);
RwBool RwCameraDestroy(RwCamera* camera);
int32 RwCameraStreamGetSize(const RwCamera* camera);
const RwCamera* RwCameraStreamWrite(const RwCamera* camera,
                                    RwStream* stream);
RwCamera* RwCameraStreamRead(RwStream* stream);
int32 RwCameraRegisterPlugin(int32 size, uint32 pluginID,
                             RwPluginObjectConstructor constructCB,
                             RwPluginObjectDestructor destructCB,
                             RwPluginObjectCopy copyCB);
uint32 RwStreamRead(RwStream* stream, void* buffer, uint32 length);
RwStream* RwStreamWrite(RwStream* stream, const void* buffer,
                        uint32 length);
RwStream* RwStreamReadInt32(RwStream* stream, int32* ints,
                            uint32 numBytes);
RwStream* RwStreamWriteInt32(RwStream* stream, const int32* ints,
                             uint32 numBytes);
RwBool RwStreamFindChunk(RwStream* stream, uint32 type,
                         uint32* length, uint32* version);
RwStream* _rwStreamWriteVersionedChunkHeader(RwStream* stream,
                                             int32 type, int32 size,
                                             uint32 version,
                                             uint32 buildNum);
void* RwMemLittleEndian32(void* mem, uint32 size);
void* RwMemNative32(void* mem, uint32 size);
void _rwPluginRegistryInitObject(const RwPluginRegistry* registry,
                                 void* object);
void _rwPluginRegistryDeInitObject(const RwPluginRegistry* registry,
                                   void* object);
void _rwPluginRegistryCopyObject(const RwPluginRegistry* registry,
                                 void* dst, const void* src);
int32 _rwPluginRegistryGetSize(const RwPluginRegistry* registry,
                               const void* object);
RwStream* _rwPluginRegistryWriteDataChunks(
    const RwPluginRegistry* registry, RwStream* stream,
    const void* object);
RwStream* _rwPluginRegistryReadDataChunks(
    const RwPluginRegistry* registry, RwStream* stream, void* object);
void _rwPluginRegistryInvokeRights(const RwPluginRegistry* registry,
                                   uint32 pluginID, void* object,
                                   uint32 extraData);
int32 _rwPluginRegistryAddPlugin(RwPluginRegistry* registry,
                                 int32 size, uint32 pluginID,
                                 RwPluginObjectConstructor constructCB,
                                 RwPluginObjectDestructor destructCB,
                                 RwPluginObjectCopy copyCB);
RwBool _rwPluginRegistryAddPluginStream(
    RwPluginRegistry* registry, uint32 pluginID,
    RwPluginDataChunkReadCallBack readCB,
    RwPluginDataChunkWriteCallBack writeCB,
    RwPluginDataChunkGetSizeCallBack getSizeCB);
RwBool _rwPluginRegistryAddPlgnStrmlwysCB(
    RwPluginRegistry* registry, uint32 pluginID,
    RwPluginDataChunkAlwaysCallBack alwaysCB);
RwBool _rwPluginRegistryAddPlgnStrmRightsCB(
    RwPluginRegistry* registry, uint32 pluginID,
    RwPluginDataChunkRightsCallBack rightsCB);
int32 _rwPluginRegistryGetPluginOffset(
    const RwPluginRegistry* registry, uint32 pluginID);
RwFreeList* RwFreeListCreateAndPreallocateSpace(
    int32 entrySize, int32 entriesPerBlock, int32 alignment,
    int32 numBlocksToPrealloc, RwFreeList* freeList);
void RwFreeListDestroy(RwFreeList* freeList);
void RwFreeListForAllUsed(RwFreeList* freeList,
                          void (*callBack)(void*, void*), void* data);
rwFrameList* _rwFrameListInitialize(rwFrameList* frameList,
                                    RwFrame* frame);
void _rwFrameListDeinitialize(rwFrameList* frameList);
int32 _rwFrameListStreamGetSize(const rwFrameList* frameList);
const rwFrameList* _rwFrameListStreamWrite(
    const rwFrameList* frameList, RwStream* stream);
rwFrameList* _rwFrameListStreamRead(RwStream* stream,
                                    rwFrameList* frameList);
RwBool _rwFrameListFindFrame(const rwFrameList* frameList,
                             const RwFrame* frame, int32* index);
RwBool RxPipelineExecute(RxPipeline* pipeline, void* data,
                         int32 hint);
RwV3d* RwV3dTransformPoints(RwV3d* pointsOut, const RwV3d* pointsIn,
                            int32 numPoints,
                            const RwMatrixTag* matrix);
float _rwSqrt(float num);
void RwErrorSet(RwError* error);
int32 _rwerror(int32 code, ...);

// --- module state (TERAMATI addresses/initial values) ---
namespace {
struct PluginRegistryStorage { // RwPluginRegistry, size 0x20
    int32 sizeOfStruct;
    int32 origSizeOfStruct;
    int32 maxSizeOfStruct;
    int32 staticAlloc;
    void* firstRegEntry;
    void* lastRegEntry;
};
VALIDATE_SIZE(PluginRegistryStorage, 0x20);
} // namespace
static PluginRegistryStorage atomicTKList = {0xA8, 0xA8, 0, 0,
                                             nullptr, nullptr};
static PluginRegistryStorage clumpTKList = {0x60, 0x60, 0, 0,
                                            nullptr, nullptr};
static int32 _rpAtomicFreeListBlockSize = 128;
static int32 _rpAtomicFreeListPreallocBlocks = 1;
static int32 _rpClumpFreeListBlockSize = 128;
static int32 _rpClumpFreeListPreallocBlocks = 1;
alignas(8) static unsigned char _rpAtomicFreeList[0x38];
alignas(8) static unsigned char _rpClumpFreeList[0x38];
static int32 _rpClumpCameraExtOffset;
static int32 _rpClumpLightExtOffset;
static int32 lastSeenRightsPluginId;
static int32 lastSeenExtraData;
namespace {
struct RwModuleInfo { // split into .0/.1 in the binary
    int32 globalsOffset;
    int32 numInstances;
};
struct ClumpGlobals {
    RwFreeList* atomicFreeList; // 0x00
    RwFreeList* clumpFreeList;  // 0x08
};
} // namespace
static RwModuleInfo clumpModule;

// --- offset field access (layouts in RwClump.h) ---
template <typename T>
static T& At(void* base, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
template <typename T>
static const T& At(const void* base, int32 offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

static RwPluginRegistry* AtomicRegistry() {
    return reinterpret_cast<RwPluginRegistry*>(&atomicTKList);
}
static RwPluginRegistry* ClumpRegistry() {
    return reinterpret_cast<RwPluginRegistry*>(&clumpTKList);
}
static char* Engine() {
    return static_cast<char*>(RwEngineInstance);
}
template <typename Fn>
static Fn EngineFn(int32 offset) {
    return *reinterpret_cast<Fn*>(Engine() + offset);
}
using MallocFn = void* (*)(uint64 size);
using FreeFn = void (*)(void* mem);
using FreeListAllocFn = void* (*)(RwFreeList* freeList);
using FreeListFreeFn = void (*)(RwFreeList* freeList, void* entry);
static ClumpGlobals* ModuleGlobals() {
    return reinterpret_cast<ClumpGlobals*>(Engine() +
                                           clumpModule.globalsOffset);
}
static RpAtomic* AllocAtomic() {
    return static_cast<RpAtomic*>(EngineFn<FreeListAllocFn>(0x268)(
        ModuleGlobals()->atomicFreeList));
}
static RpClump* AllocClump() {
    return static_cast<RpClump*>(EngineFn<FreeListAllocFn>(0x268)(
        ModuleGlobals()->clumpFreeList));
}
static void FreeAtomic(RpAtomic* atomic) {
    EngineFn<FreeListFreeFn>(0x270)(ModuleGlobals()->atomicFreeList,
                                    atomic);
}
static void FreeClump(RpClump* clump) {
    EngineFn<FreeListFreeFn>(0x270)(ModuleGlobals()->clumpFreeList,
                                    clump);
}

// RpAtomic fields past ClothesBuilder.h's frame/geometry.
static RwResEntry*& AtomicRepEntry(RpAtomic* a) {
    return At<RwResEntry*>(a, 0x28);
}
static RwSphere& AtomicBoundingSphere(RpAtomic* a) {
    return At<RwSphere>(a, 0x38);
}
static RwSphere& AtomicWorldBoundingSphere(RpAtomic* a) {
    return At<RwSphere>(a, 0x48);
}
static RpClump*& AtomicClump(RpAtomic* a) {
    return At<RpClump*>(a, 0x58);
}
static RwLLLink& AtomicInClumpLink(RpAtomic* a) {
    return At<RwLLLink>(a, 0x60);
}
static RpAtomicCallBackRender& AtomicRenderCallBack(RpAtomic* a) {
    return At<RpAtomicCallBackRender>(a, 0x70);
}
static RpInterpolator& AtomicInterpolator(RpAtomic* a) {
    return At<RpInterpolator>(a, 0x78);
}
static RwLinkList& AtomicWorldSectors(RpAtomic* a) {
    return At<RwLinkList>(a, 0x90);
}
static RxPipeline*& AtomicPipeline(RpAtomic* a) {
    return At<RxPipeline*>(a, 0xA0);
}
static RwLLLink& ClumpAtomicList(RpClump* c) {
    return At<RwLLLink>(c, 0x10);
}
static RwLLLink& ClumpLightList(RpClump* c) {
    return At<RwLLLink>(c, 0x20);
}
static RwLLLink& ClumpCameraList(RpClump* c) {
    return At<RwLLLink>(c, 0x30);
}
static RpClumpCallBack& ClumpCallback(RpClump* c) {
    return At<RpClumpCallBack>(c, 0x50);
}
namespace {
struct ClumpExt { // light/camera extension, size 0x18
    RpClump* clump;   // 0x00
    RwLLLink link;    // 0x08
};
VALIDATE_SIZE(ClumpExt, 0x18);
VALIDATE_OFFSET(ClumpExt, link, 0x8);
} // namespace
static ClumpExt* LightExt(RpLight* light) {
    return reinterpret_cast<ClumpExt*>(reinterpret_cast<char*>(light) +
                                       _rpClumpLightExtOffset);
}
static ClumpExt* CameraExt(RwCamera* camera) {
    return reinterpret_cast<ClumpExt*>(
        reinterpret_cast<char*>(camera) + _rpClumpCameraExtOffset);
}
static RpLight* LightFromNode(RwLLLink* node) {
    return reinterpret_cast<RpLight*>(reinterpret_cast<char*>(node) -
                                      _rpClumpLightExtOffset - 8);
}
static RwCamera* CameraFromNode(RwLLLink* node) {
    return reinterpret_cast<RwCamera*>(reinterpret_cast<char*>(node) -
                                       _rpClumpCameraExtOffset - 8);
}
static RpAtomic* AtomicFromNode(RwLLLink* node) {
    return reinterpret_cast<RpAtomic*>(reinterpret_cast<char*>(node) -
                                       0x60);
}
static void Unlink(RwLLLink* node) {
    node->prev->next = node->next;
    node->next->prev = node->prev;
}
static void SetError(int32 code) {
    int32 error[2] = {0, code}; // RwError {pluginID, errorCode}
    RwErrorSet(reinterpret_cast<RwError*>(error));
}
static bool BadChunkVersion(uint32 version) {
    return ((version - 0x34000u) >> 2) > 0x800u;
}

// Inlined RpAtomicCreate body (TERAMATI in Create/CreateSpace/
// Clone/StreamRead). renderFrame/pad at 0x8C are left stale.
__attribute__((always_inline)) inline RpAtomic* AtomicInit(RpAtomic* atomic) {
    At<uint32>(atomic, 0) = 0x01050001u; // type 1, flags 5,
                                         // privateFlags 1
    atomic->frame = nullptr;
    At<RwObjectHasFrameSyncFunction>(atomic, 0x20) = AtomicSync;
    AtomicRepEntry(atomic) = nullptr;
    _rwObjectHasFrameSetFrame(atomic, nullptr);
    At<uint8>(atomic, 0x03) |= 1;
    atomic->geometry = nullptr;
    AtomicBoundingSphere(atomic) = RwSphere{};
    AtomicWorldBoundingSphere(atomic) = RwSphere{};
    AtomicClump(atomic) = nullptr;
    AtomicInClumpLink(atomic) = RwLLLink{nullptr, nullptr};
    AtomicRenderCallBack(atomic) = AtomicDefaultRenderCallBack;
    AtomicInterpolator(atomic) = RpInterpolator{3, 0, 0, 1.0f, 1.0f,
                                                0.0f};
    RwLLLink& sectors = AtomicWorldSectors(atomic).link;
    sectors.next = &sectors;
    sectors.prev = &sectors;
    AtomicPipeline(atomic) = nullptr;
    _rwPluginRegistryInitObject(AtomicRegistry(), atomic);
    return atomic;
}
// Inlined RpClumpCreate body. renderFrame/pad at 0x58 stale.
__attribute__((always_inline)) inline RpClump* ClumpInit(RpClump* clump) {
    At<uint32>(clump, 0) = 2; // type 2, rest zero
    clump->object.parent = nullptr;
    RwLLLink& atomics = ClumpAtomicList(clump);
    RwLLLink& lights = ClumpLightList(clump);
    RwLLLink& cameras = ClumpCameraList(clump);
    atomics.next = &atomics;
    atomics.prev = &atomics;
    lights.next = &lights;
    lights.prev = &lights;
    cameras.next = &cameras;
    cameras.prev = &cameras;
    At<RwLLLink>(clump, 0x40) = RwLLLink{nullptr, nullptr};
    ClumpCallback(clump) = ClumpCallBack;
    _rwPluginRegistryInitObject(ClumpRegistry(), clump);
    return clump;
}
// Inlined RpAtomicSetGeometry(atomic, geometry, 0).
__attribute__((always_inline)) inline void SetGeometryInline(RpAtomic* atomic, RpGeometry* geometry) {
    if (atomic->geometry == geometry)
        return;
    if (geometry)
        _rpGeometryAddRef(geometry);
    if (atomic->geometry)
        RpGeometryDestroy(atomic->geometry);
    atomic->geometry = geometry;
    if (geometry)
        AtomicBoundingSphere(atomic) =
            geometry->morphTarget[0].boundingSphere;
    RwFrame* frame = atomic->frame;
    if (frame && RpAtomicGetWorld(atomic))
        RwFrameUpdateObjects(frame);
}
// Inlined RpAtomicSetFrame.
__attribute__((always_inline)) inline void SetFrameInline(RpAtomic* atomic, RwFrame* frame) {
    _rwObjectHasFrameSetFrame(atomic, frame);
    At<uint8>(atomic, 0x03) |= 1;
}
// Inlined RpClumpAddAtomic (head insertion).
__attribute__((always_inline)) inline void AddAtomicInline(RpClump* clump, RpAtomic* atomic) {
    RwLLLink& head = ClumpAtomicList(clump);
    RwLLLink& link = AtomicInClumpLink(atomic);
    link.next = head.next;
    link.prev = &head;
    head.next->prev = &link;
    head.next = &link;
    AtomicClump(atomic) = clump;
}
__attribute__((always_inline)) inline void AddLightInline(RpClump* clump, RpLight* light) {
    RwLLLink& head = ClumpLightList(clump);
    ClumpExt* ext = LightExt(light);
    ext->link.next = head.next;
    ext->link.prev = &head;
    head.next->prev = &ext->link;
    head.next = &ext->link;
    ext->clump = clump;
}
__attribute__((always_inline)) inline void AddCameraInline(RpClump* clump, RwCamera* camera) {
    RwLLLink& head = ClumpCameraList(clump);
    ClumpExt* ext = CameraExt(camera);
    ext->link.next = head.next;
    ext->link.prev = &head;
    head.next->prev = &ext->link;
    head.next = &ext->link;
    ext->clump = clump;
}
// Inlined RpAtomicDestroy body (without the RwBool result).
__attribute__((always_inline)) inline void DestroyAtomicInline(RpAtomic* atomic) {
    _rwPluginRegistryDeInitObject(AtomicRegistry(), atomic);
    if (AtomicRepEntry(atomic))
        RwResourcesFreeResEntry(AtomicRepEntry(atomic));
    if (atomic->geometry) {
        RpGeometryDestroy(atomic->geometry);
        RwFrame* frame = atomic->frame;
        atomic->geometry = nullptr;
        if (frame && RpAtomicGetWorld(atomic))
            RwFrameUpdateObjects(frame);
    }
    _rwObjectHasFrameReleaseFrame(atomic);
    FreeAtomic(atomic);
}
// Geometry array cleanup shared by the stream functions:
// destroy each entry, then free the array. Only called with
// numGeoms != 0; a negative count skips the destroys but still
// frees (TERAMATI).
__attribute__((always_inline)) inline void DestroyGeometryList(rpGeometryList* list) {
    if (list->numGeoms >= 1) {
        for (int32 i = 0; i < list->numGeoms; i++)
            RpGeometryDestroy(list->geometries[i]);
    }
    EngineFn<FreeFn>(0x250)(list->geometries);
}

// --- rights callbacks ---
RwStream* _rpReadAtomicRights(RwStream* stream, int32 length,
                              void* /*atomic*/, int32 /*offset*/,
                              int32 /*size*/) {
    if (!RwStreamReadInt32(stream, &lastSeenRightsPluginId, 4))
        return nullptr;
    // Quirk: only length == 8 reads the extra data.
    if (length == 8 &&
        !RwStreamReadInt32(stream, &lastSeenExtraData, 4))
        return nullptr;
    return stream;
}
RwStream* _rpWriteAtomicRights(RwStream* stream, int32 /*length*/,
                               const void* atomic, int32 /*offset*/,
                               int32 /*size*/) {
    // No null check on the pipeline (quirk; the size callback
    // below does check).
    const RxPipeline* pipeline =
        At<RxPipeline*>(const_cast<void*>(atomic), 0xA0);
    if (!RwStreamWriteInt32(stream, &At<int32>(pipeline, 0x40), 4))
        return nullptr;
    if (!RwStreamWriteInt32(stream, &At<int32>(pipeline, 0x44), 4))
        return nullptr;
    return stream;
}
int32 _rpSizeAtomicRights(const void* atomic, int32 /*offset*/,
                          int32 /*size*/) {
    const RxPipeline* pipeline =
        At<RxPipeline*>(const_cast<void*>(atomic), 0xA0);
    if (pipeline && At<uint32>(pipeline, 0x40))
        return 8;
    return 0;
}
RpAtomic* AtomicDefaultRenderCallBack(RpAtomic* atomic) {
    RxPipeline* pipeline = AtomicPipeline(atomic);
    if (!pipeline) {
        pipeline = *reinterpret_cast<RxPipeline**>(
            Engine() + _rxPipelineGlobalsOffset + 0x50);
    }
    if (!RxPipelineExecute(pipeline, atomic, 1))
        return nullptr;
    return atomic;
}
void _rpAtomicResyncInterpolatedSphere(RpAtomic* atomic) {
    RpGeometry* geometry = atomic->geometry;
    if (!geometry)
        return; // flags left set (quirk)
    RpInterpolator& interp = AtomicInterpolator(atomic);
    int32 start = interp.startMorphTarget;
    int32 end = interp.endMorphTarget;
    int32 numMorphTargets = geometry->numMorphTargets;
    RwSphere& sphere = AtomicBoundingSphere(atomic);
    if (start != end && numMorphTargets > start &&
        numMorphTargets > end) {
        const RwSphere& startSphere =
            geometry->morphTarget[start].boundingSphere;
        const RwSphere& endSphere =
            geometry->morphTarget[end].boundingSphere;
        float factor = interp.recipTime * interp.position;
        sphere.radius = startSphere.radius +
                        factor * (endSphere.radius -
                                  startSphere.radius);
        sphere.center.x = startSphere.center.x +
                          factor * (endSphere.center.x -
                                    startSphere.center.x);
        sphere.center.y = startSphere.center.y +
                          factor * (endSphere.center.y -
                                    startSphere.center.y);
        sphere.center.z = startSphere.center.z +
                          factor * (endSphere.center.z -
                                    startSphere.center.z);
    } else if (numMorphTargets > start && numMorphTargets > end) {
        sphere = geometry->morphTarget[start].boundingSphere;
    } else {
        // Out-of-range morph targets fall back to target 0.
        sphere = geometry->morphTarget[0].boundingSphere;
    }
    interp.flags &= ~2;
    At<uint8>(atomic, 0x03) |= 1;
}
RwSphere* RpAtomicGetWorldBoundingSphere(RpAtomic* atomic) {
    RwFrame* frame = atomic->frame;
    if (AtomicInterpolator(atomic).flags & 2)
        _rpAtomicResyncInterpolatedSphere(atomic);
    if (RwFrameDirty(frame) || (At<uint8>(atomic, 0x03) & 1)) {
        RwMatrixTag* ltm = RwFrameGetLTM(frame);
        RwSphere& world = AtomicWorldBoundingSphere(atomic);
        RwSphere& local = AtomicBoundingSphere(atomic);
        RwV3dTransformPoints(&world.center, &local.center, 1, ltm);
        // Radius scaled by the largest basis-vector length,
        // unless both low flag bits are set (TERAMATI).
        if ((~At<uint32>(ltm, 0x0C)) & 3u) {
            const float* m = reinterpret_cast<const float*>(ltm);
            float right = m[0] * m[0] + m[1] * m[1] + m[2] * m[2];
            float up = m[4] * m[4] + m[5] * m[5] + m[6] * m[6];
            float at = m[8] * m[8] + m[9] * m[9] + m[10] * m[10];
            float max = up >= at ? up : at;
            max = right >= max ? right : max;
            world.radius = _rwSqrt(max) * local.radius;
        } else {
            world.radius = local.radius;
        }
        At<uint8>(atomic, 0x03) &= ~1;
    }
    return &AtomicWorldBoundingSphere(atomic);
}

// --- module open/close ---
void* _rpClumpClose(void* instance, int32 /*offset*/,
                    int32 /*size*/) {
    ClumpGlobals* globals = ModuleGlobals();
    RwFreeListForAllUsed(globals->clumpFreeList,
                         ClumpTidyDestroyClump, nullptr);
    RwFreeListForAllUsed(globals->atomicFreeList,
                         ClumpTidyDestroyAtomic, nullptr);
    RwFreeListDestroy(globals->atomicFreeList);
    RwFreeListDestroy(globals->clumpFreeList);
    globals->atomicFreeList = nullptr;
    globals->clumpFreeList = nullptr;
    clumpModule.numInstances--; // unconditional (quirk)
    return instance;
}
RWCLUMP_NOINLINE static void ClumpTidyDestroyClump(void* clump, void* /*data*/) {
    RpClumpDestroy(static_cast<RpClump*>(clump));
}
RWCLUMP_NOINLINE static void ClumpTidyDestroyAtomic(void* atomic, void* /*data*/) {
    RpAtomicDestroy(static_cast<RpAtomic*>(atomic));
}
void RpAtomicSetFreeListCreateParams(int32 blockSize,
                                     int32 numBlocksToPrealloc) {
    _rpAtomicFreeListBlockSize = blockSize;
    _rpAtomicFreeListPreallocBlocks = numBlocksToPrealloc;
}
void RpClumpSetFreeListCreateParams(int32 blockSize,
                                    int32 numBlocksToPrealloc) {
    _rpClumpFreeListBlockSize = blockSize;
    _rpClumpFreeListPreallocBlocks = numBlocksToPrealloc;
}
void* _rpClumpOpen(void* instance, int32 offset, int32 /*size*/) {
    clumpModule.globalsOffset = offset;
    ClumpGlobals* globals = ModuleGlobals();
    globals->atomicFreeList = RwFreeListCreateAndPreallocateSpace(
        atomicTKList.sizeOfStruct, _rpAtomicFreeListBlockSize, 4,
        _rpAtomicFreeListPreallocBlocks,
        reinterpret_cast<RwFreeList*>(_rpAtomicFreeList));
    if (!globals->atomicFreeList)
        return nullptr;
    globals->clumpFreeList = RwFreeListCreateAndPreallocateSpace(
        clumpTKList.sizeOfStruct, _rpClumpFreeListBlockSize, 4,
        _rpClumpFreeListPreallocBlocks,
        reinterpret_cast<RwFreeList*>(_rpClumpFreeList));
    if (!globals->clumpFreeList) {
        RwFreeListDestroy(globals->atomicFreeList);
        globals->atomicFreeList = nullptr;
        return nullptr;
    }
    clumpModule.numInstances++;
    return instance;
}
RwBool _rpClumpRegisterExtensions() {
    _rpClumpCameraExtOffset = RwCameraRegisterPlugin(
        0x18, 0x10, ClumpInitCameraExt, ClumpDeInitCameraExt,
        nullptr);
    if (_rpClumpCameraExtOffset < 0)
        return 0;
    _rpClumpLightExtOffset = RpLightRegisterPlugin(
        0x18, 0x10, ClumpInitLightExt, ClumpDeInitLightExt,
        nullptr);
    return _rpClumpLightExtOffset >= 0;
}
RWCLUMP_NOINLINE static void* ClumpInitCameraExt(void* object, int32 /*offset*/,
                                int32 /*size*/) {
    ClumpExt* ext = reinterpret_cast<ClumpExt*>(
        static_cast<char*>(object) + _rpClumpCameraExtOffset);
    ext->clump = nullptr;
    ext->link.next = nullptr;
    ext->link.prev = nullptr;
    return object;
}
RWCLUMP_NOINLINE static void* ClumpDeInitCameraExt(void* object, int32 /*offset*/,
                                  int32 /*size*/) {
    return object;
}
RWCLUMP_NOINLINE static void* ClumpInitLightExt(void* object, int32 /*offset*/,
                               int32 /*size*/) {
    ClumpExt* ext = reinterpret_cast<ClumpExt*>(
        static_cast<char*>(object) + _rpClumpLightExtOffset);
    ext->clump = nullptr;
    ext->link.next = nullptr;
    ext->link.prev = nullptr;
    return object;
}
RWCLUMP_NOINLINE static void* ClumpDeInitLightExt(void* object, int32 /*offset*/,
                                 int32 /*size*/) {
    return object;
}

// --- list queries ---
int32 RpClumpGetNumAtomics(RpClump* clump) {
    RwLLLink* head = &ClumpAtomicList(clump);
    int32 numAtomics = 0;
    for (RwLLLink* node = head->next; node != head;
         node = node->next)
        numAtomics++;
    return numAtomics;
}
RpClump* RpClumpForAllAtomics(RpClump* clump,
                              RpAtomicCallBack callBack,
                              void* data) {
    RwLLLink* head = &ClumpAtomicList(clump);
    RwLLLink* node = head->next;
    while (node != head) {
        RwLLLink* next = node->next;
        if (!callBack(AtomicFromNode(node), data))
            break;
        node = next;
    }
    return clump;
}
int32 RpClumpGetNumLights(RpClump* clump) {
    RwLLLink* head = &ClumpLightList(clump);
    int32 numLights = 0;
    RwLLLink* node = head->next;
    while (node != head) {
        RpLight* light = LightFromNode(node);
        numLights++;
        if (!light)
            break; // null owner counted, then stop (quirk)
        node = node->next;
    }
    return numLights;
}
RpClump* RpClumpForAllLights(RpClump* clump,
                             RpLightCallBack callBack, void* data) {
    RwLLLink* head = &ClumpLightList(clump);
    RwLLLink* node = head->next;
    while (node != head) {
        RpLight* light = LightFromNode(node);
        RwLLLink* next = node->next;
        if (!callBack(light, data))
            break;
        node = next;
    }
    return clump;
}
int32 RpClumpGetNumCameras(RpClump* clump) {
    RwLLLink* head = &ClumpCameraList(clump);
    int32 numCameras = 0;
    RwLLLink* node = head->next;
    while (node != head) {
        RwCamera* camera = CameraFromNode(node);
        numCameras++;
        if (!camera)
            break;
        node = node->next;
    }
    return numCameras;
}
RpClump* RpClumpForAllCameras(RpClump* clump,
                              RwCameraCallBack callBack,
                              void* data) {
    RwLLLink* head = &ClumpCameraList(clump);
    RwLLLink* node = head->next;
    while (node != head) {
        RwCamera* camera = CameraFromNode(node);
        RwLLLink* next = node->next;
        if (!callBack(camera, data))
            break;
        node = next;
    }
    return clump;
}

// --- create / destroy ---
RpClump* RpClumpCreateSpace(const RwV3d* position, float radius) {
    RpGeometry* geometry = RpGeometryCreateSpace(radius);
    if (!geometry)
        return nullptr;
    RwFrame* frame = RwFrameCreate();
    if (!frame) {
        RpGeometryDestroy(geometry);
        return nullptr;
    }
    // frame->modelling.pos (0x20 + 0x30)
    At<RwV3d>(frame, 0x50) = *position;
    RpAtomic* atomic = AllocAtomic();
    if (!atomic) {
        RwFrameDestroy(frame);
        RpGeometryDestroy(geometry);
        return nullptr;
    }
    AtomicInit(atomic);
    RpClump* clump = AllocClump();
    if (!clump) {
        RpAtomicDestroy(atomic);
        RwFrameDestroy(frame);
        RpGeometryDestroy(geometry);
        return nullptr;
    }
    ClumpInit(clump);
    SetFrameInline(atomic, frame);
    SetGeometryInline(atomic, geometry);
    RpGeometryDestroy(geometry);
    AddAtomicInline(clump, atomic);
    clump->object.parent = frame;
    return clump;
}
RpAtomic* RpAtomicCreate() {
    RpAtomic* atomic = AllocAtomic();
    if (!atomic)
        return nullptr;
    return AtomicInit(atomic);
}
RpClump* RpClumpCreate() {
    RpClump* clump = AllocClump();
    if (!clump)
        return nullptr;
    return ClumpInit(clump);
}
RwBool RpAtomicDestroy(RpAtomic* atomic) {
    DestroyAtomicInline(atomic);
    return 1;
}
RpAtomic* RpAtomicSetFrame(RpAtomic* atomic, RwFrame* frame) {
    SetFrameInline(atomic, frame);
    return atomic;
}
RpAtomic* RpAtomicSetGeometry(RpAtomic* atomic,
                              RpGeometry* geometry, uint32 flags) {
    if (atomic->geometry != geometry) {
        if (geometry)
            _rpGeometryAddRef(geometry);
        if (atomic->geometry)
            RpGeometryDestroy(atomic->geometry);
        atomic->geometry = geometry;
        // flags bit 0 skips the sphere copy and the frame
        // update (TERAMATI).
        if (!(flags & 1)) {
            if (geometry)
                AtomicBoundingSphere(atomic) =
                    geometry->morphTarget[0].boundingSphere;
            RwFrame* frame = atomic->frame;
            if (frame && RpAtomicGetWorld(atomic))
                RwFrameUpdateObjects(frame);
        }
    }
    return atomic;
}
RpClump* RpClumpAddAtomic(RpClump* clump, RpAtomic* atomic) {
    AddAtomicInline(clump, atomic);
    return clump;
}
RpClump* RpClumpRender(RpClump* clump) {
    RpClump* result = clump;
    RwLLLink* head = &ClumpAtomicList(clump);
    RwLLLink* node = head->next;
    while (node != head) {
        RpAtomic* atomic = AtomicFromNode(node);
        if (At<uint8>(atomic, 0x02) & 4) { // object.flags
            RwFrameGetLTM(atomic->frame);
            if (!AtomicRenderCallBack(atomic)(atomic))
                result = nullptr; // keeps rendering (quirk)
        }
        node = node->next; // read after the callback
    }
    return result;
}
RWCLUMP_NOINLINE static RwObjectHasFrame* AtomicSync(RwObjectHasFrame* object) {
    RpAtomic* atomic = reinterpret_cast<RpAtomic*>(object);
    if (AtomicInterpolator(atomic).flags & 2)
        _rpAtomicResyncInterpolatedSphere(atomic);
    At<uint8>(atomic, 0x03) |= 1;
    return object;
}
RpClump* RpLightGetClump(const RpLight* light) {
    return LightExt(const_cast<RpLight*>(light))->clump;
}
RpClump* RwCameraGetClump(const RwCamera* camera) {
    return CameraExt(const_cast<RwCamera*>(camera))->clump;
}
RpAtomic* RpAtomicClone(RpAtomic* atomic) {
    RpAtomic* clone = AllocAtomic();
    if (!clone)
        return nullptr;
    AtomicInit(clone);
    At<uint8>(clone, 0x00) = At<uint8>(atomic, 0x00);
    At<uint8>(clone, 0x01) = At<uint8>(atomic, 0x01);
    At<uint8>(clone, 0x02) = At<uint8>(atomic, 0x02);
    At<uint8>(clone, 0x03) = At<uint8>(atomic, 0x03);
    clone->frame = nullptr;
    At<uint8>(clone, 0x02) = At<uint8>(atomic, 0x02);
    SetFrameInline(clone, nullptr);
    SetGeometryInline(clone, atomic->geometry);
    AtomicBoundingSphere(clone) = AtomicBoundingSphere(atomic);
    AtomicRenderCallBack(clone) = AtomicRenderCallBack(atomic);
    AtomicPipeline(clone) = AtomicPipeline(atomic);
    AtomicInterpolator(clone) = AtomicInterpolator(atomic);
    // renderFrame/pad are not copied (TERAMATI).
    _rwPluginRegistryCopyObject(AtomicRegistry(), clone, atomic);
    return clone;
}
RpClump* RpClumpClone(RpClump* clump) {
    RpClump* clone = AllocClump();
    if (!clone)
        return nullptr;
    ClumpInit(clone);
    RwFrame* frame = _rwFrameCloneAndLinkClones(
        static_cast<RwFrame*>(clump->object.parent));
    clone->object.parent = frame;
    if (!frame) {
        RpClumpDestroy(clone);
        return nullptr;
    }
    RwLLLink* head = &ClumpAtomicList(clump);
    RwLLLink* node = head->next;
    while (node != head) {
        RpAtomic* atomic = AtomicFromNode(node);
        RwLLLink* next = node->next;
        RpAtomic* atomicClone = RpAtomicClone(atomic);
        if (!atomicClone) {
            _rwFramePurgeClone(
                static_cast<RwFrame*>(clump->object.parent));
            RpClumpDestroy(clone);
            return nullptr;
        }
        RwFrame* atomicFrame = atomic->frame;
        if (!atomicFrame) {
            // Error, but the partial clone is still returned
            // and the remaining atomics are skipped (quirk).
            RpAtomicDestroy(atomicClone);
            SetError(_rwerror(5));
            break;
        }
        // The cloned frame is linked from frame->root (0xC0).
        SetFrameInline(atomicClone,
                       At<RwFrame*>(atomicFrame, 0xC0));
        AddAtomicInline(clone, atomicClone);
        node = next;
    }
    _rwFramePurgeClone(static_cast<RwFrame*>(clump->object.parent));
    ClumpCallback(clone) = ClumpCallback(clump);
    _rwPluginRegistryCopyObject(ClumpRegistry(), clone, clump);
    return clone;
}
RwBool RpClumpDestroy(RpClump* clump) {
    _rwPluginRegistryDeInitObject(ClumpRegistry(), clump);
    RwLLLink* head = &ClumpAtomicList(clump);
    RwLLLink* node = head->next;
    while (node != head) {
        RwLLLink* next = node->next;
        DestroyAtomicInline(AtomicFromNode(node));
        node = next;
    }
    head = &ClumpLightList(clump);
    node = head->next;
    while (node != head) {
        RwLLLink* next = node->next;
        Unlink(node);
        ClumpExt* ext = reinterpret_cast<ClumpExt*>(
            reinterpret_cast<char*>(node) - 8);
        ext->clump = nullptr;
        ext->link.next = nullptr;
        ext->link.prev = nullptr;
        RpLight* light = LightFromNode(node);
        RpLightDestroy(light);
        node = next;
        if (!light)
            break;
    }
    head = &ClumpCameraList(clump);
    node = head->next;
    while (node != head) {
        RwLLLink* next = node->next;
        Unlink(node);
        ClumpExt* ext = reinterpret_cast<ClumpExt*>(
            reinterpret_cast<char*>(node) - 8);
        ext->clump = nullptr;
        ext->link.next = nullptr;
        ext->link.prev = nullptr;
        RwCamera* camera = CameraFromNode(node);
        RwCameraDestroy(camera);
        node = next;
        if (!camera)
            break;
    }
    if (clump->object.parent)
        RwFrameDestroyHierarchy(
            static_cast<RwFrame*>(clump->object.parent));
    FreeClump(clump);
    return 1;
}
RpClump* RpClumpSetCallBack(RpClump* clump,
                            RpClumpCallBack callBack) {
    ClumpCallback(clump) = callBack ? callBack : ClumpCallBack;
    return clump;
}
RWCLUMP_NOINLINE static RpClump* ClumpCallBack(RpClump* clump, void* /*data*/) {
    return clump;
}
RpClumpCallBack RpClumpGetCallBack(const RpClump* clump) {
    RpClumpCallBack callBack =
        At<RpClumpCallBack>(const_cast<RpClump*>(clump), 0x50);
    return callBack == ClumpCallBack ? nullptr : callBack;
}
RpClump* RpClumpRemoveAtomic(RpClump* clump, RpAtomic* atomic) {
    Unlink(&AtomicInClumpLink(atomic));
    AtomicClump(atomic) = nullptr;
    // inClumpLink itself is left stale (quirk).
    return clump;
}
RpClump* RpClumpAddLight(RpClump* clump, RpLight* light) {
    AddLightInline(clump, light);
    return clump;
}
RpClump* RpClumpRemoveLight(RpClump* clump, RpLight* light) {
    ClumpExt* ext = LightExt(light);
    Unlink(&ext->link);
    ext->link.next = nullptr;
    ext->link.prev = nullptr;
    ext->clump = nullptr;
    return clump;
}
RpClump* RpClumpAddCamera(RpClump* clump, RwCamera* camera) {
    AddCameraInline(clump, camera);
    return clump;
}
RpClump* RpClumpRemoveCamera(RpClump* clump, RwCamera* camera) {
    ClumpExt* ext = CameraExt(camera);
    Unlink(&ext->link);
    ext->link.next = nullptr;
    ext->link.prev = nullptr;
    ext->clump = nullptr;
    return clump;
}

// --- stream sizes ---
int32 RpAtomicStreamGetSize(RpAtomic* atomic) {
    int32 size = RpGeometryStreamGetSize(atomic->geometry);
    size += _rwPluginRegistryGetSize(AtomicRegistry(), atomic);
    return size + 0x34;
}
int32 RpClumpStreamGetSize(RpClump* clump) {
    rwFrameList frameList;
    if (!_rwFrameListInitialize(
            &frameList,
            static_cast<RwFrame*>(clump->object.parent)))
        return 0;
    int32 size = _rwFrameListStreamGetSize(&frameList);
    _rwFrameListDeinitialize(&frameList);
    rpGeometryList geometryList;
    geometryList.numGeoms = 0;
    if (!GeometryListInitialize(&geometryList, clump))
        return 0;
    int32 geometrySize = 0x10;
    for (int32 i = 0; i < geometryList.numGeoms; i++) {
        geometrySize +=
            RpGeometryStreamGetSize(geometryList.geometries[i]) +
            0x0C;
    }
    size += geometrySize + 0x30;
    if (geometryList.numGeoms != 0)
        DestroyGeometryList(&geometryList);
    RwLLLink* head = &ClumpAtomicList(clump);
    for (RwLLLink* node = head->next; node != head;
         node = node->next) {
        size += _rwPluginRegistryGetSize(AtomicRegistry(),
                                         AtomicFromNode(node)) +
                0x34;
    }
    head = &ClumpLightList(clump);
    RwLLLink* node = head->next;
    while (node != head) {
        RpLight* light = LightFromNode(node);
        node = node->next;
        size += RpLightStreamGetSize(light) + 0x1C;
        if (!light)
            break;
    }
    head = &ClumpCameraList(clump);
    node = head->next;
    while (node != head) {
        RwCamera* camera = CameraFromNode(node);
        node = node->next;
        size += RwCameraStreamGetSize(camera) + 0x1C;
        if (!camera)
            break;
    }
    size += _rwPluginRegistryGetSize(ClumpRegistry(), clump) + 0x0C;
    return size;
}
RWCLUMP_NOINLINE static rpGeometryList* GeometryListInitialize(
    rpGeometryList* geometryList, RpClump* clump) {
    int32 numAtomics = RpClumpGetNumAtomics(clump);
    RpGeometry** geometries = nullptr;
    if (numAtomics >= 1) {
        uint64 bytes = static_cast<uint64>(numAtomics) * 8;
        geometries = static_cast<RpGeometry**>(
            EngineFn<MallocFn>(0x248)(bytes));
        geometryList->geometries = geometries;
        if (!geometries) {
            SetError(_rwerror(0x80000013, bytes));
            return nullptr;
        }
    } else {
        geometryList->geometries = nullptr;
    }
    geometryList->numGeoms = 0;
    RwLLLink* head = &ClumpAtomicList(clump);
    for (RwLLLink* node = head->next; node != head;
         node = node->next) {
        RpGeometry* geometry = AtomicFromNode(node)->geometry;
        bool found = false;
        for (int32 i = 0; i < geometryList->numGeoms; i++) {
            if (geometryList->geometries[i] == geometry) {
                found = true;
                break;
            }
        }
        if (found)
            continue;
        _rpGeometryAddRef(geometry); // even when null (quirk)
        *geometries++ = geometry;
        geometryList->numGeoms++;
    }
    return geometryList;
}

// --- stream write ---
namespace {
struct ClumpStreamWriteData { // size 0x30, stack context
    RwStream* stream;         // 0x00
    rwFrameList frameList;    // 0x08
    rpGeometryList geometryList; // 0x18
    int32 result;             // 0x28
    uint32 pad2C;
};
VALIDATE_SIZE(ClumpStreamWriteData, 0x30);
VALIDATE_OFFSET(ClumpStreamWriteData, frameList, 0x8);
VALIDATE_OFFSET(ClumpStreamWriteData, geometryList, 0x18);
VALIDATE_OFFSET(ClumpStreamWriteData, result, 0x28);
} // namespace
RpAtomic* RpAtomicStreamWrite(RpAtomic* atomic, RwStream* stream) {
    ClumpStreamWriteData data;
    data.stream = stream;
    data.frameList.numFrames = 0;
    data.geometryList.numGeoms = 0;
    data.result = 1;
    return ClumpAtomicStreamWrite(atomic, &data);
}
RWCLUMP_NOINLINE static RpAtomic* ClumpAtomicStreamWrite(RpAtomic* atomic,
                                        void* dataPtr) {
    ClumpStreamWriteData* data =
        static_cast<ClumpStreamWriteData*>(dataPtr);
    int32 size;
    if (data->geometryList.numGeoms != 0) {
        size = _rwPluginRegistryGetSize(AtomicRegistry(), atomic) +
               0x28;
    } else {
        size = RpGeometryStreamGetSize(atomic->geometry) +
               _rwPluginRegistryGetSize(AtomicRegistry(), atomic) +
               0x34;
    }
    if (!_rwStreamWriteVersionedChunkHeader(data->stream, 0x14,
                                            size, 0x00036003,
                                            0xFFFF))
        goto fail;
    if (!_rwStreamWriteVersionedChunkHeader(data->stream, 1, 0x10,
                                            0x00036003, 0xFFFF)) {
        // Quirk: this failure does not clear data->result.
        return nullptr;
    }
    {
        // frameIndex/geometryIndex are only written when the
        // matching list is non-empty (TERAMATI).
        int32 chunk[4];
        chunk[2] = At<uint8>(atomic, 0x02);
        chunk[3] = 0;
        if (data->frameList.numFrames != 0) {
            if (!_rwFrameListFindFrame(&data->frameList,
                                       atomic->frame, &chunk[0]))
                goto fail;
        }
        if (data->geometryList.numGeoms != 0) {
            int32 i;
            for (i = 0; i < data->geometryList.numGeoms; i++) {
                if (data->geometryList.geometries[i] ==
                    atomic->geometry)
                    break;
            }
            if (i >= data->geometryList.numGeoms)
                goto fail;
            chunk[1] = i;
        }
        RwMemLittleEndian32(chunk, 0x10);
        if (!RwStreamWrite(data->stream, chunk, 0x10))
            goto fail;
    }
    if (data->geometryList.numGeoms == 0) {
        if (!RpGeometryStreamWrite(atomic->geometry, data->stream))
            goto fail;
    }
    if (!_rwPluginRegistryWriteDataChunks(AtomicRegistry(),
                                          data->stream, atomic))
        goto fail;
    return atomic;
fail:
    data->result = 0;
    return nullptr;
}
RpClump* RpClumpStreamWrite(RpClump* clump, RwStream* stream) {
    if (!_rwStreamWriteVersionedChunkHeader(
            stream, 0x10, RpClumpStreamGetSize(clump), 0x00036003,
            0xFFFF))
        return nullptr;
    if (!_rwStreamWriteVersionedChunkHeader(stream, 1, 0x0C,
                                            0x00036003, 0xFFFF))
        return nullptr;
    RpClumpChunkInfo chunkInfo;
    chunkInfo.numAtomics = RpClumpGetNumAtomics(clump);
    chunkInfo.numLights = RpClumpGetNumLights(clump);
    chunkInfo.numCameras = RpClumpGetNumCameras(clump);
    RwMemLittleEndian32(&chunkInfo, 0x0C);
    if (!RwStreamWrite(stream, &chunkInfo, 0x0C))
        return nullptr;
    ClumpStreamWriteData data;
    data.stream = stream;
    if (!_rwFrameListInitialize(
            &data.frameList,
            static_cast<RwFrame*>(clump->object.parent)))
        return nullptr;
    if (!_rwFrameListStreamWrite(&data.frameList, stream)) {
        _rwFrameListDeinitialize(&data.frameList);
        return nullptr;
    }
    data.geometryList.numGeoms = 0;
    if (!GeometryListInitialize(&data.geometryList, clump))
        return nullptr; // frameList leaked (quirk)
    {
        int32 geometrySize = 0x10;
        for (int32 i = 0; i < data.geometryList.numGeoms; i++) {
            geometrySize += RpGeometryStreamGetSize(
                                data.geometryList.geometries[i]) +
                            0x0C;
        }
        if (!_rwStreamWriteVersionedChunkHeader(
                stream, 0x1A, geometrySize, 0x00036003, 0xFFFF))
            goto failGeometries;
        if (!_rwStreamWriteVersionedChunkHeader(stream, 1, 4,
                                                0x00036003, 0xFFFF))
            goto failGeometries;
        int32 numGeoms = data.geometryList.numGeoms;
        RwMemLittleEndian32(&numGeoms, 4);
        if (!RwStreamWrite(stream, &numGeoms, 4))
            goto failGeometries;
        for (int32 i = 0; i < data.geometryList.numGeoms; i++) {
            if (!RpGeometryStreamWrite(
                    data.geometryList.geometries[i], stream))
                goto failGeometries;
        }
    }
    data.result = 1;
    {
        RwLLLink* head = &ClumpAtomicList(clump);
        RwLLLink* node = head->next;
        while (node != head) {
            RwLLLink* next = node->next;
            if (!ClumpAtomicStreamWrite(AtomicFromNode(node),
                                        &data))
                break;
            node = next;
        }
    }
    if (chunkInfo.numLights >= 1 && data.result) {
        // chunkInfo was byte-swapped in place; on the little
        // endian target the counts are unchanged. The original
        // re-reads them from the swapped struct (TERAMATI).
        RwLLLink* head = &ClumpLightList(clump);
        RwLLLink* node = head->next;
        while (node != head) {
            RpLight* light = LightFromNode(node);
            node = node->next;
            int32 frameIndex;
            if (!_rwFrameListFindFrame(
                    &data.frameList,
                    At<RwFrame*>(light, 0x08), &frameIndex))
                goto fail;
            if (!_rwStreamWriteVersionedChunkHeader(
                    stream, 1, 4, 0x00036003, 0xFFFF))
                goto fail;
            if (!RwStreamWriteInt32(stream, &frameIndex, 4))
                goto fail;
            if (!RpLightStreamWrite(light, stream))
                goto fail;
            if (!light)
                break;
        }
    }
    if (chunkInfo.numCameras >= 1 && data.result) {
        RwLLLink* head = &ClumpCameraList(clump);
        RwLLLink* node = head->next;
        while (node != head) {
            RwCamera* camera = CameraFromNode(node);
            node = node->next;
            int32 frameIndex;
            if (!_rwFrameListFindFrame(
                    &data.frameList,
                    At<RwFrame*>(camera, 0x08), &frameIndex))
                goto fail;
            if (!_rwStreamWriteVersionedChunkHeader(
                    stream, 1, 4, 0x00036003, 0xFFFF))
                goto fail;
            if (!RwStreamWriteInt32(stream, &frameIndex, 4))
                goto fail;
            if (!RwCameraStreamWrite(camera, stream))
                goto fail;
            if (!camera)
                break;
        }
    }
    if (data.geometryList.numGeoms != 0)
        DestroyGeometryList(&data.geometryList);
    _rwFrameListDeinitialize(&data.frameList);
    if (!data.result)
        return nullptr;
    if (!_rwPluginRegistryWriteDataChunks(ClumpRegistry(), stream,
                                          clump))
        return nullptr;
    return clump;
fail:
    data.result = 0;
    if (data.geometryList.numGeoms != 0)
        DestroyGeometryList(&data.geometryList);
    _rwFrameListDeinitialize(&data.frameList);
    return nullptr;
failGeometries:
    // frameList not deinitialized on this path (quirk).
    if (data.geometryList.numGeoms != 0)
        DestroyGeometryList(&data.geometryList);
    return nullptr;
}

// --- stream read ---
RpAtomic* RpAtomicStreamRead(RwStream* stream) {
    rwFrameList frameList;
    rpGeometryList geometryList;
    frameList.numFrames = 0;
    geometryList.numGeoms = 0;
    return ClumpAtomicStreamRead(stream, &frameList, &geometryList);
}
RWCLUMP_NOINLINE static RpAtomic* ClumpAtomicStreamRead(
    RwStream* stream, rwFrameList* frameList,
    rpGeometryList* geometryList) {
    uint32 length;
    uint32 version;
    if (!RwStreamFindChunk(stream, 1, &length, &version)) {
        SetError(_rwerror(0x8000001A));
        return nullptr;
    }
    if (BadChunkVersion(version)) {
        SetError(_rwerror(0x80000004));
        return nullptr;
    }
    int32 chunk[4] = {0, 0, 0, 0};
    if (RwStreamRead(stream, chunk, length) != length) {
        SetError(_rwerror(0x8000001A));
        return nullptr;
    }
    RwMemNative32(chunk, 0x10);
    RpAtomic* atomic = AllocAtomic();
    if (!atomic)
        return nullptr; // no error set (quirk)
    AtomicInit(atomic);
    At<uint8>(atomic, 0x02) = static_cast<uint8>(chunk[2]);
    if (frameList->numFrames != 0)
        SetFrameInline(atomic, frameList->frames[chunk[0]]);
    if (geometryList->numGeoms != 0) {
        SetGeometryInline(atomic,
                          geometryList->geometries[chunk[1]]);
    } else {
        if (!RwStreamFindChunk(stream, 0x0F, nullptr, &version)) {
            RpAtomicDestroy(atomic);
            SetError(_rwerror(0x8000001A));
            return nullptr;
        }
        if (BadChunkVersion(version)) {
            RpAtomicDestroy(atomic);
            SetError(_rwerror(0x80000004));
            return nullptr;
        }
        RpGeometry* geometry = RpGeometryStreamRead(stream);
        if (!geometry) {
            RpAtomicDestroy(atomic);
            SetError(_rwerror(0x8000001A));
            return nullptr;
        }
        SetGeometryInline(atomic, geometry);
        RpGeometryDestroy(geometry);
    }
    lastSeenRightsPluginId = 0;
    lastSeenExtraData = 0;
    if (!_rwPluginRegistryReadDataChunks(AtomicRegistry(), stream,
                                         atomic)) {
        // Atomic leaked on this path (quirk).
        SetError(_rwerror(0x8000001A));
        return nullptr;
    }
    if (lastSeenRightsPluginId) {
        _rwPluginRegistryInvokeRights(
            AtomicRegistry(),
            static_cast<uint32>(lastSeenRightsPluginId), atomic,
            static_cast<uint32>(lastSeenExtraData));
    }
    return atomic;
}
RpClump* RpClumpStreamRead(RwStream* stream) {
    uint32 length;
    uint32 version;
    if (!RwStreamFindChunk(stream, 1, &length, &version)) {
        SetError(_rwerror(0x8000001A));
        return nullptr;
    }
    if (BadChunkVersion(version)) {
        SetError(_rwerror(0x80000004));
        return nullptr;
    }
    RpClumpChunkInfo chunkInfo;
    if (RwStreamRead(stream, &chunkInfo, 0x0C) != 0x0C) {
        SetError(_rwerror(0x8000001A));
        return nullptr;
    }
    RwMemNative32(&chunkInfo, 0x0C);
    RpClump* clump = AllocClump();
    if (!clump)
        return nullptr; // no error set (quirk)
    ClumpInit(clump);
    rwFrameList frameList;
    rpGeometryList geometryList;
    if (!RwStreamFindChunk(stream, 0x0E, nullptr, &version)) {
        RpClumpDestroy(clump);
        SetError(_rwerror(0x8000001A));
        return nullptr;
    }
    if (!_rwFrameListStreamRead(stream, &frameList)) {
        RpClumpDestroy(clump);
        SetError(_rwerror(0x8000001A));
        return nullptr;
    }
    if (!RwStreamFindChunk(stream, 0x1A, nullptr, &version)) {
        RpClumpDestroy(clump);
        SetError(_rwerror(0x8000001A));
        return nullptr;
    }
    if (!RwStreamFindChunk(stream, 1, &length, &version))
        goto fail;
    if (BadChunkVersion(version)) {
        SetError(_rwerror(0x80000004));
        goto failNoError;
    }
    {
        int32 numGeoms;
        if (RwStreamRead(stream, &numGeoms, 4) != 4)
            goto fail;
        RwMemNative32(&numGeoms, 4);
        geometryList.numGeoms = numGeoms;
        if (numGeoms < 1) {
            geometryList.geometries = nullptr;
        } else {
            uint64 bytes = static_cast<uint64>(
                               static_cast<int64>(numGeoms)) *
                           8;
            geometryList.geometries =
                static_cast<RpGeometry**>(
                    EngineFn<MallocFn>(0x248)(bytes));
            if (!geometryList.geometries) {
                SetError(_rwerror(0x80000013, bytes));
                goto failNoError;
            }
            for (int32 i = 0; i < numGeoms; i++) {
                if (!RwStreamFindChunk(stream, 0x0F, nullptr,
                                       &version))
                    goto failGeometries;
                if (BadChunkVersion(version))
                    goto failGeometries;
                RpGeometry* geometry =
                    RpGeometryStreamRead(stream);
                geometryList.geometries[i] = geometry;
                if (!geometry)
                    goto failGeometries;
            }
        }
    }
    clump->object.parent = frameList.frames[0];
    for (int32 i = 0; i < chunkInfo.numAtomics; i++) {
        if (!RwStreamFindChunk(stream, 0x14, nullptr, &version))
            goto failGeometries;
        RpAtomic* atomic =
            ClumpAtomicStreamRead(stream, &frameList,
                                  &geometryList);
        if (!atomic)
            goto failGeometries;
        AddAtomicInline(clump, atomic); // head: reversed order
    }
    for (int32 i = 0; i < chunkInfo.numLights; i++) {
        int32 frameIndex;
        if (!RwStreamFindChunk(stream, 1, nullptr, nullptr))
            goto failGeometries;
        if (!RwStreamReadInt32(stream, &frameIndex, 4))
            goto failGeometries;
        if (!RwStreamFindChunk(stream, 0x12, nullptr, nullptr))
            goto failGeometries;
        RpLight* light = RpLightStreamRead(stream);
        if (!light)
            goto failGeometries;
        _rwObjectHasFrameSetFrame(light,
                                  frameList.frames[frameIndex]);
        AddLightInline(clump, light);
    }
    for (int32 i = 0; i < chunkInfo.numCameras; i++) {
        int32 frameIndex;
        if (!RwStreamFindChunk(stream, 1, nullptr, nullptr))
            goto failGeometries;
        if (!RwStreamReadInt32(stream, &frameIndex, 4))
            goto failGeometries;
        if (!RwStreamFindChunk(stream, 5, nullptr, nullptr))
            goto failGeometries;
        RwCamera* camera = RwCameraStreamRead(stream);
        if (!camera)
            goto failGeometries;
        _rwObjectHasFrameSetFrame(camera,
                                  frameList.frames[frameIndex]);
        AddCameraInline(clump, camera);
    }
    if (geometryList.numGeoms != 0)
        DestroyGeometryList(&geometryList);
    _rwFrameListDeinitialize(&frameList);
    if (_rwPluginRegistryReadDataChunks(ClumpRegistry(), stream,
                                        clump))
        return clump;
    RpClumpDestroy(clump);
    SetError(_rwerror(0x8000001A));
    return nullptr;
failGeometries:
    // Destroys every geometry slot, including ones never read
    // on an early failure (quirk, TERAMATI).
    if (geometryList.numGeoms != 0)
        DestroyGeometryList(&geometryList);
    _rwFrameListDeinitialize(&frameList);
    RpClumpDestroy(clump);
    SetError(_rwerror(0x8000001A));
    return nullptr;
fail:
failNoError:
    // Geometry list not yet built; the original still runs the
    // frameList deinit + clump destroy + error overwrite below.
    _rwFrameListDeinitialize(&frameList);
    RpClumpDestroy(clump);
    SetError(_rwerror(0x8000001A));
    return nullptr;
}
RpClumpChunkInfo* _rpClumpChunkInfoRead(
    RwStream* stream, RpClumpChunkInfo* clumpChunkInfo,
    int32* bytesRead) {
    uint32 length;
    uint32 version;
    if (!RwStreamFindChunk(stream, 1, &length, &version))
        return nullptr;
    int32 size;
    if (version > 0x33000u) {
        size = 0x0C;
    } else {
        // Old chunk: only numAtomics is stored (TERAMATI).
        size = 4;
        clumpChunkInfo->numLights = 0;
        clumpChunkInfo->numCameras = 0;
    }
    if (RwStreamRead(stream, clumpChunkInfo,
                     static_cast<uint32>(size)) !=
        static_cast<uint32>(size))
        return nullptr;
    RwMemNative32(clumpChunkInfo, static_cast<uint32>(size));
    *bytesRead = static_cast<int32>(length) + 0x0C;
    return clumpChunkInfo;
}

// --- plugin registration forwards ---
int32 RpAtomicRegisterPlugin(int32 size, uint32 pluginID,
                             RwPluginObjectConstructor constructCB,
                             RwPluginObjectDestructor destructCB,
                             RwPluginObjectCopy copyCB) {
    return _rwPluginRegistryAddPlugin(AtomicRegistry(), size,
                                      pluginID, constructCB,
                                      destructCB, copyCB);
}
int32 RpClumpRegisterPlugin(int32 size, uint32 pluginID,
                            RwPluginObjectConstructor constructCB,
                            RwPluginObjectDestructor destructCB,
                            RwPluginObjectCopy copyCB) {
    return _rwPluginRegistryAddPlugin(ClumpRegistry(), size,
                                      pluginID, constructCB,
                                      destructCB, copyCB);
}
RwBool RpAtomicRegisterPluginStream(
    uint32 pluginID, RwPluginDataChunkReadCallBack readCB,
    RwPluginDataChunkWriteCallBack writeCB,
    RwPluginDataChunkGetSizeCallBack getSizeCB) {
    return _rwPluginRegistryAddPluginStream(
        AtomicRegistry(), pluginID, readCB, writeCB, getSizeCB);
}
RwBool RpAtomicSetStreamAlwaysCallBack(
    uint32 pluginID, RwPluginDataChunkAlwaysCallBack alwaysCB) {
    return _rwPluginRegistryAddPlgnStrmlwysCB(AtomicRegistry(),
                                              pluginID, alwaysCB);
}
RwBool RpAtomicSetStreamRightsCallBack(
    uint32 pluginID, RwPluginDataChunkRightsCallBack rightsCB) {
    return _rwPluginRegistryAddPlgnStrmRightsCB(AtomicRegistry(),
                                                pluginID, rightsCB);
}
RwBool RpClumpRegisterPluginStream(
    uint32 pluginID, RwPluginDataChunkReadCallBack readCB,
    RwPluginDataChunkWriteCallBack writeCB,
    RwPluginDataChunkGetSizeCallBack getSizeCB) {
    return _rwPluginRegistryAddPluginStream(
        ClumpRegistry(), pluginID, readCB, writeCB, getSizeCB);
}
RwBool RpClumpSetStreamAlwaysCallBack(
    uint32 pluginID, RwPluginDataChunkAlwaysCallBack alwaysCB) {
    return _rwPluginRegistryAddPlgnStrmlwysCB(ClumpRegistry(),
                                              pluginID, alwaysCB);
}
int32 RpAtomicGetPluginOffset(uint32 pluginID) {
    return _rwPluginRegistryGetPluginOffset(AtomicRegistry(),
                                            pluginID);
}
int32 RpClumpGetPluginOffset(uint32 pluginID) {
    return _rwPluginRegistryGetPluginOffset(ClumpRegistry(),
                                            pluginID);
}
RwBool RpAtomicValidatePlugins(const RpAtomic* /*atomic*/) {
    return 1;
}
RwBool RpClumpValidatePlugins(const RpClump* /*clump*/) {
    return 1;
}
RwBool RpAtomicInstance(RpAtomic* atomic) {
    RpGeometry* geometry = atomic->geometry;
    if (geometry->numMorphTargets != 1)
        return 0;
    if (geometry->flags & 0x01000000u)
        return 1;
    if (geometry->repEntry)
        RwResourcesFreeResEntry(
            reinterpret_cast<RwResEntry*>(geometry->repEntry));
    geometry->flags |= 0x02000000u;
    AtomicRenderCallBack(atomic)(atomic);
    geometry->flags =
        (geometry->flags & ~0x03000000u) | 0x01000000u;
    return 1;
}
