// Host tests for CCustomCarEnvMapPipeline (reversed, NOT verified).
#include "../source/game/Renderer/CustomCarEnvMapPipeline.h"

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

using Pipe = CCustomCarEnvMapPipeline;

// ---- stub state ----
static char fakePipe[0x80], fakeNodeDef[0x40], fakeNode[0x40];
static bool pipeCreateOk = true, lockOk = true, addOk = true,
            unlockOk = true;
static int destroyCount, instanceCbSet, renderCbSet, pipelineIdSet;
static uint32 lastPipelineId;
static int32 effects = 0;
static int forAllMaterialsCount, arraysDeleteCount, arraysResetCount,
    arraysIndicesCount, arraysVertexCount, attribCount, drawCount;
static uint32 attribIndex[8], attribType[8];
static int32 attribOffset[8];
static void* arraysStoreResult = reinterpret_cast<void*>(0x1234);
static int enableAlphaCount, disableAlphaCount, setRenderStateCount,
    lightsCount, glDisableCount, glColorCount;
static float lastAlpha;
static int32 registerResult = 0, registerStreamResult = 0;
// RegisterPlugin is called repeatedly below (5x: 3 plugin ids +
// 2 stream ids each), so these logs must hold every call;
// [8] overflowed into pluginIdCount and segfaulted.
static uint32 pluginIds[64];
static int pluginIdCount, streamIdCount;
static uint32 streamIds[64];
static unsigned char streamData[256];
static std::size_t streamPos;
static unsigned char writeData[256];
static std::size_t writeLen;
static int textureDestroyCount, textureReadCount, getDatabaseCount,
    registerDatabaseCount;
static char lastTextureName[64], lastDatabaseName[64];
static void* textureReadResult;
static int32 atomicId = 0;
static int setEnvMapTextureCount, resetEnvMapCount, setReflMapCount;
static float lastEnvShininess, lastEnvScaleX, lastEnvScaleY, lastRefl;
static RwV2d lastTrans;
static float ltmBuf[16];

// ---- external stubs (strong unless already reversed) ----
int32 MatFXMaterialDataOffset = 0x58;
uint8 RwHackNoCompressedTexCoords = 0;
int32 _rwOpenGLLightingEnabled = 1;
int32 _rwOpenGLColorMaterialEnabled = 0;
float _rwOpenGLOpaqueBlack[4] = {0, 0, 0, 1};
static char directBuf[16];
void* pDirect = directBuf;
char stub_shadowMan[0x200] asm("g_realTimeShadowMan");
char stub_settings[0x200] asm("_ZN14MobileSettings8settingsE");
int32 stub_typeOfMirror asm("_ZN8CMirrors12TypeOfMirrorE") = 0;
float carLodLerp = 0.0f;

struct RxNodeDefinition;
struct RxPipelineNode;
struct RwFrame;
struct RwMatrixTag;
struct RwRGBA;
enum RwRenderState : int32;
struct RxOpenGLMeshInstanceData {
    void DrawStored();
};
void RxOpenGLMeshInstanceData::DrawStored() { drawCount++; }

class CVisibilityPlugins {
public:
    static int32 GetAtomicId(RpAtomic*);
};
// Already reversed in VisibilityPlugins.cpp: weak stub.
__attribute__((weak)) int32 CVisibilityPlugins::GetAtomicId(RpAtomic*) {
    return atomicId;
}
class TextureDatabaseRuntime {
public:
    static TextureDatabaseRuntime* GetDatabase(const char*);
    static void Register(TextureDatabaseRuntime*);
};
// Already reversed in TextureDatabaseRuntime.cpp: weak stubs.
__attribute__((weak)) TextureDatabaseRuntime*
TextureDatabaseRuntime::GetDatabase(const char* name) {
    getDatabaseCount++;
    std::strncpy(lastDatabaseName, name, sizeof(lastDatabaseName) - 1);
    return reinterpret_cast<TextureDatabaseRuntime*>(0x777);
}
__attribute__((weak)) void TextureDatabaseRuntime::Register(
    TextureDatabaseRuntime*) {
    registerDatabaseCount++;
}
// Already reversed in CustomBuildingDNPipeline.cpp: weak stubs.
__attribute__((weak)) void SetEnvMapTexture(RwTexture*, float shininess,
                                             float scaleX, float scaleY,
                                             RwV2d trans)
    asm("_Z16SetEnvMapTextureP9RwTexturefff5RwV2d");
