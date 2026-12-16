// Host tests for BaSpriteGl (basprigl.cpp). No device, no
// game process. Already-reversed externals get weak
// recording stubs up front (out-of-line) so this TU links
// standalone; not-yet-reversed externals get strong
// recording fakes with the original mangled names.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "../source/game/Renderer/BaSpriteGl.h"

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
static int LogIndex(const std::string& s) {
    for (size_t i = 0; i < g_log.size(); i++)
        if (g_log[i] == s)
            return (int)i;
    return -1;
}

// ---- weak stubs: already reversed --------------------------------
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
    std::snprintf(buf, sizeof(buf), "Lock %p %u %d", (void*)r, level,
                  mode);
    Log(buf);
    if (r == g_lockFail)
        return nullptr;
    return r->cpPixels;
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

// ---- strong fakes: not yet reversed ------------------------------
void emu_glMatrixMode(uint32 mode) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "MatrixMode %x", mode);
    Log(buf);
}
void emu_glLoadIdentity() { Log("LoadIdentity"); }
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
void emu_glViewport(int32 x, int32 y, int32 w, int32 h) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "Viewport %d %d %d %d", x, y, w, h);
    Log(buf);
}
void emu_glScissor(int32 x, int32 y, int32 w, int32 h) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "Scissor %d %d %d %d", x, y, w, h);
    Log(buf);
}
void emu_glClear(uint32 mask) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "Clear %x", mask);
    Log(buf);
}
void emu_glClearColor(float r, float g, float b, float a) {
    char buf[96];
    std::snprintf(buf, sizeof(buf), "ClearColor %.4g %.4g %.4g %.4g",
                  r, g, b, a);
    Log(buf);
}
void emu_glGetFloatv(uint32 pname, float* params) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "GetFloatv %x", pname);
    Log(buf);
    params[0] = 0.1f;
    params[1] = 0.2f;
    params[2] = 0.3f;
    params[3] = 0.4f;
}
void emu_glBegin(uint32 mode) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "Begin %u", mode);
    Log(buf);
}
void emu_glEnd() { Log("End"); }
void emu_glColor4f(float r, float g, float b, float a) {
    char buf[96];
    std::snprintf(buf, sizeof(buf), "Color %.4g %.4g %.4g %.4g", r, g,
                  b, a);
    Log(buf);
}
void emu_glTexCoord2f(float u, float v) {
    char buf[96];
    std::snprintf(buf, sizeof(buf), "TexCoord %.4g %.4g", u, v);
    Log(buf);
}
void emu_glVertex2f(float x, float y) {
    char buf[96];
    std::snprintf(buf, sizeof(buf), "Vertex %.4g %.4g", x, y);
    Log(buf);
}
int32 _rwOpenGLGetEngineWindowHeight() { return 800; }

// ---- fixtures ------------------------------------------------------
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
static void SetPrivateFlags(RwRaster* r, uint16 flags) {
    *(uint16*)((uint8*)r + 0x40) = flags;
}
static void SetContext(RwRaster* r) {
    CHECK(_rwOpenGLSetRasterContext(nullptr, r, 0) == 1);
}

