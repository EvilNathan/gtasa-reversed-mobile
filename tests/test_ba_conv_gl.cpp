// Host tests for BaConvGl (baconvgl.cpp). No device, no game
// process. Already-reversed externals get weak recording stubs
// up front so this TU links standalone; the strong definitions
// in their own TUs win when linked into the library.
#include <cstdio>
#include <cstring>
#include <string>

#include "../source/game/Renderer/BaConvGl.h"
#include "../source/game/Renderer/PalQuant.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- weak stubs: already reversed --------------------------------
static std::string g_log;
static bool g_lockFails = false;
__attribute__((weak)) uint8* RwRasterLock(RwRaster*, uint8 level,
                                           int32 mode) {
    g_log += "lock" + std::to_string(level) + "/" +
             std::to_string(mode) + ";";
    return g_lockFails ? nullptr : (uint8*)1;
}
__attribute__((weak)) RwRaster* RwRasterUnlock(RwRaster* r) {
    g_log += "unlock;";
    return r;
}
__attribute__((weak)) RwRaster* RwRasterUnlockPalette(RwRaster* r) {
    g_log += "unlockPal;";
    return r;
}
static int32 g_errorCode = 0;
__attribute__((weak)) int32 _rwerror(int32 code, ...) {
    g_log += "rwerror;";
    return code;
}
__attribute__((weak)) void RwErrorSet(RwError* error) {
    g_log += "errorSet;";
    g_errorCode = error->errorCode;
    CHECK(error->pluginID == 0);
}
__attribute__((weak)) RwBool _rwPalQuantInit(rwPalQuant*) {
    g_log += "pqInit;";
    return 1;
}
__attribute__((weak)) void _rwPalQuantAddImage(rwPalQuant*,
                                                RwImage*, float w) {
    g_log += "pqAdd" + std::to_string((int)w) + ";";
}
__attribute__((weak)) int32 _rwPalQuantResolvePalette(
    RwRGBA* palette, int32 maxcols, rwPalQuant*) {
    g_log += "pqResolve" + std::to_string(maxcols) + ";";
    for (int32 i = 0; i < maxcols; ++i)
        palette[i] = {(uint8)i, (uint8)(i + 1), (uint8)(i + 2),
                      (uint8)(i + 3)};
    return maxcols;
}
static int32 g_matchDepth = -1;
__attribute__((weak)) void _rwPalQuantMatchImage(
    uint8* dst, int32 dstStride, int32 dstDepth, int32 dstPacked,
    rwPalQuant*, RwImage* img) {
    g_log += "pqMatch;";
    g_matchDepth = dstDepth;
    CHECK(dstPacked == 0);
    CHECK(dstStride == 99);
    dst[0] = (uint8)img->width; // marker
}
__attribute__((weak)) void _rwPalQuantTerm(rwPalQuant*) {
    g_log += "pqTerm;";
}
static int32 g_maxTex = 2048;
__attribute__((weak)) int32 _rwOpenGLGetMaxSupportedTextureSize() {
    return g_maxTex;
}
// Simplified GetRasterFormat stand-in: cType = type & 7, depth
// 32, cFormat from type; fails when type has bit 0x40000.
__attribute__((weak)) RwBool _rwOpenGLGetRasterFormat(void*, void* in,
                                                       int32 numIn) {
    RwRaster* r = (RwRaster*)in;
    ((uint8*)r)[0x2C] = (uint8)(numIn & 7);
    ((uint8*)r)[0x2E] = (uint8)(numIn >> 8);
    r->depth = 32;
    return !(numIn & 0x40000);
}

