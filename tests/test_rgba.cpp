// Host tests for CRGBA::CRGBA(uint8,uint8,uint8,uint8)
// (0x6C5998, C1/C2 alias; reversed, not device-verified).
//
// The ctor definition below is weak: it is the reversed
// symbol, so the strong out-of-line definition in
// source/game/Renderer/RGBA.cpp wins whenever both are
// linked; the weak copy only lets this test link before
// RGBA.cpp is added to the build. Same for the default
// ctor/dtor, which have no out-of-line body in the locked
// binary (their original bodies are BELUM TERBUKTI, so
// default-constructed values are deliberately not
// asserted). No libc/libm/std::/new/delete/vtable/
// typeinfo stubs.

#undef NDEBUG
#include "../source/game/Renderer/RGBA.h"

#include <cstdio>
#include <cstring>
#include <new>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

// ---- weak stubs for reversed / inlined symbols ----------
__attribute__((weak)) CRGBA::CRGBA() : r(0), g(0), b(0), a(0) {}
__attribute__((weak)) CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_,
                                   uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}
__attribute__((weak)) CRGBA::~CRGBA() {}

int main() {
    // Layout (TERAMATI: DWARF byte_size 4, strb offsets).
    CHECK(sizeof(CRGBA) == 0x4);

    // Distinct values catch any member permutation.
    CRGBA c(0x10, 0x32, 0x54, 0x76);
    CHECK(c.r == 0x10 && c.g == 0x32 && c.b == 0x54 &&
          c.a == 0x76);

    // In-memory byte order is r,g,b,a at offsets 0..3.
    uint8 bytes[4];
    std::memcpy(bytes, &c, 4);
    CHECK(bytes[0] == 0x10 && bytes[1] == 0x32 &&
          bytes[2] == 0x54 && bytes[3] == 0x76);

    // Extremes pass through unclamped; alpha is stored
    // as given (no 255 defaulting, TERAMATI).
    CRGBA lo(0, 0, 0, 0);
    CRGBA hi(255, 255, 255, 255);
    CRGBA noAlpha(200, 100, 50, 0);
    CHECK(lo.r == 0 && lo.g == 0 && lo.b == 0 && lo.a == 0);
    CHECK(hi.r == 255 && hi.g == 255 && hi.b == 255 &&
          hi.a == 255);
    CHECK(noAlpha.r == 200 && noAlpha.g == 100 &&
          noAlpha.b == 50 && noAlpha.a == 0);

    // The ctor writes exactly its 4 bytes: guard bytes on
    // both sides of a placement-constructed object in a
    // poisoned buffer stay untouched.
    alignas(CRGBA) uint8 buf[12];
    std::memset(buf, 0xA5, sizeof(buf));
    CRGBA* p = new (buf + 4) CRGBA(1, 2, 3, 4);
    CHECK(p->r == 1 && p->g == 2 && p->b == 3 && p->a == 4);
    CHECK(buf[0] == 0xA5 && buf[1] == 0xA5 && buf[2] == 0xA5 &&
          buf[3] == 0xA5);
    CHECK(buf[8] == 0xA5 && buf[9] == 0xA5 && buf[10] == 0xA5 &&
          buf[11] == 0xA5);
    p->~CRGBA();

    // Re-construction over a live object overwrites all
    // four channels (no channel keeps its old value).
    CRGBA d(9, 9, 9, 9);
    d = CRGBA(5, 6, 7, 8);
    CHECK(d.r == 5 && d.g == 6 && d.b == 7 && d.a == 8);

    // Arrays pack with stride 4, each element independent.
    CRGBA arr[3] = {CRGBA(1, 0, 0, 255), CRGBA(0, 2, 0, 255),
                    CRGBA(0, 0, 3, 255)};
    CHECK(arr[0].r == 1 && arr[1].g == 2 && arr[2].b == 3);
    CHECK(reinterpret_cast<uint8*>(&arr[1]) -
              reinterpret_cast<uint8*>(&arr[0]) ==
          4);

    if (failures == 0)
        std::printf("test_rgba: all checks passed\n");
    return failures ? 1 : 0;
}
