#include "XboxTex.h"

#include <cstdlib> // malloc/free (PLT, TERAMATI)
#include <cstring> // memset (PLT, TERAMATI)

// XboxTex.cpp — see XboxTex.h. All constants, call order and
// offsets TERAMATI from the disassembly / DWARF / PLT+GOT
// relocations.

// External (other TU; mangling TERAMATI from the PLT
// relocation). Same signature as RwStreamFree.h, which
// cannot be included next to TexCreate.h.
RwStream* RwStreamSkip(RwStream* stream,
                       uint32 offset); // 0x280C40

// :68, 0x246F44. format is never read. The dxtFormat != 0
// branch clamps each dimension up to 4 (unsigned compare,
// so exactly 4 stays 4) and shifts right by 1 only for
// dxtFormat == 1; every other nonzero value (3, 5, ...)
// gets the full block size. dxtFormat == 0 falls back to
// stride * height (32-bit wrap).
uint32 GetMipSize(const RwRaster* raster, int32 /*format*/,
                  uint8 dxtFormat, uint32 width,
                  uint32 height) {
    if (dxtFormat) {
        uint32 w = width > 4 ? width : 4;
        uint32 h = height > 4 ? height : 4;
        return (w * h) >> (dxtFormat == 1 ? 1 : 0);
    }
    return uint32(raster->stride) * height;
}

// :82, 0x247A20, weak. Colour table entries are
// R (5 bits << 3) | G (6 bits, at bit 10) | B (5 bits, at
// bit 19); no low-bit replication. The 4-colour entries
// interpolate red exactly ((2a+b)/3, (a+2b)/3); green and
// blue use the same 0xAAAAAAAB magic multiply but shift the
// 64-bit product right 32 instead of 33, i.e. floor(2N/3)
// of the pre-shifted numerator, not floor(N/3) (TERAMATI
// 0x247A20; r5 texdb diff @9). The averaged entry (1-bit-alpha path)
// is exact. Pixels are ORed, never assigned, in the final
// pass; the 1-bit path first assigns alpha (0 for index 3,
// 0xFF000000 otherwise), so index-3 pixels end up with the
// averaged colour and alpha 0.
__attribute__((weak)) void
DecodeDXTColorBlock(const uint8* dxtBlock, uint32* pixels,
                    uint32 pitch, bool doColorCompare) {
    uint32 color1 = dxtBlock[0] | (dxtBlock[1] << 8); // :86
    uint32 color2 = dxtBlock[2] | (dxtBlock[3] << 8); // :87
    uint32 r0 = dxtBlock[1] & 0xF8;
    uint32 r1 = dxtBlock[3] & 0xF8;
    uint32 g0 = (color1 >> 5) & 0x3F;
    uint32 g1 = (color2 >> 5) & 0x3F;
    uint32 b0 = dxtBlock[0] & 0x1F;
    uint32 b1 = dxtBlock[2] & 0x1F;
    uint32 colorTable[4]; // :83
    colorTable[0] = r0 | (g0 << 10) | (b0 << 19); // :89-92
    colorTable[1] = r1 | (g1 << 10) | (b1 << 19); // :93-96
    // :98. Expanded-table compare, not raw 565.
    if (colorTable[0] <= colorTable[1] && doColorCompare) {
        // :110-113 averaged entry, duplicated.
        uint32 avg = ((r0 + r1) >> 1) |
                     (((g0 << 2) + (g1 << 2)) << 7) |
                     (((b0 << 3) + (b1 << 3)) << 15);
        colorTable[2] = avg;
        colorTable[3] = avg;
        // :121-139 alpha preset: index 3 -> 0, else opaque.
        for (uint32 row = 0; row < 4; ++row)
            for (uint32 col = 0; col < 4; ++col) {
                uint32 index =
                    (dxtBlock[4 + row] >> (2 * col)) & 3;
                pixels[row * pitch + col] =
                    index == 3 ? 0 : 0xFF000000;
            }
    } else {
        // :99-106. Green/blue: literal magic division of the
        // original (umull 0xAAAAAAAB, lsr #32), mask included.
        auto magic32 = [](uint32 n) {
            return (uint32)(((uint64)n * 0xAAAAAAABull) >> 32);
        };
        colorTable[2] =
            ((2 * r0 + r1) / 3) |
            ((magic32((g1 << 2) + (g0 << 3)) << 7) & 0xFFFFFF00) |
            ((magic32((b0 << 4) + (b1 << 3)) << 15) & 0xFFFF0000);
        colorTable[3] =
            ((r0 + 2 * r1) / 3) |
            ((magic32((g1 << 3) + (g0 << 2)) << 7) & 0xFFFFFF00) |
            ((magic32((b0 << 3) + (b1 << 4)) << 15) & 0xFFFF0000);
    }
    // :142-160 OR the selected colour into every pixel.
    for (uint32 row = 0; row < 4; ++row)
        for (uint32 col = 0; col < 4; ++col) {
            uint32 index =
                (dxtBlock[4 + row] >> (2 * col)) & 3;
            pixels[row * pitch + col] |= colorTable[index];
        }
}

