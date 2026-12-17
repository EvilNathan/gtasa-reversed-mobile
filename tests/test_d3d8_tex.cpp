// Host tests for D3d8Tex (d3d8tex.cpp). No device, no
// game process. Already-reversed externals (RwRaster*,
// RwImage*, RwTexture*, RwErrorSet/_rwerror,
// RwEngineInstance) get weak recording stubs so the real
// definitions win when linked into the full suite;
// RwStreamRead/RwStreamSkip (not reversed) get strong
// fakes with the original mangled names.
#undef NDEBUG
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "../source/game/Renderer/D3d8Tex.h"

// Declared in D3d8Tex.cpp (RwStreamFree.h / RwErrorFree.h
// conflict with TexCreate.h).
RwStream* RwStreamSkip(RwStream* stream, uint32 offset);
int32 _rwerror(int32 code, ...);
RwError* RwErrorSet(RwError* code);

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- recording state ---------------------------------------------
static std::vector<std::string> g_log;
static int32 g_rasterArgs[4];
static uint8 g_cFormat = 0x95;
static bool g_rasterNull = false;
static bool g_textureNull = false;
static bool g_imageNull = false;
static int32 g_numLevels = 16;
static std::vector<uint8> g_lockBuf;
static int32 g_lockLevel = -1, g_lockMode = -1;
static uint8 g_cFormatAtLock = 0;
static int32 g_imageArgs[3];
static std::vector<uint8> g_imageSnapshot;
static int32 g_imageStride = 0;
static std::string g_setName, g_setMask;
static int32 g_errorCode = 0, g_errorPlugin = -1;
static bool g_engineMallocNull = false;
static uint32 g_engineMallocSize = 0;
static std::vector<uintptr_t> g_engineFrees;

static bool Logged(const std::string& s) {
    for (auto& e : g_log)
        if (e == s)
            return true;
    return false;
}
static int CountLogged(const std::string& s) {
    int n = 0;
    for (auto& e : g_log)
        if (e == s)
            ++n;
    return n;
}

// ---- weak stubs: already reversed --------------------------------
__attribute__((weak)) int32 _rwerror(int32 code, ...) {
    g_log.push_back("rwerror");
    return code;
}
__attribute__((weak)) RwError* RwErrorSet(RwError* code) {
    g_errorPlugin = code->pluginID;
    g_errorCode = code->errorCode;
    g_log.push_back("ErrorSet");
    return code;
}
__attribute__((weak)) RwRaster* RwRasterCreate(int32 w, int32 h,
                                               int32 depth,
                                               int32 flags) {
    g_rasterArgs[0] = w;
    g_rasterArgs[1] = h;
    g_rasterArgs[2] = depth;
    g_rasterArgs[3] = flags;
    g_log.push_back("RasterCreate");
    if (g_rasterNull)
        return nullptr;
    uint8* buf = static_cast<uint8*>(std::calloc(1, 0x48));
    RwRaster* r = reinterpret_cast<RwRaster*>(buf);
    r->width = w;
    r->height = h;
    r->depth = depth;
    buf[0x2E] = g_cFormat;
    return r;
}
__attribute__((weak)) RwBool RwRasterDestroy(RwRaster*) {
    g_log.push_back("RasterDestroy");
    return 1;
}
__attribute__((weak)) uint8* RwRasterLock(RwRaster* r,
                                          uint8 level,
                                          int32 mode) {
    g_lockLevel = level;
    g_lockMode = mode;
    g_cFormatAtLock = reinterpret_cast<uint8*>(r)[0x2E];
    g_log.push_back("RasterLock");
    return g_lockBuf.data();
}
__attribute__((weak)) RwRaster* RwRasterUnlock(RwRaster* r) {
    g_log.push_back("RasterUnlock");
    return r;
}
__attribute__((weak)) int32 RwRasterGetNumLevels(RwRaster*) {
    g_log.push_back("GetNumLevels");
    return g_numLevels;
}
__attribute__((weak)) RwImage* RwImageCreate(int32 w, int32 h,
                                             int32 depth) {
    g_imageArgs[0] = w;
    g_imageArgs[1] = h;
    g_imageArgs[2] = depth;
    g_log.push_back("ImageCreate");
    if (g_imageNull)
        return nullptr;
    RwImage* im =
        static_cast<RwImage*>(std::calloc(1, sizeof(*im)));
    im->width = w;
    im->height = h;
    im->depth = depth;
    im->stride = w * 4 + 4; // padding exercises stride use
    return im;
}
__attribute__((weak)) RwImage* RwImageAllocatePixels(
    RwImage* im) {
    g_log.push_back("ImageAllocatePixels");
    im->cpPixels = static_cast<uint8*>(
        std::malloc(size_t(im->stride * im->height)));
    std::memset(im->cpPixels, 0xEE,
                size_t(im->stride * im->height));
    return im;
}
__attribute__((weak)) RwBool RwImageDestroy(RwImage* im) {
    g_log.push_back("ImageDestroy");
    std::free(im->cpPixels);
    std::free(im);
    return 1;
}
__attribute__((weak)) RwRaster* RwRasterSetFromImage(
    RwRaster* r, RwImage* im) {
    g_log.push_back("SetFromImage");
    g_imageStride = im->stride;
    g_imageSnapshot.assign(
        im->cpPixels,
        im->cpPixels + size_t(im->stride * im->height));
    return r;
}
__attribute__((weak)) RwTexture* RwTextureCreate(
    RwRaster* raster) {
    g_log.push_back("TextureCreate");
    if (g_textureNull)
        return nullptr;
    RwTexture* t =
        static_cast<RwTexture*>(std::calloc(1, sizeof(*t)));
    t->raster = raster;
    t->filterAddressing = 0xABCD0000;
    return t;
}
__attribute__((weak)) RwTexture* RwTextureSetName(
    RwTexture* t, const char* name) {
    g_setName = name;
    return t;
}
__attribute__((weak)) RwTexture* RwTextureSetMaskName(
    RwTexture* t, const char* name) {
    g_setMask = name;
    return t;
}

