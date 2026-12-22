#include "TexCreate.h"

#include <cstdlib>
#include <cstring>

// TexCreate, reversed from libGTASA.so arm64 (locked SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11).
// Original: RWMBR/SDK/driver/mbr/texcreate.cpp. Status:
// reversed, NOT verified on device. Labels: TERAMATI =
// DWARF/disassembly of the locked build; INFERENSI /
// BELUM TERBUKTI where marked.
//
// Externals (TERAMATI via PLT relocations): malloc/free/
// memcpy (libc), RwStreamRead 0x28091C, RwRasterCreate
// 0x272E34, RwRasterDestroy 0x272B24, RwRasterLock 0x272F18,
// RwRasterUnlock 0x272954, RQTexture::Create 0x265438,
// RQTexture::GetTextureSize 0x2693CC, RwTextureCreate
// 0x273F74, RwTextureSetName 0x274000, RwTextureSetMaskName
// 0x274090, global RasterExtOffset 0x890108. RQTexture
// vtable slots used: +0x18 SetWrap, +0x20 SetMipMode,
// +0x28 UploadMip (TERAMATI; names from RQTexture.h).

namespace {

// RwRaster fields past Sprite2d.h's pad (TERAMATI offsets).
uint8& RasterCFormat(RwRaster* raster) {
    return *reinterpret_cast<uint8*>(
        reinterpret_cast<uint8*>(raster) + 0x2E);
}
uint16 RasterPrivateFlags(RwRaster* raster) {
    return *reinterpret_cast<uint16*>(
        reinterpret_cast<uint8*>(raster) + 0x40);
}
_rwGlRasterExt* RasExt(RwRaster* raster) {
    return reinterpret_cast<_rwGlRasterExt*>(
        reinterpret_cast<uint8*>(raster) + RasterExtOffset);
}

// Halving used by the mip generators: 0 and 1 both stay 1.
uint32 HalfClamp1(uint32 v) {
    const uint32 half = v >> 1;
    return half ? half : 1;
}
// Halving used by the upload loops: only values above 2
// actually halve (3 -> 1, 2 -> 1, 4 -> 2).
uint32 HalfUpload(uint32 v) { return v > 2 ? (v >> 1) : 1; }

} // namespace

uint32 GetNumLevels(uint32 width, uint32 height) {
    uint32 numLevels = 1;
    if (width == 1 && height == 1)
        return numLevels;
    uint32 curWidth = width;
    uint32 curHeight = height;
    do {
        curWidth = HalfClamp1(curWidth);
        curHeight = HalfClamp1(curHeight);
        ++numLevels;
    } while (curWidth != 1 || curHeight != 1);
    return numLevels;
}

uint32 GetNumPixels(uint32 width, uint32 height) {
    uint32 curWidth = width;
    uint32 curHeight = height;
    uint32 numPixels = curWidth * curHeight;
    if (curWidth == 1 && curHeight == 1)
        return numPixels;
    do {
        curWidth = HalfClamp1(curWidth);
        curHeight = HalfClamp1(curHeight);
        numPixels += curWidth * curHeight;
    } while (curWidth != 1 || curHeight != 1);
    return numPixels;
}

uint8 GetDataHasAlpha(uint8* imageData, uint32 width,
                      uint32 height) {
    const uint32 numPixels = width * height;
    for (uint32 p = 0; p < numPixels; ++p) {
        if (imageData[p * 4 + 3] != 0xFF)
            return 1;
    }
    return 0;
}

