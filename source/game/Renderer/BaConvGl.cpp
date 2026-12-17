#include "BaConvGl.h"

#include <cstring>

#include "PalQuant.h" // _rwPalQuantInit/AddImage/ResolvePalette/
                      // MatchImage/Term (canonical)

// baconvgl.cpp — see BaConvGl.h. All constants, call order
// and offsets TERAMATI from the disassembly/DWARF. Loop
// dimensions are cached here where the original reloads them
// per row/pixel; that is only observable if a pixel/palette
// buffer aliases the image/raster struct itself.

// Externals (other TUs; mangling TERAMATI from PLT relocs).
RwBool _rwOpenGLGetRasterFormat(void* out, void* in,
                                int32 numIn); // BaIntoGl.cpp
int32 _rwOpenGLGetMaxSupportedTextureSize();  // BaUtilGl.h
int32 _rwerror(int32 code, ...);              // variadic
void RwErrorSet(RwError* error);

namespace {

// RwRaster fields past Sprite2d.h's pad (DWARF offsets).
uint8& CType(RwRaster* r) { return *((uint8*)r + 0x2C); }
uint8& CFormat(RwRaster* r) { return *((uint8*)r + 0x2E); }
uint16 PrivateFlags(RwRaster* r) {
    return *(uint16*)((uint8*)r + 0x40);
}

// _rwerror + RwErrorSet pair, TERAMATI at every error site.
void SetError(int32 code) {
    RwError error;
    error.pluginID = 0;
    error.errorCode = _rwerror(code);
    RwErrorSet(&error);
}
constexpr int32 kErrDepth = (int32)0x80000008u;
constexpr int32 kErrFormat = (int32)0x8000000Du;

// Palette copy between 3- and 4-byte entries; a 4-byte dst
// fed from 3-byte entries gets alpha 0xFF, a 3-byte dst drops
// alpha (TERAMATI in every palette loop of both Set fns).
void CopyPalette(uint8* dst, const uint8* src, int32 count,
                 int32 srcBpp, int32 dstBpp) {
    for (int32 i = 0; i < count; ++i, src += srcBpp, dst += dstBpp) {
        dst[0] = src[0];
        dst[1] = src[1];
        dst[2] = src[2];
        if (dstBpp == 4)
            dst[3] = srcBpp == 4 ? src[3] : (uint8)0xFF;
    }
}

// Index rows expanded through a palette (depth-4 indices are
// whole bytes, never unpacked).
void ExpandIndices(uint8* dst, int32 dstStride, int32 dstBpp,
                   const uint8* src, int32 srcStride,
                   const uint8* palette, int32 palBpp,
                   int32 width, int32 height) {
    for (int32 y = 0; y < height; ++y) {
        uint8* d = dst;
        for (int32 x = 0; x < width; ++x, d += dstBpp) {
            const uint8* p = palette + src[x] * palBpp;
            d[0] = p[0];
            d[1] = p[1];
            d[2] = p[2];
            if (dstBpp == 4)
                d[3] = palBpp == 4 ? p[3] : (uint8)0xFF;
        }
        dst += dstStride;
        src += srcStride;
    }
}

// Direct pixel rows between 888 and 8888 (alpha forced/dropped
// as in CopyPalette).
void ConvertRows(uint8* dst, int32 dstStride, int32 dstBpp,
                 const uint8* src, int32 srcStride, int32 srcBpp,
                 int32 width, int32 height) {
    for (int32 y = 0; y < height; ++y) {
        const uint8* s = src;
        uint8* d = dst;
        for (int32 x = 0; x < width; ++x, s += srcBpp, d += dstBpp) {
            d[0] = s[0];
            d[1] = s[1];
            d[2] = s[2];
            if (dstBpp == 4)
                d[3] = srcBpp == 4 ? s[3] : (uint8)0xFF;
        }
        dst += dstStride;
        src += srcStride;
    }
}

void CopyIndexRows(uint8* dst, int32 dstStride, const uint8* src,
                   int32 srcStride, int32 width, int32 height) {
    for (int32 y = 0; y < height; ++y) {
        for (int32 x = 0; x < width; ++x)
            dst[x] = src[x];
        dst += dstStride;
        src += srcStride;
    }
}

} // namespace

