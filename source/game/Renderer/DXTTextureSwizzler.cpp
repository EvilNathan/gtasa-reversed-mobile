#include "DXTTextureSwizzler.h"

#include <cstdlib>
#include <cstring>

// DXTTextureSwizzler, reversed from libGTASA.so arm64
// (locked SHA-256 12527bfd...). Status: reversed, NOT
// verified on device. GL constants are the immediates in
// the disassembly (TERAMATI); their GL names are the
// standard enum meanings (INFERENSI).

extern "C" {
void glCompressedTexImage2D(uint32 target, int32 level,
                            uint32 internalformat,
                            int32 width, int32 height,
                            int32 border, int32 imageSize,
                            const void* data);
void glTexImage2D(uint32 target, int32 level,
                  int32 internalformat, int32 width,
                  int32 height, int32 border, uint32 format,
                  uint32 type, const void* pixels);
}

namespace {
constexpr uint32 kGLCompressedRGBS3TCDXT1 = 0x83F0;
constexpr uint32 kGLCompressedRGBAS3TCDXT1 = 0x83F1;
constexpr uint32 kGLCompressedRGBAS3TCDXT3 = 0x83F2;
constexpr uint32 kGLCompressedRGBAS3TCDXT5 = 0x83F3;
constexpr uint32 kGLUnsignedByte = 0x1401;
constexpr uint32 kGLUnsignedShort4444 = 0x8033;
constexpr uint32 kGLUnsignedShort5551 = 0x8034;
constexpr uint32 kGLUnsignedShort565Rev = 0x8363;
constexpr uint32 kGLRGB = 0x1907;
constexpr uint32 kGLRGBA = 0x1908;
constexpr uint32 kGLATC = 0x8C92; // ATC_RGB_AMD
constexpr uint32 kGLATCExplicitAlpha = 0x8C93;
constexpr uint32 kGLATCInterpAlpha = 0x87EE;

// Index remap table at 0x70C098 (TERAMATI): DXT palette
// order 0,1,2,3 becomes ATC/PVR order 0,3,1,2.
constexpr uint32 kRemap[4] = {0, 3, 1, 2};

uint8 RemapIndices(uint8 byte) {
    return uint8(kRemap[byte & 3] |
                 (kRemap[(byte >> 2) & 3] << 2) |
                 (kRemap[(byte >> 4) & 3] << 4) |
                 (kRemap[(byte >> 6) & 3] << 6));
}

// RGB565 -> 5551-style endpoint (no alpha bit): green
// drops its low bit. TERAMATI in InlineSwizzleATC and
// DXTCtoPVRC (the latter ORs 0x8000 in afterwards, and
// additionally drops blue bit 0 of color1: quirk).
uint16 Endpoint555(uint16 c) {
    return uint16(((c >> 1) & 0x7FE0) | (c & 0x1F));
}

void ResolveNativeFormat() {
    if (NativeFormat == STF_UNKNOWN)
        NativeFormat = RQCaps[3]   ? STF_DXT
                       : RQCaps[4] ? STF_ATC
                                   : STF_UNC;
}

uint32 Expand565(uint16 c) { // -> R | G<<8 | B<<16
    uint32 r = (c >> 11) & 0x1F;
    uint32 g = (c >> 5) & 0x3F;
    uint32 b = c & 0x1F;
    r = (r << 3) | (r >> 2);
    g = (g << 2) | (g >> 4);
    b = (b << 3) | (b >> 2);
    return r | (g << 8) | (b << 16);
}

uint32 InterpChannel(uint32 a, uint32 b, uint32 wa,
                     uint32 wb) {
    return (wa * a + wb * b) / (wa + wb);
}

uint32 InterpRGB(uint32 p0, uint32 p1, uint32 w0, uint32 w1) {
    uint32 r = InterpChannel(p0 & 0xFF, p1 & 0xFF, w0, w1);
    uint32 g =
        InterpChannel((p0 >> 8) & 0xFF, (p1 >> 8) & 0xFF, w0, w1);
    uint32 b = InterpChannel((p0 >> 16) & 0xFF,
                             (p1 >> 16) & 0xFF, w0, w1);
    return r | (g << 8) | (b << 16);
}

// DXT5 alpha table, full 0..255 values (TERAMATI).
void AlphaTable(const uint8* src, uint32 table[8]) {
    uint32 a0 = src[0];
    uint32 a1 = src[1];
    table[0] = a0;
    table[1] = a1;
    if (a0 > a1) {
        for (uint32 i = 2; i < 8; i++)
            table[i] = ((8 - i) * a0 + (i - 1) * a1) / 7;
    } else {
        for (uint32 i = 2; i < 6; i++)
            table[i] = ((6 - i) * a0 + (i - 1) * a1) / 5;
        table[6] = 0;
        table[7] = 255;
    }
}

uint32 AlphaIndex(const uint8* src, uint32 pixel) {
    // 3-bit indices packed little-endian in src[2..7].
    uint32 bit = pixel * 3;
    uint32 byte = 2 + bit / 8;
    uint32 shift = bit % 8;
    uint32 v = src[byte] >> shift;
    if (shift > 5)
        v |= uint32(src[byte + 1]) << (8 - shift);
    return v & 7;
}

template <typename T>
void WriteDXT3Alpha(const uint8* src, T* dst, uint32 stride);
template <>
void WriteDXT3Alpha<uint16>(const uint8* src, uint16* dst,
                            uint32 stride) {
    for (uint32 p = 0; p < 16; p++)
        dst[(p / 4) * stride + p % 4] =
            uint16((src[p / 2] >> (4 * (p & 1))) & 0xF);
}
template <>
void WriteDXT3Alpha<uint32>(const uint8* src, uint32* dst,
                            uint32 stride) {
    for (uint32 p = 0; p < 16; p++)
        dst[(p / 4) * stride + p % 4] =
            ((src[p / 2] >> (4 * (p & 1))) & 0xF) * 0x11000000u;
}

template <typename T>
void WriteDXT5Alpha(const uint8* src, T* dst, uint32 stride);
template <>
void WriteDXT5Alpha<uint16>(const uint8* src, uint16* dst,
                            uint32 stride) {
    uint32 table[8];
    AlphaTable(src, table);
    for (uint32 p = 0; p < 16; p++)
        dst[(p / 4) * stride + p % 4] =
            uint16(table[AlphaIndex(src, p)] >> 4);
}
template <>
void WriteDXT5Alpha<uint32>(const uint8* src, uint32* dst,
                            uint32 stride) {
    uint32 table[8];
    AlphaTable(src, table);
    for (uint32 p = 0; p < 16; p++)
        dst[(p / 4) * stride + p % 4] =
            table[AlphaIndex(src, p)] << 24;
}

// Shared body of CreateUncompressedTexture16/32. The
// original duplicates it; behaviour (incl. the leak on
// unknown format and uint32 size wraparound) is kept.
template <typename T>
uint8* CreateUncompressed(uint32 format, uint32 width,
                          uint32 height, const void* data,
                          uint32& newFormat) {
    if (sizeof(T) == 2)
        newFormat = kGLUnsignedShort565Rev;
    else
        newFormat = kGLUnsignedByte;
    uint8* out = static_cast<uint8*>(
        std::malloc(width * height * uint32(sizeof(T))));
    const bool padded = ((width | height) & 3) != 0;
    const uint32 stride = padded ? (width > 4 ? width : 4) : width;
    uint8* temp = nullptr;
    uint8* decodeDst = out;
    if (padded) {
        uint32 paddedHeight = height > 4 ? height : 4;
        temp = static_cast<uint8*>(std::malloc(
            stride * paddedHeight * uint32(sizeof(T))));
        decodeDst = temp;
    }
    if (format < kGLCompressedRGBS3TCDXT1 ||
        format > kGLCompressedRGBAS3TCDXT5)
        return nullptr; // quirk: out/temp leak
    if (sizeof(T) == 2) {
        if (format == kGLCompressedRGBAS3TCDXT1)
            newFormat = kGLUnsignedShort5551;
        else if (format >= kGLCompressedRGBAS3TCDXT3)
            newFormat = kGLUnsignedShort4444;
    }
    const uint32 blocksX = (width + 3) / 4;
    const uint32 blocks = blocksX * ((height + 3) / 4);
    const uint8* src = static_cast<const uint8*>(data);
    T* dst = reinterpret_cast<T*>(decodeDst);
    const uint32 blockSize =
        format <= kGLCompressedRGBAS3TCDXT1 ? 8 : 16;
    for (uint32 i = 0; i < blocks; i++) {
        if (format <= kGLCompressedRGBAS3TCDXT1) {
            if (sizeof(T) == 2)
                dxtSwizzler_DecodeDXTColorBlock(
                    src, reinterpret_cast<uint16*>(dst), stride,
                    true, newFormat);
            else
                dxtSwizzler_DecodeDXTColorBlock8888(
                    src, reinterpret_cast<uint32*>(dst), stride,
                    true, format == kGLCompressedRGBAS3TCDXT1);
        } else {
            if (format == kGLCompressedRGBAS3TCDXT3)
                WriteDXT3Alpha<T>(src, dst, stride);
            else
                WriteDXT5Alpha<T>(src, dst, stride);
            if (sizeof(T) == 2) {
                dxtSwizzler_DecodeDXTColorBlock(
                    src + 8, reinterpret_cast<uint16*>(dst),
                    stride, false, newFormat);
            } else {
                // Inlined in the original (no call to
                // DecodeDXTColorBlock8888): always the
                // /3 palette, ORed over the alpha.
                uint16 c0 = uint16(src[8] | (src[9] << 8));
                uint16 c1 = uint16(src[10] | (src[11] << 8));
                uint32 palette[4];
                palette[0] = Expand565(c0);
                palette[1] = Expand565(c1);
                palette[2] = InterpRGB(palette[0], palette[1], 2, 1);
                palette[3] = InterpRGB(palette[0], palette[1], 1, 2);
                OrBlockToPixels<uint32>(
                    src + 8, reinterpret_cast<uint32*>(dst),
                    stride, palette);
            }
        }
        src += blockSize;
        dst += 4;
        if ((i + 1) % blocksX == 0)
            dst += 3 * stride;
    }
    if (padded) {
        for (uint32 y = 0; y < height; y++)
            std::memcpy(out + y * width * sizeof(T),
                        temp + y * stride * sizeof(T),
                        width * sizeof(T));
        std::free(temp);
    }
    return out;
}
} // namespace

