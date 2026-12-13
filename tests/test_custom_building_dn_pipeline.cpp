// Host tests for CCustomBuildingDNPipeline (reversed, NOT verified).
#include "../source/game/Renderer/CustomBuildingDNPipeline.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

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
static char fakePipe[0x80], fakeNodeDef[0x40], fakeNode[0x40];
static bool pipeCreateOk = true, lockOk = true, addOk = true,
            unlockOk = true;
static int destroyCount, instanceCbSet, renderCbSet, pipelineIdSet;
static uint32 lastPipelineId;
static int32 effects = 2;
static int forAllMaterialsCount, arraysDeleteCount, arraysResetCount,
    arraysIndicesCount, arraysVertexCount, attribCount, drawCount;
static uint32 attribIndex[8], attribType[8];
static int32 attribOffset[8];
static void* arraysStoreResult = reinterpret_cast<void*>(0x1234);
static int secondColorCalls;
static float lastBalance;
static int enableAlphaCount, disableAlphaCount, setRenderStateCount,
    lightsCount, glDisableCount, glColorCount, setEnvMapCount,
    resetEnvMapCount, popCount, pushCount, matrixModeCount,
    loadIdentityCount, applyMatrixCount, matrixDestroyCount;
static float lastAlpha, lastEnvShininess;
static int32 lastEnvRefl;
static void* lastEnvRasterExt;
static uint32 lastMatrixMode;
static int32 registerPluginResult = 0x90, registerStreamResult = 0;
static uint32 lastPluginId;
static int32 lastPluginSize;
static int mallocCount, freeCount;
static unsigned char streamData[256];
static std::size_t streamPos, streamLen;
static unsigned char writeData[256];
static std::size_t writeLen;
static float multiplyB[16], multiplyA[16];
static char matrixBuf[2][0x40];
static int matrixCreateCount;
static float ltmBuf[16];

// ---- external stubs (strong; none are reversed definitions yet) ----
int32 stub_envOffset asm(
    "_ZN24CCustomCarEnvMapPipeline21ms_envMapPluginOffsetE") = 0x40;
int32 MatFXMaterialDataOffset = 0x48;
int32 RasterExtOffset = 0x10;
uint8 RwHackNoCompressedTexCoords = 0;
int32 _rwOpenGLLightingEnabled = 1;
int32 _rwOpenGLColorMaterialEnabled = 0;
float _rwOpenGLOpaqueBlack[4] = {0, 0, 0, 1};
static void* engineTable[2];
static void* engineInner[1];
void* RwEngineInstance = engineInner;
void* stub_reflBuffer asm("_ZN8CMirrors10reflBufferE") = nullptr;

struct RxPipeline;
struct RxNodeDefinition;
struct RxPipelineNode;
struct RwFrame;
struct RwMatrixTag;
struct RwRGBA;
enum RwRenderState : int32;
struct CustomEnvMapPipeMaterialData;
struct RxOpenGLMeshInstanceData {
    void DrawStored();
};
void RxOpenGLMeshInstanceData::DrawStored() { drawCount++; }
class CMemoryMgr {
public:
    static void* Malloc(std::size_t size);
    static void Free(void* p);
};
void* CMemoryMgr::Malloc(std::size_t size) {
    mallocCount++;
    return std::malloc(size);
}
void CMemoryMgr::Free(void* p) {
    freeCount++;
    std::free(p);
}

RxPipeline* RxPipelineCreate() asm("_Z16RxPipelineCreatev");
RxPipeline* RxPipelineCreate() {
    return pipeCreateOk ? reinterpret_cast<RxPipeline*>(fakePipe)
                        : nullptr;
}
RxNodeDefinition* RxNodeDefinitionGetOpenGLAtomicAllInOne()
    asm("_Z39RxNodeDefinitionGetOpenGLAtomicAllInOnev");
RxNodeDefinition* RxNodeDefinitionGetOpenGLAtomicAllInOne() {
    At<const char*>(fakeNodeDef, 0) = "node";
    return reinterpret_cast<RxNodeDefinition*>(fakeNodeDef);
}
RxPipeline* RxPipelineLock(RxPipeline* p)
    asm("_Z14RxPipelineLockP10RxPipeline");
