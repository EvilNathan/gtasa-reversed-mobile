// Host tests for RwRenderState (barstate.cpp). No device, no
// game process. Already-reversed externals get weak
// recording stubs up front (out-of-line) so this TU links
// standalone; not-yet-reversed externals get strong
// recording fakes with the original mangled names.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "../source/game/Renderer/RwRenderState.h"
#include "../source/game/Renderer/TextureDatabaseRuntime.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

static std::vector<std::string> g_log;
static void Log(const std::string& s) { g_log.push_back(s); }
static bool Logged(const std::string& s) {
    for (auto& e : g_log)
        if (e == s)
            return true;
    return false;
}
static int LogCount(const std::string& prefix) {
    int n = 0;
    for (auto& e : g_log)
        if (e.rfind(prefix, 0) == 0)
            n++;
    return n;
}
static void ClearLog() { g_log.clear(); }

// ---- weak stubs: already reversed --------------------------------
__attribute__((weak)) RwRwDeviceGlobals dgGGlobals = {};
__attribute__((weak)) int32 RasterExtOffset = 0x48;
__attribute__((weak)) RenderQueue* renderQueue = nullptr;
__attribute__((weak)) TDBArray<RwTexture*>
    TextureDatabaseRuntime::detailTextures;
__attribute__((weak)) RenderQueue::RenderQueue() {}
__attribute__((weak)) RenderQueue::~RenderQueue() {}
__attribute__((weak)) bool RenderQueue::Process() {
    Log("RQProcess");
    return true;
}
__attribute__((weak)) void RenderQueue::Flush() { Log("RQFlush"); }
__attribute__((weak)) void
TextureDatabaseRuntime::RenderingTextureEntry(
    TextureDatabaseEntry*) {
    Log("RenderingTextureEntry");
}
__attribute__((weak)) void emu_glClearColor(float, float, float,
                                             float) {
    Log("ClearColor");
}
__attribute__((weak)) void emu_glClearStencil(int32 v) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "ClearStencil %d", v);
    Log(buf);
}
__attribute__((weak)) void emu_glColor4f(float, float, float,
                                          float) {
    Log("Color4f");
}
__attribute__((weak)) void emu_glLightModelfv(uint32 pname,
                                               const float*) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "LightModelfv %x", pname);
    Log(buf);
}
__attribute__((weak)) void emu_glLightfv(uint32 light, uint32 pname,
                                          const float*) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "Lightfv %x %x", light, pname);
    Log(buf);
}
__attribute__((weak)) void emu_glMaterialfv(uint32 face,
                                             uint32 pname,
                                             const float*) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "Materialfv %x %x", face, pname);
    Log(buf);
}
__attribute__((weak)) void emu_glMatrixMode(uint32 mode) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "MatrixMode %x", mode);
    Log(buf);
}
__attribute__((weak)) void emu_glLoadIdentity() {
    Log("LoadIdentity");
}
static uint8 g_shareResource = 0;
__attribute__((weak)) uint8 emu_ArraysGetShareResource() {
    return g_shareResource;
}
__attribute__((weak)) void emu_SetCameraBasedNormals(uint8 v) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "CameraNormals %d", v);
    Log(buf);
}
__attribute__((weak)) void emu_DistanceFogSetEnabled(uint8 v) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "FogEnabled %d", v);
    Log(buf);
}
static float g_fogSetup[5];
__attribute__((weak)) void emu_DistanceFogSetup(float a, float b,
                                                 float c, float d,
                                                 float e) {
    g_fogSetup[0] = a; g_fogSetup[1] = b; g_fogSetup[2] = c;
    g_fogSetup[3] = d; g_fogSetup[4] = e;
    Log("FogSetup");
}
static int32 g_mobileEffect = 3;
__attribute__((weak)) int32 GetMobileEffectSetting() {
    return g_mobileEffect;
}

class FakeTexture : public RQTexture {
public:
    FakeTexture(bool mips)
        : RQTexture(TF_RGBA_8888, 64, 64, mips) {}
    void UploadMip(uint32, const void*) override {}
    void Select(uint32 stage) override {
        char buf[64];
        std::snprintf(buf, sizeof(buf), "Select %u", stage);
        Log(buf);
    }
};
__attribute__((weak)) RQTexture::~RQTexture() {}
__attribute__((weak)) void RQTexture::SetAniso(RQAnisoMode) {}
__attribute__((weak)) void RQTexture::SetWrap(RQWrapMode x,
                                               RQWrapMode y) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "SetWrap %d %d", x, y);
    Log(buf);
}
__attribute__((weak)) void RQTexture::SetMipMode(RQMipMode mode) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "SetMipMode %d", mode);
    Log(buf);
}