// ---- engine memory functions (RwEngineInstance +0x248/+0x250) ----
static void* EngineMalloc(uint32 size) {
    g_engineMallocSize = size;
    g_log.push_back("EngineMalloc");
    if (g_engineMallocNull)
        return nullptr;
    // +8 slack: the original's 16-bit pixel conversion
    // reads a full uint32, past the last pixel (quirk).
    return std::malloc(size + 8);
}
static void EngineFree(void* ptr) {
    g_engineFrees.push_back(reinterpret_cast<uintptr_t>(ptr));
    g_log.push_back("EngineFree");
    if (reinterpret_cast<uintptr_t>(ptr) > 0x10000)
        std::free(ptr);
}
alignas(16) static uint8 g_engine[0x288];
__attribute__((weak)) void* RwEngineInstance = g_engine;
static void InstallEngine() {
    *reinterpret_cast<void**>(g_engine + 0x248) =
        reinterpret_cast<void*>(&EngineMalloc);
    *reinterpret_cast<void**>(g_engine + 0x250) =
        reinterpret_cast<void*>(&EngineFree);
}

// ---- strong fakes: RwStreamRead / RwStreamSkip -------------------
struct FakeStream {
    std::vector<uint8> in;
    size_t pos = 0;
};
uint32 RwStreamRead(RwStream* stream, void* data,
                    uint32 length) {
    FakeStream* s = reinterpret_cast<FakeStream*>(stream);
    size_t avail = s->in.size() - s->pos;
    size_t n = avail < length ? avail : length;
    std::memcpy(data, s->in.data() + s->pos, n);
    s->pos += n;
    return static_cast<uint32>(n);
}
static uint32 g_skipTotal = 0;
RwStream* RwStreamSkip(RwStream* stream, uint32 offset) {
    FakeStream* s = reinterpret_cast<FakeStream*>(stream);
    g_skipTotal += offset;
    s->pos += offset;
    g_log.push_back("Skip");
    return stream;
}
static RwStream* AsStream(FakeStream& s) {
    return reinterpret_cast<RwStream*>(&s);
}

