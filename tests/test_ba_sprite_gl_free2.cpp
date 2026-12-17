// Host tests for BaSpriteGlFree2 (basprigl.cpp statics,
// reversed, not device-verified). Already-reversed externals
// get weak recording stubs; the functions under test are the
// strong definitions in BaSpriteGlFree2.cpp. No libc/libm/
// std::/vtable stubs, no vptr asserts.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "../source/game/Renderer/BaSpriteGlFree2.h"

static int failures = 0;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            ++failures;                                            \
        }                                                          \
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
            ++n;
    return n;
}

// ---- weak stubs: already reversed elsewhere -------------------
__attribute__((weak)) int32 RasterExtOffset = 0x48;
__attribute__((weak)) RenderQueue* renderQueue = nullptr;
__attribute__((weak)) bool RenderQueue::Process() {
    Log("RQProcess");
    return true;
}
__attribute__((weak)) void RenderQueue::Flush() { Log("RQFlush"); }
__attribute__((weak)) uint32 _rwOpenGLNextPowerOf2(uint32 v) {
    uint32 p = 1;
    while (p < v)
        p <<= 1;
    return p;
}
static RwRaster* g_lockFail = nullptr;
__attribute__((weak)) uint8* RwRasterLock(RwRaster* r, uint8 level,
                                          int32 mode) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "Lock %p %u %d", (void*)r,
                  level, mode);
    Log(buf);
    return r == g_lockFail ? nullptr : r->cpPixels;
}
__attribute__((weak)) RwRaster* RwRasterUnlock(RwRaster* r) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "Unlock %p", (void*)r);
    Log(buf);
    return r;
}
static RwRaster* g_paletteFail = nullptr;
__attribute__((weak)) uint8* RwRasterLockPalette(RwRaster* r,
                                                 int32 mode) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "LockPalette %p %d", (void*)r,
                  mode);
    Log(buf);
    return r == g_paletteFail ? nullptr : (uint8*)1;
}
__attribute__((weak)) RwRaster* RwRasterUnlockPalette(RwRaster* r) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "UnlockPalette %p", (void*)r);
    Log(buf);
    return r;
}
__attribute__((weak)) void OS_MutexObtain(void*) { Log("MutexObtain"); }
__attribute__((weak)) void OS_MutexRelease(void*) {
    Log("MutexRelease");
}
__attribute__((weak)) void emu_glMatrixMode(uint32 mode) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "MatrixMode %x", mode);
    Log(buf);
}
__attribute__((weak)) void emu_glLoadIdentity() { Log("LoadIdentity"); }
__attribute__((weak)) void emu_glEnable(uint32 cap) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "Enable %x", cap);
    Log(buf);
}
__attribute__((weak)) void emu_glDisable(uint32 cap) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "Disable %x", cap);
    Log(buf);
}
__attribute__((weak)) void emu_glViewport(int32 x, int32 y, int32 w,
                                          int32 h) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "Viewport %d %d %d %d", x, y, w,
                  h);
    Log(buf);
}
__attribute__((weak)) void emu_glBegin(uint32 mode) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "Begin %u", mode);
    Log(buf);
}
__attribute__((weak)) void emu_glEnd() { Log("End"); }
__attribute__((weak)) void emu_glColor4f(float r, float g, float b,
                                         float a) {
    char buf[96];
    std::snprintf(buf, sizeof(buf), "Color %.4g %.4g %.4g %.4g", r, g,
                  b, a);
    Log(buf);
}
__attribute__((weak)) void emu_glTexCoord2f(float u, float v) {
    char buf[96];
    std::snprintf(buf, sizeof(buf), "TexCoord %.4g %.4g", u, v);
    Log(buf);
}
__attribute__((weak)) void emu_glVertex2f(float x, float y) {
    char buf[96];
    std::snprintf(buf, sizeof(buf), "Vertex %.4g %.4g", x, y);
    Log(buf);
}

class FakeTexture : public RQTexture {
public:
    FakeTexture() : RQTexture(TF_RGBA_8888, 64, 64, false) {}
    void UploadMip(uint32, const void*) override {}
    void Select(uint32 stage) override {
        char buf[64];
        std::snprintf(buf, sizeof(buf), "TexSelect %u", stage);
        Log(buf);
    }
};
__attribute__((weak)) RQTexture::~RQTexture() {}
__attribute__((weak)) void RQTexture::SetAniso(RQAnisoMode) {}
__attribute__((weak)) void RQTexture::SetWrap(RQWrapMode, RQWrapMode) {}
__attribute__((weak)) void RQTexture::SetMipMode(RQMipMode) {}

