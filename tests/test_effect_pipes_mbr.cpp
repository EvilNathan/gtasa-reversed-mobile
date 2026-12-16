// Host tests for EffectPipesMBR (reversed, NOT verified on
// device). Every external is stubbed weak (out-of-line, incl.
// the already-reversed DrawStored) so real definitions win
// when linked; the stubs are controllable fakes with an event
// log. No libc/libm/std::/new/delete/vtable/typeinfo stubs.

#undef NDEBUG
#include "../source/game/Renderer/EffectPipesMBR.h"

#include <cstdarg>
#include <cstdio>
#include <cstring>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

// ---- fake state -------------------------------------------------

static char g_log[16384];
static void Log(const char* fmt, ...) {
    char tmp[256];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(tmp, sizeof(tmp), fmt, ap);
    va_end(ap);
    std::strcat(g_log, tmp);
}
static void ClearLog() { g_log[0] = 0; }
static bool LogHas(const char* s) {
    return std::strstr(g_log, s) != nullptr;
}

static struct {
    int32 stateVals[16];
    void* lastRaster;
    int drawCalls;
    int32 mobileSetting;
    uint8 shareResource;
    int setEnvMapCalls;
    void* setEnvMapExt;
    float setEnvMapCoef;
    int32 setEnvMapRefl;
    int resetEnvMapCalls;
    int alphaTestEnabled;
    // pipelines
    alignas(8) char pipeStorage[4][0x48];
    int pipeNext;
    bool pipeCreateFails;
    bool pipeLockFails;
    int atomicNodeDefCalls, worldNodeDefCalls;
    int addFragmentCalls, unlockCalls, destroyPipeCalls;
    void* destroyedPipes[8];
    char findNodeNames[4][32];
    int findNodeCalls;
    void* renderCB;
    int32 dlandva;
    // matrices
    alignas(8) float matrixStorage[4][16];
    int matrixNext, matrixDestroyCalls;
    float ltm[16];
    float multiplySrc1[16], multiplySrc2[16];
    float appliedMatrix[16];
    int applyMatrixCalls;
    // engine alloc
    alignas(8) char allocStorage[8][4096];
    int allocNext;
    std::size_t allocSizes[16];
    int allocCalls;
    void* freed[16];
    int freeCalls;
    // misc
    RwTexture* maskResult;
    const RwTexture* maskArgs[2];
    int lightsCalls;
    uint32 lightsFlags;
    int color4fvCalls;
    const float* color4fvArg;
    float texMatrix[16];
    int texMatrixCalls;
    float* texMatrixArg;
    int texMatrixEnabled;
} g;

alignas(8) static char g_engine[0x280];
alignas(8) static char g_engineInner[0x40];
static void* FakeMalloc(std::size_t size) {
    g.allocSizes[g.allocCalls++] = size;
    void* p = g.allocStorage[g.allocNext++];
    std::memset(p, 0xAB, size < 4096 ? size : 4096);
    return p;
}
static void FakeFree(void* p) { g.freed[g.freeCalls++] = p; }

__attribute__((weak)) int32 MatFXMaterialDataOffset;
__attribute__((weak)) int32 RasterExtOffset asm("RasterExtOffset");
__attribute__((weak)) void* RwEngineInstance asm("RwEngineInstance");
__attribute__((weak)) RwBool _rwOpenGLLightingEnabled;
__attribute__((weak)) RwBool _rwOpenGLColorMaterialEnabled;
__attribute__((weak)) float _rwOpenGLOpaqueBlack[4] = {0, 0, 0, 1};

// ---- weak stubs ---------------------------------------------------

