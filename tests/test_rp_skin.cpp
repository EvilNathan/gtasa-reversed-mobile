// Host tests for RpSkin (rpskin.cpp). No device, no game
// process. None of the RenderWare externals this TU calls are
// reversed yet (ledger: unmapped/wrapper-known), so they get
// strong recording fakes with the original mangled names.
// No libc/libm/std::/new/delete/vtable/typeinfo stubs.
#undef NDEBUG
#include "../source/game/Renderer/RpSkin.h"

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
static int32 g_engineOffset = 0x40;
static int32 g_atomicOffset = 0xB0;
static int32 g_geometryOffset = 0xB0;
static int32 g_matfxOffset = -1; // RwEngineGetPluginOffset(0x120)
static int32 g_toonOffset = -1;  // RwEngineGetPluginOffset(0x12E)
static int32 g_atomicMatfxOffset = 0xB8;
static uint32 g_pipelinesFlags;
static RpSkinType g_attachType;
static RwBool g_initializeResult = 1;
static bool g_failMalloc;
static int32 g_freeListEntrySize, g_freeListBlockSize;
static int32 g_freeListAlignment, g_freeListPrealloc;
static void* g_freeListStorage;
static int32 g_splitSize = 7;
static bool g_splitReadOk = true, g_splitWriteOk = true;
static bool g_nativeOk = true;
static int32 g_nativeSize = 99;

using Ctor = void* (*)(void*, int32, int32);
using Copy = void* (*)(void*, const void*, int32, int32);
using ReadCB = RwStream* (*)(RwStream*, int32, void*, int32, int32);
using WriteCB =
    RwStream* (*)(RwStream*, int32, const void*, int32, int32);
using GetSizeCB = int32 (*)(const void*, int32, int32);
static Ctor g_skinOpen, g_skinClose, g_atomicCtor, g_atomicDtor;
static Ctor g_geometryCtor, g_geometryDtor;
static Copy g_atomicCopy, g_geometryCopy;
static ReadCB g_atomicRead, g_geometryRead;
static WriteCB g_atomicWrite, g_geometryWrite;
static GetSizeCB g_atomicGetSize, g_geometrySize;
static int32 (*g_atomicAlways)(void*, int32, int32);
static int32 (*g_atomicRights)(void*, int32, int32, uint32);

// ---- globals + engine block ----
extern "C" SkinGlobals _rpSkinGlobals;
SkinGlobals _rpSkinGlobals;
alignas(16) static unsigned char g_engine[0x400];
extern "C" void* RwEngineInstance;
void* RwEngineInstance = g_engine;

static void* FakeMalloc(uint32 size) {
    Call("malloc");
    if (g_failMalloc)
        return nullptr;
    return std::malloc(size ? size : 1);
}
static void FakeFree(void* mem) {
    Call("free");
    std::free(mem);
}
static void* FakeFreeListAlloc(RwFreeList*) {
    Call("freeListAlloc");
    void* entry = std::malloc(sizeof(RpSkin));
    std::memset(entry, 0xAB, sizeof(RpSkin));
    return entry;
}
static void FakeFreeListFree(RwFreeList*, void* entry) {
    Call("freeListFree");
    std::free(entry);
}
static void InstallEngine() {
    At<void*>(g_engine, 0x248) = reinterpret_cast<void*>(&FakeMalloc);
    At<void*>(g_engine, 0x250) = reinterpret_cast<void*>(&FakeFree);
    At<void*>(g_engine, 0x268) =
        reinterpret_cast<void*>(&FakeFreeListAlloc);
    At<void*>(g_engine, 0x270) =
        reinterpret_cast<void*>(&FakeFreeListFree);
}

// ---- fake stream ----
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
static void Put(FakeStream* s, const void* p, size_t n) {
    const uint8* b = static_cast<const uint8*>(p);
    s->data.insert(s->data.end(), b, b + n);
}
template <typename T>
static void PutT(FakeStream* s, T v) {
    Put(s, &v, sizeof(v));
}
static bool Take(FakeStream* s, void* p, uint32 n) {
    if (s->pos + n > s->data.size())
        return false;
    std::memcpy(p, s->data.data() + s->pos, n);
    s->pos += n;
    return true;
}