RxPipeline* RxPipelineLock(RxPipeline* p) { return lockOk ? p : nullptr; }
RxPipeline* RxLockedPipeAddFragment(RxPipeline* p, uint32*,
                                    RxNodeDefinition*, ...)
    asm("_Z23RxLockedPipeAddFragmentP10RxPipelinePjP16RxNodeDefinitionz");
RxPipeline* RxLockedPipeAddFragment(RxPipeline* p, uint32*,
                                    RxNodeDefinition*, ...) {
    return addOk ? p : nullptr;
}
RxPipeline* RxLockedPipeUnlock(RxPipeline* p)
    asm("_Z18RxLockedPipeUnlockP10RxPipeline");
RxPipeline* RxLockedPipeUnlock(RxPipeline* p) {
    return unlockOk ? p : nullptr;
}
RxPipelineNode* RxPipelineFindNodeByName(RxPipeline*, const char*,
                                         RxPipelineNode*, int32*)
    asm("_Z24RxPipelineFindNodeByNameP10RxPipelinePKcP14RxPipelineNodePi");
RxPipelineNode* RxPipelineFindNodeByName(RxPipeline*, const char* name,
                                         RxPipelineNode*, int32*) {
    CHECK(std::strcmp(name, "node") == 0);
    return reinterpret_cast<RxPipelineNode*>(fakeNode);
}
void RxOpenGLAllInOneSetInstanceCallBack(
    RxPipelineNode*, RwBool (*)(void*, RxOpenGLMeshInstanceData*, int32,
                                int32))
    asm("_Z35RxOpenGLAllInOneSetInstanceCallBackP14RxPipelineNodePFiPvP24RxOpenGLMeshInstanceDataiiE");
void RxOpenGLAllInOneSetInstanceCallBack(
    RxPipelineNode*, RwBool (*)(void*, RxOpenGLMeshInstanceData*, int32,
                                int32)) {
    instanceCbSet++;
}
void RxOpenGLAllInOneSetRenderCallBack(
    RxPipelineNode*, void (*)(RwResEntry*, void*, uint8, uint32))
    asm("_Z33RxOpenGLAllInOneSetRenderCallBackP14RxPipelineNodePFvP10RwResEntryPvhjE");
void RxOpenGLAllInOneSetRenderCallBack(
    RxPipelineNode*, void (*)(RwResEntry*, void*, uint8, uint32)) {
    renderCbSet++;
}
void _rxPipelineDestroy(RxPipeline*) asm("_Z18_rxPipelineDestroyP10RxPipeline");
void _rxPipelineDestroy(RxPipeline*) { destroyCount++; }
int32 RpMatFXMaterialGetEffects(const RpMaterial*)
    asm("_Z25RpMatFXMaterialGetEffectsPK10RpMaterial");
int32 RpMatFXMaterialGetEffects(const RpMaterial*) { return effects; }
CustomEnvMapPipeMaterialData* DuplicateCustomEnvMapPipeMaterialData(
    CustomEnvMapPipeMaterialData** data)
    asm("_ZN24CCustomCarEnvMapPipeline37DuplicateCustomEnvMapPipeMaterialDataEPP28CustomEnvMapPipeMaterialData");
CustomEnvMapPipeMaterialData* DuplicateCustomEnvMapPipeMaterialData(
    CustomEnvMapPipeMaterialData** data) {
    return *data;
}
RpGeometry* RpGeometryForAllMaterials(
    RpGeometry* g, RpMaterial* (*)(RpMaterial*, void*), void*)
    asm("_Z25RpGeometryForAllMaterialsP10RpGeometryPFP10RpMaterialS2_PvES3_");
RpGeometry* RpGeometryForAllMaterials(
    RpGeometry* g, RpMaterial* (*)(RpMaterial*, void*), void*) {
    forAllMaterialsCount++;
    return g;
}
void SetPipelineID(RpAtomic*, uint32 id) asm("_Z13SetPipelineIDP8RpAtomicj");
void SetPipelineID(RpAtomic*, uint32 id) {
    pipelineIdSet++;
    lastPipelineId = id;
}
void emu_ArraysDelete(uint64) asm("_Z16emu_ArraysDeletey");
void emu_ArraysDelete(uint64) { arraysDeleteCount++; }
void _rxOpenGLAllInOneAtomicInstanceVertexArray(
    RxOpenGLMeshInstanceData*, const RpAtomic*, const RpGeometry*, int32,
    int32, int32, uint8*, RwRGBA*, RwRGBA*)
    asm("_Z42_rxOpenGLAllInOneAtomicInstanceVertexArrayP24RxOpenGLMeshInstanceDataPK8RpAtomicPK10RpGeometry14RpGeometryFlagiiPhP6RwRGBASA_");
