// Host tests for CCarFXRenderer (reversed, NOT verified).
#include "../source/game/Renderer/CarFXRenderer.h"

#include <cstdio>
#include <cstring>

static int failures;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)

// ---- stub state ----
static int createPipeResult, registerPluginResult;
static int createPipeCount, destroyPipeCount, registerPluginCount;
static int preRenderCount, atomicSetupCount;
static RpAtomic* lastAtomicSetup;
static int findTxdCount, pushTxdCount, setTxdCount, popTxdCount;
static int32 setTxdSlot;
static const char* setTxdDbName;
static int textureReadCount, textureDestroyCount, setNameCount;
static int lockCount, unlockCount;
static uint8 lastLockMip;
static int32 lastLockMode;
static int setTextureCount;
static RpMaterial* lastSetMaterial;
static RwTexture* lastSetTexture;
static int32 pipelineId;
static char callOrder[64];
static int callOrderLen;
static void Note(char c) { callOrder[callOrderLen++] = c; }

// ---- weak stubs for already-reversed symbols (the strong
// definitions in their own .cpp win when linked together) ----
__attribute__((weak)) RwBool CCustomCarEnvMapPipeline::CreatePipe() {
    createPipeCount++;
    return createPipeResult;
}
__attribute__((weak)) void CCustomCarEnvMapPipeline::DestroyPipe() {
    destroyPipeCount++;
}
__attribute__((weak)) RwBool
CCustomCarEnvMapPipeline::RegisterPlugin() {
    registerPluginCount++;
    return registerPluginResult;
}
__attribute__((weak)) void CCustomCarEnvMapPipeline::PreRenderUpdate() {
    preRenderCount++;
}
__attribute__((weak)) RpAtomic*
CCustomCarEnvMapPipeline::CustomPipeAtomicSetup(RpAtomic* atomic) {
    atomicSetupCount++;
    lastAtomicSetup = atomic;
    return atomic;
}
__attribute__((weak)) float
    CCustomCarEnvMapPipeline::m_EnvMapLightingMult = 1.0f;

int32 StubFindTxdSlot(const char* name)
    asm("_ZN9CTxdStore11FindTxdSlotEPKc");
__attribute__((weak)) int32 StubFindTxdSlot(const char* name) {
    findTxdCount++;
    CHECK(std::strcmp(name, "vehicle") == 0);
    Note('F');
    return 7;
}
void StubPushCurrentTxd() asm("_ZN9CTxdStore14PushCurrentTxdEv");
__attribute__((weak)) void StubPushCurrentTxd() {
    pushTxdCount++;
    Note('P');
}
void StubSetCurrentTxd(int32, const char*)
    asm("_ZN9CTxdStore13SetCurrentTxdEiPKc");
__attribute__((weak)) void StubSetCurrentTxd(int32 slot,
                                                    const char* db) {
    setTxdCount++;
    setTxdSlot = slot;
    setTxdDbName = db;
    Note('S');
}
void StubPopCurrentTxd() asm("_ZN9CTxdStore13PopCurrentTxdEv");
__attribute__((weak)) void StubPopCurrentTxd() {
    popTxdCount++;
    Note('O');
}

// Fake source texture: 2x2, known pixels.
static uint8 sourcePixels[16] = {10, 20, 30, 40, 200, 100, 50, 60,
                                 0, 255, 128, 70, 90, 80, 70, 80};
static RwRaster sourceRaster{};
static RwTexture sourceTexture{};
static RwRaster copyRasters[16];
static RwTexture copyTextures[16];
static uint8 copyPixels[16][16];
static int copyCount;

RwTexture* StubCopyTexture(RwTexture*)
    asm("_ZN15CClothesBuilder11CopyTextureEP9RwTexture");
__attribute__((weak)) RwTexture* StubCopyTexture(RwTexture* src) {
    const int i = copyCount++;
    copyRasters[i] = *src->raster;
    std::memcpy(copyPixels[i], sourcePixels, sizeof(sourcePixels));
    copyTextures[i] = *src;
    copyTextures[i].raster = &copyRasters[i];
    return &copyTextures[i];
}

// ---- strong stubs for not-yet-reversed externals ----
RwTexture* StubTextureRead(const char* name, const char* mask)
    asm("_Z13RwTextureReadPKcS0_");
RwTexture* StubTextureRead(const char* name, const char* mask) {
    textureReadCount++;
    CHECK(std::strcmp(name, "vehiclegrunge256") == 0);
    CHECK(mask == nullptr);
    Note('R');
    return &sourceTexture;
}
void StubTextureDestroy(RwTexture*) asm("_Z16RwTextureDestroyP9RwTexture");
void StubTextureDestroy(RwTexture*) { textureDestroyCount++; }
void StubTextureSetName(RwTexture* tex, const char* name)
    asm("_Z16RwTextureSetNameP9RwTexturePKc");
