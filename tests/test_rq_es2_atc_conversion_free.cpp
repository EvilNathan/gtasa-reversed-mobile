// Host tests for RQES2ATCConversion free functions
// (reversed, not device-verified). No stubs needed: the
// only external is malloc, the real libc one (also used
// to free DXT1A results). No libc/libm/std::/new/delete/
// vtable/typeinfo stubs.

#include "../source/game/Renderer/RQES2ATCConversionFree.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

static uint16 Load16(const uint8* p) {
    uint16 v;
    std::memcpy(&v, p, sizeof(v));
    return v;
}

static void Store16(uint8* p, uint16 v) { std::memcpy(p, &v, sizeof(v)); }

// One DXT1 block: color0, color1, index bytes.
static void MakeBlock(uint8* p, uint16 color0, uint16 color1,
                      uint8 i0, uint8 i1, uint8 i2, uint8 i3) {
    Store16(p, color0);
    Store16(p + 2, color1);
    p[4] = i0;
    p[5] = i1;
    p[6] = i2;
    p[7] = i3;
}

int main() {
    // DXT1: color0 565 -> 555, color1 raw, indices
    // remapped {0,3,1,2} (0xE4 = 0,1,2,3 -> 0,3,1,2 =
    // 0x9C; 0xFF -> 0xAA; 0x55 -> 0xFF; 0x00 -> 0x00).
    {
        uint8 block[8];
        MakeBlock(block, 0xFFFF, 0x1234, 0xE4, 0xFF, 0x55, 0x00);
        ATCConvertFromDXT1(4, 4, block);
        CHECK(Load16(block) == 0x7FFF);
        CHECK(Load16(block + 2) == 0x1234); // quirk: raw
        CHECK(block[4] == 0x9C && block[5] == 0xAA &&
              block[6] == 0xFF && block[7] == 0x00);
    }
    // Colour conversion edges: red top, green loses its
    // low bit, blue unchanged.
    {
        uint8 block[8];
        MakeBlock(block, 0xF800, 0, 0, 0, 0, 0);
        ATCConvertFromDXT1(4, 4, block);
        CHECK(Load16(block) == 0x7C00);
        MakeBlock(block, 0x07E0, 0, 0, 0, 0, 0);
        ATCConvertFromDXT1(4, 4, block);
        CHECK(Load16(block) == 0x03E0);
        MakeBlock(block, 0x0020, 0, 0, 0, 0, 0);
        ATCConvertFromDXT1(4, 4, block);
        CHECK(Load16(block) == 0x0000);
        MakeBlock(block, 0x001F, 0, 0, 0, 0, 0);
        ATCConvertFromDXT1(4, 4, block);
        CHECK(Load16(block) == 0x001F);
    }
    // Truncating block counts: 7x7 is one block, the
    // second block is untouched; 8x4 is two blocks.
    {
        uint8 blocks[16];
        MakeBlock(blocks, 0xFFFF, 0xFFFF, 0xFF, 0, 0, 0);
        MakeBlock(blocks + 8, 0xFFFF, 0xFFFF, 0xFF, 0, 0, 0);
        ATCConvertFromDXT1(7, 7, blocks);
        CHECK(Load16(blocks) == 0x7FFF && blocks[4] == 0xAA);
        CHECK(Load16(blocks + 8) == 0xFFFF && blocks[12] == 0xFF);
        ATCConvertFromDXT1(8, 4, blocks);
        CHECK(Load16(blocks + 8) == 0x7FFF && blocks[12] == 0xAA);
    }
    // Zero/small/negative-but-zero-quotient dimensions
    // still convert one block; -4 makes the product
    // negative and converts nothing; -4 x -4 converts.
    {
        uint8 block[8];
        MakeBlock(block, 0xFFFF, 0, 0xFF, 0, 0, 0);
        ATCConvertFromDXT1(0, 0, block);
        CHECK(Load16(block) == 0x7FFF);
        MakeBlock(block, 0xFFFF, 0, 0xFF, 0, 0, 0);
        ATCConvertFromDXT1(-1, 3, block);
        CHECK(Load16(block) == 0x7FFF);
        MakeBlock(block, 0xFFFF, 0, 0xFF, 0, 0, 0);
        ATCConvertFromDXT1(-4, 4, block);
        CHECK(Load16(block) == 0xFFFF && block[4] == 0xFF);
        ATCConvertFromDXT1(-4, -4, block);
        CHECK(Load16(block) == 0x7FFF && block[4] == 0xAA);
    }
    // Unaligned buffer (original uses ldur/stur).
    {
        uint8 buf[9];
        MakeBlock(buf + 1, 0xFFFF, 0x1234, 0xE4, 0, 0, 0);
        ATCConvertFromDXT1(4, 4, buf + 1);
        CHECK(Load16(buf + 1) == 0x7FFF && buf[5] == 0x9C);
    }
    // DXT3/DXT5: alpha block untouched, colour at +8.
    for (int which = 0; which < 2; which++) {
        uint8 block[16];
        std::memset(block, 0x5A, 8);
        MakeBlock(block + 8, 0xFFFF, 0x1234, 0xE4, 0xFF, 0x55, 0);
        if (which == 0)
            ATCConvertFromDXT3(4, 4, block);
        else
            ATCConvertFromDXT5(4, 4, block);
        for (int i = 0; i < 8; i++)
            CHECK(block[i] == 0x5A);
        CHECK(Load16(block + 8) == 0x7FFF);
        CHECK(Load16(block + 10) == 0x1234);
        CHECK(block[12] == 0x9C && block[13] == 0xAA &&
              block[14] == 0xFF && block[15] == 0x00);
    }
    // DXT1A, color1 >= color0: per-texel alpha nibbles
    // (index 3 -> 0, else F), source unchanged, colour
    // converted in the allocation.
    {
        uint8 src[8];
        MakeBlock(src, 0x0000, 0xFFFF, 0xE4, 0xFF, 0x00, 0x1B);
        uint8* out = static_cast<uint8*>(
            ATCConvertFromDXT1A(4, 4, src));
        CHECK(out != nullptr);
        if (out != nullptr) {
            const uint8 alpha[8] = {0xFF, 0x0F, 0x00, 0x00,
                                    0xFF, 0xFF, 0xF0, 0xFF};
            CHECK(std::memcmp(out, alpha, 8) == 0);
            CHECK(Load16(out + 8) == 0x0000);
            CHECK(Load16(out + 10) == 0xFFFF); // raw quirk
            CHECK(out[12] == 0x9C && out[13] == 0xAA &&
                  out[14] == 0x00 && out[15] == 0x36);
            std::free(out);
        }
        CHECK(Load16(src) == 0x0000 && src[4] == 0xE4);
    }
    // DXT1A, color1 < color0: alpha all opaque even for
    // index 3. Equal colours take the per-index path.
    {
        uint8 src[8];
        MakeBlock(src, 0xFFFF, 0x0000, 0xFF, 0xFF, 0xFF, 0xFF);
        uint8* out = static_cast<uint8*>(
            ATCConvertFromDXT1A(4, 4, src));
        CHECK(out != nullptr);
        if (out != nullptr) {
            for (int i = 0; i < 8; i++)
                CHECK(out[i] == 0xFF);
            CHECK(Load16(out + 8) == 0x7FFF);
            CHECK(out[12] == 0xAA);
            std::free(out);
        }
        MakeBlock(src, 0x1234, 0x1234, 0xFF, 0x00, 0x00, 0x00);
        out = static_cast<uint8*>(ATCConvertFromDXT1A(4, 4, src));
        CHECK(out != nullptr);
        if (out != nullptr) {
            CHECK(out[0] == 0x00 && out[1] == 0x00 &&
                  out[2] == 0xFF);
            std::free(out);
        }
    }
    // DXT1A multi-block stride: 8x4 -> two 16-byte blocks
    // from two 8-byte source blocks.
    {
        uint8 src[16];
        MakeBlock(src, 0xFFFF, 0x0000, 0x00, 0, 0, 0);
        MakeBlock(src + 8, 0x0000, 0xFFFF, 0xFF, 0, 0, 0);
        uint8* out = static_cast<uint8*>(
            ATCConvertFromDXT1A(8, 4, src));
        CHECK(out != nullptr);
        if (out != nullptr) {
            CHECK(out[0] == 0xFF && Load16(out + 8) == 0x7FFF);
            CHECK(out[16] == 0x00 && out[18] == 0xFF &&
                  Load16(out + 24) == 0x0000 &&
                  Load16(out + 26) == 0xFFFF);
            std::free(out);
        }
    }
    // DXT1A with blocks < 1 still calls malloc(blocks*16)
    // first and returns it untouched; on this host
    // malloc(-16) fails, so the result is nullptr and the
    // source is never read.
    {
        uint8 src[8];
        MakeBlock(src, 0xFFFF, 0xFFFF, 0xFF, 0, 0, 0);
        void* out = ATCConvertFromDXT1A(-4, 4, src);
        CHECK(out == nullptr);
        std::free(out);
        CHECK(Load16(src) == 0xFFFF && src[4] == 0xFF);
    }

    if (failures == 0)
        std::printf("test_rq_es2_atc_conversion_free: OK\n");
    return failures == 0 ? 0 : 1;
}