// :79, 0x23D72C. Raster -> image. The format/paletted bits and
// privateFlags are snapshotted before the lock; raster pixels
// are read after it. Error paths still unlock and return 1.
RwBool _rwOpenGLImageSetRaster(void* imagePtr, void* rasterPtr,
                               int32 /*numIn*/) {
    RwImage* image = (RwImage*)imagePtr;
    RwRaster* raster = (RwRaster*)rasterPtr;
    if (!image->cpPixels || image->width < raster->width ||
        image->height < raster->height)
        return 0;
    int32 format = CFormat(raster) << 8;
    int32 paletted = format & 0x6000;
    if (!paletted && image->depth != 32)
        return 0;
    if ((format & 0x2000) && image->depth < 8)
        return 0;
    uint16 privateFlags = PrivateFlags(raster);
    if (!(privateFlags & 0x2) && !RwRasterLock(raster, 0, 2))
        return 0;
    uint8* rasterPixels = raster->cpPixels;
    int32 width = raster->width;
    int32 height = raster->height;
    switch (format & 0x6F00) {
    case 0x0500: // 8888
        for (int32 y = 0; y < height; ++y) {
            std::memcpy(image->cpPixels + (int64)y * image->stride,
                        rasterPixels + (int64)y * raster->stride,
                        (size_t)((int64)width << 2));
        }
        break;
    case 0x0600: // 888 -> RGBA, alpha 0xFF
        ConvertRows(image->cpPixels, image->stride, 4, rasterPixels,
                    raster->stride, 3, width, height);
        break;
    case 0x2500: // PAL8 + 8888
    case 0x2600: // PAL8 + 888
    case 0x4500: // PAL4 + 8888
    case 0x4600: { // PAL4 + 888
        int32 count = (format & 0x4000) ? 16 : 256;
        int32 palBpp = (format & 0x0F00) == 0x0600 ? 3 : 4;
        if (image->depth == 32) {
            ExpandIndices(image->cpPixels, image->stride, 4,
                          rasterPixels, raster->stride,
                          raster->palette, palBpp, width, height);
        } else if (image->depth == 8 ||
                   ((format & 0x4000) && image->depth == 4)) {
            CopyPalette((uint8*)image->palette, raster->palette,
                        count, palBpp, 4);
            CopyIndexRows(image->cpPixels, image->stride,
                          rasterPixels, raster->stride, width,
                          height);
        } else {
            SetError(kErrDepth);
        }
        break;
    }
    default:
        SetError(kErrFormat);
        break;
    }
    if (!(privateFlags & 0x2))
        RwRasterUnlock(raster);
    if (paletted)
        RwRasterUnlockPalette(raster); // never locked here (quirk)
    return 1;
}

// :768, 0x23E0AC. Image -> raster. privateFlags/paletted bits
// are snapshotted before the lock; the format is re-read after
// it. Every exit past a successful lock unlocks the palette
// (paletted only) and then the raster (only if this call
// locked it), in that order.
RwBool _rwOpenGLRasterSetImage(void* rasterPtr, void* imagePtr,
                               int32 /*numIn*/) {
    RwRaster* raster = (RwRaster*)rasterPtr;
    RwImage* image = (RwImage*)imagePtr;
    uint16 privateFlags = PrivateFlags(raster);
    int32 paletted = CFormat(raster) & 0x60;
    if (!(privateFlags & 0x4) && !RwRasterLock(raster, 0, 5))
        return 0;
    auto finish = [&](RwBool result) {
        if (paletted)
            RwRasterUnlockPalette(raster);
        if (!(privateFlags & 0x4))
            RwRasterUnlock(raster);
        return result;
    };
    int32 format = (CFormat(raster) << 8) & 0x0FFF;
    if (paletted) {
        int32 pal4 = CFormat(raster) & 0x40;
        int32 count = pal4 ? 16 : 256;
        if (image->depth != (pal4 ? 4 : 8)) {
            // Quantize: resolve a palette, match indices into
            // the raster, then store the palette.
            rwPalQuant pq;
            RwRGBA palette[256];
            _rwPalQuantInit(&pq);
            _rwPalQuantAddImage(&pq, image, 1.0f);
            _rwPalQuantResolvePalette(palette, count, &pq);
            _rwPalQuantMatchImage(raster->cpPixels, raster->stride,
                                  raster->depth, 0, &pq, image);
            if (format == 0x0600) {
                CopyPalette(raster->palette, (uint8*)palette, count,
                            4, 3);
            } else if (format == 0x0500) {
                CopyPalette(raster->palette, (uint8*)palette, count,
                            4, 4);
            } else {
                SetError(kErrFormat);
                return finish(0); // no _rwPalQuantTerm (quirk)
            }
            _rwPalQuantTerm(&pq);
            return finish(1);
        }
        // Direct: palette, then width*height index bytes with
        // no stride or raster-size consideration (quirk).
        if (format == 0x0600) {
            CopyPalette(raster->palette, (uint8*)image->palette,
                        count, 4, 3);
        } else if (format == 0x0500) {
            CopyPalette(raster->palette, (uint8*)image->palette,
                        count, 4, 4);
        } else {
            SetError(kErrFormat);
            return finish(0);
        }
        std::memcpy(raster->cpPixels, image->cpPixels,
                    (size_t)((int64)image->width * image->height));
        return finish(1);
    }
    if (format != 0x0500 && format != 0x0600) {
        SetError(kErrFormat);
        return finish(0);
    }
    int32 dstBpp = format == 0x0600 ? 3 : 4;
    if (image->depth == 8 || image->depth == 4) {
        ExpandIndices(raster->cpPixels, raster->stride, dstBpp,
                      image->cpPixels, image->stride,
                      (uint8*)image->palette, 4, image->width,
                      image->height);
    } else {
        ConvertRows(raster->cpPixels, raster->stride, dstBpp,
                    image->cpPixels, image->stride, 4, image->width,
                    image->height);
    }
    return finish(1);
}

