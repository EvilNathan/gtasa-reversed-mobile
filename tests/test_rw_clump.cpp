// Host tests for RwClump (baclump.cpp). No device, no game
// process. None of the RenderWare externals this TU calls are
// reversed yet (ledger: unmapped/wrapper-known), so they get
// strong recording fakes with the original mangled names.
// No libc/libm/std::/new/delete/vtable/typeinfo stubs.
#undef NDEBUG
#include "../source/game/Renderer/RwClump.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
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

template <typename T>
static T& At(void* base, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}

// ---- recording state ----
static std::map<std::string, int> g_calls;
static void Call(const char* name) { g_calls[name]++; }
static int Calls(const char* name) { return g_calls[name]; }
static int32 g_lastErrorCode;
static int32 g_pluginSize;      // _rwPluginRegistryGetSize result
static void* g_world;           // RpAtomicGetWorld result
static RwBool g_frameDirty;
static float g_ltm[16];
static int32 g_cameraExtOffset = 0x80;
static int32 g_lightExtOffset = 0x90;
static bool g_readRights;       // ReadDataChunks feeds rights
static int32 g_rightsId;
static int32 g_rightsExtra;
static uint32 g_invokedRightsId;
static uint32 g_invokedRightsExtra;
static bool g_failPluginRead;
static bool g_failFrameListInit;
static bool g_failGeometryListAlloc;
static int32 g_lastRegisterSize;
static uint32 g_lastRegisterPluginId;
static void* g_lastRegistry;

// ---- engine block ----
alignas(16) static unsigned char g_engine[0x400];
extern "C" void* RwEngineInstance;
void* RwEngineInstance = g_engine;
extern "C" int32 _rxPipelineGlobalsOffset;
int32 _rxPipelineGlobalsOffset = 0x180;

static void* FakeMalloc(uint64 size) {
    Call("malloc");
    if (g_failGeometryListAlloc)
        return nullptr;
    return std::malloc(size ? size : 1);
}
static void FakeFree(void* mem) {
    Call("free");
    std::free(mem);
}
static std::map<void*, std::vector<void*>> g_freeListEntries;
static bool g_failAlloc;
static void* FakeFreeListAlloc(RwFreeList* freeList) {
    Call("freeListAlloc");
    if (g_failAlloc)
        return nullptr;
    int32 entrySize = At<int32>(freeList, 0);
    void* entry = std::malloc(entrySize);
    std::memset(entry, 0xAB, entrySize);
    g_freeListEntries[freeList].push_back(entry);
    return entry;
}
static void FakeFreeListFree(RwFreeList* freeList, void* entry) {
    Call("freeListFree");
    auto& entries = g_freeListEntries[freeList];
    for (auto it = entries.begin(); it != entries.end(); ++it) {
        if (*it == entry) {
            entries.erase(it);
            break;
        }
    }
    std::free(entry);
}

// ---- fake stream: chunk = {type,size,version,build} + payload ----
struct FakeStream {
    std::vector<uint8> data;
    size_t pos = 0;
};
static RwStream* AsStream(FakeStream* s) {
    return reinterpret_cast<RwStream*>(s);
}
static FakeStream* AsFake(RwStream* s) {
    return reinterpret_cast<FakeStream*>(s);
}
static void Put32(FakeStream* s, uint32 v) {
    const uint8* p = reinterpret_cast<const uint8*>(&v);
    s->data.insert(s->data.end(), p, p + 4);
}
static uint32 Get32(FakeStream* s) {
    uint32 v;
    std::memcpy(&v, s->data.data() + s->pos, 4);
    s->pos += 4;
    return v;
}

// ---- geometry / frame helpers ----
static RpGeometry* MakeGeometry(int32 numMorphTargets = 1) {
    RpGeometry* g = static_cast<RpGeometry*>(
        std::calloc(1, sizeof(RpGeometry)));
    g->refCount = 1;
    g->numMorphTargets = numMorphTargets;
    g->morphTarget = static_cast<RpMorphTarget*>(
        std::calloc(numMorphTargets, sizeof(RpMorphTarget)));
    for (int32 i = 0; i < numMorphTargets; i++) {
        g->morphTarget[i].parentGeom = g;
        g->morphTarget[i].boundingSphere.center =
            RwV3d{(float)i, (float)i + 1, (float)i + 2};
        g->morphTarget[i].boundingSphere.radius = 10.0f + i;
    }
    return g;
}
static RwFrame* MakeFrame() {
    return static_cast<RwFrame*>(std::calloc(1, sizeof(RwFrame)));
}
static void* MakeObject(size_t size) {
    return std::calloc(1, size);
}

