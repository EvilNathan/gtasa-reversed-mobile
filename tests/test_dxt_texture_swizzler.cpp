// Host tests for DXTTextureSwizzler (reversed, not
// device-verified). Build:
//   g++ -std=c++17 -O2 tests/test_dxt_texture_swizzler.cpp
//       source/game/Renderer/DXTTextureSwizzler.cpp
// Already-reversed externals (RQTexture base/Create) get
// weak stubs first so the real TUs can override them when
// linked; unreversed externals (GL imports, RQCaps) get
// strong recording fakes/storage. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs.
#undef NDEBUG
#include "../source/game/Renderer/DXTTextureSwizzler.h"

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

// ---- weak stubs: reversed RQTexture (RQTexture.cpp) ----
__attribute__((weak)) RQTexture::~RQTexture() {}
__attribute__((weak)) void RQTexture::SetAniso(RQAnisoMode) {}
__attribute__((weak)) void RQTexture::SetWrap(RQWrapMode,
                                              RQWrapMode) {}
__attribute__((weak)) void RQTexture::SetMipMode(RQMipMode) {}

struct FakeTexture : RQTexture {
    FakeTexture(RQTextureFormat f, uint32 w, uint32 h, bool mips)
        : RQTexture(f, w, h, mips) {}
    void UploadMip(uint32 mip, const void* data) override {
        uploadMip = mip;
        uploadData = data;
        uploadCount++;
        if (data)
            std::memcpy(uploadBytes, data, sizeof(uploadBytes));
    }
    void Select(uint32) override {}
    uint32 uploadMip = 999;
    const void* uploadData = nullptr;
    int uploadCount = 0;
    uint8 uploadBytes[64] = {};
};

static FakeTexture* g_created;
static RQTextureFormat g_createFormat;
static uint32 g_createW, g_createH;
static bool g_createMips;
__attribute__((weak)) RQTexture* RQTexture::Create(
    RQTextureFormat format, uint32 width, uint32 height,
    bool hasMips) {
    g_createFormat = format;
    g_createW = width;
    g_createH = height;
    g_createMips = hasMips;
    g_created = new FakeTexture(format, width, height, hasMips);
    return g_created;
}

// ---- strong fakes: unreversed GL imports + RQCaps ----
bool RQCaps[16];

static int g_compressedCalls, g_texImageCalls;
static uint32 g_glTarget, g_glInternal, g_glFormat, g_glType;
static int32 g_glLevel, g_glWidth, g_glHeight, g_glSize;
static const void* g_glData;
static uint8 g_glBytes[64];

extern "C" void glCompressedTexImage2D(uint32 target, int32 level,
                                       uint32 internalformat,
                                       int32 width, int32 height,
                                       int32 border,
                                       int32 imageSize,
                                       const void* data) {
    g_compressedCalls++;
    g_glTarget = target;
    g_glLevel = level;
    g_glInternal = internalformat;
    g_glWidth = width;
    g_glHeight = height;
    g_glSize = imageSize;
    g_glData = data;
    CHECK(border == 0);
    if (data)
        std::memcpy(g_glBytes, data, sizeof(g_glBytes));
}
extern "C" void glTexImage2D(uint32 target, int32 level,
                             int32 internalformat, int32 width,
                             int32 height, int32 border,
                             uint32 format, uint32 type,
                             const void* pixels) {
    g_texImageCalls++;
    g_glTarget = target;
    g_glLevel = level;
    g_glInternal = uint32(internalformat);
    g_glWidth = width;
    g_glHeight = height;
    g_glFormat = format;
    g_glType = type;
    g_glData = pixels;
    CHECK(border == 0);
    if (pixels)
        std::memcpy(g_glBytes, pixels, sizeof(g_glBytes));
}

static void Put16(uint8* p, uint16 v) {
    p[0] = uint8(v);
    p[1] = uint8(v >> 8);
}
static uint16 Get16(const uint8* p) {
    return uint16(p[0] | (p[1] << 8));
}
static uint32 Get32(const uint8* p) {
    return uint32(p[0]) | (uint32(p[1]) << 8) |
           (uint32(p[2]) << 16) | (uint32(p[3]) << 24);
}

// DXT1 block: c0=red 0xF800, c1=blue 0x001F, row0 indices
// 0,1,2,3; other rows index 0.
static void MakeDXT1(uint8* block, uint16 c0, uint16 c1) {
    std::memset(block, 0, 8);
    Put16(block, c0);
    Put16(block + 2, c1);
    block[4] = 0xE4; // 3,2,1,0 from high to low = 0,1,2,3
}

