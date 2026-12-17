#include "D3d8Tex.h"

#include <cstdlib> // malloc/free (PLT, TERAMATI)
#include <cstring> // memcpy for the PAL8 verbatim copy

// D3d8Tex.cpp — see D3d8Tex.h. All constants, call order
// and offsets TERAMATI from the disassembly / DWARF /
// PLT+GOT relocations.

// Externals (other TUs; mangling TERAMATI from the PLT
// relocations). Same signatures as RwStreamFree.h /
// RwErrorFree.h, which cannot be included next to
// TexCreate.h.
RwStream* RwStreamSkip(RwStream* stream,
                       uint32 offset); // 0x280C40
int32 _rwerror(int32 code, ...);       // 0x27D308, variadic
RwError* RwErrorSet(RwError* code);    // 0x27D274

namespace {

// _rwerror + RwErrorSet pair, TERAMATI at both error
// sites: pluginID zeroed, errorCode is the _rwerror
// return. 0x8000000D is E_RW_INVRASTERFORMAT (DWARF
// RwErrorCodeCommon).
void SetError(int32 code) {
    RwError error;
    error.pluginID = 0;
    error.errorCode = _rwerror(code);
    RwErrorSet(&error);
}

// Engine memory functions at RwEngineInstance + 0x248 /
// +0x250 (RwGlobals.memoryFuncs, DWARF offsets TERAMATI).
using MallocFn = void* (*)(uint32 size);
using FreeFn = void (*)(void* ptr);
template <typename Fn>
Fn EngineFn(int32 offset) {
    return *reinterpret_cast<Fn*>(
        static_cast<char*>(RwEngineInstance) + offset);
}

// The original loads a full uint32 from pixel even for
// 16-bit formats, at whatever alignment the caller gave.
uint32 Load32(const void* p) {
    uint32 v;
    std::memcpy(&v, p, 4);
    return v;
}

uint8* CFormat(RwRaster* raster) {
    return reinterpret_cast<uint8*>(raster) + 0x2E;
}

} // namespace

// :45, 0x2431E0. format starts as flags & rwRASTERFORMATMASK.
// ZBUFFER/CAMERA/CAMERATEXTURE (type bits 0x26) pass it
// through; type > 5 or type 3 report E_RW_INVRASTERFORMAT
// and still return it. NORMAL/TEXTURE (bits 0x11) get the
// fixups below; the masks keep MIPMAP/PAL4/AUTOMIPMAP and
// selected pixel-format bits exactly as the original.
int32 _rwD3D8FindCorrectRasterFormat(RwRasterType type,
                                     int32 flags) {
    uint32 format = uint32(flags) & 0xFF00; // :47
    if (uint32(type) > 5) {
        SetError(int32(0x8000000D)); // :130
        return int32(format);
    }
    uint32 typeBit = 1u << uint32(type);
    if (typeBit & 0x26)
        return int32(format);
    if (!(typeBit & 0x11)) {
        SetError(int32(0x8000000D));
        return int32(format);
    }
    if (!(flags & 0xF00)) {
        // No pixel format: force 8888, drop PAL8 etc.
        format = (uint32(flags) & 0xDA00) | 0x500;
    } else {
        if (!(flags & 0x4000)) // not PAL4: force PAL8
            format = (uint32(flags) & 0x9F00) | 0x2000;
        if (format & 0x2000) { // PAL8
            if ((format & 0xF00) == 0x600)
                format = (format & 0xD900) | 0x600;
            else
                format = (format & 0xDA00) | 0x500;
        } else if ((format & 0xFFF) == 0x400 ||
                   (format & 0xFFF) == 0x600) {
            format |= 0x600; // LUM8/888 gain the 888 bits
        }
    }
    return int32(format);
}