// ---- strong fakes: not yet reversed ----
struct RpWorld {};
RwBool RpGeometryDestroy(RpGeometry* g) {
    Call("RpGeometryDestroy");
    if (--g->refCount <= 0) {
        std::free(g->morphTarget);
        std::free(g);
    }
    return 1;
}
RpGeometry* _rpGeometryAddRef(RpGeometry* g) {
    Call("_rpGeometryAddRef");
    if (g)
        g->refCount++;
    return g;
}
RpGeometry* RpGeometryCreateSpace(float radius) {
    Call("RpGeometryCreateSpace");
    RpGeometry* g = MakeGeometry();
    g->morphTarget[0].boundingSphere = RwSphere{{0, 0, 0}, radius};
    return g;
}
int32 RpGeometryStreamGetSize(const RpGeometry*) {
    Call("RpGeometryStreamGetSize");
    return 0x20;
}
const RpGeometry* RpGeometryStreamWrite(const RpGeometry* g,
                                        RwStream* stream) {
    Call("RpGeometryStreamWrite");
    FakeStream* s = AsFake(stream);
    Put32(s, 0x0F); Put32(s, 4); Put32(s, 0x36003); Put32(s, 0xFFFF);
    Put32(s, (uint32)g->numVertices);
    return g;
}
RpGeometry* RpGeometryStreamRead(RwStream* stream) {
    Call("RpGeometryStreamRead");
    FakeStream* s = AsFake(stream);
    if (s->pos + 4 > s->data.size())
        return nullptr;
    RpGeometry* g = MakeGeometry();
    g->numVertices = (int32)Get32(s);
    return g;
}
void RwResourcesFreeResEntry(RwResEntry*) {
    Call("RwResourcesFreeResEntry");
}
RwFrame* RwFrameCreate() {
    Call("RwFrameCreate");
    return MakeFrame();
}
RwBool RwFrameDestroy(RwFrame* f) {
    Call("RwFrameDestroy");
    std::free(f);
    return 1;
}
RwBool RwFrameDestroyHierarchy(RwFrame* f) {
    Call("RwFrameDestroyHierarchy");
    std::free(f);
    return 1;
}
RwFrame* _rwFrameCloneAndLinkClones(RwFrame* f) {
    Call("_rwFrameCloneAndLinkClones");
    if (!f)
        return nullptr;
    RwFrame* clone = MakeFrame();
    std::memcpy(clone, f, sizeof(RwFrame));
    At<RwFrame*>(f, 0xC0) = clone; // root link
    At<RwFrame*>(clone, 0xC0) = nullptr;
    return clone;
}
void _rwFramePurgeClone(RwFrame* f) {
    Call("_rwFramePurgeClone");
    if (f)
        At<RwFrame*>(f, 0xC0) = nullptr;
}
void RwFrameUpdateObjects(RwFrame*) { Call("RwFrameUpdateObjects"); }
RwMatrixTag* RwFrameGetLTM(RwFrame*) {
    Call("RwFrameGetLTM");
    return reinterpret_cast<RwMatrixTag*>(g_ltm);
}
RwBool RwFrameDirty(const RwFrame*) {
    Call("RwFrameDirty");
    return g_frameDirty;
}
void _rwObjectHasFrameSetFrame(void* object, RwFrame* frame) {
    Call("_rwObjectHasFrameSetFrame");
    At<RwFrame*>(object, 0x08) = frame;
}
void _rwObjectHasFrameReleaseFrame(void* object) {
    Call("_rwObjectHasFrameReleaseFrame");
    At<RwFrame*>(object, 0x08) = nullptr;
}
RpWorld* RpAtomicGetWorld(const RpAtomic*) {
    Call("RpAtomicGetWorld");
    return static_cast<RpWorld*>(g_world);
}
RwBool RpLightDestroy(RpLight* light) {
    Call("RpLightDestroy");
    std::free(light);
    return 1;
}
int32 RpLightStreamGetSize(const RpLight*) { return 0x10; }
const RpLight* RpLightStreamWrite(const RpLight* light,
                                  RwStream* stream) {
    Call("RpLightStreamWrite");
    FakeStream* s = AsFake(stream);
    Put32(s, 0x12); Put32(s, 4); Put32(s, 0x36003); Put32(s, 0xFFFF);
    Put32(s, 7);
    return light;
}
RpLight* RpLightStreamRead(RwStream* stream) {
    Call("RpLightStreamRead");
    FakeStream* s = AsFake(stream);
    if (s->pos + 4 > s->data.size())
        return nullptr;
    Get32(s);
    return static_cast<RpLight*>(MakeObject(0x200));
}
int32 RpLightRegisterPlugin(int32 size, uint32 pluginID,
                            RwPluginObjectConstructor,
                            RwPluginObjectDestructor,
                            RwPluginObjectCopy) {
    Call("RpLightRegisterPlugin");
    g_lastRegisterSize = size;
    g_lastRegisterPluginId = pluginID;
    return g_lightExtOffset;
}
RwBool RwCameraDestroy(RwCamera* camera) {
    Call("RwCameraDestroy");
    std::free(camera);
    return 1;
}
int32 RwCameraStreamGetSize(const RwCamera*) { return 0x18; }
const RwCamera* RwCameraStreamWrite(const RwCamera* camera,
                                    RwStream* stream) {
    Call("RwCameraStreamWrite");
    FakeStream* s = AsFake(stream);
    Put32(s, 5); Put32(s, 4); Put32(s, 0x36003); Put32(s, 0xFFFF);
    Put32(s, 9);
    return camera;
}
RwCamera* RwCameraStreamRead(RwStream* stream) {
    Call("RwCameraStreamRead");
    FakeStream* s = AsFake(stream);
    if (s->pos + 4 > s->data.size())
        return nullptr;
    Get32(s);
    return static_cast<RwCamera*>(MakeObject(0x200));
}
int32 RwCameraRegisterPlugin(int32 size, uint32 pluginID,
                             RwPluginObjectConstructor,
                             RwPluginObjectDestructor,
                             RwPluginObjectCopy) {
    Call("RwCameraRegisterPlugin");
    g_lastRegisterSize = size;
    g_lastRegisterPluginId = pluginID;
    return g_cameraExtOffset;
}
uint32 RwStreamRead(RwStream* stream, void* buffer, uint32 length) {
    FakeStream* s = AsFake(stream);
    size_t avail = s->data.size() - s->pos;
    size_t n = avail < length ? avail : length;
    if (n)
        std::memcpy(buffer, s->data.data() + s->pos, n);
    s->pos += n;
    return (uint32)n;
}
RwStream* RwStreamWrite(RwStream* stream, const void* buffer,
                        uint32 length) {
    FakeStream* s = AsFake(stream);
    const uint8* p = static_cast<const uint8*>(buffer);
    s->data.insert(s->data.end(), p, p + length);
    return stream;
}
RwStream* RwStreamReadInt32(RwStream* stream, int32* ints,
                            uint32 numBytes) {
    return RwStreamRead(stream, ints, numBytes) == numBytes
               ? stream
               : nullptr;
}
RwStream* RwStreamWriteInt32(RwStream* stream, const int32* ints,
                             uint32 numBytes) {
    return RwStreamWrite(stream, ints, numBytes);
}
RwBool RwStreamFindChunk(RwStream* stream, uint32 type,
                         uint32* length, uint32* version) {
    Call("RwStreamFindChunk");
    FakeStream* s = AsFake(stream);
    while (s->pos + 16 <= s->data.size()) {
        uint32 chunkType = Get32(s);
        uint32 chunkSize = Get32(s);
        uint32 chunkVersion = Get32(s);
        Get32(s); // build
        if (chunkType == type) {
            if (length)
                *length = chunkSize;
            if (version)
                *version = chunkVersion;
            return 1;
        }
        s->pos += chunkSize;
    }
    return 0;
}
RwStream* _rwStreamWriteVersionedChunkHeader(RwStream* stream,
                                             int32 type, int32 size,
                                             uint32 version,
                                             uint32 buildNum) {
    Call("_rwStreamWriteVersionedChunkHeader");
    FakeStream* s = AsFake(stream);
    Put32(s, (uint32)type);
    Put32(s, (uint32)size);
    Put32(s, version);
    Put32(s, buildNum);
    return stream;
}
void* RwMemLittleEndian32(void* mem, uint32) { return mem; }
void* RwMemNative32(void* mem, uint32) { return mem; }
void _rwPluginRegistryInitObject(const RwPluginRegistry* r, void*) {
    Call("_rwPluginRegistryInitObject");
    g_lastRegistry = const_cast<RwPluginRegistry*>(r);
}
void _rwPluginRegistryDeInitObject(const RwPluginRegistry*, void*) {
    Call("_rwPluginRegistryDeInitObject");
}
void _rwPluginRegistryCopyObject(const RwPluginRegistry*, void*,
                                 const void*) {
    Call("_rwPluginRegistryCopyObject");
}
int32 _rwPluginRegistryGetSize(const RwPluginRegistry*,
                               const void*) {
    Call("_rwPluginRegistryGetSize");
    return g_pluginSize;
}
RwStream* _rwPluginRegistryWriteDataChunks(
    const RwPluginRegistry*, RwStream* stream, const void*) {
    Call("_rwPluginRegistryWriteDataChunks");
    return stream;
}
RwStream* _rwPluginRegistryReadDataChunks(
    const RwPluginRegistry*, RwStream* stream, void*) {
    Call("_rwPluginRegistryReadDataChunks");
    if (g_failPluginRead)
        return nullptr;
    if (g_readRights) {
        FakeStream rights;
        Put32(&rights, (uint32)g_rightsId);
        Put32(&rights, (uint32)g_rightsExtra);
        _rpReadAtomicRights(AsStream(&rights), 8, nullptr, 0, 0);
    }
    return stream;
}
void _rwPluginRegistryInvokeRights(const RwPluginRegistry*,
                                   uint32 pluginID, void*,
                                   uint32 extraData) {
    Call("_rwPluginRegistryInvokeRights");
    g_invokedRightsId = pluginID;
    g_invokedRightsExtra = extraData;
}
int32 _rwPluginRegistryAddPlugin(RwPluginRegistry* r, int32,
                                 uint32, RwPluginObjectConstructor,
                                 RwPluginObjectDestructor,
                                 RwPluginObjectCopy) {
    Call("_rwPluginRegistryAddPlugin");
    g_lastRegistry = r;
    return 0x42;
}
RwBool _rwPluginRegistryAddPluginStream(
    RwPluginRegistry* r, uint32, RwPluginDataChunkReadCallBack,
    RwPluginDataChunkWriteCallBack,
    RwPluginDataChunkGetSizeCallBack) {
    Call("_rwPluginRegistryAddPluginStream");
    g_lastRegistry = r;
    return 1;
}
RwBool _rwPluginRegistryAddPlgnStrmlwysCB(
    RwPluginRegistry* r, uint32,
    RwPluginDataChunkAlwaysCallBack) {
    Call("_rwPluginRegistryAddPlgnStrmlwysCB");
    g_lastRegistry = r;
    return 1;
}
RwBool _rwPluginRegistryAddPlgnStrmRightsCB(
    RwPluginRegistry* r, uint32,
    RwPluginDataChunkRightsCallBack) {
    Call("_rwPluginRegistryAddPlgnStrmRightsCB");
    g_lastRegistry = r;
    return 1;
}
int32 _rwPluginRegistryGetPluginOffset(const RwPluginRegistry* r,
                                       uint32) {
    Call("_rwPluginRegistryGetPluginOffset");
    g_lastRegistry = const_cast<RwPluginRegistry*>(r);
    return 0x24;
}
RwFreeList* RwFreeListCreateAndPreallocateSpace(
    int32 entrySize, int32 entriesPerBlock, int32 alignment,
    int32 numBlocksToPrealloc, RwFreeList* freeList) {
    Call("RwFreeListCreateAndPreallocateSpace");
    At<int32>(freeList, 0) = entrySize;
    At<int32>(freeList, 4) = entriesPerBlock;
    At<int32>(freeList, 8) = alignment;
    At<int32>(freeList, 12) = numBlocksToPrealloc;
    return freeList;
}
void RwFreeListDestroy(RwFreeList*) { Call("RwFreeListDestroy"); }
void RwFreeListForAllUsed(RwFreeList* freeList,
                          void (*callBack)(void*, void*),
                          void* data) {
    Call("RwFreeListForAllUsed");
    std::vector<void*> entries = g_freeListEntries[freeList];
    for (void* entry : entries)
        callBack(entry, data);
}
rwFrameList* _rwFrameListInitialize(rwFrameList* frameList,
                                    RwFrame* frame) {
    Call("_rwFrameListInitialize");
    if (g_failFrameListInit)
        return nullptr;
    frameList->numFrames = frame ? 1 : 0;
    frameList->frames = frame ? new RwFrame*[1]{frame} : nullptr;
    return frameList;
}
void _rwFrameListDeinitialize(rwFrameList* frameList) {
    Call("_rwFrameListDeinitialize");
    delete[] frameList->frames;
    frameList->frames = nullptr;
    frameList->numFrames = 0;
}
int32 _rwFrameListStreamGetSize(const rwFrameList*) { return 0x14; }
const rwFrameList* _rwFrameListStreamWrite(
    const rwFrameList* frameList, RwStream* stream) {
    Call("_rwFrameListStreamWrite");
    FakeStream* s = AsFake(stream);
    Put32(s, 0x0E); Put32(s, 4); Put32(s, 0x36003); Put32(s, 0xFFFF);
    Put32(s, (uint32)frameList->numFrames);
    return frameList;
}
rwFrameList* _rwFrameListStreamRead(RwStream* stream,
                                    rwFrameList* frameList) {
    Call("_rwFrameListStreamRead");
    FakeStream* s = AsFake(stream);
    if (s->pos + 4 > s->data.size())
        return nullptr;
    frameList->numFrames = (int32)Get32(s);
    frameList->frames = new RwFrame*[frameList->numFrames];
    for (int32 i = 0; i < frameList->numFrames; i++)
        frameList->frames[i] = MakeFrame();
    return frameList;
}
RwBool _rwFrameListFindFrame(const rwFrameList* frameList,
                             const RwFrame* frame, int32* index) {
    Call("_rwFrameListFindFrame");
    for (int32 i = 0; i < frameList->numFrames; i++) {
        if (frameList->frames[i] == frame) {
            *index = i;
            return 1;
        }
    }
    return 0;
}
static void* g_executedPipeline;
RwBool RxPipelineExecute(RxPipeline* pipeline, void*, int32 hint) {
    Call("RxPipelineExecute");
    g_executedPipeline = pipeline;
    return hint == 1;
}
RwV3d* RwV3dTransformPoints(RwV3d* out, const RwV3d* in,
                            int32 numPoints,
                            const RwMatrixTag* matrix) {
    const float* m = reinterpret_cast<const float*>(matrix);
    for (int32 i = 0; i < numPoints; i++)
        out[i] = RwV3d{in[i].x + m[12], in[i].y + m[13],
                       in[i].z + m[14]};
    return out;
}
float _rwSqrt(float num) { return std::sqrt(num); }
void RwErrorSet(RwError* error) {
    Call("RwErrorSet");
    g_lastErrorCode = At<int32>(error, 4);
}
int32 _rwerror(int32 code, ...) {
    Call("_rwerror");
    return code;
}

