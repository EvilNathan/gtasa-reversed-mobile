// Host tests for BaIntoGl (baintogl.cpp). No device, no game
// process. Already-reversed externals get weak recording
// stubs up front (out-of-line) so this TU links standalone;
// not-yet-reversed externals get strong recording fakes with
// the original mangled names.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "../source/game/Renderer/BaIntoGl.h"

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

// ---- weak stubs: already reversed --------------------------------
struct RwFrame;
struct RwMatrixTag;
static float g_ltm[16] = {1, 0, 0, 0, 0, 1, 0, 0,
                          0, 0, 1, 0, 10, 20, 30, 1};
__attribute__((weak)) RwMatrixTag* RwFrameGetLTM(RwFrame*) {
    return (RwMatrixTag*)g_ltm;
}
__attribute__((weak)) uint8* RwRasterLock(RwRaster* r, uint8,
                                          int32 mode) {
    Log("RwRasterLock");
    uint8* pixels = nullptr;
    _rwOpenGLRasterLock(&pixels, r, mode);
    return pixels;
}
__attribute__((weak)) RwRaster* RwRasterUnlock(RwRaster* r) {
    Log("RwRasterUnlock");
    _rwOpenGLRasterUnlock(nullptr, r, 0);
    return r;
}
__attribute__((weak)) void emu_glMatrixMode(uint32 mode) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "MatrixMode %x", mode);
    Log(buf);
}
__attribute__((weak)) void emu_glLoadIdentity() { Log("LoadIdentity"); }
static float g_lastMatrix[16];
__attribute__((weak)) void emu_glMultMatrixf(const float* m) {
    std::memcpy(g_lastMatrix, m, sizeof(g_lastMatrix));
    Log("MultMatrixf");
}
static double g_frustum[6];
__attribute__((weak)) void emu_glFrustum(double l, double r, double b,
                                         double t, double n, double f) {
    g_frustum[0] = l; g_frustum[1] = r; g_frustum[2] = b;
    g_frustum[3] = t; g_frustum[4] = n; g_frustum[5] = f;
    Log("Frustum");
}
__attribute__((weak)) void emu_glOrtho(double, double, double, double,
                                       double, double) {
    Log("Ortho");
}
__attribute__((weak)) void emu_glViewport(int32, int32, int32 w,
                                          int32 h) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "Viewport %dx%d", w, h);
    Log(buf);
}
__attribute__((weak)) void emu_glClear(uint32 mask) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "Clear %x", mask);
    Log(buf);
}
__attribute__((weak)) void emu_glClearColor(float r, float g, float b,
                                            float a) {
    char buf[96];
    std::snprintf(buf, sizeof(buf), "ClearColor %g %g %g %g", r, g, b, a);
    Log(buf);
}
__attribute__((weak)) void emu_glScissor(int32 x, int32 y, int32 w,
                                         int32 h) {
    char buf[96];
    std::snprintf(buf, sizeof(buf), "Scissor %d %d %d %d", x, y, w, h);
    Log(buf);
}
__attribute__((weak)) void OS_MutexObtain(void*) { Log("MutexObtain"); }
__attribute__((weak)) void OS_MutexRelease(void*) { Log("MutexRelease"); }

__attribute__((weak)) RenderQueue* renderQueue = nullptr;
__attribute__((weak)) RQRenderTarget* RQRenderTarget::selected = nullptr;
__attribute__((weak)) bool RenderQueue::Process() { Log("RQProcess"); return true; }
__attribute__((weak)) void RenderQueue::Flush() { Log("RQFlush"); }