SwizzledTextureFormat NativeFormat = STF_UNKNOWN;

void dxtSwizzler_InlineSwizzleATC(uint32 format, uint32 width,
                                  uint32 height,
                                  const void* data,
                                  uint32& newFormat) {
    uint32 blockSize;
    if (format == kGLCompressedRGBS3TCDXT1 ||
        format == kGLCompressedRGBAS3TCDXT1) {
        newFormat = kGLATC;
        blockSize = 8;
    } else if (format == kGLCompressedRGBAS3TCDXT3) {
        newFormat = kGLATCExplicitAlpha;
        blockSize = 16;
    } else if (format == kGLCompressedRGBAS3TCDXT5) {
        newFormat = kGLATCInterpAlpha;
        blockSize = 16;
    } else {
        return;
    }
    int32 blockWidth = int32(width / 4);
    if (blockWidth == 0)
        blockWidth = 1;
    int32 blockHeight = int32(height / 4);
    if (blockHeight == 0)
        blockHeight = 1;
    int32 s = blockWidth * blockHeight;
    if (s < 1)
        return;
    // In-place through the const pointer (quirk).
    uint8* blocks = const_cast<uint8*>(
        static_cast<const uint8*>(data));
    for (int32 i = 0; i < s; i++) {
        colorblock* block = reinterpret_cast<colorblock*>(
            blocks + i * blockSize + (blockSize - 8));
        block->color0 = Endpoint555(block->color0);
        block->d_c_b_a = RemapIndices(block->d_c_b_a);
        block->h_g_f_e = RemapIndices(block->h_g_f_e);
        block->l_k_j_i = RemapIndices(block->l_k_j_i);
        block->p_o_n_m = RemapIndices(block->p_o_n_m);
    }
}