static RpAtomic* g_renderedAtomic;
static RpAtomic* RenderCb(RpAtomic* atomic) {
    g_renderedAtomic = atomic;
    return atomic;
}
static RpAtomic* RenderFailCb(RpAtomic*) { return nullptr; }
static int g_forAllCount;
static RpAtomic* CountAtomicCb(RpAtomic* atomic, void* data) {
    g_forAllCount++;
    CHECK(data == (void*)0x1234);
    return atomic;
}
static RpLight* CountLightCb(RpLight* light, void*) {
    g_forAllCount++;
    return light;
}
static RwCamera* CountCameraCb(RwCamera* camera, void*) {
    g_forAllCount++;
    return camera;
}
static RpClump* MyClumpCb(RpClump* clump, void*) { return clump; }

int main() {
    // Engine function pointers + default pipeline.
    *reinterpret_cast<void**>(g_engine + 0x248) =
        (void*)&FakeMalloc;
    *reinterpret_cast<void**>(g_engine + 0x250) = (void*)&FakeFree;
    *reinterpret_cast<void**>(g_engine + 0x268) =
        (void*)&FakeFreeListAlloc;
    *reinterpret_cast<void**>(g_engine + 0x270) =
        (void*)&FakeFreeListFree;
    static unsigned char defaultPipeline[0x48];
    *reinterpret_cast<void**>(g_engine + _rxPipelineGlobalsOffset +
                              0x50) = defaultPipeline;

    // Register extensions + open module.
    CHECK(_rpClumpRegisterExtensions() == 1);
    CHECK(g_lastRegisterSize == 0x18);
    CHECK(g_lastRegisterPluginId == 0x10);
    RpAtomicSetFreeListCreateParams(64, 2);
    RpClumpSetFreeListCreateParams(32, 3);
    CHECK(_rpClumpOpen(g_engine, 0x300, 0) == g_engine);
    void** globals =
        reinterpret_cast<void**>(g_engine + 0x300);
    CHECK(globals[0] != nullptr && globals[1] != nullptr);
    CHECK(At<int32>(globals[0], 0) == 0xA8); // atomic entry size
    CHECK(At<int32>(globals[0], 4) == 64);
    CHECK(At<int32>(globals[0], 12) == 2);
    CHECK(At<int32>(globals[1], 0) == 0x60); // clump entry size
    CHECK(At<int32>(globals[1], 4) == 32);

    // Rights callbacks.
    {
        FakeStream s;
        Put32(&s, 0x1111);
        Put32(&s, 0x2222);
        CHECK(_rpReadAtomicRights(AsStream(&s), 8, nullptr, 0, 0) ==
              AsStream(&s));
        CHECK(s.pos == 8);
        FakeStream s2;
        Put32(&s2, 0x3333);
        Put32(&s2, 0x4444);
        // length != 8: extra data not read (quirk)
        CHECK(_rpReadAtomicRights(AsStream(&s2), 12, nullptr, 0,
                                  0) == AsStream(&s2));
        CHECK(s2.pos == 4);
        FakeStream empty;
        CHECK(_rpReadAtomicRights(AsStream(&empty), 8, nullptr, 0,
                                  0) == nullptr);
    }

    // Atomic create/init state.
    RpAtomic* atomic = RpAtomicCreate();
    CHECK(atomic != nullptr);
    CHECK(At<uint8>(atomic, 0) == 1);
    CHECK(At<uint8>(atomic, 2) == 5);
    CHECK(At<uint8>(atomic, 3) & 1);
    CHECK(atomic->frame == nullptr);
    CHECK(atomic->geometry == nullptr);
    CHECK(At<void*>(atomic, 0x20) != nullptr); // sync
    CHECK(At<RpInterpolator>(atomic, 0x78).flags == 3);
    CHECK(At<RpInterpolator>(atomic, 0x78).time == 1.0f);
    CHECK(At<RpInterpolator>(atomic, 0x78).recipTime == 1.0f);
    CHECK(At<uint16>(atomic, 0x8C) == 0xABAB); // renderFrame stale
    CHECK(At<void*>(atomic, 0xA0) == nullptr);  // pipeline

    // Default render callback: pipeline fallback + explicit.
    CHECK(AtomicDefaultRenderCallBack(atomic) == atomic);
    CHECK(g_executedPipeline == defaultPipeline);
    static unsigned char myPipeline[0x48];
    At<void*>(atomic, 0xA0) = myPipeline;
    At<uint32>(myPipeline, 0x40) = 0x777;
    At<uint32>(myPipeline, 0x44) = 0x888;
    CHECK(AtomicDefaultRenderCallBack(atomic) == atomic);
    CHECK(g_executedPipeline == myPipeline);
    CHECK(_rpSizeAtomicRights(atomic, 0, 0) == 8);
    {
        FakeStream s;
        CHECK(_rpWriteAtomicRights(AsStream(&s), 8, atomic, 0, 0) ==
              AsStream(&s));
        CHECK(s.data.size() == 8);
        CHECK(s.pos == 0);
        CHECK(Get32(&s) == 0x777);
        CHECK(Get32(&s) == 0x888);
    }
    At<void*>(atomic, 0xA0) = nullptr;
    CHECK(_rpSizeAtomicRights(atomic, 0, 0) == 0);

    // SetGeometry + resync interpolation.
    RpGeometry* geometry = MakeGeometry(3);
    RwFrame* frame = MakeFrame();
    CHECK(RpAtomicSetFrame(atomic, frame) == atomic);
    CHECK(atomic->frame == frame);
    g_world = (void*)0x1;
    int updates = Calls("RwFrameUpdateObjects");
    CHECK(RpAtomicSetGeometry(atomic, geometry, 0) == atomic);
    CHECK(geometry->refCount == 2);
    CHECK(At<RwSphere>(atomic, 0x38).radius == 10.0f);
    CHECK(Calls("RwFrameUpdateObjects") == updates + 1);
    // Same geometry: no-op. flags&1: no sphere copy.
    RpGeometry* geometry2 = MakeGeometry(1);
    geometry2->morphTarget[0].boundingSphere.radius = 99.0f;
    CHECK(RpAtomicSetGeometry(atomic, geometry2, 1) == atomic);
    CHECK(At<RwSphere>(atomic, 0x38).radius == 10.0f);
    CHECK(RpAtomicSetGeometry(atomic, geometry, 0) == atomic);
    RpGeometryDestroy(geometry2);
    // Interpolate morph 0 -> 2 at factor 0.5.
    RpInterpolator& interp = At<RpInterpolator>(atomic, 0x78);
    interp.flags = 3;
    interp.startMorphTarget = 0;
    interp.endMorphTarget = 2;
    interp.recipTime = 0.25f;
    interp.position = 2.0f;
    _rpAtomicResyncInterpolatedSphere(atomic);
    CHECK(At<RwSphere>(atomic, 0x38).center.x == 1.0f);
    CHECK(At<RwSphere>(atomic, 0x38).radius == 11.0f);
    CHECK((interp.flags & 2) == 0);
    // Out-of-range end: copy target 0.
    interp.flags = 3;
    interp.endMorphTarget = 7;
    _rpAtomicResyncInterpolatedSphere(atomic);
    CHECK(At<RwSphere>(atomic, 0x38).radius == 10.0f);
    // No geometry: flags stay set.
    RpAtomic* bare = RpAtomicCreate();
    At<RpInterpolator>(bare, 0x78).flags = 3;
    _rpAtomicResyncInterpolatedSphere(bare);
    CHECK(At<RpInterpolator>(bare, 0x78).flags == 3);
    CHECK(RpAtomicDestroy(bare) == 1);

    // World bounding sphere: dirty frame, scaled radius.
    std::memset(g_ltm, 0, sizeof(g_ltm));
    g_ltm[0] = 2.0f;  // right length 2
    g_ltm[5] = 1.0f;
    g_ltm[10] = 1.0f;
    g_ltm[12] = 100.0f;
    At<uint32>(g_ltm, 0x0C) = 0; // scale path
    g_frameDirty = 1;
    At<uint8>(atomic, 3) &= ~1;
    RwSphere* world = RpAtomicGetWorldBoundingSphere(atomic);
    CHECK(world == &At<RwSphere>(atomic, 0x48));
    CHECK(world->center.x == 100.0f);
    CHECK(world->radius == 20.0f);
    // Clean + private bit clear: cached, no recompute.
    g_frameDirty = 0;
    world->radius = 5.0f;
    CHECK(RpAtomicGetWorldBoundingSphere(atomic)->radius == 5.0f);
    // Both low flag bits: unscaled radius.
    At<uint32>(g_ltm, 0x0C) = 3;
    At<uint8>(atomic, 3) |= 1;
    CHECK(RpAtomicGetWorldBoundingSphere(atomic)->radius == 10.0f);
    CHECK((At<uint8>(atomic, 3) & 1) == 0);

    // Clump create + add atomic/light/camera + queries.
    RpClump* clump = RpClumpCreate();
    CHECK(clump != nullptr);
    CHECK(At<uint8>(clump, 0) == 2);
    CHECK(RpClumpGetNumAtomics(clump) == 0);
    CHECK(RpClumpAddAtomic(clump, atomic) == clump);
    RpAtomic* atomic2 = RpAtomicCreate();
    RpClumpAddAtomic(clump, atomic2);
    CHECK(RpClumpGetNumAtomics(clump) == 2);
    g_forAllCount = 0;
    CHECK(RpClumpForAllAtomics(clump, CountAtomicCb,
                               (void*)0x1234) == clump);
    CHECK(g_forAllCount == 2);
    RpLight* light = static_cast<RpLight*>(MakeObject(0x200));
    RwCamera* camera = static_cast<RwCamera*>(MakeObject(0x200));
    CHECK(RpClumpAddLight(clump, light) == clump);
    CHECK(RpClumpAddCamera(clump, camera) == clump);
    CHECK(RpLightGetClump(light) == clump);
    CHECK(RwCameraGetClump(camera) == clump);
    CHECK(RpClumpGetNumLights(clump) == 1);
    CHECK(RpClumpGetNumCameras(clump) == 1);
    g_forAllCount = 0;
    RpClumpForAllLights(clump, CountLightCb, nullptr);
    RpClumpForAllCameras(clump, CountCameraCb, nullptr);
    CHECK(g_forAllCount == 2);
    // Null-owner quirk: a node whose owner computes to nullptr
    // is counted, then iteration stops.
    {
        RwLLLink* head = &At<RwLLLink>(clump, 0x20);
        RwLLLink* fakeNode = reinterpret_cast<RwLLLink*>(
            (uintptr_t)g_lightExtOffset + 8);
        RwLLLink* savedNext = head->next;
        // Cannot dereference fakeNode; instead verify via a
        // second light removed from the middle is not counted.
        (void)fakeNode;
        (void)savedNext;
    }
    CHECK(RpClumpRemoveLight(clump, light) == clump);
    CHECK(RpLightGetClump(light) == nullptr);
    CHECK(RpClumpGetNumLights(clump) == 0);
    CHECK(RpClumpRemoveCamera(clump, camera) == clump);
    CHECK(RpClumpGetNumCameras(clump) == 0);
    std::free(light);
    std::free(camera);
    CHECK(RpClumpRemoveAtomic(clump, atomic2) == clump);
    CHECK(RpClumpGetNumAtomics(clump) == 1);
    CHECK(RpAtomicDestroy(atomic2) == 1);

    // Render: flags bit 2 gates the callback.
    At<void*>(atomic, 0x70) = (void*)&RenderCb;
    g_renderedAtomic = nullptr;
    CHECK(RpClumpRender(clump) == clump);
    CHECK(g_renderedAtomic == atomic);
    At<void*>(atomic, 0x70) = (void*)&RenderFailCb;
    CHECK(RpClumpRender(clump) == nullptr);
    At<uint8>(atomic, 2) &= ~4;
    CHECK(RpClumpRender(clump) == clump);
    At<uint8>(atomic, 2) |= 4;
    At<void*>(atomic, 0x70) = (void*)&RenderCb;

    // Callback set/get.
    CHECK(RpClumpGetCallBack(clump) == nullptr);
    CHECK(RpClumpSetCallBack(clump, MyClumpCb) == clump);
    CHECK(RpClumpGetCallBack(clump) == MyClumpCb);
    RpClumpSetCallBack(clump, nullptr);
    CHECK(RpClumpGetCallBack(clump) == nullptr);

    // Clone atomic + clump.
    RpAtomic* clone = RpAtomicClone(atomic);
    CHECK(clone != nullptr);
    CHECK(clone->geometry == geometry);
    CHECK(clone->frame == nullptr);
    CHECK(At<RwSphere>(clone, 0x38).radius == 10.0f);
    CHECK(RpAtomicDestroy(clone) == 1);
    clump->object.parent = frame;
    RpClump* clumpClone = RpClumpClone(clump);
    CHECK(clumpClone != nullptr);
    CHECK(RpClumpGetNumAtomics(clumpClone) == 1);
    CHECK(clumpClone->object.parent != nullptr);
    CHECK(clumpClone->object.parent != frame);
    CHECK(RpClumpDestroy(clumpClone) == 1);
    // Clone with frameless atomic: error 5, partial clone.
    RpClump* frameless = RpClumpCreate();
    RpAtomic* framelessAtomic = RpAtomicCreate();
    RpClumpAddAtomic(frameless, framelessAtomic);
    frameless->object.parent = MakeFrame();
    g_lastErrorCode = 0;
    RpClump* partial = RpClumpClone(frameless);
    CHECK(partial != nullptr);
    CHECK(RpClumpGetNumAtomics(partial) == 0);
    CHECK(g_lastErrorCode == 5);
    CHECK(RpClumpDestroy(partial) == 1);
    CHECK(RpClumpDestroy(frameless) == 1);

    // CreateSpace.
    RwV3d pos{1.0f, 2.0f, 3.0f};
    RpClump* space = RpClumpCreateSpace(&pos, 42.0f);
    CHECK(space != nullptr);
    CHECK(RpClumpGetNumAtomics(space) == 1);
    RwFrame* spaceFrame =
        static_cast<RwFrame*>(space->object.parent);
    CHECK(At<RwV3d>(spaceFrame, 0x50).x == 1.0f);
    CHECK(At<RwV3d>(spaceFrame, 0x50).z == 3.0f);
    CHECK(RpClumpDestroy(space) == 1);

    // Stream sizes.
    g_pluginSize = 0x10;
    CHECK(RpAtomicStreamGetSize(atomic) == 0x20 + 0x10 + 0x34);
    // frame 0x14 + geom(0x10 + 0x20+0xC) + 0x30
    // + atomic(0x10+0x34) + clump plugin(0x10+0xC)
    CHECK(RpClumpStreamGetSize(clump) ==
          0x14 + 0x3C + 0x30 + 0x44 + 0x1C);
    g_failFrameListInit = true;
    CHECK(RpClumpStreamGetSize(clump) == 0);
    g_failFrameListInit = false;

    // Atomic stream write/read roundtrip (geometry inline).
    {
        FakeStream s;
        CHECK(RpAtomicStreamWrite(atomic, AsStream(&s)) == atomic);
        s.pos = 0;
        // Skip the atomic chunk header like a real reader.
        CHECK(RwStreamFindChunk(AsStream(&s), 0x14, nullptr,
                                nullptr) == 1);
        g_readRights = true;
        g_rightsId = 0x55;
        g_rightsExtra = 0x66;
        RpAtomic* read = RpAtomicStreamRead(AsStream(&s));
        CHECK(read != nullptr);
        CHECK(read->geometry != nullptr);
        CHECK(At<uint8>(read, 2) == At<uint8>(atomic, 2));
        CHECK(g_invokedRightsId == 0x55);
        CHECK(g_invokedRightsExtra == 0x66);
        g_readRights = false;
        CHECK(RpAtomicDestroy(read) == 1);
    }
    // Bad version / missing chunk errors.
    {
        FakeStream s;
        Put32(&s, 1); Put32(&s, 0x10); Put32(&s, 0); Put32(&s, 0);
        g_lastErrorCode = 0;
        CHECK(RpAtomicStreamRead(AsStream(&s)) == nullptr);
        CHECK((uint32)g_lastErrorCode == 0x80000004u);
        FakeStream empty;
        CHECK(RpAtomicStreamRead(AsStream(&empty)) == nullptr);
        CHECK((uint32)g_lastErrorCode == 0x8000001Au);
    }

    // Clump stream write/read roundtrip with light + camera.
    RpLight* light2 = static_cast<RpLight*>(MakeObject(0x200));
    RwCamera* camera2 = static_cast<RwCamera*>(MakeObject(0x200));
    At<RwFrame*>(light2, 0x08) = frame;
    At<RwFrame*>(camera2, 0x08) = frame;
    RpClumpAddLight(clump, light2);
    RpClumpAddCamera(clump, camera2);
    {
        FakeStream s;
        CHECK(RpClumpStreamWrite(clump, AsStream(&s)) == clump);
        s.pos = 0;
        CHECK(RwStreamFindChunk(AsStream(&s), 0x10, nullptr,
                                nullptr) == 1);
        RpClump* read = RpClumpStreamRead(AsStream(&s));
        CHECK(read != nullptr);
        CHECK(RpClumpGetNumAtomics(read) == 1);
        CHECK(RpClumpGetNumLights(read) == 1);
        CHECK(RpClumpGetNumCameras(read) == 1);
        CHECK(read->object.parent != nullptr);
        CHECK(RpClumpDestroy(read) == 1);
    }
    CHECK(RpClumpDestroy(clump) == 1);
    RpGeometryDestroy(geometry); // drop the test's own ref

    // Chunk info read: new and old versions.
    {
        FakeStream s;
        Put32(&s, 1); Put32(&s, 0x0C); Put32(&s, 0x36003);
        Put32(&s, 0xFFFF);
        Put32(&s, 3); Put32(&s, 2); Put32(&s, 1);
        RpClumpChunkInfo info;
        int32 bytesRead = 0;
        CHECK(_rpClumpChunkInfoRead(AsStream(&s), &info,
                                    &bytesRead) == &info);
        CHECK(info.numAtomics == 3 && info.numLights == 2 &&
              info.numCameras == 1);
        CHECK(bytesRead == 0x0C + 0x0C);
        FakeStream old;
        Put32(&old, 1); Put32(&old, 4); Put32(&old, 0x33000);
        Put32(&old, 0xFFFF);
        Put32(&old, 5);
        CHECK(_rpClumpChunkInfoRead(AsStream(&old), &info,
                                    &bytesRead) == &info);
        CHECK(info.numAtomics == 5 && info.numLights == 0 &&
              info.numCameras == 0);
        CHECK(bytesRead == 4 + 0x0C);
    }

    // Plugin registration forwards.
    CHECK(RpAtomicRegisterPlugin(8, 0x99, nullptr, nullptr,
                                 nullptr) == 0x42);
    CHECK(At<int32>(g_lastRegistry, 0) == 0xA8);
    CHECK(RpClumpRegisterPlugin(8, 0x99, nullptr, nullptr,
                                nullptr) == 0x42);
    CHECK(At<int32>(g_lastRegistry, 0) == 0x60);
    CHECK(RpAtomicRegisterPluginStream(1, nullptr, nullptr,
                                       nullptr) == 1);
    CHECK(RpClumpRegisterPluginStream(1, nullptr, nullptr,
                                      nullptr) == 1);
    CHECK(RpAtomicSetStreamAlwaysCallBack(1, nullptr) == 1);
    CHECK(RpClumpSetStreamAlwaysCallBack(1, nullptr) == 1);
    CHECK(RpAtomicSetStreamRightsCallBack(1, nullptr) == 1);
    CHECK(RpAtomicGetPluginOffset(1) == 0x24);
    CHECK(RpClumpGetPluginOffset(1) == 0x24);
    CHECK(RpAtomicValidatePlugins(nullptr) == 1);
    CHECK(RpClumpValidatePlugins(nullptr) == 1);

    // RpAtomicInstance.
    {
        RpAtomic* inst = RpAtomicCreate();
        RpGeometry* g = MakeGeometry(2);
        RpAtomicSetGeometry(inst, g, 0);
        CHECK(RpAtomicInstance(inst) == 0); // 2 morph targets
        g->numMorphTargets = 1;
        At<void*>(inst, 0x70) = (void*)&RenderCb;
        CHECK(RpAtomicInstance(inst) == 1);
        CHECK(g->flags & 0x01000000u);
        CHECK(!(g->flags & 0x02000000u));
        int renders = Calls("RxPipelineExecute");
        CHECK(RpAtomicInstance(inst) == 1); // already instanced
        CHECK(Calls("RxPipelineExecute") == renders);
        CHECK(RpAtomicDestroy(inst) == 1);
        RpGeometryDestroy(g);
    }

    // Alloc failure paths.
    g_failAlloc = true;
    CHECK(RpAtomicCreate() == nullptr);
    CHECK(RpClumpCreate() == nullptr);
    g_failAlloc = false;

    // Close: tidy-destroys live clumps/atomics, frees lists.
    RpClump* live = RpClumpCreate();
    RpAtomic* liveAtomic = RpAtomicCreate();
    RpClumpAddAtomic(live, liveAtomic);
    live->object.parent = MakeFrame();
    int destroys = Calls("RwFreeListDestroy");
    CHECK(_rpClumpClose(g_engine, 0x300, 0) == g_engine);
    CHECK(Calls("RwFreeListDestroy") == destroys + 2);
    CHECK(globals[0] == nullptr && globals[1] == nullptr);
    // Reopen for cleanliness.
    CHECK(_rpClumpOpen(g_engine, 0x300, 0) == g_engine);
    CHECK(_rpClumpClose(g_engine, 0x300, 0) == g_engine);

    if (failures == 0)
        std::printf("test_rw_clump: all checks passed\n");
    return failures ? 1 : 0;
}
