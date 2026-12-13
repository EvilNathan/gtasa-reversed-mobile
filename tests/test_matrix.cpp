// Host tests for CMatrix + CVector::FromMultiply/3X3. No device.
// RwMatrixUpdate/Destroy are stubbed here (counting calls); in the
// game they are RenderWare functions at 0x27E218 / 0x27F220.
#include <cmath>
#include <cstdio>
#include <initializer_list>

#include "../source/game/Core/Vector.h"
#include "../source/game/Maths/Matrix.h"
#include "../source/game/Maths/Quaternion.h"

static int g_updateCalls = 0;
static int g_destroyCalls = 0;
static RwMatrixTag* g_lastUpdated = nullptr;
static RwMatrixTag* g_lastDestroyed = nullptr;

RwMatrixTag* RwMatrixUpdate(RwMatrixTag* matrix) {
    ++g_updateCalls;
    g_lastUpdated = matrix;
    return matrix;
}
int32 RwMatrixDestroy(RwMatrixTag* matrix) {
    ++g_destroyCalls;
    g_lastDestroyed = matrix;
    return 1;
}

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

static bool Near(float a, float b) { return std::fabs(a - b) < 1e-5f; }

static bool IsIdentity3x3(const CMatrix& m) {
    return Near(m.xx, 1) && Near(m.yx, 0) && Near(m.zx, 0) &&
           Near(m.xy, 0) && Near(m.yy, 1) && Near(m.zy, 0) &&
           Near(m.xz, 0) && Near(m.yz, 0) && Near(m.zz, 1);
}

