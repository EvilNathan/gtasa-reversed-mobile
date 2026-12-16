// Host tests for TexCreate (texcreate.cpp). No device, no
// game process. Already-reversed externals (RwRaster*,
// RwTexture*, RQTexture::Create/GetTextureSize, RasterExtOffset
// from BaIntoGl.cpp) get weak recording stubs so the real
// definitions win when linked into the full suite;
// RwStreamRead (wrapper-known, not reversed) gets a strong
// fake with the original mangled name.
#undef NDEBUG
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "../source/game/Renderer/TexCreate.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- recording state ---------------------------------------------
__attribute__((weak)) int32 RasterExtOffset = 0x48;

struct FakeTex : RQTexture {
    FakeTex() : RQTexture(TF_RGBA_8888, 0, 0, false) {}
    void UploadMip(uint32 mip, const void* data) override;
    void Select(uint32) override {}
    void SetWrap(RQWrapMode x, RQWrapMode y) override;
    void SetMipMode(RQMipMode mode) override;
};
struct Upload {
    uint32 mip;
    uint8 bytes[16];
};
static std::vector<Upload> g_uploads;
static std::vector<std::string> g_log;
static RQTextureFormat g_createFormat;
static uint32 g_createW, g_createH;
static bool g_createMips;
static FakeTex* g_lastTex = nullptr;

void FakeTex::UploadMip(uint32 mip, const void* data) {
    Upload u{};
    u.mip = mip;
    std::memcpy(u.bytes, data, 16);
    g_uploads.push_back(u);
    g_log.push_back("UploadMip");
}
void FakeTex::SetWrap(RQWrapMode x, RQWrapMode y) {
    g_log.push_back("SetWrap:" + std::to_string(x) + "," +
                    std::to_string(y));
}
void FakeTex::SetMipMode(RQMipMode mode) {
    g_log.push_back("SetMipMode:" + std::to_string(mode));
}
static bool Logged(const std::string& s) {
    for (auto& e : g_log)
        if (e == s)
            return true;
    return false;
}
static int LogCount(const std::string& s) {
    int n = 0;
    for (auto& e : g_log)
        if (e == s)
            ++n;
    return n;
}

// ---- weak stubs: already reversed --------------------------------
__attribute__((weak)) RQTexture::~RQTexture() {}
__attribute__((weak)) void RQTexture::SetAniso(RQAnisoMode) {}
__attribute__((weak)) void RQTexture::SetWrap(RQWrapMode, RQWrapMode) {}
__attribute__((weak)) void RQTexture::SetMipMode(RQMipMode) {}
__attribute__((weak)) RQTexture* RQTexture::Create(
    RQTextureFormat format, uint32 width, uint32 height,
    bool hasMips) {
    g_createFormat = format;
    g_createW = width;
    g_createH = height;
    g_createMips = hasMips;
    g_log.push_back("RQCreate");
    g_lastTex = new FakeTex();
    return g_lastTex;
}
__attribute__((weak)) uint32 RQTexture::GetTextureSize(
    uint32 width, uint32 height, RQTextureFormat) {
    return width * height * 4 + 64;
}

static int32 g_rasterArgs[4];
static uint8 g_nextCFormat = 0x05;
static uint16 g_nextPrivateFlags = 0;
static uint8 g_nextCube = 0;
static bool g_rasterCreateNull = false;
static std::vector<uint8*> g_rasters;
static uint8 g_lockBuffer[256];