// :165, 0x246F80. ret is malloc(width * height * 4) with
// 32-bit size arithmetic and no failure check. Dimensions
// not both multiples of 4 return the buffer 0xFF-filled
// (:169-171); otherwise it is zeroed (:185) and only
// dxtFormat 1/3/5 fill it. Blocks walk left-to-right,
// wrapping newPixel by 4 + 3 * pitch at each block row.
uint32* CreateUncompressedImage(uint8* data, uint8 dxtFormat,
                                uint32 width, uint32 height,
                                uint8 hasAlpha) {
    uint32* ret = static_cast<uint32*>(
        std::malloc(width * height * 4)); // :167
    if ((width | height) & 3) {           // :169
        std::memset(ret, 0xFF, width * height * 4);
        return ret;
    }
    uint32 curWidth = (width + 3) >> 2;   // :177 blocks
    uint32 curHeight = (height + 3) >> 2; // :178
    uint32 pitch = width;                 // :180
    uint32 numBlocks = curWidth * curHeight; // :184
    std::memset(ret, 0, width * height * 4); // :185
    const uint8* curBlock = data;            // :175
    uint32* newPixel = ret;                  // :182
    // :194 switch on dxtFormat (5, then 3, then 1).
    if (dxtFormat == 5) {
        for (uint32 i = 0; i < numBlocks; ++i) { // :197
            uint8 alphaTable[8];                 // :192
            alphaTable[0] = curBlock[0];         // :199
            alphaTable[1] = curBlock[1];         // :200
            uint32 a0 = alphaTable[0];
            uint32 a1 = alphaTable[1];
            if (a0 > a1) { // :201, /7 interpolation
                alphaTable[2] = uint8((6 * a0 + a1) / 7);
                alphaTable[3] = uint8((5 * a0 + 2 * a1) / 7);
                alphaTable[4] = uint8((4 * a0 + 3 * a1) / 7);
                alphaTable[5] = uint8((3 * a0 + 4 * a1) / 7);
                alphaTable[6] = uint8((2 * a0 + 5 * a1) / 7);
                alphaTable[7] = uint8((a0 + 6 * a1) / 7);
            } else { // :209-213, still /7 (quirk)
                alphaTable[2] = uint8((4 * a0 + a1) / 7);
                alphaTable[3] = uint8((3 * a0 + 2 * a1) / 7);
                alphaTable[4] = uint8((2 * a0 + 3 * a1) / 7);
                alphaTable[5] = uint8((a0 + 4 * a1) / 7);
                alphaTable[6] = 0;
                alphaTable[7] = 0xFF;
            }
            // :218-236 3-bit alpha indices, row-major.
            uint64 bits = 0;
            for (int k = 0; k < 6; ++k)
                bits |= uint64(curBlock[2 + k]) << (8 * k);
            for (uint32 p = 0; p < 16; ++p)
                newPixel[(p / 4) * pitch + (p % 4)] =
                    uint32(alphaTable[(bits >> (3 * p)) & 7])
                    << 24;
            DecodeDXTColorBlock(curBlock + 8, newPixel, pitch,
                                false); // :241
            curBlock += 16;
            newPixel += 4;
            if ((i + 1) % curWidth == 0) // :245
                newPixel += 3 * pitch;
        }
    } else if (dxtFormat == 3) {
        for (uint32 i = 0; i < numBlocks; ++i) { // :255
            // :257-275 explicit alpha nibbles, << 4.
            for (uint32 p = 0; p < 16; ++p) {
                uint8 byte = curBlock[p / 2];
                uint32 nibble =
                    (p & 1) ? (byte >> 4) : (byte & 0xF);
                newPixel[(p / 4) * pitch + (p % 4)] =
                    nibble << 28;
            }
            DecodeDXTColorBlock(curBlock + 8, newPixel, pitch,
                                false); // :279
            curBlock += 16;
            newPixel += 4;
            if ((i + 1) % curWidth == 0) // :283
                newPixel += 3 * pitch;
        }
    } else if (dxtFormat == 1) {
        for (uint32 i = 0; i < numBlocks; ++i) { // :291
            // :294-297 opaque alpha preset for OR decode.
            for (uint32 p = 0; p < 16; ++p)
                newPixel[(p / 4) * pitch + (p % 4)] =
                    0xFF000000;
            DecodeDXTColorBlock(curBlock, newPixel, pitch,
                                hasAlpha != 0); // :300
            curBlock += 8;
            newPixel += 4;
            if ((i + 1) % curWidth == 0) // :304
                newPixel += 3 * pitch;
        }
    }
    return ret; // :316
}

