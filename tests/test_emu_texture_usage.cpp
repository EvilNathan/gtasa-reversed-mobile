// Host tests for EmuTextureUsage (reversed, not
// device-verified).
// Build: g++ -std=c++17 -O2 tests/test_emu_texture_usage.cpp
//            source/game/Renderer/EmuTextureUsage.cpp
// RQTexture::~RQTexture / SetAniso / SetWrap / SetMipMode
// are reversed (RQTexture.cpp); the weak out-of-line
// definitions below stand in for them when that TU is not
// linked, and yield to it when it is. curShaderStateFlags
// is unreversed (ImplState.cpp), so it gets a strong
// definition here. No libc/libm/std::/new/delete/vtable/
// typeinfo stubs.
#undef NDEBUG
#include "../source/game/Renderer/EmuTextureUsage.h"

#include <cstdio>

// ---- weak stand-ins for reversed RQTexture members ---------
__attribute__((weak)) RQTexture::~RQTexture() {}
__attribute__((weak)) void RQTexture::SetAniso(RQAnisoMode) {}
__attribute__((weak)) void RQTexture::SetWrap(RQWrapMode,
                                              RQWrapMode) {}
__attribute__((weak)) void RQTexture::SetMipMode(RQMipMode) {}

// ---- strong definition of the unreversed external ----------
uint32 curShaderStateFlags asm("curShaderStateFlags");

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

// Records the virtual calls emu_TextureSetDetailTexture
// makes, in order, plus the flag word each call observes.
struct FakeTex : RQTexture {
    FakeTex() : RQTexture(TF_RGBA_8888, 4, 4, false) {}
    ~FakeTex() override {}
    void UploadMip(uint32, const void*) override {}
    void Select(uint32 stage) override {
        calls[callsN] = 100 + (int)stage;
        seenFlags[callsN++] = curShaderStateFlags;
    }
    void SetWrap(RQWrapMode x, RQWrapMode y) override {
        calls[callsN] = 200 + (int)x * 10 + (int)y;
        seenFlags[callsN++] = curShaderStateFlags;
    }
    int calls[8] = {};
    uint32 seenFlags[8] = {};
    int callsN = 0;
};

static void ResetState() {
    curShaderStateFlags = 0;
    emu_TrilinearEnabled = true;
    emu_4444Conversion = true;
    detailTilingFactor = 8.0f;
}

int main() {
    // Global initial values (.data), before any reset.
    CHECK(emu_TrilinearEnabled);
    CHECK(emu_4444Conversion);
    CHECK(detailTilingFactor == 8.0f);
    CHECK(emu_TexturingGet4444Conversion() == 1);

    // Trilinear: any nonzero byte is true.
    ResetState();
    emu_TexturingSetTrilinear(0);
    CHECK(!emu_TrilinearEnabled);
    emu_TexturingSetTrilinear(1);
    CHECK(emu_TrilinearEnabled);
    emu_TexturingSetTrilinear(2);
    CHECK(emu_TrilinearEnabled);
    emu_TexturingSetTrilinear(255);
    CHECK(emu_TrilinearEnabled);
    emu_TexturingSetTrilinear(0);
    CHECK(!emu_TrilinearEnabled);

    // 4444 conversion quirk: only exactly 1 is true.
    ResetState();
    emu_TexturingSet4444Conversion(0);
    CHECK(!emu_4444Conversion);
    CHECK(emu_TexturingGet4444Conversion() == 0);
    emu_TexturingSet4444Conversion(1);
    CHECK(emu_4444Conversion);
    CHECK(emu_TexturingGet4444Conversion() == 1);
    emu_TexturingSet4444Conversion(2);
    CHECK(!emu_4444Conversion);
    emu_TexturingSet4444Conversion(255);
    CHECK(!emu_4444Conversion);

    // Enhanced detail: bit 0x800 of curShaderStateFlags,
    // other bits untouched, getter reads the bit back.
    ResetState();
    curShaderStateFlags = 0x12340000u;
    CHECK(emu_TexturingGetEnhancedDetail() == 0);
    emu_TexturingSetEnhancedDetail(1);
    CHECK(curShaderStateFlags == 0x12340800u);
    CHECK(emu_TexturingGetEnhancedDetail() == 1);
    emu_TexturingSetEnhancedDetail(2); // nonzero: stays set
    CHECK(curShaderStateFlags == 0x12340800u);
    emu_TexturingSetEnhancedDetail(0);
    CHECK(curShaderStateFlags == 0x12340000u);
    CHECK(emu_TexturingGetEnhancedDetail() == 0);

    // Detail texture: flag bit 0x10000 stored before
    // Select(1) then SetWrap(Repeat, Repeat); tiling / 10.
    ResetState();
    curShaderStateFlags = 0x800u; // unrelated bit survives
    {
        FakeTex tex;
        emu_TextureSetDetailTexture(&tex, 25);
        CHECK(curShaderStateFlags == 0x10800u);
        CHECK(tex.callsN == 2 && tex.calls[0] == 101 &&
              tex.calls[1] == 200);
        CHECK(tex.seenFlags[0] == 0x10800u);
        CHECK(tex.seenFlags[1] == 0x10800u);
        CHECK(detailTilingFactor == 2.5f);
        // Tiling 0 and a large unsigned value (ucvtf).
        emu_TextureSetDetailTexture(&tex, 0);
        CHECK(detailTilingFactor == 0.0f);
        emu_TextureSetDetailTexture(&tex, 0xFFFFFFFFu);
        CHECK(detailTilingFactor ==
              (float)0xFFFFFFFFu / 10.0f);
        CHECK(tex.callsN == 6);
    }

    // Null detail texture: bit cleared, factor untouched.
    ResetState();
    curShaderStateFlags = 0x10800u;
    detailTilingFactor = 3.25f;
    emu_TextureSetDetailTexture(nullptr, 99);
    CHECK(curShaderStateFlags == 0x800u);
    CHECK(detailTilingFactor == 3.25f);

    if (failures == 0)
        std::printf(
            "test_emu_texture_usage: all checks passed\n");
    return failures ? 1 : 0;
}
