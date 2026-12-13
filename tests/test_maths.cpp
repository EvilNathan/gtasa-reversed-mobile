// Host tests for the Maths batch: CMaths::InitMathsTables,
// CMatrixSerialize::operator=, Invert x2, CCompressedMatrixNotAligned,
// CrossProduct, Multiply3x3 x2, operator*(CMatrix, CVector). No device.
// RwMatrixUpdate/Destroy are stubbed (RenderWare scope, see Matrix.h).
#include <cmath>
#include <cstdio>
#include <initializer_list>

#include "../source/game/Maths/Maths.h"

RwMatrixTag* RwMatrixUpdate(RwMatrixTag* matrix) { return matrix; }
int32 RwMatrixDestroy(RwMatrixTag*) { return 1; }

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

static bool Near(float a, float b, float eps = 1e-5f) {
    return std::fabs(a - b) < eps;
}
static bool NearVec(const CVector& v, float x, float y, float z,
                    float eps = 1e-5f) {
    return Near(v.x, x, eps) && Near(v.y, y, eps) && Near(v.z, z, eps);
}

int main() {
    // InitMathsTables: sinf(i * 2pi/256), exact step bits 0x3CC90FDB.
    {
        CHECK(CMaths::ms_SinTable[64] == 0.0f);  // .bss zero before init
        CMaths::InitMathsTables();
        constexpr float step = 0.02454369328916073f;
        for (int i : {0, 1, 17, 64, 128, 192, 255})
            CHECK(CMaths::ms_SinTable[i] ==
                  std::sin(static_cast<float>(i) * step));
        CHECK(Near(CMaths::ms_SinTable[64], 1.0f));
        CHECK(Near(CMaths::ms_SinTable[128], 0.0f));
        CHECK(Near(CMaths::ms_SinTable[192], -1.0f));
    }

    // CMatrixSerialize::operator=: 0x40 bytes copied, m_pRwMat zeroed,
    // m_owner preserved (quirk).
    {
        CMatrix m;
        m.SetRotateZ(0.3f);
        m.SetTranslate(1, 2, 3);
        m.pad1 = 7.0f;
        CMatrixSerialize s;
        s.m_pRwMat = 0xDEADBEEF;
        s.m_owner = true;
        CMatrixSerialize& ref = (s = m);
        CHECK(&ref == &s);
        CHECK(s.xx == m.xx && s.yy == m.yy && s.tx == 1 && s.tz == 3);
        CHECK(s.wx == 7.0f);  // pad copied too
        CHECK(s.m_pRwMat == 0);
        CHECK(s.m_owner == true);  // untouched quirk
    }

    // Invert: identity + translation, and round-trip on a rotation.
    {
        CMatrix m;
        m.SetUnity();
        m.SetTranslate(1, 2, 3);
        CMatrix inv = Invert(m);
        CHECK(inv.xx == 1 && inv.yy == 1 && inv.zz == 1);
        CHECK(inv.tx == -1 && inv.ty == -2 && inv.tz == -3);
        CHECK(inv.m_pRwMat == nullptr && inv.m_owner == 0);

        m.SetRotateZ(0.7f);
        m.SetTranslate(4, -5, 6);
        inv = Invert(m);
        const CVector p(1.5f, -2.5f, 3.5f);
        CHECK(NearVec(inv * (m * p), p.x, p.y, p.z, 1e-4f));
        CHECK(NearVec(m * (inv * p), p.x, p.y, p.z, 1e-4f));

        // Two-arg form: same result, out owner/pads untouched.
        CMatrix out;
        out.m_owner = 42;
        out.pad2 = 9.0f;
        CMatrix& ref = Invert(m, out);
        CHECK(&ref == &out);
        CHECK(out.xx == inv.xx && out.yx == inv.yx && out.tx == inv.tx &&
              out.ty == inv.ty && out.tz == inv.tz);
        CHECK(out.m_owner == 42 && out.pad2 == 9.0f);
    }

    // CrossProduct / Multiply3x3 / operator*.
    {
        CHECK(NearVec(CrossProduct(CVector(1, 0, 0), CVector(0, 1, 0)),
                      0, 0, 1));
        CHECK(NearVec(CrossProduct(CVector(1, 2, 3), CVector(4, 5, 6)),
                      -3, 6, -3));

        CMatrix m;  // rows (xx,xy,xz)=(1,2,3) (yx,yy,yz)=(4,5,6) (zx,zy,zz)=(7,8,9)
        m.xx = 1; m.xy = 2; m.xz = 3;
        m.yx = 4; m.yy = 5; m.yz = 6;
        m.zx = 7; m.zy = 8; m.zz = 9;
        m.tx = 10; m.ty = 20; m.tz = 30;
        const CVector v(1, 1, 1);
        CHECK(NearVec(Multiply3x3(m, v), 6, 15, 24));
        CHECK(NearVec(Multiply3x3(v, m), 12, 15, 18));  // column sums
        CHECK(NearVec(m * v, 16, 35, 54));              // + translation
    }

    // Compressed matrix: identity bytes, round-trip, truncation, NaN quirk.
    {
        CMatrix m;
        m.SetUnity();
        m.SetTranslate(1, 2, 3);
        CCompressedMatrixNotAligned c;
        c.CompressFromFullMatrix(m);
        CHECK(c.Matrix_xx == 127 && c.Matrix_yx == 0 && c.Matrix_zx == 0);
        CHECK(c.Matrix_xy == 0 && c.Matrix_yy == 127 && c.Matrix_zy == 0);
        CHECK(c.CoorX == 1 && c.CoorY == 2 && c.CoorZ == 3);

        CMatrix out;
        out.m_owner = 5;
        c.DecompressIntoFullMatrix(out);
        CHECK(Near(out.xx, 1) && Near(out.yy, 1) && Near(out.zz, 1));
        CHECK(Near(out.yx, 0) && Near(out.xy, 0) && Near(out.xz, 0));
        CHECK(out.tx == 1 && out.ty == 2 && out.tz == 3);
        CHECK(out.m_owner == 5);  // untouched

        // Rotation round-trip: orthonormal, close to original.
        m.SetRotateZ(0.5f);
        m.tx = -7; m.ty = 8; m.tz = 9;  // SetTranslate would reset rotation
        c.CompressFromFullMatrix(m);
        CHECK(c.Matrix_xx == static_cast<int8>(std::cos(0.5f) * 127.0f));
        c.DecompressIntoFullMatrix(out);
        CHECK(Near(out.xx, m.xx, 0.02f) && Near(out.yx, m.yx, 0.02f));
        CHECK(Near(out.xy, m.xy, 0.02f) && Near(out.yy, m.yy, 0.02f));
        CHECK(Near(out.zz, 1) && Near(out.xz, 0) && Near(out.yz, 0));
        const float lenR = std::sqrt(out.xx * out.xx + out.yx * out.yx +
                                     out.zx * out.zx);
        CHECK(Near(lenR, 1.0f, 1e-4f));
        CHECK(out.tx == -7 && out.ty == 8 && out.tz == 9);

        // Truncation, no clamp: 0.5*127=63.5 -> 63; 2.0*127=254 wraps.
        m.SetUnity();
        m.xx = 0.5f;
        m.yy = 2.0f;
        c.CompressFromFullMatrix(m);
        CHECK(c.Matrix_xx == 63);
        CHECK(c.Matrix_yy == static_cast<int8>(254));

        // Zero bytes: cross is zero, 1/0 -> NaN columns (quirk).
        CCompressedMatrixNotAligned zero;
        zero.DecompressIntoFullMatrix(out);
        CHECK(std::isnan(out.xz) && std::isnan(out.xx));
    }

    if (failures == 0)
        std::printf("test_maths: PASS\n");
    return failures == 0 ? 0 : 1;
}