void _rxOpenGLAllInOneAtomicInstanceVertexArray(
    RxOpenGLMeshInstanceData*, const RpAtomic*, const RpGeometry*, int32,
    int32, int32, uint8* buffer, RwRGBA*, RwRGBA*) {
    std::free(buffer);
}
void emu_ArraysReset() asm("_Z15emu_ArraysResetv");
void emu_ArraysReset() { arraysResetCount++; }
void emu_ArraysIndices(void*, uint32, uint32) asm("_Z17emu_ArraysIndicesPvjj");
void emu_ArraysIndices(void*, uint32, uint32) { arraysIndicesCount++; }
void emu_ArraysVertex(void*, uint32, uint32, uint32)
    asm("_Z16emu_ArraysVertexPvjjj");
void emu_ArraysVertex(void*, uint32, uint32, uint32) {
    arraysVertexCount++;
}
void emu_ArraysVertexAttrib(uint32 index, int32, uint32 type, uint8,
                            int32 offset)
    asm("_Z22emu_ArraysVertexAttribjijhi");
void emu_ArraysVertexAttrib(uint32 index, int32, uint32 type, uint8,
                            int32 offset) {
    attribIndex[attribCount] = index;
    attribType[attribCount] = type;
    attribOffset[attribCount] = offset;
    attribCount++;
}
void* emu_ArraysStore(uint8, uint8) asm("_Z15emu_ArraysStorehh");
void* emu_ArraysStore(uint8, uint8) { return arraysStoreResult; }
void emu_SetSecondVertexColor(uint8, float balance)
    asm("_Z24emu_SetSecondVertexColorhf");
void emu_SetSecondVertexColor(uint8, float balance) {
    secondColorCalls++;
    lastBalance = balance;
}
void emu_EnableAlphaModulate(float alpha) asm("_Z23emu_EnableAlphaModulatef");
void emu_EnableAlphaModulate(float alpha) {
    enableAlphaCount++;
    lastAlpha = alpha;
}
void emu_DisableAlphaModulate() asm("_Z24emu_DisableAlphaModulatev");
void emu_DisableAlphaModulate() { disableAlphaCount++; }
void _rwOpenGLSetRenderState(RwRenderState, void*)
    asm("_Z23_rwOpenGLSetRenderState13RwRenderStatePv");
void _rwOpenGLSetRenderState(RwRenderState, void*) {
    setRenderStateCount++;
}
void _rwOpenGLSetRenderStateNoExtras(RwRenderState, void*)
    asm("_Z31_rwOpenGLSetRenderStateNoExtras13RwRenderStatePv");
void _rwOpenGLSetRenderStateNoExtras(RwRenderState, void*) {
    setRenderStateCount++;
}
void _rwOpenGLLightsSetMaterialProperties(const RpMaterial*, uint32)
    asm("_Z36_rwOpenGLLightsSetMaterialPropertiesPK10RpMaterialj");
void _rwOpenGLLightsSetMaterialProperties(const RpMaterial*, uint32) {
    lightsCount++;
}
void emu_glDisable(uint32) asm("_Z13emu_glDisablej");
void emu_glDisable(uint32) { glDisableCount++; }
void emu_glColor4fv(const float*) asm("_Z14emu_glColor4fvPKf");
void emu_glColor4fv(const float*) { glColorCount++; }
void emu_SetEnvMap(void* rasterExt, float shininess, int32 refl)
    asm("_Z13emu_SetEnvMapPvfi");