// :903, 0x23E684.
RwBool _rwOpenGLRGBToPixel(void* out, void* in, int32 format) {
    const RwRGBA* rgba = (const RwRGBA*)in;
    switch (format & 0x0F00) {
    case 0:
    case 0x0500:
        *(uint32*)out = (uint32)rgba->r << 24 |
                        (uint32)rgba->g << 16 |
                        (uint32)rgba->b << 8 | rgba->a;
        return 1;
    case 0x0600:
        *(uint32*)out = (uint32)rgba->r << 24 |
                        (uint32)rgba->g << 16 |
                        (uint32)rgba->b << 8 | 0xFFu;
        return 1;
    default:
        SetError(kErrFormat);
        return 0;
    }
}

// :951, 0x23E708. The input pixel is loaded before the format
// is validated (TERAMATI), so a bad format still dereferences
// `in` but leaves *out untouched.
RwBool _rwOpenGLPixelToRGB(void* out, void* in, int32 format) {
    uint32 pixel = *(uint32*)in;
    RwRGBA* rgba = (RwRGBA*)out;
    switch (format & 0x0F00) {
    case 0:
    case 0x0500:
        rgba->a = (uint8)pixel;
        break;
    case 0x0600:
        rgba->a = 0xFF;
        break;
    default:
        SetError(kErrFormat);
        return 0;
    }
    rgba->r = (uint8)(pixel >> 24);
    rgba->g = (uint8)(pixel >> 16);
    rgba->b = (uint8)(pixel >> 8);
    return 1;
}

namespace {

// Floor power of two, original loop shape: 0 -> 1 << 31
// (shift count -1 masked to 5 bits), negative never exits.
int32 FloorPow2(int32 value) {
    int32 exponent = -1;
    if (value) {
        do {
            value >>= 1;
            ++exponent;
        } while (value);
    }
    return (int32)(1u << (exponent & 31));
}

void ClampToMaxTexture(RwRaster* raster) {
    int32 maxSize = _rwOpenGLGetMaxSupportedTextureSize();
    if (raster->width > maxSize)
        raster->width = maxSize;
    if (raster->height > maxSize)
        raster->height = maxSize;
}

} // namespace

// :1120, 0x23E7A0.
RwBool _rwOpenGLImageFindRasterFormat(void* rasterPtr,
                                      void* imagePtr, int32 type) {
    RwRaster* raster = (RwRaster*)rasterPtr;
    RwImage* image = (RwImage*)imagePtr;
    raster->width = image->width;
    raster->height = image->height;
    raster->depth = 0;
    if (!_rwOpenGLGetRasterFormat(nullptr, raster, type))
        return 0;
    uint8 cType = CType(raster);
    if (cType == 1 || cType == 2)
        return 1;
    if (cType == 0) {
        ClampToMaxTexture(raster);
        return 1;
    }
    if (cType != 4) {
        SetError(kErrFormat);
        return 0;
    }
    ClampToMaxTexture(raster);
    raster->width = FloorPow2(raster->width);
    raster->height = FloorPow2(raster->height);
    // 888 when every alpha is 0xFF, else 8888. Palette alpha
    // for depth 4/8, pixel alpha otherwise; empty scans (no
    // rows/pixels) count as opaque.
    int32 format = 0x0600;
    bool paletted = image->depth == 4 || image->depth == 8;
    for (int32 y = 0; y < image->height && format == 0x0600; ++y) {
        const uint8* row = image->cpPixels + (int64)y * image->stride;
        for (int32 x = 0; x < image->width; ++x) {
            uint8 alpha = paletted ? image->palette[row[x]].a
                                   : row[x * 4 + 3];
            if (alpha != 0xFF) {
                format = 0x0500;
                break;
            }
        }
    }
    CFormat(raster) = (uint8)((format | (type & 0x9000)) >> 8);
    return 1;
}