void dxtSwizzler_SwizzlePVR(uint32 width, uint32 height,
                            const void* data) {
    const int32 blockWidth = width / 4 ? int32(width / 4) : 1;
    const int32 blockHeight = height / 4 ? int32(height / 4) : 1;
    int32 s = blockWidth * blockHeight;
    colorblock* scratch = static_cast<colorblock*>(
        std::malloc(uint32(s) * sizeof(colorblock)));
    std::memcpy(scratch, data, uint32(s) * sizeof(colorblock));
    // In-place through the const pointer (quirk).
    pvrblock* dest = const_cast<pvrblock*>(
        static_cast<const pvrblock*>(data));
    for (int32 i = 0; i < s; i++) {
        int32 x = i % blockWidth;
        int32 y = i / blockWidth;
        // Morton interleave, 12 bits per axis (TERAMATI).
        uint32 morton = 0;
        for (uint32 k = 0; k < 12; k++) {
            morton |= uint32((x >> k) & 1) << (2 * k);
            morton |= uint32((y >> k) & 1) << (2 * k + 1);
        }
        dxtSwizzler_DXTCtoPVRC(&scratch[i], &dest[morton]);
    }
    std::free(scratch);
}

uint8* dxtSwizzler_CreateUncompressedTexture16(
    uint32 format, uint32 width, uint32 height,
    const void* data, uint32& newFormat) {
    return CreateUncompressed<uint16>(format, width, height,
                                      data, newFormat);
}

