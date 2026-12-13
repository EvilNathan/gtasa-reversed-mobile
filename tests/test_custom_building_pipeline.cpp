// Host tests for CCustomBuildingPipeline (reversed, NOT verified).
#undef NDEBUG
#include "../source/game/Renderer/CustomBuildingPipeline.h"

#include <cassert>
#include <cmath>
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
#define CHECKF(a, b) CHECK(std::fabs((a) - (b)) < 1e-6f)

template <typename T>
static T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + off);
}

// ---- weak stubs for already-reversed symbols (front) ----
// CCustomCarEnvMapPipeline's plugin offset / duplicate; the
// strong definitions there win when linked together. The
// duplicate stub returns the slot as-is (no pool copy).
struct EnvData {
    int8 scaleX, scaleY, transSclX, transSclY;
    uint8 shininess;
    uint8 pad5[3];
    RwTexture* texture;
};
__attribute__((weak)) int32 stub_envOffset asm(
    "_ZN24CCustomCarEnvMapPipeline21ms_envMapPluginOffsetE") = 0x40;
__attribute__((weak)) EnvData* stub_Duplicate(EnvData** data) asm(
    "_ZN24CCustomCarEnvMapPipeline37DuplicateCustomEnvMapPipeMaterialDataEPP28CustomEnvMapPipeMaterialData");
__attribute__((weak)) EnvData* stub_Duplicate(EnvData** data) {
    return *data;
}

// ---- stub state ----
static char fakePipe[0x80], fakeNodeDef[0x40], fakeNode[0x40];
static bool pipeCreateOk = true, lockOk = true, addOk = true,
            unlockOk = true, nodeOk = true;
static int destroyCount, renderCbSet, pipelineIdSet;
static uint32 lastPipelineId;
static int32 effects = 2;
static int forAllMaterialsCount, drawCount;
static int enableAlphaCount, disableAlphaCount, setRenderStateCount,
    setRenderStateNoExtrasCount, lightsCount, glDisableCount, glColorCount;
static float lastAlpha;
static int32 lastState;
static void* lastStateValue;

int32 MatFXMaterialDataOffset = 0x48;
int32 _rwOpenGLLightingEnabled = 1;
int32 _rwOpenGLColorMaterialEnabled = 0;
float _rwOpenGLOpaqueBlack[4] = {0, 0, 0, 1};

