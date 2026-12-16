// Host tests for the RpMatFX plugin (reversed, NOT verified
// on device). Every external RW function is stubbed weak here
// so the real definitions win when linked; the stubs are
// controllable fakes (stream queue, texture/image pools,
// callback capture from RpMatFXPluginAttach so the static
// plugin callbacks are exercised too). No
// libc/libm/std::/new/delete/vtable/typeinfo stubs.

#undef NDEBUG
#include "../source/game/Renderer/RpMatFx.h"
#include "../source/game/Renderer/Sprite2d.h" // RwTexture/RwRaster

#include <cstdio>
#include <cstring>
#include <initializer_list>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

// ---- fake state ------------------------------------------------

static RwStream* const kStream =
    reinterpret_cast<RwStream*>(static_cast<uintptr_t>(0x1000));

static struct {
    int32 words[512];
    int32 readPos, readLen, writeLen;
    bool failRead, failWrite;
    RwBool findChunkResult;
    RwTexture* readTextures[16];
    int32 readTexturePos, readTextureLen;
    const RwTexture* writtenTextures[16];
    int32 writtenTextureLen;
    int32 textureStreamSize;
    int32 errorCode;
    int32 errorSetCalls;
    int32 destroyCalls;
    RwTexture* lastDestroyed;
    // dual render state log
    MatFXDualData* dualData[32];
    int32 dualState[32];
    int32 dualCalls;
    // pipelines / setup
    RwBool pipelinesCreateResult;
    int32 pipelinesCreateCalls, pipelinesDestroyCalls;
    void* atomicSetupResult;
    void* worldSectorSetupResult;
    // free list
    RwFreeList* freeListResult;
    int32 freeListCreateArgs[4];
    RwFreeList* freeListCreateStorage;
    int32 freeListDestroyCalls;
    // dictionary
    RwTexDictionary* dictionary;
    RwTexture* dictionaryFound;
    char dictionaryFindName[32];
    int32 dictionaryAddCalls;
    RwTexture* setupBumpResult;
    const RwTexture* setupBumpArgs[2];
    // register plugins: return values per call, in order
    int32 registerResults[16];
    int32 registerCalls;
    int32 registerArgs[16][2];
    void* registerCallbacks[16][3];
    // image/raster/texture creation
    int32 imageCreateCalls;
    int32 lastImageCreate[3];
    int32 resampleCalls, makeMaskCalls, applyMaskCalls;
    int32 findFormatOut[4];
    int32 rasterCreateArgs[4];
    uint32 createdTextureFilter;
    char createdTextureName[32];
} g;

// Material-data pool behind the engine alloc/free fn pointers.
static rpMatFXMaterialData g_pool[64];
static int32 g_poolNext;
static void* g_lastFreed;
static bool g_allocFails;
static void* FakeAlloc(RwFreeList*) {
    if (g_allocFails)
        return nullptr;
    return &g_pool[g_poolNext++];
}
static void FakeFree(RwFreeList*, void* p) { g_lastFreed = p; }

alignas(8) static char g_engine[0x280];
__attribute__((weak)) void* RwEngineInstance;

// ---- weak stubs --------------------------------------------------

