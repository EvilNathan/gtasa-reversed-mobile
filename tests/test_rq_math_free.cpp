// Host tests for RQMathFree (RWMBR/SDK/rq/RQMath.cpp):
// operator==/!= over RQMatrix. No externals to stub.
#include <cstdio>
#include <cstring>

#include "../source/game/Renderer/RQMathFree.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

static RQMatrix Filled(float base) {
    RQMatrix m;
    for (int i = 0; i < 16; ++i)
        m.arr[i] = base + static_cast<float>(i);
    return m;
}

int main() {
    RQMatrix a = Filled(1.0f);
    RQMatrix b = Filled(1.0f);
    CHECK(a == b);
    CHECK(!(a != b));
    CHECK(a == a);

    // Every one of the 16 floats participates.
    for (int i = 0; i < 16; ++i) {
        RQMatrix c = a;
        c.arr[i] += 1.0f;
        CHECK(a != c);
        CHECK(!(a == c));
    }

    // Quirk: dirty (0x40) and pad (0x41..0x43) ignored.
    RQMatrix d = a;
    d.dirty = !a.dirty;
    std::memset(reinterpret_cast<char*>(&d) + 0x41, 0xAB, 3);
    CHECK(a == d);
    CHECK(!(a != d));

    // Quirk: bitwise, so -0.0 != +0.0 ...
    RQMatrix e = a, f = a;
    e.arr[0] = 0.0f;
    f.arr[0] = -0.0f;
    CHECK(e != f);
    CHECK(!(e == f));

    // ... and a NaN equals a bit-identical NaN, but not a
    // NaN with a different payload.
    const uint32 nan1 = 0x7FC00001u, nan2 = 0x7FC00002u;
    RQMatrix g = a, h = a, i2 = a;
    std::memcpy(&g.arr[5], &nan1, 4);
    std::memcpy(&h.arr[5], &nan1, 4);
    std::memcpy(&i2.arr[5], &nan2, 4);
    CHECK(g == h);
    CHECK(g != i2);

    // Default-constructed matrices (identity, dirty) equal.
    CHECK(RQMatrix() == RQMatrix());
    CHECK(!(RQMatrix() != RQMatrix()));

    if (failures == 0)
        std::printf("test_rq_math_free: all checks passed\n");
    return failures ? 1 : 0;
}