// ---- stream builder ----------------------------------------------
struct Native {
    int32 filterAndAddress = 0x12345678;
    const char* name = "texname";
    const char* mask = "texmask";
    int32 format = 0x0500;
    int32 alpha = 0;
    uint16 width = 2;
    uint16 height = 2;
    uint8 depth = 32;
    uint8 numMipLevels = 1;
    uint8 type = 4;
    uint8 dxtFormat = 0;
    std::vector<uint8> payload;
};
static FakeStream Build(const Native& n) {
    FakeStream s;
    auto put = [&](const void* p, size_t len) {
        const uint8* b = static_cast<const uint8*>(p);
        s.in.insert(s.in.end(), b, b + len);
    };
    put(&n.filterAndAddress, 4);
    char name[32] = {};
    char mask[32] = {};
    std::strncpy(name, n.name, 31);
    std::strncpy(mask, n.mask, 31);
    put(name, 32);
    put(mask, 32);
    put(&n.format, 4);
    put(&n.alpha, 4);
    put(&n.width, 2);
    put(&n.height, 2);
    put(&n.depth, 1);
    put(&n.numMipLevels, 1);
    put(&n.type, 1);
    put(&n.dxtFormat, 1);
    s.in.insert(s.in.end(), n.payload.begin(),
                n.payload.end());
    return s;
}
static void PutSize(std::vector<uint8>& v, uint32 size) {
    const uint8* b = reinterpret_cast<const uint8*>(&size);
    v.insert(v.end(), b, b + 4);
}

static void Reset() {
    g_log.clear();
    g_cFormat = 0x95; // (0x95 << 8) == 0x500 | 0x9000
    g_rasterNull = g_textureNull = g_imageNull = false;
    g_numLevels = 16;
    g_lockBuf.assign(4096, 0xA5);
    g_lockLevel = g_lockMode = -1;
    g_imageSnapshot.clear();
    g_setName.clear();
    g_setMask.clear();
    g_errorCode = 0;
    g_errorPlugin = -1;
    g_engineMallocNull = false;
    g_engineMallocSize = 0;
    g_engineFrees.clear();
    g_skipTotal = 0;
    InstallEngine();
}

