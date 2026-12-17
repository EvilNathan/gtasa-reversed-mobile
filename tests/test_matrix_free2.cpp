// Host tests for MatrixFree2 (CMatrix operator* / operator+).
// Build:
//   g++ -std=c++17 -Wall -Wextra -O2 -Isource
//       tests/test_matrix_free2.cpp
//       source/game/Maths/MatrixFree2.cpp
//       -o /tmp/test_matrix_free2
// CMatrix copy ctor/dtor (already reversed in Matrix.cpp) are
// weak stubs in case NRVO does not elide them; nothing else is
// stubbed. No libc/libm/std::/vtable stubs.
#include "../source/game/Maths/MatrixFree2.h"

#include <cmath>
#include <cstdio>
#include <cstring>

#define WEAK __attribute__((weak))
// Approximation of the reversed copy ctor (0x40-byte copy +
// m_pRwMat/m_owner) and empty-ish dtor, only for link safety.
WEAK CMatrix::CMatrix(const CMatrix& o) {
    std::memcpy(static_cast<void*>(this), &o, sizeof(*this));
}
WEAK CMatrix::~CMatrix() {}

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);   \
            failures++;                                                 \
        }                                                               \
    } while (0)
static bool Near(float a, float b) { return std::fabs(a - b) < 1e-5f; }

// Distinct value per slot: xx=1 yx=2 zx=3 / xy=4 yy=5 zy=6 /
// xz=7 yz=8 zz=9 / tx=10 ty=11 tz=12, pads/owner poisoned.
static CMatrix Make(float base) {
    CMatrix m;
    m.xx = base + 1;  m.yx = base + 2;  m.zx = base + 3;
    m.xy = base + 4;  m.yy = base + 5;  m.zy = base + 6;
    m.xz = base + 7;  m.yz = base + 8;  m.zz = base + 9;
    m.tx = base + 10; m.ty = base + 11; m.tz = base + 12;
    m.pad1 = m.pad2 = m.pad3 = m.pad4 = 999.0f;
    m.m_pRwMat = reinterpret_cast<RwMatrixTag*>(uintptr_t(0x1234));
    m.m_owner = 7;
    return m;
}
static void CheckClean(const CMatrix& r) {
    // Result owner/RW pointer zeroed; pads 0 here (unwritten /
    // uninitialised in the original, never summed).
    CHECK(r.m_pRwMat == nullptr);
    CHECK(r.m_owner == 0);
    CHECK(r.pad1 == 0 && r.pad2 == 0 && r.pad3 == 0 && r.pad4 == 0);
}

int main() {
    const CMatrix a = Make(0);    // 1..12
    const CMatrix b = Make(100);  // 101..112

    // operator+: element-wise 12 floats, inputs untouched.
    {
        const CMatrix r = a + b;
        CHECK(Near(r.xx, 102) && Near(r.yx, 104) && Near(r.zx, 106));
        CHECK(Near(r.xy, 108) && Near(r.yy, 110) && Near(r.zy, 112));
        CHECK(Near(r.xz, 114) && Near(r.yz, 116) && Near(r.zz, 118));
        CHECK(Near(r.tx, 120) && Near(r.ty, 122) && Near(r.tz, 124));
        CheckClean(r);
        CHECK(a.xx == 1 && a.m_owner == 7 && b.tx == 110);
        const CMatrix z = a + Make(-0.0f);
        CHECK(Near(z.xx, a.xx + 1) && Near(z.tz, a.tz + 12));
    }

    // operator*: composition (a*b) v == a (b v). Spot values
    // from a=1..12, b=101..112:
    // xx = 4*102 + 1*101 + 7*103 = 1230
    // yy = 5*105 + 2*104 + 8*106 = 1581
    // zz = 6*108 + 3*107 + 9*109 = 1950
    // tx = 10 + (4*111 + 1*110 + 7*112) = 1348
    // tz = 12 + (6*111 + 3*110 + 9*112) = 2016
    {
        const CMatrix r = a * b;
        CHECK(Near(r.xx, 1230) && Near(r.yy, 1581) && Near(r.zz, 1950));
        CHECK(Near(r.tx, 1348) && Near(r.tz, 2016));
        // Full cross-check against row-dot-column definition.
        CHECK(Near(r.yx, a.yx * b.xx + a.yy * b.yx + a.yz * b.zx));
        CHECK(Near(r.zx, a.zx * b.xx + a.zy * b.yx + a.zz * b.zx));
        CHECK(Near(r.xy, a.xx * b.xy + a.xy * b.yy + a.xz * b.zy));
        CHECK(Near(r.zy, a.zx * b.xy + a.zy * b.yy + a.zz * b.zy));
        CHECK(Near(r.xz, a.xx * b.xz + a.xy * b.yz + a.xz * b.zz));
        CHECK(Near(r.yz, a.yx * b.xz + a.yy * b.yz + a.yz * b.zz));
        CHECK(Near(r.ty, a.ty + a.yx * b.tx + a.yy * b.ty + a.yz * b.tz));
        CheckClean(r);
        // Not commutative, inputs untouched.
        const CMatrix s = b * a;
        CHECK(!Near(s.xx, r.xx));
        CHECK(a.xx == 1 && b.xx == 101 && a.pad1 == 999.0f);
    }

    // Identity: I * b == b (12 floats), a * I == a.
    {
        CMatrix id;
        id.xx = id.yy = id.zz = 1.0f;
        const CMatrix l = id * b;
        const CMatrix r = a * id;
        CHECK(Near(l.xx, b.xx) && Near(l.zy, b.zy) && Near(l.tx, b.tx));
        CHECK(Near(r.xx, a.xx) && Near(r.yz, a.yz) && Near(r.tz, a.tz));
        CheckClean(l);
        CheckClean(r);
    }

    std::printf(failures ? "%d FAILURES\n" : "ALL PASS\n", failures);
    return failures != 0;
}