uint8* dxtSwizzler_CreateUncompressedTexture32(
    uint32 format, uint32 width, uint32 height,
    const void* data, uint32& newFormat) {
    return CreateUncompressed<uint32>(format, width, height,
                                      data, newFormat);
}

void wrapped_glCompressedTexImage2D(RQTexture*& target,
                                    int32 level,
                                    uint32 internalformat,
                                    int32 width, int32 height,
                                    int32 imageSize,
                                    const void* data,
                                    bool hasMips) {
    (void)imageSize; // ignored (TERAMATI)
    ResolveNativeFormat();
    if (!target) {
        RQTextureFormat format = TF_RGB_565;
        switch (NativeFormat) {
        case STF_DXT:
            if ((internalformat >> 2) == 0x20FC)
                format = RQTextureFormat(internalformat - 0x83E9);
            break;
        case STF_ATC: {
            // Table at 0x70C0A8 (TERAMATI).
            static const RQTextureFormat table[4] = {
                TF_ATC_NoAlpha, TF_ATC_NoAlpha,
                TF_ATC_ExplicitAlpha, TF_ATC_InterpAlpha};
            uint32 index = internalformat - kGLCompressedRGBS3TCDXT1;
            if (index < 4)
                format = table[index];
            break;
        }
        case STF_PVR:
            if (internalformat == kGLCompressedRGBS3TCDXT1 &&
                width == height) {
                format = TF_PVR_4BPP_RGB;
                break;
            }
            [[fallthrough]];
        case STF_UNC:
            if (internalformat == kGLCompressedRGBAS3TCDXT3 ||
                internalformat == kGLCompressedRGBAS3TCDXT5)
                format = TF_RGBA_4444;
            break;
        default:
            break;
        }
        target = RQTexture::Create(format, uint32(width),
                                   uint32(height), hasMips);
        target->SetWrap(WM_Repeat, WM_Repeat);
    }
    uint32 newFormat;
    switch (NativeFormat) {
    case STF_DXT:
        target->UploadMip(uint32(level), data);
        break;
    case STF_ATC:
        dxtSwizzler_InlineSwizzleATC(internalformat,
                                     uint32(width),
                                     uint32(height), data,
                                     newFormat);
        target->UploadMip(uint32(level), data);
        break;
    case STF_PVR:
        if (internalformat == kGLCompressedRGBS3TCDXT1 &&
            width == height) {
            dxtSwizzler_SwizzlePVR(uint32(width), uint32(width),
                                   data);
            target->UploadMip(uint32(level), data);
            break;
        }
        [[fallthrough]];
    case STF_UNC: {
        uint8* buf = dxtSwizzler_CreateUncompressedTexture16(
            internalformat, uint32(width), uint32(height), data,
            newFormat);
        if (buf) {
            target->UploadMip(uint32(level), buf);
            std::free(buf);
        } else {
            target->UploadMip(uint32(level), data);
        }
        break;
    }
    default:
        break;
    }
}

