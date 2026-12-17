// Host tests for the Renderer/font.cpp global array destructors
// (FontFree2, reversed, not device-verified). Weak stub for the
// already-reversed external CSprite2d::~CSprite2d; storage for
// the CFont static arrays is defined here as raw buffers under
// their original mangled names, so no constructor/destructor of
// the canonical types runs. No libc/libm/std::/new/delete/
// vtable/typeinfo stubs.
#include "../source/game/Renderer/FontFree2.h"

#include <cstddef>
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

// ---- external storage (data symbols, defined here) ----
// Sizes/strides TERAMATI: Sprite 3*0x08 (24 bytes, 0xCCC398),
// PS2Sprite 15*0x08 (120 bytes, 0xCCC3B0).
alignas(16) char g_sprite[3 * 0x8] asm("_ZN5CFont6SpriteE");
alignas(16) char g_ps2Sprite[15 * 0x8] asm("_ZN5CFont9PS2SpriteE");

// ---- call recording ----
// Codes: 1000+index (Sprite), 2000+index (PS2Sprite),
// -1 = unexpected pointer.
static int32 g_codes[32];
static int32 g_count;
static void Record(int32 code) {
    if (g_count < 32)
        g_codes[g_count] = code;
    g_count++;
}
static std::ptrdiff_t Offset(const char* base, const void* p) {
    return static_cast<const char*>(p) - base;
}

// ---- weak stub: reversed external ----
__attribute__((weak)) void stubSprite2dDtor(void* self)
    asm("_ZN9CSprite2dD1Ev");
__attribute__((weak)) void stubSprite2dDtor(void* self) {
    std::ptrdiff_t spriteOff = Offset(g_sprite, self);
    std::ptrdiff_t ps2Off = Offset(g_ps2Sprite, self);
    if (spriteOff >= 0 &&
        spriteOff < static_cast<std::ptrdiff_t>(sizeof(g_sprite))) {
        CHECK(spriteOff % 0x8 == 0);
        Record(1000 + static_cast<int32>(spriteOff / 0x8));
    } else if (ps2Off >= 0 &&
               ps2Off <
                   static_cast<std::ptrdiff_t>(sizeof(g_ps2Sprite))) {
        CHECK(ps2Off % 0x8 == 0);
        Record(2000 + static_cast<int32>(ps2Off / 0x8));
    } else {
        Record(-1);
    }
}

int main() {
    // Layout pins (also in FontFree2.cpp / HUD/Font.h).
    CHECK(sizeof(CSprite2d) == 0x8);
    CHECK(sizeof(CFont::Sprite) == 24);
    CHECK(sizeof(CFont::PS2Sprite) == 120);

    // 0x239094: Sprite[2], Sprite[1], Sprite[0].
    g_count = 0;
    FontFree2GlobalArrayDtor();
    CHECK(g_count == 3);
    CHECK(g_codes[0] == 1002);
    CHECK(g_codes[1] == 1001);
    CHECK(g_codes[2] == 1000);

    // 0x2390C8: PS2Sprite[14] down to PS2Sprite[0].
    g_count = 0;
    FontFree2GlobalArrayDtor4();
    CHECK(g_count == 15);
    for (int32 n = 0; n < 15; n++)
        CHECK(g_codes[n] == 2000 + (14 - n));

    if (failures == 0)
        std::printf("test_font_free2: all checks passed\n");
    return failures ? 1 : 0;
}