// ---- fixtures ---------------------------------------------------
struct RasterStorage {
    RwRaster raster;
    _rwGlRasterExt ext;
};
static RasterStorage* MakeRaster(int32 w, int32 h, int32 stride,
                                 uint8 type, uint8 format,
                                 uint8* pixels = nullptr) {
    RasterStorage* s =
        (RasterStorage*)std::calloc(1, sizeof(RasterStorage));
    s->raster.parent = &s->raster;
    s->raster.cpPixels = pixels;
    s->raster.width = w;
    s->raster.height = h;
    s->raster.stride = stride;
    *((uint8*)&s->raster + 0x2C) = type;
    *((uint8*)&s->raster + 0x2E) = format;
    return s;
}
static void SetOffsets(RwRaster* r, int16 x, int16 y) {
    *(int16*)((uint8*)r + 0x28) = x;
    *(int16*)((uint8*)r + 0x2A) = y;
}

static char g_queueBuf[4096];
static void Reset() {
    if (!renderQueue)
        renderQueue =
            (RenderQueue*)std::calloc(1, sizeof(RenderQueue));
    std::memset(g_queueBuf, 0, sizeof(g_queueBuf));
    renderQueue->multiThread = false;
    renderQueue->useMutex = false;
    renderQueue->queueStart = g_queueBuf;
    renderQueue->queueEnd = g_queueBuf + sizeof(g_queueBuf);
    renderQueue->mainPointer = g_queueBuf;
    renderQueue->mainWorkPointer = g_queueBuf;
    g_log.clear();
    g_lockFail = nullptr;
    g_paletteFail = nullptr;
}
static uint32 QueueWord(int i) {
    return *(uint32*)(g_queueBuf + i * 4);
}
static int QueueWords() {
    return (int)(renderQueue->mainWorkPointer - g_queueBuf) / 4;
}