int main() {
    // SetUnity / ResetOrientation / SetTranslate / SetScale.
    {
        CMatrix m;
        m.SetTranslate(1, 2, 3);
        CHECK(IsIdentity3x3(m) && m.tx == 1 && m.ty == 2 && m.tz == 3);
        m.SetRotateZOnly(0.5f);
        CHECK(m.tx == 1 && m.tz == 3);  // Only keeps translation
        m.ResetOrientation();
        CHECK(IsIdentity3x3(m) && m.tx == 1);
        m.SetUnity();
        CHECK(IsIdentity3x3(m) && m.tx == 0 && m.ty == 0 && m.tz == 0);
        m.SetScale(2, 3, 4);
        CHECK(m.xx == 2 && m.yy == 3 && m.zz == 4 && m.tx == 0);
        m.SetScale(5);
        CHECK(m.xx == 5 && m.yy == 5 && m.zz == 5);
        m.SetTranslateOnly(7, 8, 9);
        CHECK(m.xx == 5 && m.tx == 7 && m.ty == 8 && m.tz == 9);
    }

    // SetRotateX/Y/Z sign patterns (90 degrees).
    {
        const float h = 1.5707964f;
        CMatrix m;
        m.SetTranslate(1, 1, 1);
        m.SetRotateX(h);
        CHECK(Near(m.yy, 0) && Near(m.zy, 1) && Near(m.yz, -1) &&
              Near(m.zz, 0) && m.tx == 0);
        m.SetRotateY(h);
        CHECK(Near(m.xx, 0) && Near(m.xz, 1) && Near(m.zx, -1) &&
              Near(m.zz, 0) && Near(m.yy, 1));
        m.SetRotateZ(h);
        CHECK(Near(m.xx, 0) && Near(m.yx, 1) && Near(m.xy, -1) &&
              Near(m.yy, 0) && Near(m.zz, 1));
        // Quirk (TERAMATI): SetRotate(0,0,0) is diag(-1,1,1), not
        // identity — xx = sy*sx*sz - cy*cz.
        m.SetRotate(0, 0, 0);
        CHECK(Near(m.xx, -1) && Near(m.yy, 1) && Near(m.zz, 1) &&
              m.tx == 0);
    }

    // SetRotate(quaternion) matches CQuaternion::Get, keeps t.
    {
        CMatrix m;
        m.SetTranslate(4, 5, 6);
        m.SetRotate(CQuaternion(0, 0, 0.7071068f, 0.7071068f));
        CHECK(Near(m.xx, 0) && Near(m.yx, 1) && Near(m.xy, -1) &&
              Near(m.yy, 0) && Near(m.zz, 1));
        CHECK(m.tx == 4 && m.ty == 5 && m.tz == 6);
    }

    // RotateX/Y/Z quirk: angle 0 is NOT identity (TERAMATI).
    {
        CMatrix m;
        m.SetUnity();
        m.RotateX(0);
        CHECK(Near(m.yy, -1) && Near(m.zz, 1) && Near(m.xx, 1));
        m.SetUnity();
        m.RotateY(0);
        CHECK(Near(m.xx, 1) && Near(m.zz, -1) && Near(m.yy, 1));
        m.SetUnity();
        m.RotateZ(0);
        CHECK(Near(m.xx, -1) && Near(m.yy, 1) && Near(m.zz, 1));
        // Rotate(0,0,0) IS identity.
        m.SetTranslate(1, 2, 3);
        m.Rotate(0, 0, 0);
        CHECK(IsIdentity3x3(m) && m.tx == 1 && m.ty == 2 && m.tz == 3);
    }

    // Rotate(x,y,z) on identity equals the coefficient matrix;
    // spot-check against SetRotate entries with the sign flips
    // transcribed from the disassembly.
    {
        CMatrix r, s;
        r.SetUnity();
        r.Rotate(0.3f, -0.2f, 0.5f);
        s.SetRotate(0.3f, -0.2f, 0.5f);
        CHECK(Near(r.xx, -s.xx) && Near(r.yx, s.yx) && Near(r.zx, -s.zx));
        CHECK(Near(r.xy, -s.xy) && Near(r.yy, s.yy) && Near(r.zy, -s.zy));
        CHECK(Near(r.xz, s.xz) && Near(r.yz, s.yz) && Near(r.zz, s.zz));
    }

    // FromMultiply / FromMultiply3X3.
    {
        CMatrix m;
        m.SetRotateZ(1.5707964f);
        m.SetTranslateOnly(10, 20, 30);
        CVector out;
        out.FromMultiply(m, CVector(1, 0, 0));
        CHECK(Near(out.x, 10) && Near(out.y, 21) && Near(out.z, 30));
        out.FromMultiply3X3(m, CVector(1, 0, 0));
        CHECK(Near(out.x, 0) && Near(out.y, 1) && Near(out.z, 0));
        out.FromMultiply(m, CVector(0, 1, 0));
        CHECK(Near(out.x, 9) && Near(out.y, 20));
    }

    // Copy ctor / operator= / CopyOnlyMatrix / operator+=.
    {
        RwMatrixTag rw{};
        CMatrix a;
        a.SetTranslate(1, 2, 3);
        a.pad1 = 42;
        a.AttachRW(&rw, false);
        CMatrix b(a);
        CHECK(b.tx == 1 && b.pad1 == 42);
        CHECK(b.m_pRwMat == nullptr && b.m_owner == 0);
        CMatrix c;
        c = a;
        CHECK(c.tx == 1 && c.m_pRwMat == nullptr);
        // operator= pushes into attached RW matrix + update call.
        CMatrix d;
        RwMatrixTag rw2{};
        d.AttachRW(&rw2, false);
        const int before = g_updateCalls;
        d = a;
        CHECK(g_updateCalls == before + 1 && g_lastUpdated == &rw2);
        CHECK(rw2.pos.x == 1 && rw2.right.x == 1);
        CHECK(d.m_pRwMat == &rw2);  // destination attachment kept
        // CopyOnlyMatrix: no RW push.
        CMatrix e;
        e.AttachRW(&rw2, false);
        const int before2 = g_updateCalls;
        e.CopyOnlyMatrix(a);
        CHECK(g_updateCalls == before2 && e.tx == 1);
        // operator+= element-wise, no RW push.
        e += a;
        CHECK(g_updateCalls == before2 && e.tx == 2 && e.xx == 2);
    }

    // Serialize ctor / operator=.
    {
        CMatrixSerialize s;
        s.xx = 2; s.yy = 3; s.zz = 4; s.tx = 5; s.wx = 9;
        s.m_pRwMat = 0x1234; s.m_owner = true;
        CMatrix m(s);
        CHECK(m.xx == 2 && m.yy == 3 && m.tx == 5 && m.pad1 == 9);
        CHECK(m.m_pRwMat == nullptr && m.m_owner == 0);
        CMatrix n;
        n = s;
        CHECK(n.zz == 4 && n.pad1 == 9);
    }

    // Rw ctor / Attach / AttachRW / Detach / Update / UpdateRW /
    // UpdateMatrix / UpdateRwMatrix / CopyToRwMatrix / dtor.
    {
        RwMatrixTag rw{};
        rw.right = {1, 0, 0}; rw.up = {0, 1, 0}; rw.at = {0, 0, 1};
        rw.pos = {7, 8, 9}; rw.flags = 0xDEADBEEF;
        {
            CMatrix m(&rw, true);
            CHECK(m.tx == 7 && m.m_pRwMat == &rw && m.m_owner == 1);
            const int dBefore = g_destroyCalls;
            m.Detach();
            CHECK(g_destroyCalls == dBefore + 1 &&
                  g_lastDestroyed == &rw);
            CHECK(m.m_pRwMat == nullptr);
            CHECK(m.m_owner == 1);  // quirk: owner flag not cleared
        }
        // dtor after Detach: pointer null, no second destroy.
        CHECK(g_destroyCalls == 1);
        {
            CMatrix m;
            m.SetTranslate(1, 2, 3);
            const int uBefore = g_updateCalls;
            m.AttachRW(&rw, false);  // pushes out
            CHECK(g_updateCalls == uBefore + 1 && rw.pos.x == 1);
            CHECK(rw.flags == 0xDEADBEEF);  // flags slot untouched
            rw.pos = {10, 11, 12};
            m.Update();  // pulls in
            CHECK(m.tx == 10 && m.ty == 11 && m.tz == 12);
            m.SetTranslateOnly(20, 21, 22);
            m.UpdateRW();
            CHECK(rw.pos.x == 20 && g_lastUpdated == &rw);
            RwMatrixTag rw3{};
            m.UpdateRwMatrix(&rw3);
            CHECK(rw3.pos.y == 21 && g_lastUpdated == &rw3);
            CHECK(m.CopyToRwMatrix(&rw3) == &rw3);
            rw3.pos = {30, 31, 32};
            m.UpdateMatrix(&rw3);
            CHECK(m.tx == 30);
            CHECK(m.m_pRwMat == &rw);  // UpdateMatrix doesn't attach
            // Attach pulls in and destroys previously owned.
            RwMatrixTag rw4{};
            rw4.right = {1, 0, 0}; rw4.up = {0, 1, 0};
            rw4.at = {0, 0, 1}; rw4.pos = {40, 41, 42};
            m.Attach(&rw4, true);  // old not owned: no destroy
            CHECK(g_destroyCalls == 1 && m.tx == 40);
            RwMatrixTag rw5{};
            rw5.right = {1, 0, 0}; rw5.up = {0, 1, 0};
            rw5.at = {0, 0, 1}; rw5.pos = {50, 51, 52};
            m.Attach(&rw5, false);  // rw4 owned: destroyed
            CHECK(g_destroyCalls == 2 && g_lastDestroyed == &rw4);
            CHECK(m.tx == 50 && m.m_owner == 0);
            // AttachRW(nullptr) just detaches.
            m.AttachRW(nullptr, false);
            CHECK(m.m_pRwMat == nullptr);
            m.UpdateRW();  // no-op, must not crash
        }
        // Owner dtor destroys exactly once.
        {
            CMatrix m(&rw, true);
        }
        CHECK(g_destroyCalls == 3 && g_lastDestroyed == &rw);
    }

    // Reorthogonalise: scaled/sheared basis becomes orthonormal,
    // translation untouched.
    {
        CMatrix m;
        m.SetRotate(0.3f, -0.2f, 0.5f);
        m.SetTranslateOnly(1, 2, 3);
        m.xx *= 2; m.yx *= 2; m.zx *= 2;   // scale right column
        m.xy += 0.1f;                        // shear up column
        m.Reorthogonalise();
        const float rLen = std::sqrt(m.xx * m.xx + m.yx * m.yx +
                                     m.zx * m.zx);
        const float uLen = std::sqrt(m.xy * m.xy + m.yy * m.yy +
                                     m.zy * m.zy);
        const float aLen = std::sqrt(m.xz * m.xz + m.yz * m.yz +
                                     m.zz * m.zz);
        CHECK(Near(rLen, 1) && Near(uLen, 1) && Near(aLen, 1));
        CHECK(Near(m.xx * m.xy + m.yx * m.yy + m.zx * m.zy, 0));
        CHECK(Near(m.xx * m.xz + m.yx * m.yz + m.zx * m.zz, 0));
        CHECK(m.tx == 1 && m.tz == 3);
    }

    // Reorthogonalise quirk: identity maps to zz=-1 (at :=
    // cross(up, right) flips the at column), right/up unchanged.
    {
        CMatrix m;
        m.SetUnity();
        m.Reorthogonalise();
        CHECK(Near(m.xx, 1) && Near(m.yy, 1) && Near(m.zz, -1));
    }

    // ForceUpVector: argument becomes at column, basis rebuilt
    // from old up column, no normalisation.
    {
        CMatrix m;
        m.SetUnity();
        m.ForceUpVector(CVector(0, 0, 2));
        CHECK(m.xz == 0 && m.yz == 0 && m.zz == 2);
        // right = cross((0,0,2), up=(0,1,0)) = (-2,0,0)
        CHECK(Near(m.xx, -2) && Near(m.yx, 0) && Near(m.zx, 0));
        // up = cross(right, at) = (0,4,0)
        CHECK(Near(m.xy, 0) && Near(m.yy, 4) && Near(m.zy, 0));
    }

    // CheckIntegrity: empty, changes nothing.
    {
        CMatrix m;
        m.SetTranslate(1, 2, 3);
        m.CheckIntegrity();
        CHECK(m.tx == 1 && IsIdentity3x3(m));
    }

    // Euler roundtrip for every order value 0..31 (bits beyond
    // the five used are ignored by both directions).
    for (int order = 0; order < 32; ++order) {
        CMatrix m;
        m.SetTranslate(9, 9, 9);
        m.ConvertFromEulerAngles(0.3f, -0.4f, 0.9f, order);
        CHECK(m.tx == 9);  // translation untouched
        float a, b, c;
        m.ConvertToEulerAngles(a, b, c, order);
        CMatrix back;
        back.ConvertFromEulerAngles(a, b, c, order);
        const float orig[9] = {m.xx, m.yx, m.zx, m.xy, m.yy,
                               m.zy, m.xz, m.yz, m.zz};
        const float got[9] = {back.xx, back.yx, back.zx, back.xy,
                              back.yy, back.zy, back.xz, back.yz,
                              back.zz};
        bool same = true;
        for (int i = 0; i < 9; ++i) same = same && Near(orig[i], got[i]);
        if (!same)
            std::printf("euler order %d: a=%f b=%f c=%f\n", order, a, b, c);
        CHECK(same);
    }
    // Euler identity, a few orders.
    for (int order : {0, 1, 2, 4, 8, 16, 21}) {
        CMatrix m;
        m.SetUnity();
        float a = 1, b = 1, c = 1;
        m.ConvertToEulerAngles(a, b, c, order);
        CHECK(Near(a, 0) && Near(b, 0) && Near(c, 0));
    }

    // Euler singular path (cy <= epsilon): c forced to 0, matrix
    // still roundtrips.
    {
        CMatrix m;
        m.ConvertFromEulerAngles(0.3f, 1.5707964f, 0.9f, 0);
        float a, b, c;
        m.ConvertToEulerAngles(a, b, c, 0);
        CHECK(c == 0.0f);
        CMatrix back;
        back.ConvertFromEulerAngles(a, b, c, 0);
        CHECK(Near(back.xx, m.xx) && Near(back.yy, m.yy) &&
              Near(back.zz, m.zz) && Near(back.xy, m.xy) &&
              Near(back.yz, m.yz));
    }

    if (failures == 0) {
        std::printf("all matrix tests passed\n");
        return 0;
    }
    std::printf("%d check(s) failed\n", failures);
    return 1;
}
