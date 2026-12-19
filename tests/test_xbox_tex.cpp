// Host tests for XboxTex (xboxtex.cpp). No device, no game
// process. Already-reversed externals (RwRaster*, RwTexture*,
// wrapped_glCompressedTexImage2D, RasterExtOffset) get weak
// recording stubs so the real definitions win when linked
// into the full suite; RwStreamRead/RwStreamSkip (not
// reversed) get strong fakes with the original mangled
// names.
#undef NDEBUG
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "../source/game/Renderer/XboxTex.h"

// Declared in XboxTex.cpp (RwStreamFree.h conflicts).
RwStream* RwStreamSkip(RwStream* stream, uint32 offset);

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

static std::vector<std::string> g_log;
static int32 g_rasterArgs[4];
static int32 g_stride = 0;
static uint8 g_cFlags = 0xFF;
static uint8 g_palette[1024];
static bool g_textureCreateNull = false;
static std::string g_setName, g_setMask;

static _rwGlRasterExt* ExtOf(RwRaster* r) {
    return reinterpret_cast<_rwGlRasterExt*>(
        reinterpret_cast<uint8*>(r) + RasterExtOffset);
}
static bool Logged(const std::string& s) {
    for (auto& e : g_log)
        if (e == s)
            return true;
    return false;
}