// :248, 0x2432BC. The static converters (d3d8tex.cpp:
// 138-246, inlined) expand by shifting only, no low-bit
// replication. PAL8 (0x2000) short-circuits to a verbatim
// 4-byte copy before the pixel-format switch.
RwBool _rwD3D8PixelToRGB(void* rgbOut, void* pixel,
                         int32 format) {
    RwRGBA* rgba = static_cast<RwRGBA*>(rgbOut); // :250
    if (format & 0x2000) {                       // PAL8
        std::memcpy(rgba, pixel, 4);
        return 1;
    }
    // Jump table on (format >> 8) & 0xF, TERAMATI:
    // 0/5 A8R8G8B8, 1 A1R5G5B5, 2 R5G6B5, 3 A4R4G4B4,
    // 4 L8, 6 X8R8G8B8, 10 R5G5B5; 7/8/9 and >10 error.
    switch ((format >> 8) & 0xF) {
    case 0: // DEFAULT, treated as 8888
    case 5: { // 8888, rwD3D8ConvA8R8G8B8ToR8G8B8A8 :219
        uint32 pixIn = Load32(pixel);
        rgba->r = uint8(pixIn >> 16);
        rgba->g = uint8(pixIn >> 8);
        rgba->b = uint8(pixIn);
        rgba->a = uint8(pixIn >> 24);
        return 1;
    }
    case 1: { // 1555, rwD3D8ConvA1R5G5B5ToR8G8B8A8 :164
        uint32 pixIn = Load32(pixel);
        rgba->r = uint8((pixIn >> 7) & 0xF8);
        rgba->g = uint8((pixIn >> 2) & 0xF8);
        rgba->b = uint8(pixIn << 3);
        rgba->a = (pixIn & 0x8000) ? 0xFF : 0;
        return 1;
    }
    case 2: { // 565, rwD3D8ConvR5G6B5ToR8G8B8A8 :151
        uint32 pixIn = Load32(pixel);
        rgba->r = uint8((pixIn >> 8) & 0xF8);
        rgba->g = uint8((pixIn >> 3) & 0xFC);
        rgba->b = uint8(pixIn << 3);
        rgba->a = 0xFF;
        return 1;
    }
    case 3: { // 4444, rwD3D8ConvA4R4G4B4ToR8G8B8A8 :185
        uint32 pixIn = Load32(pixel);
        rgba->r = uint8((pixIn >> 4) & 0xF0);
        rgba->g = uint8(pixIn & 0xF0);
        rgba->b = uint8(pixIn << 4);
        // Full alpha nibble becomes 0xFF, not 0xF0.
        rgba->a = (pixIn & 0xF000) == 0xF000
                      ? 0xFF
                      : uint8((pixIn >> 8) & 0xF0);
        return 1;
    }
    case 4: { // LUM8, rwD3D8ConvL8ToR8G8B8A8 :233; the
              // only case reading a single byte
        uint8 pixIn = *static_cast<uint8*>(pixel);
        rgba->r = pixIn;
        rgba->g = pixIn;
        rgba->b = pixIn;
        rgba->a = 0xFF;
        return 1;
    }
    case 6: { // 888, rwD3D8ConvX8R8G8B8ToR8G8B8A8 :206
        uint32 pixIn = Load32(pixel);
        rgba->r = uint8(pixIn >> 16);
        rgba->g = uint8(pixIn >> 8);
        rgba->b = uint8(pixIn);
        rgba->a = 0xFF;
        return 1;
    }
    case 10: { // 555, rwD3D8ConvR5G5B5ToR8G8B8A8 :138
        uint32 pixIn = Load32(pixel);
        rgba->r = uint8((pixIn >> 7) & 0xF8);
        rgba->g = uint8((pixIn >> 2) & 0xF8);
        rgba->b = uint8(pixIn << 3);
        rgba->a = 0xFF;
        return 1;
    }
    default:
        SetError(int32(0x8000000D)); // :299
        return 0;
    }
}