void emu_SetEnvMap(void* rasterExt, float shininess, int32 refl) {
    setEnvMapCount++;
    lastEnvRasterExt = rasterExt;
    lastEnvShininess = shininess;
    lastEnvRefl = refl;
}
void emu_ResetEnvMap() asm("_Z15emu_ResetEnvMapv");
void emu_ResetEnvMap() { resetEnvMapCount++; }
void emu_glPopMatrix() asm("_Z15emu_glPopMatrixv");
void emu_glPopMatrix() { popCount++; }
void emu_glPushMatrix() asm("_Z16emu_glPushMatrixv");
void emu_glPushMatrix() { pushCount++; }
void emu_glMatrixMode(uint32 mode) asm("_Z16emu_glMatrixModej");
void emu_glMatrixMode(uint32 mode) {
    matrixModeCount++;
    lastMatrixMode = mode;
}
void emu_glLoadIdentity() asm("_Z18emu_glLoadIdentityv");
void emu_glLoadIdentity() { loadIdentityCount++; }
int32 RpGeometryRegisterPlugin(int32 size, uint32 id,
                               void* (*)(void*, int32, int32),
                               void* (*)(void*, int32, int32),
                               void* (*)(void*, const void*, int32, int32))
    asm("_Z24RpGeometryRegisterPluginijPFPvS_iiES1_PFS_S_PKviiE");
int32 RpGeometryRegisterPlugin(int32 size, uint32 id,
                               void* (*)(void*, int32, int32),
                               void* (*)(void*, int32, int32),
                               void* (*)(void*, const void*, int32, int32)) {
    lastPluginSize = size;
    lastPluginId = id;
    return registerPluginResult;
}
int32 RpGeometryRegisterPluginStream(
    uint32, RwStream* (*)(RwStream*, int32, void*, int32, int32),
    RwStream* (*)(RwStream*, int32, const void*, int32, int32),
    int32 (*)(const void*, int32, int32))
    asm("_Z30RpGeometryRegisterPluginStreamjPFP8RwStreamS0_iPviiEPFS0_S0_iPKviiEPFiS5_iiE");
int32 RpGeometryRegisterPluginStream(
    uint32, RwStream* (*)(RwStream*, int32, void*, int32, int32),
    RwStream* (*)(RwStream*, int32, const void*, int32, int32),
    int32 (*)(const void*, int32, int32)) {
    return registerStreamResult;
}
RwStream* RwStreamRead(RwStream* stream, void* buffer, uint32 length)
    asm("_Z12RwStreamReadP8RwStreamPvj");
RwStream* RwStreamRead(RwStream* stream, void* buffer, uint32 length) {
    std::memcpy(buffer, streamData + streamPos, length);
    streamPos += length;
    return stream;
}
RwStream* RwStreamWrite(RwStream* stream, const void* buffer, uint32 length)
    asm("_Z13RwStreamWriteP8RwStreamPKvj");
RwStream* RwStreamWrite(RwStream* stream, const void* buffer,
                        uint32 length) {
    std::memcpy(writeData + writeLen, buffer, length);
    writeLen += length;
    return stream;
}
RwMatrixTag* RwMatrixCreate() asm("_Z14RwMatrixCreatev");
RwMatrixTag* RwMatrixCreate() {
    return reinterpret_cast<RwMatrixTag*>(matrixBuf[matrixCreateCount++ % 2]);
}
void RwMatrixDestroy(RwMatrixTag*) asm("_Z15RwMatrixDestroyP11RwMatrixTag");
void RwMatrixDestroy(RwMatrixTag*) { matrixDestroyCount++; }
RwMatrixTag* RwFrameGetLTM(RwFrame*) asm("_Z13RwFrameGetLTMP7RwFrame");
RwMatrixTag* RwFrameGetLTM(RwFrame*) {
    return reinterpret_cast<RwMatrixTag*>(ltmBuf);
}
RwMatrixTag* RwMatrixMultiply(RwMatrixTag* out, const RwMatrixTag* a,
                              const RwMatrixTag* b)
    asm("_Z16RwMatrixMultiplyP11RwMatrixTagPKS_S2_");
RwMatrixTag* RwMatrixMultiply(RwMatrixTag* out, const RwMatrixTag* a,
                              const RwMatrixTag* b) {
    std::memcpy(multiplyA, a, 64);
    std::memcpy(multiplyB, b, 64);
    return out;
}
void _rwOpenGLApplyRwMatrix(RwMatrixTag*)
    asm("_Z22_rwOpenGLApplyRwMatrixP11RwMatrixTag");
void _rwOpenGLApplyRwMatrix(RwMatrixTag*) { applyMatrixCount++; }

using Pipeline = CCustomBuildingDNPipeline;