// :325, 0x2476A0. See XboxTex.h for the quirk list. Call
// order: RwStreamRead x2 (headers), RwRasterCreate,
// [RwRasterLockPalette, RwStreamRead, RwRasterUnlockPalette],
// then either nothing (cube) or malloc + RwStreamRead +
// wrapped_glCompressedTexImage2D + free + RwStreamSkip,
// finally RwTextureCreate/SetName/SetMaskName.
RwBool _rwOpenGLNativeTextureReadXBOX(void* streamIn,
                                      void* textureIn) {
    RwStream* stream = static_cast<RwStream*>(streamIn); // :328
    _rwXbNativeTexture nativeTexture;                    // :332
    _rwXbNativeRaster nativeRaster;                      // :333
    nativeTexture.id = 5;                                // :342
    if (RwStreamRead(stream, &nativeTexture.filterAndAddress,
                     0x44) != 0x44) // :345
        return 0;
    if (RwStreamRead(stream, &nativeRaster,
                     sizeof(nativeRaster)) !=
        sizeof(nativeRaster)) // :394
        return 0;
    // :402-406 dxtFormat remap.
    if (nativeRaster.dxtFormat == 0xC)
        nativeRaster.dxtFormat = 1;
    else if (nativeRaster.dxtFormat == 0xF)
        nativeRaster.dxtFormat =
            nativeRaster.format == 0x8500 ? 5 : 3;
    else if (nativeRaster.dxtFormat >= 2)
        nativeRaster.dxtFormat = 5;
    RwRaster* raster; // :330
    int32 flags = nativeRaster.format | nativeRaster.type;
    if (nativeRaster.cube) { // :411 full uint16
        raster = RwRasterCreate(nativeRaster.width,
                                nativeRaster.height,
                                nativeRaster.depth,
                                flags | 0x80); // :414-417
        // :490 cFlags bit 7 cleared, no null check.
        reinterpret_cast<uint8*>(raster)[0x2D] &= 0x7F;
    } else {
        raster = RwRasterCreate(nativeRaster.width,
                                nativeRaster.height,
                                nativeRaster.depth,
                                flags); // :495
        if (!raster)                    // :499
            return 0;
    }
    _rwGlRasterExt* rasExt = // :331, :506
        reinterpret_cast<_rwGlRasterExt*>(
            reinterpret_cast<uint8*>(raster) +
            RasterExtOffset);
    rasExt->dxtFormat = nativeRaster.dxtFormat; // :509
    rasExt->alpha = uint8(nativeRaster.alpha);  // :512
    rasExt->cube = uint8(nativeRaster.cube);    // :514
    // :517-553 palette, bit 0x4000 (128) wins over 0x2000
    // (1024). Short read: return 0, palette left locked.
    if (nativeRaster.format & 0x4000) {
        uint8* palette = RwRasterLockPalette(raster, 1);
        if (RwStreamRead(stream, palette, 128) != 128)
            return 0;
        RwRasterUnlockPalette(raster);
    } else if (nativeRaster.format & 0x2000) {
        uint8* palette = RwRasterLockPalette(raster, 1);
        if (RwStreamRead(stream, palette, 1024) != 1024)
            return 0;
        RwRasterUnlockPalette(raster);
    }
    if (!rasExt->cube) { // :555
        uint32 mipSize = GetMipSize( // :562, inlined there
            raster, nativeRaster.format,
            nativeRaster.dxtFormat, uint32(raster->width),
            uint32(raster->height));
        uint8* topMip = // :563
            static_cast<uint8*>(std::malloc(mipSize));
        if (RwStreamRead(stream, topMip, mipSize) !=
            mipSize) // :565, topMip + raster leaked
            return 0;
        uint32 curWidth = uint32(raster->width);   // :575
        uint32 curHeight = uint32(raster->height); // :576
        uint32 curMip = 0;                         // :577
        for (;;) {
            // :580-588 compressedFormat from rasExt
            // dxtFormat; alpha is the full uint16.
            uint32 compressedFormat;
            switch (rasExt->dxtFormat) {
            case 1:
                compressedFormat =
                    nativeRaster.alpha ? 0x83F1 : 0x83F0;
                break;
            case 3:
                compressedFormat = 0x83F2;
                break;
            case 5:
                compressedFormat = 0x83F3;
                break;
            default:
                compressedFormat = 0x83F1;
                break;
            }
            if (curMip == 0) { // :606 top mip only
                // :607 imageSize without the dxtFormat==0
                // stride branch (quirk).
                uint32 w = curWidth > 4 ? curWidth : 4;
                uint32 h = curHeight > 4 ? curHeight : 4;
                uint32 imageSize =
                    (w * h) >>
                    (rasExt->dxtFormat == 1 ? 1 : 0);
                wrapped_glCompressedTexImage2D(
                    rasExt->tex, 0, compressedFormat,
                    int32(curWidth), int32(curHeight),
                    int32(imageSize), topMip, false);
            }
            if (curWidth == 1 && curHeight == 1) // :626
                break;
            // :627-628 halve, clamped at 1; walk only.
            curHeight = curHeight > 2 ? curHeight >> 1 : 1;
            curWidth = curWidth > 2 ? curWidth >> 1 : 1;
            --curMip;
        }
        std::free(topMip); // :633
        RwStreamSkip(stream,
                     nativeRaster.size - mipSize); // :635
    }
    RwTexture* texture = RwTextureCreate(raster); // :638
    if (!texture) {                               // :641
        RwRasterDestroy(raster);
        return 0;
    }
    // :645-647 low half from stream, high half kept.
    texture->filterAddressing =
        (texture->filterAddressing & 0xFFFF0000) |
        (uint32(nativeTexture.filterAndAddress) & 0xFFFF);
    RwTextureSetName(texture, nativeTexture.name);     // :648
    RwTextureSetMaskName(texture, nativeTexture.mask); // :649
    *static_cast<RwTexture**>(textureIn) = texture;    // :650
    return 1;
}
