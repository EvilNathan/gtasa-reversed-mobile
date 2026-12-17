#include "RwImRaster.h"

// baimras.cpp reimplementation; see RwImRaster.h for
// status/labels. Original decl lines (DWARF TERAMATI):
// RwImageSetFromRaster 91, RwRasterSetFromImage 138,
// RwImageFindRasterFormat 180, RwRGBAGetRasterPixel 310,
// RwRasterRead 401, RwRasterReadMaskedRaster 481.

// ---- externals (other TUs, mangling TERAMATI) --------------------
// RwRasterCreate / RwRasterSubRaster / RwRasterDestroy come
// from RwRaster.h; the RwImage ones below are declared in
// RwImage.h except RwImageCreateResample (baresamp.cpp,
// 0x27343C, not yet reversed).
RwImage* RwImageCreateResample(const RwImage* image, int32 width,
                               int32 height);

template <typename Fn>
static Fn EngineFn(int32 offset) {
    return *reinterpret_cast<Fn*>(static_cast<char*>(RwEngineInstance) +
                                  offset);
}

using ImageSetFromRasterFn = RwBool (*)(RwImage* image,
                                        RwRaster* raster, int32 arg);
using RasterSetFromImageFn = RwBool (*)(RwRaster* raster,
                                        RwImage* image, int32 arg);
using ImageFindRasterFormatFn = RwBool (*)(RwRaster* raster,
                                           RwImage* image,
                                           int32 type);

// RwRaster fields past Sprite2d.h's pad (DWARF offsets TERAMATI).
static uint8 RasterCType(const RwRaster& raster) {
    return reinterpret_cast<const uint8*>(&raster)[0x2C];
}
static uint8 RasterCFormat(const RwRaster& raster) {
    return reinterpret_cast<const uint8*>(&raster)[0x2E];
}

RwImage* RwImageSetFromRaster(RwImage* image, RwRaster* raster) {
    return EngineFn<ImageSetFromRasterFn>(0xB0)(image, raster, 0)
               ? image
               : nullptr;
}

RwRaster* RwRasterSetFromImage(RwRaster* raster, RwImage* image) {
    return EngineFn<RasterSetFromImageFn>(0xB8)(raster, image, 0)
               ? raster
               : nullptr;
}

RwImage* RwImageFindRasterFormat(RwImage* image, int32 type,
                                 int32* width, int32* height,
                                 int32* depth, int32* flags) {
    RwRaster raster; // uninitialised stack raster, as the original
    if (!EngineFn<ImageFindRasterFormatFn>(0xC8)(&raster, image,
                                                 type))
        return nullptr;
    *flags = RasterCType(raster) | (RasterCFormat(raster) << 8);
    *width = raster.width;
    *height = raster.height;
    *depth = raster.depth;
    return image;
}

RwRGBA* RwRGBAGetRasterPixel(RwRGBA* rgba, RwRaster* raster,
                             int32 x, int32 y) {
    RwRaster* subRaster = RwRasterCreate(0, 0, 0, 0);
    if (!subRaster)
        return nullptr;
    RwRect rect = {x, y, 1, 1};
    RwImage* image = nullptr;
    if (RwRasterSubRaster(subRaster, raster, &rect))
        image = RwImageCreate(1, 1, 32);
    if (!image) {
        RwRasterDestroy(subRaster);
        return nullptr;
    }
    image->cpPixels = reinterpret_cast<uint8*>(rgba);
    EngineFn<ImageSetFromRasterFn>(0xB0)(image, subRaster, 0);
    RwImageDestroy(image);
    RwRasterDestroy(subRaster);
    return rgba;
}

RwRaster* RwRasterRead(const char* name) {
    RwImage* image = RwImageRead(name);
    if (!image)
        return nullptr;
    // Quirk (TERAMATI): when the engine format query fails,
    // the original still creates the raster from registers
    // this function never wrote; zeroes stand in for that
    // uninitialised read here.
    int32 width = 0, height = 0, depth = 0, flags = 0;
    RwRaster raster; // uninitialised stack raster, as the original
    if (EngineFn<ImageFindRasterFormatFn>(0xC8)(&raster, image, 0)) {
        width = raster.width;
        height = raster.height;
        depth = raster.depth;
        flags = RasterCType(raster) | (RasterCFormat(raster) << 8);
        if (width != image->width || height != image->height) {
            RwImage* resampled =
                RwImageCreateResample(image, width, height);
            RwImageDestroy(image);
            image = resampled; // null not checked (quirk)
        }
    }
    RwRaster* result = RwRasterCreate(width, height, depth, flags);
    if (result)
        EngineFn<RasterSetFromImageFn>(0xB8)(result, image, 0);
    RwImageDestroy(image);
    return result;
}

RwRaster* RwRasterReadMaskedRaster(const char* name,
                                   const char* maskName) {
    RwImage* image = RwImageReadMaskedImage(name, maskName);
    if (!image)
        return nullptr;
    RwRaster* raster =
        RwRasterCreate(image->width, image->height, 0, 0);
    if (raster)
        EngineFn<RasterSetFromImageFn>(0xB8)(raster, image, 0);
    RwImageDestroy(image);
    return raster;
}
