// Host tests for CCustomRoadsignMgr (reversed, NOT verified).
// Already-reversed symbols (CTxdStore) are stubbed weak at the
// front; not-yet-reversed RenderWare/CRGBA symbols, which only
// have weak inert stubs in collision_stubs.cpp, are stubbed
// strong. No libc/std::/new/delete or vtable/typeinfo stubs.
#undef NDEBUG
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>

#define private public // reach private helpers under test
#include "../source/game/Renderer/CustomRoadsignMgr.h"
#undef private

static int failures;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)
#define CHECKF(a, b) CHECK(std::fabs((a) - (b)) < 1e-6f)

template <typename T>
static T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + off);
}

// ---- stub state ----
static std::string order;
static int32 txdSlot = 7;
static std::string findName, readName;
static bool readMaskNull, setTxdDbNull;
static int32 setTxdSlot = -1;

static RwTexture charsetTex;
static RwRaster charsetRaster;
static uint8 charsetPixels[70000];
static uint8 destPixels[64 * 16];
static bool lockCharsetOk = true, lockDestOk = true;
static int lockCalls;
static uint8 lastLockLevel;
static int32 lastLockMode;

static RwRaster rasterPool[8];
static int rasterPoolNext;
static bool rasterCreateOk = true;
static int32 rasterArgs[4];
static int32 destStride = 64;
static int rasterDestroyCount, rasterUnlockCount;
static RwRaster* lastUnlockedRaster;

static RwTexture texturePool[8];
static int texturePoolNext;
static bool textureCreateOk = true;
static std::string lastTextureName;
static int textureDestroyCount;
static RwTexture* lastDestroyedTexture;

static char materialPool[8][0x28];
static int materialPoolNext, materialCreateCalls;
static int materialCreateFailAt = -1;
static int materialDestroyCount;
static RpMaterial* destroyedMaterials[8];
static int setTextureCount;
static RwTexture* lastSetTexture;

static char geometryBuf[0xA8];
static char morphBuf[0x28];
static float vertsBuf[48];
static float texCoordsBuf[32];
static uint8 preLitBuf[64];
static uint8 trianglesBuf[64];
static bool geometryCreateOk = true;
static int32 geometryArgs[3];
static int geometryUnlockCount, geometryDestroyCount;
static struct {
    int triOffset;
    uint16 v[3];
    RpMaterial* material;
} triLog[8];
static int triIndexCount, triMaterialCount;
static float sphereWritten[4] = {1.0f, 2.0f, 3.0f, 4.0f};
static const void* sphereMorphArg;

static char atomicBuf[0xA8];
static char frameBuf[0xC8];
static bool atomicCreateOk = true, setGeometryOk = true;
static int atomicDestroyCount, frameIdentityCount, setFrameCount;
static uint32 setGeometryFlags;
static RwFrame* lastSetFrame;

static RpMaterial* forAllMaterials[4];
static int forAllCount;
static void* forAllData;
static int forAllCalls;
static int renderStateCalls;
static int32 renderStateArg;
static void* renderStateValue;

// ---- weak stubs for already-reversed CTxdStore ----
__attribute__((weak)) int32 CTxdStore::FindTxdSlot(const char* name) {
    order += "Find;";
    findName = name;
    return txdSlot;
}
__attribute__((weak)) void CTxdStore::PushCurrentTxd() {
    order += "Push;";
}
__attribute__((weak)) void CTxdStore::PopCurrentTxd() {
    order += "Pop;";
}
__attribute__((weak)) void CTxdStore::SetCurrentTxd(int32 slot,
                                                    const char* db) {
    order += "SetTxd;";
    setTxdSlot = slot;
    setTxdDbNull = db == nullptr;
}