int main() {
    engineInner[0] = engineTable;
    engineTable[1] = reinterpret_cast<void*>(0x9999);
    for (int i = 0; i < 16; i++)
        ltmBuf[i] = 100.0f + i;

    // CreatePipe / DestroyPipe
    CHECK(Pipeline::CreatePipe() == 1);
    CHECK(Pipeline::ObjPipeline ==
          reinterpret_cast<RxPipeline*>(fakePipe));
    CHECK(At<uint32>(fakePipe, 0x40) == 0x53F20098);
    CHECK(At<uint32>(fakePipe, 0x44) == 0x53F20098);
    CHECK(instanceCbSet == 1 && renderCbSet == 1);
    Pipeline::DestroyPipe();
    CHECK(destroyCount == 1 && Pipeline::ObjPipeline == nullptr);
    Pipeline::DestroyPipe();
    CHECK(destroyCount == 1);
    pipeCreateOk = false;
    CHECK(Pipeline::CreatePipe() == 0);
    pipeCreateOk = true;
    addOk = false;
    CHECK(Pipeline::CreatePipe() == 0);
    CHECK(destroyCount == 2);
    addOk = true;
    CHECK(Pipeline::CreatePipe() == 1);

    // Material setup + Fx accessors. Env data at material+0x40.
    alignas(16) char material[0x80] = {};
    alignas(16) char envData[0x20] = {};
    alignas(16) char matFx[0x20] = {};
    alignas(16) char texture[0x80] = {};
    alignas(16) char raster[0x80] = {};
    At<void*>(material, 0x40) = envData;
    At<void*>(material, 0x48) = matFx;
    At<void*>(matFx, 0x8) = texture;
    At<void*>(texture, 0x0) = raster;
    At<void*>(raster, 0x10) = reinterpret_cast<void*>(0x7777);
    Pipeline::SetFxEnvScale(reinterpret_cast<RpMaterial*>(material), 1.5f,
                            -0.25f);
    CHECK(At<int8>(envData, 0) == 12);
    CHECK(At<int8>(envData, 1) == -2);
    CHECKF(Pipeline::GetFxEnvScaleX(
               reinterpret_cast<RpMaterial*>(material)),
           1.5f);
    CHECKF(Pipeline::GetFxEnvScaleY(
               reinterpret_cast<RpMaterial*>(material)),
           -0.25f);
    Pipeline::SetFxEnvTransScl(reinterpret_cast<RpMaterial*>(material),
                               0.5f, 2.0f);
    CHECKF(Pipeline::GetFxEnvTransSclX(
               reinterpret_cast<RpMaterial*>(material)),
           0.5f);
    CHECKF(Pipeline::GetFxEnvTransSclY(
               reinterpret_cast<RpMaterial*>(material)),
           2.0f);
    Pipeline::SetFxEnvShininess(reinterpret_cast<RpMaterial*>(material),
                                0.5f);
    CHECK(At<uint8>(envData, 4) == 127);
    CHECKF(Pipeline::GetFxEnvShininess(
               reinterpret_cast<RpMaterial*>(material)),
           127.0f / 255.0f);
    // MaterialSetup copies MatFX texture, sets flag bit0.
    At<void*>(envData, 0x8) = nullptr;
    CHECK(Pipeline::CustomPipeMaterialSetup(
              reinterpret_cast<RpMaterial*>(material), nullptr) ==
          reinterpret_cast<RpMaterial*>(material));
    CHECK(At<void*>(envData, 0x8) == texture);
    CHECK(At<uint16>(texture, 0x60) == 0x1102);
    CHECK(At<int32>(material, 0x1C) == 1);
    // Shininess 0 -> flag cleared.
    At<uint8>(envData, 4) = 0;
    Pipeline::CustomPipeMaterialSetup(
        reinterpret_cast<RpMaterial*>(material), nullptr);
    CHECK(At<int32>(material, 0x1C) == 0);
    At<uint8>(envData, 4) = 255;
    // SetFxEnvTexture explicit + null-copy quirk.
    alignas(16) char texture2[0x80] = {};
    Pipeline::SetFxEnvTexture(reinterpret_cast<RpMaterial*>(material),
                              reinterpret_cast<RwTexture*>(texture2));
    CHECK(Pipeline::GetFxEnvTexture(
              reinterpret_cast<RpMaterial*>(material)) ==
          reinterpret_cast<RwTexture*>(texture2));
    Pipeline::SetFxEnvTexture(reinterpret_cast<RpMaterial*>(material),
                              nullptr);
    CHECK(Pipeline::GetFxEnvTexture(
              reinterpret_cast<RpMaterial*>(material)) ==
          reinterpret_cast<RwTexture*>(texture));
    // No env data -> getters default.
    alignas(16) char bareMaterial[0x80] = {};
    CHECKF(Pipeline::GetFxEnvScaleX(
               reinterpret_cast<RpMaterial*>(bareMaterial)),
           0.0f);
    CHECK(Pipeline::GetFxEnvTexture(
              reinterpret_cast<RpMaterial*>(bareMaterial)) == nullptr);

    // Atomic setup / uses.
    alignas(16) char atomic[0xB0] = {};
    alignas(16) char geometry[0xA8] = {};
    At<void*>(atomic, 0x30) = geometry;
    CHECK(Pipeline::CustomPipeAtomicSetup(
              reinterpret_cast<RpAtomic*>(atomic)) ==
          reinterpret_cast<RpAtomic*>(atomic));
    CHECK(forAllMaterialsCount == 1);
    CHECK(lastPipelineId == 0x53F20098);
    CHECK(Pipeline::UsesThisPipeline(
              reinterpret_cast<RpAtomic*>(atomic)) == 1);
    At<void*>(atomic, 0xA0) = nullptr;
    CHECK(Pipeline::UsesThisPipeline(
              reinterpret_cast<RpAtomic*>(atomic)) == 0);

    // InstanceCB: flags 0x18 (normals+prelit), 2 tex sets.
    Pipeline::ms_extraVertColourPluginOffset = 0x90;
    alignas(16) char instance[0x60] = {};
    At<int32>(geometry, 0x10) = 0x18;
    At<int32>(geometry, 0x24) = 2;
    At<int32>(instance, 0xC) = 10;
    attribCount = 0;
    CHECK(Pipeline::CustomPipeInstanceCB(
              atomic,
              reinterpret_cast<RxOpenGLMeshInstanceData*>(instance), 0,
              0) == 1);
    // stride = 0x18 + (2 << 2) = 0x20; size = 0x20*10
    CHECK(At<int32>(instance, 0x8) == 0x20);
    CHECK(At<int32>(instance, 0x10) == 0x140);
    CHECK(At<void*>(instance, 0x18) == arraysStoreResult);
    CHECK(attribCount == 5);
    CHECK(attribIndex[0] == 0 && attribIndex[1] == 2 &&
          attribIndex[2] == 3 && attribIndex[3] == 6 &&
          attribIndex[4] == 1);
    CHECK(attribOffset[4] == 0x20);
    CHECK(attribType[4] == 0x1403);
    // No normals/prelit: stride base 0xC+8, compressed hack on.
    At<int32>(geometry, 0x10) = 0;
    At<int32>(geometry, 0x24) = 1;
    RwHackNoCompressedTexCoords = 1;
    attribCount = 0;
    Pipeline::CustomPipeInstanceCB(
        atomic, reinterpret_cast<RxOpenGLMeshInstanceData*>(instance), 0,
        0);
    CHECK(At<int32>(instance, 0x8) == 0x14 + 8);
    CHECK(attribCount == 2 && attribType[1] == 0x1406);
    RwHackNoCompressedTexCoords = 0;
    // Reinstance with no morph targets returns early.
    At<uint16>(geometry, 0x14) = 0;
    attribCount = 0;
    CHECK(Pipeline::CustomPipeInstanceCB(
              atomic,
              reinterpret_cast<RxOpenGLMeshInstanceData*>(instance), 0,
              1) == 1);
    CHECK(attribCount == 0);
    // Geometry flag byte path copies +0x88.
    At<uint8>(geometry, 0x13) = 1;
    At<void*>(geometry, 0x88) = reinterpret_cast<void*>(0x5555);
    Pipeline::CustomPipeInstanceCB(
        atomic, reinterpret_cast<RxOpenGLMeshInstanceData*>(instance), 0,
        0);
    CHECK(At<void*>(instance, 0x28) ==
          reinterpret_cast<void*>(0x5555));
    At<uint8>(geometry, 0x13) = 0;

    // RenderCB: one mesh, env map + texture, alpha modulate.
    alignas(16) char resEntry[0x34 + 0x58] = {};
    At<uint16>(resEntry, 0x32) = 1;
    char* mesh = resEntry + 0x34;
    At<void*>(mesh, 0x48) = material;
    At<int32>(mesh, 0x50) = 0;
    At<void*>(material, 0x0) = texture;
    At<uint8>(material, 0xB) = 128;
    At<int32>(material, 0x1C) = 1;
    At<void*>(envData, 0x8) = texture;
    At<uint8>(raster, 0x40) = 0;
    Pipeline::m_fDNBalanceParam = 0.25f;
    int popsBefore = popCount;
    Pipeline::CustomPipeRenderCB(
        reinterpret_cast<RwResEntry*>(resEntry), nullptr, 0, 0x84);
    CHECK(secondColorCalls == 2);
    CHECKF(lastBalance, 0.0f);
    CHECK(enableAlphaCount == 1);
    CHECKF(lastAlpha, 128.0f / 255.0f);
    CHECK(disableAlphaCount == 1);
    CHECK(drawCount == 1);
    CHECK(setEnvMapCount == 1);
    CHECK(lastEnvRasterExt == reinterpret_cast<void*>(0x7777));
    CHECKF(lastEnvShininess, 1.5f);
    CHECK(At<uint8>(texture, 0x61) == 0x11);
    CHECK(resetEnvMapCount == 1);
    CHECK(popCount == popsBefore + 1);
    CHECK(lastMatrixMode == 0x1700);
    // SetNormalMatrix captured: diag+translation scale, LTM trans.
    CHECKF(multiplyB[0], 1.5f);
    CHECKF(multiplyB[5], -0.25f);
    CHECKF(multiplyB[10], 1.0f);
    CHECKF(multiplyB[12], 1.5f);
    CHECKF(multiplyB[13], -0.25f);
    CHECKF(multiplyA[12], 0.0f);
    CHECKF(multiplyA[14], 0.0f);
    // Alpha 0 mesh skipped entirely.
    At<uint8>(material, 0xB) = 0;
    At<int32>(mesh, 0x50) = 1;
    Pipeline::CustomPipeRenderCB(
        reinterpret_cast<RwResEntry*>(resEntry), nullptr, 0, 0x84);
    CHECK(drawCount == 1);
    At<uint8>(material, 0xB) = 255;
    At<int32>(mesh, 0x50) = 0;

    // Plugin attach.
    registerPluginResult = 0x90;
    registerStreamResult = 0;
    CHECK(Pipeline::ExtraVertColourPluginAttach() == 1);
    CHECK(lastPluginSize == 0x18 && lastPluginId == 0x253F2F9);
    CHECK(Pipeline::ms_extraVertColourPluginOffset == 0x90);
    registerStreamResult = -1;
    CHECK(Pipeline::ExtraVertColourPluginAttach() == 0);
    CHECK(Pipeline::ms_extraVertColourPluginOffset == -1);
    registerStreamResult = 0;
    registerPluginResult = -1;
    CHECK(Pipeline::ExtraVertColourPluginAttach() == 0);
    Pipeline::ms_extraVertColourPluginOffset = 0x90;

    // Constructor quirk: offset 0 does not zero.
    alignas(16) char geom2[0xC0];
    std::memset(geom2, 0xAB, sizeof(geom2));
    Pipeline::ms_extraVertColourPluginOffset = 0;
    Pipeline::pluginExtraVertColourConstructorCB(geom2, 0, 0x18);
    CHECK(At<uint8>(geom2, 0) == 0xAB);
    Pipeline::ms_extraVertColourPluginOffset = 0x90;
    Pipeline::pluginExtraVertColourConstructorCB(geom2, 0x90, 0x18);
    CHECK(At<void*>(geom2, 0x90) == nullptr);
    CHECK(At<void*>(geom2, 0x98) == nullptr);
    CHECKF(At<float>(geom2, 0xA0), 0.0f);

    // Stream read with colours + prelit copy.
    At<int32>(geom2, 0x1C) = 3;
    At<int32>(geom2, 0x10) = 0;
    uint32 prelit[3] = {1, 2, 3};
    At<void*>(geom2, 0x40) = prelit;
    uint32 has = 1;
    uint32 day[3] = {10, 20, 30};
    std::memcpy(streamData, &has, 4);
    std::memcpy(streamData + 4, day, 12);
    streamPos = 0;
    streamLen = 16;
    mallocCount = 0;
    CHECK(Pipeline::pluginExtraVertColourStreamReadCB(
              reinterpret_cast<RwStream*>(streamData), 16, geom2, 0x90,
              0x18) == reinterpret_cast<RwStream*>(streamData));
    CHECK(mallocCount == 2);
    CHECK(At<int32>(geom2, 0x10) == 0x200);
    CHECKF(At<float>(geom2, 0xA0), 1.0f);
    uint32* dayPtr = At<uint32*>(geom2, 0x90);
    uint32* nightPtr = At<uint32*>(geom2, 0x98);
    CHECK(dayPtr[0] == 10 && dayPtr[2] == 30);
    CHECK(nightPtr[0] == 1 && nightPtr[2] == 3);
    CHECK(Pipeline::GetExtraVertColourPtr(
              reinterpret_cast<RpGeometry*>(geom2)) ==
          reinterpret_cast<uint8*>(dayPtr));
    CHECK(GetExtraColorPtr(reinterpret_cast<RpGeometry*>(geom2)) ==
          reinterpret_cast<uint8*>(dayPtr));
    CHECK(Pipeline::pluginExtraVertColourStreamGetSizeCB(geom2, 0x90,
                                                         0x18) == 16);
    CHECK(Pipeline::pluginExtraVertColourStreamGetSizeCB(nullptr, 0x90,
                                                         0x18) == 0);
    // Stream write quirk: 8-byte header = first colours.
    writeLen = 0;
    Pipeline::pluginExtraVertColourStreamWriteCB(
        reinterpret_cast<RwStream*>(writeData), 0, geom2, 0x90, 0x18);
    CHECK(writeLen == 8 + 12);
    CHECK(std::memcmp(writeData, day, 8) == 0);
    CHECK(std::memcmp(writeData + 8, day, 12) == 0);
    // Stream read skip path.
    has = 0;
    std::memset(streamData, 0, 64);
    std::memcpy(streamData, &has, 4);
    streamPos = 0;
    Pipeline::pluginExtraVertColourStreamReadCB(
        reinterpret_cast<RwStream*>(streamData), 16, geom2, 0x90, 0x18);
    CHECK(streamPos == 16);
    // SwapColors.
    alignas(16) char atomic2[0xB0] = {};
    At<void*>(atomic2, 0x30) = geom2;
    SwapColors(reinterpret_cast<RpAtomic*>(atomic2));
    CHECK(dayPtr[0] == 1 && prelit[0] == 10);
    // Destructor frees both.
    freeCount = 0;
    Pipeline::pluginExtraVertColourDestructorCB(geom2, 0x90, 0x18);
    CHECK(freeCount == 2);
    CHECK(At<void*>(geom2, 0x90) == nullptr);
    CHECK(At<void*>(geom2, 0x98) == nullptr);

    // SetEnvMapTexture / ResetEnvMap / SetReflMap.
    int envBefore = setEnvMapCount;
    SetEnvMapTexture(reinterpret_cast<RwTexture*>(texture), 0.5f, 2.0f,
                     3.0f, RwV2d{0.25f, 0.75f});
    CHECK(setEnvMapCount == envBefore + 1);
    CHECKF(lastEnvShininess, 0.75f);
    CHECK(lastEnvRefl == 0);
    CHECKF(multiplyB[0], 2.0f);
    CHECKF(multiplyA[12], 0.25f);
    CHECKF(multiplyA[13], 0.75f);
    int resetBefore = resetEnvMapCount;
    popsBefore = popCount;
    ResetEnvMap();
    CHECK(resetEnvMapCount == resetBefore + 1);
    CHECK(popCount == popsBefore + 1);
    // SetReflMap with buffer: rasterExt at refl+0x10, +0x20 ptr.
    alignas(16) char refl[0x40] = {};
    alignas(16) char reflExt[0x10] = {};
    At<void*>(refl, 0x10 + 0x20) = reflExt;
    At<void*>(reflExt, 0x0) = reinterpret_cast<void*>(0x4242);
    stub_reflBuffer = refl;
    SetReflMap(0.3f);
    CHECK(lastEnvRasterExt == reinterpret_cast<void*>(0x4242));
    CHECK(lastEnvRefl == 1);
    CHECKF(lastEnvShininess, 0.3f);
    // doPop now true: ResetEnvMap does not pop.
    popsBefore = popCount;
    ResetEnvMap();
    CHECK(popCount == popsBefore);
    stub_reflBuffer = nullptr;

    if (failures == 0)
        std::printf("all tests passed\n");
    return failures != 0;
}