__attribute__((weak)) void SetEnvMapTexture(RwTexture*, float shininess,
                                             float scaleX, float scaleY,
                                             RwV2d trans) {
    setEnvMapTextureCount++;
    lastEnvShininess = shininess;
    lastEnvScaleX = scaleX;
    lastEnvScaleY = scaleY;
    lastTrans = trans;
}
__attribute__((weak)) void ResetEnvMap() asm("_Z11ResetEnvMapv");
__attribute__((weak)) void ResetEnvMap() { resetEnvMapCount++; }
__attribute__((weak)) void SetReflMap(float shininess)
    asm("_Z10SetReflMapf");
__attribute__((weak)) void SetReflMap(float shininess) {
    setReflMapCount++;
    lastRefl = shininess;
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
    return unlockOk && p ? p : nullptr;
}
RxPipelineNode* RxPipelineFindNodeByName(RxPipeline*, const char* name,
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
    RxPipelineNode*,
    RwBool (*)(void*, RxOpenGLMeshInstanceData*, int32, int32)) {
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
int32 RpMaterialRegisterPlugin(int32, uint32 id,
                               void* (*)(void*, int32, int32),
                               void* (*)(void*, int32, int32),
                               void* (*)(void*, const void*, int32, int32))
    asm("_Z24RpMaterialRegisterPluginijPFPvS_iiES1_PFS_S_PKviiE");
int32 RpMaterialRegisterPlugin(int32, uint32 id,
                               void* (*)(void*, int32, int32),
                               void* (*)(void*, int32, int32),
                               void* (*)(void*, const void*, int32, int32)) {
    pluginIds[pluginIdCount++] = id;
    if (registerResult < 0)
        return registerResult;
    return id == 0x253F2FC ? 0x40 : 0x48; // env / specular slot
}
int32 RpMaterialRegisterPluginStream(
    uint32 id, RwStream* (*)(RwStream*, int32, void*, int32, int32),
    RwStream* (*)(RwStream*, int32, const void*, int32, int32),
    int32 (*)(const void*, int32, int32))
    asm("_Z30RpMaterialRegisterPluginStreamjPFP8RwStreamS0_iPviiEPFS0_S0_iPKviiEPFiS5_iiE");
int32 RpMaterialRegisterPluginStream(
    uint32 id, RwStream* (*)(RwStream*, int32, void*, int32, int32),
    RwStream* (*)(RwStream*, int32, const void*, int32, int32),
    int32 (*)(const void*, int32, int32)) {
    streamIds[streamIdCount++] = id;
    return registerStreamResult;
}
int32 RpAtomicRegisterPlugin(int32, uint32 id,
                             void* (*)(void*, int32, int32),
                             void* (*)(void*, int32, int32),
                             void* (*)(void*, const void*, int32, int32))
    asm("_Z22RpAtomicRegisterPluginijPFPvS_iiES1_PFS_S_PKviiE");
int32 RpAtomicRegisterPlugin(int32, uint32 id,
                             void* (*)(void*, int32, int32),
                             void* (*)(void*, int32, int32),
                             void* (*)(void*, const void*, int32, int32)) {
    pluginIds[pluginIdCount++] = id;
    return registerResult < 0 ? registerResult : 0x50;
}
RwStream* RwStreamRead(RwStream* stream, void* buffer, uint32 length)
    asm("_Z12RwStreamReadP8RwStreamPvj");
RwStream* RwStreamRead(RwStream* stream, void* buffer, uint32 length) {
    std::memcpy(buffer, streamData + streamPos, length);
    streamPos += length;
    return stream;
}
RwStream* RwStreamWrite(RwStream* stream, const void* buffer,
                        uint32 length)
    asm("_Z13RwStreamWriteP8RwStreamPKvj");
RwStream* RwStreamWrite(RwStream* stream, const void* buffer,
                        uint32 length) {
    std::memcpy(writeData + writeLen, buffer, length);
    writeLen += length;
    return stream;
}
RwTexture* RwTextureRead(const char* name, const char*)
    asm("_Z13RwTextureReadPKcS0_");
RwTexture* RwTextureRead(const char* name, const char*) {
    textureReadCount++;
    std::strncpy(lastTextureName, name, sizeof(lastTextureName) - 1);
    return static_cast<RwTexture*>(textureReadResult);
}
RwTexture* RwTextureDestroy(RwTexture* texture)
    asm("_Z16RwTextureDestroyP9RwTexture");
RwTexture* RwTextureDestroy(RwTexture* texture) {
    textureDestroyCount++;
    return texture;
}
RwMatrixTag* RwFrameGetLTM(RwFrame*) asm("_Z13RwFrameGetLTMP7RwFrame");
RwMatrixTag* RwFrameGetLTM(RwFrame*) {
    return reinterpret_cast<RwMatrixTag*>(ltmBuf);
}

// ---- fixtures ----
static char materialBuf[0x100], atomicBuf[0x100], geometryBuf[0x100];
static char textureBuf[0x100], texture2Buf[0x100], matFxBuf[0x40];
static RpMaterial* Material() {
    return reinterpret_cast<RpMaterial*>(materialBuf);
}
static RwTexture* Texture() {
    return reinterpret_cast<RwTexture*>(textureBuf);
}
static CustomEnvMapPipeMaterialData*& EnvSlot() {
    return At<CustomEnvMapPipeMaterialData*>(materialBuf, 0x40);
}
static CustomSpecMapPipeMaterialData*& SpecSlot() {
    return At<CustomSpecMapPipeMaterialData*>(materialBuf, 0x48);
}
static void ResetMaterial() {
    std::memset(materialBuf, 0, sizeof(materialBuf));
    std::memset(textureBuf, 0, sizeof(textureBuf));
    std::memset(texture2Buf, 0, sizeof(texture2Buf));
    std::memset(matFxBuf, 0, sizeof(matFxBuf));
    At<void*>(materialBuf, 0x58) = matFxBuf;
    EnvSlot() = &Pipe::fakeEnvMapPipeMatData;
    SpecSlot() = nullptr;
}

int main() {
    // RegisterPlugin: ids, offsets, fake defaults.
    CHECK(Pipe::RegisterPlugin() == 1);
    CHECK(pluginIdCount == 3 && pluginIds[0] == 0x253F2FC &&
          pluginIds[1] == 0x253F2F4 && pluginIds[2] == 0x253F2F6);
    CHECK(streamIdCount == 2 && streamIds[0] == 0x253F2FC &&
          streamIds[1] == 0x253F2F6);
    CHECK(Pipe::ms_envMapPluginOffset == 0x40);
    CHECK(Pipe::ms_envMapAtmPluginOffset == 0x50);
    CHECK(Pipe::ms_specularMapPluginOffset == 0x48);
    CHECK(Pipe::fakeEnvMapPipeMatData.cfEnvScaleX == 8);
    CHECK(Pipe::fakeEnvMapPipeMatData.cfShininess == 0xFF);
    CHECK(Pipe::fakeEnvMapPipeMatData.pEnvTexture == nullptr);
    // Stream failure resets only that offset.
    registerStreamResult = -1;
    CHECK(Pipe::RegisterPlugin() == 0);
    CHECK(Pipe::ms_envMapPluginOffset == -1);
    registerStreamResult = 0;
    CHECK(Pipe::RegisterPlugin() == 1);
    registerResult = -1;
    CHECK(Pipe::RegisterPlugin() == 0);
    registerResult = 0;
    CHECK(Pipe::RegisterPlugin() == 1);

    // CreatePipe / DestroyPipe.
    CHECK(Pipe::CreatePipe() == 1);
    CHECK(Pipe::ObjPipeline ==
          reinterpret_cast<RxPipeline*>(fakePipe));
    CHECK(At<uint32>(fakePipe, 0x40) == 0x53F2009A);
    CHECK(At<uint32>(fakePipe, 0x44) == 0x53F2009A);
    CHECK(instanceCbSet == 1 && renderCbSet == 1);
    CHECK(Pipe::m_gEnvMapPipeMatDataPool->m_nSize == 4096);
    CHECK(Pipe::m_gEnvMapPipeAtmDataPool->m_nSize == 1024);
    CHECK(Pipe::m_gSpecMapPipeMatDataPool->m_nSize == 4096);
    CHECK(Pipe::m_gEnvMapPipeMatDataPool->m_nFreeIndex == -1);
    CHECK(Pipe::m_gEnvMapPipeMatDataPool->m_aFlags[0] == 0x80);
    CHECK(Pipe::m_gEnvMapPipeMatDataPool->m_aFlags[2] == 0x80);
    Pipe::DestroyPipe();
    CHECK(Pipe::ObjPipeline == nullptr);
    CHECK(Pipe::m_gEnvMapPipeMatDataPool == nullptr);
    CHECK(destroyCount == 1);
    pipeCreateOk = false;
    CHECK(Pipe::CreatePipe() == 0);
    CHECK(Pipe::m_gEnvMapPipeMatDataPool == nullptr);
    pipeCreateOk = true;
    CHECK(Pipe::CreatePipe() == 1);

    // Copy-on-write setters/getters; fake data untouched.
    ResetMaterial();
    CHECKF(Pipe::GetFxEnvScaleX(Material()), 1.0f);
    Pipe::SetFxEnvScale(Material(), 2.5f, -1.25f);
    CHECK(EnvSlot() != &Pipe::fakeEnvMapPipeMatData);
    CHECKF(Pipe::GetFxEnvScaleX(Material()), 2.5f);
    CHECKF(Pipe::GetFxEnvScaleY(Material()), -1.25f);
    CHECK(Pipe::fakeEnvMapPipeMatData.cfEnvScaleX == 8);
    Pipe::SetFxEnvTransScl(Material(), 0.5f, 0.25f);
    CHECKF(Pipe::GetFxEnvTransSclX(Material()), 0.5f);
    CHECKF(Pipe::GetFxEnvTransSclY(Material()), 0.25f);
    Pipe::SetFxEnvShininess(Material(), 0.5f);
    CHECK(EnvSlot()->cfShininess == 127);
    CHECKF(Pipe::GetFxEnvShininess(Material()), 127.0f / 255.0f);
    // Duplicate: non-fake and null pass through.
    CustomEnvMapPipeMaterialData* env = EnvSlot();
    CHECK(Pipe::DuplicateCustomEnvMapPipeMaterialData(&env) == env);
    CustomEnvMapPipeMaterialData* nullData = nullptr;
    CHECK(Pipe::DuplicateCustomEnvMapPipeMaterialData(&nullData) ==
          nullptr);

    // SetFxEnvTexture explicit + filter word.
    Pipe::SetFxEnvTexture(Material(), Texture());
    CHECK(Pipe::GetFxEnvTexture(Material()) == Texture());
    CHECK(At<uint16>(textureBuf, 0x60) == 0x1102);
    // Null texture copies MatFX texture.
    At<RwTexture*>(matFxBuf, 0x8) =
        reinterpret_cast<RwTexture*>(texture2Buf);
    Pipe::SetFxEnvTexture(Material(), nullptr);
    CHECK(Pipe::GetFxEnvTexture(Material()) ==
          reinterpret_cast<RwTexture*>(texture2Buf));
    // Null MatFX texture: data freed, slot back to fake.
    At<RwTexture*>(matFxBuf, 0x8) = nullptr;
    Pipe::SetFxEnvTexture(Material(), nullptr);
    CHECK(EnvSlot() == &Pipe::fakeEnvMapPipeMatData);
    // Zero shininess also frees.
    ResetMaterial();
    Pipe::SetFxEnvShininess(Material(), 0.0f);
    At<RwTexture*>(matFxBuf, 0x8) = Texture();
    Pipe::SetFxEnvTexture(Material(), nullptr);
    CHECK(EnvSlot() == &Pipe::fakeEnvMapPipeMatData);

    // CustomPipeMaterialSetup flags.
    ResetMaterial();
    effects = 0;
    Pipe::SetFxEnvTexture(Material(), Texture());
    At<uint8>(textureBuf, 0x20) = 'x';
    CHECK(Pipe::CustomPipeMaterialSetup(Material(), nullptr) ==
          Material());
    CHECK((At<int32>(materialBuf, 0x1C) & 7) == 2);
    At<uint8>(textureBuf, 0x20) = 'a';
    Pipe::CustomPipeMaterialSetup(Material(), nullptr);
    CHECK((At<int32>(materialBuf, 0x1C) & 7) == 1);
    EnvSlot()->pEnvTexture = reinterpret_cast<RwTexture*>(
        static_cast<uintptr_t>(0xCCCCCCCCCCCCCCCCull));
    Pipe::CustomPipeMaterialSetup(Material(), nullptr);
    CHECK((At<int32>(materialBuf, 0x1C) & 7) == 1);
    EnvSlot()->pEnvTexture = nullptr;
    Pipe::CustomPipeMaterialSetup(Material(), nullptr);
    CHECK((At<int32>(materialBuf, 0x1C) & 7) == 0);
    // MatFX effects == 2 pulls the MatFX texture in.
    ResetMaterial();
    effects = 2;
    At<RwTexture*>(matFxBuf, 0x8) = Texture();
    Pipe::CustomPipeMaterialSetup(Material(), nullptr);
    CHECK(Pipe::GetFxEnvTexture(Material()) == Texture());
    CHECK((At<int32>(materialBuf, 0x1C) & 7) == 1);
    effects = 0;

    // Specular data via stream read, then setters/getters.
    ResetMaterial();
    std::memset(streamData, 0, sizeof(streamData));
    At<float>(streamData, 0) = 0.75f;
    std::strcpy(reinterpret_cast<char*>(streamData) + 4, "spec_tex");
    streamPos = 0;
    textureReadResult = textureBuf;
    CHECK(Pipe::pluginSpecMatStreamReadCB(
              reinterpret_cast<RwStream*>(0x1), 0x1C, materialBuf, 0, 8) ==
          reinterpret_cast<RwStream*>(0x1));
    CHECK(getDatabaseCount == 1);
    CHECK(std::strcmp(lastDatabaseName, "txd") == 0);
    CHECK(registerDatabaseCount == 1);
    CHECK(std::strcmp(lastTextureName, "spec_tex") == 0);
    CHECK(SpecSlot() != nullptr);
    CHECKF(Pipe::GetFxSpecSpecularity(Material()), 0.75f);
    CHECK(Pipe::GetFxSpecTexture(Material()) == Texture());
    Pipe::SetFxSpecSpecularity(Material(), 0.25f);
    CHECKF(Pipe::GetFxSpecSpecularity(Material()), 0.25f);
    // Replace texture: old destroyed, new refcounted + filter.
    At<int32>(texture2Buf, 0x64) = 5;
    Pipe::SetFxSpecTexture(Material(),
                           reinterpret_cast<RwTexture*>(texture2Buf));
    CHECK(textureDestroyCount == 1);
    CHECK(At<int32>(texture2Buf, 0x64) == 6);
    CHECK(At<uint16>(texture2Buf, 0x60) == 0x1102);
    // Null texture keeps the old one.
    Pipe::SetFxSpecTexture(Material(), nullptr);
    CHECK(Pipe::GetFxSpecTexture(Material()) ==
          reinterpret_cast<RwTexture*>(texture2Buf));
    // Material setup specular flag.
    Pipe::CustomPipeMaterialSetup(Material(), nullptr);
    CHECK((At<int32>(materialBuf, 0x1C) & 4) == 4);
    // Spec stream write: name from texture+0x20.
    std::strcpy(texture2Buf + 0x20, "spec_name");
    writeLen = 0;
    Pipe::pluginSpecMatStreamWriteCB(reinterpret_cast<RwStream*>(0x1),
                                     0x1C, materialBuf, 0, 8);
    CHECK(writeLen == 0x1C);
    CHECKF(At<float>(writeData, 0), 0.25f);
    CHECK(std::strcmp(reinterpret_cast<char*>(writeData) + 4,
                      "spec_name") == 0);
    CHECK(Pipe::pluginSpecMatStreamGetSizeCB(materialBuf, 0, 8) == 0x1C);
    // Spec destructor destroys texture and frees.
    Pipe::pluginSpecMatDestructorCB(materialBuf, 0, 8);
    CHECK(SpecSlot() == nullptr);
    CHECK(textureDestroyCount == 2);
    // Specularity 0 stream read pools nothing.
    std::memset(streamData, 0, sizeof(streamData));
    streamPos = 0;
    Pipe::pluginSpecMatStreamReadCB(reinterpret_cast<RwStream*>(0x1),
                                    0x1C, materialBuf, 0, 8);
    CHECK(SpecSlot() == nullptr);

    // Env plugin ctor/dtor/copy.
    ResetMaterial();
    EnvSlot() = nullptr;
    Pipe::pluginEnvMatConstructorCB(materialBuf, 0x40, 8);
    CHECK(EnvSlot() == &Pipe::fakeEnvMapPipeMatData);
    Pipe::pluginEnvMatDestructorCB(materialBuf, 0x40, 8);
    CHECK(EnvSlot() == &Pipe::fakeEnvMapPipeMatData); // quirk: kept
    Pipe::SetFxEnvScale(Material(), 3.0f, 3.0f);
    static char material2Buf[0x100];
    std::memset(material2Buf, 0, sizeof(material2Buf));
    At<CustomEnvMapPipeMaterialData*>(material2Buf, 0x40) = nullptr;
    Pipe::pluginEnvMatCopyConstructorCB(material2Buf, materialBuf, 0x40,
                                        8);
    CHECK(At<CustomEnvMapPipeMaterialData*>(material2Buf, 0x40) !=
          nullptr);
    CHECK(At<CustomEnvMapPipeMaterialData*>(material2Buf, 0x40)
              ->cfEnvScaleX == 24);
    Pipe::pluginEnvMatDestructorCB(materialBuf, 0x40, 8);
    CHECK(EnvSlot() == nullptr);
    Pipe::pluginEnvMatDestructorCB(material2Buf, 0x40, 8);

    // Env stream read/write/get-size.
    ResetMaterial();
    std::memset(streamData, 0, sizeof(streamData));
    At<float>(streamData, 0) = 2.0f;
    At<float>(streamData, 4) = 1.0f;
    At<float>(streamData, 8) = 0.5f;
    At<float>(streamData, 12) = 0.25f;
    At<float>(streamData, 16) = 1.5f; // frac 0.5 kept
    At<void*>(streamData, 24) = textureBuf;
    streamPos = 0;
    Pipe::pluginEnvMatStreamReadCB(reinterpret_cast<RwStream*>(0x1),
                                   0x20, materialBuf, 0x40, 8);
    CHECK(EnvSlot() != &Pipe::fakeEnvMapPipeMatData);
    CHECK(EnvSlot()->cfEnvScaleX == 16);
    CHECK(EnvSlot()->cfShininess == 127);
    CHECK(EnvSlot()->pEnvTexture == Texture());
    writeLen = 0;
    Pipe::pluginEnvMatStreamWriteCB(reinterpret_cast<RwStream*>(0x1),
                                    0x20, materialBuf, 0x40, 8);
    CHECK(writeLen == 0x20);
    CHECKF(At<float>(writeData, 0), 2.0f);
    CHECKF(At<float>(writeData, 16), 127.0f / 255.0f);
    CHECK(Pipe::pluginEnvMatStreamGetSizeCB(materialBuf, 0x40, 8) ==
          0x20);
    CHECK(Pipe::pluginEnvMatStreamGetSizeCB(nullptr, 0x40, 8) == 0);
    Pipe::pluginEnvMatDestructorCB(materialBuf, 0x40, 8);
    // Default-valued stream data falls back to fake.
    std::memset(streamData, 0, sizeof(streamData));
    At<float>(streamData, 0) = 1.0f;
    At<float>(streamData, 4) = 1.0f;
    At<float>(streamData, 8) = 1.0f;
    At<float>(streamData, 12) = 1.0f;
    At<float>(streamData, 16) = 1.0f; // frac 0 -> shininess 0
    streamPos = 0;
    // shininess 0 != fake 0xFF, so this pools; check that, then
    // a shininess of 0.999 pools as 254... use exact fake via
    // memcmp path is unreachable with frac shininess < 1 unless
    // texture/scale differ; just verify pooled here.
    Pipe::pluginEnvMatStreamReadCB(reinterpret_cast<RwStream*>(0x1),
                                   0x20, materialBuf, 0x40, 8);
    CHECK(EnvSlot()->cfShininess == 0);
    Pipe::pluginEnvMatDestructorCB(materialBuf, 0x40, 8);

    // Atomic data alloc/copy/destructor.
    std::memset(atomicBuf, 0, sizeof(atomicBuf));
    Pipe::pluginEnvAtmConstructorCB(atomicBuf, 0x50, 8);
    CustomEnvMapPipeAtomicData* atm = Pipe::AllocEnvMapPipeAtomicData(
        reinterpret_cast<RpAtomic*>(atomicBuf));
    CHECK(atm != nullptr);
    CHECKF(atm->fOffsetU, 0.0f);
    atm->fPrevMapPosX = 7.0f;
    CHECK(Pipe::AllocEnvMapPipeAtomicData(
              reinterpret_cast<RpAtomic*>(atomicBuf)) == atm);
    static char atomic2Buf[0x100];
    std::memset(atomic2Buf, 0, sizeof(atomic2Buf));
    Pipe::pluginEnvAtmCopyConstructorCB(atomic2Buf, atomicBuf, 0x50, 8);
    CHECKF(At<CustomEnvMapPipeAtomicData*>(atomic2Buf, 0x50)
               ->fPrevMapPosX,
           7.0f);
    Pipe::pluginEnvAtmDestructorCB(atomicBuf, 0x50, 8);
    CHECK(At<CustomEnvMapPipeAtomicData*>(atomicBuf, 0x50) == nullptr);
    Pipe::pluginEnvAtmDestructorCB(atomic2Buf, 0x50, 8);
    CustomEnvMapPipeAtomicData defaults = {1, 2, 3};
    Pipe::SetCustomEnvMapPipeAtomicDataDefaults(&defaults);
    CHECKF(defaults.fPrevMapPosY, 0.0f);

    // Atomic setup.
    std::memset(atomicBuf, 0, sizeof(atomicBuf));
    std::memset(geometryBuf, 0, sizeof(geometryBuf));
    At<void*>(atomicBuf, 0x30) = geometryBuf;
    CHECK(Pipe::CustomPipeAtomicSetup(
              reinterpret_cast<RpAtomic*>(atomicBuf)) ==
          reinterpret_cast<RpAtomic*>(atomicBuf));
    CHECK(forAllMaterialsCount == 1);
    CHECK(At<void*>(atomicBuf, 0xA0) == fakePipe);
    CHECK(lastPipelineId == 0x53F2009A);

    // Instance CB: stride + attribs.
    static char instanceBuf[0x80];
    std::memset(instanceBuf, 0, sizeof(instanceBuf));
    At<int32>(geometryBuf, 0x10) = 0x18; // normals + colours
    At<int32>(geometryBuf, 0x24) = 1;    // one texcoord set
    At<int32>(instanceBuf, 0xC) = 10;    // vertex count
    attribCount = 0;
    CHECK(Pipe::CustomPipeInstanceCB(atomicBuf,
                                     reinterpret_cast<
                                         RxOpenGLMeshInstanceData*>(
                                         instanceBuf),
                                     0, 0) == 1);
    CHECK(At<int32>(instanceBuf, 0x8) == 0x18 + 4); // stride
    CHECK(At<int32>(instanceBuf, 0x10) == (0x18 + 4) * 10);
    CHECK(attribCount == 4);
    CHECK(attribIndex[0] == 0 && attribIndex[1] == 2 &&
          attribIndex[2] == 3 && attribIndex[3] == 1);
    CHECK(attribOffset[2] == 0x18 && attribOffset[3] == 0x1C);
    CHECK(arraysVertexCount == 1 && arraysResetCount == 1);
    // Re-instance with no triangles returns early.
    At<uint16>(geometryBuf, 0x14) = 0;
    attribCount = 0;
    CHECK(Pipe::CustomPipeInstanceCB(atomicBuf,
                                     reinterpret_cast<
                                         RxOpenGLMeshInstanceData*>(
                                         instanceBuf),
                                     0, 1) == 1);
    CHECK(attribCount == 0);
    // Pre-instanced geometry shortcut.
    At<uint16>(geometryBuf, 0x14) = 5;
    At<uint8>(geometryBuf, 0x13) = 1;
    At<void*>(geometryBuf, 0x88) = textureBuf;
    Pipe::CustomPipeInstanceCB(
        atomicBuf,
        reinterpret_cast<RxOpenGLMeshInstanceData*>(instanceBuf), 0, 0);
    CHECK(At<void*>(instanceBuf, 0x28) == textureBuf);
    At<uint8>(geometryBuf, 0x13) = 0;

    // Render CB fixture: one mesh.
    static char resEntryBuf[0x34 + 0x58];
    auto setupRender = [&]() {
        std::memset(resEntryBuf, 0, sizeof(resEntryBuf));
        std::memset(atomicBuf, 0, sizeof(atomicBuf));
        std::memset(geometryBuf, 0, sizeof(geometryBuf));
        ResetMaterial();
        At<void*>(atomicBuf, 0x30) = geometryBuf;
        At<uint16>(resEntryBuf, 0x32) = 1;
        At<RpMaterial*>(resEntryBuf, 0x34 + 0x48) = Material();
        At<uint8>(materialBuf, 0x8) = 200;
        At<uint8>(materialBuf, 0x9) = 100;
        At<uint8>(materialBuf, 0xA) = 50;
        At<uint8>(materialBuf, 0xB) = 0xFF;
        At<int32>(stub_settings, 0x128) = 0;
        stub_shadowMan[0x148] = 0;
        directBuf[2] = 1; // no darken
        atomicId = 0;
        carLodLerp = 0.0f;
        drawCount = 0;
        enableAlphaCount = disableAlphaCount = 0;
        setEnvMapTextureCount = resetEnvMapCount = setReflMapCount = 0;
    };
    auto render = [&](uint32 flags) {
        Pipe::CustomPipeRenderCB(
            reinterpret_cast<RwResEntry*>(resEntryBuf), atomicBuf, 0,
            flags);
    };
    setupRender();
    render(0x84);
    CHECK(drawCount == 1);
    CHECK(lightsCount >= 1);
    // Alpha 0 mesh skipped.
    setupRender();
    At<uint8>(materialBuf, 0xB) = 0;
    At<int32>(resEntryBuf, 0x34 + 0x50) = 1;
    render(0x84);
    CHECK(drawCount == 0);
    // Env map via reflection (settings >= 2, mirror type != 3).
    setupRender();
    At<int32>(stub_settings, 0x128) = 2;
    stub_typeOfMirror = 0;
    Pipe::SetFxEnvTexture(Material(), Texture());
    At<int32>(materialBuf, 0x1C) = 1;
    render(0x84);
    CHECK(setReflMapCount == 1);
    CHECK(resetEnvMapCount == 1);
    CHECK(drawCount == 1);
    // Env map via SetEnvMapTexture (settings < 2): translation
    // from frame LTM position, period = transScl * 50.
    setupRender();
    At<int32>(stub_settings, 0x128) = 1;
    stub_typeOfMirror = 0;
    Pipe::SetFxEnvTexture(Material(), Texture());
    Pipe::SetFxEnvTransScl(Material(), 1.0f, 1.0f);
    At<int32>(materialBuf, 0x1C) = 1;
    std::memset(ltmBuf, 0, sizeof(ltmBuf));
    ltmBuf[12] = 75.0f; // posX: frac(75/50)=0.5 -> -0.5
    ltmBuf[13] = 25.0f; // posY: -> -0.5
    At<void*>(atomicBuf, 0x8) = textureBuf; // frame
    render(0x84);
    CHECK(setEnvMapTextureCount == 1);
    CHECKF(lastTrans.x, -0.5f);
    CHECKF(lastTrans.y, -0.5f);
    CHECK(resetEnvMapCount == 1);
    // Darken path restores colour afterwards.
    setupRender();
    directBuf[2] = 0;
    atomicId = 0x4000;
    render(0x84);
    CHECK(drawCount == 1); // alpha 0xFF > 0xC0
    CHECK(At<uint8>(materialBuf, 0x8) == 200);
    // Shadow + alpha: draw skipped.
    setupRender();
    stub_shadowMan[0x148] = 1;
    At<uint8>(materialBuf, 0xB) = 128;
    At<void*>(materialBuf, 0x0) = textureBuf;
    static char rasterBuf[0x80], rasterExtBuf[0x40];
    std::memset(rasterBuf, 0, sizeof(rasterBuf));
    std::memset(rasterExtBuf, 0, sizeof(rasterExtBuf));
    At<void*>(textureBuf, 0x0) = rasterBuf;
    At<void*>(rasterBuf, 0x38) = rasterExtBuf;
    At<uint8>(rasterExtBuf, 0xC) = 0x10;
    render(0x84);
    CHECK(drawCount == 0);
    CHECK(enableAlphaCount == 1 && disableAlphaCount == 1);
    // Geometry flag bit 2: whole render skipped.
    setupRender();
    At<uint8>(geometryBuf, 0x11) = 4;
    render(0x84);
    CHECK(drawCount == 0);

    Pipe::PreRenderUpdate();
    Pipe::DestroyPipe();
    if (failures == 0)
        std::printf("all tests passed\n");
    return failures != 0;
}