// ---- strong stubs for not-yet-reversed symbols ----
RwTexture* RwTextureRead(const char* name, const char* mask) {
    order += "Read;";
    readName = name;
    readMaskNull = mask == nullptr;
    return &charsetTex;
}
void RwTextureDestroy(RwTexture* texture) {
    order += "TexDestroy;";
    textureDestroyCount++;
    lastDestroyedTexture = texture;
}
uint8* RwRasterLock(RwRaster* raster, uint8 level, int32 mode) {
    order += "Lock;";
    lockCalls++;
    lastLockLevel = level;
    lastLockMode = mode;
    if (raster == &charsetRaster)
        return lockCharsetOk ? charsetPixels : nullptr;
    return lockDestOk ? destPixels : nullptr;
}
void RwRasterUnlock(RwRaster* raster) {
    order += "Unlock;";
    rasterUnlockCount++;
    lastUnlockedRaster = raster;
}
RwRaster* RwRasterCreate(int32 w, int32 h, int32 depth, int32 flags) {
    order += "RasterCreate;";
    rasterArgs[0] = w;
    rasterArgs[1] = h;
    rasterArgs[2] = depth;
    rasterArgs[3] = flags;
    if (!rasterCreateOk) return nullptr;
    RwRaster* raster = &rasterPool[rasterPoolNext++];
    std::memset(raster, 0, sizeof(*raster));
    raster->width = w;
    raster->height = h;
    raster->depth = depth;
    raster->stride = destStride;
    return raster;
}
void RwRasterDestroy(RwRaster* raster) {
    order += "RasterDestroy;";
    (void)raster;
    rasterDestroyCount++;
}
RwTexture* RwTextureCreate(RwRaster* raster) {
    order += "TexCreate;";
    if (!textureCreateOk) return nullptr;
    RwTexture* texture = &texturePool[texturePoolNext++];
    std::memset(texture, 0, sizeof(*texture));
    texture->raster = raster;
    texture->filterAddressing = 0xAABBCCDDu;
    return texture;
}
void RwTextureSetName(RwTexture* texture, const char* name) {
    order += "SetName;";
    (void)texture;
    lastTextureName = name;
}
RpMaterial* RpMaterialSetTexture(RpMaterial* material,
                                 RwTexture* texture) {
    order += "SetTexture;";
    setTextureCount++;
    lastSetTexture = texture;
    At<RwTexture*>(material, 0) = texture;
    return material;
}
RpGeometry* RpGeometryForAllMaterials(
    RpGeometry* geometry,
    RpMaterial* (*callback)(RpMaterial*, void*), void* data) {
    order += "ForAll;";
    forAllCalls++;
    forAllData = data;
    for (int i = 0; i < forAllCount; i++)
        callback(forAllMaterials[i], data);
    return geometry;
}
RpMaterial* RpMaterialCreate() {
    order += "MatCreate;";
    if (materialCreateCalls++ == materialCreateFailAt) return nullptr;
    char* material = materialPool[materialPoolNext++];
    std::memset(material, 0, 0x28);
    return reinterpret_cast<RpMaterial*>(material);
}
void RpMaterialDestroy(RpMaterial* material) {
    order += "MatDestroy;";
    destroyedMaterials[materialDestroyCount++] = material;
}
RpGeometry* RpGeometryCreate(int32 numVertices, int32 numTriangles,
                             uint32 flags) {
    order += "GeomCreate;";
    geometryArgs[0] = numVertices;
    geometryArgs[1] = numTriangles;
    geometryArgs[2] = static_cast<int32>(flags);
    if (!geometryCreateOk) return nullptr;
    std::memset(geometryBuf, 0, sizeof(geometryBuf));
    std::memset(morphBuf, 0, sizeof(morphBuf));
    std::memset(vertsBuf, 0, sizeof(vertsBuf));
    std::memset(texCoordsBuf, 0, sizeof(texCoordsBuf));
    std::memset(preLitBuf, 0, sizeof(preLitBuf));
    std::memset(trianglesBuf, 0, sizeof(trianglesBuf));
    At<RpTriangle*>(geometryBuf, 0x38) =
        reinterpret_cast<RpTriangle*>(trianglesBuf);
    At<uint8*>(geometryBuf, 0x40) = preLitBuf;
    At<float*>(geometryBuf, 0x48) = texCoordsBuf;
    At<void*>(geometryBuf, 0xA0) = morphBuf;
    At<float*>(morphBuf, 0x18) = vertsBuf;
    return reinterpret_cast<RpGeometry*>(geometryBuf);
}
void RpGeometryUnlock(RpGeometry*) {
    order += "GeomUnlock;";
    geometryUnlockCount++;
}
void RpGeometryDestroy(RpGeometry*) {
    order += "GeomDestroy;";
    geometryDestroyCount++;
}
void RpGeometryTriangleSetVertexIndices(const RpGeometry*,
                                        RpTriangle* triangle,
                                        uint16 v1, uint16 v2,
                                        uint16 v3) {
    order += "TriIndices;";
    auto& log = triLog[triIndexCount++];
    log.triOffset = static_cast<int>(
        reinterpret_cast<char*>(triangle) - reinterpret_cast<char*>(trianglesBuf));
    log.v[0] = v1;
    log.v[1] = v2;
    log.v[2] = v3;
}
void RpGeometryTriangleSetMaterial(RpGeometry*, RpTriangle* triangle,
                                   RpMaterial* material) {
    order += "TriMaterial;";
    int offset = static_cast<int>(
        reinterpret_cast<char*>(triangle) - reinterpret_cast<char*>(trianglesBuf));
    triLog[offset / 8].material = material;
    triMaterialCount++;
}
RpAtomic* RpAtomicCreate() {
    order += "AtomicCreate;";
    if (!atomicCreateOk) return nullptr;
    std::memset(atomicBuf, 0, sizeof(atomicBuf));
    return reinterpret_cast<RpAtomic*>(atomicBuf);
}
RpAtomic* RpAtomicSetGeometry(RpAtomic* atomic, RpGeometry*,
                              uint32 flags) {
    order += "SetGeometry;";
    setGeometryFlags = flags;
    return setGeometryOk ? atomic : nullptr;
}
void RpAtomicDestroy(RpAtomic*) {
    order += "AtomicDestroy;";
    atomicDestroyCount++;
}
RwFrame* RwFrameCreate() {
    order += "FrameCreate;";
    std::memset(frameBuf, 0, sizeof(frameBuf));
    return reinterpret_cast<RwFrame*>(frameBuf);
}
RwFrame* RwFrameSetIdentity(RwFrame* frame) {
    order += "FrameIdentity;";
    frameIdentityCount++;
    return frame;
}
RpAtomic* RpAtomicSetFrame(RpAtomic* atomic, RwFrame* frame) {
    order += "SetFrame;";
    setFrameCount++;
    lastSetFrame = frame;
    return atomic;
}
int32 RwRenderStateSet(RwRenderState state, void* value) {
    order += "RenderState;";
    renderStateCalls++;
    renderStateArg = static_cast<int32>(state);
    renderStateValue = value;
    return 1;
}
void* StubCalcBoundingSphere(const void* morphTarget, void* sphere)
    asm("_Z31RpMorphTargetCalcBoundingSpherePK13RpMorphTargetP8RwSphere");