// ---- weak stubs: already reversed --------------------------------
__attribute__((weak)) RwRaster* RwRasterCreate(int32 w, int32 h,
                                               int32 depth,
                                               int32 flags) {
    g_rasterArgs[0] = w;
    g_rasterArgs[1] = h;
    g_rasterArgs[2] = depth;
    g_rasterArgs[3] = flags;
    g_log.push_back("RasterCreate");
    uint8* buf = static_cast<uint8*>(std::calloc(1, 0x48 + 0x28));
    RwRaster* r = reinterpret_cast<RwRaster*>(buf);
    r->width = w;
    r->height = h;
    r->stride = g_stride;
    buf[0x2D] = g_cFlags;
    return r;
}
__attribute__((weak)) RwBool RwRasterDestroy(RwRaster*) {
    g_log.push_back("RasterDestroy");
    return 1;
}
__attribute__((weak)) uint8* RwRasterLockPalette(RwRaster*,
                                                 int32 mode) {
    g_log.push_back("LockPalette:" + std::to_string(mode));
    return g_palette;
}
__attribute__((weak)) RwRaster* RwRasterUnlockPalette(
    RwRaster* r) {
    g_log.push_back("UnlockPalette");
    return r;
}
__attribute__((weak)) RwTexture* RwTextureCreate(RwRaster* raster) {
    g_log.push_back("TextureCreate");
    if (g_textureCreateNull)
        return nullptr;
    RwTexture* t =
        static_cast<RwTexture*>(std::calloc(1, sizeof(*t)));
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

struct Upload {
    int32 level, width, height, imageSize;
    uint32 format;
    bool hasMips;
    uint8 first;
};
static std::vector<Upload> g_uploads;
__attribute__((weak)) void wrapped_glCompressedTexImage2D(
    RQTexture*& target, int32 level, uint32 internalformat,
    int32 width, int32 height, int32 imageSize,
    const void* data, bool hasMips) {
    Upload u{level, width, height, imageSize, internalformat,
             hasMips,
             data ? static_cast<const uint8*>(data)[0] : uint8(0)};
    g_uploads.push_back(u);
    g_log.push_back("Upload");
    if (!target)
        target = reinterpret_cast<RQTexture*>(uintptr_t(0x1234));
}

// ---- strong fakes: RwStreamRead / RwStreamSkip -------------------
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
static uint32 g_skip = 0xFFFFFFFF;
RwStream* RwStreamSkip(RwStream* stream, uint32 offset) {
    FakeStream* s = reinterpret_cast<FakeStream*>(stream);
    g_skip = offset;
    s->pos += offset;
    g_log.push_back("Skip");
    return stream;
}
static RwStream* AsStream(FakeStream& s) {
    return reinterpret_cast<RwStream*>(&s);
}

// ---- stream builder ----------------------------------------------
struct Native {
    int32 filterAndAddress = 0x0000ABCD;
    const char* name = "texname";
    const char* mask = "texmask";
    int32 format = 0x0100;
    uint16 alpha = 0;
    uint16 cube = 0;
    uint16 width = 8;
    uint16 height = 8;
    uint8 depth = 0x20;
    uint8 numMipLevels = 4;
    uint8 type = 0x04;
    uint8 dxtFormat = 0x0C;
    uint32 size = 42;
    std::vector<uint8> payload; // palette + topMip + skipped
};
static FakeStream Build(const Native& n) {
    FakeStream s;
    auto put = [&](const void* p, size_t len) {
        const uint8* b = static_cast<const uint8*>(p);
        s.in.insert(s.in.end(), b, b + len);
    };
    put(&n.filterAndAddress, 4);
    char names[64] = {};
    std::strncpy(names, n.name, 31);
    std::strncpy(names + 32, n.mask, 31);
    put(names, 64);
    _rwXbNativeRaster r{};
    r.format = n.format;
    r.alpha = n.alpha;
    r.cube = n.cube;
    r.width = n.width;
    r.height = n.height;
    r.depth = n.depth;
    r.numMipLevels = n.numMipLevels;
    r.type = n.type;
    r.dxtFormat = n.dxtFormat;
    r.size = n.size;
    put(&r, sizeof(r));
    put(n.payload.data(), n.payload.size());
    return s;
}
static void Reset() {
    g_log.clear();
    g_uploads.clear();
    g_skip = 0xFFFFFFFF;
    g_stride = 0;
    g_cFlags = 0xFF;
    g_textureCreateNull = false;
    g_setName.clear();
    g_setMask.clear();
    std::memset(g_palette, 0, sizeof(g_palette));
}
static RwTexture* ReadOk(const Native& n, FakeStream* out = nullptr) {
    FakeStream s = Build(n);
    RwTexture* tex = nullptr;
    CHECK(_rwOpenGLNativeTextureReadXBOX(AsStream(s),
                                         &tex) == 1);
    CHECK(tex != nullptr);
    if (out)
        *out = s;
    return tex;
}

int main() {
    // ---- GetMipSize ----------------------------------------------
    {
        RwRaster raster{};
        raster.stride = 100;
        CHECK(GetMipSize(&raster, 999, 1, 8, 8) == 32);
        CHECK(GetMipSize(nullptr, 0, 1, 2, 2) == 8); // clamp 4x4/2
        CHECK(GetMipSize(nullptr, 0, 3, 2, 8) == 32);
        CHECK(GetMipSize(nullptr, 0, 5, 8, 4) == 32);
        CHECK(GetMipSize(nullptr, 0, 2, 8, 8) == 64); // only 1 halves
        CHECK(GetMipSize(&raster, 0, 0, 8, 8) == 800); // stride*h
    }

    // ---- DecodeDXTColorBlock -------------------------------------
    {
        // color1 red 0xF800, color2 blue 0x001F, row0 0,1,2,3.
        uint8 block[8] = {0x00, 0xF8, 0x1F, 0x00,
                          0xE4, 0,    0,    0};
        uint32 px[16];
        for (auto& p : px)
            p = 0xFF000000;
        DecodeDXTColorBlock(block, px, 4, false);
        CHECK(px[0] == 0xFF0000F8);
        CHECK(px[1] == 0xFFF80000);
        // Green/blue interp uses the 0xAAAAAAAB magic with
        // lsr #32 (floor(2N/3) of the pre-shifted numerator),
        // red lsr #33 (exact /3) -- TERAMATI 0x247BF4.
        CHECK(px[2] == 0xFF5200A5);
        CHECK(px[3] == 0xFFA50052);
        // Expanded table0 (0xF8) <= table1 (0xF80000): 1-bit
        // alpha path when doColorCompare.
        DecodeDXTColorBlock(block, px, 4, true);
        CHECK(px[0] == 0xFF0000F8);
        CHECK(px[1] == 0xFFF80000);
        CHECK(px[2] == 0xFF7C007C); // averaged, opaque
        CHECK(px[3] == 0x007C007C); // averaged, alpha 0
        // Green interp is the same 2N/3 magic.
        uint8 green[8] = {0xE0, 0x07, 0, 0, 0xE4, 0, 0, 0};
        for (auto& p : px)
            p = 0xFF000000;
        DecodeDXTColorBlock(green, px, 4, true);
        CHECK(px[0] == 0xFF00FC00);
        CHECK(px[2] == 0xFF00A800);
        CHECK(px[3] == 0xFF005400);
        // Pitch is honoured. The decoder always ORs a 4x4
        // block at row*pitch+col, so pitch 2 spans indices
        // 0..9; wide[8] overflowed (batch27 asan-rest.md §6).
        uint32 wide[16] = {};
        uint8 solid[8] = {0x00, 0xF8, 0x00, 0xF8, 0, 0, 0, 0};
        DecodeDXTColorBlock(solid, wide, 2, false);
        CHECK(wide[0] == 0xF8 && wide[2] == 0xF8 &&
              wide[6] == 0xF8);
    }

    // ---- CreateUncompressedImage ---------------------------------
    {
        uint8 dxt1[8] = {0x00, 0xF8, 0x1F, 0x00, 0xE4, 0, 0, 0};
        uint32* img = CreateUncompressedImage(dxt1, 1, 4, 4, 0);
        CHECK(img[0] == 0xFF0000F8 && img[3] == 0xFFA50052);
        std::free(img);
        img = CreateUncompressedImage(dxt1, 1, 4, 4, 1);
        CHECK(img[3] == 0x007C007C); // hasAlpha -> compare
        std::free(img);
        // Non-multiple-of-4: 0xFF fill, data untouched.
        img = CreateUncompressedImage(dxt1, 1, 5, 4, 0);
        CHECK(img[0] == 0xFFFFFFFF && img[19] == 0xFFFFFFFF);
        std::free(img);
        // Unknown format: zeroed.
        img = CreateUncompressedImage(dxt1, 2, 4, 4, 0);
        CHECK(img[0] == 0 && img[15] == 0);
        std::free(img);
        // Two blocks side by side wrap correctly.
        uint8 two[16] = {};
        std::memcpy(two, dxt1, 8);
        two[8] = 0x1F; // second block color1 blue, indices 0
        img = CreateUncompressedImage(two, 1, 8, 4, 0);
        CHECK(img[0] == 0xFF0000F8 && img[4] == 0xFFF80000);
        CHECK(img[8] == 0xFF0000F8 && img[12] == 0xFFF80000);
        std::free(img);
        // DXT3 explicit alpha nibbles << 4.
        uint8 dxt3[16] = {0x21, 0, 0, 0, 0, 0, 0, 0,
                          0x00, 0xF8, 0x00, 0xF8, 0, 0, 0, 0};
        img = CreateUncompressedImage(dxt3, 3, 4, 4, 0);
        CHECK(img[0] == 0x100000F8 && img[1] == 0x200000F8);
        std::free(img);
        // DXT5 alpha0 > alpha1: /7 table.
        uint8 dxt5[16] = {255, 0, 0x88, 0, 0, 0, 0, 0,
                          0x00, 0xF8, 0x00, 0xF8, 0, 0, 0, 0};
        // indices: p0=0, p1=1, p2=2 (bits 0,3,6 of 0x88..)
        img = CreateUncompressedImage(dxt5, 5, 4, 4, 0);
        CHECK((img[0] >> 24) == 255);
        CHECK((img[1] >> 24) == 0);
        CHECK((img[2] >> 24) == 218); // 6*255/7
        std::free(img);
        // DXT5 alpha0 <= alpha1: still /7 (quirk, not /5).
        dxt5[0] = 0;
        dxt5[1] = 255;
        img = CreateUncompressedImage(dxt5, 5, 4, 4, 0);
        CHECK((img[2] >> 24) == 36); // 255/7, not 51
        std::free(img);
    }

    // ---- ReadXBOX: basic DXT1 (0xC -> 1) -------------------------
    {
        Reset();
        Native n;
        n.payload.assign(42, 0xAB); // 32 top mip + 10 skipped
        FakeStream s;
        RwTexture* tex = ReadOk(n, &s);
        CHECK(g_rasterArgs[0] == 8 && g_rasterArgs[1] == 8 &&
              g_rasterArgs[2] == 0x20 &&
              g_rasterArgs[3] == (0x0100 | 0x04));
        CHECK(g_uploads.size() == 1);
        CHECK(g_uploads[0].format == 0x83F0); // alpha 0
        CHECK(g_uploads[0].level == 0 &&
              g_uploads[0].width == 8 &&
              g_uploads[0].height == 8 &&
              g_uploads[0].imageSize == 32 &&
              !g_uploads[0].hasMips &&
              g_uploads[0].first == 0xAB);
        CHECK(g_skip == 10); // size 42 - mipSize 32
        CHECK(s.pos == s.in.size());
        CHECK(tex->filterAddressing == 0x1234ABCD);
        CHECK(g_setName == "texname" && g_setMask == "texmask");
        _rwGlRasterExt* ext = ExtOf(tex->raster);
        CHECK(ext->dxtFormat == 1 && ext->alpha == 0 &&
              ext->cube == 0 && ext->tex != nullptr);
    }
    // alpha uint16 decides GL format; rasExt gets low byte.
    {
        Reset();
        Native n;
        n.alpha = 0x100;
        n.payload.assign(42, 0);
        RwTexture* tex = ReadOk(n);
        CHECK(g_uploads[0].format == 0x83F1);
        CHECK(ExtOf(tex->raster)->alpha == 0);
    }
    // dxtFormat remaps: 0xF + format 0x8500 -> 5, else 3;
    // stored 3 -> 5.
    {
        Reset();
        Native n;
        n.dxtFormat = 0x0F;
        n.format = 0x8500;
        n.size = 64;
        n.payload.assign(64, 0);
        RwTexture* tex = ReadOk(n);
        CHECK(ExtOf(tex->raster)->dxtFormat == 5);
        CHECK(g_uploads[0].format == 0x83F3);
        CHECK(g_skip == 0);
    }
    {
        Reset();
        Native n;
        n.dxtFormat = 0x0F;
        n.format = 0x0100;
        n.size = 64;
        n.payload.assign(64, 0);
        RwTexture* tex = ReadOk(n);
        CHECK(ExtOf(tex->raster)->dxtFormat == 3);
        CHECK(g_uploads[0].format == 0x83F2);
    }
    {
        Reset();
        Native n;
        n.dxtFormat = 3; // >= 2 -> 5
        n.size = 64;
        n.payload.assign(64, 0);
        RwTexture* tex = ReadOk(n);
        CHECK(ExtOf(tex->raster)->dxtFormat == 5);
        CHECK(g_uploads[0].format == 0x83F3);
    }
    // dxtFormat 0: mipSize from stride, upload size from blocks.
    {
        Reset();
        g_stride = 16;
        Native n;
        n.dxtFormat = 0;
        n.width = 4;
        n.height = 4;
        n.size = 64;
        n.payload.assign(64, 0xCD);
        ReadOk(n);
        CHECK(g_uploads[0].format == 0x83F1);
        CHECK(g_uploads[0].imageSize == 16); // not 64
        CHECK(g_skip == 0);                  // 64 - 64
    }
    // Palette paths.
    {
        Reset();
        Native n;
        n.format = 0x4000;
        n.payload.assign(128 + 42, 0x5A);
        ReadOk(n);
        CHECK(Logged("LockPalette:1") && Logged("UnlockPalette"));
        CHECK(g_palette[0] == 0x5A && g_palette[127] == 0x5A);
        CHECK(g_skip == 10);
    }
    {
        Reset();
        Native n;
        n.format = 0x6000; // both bits: 128 wins
        n.payload.assign(128 + 42, 0x5A);
        ReadOk(n);
        CHECK(g_skip == 10);
    }
    {
        Reset();
        Native n;
        n.format = 0x2000;
        n.payload.assign(1024 + 42, 0x5A);
        ReadOk(n);
        CHECK(g_palette[1023] == 0x5A);
        CHECK(g_skip == 10);
    }
    {
        Reset(); // short palette: no unlock, out untouched
        Native n;
        n.format = 0x4000;
        n.payload.assign(64, 0);
        FakeStream s = Build(n);
        RwTexture* tex = reinterpret_cast<RwTexture*>(uintptr_t(7));
        CHECK(_rwOpenGLNativeTextureReadXBOX(AsStream(s),
                                             &tex) == 0);
        CHECK(tex == reinterpret_cast<RwTexture*>(uintptr_t(7)));
        CHECK(Logged("LockPalette:1") && !Logged("UnlockPalette"));
        CHECK(g_uploads.empty());
    }
    // Cube: no pixel data read, flags | 0x80, cFlags bit 7 clear.
    {
        Reset();
        Native n;
        n.cube = 1;
        RwTexture* tex = ReadOk(n);
        CHECK(g_rasterArgs[3] == (0x0100 | 0x04 | 0x80));
        CHECK(reinterpret_cast<uint8*>(tex->raster)[0x2D] ==
              0x7F);
        CHECK(g_uploads.empty() && g_skip == 0xFFFFFFFF);
        CHECK(ExtOf(tex->raster)->cube == 1);
    }
    // cube 0x100: create flags get 0x80 but rasExt cube byte
    // is 0, so the data path runs.
    {
        Reset();
        Native n;
        n.cube = 0x100;
        n.payload.assign(42, 0);
        RwTexture* tex = ReadOk(n);
        CHECK(g_rasterArgs[3] & 0x80);
        CHECK(ExtOf(tex->raster)->cube == 0);
        CHECK(g_uploads.size() == 1);
    }
    // Short reads / texture-create failure.
    {
        Reset();
        FakeStream s;
        s.in.assign(10, 0);
        RwTexture* tex = nullptr;
        CHECK(_rwOpenGLNativeTextureReadXBOX(AsStream(s),
                                             &tex) == 0);
        CHECK(tex == nullptr && g_uploads.empty());
    }
    {
        Reset();
        Native n;
        n.payload.assign(10, 0); // short top mip
        FakeStream s = Build(n);
        RwTexture* tex = nullptr;
        CHECK(_rwOpenGLNativeTextureReadXBOX(AsStream(s),
                                             &tex) == 0);
        CHECK(tex == nullptr && g_uploads.empty());
    }
    {
        Reset();
        g_textureCreateNull = true;
        Native n;
        n.payload.assign(42, 0);
        FakeStream s = Build(n);
        RwTexture* tex = nullptr;
        CHECK(_rwOpenGLNativeTextureReadXBOX(AsStream(s),
                                             &tex) == 0);
        CHECK(tex == nullptr && Logged("RasterDestroy"));
    }

    if (failures == 0)
        std::printf("test_xbox_tex: all checks passed\n");
    return failures ? 1 : 0;
}