uint8* GetDataAsMips(uint8* imageData, uint32 width,
                     uint32 height, bool hasAlpha) {
    const bool hasMips = width != 1 || height != 1;
    uint32 fullSize = width * height * 4;
    if (hasMips) {
        uint32 curWidth = width;
        uint32 curHeight = height;
        do {
            curWidth = HalfClamp1(curWidth);
            curHeight = HalfClamp1(curHeight);
            fullSize += curWidth * curHeight * 4;
        } while (curWidth != 1 || curHeight != 1);
    }

    uint8* ret = static_cast<uint8*>(std::malloc(fullSize));
    std::memcpy(ret, imageData, width * height * 4);
    if (!hasMips)
        return ret;

    uint8* lastImage = ret;
    uint8* curImage = ret + width * height * 4;
    uint32 lastWidth = width;
    uint32 lastHeight = height;
    for (;;) {
        const uint32 curWidth = HalfClamp1(lastWidth);
        const uint32 curHeight = HalfClamp1(lastHeight);
        const bool degenerate = lastWidth == 1 || lastHeight == 1;
        for (uint32 y = 0; y < curHeight; ++y) {
            for (uint32 x = 0; x < curWidth; ++x) {
                uint32 sample[4]; // TL, TR, BL, BR
                if (degenerate) {
                    // Quirk (TERAMATI): every output pixel
                    // samples pixel 0 of the source level.
                    std::memcpy(&sample[0], lastImage, 4);
                    sample[1] = sample[2] = sample[3] = sample[0];
                } else {
                    const uint8* src =
                        lastImage + (y * 2 * lastWidth + x * 2) * 4;
                    std::memcpy(&sample[0], src, 4);
                    std::memcpy(&sample[1], src + 4, 4);
                    std::memcpy(&sample[2], src + lastWidth * 4, 4);
                    std::memcpy(&sample[3], src + lastWidth * 4 + 4, 4);
                }
                if (hasAlpha) {
                    // First nonzero-alpha sample replaces all
                    // zero-alpha samples (branch tree TERAMATI;
                    // donor priority TL > TR > BL > BR).
                    uint32 donor = 0;
                    bool haveDonor = false;
                    for (uint32 s : sample) {
                        if ((s >> 24) != 0) {
                            donor = s;
                            haveDonor = true;
                            break;
                        }
                    }
                    if (haveDonor) {
                        for (uint32& s : sample) {
                            if ((s >> 24) == 0)
                                s = donor;
                        }
                    }
                }
                uint8* dst = curImage + (y * curWidth + x) * 4;
                for (int c = 0; c < 4; ++c) {
                    const uint32 sum =
                        ((sample[0] >> (c * 8)) & 0xFF) +
                        ((sample[1] >> (c * 8)) & 0xFF) +
                        ((sample[2] >> (c * 8)) & 0xFF) +
                        ((sample[3] >> (c * 8)) & 0xFF);
                    dst[c] = static_cast<uint8>((sum + 2) >> 2);
                }
            }
        }
        if (curWidth == 1 && curHeight == 1)
            break;
        lastImage = curImage;
        curImage += curWidth * curHeight * 4;
        lastWidth = curWidth;
        lastHeight = curHeight;
    }
    return ret;
}

NativeTextureInfo CreateTextureData(RwPlatformID /*withType*/,
                                    RwRaster* /*forRaster*/) {
    NativeTextureInfo ret{};
    return ret;
}

RwRaster* ReadTextureDataRaster(uint32 /*id*/, RwStream* stream,
                                RwBool makeCubeMap) {
    NativeTextureInfo info{};
    if (RwStreamRead(stream, &info, 0x14) != 0x14)
        return nullptr;
    info.allPixelData =
        static_cast<uint8*>(std::malloc(info.allPixelSize));
    if (RwStreamRead(stream, info.allPixelData,
                     info.allPixelSize) != info.allPixelSize)
        return nullptr; // buffer leaked (quirk, TERAMATI)

    // alpha ? rwRASTERFORMAT8888 : rwRASTERFORMAT888, plus
    // rwRASTERFORMATMIPMAP | rwRASTERTYPETEXTURE.
    RwRaster* raster = RwRasterCreate(
        info.width, info.height, 0x20,
        info.alpha ? 0x8504 : 0x8604);
    _rwGlRasterExt* rasExt = RasExt(raster);
    rasExt->dxtFormat = static_cast<uint8>(info.format);
    rasExt->cube = 0;
    rasExt->alpha = info.alpha;

    RQTextureFormat destFormat = TF_RGB_565;
    if (rasExt->dxtFormat == 0 && info.alpha == 0)
        destFormat = TF_RGBA_4444;

    uint32 curWidth = static_cast<uint32>(raster->width);
    uint32 curHeight = static_cast<uint32>(raster->height);
    if (!rasExt->tex) {
        rasExt->tex = RQTexture::Create(
            destFormat, curWidth, curHeight, info.numLevels > 1);
        rasExt->tex->SetWrap(WM_Repeat, WM_Repeat);
    }

    uint8* curData = info.allPixelData;
    uint32 curMip = 0;
    for (;;) {
        uint32 mipSize;
        if (rasExt->dxtFormat != 0) {
            const uint32* mipSizes =
                reinterpret_cast<const uint32*>(info.allPixelData);
            if (curMip == 0)
                curData += info.numLevels * 4;
            rasExt->tex->UploadMip(curMip, curData);
            mipSize = mipSizes[curMip];
        } else {
            if (!makeCubeMap)
                rasExt->tex->UploadMip(curMip, curData);
            mipSize = curWidth * curHeight * 2;
        }
        if (curWidth == 1 && curHeight == 1)
            break;
        curWidth = HalfUpload(curWidth);
        curHeight = HalfUpload(curHeight);
        ++curMip;
        curData += mipSize;
        if (info.numLevels == 1)
            break;
    }

    if (makeCubeMap)
        std::free(info.allPixelData);
    else
        rasExt->tex->SetMipMode(MM_LinearLinear);
    return raster;
}