static _rwGlRasterExt* ExtOf(RwRaster* r) {
    return reinterpret_cast<_rwGlRasterExt*>(
        reinterpret_cast<uint8*>(r) + RasterExtOffset);
}
__attribute__((weak)) RwRaster* RwRasterCreate(int32 w, int32 h,
                                               int32 depth,
                                               int32 flags) {
    g_rasterArgs[0] = w;
    g_rasterArgs[1] = h;
    g_rasterArgs[2] = depth;
    g_rasterArgs[3] = flags;
    g_log.push_back("RasterCreate");
    if (g_rasterCreateNull)
        return nullptr;
    uint8* buf = static_cast<uint8*>(std::calloc(1, 0x48 + 0x28));
    g_rasters.push_back(buf);
    RwRaster* r = reinterpret_cast<RwRaster*>(buf);
    r->width = w;
    r->height = h;
    buf[0x2E] = g_nextCFormat;
    *reinterpret_cast<uint16*>(buf + 0x40) = g_nextPrivateFlags;
    ExtOf(r)->cube = g_nextCube;
    return r;
}
__attribute__((weak)) RwBool RwRasterDestroy(RwRaster*) {
    g_log.push_back("RasterDestroy");
    return 1;
}
__attribute__((weak)) uint8* RwRasterLock(RwRaster*, uint8 level,
                                          int32 mode) {
    g_log.push_back("RasterLock:" + std::to_string(level) + "," +
                    std::to_string(mode));
    std::memset(g_lockBuffer, 0, sizeof(g_lockBuffer));
    return g_lockBuffer;
}
__attribute__((weak)) RwRaster* RwRasterUnlock(RwRaster* r) {
    g_log.push_back("RasterUnlock");
    return r;
}

static bool g_textureCreateNull = false;
static std::string g_setName, g_setMask;
__attribute__((weak)) RwTexture* RwTextureCreate(RwRaster* raster) {
    g_log.push_back("TextureCreate");
    if (g_textureCreateNull)
        return nullptr;
    RwTexture* t = static_cast<RwTexture*>(std::calloc(1, sizeof(*t)));
    t->raster = raster;
    t->filterAddressing = 0x12340000;
    return t;
}
__attribute__((weak)) RwTexture* RwTextureSetName(RwTexture* t,
                                                  const char* name) {
    g_setName = name;
    return t;
}
__attribute__((weak)) RwTexture* RwTextureSetMaskName(
    RwTexture* t, const char* name) {
    g_setMask = name;
    return t;
}

// ---- strong fake: RwStreamRead (not reversed) --------------------
struct FakeStream {
    std::vector<uint8> in;
    size_t pos = 0;
};
uint32 RwStreamRead(RwStream* stream, void* data, uint32 length) {
    FakeStream* s = reinterpret_cast<FakeStream*>(stream);
    size_t avail = s->in.size() - s->pos;
    size_t n = avail < length ? avail : length;
    std::memcpy(data, s->in.data() + s->pos, n);
    s->pos += n;
    return static_cast<uint32>(n);
}
static RwStream* AsStream(FakeStream& s) {
    return reinterpret_cast<RwStream*>(&s);
}
template <typename T>
static void Append(FakeStream& s, const T& v) {
    const uint8* p = reinterpret_cast<const uint8*>(&v);
    s.in.insert(s.in.end(), p, p + sizeof(T));
}
static void AppendBytes(FakeStream& s, const uint8* p, size_t n) {
    s.in.insert(s.in.end(), p, p + n);
}
static void Reset() {
    g_uploads.clear();
    g_log.clear();
    g_nextCFormat = 0x05;
    g_nextPrivateFlags = 0;
    g_nextCube = 0;
    g_rasterCreateNull = false;
    g_textureCreateNull = false;
    g_setName.clear();
    g_setMask.clear();
}