void wrapped_glCompressedTexImage2D(uint32 target, int32 level,
                                    uint32 internalformat,
                                    int32 width, int32 height,
                                    int32 imageSize,
                                    const void* data) {
    ResolveNativeFormat();
    uint32 newFormat;
    switch (NativeFormat) {
    case STF_DXT:
        glCompressedTexImage2D(target, level, internalformat,
                               width, height, 0, imageSize,
                               data);
        break;
    case STF_ATC:
        dxtSwizzler_InlineSwizzleATC(internalformat,
                                     uint32(width),
                                     uint32(height), data,
                                     newFormat);
        glCompressedTexImage2D(target, level, newFormat, width,
                               height, 0, imageSize, data);
        break;
    case STF_PVR: // quirk: same path as STF_UNC
    case STF_UNC: {
        uint8* buf = dxtSwizzler_CreateUncompressedTexture16(
            internalformat, uint32(width), uint32(height), data,
            newFormat);
        if (!buf) {
            glCompressedTexImage2D(target, level, internalformat,
                                   width, height, 0, imageSize,
                                   data);
            break;
        }
        if (newFormat == kGLUnsignedShort565Rev)
            glTexImage2D(target, level, int32(kGLRGB), width,
                         height, 0, kGLRGB,
                         kGLUnsignedShort565Rev, buf);
        else
            glTexImage2D(target, level, int32(kGLRGBA), width,
                         height, 0, kGLRGBA, newFormat, buf);
        std::free(buf);
        break;
    }
    default:
        break;
    }
}

uint8* ConvertDXTToRaw8888(const void* data,
                           RQTextureFormat format,
                           uint32 width, uint32 height) {
    uint32 glFormat = uint32(format - TF_DXT1) < 3
                          ? uint32(format) + 0x83E9
                          : kGLCompressedRGBAS3TCDXT5;
    uint32 newFormat;
    return dxtSwizzler_CreateUncompressedTexture32(
        glFormat, width, height, data, newFormat);
}

uint8* ConvertDXTToRaw16(const void* data,
                         RQTextureFormat format, uint32 width,
                         uint32 height) {
    uint32 glFormat = uint32(format - TF_DXT1) < 4
                          ? uint32(format) + 0x83E9
                          : 0;
    uint32 newFormat;
    return dxtSwizzler_CreateUncompressedTexture16(
        glFormat, width, height, data, newFormat);
}

__attribute__((weak)) void
dxtSwizzler_DXTCtoPVRC(colorblock* src, pvrblock* dst) {
    dst->color0 = uint16(Endpoint555(src->color0) | 0x8000);
    // Quirk: color1 also drops blue bit 0.
    dst->color1 = uint16((((src->color1 >> 1) & 0x7FE0) |
                          (src->color1 & 0x1E)) |
                         0x8000);
    dst->d_c_b_a = RemapIndices(src->d_c_b_a);
    dst->h_g_f_e = RemapIndices(src->h_g_f_e);
    dst->l_k_j_i = RemapIndices(src->l_k_j_i);
    dst->p_o_n_m = RemapIndices(src->p_o_n_m);
}