// ---- strong fakes: not yet reversed ------------------------------
void emu_glEnable(uint32 cap) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "Enable %x", cap);
    Log(buf);
}
void emu_glDisable(uint32 cap) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "Disable %x", cap);
    Log(buf);
}
void _rwOpenGLIm2DSetVertexFuncs(int32 a, int32 b, int32 c) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "Im2D %d %d %d", a, b, c);
    Log(buf);
}
static bool g_allowFog = true;
bool AllowDistanceFog() { return g_allowFog; }
void emu_TextureSetDetailTexture(void* tex, uint32 tiling) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "DetailTex %p %u", tex, tiling);
    Log(buf);
}
void emu_TexturingSetEnhancedDetail(uint8 v) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "EnhancedDetail %d", v);
    Log(buf);
}
void OS_MutexObtain(void*) { Log("MutexObtain"); }
void OS_MutexRelease(void*) { Log("MutexRelease"); }

// ---- fixtures ------------------------------------------------------
static char g_queueBuffer[0x10000];
static RenderQueue g_queue;
static int g_allocs = 0;
static int g_frees = 0;
static void* FakeMalloc(unsigned long size) {
    g_allocs++;
    return std::malloc(size);
}
static void FakeFree(void* p) {
    g_frees++;
    std::free(p);
}
static RwMemoryFunctions g_memFuncs = {FakeMalloc, FakeFree,
                                       nullptr, nullptr};
static uint8 g_camera[0xC0];

static void ResetQueue() {
    std::memset(static_cast<void*>(&g_queue), 0, sizeof(g_queue));
    std::memset(g_queueBuffer, 0x5A, sizeof(g_queueBuffer));
    g_queue.queueStart = g_queueBuffer;
    g_queue.queueEnd = g_queueBuffer + sizeof(g_queueBuffer);
    g_queue.renderPointer = g_queueBuffer;
    g_queue.mainPointer = g_queueBuffer;
    g_queue.mainWorkPointer = g_queueBuffer;
    renderQueue = &g_queue;
}
static int32 QueueWord(int index) {
    int32 v;
    std::memcpy(&v, g_queueBuffer + index * 4, 4);
    return v;
}
static int QueueWords() {
    return int(g_queue.mainPointer - g_queueBuffer) / 4;
}

// Raster with room for the plugin extension at +0x48.
struct TestRaster {
    uint8 bytes[0x48 + sizeof(_rwGlRasterExt)];
    RwRaster* raster() { return (RwRaster*)bytes; }
    _rwGlRasterExt* ext() {
        return (_rwGlRasterExt*)(bytes + 0x48);
    }
    void SetCFormat(uint8 v) { bytes[0x2E] = v; }
    void SetDbEntry(TextureDatabaseEntry* e) {
        std::memcpy(bytes + 0x38, &e, sizeof(e));
    }
    void SetPrivateFlags(uint16 v) {
        std::memcpy(bytes + 0x40, &v, sizeof(v));
    }
    TestRaster() { std::memset(bytes, 0, sizeof(bytes)); }
};

static void* IntVal(int32 v) {
    return reinterpret_cast<void*>(
        static_cast<uintptr_t>(static_cast<uint32>(v)));
}
static int32 GetState(RwRenderState state) {
    int32 v = -777;
    CHECK(_rwOpenGLGetRenderState(state, &v) == 1);
    return v;
}