static char g_queueBuf[4096];
static void ResetQueue() {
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

    // ClearRect CPU 32bpp fill + RasterClear.
    {
        ResetQueue();
        uint8 pixels[4 * 3 * 4] = {};
        RasterStorage* curr = MakeRaster(4, 3, 16, 0, 5, pixels);
        SetContext(&curr->raster);
        RwRect rect = {1, 1, 2, 1};
        CHECK(_rwOpenGLRasterClearRect(nullptr, &rect, 0x11223344) ==
              1);
        CHECK(pixels[16 + 4] == 0x11 && pixels[16 + 5] == 0x22 &&
              pixels[16 + 6] == 0x33 && pixels[16 + 7] == 0x44);
        CHECK(pixels[16 + 8] == 0x11 && pixels[16 + 11] == 0x44);
        CHECK(pixels[0] == 0 && pixels[16] == 0);
        CHECK(LogCount("Lock ") == 1 && LogCount("Unlock ") == 1);
        std::memset(pixels, 0, sizeof(pixels));
        CHECK(_rwOpenGLRasterClear(nullptr, nullptr, 0xAABBCCDD) ==
              1);
        CHECK(pixels[0] == 0xAA && pixels[3] == 0xDD &&
              pixels[sizeof(pixels) - 1] == 0xDD);
    }
    // ClearRect CPU 24bpp: alpha byte dropped.
    {
        ResetQueue();
        uint8 pixels[3 * 2 * 3] = {};
        RasterStorage* curr = MakeRaster(3, 2, 9, 4, 6, pixels);
        SetContext(&curr->raster);
        RwRect rect = {0, 0, 3, 2};
        CHECK(_rwOpenGLRasterClearRect(nullptr, &rect, 0x01020304) ==
              1);
        CHECK(pixels[0] == 1 && pixels[1] == 2 && pixels[2] == 3 &&
              pixels[3] == 1 && pixels[17] == 3);
    }
    // ClearRect refusals: palette bits, bad format, type 3,
    // type > 5 (rect never read), h <= 0 still locks/unlocks.
    {
        ResetQueue();
        uint8 pixels[64] = {};
        RasterStorage* curr = MakeRaster(4, 4, 16, 0, 0x45, pixels);
        SetContext(&curr->raster);
        RwRect rect = {0, 0, 1, 1};
        CHECK(_rwOpenGLRasterClearRect(nullptr, &rect, 0) == 0);
        CHECK(LogCount("Lock ") == 0);
        *((uint8*)&curr->raster + 0x2E) = 4;
        CHECK(_rwOpenGLRasterClearRect(nullptr, &rect, 0) == 0);
        CHECK(LogCount("Lock ") == 1 && LogCount("Unlock ") == 1);
        *((uint8*)&curr->raster + 0x2E) = 5;
        RwRect empty = {0, 0, 4, 0};
        CHECK(_rwOpenGLRasterClearRect(nullptr, &empty, 0xFFFFFFFF) ==
              1);
        CHECK(pixels[0] == 0);
        *((uint8*)&curr->raster + 0x2C) = 3;
        CHECK(_rwOpenGLRasterClearRect(nullptr, &rect, 0) == 0);
        *((uint8*)&curr->raster + 0x2C) = 6;
        CHECK(_rwOpenGLRasterClearRect(nullptr, nullptr, 0) == 0);
    }
    // ClearRect GL colour (type 2) and depth (type 1).
    {
        ResetQueue();
        RasterStorage* curr = MakeRaster(100, 50, 400, 2, 5);
        SetContext(&curr->raster);
        RwRect rect = {10, 5, 20, 10};
        CHECK(_rwOpenGLRasterClearRect(nullptr, &rect, 0xFF804020) ==
              1);
        CHECK(Logged("Enable c11"));
        CHECK(Logged("Scissor 10 785 20 10"));
        CHECK(Logged("GetFloatv c22"));
        CHECK(Logged("ClearColor 1 0.502 0.251 0.1255"));
        CHECK(Logged("Clear 4000"));
        CHECK(Logged("ClearColor 0.1 0.2 0.3 0.4"));
        CHECK(Logged("Disable c11"));
        // cpPixels set: refused before any GL call.
        ResetQueue();
        uint8 dummy = 0;
        curr->raster.cpPixels = &dummy;
        CHECK(_rwOpenGLRasterClearRect(nullptr, &rect, 0) == 0);
        CHECK(g_log.empty());
        curr->raster.cpPixels = nullptr;
        *((uint8*)&curr->raster + 0x2C) = 1;
        ResetQueue();
        CHECK(_rwOpenGLRasterClearRect(nullptr, &rect, 0xFF804020) ==
              1);
        CHECK(QueueWords() == 2 && QueueWord(0) == rqEnableDepthWrite &&
              QueueWord(1) == 1);
        CHECK(Logged("Clear 100"));
        CHECK(LogCount("ClearColor") == 0);
    }
    // Quad path, unscaled + blended (format 5).
    {
        ResetQueue();
        RasterStorage* curr = MakeRaster(100, 50, 400, 2, 5);
        RasterStorage* root = MakeRaster(64, 64, 256, 0, 5);
        RasterStorage* raster = MakeRaster(32, 16, 128, 0, 5);
        raster->raster.parent = &root->raster;
        SetOffsets(&raster->raster, 8, 4);
        FakeTexture tex;
        root->ext.tex = &tex;
        SetContext(&curr->raster);
        RwRect rect = {10, 5, 20, 10};
        CHECK(_rwOpenGLRasterRender(&raster->raster, &rect, 0) == 1);
        CHECK(LogIndex("MatrixMode 1701") >= 0 &&
              LogIndex("MatrixMode 1701") <
                  LogIndex("MatrixMode 1703") &&
              LogIndex("MatrixMode 1703") <
                  LogIndex("MatrixMode 1700"));
        CHECK(Logged("Enable de1") && Logged("TexSelect 0"));
        CHECK(Logged("Disable b71") && Logged("Begin 7") &&
              Logged("Color 1 1 1 1") && Logged("End"));
        CHECK(Logged("TexCoord 0.125 0.0625"));
        CHECK(Logged("Vertex -0.8 0.8"));
        CHECK(Logged("TexCoord 0.125 0.3125"));
        CHECK(Logged("Vertex -0.8 0.16"));
        CHECK(Logged("TexCoord 0.625 0.3125"));
        CHECK(Logged("Vertex -0.16 0.16"));
        CHECK(Logged("TexCoord 0.625 0.0625"));
        CHECK(Logged("Vertex -0.16 0.8"));
        // depthWrite 0, blend 1, blendFunc 4/5.
        CHECK(QueueWords() == 7 && QueueWord(0) == rqEnableDepthWrite &&
              QueueWord(1) == 0 && QueueWord(2) == rqEnableBlend &&
              QueueWord(3) == 1 && QueueWord(4) == rqBlendFunc &&
              QueueWord(5) == 4 && QueueWord(6) == 5);
        CHECK(LogCount("Viewport") == 0);
    }
    // Quad path, scaled + opaque (format 6): rect size wins,
    // blend queued off, no blendFunc.
    {
        ResetQueue();
        RasterStorage* curr = MakeRaster(100, 50, 400, 2, 5);
        RasterStorage* raster = MakeRaster(32, 16, 128, 4, 6);
        FakeTexture tex;
        raster->ext.tex = &tex;
        SetContext(&curr->raster);
        RwRect rect = {10, 5, 20, 10};
        CHECK(_rwOpenGLRasterRenderScaled(&raster->raster, &rect, 0) ==
              1);
        CHECK(Logged("Vertex -0.4 0.4")); // x0+2*20/100, y1
        CHECK(QueueWords() == 4 && QueueWord(2) == rqEnableBlend &&
              QueueWord(3) == 0);
        // RenderFast: opaque forced, unscaled.
        ResetQueue();
        *((uint8*)&raster->raster + 0x2E) = 5;
        CHECK(_rwOpenGLRasterRenderFast(&raster->raster, &rect, 0) ==
              1);
        CHECK(QueueWords() == 4 && QueueWord(3) == 0);
        CHECK(Logged("Vertex -0.16 0.16"));
    }
    // Viewport reset on root mismatch, also on the
    // return-0 type combination.
    {
        ResetQueue();
        RasterStorage* currRoot = MakeRaster(200, 50, 800, 2, 5);
        RasterStorage* curr = MakeRaster(100, 50, 400, 1, 5);
        curr->raster.parent = &currRoot->raster;
        RasterStorage* raster = MakeRaster(32, 16, 128, 0, 5);
        SetContext(&curr->raster);
        RwRect rect = {0, 0, 1, 1};
        CHECK(_rwOpenGLRasterRender(&raster->raster, &rect, 0) == 0);
        CHECK(Logged("Viewport 0 0 0 0") && Logged("Disable c11"));
        CHECK(LogCount("Begin") == 0);
    }
    // CPU copy path through Render (curr type 0).
    {
        ResetQueue();
        uint8 dst[3 * 16] = {};
        uint8 src[2 * 8] = {1, 2, 3, 4, 5, 6, 7, 8,
                            9, 10, 11, 12, 13, 14, 15, 16};
        RasterStorage* curr = MakeRaster(4, 3, 16, 0, 5, dst);
        RasterStorage* raster = MakeRaster(2, 2, 8, 0, 5, src);
        SetOffsets(&raster->raster, 1, 1);
        SetContext(&curr->raster);
        RwRect rect = {99, 99, 99, 99}; // ignored by the copy
        CHECK(_rwOpenGLRasterRender(&raster->raster, &rect, 0) == 1);
        CHECK(dst[16 + 4] == 1 && dst[16 + 11] == 8);
        CHECK(dst[0] == 0);
        CHECK(dst[32 + 4] == 9 && dst[32 + 11] == 16);
        char buf[64];
        std::snprintf(buf, sizeof(buf), "Lock %p 0 1",
                      (void*)&curr->raster);
        CHECK(Logged(buf));
        std::snprintf(buf, sizeof(buf), "Lock %p 0 2",
                      (void*)&raster->raster);
        CHECK(Logged(buf));
        // Unlock order: src root, then dst root.
        char ubuf[64];
        std::snprintf(ubuf, sizeof(ubuf), "Unlock %p",
                      (void*)&raster->raster);
        int srcUnlock = LogIndex(ubuf);
        std::snprintf(ubuf, sizeof(ubuf), "Unlock %p",
                      (void*)&curr->raster);
        CHECK(srcUnlock >= 0 && srcUnlock < LogIndex(ubuf));
        // Format mismatch: no locks at all.
        ResetQueue();
        *((uint8*)&raster->raster + 0x2E) = 6;
        CHECK(_rwOpenGLRasterRender(&raster->raster, &rect, 0) == 0);
        CHECK(LogCount("Lock ") == 0);
    }
    // Palette copy + palette failure + already-locked dst.
    {
        ResetQueue();
        uint8 dst[16] = {};
        uint8 src[8] = {7, 7, 7, 7, 7, 7, 7, 7};
        RasterStorage* curr = MakeRaster(4, 1, 16, 5, 0x25, dst);
        RasterStorage* raster = MakeRaster(2, 1, 8, 0, 0x25, src);
        SetContext(&curr->raster);
        RwRect rect = {0, 0, 2, 1};
        // Quirk TERAMATI: the copy-format key keeps the
        // palette bits ((cFormat<<8)&0x6F00 & 0x7FFF), so a
        // paletted raster locks both palettes, copies
        // nothing and returns 0.
        CHECK(_rwOpenGLRasterRender(&raster->raster, &rect, 0) == 0);
        CHECK(dst[0] == 0 && dst[7] == 0);
        CHECK(LogCount("LockPalette") == 2 &&
              LogCount("UnlockPalette") == 2);
        ResetQueue();
        g_paletteFail = &raster->raster;
        CHECK(_rwOpenGLRasterRender(&raster->raster, &rect, 0) == 0);
        CHECK(LogCount("UnlockPalette") == 1); // dst only
        CHECK(LogCount("Unlock ") == 2);
        // Already-locked dst (privateFlags bit 2) + height 0:
        // no dst lock, still unlocked, success.
        ResetQueue();
        *((uint8*)&curr->raster + 0x2E) = 5;
        *((uint8*)&raster->raster + 0x2E) = 5;
        SetPrivateFlags(&curr->raster, 4);
        raster->raster.height = 0;
        CHECK(_rwOpenGLRasterRender(&raster->raster, &rect, 0) == 1);
        char buf[64];
        std::snprintf(buf, sizeof(buf), "Lock %p 0 1",
                      (void*)&curr->raster);
        CHECK(!Logged(buf));
        std::snprintf(buf, sizeof(buf), "Unlock %p",
                      (void*)&curr->raster);
        CHECK(Logged(buf));
        // Src lock failure unlocks dst and returns 0.
        ResetQueue();
        SetPrivateFlags(&curr->raster, 0);
        raster->raster.height = 1;
        g_lockFail = &raster->raster;
        CHECK(_rwOpenGLRasterRender(&raster->raster, &rect, 0) == 0);
        CHECK(LogCount("Unlock ") == 1);
    }

    if (failures == 0)
        std::printf("test_ba_sprite_gl: all checks passed\n");
    return failures ? 1 : 0;
}
