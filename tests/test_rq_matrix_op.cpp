// Host tests for RQMatrix::operator*= (reversed, NOT verified
// on device). The two externals it uses are stubbed weak here
// so the real definitions win when linked: operator==
// (0x268F9C, memcmp of the 16 floats only) and
// RQMatrix::Identity (0x85249C, identity arr, dirty = true).
// No libc/libm/std::/new/delete/vtable/typeinfo stubs.

#undef NDEBUG
#include "../source/game/Renderer/RQMatrixOp.h"

#include <cmath>
#include <cstdio>
#include <cstring>

// ---- weak stubs for the externals -------------------------------

__attribute__((weak)) bool operator==(const RQMatrix& a,
                                      const RQMatrix& b) {
    return std::memcmp(a.arr, b.arr, sizeof(float) * 16) == 0;
}

// Default ctor is identity arr + dirty = true, as in .data.
__attribute__((weak)) RQMatrix RQMatrix_Identity;

// ---- helpers ------------------------------------------------------

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

static RQMatrix Seq(float first) {
    RQMatrix m;
    for (int i = 0; i < 16; i++)
        m.arr[i] = first + (float)i;
    m.dirty = false;
    return m;
}

// Independent reference: out = a * b in f<row><col> terms,
// summed k = 0..3 (exact for the integer values used here).
static void RefMul(const RQMatrix& a, const RQMatrix& b,
                   float out[16]) {
    for (int col = 0; col < 4; col++)
        for (int row = 0; row < 4; row++) {
            float s = 0.0f;
            for (int k = 0; k < 4; k++)
                s += a.arr[k * 4 + row] * b.arr[col * 4 + k];
            out[col * 4 + row] = s;
        }
}

static bool ArrEq(const RQMatrix& m, const float want[16]) {
    return std::memcmp(m.arr, want, sizeof(float) * 16) == 0;
}

int main() {
    // Identity lhs: copies rhs floats only, dirty forced true,
    // rhs dirty/pad not copied, lhs pad untouched, returns lhs.
    {
        RQMatrix a; // identity, dirty = true
        a.dirty = false; // operator== ignores dirty: still shortcut
        unsigned char* pad = (unsigned char*)&a + 0x41;
        pad[0] = pad[1] = pad[2] = 0xAB;
        RQMatrix b = Seq(17.0f); // dirty = false
        unsigned char* bPad = (unsigned char*)&b + 0x41;
        bPad[0] = bPad[1] = bPad[2] = 0xCD;
        RQMatrix& r = RQMatrixOpMulAssign(&a, b);
        CHECK(&r == &a);
        CHECK(ArrEq(a, b.arr));
        CHECK(a.dirty == true);
        CHECK(b.dirty == false);
        CHECK(pad[0] == 0xAB && pad[1] == 0xAB && pad[2] == 0xAB);
    }

    // Identity lhs copies bitwise, including NaN payloads.
    {
        RQMatrix a;
        RQMatrix b = Seq(1.0f);
        uint32 nanBits = 0x7FC00001u;
        std::memcpy(&b.arr[5], &nanBits, 4);
        RQMatrixOpMulAssign(&a, b);
        uint32 got;
        std::memcpy(&got, &a.arr[5], 4);
        CHECK(got == nanBits);
    }

    // General product: a = 1..16, b = 17..32 (arr order).
    {
        RQMatrix a = Seq(1.0f);
        RQMatrix b = Seq(17.0f);
        float want[16];
        RefMul(a, b, want);
        CHECK(want[0] == 538.0f);   // 1*17 + 5*18 + 9*19 + 13*20
        CHECK(want[15] == 1240.0f); // 4*29 + 8*30 + 12*31 + 16*32
        RQMatrix& r = RQMatrixOpMulAssign(&a, b);
        CHECK(&r == &a);
        CHECK(ArrEq(a, want));
        CHECK(a.dirty == true);
        CHECK(b.dirty == false);
        CHECK(ArrEq(b, Seq(17.0f).arr));
    }

    // Self-multiply a *= a (inputs fully read before stores).
    {
        RQMatrix a = Seq(1.0f);
        float want[16];
        RefMul(a, a, want);
        RQMatrixOpMulAssign(&a, a);
        CHECK(ArrEq(a, want));
        CHECK(a.dirty == true);
    }

    // Quirk: no rhs-identity shortcut. a is not identity
    // (arr[0] = 2) and carries -0.0 at arr[1]; a *= Identity
    // still multiplies, turning -0.0 into +0.0.
    {
        RQMatrix a;
        a.arr[0] = 2.0f;
        a.arr[1] = -0.0f;
        a.dirty = false;
        RQMatrix id; // identity
        RQMatrixOpMulAssign(&a, id);
        CHECK(a.arr[0] == 2.0f);
        CHECK(a.arr[1] == 0.0f && !std::signbit(a.arr[1]));
        CHECK(a.dirty == true);
    }

    // Near-identity lhs (one float off) takes the multiply
    // path and still produces the exact product.
    {
        RQMatrix a;
        a.arr[15] = 3.0f;
        a.dirty = false;
        RQMatrix b = Seq(17.0f);
        float want[16];
        RefMul(a, b, want);
        RQMatrixOpMulAssign(&a, b);
        CHECK(ArrEq(a, want));
        CHECK(a.dirty == true);
    }

    if (failures == 0)
        std::printf("test_rq_matrix_op: all checks passed\n");
    return failures != 0;
}
