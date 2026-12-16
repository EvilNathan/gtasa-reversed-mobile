#include "ImRasCnv.h"

// imrascnv.cpp — see ImRasCnv.h for quirks. The original's NEON
// row loops and scalar tails compute identical values (checked
// lane by lane, TERAMATI), so plain scalar loops reproduce them.

namespace {

// Hardware shift counts are masked to 5 bits (TERAMATI).
int32 ShiftCount(int32 n) { return n & 31; }

void StoreAverage(RwRGBA* rgba, int32 sumR, int32 sumG, int32 sumB,
                  int32 sumA, int32 mipLevel) {
    const int32 shift = ShiftCount(mipLevel << 1);
    rgba->r = static_cast<uint8>(sumR >> shift);
    rgba->g = static_cast<uint8>(sumG >> shift);
    rgba->b = static_cast<uint8>(sumB >> shift);
    rgba->a = static_cast<uint8>(sumA >> shift);
}

uint32 Pack8888(RwRGBA c) {
    return (uint32(c.a) << 24) | (uint32(c.r) << 16) |
           (uint32(c.g) << 8) | uint32(c.b);
}
uint32 Pack888(RwRGBA c) { return Pack8888(c) | 0xFF000000u; }
uint16 Pack4444(RwRGBA c) {
    return static_cast<uint16>(((c.a & 0xF0) << 8) |
                               ((c.r & 0xF0) << 4) | (c.g & 0xF0) |
                               (c.b >> 4));
}
uint16 Pack1555(RwRGBA c) {
    return static_cast<uint16>(((c.a & 0x80) << 8) |
                               ((c.r & 0xF8) << 7) |
                               ((c.g & 0xF8) << 2) | (c.b >> 3));
}
uint16 Pack565(RwRGBA c) {
    return static_cast<uint16>(((c.r & 0xF8) << 8) |
                               ((c.g & 0xFC) << 3) | (c.b >> 3));
}

using RgbaFromImageFn = void (*)(RwRGBA*, const uint8*,
                                 const RwImage*, int32);
// Indexed by image->depth in the original (table at 0x821E18);
// only depths 8 and 32 have entries (TERAMATI relocations).
RgbaFromImageFn RgbaFromImageForDepth(int32 depth) {
    static RgbaFromImageFn table[33] = {};
    table[8] = &_rwRGBAFromImage8;
    table[32] = &_rwRGBAFromImage32;
    return table[depth]; // other depths: null call, as original
}

template <typename Pack>
RwBool MipmapRasterSetFromImage(uint8* pixels, int32 rasterStride,
                                RwImage* image, int32 mipLevel,
                                Pack pack) {
    const int32 mipHeight = image->height >> ShiftCount(mipLevel);
    if (mipHeight < 1)
        return 1;
    const RgbaFromImageFn fromImage =
        RgbaFromImageForDepth(image->depth);
    const int32 mipWidth = image->width >> ShiftCount(mipLevel);
    const int32 srcRowAdvance = static_cast<int32>(
        uint32(image->stride) << ShiftCount(mipLevel));
    // Quirk: bytes, not pixels — depth is not factored in.
    const int32 srcColAdvance = 1 << ShiftCount(mipLevel);
    uint8* srcRow = image->cpPixels;
    uint8* dstRow = pixels;
    for (int32 y = 0; y < mipHeight; ++y) {
        if (mipWidth >= 1) {
            const uint8* src = srcRow;
            for (int32 x = 0; x < mipWidth; ++x) {
                RwRGBA rgba;
                fromImage(&rgba, src, image, mipLevel);
                const auto packed = pack(rgba);
                __builtin_memcpy(dstRow + x * sizeof(packed),
                                 &packed, sizeof(packed));
                src += srcColAdvance;
            }
        }
        srcRow += srcRowAdvance;
        dstRow += rasterStride;
    }
    return 1;
}

template <typename Pack>
RwBool RasterSetFromImage(uint8* pixels, int32 rasterStride,
                          RwImage* image, Pack pack) {
    const bool palettized =
        image->depth == 4 || image->depth == 8;
    if (!palettized && image->depth != 32)
        return 0;
    if (image->height < 1)
        return 1;
    uint8* srcRow = image->cpPixels;
    uint8* dstRow = pixels;
    for (int32 y = 0; y < image->height; ++y) {
        if (image->width >= 1) {
            for (int32 x = 0; x < image->width; ++x) {
                RwRGBA c;
                if (palettized) {
                    c = image->palette[srcRow[x]];
                } else {
                    __builtin_memcpy(&c, srcRow + x * 4, 4);
                }
                const auto packed = pack(c);
                __builtin_memcpy(dstRow + x * sizeof(packed),
                                 &packed, sizeof(packed));
            }
        }
        srcRow += image->stride;
        dstRow += rasterStride;
    }
    return 1;
}

template <typename Unpack>
void ImageSetFromRaster(RwImage* image, uint8* pixels,
                        int32 rasterStride, int32 srcBytes,
                        Unpack unpack) {
    if (image->height < 1)
        return;
    uint8* dstRow = image->cpPixels;
    uint8* srcRow = pixels;
    for (int32 y = 0; y < image->height; ++y) {
        if (image->width >= 1) {
            for (int32 x = 0; x < image->width; ++x) {
                const RwRGBA c = unpack(srcRow + x * srcBytes);
                __builtin_memcpy(dstRow + x * 4, &c, 4);
            }
        }
        dstRow += image->stride;
        srcRow += rasterStride;
    }
}

uint16 Load16(const uint8* p) {
    uint16 v;
    __builtin_memcpy(&v, p, 2);
    return v;
}

} // namespace