__attribute__((weak)) RwStream* RwStreamWriteInt32(
    RwStream* stream, const int32* values, uint32 bytes) {
    if (g.failWrite)
        return nullptr;
    for (uint32 i = 0; i < bytes / 4; i++)
        g.words[g.writeLen++] = values[i];
    return stream;
}
__attribute__((weak)) RwStream* RwStreamReadInt32(
    RwStream* stream, int32* values, uint32 bytes) {
    if (g.failRead)
        return nullptr;
    for (uint32 i = 0; i < bytes / 4; i++)
        values[i] = g.words[g.readPos++];
    return stream;
}
__attribute__((weak)) RwStream* RwStreamWriteReal(
    RwStream* stream, const float* values, uint32 bytes) {
    return RwStreamWriteInt32(
        stream, reinterpret_cast<const int32*>(values), bytes);
}
__attribute__((weak)) RwStream* RwStreamReadReal(
    RwStream* stream, float* values, uint32 bytes) {
    return RwStreamReadInt32(
        stream, reinterpret_cast<int32*>(values), bytes);
}
__attribute__((weak)) RwBool RwStreamFindChunk(RwStream*, uint32,
                                               uint32*, uint32*) {
    return g.findChunkResult;
}
__attribute__((weak)) void RwErrorGet(RwError* error) {
    error->pluginID = 7;
    error->errorCode = g.errorCode;
}
__attribute__((weak)) void RwErrorSet(RwError*) {
    g.errorSetCalls++;
}
__attribute__((weak)) const RwTexture* RwTextureStreamWrite(
    const RwTexture* texture, RwStream*) {
    g.writtenTextures[g.writtenTextureLen++] = texture;
    return g.failWrite ? nullptr : texture;
}
__attribute__((weak)) RwTexture* RwTextureStreamRead(RwStream*) {
    if (g.readTexturePos >= g.readTextureLen)
        return nullptr;
    return g.readTextures[g.readTexturePos++];
}
__attribute__((weak)) int32 RwTextureStreamGetSize(
    const RwTexture*) {
    return g.textureStreamSize;
}
__attribute__((weak)) RwBool RwTextureDestroy(
    RwTexture* texture) {
    g.destroyCalls++;
    g.lastDestroyed = texture;
    if (texture)
        texture->refCount--;
    return 1;
}
static RwTexture g_createdTextures[8];
static int32 g_createdTextureNext;
__attribute__((weak)) RwTexture* RwTextureCreate(
    RwRaster* raster) {
    RwTexture* texture = &g_createdTextures[g_createdTextureNext++];
    std::memset(texture, 0, sizeof(*texture));
    texture->raster = raster;
    texture->filterAddressing = g.createdTextureFilter;
    texture->refCount = 1;
    return texture;
}
__attribute__((weak)) RwTexture* RwTextureSetName(
    RwTexture* texture, const char* name) {
    std::strncpy(g.createdTextureName, name, 31);
    std::strncpy(texture->name, name, 31);
    return texture;
}
static RwRaster g_createdRasters[8];
static int32 g_createdRasterNext;
__attribute__((weak)) RwRaster* RwRasterCreate(int32 w, int32 h,
                                               int32 depth,
                                               int32 format) {
    g.rasterCreateArgs[0] = w;
    g.rasterCreateArgs[1] = h;
    g.rasterCreateArgs[2] = depth;
    g.rasterCreateArgs[3] = format;
    RwRaster* raster = &g_createdRasters[g_createdRasterNext++];
    std::memset(raster, 0, sizeof(*raster));
    raster->width = w;
    raster->height = h;
    return raster;
}
__attribute__((weak)) RwRaster* RwRasterSetFromImage(RwRaster* r,
                                                     RwImage*) {
    return r;
}
static RwImage g_images[16];
static uint8 g_imagePixels[16][4096];
static int32 g_imageNext;
__attribute__((weak)) RwImage* RwImageCreate(int32 w, int32 h,
                                             int32 depth) {
    g.imageCreateCalls++;
    g.lastImageCreate[0] = w;
    g.lastImageCreate[1] = h;
    g.lastImageCreate[2] = depth;
    RwImage* image = &g_images[g_imageNext];
    std::memset(image, 0, sizeof(*image));
    image->width = w;
    image->height = h;
    image->depth = depth;
    image->stride = w * 4;
    image->cpPixels = g_imagePixels[g_imageNext];
    g_imageNext++;
    return image;
}
__attribute__((weak)) RwImage* RwImageAllocatePixels(
    RwImage* image) {
    return image;
}
__attribute__((weak)) RwImage* RwImageSetFromRaster(RwImage* i,
                                                    RwRaster*) {
    return i;
}
__attribute__((weak)) RwImage* RwImageResample(RwImage* dst,
                                               const RwImage*) {
    g.resampleCalls++;
    return dst;
}
__attribute__((weak)) RwBool RwImageDestroy(RwImage*) {
    return 1;
}
__attribute__((weak)) RwImage* RwImageMakeMask(RwImage* image) {
    g.makeMaskCalls++;
    return image;
}
__attribute__((weak)) RwImage* RwImageApplyMask(RwImage* image,
                                                const RwImage*) {
    g.applyMaskCalls++;
    return image;
}
__attribute__((weak)) RwBool RwImageFindRasterFormat(
    RwImage*, int32, int32* w, int32* h, int32* depth,
    int32* format) {
    *w = g.findFormatOut[0];
    *h = g.findFormatOut[1];
    *depth = g.findFormatOut[2];
    *format = g.findFormatOut[3];
    return 1;
}
__attribute__((weak)) RwTexDictionary* RwTexDictionaryGetCurrent() {
    return g.dictionary;
}
__attribute__((weak)) RwTexture* RwTexDictionaryFindNamedTexture(
    RwTexDictionary*, const char* name) {
    std::strncpy(g.dictionaryFindName, name, 31);
    return g.dictionaryFound;
}
__attribute__((weak)) RwTexture* RwTexDictionaryAddTexture(
    RwTexDictionary*, RwTexture* texture) {
    g.dictionaryAddCalls++;
    return texture;
}
static RwFreeList g_fakeFreeList;
__attribute__((weak)) RwFreeList*
RwFreeListCreateAndPreallocateSpace(int32 entrySize,
                                    int32 blockSize,
                                    int32 alignment,
                                    int32 prealloc,
                                    RwFreeList* storage) {
    g.freeListCreateArgs[0] = entrySize;
    g.freeListCreateArgs[1] = blockSize;
    g.freeListCreateArgs[2] = alignment;
    g.freeListCreateArgs[3] = prealloc;
    g.freeListCreateStorage = storage;
    return g.freeListResult;
}
__attribute__((weak)) RwBool RwFreeListDestroy(RwFreeList*) {
    g.freeListDestroyCalls++;
    return 1;
}
static int32 Register(int32 size, uint32 id, void* a, void* b,
                      void* c) {
    int32 i = g.registerCalls++;
    g.registerArgs[i][0] = size;
    g.registerArgs[i][1] = static_cast<int32>(id);
    g.registerCallbacks[i][0] = a;
    g.registerCallbacks[i][1] = b;
    g.registerCallbacks[i][2] = c;
    return g.registerResults[i];
}
__attribute__((weak)) int32 RwEngineRegisterPlugin(
    int32 size, uint32 id, void* (*a)(void*, int32, int32),
    void* (*b)(void*, int32, int32)) {
    return Register(size, id, reinterpret_cast<void*>(a),
                    reinterpret_cast<void*>(b), nullptr);
}
__attribute__((weak)) int32 RpMaterialRegisterPlugin(
    int32 size, uint32 id, void* (*a)(void*, int32, int32),
    void* (*b)(void*, int32, int32),
    void* (*c)(void*, const void*, int32, int32)) {
    return Register(size, id, reinterpret_cast<void*>(a),
                    reinterpret_cast<void*>(b),
                    reinterpret_cast<void*>(c));
}
__attribute__((weak)) int32 RpMaterialRegisterPluginStream(
    uint32 id,
    RwStream* (*a)(RwStream*, int32, void*, int32, int32),
    RwStream* (*b)(RwStream*, int32, const void*, int32, int32),
    int32 (*c)(const void*, int32, int32)) {
    return Register(0, id, reinterpret_cast<void*>(a),
                    reinterpret_cast<void*>(b),
                    reinterpret_cast<void*>(c));
}
__attribute__((weak)) int32 RpAtomicRegisterPlugin(
    int32 size, uint32 id, void* (*a)(void*, int32, int32),
    void* (*b)(void*, int32, int32),
    void* (*c)(void*, const void*, int32, int32)) {
    return Register(size, id, reinterpret_cast<void*>(a),
                    reinterpret_cast<void*>(b),
                    reinterpret_cast<void*>(c));
}
__attribute__((weak)) int32 RpAtomicRegisterPluginStream(
    uint32 id,
    RwStream* (*a)(RwStream*, int32, void*, int32, int32),
    RwStream* (*b)(RwStream*, int32, const void*, int32, int32),
    int32 (*c)(const void*, int32, int32)) {
    return Register(0, id, reinterpret_cast<void*>(a),
                    reinterpret_cast<void*>(b),
                    reinterpret_cast<void*>(c));
}
__attribute__((weak)) int32 RpWorldSectorRegisterPlugin(
    int32 size, uint32 id, void* (*a)(void*, int32, int32),
    void* (*b)(void*, int32, int32),
    void* (*c)(void*, const void*, int32, int32)) {
    return Register(size, id, reinterpret_cast<void*>(a),
                    reinterpret_cast<void*>(b),
                    reinterpret_cast<void*>(c));
}
__attribute__((weak)) int32 RpWorldSectorRegisterPluginStream(
    uint32 id,
    RwStream* (*a)(RwStream*, int32, void*, int32, int32),
    RwStream* (*b)(RwStream*, int32, const void*, int32, int32),
    int32 (*c)(const void*, int32, int32)) {
    return Register(0, id, reinterpret_cast<void*>(a),
                    reinterpret_cast<void*>(b),
                    reinterpret_cast<void*>(c));
}
__attribute__((weak)) RwBool _rpMatFXPipelinesCreate() {
    g.pipelinesCreateCalls++;
    return g.pipelinesCreateResult;
}
__attribute__((weak)) void _rpMatFXPipelinesDestroy() {
    g.pipelinesDestroyCalls++;
}
__attribute__((weak)) RpAtomic* _rpMatFXPipelineAtomicSetup(
    RpAtomic*) {
    return static_cast<RpAtomic*>(g.atomicSetupResult);
}
__attribute__((weak)) RpWorldSector*
_rpMatFXPipelineWorldSectorSetup(RpWorldSector*) {
    return static_cast<RpWorldSector*>(g.worldSectorSetupResult);
}
__attribute__((weak)) RwTexture* _rpMatFXSetupBumpMapTexture(
    const RwTexture* a, const RwTexture* b) {
    g.setupBumpArgs[0] = a;
    g.setupBumpArgs[1] = b;
    return g.setupBumpResult;
}
__attribute__((weak)) void _rpMatFXSetupDualRenderState(
    MatFXDualData* data, RwRenderState state) {
    g.dualData[g.dualCalls] = data;
    g.dualState[g.dualCalls] = state;
    g.dualCalls++;
}