// :308, 0x243444. See D3d8Tex.h for the quirk list. Call
// order: RwStreamRead x2 (headers), RwRasterCreate, then
// either the locked-raster fast path or the RwImage slow
// path, finally RwTextureCreate/SetName/SetMaskName.
RwBool _rwOpenGLNativeTextureReadD3D8(void* inStream,
                                      void* inTexture) {
    RwStream* stream = static_cast<RwStream*>(inStream); // :313
    _rwD3D8NativeTexture nativeTexture;                  // :318
    _rwD3D8NativeRaster nativeRaster;                    // :319
    nativeTexture.id = 8; // rwID_PCD3D8, preset, unused
    if (RwStreamRead(stream, &nativeTexture.filterAndAddress,
                     0x44) != 0x44)
        return 0;
    if (RwStreamRead(stream, &nativeRaster,
                     sizeof(nativeRaster)) !=
        sizeof(nativeRaster))
        return 0;
    if (nativeRaster.dxtFormat)
        return 0;
    // :344-345, inlined in the original.
    int32 rasFormat = _rwD3D8FindCorrectRasterFormat(
        RwRasterType(nativeRaster.type), nativeRaster.format);
    nativeRaster.format |= 0x9000; // AUTOMIPMAP | MIPMAP
    RwRaster* raster = RwRasterCreate( // :336
        nativeRaster.width, nativeRaster.height,
        nativeRaster.depth,
        rasFormat | nativeRaster.type | 0x9000);
    if (!raster)
        return 0;
    uint8 cFormat = *CFormat(raster);
    if ((int32(cFormat) << 8) == nativeRaster.format &&
        raster->width == nativeRaster.width &&
        raster->height == nativeRaster.height) {
        // Fast path (:363 rasFormat re-read from cFormat):
        // clear AUTOMIPMAP while reading, restore after.
        uint32 autoMipmap = cFormat & 0x10; // :368
        *CFormat(raster) = uint8(cFormat & ~0x10);
        for (int32 i = 0; i < nativeRaster.numMipLevels;
             ++i) { // :387
            uint8* pixels = RwRasterLock(raster, uint8(i), 1);
            uint32 size; // :390
            if (RwStreamRead(stream, &size, 4) != 4)
                return 0; // raster leaked, still locked
            int32 expected = int32(uint32(raster->width) *
                                   uint32(raster->height) *
                                   uint32(raster->depth)) /
                             8;
            if (int32(size) > expected) {
                uint8* garbageMem = static_cast<uint8*>(
                    std::malloc(size)); // :403
                uint8* garbage = garbageMem; // :404
                if (RwStreamRead(stream, garbage, size) !=
                    size) {
                    std::free(garbageMem);
                    return 0; // raster leaked, still locked
                }
                // 4-byte source for a 3-byte raster: only
                // convert on the exact 4:3 size match.
                if (int32((size * 3) >> 2) == expected &&
                    int32(uint32(raster->width) *
                          uint32(raster->height)) >= 1) {
                    uint8* dst = pixels;
                    for (int32 x = 0; // :416
                         x < int32(uint32(raster->width) *
                                   uint32(raster->height));
                         ++x) {
                        dst[0] = garbage[2];
                        dst[1] = garbage[1];
                        dst[2] = garbage[0];
                        garbage += 4;
                        dst += 3;
                    }
                }
                std::free(garbageMem);
            } else if (RwStreamRead(stream, pixels, size) !=
                       size) {
                return 0; // raster leaked, still locked
            }
            RwRasterUnlock(raster);
        }
        *CFormat(raster) |= uint8(autoMipmap);
    } else if (nativeRaster.numMipLevels) {
        // Slow path: convert each level through an RwImage.
        for (int32 i = 0; i < nativeRaster.numMipLevels;
             ++i) { // :512
            uint32 size; // :514
            if (RwStreamRead(stream, &size, 4) != 4) {
                RwRasterDestroy(raster);
                return 0;
            }
            if (i >= RwRasterGetNumLevels(raster)) {
                RwStreamSkip(stream, size); // result ignored
                continue;
            }
            uint32 width = uint32(nativeRaster.width) >> i;
            uint32 height = uint32(nativeRaster.height) >> i;
            if (!width)
                width = 1;
            if (!height)
                height = 1;
            // :527-528. The dxtFormat arm is dead (rejected
            // above) but kept as written.
            int32 imageDepth =
                nativeRaster.dxtFormat
                    ? 0x20
                    : ((nativeRaster.format & 0x6000) ? 8
                                                      : 0x20);
            RwImage* image = RwImageCreate(int32(width),
                                           int32(height),
                                           imageDepth);
            if (!image) {
                RwRasterDestroy(raster);
                return 0;
            }
            RwImageAllocatePixels(image); // result ignored
            if (!(nativeRaster.format & 0x6000)) {
                // Non-palette: read + convert. Palette
                // levels skip this entirely (no stream
                // read) and go straight to SetFromImage.
                uint8* pixels = static_cast<uint8*>(
                    EngineFn<MallocFn>(0x248)(size)); // :575
                if (!pixels) {
                    // Shared tail in the original: x0 still
                    // holds size, so the engine free gets
                    // the integer, not a pointer (quirk).
                    EngineFn<FreeFn>(0x250)(
                        reinterpret_cast<void*>(
                            uintptr_t(size)));
                    RwImageDestroy(image);
                    RwRasterDestroy(raster);
                    return 0;
                }
                if (RwStreamRead(stream, pixels, size) !=
                    size) {
                    EngineFn<FreeFn>(0x250)(pixels);
                    RwImageDestroy(image);
                    RwRasterDestroy(raster);
                    return 0;
                }
                if (!nativeRaster.dxtFormat) {
                    const uint32 stride = size / height; // :596
                    if ((nativeRaster.format & 0xF00) ==
                        0x500) { // 8888
                        for (uint32 y = 0; y < height; ++y) {
                            const uint8* srcPixel =
                                pixels + uint32(stride * y);
                            RwRGBA* dstPixel =
                                reinterpret_cast<RwRGBA*>(
                                    image->cpPixels +
                                    uint32(uint32(image->stride) *
                                           y)); // :626
                            for (uint32 x = 0; x < width;
                                 ++x) {
                                uint32 pixIn = Load32(srcPixel);
                                srcPixel += 4;
                                dstPixel->r =
                                    uint8(pixIn >> 16);
                                dstPixel->g =
                                    uint8(pixIn >> 8);
                                dstPixel->b = uint8(pixIn);
                                dstPixel->a =
                                    uint8(pixIn >> 24);
                                ++dstPixel;
                            }
                        }
                    } else if ((nativeRaster.format & 0xF00) ==
                               0x600) { // 888
                        for (uint32 y = 0; y < height; ++y) {
                            const uint8* srcPixel =
                                pixels + uint32(stride * y); // :603
                            RwRGBA* dstPixel =
                                reinterpret_cast<RwRGBA*>(
                                    image->cpPixels +
                                    uint32(uint32(image->stride) *
                                           y)); // :604
                            for (uint32 x = 0; x < width;
                                 ++x) {
                                uint32 pixIn = Load32(srcPixel);
                                srcPixel += 4;
                                dstPixel->r =
                                    uint8(pixIn >> 16);
                                dstPixel->g =
                                    uint8(pixIn >> 8);
                                dstPixel->b = uint8(pixIn);
                                dstPixel->a = 0xFF;
                                ++dstPixel;
                            }
                        }
                    } else {
                        const uint32 pixelSize =
                            nativeRaster.depth >> 3; // :645
                        for (uint32 y = 0; y < height; ++y) {
                            uint8* srcPixel =
                                pixels + uint32(stride * y);
                            RwRGBA* dstPixel =
                                reinterpret_cast<RwRGBA*>(
                                    image->cpPixels +
                                    uint32(uint32(image->stride) *
                                           y)); // :650
                            for (uint32 x = 0; x < width;
                                 ++x) {
                                // Return ignored.
                                _rwD3D8PixelToRGB(
                                    dstPixel, srcPixel,
                                    nativeRaster.format);
                                ++dstPixel;
                                srcPixel += pixelSize;
                            }
                        }
                    }
                }
                EngineFn<FreeFn>(0x250)(pixels);
            }
            RwRasterLock(raster, uint8(i), 1); // ignored
            RwRasterSetFromImage(raster, image);
            RwRasterUnlock(raster);
            RwImageDestroy(image);
        }
    }
    RwTexture* texture = RwTextureCreate(raster); // :691
    if (!texture) {
        RwRasterDestroy(raster);
        return 0;
    }
    // Low half from the stream, assembled as the original
    // masks it (0xFF | 0xF00 | 0xF000); high half kept.
    texture->filterAddressing =
        (texture->filterAddressing & 0xFFFF0000) |
        (uint32(nativeTexture.filterAndAddress) & 0xFF) |
        (uint32(nativeTexture.filterAndAddress) & 0xF00) |
        (uint32(nativeTexture.filterAndAddress) & 0xF000);
    RwTextureSetName(texture, nativeTexture.name);
    RwTextureSetMaskName(texture, nativeTexture.mask);
    *static_cast<RwTexture**>(inTexture) = texture;
    return 1;
}