void* StubCalcBoundingSphere(const void* morphTarget, void* sphere) {
    order += "CalcSphere;";
    sphereMorphArg = morphTarget;
    std::memcpy(sphere, sphereWritten, sizeof(sphereWritten));
    return sphere;
}
CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}

static void Reset() {
    order.clear();
    rasterPoolNext = texturePoolNext = materialPoolNext = 0;
    materialCreateCalls = 0;
    materialCreateFailAt = -1;
    rasterCreateOk = textureCreateOk = geometryCreateOk = true;
    atomicCreateOk = setGeometryOk = true;
    lockCharsetOk = lockDestOk = true;
    destStride = 64;
    rasterDestroyCount = rasterUnlockCount = 0;
    textureDestroyCount = materialDestroyCount = 0;
    setTextureCount = triIndexCount = triMaterialCount = 0;
    geometryUnlockCount = geometryDestroyCount = 0;
    atomicDestroyCount = frameIdentityCount = setFrameCount = 0;
    forAllCalls = renderStateCalls = lockCalls = 0;
    std::memset(destPixels, 0, sizeof(destPixels));
    std::memset(&charsetTex, 0, sizeof(charsetTex));
    std::memset(&charsetRaster, 0, sizeof(charsetRaster));
    charsetTex.raster = &charsetRaster;
    charsetRaster.stride = 128;
    for (std::size_t i = 0; i < sizeof(charsetPixels); i++)
        charsetPixels[i] = static_cast<uint8>((i >> 8) + i);
}