struct RxNodeDefinition;
struct RxPipelineNode;
enum RwRenderState : int32;
struct RxOpenGLMeshInstanceData {
    void DrawStored();
};
void RxOpenGLMeshInstanceData::DrawStored() { drawCount++; }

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
RxPipelineNode* RxPipelineFindNodeByName(RxPipeline*, const char*,
                                         RxPipelineNode*, int32*) {
    return nodeOk ? reinterpret_cast<RxPipelineNode*>(fakeNode) : nullptr;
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
RpGeometry* RpGeometryForAllMaterials(
    RpGeometry*, RpMaterial* (*)(RpMaterial*, void*), void*)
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
void emu_EnableAlphaModulate(float a) asm("_Z23emu_EnableAlphaModulatef");
void emu_EnableAlphaModulate(float a) {
    enableAlphaCount++;
    lastAlpha = a;
}
void emu_DisableAlphaModulate() asm("_Z24emu_DisableAlphaModulatev");
void emu_DisableAlphaModulate() { disableAlphaCount++; }
void _rwOpenGLSetRenderState(RwRenderState s, void* v)
    asm("_Z23_rwOpenGLSetRenderState13RwRenderStatePv");
void _rwOpenGLSetRenderState(RwRenderState s, void* v) {
    setRenderStateCount++;
    lastState = s;
    lastStateValue = v;
}
void _rwOpenGLSetRenderStateNoExtras(RwRenderState, void*)
    asm("_Z31_rwOpenGLSetRenderStateNoExtras13RwRenderStatePv");
void _rwOpenGLSetRenderStateNoExtras(RwRenderState, void*) {
    setRenderStateNoExtrasCount++;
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

// ---- fixtures ----
static char materialBuf[0x100], matFxBuf[0x40], textureBuf[0x80],
    texture2Buf[0x80], rasterBuf[0x80], atomicBuf[0xC0];
static EnvData env;
static RpMaterial* material() {
    return reinterpret_cast<RpMaterial*>(materialBuf);
}
static void resetMaterial() {
    std::memset(materialBuf, 0, sizeof(materialBuf));
    std::memset(matFxBuf, 0, sizeof(matFxBuf));
    std::memset(textureBuf, 0, sizeof(textureBuf));
    std::memset(texture2Buf, 0, sizeof(texture2Buf));
    std::memset(rasterBuf, 0, sizeof(rasterBuf));
    std::memset(&env, 0, sizeof(env));
    At<EnvData*>(materialBuf, 0x40) = &env;
    At<void*>(materialBuf, 0x48) = matFxBuf;
    At<uint8>(materialBuf, 0xB) = 0xFF;
    effects = 2;
}

int main() {
    CCustomBuildingPipeline pipe;
    (void)pipe;

    // CreatePipe success + ids + render CB only.
    std::memset(fakePipe, 0, sizeof(fakePipe));
    CHECK(CCustomBuildingPipeline::CreatePipe() == 1);
    CHECK(CCustomBuildingPipeline::ObjPipeline ==
          reinterpret_cast<RxPipeline*>(fakePipe));
    CHECK(At<uint32>(fakePipe, 0x40) == 0x53F2009C);
    CHECK(At<uint32>(fakePipe, 0x44) == 0x53F2009C);
    CHECK(renderCbSet == 1);

    // Failure paths destroy the pipe.
    lockOk = false;
    CHECK(CCustomBuildingPipeline::CreateCustomObjPipe() == nullptr);
    lockOk = true;
    addOk = false;
    CHECK(CCustomBuildingPipeline::CreateCustomObjPipe() == nullptr);
    addOk = true;
    unlockOk = false;
    CHECK(CCustomBuildingPipeline::CreateCustomObjPipe() == nullptr);
    unlockOk = true;
    nodeOk = false;
    CHECK(CCustomBuildingPipeline::CreateCustomObjPipe() == nullptr);
    nodeOk = true;
    CHECK(destroyCount == 4);
    pipeCreateOk = false;
    CHECK(CCustomBuildingPipeline::CreatePipe() == 0);
    CHECK(CCustomBuildingPipeline::ObjPipeline == nullptr);
    pipeCreateOk = true;
    CHECK(CCustomBuildingPipeline::CreatePipe() == 1);

    // DestroyPipe.
    CCustomBuildingPipeline::DestroyPipe();
    CHECK(CCustomBuildingPipeline::ObjPipeline == nullptr);
    CHECK(destroyCount == 5);
    CCustomBuildingPipeline::DestroyPipe();
    CHECK(destroyCount == 5);
    CHECK(CCustomBuildingPipeline::CreatePipe() == 1);

    // MaterialSetup: effects==2 copies MatFX texture, sets
    // filter word and has-env flag when shininess > 0.
    resetMaterial();
    At<RwTexture*>(matFxBuf, 0x8) =
        reinterpret_cast<RwTexture*>(textureBuf);
    env.shininess = 128;
    At<int32>(materialBuf, 0x1C) = 0xFF;
    CHECK(CCustomBuildingPipeline::CustomPipeMaterialSetup(material(),
                                                           nullptr) ==
          material());
    CHECK(env.texture == reinterpret_cast<RwTexture*>(textureBuf));
    CHECK(At<uint16>(textureBuf, 0x60) == 0x1102);
    CHECK(At<int32>(materialBuf, 0x1C) == 1);

    // Shininess 0 -> flag clear; effects!=2 -> no copy.
    resetMaterial();
    At<RwTexture*>(matFxBuf, 0x8) =
        reinterpret_cast<RwTexture*>(textureBuf);
    CCustomBuildingPipeline::CustomPipeMaterialSetup(material(), nullptr);
    CHECK(At<int32>(materialBuf, 0x1C) == 0);
    resetMaterial();
    effects = 1;
    env.shininess = 255;
    At<RwTexture*>(matFxBuf, 0x8) =
        reinterpret_cast<RwTexture*>(textureBuf);
    CCustomBuildingPipeline::CustomPipeMaterialSetup(material(), nullptr);
    CHECK(env.texture == nullptr);
    CHECK(At<int32>(materialBuf, 0x1C) == 0);

    // SetFxEnvTexture + null-texture MatFX quirk.
    resetMaterial();
    CCustomBuildingPipeline::SetFxEnvTexture(
        material(), reinterpret_cast<RwTexture*>(texture2Buf));
    CHECK(env.texture == reinterpret_cast<RwTexture*>(texture2Buf));
    CHECK(At<uint16>(texture2Buf, 0x60) == 0x1102);
    At<RwTexture*>(matFxBuf, 0x8) =
        reinterpret_cast<RwTexture*>(textureBuf);
    CCustomBuildingPipeline::SetFxEnvTexture(material(), nullptr);
    CHECK(env.texture == reinterpret_cast<RwTexture*>(textureBuf));
    CHECK(CCustomBuildingPipeline::GetFxEnvTexture(material()) ==
          reinterpret_cast<RwTexture*>(textureBuf));

    // Setters/getters fixed point, truncation toward zero.
    CCustomBuildingPipeline::SetFxEnvScale(material(), 1.5f, -0.3f);
    CHECK(env.scaleX == 12);
    CHECK(env.scaleY == -2);
    CHECKF(CCustomBuildingPipeline::GetFxEnvScaleX(material()), 1.5f);
    CHECKF(CCustomBuildingPipeline::GetFxEnvScaleY(material()), -0.25f);
    CCustomBuildingPipeline::SetFxEnvTransScl(material(), 0.25f, 2.0f);
    CHECK(env.transSclX == 2);
    CHECK(env.transSclY == 16);
    CHECKF(CCustomBuildingPipeline::GetFxEnvTransSclX(material()), 0.25f);
    CHECKF(CCustomBuildingPipeline::GetFxEnvTransSclY(material()), 2.0f);
    CCustomBuildingPipeline::SetFxEnvShininess(material(), 0.5f);
    CHECK(env.shininess == 127);
    CHECKF(CCustomBuildingPipeline::GetFxEnvShininess(material()),
           127.0f / 255.0f);

    // Null env data: getters 0/null, setters no-op.
    At<EnvData*>(materialBuf, 0x40) = nullptr;
    CHECKF(CCustomBuildingPipeline::GetFxEnvScaleX(material()), 0.0f);
    CHECKF(CCustomBuildingPipeline::GetFxEnvShininess(material()), 0.0f);
    CHECK(CCustomBuildingPipeline::GetFxEnvTexture(material()) == nullptr);
    CCustomBuildingPipeline::SetFxEnvScale(material(), 1.0f, 1.0f);
    CCustomBuildingPipeline::SetFxEnvTexture(
        material(), reinterpret_cast<RwTexture*>(textureBuf));

    // AtomicSetup.
    std::memset(atomicBuf, 0, sizeof(atomicBuf));
    CHECK(CCustomBuildingPipeline::CustomPipeAtomicSetup(
              reinterpret_cast<RpAtomic*>(atomicBuf)) ==
          reinterpret_cast<RpAtomic*>(atomicBuf));
    CHECK(forAllMaterialsCount == 1);
    CHECK(At<RxPipeline*>(atomicBuf, 0xA0) ==
          CCustomBuildingPipeline::ObjPipeline);
    CHECK(pipelineIdSet == 1);
    CHECK(lastPipelineId == 0x53F2009C);

    // RenderCB: count 0 is a no-op.
    static char resBuf[0x34 + 0x58 * 3];
    std::memset(resBuf, 0, sizeof(resBuf));
    CCustomBuildingPipeline::CustomPipeRenderCB(
        reinterpret_cast<RwResEntry*>(resBuf), nullptr, 0, 0x84);
    CHECK(drawCount == 0);

    // Two meshes: opaque textured, then alpha==0 skipped.
    resetMaterial();
    At<RwTexture*>(materialBuf, 0x0) =
        reinterpret_cast<RwTexture*>(textureBuf);
    At<void*>(textureBuf, 0x0) = rasterBuf;
    At<uint8>(textureBuf, 0x60) = 0x11;
    At<uint16>(resBuf, 0x32) = 2;
    At<RpMaterial*>(resBuf, 0x34 + 0x48) = material();
    static char material2Buf[0x100];
    std::memset(material2Buf, 0, sizeof(material2Buf));
    At<uint8>(material2Buf, 0xB) = 0;
    At<int32>(resBuf, 0x34 + 0x58 + 0x50) = 1;
    At<RpMaterial*>(resBuf, 0x34 + 0x58 + 0x48) =
        reinterpret_cast<RpMaterial*>(material2Buf);
    _rwOpenGLLightingEnabled = 1;
    CCustomBuildingPipeline::CustomPipeRenderCB(
        reinterpret_cast<RwResEntry*>(resBuf), nullptr, 0, 0x84);
    CHECK(drawCount == 1);
    CHECK(lightsCount == 1);
    CHECK(enableAlphaCount == 0);
    CHECK(setRenderStateNoExtrasCount == 1);
    CHECK(lastState == 9);
    CHECK(lastStateValue == reinterpret_cast<void*>(0x11));

    // Alpha mesh, lighting off + colour material on, raster
    // flag set: skipped after alpha enable/disable, glDisable
    // + opaque black, no draw.
    At<uint8>(materialBuf, 0xB) = 128;
    At<uint8>(rasterBuf, 0x40) = 1;
    At<uint16>(resBuf, 0x32) = 1;
    _rwOpenGLLightingEnabled = 0;
    _rwOpenGLColorMaterialEnabled = 1;
    CCustomBuildingPipeline::CustomPipeRenderCB(
        reinterpret_cast<RwResEntry*>(resBuf), nullptr, 0, 0x84);
    CHECK(drawCount == 1);
    CHECK(enableAlphaCount == 1);
    CHECKF(lastAlpha, 128.0f / 255.0f);
    CHECK(disableAlphaCount == 1);
    CHECK(glDisableCount == 1);
    CHECK(_rwOpenGLColorMaterialEnabled == 0);
    CHECK(glColorCount == 1);

    // No texture flags: render state 1 = null, drawn, alpha
    // disabled after draw.
    At<uint8>(rasterBuf, 0x40) = 0;
    At<uint16>(resBuf, 0x32) = 1;
    CCustomBuildingPipeline::CustomPipeRenderCB(
        reinterpret_cast<RwResEntry*>(resBuf), nullptr, 0, 0x8);
    CHECK(drawCount == 2);
    CHECK(lastState == 1);
    CHECK(lastStateValue == nullptr);
    CHECK(disableAlphaCount == 2);
    CHECK(glColorCount == 1); // flags&8 suppresses opaque black

    assert(failures == 0);
    std::printf("test_custom_building_pipeline: %s\n",
                failures ? "FAIL" : "OK");
    return failures != 0;
}