__attribute__((weak)) void RxOpenGLMeshInstanceData::DrawStored() {
    g.drawCalls++;
    Log("draw;");
}
__attribute__((weak)) void _rwOpenGLSetRenderState(
    RwRenderState state, void* value) {
    Log("S%d=%lld;", (int)state,
        (long long)reinterpret_cast<intptr_t>(value));
    if (state == rwRENDERSTATETEXTURERASTER)
        g.lastRaster = value;
}
__attribute__((weak)) void _rwOpenGLSetRenderStateNoExtras(
    RwRenderState state, void* value) {
    Log("N%d;", (int)state);
    if (state == rwRENDERSTATETEXTURERASTER)
        g.lastRaster = value;
}
__attribute__((weak)) void _rwOpenGLGetRenderState(
    RwRenderState state, void* value) {
    Log("G%d;", (int)state);
    *static_cast<int32*>(value) = g.stateVals[(int)state];
}
__attribute__((weak)) int32 GetMobileEffectSetting() {
    return g.mobileSetting;
}
__attribute__((weak)) void emu_SetEnvMap(void* ext, float coef,
                                         int32 refl) {
    g.setEnvMapCalls++;
    g.setEnvMapExt = ext;
    g.setEnvMapCoef = coef;
    g.setEnvMapRefl = refl;
    Log("setEnv;");
}
__attribute__((weak)) void emu_ResetEnvMap() {
    g.resetEnvMapCalls++;
    Log("resetEnv;");
}
__attribute__((weak)) void emu_glMatrixMode(RwUInt32 mode) {
    Log("mode%x;", mode);
}
__attribute__((weak)) void emu_glPushMatrix() { Log("push;"); }
__attribute__((weak)) void emu_glPopMatrix() { Log("pop;"); }
__attribute__((weak)) void emu_glLoadIdentity() { Log("ident;"); }
__attribute__((weak)) uint32 emu_glIsEnabled(GLenum cap) {
    Log("isEn%x;", cap);
    return g.alphaTestEnabled;
}
__attribute__((weak)) void emu_glDisable(GLenum cap) {
    Log("dis%x;", cap);
}
__attribute__((weak)) void emu_glEnable(RwUInt32 cap) {
    Log("en%x;", cap);
}
__attribute__((weak)) void emu_glColor4fv(const float* v) {
    g.color4fvCalls++;
    g.color4fvArg = v;
    Log("color4;");
}
__attribute__((weak)) uint8 emu_ArraysGetShareResource() {
    return g.shareResource;
}
__attribute__((weak)) void emu_SetTextureMatrixEnabled(
    float* matrix, uint8 enabled) {
    g.texMatrixCalls++;
    g.texMatrixArg = matrix;
    g.texMatrixEnabled = enabled;
    Log("texMat%d;", enabled);
}
__attribute__((weak)) void _rwOpenGLLightsSetMaterialProperties(
    const RpMaterial*, RwUInt32 flags) {
    g.lightsCalls++;
    g.lightsFlags = flags;
    Log("lights;");
}
__attribute__((weak)) RwTexture* _rpMatFXTextureMaskCreate(
    const RwTexture* base, const RwTexture* mask) {
    g.maskArgs[0] = base;
    g.maskArgs[1] = mask;
    return g.maskResult;
}

__attribute__((weak)) RxPipeline* RxPipelineCreate() {
    if (g.pipeCreateFails)
        return nullptr;
    void* p = g.pipeStorage[g.pipeNext++];
    std::memset(p, 0, 0x48);
    return static_cast<RxPipeline*>(p);
}
__attribute__((weak)) RxPipeline* RxPipelineLock(RxPipeline* p) {
    return g.pipeLockFails ? nullptr : p;
}
__attribute__((weak)) RxPipeline* RxLockedPipeUnlock(RxPipeline* p) {
    g.unlockCalls++;
    return p;
}
__attribute__((weak)) RxPipeline* RxLockedPipeAddFragment(
    RxPipeline* p, RwUInt32*, RxNodeDefinition*, ...) {
    g.addFragmentCalls++;
    return p;
}
alignas(8) static char g_atomicNodeDef[0x78];
alignas(8) static char g_worldNodeDef[0x78];
__attribute__((weak)) RxNodeDefinition*
RxNodeDefinitionGetOpenGLAtomicAllInOne() {
    g.atomicNodeDefCalls++;
    *reinterpret_cast<const char**>(g_atomicNodeDef) = "atomicNode";
    return reinterpret_cast<RxNodeDefinition*>(g_atomicNodeDef);
}
__attribute__((weak)) RxNodeDefinition*
RxNodeDefinitionGetOpenGLWorldSectorAllInOne() {
    g.worldNodeDefCalls++;
    *reinterpret_cast<const char**>(g_worldNodeDef) = "worldNode";
    return reinterpret_cast<RxNodeDefinition*>(g_worldNodeDef);
}
alignas(8) static char g_pipeNode[0x50];
__attribute__((weak)) RxPipelineNode* RxPipelineFindNodeByName(
    RxPipeline*, const char* name, RxPipelineNode*, int32*) {
    std::strcpy(g.findNodeNames[g.findNodeCalls++], name);
    return reinterpret_cast<RxPipelineNode*>(g_pipeNode);
}
__attribute__((weak)) RxPipeline* _rxPipelineDestroy(RxPipeline* p) {
    g.destroyedPipes[g.destroyPipeCalls++] = p;
    return p;
}
__attribute__((weak)) void RxOpenGLAllInOneSetRenderCallBack(
    RxPipelineNode*, RxOpenGLAllInOneRenderCallBack cb) {
    g.renderCB = reinterpret_cast<void*>(cb);
}
__attribute__((weak)) void RxOpenGLAllInOneSetInstanceDLandVA(
    RxPipelineNode*, RwBool v) {
    g.dlandva = v;
}