// Initialise with the stub charset texture; leaves
// pLockedCharsetRaster set (or null when lockCharsetOk false).
static void InitCharset() {
    CHECK(CCustomRoadsignMgr::Initialise() == 1);
    order.clear();
}

static RpAtomic* MakeAtomicWithMaterials(int count) {
    std::memset(atomicBuf, 0, sizeof(atomicBuf));
    std::memset(geometryBuf, 0, sizeof(geometryBuf));
    At<RpGeometry*>(atomicBuf, 0x30) =
        reinterpret_cast<RpGeometry*>(geometryBuf);
    forAllCount = count;
    for (int i = 0; i < count; i++) {
        std::memset(materialPool[i], 0, 0x28);
        forAllMaterials[i] =
            reinterpret_cast<RpMaterial*>(materialPool[i]);
    }
    return reinterpret_cast<RpAtomic*>(atomicBuf);
}

static char renderSentinel[8];
static int renderCallbackCalls;
static RpAtomic* RenderCallback(RpAtomic*) {
    renderCallbackCalls++;
    return reinterpret_cast<RpAtomic*>(renderSentinel);
}

int main() {
    CHECK(sizeof(CCustomRoadsignMgr) == 0x1);
    Reset();
    CVector pos(1.0f, 2.0f, 3.0f);
    CHECK(CCustomRoadsignMgr::RenderTest(pos) == 1);
    CCustomRoadsignMgr::DebugDrawInternalTexture();
    CHECK(order.empty());

    // Initialise: exact call order, filter halfword, lock mode.
    Reset();
    CHECK(CCustomRoadsignMgr::Initialise() == 1);
    CHECK(order == "Find;Push;SetTxd;Read;Pop;Lock;");
    CHECK(findName == "particle");
    CHECK(readName == "roadsignfont");
    CHECK(readMaskNull && setTxdDbNull && setTxdSlot == 7);
    CHECK(CCustomRoadsignMgr::pCharsetTex == &charsetTex);
    CHECK(At<uint16>(&charsetTex, 0x60) == 0x3301);
    CHECK(lastLockLevel == 0 && lastLockMode == 2);

    // Shutdown: unlock + destroy + null; second call is a no-op.
    order.clear();
    CCustomRoadsignMgr::Shutdown();
    CHECK(order == "Unlock;TexDestroy;");
    CHECK(lastUnlockedRaster == &charsetRaster);
    CHECK(lastDestroyedTexture == &charsetTex);
    CHECK(CCustomRoadsignMgr::pCharsetTex == nullptr);
    order.clear();
    CCustomRoadsignMgr::Shutdown();
    CHECK(order.empty());

    // Shutdown with a failed charset lock: destroy, no unlock.
    Reset();
    lockCharsetOk = false;
    InitCharset();
    CCustomRoadsignMgr::Shutdown();
    CHECK(order == "TexDestroy;");
    CHECK(rasterUnlockCount == 0);

    // CreateRoadsignTexture: "A!" glyphs. 'A' (0x41) offsets
    // x=0 y=12288, '!' (0x21) offsets 0/0 (TERAMATI tables).
    Reset();
    InitCharset();
    char textA[] = "A!";
    RwTexture* texture =
        CCustomRoadsignMgr::CreateRoadsignTexture(textA, 2);
    CHECK(texture == &texturePool[0]);
    CHECK(rasterArgs[0] == 16 && rasterArgs[1] == 16 &&
          rasterArgs[2] == 32 && rasterArgs[3] == 0x1504);
    CHECK(lastLockMode == 5);
    CHECK(order == "RasterCreate;Lock;Unlock;TexCreate;SetName;");
    for (int row = 0; row < 16; row++) {
        CHECK(std::memcmp(destPixels + row * 64,
                          charsetPixels + 12288 + row * 128, 32) == 0);
        CHECK(std::memcmp(destPixels + row * 64 + 32,
                          charsetPixels + row * 128, 32) == 0);
    }
    CHECK((At<uint16>(&rasterPool[0], 0x40) & 0x200) != 0);
    CHECK(lastTextureName == "A!");
    CHECK(texture->filterAddressing == 0xAABBCC02u);

    // Out-of-range byte uses offset 0xD000; name truncates to 10.
    Reset();
    InitCharset();
    destStride = 32;
    char textCtrl[] = "\x01";
    texture = CCustomRoadsignMgr::CreateRoadsignTexture(textCtrl, 1);
    CHECK(texture != nullptr);
    for (int row = 0; row < 16; row++)
        CHECK(std::memcmp(destPixels + row * 32,
                          charsetPixels + 0xD000 + row * 128, 32) == 0);
    char textLong[] = "ABCDEFGHIJKL";
    texture = CCustomRoadsignMgr::CreateRoadsignTexture(textLong, 0);
    CHECK(texture != nullptr);
    CHECK(rasterArgs[0] == 0);
    CHECK(lastTextureName == "ABCDEFGHIJ");

    // CreateRoadsignTexture failure paths destroy the raster.
    Reset();
    InitCharset();
    rasterCreateOk = false;
    CHECK(CCustomRoadsignMgr::CreateRoadsignTexture(textA, 2) ==
          nullptr);
    CHECK(rasterDestroyCount == 0);
    Reset();
    InitCharset();
    charsetTex.raster = nullptr;
    CHECK(CCustomRoadsignMgr::CreateRoadsignTexture(textA, 2) ==
          nullptr);
    CHECK(rasterDestroyCount == 1 && rasterUnlockCount == 0);
    Reset();
    InitCharset();
    lockDestOk = false;
    CHECK(CCustomRoadsignMgr::CreateRoadsignTexture(textA, 2) ==
          nullptr);
    CHECK(rasterDestroyCount == 1 && rasterUnlockCount == 0);
    Reset();
    lockCharsetOk = false;
    InitCharset(); // pLockedCharsetRaster stays null
    CHECK(CCustomRoadsignMgr::CreateRoadsignTexture(textA, 2) ==
          nullptr);
    CHECK(rasterDestroyCount == 1 && rasterUnlockCount == 0);
    Reset();
    InitCharset();
    destStride = 0;
    CHECK(CCustomRoadsignMgr::CreateRoadsignTexture(textA, 2) ==
          nullptr);
    CHECK(rasterDestroyCount == 1 && rasterUnlockCount == 0);
    Reset();
    InitCharset();
    textureCreateOk = false;
    CHECK(CCustomRoadsignMgr::CreateRoadsignTexture(textA, 2) ==
          nullptr);
    CHECK(rasterDestroyCount == 1 && rasterUnlockCount == 1);

    // SetupRoadsignAtomic + SetAtomicAlpha through ForAllMaterials.
    Reset();
    InitCharset();
    RpAtomic* atomic = MakeAtomicWithMaterials(2);
    CHECK(CCustomRoadsignMgr::SetupRoadsignAtomic(atomic, textA, 2) ==
          atomic);
    CHECK(setTextureCount == 2);
    CHECK(At<RwTexture*>(materialPool[0], 0) == lastSetTexture);
    CHECK(At<RwTexture*>(materialPool[1], 0) == lastSetTexture);
    Reset();
    InitCharset();
    atomic = MakeAtomicWithMaterials(1);
    rasterCreateOk = false;
    CHECK(CCustomRoadsignMgr::SetupRoadsignAtomic(atomic, textA, 2) ==
          nullptr);
    CHECK(forAllCalls == 0);
    Reset();
    atomic = MakeAtomicWithMaterials(2);
    At<uint8>(materialPool[0], 0x8) = 10;
    At<uint8>(materialPool[0], 0x9) = 20;
    At<uint8>(materialPool[0], 0xA) = 30;
    CHECK(CCustomRoadsignMgr::SetAtomicAlpha(atomic, 0x5A) == atomic);
    CHECK(forAllData ==
          reinterpret_cast<void*>(static_cast<std::uintptr_t>(0x5A)));
    CHECK(At<uint8>(materialPool[0], 0xB) == 0x5A);
    CHECK(At<uint8>(materialPool[1], 0xB) == 0x5A);
    CHECK(At<uint8>(materialPool[0], 0x8) == 10 &&
          At<uint8>(materialPool[0], 0xA) == 30);

    // CreateRoadsignAtomicA, 2 lines, palette 2 -> (0,128,128).
    Reset();
    InitCharset();
    char line1[] = "AB", line2[] = "CD";
    atomic = CCustomRoadsignMgr::CreateRoadsignAtomicA(
        4.0f, 2.0f, 2, line1, line2, nullptr, nullptr, 2, 2);
    CHECK(atomic == reinterpret_cast<RpAtomic*>(atomicBuf));
    CHECK(geometryArgs[0] == 8 && geometryArgs[1] == 4 &&
          geometryArgs[2] == 0x4E);
    for (int i = 0; i < 2; i++) {
        CHECK(At<uint8>(materialPool[i], 0x8) == 0);
        CHECK(At<uint8>(materialPool[i], 0x9) == 128);
        CHECK(At<uint8>(materialPool[i], 0xA) == 128);
        CHECK(At<uint8>(materialPool[i], 0xB) == 255);
        CHECKF(At<float>(materialPool[i], 0x18), 0.3f);
        CHECKF(At<float>(materialPool[i], 0x1C), 0.3f);
        CHECKF(At<float>(materialPool[i], 0x20), 0.7f);
    }
    CHECK(textureDestroyCount == 2);
    // Verts: line 0 base 0, line 1 base -1 (lineHeight 1).
    CHECKF(vertsBuf[0], -2.0f);
    CHECKF(vertsBuf[1], 0.0f);
    CHECKF(vertsBuf[3], 2.0f);
    CHECKF(vertsBuf[7], 0.95f);
    CHECKF(vertsBuf[12], -2.0f);
    CHECKF(vertsBuf[13], -1.0f);
    CHECKF(vertsBuf[19], -0.05f);
    const float uv[8] = {0, 1, 1, 1, 1, 0, 0, 0};
    CHECK(std::memcmp(texCoordsBuf, uv, sizeof(uv)) == 0);
    CHECK(std::memcmp(texCoordsBuf + 8, uv, sizeof(uv)) == 0);
    for (int i = 0; i < 32; i++) CHECK(preLitBuf[i] == 0xFF);
    CHECK(triIndexCount == 4 && triMaterialCount == 4);
    CHECK(triLog[0].triOffset == 0 && triLog[0].v[0] == 0 &&
          triLog[0].v[1] == 2 && triLog[0].v[2] == 1);
    CHECK(triLog[1].triOffset == 8 && triLog[1].v[0] == 0 &&
          triLog[1].v[1] == 2 && triLog[1].v[2] == 3);
    CHECK(triLog[2].triOffset == 16 && triLog[2].v[0] == 4 &&
          triLog[2].v[1] == 6 && triLog[2].v[2] == 5);
    CHECK(triLog[3].triOffset == 24 && triLog[3].v[0] == 4 &&
          triLog[3].v[1] == 6 && triLog[3].v[2] == 7);
    CHECK(triLog[0].material ==
          reinterpret_cast<RpMaterial*>(materialPool[0]));
    CHECK(triLog[3].material ==
          reinterpret_cast<RpMaterial*>(materialPool[1]));
    CHECK(materialDestroyCount == 2);
    CHECK(sphereMorphArg == morphBuf);
    CHECK(std::memcmp(morphBuf + 8, sphereWritten,
                      sizeof(sphereWritten)) == 0);
    CHECK(geometryUnlockCount == 1 && geometryDestroyCount == 1);
    CHECK(setGeometryFlags == 0);
    CHECK(At<uint8>(atomicBuf, 0x2) == 4);
    CHECK(frameIdentityCount == 1 && setFrameCount == 1);
    CHECK(lastSetFrame == reinterpret_cast<RwFrame*>(frameBuf));

    // Palette colours: 1/3 black, 0/4 white.
    const struct {
        uint8 palette, r, g, b;
    } palettes[] = {{0, 255, 255, 255},
                    {1, 0, 0, 0},
                    {3, 0, 0, 0},
                    {4, 255, 255, 255}};
    for (const auto& p : palettes) {
        Reset();
        InitCharset();
        CHECK(CCustomRoadsignMgr::CreateRoadsignAtomicA(
                  2.0f, 1.0f, 1, line1, nullptr, nullptr, nullptr, 2,
                  p.palette) != nullptr);
        CHECK(At<uint8>(materialPool[0], 0x8) == p.r);
        CHECK(At<uint8>(materialPool[0], 0x9) == p.g);
        CHECK(At<uint8>(materialPool[0], 0xA) == p.b);
        // 1 line: base = -lineHeight/2 = -0.5.
        CHECKF(vertsBuf[1], -0.5f);
        CHECKF(vertsBuf[7], 0.45f);
    }

    // 3-line and 4-line Y bases (lineHeight 1).
    Reset();
    InitCharset();
    char line3[] = "EF", line4[] = "GH";
    CHECK(CCustomRoadsignMgr::CreateRoadsignAtomicA(
              2.0f, 3.0f, 3, line1, line2, line3, nullptr, 2, 0) !=
          nullptr);
    CHECKF(vertsBuf[1], 0.5f);
    CHECKF(vertsBuf[13], -0.5f);
    CHECKF(vertsBuf[25], -1.5f);
    Reset();
    InitCharset();
    CHECK(CCustomRoadsignMgr::CreateRoadsignAtomicA(
              2.0f, 4.0f, 4, line1, line2, line3, line4, 2, 0) !=
          nullptr);
    CHECKF(vertsBuf[1], 1.0f);
    CHECKF(vertsBuf[13], 0.0f);
    CHECKF(vertsBuf[25], -1.0f);
    CHECKF(vertsBuf[37], -2.0f);

    // numLines 0 still builds geometry + atomic.
    Reset();
    InitCharset();
    atomic = CCustomRoadsignMgr::CreateRoadsignAtomicA(
        2.0f, 1.0f, 0, line1, line2, line3, line4, 2, 0);
    CHECK(atomic != nullptr);
    CHECK(geometryArgs[0] == 0 && geometryArgs[1] == 0);
    CHECK(materialCreateCalls == 0);

    // CreateRoadsignAtomicA failure paths.
    Reset();
    InitCharset();
    materialCreateFailAt = 1;
    CHECK(CCustomRoadsignMgr::CreateRoadsignAtomicA(
              2.0f, 2.0f, 2, line1, line2, nullptr, nullptr, 2, 0) ==
          nullptr);
    CHECK(materialDestroyCount == 1);
    CHECK(geometryArgs[0] == 0); // geometry never created
    Reset();
    InitCharset();
    rasterCreateOk = false; // texture fails on line 0
    CHECK(CCustomRoadsignMgr::CreateRoadsignAtomicA(
              2.0f, 1.0f, 1, line1, nullptr, nullptr, nullptr, 2, 0) ==
          nullptr);
    CHECK(materialDestroyCount == 0); // current material leaked
    Reset();
    InitCharset();
    geometryCreateOk = false;
    CHECK(CCustomRoadsignMgr::CreateRoadsignAtomicA(
              2.0f, 1.0f, 1, line1, nullptr, nullptr, nullptr, 2, 0) ==
          nullptr);
    CHECK(materialDestroyCount == 1);
    Reset();
    InitCharset();
    atomicCreateOk = false;
    CHECK(CCustomRoadsignMgr::CreateRoadsignAtomicA(
              2.0f, 1.0f, 1, line1, nullptr, nullptr, nullptr, 2, 0) ==
          nullptr);
    CHECK(geometryDestroyCount == 1 && atomicDestroyCount == 0);
    Reset();
    InitCharset();
    setGeometryOk = false;
    CHECK(CCustomRoadsignMgr::CreateRoadsignAtomicA(
              2.0f, 1.0f, 1, line1, nullptr, nullptr, nullptr, 2, 0) ==
          nullptr);
    CHECK(geometryDestroyCount == 1 && atomicDestroyCount == 1);

    // CreateRoadsignAtomic: null lines become " ".
    Reset();
    InitCharset();
    atomic = CCustomRoadsignMgr::CreateRoadsignAtomic(
        2.0f, 2.0f, 2, nullptr, line2, nullptr, nullptr, 2, 0);
    CHECK(atomic != nullptr);
    CHECK(lastTextureName == "CD");
    Reset();
    InitCharset();
    atomic = CCustomRoadsignMgr::CreateRoadsignAtomic(
        2.0f, 1.0f, 1, nullptr, nullptr, nullptr, nullptr, 2, 0);
    CHECK(atomic != nullptr);
    CHECK(lastTextureName == " ");

    // RenderRoadsignAtomic distance bands.
    Reset();
    atomic = MakeAtomicWithMaterials(1);
    std::memset(frameBuf, 0, sizeof(frameBuf));
    At<RwFrame*>(atomicBuf, 0x8) =
        reinterpret_cast<RwFrame*>(frameBuf);
    At<RpAtomic* (*)(RpAtomic*)>(atomicBuf, 0x70) = RenderCallback;
    renderCallbackCalls = 0;
    CVector far(501.0f, 0.0f, 0.0f);
    CHECK(CCustomRoadsignMgr::RenderRoadsignAtomic(atomic, far) ==
          atomic);
    CHECK(renderCallbackCalls == 0 && forAllCalls == 0 &&
          renderStateCalls == 0);
    CVector near(0.0f, 0.0f, 0.0f);
    CHECK(CCustomRoadsignMgr::RenderRoadsignAtomic(atomic, near) ==
          reinterpret_cast<RpAtomic*>(renderSentinel));
    CHECK(renderStateCalls == 1 && renderStateArg == 30);
    CHECK(renderStateValue ==
          reinterpret_cast<void*>(static_cast<std::uintptr_t>(100)));
    CHECK(At<uint8>(materialPool[0], 0xB) == 255);
    CHECK(renderCallbackCalls == 1);
    order.clear();
    renderStateCalls = 0;
    CVector edge40(40.0f, 0.0f, 0.0f); // distSq 1600 -> alpha 254
    CCustomRoadsignMgr::RenderRoadsignAtomic(atomic, edge40);
    CHECK(renderStateCalls == 0);
    CHECK(At<uint8>(materialPool[0], 0xB) == 254);
    CVector edge500(500.0f, 0.0f, 0.0f); // distSq 250000 -> alpha 0
    CCustomRoadsignMgr::RenderRoadsignAtomic(atomic, edge500);
    CHECK(At<uint8>(materialPool[0], 0xB) == 0);
    CHECK(renderCallbackCalls == 3);
    // NaN distance takes the near branch (quirk).
    renderStateCalls = 0;
    CVector nanPos(NAN, 0.0f, 0.0f);
    CCustomRoadsignMgr::RenderRoadsignAtomic(atomic, nanPos);
    CHECK(renderStateCalls == 1);
    CHECK(At<uint8>(materialPool[0], 0xB) == 255);
    // Frame position is honoured.
    At<float>(frameBuf, 0x50) = 100.0f;
    renderStateCalls = 0;
    CVector atFrame(100.0f, 0.0f, 0.0f);
    CCustomRoadsignMgr::RenderRoadsignAtomic(atomic, atFrame);
    CHECK(renderStateCalls == 1);

    if (failures == 0) std::printf("all tests passed\n");
    return failures ? 1 : 0;
}