class FakeTexture : public RQTexture {
public:
    FakeTexture(RQTextureFormat f, uint32 w, uint32 h, bool mips)
        : RQTexture(f, w, h, mips) {}
    void UploadMip(uint32 mip, const void* data) override {
        char buf[64];
        std::snprintf(buf, sizeof(buf), "UploadMip %u %02x", mip,
                      data ? ((const uint8*)data)[0] : 0);
        Log(buf);
    }
    void Select(uint32) override {}
};
__attribute__((weak)) RQTexture::~RQTexture() {}
__attribute__((weak)) void RQTexture::SetAniso(RQAnisoMode) {}
__attribute__((weak)) void RQTexture::SetWrap(RQWrapMode, RQWrapMode) {
    Log("SetWrap");
}
__attribute__((weak)) void RQTexture::SetMipMode(RQMipMode) {}
__attribute__((weak)) uint32 RQTexture::GetNumComponents() const {
    return format == TF_RGB_888 ? 3 : 4;
}
__attribute__((weak)) RQTexture* RQTexture::Create(
    RQTextureFormat f, uint32 w, uint32 h, bool mips) {
    char buf[96];
    std::snprintf(buf, sizeof(buf), "TexCreate %d %ux%u %d", f, w, h,
                  mips);
    Log(buf);
    return new FakeTexture(f, w, h, mips);
}
__attribute__((weak)) void RQTexture::Delete(RQTexture* tex) {
    Log("TexDelete");
    delete tex;
}

static RQRenderTarget* g_fakeTarget = nullptr;
__attribute__((weak)) RQRenderTarget* RQRenderTarget::Create(
    uint32 w, uint32 h, RQTargetColorType color,
    RQTargetDepthType depth) {
    char buf[96];
    std::snprintf(buf, sizeof(buf), "RTCreate %ux%u %d %d", w, h, color,
                  depth);
    Log(buf);
    g_fakeTarget = (RQRenderTarget*)std::calloc(1, sizeof(RQRenderTarget));
    // targetTexture at +0x00
    *(RQTexture**)g_fakeTarget =
        new FakeTexture(TF_RGBA_8888, w, h, false);
    return g_fakeTarget;
}
__attribute__((weak)) void RQRenderTarget::Delete(RQRenderTarget* t) {
    Log("RTDelete");
    if (t == g_fakeTarget) {
        delete *(RQTexture**)t;
        std::free(t);
        g_fakeTarget = nullptr;
    }
}
static bool g_selectSawNullCamera = false;
__attribute__((weak)) void RQRenderTarget::Select(RQRenderTarget* t,
                                                  bool) {
    Log(t ? "RTSelect" : "RTSelectNull");
    g_selectSawNullCamera = dgGGlobals.curCamera == nullptr;
    selected = t;
}
__attribute__((weak)) void RQRenderTarget::Viewport(int32, int32,
                                                    uint32 w, uint32 h) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "RTViewport %ux%u", w, h);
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
void emu_glReadPixels(int32, int32 y, int32 w, int32, uint32, uint32,
                      void* pixels) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "ReadPixels y=%d", y);
    Log(buf);
    std::memset(pixels, 0x40 + y, w * 4);
}
static int32 g_lastError = 0;
int32 _rwerror(int32 code, ...) {
    g_lastError = code;
    return code;
}
void RwErrorSet(RwError* error) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "RwErrorSet %x",
                  (uint32)error->errorCode);
    Log(buf);
}
enum RwRenderState : int32;
static int32 g_state21 = 0;
static int32 g_state8 = 0;
static void* g_stateRaster = nullptr;
RwBool _rwOpenGLGetRenderState(RwRenderState state, void* value) {
    if ((int32)state == 1)
        *(void**)value = g_stateRaster;
    else if ((int32)state == 21)
        *(int32*)value = g_state21;
    else if ((int32)state == 8)
        *(int32*)value = g_state8;
    return 1;
}
RwBool _rwOpenGLSetRenderState(RwRenderState state, void* value) {
    if ((int32)state == 1)
        g_stateRaster = value;
    Log("SetRenderState");
    return 1;
}
RwBool _rwOpenGLDescribeMipLevel(int32 level, int32 w, int32 h,
                                 int32 bpp, int32* outW, int32* outH,
                                 int32* outStride) {
    *outW = w >> level ? w >> level : 1;
    *outH = h >> level ? h >> level : 1;
    *outStride = *outW * bpp;
    return 1;
}
int32 _rwOpenGLDetermineMaxMipLevel(int32 w, int32 h) {
    int32 level = 0;
    while (w > 1 || h > 1) {
        w /= 2; h /= 2; ++level;
    }
    return level;
}
int32 _rwOpenGLGetEngineWindowHeight() { return 600; }
static int32 g_zDepth = 24;
int32 _rwOpenGLGetEngineZBufferDepth() { return g_zDepth; }