__attribute__((weak)) RwMatrixTag* RwMatrixCreate() {
    float* m = g.matrixStorage[g.matrixNext++];
    std::memset(m, 0, 64);
    return reinterpret_cast<RwMatrixTag*>(m);
}
__attribute__((weak)) RwBool RwMatrixDestroy(RwMatrixTag*) {
    g.matrixDestroyCalls++;
    return 1;
}
__attribute__((weak)) RwMatrixTag* RwMatrixMultiply(
    RwMatrixTag* dst, const RwMatrixTag* s1,
    const RwMatrixTag* s2) {
    std::memcpy(g.multiplySrc1, s1, 64);
    std::memcpy(g.multiplySrc2, s2, 64);
    std::memcpy(dst, s1, 64);
    return dst;
}
__attribute__((weak)) RwMatrixTag* RwFrameGetLTM(RwFrame*) {
    return reinterpret_cast<RwMatrixTag*>(g.ltm);
}
__attribute__((weak)) void _rwOpenGLApplyRwMatrix(RwMatrixTag* m) {
    g.applyMatrixCalls++;
    std::memcpy(g.appliedMatrix, m, 64);
    Log("applyMat;");
}

// ---- fixtures -----------------------------------------------------

static RwRaster g_rasterA, g_rasterB;
static RwTexture g_texA, g_texB;
static RxOpenGLMeshInstanceData g_inst;

static void Reset() {
    std::memset(&g, 0, sizeof(g));
    for (int i = 0; i < 16; i++)
        g.stateVals[i] = 100 + i;
    ClearLog();
    std::memset(&g_rasterA, 0, sizeof(g_rasterA));
    std::memset(&g_rasterB, 0, sizeof(g_rasterB));
    std::memset(&g_texA, 0, sizeof(g_texA));
    std::memset(&g_texB, 0, sizeof(g_texB));
    g_texA.raster = &g_rasterA;
    g_texA.filterAddressing = 0x1234; // low byte 0x34
    g_texB.raster = &g_rasterB;
    g_texB.filterAddressing = 0x07;
    std::memset(&g_inst, 0, sizeof(g_inst));
    g_inst.numVertices = 10;
    // engine: *engine -> inner, inner+8 = cam frame;
    // malloc/free fn pointers at +0x248/+0x250.
    std::memset(g_engine, 0, sizeof(g_engine));
    std::memset(g_engineInner, 0, sizeof(g_engineInner));
    *reinterpret_cast<void**>(g_engine) = g_engineInner;
    *reinterpret_cast<void**>(g_engineInner + 8) =
        reinterpret_cast<void*>(static_cast<uintptr_t>(0xCAFE));
    *reinterpret_cast<void**>(g_engine + 0x248) =
        reinterpret_cast<void*>(&FakeMalloc);
    *reinterpret_cast<void**>(g_engine + 0x250) =
        reinterpret_cast<void*>(&FakeFree);
    RwEngineInstance = g_engine;
    RasterExtOffset = 0x40;
    MatFXMaterialDataOffset = 0x20;
    _rwOpenGLLightingEnabled = 0;
    _rwOpenGLColorMaterialEnabled = 0;
}