int main() {
    ResetQueue();
    dgGGlobals.memFuncs = &g_memFuncs;
    dgGGlobals.curCamera = (RwCamera*)g_camera;
    std::memset(g_camera, 0, sizeof(g_camera));
    float camFar = 100.0f, camFog = 10.0f;
    std::memcpy(g_camera + 0xAC, &camFar, 4);
    std::memcpy(g_camera + 0xB0, &camFog, 4);

    // Initial state.
    ClearLog();
    _rwOpenGLSetInitialRenderState();
    CHECK(g_allocs == 4);
    CHECK(rwIsDepthWriteOn());
    CHECK(!rwIsAlphaBlendOn());
    CHECK(_rwOpenGLGetActiveTextureUnit() == 0);
    CHECK(GetState(rwRENDERSTATEZTESTENABLE) == 1);
    CHECK(GetState(rwRENDERSTATESHADEMODE) == 2);
    CHECK(GetState(rwRENDERSTATESRCBLEND) == 5);
    CHECK(GetState(rwRENDERSTATEDESTBLEND) == 6);
    CHECK(GetState(rwRENDERSTATETEXTUREADDRESS) == 1);
    CHECK(GetState(rwRENDERSTATETEXTUREFILTER) == 2);
    CHECK(GetState(rwRENDERSTATECULLMODE) == 2);
    CHECK(GetState(rwRENDERSTATETEXTUREPERSPECTIVE) == 1);
    RwRaster* cached = (RwRaster*)1;
    CHECK(_rwOpenGLGetRenderState(rwRENDERSTATETEXTURERASTER,
                                   &cached) == 1);
    CHECK(cached == nullptr);
    // Queued: depthWrite, depthFunc, blendFunc, enableBlend,
    // setCull — each committed (Process per command).
    CHECK(QueueWords() == 2 + 2 + 3 + 2 + 2);
    CHECK(QueueWord(0) == rqEnableDepthWrite && QueueWord(1) == 1);
    CHECK(QueueWord(2) == rqDepthFunc && QueueWord(3) == 3);
    CHECK(QueueWord(4) == rqBlendFunc && QueueWord(5) == 4 &&
          QueueWord(6) == 5);
    CHECK(QueueWord(7) == rqEnableBlend && QueueWord(8) == 0);
    CHECK(QueueWord(9) == rqSetCull && QueueWord(10) == 2);
    CHECK(LogCount("RQProcess") == 5);
    CHECK(Logged("Enable b71"));
    CHECK(Logged("Disable bc0"));
    CHECK(LogCount("Lightfv") == 24);
    CHECK(LogCount("Disable 400") == 8);
    CHECK(LogCount("Materialfv") == 3);
    CHECK(Logged("MatrixMode 1701"));
    CHECK(Logged("MatrixMode 1703"));
    CHECK(Logged("MatrixMode 1700"));

    // Active unit setter ignores its argument (quirk).
    _rwOpenGLSetActiveTextureUnit(3);
    CHECK(_rwOpenGLGetActiveTextureUnit() == 0);

    // Depth test/write transitions queue + Im2D funcs.
    ResetQueue();
    ClearLog();
    CHECK(_rwOpenGLSetRenderState(rwRENDERSTATEZTESTENABLE,
                                   IntVal(1)) == 1);
    CHECK(QueueWords() == 0); // unchanged: nothing queued
    CHECK(_rwOpenGLSetRenderState(rwRENDERSTATEZTESTENABLE,
                                   IntVal(0)) == 1);
    CHECK(QueueWord(0) == rqDepthFunc && QueueWord(1) == 7);
    CHECK(Logged("Im2D 0 1 0"));
    CHECK(_rwOpenGLSetRenderState(rwRENDERSTATEZWRITEENABLE,
                                   IntVal(0)) == 1);
    CHECK(!rwIsDepthWriteOn());
    CHECK(QueueWord(2) == rqEnableDepthWrite &&
          QueueWord(3) == 0);
    CHECK(Logged("Im2D 0 0 0"));
    _rwOpenGLSetRenderState(rwRENDERSTATEZTESTENABLE, IntVal(1));
    _rwOpenGLSetRenderState(rwRENDERSTATEZWRITEENABLE, IntVal(1));

    // Ignored / rejected states.
    CHECK(_rwOpenGLSetRenderState(rwRENDERSTATESHADEMODE,
                                   IntVal(1)) == 1);
    CHECK(GetState(rwRENDERSTATESHADEMODE) == 2);
    CHECK(_rwOpenGLSetRenderState(
              rwRENDERSTATEALPHATESTFUNCTION, IntVal(1)) == 1);
    CHECK(_rwOpenGLSetRenderState(rwRENDERSTATETEXTUREADDRESSU,
                                   IntVal(3)) == 0);
    CHECK(_rwOpenGLSetRenderState(rwRENDERSTATESTENCILENABLE,
                                   IntVal(1)) == 0);
    CHECK(_rwOpenGLSetRenderState((RwRenderState)31,
                                   IntVal(1)) == 0);
    CHECK(_rwOpenGLSetRenderState(rwRENDERSTATETEXTUREPERSPECTIVE,
                                   nullptr) == 0);
    CHECK(_rwOpenGLSetRenderState(rwRENDERSTATETEXTUREPERSPECTIVE,
                                   IntVal(9)) == 1);
    int32 dummy;
    CHECK(_rwOpenGLGetRenderState(rwRENDERSTATEBORDERCOLOR,
                                   &dummy) == 0);
    CHECK(_rwOpenGLGetRenderState(rwRENDERSTATEFOGDENSITY,
                                   &dummy) == 0);

    // Blend factors.
    ResetQueue();
    CHECK(_rwOpenGLSetRenderState(rwRENDERSTATESRCBLEND,
                                   IntVal(3)) == 0);
    CHECK(_rwOpenGLSetRenderState(rwRENDERSTATESRCBLEND,
                                   IntVal(0)) == 0);
    CHECK(_rwOpenGLSetRenderState(rwRENDERSTATESRCBLEND,
                                   IntVal(2)) == 1);
    CHECK(QueueWord(0) == rqBlendFunc && QueueWord(1) == 1 &&
          QueueWord(2) == 5);
    CHECK(_rwOpenGLSetRenderState(rwRENDERSTATEDESTBLEND,
                                   IntVal(9)) == 0);
    CHECK(_rwOpenGLSetRenderState(rwRENDERSTATEDESTBLEND,
                                   IntVal(2)) == 1);
    CHECK(QueueWord(3) == rqBlendFunc && QueueWord(4) == 1 &&
          QueueWord(5) == 1);
    ResetBlend();
    CHECK(GetState(rwRENDERSTATESRCBLEND) == 1);
    CHECK(GetState(rwRENDERSTATEDESTBLEND) == 1);
    CHECK(QueueWords() == 6); // ResetBlend queues nothing
    _rwOpenGLSetRenderState(rwRENDERSTATESRCBLEND, IntVal(5));
    _rwOpenGLSetRenderState(rwRENDERSTATEDESTBLEND, IntVal(6));

    // Cull mode.
    ResetQueue();
    CHECK(_rwOpenGLSetRenderState(rwRENDERSTATECULLMODE,
                                   IntVal(3)) == 1);
    CHECK(QueueWord(0) == rqSetCull && QueueWord(1) == 1);
    CHECK(_rwOpenGLSetRenderState(rwRENDERSTATECULLMODE,
                                   IntVal(2)) == 1);
    CHECK(QueueWord(2) == rqSetCull && QueueWord(3) == 2);

    // Texture address: U/V stored together; Get reports 0
    // when they differ (only reachable via direct writes,
    // here they stay equal).
    CHECK(_rwOpenGLSetRenderState(rwRENDERSTATETEXTUREADDRESS,
                                   IntVal(3)) == 1);
    CHECK(GetState(rwRENDERSTATETEXTUREADDRESS) == 3);

    // Vertex alpha enable/disable.
    ClearLog();
    CHECK(_rwOpenGLSetRenderState(
              rwRENDERSTATEVERTEXALPHAENABLE, IntVal(1)) == 1);
    CHECK(rwIsAlphaBlendOn());
    CHECK(Logged("Enable be2")); // lastTextureHadAlpha == 0
    CHECK(Logged("Im2D 1 1 1"));
    ClearLog();
    CHECK(_rwOpenGLSetRenderState(
              rwRENDERSTATEVERTEXALPHAENABLE, IntVal(1)) == 1);
    CHECK(!Logged("Im2D 1 1 1")); // already on: early out
    CHECK(_rwOpenGLSetRenderState(
              rwRENDERSTATEVERTEXALPHAENABLE, nullptr) == 1);
    CHECK(!rwIsAlphaBlendOn());
    CHECK(Logged("Color4f"));
    CHECK(Logged("Disable be2"));

    // Fog: colour stored, applied (b,g,r) on enable.
    CHECK(_rwOpenGLSetRenderState(rwRENDERSTATEFOGCOLOR,
                                   IntVal(0xFF804020)) == 1);
    CHECK(GetState(rwRENDERSTATEFOGCOLOR) ==
          (int32)0xFF804020);
    ClearLog();
    CHECK(_rwOpenGLSetRenderState(rwRENDERSTATEFOGENABLE,
                                   IntVal(1)) == 1);
    CHECK(Logged("FogEnabled 1"));
    CHECK(Logged("FogSetup"));
    CHECK(g_fogSetup[0] == 10.0f && g_fogSetup[1] == 100.0f);
    CHECK(g_fogSetup[2] == 0x80 / 255.0f); // b byte first
    CHECK(g_fogSetup[3] == 0x40 / 255.0f);
    CHECK(g_fogSetup[4] == 0x20 / 255.0f);
    CHECK(_rwOpenGLSetRenderState(rwRENDERSTATEFOGENABLE,
                                   nullptr) == 1);
    CHECK(Logged("FogEnabled 0"));

    // Stencil clear.
    ClearLog();
    RwOpenGLSetStencilClear(7);
    CHECK(RwOpenGLGetStencilClear() == 7);
    CHECK(Logged("ClearStencil 7"));
    RwOpenGLSetStencilClear(7);
    CHECK(LogCount("ClearStencil") == 1); // unchanged: no call

    // Texture raster binding with an RQTexture.
    TestRaster tr;
    FakeTexture fakeTex(true);
    tr.ext()->tex = &fakeTex;
    tr.SetCFormat(0x86); // alpha nibble 6, sign bit set
    ClearLog();
    CHECK(_rwOpenGLSetRenderState(rwRENDERSTATETEXTURERASTER,
                                   tr.raster()) == 1);
    CHECK(Logged("Enable de1"));
    CHECK(Logged("Select 0"));
    CHECK(Logged("SetWrap 1 1")); // address mode 3 == clamp
    // cFormat & 0xF == 6: no alpha -> alpha test + blend off.
    CHECK(Logged("Disable be2"));
    CHECK(Logged("Disable bc0"));
    CHECK(_rwOpenGLGetRenderState(rwRENDERSTATETEXTURERASTER,
                                   &cached) == 1);
    CHECK(cached == tr.raster());
    // Rebinding the same raster is a no-op.
    ClearLog();
    CHECK(_rwOpenGLSetRenderState(rwRENDERSTATETEXTURERASTER,
                                   tr.raster()) == 1);
    CHECK(g_log.empty());
    // NoExtras ignores non-texture states.
    CHECK(_rwOpenGLSetRenderStateNoExtras(
              rwRENDERSTATEZTESTENABLE, nullptr) == 1);
    CHECK(GetState(rwRENDERSTATEZTESTENABLE) == 1);

    // Texture filter: sign-bit cFormat keeps the value.
    ClearLog();
    CHECK(_rwOpenGLSetRenderState(rwRENDERSTATETEXTUREFILTER,
                                   IntVal(6)) == 1);
    CHECK(Logged("SetMipMode 2"));
    CHECK(GetState(rwRENDERSTATETEXTUREFILTER) == 6);
    CHECK(_rwOpenGLSetRenderState(rwRENDERSTATETEXTUREFILTER,
                                   IntVal(7)) == 0);
    // Non-negative cFormat remaps 5/6 -> 2, 3/4 -> 1.
    tr.SetCFormat(0x06);
    CHECK(_rwOpenGLSetRenderState(rwRENDERSTATETEXTUREFILTER,
                                   IntVal(5)) == 1);
    CHECK(GetState(rwRENDERSTATETEXTUREFILTER) == 2);
    CHECK(_rwOpenGLSetRenderState(rwRENDERSTATETEXTUREFILTER,
                                   IntVal(4)) == 1);
    CHECK(GetState(rwRENDERSTATETEXTUREFILTER) == 1);

    // Unbind.
    ClearLog();
    CHECK(_rwOpenGLSetRenderState(rwRENDERSTATETEXTURERASTER,
                                   nullptr) == 1);
    CHECK(Logged("Disable de1"));
    CHECK(Logged("Disable bc0"));
    ClearLog();
    CHECK(_rwOpenGLSetRenderState(rwRENDERSTATETEXTURERASTER,
                                   nullptr) == 1);
    CHECK(g_log.empty()); // already unbound

    // _rwGLHandleBlend via dbEntry alphaFormat.
    TextureDatabaseEntry entry;
    std::memset(&entry, 0, sizeof(entry));
    TestRaster tr2;
    tr2.SetDbEntry(&entry);
    entry.alphaFormat = 2;
    ClearLog();
    _rwGLHandleBlend(tr2.raster());
    CHECK(Logged("Enable be2")); // last = 1, blending off
    CHECK(Logged("Enable bc0")); // hasAlpha
    entry.alphaFormat = 0;
    ClearLog();
    _rwGLHandleBlend(tr2.raster());
    CHECK(Logged("Disable be2"));
    CHECK(Logged("Disable bc0"));

    // Invalidate cached texture.
    _rwOpenGLSetRenderState(rwRENDERSTATETEXTURERASTER,
                             tr.raster());
    _rwOpenGLInvalidateRStateCachedTexture();
    CHECK(_rwOpenGLGetRenderState(rwRENDERSTATETEXTURERASTER,
                                   &cached) == 1);
    CHECK(cached == nullptr);

    // HandleForceZOff / HandleDecalZ transitions.
    ResetQueue();
    HandleForceZOff(0x10);
    CHECK(textureForceZOff == 1);
    CHECK(QueueWord(0) == rqEnableDepthWrite &&
          QueueWord(1) == 0);
    HandleForceZOff(0x10);
    CHECK(QueueWords() == 2); // no transition
    HandleForceZOff(0);
    CHECK(textureForceZOff == 0);
    CHECK(QueueWord(2) == rqEnableDepthWrite &&
          QueueWord(3) == 1);
    ResetQueue();
    HandleDecalZ(0x200);
    CHECK(textureDecalZ == 1);
    CHECK(QueueWord(0) == rqSetZBias && QueueWord(1) == 1);
    CHECK(QueueWord(2) == rqSetCull && QueueWord(3) == 2);
    HandleDecalZ(0);
    CHECK(textureDecalZ == 0);
    CHECK(QueueWord(4) == rqSetZBias && QueueWord(5) == 0);
    CHECK(QueueWord(6) == rqSetCull && QueueWord(7) == 2);

    // HandleTextureEnhancements: flag-driven toggles.
    TestRaster tr3;
    tr3.SetPrivateFlags(0x80 | 0x20 | 0x400);
    ClearLog();
    HandleTextureEnhancements(tr3.raster());
    CHECK(textureEnhanced == 1);
    CHECK(textureCameraNormals == 1);
    CHECK(Logged("EnhancedDetail 1"));
    CHECK(Logged("CameraNormals 1"));
    CHECK(Logged("Disable bc0")); // 0x400 bit
    tr3.SetPrivateFlags(0);
    HandleTextureEnhancements(tr3.raster());
    CHECK(textureEnhanced == 0);
    CHECK(textureCameraNormals == 0);
    CHECK(Logged("EnhancedDetail 0"));
    CHECK(Logged("CameraNormals 0"));

    // Detail texture path.
    RwTexture detailTex;
    std::memset(&detailTex, 0, sizeof(detailTex));
    TestRaster detailRaster;
    FakeTexture detailFake(false);
    detailRaster.ext()->tex = &detailFake;
    detailTex.raster = detailRaster.raster();
    RwTexture* detailPtr = &detailTex;
    TextureDatabaseRuntime::detailTextures.dataPtr = &detailPtr;
    TextureDatabaseRuntime::detailTextures.numEntries = 1;
    TextureDatabaseEntry entry2;
    std::memset(&entry2, 0, sizeof(entry2));
    entry2.flags = 0x20;
    entry2.detailTexture = 1;
    entry2.detailTiling = 4;
    TestRaster tr4;
    tr4.SetDbEntry(&entry2);
    tr4.SetPrivateFlags(0x40);
    ClearLog();
    HandleTextureEnhancements(tr4.raster());
    CHECK(textureDetail == 1);
    CHECK(LogCount("DetailTex") == 1);
    CHECK(Logged(std::string("DetailTex ") +
                 [&] {
                     char buf[64];
                     std::snprintf(buf, sizeof(buf), "%p 4",
                                   (void*)&detailFake);
                     return std::string(buf);
                 }()));
    // Clearing via a raster without the detail bit.
    tr4.SetPrivateFlags(0);
    HandleTextureEnhancements(tr4.raster());
    CHECK(textureDetail == 0);
    TextureDatabaseRuntime::detailTextures.dataPtr = nullptr;
    TextureDatabaseRuntime::detailTextures.numEntries = 0;

    // Null raster: clears enhanced/normals, decal off, but
    // leaves textureDetail alone (quirk).
    textureDetail = 1;
    textureEnhanced = 1;
    HandleTextureEnhancements(nullptr);
    CHECK(textureEnhanced == 0);
    CHECK(textureDetail == 1);
    textureDetail = 0;

    // Close frees the four arrays exactly once.
    int freesBefore = g_frees;
    _rwOpenGLRenderStateClose();
    CHECK(g_frees == freesBefore + 4);
    _rwOpenGLRenderStateClose();
    CHECK(g_frees == freesBefore + 4);

    if (failures == 0)
        std::printf("all RwRenderState tests passed\n");
    return failures ? 1 : 0;
}