int main() {
    // ---- _rwD3D8FindCorrectRasterFormat -------------------------
    Reset();
    // Invalid types: error, masked flags returned.
    CHECK(_rwD3D8FindCorrectRasterFormat(
              RwRasterType(6), 0x12345678) == 0x5600);
    CHECK(g_errorCode == int32(0x8000000D) &&
          g_errorPlugin == 0);
    Reset();
    CHECK(_rwD3D8FindCorrectRasterFormat(
              RwRasterType(3), 0xFFFF) == 0xFF00);
    CHECK(Logged("ErrorSet"));
    Reset();
    CHECK(_rwD3D8FindCorrectRasterFormat(
              RwRasterType(-1), 0x0500) == 0x0500);
    CHECK(Logged("ErrorSet"));
    // Pass-through types 1/2/5, no error.
    Reset();
    for (int t : {1, 2, 5})
        CHECK(_rwD3D8FindCorrectRasterFormat(
                  RwRasterType(t), 0x1234) == 0x1200);
    CHECK(!Logged("ErrorSet"));
    // Type 0/4 fixups.
    CHECK(_rwD3D8FindCorrectRasterFormat(
              rwRASTERTYPETEXTURE, 0x0000) == 0x0500);
    CHECK(_rwD3D8FindCorrectRasterFormat(
              rwRASTERTYPENORMAL, 0xDA00) == 0xDA00);
    CHECK(_rwD3D8FindCorrectRasterFormat(
              rwRASTERTYPETEXTURE, 0xD000) == 0xD500);
    CHECK(_rwD3D8FindCorrectRasterFormat(
              rwRASTERTYPETEXTURE, 0x2000) == 0x0500);
    CHECK(_rwD3D8FindCorrectRasterFormat(
              rwRASTERTYPETEXTURE, 0x0500) == 0x0500);
    CHECK(_rwD3D8FindCorrectRasterFormat(
              rwRASTERTYPETEXTURE, 0x0600) == 0x0600);
    CHECK(_rwD3D8FindCorrectRasterFormat(
              rwRASTERTYPETEXTURE, 0x0100) == 0x0500);
    CHECK(_rwD3D8FindCorrectRasterFormat(
              rwRASTERTYPETEXTURE, 0x0400) == 0x0500);
    // PAL4 set: PAL8 not forced; LUM8/888 gain 0x600 only
    // when the low 12 bits are exactly 0x400/0x600.
    CHECK(_rwD3D8FindCorrectRasterFormat(
              rwRASTERTYPETEXTURE, 0x4400) == 0x4600);
    CHECK(_rwD3D8FindCorrectRasterFormat(
              rwRASTERTYPETEXTURE, 0x4500) == 0x4500);
    CHECK(_rwD3D8FindCorrectRasterFormat(
              rwRASTERTYPETEXTURE, 0x5400) == 0x5600);
    // PAL8 already set in flags.
    CHECK(_rwD3D8FindCorrectRasterFormat(
              rwRASTERTYPETEXTURE, 0x2600) == 0x0600);
    CHECK(_rwD3D8FindCorrectRasterFormat(
              rwRASTERTYPETEXTURE, 0x2500) == 0x0500);

    // ---- _rwD3D8PixelToRGB --------------------------------------
    auto pix = [](uint32 in, int32 format, RwRGBA& out) {
        return _rwD3D8PixelToRGB(&out, &in, format);
    };
    RwRGBA rgba{};
    CHECK(pix(0x11223344, 0x0500, rgba) == 1);
    CHECK(rgba.r == 0x22 && rgba.g == 0x33 &&
          rgba.b == 0x44 && rgba.a == 0x11);
    CHECK(pix(0x11223344, 0x0000, rgba) == 1); // DEFAULT=8888
    CHECK(rgba.r == 0x22 && rgba.a == 0x11);
    CHECK(pix(0xFFFF, 0x0100, rgba) == 1); // 1555
    CHECK(rgba.r == 0xF8 && rgba.g == 0xF8 &&
          rgba.b == 0xF8 && rgba.a == 0xFF);
    CHECK(pix(0x7FFF, 0x0100, rgba) == 1);
    CHECK(rgba.a == 0);
    CHECK(pix(0xFFFF, 0x0200, rgba) == 1); // 565
    CHECK(rgba.r == 0xF8 && rgba.g == 0xFC &&
          rgba.b == 0xF8 && rgba.a == 0xFF);
    CHECK(pix(0xF123, 0x0300, rgba) == 1); // 4444
    CHECK(rgba.r == 0x10 && rgba.g == 0x20 &&
          rgba.b == 0x30 && rgba.a == 0xFF);
    CHECK(pix(0xE123, 0x0300, rgba) == 1);
    CHECK(rgba.a == 0xE0);
    uint8 lum = 0x7E;
    CHECK(_rwD3D8PixelToRGB(&rgba, &lum, 0x0400) == 1);
    CHECK(rgba.r == 0x7E && rgba.g == 0x7E &&
          rgba.b == 0x7E && rgba.a == 0xFF);
    CHECK(pix(0x11223344, 0x0600, rgba) == 1); // 888
    CHECK(rgba.r == 0x22 && rgba.g == 0x33 &&
          rgba.b == 0x44 && rgba.a == 0xFF);
    CHECK(pix(0x7FFF, 0x0A00, rgba) == 1); // 555
    CHECK(rgba.r == 0xF8 && rgba.g == 0xF8 &&
          rgba.b == 0xF8 && rgba.a == 0xFF);
    // PAL8: verbatim copy regardless of pixel format.
    CHECK(pix(0xDEADBEEF, 0x2700, rgba) == 1);
    CHECK(rgba.r == 0xEF && rgba.g == 0xBE &&
          rgba.b == 0xAD && rgba.a == 0xDE);
    // Unsupported formats: error, output untouched.
    for (int32 f : {0x0700, 0x0800, 0x0900, 0x0B00, 0x0F00}) {
        Reset();
        rgba = {1, 2, 3, 4};
        CHECK(pix(0xFFFFFFFF, f, rgba) == 0);
        CHECK(rgba.r == 1 && rgba.g == 2 && rgba.b == 3 &&
              rgba.a == 4);
        CHECK(g_errorCode == int32(0x8000000D));
    }

    // ---- Read: header failures ----------------------------------
    {
        Reset();
        FakeStream s;
        s.in.assign(10, 0);
        RwTexture* tex = nullptr;
        CHECK(_rwOpenGLNativeTextureReadD3D8(AsStream(s),
                                             &tex) == 0);
        CHECK(tex == nullptr && !Logged("RasterCreate"));
    }
    {
        Reset();
        Native n;
        n.dxtFormat = 1;
        FakeStream s = Build(n);
        RwTexture* tex = nullptr;
        CHECK(_rwOpenGLNativeTextureReadD3D8(AsStream(s),
                                             &tex) == 0);
        CHECK(!Logged("RasterCreate"));
    }
    {
        Reset();
        g_rasterNull = true;
        Native n;
        FakeStream s = Build(n);
        RwTexture* tex = nullptr;
        CHECK(_rwOpenGLNativeTextureReadD3D8(AsStream(s),
                                             &tex) == 0);
        CHECK(g_rasterArgs[0] == 2 && g_rasterArgs[1] == 2 &&
              g_rasterArgs[2] == 32 &&
              g_rasterArgs[3] == 0x9504);
    }

    // ---- Read: fast path direct ---------------------------------
    {
        Reset();
        Native n;
        PutSize(n.payload, 16);
        for (int i = 0; i < 16; ++i)
            n.payload.push_back(uint8(i));
        FakeStream s = Build(n);
        RwTexture* tex = nullptr;
        CHECK(_rwOpenGLNativeTextureReadD3D8(AsStream(s),
                                             &tex) == 1);
        CHECK(tex != nullptr);
        CHECK(g_lockLevel == 0 && g_lockMode == 1);
        CHECK(g_cFormatAtLock == 0x85); // AUTOMIPMAP cleared
        CHECK(reinterpret_cast<uint8*>(tex->raster)[0x2E] ==
              0x95); // restored
        for (int i = 0; i < 16; ++i)
            CHECK(g_lockBuf[i] == uint8(i));
        CHECK(Logged("RasterUnlock"));
        CHECK(tex->filterAddressing == 0xABCD5678);
        CHECK(g_setName == "texname" && g_setMask == "texmask");
        CHECK(s.pos == s.in.size());
    }
    // Fast path, numMipLevels 0: no data read.
    {
        Reset();
        Native n;
        n.numMipLevels = 0;
        FakeStream s = Build(n);
        RwTexture* tex = nullptr;
        CHECK(_rwOpenGLNativeTextureReadD3D8(AsStream(s),
                                             &tex) == 1);
        CHECK(!Logged("RasterLock"));
        CHECK(reinterpret_cast<uint8*>(tex->raster)[0x2E] ==
              0x95);
    }
    // Fast path garbage conversion 4 -> 3 bytes.
    {
        Reset();
        Native n;
        n.depth = 24; // expected 2*2*24/8 = 12
        PutSize(n.payload, 16);
        for (int i = 0; i < 16; ++i)
            n.payload.push_back(uint8(0x10 + i));
        FakeStream s = Build(n);
        RwTexture* tex = nullptr;
        CHECK(_rwOpenGLNativeTextureReadD3D8(AsStream(s),
                                             &tex) == 1);
        const uint8 want[12] = {0x12, 0x11, 0x10, 0x16,
                                0x15, 0x14, 0x1A, 0x19,
                                0x18, 0x1E, 0x1D, 0x1C};
        CHECK(std::memcmp(g_lockBuf.data(), want, 12) == 0);
    }
    // Fast path oversize without exact 4:3 match: locked
    // pixels untouched, still success.
    {
        Reset();
        Native n;
        n.depth = 24;
        PutSize(n.payload, 20);
        n.payload.insert(n.payload.end(), 20, 0x77);
        FakeStream s = Build(n);
        RwTexture* tex = nullptr;
        CHECK(_rwOpenGLNativeTextureReadD3D8(AsStream(s),
                                             &tex) == 1);
        CHECK(g_lockBuf[0] == 0xA5 && g_lockBuf[11] == 0xA5);
    }
    // Fast path short reads: leak, no unlock/destroy.
    for (int variant = 0; variant < 3; ++variant) {
        Reset();
        Native n;
        if (variant == 1) {
            PutSize(n.payload, 16);
            n.payload.insert(n.payload.end(), 5, 0);
        } else if (variant == 2) {
            n.depth = 24;
            PutSize(n.payload, 16);
            n.payload.insert(n.payload.end(), 5, 0);
        } // variant 0: no size word at all
        FakeStream s = Build(n);
        RwTexture* tex = nullptr;
        CHECK(_rwOpenGLNativeTextureReadD3D8(AsStream(s),
                                             &tex) == 0);
        CHECK(tex == nullptr);
        CHECK(!Logged("RasterUnlock") &&
              !Logged("RasterDestroy") &&
              !Logged("TextureCreate"));
    }

    // ---- Read: slow path 8888 -----------------------------------
    {
        Reset();
        g_cFormat = 0x00; // mismatch -> slow path
        Native n;
        PutSize(n.payload, 16);
        uint32 px[4] = {0x11223344, 0x55667788, 0x99AABBCC,
                        0xDDEEFF00};
        const uint8* b = reinterpret_cast<const uint8*>(px);
        n.payload.insert(n.payload.end(), b, b + 16);
        FakeStream s = Build(n);
        RwTexture* tex = nullptr;
        CHECK(_rwOpenGLNativeTextureReadD3D8(AsStream(s),
                                             &tex) == 1);
        CHECK(g_imageArgs[0] == 2 && g_imageArgs[1] == 2 &&
              g_imageArgs[2] == 32);
        CHECK(g_engineMallocSize == 16);
        CHECK(g_engineFrees.size() == 1 &&
              g_engineFrees[0] > 0x10000);
        // Row 0 at offset 0, row 1 at stride (12).
        const uint8 want0[8] = {0x22, 0x33, 0x44, 0x11,
                                0x66, 0x77, 0x88, 0x55};
        const uint8 want1[8] = {0xAA, 0xBB, 0xCC, 0x99,
                                0xEE, 0xFF, 0x00, 0xDD};
        CHECK(std::memcmp(g_imageSnapshot.data(), want0, 8) ==
              0);
        CHECK(std::memcmp(g_imageSnapshot.data() + g_imageStride,
                          want1, 8) == 0);
        CHECK(Logged("SetFromImage") && Logged("ImageDestroy"));
        CHECK(g_lockLevel == 0 && g_lockMode == 1);
        CHECK(s.pos == s.in.size());
    }
    // Slow path 888: alpha forced 0xFF.
    {
        Reset();
        g_cFormat = 0x00;
        Native n;
        n.format = 0x0600;
        PutSize(n.payload, 16);
        uint32 px[4] = {0x11223344, 0, 0, 0};
        const uint8* b = reinterpret_cast<const uint8*>(px);
        n.payload.insert(n.payload.end(), b, b + 16);
        FakeStream s = Build(n);
        RwTexture* tex = nullptr;
        CHECK(_rwOpenGLNativeTextureReadD3D8(AsStream(s),
                                             &tex) == 1);
        CHECK(g_imageSnapshot[0] == 0x22 &&
              g_imageSnapshot[1] == 0x33 &&
              g_imageSnapshot[2] == 0x44 &&
              g_imageSnapshot[3] == 0xFF);
    }
    // Slow path 565 via _rwD3D8PixelToRGB, pixelSize 2.
    {
        Reset();
        g_cFormat = 0x00;
        Native n;
        n.format = 0x0200;
        n.depth = 16;
        PutSize(n.payload, 8);
        uint16 px[4] = {0xFFFF, 0xF800, 0x07E0, 0x001F};
        const uint8* b = reinterpret_cast<const uint8*>(px);
        n.payload.insert(n.payload.end(), b, b + 8);
        FakeStream s = Build(n);
        RwTexture* tex = nullptr;
        CHECK(_rwOpenGLNativeTextureReadD3D8(AsStream(s),
                                             &tex) == 1);
        CHECK(g_imageSnapshot[0] == 0xF8 &&
              g_imageSnapshot[1] == 0xFC &&
              g_imageSnapshot[2] == 0xF8 &&
              g_imageSnapshot[3] == 0xFF);
        CHECK(g_imageSnapshot[4] == 0xF8 &&
              g_imageSnapshot[5] == 0 &&
              g_imageSnapshot[6] == 0);
    }
    // Slow path palette: image depth 8, NO data read.
    {
        Reset();
        g_cFormat = 0x00;
        Native n;
        n.format = 0x2500; // PAL8 | 8888
        n.depth = 8;
        PutSize(n.payload, 4);
        n.payload.insert(n.payload.end(), 4, 0x42);
        FakeStream s = Build(n);
        RwTexture* tex = nullptr;
        CHECK(_rwOpenGLNativeTextureReadD3D8(AsStream(s),
                                             &tex) == 1);
        CHECK(g_imageArgs[2] == 8);
        CHECK(!Logged("EngineMalloc"));
        CHECK(Logged("SetFromImage"));
        // Stream stopped right after the size word.
        CHECK(s.pos == s.in.size() - 4);
    }
    // Slow path: levels past GetNumLevels are skipped.
    {
        Reset();
        g_cFormat = 0x00;
        g_numLevels = 0;
        Native n;
        n.numMipLevels = 2;
        PutSize(n.payload, 16);
        n.payload.insert(n.payload.end(), 16, 0x11);
        PutSize(n.payload, 4);
        n.payload.insert(n.payload.end(), 4, 0x22);
        FakeStream s = Build(n);
        RwTexture* tex = nullptr;
        CHECK(_rwOpenGLNativeTextureReadD3D8(AsStream(s),
                                             &tex) == 1);
        CHECK(g_skipTotal == 20);
        CHECK(CountLogged("Skip") == 2);
        CHECK(!Logged("ImageCreate"));
        CHECK(s.pos == s.in.size());
    }
    // Slow path failures destroy image + raster.
    {
        Reset(); // size word short
        g_cFormat = 0x00;
        Native n;
        FakeStream s = Build(n);
        RwTexture* tex = nullptr;
        CHECK(_rwOpenGLNativeTextureReadD3D8(AsStream(s),
                                             &tex) == 0);
        CHECK(Logged("RasterDestroy"));
    }
    {
        Reset(); // image create null
        g_cFormat = 0x00;
        g_imageNull = true;
        Native n;
        PutSize(n.payload, 16);
        n.payload.insert(n.payload.end(), 16, 0);
        FakeStream s = Build(n);
        RwTexture* tex = nullptr;
        CHECK(_rwOpenGLNativeTextureReadD3D8(AsStream(s),
                                             &tex) == 0);
        CHECK(Logged("RasterDestroy") &&
              !Logged("ImageDestroy"));
    }
    {
        Reset(); // engine malloc null: free(size) quirk
        g_cFormat = 0x00;
        g_engineMallocNull = true;
        Native n;
        PutSize(n.payload, 16);
        n.payload.insert(n.payload.end(), 16, 0);
        FakeStream s = Build(n);
        RwTexture* tex = nullptr;
        CHECK(_rwOpenGLNativeTextureReadD3D8(AsStream(s),
                                             &tex) == 0);
        CHECK(g_engineFrees.size() == 1 &&
              g_engineFrees[0] == 16);
        CHECK(Logged("ImageDestroy") &&
              Logged("RasterDestroy"));
    }
    {
        Reset(); // data short
        g_cFormat = 0x00;
        Native n;
        PutSize(n.payload, 16);
        n.payload.insert(n.payload.end(), 5, 0);
        FakeStream s = Build(n);
        RwTexture* tex = nullptr;
        CHECK(_rwOpenGLNativeTextureReadD3D8(AsStream(s),
                                             &tex) == 0);
        CHECK(g_engineFrees.size() == 1 &&
              g_engineFrees[0] > 0x10000);
        CHECK(Logged("ImageDestroy") &&
              Logged("RasterDestroy"));
    }
    // Texture create failure destroys the raster.
    {
        Reset();
        g_textureNull = true;
        Native n;
        n.numMipLevels = 0;
        FakeStream s = Build(n);
        RwTexture* tex = nullptr;
        CHECK(_rwOpenGLNativeTextureReadD3D8(AsStream(s),
                                             &tex) == 0);
        CHECK(tex == nullptr && Logged("RasterDestroy"));
    }

    if (failures == 0)
        std::printf("test_d3d8_tex: all checks passed\n");
    return failures ? 1 : 0;
}