void _rwRGBAFromImage8(RwRGBA* rgba, const uint8* pixels,
                       const RwImage* image, int32 mipLevel) {
    int32 sumR = 0, sumG = 0, sumB = 0, sumA = 0;
    if (mipLevel != 31) {
        const int32 size = 1 << ShiftCount(mipLevel);
        const uint8* row = pixels;
        for (int32 y = 0; y < size; ++y) {
            for (int32 x = 0; x < size; ++x) {
                const RwRGBA c = image->palette[row[x]];
                sumR += c.r;
                sumG += c.g;
                sumB += c.b;
                sumA += c.a;
            }
            row += image->stride;
        }
    }
    StoreAverage(rgba, sumR, sumG, sumB, sumA, mipLevel);
}

void _rwRGBAFromImage32(RwRGBA* rgba, const uint8* pixels,
                        const RwImage* image, int32 mipLevel) {
    int32 sumR = 0, sumG = 0, sumB = 0, sumA = 0;
    if (mipLevel != 31) {
        const int32 size = 1 << ShiftCount(mipLevel);
        const uint8* row = pixels;
        for (int32 y = 0; y < size; ++y) {
            for (int32 x = 0; x < size; ++x) {
                const uint8* p = row + x * 4;
                sumR += p[0];
                sumG += p[1];
                sumB += p[2];
                sumA += p[3];
            }
            row += image->stride;
        }
    }
    StoreAverage(rgba, sumR, sumG, sumB, sumA, mipLevel);
}

int32 _rwImageFindAlphaType(RwImage* image) {
    int32 binaryAlpha = 0;
    if (image->depth == 4 || image->depth == 8) {
        if (image->height < 1)
            return 1;
        uint8* row = image->cpPixels;
        for (int32 y = 0; y < image->height; ++y) {
            for (int32 x = 0; x < image->width; ++x) {
                const uint8 a = image->palette[row[x]].a;
                if (a > 0xEF)
                    continue; // quirk: 240..255 counts opaque
                if (a > 0x0F)
                    return 3;
                binaryAlpha = 1;
            }
            row += image->stride;
        }
    } else if (image->depth == 32) {
        if (image->height < 1)
            return 1;
        uint8* row = image->cpPixels;
        for (int32 y = 0; y < image->height; ++y) {
            for (int32 x = 0; x < image->width; ++x) {
                const uint8 a = row[x * 4 + 3];
                if (a == 0xFF)
                    continue;
                if (a > 0x0F)
                    return 3;
                binaryAlpha = 1;
            }
            row += image->stride;
        }
    }
    return binaryAlpha ? 2 : 1;
}

int32 _rwImageFindNearestPaletteColor(RwRGBA* palette,
                                      RwRGBA* color, int32 count) {
    if (count < 1)
        return 0;
    int32 best = 0;
    int32 bestDist = 0x7FFFFFFF;
    for (int32 i = 0; i < count; ++i) {
        // Quirk: wrapping differences, not absolute values.
        const int32 dr = (color->r - palette[i].r) & 0xFF;
        const int32 dg = (color->g - palette[i].g) & 0xFF;
        const int32 db = (color->b - palette[i].b) & 0xFF;
        const int32 da = (color->a - palette[i].a) & 0xFF;
        const int32 dist = dr * dr * 30 + dg * dg * 59 +
                           db * db * 11 + da * da * 50;
        if (dist < bestDist) {
            bestDist = dist;
            best = i;
        }
    }
    return best;
}

void _rwImageSetFromRaster8888(RwImage* image, uint8* pixels,
                               int32 rasterStride) {
    ImageSetFromRaster(image, pixels, rasterStride, 4,
                       [](const uint8* p) {
                           // Quirk: r == g == byte1, byte3 dropped.
                           return RwRGBA{p[1], p[1], p[0], p[2]};
                       });
}

