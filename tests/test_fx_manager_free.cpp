// Host tests for the Effects/fxManager.cpp free functions
// (FxManagerFree, reversed, not device-verified). The TU
// has no externals, so no stubs are needed.
#undef NDEBUG
#include "../source/game/Fx/FxManagerFree.h"

#include <cmath>
#include <cstdio>
#include <limits>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

static RwMatrixTag MakeMatrix() {
    RwMatrixTag m{};
    m.right = {1, 2, 3};
    m.flags = 0x80000000u;
    m.up = {4, 5, 6};
    m.pad1 = 0x11111111u;
    m.at = {7, 8, 9};
    m.pad2 = 0x22222222u;
    m.pos = {10, 11, 12};
    m.pad3 = 0x33333333u;
    return m;
}

static bool IsIdentityReset(const RwMatrixTag& m) {
    return m.right.x == 1 && m.right.y == 0 && m.right.z == 0 &&
           m.up.x == 0 && m.up.y == 1 && m.up.z == 0 &&
           m.at.x == 0 && m.at.y == 0 && m.at.z == 1 &&
           m.pos.x == 0 && m.pos.y == 0 && m.pos.z == 0 &&
           m.flags == (0x80000000u | 0x20003u) &&
           m.pad1 == 0x11111111u && m.pad2 == 0x22222222u &&
           m.pad3 == 0x33333333u;
}

int main() {
    // LogTestMatrix: no-op, any arguments.
    LogTestMatrix(nullptr, nullptr, 0);
    LogTestMatrix("a", "b", -12345);

    // Null matrix: no crash.
    TestMatrix(nullptr);

    // Ordinary in-range matrix: completely untouched,
    // including flags/pads and non-unit basis vectors.
    RwMatrixTag m = MakeMatrix();
    TestMatrix(&m);
    CHECK(m.right.x == 1 && m.right.z == 3 && m.up.y == 5 &&
          m.at.z == 9 && m.pos.x == 10 && m.pos.z == 12);
    CHECK(m.flags == 0x80000000u && m.pad1 == 0x11111111u &&
          m.pad2 == 0x22222222u && m.pad3 == 0x33333333u);

    // Bounds are inclusive on every checked component.
    m = MakeMatrix();
    m.right = {-70000.0f, 70000.0f, -70000.0f};
    m.up = {70000.0f, -70000.0f, 70000.0f};
    m.at = {-70000.0f, 70000.0f, -70000.0f};
    m.pos = {70000.0f, -70000.0f, 70000.0f};
    TestMatrix(&m);
    CHECK(m.right.x == -70000.0f && m.pos.z == 70000.0f);
    CHECK(m.flags == 0x80000000u);

    // Any single component out of range / NaN / inf, in
    // any of right/up/at/pos, resets the whole matrix.
    const float bad[] = {
        std::nextafter(70000.0f, 1e30f),
        std::nextafter(-70000.0f, -1e30f),
        std::numeric_limits<float>::quiet_NaN(),
        std::numeric_limits<float>::infinity(),
        -std::numeric_limits<float>::infinity(),
    };
    for (float value : bad) {
        for (int field = 0; field < 12; ++field) {
            m = MakeMatrix();
            float* fields[] = {&m.right.x, &m.right.y, &m.right.z,
                               &m.up.x,    &m.up.y,    &m.up.z,
                               &m.at.x,    &m.at.y,    &m.at.z,
                               &m.pos.x,   &m.pos.y,   &m.pos.z};
            *fields[field] = value;
            TestMatrix(&m);
            CHECK(IsIdentityReset(m));
        }
    }

    // Zero basis vectors are fixed per axis; the rest,
    // pos included, is preserved.
    m = MakeMatrix();
    m.right = {0, 0, 0};
    TestMatrix(&m);
    CHECK(m.right.x == 1 && m.right.y == 0 && m.right.z == 0);
    CHECK(m.up.x == 4 && m.at.x == 7 && m.pos.x == 10);
    CHECK(m.flags == 0x80000000u);

    m = MakeMatrix();
    m.up = {0, 0, 0};
    TestMatrix(&m);
    CHECK(m.up.x == 0 && m.up.y == 1 && m.up.z == 0);
    CHECK(m.right.x == 1 && m.right.y == 2 && m.pos.z == 12);

    m = MakeMatrix();
    m.at = {0, 0, 0};
    TestMatrix(&m);
    CHECK(m.at.x == 0 && m.at.y == 0 && m.at.z == 1);
    CHECK(m.right.z == 3 && m.up.z == 6 && m.pos.y == 11);

    // All-zero basis: identity basis, pos kept.
    m = MakeMatrix();
    m.right = m.up = m.at = {0, 0, 0};
    TestMatrix(&m);
    CHECK(m.right.x == 1 && m.up.y == 1 && m.at.z == 1);
    CHECK(m.pos.x == 10 && m.pos.y == 11 && m.pos.z == 12);
    CHECK(m.flags == 0x80000000u && m.pad3 == 0x33333333u);

    // -0.0 counts as zero and is overwritten with +0.0.
    m = MakeMatrix();
    m.right = {-0.0f, -0.0f, -0.0f};
    TestMatrix(&m);
    CHECK(m.right.x == 1 && !std::signbit(m.right.y) &&
          !std::signbit(m.right.z));

    // Zero pos alone is NOT fixed; a tiny nonzero axis is
    // not normalised either.
    m = MakeMatrix();
    m.pos = {0, 0, 0};
    m.right = {1e-30f, 0, 0};
    TestMatrix(&m);
    CHECK(m.pos.x == 0 && m.right.x == 1e-30f);
    CHECK(m.flags == 0x80000000u);

    if (failures == 0) {
        std::printf("test_fx_manager_free: all checks passed\n");
    }
    return failures ? 1 : 0;
}