int main() {
    // ---- pipeline creation -------------------------------------
    Reset();
    CHECK(_rpMatFXPipelinesCreate() == 1);
    RxPipeline* atomicPipe =
        RpMatFXGetOpenGLPipeline(rpMATFXOPENGLATOMICPIPELINE);
    RxPipeline* worldPipe =
        RpMatFXGetOpenGLPipeline(rpMATFXOPENGLWORLDSECTORPIPELINE);
    CHECK(atomicPipe != nullptr && worldPipe != nullptr);
    CHECK(atomicPipe != worldPipe);
    CHECK(*reinterpret_cast<uint32*>(
              reinterpret_cast<char*>(atomicPipe) + 0x40) == 0x120);
    CHECK(*reinterpret_cast<uint32*>(
              reinterpret_cast<char*>(worldPipe) + 0x40) == 0x120);
    CHECK(g.atomicNodeDefCalls == 1);
    CHECK(g.worldNodeDefCalls == 2); // re-queried for the name
    CHECK(g.addFragmentCalls == 2 && g.unlockCalls == 2);
    CHECK(std::strcmp(g.findNodeNames[0], "atomicNode") == 0);
    CHECK(std::strcmp(g.findNodeNames[1], "worldNode") == 0);
    CHECK(g.renderCB ==
          reinterpret_cast<void*>(&_rpMatFXOpenGLAllInOneRenderCB));
    CHECK(g.dlandva == 1);
    CHECK(_rpMatFXOpenGLEnvMapRender != nullptr);
    CHECK(_rpMatFXOpenGLBumpMapRender != nullptr);
    CHECK(_rpMatFXOpenGLDualRender != nullptr);
    CHECK(_rpMatFXOpenGLUVAnimRender != nullptr);
    CHECK(RpMatFXGetOpenGLPipeline(rpNAMATFXOPENGLPIPELINE) ==
          nullptr);
    CHECK(RpMatFXGetOpenGLPipeline(rpMATFXOPENGLPIPELINEMAX) ==
          nullptr);

    alignas(8) static char atomicObj[0xA8];
    alignas(8) static char worldObj[0xE0];
    std::memset(atomicObj, 0, sizeof(atomicObj));
    std::memset(worldObj, 0, sizeof(worldObj));
    CHECK(_rpMatFXPipelineAtomicSetup(
              reinterpret_cast<RpAtomic*>(atomicObj)) ==
          reinterpret_cast<RpAtomic*>(atomicObj));
    CHECK(*reinterpret_cast<void**>(atomicObj + 0xA0) ==
          atomicPipe);
    CHECK(_rpMatFXPipelineWorldSectorSetup(
              reinterpret_cast<RpWorldSector*>(worldObj)) ==
          reinterpret_cast<RpWorldSector*>(worldObj));
    CHECK(*reinterpret_cast<void**>(worldObj + 0xD8) == worldPipe);

    // destroy: world first, then atomic; idempotent
    CHECK(_rpMatFXPipelinesDestroy() == 1);
    CHECK(g.destroyPipeCalls == 2);
    CHECK(g.destroyedPipes[0] == worldPipe);
    CHECK(g.destroyedPipes[1] == atomicPipe);
    CHECK(RpMatFXGetOpenGLPipeline(rpMATFXOPENGLATOMICPIPELINE) ==
          nullptr);
    CHECK(_rpMatFXPipelinesDestroy() == 1);
    CHECK(g.destroyPipeCalls == 2);

    // creation failure still returns 1, globals null (quirk)
    Reset();
    g.pipeCreateFails = true;
    CHECK(_rpMatFXPipelinesCreate() == 1);
    CHECK(RpMatFXGetOpenGLPipeline(rpMATFXOPENGLATOMICPIPELINE) ==
          nullptr);
    CHECK(_rpMatFXOpenGLEnvMapRender != nullptr);
    Reset();
    g.pipeLockFails = true;
    CHECK(_rpMatFXOpenGLAtomicPipelineCreate() == nullptr);
    CHECK(g.destroyPipeCalls == 1);

    // restore render callbacks for the render tests
    Reset();
    CHECK(_rpMatFXPipelinesCreate() == 1);

    // ---- default render -----------------------------------------
    ClearLog();
    _rpMatFXOpenGLDefaultRender(&g_inst, &g_texA, 0x84);
    CHECK(std::strcmp(g_log, "N1;S9=52;draw;") == 0);
    CHECK(g.lastRaster == &g_rasterA);
    ClearLog();
    _rpMatFXOpenGLDefaultRender(&g_inst, &g_texA, 0);
    CHECK(std::strcmp(g_log, "S1=0;draw;") == 0);
    ClearLog();
    _rpMatFXOpenGLDefaultRender(&g_inst, nullptr, 0x84);
    CHECK(std::strcmp(g_log, "S1=0;draw;") == 0);

    // ---- env map render -----------------------------------------
    MatFXEnvMapData env{};
    env.texture = nullptr;
    ClearLog();
    _rpMatFXOpenGLEnvMapRender(&g_inst, &g_texA, 0x04, &env);
    CHECK(std::strcmp(g_log, "N1;S9=52;draw;") == 0);

    env.texture = &g_texB;
    env.coef = 0.25f;
    env.frame = nullptr;
    g.mobileSetting = 0; // no SetEnvMap, still push/pop/reset
    ClearLog();
    _rpMatFXOpenGLEnvMapRender(&g_inst, &g_texA, 0x04, &env);
    CHECK(g.setEnvMapCalls == 0);
    CHECK(std::strcmp(g_log,
                      "mode1702;push;ident;N1;S9=52;draw;"
                      "resetEnv;pop;mode1700;") == 0);

    g.mobileSetting = 3;
    *reinterpret_cast<void**>(
        reinterpret_cast<char*>(&g_rasterB) + 0x40) =
        reinterpret_cast<void*>(static_cast<uintptr_t>(0xBEEF));
    alignas(8) static char frameObj[0xC8];
    env.frame = reinterpret_cast<RwFrame*>(frameObj);
    for (int i = 0; i < 16; i++)
        g.ltm[i] = 10.0f + i;
    g.shareResource = 0;
    ClearLog();
    _rpMatFXOpenGLEnvMapRender(&g_inst, &g_texA, 0x04, &env);
    CHECK(g.setEnvMapCalls == 1);
    CHECK(g.setEnvMapExt ==
          reinterpret_cast<void*>(static_cast<uintptr_t>(0xBEEF)));
    CHECK(g.setEnvMapCoef == 0.25f && g.setEnvMapRefl == 0);
    CHECK(g.applyMatrixCalls == 1 && g.matrixDestroyCalls == 2);
    // tmpMatrix: LTM copy with flags word 0, pos (0.5,0.5,0),
    // pos pad kept from LTM.
    CHECK(g.multiplySrc1[0] == 10.0f);
    CHECK(g.multiplySrc1[3] == 0.0f);
    CHECK(g.multiplySrc1[12] == 0.5f);
    CHECK(g.multiplySrc1[13] == 0.5f);
    CHECK(g.multiplySrc1[14] == 0.0f);
    CHECK(g.multiplySrc1[15] == 25.0f);
    // texMat constant
    CHECK(g.multiplySrc2[0] == 0.5f && g.multiplySrc2[5] == -0.5f);
    CHECK(g.multiplySrc2[10] == 1.0f && g.multiplySrc2[12] == 0.5f);
    CHECK(g.multiplySrc2[13] == 0.5f && g.multiplySrc2[15] == 0.0f);
    CHECK(LogHas("setEnv;mode1702;push;ident;applyMat;"));

    g.shareResource = 1; // shared resource: no matrix apply
    g.applyMatrixCalls = 0;
    _rpMatFXOpenGLEnvMapRender(&g_inst, &g_texA, 0x04, &env);
    CHECK(g.applyMatrixCalls == 0);

    // ---- bump map render ----------------------------------------
    MatFXBumpMapData bump{};
    bump.texture = nullptr;
    ClearLog();
    _rpMatFXOpenGLBumpMapRender(&g_inst, &g_texA, 0x04, &bump,
                                &env);
    CHECK(std::strcmp(g_log, "N1;S9=52;draw;") == 0);

    bump.texture = &g_texB;
    g.alphaTestEnabled = 1;
    g.allocCalls = 0;
    g.freeCalls = 0;
    g.drawCalls = 0;
    ClearLog();
    _rpMatFXOpenGLBumpMapRender(&g_inst, &g_texA, 0x04, &bump,
                                &env);
    CHECK(g.drawCalls == 2);
    CHECK(g.lastRaster == &g_rasterB);
    CHECK(std::strcmp(
              g_log,
              "N1;S9=7;G12;G10;G11;S12=1;S10=6;S11=1;"
              "isEnbc0;disbc0;draw;G8;S10=5;S11=2;S8=0;draw;"
              "enbc0;S12=112;S10=110;S11=111;S8=108;") == 0);
    // CalcBumpUVs: flags 10 bytes, UV buffer 10*8, flags freed
    CHECK(g.allocCalls == 2);
    CHECK(g.allocSizes[0] == 10 && g.allocSizes[1] == 80);
    CHECK(g.freeCalls == 1);

    // smaller mesh: no UV realloc; alpha test stays disabled
    g_inst.numVertices = 5;
    g.alphaTestEnabled = 0;
    g.allocCalls = 0;
    ClearLog();
    _rpMatFXOpenGLBumpMapRender(&g_inst, &g_texA, 0x04, &bump,
                                &env);
    CHECK(g.allocCalls == 1 && g.allocSizes[0] == 5);
    CHECK(!LogHas("enbc0;"));

    // destroy frees UV buffer but not lastBumpUVDataSize (quirk):
    // a 5-vertex bump after destroy does not realloc the buffer.
    g.freeCalls = 0;
    CHECK(_rpMatFXPipelinesDestroy() == 1);
    CHECK(g.freeCalls == 1);
    g.allocCalls = 0;
    _rpMatFXOpenGLBumpMapRender(&g_inst, &g_texA, 0x04, &bump,
                                &env);
    CHECK(g.allocCalls == 1 && g.allocSizes[0] == 5);
    // larger mesh reallocs (and does not free the null buffer)
    g_inst.numVertices = 20;
    g.allocCalls = 0;
    g.freeCalls = 0;
    _rpMatFXOpenGLBumpMapRender(&g_inst, &g_texA, 0x04, &bump,
                                &env);
    CHECK(g.allocCalls == 2 && g.allocSizes[1] == 160);
    CHECK(g.freeCalls == 1); // only the flags

    // ---- dual render ---------------------------------------------
    MatFXDualData dual{};
    dual.texture = nullptr;
    ClearLog();
    _rpMatFXOpenGLDualRender(&g_inst, &g_texA, 0x04, &dual);
    CHECK(std::strcmp(g_log, "N1;S9=52;draw;") == 0);
    dual.texture = &g_texB;
    dual.srcBlendMode = rwBLENDSRCALPHA;
    dual.dstBlendMode = rwBLENDONE;
    ClearLog();
    _rpMatFXOpenGLDualRender(&g_inst, &g_texA, 0x04, &dual);
    CHECK(std::strcmp(
              g_log,
              "N1;S9=52;draw;G12;G10;G11;G8;S12=1;S10=5;S11=2;"
              "S8=0;N1;S9=7;draw;S12=112;S10=110;S11=111;"
              "S8=108;") == 0);
    ClearLog(); // untextured flags: dual raster cleared
    _rpMatFXOpenGLDualRender(&g_inst, &g_texA, 0, &dual);
    CHECK(LogHas("S8=0;S1=0;draw;"));

    // ---- UV anim render ------------------------------------------
    MatFXUVAnimData uv{};
    uv.baseTransform = nullptr;
    ClearLog();
    _rpMatFXOpenGLUVAnimRender(&g_inst, &g_texA, 0x04, &uv);
    CHECK(std::strcmp(g_log, "N1;S9=52;draw;") == 0);
    alignas(8) static float uvMatrix[16];
    std::memset(uvMatrix, 0, sizeof(uvMatrix));
    uv.baseTransform =
        reinterpret_cast<RwMatrixTag*>(uvMatrix);
    ClearLog();
    _rpMatFXOpenGLUVAnimRender(&g_inst, &g_texA, 0x04, &uv);
    CHECK(std::strcmp(g_log, "texMat1;N1;S9=52;draw;texMat0;") ==
          0);
    CHECK(g.texMatrixArg == nullptr && g.texMatrixEnabled == 0);
    // flags byte +0x0E bit 1 set: matrix left alone
    reinterpret_cast<uint8*>(uvMatrix)[0x0E] = 0x02;
    ClearLog();
    _rpMatFXOpenGLUVAnimRender(&g_inst, &g_texA, 0x04, &uv);
    CHECK(std::strcmp(g_log, "N1;S9=52;draw;") == 0);

    // ---- small functions -----------------------------------------
    g.maskResult = &g_texB;
    CHECK(_rpMatFXSetupBumpMapTexture(&g_texA, &g_texB) == &g_texB);
    CHECK(g.maskArgs[0] == &g_texA && g.maskArgs[1] == &g_texB);
    CHECK(_rpMatFXSetupDualRenderState(&dual,
                                       rwRENDERSTATESRCBLEND) == 1);
    CHECK(_rpMatFXSetupDualRenderState(nullptr,
                                       rwRENDERSTATENARENDERSTATE) ==
          1);

    // ---- all-in-one render callback ------------------------------
    // Capture dispatch by replacing the render globals.
    static int dispatch[8];
    static const void* dispatchData[8];
    static const void* dispatchEnv[8];
    auto fakeBump = [](RxOpenGLMeshInstanceData*, RwTexture*,
                       const RwUInt32, const void* d,
                       const void* e) {
        dispatch[1]++;
        dispatchData[1] = d;
        dispatchEnv[1] = e;
    };
    auto fakeEnv = [](RxOpenGLMeshInstanceData*, RwTexture*,
                      const RwUInt32, const void* d) {
        dispatch[2]++;
        dispatchData[2] = d;
    };
    auto fakeDual = [](RxOpenGLMeshInstanceData*, RwTexture*,
                       const RwUInt32, const void* d) {
        dispatch[4]++;
        dispatchData[4] = d;
    };
    auto fakeUV = [](RxOpenGLMeshInstanceData*, RwTexture*,
                     const RwUInt32, const void* d) {
        dispatch[5]++;
        dispatchData[5] = d;
    };
    _rpMatFXOpenGLBumpMapRender = fakeBump;
    _rpMatFXOpenGLEnvMapRender = fakeEnv;
    _rpMatFXOpenGLDualRender = fakeDual;
    _rpMatFXOpenGLUVAnimRender = fakeUV;

    // resEntry + header + 3 instances; material with plugin
    // data pointer at +0x20 (MatFXMaterialDataOffset).
    alignas(8) static char resStorage[0x30 + 4 + 3 * 0x58];
    std::memset(resStorage, 0, sizeof(resStorage));
    RwResEntry* resEntry =
        reinterpret_cast<RwResEntry*>(resStorage);
    RxOpenGLResEntryHeader* header =
        reinterpret_cast<RxOpenGLResEntryHeader*>(resEntry + 1);
    RxOpenGLMeshInstanceData* insts =
        reinterpret_cast<RxOpenGLMeshInstanceData*>(header + 1);
    alignas(8) static char matStorage[0x40];
    RpMaterial* material =
        reinterpret_cast<RpMaterial*>(matStorage);
    rpMatFXMaterialData matfx{};
    auto setupMesh = [&](int i, uint8 alpha, RwBool vertexAlpha,
                         rpMatFXMaterialData* data) {
        std::memset(matStorage, 0, sizeof(matStorage));
        material->texture = &g_texA;
        material->color.a = alpha;
        *reinterpret_cast<rpMatFXMaterialData**>(matStorage +
                                                 0x20) = data;
        insts[i].material = material;
        insts[i].vertexAlpha = vertexAlpha;
    };

    // mesh0 alpha 0 skipped; mesh1 opaque/no vertex alpha ->
    // vertex-alpha off + default (no matfx data); mesh2 bump
    header->numMeshes = 3;
    // materials are per-mesh in reality; emulate by swapping
    // between calls instead: use 1 mesh per call below.
    header->numMeshes = 1;
    _rwOpenGLLightingEnabled = 1;
    setupMesh(0, 0, 1, nullptr);
    ClearLog();
    _rpMatFXOpenGLAllInOneRenderCB(resEntry, nullptr, 0, 0x04);
    CHECK(g_log[0] == 0); // skipped entirely

    setupMesh(0, 0xFF, 0, nullptr);
    ClearLog();
    _rpMatFXOpenGLAllInOneRenderCB(resEntry, nullptr, 0, 0x04);
    CHECK(std::strcmp(g_log, "S12=0;lights;N1;S9=52;draw;") == 0);
    CHECK(g.lightsFlags == 0x04);

    // lighting off, colour-material on, flags without bit 3
    _rwOpenGLLightingEnabled = 0;
    _rwOpenGLColorMaterialEnabled = 7;
    setupMesh(0, 0x80, 1, nullptr);
    ClearLog();
    _rpMatFXOpenGLAllInOneRenderCB(resEntry, nullptr, 0, 0x04);
    CHECK(std::strcmp(g_log,
                      "S12=1;disb57;color4;N1;S9=52;draw;") == 0);
    CHECK(_rwOpenGLColorMaterialEnabled == 0);
    CHECK(g.color4fvArg == _rwOpenGLOpaqueBlack);
    // flags bit 3 suppresses the opaque-black colour
    ClearLog();
    _rpMatFXOpenGLAllInOneRenderCB(resEntry, nullptr, 0, 0x0C);
    CHECK(!LogHas("color4;"));

    // effect dispatch 1..6 (6 = DUALUV falls to default)
    for (int fx = 1; fx <= 6; fx++) {
        std::memset(dispatch, 0, sizeof(dispatch));
        matfx.flags = static_cast<RpMatFXMaterialFlags>(fx);
        setupMesh(0, 0xFF, 0, &matfx);
        g.drawCalls = 0;
        _rpMatFXOpenGLAllInOneRenderCB(resEntry, nullptr, 0, 0x04);
        if (fx <= 5) {
            CHECK(dispatch[fx == 3 ? 1 : fx] == 1);
            CHECK(dispatchData[fx == 3 ? 1 : fx] ==
                  &matfx.data[0].data);
            if (fx == 1)
                CHECK(dispatchEnv[1] == nullptr);
            if (fx == 3)
                CHECK(dispatchEnv[1] == &matfx.data[1].data);
        } else {
            CHECK(g.drawCalls == 1); // default render
        }
    }
    // flags 0 with data present -> default
    matfx.flags = rpMATFXEFFECTNULL;
    setupMesh(0, 0xFF, 0, &matfx);
    g.drawCalls = 0;
    _rpMatFXOpenGLAllInOneRenderCB(resEntry, nullptr, 0, 0x04);
    CHECK(g.drawCalls == 1);

    // multi-mesh stride: 3 opaque default meshes
    header->numMeshes = 3;
    for (int i = 0; i < 3; i++) {
        insts[i].material = material;
        insts[i].vertexAlpha = 0;
    }
    setupMesh(0, 0xFF, 0, nullptr);
    insts[1].material = material;
    insts[2].material = material;
    g.drawCalls = 0;
    _rpMatFXOpenGLAllInOneRenderCB(resEntry, nullptr, 0, 0x04);
    CHECK(g.drawCalls == 3);
    header->numMeshes = 0;
    g.drawCalls = 0;
    _rpMatFXOpenGLAllInOneRenderCB(resEntry, nullptr, 0, 0x04);
    CHECK(g.drawCalls == 0);

    if (failures == 0)
        std::printf("all EffectPipesMBR tests passed\n");
    return failures != 0;
}