// ---- external fakes (strong; none reversed yet) ----
extern "C" RwBool _rpSkinInitialize(RpGeometry*) {
    Call("initialize");
    return g_initializeResult;
}
extern "C" void _rpSkinDeinitialize(RpGeometry*) {
    Call("deinitialize");
}
int32 RwEngineRegisterPlugin(int32 size, uint32 pluginID, Ctor ctor,
                             Ctor dtor) {
    Call("engineRegister");
    CHECK(size == 0 && pluginID == 0x116);
    g_skinOpen = ctor;
    g_skinClose = dtor;
    return g_engineOffset;
}
int32 RpAtomicRegisterPlugin(int32 size, uint32 pluginID, Ctor ctor,
                             Ctor dtor, Copy copy) {
    Call("atomicRegister");
    CHECK(size == 8 && pluginID == 0x116);
    g_atomicCtor = ctor;
    g_atomicDtor = dtor;
    g_atomicCopy = copy;
    return g_atomicOffset;
}
RwBool RpAtomicRegisterPluginStream(uint32 pluginID, ReadCB read,
                                    WriteCB write,
                                    GetSizeCB getSize) {
    Call("atomicRegisterStream");
    CHECK(pluginID == 0x116);
    g_atomicRead = read;
    g_atomicWrite = write;
    g_atomicGetSize = getSize;
    return 1;
}
RwBool RpAtomicSetStreamAlwaysCallBack(
    uint32 pluginID, int32 (*cb)(void*, int32, int32)) {
    CHECK(pluginID == 0x116);
    g_atomicAlways = cb;
    return 1;
}
RwBool RpAtomicSetStreamRightsCallBack(
    uint32 pluginID, int32 (*cb)(void*, int32, int32, uint32)) {
    CHECK(pluginID == 0x116);
    g_atomicRights = cb;
    return 1;
}
int32 RpGeometryRegisterPlugin(int32 size, uint32 pluginID, Ctor ctor,
                               Ctor dtor, Copy copy) {
    Call("geometryRegister");
    CHECK(size == 8 && pluginID == 0x116);
    g_geometryCtor = ctor;
    g_geometryDtor = dtor;
    g_geometryCopy = copy;
    return g_geometryOffset;
}
RwBool RpGeometryRegisterPluginStream(uint32 pluginID, ReadCB read,
                                      WriteCB write,
                                      GetSizeCB getSize) {
    Call("geometryRegisterStream");
    CHECK(pluginID == 0x116);
    g_geometryRead = read;
    g_geometryWrite = write;
    g_geometrySize = getSize;
    return 1;
}
int32 RwEngineGetPluginOffset(uint32 pluginID) {
    Call("engineGetOffset");
    if (pluginID == 0x120)
        return g_matfxOffset;
    if (pluginID == 0x12E)
        return g_toonOffset;
    return -1;
}
int32 RpAtomicGetPluginOffset(uint32 pluginID) {
    Call("atomicGetOffset");
    CHECK(pluginID == 0x120);
    return g_atomicMatfxOffset;
}
RwBool _rpSkinPipelinesCreate(uint32 flags) {
    Call("pipelinesCreate");
    g_pipelinesFlags = flags;
    return 1;
}
void _rpSkinPipelinesDestroy() { Call("pipelinesDestroy"); }
RpAtomic* _rpSkinPipelinesAttach(RpAtomic* atomic, RpSkinType type) {
    Call("pipelinesAttach");
    g_attachType = type;
    return atomic;
}
RwFreeList* RwFreeListCreateAndPreallocateSpace(
    int32 entrySize, int32 entriesPerBlock, int32 alignment,
    int32 numBlocksToPrealloc, RwFreeList* freeList) {
    Call("freeListCreate");
    g_freeListEntrySize = entrySize;
    g_freeListBlockSize = entriesPerBlock;
    g_freeListAlignment = alignment;
    g_freeListPrealloc = numBlocksToPrealloc;
    g_freeListStorage = freeList;
    return freeList;
}
void RwFreeListDestroy(RwFreeList*) { Call("freeListDestroy"); }
uint32 RwStreamRead(RwStream* stream, void* buffer, uint32 length) {
    Call("streamRead");
    FakeStream* s = AsFake(stream);
    if (!Take(s, buffer, length))
        return 0;
    return length;
}
RwStream* RwStreamWrite(RwStream* stream, const void* buffer,
                        uint32 length) {
    Call("streamWrite");
    Put(AsFake(stream), buffer, length);
    return stream;
}
RwStream* RwStreamSkip(RwStream* stream, uint32 offset) {
    Call("streamSkip");
    FakeStream* s = AsFake(stream);
    if (s->pos + offset > s->data.size())
        return nullptr;
    s->pos += offset;
    return stream;
}
RwStream* RwStreamReadInt32(RwStream* stream, int32* ints,
                            uint32 numBytes) {
    Call("streamReadInt32");
    return Take(AsFake(stream), ints, numBytes) ? stream : nullptr;
}
RwStream* RwStreamWriteInt32(RwStream* stream, const int32* ints,
                             uint32 numBytes) {
    Call("streamWriteInt32");
    Put(AsFake(stream), ints, numBytes);
    return stream;
}
RwStream* RwStreamReadReal(RwStream* stream, float* reals,
                           uint32 numBytes) {
    Call("streamReadReal");
    return Take(AsFake(stream), reals, numBytes) ? stream : nullptr;
}
RwStream* RwStreamWriteReal(RwStream* stream, const float* reals,
                            uint32 numBytes) {
    Call("streamWriteReal");
    Put(AsFake(stream), reals, numBytes);
    return stream;
}
void* RwMemNative32(void* mem, uint32) {
    Call("memNative32");
    return mem;
}
RwStream* _rpSkinGeometryNativeRead(RwStream* stream, RpGeometry*) {
    Call("nativeRead");
    return g_nativeOk ? stream : nullptr;
}
RwStream* _rpSkinGeometryNativeWrite(RwStream* stream,
                                     const RpGeometry*) {
    Call("nativeWrite");
    return g_nativeOk ? stream : nullptr;
}
int32 _rpSkinGeometryNativeSize(const RpGeometry*) {
    Call("nativeSize");
    return g_nativeSize;
}
RwStream* _rpSkinSplitDataStreamRead(RwStream* stream, RpSkin*) {
    Call("splitRead");
    return g_splitReadOk ? stream : nullptr;
}
RwStream* _rpSkinSplitDataStreamWrite(RwStream* stream,
                                      const RpSkin*) {
    Call("splitWrite");
    return g_splitWriteOk ? stream : nullptr;
}
int32 _rpSkinSplitDataStreamGetSize(const RpSkin*) {
    Call("splitSize");
    return g_splitSize;
}

