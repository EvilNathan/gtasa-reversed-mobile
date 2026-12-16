#pragma once

#include "RwImage.h" // RwImage / RwRGBA / RwBool (canonical, DWARF layout)

// Image<->raster conversion free functions — original in
// RWMBR/SDK/driver/common/imrascnv.cpp. All 19 ledger symbols of
// that TU (0x23A324..0x23BBAC) are reimplemented in ImRasCnv.cpp
// from the arm64 disassembly of the locked target. Status:
// reversed, NOT yet verified on device. Claims are TERAMATI
// (disassembly/relocations of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// RwImage/RwRGBA are reused from RwTexture.h via RwImage.h; do
// not redefine them here. No integration conflicts found: no
// other TU declares these symbols (ShadowCamera.cpp's
// ext_rwImageSetFromRaster/ext_rwRasterSetFromImage are distinct
// local names, TERAMATI).
//
// Quirks preserved (TERAMATI):
// - _rwImageSetFromRaster8888/888/4444 write r == g (the same
//   source byte/nibble twice); 4444 also drops the top nibble
//   and takes alpha from bits 8..11.
// - _rwMipmapRasterSetFromImage* advance the source by
//   (1 << mipLevel) BYTES per output column regardless of image
//   depth, so depth-32 blocks overlap/misalign for mipLevel > 0.
// - _rwImageFindAlphaType treats depth 4 exactly like depth 8
//   (one palette-index byte per pixel) and, on the palette path,
//   alpha 240..255 counts as opaque, while on the depth-32 path
//   only 255 does (240..254 -> return 3).
// - _rwImageFindNearestPaletteColor uses unsigned-wrapping
//   channel differences ((color - palette) & 0xFF), not absolute
//   differences.

// Average the (1<<mipLevel)^2 block at pixels (palette-indexed
// for depth 8, RGBA bytes for depth 32) into *rgba; rows advance
// by image->stride. mipLevel == 31 yields {0,0,0,0} without
// reading pixels. Shift counts are masked to 5 bits (hardware).
void _rwRGBAFromImage8(RwRGBA* rgba, const uint8* pixels,
                       const RwImage* image, int32 mipLevel); // 0x23A324
void _rwRGBAFromImage32(RwRGBA* rgba, const uint8* pixels,
                        const RwImage* image, int32 mipLevel); // 0x23A3D4
// 1 = opaque, 2 = binary alpha (some alpha <= 15, none in
// 16..239/254), 3 = full alpha range. Other depths return 1.
int32 _rwImageFindAlphaType(RwImage* image); // 0x23A54C
// Weighted squared distance r*30 + g*59 + b*11 + a*50 with
// wrapping differences; count < 1 returns 0; ties keep the
// earliest index (strict <).
int32 _rwImageFindNearestPaletteColor(RwRGBA* palette,
                                      RwRGBA* color,
                                      int32 count); // 0x23A64C

// Raster pixels -> image->cpPixels (RGBA bytes, image->stride
// row pitch, rasterStride source row pitch). height < 1 is a
// no-op; width < 1 skips every row. See r == g quirk above:
// 8888: r=g=byte1, b=byte0, a=byte2 (byte3 ignored).
// 888:  r=g=byte1, b=byte0, a=0xFF.
// 4444: r=g=nibble1<<4, b=nibble0<<4, a=nibble2<<4.
// 1555: r=(p>>7)&0xF8, g=(p>>2)&0xF8, b=(p<<3)&0xF8,
//       a=bit15 ? 0xFF : 0.
// 565:  r=(p>>8)&0xF8, g=(p>>3)&0xFC, b=(p<<3)&0xF8, a=0xFF.
void _rwImageSetFromRaster8888(RwImage* image, uint8* pixels,
                               int32 rasterStride); // 0x23A6FC
void _rwImageSetFromRaster888(RwImage* image, uint8* pixels,
                              int32 rasterStride); // 0x23A770
void _rwImageSetFromRaster4444(RwImage* image, uint8* pixels,
                               int32 rasterStride); // 0x23A7E4
void _rwImageSetFromRaster1555(RwImage* image, uint8* pixels,
                               int32 rasterStride); // 0x23A944
void _rwImageSetFromRaster565(RwImage* image, uint8* pixels,
                              int32 rasterStride); // 0x23AADC

// Downsampled image -> raster pixels at mipLevel, averaging via
// a function table indexed by image->depth (TERAMATI relocations
// at 0x821E18 + depth*8: depth 8 -> _rwRGBAFromImage8, depth 32
// -> _rwRGBAFromImage32; other depths read a null/unrelated
// entry in the original, i.e. UB — BELUM TERBUKTI for depth 4).
// Always returns 1, even when the mip size is empty. Packing:
// 8888: a<<24|r<<16|g<<8|b; 888: same with a=0xFF;
// 4444: (a&0xF0)<<8|(r&0xF0)<<4|(g&0xF0)|(b>>4);
// 1555: (a&0x80)<<8|(r&0xF8)<<7|(g&0xF8)<<2|(b>>3);
// 565:  (r&0xF8)<<8|(g&0xFC)<<3|(b>>3).
RwBool _rwMipmapRasterSetFromImage8888(uint8* pixels,
                                       int32 rasterStride,
                                       RwImage* image,
                                       int32 mipLevel); // 0x23AC60
RwBool _rwMipmapRasterSetFromImage888(uint8* pixels,
                                      int32 rasterStride,
                                      RwImage* image,
                                      int32 mipLevel); // 0x23AD90
RwBool _rwMipmapRasterSetFromImage4444(uint8* pixels,
                                       int32 rasterStride,
                                       RwImage* image,
                                       int32 mipLevel); // 0x23AEBC
RwBool _rwMipmapRasterSetFromImage1555(uint8* pixels,
                                       int32 rasterStride,
                                       RwImage* image,
                                       int32 mipLevel); // 0x23AFF8
RwBool _rwMipmapRasterSetFromImage565(uint8* pixels,
                                      int32 rasterStride,
                                      RwImage* image,
                                      int32 mipLevel); // 0x23B134

// Image -> raster pixels at full size. Depth 4/8 read through
// the palette (one index byte per pixel), depth 32 reads RGBA
// bytes; any other depth returns 0 without writing. Otherwise
// returns 1 (also when height < 1). Packing as above.
RwBool _rwRasterSetFromImage8888(uint8* pixels, int32 rasterStride,
                                 RwImage* image); // 0x23B264
RwBool _rwRasterSetFromImage888(uint8* pixels, int32 rasterStride,
                                RwImage* image); // 0x23B374
RwBool _rwRasterSetFromImage4444(uint8* pixels, int32 rasterStride,
                                 RwImage* image); // 0x23B47C
RwBool _rwRasterSetFromImage1555(uint8* pixels, int32 rasterStride,
                                 RwImage* image); // 0x23B6EC
RwBool _rwRasterSetFromImage565(uint8* pixels, int32 rasterStride,
                                RwImage* image); // 0x23B964
