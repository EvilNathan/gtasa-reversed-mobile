// Host tests for SetGlobalColor / emu_SetAltRTContrast
// (reversed, not device-verified). The five TU globals they
// use are stubbed weak here so the real definitions win
// when linked. No libc/libm/std::/new/delete or
// vtable/typeinfo stubs, no vptr asserts.

#undef NDEBUG
#include "../source/game/Renderer/RQVectorTemplate.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>

// ---- weak stubs for the externals -------------------------------

__attribute__((weak)) RQVector GlobalColor;
__attribute__((weak)) bool GlobalColorDirty;
__attribute__((weak)) RQVector contrastMult;
__attribute__((weak)) RQVector contrastAdd;
__attribute__((weak)) bool usingGrading;

// ---- helpers ----------------------------------------------------

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

static uint32 Bits(float f) {
    uint32 u;
    std::memcpy(&u, &f, sizeof(u));
    return u;
}
static bool VecEq(const RQVector& v, float x, float y, float z,
                  float w) {
    return Bits(v.arr[0]) == Bits(x) && Bits(v.arr[1]) == Bits(y) &&
           Bits(v.arr[2]) == Bits(z) && Bits(v.arr[3]) == Bits(w);
}
static void Reset() {
    GlobalColor = RQVector(0.0f, 0.0f, 0.0f, 0.0f);
    GlobalColorDirty = false;
    contrastMult = RQVector(1.0f, 1.0f, 1.0f, 1.0f);
    contrastAdd = RQVector(0.0f, 0.0f, 0.0f, 0.0f);
    usingGrading = false;
}

int main() {
    const float nan = std::numeric_limits<float>::quiet_NaN();
    const float inf = std::numeric_limits<float>::infinity();

    // SetGlobalColor: a change stores all four + sets dirty.
    Reset();
    SetGlobalColor(0.25f, 0.5f, 0.75f, 1.0f);
    CHECK(VecEq(GlobalColor, 0.25f, 0.5f, 0.75f, 1.0f));
    CHECK(GlobalColorDirty);

    // Same value again: no write, dirty left as-is (both
    // ways — quirk).
    SetGlobalColor(0.25f, 0.5f, 0.75f, 1.0f);
    CHECK(GlobalColorDirty);
    GlobalColorDirty = false;
    SetGlobalColor(0.25f, 0.5f, 0.75f, 1.0f);
    CHECK(!GlobalColorDirty);

    // One differing component rewrites the whole vector.
    SetGlobalColor(0.25f, 0.5f, 0.75f, 0.5f);
    CHECK(VecEq(GlobalColor, 0.25f, 0.5f, 0.75f, 0.5f));
    CHECK(GlobalColorDirty);

    // -0.0f == +0.0f counts as unchanged: the stored sign
    // bit survives and dirty stays clear (quirk).
    Reset();
    SetGlobalColor(-0.0f, 0.0f, -0.0f, 0.0f);
    CHECK(!GlobalColorDirty);
    CHECK(Bits(GlobalColor.arr[0]) == Bits(0.0f));
    CHECK(Bits(GlobalColor.arr[2]) == Bits(0.0f));

    // NaN counts as changed, every time (quirk): storing
    // NaN then setting the same NaN still flags dirty.
    Reset();
    SetGlobalColor(nan, 0.0f, 0.0f, 0.0f);
    CHECK(std::isnan(GlobalColor.arr[0]));
    CHECK(GlobalColorDirty);
    GlobalColorDirty = false;
    SetGlobalColor(nan, 0.0f, 0.0f, 0.0f);
    CHECK(GlobalColorDirty);

    // Infinities compare equal to themselves: second call
    // is a no-change.
    Reset();
    SetGlobalColor(inf, -inf, 0.0f, 1.0f);
    CHECK(GlobalColorDirty);
    GlobalColorDirty = false;
    SetGlobalColor(inf, -inf, 0.0f, 1.0f);
    CHECK(!GlobalColorDirty);

    // emu_SetAltRTContrast: mult gets w = 1, add gets
    // w = 0, usingGrading cleared.
    Reset();
    usingGrading = true;
    emu_SetAltRTContrast(1.5f, 2.5f, 3.5f, -0.5f, -1.5f, -2.5f);
    CHECK(VecEq(contrastMult, 1.5f, 2.5f, 3.5f, 1.0f));
    CHECK(VecEq(contrastAdd, -0.5f, -1.5f, -2.5f, 0.0f));
    CHECK(!usingGrading);

    // No-change call still clears usingGrading (quirk) and
    // leaves both vectors untouched.
    usingGrading = true;
    emu_SetAltRTContrast(1.5f, 2.5f, 3.5f, -0.5f, -1.5f, -2.5f);
    CHECK(!usingGrading);
    CHECK(VecEq(contrastMult, 1.5f, 2.5f, 3.5f, 1.0f));
    CHECK(VecEq(contrastAdd, -0.5f, -1.5f, -2.5f, 0.0f));

    // A w-only difference rewrites that vector (forced w
    // takes part in the check); the other is untouched.
    contrastMult.arr[3] = 0.25f;
    contrastAdd.arr[3] = -0.0f; // == 0.0f: no rewrite
    emu_SetAltRTContrast(1.5f, 2.5f, 3.5f, -0.5f, -1.5f, -2.5f);
    CHECK(Bits(contrastMult.arr[3]) == Bits(1.0f));
    CHECK(Bits(contrastAdd.arr[3]) == Bits(-0.0f));

    // NaN in either triple counts as changed and is stored.
    Reset();
    emu_SetAltRTContrast(nan, 1.0f, 1.0f, 0.0f, nan, 0.0f);
    CHECK(std::isnan(contrastMult.arr[0]));
    CHECK(Bits(contrastMult.arr[3]) == Bits(1.0f));
    CHECK(std::isnan(contrastAdd.arr[1]));
    CHECK(Bits(contrastAdd.arr[3]) == Bits(0.0f));

    // Mult-only change leaves add alone and vice versa.
    Reset();
    emu_SetAltRTContrast(2.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f);
    CHECK(VecEq(contrastMult, 2.0f, 1.0f, 1.0f, 1.0f));
    CHECK(VecEq(contrastAdd, 0.0f, 0.0f, 0.0f, 0.0f));
    emu_SetAltRTContrast(2.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.25f);
    CHECK(VecEq(contrastMult, 2.0f, 1.0f, 1.0f, 1.0f));
    CHECK(VecEq(contrastAdd, 0.0f, 0.0f, 0.25f, 0.0f));

    if (failures == 0)
        std::printf("test_rq_vector_template: all checks "
                    "passed\n");
    return failures ? 1 : 0;
}