void StubTextureSetName(RwTexture* tex, const char* name) {
    setNameCount++;
    std::strncpy(tex->name, name, sizeof(tex->name) - 1);
}
uint8* StubRasterLock(RwRaster* raster, uint8 mip, int32 mode)
    asm("_Z12RwRasterLockP8RwRasterhi");
uint8* StubRasterLock(RwRaster* raster, uint8 mip, int32 mode) {
    lockCount++;
    lastLockMip = mip;
    lastLockMode = mode;
    return copyPixels[raster - copyRasters];
}
void StubRasterUnlock(RwRaster*) asm("_Z14RwRasterUnlockP8RwRaster");
void StubRasterUnlock(RwRaster*) { unlockCount++; }
RpMaterial* StubMaterialSetTexture(RpMaterial* mat,
                                          RwTexture* tex)
    asm("_Z20RpMaterialSetTextureP10RpMaterialP9RwTexture");
RpMaterial* StubMaterialSetTexture(RpMaterial* mat,
                                          RwTexture* tex) {
    setTextureCount++;
    lastSetMaterial = mat;
    lastSetTexture = tex;
    mat->texture = tex;
    return mat;
}
static RpMaterial fakeMaterials[3];
RpGeometry* StubForAllMaterials(
    RpGeometry*, RpMaterial* (*cb)(RpMaterial*, void*), void* data)
    asm("_Z25RpGeometryForAllMaterialsP10RpGeometryPFP10RpMaterialS2_PvES3_");
RpGeometry* StubForAllMaterials(
    RpGeometry* geo, RpMaterial* (*cb)(RpMaterial*, void*),
    void* data) {
    for (RpMaterial& mat : fakeMaterials) cb(&mat, data);
    return geo;
}
static RpAtomic fakeAtomics[2];
RpClump* StubForAllAtomics(RpClump*,
                                  RpAtomic* (*cb)(RpAtomic*, void*),
                                  void*)
    asm("_Z20RpClumpForAllAtomicsP7RpClumpPFP8RpAtomicS2_PvES3_");
RpClump* StubForAllAtomics(RpClump* clump,
                                  RpAtomic* (*cb)(RpAtomic*, void*),
                                  void* data) {
    for (RpAtomic& atomic : fakeAtomics) cb(&atomic, data);
    return clump;
}
int32 StubGetPipelineID(RpAtomic*) asm("_Z13GetPipelineIDP8RpAtomic");
int32 StubGetPipelineID(RpAtomic*) { return pipelineId; }

// RwEngineInstance table with the compare at +0x210.
static char engineTable[0x218];
void* RwEngineInstance = engineTable;

