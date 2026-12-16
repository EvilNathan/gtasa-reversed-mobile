// Host tests for CHudColours (reversed, not device-verified).
// CRGBA is not yet reversed and has weak-inert stubs in
// collision_stubs.cpp, so its stubs here are strong. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs.

#undef NDEBUG
#include "../source/game/HUD/HudColours.h"

#include <cstdio>
#include <new>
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

// ---- strong stubs: CRGBA (not yet reversed) ----------------------
// Default ctor poisons the bytes so the table check below proves
// CHudColours' ctor writes all 64 bytes (the original CRGBA()
// is inlined empty; the poison is test-only).
CRGBA::CRGBA() : r(0xAB), g(0xAB), b(0xAB), a(0xAB) {}
CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}
CRGBA::~CRGBA() {}

// The global instance (weak-inert stub in collision_stubs.cpp,
// strong here) as a raw buffer: CHudColours has no D1 in the
// original, so a scoped/global C++ object would reference the
// missing D1. Constructed by placement new in main, destroyed
// through the D2 asm label.
alignas(CHudColours) char HudColourBuf[sizeof(CHudColours)]
    asm("HudColour");
void DestructHudColours(CHudColours* self)
    asm("_ZN11CHudColoursD2Ev");

static const uint8 kTable[16][4] = {
    {180, 25, 29, 255},   {54, 104, 44, 255},
    {50, 60, 127, 255},   {172, 203, 241, 255},
    {100, 156, 204, 255}, {255, 255, 255, 255},
    {0, 0, 0, 255},       {144, 98, 16, 255},
    {168, 110, 252, 255}, {150, 150, 150, 255},
    {104, 15, 17, 255},   {38, 71, 31, 255},
    {226, 192, 99, 255},  {74, 90, 107, 255},
    {20, 25, 200, 255},   {255, 255, 0, 255},
};

static void CheckTable(CHudColours& c) {
    CHECK(std::memcmp(c.value, kTable, sizeof(kTable)) == 0);
    for (int i = 0; i < 16; i++) {
        CHECK(c.value[i].r == kTable[i][0]);
        CHECK(c.value[i].g == kTable[i][1]);
        CHECK(c.value[i].b == kTable[i][2]);
        CHECK(c.value[i].a == kTable[i][3]);
    }
}

int main() {
    CHECK(sizeof(CHudColours) == 0x40);

    // Global instance, placement-constructed like the original
    // global initialiser (ctor inlined at 0x235E08, TERAMATI).
    CHudColours* global = new (HudColourBuf) CHudColours;
    CheckTable(*global);

    alignas(CHudColours) char cBuf[sizeof(CHudColours)];
    CHudColours& c = *new (cBuf) CHudColours;
    CheckTable(c);

    // GetRGBA returns a copy of the stored colour.
    for (uint8 i = 0; i < 16; i++) {
        CRGBA got = c.GetRGBA(i);
        CHECK(got.r == kTable[i][0] && got.g == kTable[i][1] &&
              got.b == kTable[i][2] && got.a == kTable[i][3]);
    }
    CRGBA copy = c.GetRGBA(0);
    copy.r = 1;
    CHECK(c.value[0].r == 180); // copy is independent

    // GetRGB replaces alpha, leaves storage untouched.
    CRGBA rgb = c.GetRGB(3, 42);
    CHECK(rgb.r == 172 && rgb.g == 203 && rgb.b == 241 &&
          rgb.a == 42);
    CHECK(c.value[3].a == 255);
    CHECK(c.GetRGB(3, 0).a == 0);

    // GetIntColour quirk: alpha ignored, each term ORed with
    // 0xFF then added: (r<<24)+(g<<16)+(b<<8)+765 with carries.
    // Index 0: 180,25,29 -> 0xB4191FFD (b bumped 29->31).
    CHECK(c.GetIntColour(0) == 0xB4191FFDu);
    // Index 6: 0,0,0 -> 765.
    CHECK(c.GetIntColour(6) == 765u);
    // Index 5: 255,255,255 -> wraps to 0x000001FD.
    CHECK(c.GetIntColour(5) == 0x000001FDu);
    // Stored alpha does not matter.
    c.value[0].a = 7;
    CHECK(c.GetIntColour(0) == 0xB4191FFDu);
    CHECK(c.GetRGBA(0).a == 7);
    c.value[0].a = 255;

    // Carry into g when b is 254/255: (10,20,254) ->
    // 0x0A1400FD + 0x100... i.e. b+2 carries: 0x0A1500FD.
    c.value[1].r = 10;
    c.value[1].g = 20;
    c.value[1].b = 254;
    CHECK(c.GetIntColour(1) ==
          (((10u << 24) | 0xFFu) + ((20u << 16) | 0xFFu) +
           ((254u << 8) | 0xFFu)));
    CHECK(c.GetIntColour(1) == 0x0A1500FDu);

    // A second instance is independent and re-initialised.
    alignas(CHudColours) char dBuf[sizeof(CHudColours)];
    CHudColours& d = *new (dBuf) CHudColours;
    CheckTable(d);
    d.value[0].r = 9;
    CHECK(c.value[0].r == 180);
    DestructHudColours(&d);
    DestructHudColours(&c);
    DestructHudColours(global);

    if (failures == 0)
        std::printf("test_hud_colours: all checks passed\n");
    return failures ? 1 : 0;
}
