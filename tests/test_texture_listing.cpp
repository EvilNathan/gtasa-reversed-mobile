// Host tests for TextureListing (reversed, not
// device-verified). The class has no base and no external
// calls, so no stubs are needed; nothing here stubs
// libc/libm/std::/new/delete/vtable/typeinfo, and there are
// no vptr assertions (the struct has no vtable).

#undef NDEBUG
#include "../source/game/Renderer/TextureListing.h"

#include <cstdio>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

static TextureListing Make(uint16 format, uint16 width,
                           uint16 height, bool mips) {
    TextureListing t;
    t.nameHash = 0x1234; // never read by any of the 5 methods
    t.format = format;
    t.width = width;
    t.height = height;
    t.hasMipChain = mips ? 1 : 0;
    return t;
}

// By-value wrappers so Make(...) temporaries can be passed to
// the asm-label free functions (which take a pointer).
static uint32 MipCount(const TextureListing& t) {
    return TextureListing_GetMipCount(&t);
}
static uint32 MipSize(const TextureListing& t, uint32 level) {
    return TextureListing_GetMipSize(&t, level);
}
static RQTextureFormat RQFormat(const TextureListing& t) {
    return TextureListing_GetRQFormat(&t);
}

int main() {
    // ---- layout ------------------------------------------------
    CHECK(sizeof(TextureListing) == 8);

    // ---- GetMipCount -------------------------------------------
    CHECK(MipCount(Make(0x1401, 64, 32, false)) == 1);
    // Halving with the +1 quirk: 64x32 -> 33x17 -> 17x9 ->
    // 9x5 -> 5x3 -> 3x2 -> 1x1 = 7 levels.
    CHECK(MipCount(Make(0x1401, 64, 32, true)) == 7);
    CHECK(MipCount(Make(0x1401, 1, 1, true)) == 1); // sum < 3
    CHECK(MipCount(Make(0x1401, 2, 1, true)) == 2);
    CHECK(MipCount(Make(0x1401, 0, 0, true)) == 1);
    CHECK(MipCount(Make(0x1401, 256, 256, true)) == 9);

    // ---- GetMipSize: uncompressed (+1 dimension quirk) ---------
    const TextureListing rgba = Make(0x1401, 64, 32, true);
    CHECK(MipSize(rgba, 0) == 65 * 33 * 4);
    CHECK(MipSize(rgba, 1) == 33 * 17 * 4);
    CHECK(MipSize(rgba, 6) == 4); // 1x1
    CHECK(MipSize(rgba, 31) == 4);
    // Shift count masked to 5 bits: level 32 aliases level 0.
    CHECK(MipSize(rgba, 32) ==
          MipSize(rgba, 0));
    CHECK(MipSize(Make(0x1909, 64, 32, false),
                                    0) == 65 * 33);
    CHECK(MipSize(Make(0x190A, 64, 32, false),
                                    0) == 65 * 33 * 2);
    CHECK(MipSize(Make(0x8033, 64, 32, false),
                                    0) == 65 * 33 * 2);
    CHECK(MipSize(Make(0x8034, 64, 32, false),
                                    0) == 65 * 33 * 2);
    CHECK(MipSize(Make(0x8363, 64, 32, false),
                                    0) == 65 * 33 * 2);
    // 0x0 listing still reports a 1x1 level.
    CHECK(MipSize(Make(0x1401, 0, 0, false),
                                    0) == 4);
    // Unknown formats, including 0x8032, report 0.
    CHECK(MipSize(Make(0x8032, 64, 32, false),
                                    0) == 0);
    CHECK(MipSize(Make(0, 64, 32, false),
                                    0) == 0);
    CHECK(MipSize(Make(0xFFFF, 64, 32, false),
                                    0) == 0);

    // ---- GetMipSize: block-compressed --------------------------
    const TextureListing dxt1 = Make(0x83F0, 64, 32, true);
    CHECK(MipSize(dxt1, 0) == 64 * 32 / 2);
    CHECK(MipSize(dxt1, 3) == 8 * 4 / 2);
    CHECK(MipSize(dxt1, 5) == 4 * 4 / 2);
    CHECK(MipSize(dxt1, 31) == 4 * 4 / 2);
    CHECK(MipSize(Make(0x83F1, 64, 32, false),
                                    0) == 64 * 32 / 2);
    CHECK(MipSize(Make(0x83F2, 64, 32, false),
                                    0) == 64 * 32);
    CHECK(MipSize(Make(0x83F3, 64, 32, false),
                                    0) == 64 * 32);
    CHECK(MipSize(Make(0x8D64, 64, 32, false),
                                    0) == 64 * 32 / 2);
    // Raw dimension used past the threshold, minimum below it:
    // width 4 -> adjusted 5 > 4, so raw 4; width 3 -> min 4.
    CHECK(MipSize(Make(0x83F2, 4, 4, false),
                                    0) == 16);
    CHECK(MipSize(Make(0x83F2, 3, 3, false),
                                    0) == 16);

    // ---- GetMipSize: PVR ---------------------------------------
    const TextureListing pvr4 = Make(0x8C00, 64, 32, true);
    CHECK(MipSize(pvr4, 0) ==
          (64 * 4 * 32 + 7) / 8);
    CHECK(MipSize(pvr4, 3) ==
          (8 * 4 * 8 + 7) / 8); // height clamped to 8
    CHECK(MipSize(pvr4, 4) ==
          (32 * 8 + 7) / 8); // width clamped to 32
    CHECK(MipSize(Make(0x8C02, 64, 32, false),
                                    0) == (64 * 4 * 32 + 7) / 8);
    CHECK(MipSize(Make(0x8C01, 64, 32, false),
                                    0) == (64 * 2 * 32 + 7) / 8);
    CHECK(MipSize(Make(0x8C03, 64, 32, false),
                                    0) == (64 * 2 * 32 + 7) / 8);
    // 2bpp width threshold is adjusted > 16.
    CHECK(MipSize(Make(0x8C01, 8, 8, false),
                                    0) == (32 * 8 + 7) / 8);
    CHECK(MipSize(Make(0x8C01, 16, 16, false),
                                    0) == (16 * 2 * 16 + 7) / 8);

    // ---- GetTotalSize ------------------------------------------
    CHECK(Make(0x1401, 64, 32, false).GetTotalSize() ==
          65 * 33 * 4);
    // DXT1 64x32 chain: 1024+256+64+16+8+8+8.
    CHECK(dxt1.GetTotalSize() == 1384);
    CHECK(Make(0x8032, 64, 32, true).GetTotalSize() == 0);
    CHECK(Make(0x1401, 1, 1, true).GetTotalSize() == 4);

    // ---- GetRLESegSize -----------------------------------------
    CHECK(Make(0x83F0, 8, 8, false).GetRLESegSize() == 8);
    CHECK(Make(0x83F1, 8, 8, false).GetRLESegSize() == 8);
    CHECK(Make(0x8D64, 8, 8, false).GetRLESegSize() == 8);
    CHECK(Make(0x83F2, 8, 8, false).GetRLESegSize() == 16);
    CHECK(Make(0x83F3, 8, 8, false).GetRLESegSize() == 16);
    CHECK(Make(0x8C00, 8, 8, false).GetRLESegSize() == 16);
    CHECK(Make(0x8C02, 8, 8, false).GetRLESegSize() == 16);
    CHECK(Make(0x8C01, 8, 8, false).GetRLESegSize() == 32);
    CHECK(Make(0x8C03, 8, 8, false).GetRLESegSize() == 32);
    CHECK(Make(0x1401, 8, 8, false).GetRLESegSize() == 4);
    CHECK(Make(0x8032, 8, 8, false).GetRLESegSize() == 4);
    CHECK(Make(0, 8, 8, false).GetRLESegSize() == 4);

    // ---- GetRQFormat -------------------------------------------
    CHECK(RQFormat(Make(0x1401, 8, 8, false)) ==
          TF_RGBA_8888);
    CHECK(RQFormat(Make(0x1909, 8, 8, false)) ==
          TF_L_8);
    CHECK(RQFormat(Make(0x190A, 8, 8, false)) ==
          TF_LA_88);
    CHECK(RQFormat(Make(0x8033, 8, 8, false)) ==
          TF_RGBA_4444);
    CHECK(RQFormat(Make(0x8034, 8, 8, false)) ==
          TF_RGBA_5551);
    CHECK(RQFormat(Make(0x8363, 8, 8, false)) ==
          TF_RGB_565);
    CHECK(RQFormat(Make(0x83F0, 8, 8, false)) ==
          TF_DXT1);
    CHECK(RQFormat(Make(0x83F1, 8, 8, false)) ==
          TF_DXT1A);
    CHECK(RQFormat(Make(0x83F2, 8, 8, false)) ==
          TF_DXT3);
    CHECK(RQFormat(Make(0x83F3, 8, 8, false)) ==
          TF_DXT5);
    CHECK(RQFormat(Make(0x8C00, 8, 8, false)) ==
          TF_PVR_4BPP_RGB);
    CHECK(RQFormat(Make(0x8C01, 8, 8, false)) ==
          TF_PVR_2BPP_RGB);
    CHECK(RQFormat(Make(0x8C02, 8, 8, false)) ==
          TF_PVR_4BPP_RGBA);
    CHECK(RQFormat(Make(0x8C03, 8, 8, false)) ==
          TF_PVR_2BPP_RGBA);
    CHECK(RQFormat(Make(0x8D64, 8, 8, false)) ==
          TF_ETC1);
    // Unknown values default to TF_RGBA_8888.
    CHECK(RQFormat(Make(0x8032, 8, 8, false)) ==
          TF_RGBA_8888);
    CHECK(RQFormat(Make(0, 8, 8, false)) ==
          TF_RGBA_8888);

    if (failures == 0)
        std::printf("test_texture_listing: all checks passed\n");
    return failures ? 1 : 0;
}