int main() {
    // ---- GetNumLevels / GetNumPixels ----
    CHECK(GetNumLevels(1, 1) == 1);
    CHECK(GetNumLevels(0, 0) == 2);
    CHECK(GetNumLevels(4, 4) == 3);
    CHECK(GetNumLevels(5, 3) == 3);
    CHECK(GetNumLevels(256, 1) == 9);
    CHECK(GetNumLevels(3, 1) == 2);
    CHECK(GetNumPixels(1, 1) == 1);
    CHECK(GetNumPixels(0, 0) == 1);
    CHECK(GetNumPixels(4, 4) == 21);
    CHECK(GetNumPixels(2, 2) == 5);
    CHECK(GetNumPixels(3, 1) == 4);

    // ---- GetDataHasAlpha ----
    {
        uint8 img[8] = {0, 0, 0, 255, 9, 9, 9, 254};
        CHECK(GetDataHasAlpha(img, 2, 1) == 1);
        img[7] = 255;
        CHECK(GetDataHasAlpha(img, 2, 1) == 0);
        CHECK(GetDataHasAlpha(img, 0, 0) == 0);
    }

    // ---- GetDataAsMips ----
    {
        uint8 img[16] = {0, 0, 0, 255,   10, 20, 30, 255,
                         20, 40, 60, 255, 30, 60, 90, 255};
        uint8* out = GetDataAsMips(img, 2, 2, false);
        CHECK(std::memcmp(out, img, 16) == 0);
        CHECK(out[16] == 15 && out[17] == 30 && out[18] == 45 &&
              out[19] == 255);
        std::free(out);
    }
    {
        // hasAlpha donor: first nonzero-alpha sample (TR)
        // replaces the zero-alpha ones.
        uint8 img[16] = {100, 100, 100, 0, 10, 20, 30, 200,
                         50, 50, 50, 0,    60, 60, 60, 0};
        uint8* out = GetDataAsMips(img, 2, 2, true);
        CHECK(out[16] == 10 && out[17] == 20 && out[18] == 30 &&
              out[19] == 200);
        std::free(out);
        // Without hasAlpha the plain average is used.
        out = GetDataAsMips(img, 2, 2, false);
        CHECK(out[16] == (100 + 10 + 50 + 60 + 2) / 4);
        std::free(out);
    }
    {
        // Degenerate 1x2 / 4x1: pixel 0 sampled everywhere.
        uint8 img[8] = {10, 20, 30, 40, 200, 200, 200, 200};
        uint8* out = GetDataAsMips(img, 1, 2, false);
        CHECK(std::memcmp(out + 8, img, 4) == 0);
        std::free(out);
        uint8 img4[16] = {7, 8, 9, 10};
        out = GetDataAsMips(img4, 4, 1, false);
        CHECK(std::memcmp(out + 16, img4, 4) == 0);
        CHECK(std::memcmp(out + 20, img4, 4) == 0);
        CHECK(std::memcmp(out + 24, img4, 4) == 0); // 1x1 level
        std::free(out);
        // 1x1: plain copy, no mip appended.
        out = GetDataAsMips(img, 1, 1, true);
        CHECK(out != img && std::memcmp(out, img, 4) == 0);
        std::free(out);
    }

    // ---- CreateTextureData ----
    {
        NativeTextureInfo info =
            CreateTextureData(rwID_PCD3D9, nullptr);
        uint8 zero[sizeof(info)] = {};
        CHECK(std::memcmp(&info, zero, sizeof(info)) == 0);
    }

    // ---- d3d helpers ----
    CHECK(d3dhasAlpha(21, 0) && d3dhasAlpha(23, 0));
    CHECK(d3dhasAlpha(0x33545844, 0)); // DXT3
    CHECK(d3dhasAlpha(0x35545844, 0)); // DXT5
    CHECK(!d3dhasAlpha(0x31545844, 0)); // DXT1, no flag
    CHECK(d3dhasAlpha(0x31545844, 1));
    CHECK(!d3dhasAlpha(20, 0) && d3dhasAlpha(20, 3));
    CHECK(d3dToRQ(0x33545844, 0) == TF_DXT3);
    CHECK(d3dToRQ(0x35545844, 0) == TF_DXT5);
    CHECK(d3dToRQ(0x31545844, 0) == TF_DXT1);
    CHECK(d3dToRQ(0x31545844, 1) == TF_DXT1A);
    CHECK(d3dToRQ(21, 1) == TF_RGBA_8888);
    CHECK(d3dToRQ(0, 0) == TF_RGBA_8888);
    CHECK(d3dShouldSwap(21) == 1 && d3dShouldSwap(22) == 1);
    CHECK(d3dShouldSwap(23) == 0 && d3dShouldSwap(0) == 0);

    // ---- ReadTextureDataRaster: uncompressed, alpha ----
    {
        Reset();
        NativeTextureInfo info{};
        info.numLevels = 2;
        info.alpha = 1;
        info.width = 2;
        info.height = 2;
        info.format = 0;
        uint8 pixels[12];
        for (int i = 0; i < 12; ++i)
            pixels[i] = static_cast<uint8>(i + 1);
        info.allPixelSize = sizeof(pixels);
        FakeStream s;
        AppendBytes(s, reinterpret_cast<uint8*>(&info), 0x14);
        AppendBytes(s, pixels, sizeof(pixels));
        RwRaster* r = ReadTextureDataRaster(9, AsStream(s), 0);
        CHECK(r != nullptr);
        CHECK(g_rasterArgs[0] == 2 && g_rasterArgs[1] == 2 &&
              g_rasterArgs[2] == 0x20 && g_rasterArgs[3] == 0x8504);
        CHECK(g_createFormat == TF_RGB_565 && g_createMips);
        CHECK(Logged("SetWrap:0,0"));
        CHECK(g_uploads.size() == 2);
        CHECK(g_uploads[0].mip == 0 && g_uploads[0].bytes[0] == 1);
        CHECK(g_uploads[1].mip == 1 && g_uploads[1].bytes[0] == 9);
        CHECK(Logged("SetMipMode:2"));
        CHECK(ExtOf(r)->dxtFormat == 0 && ExtOf(r)->cube == 0 &&
              ExtOf(r)->alpha == 1);
    }
    // Uncompressed, no alpha, single level 4x4.
    {
        Reset();
        NativeTextureInfo info{};
        info.numLevels = 1;
        info.alpha = 0;
        info.width = 4;
        info.height = 4;
        info.allPixelSize = 32;
        FakeStream s;
        AppendBytes(s, reinterpret_cast<uint8*>(&info), 0x14);
        uint8 pixels[32] = {};
        AppendBytes(s, pixels, sizeof(pixels));
        RwRaster* r = ReadTextureDataRaster(0, AsStream(s), 0);
        CHECK(r != nullptr);
        CHECK(g_rasterArgs[3] == 0x8604);
        CHECK(g_createFormat == TF_RGBA_4444 && !g_createMips);
        CHECK(g_uploads.size() == 1);
    }
    // Compressed: size table prefix.
    {
        Reset();
        NativeTextureInfo info{};
        info.numLevels = 2;
        info.alpha = 0;
        info.width = 2;
        info.height = 2;
        info.format = 0x44;
        info.allPixelSize = 8 + 8 + 4;
        FakeStream s;
        AppendBytes(s, reinterpret_cast<uint8*>(&info), 0x14);
        uint32 sizes[2] = {8, 4};
        Append(s, sizes[0]);
        Append(s, sizes[1]);
        uint8 mip0[8] = {1, 2, 3, 4, 5, 6, 7, 8};
        uint8 mip1[4] = {9, 10, 11, 12};
        AppendBytes(s, mip0, 8);
        AppendBytes(s, mip1, 4);
        RwRaster* r = ReadTextureDataRaster(0, AsStream(s), 0);
        CHECK(r != nullptr);
        CHECK(g_createFormat == TF_RGB_565);
        CHECK(ExtOf(r)->dxtFormat == 0x44);
        CHECK(g_uploads.size() == 2);
        CHECK(g_uploads[0].bytes[0] == 1 &&
              g_uploads[1].bytes[0] == 9);
    }
    // makeCubeMap: no uploads, no SetMipMode.
    {
        Reset();
        NativeTextureInfo info{};
        info.numLevels = 1;
        info.width = 2;
        info.height = 2;
        info.allPixelSize = 8;
        FakeStream s;
        AppendBytes(s, reinterpret_cast<uint8*>(&info), 0x14);
        uint8 pixels[8] = {};
        AppendBytes(s, pixels, 8);
        RwRaster* r = ReadTextureDataRaster(0, AsStream(s), 1);
        CHECK(r != nullptr);
        CHECK(g_uploads.empty());
        CHECK(!Logged("SetMipMode:2"));
    }
    // Short header / short data.
    {
        Reset();
        FakeStream s;
        uint8 few[5] = {};
        AppendBytes(s, few, 5);
        CHECK(ReadTextureDataRaster(0, AsStream(s), 0) == nullptr);
        NativeTextureInfo info{};
        info.allPixelSize = 100;
        FakeStream s2;
        AppendBytes(s2, reinterpret_cast<uint8*>(&info), 0x14);
        AppendBytes(s2, few, 5);
        CHECK(ReadTextureDataRaster(0, AsStream(s2), 0) == nullptr);
        CHECK(!Logged("RasterCreate"));
    }

    // ---- D3D9: uncompressed swap + CPU copy ----
    {
        Reset();
        g_nextPrivateFlags = 0x100; // rwRASTERMAINTAINCPU
        _rwD3D9NativeTexture tex{};
        tex.filterAndAddress = 0xF123;
        std::strcpy(tex.name, "diffuse");
        std::strcpy(tex.mask, "mask");
        _rwD3D9NativeRaster ras{};
        ras.d3dFormat = 21;
        ras.width = 2;
        ras.height = 2;
        ras.numMipLevels = 1;
        FakeStream s;
        AppendBytes(s,
                    reinterpret_cast<uint8*>(&tex) + 4, 0x44);
        Append(s, ras);
        uint32 size = 16;
        Append(s, size);
        uint8 pixels[16] = {1, 2, 3, 4, 5, 6, 7, 8,
                            9, 10, 11, 12, 13, 14, 15, 16};
        AppendBytes(s, pixels, 16);
        RwTexture* out = nullptr;
        CHECK(_rwOpenGLNativeTextureReadD3D9(AsStream(s), &out) ==
              1);
        CHECK(out != nullptr);
        CHECK(g_rasterArgs[3] == 0x604);
        CHECK(g_createFormat == TF_RGBA_8888 && !g_createMips);
        CHECK(g_uploads.size() == 1);
        // R/B swapped per pixel.
        CHECK(g_uploads[0].bytes[0] == 3 &&
              g_uploads[0].bytes[1] == 2 &&
              g_uploads[0].bytes[2] == 1 &&
              g_uploads[0].bytes[3] == 4);
        CHECK(out->raster->cpPixels != nullptr);
        CHECK(out->raster->cpPixels[0] == 3);
        CHECK(Logged("SetMipMode:0"));
        CHECK(ExtOf(out->raster)->alpha == 1 &&
              ExtOf(out->raster)->dxtFormat == 21);
        CHECK(out->filterAddressing == 0x1234F123);
        CHECK(g_setName == "diffuse" && g_setMask == "mask");
    }
    // D3D9: DXT3 with mips (cFormat bit 7 keeps levels).
    {
        Reset();
        g_nextCFormat = 0x85;
        _rwD3D9NativeTexture tex{};
        _rwD3D9NativeRaster ras{};
        ras.d3dFormat = 0x33545844; // DXT3
        ras.width = 2;
        ras.height = 2;
        ras.numMipLevels = 2;
        FakeStream s;
        AppendBytes(s, reinterpret_cast<uint8*>(&tex) + 4, 0x44);
        Append(s, ras);
        uint32 size = 8;
        Append(s, size);
        uint8 mip[8] = {1, 2, 3, 4, 5, 6, 7, 8};
        AppendBytes(s, mip, 8);
        Append(s, size);
        AppendBytes(s, mip, 8);
        RwTexture* out = nullptr;
        CHECK(_rwOpenGLNativeTextureReadD3D9(AsStream(s), &out) ==
              1);
        CHECK(g_rasterArgs[3] == (0x8004 | 0x600));
        CHECK(g_createFormat == TF_DXT3 && g_createMips);
        CHECK(g_uploads.size() == 2);
        CHECK(Logged("SetMipMode:2"));
        CHECK(ExtOf(out->raster)->dxtFormat == 0x44);
    }
    // D3D9 failures: short headers, null raster, short mip.
    {
        Reset();
        FakeStream s;
        uint8 few[3] = {};
        AppendBytes(s, few, 3);
        RwTexture* out = nullptr;
        CHECK(_rwOpenGLNativeTextureReadD3D9(AsStream(s), &out) ==
              0);
        CHECK(out == nullptr && !Logged("RasterCreate"));

        Reset();
        _rwD3D9NativeTexture tex{};
        FakeStream s2;
        AppendBytes(s2, reinterpret_cast<uint8*>(&tex) + 4, 0x44);
        AppendBytes(s2, few, 3);
        CHECK(_rwOpenGLNativeTextureReadD3D9(AsStream(s2), &out) ==
              0);
        CHECK(!Logged("RasterCreate"));

        Reset();
        g_rasterCreateNull = true;
        _rwD3D9NativeRaster ras{};
        ras.width = 2;
        ras.height = 2;
        FakeStream s3;
        AppendBytes(s3, reinterpret_cast<uint8*>(&tex) + 4, 0x44);
        Append(s3, ras);
        CHECK(_rwOpenGLNativeTextureReadD3D9(AsStream(s3), &out) ==
              0);

        Reset();
        FakeStream s4;
        AppendBytes(s4, reinterpret_cast<uint8*>(&tex) + 4, 0x44);
        Append(s4, ras);
        AppendBytes(s4, few, 2); // short mip size
        CHECK(_rwOpenGLNativeTextureReadD3D9(AsStream(s4), &out) ==
              0);
        CHECK(Logged("RasterUnlock")); // quirk: never locked
        CHECK(Logged("RasterDestroy"));
    }
    // D3D9 cube/locked path (flags & 2), cube ext set: 7 faces.
    {
        Reset();
        g_nextCFormat = 0x95;
        g_nextCube = 1;
        _rwD3D9NativeTexture tex{};
        std::strcpy(tex.name, "cube");
        _rwD3D9NativeRaster ras{};
        ras.format = 0x9500;
        ras.d3dFormat = 0x31545844; // DXT1
        ras.width = 2;
        ras.height = 2;
        ras.numMipLevels = 2;
        ras.flags = 2;
        FakeStream s;
        AppendBytes(s, reinterpret_cast<uint8*>(&tex) + 4, 0x44);
        Append(s, ras);
        for (int i = 0; i < 14; ++i) {
            uint32 size = 4;
            Append(s, size);
            uint8 px[4] = {1, 2, 3, 4};
            AppendBytes(s, px, 4);
        }
        RwTexture* out = nullptr;
        CHECK(_rwOpenGLNativeTextureReadD3D9(AsStream(s), &out) ==
              1);
        CHECK(LogCount("RasterLock:0,1") == 7);
        CHECK(LogCount("RasterLock:1,1") == 7);
        CHECK(g_uploads.empty());
        // cFormat bit 4 restored after the read.
        CHECK(reinterpret_cast<uint8*>(out->raster)[0x2E] == 0x95);
        CHECK(g_setName == "cube");
    }
    // Cube path validation failure + short locked data.
    {
        Reset();
        g_nextCFormat = 0x95;
        _rwD3D9NativeTexture tex{};
        _rwD3D9NativeRaster ras{};
        ras.format = 0x1234; // != cFormat << 8
        ras.width = 2;
        ras.height = 2;
        ras.numMipLevels = 1;
        ras.flags = 2;
        FakeStream s;
        AppendBytes(s, reinterpret_cast<uint8*>(&tex) + 4, 0x44);
        Append(s, ras);
        RwTexture* out = nullptr;
        CHECK(_rwOpenGLNativeTextureReadD3D9(AsStream(s), &out) ==
              0);
        CHECK(Logged("RasterDestroy"));

        Reset();
        g_nextCFormat = 0x95;
        ras.format = 0x9500;
        FakeStream s2;
        AppendBytes(s2, reinterpret_cast<uint8*>(&tex) + 4, 0x44);
        Append(s2, ras);
        uint32 size = 16;
        Append(s2, size);
        uint8 px[4] = {};
        AppendBytes(s2, px, 4); // short
        CHECK(_rwOpenGLNativeTextureReadD3D9(AsStream(s2), &out) ==
              0);
        CHECK(Logged("RasterUnlock") && Logged("RasterDestroy"));
    }
    // TextureCreate failure destroys the raster.
    {
        Reset();
        g_textureCreateNull = true;
        _rwD3D9NativeTexture tex{};
        _rwD3D9NativeRaster ras{};
        ras.d3dFormat = 0x31545844;
        ras.width = 1;
        ras.height = 1;
        ras.numMipLevels = 1;
        FakeStream s;
        AppendBytes(s, reinterpret_cast<uint8*>(&tex) + 4, 0x44);
        Append(s, ras);
        uint32 size = 8;
        Append(s, size);
        uint8 px[8] = {};
        AppendBytes(s, px, 8);
        RwTexture* out = nullptr;
        CHECK(_rwOpenGLNativeTextureReadD3D9(AsStream(s), &out) ==
              0);
        CHECK(Logged("RasterDestroy"));
        CHECK(out == nullptr);
    }

    if (failures == 0)
        std::printf("test_tex_create: all checks passed\n");
    return failures ? 1 : 0;
}