int main() {
    using FX = CCarFXRenderer;
    *reinterpret_cast<int32 (**)(const char*, const char*)>(
        engineTable + 0x210) = [](const char* a, const char* b) {
        return std::strcmp(a, b);
    };

    // Initialise / RegisterPlugins bool-ify the RwBool.
    createPipeResult = 5;
    CHECK(FX::Initialise());
    createPipeResult = 0;
    CHECK(!FX::Initialise());
    registerPluginResult = -1;
    CHECK(FX::RegisterPlugins());
    registerPluginResult = 0;
    CHECK(!FX::RegisterPlugins());

    // Forwarding wrappers.
    FX::PreRenderUpdate();
    CHECK(preRenderCount == 1);
    FX::CustomCarPipeAtomicSetup(&fakeAtomics[0]);
    CHECK(atomicSetupCount == 1 && lastAtomicSetup == &fakeAtomics[0]);
    static char clumpBuf[0x60];
    auto* clump = reinterpret_cast<RpClump*>(clumpBuf);
    CHECK(FX::CustomCarPipeClumpSetup(clump) == clump);
    CHECK(atomicSetupCount == 3); // one per fake atomic
    CHECK(FX::SetCustomFXAtomicRenderPipelinesVMICB(
              &fakeAtomics[1], reinterpret_cast<void*>(0x1234)) ==
          &fakeAtomics[1]);
    CHECK(atomicSetupCount == 4 && lastAtomicSetup == &fakeAtomics[1]);

    // Pipeline id check.
    pipelineId = 0x53F2009A;
    CHECK(FX::IsCCPCPipelineAttached(&fakeAtomics[0]));
    pipelineId = 0x53F2009B;
    CHECK(!FX::IsCCPCPipelineAttached(&fakeAtomics[0]));

    // Env-map light multiplier round-trip.
    CHECK(FX::GetFxEnvMapLightMult() == 1.0f);
    FX::SetFxEnvMapLightMult(2.5f);
    CHECK(FX::GetFxEnvMapLightMult() == 2.5f);

    // InitialiseDirtTexture.
    sourceRaster.width = 2;
    sourceRaster.height = 2;
    sourceTexture.raster = &sourceRaster;
    sourceTexture.filterAddressing = 0xAABBCCDD;
    CHECK(FX::InitialiseDirtTexture());
    CHECK(findTxdCount == 1 && pushTxdCount == 1 && setTxdCount == 1);
    CHECK(setTxdSlot == 7 && setTxdDbName == nullptr);
    CHECK(textureReadCount == 1 && popTxdCount == 1);
    callOrder[callOrderLen] = '\0';
    CHECK(std::strcmp(callOrder, "FPSRO") == 0);
    // Byte store quirk: only the low byte is overwritten.
    CHECK(sourceTexture.filterAddressing == 0xAABBCC02);
    CHECK(copyCount == 16 && setNameCount == 16);
    CHECK(lockCount == 16 && unlockCount == 16);
    CHECK(lastLockMip == 0 && lastLockMode == 3);
    for (int i = 0; i < 16; i++) {
        CHECK(FX::ms_aDirtTextures[i] == &copyTextures[i]);
        CHECK(std::strcmp(copyTextures[i].name,
                          "vehiclegrunge256") == 0);
        const int32 add = ((16 - i) * 255) >> 4;
        for (int p = 0; p < 16; p++) {
            const uint8 expected =
                (p % 4 == 3)
                    ? sourcePixels[p] // alpha untouched
                    : static_cast<uint8>(add + i * sourcePixels[p] / 16);
            CHECK(copyPixels[i][p] == expected);
        }
    }
    // Level 0 is fully white RGB; level 15 keeps most of source.
    CHECK(copyPixels[0][0] == 255 && copyPixels[0][3] == 40);
    CHECK(copyPixels[15][0] == 15 + 15 * 10 / 16);

    // MaterialRemapDirtCB: match, no-match, null texture.
    RwTexture grunge{}, other{};
    std::strcpy(grunge.name, "vehiclegrunge256");
    std::strcpy(other.name, "vehiclelights128");
    RpMaterial mat{};
    mat.texture = &grunge;
    CHECK(FX::MaterialRemapDirtCB(
              &mat, reinterpret_cast<void*>(static_cast<uintptr_t>(3))) ==
          &mat);
    CHECK(setTextureCount == 1 && lastSetTexture == &copyTextures[3]);
    mat.texture = &other;
    FX::MaterialRemapDirtCB(
        &mat, reinterpret_cast<void*>(static_cast<uintptr_t>(3)));
    CHECK(setTextureCount == 1);
    mat.texture = nullptr;
    FX::MaterialRemapDirtCB(
        &mat, reinterpret_cast<void*>(static_cast<uintptr_t>(3)));
    CHECK(setTextureCount == 1);

    // AtomicRemapDirtCB forwards geometry + level to materials.
    fakeMaterials[0].texture = &grunge;
    fakeMaterials[1].texture = &other;
    fakeMaterials[2].texture = nullptr;
    RpAtomic atomic{};
    CHECK(FX::AtomicRemapDirtCB(
              &atomic,
              reinterpret_cast<void*>(static_cast<uintptr_t>(5))) ==
          &atomic);
    CHECK(setTextureCount == 2 && lastSetMaterial == &fakeMaterials[0]);
    CHECK(lastSetTexture == &copyTextures[5]);

    // RemapDirt: only non-null dirt materials are remapped.
    static VehicleDirtMaterials dirt;
    RpMaterial dirtMats[2];
    dirt.m_aDirtMaterials[0] = &dirtMats[0];
    dirt.m_aDirtMaterials[63] = &dirtMats[1];
    FX::RemapDirt(reinterpret_cast<CVehicleModelInfo*>(&dirt), 9);
    CHECK(setTextureCount == 4);
    CHECK(dirtMats[0].texture == &copyTextures[9]);
    CHECK(dirtMats[1].texture == &copyTextures[9]);

    // Shutdown destroys + nulls every slot, then DestroyPipe.
    FX::Shutdown();
    CHECK(textureDestroyCount == 16);
    CHECK(destroyPipeCount == 1);
    for (int i = 0; i < 16; i++) CHECK(FX::ms_aDirtTextures[i] == nullptr);
    FX::Shutdown(); // second run: nothing left to destroy
    CHECK(textureDestroyCount == 16 && destroyPipeCount == 2);

    if (failures == 0) std::printf("all checks passed\n");
    return failures ? 1 : 0;
}