// ---- fixtures -----------------------------------------------------
struct Fixture {
    RwImage image{};
    RwRaster raster{};
    uint8 imagePixels[256];
    uint8 rasterPixels[256];
    RwRGBA imagePalette[256];
    uint8 rasterPalette[1024];
    Fixture() {
        std::memset(imagePixels, 0xEE, sizeof(imagePixels));
        std::memset(rasterPixels, 0xEE, sizeof(rasterPixels));
        std::memset(imagePalette, 0xEE, sizeof(imagePalette));
        std::memset(rasterPalette, 0xEE, sizeof(rasterPalette));
        image = {0, 2, 2, 32, 8, {}, imagePixels, imagePalette};
        raster.parent = &raster;
        raster.cpPixels = rasterPixels;
        raster.palette = rasterPalette;
        raster.width = 2;
        raster.height = 2;
        raster.depth = 32;
        raster.stride = 8;
        g_log.clear();
        g_errorCode = 0;
        g_lockFails = false;
    }
    void SetCFormat(uint8 f) { ((uint8*)&raster)[0x2E] = f; }
    void SetPrivateFlags(uint16 f) {
        *(uint16*)((uint8*)&raster + 0x40) = f;
    }
};

int main() {
    // ---- RGBToPixel / PixelToRGB -------------------------------
    {
        RwRGBA rgba{0x11, 0x22, 0x33, 0x44};
        uint32 pixel = 0;
        CHECK(_rwOpenGLRGBToPixel(&pixel, &rgba, 0x500) == 1);
        CHECK(pixel == 0x11223344u);
        CHECK(_rwOpenGLRGBToPixel(&pixel, &rgba, 0) == 1);
        CHECK(pixel == 0x11223344u);
        // Pal/mip bits outside 0xF00 are ignored.
        CHECK(_rwOpenGLRGBToPixel(&pixel, &rgba, 0xA600) == 1);
        CHECK(pixel == 0x112233FFu);
        pixel = 0xDEADBEEF;
        g_log.clear();
        CHECK(_rwOpenGLRGBToPixel(&pixel, &rgba, 0x700) == 0);
        CHECK(pixel == 0xDEADBEEF); // untouched
        CHECK(g_errorCode == (int32)0x8000000Du);
        CHECK(g_log == "rwerror;errorSet;");

        RwRGBA out{};
        pixel = 0x11223344;
        CHECK(_rwOpenGLPixelToRGB(&out, &pixel, 0x500) == 1);
        CHECK(out.r == 0x11 && out.g == 0x22 && out.b == 0x33 &&
              out.a == 0x44);
        CHECK(_rwOpenGLPixelToRGB(&out, &pixel, 0x600) == 1);
        CHECK(out.a == 0xFF);
        out = {9, 9, 9, 9};
        CHECK(_rwOpenGLPixelToRGB(&out, &pixel, 0x100) == 0);
        CHECK(out.r == 9 && out.a == 9); // untouched
    }

    // ---- ImageSetRaster: guards --------------------------------
    {
        Fixture f;
        f.SetCFormat(0x05);
        f.image.cpPixels = nullptr;
        CHECK(_rwOpenGLImageSetRaster(&f.image, &f.raster, 0) == 0);
        f.image.cpPixels = f.imagePixels;
        f.image.width = 1; // smaller than raster
        CHECK(_rwOpenGLImageSetRaster(&f.image, &f.raster, 0) == 0);
        f.image.width = 2;
        f.image.depth = 8; // non-paletted needs depth 32
        CHECK(_rwOpenGLImageSetRaster(&f.image, &f.raster, 0) == 0);
        f.SetCFormat(0x25); // PAL8 needs depth >= 8
        f.image.depth = 4;
        CHECK(_rwOpenGLImageSetRaster(&f.image, &f.raster, 0) == 0);
        CHECK(g_log.empty()); // no lock on guard failures
        f.image.depth = 32;
        g_lockFails = true;
        CHECK(_rwOpenGLImageSetRaster(&f.image, &f.raster, 0) == 0);
        CHECK(g_log == "lock0/2;");
    }

    // ---- ImageSetRaster: 8888 / 888 ----------------------------
    {
        Fixture f;
        f.SetCFormat(0x05);
        for (int i = 0; i < 16; ++i)
            f.rasterPixels[i] = (uint8)i;
        CHECK(_rwOpenGLImageSetRaster(&f.image, &f.raster, 99) == 1);
        CHECK(std::memcmp(f.imagePixels, f.rasterPixels, 16) == 0);
        CHECK(g_log == "lock0/2;unlock;");
        // Already locked (bit 1): no lock/unlock at all.
        f.SetPrivateFlags(0x2);
        g_log.clear();
        CHECK(_rwOpenGLImageSetRaster(&f.image, &f.raster, 0) == 1);
        CHECK(g_log.empty());

        Fixture g;
        g.SetCFormat(0x06);
        g.raster.stride = 6;
        uint8 src[12] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12};
        std::memcpy(g.rasterPixels, src, 12);
        CHECK(_rwOpenGLImageSetRaster(&g.image, &g.raster, 0) == 1);
        uint8 want[16] = {1, 2, 3, 0xFF, 4, 5, 6, 0xFF,
                          7, 8, 9, 0xFF, 10, 11, 12, 0xFF};
        CHECK(std::memcmp(g.imagePixels, want, 16) == 0);
    }

    // ---- ImageSetRaster: paletted ------------------------------
    {
        // PAL8+888, depth 8: palette 3->4 with alpha FF, indices.
        Fixture f;
        f.SetCFormat(0x26);
        f.image.depth = 8;
        f.image.stride = 2;
        f.raster.stride = 2;
        for (int i = 0; i < 768; ++i)
            f.rasterPalette[i] = (uint8)i;
        uint8 idx[4] = {0, 1, 2, 255};
        std::memcpy(f.rasterPixels, idx, 4);
        CHECK(_rwOpenGLImageSetRaster(&f.image, &f.raster, 0) == 1);
        CHECK(f.imagePalette[1].r == 3 && f.imagePalette[1].g == 4 &&
              f.imagePalette[1].b == 5 && f.imagePalette[1].a == 0xFF);
        CHECK(std::memcmp(f.imagePixels, idx, 4) == 0);
        // UnlockPalette even though palette was never locked.
        CHECK(g_log == "lock0/2;unlock;unlockPal;");

        // PAL4+8888, depth 32: expand through 4-byte palette.
        Fixture g;
        g.SetCFormat(0x45);
        g.raster.stride = 2;
        RwRGBA pal[16]{};
        pal[3] = {10, 20, 30, 40};
        std::memcpy(g.rasterPalette, pal, sizeof(pal));
        uint8 idx2[4] = {3, 3, 3, 3};
        std::memcpy(g.rasterPixels, idx2, 4);
        CHECK(_rwOpenGLImageSetRaster(&g.image, &g.raster, 0) == 1);
        CHECK(g.imagePixels[0] == 10 && g.imagePixels[3] == 40 &&
              g.imagePixels[12] == 10);

        // PAL4+888, depth 4: 16-entry palette + index rows.
        Fixture h;
        h.SetCFormat(0x46);
        h.image.depth = 4;
        h.image.stride = 2;
        h.raster.stride = 2;
        std::memcpy(h.rasterPixels, idx, 4);
        CHECK(_rwOpenGLImageSetRaster(&h.image, &h.raster, 0) == 1);
        CHECK(h.imagePalette[0].a == 0xFF);
        CHECK(std::memcmp(h.imagePixels, idx, 4) == 0);

        // Unsupported depth: error 0x80000008 but returns 1.
        Fixture e;
        e.SetCFormat(0x45);
        e.image.depth = 16;
        CHECK(_rwOpenGLImageSetRaster(&e.image, &e.raster, 0) == 1);
        CHECK(g_errorCode == (int32)0x80000008u);
        CHECK(g_log == "lock0/2;rwerror;errorSet;unlock;unlockPal;");
        // Unsupported format: error 0x8000000D, still returns 1.
        Fixture u;
        u.SetCFormat(0x07);
        CHECK(_rwOpenGLImageSetRaster(&u.image, &u.raster, 0) == 1);
        CHECK(g_errorCode == (int32)0x8000000Du);
        CHECK(g_log == "lock0/2;rwerror;errorSet;unlock;");
    }

    // ---- RasterSetImage: non-paletted --------------------------
    {
        Fixture f;
        f.SetCFormat(0x06); // 888: drop alpha
        f.raster.stride = 6;
        for (int i = 0; i < 16; ++i)
            f.imagePixels[i] = (uint8)(i + 1);
        CHECK(_rwOpenGLRasterSetImage(&f.raster, &f.image, 0) == 1);
        uint8 want[12] = {1, 2, 3, 5, 6, 7, 9, 10, 11, 13, 14, 15};
        CHECK(std::memcmp(f.rasterPixels, want, 12) == 0);
        CHECK(g_log == "lock0/5;unlock;");

        // Depth 8 image expanded through its palette to 8888.
        Fixture g;
        g.SetCFormat(0x05);
        g.image.depth = 8;
        g.image.stride = 2;
        g.imagePalette[1] = {7, 8, 9, 10};
        uint8 idx[4] = {1, 1, 1, 1};
        std::memcpy(g.imagePixels, idx, 4);
        CHECK(_rwOpenGLRasterSetImage(&g.raster, &g.image, 0) == 1);
        CHECK(g.rasterPixels[0] == 7 && g.rasterPixels[3] == 10);

        // Bad format: error, return 0, unlock still happens.
        Fixture e;
        e.SetCFormat(0x07);
        CHECK(_rwOpenGLRasterSetImage(&e.raster, &e.image, 0) == 0);
        CHECK(g_errorCode == (int32)0x8000000Du);
        CHECK(g_log == "lock0/5;rwerror;errorSet;unlock;");
        // Lock failure: return 0, no unlock. Bit 2 = already
        // locked: no lock/unlock.
        Fixture l;
        l.SetCFormat(0x05);
        g_lockFails = true;
        CHECK(_rwOpenGLRasterSetImage(&l.raster, &l.image, 0) == 0);
        CHECK(g_log == "lock0/5;");
        g_lockFails = false;
        l.SetPrivateFlags(0x4);
        g_log.clear();
        CHECK(_rwOpenGLRasterSetImage(&l.raster, &l.image, 0) == 1);
        CHECK(g_log.empty());
    }

    // ---- RasterSetImage: paletted direct -----------------------
    {
        Fixture f;
        f.SetCFormat(0x26); // PAL8+888
        f.image.depth = 8;
        for (int i = 0; i < 256; ++i)
            f.imagePalette[i] = {(uint8)i, 1, 2, 3};
        uint8 idx[4] = {5, 6, 7, 8};
        std::memcpy(f.imagePixels, idx, 4);
        CHECK(_rwOpenGLRasterSetImage(&f.raster, &f.image, 0) == 1);
        CHECK(f.rasterPalette[3] == 1 && f.rasterPalette[4] == 1 &&
              f.rasterPalette[5] == 2); // entry1 = {1,1,2} 3-byte
        CHECK(std::memcmp(f.rasterPixels, idx, 4) == 0);
        CHECK(g_log == "lock0/5;unlockPal;unlock;");
    }

    // ---- RasterSetImage: paletted quantize ---------------------
    {
        Fixture f;
        f.SetCFormat(0x45); // PAL4+8888, image depth 32 -> quantize
        f.raster.stride = 99;
        f.raster.depth = 8;
        CHECK(_rwOpenGLRasterSetImage(&f.raster, &f.image, 0) == 1);
        CHECK(g_log == "lock0/5;pqInit;pqAdd1;pqResolve16;pqMatch;"
                       "pqTerm;unlockPal;unlock;");
        CHECK(g_matchDepth == 8); // raster depth passed through
        CHECK(f.rasterPixels[0] == 2); // stub marker = image width
        CHECK(f.rasterPalette[4] == 1 && f.rasterPalette[7] == 4);

        // Quantize + bad format: no pqTerm, return 0.
        Fixture e;
        e.SetCFormat(0x47);
        e.raster.stride = 99;
        CHECK(_rwOpenGLRasterSetImage(&e.raster, &e.image, 0) == 0);
        CHECK(g_log == "lock0/5;pqInit;pqAdd1;pqResolve16;pqMatch;"
                       "rwerror;errorSet;unlockPal;unlock;");
    }

    // ---- ImageFindRasterFormat ---------------------------------
    {
        Fixture f;
        f.image.width = 100;
        f.image.height = 50;
        // cType 4 (texture), opaque depth-32 image -> 888,
        // floor pow2 dims, mip bits from type preserved.
        f.image.stride = 400;
        static uint8 big[400 * 50];
        std::memset(big, 0xFF, sizeof(big));
        f.image.cpPixels = big;
        CHECK(_rwOpenGLImageFindRasterFormat(&f.raster, &f.image,
                                             4 | 0x9000) == 1);
        CHECK(f.raster.width == 64 && f.raster.height == 32);
        CHECK(((uint8*)&f.raster)[0x2E] == 0x96);
        // One translucent pixel -> 8888.
        big[3] = 0xFE;
        CHECK(_rwOpenGLImageFindRasterFormat(&f.raster, &f.image,
                                             4) == 1);
        CHECK(((uint8*)&f.raster)[0x2E] == 0x05);
        big[3] = 0xFF;
        // Clamp to max texture size before pow2.
        g_maxTex = 16;
        CHECK(_rwOpenGLImageFindRasterFormat(&f.raster, &f.image,
                                             4) == 1);
        CHECK(f.raster.width == 16 && f.raster.height == 16);
        g_maxTex = 2048;
        // Depth 8: palette alpha decides.
        f.image.depth = 8;
        f.image.width = 2;
        f.image.height = 1;
        f.image.stride = 2;
        f.image.cpPixels = f.imagePixels;
        f.imagePixels[0] = 0;
        f.imagePixels[1] = 1;
        f.imagePalette[0] = {0, 0, 0, 0xFF};
        f.imagePalette[1] = {0, 0, 0, 0x80};
        CHECK(_rwOpenGLImageFindRasterFormat(&f.raster, &f.image,
                                             4) == 1);
        CHECK(((uint8*)&f.raster)[0x2E] == 0x05);
        f.imagePalette[1].a = 0xFF;
        CHECK(_rwOpenGLImageFindRasterFormat(&f.raster, &f.image,
                                             4) == 1);
        CHECK(((uint8*)&f.raster)[0x2E] == 0x06);
        // Zero dimension -> 0x80000000 (quirk).
        f.image.width = 0;
        CHECK(_rwOpenGLImageFindRasterFormat(&f.raster, &f.image,
                                             4) == 1);
        CHECK(f.raster.width == (int32)0x80000000u);
        // cType 0: clamp only, no pow2, cFormat from callee.
        f.image.width = 100;
        f.image.height = 50;
        g_maxTex = 64;
        CHECK(_rwOpenGLImageFindRasterFormat(&f.raster, &f.image,
                                             0 | 0x500) == 1);
        CHECK(f.raster.width == 64 && f.raster.height == 50);
        CHECK(((uint8*)&f.raster)[0x2E] == 0x05);
        g_maxTex = 2048;
        // cType 1/2: return 1 untouched past GetRasterFormat.
        CHECK(_rwOpenGLImageFindRasterFormat(&f.raster, &f.image,
                                             1) == 1);
        CHECK(f.raster.width == 100 && f.raster.height == 50);
        CHECK(_rwOpenGLImageFindRasterFormat(&f.raster, &f.image,
                                             2) == 1);
        // cType 3/5: error 0x8000000D, return 0.
        g_log.clear();
        CHECK(_rwOpenGLImageFindRasterFormat(&f.raster, &f.image,
                                             3) == 0);
        CHECK(g_errorCode == (int32)0x8000000Du);
        CHECK(_rwOpenGLImageFindRasterFormat(&f.raster, &f.image,
                                             5) == 0);
        // GetRasterFormat failure: return 0, dims already mutated.
        f.image.width = 33;
        CHECK(_rwOpenGLImageFindRasterFormat(&f.raster, &f.image,
                                             4 | 0x40000) == 0);
        CHECK(f.raster.width == 33);
    }

    if (failures == 0)
        std::printf("test_ba_conv_gl: all checks passed\n");
    return failures ? 1 : 0;
}