// ---- fixtures ------------------------------------------------------
static RwMemoryFunctions g_memFuncs;
static int g_allocs = 0;
static int g_frees = 0;
static void* FakeMalloc(size_t size) {
    ++g_allocs;
    return std::calloc(1, size ? size : 1);
}
static void FakeFree(void* p) {
    ++g_frees;
    std::free(p);
}

struct RasterFixture {
    alignas(16) uint8 storage[0x48 + 0x28];
    RwRaster* r;
    _rwGlRasterExt* ext;
    RasterFixture(int32 w, int32 h) {
        std::memset(storage, 0, sizeof(storage));
        r = (RwRaster*)storage;
        r->parent = r;
        r->width = w;
        r->height = h;
        ext = (_rwGlRasterExt*)(storage + 0x48);
    }
    uint8& cType() { return storage[0x2C]; }
    uint8& cFlags() { return storage[0x2D]; }
    uint8& cFormat() { return storage[0x2E]; }
    uint16& privateFlags() { return *(uint16*)(storage + 0x40); }
};

int main() {
    RasterExtOffset = 0x48;
    g_memFuncs.rwmalloc = FakeMalloc;
    g_memFuncs.rwfree = FakeFree;
    dgGGlobals.memFuncs = &g_memFuncs;
    dgGGlobals.curCamera = nullptr;

    // GetRQFormatForRaster table + fallback.
    {
        RasterFixture f(4, 4);
        const RQTextureFormat want[6] = {TF_RGBA_5551, TF_RGB_565,
                                         TF_RGBA_4444, TF_RGBA_8888,
                                         TF_RGBA_8888, TF_RGB_888};
        for (int i = 0; i < 6; ++i) {
            f.cFormat() = (uint8)(i + 1);
            CHECK(GetRQFormatForRaster(f.r) == want[i]);
        }
        f.cFormat() = 0;
        CHECK(GetRQFormatForRaster(f.r) == TF_RGBA_8888);
        f.cFormat() = 0x17;
        CHECK(GetRQFormatForRaster(f.r) == TF_RGBA_8888);
    }

    // NextPowerOf2 / Open / Close / palette / device handle.
    CHECK(_rwOpenGLNextPowerOf2(0) == 0);
    CHECK(_rwOpenGLNextPowerOf2(1) == 1);
    CHECK(_rwOpenGLNextPowerOf2(3) == 4);
    CHECK(_rwOpenGLNextPowerOf2(16) == 16);
    CHECK(_rwOpenGLNextPowerOf2(17) == 32);
    CHECK(_rwOpenGLOpen() == 1);
    _rwOpenGLClose();
    CHECK(_rwOpenGLRasterLockPalette(nullptr, nullptr, 0) == 0);
    CHECK(_rwOpenGLRasterUnlockPalette(nullptr, nullptr, 0) == 1);
    CHECK(_rwDeviceGetHandle() == _rwDeviceGetHandle());
    CHECK(_rwDeviceGetHandle()->gammaCorrection == 1.0f);
    CHECK(_rwDeviceGetHandle()->zBufferFar == 1.0f);

    // GetRasterFormat: texture, z-buffer, error mutation quirk.
    {
        RasterFixture f(8, 8);
        CHECK(_rwOpenGLGetRasterFormat(nullptr, f.r, 4 | 0x500) == 1);
        CHECK(f.cType() == 4 && f.cFormat() == 5 && f.r->depth == 24);
        CHECK(_rwOpenGLGetRasterFormat(nullptr, f.r, 4 | 0x600) == 1);
        CHECK(f.r->depth == 24 && f.cFormat() == 6);
        CHECK(_rwOpenGLGetRasterFormat(nullptr, f.r, 1) == 1);
        CHECK(f.cFormat() == 8 && f.r->depth == 24); // g_zDepth
        g_zDepth = 16;
        CHECK(_rwOpenGLGetRasterFormat(nullptr, f.r, 1 | 0x700) == 1);
        CHECK(f.r->depth == 16);
        g_zDepth = 24;
        f.cFormat() = 9;
        CHECK(_rwOpenGLGetRasterFormat(nullptr, f.r, 0 | 0x600) == 0);
        CHECK(f.cType() == 0);      // mutated before validation
        CHECK(f.cFormat() == 9);    // not written on failure
        CHECK(g_lastError == (int32)0x8000000D);
        CHECK(_rwOpenGLGetRasterFormat(nullptr, f.r, 3 | 0x1234) == 1);
        CHECK(f.cFormat() == 0x12); // type 3: format passthrough
    }

    // RasterCreate texture + lock/unlock upload with mips.
    {
        g_log.clear();
        RasterFixture f(4, 4);
        RwRasterSetKeepCPU(true);
        CHECK(keepingCPU);
        CHECK(_rwOpenGLRasterCreate(nullptr, f.r,
                                    4 | 0x1500) == 1); // cFormat 0x15
        CHECK(f.r->depth == 32 && f.r->stride == 4); // stride quirk
        CHECK(f.privateFlags() & 0x100); // keepingCPU
        RwRasterSetKeepCPU(false);
        uint8* pixels = nullptr;
        CHECK(_rwOpenGLRasterLock(&pixels, f.r, 1) == 1);
        CHECK(pixels != nullptr && pixels == f.r->cpPixels);
        CHECK(f.privateFlags() & 4); // mode bit 0 -> flag 4
        std::memset(pixels, 0x80, 64);
        CHECK(_rwOpenGLRasterUnlock(nullptr, f.r, 0) == 1);
        CHECK(Logged("TexCreate 0 4x4 1"));
        CHECK(LogCount("UploadMip") == 3); // 4x4, 2x2, 1x1
        CHECK(f.r->cpPixels == pixels);    // kept (keepCPU flag)
        CHECK(!(f.privateFlags() & 6));
        // Destroy frees pixels + texture.
        int freesBefore = g_frees;
        CHECK(_rwOpenGLRasterDestroy(nullptr, f.r, 0) == 1);
        CHECK(Logged("TexDelete"));
        CHECK(g_frees == freesBefore + 1);
        CHECK(f.ext->tex == nullptr);
    }

    // RasterCreate camera type makes a render target.
    {
        g_log.clear();
        RasterFixture f(64, 32);
        CHECK(_rwOpenGLRasterCreate(nullptr, f.r, 5 | 0x500) == 1);
        CHECK(Logged("RTCreate 64x32 0 1"));
        CHECK(f.ext->rt != nullptr && f.ext->tex != nullptr);
        CHECK(f.r->depth == 32 && f.r->stride == 64);
        CHECK(_rwOpenGLRasterDestroy(nullptr, f.r, 0) == 1);
        CHECK(Logged("RTDelete"));
    }

    // Zero-size create quirk.
    {
        RasterFixture f(0, 0);
        f.r->depth = 0;
        CHECK(_rwOpenGLRasterCreate(nullptr, f.r, 4 | 0x500) == 1);
        CHECK(f.cFlags() == 0x80 && f.r->stride == 0);
        CHECK(f.r->depth == 24); // set by GetRasterFormat
    }

    // Camera raster lock readback + unlock refcount.
    {
        g_log.clear();
        RasterFixture f(2, 2);
        CHECK(_rwOpenGLRasterCreate(nullptr, f.r, 2 | 0x500) == 1);
        uint8* pixels = nullptr;
        CHECK(_rwOpenGLRasterLock(&pixels, f.r, 2) == 1);
        CHECK(LogCount("ReadPixels") == 2);
        CHECK(Logged("ReadPixels y=1")); // bottom-up
        CHECK(pixels[0] == 0x41);        // row y=1 first
        CHECK(f.privateFlags() & 2);     // mode bit 1 -> flag 2
        CHECK(f.ext->lockRefCount == 1);
        // Second lock fails while pixels exist (quirk).
        uint8* again = nullptr;
        CHECK(_rwOpenGLRasterLock(&again, f.r, 2) == 0);
        CHECK(_rwOpenGLRasterUnlock(nullptr, f.r, 0) == 1);
        CHECK(f.ext->lockRefCount == 0);
        CHECK(f.r->cpPixels == nullptr);
        CHECK(Logged("Ortho"));
    }

    // Sub-raster copy + type-0 lock/unlock; texture set raster.
    {
        g_log.clear();
        RasterFixture parent(8, 8), sub(8, 8);
        parent.r->depth = 32;
        parent.r->stride = 32;
        parent.cType() = 0;
        parent.cFormat() = 5;
        sub.r->parent = parent.r;
        CHECK(_rwOpenGLRasterSubRaster(sub.r, parent.r, 0) == 1);
        CHECK(sub.r->stride == 32 && sub.cFormat() == 5);
        CHECK(Logged("RwRasterLock") && Logged("RwRasterUnlock"));
        void* slot = nullptr;
        CHECK(_rwOpenGLTextureSetRaster(&slot, sub.r, 0) == 1);
        CHECK(slot == sub.r);
        int32 levels = 0;
        CHECK(_rwOpenGLRasterGetMipLevels(&levels, parent.r, 0) == 1);
        CHECK(levels == 3);
    }

    // Camera begin/end/clear.
    {
        g_log.clear();
        alignas(16) static uint8 camStorage[0x1B0];
        std::memset(camStorage, 0, sizeof(camStorage));
        RasterFixture fb(320, 240);
        CHECK(_rwOpenGLRasterCreate(nullptr, fb.r, 5 | 0x500) == 1);
        *(RwRaster**)(camStorage + 0x80) = fb.r;
        *(int32*)(camStorage + 0x28) = 1; // perspective
        *(float*)(camStorage + 0x90) = 0.5f;
        *(float*)(camStorage + 0x94) = 0.25f;
        *(float*)(camStorage + 0xA0) = 0.0f;
        *(float*)(camStorage + 0xA4) = 0.0f;
        *(float*)(camStorage + 0xA8) = 0.1f;
        *(float*)(camStorage + 0xAC) = 100.0f;
        CHECK(_rwOpenGLCameraBeginUpdate(nullptr, camStorage, 0) == 1);
        CHECK(dgGGlobals.curCamera == (RwCamera*)camStorage);
        CHECK(Logged("RTSelect"));
        CHECK(Logged("RTViewport 320x240"));
        CHECK(Logged("Frustum"));
        CHECK(g_frustum[4] == (double)0.1f);
        CHECK(g_lastMatrix[12] == 10.0f);  // right . pos
        CHECK(g_lastMatrix[13] == -20.0f); // -(up . pos)
        CHECK(g_lastMatrix[14] == 30.0f);  // at . pos

        // Clear with depth+stencil, z-write off: queue commands.
        alignas(16) static uint8 queueStorage[sizeof(RenderQueue)];
        std::memset(queueStorage, 0, sizeof(queueStorage));
        renderQueue = (RenderQueue*)queueStorage;
        static char queueBuffer[0x2000];
        renderQueue->queueStart = queueBuffer;
        renderQueue->queueEnd = queueBuffer + sizeof(queueBuffer);
        renderQueue->mainPointer = queueBuffer;
        renderQueue->mainWorkPointer = queueBuffer;
        renderQueue->multiThread = true;
        g_state21 = 1;
        g_state8 = 0;
        uint8 color[4] = {255, 128, 0, 255};
        CHECK(_rwOpenGLCameraClear(camStorage, color, 7) == 1);
        CHECK(Logged("ClearColor 1 0.501961 0 1"));
        CHECK(Logged("Clear 4500"));
        CHECK(Logged("Disable b90"));
        CHECK(Logged("Enable b90"));
        CHECK(*(uint32*)queueBuffer == rqEnableDepthWrite);
        CHECK(*(uint32*)(queueBuffer + 4) == 1);
        CHECK(*(uint32*)(queueBuffer + 8) == rqEnableDepthWrite);
        CHECK(*(uint32*)(queueBuffer + 12) == 0);
        renderQueue = nullptr;

        g_selectSawNullCamera = false;
        CHECK(_rwOpenGLCameraEndUpdate(nullptr, camStorage, 0) == 1);
        CHECK(g_selectSawNullCamera);
        CHECK(dgGGlobals.curCamera == nullptr);
        CHECK(_rwOpenGLRasterDestroy(nullptr, fb.r, 0) == 1);
    }

    if (failures == 0)
        std::printf("test_ba_into_gl: all checks passed\n");
    return failures ? 1 : 0;
}