// ---- helpers -----------------------------------------------------

using CtorFn = void* (*)(void*, int32, int32);
using CopyFn = void* (*)(void*, const void*, int32, int32);
using StreamReadFn = RwStream* (*)(RwStream*, int32, void*,
                                   int32, int32);
using StreamWriteFn = RwStream* (*)(RwStream*, int32,
                                    const void*, int32, int32);
using StreamSizeFn = int32 (*)(const void*, int32, int32);

static int32 g_textureNext;
static void Reset() {
    std::memset(&g, 0, sizeof(g));
    g.findChunkResult = 1;
    g.textureStreamSize = 100;
    g.pipelinesCreateResult = 1;
    g.freeListResult = &g_fakeFreeList;
    for (int32 i = 0; i < 16; i++)
        g.registerResults[i] = 0x10 + i * 8;
    std::memset(&MatFXInfo, 0, sizeof(MatFXInfo));
    MatFXMaterialDataOffset = 0x10;
    g_poolNext = 0;
    g_lastFreed = nullptr;
    g_allocFails = false;
    g_imageNext = 0;
    g_createdTextureNext = 0;
    g_createdRasterNext = 0;
    g_textureNext = 0;
    std::memset(g_engine, 0, sizeof(g_engine));
    *reinterpret_cast<void**>(g_engine + 0x268) =
        reinterpret_cast<void*>(&FakeAlloc);
    *reinterpret_cast<void**>(g_engine + 0x270) =
        reinterpret_cast<void*>(&FakeFree);
    RwEngineInstance = g_engine;
    // Successful attach: material offset 0x18, atomic 0x28,
    // world sector 0x38 (register result order).
    CHECK(RpMatFXPluginAttach() == 1);
    CHECK(MatFXMaterialDataOffset == 0x18);
}

struct FakeMaterial {
    alignas(8) char bytes[0x40];
    RpMaterial* mat() {
        return reinterpret_cast<RpMaterial*>(bytes);
    }
    void Init(RwTexture* texture = nullptr) {
        std::memset(bytes, 0, sizeof(bytes));
        *reinterpret_cast<RwTexture**>(bytes) = texture;
    }
    rpMatFXMaterialData* data() {
        return *reinterpret_cast<rpMatFXMaterialData**>(
            bytes + MatFXMaterialDataOffset);
    }
};

static RwRaster g_rasters[32];
static RwTexture g_textures[32];
static RwTexture* MakeTexture(const char* name, int32 width,
                              int32 height = 64) {
    RwTexture* texture = &g_textures[g_textureNext];
    RwRaster* raster = &g_rasters[g_textureNext];
    g_textureNext++;
    std::memset(texture, 0, sizeof(*texture));
    std::memset(raster, 0, sizeof(*raster));
    raster->width = width;
    raster->height = height;
    texture->raster = raster;
    texture->refCount = 1;
    std::strncpy(texture->name, name, 31);
    return texture;
}

static void QueueWords(const int32* words, int32 count) {
    for (int32 i = 0; i < count; i++)
        g.words[i] = words[i];
    g.readPos = 0;
    g.readLen = count;
    g.writeLen = 0;
}
static int32 FloatBits(float f) {
    int32 bits;
    std::memcpy(&bits, &f, 4);
    return bits;
}