bool d3dhasAlpha(uint32 d3dformat, uint8 flags) {
    if (d3dformat - 0x15 < 3) // D3DFMT 21..23
        return true;
    if (d3dformat == 0x33545844 || // 'DXT3'
        d3dformat == 0x35545844)   // 'DXT5'
        return true;
    return (flags & 1) != 0;
}

RQTextureFormat d3dToRQ(uint32 d3dformat, uint8 flags) {
    if (d3dformat == 0x33545844) // 'DXT3'
        return TF_DXT3;
    if (d3dformat == 0x35545844) // 'DXT5'
        return TF_DXT5;
    if (d3dformat == 0x31545844) // 'DXT1'
        return static_cast<RQTextureFormat>(TF_DXT1 + (flags & 1));
    return TF_RGBA_8888;
}

RwBool d3dShouldSwap(uint32 d3dformat) {
    return d3dformat - 0x15 < 2 ? 1 : 0; // D3DFMT 21/22
}

RwBool _rwOpenGLNativeTextureReadD3D9(void* streamIn,
                                      void* textureIn) {
    RwStream* stream = static_cast<RwStream*>(streamIn);

    _rwD3D9NativeTexture nativeTexture{};
    nativeTexture.id = rwID_PCD3D9;
    if (RwStreamRead(stream, &nativeTexture.filterAndAddress,
                     0x44) != 0x44)
        return 0;
    if (nativeTexture.id != rwID_PCD3D9) // preset above (quirk)
        return 0;

    _rwD3D9NativeRaster nativeRaster{};
    if (RwStreamRead(stream, &nativeRaster, 0x10) != 0x10)
        return 0;

    const bool hasAlpha =
        d3dhasAlpha(nativeRaster.d3dFormat, nativeRaster.flags);
    // (numMipLevels > 1 ? MIPMAP : 0) | TEXTURE, plus
    // hasAlpha ? rwRASTERFORMAT8888 (0x500) :
    // rwRASTERFORMAT888 (0x600), sama seperti
    // ReadTextureDataRaster. Batch64 brw3_native
    // TERAMATI: d3dFormat=0/flags=0 (tanpa alpha) orig
    // RwRasterCreate f=1540 (0x604), rev lama 1284
    // (0x504) karena mapping ini terbalik.
    RwRaster* raster = RwRasterCreate(
        nativeRaster.width, nativeRaster.height, 0x20,
        (nativeRaster.numMipLevels > 1 ? 0x8004 : 0x4) |
            (hasAlpha ? 0x500 : 0x600));
    if (!raster)
        return 0;

    // Mipmapped rasters (cFormat bit 7) keep the stored level
    // count; anything else is treated as single-level.
    uint32 levels =
        static_cast<int8>(RasterCFormat(raster)) < 0
            ? nativeRaster.numMipLevels
            : 1;

    if (nativeRaster.flags & 2) {
        // Locked-raster (cube) path. Validation failures
        // destroy the raster.
        if (nativeRaster.format !=
                (static_cast<uint32>(RasterCFormat(raster)) << 8) ||
            raster->width != nativeRaster.width ||
            raster->height != nativeRaster.height) {
            RwRasterDestroy(raster);
            return 0;
        }
        const uint8 savedBit4 = RasterCFormat(raster) & 0x10;
        RasterCFormat(raster) &= ~0x10;
        _rwGlRasterExt* rasExt = RasExt(raster);
        const uint32 numFaces = rasExt->cube != 0 ? 7 : 1;
        for (uint32 face = 0; face < numFaces; ++face) {
            for (uint32 mip = 0; mip < nativeRaster.numMipLevels;
                 ++mip) {
                uint8* pixels = RwRasterLock(
                    raster, static_cast<uint8>(mip), 1);
                uint32 size = 0;
                if (RwStreamRead(stream, &size, 4) != 4) {
                    RwRasterUnlock(raster);
                    RwRasterDestroy(raster);
                    return 0;
                }
                const uint32 read =
                    RwStreamRead(stream, pixels, size);
                RwRasterUnlock(raster);
                if (read != size) {
                    RwRasterDestroy(raster);
                    return 0;
                }
            }
        }
        RasterCFormat(raster) |= savedBit4;
    } else {
        _rwGlRasterExt* rasExt = RasExt(raster);
        rasExt->dxtFormat =
            static_cast<uint8>(nativeRaster.d3dFormat);
        rasExt->alpha = hasAlpha ? 1 : 0;
        rasExt->cube = 0;

        const RQTextureFormat destFormat =
            d3dToRQ(nativeRaster.d3dFormat, nativeRaster.flags);
        uint32 curWidth = static_cast<uint32>(raster->width);
        uint32 curHeight = static_cast<uint32>(raster->height);
        const uint32 maxSize = RQTexture::GetTextureSize(
            curWidth, curHeight, destFormat);
        uint8* curData =
            static_cast<uint8*>(std::malloc(maxSize));
        if (!rasExt->tex) {
            rasExt->tex = RQTexture::Create(destFormat, curWidth,
                                            curHeight, levels > 1);
            rasExt->tex->SetWrap(WM_Repeat, WM_Repeat);
        }

        uint32 curMip = 0;
        for (;;) {
            uint32 size = 0;
            if (RwStreamRead(stream, &size, 4) != 4 ||
                (size != 0 &&
                 RwStreamRead(stream, curData, size) != size)) {
                RwRasterUnlock(raster); // never locked (quirk)
                RwRasterDestroy(raster);
                return 0; // curData leaked (quirk)
            }
            if (size != 0 && d3dShouldSwap(nativeRaster.d3dFormat)) {
                uint32* colorData =
                    reinterpret_cast<uint32*>(curData);
                for (uint32 i = 0; i < size / 4; ++i) {
                    const uint32 p = colorData[i];
                    colorData[i] = (p & 0xFF00FF00) |
                                   ((p >> 16) & 0xFF) |
                                   ((p << 16) & 0xFF0000);
                }
            }
            if (size != 0 && curMip == 0 &&
                (RasterPrivateFlags(raster) & 0x100) != 0 &&
                size == curWidth * curHeight * 4) {
                raster->cpPixels =
                    static_cast<uint8*>(std::malloc(size));
                std::memcpy(raster->cpPixels, curData, size);
            }
            rasExt->tex->UploadMip(curMip, curData);
            if (curWidth == 1 && curHeight == 1)
                break;
            curWidth = HalfUpload(curWidth);
            curHeight = HalfUpload(curHeight);
            ++curMip;
            if (levels == 1)
                break;
        }
        rasExt->tex->SetMipMode(levels == 1 ? MM_None
                                            : MM_LinearLinear);
        std::free(curData);
    }

    RwTexture* texture = RwTextureCreate(raster);
    if (!texture) {
        RwRasterDestroy(raster);
        return 0;
    }
    texture->filterAddressing =
        (texture->filterAddressing & 0xFFFF0000) |
        (static_cast<uint32>(nativeTexture.filterAndAddress) &
         0xFFFF);
    RwTextureSetName(texture, nativeTexture.name);
    RwTextureSetMaskName(texture, nativeTexture.mask);
    *static_cast<RwTexture**>(textureIn) = texture;
    return 1;
}