int main() {
    uint32 newFormat;

    // ---- InlineSwizzleATC ----
    {
        uint8 block[16];
        MakeDXT1(block, 0xFFFF, 0x1234);
        newFormat = 0;
        dxtSwizzler_InlineSwizzleATC(0x83F0, 4, 4, block,
                                     newFormat);
        CHECK(newFormat == 0x8C92);
        // color0 565 -> 555: ((0xFFFF>>1)&0x7FE0)|0x1F
        CHECK(Get16(block) == 0x7FFF);
        CHECK(Get16(block + 2) == 0x1234); // color1 untouched
        // indices 0,1,2,3 remap to 0,3,1,2 = 0x9C
        CHECK(block[4] == 0x9C);
        // unknown format: untouched, newFormat untouched
        newFormat = 0xABCD;
        dxtSwizzler_InlineSwizzleATC(0x1234, 4, 4, block,
                                     newFormat);
        CHECK(newFormat == 0xABCD);
        // DXT3/DXT5 formats and block size 16
        std::memset(block, 0, sizeof(block));
        MakeDXT1(block + 8, 0xFFFF, 0);
        dxtSwizzler_InlineSwizzleATC(0x83F2, 4, 4, block,
                                     newFormat);
        CHECK(newFormat == 0x8C93);
        CHECK(Get16(block + 8) == 0x7FFF);
        dxtSwizzler_InlineSwizzleATC(0x83F3, 4, 4, block,
                                     newFormat);
        CHECK(newFormat == 0x87EE);
        // truncating block count: 7x4 -> 1 block only
        uint8 two[16];
        MakeDXT1(two, 0xFFFF, 0);
        MakeDXT1(two + 8, 0xFFFF, 0);
        dxtSwizzler_InlineSwizzleATC(0x83F1, 7, 4, two,
                                     newFormat);
        CHECK(Get16(two) == 0x7FFF);
        CHECK(Get16(two + 8) == 0xFFFF);
    }

    // ---- DXTCtoPVRC ----
    {
        colorblock src{};
        pvrblock dst{};
        src.color0 = 0xFFFF;
        src.color1 = 0xFFFF;
        src.d_c_b_a = 0xE4;
        dxtSwizzler_DXTCtoPVRC(&src, &dst);
        CHECK(dst.color0 == 0xFFFF); // 0x7FFF | 0x8000
        CHECK(dst.color1 == 0xFFFE); // quirk: bit0 dropped
        CHECK(dst.d_c_b_a == 0x9C);
    }

    // ---- SwizzlePVR: 8x8, Morton bit0=y, bit1=x:
    // block (0,1) -> 1, block (1,0) -> 2, block (1,1) -> 3 ----
    {
        uint8 data[32];
        for (int i = 0; i < 4; i++)
            MakeDXT1(data + i * 8, uint16(0x0800 * (i + 1)), 0);
        dxtSwizzler_SwizzlePVR(8, 8, data);
        // dest block1 = source block2 (x=0,y=1)
        CHECK(Get16(data + 8 + 4) ==
              uint16((((0x1800 >> 1) & 0x7FE0) | 0) | 0x8000));
        // dest block2 = source block1 (x=1,y=0)
        CHECK(Get16(data + 16 + 4) ==
              uint16((((0x1000 >> 1) & 0x7FE0) | 0) | 0x8000));
        CHECK(data[0] == 0x9C); // remapped indices at +0
    }

    // ---- Or/AssignBlockToPixels ----
    {
        uint8 block[8] = {};
        block[4] = 0xE4;
        uint16 pal16[4] = {0x10, 0x20, 0x40, 0x80};
        uint16 dst16[16] = {};
        dst16[0] = 0x01;
        OrBlockToPixels<uint16>(block, dst16, 4, pal16);
        CHECK(dst16[0] == 0x11);
        CHECK(dst16[1] == 0x20 && dst16[2] == 0x40 &&
              dst16[3] == 0x80);
        uint32 pal32[4] = {1, 2, 3, 4};
        uint32 dst32[16] = {};
        AssignBlockToPixels<uint32>(block, dst32, 4, pal32);
        CHECK(dst32[0] == 1 && dst32[1] == 2 && dst32[2] == 3 &&
              dst32[3] == 4);
    }

    // ---- DecodeDXTColorBlock (16) ----
    {
        uint8 block[8];
        uint16 dst[16];
        // c0 > c1: /3 palette, 565 assign
        MakeDXT1(block, 0xF800, 0x001F);
        dxtSwizzler_DecodeDXTColorBlock(block, dst, 4, true,
                                        0x8363);
        CHECK(dst[0] == 0xF800 && dst[1] == 0x001F);
        CHECK(dst[2] == uint16((20 << 11) | 10)); // (2r+b)/3
        CHECK(dst[3] == uint16((10 << 11) | 20));
        // c1 > c0 + allowAlpha: average + transparent,
        // 5551 conversion, palette[3] = palette[2] & ~1
        MakeDXT1(block, 0x001F, 0xF800);
        dxtSwizzler_DecodeDXTColorBlock(block, dst, 4, true,
                                        0x8034);
        CHECK(dst[0] == uint16((0x001F & 0xFFC0) | (0x1F << 1) | 1));
        CHECK((dst[2] & 1) == 1);
        CHECK(dst[3] == uint16(dst[2] & ~1u));
        // 5551 with palette[3] != 0: raw 565 quirk
        MakeDXT1(block, 0xF800, 0x001F);
        dxtSwizzler_DecodeDXTColorBlock(block, dst, 4, true,
                                        0x8034);
        CHECK(dst[0] == 0xF800);
        // 4444 ORs over pre-written alpha nibble
        std::memset(dst, 0, sizeof(dst));
        dst[0] = 0x0007;
        dxtSwizzler_DecodeDXTColorBlock(block, dst, 4, false,
                                        0x8033);
        CHECK(dst[0] == 0xF007); // red 0xF000 | alpha 7
    }

    // ---- DecodeDXTColorBlock8888 ----
    {
        uint8 block[8];
        uint32 dst[16];
        MakeDXT1(block, 0xF800, 0x001F); // red, blue
        dxtSwizzler_DecodeDXTColorBlock8888(block, dst, 4, true,
                                            false);
        CHECK(dst[0] == 0xFF0000FFu); // R=255,A=255
        CHECK(dst[1] == 0xFFFF0000u); // B=255,A=255
        // c0 < c1, assign: average + palette[3] from [2]
        MakeDXT1(block, 0x001F, 0xF800);
        dxtSwizzler_DecodeDXTColorBlock8888(block, dst, 4, true,
                                            true);
        CHECK((dst[3] >> 24) == 0); // DXT1A transparent
        CHECK((dst[3] & 0xFFFFFF) == (dst[2] & 0xFFFFFF));
        dxtSwizzler_DecodeDXTColorBlock8888(block, dst, 4, true,
                                            false);
        CHECK((dst[3] >> 24) == 0xFF); // DXT1 opaque
        // assign=false: OR, alpha left as pre-written
        std::memset(dst, 0, sizeof(dst));
        dst[0] = 0xAB000000u;
        dxtSwizzler_DecodeDXTColorBlock8888(block, dst, 4, false,
                                            false);
        CHECK((dst[0] >> 24) == 0xAB);
    }

    // ---- CreateUncompressedTexture16/32 ----
    {
        uint8 block[16];
        MakeDXT1(block, 0xF800, 0x001F);
        uint8* out = dxtSwizzler_CreateUncompressedTexture16(
            0x83F0, 4, 4, block, newFormat);
        CHECK(out != nullptr && newFormat == 0x8363);
        CHECK(Get16(out) == 0xF800 && Get16(out + 2) == 0x001F);
        std::free(out);
        out = dxtSwizzler_CreateUncompressedTexture16(
            0x83F1, 4, 4, block, newFormat);
        CHECK(newFormat == 0x8034);
        std::free(out);
        // unknown format -> nullptr (allocations leak)
        out = dxtSwizzler_CreateUncompressedTexture16(
            0x1234, 4, 4, block, newFormat);
        CHECK(out == nullptr && newFormat == 0x8363);
        // padded path: 6x2 DXT1, two blocks
        uint8 two[16];
        MakeDXT1(two, 0xF800, 0x001F);
        MakeDXT1(two + 8, 0x07E0, 0x001F);
        out = dxtSwizzler_CreateUncompressedTexture16(
            0x83F0, 6, 2, two, newFormat);
        CHECK(out != nullptr);
        CHECK(Get16(out) == 0xF800);
        CHECK(Get16(out + 4 * 2) == 0x07E0); // x=4, second block
        // quirk: padded stride is max(width,4)=6, not rounded
        // up to 8, so block 1 spills into row 1
        CHECK(Get16(out + 6 * 2) == 0x054A);
        CHECK(Get16(out + 8 * 2) == 0xF800);
        std::free(out);
        // DXT3 16: alpha nibble 0xF,0x0,... in low nibble
        std::memset(block, 0, sizeof(block));
        block[0] = 0x0F;
        MakeDXT1(block + 8, 0xF800, 0x001F);
        out = dxtSwizzler_CreateUncompressedTexture16(
            0x83F2, 4, 4, block, newFormat);
        CHECK(newFormat == 0x8033);
        CHECK(Get16(out) == 0xF00F);
        CHECK(Get16(out + 2) == 0x00F0); // blue 4444, alpha 0
        std::free(out);
        // DXT5 32: alpha0=255 alpha1=0, index0 -> alpha 255
        std::memset(block, 0, sizeof(block));
        block[0] = 255;
        block[1] = 0;
        MakeDXT1(block + 8, 0xF800, 0x001F);
        out = dxtSwizzler_CreateUncompressedTexture32(
            0x83F3, 4, 4, block, newFormat);
        CHECK(newFormat == 0x1401);
        CHECK(Get32(out) == 0xFF0000FFu);
        std::free(out);
        // DXT5 alpha interpolation a0<=a1: index 6 -> 0,
        // index 7 -> 255 (pixel0 idx6, pixel1 idx7)
        block[0] = 0;
        block[1] = 255;
        block[2] = uint8(6 | (7 << 3));
        out = dxtSwizzler_CreateUncompressedTexture32(
            0x83F3, 4, 4, block, newFormat);
        CHECK((Get32(out) >> 24) == 0);
        CHECK((Get32(out + 4) >> 24) == 255);
        std::free(out);
        // DXT3 32 alpha nibble scaled by 0x11
        std::memset(block, 0, sizeof(block));
        block[0] = 0x0F;
        MakeDXT1(block + 8, 0xF800, 0x001F);
        out = dxtSwizzler_CreateUncompressedTexture32(
            0x83F2, 4, 4, block, newFormat);
        CHECK(Get32(out) == 0xFF0000FFu);
        std::free(out);
    }

    // ---- ConvertDXTToRaw* ----
    {
        uint8 block[16];
        MakeDXT1(block, 0xF800, 0x001F);
        uint8* out = ConvertDXTToRaw8888(block, TF_DXT1, 4, 4);
        CHECK(out && Get32(out) == 0xFF0000FFu);
        std::free(out);
        // non-DXT format falls back to DXT5 (block+8 color)
        std::memset(block, 0, sizeof(block));
        block[0] = 255;
        MakeDXT1(block + 8, 0xF800, 0x001F);
        out = ConvertDXTToRaw8888(block, TF_RGBA_8888, 4, 4);
        CHECK(out && Get32(out) == 0xFF0000FFu);
        std::free(out);
        out = ConvertDXTToRaw16(block, TF_RGBA_8888, 4, 4);
        CHECK(out == nullptr); // format 0 -> unknown
        MakeDXT1(block, 0xF800, 0x001F);
        out = ConvertDXTToRaw16(block, TF_DXT1, 4, 4);
        CHECK(out && Get16(out) == 0xF800);
        std::free(out);
    }

    // ---- wrapped GL overload ----
    {
        uint8 block[16];
        MakeDXT1(block, 0xF800, 0x001F);
        NativeFormat = STF_DXT;
        g_compressedCalls = g_texImageCalls = 0;
        wrapped_glCompressedTexImage2D(0xDE1, 2, 0x83F0, 4, 4,
                                       8, block);
        CHECK(g_compressedCalls == 1 && g_glInternal == 0x83F0);
        CHECK(g_glLevel == 2 && g_glSize == 8);
        NativeFormat = STF_ATC;
        wrapped_glCompressedTexImage2D(0xDE1, 0, 0x83F0, 4, 4,
                                       8, block);
        CHECK(g_glInternal == 0x8C92);
        CHECK(Get16(g_glBytes) == 0x7C00); // 0xF800 -> 555
        NativeFormat = STF_UNC;
        wrapped_glCompressedTexImage2D(0xDE1, 0, 0x83F0, 4, 4,
                                       8, block);
        CHECK(g_texImageCalls == 1 && g_glInternal == 0x1907);
        CHECK(g_glType == 0x8363);
        // STF_PVR takes the UNC path here (quirk)
        NativeFormat = STF_PVR;
        wrapped_glCompressedTexImage2D(0xDE1, 0, 0x83F0, 4, 4,
                                       8, block);
        CHECK(g_texImageCalls == 2);
        // unknown native: nothing happens
        NativeFormat = SwizzledTextureFormat(9);
        int before = g_compressedCalls + g_texImageCalls;
        wrapped_glCompressedTexImage2D(0xDE1, 0, 0x83F0, 4, 4,
                                       8, block);
        CHECK(g_compressedCalls + g_texImageCalls == before);
        // resolve: no caps -> STF_UNC (3), caps[4] -> ATC,
        // caps[3] -> DXT
        std::memset(RQCaps, 0, sizeof(RQCaps));
        NativeFormat = STF_UNKNOWN;
        wrapped_glCompressedTexImage2D(0xDE1, 0, 0x83F0, 4, 4,
                                       8, block);
        CHECK(NativeFormat == STF_UNC);
        RQCaps[4] = true;
        NativeFormat = STF_UNKNOWN;
        wrapped_glCompressedTexImage2D(0xDE1, 0, 0x83F0, 4, 4,
                                       8, block);
        CHECK(NativeFormat == STF_ATC);
        RQCaps[3] = true;
        NativeFormat = STF_UNKNOWN;
        wrapped_glCompressedTexImage2D(0xDE1, 0, 0x83F0, 4, 4,
                                       8, block);
        CHECK(NativeFormat == STF_DXT);
        std::memset(RQCaps, 0, sizeof(RQCaps));
    }

    // ---- wrapped RQTexture overload ----
    {
        uint8 block[16];
        MakeDXT1(block, 0xF800, 0x001F);
        // create + DXT upload
        NativeFormat = STF_DXT;
        RQTexture* tex = nullptr;
        wrapped_glCompressedTexImage2D(tex, 1, 0x83F2, 4, 4, 16,
                                       block, true);
        CHECK(tex != nullptr && g_createFormat == TF_DXT3);
        CHECK(g_createW == 4 && g_createH == 4 && g_createMips);
        CHECK(g_created->uploadCount == 1);
        CHECK(g_created->uploadMip == 1);
        CHECK(g_created->uploadData == block);
        delete tex;
        // ATC format mapping + in-place swizzle upload
        NativeFormat = STF_ATC;
        tex = nullptr;
        MakeDXT1(block, 0xFFFF, 0);
        wrapped_glCompressedTexImage2D(tex, 0, 0x83F3, 4, 4, 16,
                                       block, false);
        CHECK(g_createFormat == TF_ATC_InterpAlpha);
        CHECK(g_created->uploadData == block);
        delete tex;
        // PVR square DXT1
        NativeFormat = STF_PVR;
        tex = nullptr;
        MakeDXT1(block, 0xF800, 0x001F);
        wrapped_glCompressedTexImage2D(tex, 0, 0x83F0, 4, 4, 8,
                                       block, false);
        CHECK(g_createFormat == TF_PVR_4BPP_RGB);
        CHECK(g_created->uploadData == block);
        CHECK(block[0] == 0x9C); // PVR indices first
        delete tex;
        // PVR non-square falls through to UNC decode;
        // existing texture is reused (no create)
        FakeTexture existing(TF_RGBA_4444, 8, 4, false);
        RQTexture* tex2 = &existing;
        g_created = nullptr;
        uint8 two[16];
        MakeDXT1(two, 0xF800, 0x001F);
        MakeDXT1(two + 8, 0x07E0, 0x001F);
        wrapped_glCompressedTexImage2D(tex2, 3, 0x83F0, 8, 4,
                                       16, two, false);
        CHECK(g_created == nullptr);
        CHECK(existing.uploadCount == 1 && existing.uploadMip == 3);
        CHECK(existing.uploadData != two); // decoded buffer
        CHECK(Get16(existing.uploadBytes) == 0xF800);
        // UNC create format: DXT3 -> 4444, DXT1 -> 565
        NativeFormat = STF_UNC;
        tex = nullptr;
        std::memset(block, 0, sizeof(block));
        MakeDXT1(block + 8, 0xF800, 0x001F);
        wrapped_glCompressedTexImage2D(tex, 0, 0x83F2, 4, 4, 16,
                                       block, false);
        CHECK(g_createFormat == TF_RGBA_4444);
        delete tex;
        // unknown native with existing texture: no upload
        NativeFormat = SwizzledTextureFormat(9);
        FakeTexture idle(TF_RGB_565, 4, 4, false);
        RQTexture* tex3 = &idle;
        wrapped_glCompressedTexImage2D(tex3, 0, 0x83F0, 4, 4, 8,
                                       block, false);
        CHECK(idle.uploadCount == 0);
    }

    if (failures == 0)
        std::printf("all DXTTextureSwizzler tests passed\n");
    return failures ? 1 : 0;
}