int main() {
    // ---- PluginAttach: sizes, ids, offsets, failures --------
    Reset();
    CHECK(g.registerCalls == 7);
    CHECK(g.registerArgs[0][0] == 0);   // engine
    CHECK(g.registerArgs[1][0] == 8);   // material
    CHECK(g.registerArgs[3][0] == 4);   // atomic
    CHECK(g.registerArgs[5][0] == 4);   // world sector
    for (int32 i = 0; i < 7; i++)
        CHECK(g.registerArgs[i][1] == 0x120);
    CtorFn matCtor =
        reinterpret_cast<CtorFn>(g.registerCallbacks[1][0]);
    CtorFn matDtor =
        reinterpret_cast<CtorFn>(g.registerCallbacks[1][1]);
    CopyFn matCopy =
        reinterpret_cast<CopyFn>(g.registerCallbacks[1][2]);
    StreamReadFn matRead =
        reinterpret_cast<StreamReadFn>(g.registerCallbacks[2][0]);
    StreamWriteFn matWrite = reinterpret_cast<StreamWriteFn>(
        g.registerCallbacks[2][1]);
    StreamSizeFn matSize =
        reinterpret_cast<StreamSizeFn>(g.registerCallbacks[2][2]);
    CtorFn engineOpen =
        reinterpret_cast<CtorFn>(g.registerCallbacks[0][0]);
    CtorFn engineClose =
        reinterpret_cast<CtorFn>(g.registerCallbacks[0][1]);
    for (int32 failAt = 0; failAt < 7; failAt++) {
        Reset();
        g.registerCalls = 0;
        g.registerResults[failAt] = -1;
        CHECK(RpMatFXPluginAttach() == 0);
        CHECK(g.registerCalls == failAt + 1);
    }

    // ---- Open/Close + free-list params ----------------------
    Reset();
    void* instance = reinterpret_cast<void*>(0x2000);
    CHECK(engineOpen(instance, 0, 0) == instance);
    CHECK(MatFXInfo.numInstances == 1);
    CHECK(g.freeListCreateArgs[0] ==
          static_cast<int32>(sizeof(rpMatFXMaterialData)));
    CHECK(g.freeListCreateArgs[1] == 128); // default block size
    CHECK(g.freeListCreateArgs[2] == 4);
    CHECK(g.freeListCreateArgs[3] == 1); // default prealloc
    CHECK(g.freeListCreateStorage != nullptr);
    CHECK(MatFXInfo.MaterialData == &g_fakeFreeList);
    CHECK(engineOpen(instance, 0, 0) == instance);
    CHECK(MatFXInfo.numInstances == 2);
    CHECK(g.pipelinesCreateCalls == 1);
    // Quirk: close destroys the free list even above zero.
    CHECK(engineClose(instance, 0, 0) == instance);
    CHECK(MatFXInfo.numInstances == 1);
    CHECK(g.pipelinesDestroyCalls == 0);
    CHECK(g.freeListDestroyCalls == 1);
    CHECK(MatFXInfo.MaterialData == nullptr);
    CHECK(engineClose(instance, 0, 0) == instance);
    CHECK(MatFXInfo.numInstances == 0);
    CHECK(g.pipelinesDestroyCalls == 1);
    CHECK(g.freeListDestroyCalls == 1); // already null
    RpMatFXMaterialDataSetFreeListCreateParams(64, 3);
    CHECK(engineOpen(instance, 0, 0) == instance);
    CHECK(g.freeListCreateArgs[1] == 64);
    CHECK(g.freeListCreateArgs[3] == 3);
    RpMatFXMaterialDataSetFreeListCreateParams(128, 1);
    // Open failures.
    Reset();
    g.freeListResult = nullptr;
    CHECK(engineOpen(instance, 0, 0) == nullptr);
    CHECK(MatFXInfo.numInstances == 0);
    Reset();
    g.pipelinesCreateResult = 0;
    CHECK(engineOpen(instance, 0, 0) == nullptr);
    CHECK(MatFXInfo.numInstances == 0);
    CHECK(MatFXInfo.MaterialData == &g_fakeFreeList); // kept

    // ---- SetEffects / clean / getters on empty --------------
    Reset();
    FakeMaterial m;
    m.Init();
    CHECK(RpMatFXMaterialGetEffects(m.mat()) ==
          rpMATFXEFFECTNULL);
    CHECK(matCtor(m.mat(), 0, 0) == m.mat());
    CHECK(m.data() == nullptr);
    CHECK(RpMatFXMaterialSetEffects(m.mat(),
                                    rpMATFXEFFECTBUMPMAP) ==
          m.mat());
    CHECK(m.data() != nullptr);
    CHECK(RpMatFXMaterialGetEffects(m.mat()) ==
          rpMATFXEFFECTBUMPMAP);
    CHECK(m.data()->data[0].flag == rpMATFXEFFECTBUMPMAP);
    CHECK(m.data()->data[1].flag == rpMATFXEFFECTNULL);
    // Same flags again: contents kept.
    RwTexture* keep = MakeTexture("keep", 32);
    m.data()->data[0].data.bump.texture = keep;
    RpMatFXMaterialSetEffects(m.mat(), rpMATFXEFFECTBUMPMAP);
    CHECK(m.data()->data[0].data.bump.texture == keep);
    CHECK(g.destroyCalls == 0);
    // Change cleans (destroys bump textures, zeroes).
    RpMatFXMaterialSetEffects(m.mat(), rpMATFXEFFECTENVMAP);
    CHECK(g.destroyCalls == 1);
    CHECK(g.lastDestroyed == keep);
    CHECK(m.data()->data[0].flag == rpMATFXEFFECTENVMAP);
    // Bump+env: slot0 bump, slot1 env.
    RpMatFXMaterialSetEffects(m.mat(),
                              rpMATFXEFFECTBUMPENVMAP);
    CHECK(m.data()->data[0].flag == rpMATFXEFFECTBUMPMAP);
    CHECK(m.data()->data[1].flag == rpMATFXEFFECTENVMAP);
    // Dual defaults: src INV SRC ALPHA (6), dst SRC ALPHA (5).
    g.dualCalls = 0;
    RpMatFXMaterialSetEffects(m.mat(), rpMATFXEFFECTDUAL);
    CHECK(m.data()->data[0].data.dual.srcBlendMode == 6);
    CHECK(m.data()->data[0].data.dual.dstBlendMode == 5);
    CHECK(g.dualCalls == 2);
    CHECK(g.dualState[0] == rwRENDERSTATESRCBLEND);
    CHECK(g.dualState[1] == rwRENDERSTATEDESTBLEND);
    // UV + null + out-of-range flags.
    RpMatFXMaterialSetEffects(m.mat(),
                              rpMATFXEFFECTUVTRANSFORM);
    CHECK(m.data()->data[0].flag == rpMATFXEFFECTUVTRANSFORM);
    RpMatFXMaterialSetEffects(m.mat(), rpMATFXEFFECTNULL);
    CHECK(m.data()->flags == rpMATFXEFFECTNULL);
    CHECK(m.data()->data[0].flag == rpMATFXEFFECTNULL);
    RpMatFXMaterialSetEffects(
        m.mat(), static_cast<RpMatFXMaterialFlags>(6));
    CHECK(m.data()->flags == 6);
    CHECK(m.data()->data[0].flag == rpMATFXEFFECTNULL);
    // Alloc failure.
    FakeMaterial m2;
    m2.Init();
    g_allocFails = true;
    CHECK(RpMatFXMaterialSetEffects(m2.mat(),
                                    rpMATFXEFFECTBUMPMAP) ==
          nullptr);
    g_allocFails = false;
    // Destructor cleans + frees + nulls.
    RpMatFXMaterialSetEffects(m.mat(), rpMATFXEFFECTDUAL);
    RwTexture* dualTex = MakeTexture("dual", 16);
    m.data()->data[0].data.dual.texture = dualTex;
    rpMatFXMaterialData* freedData = m.data();
    CHECK(matDtor(m.mat(), 0, 0) == m.mat());
    CHECK(g.lastDestroyed == dualTex);
    CHECK(g_lastFreed == freedData);
    CHECK(m.data() == nullptr);
    CHECK(matDtor(m.mat(), 0, 0) == m.mat()); // no data: no-op

    // ---- Bump map setup/set/get ------------------------------
    Reset();
    RwTexture* base = MakeTexture("base", 64);
    RwTexture* bump = MakeTexture("bump", 32);
    RwTexture* masked = MakeTexture("masked", 64);
    FakeMaterial bm;
    bm.Init(base);
    RpMatFXMaterialSetEffects(bm.mat(), rpMATFXEFFECTBUMPMAP);
    g.setupBumpResult = masked;
    RwFrame* frame =
        reinterpret_cast<RwFrame*>(static_cast<uintptr_t>(0x3000));
    CHECK(RpMatFXMaterialSetupBumpMap(bm.mat(), bump, frame,
                                      0.5f) == bm.mat());
    CHECK(g.setupBumpArgs[0] == base);
    CHECK(g.setupBumpArgs[1] == bump);
    // Swapped getters (TERAMATI).
    CHECK(RpMatFXMaterialGetBumpMapBumpedTexture(bm.mat()) ==
          masked);
    CHECK(RpMatFXMaterialGetBumpMapTexture(bm.mat()) == bump);
    CHECK(RpMatFXMaterialGetBumpMapFrame(bm.mat()) == frame);
    CHECK(RpMatFXMaterialGetBumpMapCoefficient(bm.mat()) == 0.5f);
    CHECK(bm.data()->data[0].data.bump.coef == -0.5f);
    CHECK(bm.data()->data[0].data.bump.invBumpWidth ==
          1.0f / 64.0f);
    CHECK(bump->refCount == 2);
    // Merged name: b a a s u e m p -> "baas uemp" w/o space.
    CHECK(std::strcmp(g.dictionaryFindName, "") == 0);
    // Dictionary hit path.
    Reset();
    base = MakeTexture("ab", 64);
    bump = MakeTexture("xy", 32);
    masked = MakeTexture("hit", 16);
    bm.Init(base);
    RpMatFXMaterialSetEffects(bm.mat(), rpMATFXEFFECTBUMPMAP);
    g.dictionary = reinterpret_cast<RwTexDictionary*>(
        static_cast<uintptr_t>(0x4000));
    g.dictionaryFound = masked;
    CHECK(RpMatFXMaterialSetBumpMapTexture(bm.mat(), bump) ==
          bm.mat());
    CHECK(std::strcmp(g.dictionaryFindName, "axby") == 0);
    CHECK(masked->refCount == 2);
    CHECK(g.dictionaryAddCalls == 0);
    CHECK(bm.data()->data[0].data.bump.invBumpWidth ==
          1.0f / 16.0f);
    // Dictionary miss: setup + add.
    RwTexture* bump2 = MakeTexture("zz", 32);
    RwTexture* made = MakeTexture("made", 8);
    g.dictionaryFound = nullptr;
    g.setupBumpResult = made;
    int32 destroysBefore = g.destroyCalls;
    RpMatFXMaterialSetBumpMapTexture(bm.mat(), bump2);
    CHECK(g.destroyCalls == destroysBefore + 2); // old pair
    CHECK(g.dictionaryAddCalls == 1);
    CHECK(RpMatFXMaterialGetBumpMapBumpedTexture(bm.mat()) ==
          made);
    // Setup failure returns nullptr.
    RwTexture* bump3 = MakeTexture("q", 32);
    g.setupBumpResult = nullptr;
    CHECK(RpMatFXMaterialSetBumpMapTexture(bm.mat(), bump3) ==
          nullptr);
    // Null texture: invBumpWidth from the material texture.
    RpMatFXMaterialSetBumpMapTexture(bm.mat(), nullptr);
    CHECK(bm.data()->data[0].data.bump.bumpTexture == nullptr);
    CHECK(bm.data()->data[0].data.bump.invBumpWidth ==
          1.0f / 64.0f);
    // No material texture: name doubles every character.
    Reset();
    bump = MakeTexture("ab", 32);
    masked = MakeTexture("m", 32);
    bm.Init(nullptr);
    RpMatFXMaterialSetEffects(bm.mat(), rpMATFXEFFECTBUMPMAP);
    g.dictionary = reinterpret_cast<RwTexDictionary*>(
        static_cast<uintptr_t>(0x4000));
    g.dictionaryFound = masked;
    RpMatFXMaterialSetBumpMapTexture(bm.mat(), bump);
    CHECK(std::strcmp(g.dictionaryFindName, "aabb") == 0);
    // Zero width: texture creation skipped entirely.
    Reset();
    base = MakeTexture("base", 0);
    bump = MakeTexture("bump", 32);
    bm.Init(base);
    RpMatFXMaterialSetEffects(bm.mat(), rpMATFXEFFECTBUMPMAP);
    g.setupBumpResult = masked;
    CHECK(RpMatFXMaterialSetBumpMapTexture(bm.mat(), bump) ==
          bm.mat());
    CHECK(g.setupBumpArgs[0] == nullptr);
    CHECK(bm.data()->data[0].data.bump.texture == nullptr);
    CHECK(bm.data()->data[0].data.bump.bumpTexture == bump);
    // Frame/coefficient setters.
    RpMatFXMaterialSetBumpMapFrame(bm.mat(), frame);
    CHECK(RpMatFXMaterialGetBumpMapFrame(bm.mat()) == frame);
    RpMatFXMaterialSetBumpMapCoefficient(bm.mat(), -2.0f);
    CHECK(RpMatFXMaterialGetBumpMapCoefficient(bm.mat()) ==
          -2.0f);
    CHECK(bm.data()->data[0].data.bump.coef == 2.0f);

    // ---- Env map ---------------------------------------------
    Reset();
    FakeMaterial em;
    em.Init();
    RpMatFXMaterialSetEffects(em.mat(),
                              rpMATFXEFFECTBUMPENVMAP);
    RwTexture* envTex = MakeTexture("env", 32);
    CHECK(RpMatFXMaterialSetupEnvMap(em.mat(), envTex, frame, 1,
                                     0.25f) == em.mat());
    CHECK(em.data()->data[1].data.env.texture == envTex);
    CHECK(envTex->refCount == 2); // ref++ only, no destroy
    CHECK(RpMatFXMaterialGetEnvMapTexture(em.mat()) == envTex);
    CHECK(RpMatFXMaterialGetEnvMapFrame(em.mat()) == frame);
    CHECK(RpMatFXMaterialGetEnvMapFrameBufferAlpha(em.mat()) ==
          1);
    CHECK(RpMatFXMaterialGetEnvMapCoefficient(em.mat()) ==
          0.25f);
    RwTexture* envTex2 = MakeTexture("env2", 32);
    RpMatFXMaterialSetEnvMapTexture(em.mat(), envTex2);
    CHECK(g.lastDestroyed == envTex);
    CHECK(envTex->refCount == 1);
    CHECK(RpMatFXMaterialGetEnvMapTexture(em.mat()) == envTex2);
    RpMatFXMaterialSetEnvMapFrame(em.mat(), nullptr);
    RpMatFXMaterialSetEnvMapFrameBufferAlpha(em.mat(), 0);
    RpMatFXMaterialSetEnvMapCoefficient(em.mat(), 1.5f);
    CHECK(RpMatFXMaterialGetEnvMapFrame(em.mat()) == nullptr);
    CHECK(RpMatFXMaterialGetEnvMapFrameBufferAlpha(em.mat()) ==
          0);
    CHECK(RpMatFXMaterialGetEnvMapCoefficient(em.mat()) == 1.5f);

    // ---- Dual texture -----------------------------------------
    Reset();
    FakeMaterial dm;
    dm.Init();
    RpMatFXMaterialSetEffects(dm.mat(), rpMATFXEFFECTDUAL);
    RwTexture* dualTexture = MakeTexture("dual", 32);
    g.dualCalls = 0;
    CHECK(RpMatFXMaterialSetupDualTexture(
              dm.mat(), dualTexture, rwBLENDSRCALPHA,
              rwBLENDINVSRCALPHA) == dm.mat());
    CHECK(g.dualCalls == 4);
    CHECK(g.dualState[0] == rwRENDERSTATETEXTUREADDRESS);
    CHECK(g.dualState[1] == rwRENDERSTATETEXTURERASTER);
    CHECK(g.dualState[2] == rwRENDERSTATESRCBLEND);
    CHECK(g.dualState[3] == rwRENDERSTATEDESTBLEND);
    CHECK(RpMatFXMaterialGetDualTexture(dm.mat()) ==
          dualTexture);
    RwBlendFunction srcBlend, dstBlend;
    CHECK(RpMatFXMaterialGetDualBlendModes(dm.mat(), &srcBlend,
                                           &dstBlend) == dm.mat());
    CHECK(srcBlend == rwBLENDSRCALPHA &&
          dstBlend == rwBLENDINVSRCALPHA);
    g.dualCalls = 0;
    RpMatFXMaterialSetDualBlendModes(dm.mat(), rwBLENDONE,
                                     rwBLENDZERO);
    CHECK(g.dualCalls == 2);
    RpMatFXMaterialGetDualBlendModes(dm.mat(), &srcBlend,
                                     &dstBlend);
    CHECK(srcBlend == rwBLENDONE && dstBlend == rwBLENDZERO);
    RwTexture* dualTexture2 = MakeTexture("dual2", 32);
    g.dualCalls = 0;
    RpMatFXMaterialSetDualTexture(dm.mat(), dualTexture2);
    CHECK(g.lastDestroyed == dualTexture);
    CHECK(g.dualCalls == 2);
    CHECK(RpMatFXMaterialGetDualTexture(dm.mat()) ==
          dualTexture2);

    // ---- UV transform ------------------------------------------
    Reset();
    FakeMaterial um;
    um.Init();
    RpMatFXMaterialSetEffects(um.mat(),
                              rpMATFXEFFECTUVTRANSFORM);
    RwMatrixTag* baseMat = reinterpret_cast<RwMatrixTag*>(
        static_cast<uintptr_t>(0x5000));
    RwMatrixTag* dualMat = reinterpret_cast<RwMatrixTag*>(
        static_cast<uintptr_t>(0x6000));
    CHECK(RpMatFXMaterialSetUVTransformMatrices(
              um.mat(), baseMat, dualMat) == um.mat());
    RwMatrixTag* outBase = nullptr;
    RwMatrixTag* outDual = nullptr;
    CHECK(RpMatFXMaterialGetUVTransformMatrices(
              um.mat(), &outBase, &outDual) == um.mat());
    CHECK(outBase == baseMat && outDual == dualMat);
    CHECK(RpMatFXMaterialGetUVTransformMatrices(um.mat(),
                                                nullptr,
                                                nullptr) ==
          um.mat());
    // Checked-slot miss with null outs still returns material
    // (non-null outs would dereference nullptr, as original).
    RpMatFXMaterialSetEffects(um.mat(), rpMATFXEFFECTDUAL);
    CHECK(RpMatFXMaterialGetUVTransformMatrices(um.mat(),
                                                nullptr,
                                                nullptr) ==
          um.mat());

    // ---- Atomic / world sector --------------------------------
    Reset();
    alignas(8) char atomicBytes[0x40] = {};
    RpAtomic* atomic = reinterpret_cast<RpAtomic*>(atomicBytes);
    CtorFn atomicCtor =
        reinterpret_cast<CtorFn>(g.registerCallbacks[3][0]);
    CopyFn atomicCopy =
        reinterpret_cast<CopyFn>(g.registerCallbacks[3][2]);
    StreamReadFn atomicRead =
        reinterpret_cast<StreamReadFn>(g.registerCallbacks[4][0]);
    StreamWriteFn atomicWrite = reinterpret_cast<StreamWriteFn>(
        g.registerCallbacks[4][1]);
    StreamSizeFn atomicSize =
        reinterpret_cast<StreamSizeFn>(g.registerCallbacks[4][2]);
    CHECK(atomicCtor(atomic, 0, 0) == atomic);
    CHECK(RpMatFXAtomicQueryEffects(atomic) == 0);
    CHECK(atomicSize(atomic, 0, 0) == 0);
    g.atomicSetupResult = atomic;
    CHECK(RpMatFXAtomicEnableEffects(atomic) == atomic);
    CHECK(RpMatFXAtomicQueryEffects(atomic) == 1);
    CHECK(atomicSize(atomic, 0, 0) == 4);
    g.atomicSetupResult = nullptr; // already enabled: no setup
    CHECK(RpMatFXAtomicEnableEffects(atomic) == atomic);
    alignas(8) char atomic2Bytes[0x40] = {};
    RpAtomic* atomic2 = reinterpret_cast<RpAtomic*>(atomic2Bytes);
    atomicCtor(atomic2, 0, 0);
    CHECK(atomicCopy(atomic2, atomic, 0, 0) == atomic2);
    CHECK(RpMatFXAtomicQueryEffects(atomic2) == 1);
    // Stream write/read.
    g.writeLen = 0;
    CHECK(atomicWrite(kStream, 0, atomic, 0, 0) == kStream);
    CHECK(g.writeLen == 1 && g.words[0] == 1);
    alignas(8) char atomic3Bytes[0x40] = {};
    RpAtomic* atomic3 = reinterpret_cast<RpAtomic*>(atomic3Bytes);
    atomicCtor(atomic3, 0, 0);
    int32 one = 1;
    QueueWords(&one, 1);
    g.atomicSetupResult = atomic3;
    CHECK(atomicRead(kStream, 0, atomic3, 0, 0) == kStream);
    CHECK(RpMatFXAtomicQueryEffects(atomic3) == 1);
    // Setup failure on stream read still returns the stream.
    alignas(8) char atomic4Bytes[0x40] = {};
    RpAtomic* atomic4 = reinterpret_cast<RpAtomic*>(atomic4Bytes);
    atomicCtor(atomic4, 0, 0);
    QueueWords(&one, 1);
    g.atomicSetupResult = nullptr;
    CHECK(atomicRead(kStream, 0, atomic4, 0, 0) == kStream);
    CHECK(RpMatFXAtomicQueryEffects(atomic4) == 0);
    CHECK(RpMatFXAtomicEnableEffects(atomic4) == nullptr);
    // World sector mirror.
    alignas(8) char wsBytes[0x40] = {};
    RpWorldSector* ws =
        reinterpret_cast<RpWorldSector*>(wsBytes);
    CtorFn wsCtor =
        reinterpret_cast<CtorFn>(g.registerCallbacks[5][0]);
    wsCtor(ws, 0, 0);
    CHECK(RpMatFXWorldSectorQueryEffects(ws) == 0);
    g.worldSectorSetupResult = ws;
    CHECK(RpMatFXWorldSectorEnableEffects(ws) == ws);
    CHECK(RpMatFXWorldSectorQueryEffects(ws) == 1);
    g.worldSectorSetupResult = nullptr;
    alignas(8) char ws2Bytes[0x40] = {};
    RpWorldSector* ws2 =
        reinterpret_cast<RpWorldSector*>(ws2Bytes);
    wsCtor(ws2, 0, 0);
    CHECK(RpMatFXWorldSectorEnableEffects(ws2) == nullptr);

    // ---- Texture stream helpers --------------------------------
    Reset();
    RwTexture* tex = MakeTexture("tex", 32);
    g.writeLen = 0;
    CHECK(_rpMatFXStreamWriteTexture(kStream, tex) == kStream);
    CHECK(g.words[0] == 1);
    CHECK(g.writtenTextureLen == 1);
    g.writeLen = 0;
    g.writtenTextureLen = 0;
    CHECK(_rpMatFXStreamWriteTexture(kStream, nullptr) ==
          kStream);
    CHECK(g.words[0] == 0);
    CHECK(g.writtenTextureLen == 0);
    g.failWrite = true;
    CHECK(_rpMatFXStreamWriteTexture(kStream, tex) == nullptr);
    g.failWrite = false;
    CHECK(_rpMatFXStreamSizeTexture(nullptr) == 4);
    CHECK(_rpMatFXStreamSizeTexture(tex) == 116);
    // Read: no texture.
    int32 zero = 0;
    QueueWords(&zero, 1);
    RwTexture* outTex = tex;
    CHECK(_rpMatFXStreamReadTexture(kStream, &outTex) ==
          kStream);
    CHECK(outTex == nullptr);
    // Read: texture present.
    QueueWords(&one, 1);
    g.readTextures[0] = tex;
    g.readTextureLen = 1;
    g.readTexturePos = 0;
    CHECK(_rpMatFXStreamReadTexture(kStream, &outTex) ==
          kStream);
    CHECK(outTex == tex);
    // Read: chunk not found.
    QueueWords(&one, 1);
    g.findChunkResult = 0;
    CHECK(_rpMatFXStreamReadTexture(kStream, &outTex) ==
          nullptr);
    g.findChunkResult = 1;
    // Read: texture read fails, forgiven error codes.
    for (int32 code : {22, static_cast<int32>(0x80000000u)}) {
        QueueWords(&one, 1);
        g.readTextureLen = 0;
        g.readTexturePos = 0;
        g.errorCode = code;
        g.errorSetCalls = 0;
        outTex = tex;
        CHECK(_rpMatFXStreamReadTexture(kStream, &outTex) ==
              kStream);
        CHECK(outTex == nullptr);
        CHECK(g.errorSetCalls == 0);
    }
    QueueWords(&one, 1);
    g.errorCode = 5;
    CHECK(_rpMatFXStreamReadTexture(kStream, &outTex) ==
          nullptr);
    CHECK(g.errorSetCalls == 1);

    // ---- Material stream write/read/size -----------------------
    Reset();
    FakeMaterial sm;
    sm.Init();
    RpMatFXMaterialSetEffects(sm.mat(),
                              rpMATFXEFFECTBUMPENVMAP);
    RwTexture* bumpTex = MakeTexture("bump", 32);
    RwTexture* maskedTex = MakeTexture("masked", 64);
    RwTexture* envTexture = MakeTexture("env", 32);
    sm.data()->data[0].data.bump.texture = maskedTex;
    sm.data()->data[0].data.bump.bumpTexture = bumpTex;
    sm.data()->data[0].data.bump.coef = -0.5f;
    sm.data()->data[1].data.env.texture = envTexture;
    sm.data()->data[1].data.env.coef = 0.25f;
    sm.data()->data[1].data.env.useFrameBufferAlpha = 1;
    // size: slot0 bump 12+116+116, slot1 env 12+116
    CHECK(matSize(sm.mat(), 0, 0) == 12 + 116 + 116 + 12 + 116);
    g.writeLen = 0;
    g.writtenTextureLen = 0;
    CHECK(matWrite(kStream, 0, sm.mat(), 0, 0) == kStream);
    // flags, type1, -coef, hasTex, hasTex, type2, coef, fb,
    // hasTex
    CHECK(g.writeLen == 9);
    CHECK(g.words[0] == rpMATFXEFFECTBUMPENVMAP);
    CHECK(g.words[1] == rpMATFXEFFECTBUMPMAP);
    CHECK(g.words[2] == FloatBits(0.5f));
    CHECK(g.words[3] == 1 && g.words[4] == 1);
    CHECK(g.words[5] == rpMATFXEFFECTENVMAP);
    CHECK(g.words[6] == FloatBits(0.25f));
    CHECK(g.words[7] == 1 && g.words[8] == 1);
    CHECK(g.writtenTextures[0] == maskedTex);
    CHECK(g.writtenTextures[1] == bumpTex);
    CHECK(g.writtenTextures[2] == envTexture);
    // Read it back into a fresh material.
    int32 savedWords[9];
    std::memcpy(savedWords, g.words, sizeof(savedWords));
    FakeMaterial rm;
    rm.Init();
    QueueWords(savedWords, 9);
    RwTexture* readMasked = MakeTexture("rm", 64);
    RwTexture* readBump = MakeTexture("rb", 32);
    RwTexture* readEnv = MakeTexture("re", 32);
    g.readTextures[0] = readMasked;
    g.readTextures[1] = readBump;
    g.readTextures[2] = readEnv;
    g.readTextureLen = 3;
    g.readTexturePos = 0;
    CHECK(matRead(kStream, 0, rm.mat(), 0, 0) == kStream);
    CHECK(RpMatFXMaterialGetEffects(rm.mat()) ==
          rpMATFXEFFECTBUMPENVMAP);
    CHECK(rm.data()->data[0].data.bump.texture == readMasked);
    CHECK(rm.data()->data[0].data.bump.bumpTexture == readBump);
    CHECK(rm.data()->data[0].data.bump.coef == -0.5f);
    CHECK(rm.data()->data[0].data.bump.invBumpWidth ==
          1.0f / 64.0f);
    CHECK(rm.data()->data[1].data.env.texture == readEnv);
    CHECK(readEnv->refCount == 1); // ref++ then destroy
    CHECK(rm.data()->data[1].data.env.coef == 0.25f);
    CHECK(rm.data()->data[1].data.env.useFrameBufferAlpha == 1);
    // Dual stream + size; null-data size.
    FakeMaterial dm2;
    dm2.Init();
    CHECK(matSize(dm2.mat(), 0, 0) == 0);
    RpMatFXMaterialSetEffects(dm2.mat(), rpMATFXEFFECTDUAL);
    CHECK(matSize(dm2.mat(), 0, 0) == 16 + 4 + 4);
    int32 dualWords[] = {rpMATFXEFFECTDUAL, rpMATFXEFFECTDUAL,
                         5, 6, 1, rpMATFXEFFECTNULL};
    QueueWords(dualWords, 6);
    RwTexture* readDual = MakeTexture("rd", 32);
    g.readTextures[0] = readDual;
    g.readTextureLen = 1;
    g.readTexturePos = 0;
    g.dualCalls = 0;
    FakeMaterial dm3;
    dm3.Init();
    CHECK(matRead(kStream, 0, dm3.mat(), 0, 0) == kStream);
    CHECK(dm3.data()->data[0].data.dual.texture == readDual);
    CHECK(dm3.data()->data[0].data.dual.srcBlendMode == 5);
    CHECK(dm3.data()->data[0].data.dual.dstBlendMode == 6);
    CHECK(g.dualCalls == 6); // SetEffects 2 + texture 2 + blend 2
    // Bump read with only bumpTexture: goes through
    // SetBumpMapTexture and destroys the read texture after.
    Reset();
    FakeMaterial bm2;
    bm2.Init(MakeTexture("base", 64));
    int32 bumpWords[] = {rpMATFXEFFECTBUMPMAP,
                         rpMATFXEFFECTBUMPMAP,
                         FloatBits(0.5f), 0, 1,
                         rpMATFXEFFECTNULL};
    QueueWords(bumpWords, 6);
    RwTexture* onlyBump = MakeTexture("only", 32);
    RwTexture* madeMasked = MakeTexture("mm", 64);
    g.readTextures[0] = onlyBump;
    g.readTextureLen = 1;
    g.readTexturePos = 0;
    g.setupBumpResult = madeMasked;
    CHECK(matRead(kStream, 0, bm2.mat(), 0, 0) == kStream);
    CHECK(bm2.data()->data[0].data.bump.bumpTexture == onlyBump);
    CHECK(bm2.data()->data[0].data.bump.texture == madeMasked);
    CHECK(onlyBump->refCount == 1); // ref++ in set, destroyed
    CHECK(bm2.data()->data[0].data.bump.coef == -0.5f);
    // Read failure paths.
    FakeMaterial fm;
    fm.Init();
    g.failRead = true;
    CHECK(matRead(kStream, 0, fm.mat(), 0, 0) == nullptr);
    g.failRead = false;

    // ---- Material copy -----------------------------------------
    Reset();
    FakeMaterial src;
    src.Init();
    FakeMaterial dst;
    dst.Init();
    CHECK(matCopy(dst.mat(), src.mat(), 0, 0) == nullptr);
    RpMatFXMaterialSetEffects(src.mat(),
                              rpMATFXEFFECTBUMPENVMAP);
    RwTexture* srcMasked = MakeTexture("sm", 64);
    RwTexture* srcBump = MakeTexture("sb", 32);
    RwTexture* srcEnv = MakeTexture("se", 32);
    src.data()->data[0].data.bump.texture = srcMasked;
    src.data()->data[0].data.bump.bumpTexture = srcBump;
    src.data()->data[0].data.bump.frame = frame;
    src.data()->data[0].data.bump.coef = -0.75f;
    src.data()->data[0].data.bump.invBumpWidth = 0.125f;
    src.data()->data[1].data.env.texture = srcEnv;
    src.data()->data[1].data.env.frame = frame;
    src.data()->data[1].data.env.coef = 0.5f;
    src.data()->data[1].data.env.useFrameBufferAlpha = 1;
    CHECK(matCopy(dst.mat(), src.mat(), 0, 0) == dst.mat());
    CHECK(RpMatFXMaterialGetEffects(dst.mat()) ==
          rpMATFXEFFECTBUMPENVMAP);
    CHECK(dst.data()->data[0].data.bump.texture == srcMasked);
    CHECK(dst.data()->data[0].data.bump.bumpTexture == srcBump);
    CHECK(srcMasked->refCount == 2);
    CHECK(srcBump->refCount == 2);
    CHECK(dst.data()->data[0].data.bump.frame == frame);
    CHECK(dst.data()->data[0].data.bump.coef == -0.75f);
    CHECK(dst.data()->data[0].data.bump.invBumpWidth == 0.0f);
    CHECK(dst.data()->data[1].data.env.texture == srcEnv);
    CHECK(srcEnv->refCount == 2); // ref++ kept, no destroy
    CHECK(dst.data()->data[1].data.env.coef == 0.5f);
    // Dual + UV copy.
    FakeMaterial srcDual;
    srcDual.Init();
    RpMatFXMaterialSetEffects(srcDual.mat(), rpMATFXEFFECTDUAL);
    RwTexture* srcDualTex = MakeTexture("sd", 32);
    srcDual.data()->data[0].data.dual.texture = srcDualTex;
    srcDual.data()->data[0].data.dual.srcBlendMode = rwBLENDONE;
    srcDual.data()->data[0].data.dual.dstBlendMode = rwBLENDZERO;
    FakeMaterial dstDual;
    dstDual.Init();
    g.dualCalls = 0;
    CHECK(matCopy(dstDual.mat(), srcDual.mat(), 0, 0) ==
          dstDual.mat());
    CHECK(dstDual.data()->data[0].data.dual.texture ==
          srcDualTex);
    CHECK(dstDual.data()->data[0].data.dual.srcBlendMode ==
          rwBLENDONE);
    CHECK(g.dualCalls == 6); // SetEffects 2 + texture 2 + blend 2
    CHECK(srcDualTex->refCount == 2);
    FakeMaterial srcUv;
    srcUv.Init();
    RpMatFXMaterialSetEffects(srcUv.mat(),
                              rpMATFXEFFECTUVTRANSFORM);
    srcUv.data()->data[0].data.uv.baseTransform = baseMat;
    srcUv.data()->data[0].data.uv.dualTransform = dualMat;
    FakeMaterial dstUv;
    dstUv.Init();
    CHECK(matCopy(dstUv.mat(), srcUv.mat(), 0, 0) == dstUv.mat());
    CHECK(dstUv.data()->data[0].data.uv.baseTransform == baseMat);
    CHECK(dstUv.data()->data[0].data.uv.dualTransform == dualMat);

    // ---- TextureMaskCreate --------------------------------------
    Reset();
    RwTexture* maskBase = MakeTexture("ab", 64, 32);
    RwTexture* maskTex = MakeTexture("xy", 64, 32);
    maskBase->filterAddressing = 0x1234'3312;
    reinterpret_cast<uint8*>(maskBase->raster)[0x2E] = 0x91;
    g.findFormatOut[0] = 64;
    g.findFormatOut[1] = 32;
    g.findFormatOut[2] = 32;
    g.findFormatOut[3] = 0x0500;
    g.createdTextureFilter = 0xABCD0000;
    RwTexture* created =
        _rpMatFXTextureMaskCreate(maskBase, maskTex);
    CHECK(created != nullptr);
    CHECK(created->raster->width == 64);
    CHECK(g.resampleCalls == 0);
    CHECK(g.makeMaskCalls == 1 && g.applyMaskCalls == 1);
    // format: 0x0500 | (0x9000 & (0x91 << 8)) = 0x9500
    CHECK(g.rasterCreateArgs[3] == 0x9500);
    // U == V == 3: addressing kept, filter byte 0x12, high kept
    CHECK(created->filterAddressing == 0xABCD3312);
    CHECK(std::strcmp(g.createdTextureName, "axby") == 0);
    // Different sizes: mask resampled to base size.
    Reset();
    maskBase = MakeTexture("base", 128, 64);
    maskTex = MakeTexture("mask", 64, 32);
    g.findFormatOut[0] = 128;
    g.findFormatOut[1] = 64;
    g.findFormatOut[2] = 32;
    g.findFormatOut[3] = 0;
    created = _rpMatFXTextureMaskCreate(maskBase, maskTex);
    CHECK(g.resampleCalls == 1);
    CHECK(created->raster->width == 128);
    // Null base: white fill, doubled name, addressing from mask
    // with U != V cleared.
    Reset();
    maskTex = MakeTexture("ab", 4, 2);
    maskTex->filterAddressing = 0x0000'2312;
    g.findFormatOut[0] = 4;
    g.findFormatOut[1] = 2;
    g.findFormatOut[2] = 32;
    g.findFormatOut[3] = 0;
    g.createdTextureFilter = 0xABCD0000;
    created = _rpMatFXTextureMaskCreate(nullptr, maskTex);
    CHECK(std::strcmp(g.createdTextureName, "aabb") == 0);
    CHECK(created->filterAddressing == 0xABCD0012);
    // White fill wrote -1 pixels into the base image (second
    // image created: mask is first).
    CHECK(*reinterpret_cast<int32*>(g_images[1].cpPixels) == -1);
    CHECK(*reinterpret_cast<int32*>(g_images[1].cpPixels + 4) ==
          -1);

    if (failures)
        std::printf("%d failures\n", failures);
    else
        std::printf("all RpMatFx tests passed\n");
    return failures != 0;
}