void _rwImageSetFromRaster888(RwImage* image, uint8* pixels,
                              int32 rasterStride) {
    ImageSetFromRaster(image, pixels, rasterStride, 4,
                       [](const uint8* p) {
                           return RwRGBA{p[1], p[1], p[0], 0xFF};
                       });
}

void _rwImageSetFromRaster4444(RwImage* image, uint8* pixels,
                               int32 rasterStride) {
    ImageSetFromRaster(image, pixels, rasterStride, 2,
                       [](const uint8* p) {
                           const uint16 v = Load16(p);
                           // Quirk: r == g, top nibble dropped.
                           const uint8 n1 =
                               static_cast<uint8>(v & 0xF0);
                           return RwRGBA{
                               n1, n1,
                               static_cast<uint8>((v & 0x0F) << 4),
                               static_cast<uint8>((v >> 4) & 0xF0)};
                       });
}

void _rwImageSetFromRaster1555(RwImage* image, uint8* pixels,
                               int32 rasterStride) {
    ImageSetFromRaster(image, pixels, rasterStride, 2,
                       [](const uint8* p) {
                           const uint16 v = Load16(p);
                           return RwRGBA{
                               static_cast<uint8>((v >> 7) & 0xF8),
                               static_cast<uint8>((v >> 2) & 0xF8),
                               static_cast<uint8>((v << 3) & 0xF8),
                               static_cast<uint8>(v & 0x8000
                                                      ? 0xFF
                                                      : 0)};
                       });
}

void _rwImageSetFromRaster565(RwImage* image, uint8* pixels,
                              int32 rasterStride) {
    ImageSetFromRaster(image, pixels, rasterStride, 2,
                       [](const uint8* p) {
                           const uint16 v = Load16(p);
                           return RwRGBA{
                               static_cast<uint8>((v >> 8) & 0xF8),
                               static_cast<uint8>((v >> 3) & 0xFC),
                               static_cast<uint8>((v << 3) & 0xF8),
                               0xFF};
                       });
}

RwBool _rwMipmapRasterSetFromImage8888(uint8* pixels,
                                       int32 rasterStride,
                                       RwImage* image,
                                       int32 mipLevel) {
    return MipmapRasterSetFromImage(pixels, rasterStride, image,
                                    mipLevel, Pack8888);
}
RwBool _rwMipmapRasterSetFromImage888(uint8* pixels,
                                      int32 rasterStride,
                                      RwImage* image,
                                      int32 mipLevel) {
    return MipmapRasterSetFromImage(pixels, rasterStride, image,
                                    mipLevel, Pack888);
}
RwBool _rwMipmapRasterSetFromImage4444(uint8* pixels,
                                       int32 rasterStride,
                                       RwImage* image,
                                       int32 mipLevel) {
    return MipmapRasterSetFromImage(pixels, rasterStride, image,
                                    mipLevel, Pack4444);
}
RwBool _rwMipmapRasterSetFromImage1555(uint8* pixels,
                                       int32 rasterStride,
                                       RwImage* image,
                                       int32 mipLevel) {
    return MipmapRasterSetFromImage(pixels, rasterStride, image,
                                    mipLevel, Pack1555);
}
RwBool _rwMipmapRasterSetFromImage565(uint8* pixels,
                                      int32 rasterStride,
                                      RwImage* image,
                                      int32 mipLevel) {
    return MipmapRasterSetFromImage(pixels, rasterStride, image,
                                    mipLevel, Pack565);
}

RwBool _rwRasterSetFromImage8888(uint8* pixels, int32 rasterStride,
                                 RwImage* image) {
    return RasterSetFromImage(pixels, rasterStride, image,
                              Pack8888);
}
RwBool _rwRasterSetFromImage888(uint8* pixels, int32 rasterStride,
                                RwImage* image) {
    return RasterSetFromImage(pixels, rasterStride, image, Pack888);
}
RwBool _rwRasterSetFromImage4444(uint8* pixels, int32 rasterStride,
                                 RwImage* image) {
    return RasterSetFromImage(pixels, rasterStride, image,
                              Pack4444);
}
RwBool _rwRasterSetFromImage1555(uint8* pixels, int32 rasterStride,
                                 RwImage* image) {
    return RasterSetFromImage(pixels, rasterStride, image,
                              Pack1555);
}
RwBool _rwRasterSetFromImage565(uint8* pixels, int32 rasterStride,
                                RwImage* image) {
    return RasterSetFromImage(pixels, rasterStride, image, Pack565);
}