int main() {
    RasterExtOffset = 0x48;
    RwRect rect = {0, 0, 2, 2};

    // CPU copy via RenderFunc (curr type 0): stride bytes x
    // height rows at nOffset, rect ignored.
    {
        Reset();
        uint8 dst[4 * 4 * 4] = {};
        uint8 src[2 * 2 * 4];
        for (int i = 0; i < 16; ++i)
            src[i] = (uint8)(i + 1);
        RasterStorage* curr = MakeRaster(4, 4, 16, 0, 5, dst);
        RasterStorage* ras = MakeRaster(2, 2, 8, 0, 5, src);
        SetOffsets(&ras->raster, 1, 1);
        CurrRasterTarget = &curr->raster;
        RwRect wild = {99, 99, 99, 99};
        CHECK(OpenGLRasterRenderFunc(&ras->raster, &wild, 0, 0) == 1);
        CHECK(dst[16 + 4] == 1 && dst[16 + 11] == 8);
        CHECK(dst[32 + 4] == 9 && dst[32 + 11] == 16);
        CHECK(dst[0] == 0 && dst[16] == 0);
        CHECK(LogCount("Lock ") == 2 && LogCount("Unlock ") == 2);
        CHECK(!Logged("Viewport 0 0 0 0"));
    }
    // Format mismatch: 0, nothing locked.
    {
        Reset();
        uint8 dst[64] = {}, src[64] = {};
        RasterStorage* curr = MakeRaster(4, 4, 16, 0, 5, dst);
        RasterStorage* ras = MakeRaster(2, 2, 8, 0, 6, src);
        CurrRasterTarget = &curr->raster;
        CHECK(OpenGLLockAndCopyRasters(&ras->raster, &rect, 0, 0) == 0);
        CHECK(LogCount("Lock ") == 0);
    }
    // Paletted quirk: palettes locked, copy key keeps palette
    // bits, nothing copied, returns 0, all unlocked.
    {
        Reset();
        uint8 dst[64] = {}, src[64];
        std::memset(src, 0xAB, sizeof(src));
        RasterStorage* curr = MakeRaster(4, 4, 16, 0, 0x25, dst);
        RasterStorage* ras = MakeRaster(2, 2, 8, 0, 0x25, src);
        CurrRasterTarget = &curr->raster;
        CHECK(OpenGLLockAndCopyRasters(&ras->raster, &rect, 0, 0) == 0);
        CHECK(dst[0] == 0);
        CHECK(LogCount("LockPalette ") == 2);
        CHECK(LogCount("UnlockPalette ") == 2);
        CHECK(LogCount("Unlock ") == 2);
    }
    // Src lock failure unlocks dst only; dst lock failure
    // unlocks nothing.
    {
        Reset();
        uint8 dst[64] = {}, src[64] = {};
        RasterStorage* curr = MakeRaster(4, 4, 16, 0, 5, dst);
        RasterStorage* ras = MakeRaster(2, 2, 8, 0, 5, src);
        CurrRasterTarget = &curr->raster;
        g_lockFail = &ras->raster;
        CHECK(OpenGLLockAndCopyRasters(&ras->raster, &rect, 0, 0) == 0);
        CHECK(LogCount("Unlock ") == 1);
        Reset();
        g_lockFail = &curr->raster;
        CHECK(OpenGLLockAndCopyRasters(&ras->raster, &rect, 0, 0) == 0);
        CHECK(LogCount("Unlock ") == 0);
    }
    // GL quad (curr type 2, raster type 0), non-opaque scaled:
    // blend queued on + blend func, vertices from rect size.
    {
        Reset();
        RasterStorage* curr = MakeRaster(100, 100, 400, 2, 5);
        RasterStorage* ras = MakeRaster(32, 32, 128, 0, 5);
        FakeTexture tex;
        ras->ext.tex = &tex;
        CurrRasterTarget = &curr->raster;
        RwRect r = {10, 20, 50, 25};
        CHECK(OpenGLRasterRenderFunc(&ras->raster, &r, 1, 0) == 1);
        CHECK(Logged("MatrixMode 1701") && Logged("MatrixMode 1703") &&
              Logged("MatrixMode 1700"));
        CHECK(Logged("Enable de1") && Logged("TexSelect 0"));
        CHECK(Logged("Disable b71") && Logged("Begin 7") &&
              Logged("End"));
        // rqEnableDepthWrite 0, rqEnableBlend 1, rqBlendFunc 4 5
        CHECK(QueueWords() == 7);
        CHECK(QueueWord(0) == 33 && QueueWord(1) == 0);
        CHECK(QueueWord(2) == 34 && QueueWord(3) == 1);
        CHECK(QueueWord(4) == 35 && QueueWord(5) == 4 &&
              QueueWord(6) == 5);
        CHECK(Logged("Vertex -0.8 0.6")); // x0,y0 top-left NDC
        CHECK(Logged("TexCoord 0 0") && Logged("TexCoord 1 1"));
    }
    // Opaque unscaled quad: blend off, no blend func, size
    // from raster (32/100 -> x1 = -1 + 0.64).
    {
        Reset();
        RasterStorage* curr = MakeRaster(100, 100, 400, 2, 5);
        RasterStorage* ras = MakeRaster(32, 32, 128, 4, 5);
        FakeTexture tex;
        ras->ext.tex = &tex;
        CurrRasterTarget = &curr->raster;
        RwRect r = {0, 0, 999, 999};
        CHECK(OpenGLRasterRenderFunc(&ras->raster, &r, 0, 1) == 1);
        CHECK(QueueWords() == 4);
        CHECK(QueueWord(2) == 34 && QueueWord(3) == 0);
        CHECK(Logged("Vertex -0.36 0.36"));
    }
    // Curr type 2 + raster type 2: CPU copy path.
    {
        Reset();
        uint8 dst[64] = {}, src[16];
        std::memset(src, 7, sizeof(src));
        RasterStorage* curr = MakeRaster(4, 4, 16, 2, 5, dst);
        RasterStorage* ras = MakeRaster(2, 2, 8, 2, 5, src);
        CurrRasterTarget = &curr->raster;
        CHECK(OpenGLRasterRenderFunc(&ras->raster, &rect, 0, 0) == 1);
        CHECK(dst[0] == 7 && dst[16] == 7 && dst[15] == 0);
        CHECK(!Logged("Begin 7"));
    }
    // Unhandled cType combo: 0, no draw; root mismatch still
    // resets viewport + scissor (quirk).
    {
        Reset();
        RasterStorage* root = MakeRaster(64, 64, 256, 3, 5);
        RasterStorage* curr = MakeRaster(32, 32, 128, 3, 5);
        curr->raster.parent = &root->raster;
        RasterStorage* ras = MakeRaster(2, 2, 8, 0, 5);
        CurrRasterTarget = &curr->raster;
        CHECK(OpenGLRasterRenderFunc(&ras->raster, &rect, 0, 0) == 0);
        CHECK(Logged("Viewport 0 0 0 0"));
        CHECK(Logged("Disable c11"));
        CHECK(LogCount("Lock ") == 0 && !Logged("Begin 7"));
    }

    if (failures == 0)
        std::printf("test_ba_sprite_gl_free2: all pass\n");
    return failures ? 1 : 0;
}