__attribute__((weak)) void dxtSwizzler_DecodeDXTColorBlock(
    const uint8* src, uint16* dst, uint32 stride,
    bool allowAlpha, uint32 type) {
    uint16 c0 = uint16(src[0] | (src[1] << 8));
    uint16 c1 = uint16(src[2] | (src[3] << 8));
    uint16 palette[4] = {c0, c1, 0, 0};
    auto channel = [](uint16 c, uint32 shift, uint32 mask) {
        return uint32(c >> shift) & mask;
    };
    auto pack = [](uint32 r, uint32 g, uint32 b) {
        return uint16((r << 11) | (g << 5) | b);
    };
    if (allowAlpha && c1 > c0) {
        palette[2] = pack(
            (channel(c0, 11, 0x1F) + channel(c1, 11, 0x1F)) / 2,
            (channel(c0, 5, 0x3F) + channel(c1, 5, 0x3F)) / 2,
            (channel(c0, 0, 0x1F) + channel(c1, 0, 0x1F)) / 2);
        palette[3] = 0;
    } else {
        for (uint32 i = 2; i < 4; i++) {
            uint32 w0 = i == 2 ? 2 : 1;
            uint32 w1 = i == 2 ? 1 : 2;
            palette[i] = pack(
                InterpChannel(channel(c0, 11, 0x1F),
                              channel(c1, 11, 0x1F), w0, w1),
                InterpChannel(channel(c0, 5, 0x3F),
                              channel(c1, 5, 0x3F), w0, w1),
                InterpChannel(channel(c0, 0, 0x1F),
                              channel(c1, 0, 0x1F), w0, w1));
        }
    }
    if (type == kGLUnsignedShort5551) {
        if (palette[3] == 0) {
            for (uint32 i = 0; i < 3; i++)
                palette[i] = uint16((palette[i] & 0xFFC0) |
                                    ((palette[i] & 0x1F) << 1) |
                                    1);
            palette[3] = uint16(palette[2] & ~1u);
        }
        // else quirk: raw 565 palette assigned unchanged.
        AssignBlockToPixels<uint16>(src, dst, stride, palette);
    } else if (type == kGLUnsignedShort4444) {
        for (uint32 i = 0; i < 4; i++) {
            uint16 c = palette[i];
            palette[i] = uint16((c & 0xF000) |
                                (((c >> 7) & 0xF) << 8) |
                                (((c >> 1) & 0xF) << 4));
        }
        OrBlockToPixels<uint16>(src, dst, stride, palette);
    } else {
        AssignBlockToPixels<uint16>(src, dst, stride, palette);
    }
}

__attribute__((weak)) void
dxtSwizzler_DecodeDXTColorBlock8888(const uint8* src,
                                    uint32* dst, uint32 stride,
                                    bool assign,
                                    bool dxt1Alpha) {
    uint16 c0 = uint16(src[0] | (src[1] << 8));
    uint16 c1 = uint16(src[2] | (src[3] << 8));
    uint32 palette[4];
    palette[0] = Expand565(c0);
    palette[1] = Expand565(c1);
    if (assign && c0 < c1) {
        palette[2] = InterpRGB(palette[0], palette[1], 1, 1);
        palette[3] = 0;
    } else {
        palette[2] = InterpRGB(palette[0], palette[1], 2, 1);
        palette[3] = InterpRGB(palette[0], palette[1], 1, 2);
    }
    if (!assign) {
        OrBlockToPixels<uint32>(src, dst, stride, palette);
        return;
    }
    if (palette[3] != 0)
        palette[3] |= 0xFF000000u;
    else
        palette[3] =
            dxt1Alpha ? palette[2] : palette[2] | 0xFF000000u;
    palette[0] |= 0xFF000000u;
    palette[1] |= 0xFF000000u;
    palette[2] |= 0xFF000000u;
    AssignBlockToPixels<uint32>(src, dst, stride, palette);
}

template <typename T>
void OrBlockToPixels(const uint8* src, T* dst, uint32 stride,
                     T* palette) {
    for (uint32 y = 0; y < 4; y++)
        for (uint32 x = 0; x < 4; x++)
            dst[y * stride + x] |=
                palette[(src[4 + y] >> (2 * x)) & 3];
}

template <typename T>
void AssignBlockToPixels(const uint8* src, T* dst,
                         uint32 stride, T* palette) {
    for (uint32 y = 0; y < 4; y++)
        for (uint32 x = 0; x < 4; x++)
            dst[y * stride + x] =
                palette[(src[4 + y] >> (2 * x)) & 3];
}

template void OrBlockToPixels<uint16>(const uint8*, uint16*,
                                      uint32, uint16*);
template void OrBlockToPixels<uint32>(const uint8*, uint32*,
                                      uint32, uint32*);
template void AssignBlockToPixels<uint16>(const uint8*, uint16*,
                                          uint32, uint16*);
template void AssignBlockToPixels<uint32>(const uint8*, uint32*,
                                          uint32, uint32*);
