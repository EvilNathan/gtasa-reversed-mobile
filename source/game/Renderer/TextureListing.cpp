// TextureListing — see TextureListing.h. All 5 ledger symbols
// reimplemented from the arm64 disassembly of the locked
// target (sha256 12527bfd...). Status: reversed, NOT verified.
// Claims TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// The `format` member holds a GL-style enum value (TERAMATI
// constants; the GL names in comments are INFERENSI from the
// well-known values, and 0x8C00..0x8C03 are NOT in GL PVRTC
// order — see GetRQFormat). No external calls at all: every
// function is pure arithmetic on the 8-byte struct.
//
// Mip dimension clamp (TERAMATI, csinc in every function):
// cmp raw,#1 / csinc adj,raw,wzr,gt (GetMipSize) resp. hi
// (GetMipCount) is adj = raw > 1 ? raw : 1, i.e. max(raw, 1)
// -- csinc selects Rn when the condition holds and Rm+1
// otherwise, it does NOT add 1 to raw. (Batch60 A/B proved
// the old raw+1 reading wrong: exact failure counts; batch61
// disasm re-read confirms.) Compressed formats instead use
// the raw dimension once the adjusted one passes a
// threshold, else a fixed minimum, which with adj =
// max(raw, 1) reduces to the usual format minimums.

#include "TextureListing.h"

namespace {

// raw > 1 ? raw : 1 (TERAMATI csinc clamp, see above).
uint32 AdjustedDim(uint32 raw) { return raw > 1 ? raw : 1; }

// Compressed-format dimension: raw once adjusted passes the
// threshold, else the fixed minimum (TERAMATI).
uint32 BlockDim(uint32 raw, uint32 adjusted, uint32 threshold,
                uint32 minimum) {
    return adjusted > threshold ? raw : minimum;
}

} // namespace

// 0x283454 (batexdb.cpp:170). 1 without a mip chain, or when
// width + height < 3; otherwise halving (clamped to >= 1)
// until width + height <= 2, counting the base level.
uint32 TextureListing_GetMipCount(const TextureListing* self) {
    if (!self->hasMipChain)
        return 1;
    uint32 w = self->width;
    uint32 h = self->height;
    if (w + h < 3)
        return 1;
    uint32 count = 1;
    do {
        w = AdjustedDim(w >> 1);
        h = AdjustedDim(h >> 1);
        count++;
    } while (w + h > 2);
    return count;
}

// 0x2834A8 (batexdb.cpp:184, INFERENSI line). Byte size of
// one mip level. The shift count is masked to 5 bits by the
// arm64 lsr (TERAMATI), so level 32 aliases level 0; the
// mask below preserves that instead of invoking UB.
uint32 TextureListing_GetMipSize(const TextureListing* self,
                                 uint32 level) {
    const uint32 shift = level & 31;
    const uint32 wRaw = (uint32)self->width >> shift;
    const uint32 hRaw = (uint32)self->height >> shift;
    const uint32 w = AdjustedDim(wRaw);
    const uint32 h = AdjustedDim(hRaw);
    switch (self->format) {
    case 0x1401: // GL_UNSIGNED_BYTE (RGBA8888): 4 bytes/px
        return w * h * 4;
    case 0x1909: // GL_LUMINANCE
        return w * h;
    case 0x190A: // GL_LUMINANCE_ALPHA
    case 0x8033: // GL_UNSIGNED_SHORT_4_4_4_4
    case 0x8034: // GL_UNSIGNED_SHORT_5_5_5_1
    case 0x8363: // GL_UNSIGNED_SHORT_5_6_5
        return w * h * 2;
    case 0x83F0: // DXT1
    case 0x83F1: // DXT1A
    case 0x8D64: { // ETC1
        // 4x4 blocks, 8 bytes each: (w*h)/2 with 4 minimums.
        const uint32 bw = BlockDim(wRaw, w, 4, 4);
        const uint32 bh = BlockDim(hRaw, h, 4, 4);
        return bw * bh / 2;
    }
    case 0x83F2: // DXT3
    case 0x83F3: { // DXT5
        // 4x4 blocks, 16 bytes each: w*h with 4 minimums.
        const uint32 bw = BlockDim(wRaw, w, 4, 4);
        const uint32 bh = BlockDim(hRaw, h, 4, 4);
        return bw * bh;
    }
    case 0x8C00: // PVR 4bpp RGB (per GetRQFormat)
    case 0x8C02: { // PVR 4bpp RGBA
        const uint32 bw = w > 8 ? wRaw * 4 : 32;
        const uint32 bh = BlockDim(hRaw, h, 8, 8);
        return (bw * bh + 7) >> 3;
    }
    case 0x8C01: // PVR 2bpp RGB
    case 0x8C03: { // PVR 2bpp RGBA
        const uint32 bw = w > 16 ? wRaw * 2 : 32;
        const uint32 bh = BlockDim(hRaw, h, 8, 8);
        return (bw * bh + 7) >> 3;
    }
    default:
        // Includes 0x8032 (GL_UNSIGNED_SHORT): size 0, quirk
        // TERAMATI — it falls through every comparison.
        return 0;
    }
}

