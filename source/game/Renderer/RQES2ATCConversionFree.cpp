#include "RQES2ATCConversionFree.h"

#include <cstdlib>
#include <cstring>

// RQES2ATCConversion free functions, reversed from
// libGTASA.so arm64 (locked SHA-256 12527bfd...). Status:
// reversed, NOT verified on device. Quirks of the original
// are kept and noted in the header. The only external is
// malloc (real libc, PLT 0x224150 in the original).
// Access is byte-wise/memcpy because the original uses
// unaligned ldur/stur on the caller's buffer.

namespace {

// .rodata 0x70C098, int32[4] (TERAMATI).
constexpr uint8 kIndexRemap[4] = {0, 3, 1, 2};

uint16 Load16(const uint8* p) {
    uint16 v;
    std::memcpy(&v, p, sizeof(v));
    return v;
}

void Store16(uint8* p, uint16 v) { std::memcpy(p, &v, sizeof(v)); }

// Truncating dimension/4, zero quotient -> 1, negative
// quotient kept (TERAMATI, see header).
int32 BlocksAlong(int32 dimension) {
    const int32 blocks = dimension / 4;
    return blocks == 0 ? 1 : blocks;
}

// Wrapping int32 product, as in the original mul.
int32 BlockCount(int32 width, int32 height) {
    return static_cast<int32>(
        static_cast<uint32>(BlocksAlong(width)) *
        static_cast<uint32>(BlocksAlong(height)));
}

uint8 RemapIndices(uint8 indices) {
    return static_cast<uint8>(
        kIndexRemap[indices & 0x3] |
        (kIndexRemap[(indices >> 2) & 0x3] << 2) |
        (kIndexRemap[(indices >> 4) & 0x3] << 4) |
        (kIndexRemap[(indices >> 6) & 0x3] << 6));
}

// Convert one colour block in place: color0 565 -> 555,
// color1 untouched, indices remapped.
void ConvertColorBlock(uint8* block) {
    const uint16 color0 = Load16(block);
    Store16(block, static_cast<uint16>(((color0 >> 1) & 0x7FE0) |
                                       (color0 & 0x1F)));
    for (int i = 0; i < 4; i++)
        block[4 + i] = RemapIndices(block[4 + i]);
}

// DXT1 (stride 8) and DXT3/DXT5 (colour block at +8 of a
// 16-byte stride) share the original's identical loop.
void ConvertInPlace(int32 width, int32 height, void* data,
                    int32 stride, int32 colourOffset) {
    const int32 blocks = BlockCount(width, height);
    if (blocks < 1)
        return;
    uint8* p = static_cast<uint8*>(data);
    for (int32 i = 0; i < blocks; i++, p += stride)
        ConvertColorBlock(p + colourOffset);
}

} // namespace

// 0x25FD80.
void ATCConvertFromDXT1(int32 width, int32 height, void* data) {
    ConvertInPlace(width, height, data, 8, 0);
}

// 0x25FECC. Allocates before the block-count check and
// returns the allocation untouched when blocks < 1.
void* ATCConvertFromDXT1A(int32 width, int32 height, void* data) {
    const int32 blocks = BlockCount(width, height);
    uint8* out = static_cast<uint8*>(std::malloc(
        static_cast<std::size_t>(static_cast<int64>(blocks) << 4)));
    if (blocks < 1)
        return out;
    const uint8* src = static_cast<const uint8*>(data);
    uint8* dst = out;
    for (int32 i = 0; i < blocks; i++, src += 8, dst += 16) {
        const uint16 color0 = Load16(src);
        const uint16 color1 = Load16(src + 2);
        // Explicit alpha: opaque when color1 < color0,
        // else index 3 is transparent, the rest opaque.
        for (int texel = 0; texel < 16; texel++) {
            const uint8 index =
                (src[4 + texel / 4] >> (2 * (texel % 4))) & 0x3;
            const uint8 nibble =
                (color1 < color0 || index != 0x3) ? 0xF : 0x0;
            if ((texel & 1) == 0)
                dst[texel / 2] = nibble;
            else
                dst[texel / 2] |= static_cast<uint8>(nibble << 4);
        }
        std::memcpy(dst + 8, src, 8);
        ConvertColorBlock(dst + 8);
    }
    return out;
}

// 0x260168.
void ATCConvertFromDXT3(int32 width, int32 height, void* data) {
    ConvertInPlace(width, height, data, 16, 8);
}

// 0x2602B4. Byte-identical loop to DXT3 in the original.
void ATCConvertFromDXT5(int32 width, int32 height, void* data) {
    ConvertInPlace(width, height, data, 16, 8);
}
