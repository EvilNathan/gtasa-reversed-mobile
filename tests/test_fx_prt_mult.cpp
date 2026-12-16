// Host tests for FxPrtMult_c (Fx/FxPrtMult.cpp). No device,
// no game process. The class has no base class and no
// external calls (all three bodies are plain float stores),
// so there are no weak stubs at all — nothing reversed
// elsewhere to stub, no unreversed base. No
// libc/libm/std::/new/delete or vtable/typeinfo stubs, and
// no vptr assertions (the class has no vtable).
#undef NDEBUG
#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>
#include <new>

#include "../source/game/Fx/FxPrtMult.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

static bool AllEqual(const FxPrtMult_c& m, float v) {
    return m.m_red == v && m.m_green == v && m.m_blue == v &&
           m.m_alpha == v && m.m_size == v && m.m_rot == v &&
           m.m_life == v;
}

static bool BitsEqual(float a, float b) {
    uint32 ua, ub;
    std::memcpy(&ua, &a, sizeof(ua));
    std::memcpy(&ub, &b, sizeof(ub));
    return ua == ub;
}

int main() {
    // Default ctor: every multiplier is exactly 1.0f
    // (0x3F800000), including m_rot and m_life (quirk).
    {
        FxPrtMult_c m;
        CHECK(AllEqual(m, 1.0f));
        CHECK(BitsEqual(m.m_red, 1.0f) && BitsEqual(m.m_life, 1.0f));
    }

    // Default ctor overwrites pre-filled storage completely:
    // no member is left uninitialised.
    {
        alignas(FxPrtMult_c) uint8 buf[sizeof(FxPrtMult_c)];
        std::memset(buf, 0xAB, sizeof(buf));
        void* storage = buf;
        __asm__ volatile("" : "+r"(storage) :: "memory");
        FxPrtMult_c* m = ::new (storage) FxPrtMult_c;
        __asm__ volatile("" : "+r"(storage) :: "memory");
        CHECK(AllEqual(*m, 1.0f));
        m->~FxPrtMult_c();
    }

    // 7-float ctor: arguments land in member order
    // (red, green, blue, alpha, size, rot, life).
    {
        FxPrtMult_c m(0.1f, 0.2f, 0.3f, 0.4f, 2.0f, -1.5f, 3.25f);
        CHECK(m.m_red == 0.1f && m.m_green == 0.2f &&
              m.m_blue == 0.3f && m.m_alpha == 0.4f &&
              m.m_size == 2.0f && m.m_rot == -1.5f &&
              m.m_life == 3.25f);
    }

    // SetUp overwrites every member of a default-constructed
    // object, same order as the ctor.
    {
        FxPrtMult_c m;
        m.SetUp(1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f, 7.0f);
        CHECK(m.m_red == 1.0f && m.m_green == 2.0f &&
              m.m_blue == 3.0f && m.m_alpha == 4.0f &&
              m.m_size == 5.0f && m.m_rot == 6.0f &&
              m.m_life == 7.0f);

        // A second SetUp replaces, never accumulates.
        m.SetUp(0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f);
        CHECK(AllEqual(m, 0.5f));
    }

    // No clamping/validation (quirk): zero, negative, huge,
    // NaN and infinite values pass through bit-exactly in
    // both the ctor and SetUp.
    {
        const float nan = std::numeric_limits<float>::quiet_NaN();
        const float inf = std::numeric_limits<float>::infinity();
        FxPrtMult_c m(0.0f, -0.0f, -2.5f, 100.0f, nan, inf, -inf);
        CHECK(BitsEqual(m.m_red, 0.0f));
        CHECK(BitsEqual(m.m_green, -0.0f)); // sign bit kept
        CHECK(m.m_blue == -2.5f && m.m_alpha == 100.0f);
        CHECK(std::isnan(m.m_size));
        CHECK(m.m_rot == inf && m.m_life == -inf);

        FxPrtMult_c n;
        n.SetUp(nan, inf, -inf, -1.0f, 0.0f, -0.0f, 1e30f);
        CHECK(std::isnan(n.m_red));
        CHECK(n.m_green == inf && n.m_blue == -inf);
        CHECK(n.m_alpha == -1.0f && BitsEqual(n.m_size, 0.0f));
        CHECK(BitsEqual(n.m_rot, -0.0f) && n.m_life == 1e30f);
    }

    // Copy is a plain 0x1C-byte copy (trivially copyable, no
    // copy ctor symbol in the original).
    {
        FxPrtMult_c a(0.1f, 0.2f, 0.3f, 0.4f, 0.5f, 0.6f, 0.7f);
        FxPrtMult_c b = a;
        CHECK(std::memcmp(&a, &b, sizeof(a)) == 0);
        FxPrtMult_c c;
        c = a;
        CHECK(std::memcmp(&a, &c, sizeof(a)) == 0);
        // Mutating the copy leaves the original alone.
        b.SetUp(9.0f, 9.0f, 9.0f, 9.0f, 9.0f, 9.0f, 9.0f);
        CHECK(a.m_red == 0.1f && a.m_life == 0.7f);
    }

    if (failures == 0)
        std::printf("test_fx_prt_mult: all checks passed\n");
    return failures ? 1 : 0;
}