// 0x28324C (batexdb.cpp:160). Sum of GetMipSize over all mip
// levels (both callees inlined in the original, TERAMATI;
// the inlined count loop's dead `count == 0 -> return 0`
// branch can never fire and is not reproduced).
uint32 TextureListing::GetTotalSize() const {
    uint32 total = 0;
    const uint32 count = TextureListing_GetMipCount(this);
    for (uint32 level = 0; level < count; level++)
        total += TextureListing_GetMipSize(this, level);
    return total;
}

// 0x283624 (batexdb.cpp:223). RLE segment size by format.
uint32 TextureListing::GetRLESegSize() const {
    switch (format) {
    case 0x83F0: // DXT1
    case 0x83F1: // DXT1A
    case 0x8D64: // ETC1
        return 8;
    case 0x83F2: // DXT3
    case 0x83F3: // DXT5
    case 0x8C00: // PVR 4bpp RGB
    case 0x8C02: // PVR 4bpp RGBA
        return 16;
    case 0x8C01: // PVR 2bpp RGB
    case 0x8C03: // PVR 2bpp RGBA
        return 32;
    default:
        return 4;
    }
}

// 0x2836A4 (batexdb.cpp:244). Map the stored GL-style value
// to RQTextureFormat. Unknown values (and 0x1401 itself)
// return TF_RGBA_8888; the ATC formats (11..13) are never
// produced. Note 0x8C00..0x8C03 map 4bpp RGB, 2bpp RGB,
// 4bpp RGBA, 2bpp RGBA — not GL PVRTC enum order (quirk
// TERAMATI, consistent across all three format switches).
RQTextureFormat TextureListing_GetRQFormat(
    const TextureListing* self) {
    switch (self->format) {
    case 0x1909:
        return TF_L_8;
    case 0x190A:
        return TF_LA_88;
    case 0x8033:
        return TF_RGBA_4444;
    case 0x8034:
        return TF_RGBA_5551;
    case 0x8363:
        return TF_RGB_565;
    case 0x83F0:
        return TF_DXT1;
    case 0x83F1:
        return TF_DXT1A;
    case 0x83F2:
        return TF_DXT3;
    case 0x83F3:
        return TF_DXT5;
    case 0x8C00:
        return TF_PVR_4BPP_RGB;
    case 0x8C01:
        return TF_PVR_2BPP_RGB;
    case 0x8C02:
        return TF_PVR_4BPP_RGBA;
    case 0x8C03:
        return TF_PVR_2BPP_RGBA;
    case 0x8D64:
        return TF_ETC1;
    default: // includes 0x1401
        return TF_RGBA_8888;
    }
}