// ---- fixtures ----
struct GeometryBuf {
    alignas(16) unsigned char bytes[0x100];
    RpGeometry* get() {
        return reinterpret_cast<RpGeometry*>(bytes);
    }
    GeometryBuf(int32 numVertices = 2, uint32 flags = 0) {
        std::memset(bytes, 0, sizeof(bytes));
        get()->numVertices = numVertices;
        get()->flags = flags;
    }
};
struct AtomicBuf {
    alignas(16) unsigned char bytes[0x100];
    RpAtomic* get() { return reinterpret_cast<RpAtomic*>(bytes); }
    AtomicBuf(RpGeometry* geometry = nullptr) {
        std::memset(bytes, 0, sizeof(bytes));
        get()->geometry = geometry;
    }
};
static RpSkin*& SkinSlot(RpGeometry* g) {
    return At<RpSkin*>(g, g_geometryOffset);
}

int main() {
    InstallEngine();
    std::memset(&_rpSkinGlobals, 0, sizeof(_rpSkinGlobals));

    // PluginAttach: offsets stored, callbacks captured, always 1.
    CHECK(RpSkinPluginAttach() == 1);
    CHECK(_rpSkinGlobals.engineOffset == g_engineOffset);
    CHECK(_rpSkinGlobals.atomicOffset == g_atomicOffset);
    CHECK(_rpSkinGlobals.geometryOffset == g_geometryOffset);
    CHECK(g_skinOpen && g_skinClose && g_atomicCtor && g_atomicDtor);
    CHECK(g_geometryCtor && g_geometryDtor && g_atomicRead);
    CHECK(g_geometryRead && g_geometryWrite && g_geometrySize);
    CHECK(g_atomicAlways && g_atomicRights);

    // Constructors/destructors/copy/write/getSize quirks.
    AtomicBuf atomic;
    At<void*>(atomic.get(), g_atomicOffset) = &atomic;
    CHECK(g_atomicCtor(atomic.get(), 0, 8) == atomic.get());
    CHECK(At<void*>(atomic.get(), g_atomicOffset) == nullptr);
    At<void*>(atomic.get(), g_atomicOffset) = &atomic;
    AtomicBuf atomic2;
    CHECK(g_atomicCopy(atomic2.get(), atomic.get(), 0, 8) ==
          atomic2.get());
    CHECK(At<void*>(atomic2.get(), g_atomicOffset) == &atomic);
    CHECK(g_atomicDtor(atomic.get(), 0, 8) == atomic.get());
    CHECK(At<void*>(atomic.get(), g_atomicOffset) == nullptr);
    CHECK(g_atomicDtor(atomic.get(), 0, 8) == atomic.get());
    GeometryBuf geometry;
    SkinSlot(geometry.get()) =
        reinterpret_cast<RpSkin*>(&geometry);
    GeometryBuf geometry2;
    CHECK(g_geometryCopy(geometry2.get(), geometry.get(), 0, 8) ==
          geometry2.get());
    CHECK(SkinSlot(geometry2.get()) == nullptr); // not copied
    CHECK(g_geometryCtor(geometry.get(), 0, 8) == geometry.get());
    CHECK(SkinSlot(geometry.get()) == nullptr);
    FakeStream stream;
    CHECK(g_atomicWrite(AsStream(&stream), 0, atomic.get(), 0, 8) ==
          AsStream(&stream));
    CHECK(g_atomicGetSize(atomic.get(), 0, 8) == 0);

    // SkinOpen/Close: pipeline flags, free list, matrix cache.
    RpSkinSetFreeListCreateParams(33, 5);
    g_matfxOffset = 0x10;
    g_toonOffset = -1;
    void* instance = &atomic;
    CHECK(g_skinOpen(instance, 0, 0) == instance);
    CHECK(g_pipelinesFlags == 3); // generic|matfx
    CHECK(g_freeListEntrySize == 0x68 && g_freeListBlockSize == 33);
    CHECK(g_freeListAlignment == 4 && g_freeListPrealloc == 5);
    CHECK(_rpSkinGlobals.freeList ==
          reinterpret_cast<RwFreeList*>(g_freeListStorage));
    CHECK(_rpSkinGlobals.matrixCache.unaligned != nullptr);
    CHECK(reinterpret_cast<uintptr_t>(
              _rpSkinGlobals.matrixCache.aligned) %
              16 ==
          0);
    CHECK(_rpSkinGetAlignedMatrixCache() ==
          _rpSkinGlobals.matrixCache.aligned);
    CHECK(_rpSkinGlobals.module.numInstances == 1);
    const int creates = Calls("pipelinesCreate");
    g_skinOpen(instance, 0, 0); // second open: no recreation
    CHECK(Calls("pipelinesCreate") == creates);
    CHECK(_rpSkinGlobals.module.numInstances == 2);
    CHECK(g_skinClose(instance, 0, 0) == instance);
    CHECK(Calls("pipelinesDestroy") == 0);
    RwMatrixTag* aligned = _rpSkinGlobals.matrixCache.aligned;
    g_skinClose(instance, 0, 0);
    CHECK(Calls("pipelinesDestroy") == 1);
    CHECK(Calls("freeListDestroy") == 1);
    CHECK(_rpSkinGlobals.freeList == nullptr);
    CHECK(_rpSkinGlobals.matrixCache.unaligned == nullptr);
    CHECK(_rpSkinGlobals.matrixCache.aligned == aligned); // dangling
    // Reopen with toon only, then close again for later tests.
    g_matfxOffset = -1;
    g_toonOffset = 0x10;
    g_skinOpen(instance, 0, 0);
    CHECK(g_pipelinesFlags == 5); // generic|toon
    g_skinClose(instance, 0, 0);
    g_matfxOffset = -1;
    g_toonOffset = -1;
    g_skinOpen(instance, 0, 0);
    CHECK(g_pipelinesFlags == 1); // generic only
    CHECK(_rpSkinGlobals.module.numInstances == 1);

    // RpSkinCreate: computed maxWeights/used bones, layout, getters.
    RwMatrixWeights weights[3] = {{1, 0, 0, 0},
                                  {0.5f, 0.5f, 0, 0},
                                  {0.25f, 0.25f, 0.25f, 0.25f}};
    uint32 indices[3] = {5, 5 | (7 << 8), 7 | (9 << 8) | (5 << 16) |
                                              (11 << 24)};
    unsigned char matrices[12 * 0x40];
    for (int i = 0; i < 12 * 0x40; i++)
        matrices[i] = static_cast<unsigned char>(i);
    RpSkin* skin = RpSkinCreate(
        3, 12, weights, indices,
        reinterpret_cast<RwMatrixTag*>(matrices));
    CHECK(skin != nullptr);
    CHECK(RpSkinGetNumBones(skin) == 12);
    CHECK(skin->vertexMaps.maxWeights == 4);
    CHECK(skin->boneData.numUsedBones == 4);
    CHECK(skin->boneData.usedBoneList[0] == 5);
    CHECK(skin->boneData.usedBoneList[1] == 7);
    CHECK(skin->boneData.usedBoneList[2] == 9);
    CHECK(skin->boneData.usedBoneList[3] == 11);
    CHECK(RpSkinGetVertexBoneIndices(skin)[1] == indices[1]);
    CHECK(RpSkinGetVertexBoneWeights(skin)[2].w3 == 0.25f);
    CHECK(std::memcmp(RpSkinGetSkinToBoneMatrices(skin), matrices,
                      sizeof(matrices)) == 0);
    CHECK(reinterpret_cast<uintptr_t>(
              RpSkinGetSkinToBoneMatrices(skin)) %
              16 ==
          0);
    CHECK(RpSkinIsSplit(skin) == 0);
    skin->skinSplitData.numMeshes = 2;
    CHECK(RpSkinIsSplit(skin) == 1);
    skin->skinSplitData.numMeshes = 0;

    // Geometry set/get skin, hierarchy slot.
    CHECK(RpSkinGeometryGetSkin(geometry.get()) == nullptr);
    CHECK(RpSkinGeometrySetSkin(geometry.get(), skin) ==
          geometry.get());
    CHECK(Calls("initialize") == 1);
    CHECK(RpSkinGeometryGetSkin(geometry.get()) == skin);
    CHECK(RpSkinGeometrySetSkin(geometry.get(), skin) ==
          geometry.get());
    CHECK(Calls("initialize") == 1); // same skin: no-op
    RpHAnimHierarchy hierarchy{};
    AtomicBuf skinnedAtomic(geometry.get());
    CHECK(RpSkinAtomicSetHAnimHierarchy(skinnedAtomic.get(),
                                        &hierarchy) ==
          skinnedAtomic.get());
    CHECK(RpSkinAtomicGetHAnimHierarchy(skinnedAtomic.get()) ==
          &hierarchy);

    // SetType fallback + GetType.
    g_matfxOffset = -1;
    g_toonOffset = -1;
    RpSkinAtomicSetType(skinnedAtomic.get(), rpSKINTYPEMATFX);
    CHECK(g_attachType == rpSKINTYPEGENERIC);
    RpSkinAtomicSetType(skinnedAtomic.get(), rpSKINTYPETOON);
    CHECK(g_attachType == rpSKINTYPEGENERIC);
    RpSkinAtomicSetType(skinnedAtomic.get(), rpSKINTYPEGENERIC);
    CHECK(g_attachType == rpSKINTYPEGENERIC);
    g_matfxOffset = 0x10;
    g_toonOffset = 0x10;
    RpSkinAtomicSetType(skinnedAtomic.get(), rpSKINTYPEMATFX);
    CHECK(g_attachType == rpSKINTYPEMATFX);
    RpSkinAtomicSetType(skinnedAtomic.get(), rpSKINTYPETOON);
    CHECK(g_attachType == rpSKINTYPETOON);
    unsigned char pipeline[0x48] = {};
    At<void*>(skinnedAtomic.get(), 0xA0) = pipeline;
    At<int32>(pipeline, 0x40) = 0x116;
    At<int32>(pipeline, 0x44) = rpSKINTYPETOON;
    CHECK(RpSkinAtomicGetType(skinnedAtomic.get()) == rpSKINTYPETOON);
    At<int32>(pipeline, 0x40) = 0x999;
    CHECK(RpSkinAtomicGetType(skinnedAtomic.get()) == rpNASKINTYPE);

    // Always/Rights.
    At<uint8>(skinnedAtomic.get(), g_atomicMatfxOffset) = 1;
    CHECK(g_atomicAlways(skinnedAtomic.get(), 0, 8) == 1);
    CHECK(g_attachType == rpSKINTYPEMATFX);
    At<uint8>(skinnedAtomic.get(), g_atomicMatfxOffset) = 0;
    g_atomicAlways(skinnedAtomic.get(), 0, 8);
    CHECK(g_attachType == rpSKINTYPEGENERIC);
    g_matfxOffset = -1;
    const int attaches = Calls("pipelinesAttach");
    g_atomicAlways(skinnedAtomic.get(), 0, 8);
    CHECK(Calls("pipelinesAttach") == attaches + 1);
    CHECK(g_attachType == rpSKINTYPEGENERIC);
    CHECK(g_atomicRights(skinnedAtomic.get(), 0, 8, rpSKINTYPETOON) ==
          1);
    CHECK(g_attachType == rpSKINTYPETOON); // toon present
    g_toonOffset = -1;
    g_atomicRights(skinnedAtomic.get(), 0, 8, rpSKINTYPETOON);
    CHECK(g_attachType == rpSKINTYPEGENERIC);
    GeometryBuf bareGeometry;
    AtomicBuf bareAtomic(bareGeometry.get());
    const int attaches2 = Calls("pipelinesAttach");
    g_atomicRights(bareAtomic.get(), 0, 8, rpSKINTYPEGENERIC);
    g_atomicAlways(bareAtomic.get(), 0, 8);
    CHECK(Calls("pipelinesAttach") == attaches2); // no skin

    // Geometry write/size (split format), then read it back.
    geometry.get()->numVertices = 3;
    FakeStream out;
    CHECK(g_geometryWrite(AsStream(&out), 0, geometry.get(), 0, 8) ==
          AsStream(&out));
    CHECK(out.data.size() ==
          4 + 4 + 3 * 4 + 3 * 16 + 12 * 0x40);
    int32 header;
    std::memcpy(&header, out.data.data(), 4);
    CHECK(header == (12 | (4 << 8) | (4 << 16)));
    CHECK(g_geometrySize(geometry.get(), 0, 8) ==
          4 + 4 + 3 * 20 + 12 * 0x40 + g_splitSize);
    GeometryBuf geometry3(3);
    FakeStream in = out;
    const int inits = Calls("initialize");
    CHECK(g_geometryRead(AsStream(&in), 0, geometry3.get(), 0, 8) ==
          AsStream(&in));
    RpSkin* skin3 = RpSkinGeometryGetSkin(geometry3.get());
    CHECK(skin3 != nullptr && skin3 != skin);
    CHECK(Calls("initialize") == inits + 1);
    CHECK(skin3->boneData.numBones == 12);
    CHECK(skin3->boneData.numUsedBones == 4);
    CHECK(skin3->vertexMaps.maxWeights == 4);
    CHECK(std::memcmp(skin3->boneData.usedBoneList, "\x05\x07\x09\x0b",
                      4) == 0);
    CHECK(skin3->vertexMaps.matrixIndices[2] == indices[2]);
    CHECK(Calls("splitRead") == 1 && Calls("memNative32") >= 1);
    // Destructor frees skin + backing, clears slot, deinits.
    const int deinits = Calls("deinitialize");
    const int frees = Calls("free");
    CHECK(g_geometryDtor(geometry3.get(), 0, 8) == geometry3.get());
    CHECK(SkinSlot(geometry3.get()) == nullptr);
    CHECK(Calls("deinitialize") == deinits + 1);
    CHECK(Calls("free") == frees + 1);
    CHECK(g_geometryDtor(geometry3.get(), 0, 8) == geometry3.get());

    // Legacy geometry read (maxWeights byte 0): per-bone skip+read,
    // computed maps.
    GeometryBuf geometry4(2);
    FakeStream legacy;
    PutT<int32>(&legacy, 3); // numBones=3, rest 0
    uint32 legacyIndices[2] = {1 | (2 << 8), 2};
    Put(&legacy, legacyIndices, sizeof(legacyIndices));
    RwMatrixWeights legacyWeights[2] = {{1, 0, 0, 0},
                                        {0.5f, 0.5f, 0, 0}};
    Put(&legacy, legacyWeights, sizeof(legacyWeights));
    for (int i = 0; i < 3; i++) {
        unsigned char pad[4] = {}; // legacy geometry skip=4 (0x25DBA8)
        Put(&legacy, pad, sizeof(pad));
        unsigned char matrix[0x40];
        std::memset(matrix, 0x40 + i, sizeof(matrix));
        Put(&legacy, matrix, sizeof(matrix));
    }
    CHECK(g_geometryRead(AsStream(&legacy), 0, geometry4.get(), 0,
                         8) == AsStream(&legacy));
    RpSkin* skin4 = RpSkinGeometryGetSkin(geometry4.get());
    CHECK(skin4 && skin4->boneData.numBones == 3);
    CHECK(skin4->vertexMaps.maxWeights == 2);
    CHECK(skin4->boneData.numUsedBones == 3); // incl. bone 0
    CHECK(skin4->boneData.usedBoneList[0] == 1);
    CHECK(skin4->boneData.usedBoneList[1] == 2);
    CHECK(reinterpret_cast<unsigned char*>(
              skin4->boneData.invBoneToSkinMat)[0x40] == 0x41);

    // Read failure: indices read fails, MemNative32 still ran.
    GeometryBuf geometry5(2);
    FakeStream truncated;
    PutT<int32>(&truncated, 3 | (1 << 8) | (2 << 16));
    PutT<uint8>(&truncated, 1); // usedBoneList
    const int natives = Calls("memNative32");
    CHECK(g_geometryRead(AsStream(&truncated), 0, geometry5.get(), 0,
                         8) == nullptr);
    CHECK(Calls("memNative32") == natives + 1);
    CHECK(SkinSlot(geometry5.get()) == nullptr);

    // Native geometry paths.
    GeometryBuf nativeGeometry(2, 0x01000000);
    SkinSlot(nativeGeometry.get()) = skin;
    FakeStream nativeStream;
    CHECK(g_geometryRead(AsStream(&nativeStream), 0,
                         nativeGeometry.get(), 0, 8) ==
          AsStream(&nativeStream));
    CHECK(Calls("nativeRead") == 1);
    CHECK(g_geometryWrite(AsStream(&nativeStream), 0,
                          nativeGeometry.get(), 0, 8) ==
          AsStream(&nativeStream));
    CHECK(g_geometrySize(nativeGeometry.get(), 0, 8) == g_nativeSize);
    g_nativeOk = false;
    CHECK(g_geometryRead(AsStream(&nativeStream), 0,
                         nativeGeometry.get(), 0, 8) == nullptr);
    g_nativeOk = true;
    // No skin: write is a no-op, size 0.
    GeometryBuf noSkin(2);
    CHECK(g_geometryWrite(AsStream(&nativeStream), 0, noSkin.get(),
                          0, 8) == AsStream(&nativeStream));
    CHECK(g_geometrySize(noSkin.get(), 0, 8) == 0);

    // Atomic legacy read; existing skin skips sizeInObject bytes.
    GeometryBuf geometry6(2);
    AtomicBuf atomic6(geometry6.get());
    FakeStream atomicIn;
    PutT<int32>(&atomicIn, 2); // numBones
    PutT<int32>(&atomicIn, 0); // skipped
    Put(&atomicIn, legacyIndices, sizeof(legacyIndices));
    Put(&atomicIn, legacyWeights, sizeof(legacyWeights));
    for (int i = 0; i < 2; i++) {
        unsigned char pad[12] = {};
        Put(&atomicIn, pad, sizeof(pad));
        unsigned char matrix[0x40];
        std::memset(matrix, 0x50 + i, sizeof(matrix));
        Put(&atomicIn, matrix, sizeof(matrix));
    }
    CHECK(g_atomicRead(AsStream(&atomicIn), 0, atomic6.get(), 0, 8) ==
          AsStream(&atomicIn));
    RpSkin* skin6 = RpSkinGeometryGetSkin(geometry6.get());
    CHECK(skin6 && skin6->boneData.numBones == 2);
    CHECK(skin6->vertexMaps.maxWeights == 2);
    CHECK(skin6->boneData.numUsedBones == 3); // incl. bone 0
    FakeStream skipStream;
    skipStream.data.assign(10, 0);
    CHECK(g_atomicRead(AsStream(&skipStream), 0, atomic6.get(), 0,
                       6) == AsStream(&skipStream));
    CHECK(skipStream.pos == 6);
    CHECK(g_atomicRead(AsStream(&skipStream), 0, atomic6.get(), 0,
                       6) == nullptr);

    // SetSkin initialize failure: null return, slot still set.
    GeometryBuf geometry7(1);
    RpSkin* skin7 = RpSkinCreate(1, 1, weights, indices, nullptr);
    g_initializeResult = 0;
    CHECK(RpSkinGeometrySetSkin(geometry7.get(), skin7) == nullptr);
    CHECK(RpSkinGeometryGetSkin(geometry7.get()) == skin7);
    g_initializeResult = 1;
    CHECK(RpSkinGeometrySetSkin(geometry7.get(), nullptr) ==
          geometry7.get());
    CHECK(RpSkinGeometryGetSkin(geometry7.get()) == nullptr);
    CHECK(RpSkinDestroy(skin7) == nullptr);

    // Create allocation failure frees the skin shell.
    g_failMalloc = true;
    const int listFrees = Calls("freeListFree");
    CHECK(RpSkinCreate(1, 1, weights, indices, nullptr) == nullptr);
    CHECK(Calls("freeListFree") == listFrees + 1);
    g_failMalloc = false;

    // Cleanup skins still owned by geometries.
    g_geometryDtor(geometry.get(), 0, 8);
    g_geometryDtor(geometry4.get(), 0, 8);
    g_geometryDtor(geometry6.get(), 0, 8);
    g_skinClose(instance, 0, 0);

    if (failures == 0)
        std::printf("test_rp_skin: all checks passed\n");
    return failures ? 1 : 0;
}
