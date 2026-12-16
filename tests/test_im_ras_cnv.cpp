// Host tests for ImRasCnv (imrascnv.cpp). No device, no game
// process. This TU has no external dependencies (all 19 symbols
// are self-contained, TERAMATI), so no stubs are needed: neither
// weak stubs for already-reversed functions nor strong fakes for
// not-yet-reversed ones.
#include <cstdio>
#include <initializer_list>
#include <cstring>

#include "../source/game/Renderer/ImRasCnv.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

static RwImage MakeImage(int32 width, int32 height, int32 depth,
                         int32 stride, uint8* pixels,
                         RwRGBA* palette) {
    RwImage image{};
    image.width = width;
    image.height = height;
    image.depth = depth;
    image.stride = stride;
    image.cpPixels = pixels;
    image.palette = palette;
    return image;
}

static bool Eq(RwRGBA c, int r, int g, int b, int a) {
    return c.r == r && c.g == g && c.b == b && c.a == a;
}

int main() {
    // ---- _rwRGBAFromImage8 / 32 --------------------------------
    {
        RwRGBA palette[4] = {{10, 20, 30, 40},
                             {30, 40, 50, 60},
                             {50, 60, 70, 80},
                             {70, 80, 90, 100}};
        uint8 pixels[8] = {0, 1, 9, 9, 2, 3, 9, 9}; // stride 4
        RwImage image = MakeImage(2, 2, 8, 4, pixels, palette);
        RwRGBA out{};
        _rwRGBAFromImage8(&out, pixels, &image, 1);
        CHECK(Eq(out, 40, 50, 60, 70)); // 2x2 average
        _rwRGBAFromImage8(&out, pixels + 1, &image, 0);
        CHECK(Eq(out, 30, 40, 50, 60));
        out = {1, 2, 3, 4};
        _rwRGBAFromImage8(&out, nullptr, &image, 31);
        CHECK(Eq(out, 0, 0, 0, 0)); // quirk: no reads at level 31
    }
    {
        uint8 pixels[16] = {0,  4,  8,  12, 20, 24, 28, 32,
                            40, 44, 48, 52, 60, 64, 68, 72};
        RwImage image = MakeImage(2, 2, 32, 8, pixels, nullptr);
        RwRGBA out{};
        _rwRGBAFromImage32(&out, pixels, &image, 1);
        CHECK(Eq(out, 30, 34, 38, 42));
        out = {1, 2, 3, 4};
        _rwRGBAFromImage32(&out, nullptr, &image, 31);
        CHECK(Eq(out, 0, 0, 0, 0));
    }

    // ---- _rwImageFindAlphaType ---------------------------------
    {
        RwRGBA palette[256] = {};
        uint8 pixels[1] = {0};
        RwImage image = MakeImage(1, 1, 8, 1, pixels, palette);
        palette[0].a = 255;
        CHECK(_rwImageFindAlphaType(&image) == 1);
        palette[0].a = 240; // quirk: palette path counts opaque
        CHECK(_rwImageFindAlphaType(&image) == 1);
        palette[0].a = 239;
        CHECK(_rwImageFindAlphaType(&image) == 3);
        palette[0].a = 16;
        CHECK(_rwImageFindAlphaType(&image) == 3);
        palette[0].a = 15;
        CHECK(_rwImageFindAlphaType(&image) == 2);
        palette[0].a = 0;
        CHECK(_rwImageFindAlphaType(&image) == 2);
        image.depth = 4; // quirk: depth 4 == depth 8 path
        palette[0].a = 15;
        CHECK(_rwImageFindAlphaType(&image) == 2);
        image.depth = 16;
        CHECK(_rwImageFindAlphaType(&image) == 1);
        image.depth = 8;
        image.height = 0;
        palette[0].a = 100;
        CHECK(_rwImageFindAlphaType(&image) == 1);

        uint8 rgba[4] = {0, 0, 0, 240};
        RwImage image32 = MakeImage(1, 1, 32, 4, rgba, nullptr);
        CHECK(_rwImageFindAlphaType(&image32) == 3); // vs palette
        rgba[3] = 255;
        CHECK(_rwImageFindAlphaType(&image32) == 1);
        rgba[3] = 15;
        CHECK(_rwImageFindAlphaType(&image32) == 2);
    }

    // ---- _rwImageFindNearestPaletteColor -----------------------
    {
        RwRGBA palette[3] = {{255, 0, 0, 255},
                             {10, 0, 0, 255},
                             {0, 0, 0, 255}};
        RwRGBA color = {0, 0, 0, 255};
        // Wrapping diff: (0-255)&0xFF=1 beats (0-10)&0xFF=246,
        // but exact match at index 2 wins overall.
        CHECK(_rwImageFindNearestPaletteColor(palette, &color, 3) ==
              2);
        CHECK(_rwImageFindNearestPaletteColor(palette, &color, 2) ==
              0); // quirk: 255 is "nearest" to 0
        CHECK(_rwImageFindNearestPaletteColor(palette, &color, 0) ==
              0);
        CHECK(_rwImageFindNearestPaletteColor(palette, &color, -5) ==
              0);
        RwRGBA ties[2] = {{10, 10, 10, 10}, {10, 10, 10, 10}};
        RwRGBA tieColor = {10, 10, 10, 10};
        CHECK(_rwImageFindNearestPaletteColor(ties, &tieColor, 2) ==
              0); // strict <: earliest wins
    }

    // ---- _rwImageSetFromRaster* --------------------------------
    {
        uint8 dst[16] = {};
        RwImage image = MakeImage(2, 1, 32, 8, dst, nullptr);
        uint8 src[8] = {1, 2, 3, 4, 5, 6, 7, 8};
        _rwImageSetFromRaster8888(&image, src, 8);
        // Quirk: r == g == byte1, b == byte0, a == byte2.
        CHECK(dst[0] == 2 && dst[1] == 2 && dst[2] == 1 &&
              dst[3] == 3);
        CHECK(dst[4] == 6 && dst[5] == 6 && dst[6] == 5 &&
              dst[7] == 7);
        _rwImageSetFromRaster888(&image, src, 8);
        CHECK(dst[0] == 2 && dst[1] == 2 && dst[2] == 1 &&
              dst[3] == 0xFF);
        image.height = 0;
        dst[0] = 0xEE;
        _rwImageSetFromRaster8888(&image, src, 8);
        CHECK(dst[0] == 0xEE); // height < 1: no-op
    }
    {
        uint8 dst[4] = {};
        RwImage image = MakeImage(1, 1, 32, 4, dst, nullptr);
        uint16 src4444 = 0xABCD; // nibbles A B C D
        _rwImageSetFromRaster4444(
            &image, reinterpret_cast<uint8*>(&src4444), 2);
        // Quirk: r == g == 0xC0, b == 0xD0, a == 0xB0, A dropped.
        CHECK(dst[0] == 0xC0 && dst[1] == 0xC0 && dst[2] == 0xD0 &&
              dst[3] == 0xB0);
        uint16 src1555 = 0x8000 | (31 << 10) | (16 << 5) | 1;
        _rwImageSetFromRaster1555(
            &image, reinterpret_cast<uint8*>(&src1555), 2);
        CHECK(dst[0] == 0xF8 && dst[1] == 0x80 && dst[2] == 0x08 &&
              dst[3] == 0xFF);
        uint16 src1555b = 0x0000;
        _rwImageSetFromRaster1555(
            &image, reinterpret_cast<uint8*>(&src1555b), 2);
        CHECK(dst[3] == 0x00);
        uint16 src565 = (31 << 11) | (63 << 5) | 1;
        _rwImageSetFromRaster565(
            &image, reinterpret_cast<uint8*>(&src565), 2);
        CHECK(dst[0] == 0xF8 && dst[1] == 0xFC && dst[2] == 0x08 &&
              dst[3] == 0xFF);
    }
    {
        // Strides: second row lands at image stride, read at
        // raster stride.
        uint8 dst[24] = {};
        RwImage image = MakeImage(1, 2, 32, 12, dst, nullptr);
        uint8 src[12] = {1, 2, 3, 4, 9, 9, 9, 9, 5, 6, 7, 8};
        _rwImageSetFromRaster8888(&image, src, 8);
        CHECK(dst[12] == 6 && dst[13] == 6 && dst[14] == 5 &&
              dst[15] == 7);
    }

    // ---- _rwRasterSetFromImage* --------------------------------
    {
        uint8 pixels[8] = {0x11, 0x22, 0x33, 0x44,
                           0x55, 0x66, 0x77, 0x88};
        RwImage image = MakeImage(2, 1, 32, 8, pixels, nullptr);
        uint32 out32[2] = {};
        CHECK(_rwRasterSetFromImage8888(
                  reinterpret_cast<uint8*>(out32), 8, &image) == 1);
        CHECK(out32[0] == 0x44112233u);
        CHECK(out32[1] == 0x88556677u);
        CHECK(_rwRasterSetFromImage888(
                  reinterpret_cast<uint8*>(out32), 8, &image) == 1);
        CHECK(out32[0] == 0xFF112233u);
        uint16 out16[2] = {};
        CHECK(_rwRasterSetFromImage4444(
                  reinterpret_cast<uint8*>(out16), 4, &image) == 1);
        CHECK(out16[0] == 0x4123); // a4 r1 g2 b3
        CHECK(_rwRasterSetFromImage1555(
                  reinterpret_cast<uint8*>(out16), 4, &image) == 1);
        CHECK(out16[0] ==
              ((0x11 & 0xF8) << 7 | (0x22 & 0xF8) << 2 | 0x33 >> 3));
        pixels[3] = 0x80; // alpha bit threshold
        CHECK(_rwRasterSetFromImage1555(
                  reinterpret_cast<uint8*>(out16), 4, &image) == 1);
        CHECK((out16[0] & 0x8000) != 0);
        pixels[3] = 0x7F;
        CHECK(_rwRasterSetFromImage1555(
                  reinterpret_cast<uint8*>(out16), 4, &image) == 1);
        CHECK((out16[0] & 0x8000) == 0);
        CHECK(_rwRasterSetFromImage565(
                  reinterpret_cast<uint8*>(out16), 4, &image) == 1);
        CHECK(out16[0] ==
              ((0x11 & 0xF8) << 8 | (0x22 & 0xFC) << 3 | 0x33 >> 3));

        image.depth = 16; // unsupported: 0, no writes
        out32[0] = 0xDEADBEEF;
        CHECK(_rwRasterSetFromImage8888(
                  reinterpret_cast<uint8*>(out32), 8, &image) == 0);
        CHECK(out32[0] == 0xDEADBEEF);
        image.depth = 32;
        image.height = 0;
        CHECK(_rwRasterSetFromImage8888(
                  reinterpret_cast<uint8*>(out32), 8, &image) == 1);
        CHECK(out32[0] == 0xDEADBEEF);
    }
    {
        // Palette path, depth 4 and 8 identical; wide row.
        RwRGBA palette[256] = {};
        palette[7] = {0x11, 0x22, 0x33, 0x44};
        uint8 pixels[16];
        std::memset(pixels, 7, sizeof(pixels));
        uint32 out32[16] = {};
        for (int32 depth : {4, 8}) {
            RwImage image =
                MakeImage(16, 1, depth, 16, pixels, palette);
            CHECK(_rwRasterSetFromImage8888(
                      reinterpret_cast<uint8*>(out32), 64,
                      &image) == 1);
            for (int i = 0; i < 16; ++i)
                CHECK(out32[i] == 0x44112233u);
        }
    }

    // ---- _rwMipmapRasterSetFromImage* --------------------------
    {
        RwRGBA palette[4] = {{10, 20, 30, 40},
                             {30, 40, 50, 60},
                             {50, 60, 70, 80},
                             {70, 80, 90, 100}};
        uint8 pixels[4] = {0, 1, 2, 3};
        RwImage image = MakeImage(2, 2, 8, 2, pixels, palette);
        uint32 out32 = 0;
        CHECK(_rwMipmapRasterSetFromImage8888(
                  reinterpret_cast<uint8*>(&out32), 4, &image, 1) ==
              1);
        CHECK(out32 == 0x4628323Cu); // avg {40,50,60,70}
        uint16 out16 = 0;
        CHECK(_rwMipmapRasterSetFromImage565(
                  reinterpret_cast<uint8*>(&out16), 2, &image, 1) ==
              1);
        CHECK(out16 == ((40 & 0xF8) << 8 | (50 & 0xFC) << 3 |
                        (60 >> 3)));
        CHECK(_rwMipmapRasterSetFromImage4444(
                  reinterpret_cast<uint8*>(&out16), 2, &image, 1) ==
              1);
        CHECK(out16 == 0x4233);
        CHECK(_rwMipmapRasterSetFromImage1555(
                  reinterpret_cast<uint8*>(&out16), 2, &image, 1) ==
              1);
        CHECK(out16 ==
              ((40 & 0xF8) << 7 | (50 & 0xF8) << 2 | (60 >> 3)));
        CHECK(_rwMipmapRasterSetFromImage888(
                  reinterpret_cast<uint8*>(&out32), 4, &image, 1) ==
              1);
        CHECK(out32 == 0xFF28323Cu);
        // Mip larger than image: still returns 1, writes nothing.
        out32 = 0xDEADBEEF;
        CHECK(_rwMipmapRasterSetFromImage8888(
                  reinterpret_cast<uint8*>(&out32), 4, &image, 2) ==
              1);
        CHECK(out32 == 0xDEADBEEF);
    }
    {
        // Depth-32 column-advance quirk: second output column
        // averages the block at src + (1<<level) bytes, not
        // src + (1<<level)*4.
        uint8 pixels[32];
        for (int i = 0; i < 32; ++i)
            pixels[i] = static_cast<uint8>(i * 4);
        RwImage image = MakeImage(4, 2, 32, 16, pixels, nullptr);
        uint32 out32[2] = {};
        CHECK(_rwMipmapRasterSetFromImage8888(
                  reinterpret_cast<uint8*>(out32), 8, &image, 1) ==
              1);
        RwRGBA expect0{}, expect1{};
        _rwRGBAFromImage32(&expect0, pixels, &image, 1);
        _rwRGBAFromImage32(&expect1, pixels + 2, &image, 1);
        auto pack = [](RwRGBA c) {
            return (uint32(c.a) << 24) | (uint32(c.r) << 16) |
                   (uint32(c.g) << 8) | uint32(c.b);
        };
        CHECK(out32[0] == pack(expect0));
        CHECK(out32[1] == pack(expect1));
        CHECK(out32[1] != pack(expect0));
    }

    if (failures == 0)
        std::printf("test_im_ras_cnv: all checks passed\n");
    return failures ? 1 : 0;
}
