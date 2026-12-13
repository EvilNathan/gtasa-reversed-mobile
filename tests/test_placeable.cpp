// Host tests for CSimpleTransform + CPlaceable + matrix pool.
// No device. RwMatrixUpdate/Destroy stubbed (RenderWare in game).
#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>
#include <new>

#include "../source/game/Core/Placeable.h"

static int g_updateCalls = 0;
RwMatrixTag* RwMatrixUpdate(RwMatrixTag* matrix) {
    ++g_updateCalls;
    return matrix;
}
int32 RwMatrixDestroy(RwMatrixTag*) { return 1; }

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

static bool Near(float a, float b) { return std::fabs(a - b) < 1e-5f; }
static const float kPi = 3.14159265358979f;

int main() {
    // CSimpleTransform::UpdateMatrix / UpdateRwMatrix.
    {
        CSimpleTransform t;
        t.m_translate = CVector(1, 2, 3);
        t.m_heading = kPi / 2;
        CMatrix m;
        t.UpdateMatrix(&m);
        CHECK(Near(m.xx, 0) && Near(m.yx, 1) && Near(m.xy, -1) &&
              Near(m.yy, 0) && Near(m.zz, 1));
        CHECK(m.tx == 1 && m.ty == 2 && m.tz == 3);

        RwMatrixTag rw{};
        rw.flags = 0x1234;
        const int before = g_updateCalls;
        t.UpdateRwMatrix(&rw);
        CHECK(g_updateCalls == before + 1);
        CHECK(Near(rw.right.x, 0) && Near(rw.right.y, 1) &&
              rw.right.z == 0);
        CHECK(Near(rw.up.x, -1) && Near(rw.up.y, 0) && rw.up.z == 0);
        CHECK(rw.at.x == 0 && rw.at.y == 0 && rw.at.z == 1);
        CHECK(rw.pos.x == 1 && rw.pos.y == 2 && rw.pos.z == 3);
        CHECK(rw.flags == 0x1234);  // untouched
    }

    // CSimpleTransform::Invert, incl. heading 0 sign check and the
    // aliasing quirk (x stored before y reads translate.x).
    {
        CSimpleTransform t, inv;
        t.m_translate = CVector(2, 3, 4);
        t.m_heading = 0;
        inv.Invert(t);
        CHECK(inv.m_translate.x == -2 && inv.m_translate.y == -3 &&
              inv.m_translate.z == -4 && inv.m_heading == 0);

        t.m_heading = kPi / 2;
        inv.Invert(t);
        CHECK(Near(inv.m_translate.x, -3) && Near(inv.m_translate.y, 2));
        CHECK(Near(inv.m_heading, -kPi / 2));
        // Inverting the inverse restores the original.
        CSimpleTransform back;
        back.Invert(inv);
        CHECK(Near(back.m_translate.x, 2) && Near(back.m_translate.y, 3) &&
              Near(back.m_heading, kPi / 2));

        CSimpleTransform self;
        self.m_translate = CVector(2, 3, 4);
        self.m_heading = kPi / 2;
        self.Invert(self);  // quirk: y uses the new x (-3), not 2
        CHECK(Near(self.m_translate.x, -3) && Near(self.m_translate.y, -3));
    }

    // Pool lifecycle with a small pool (Init directly; the real
    // InitMatrixArray uses 900, checked at the end).
    gMatrixList.Init(2);
    CHECK(gMatrixList.GetNumFree() == 2 && gMatrixList.GetNumUsed1() == 0 &&
          gMatrixList.GetNumUsed2() == 0);
    {
        CPlaceable a, b, c;
        CHECK(a.m_pMat == nullptr && a.m_transform.m_heading == 0);
        a.AllocateMatrix();
        b.AllocateMatrix();
        CHECK(a.m_pMat && b.m_pMat && a.m_pMat != b.m_pMat);
        CHECK(gMatrixList.GetNumFree() == 0 &&
              gMatrixList.GetNumUsed1() == 2);
        CHECK(a.m_pMat->xx == 1 && a.m_pMat->tx == 0);  // SetUnity

        // AllocateMatrix on an existing matrix re-SetUnity's it.
        a.m_pMat->tx = 9;
        a.AllocateMatrix();
        CHECK(a.m_pMat->tx == 0);
        CHECK(gMatrixList.GetNumUsed1() == 2);

        // Steal: free list empty, c takes a's matrix (list1 tail);
        // a folds back to a simple transform.
        a.m_pMat->SetRotateZOnly(0.5f);
        a.m_pMat->tx = 10; a.m_pMat->ty = 20; a.m_pMat->tz = 30;
        c.AllocateMatrix();
        CHECK(a.m_pMat == nullptr);
        CHECK(a.m_transform.m_translate.x == 10 &&
              a.m_transform.m_translate.y == 20 &&
              a.m_transform.m_translate.z == 30);
        CHECK(Near(a.m_transform.m_heading, 0.5f));
        CHECK(c.m_pMat && c.m_pMat->tx == 0);  // SetUnity after steal
        CHECK(gMatrixList.GetNumUsed1() == 2 &&
              gMatrixList.GetNumFree() == 0);

        // RemoveMatrix extracts and frees.
        b.m_pMat->SetRotateZOnly(-0.25f);
        b.m_pMat->tx = 1; b.m_pMat->ty = 2; b.m_pMat->tz = 3;
        b.RemoveMatrix();
        CHECK(b.m_pMat == nullptr && Near(b.m_transform.m_heading, -0.25f));
        CHECK(gMatrixList.GetNumFree() == 1 &&
              gMatrixList.GetNumUsed1() == 1);
        c.RemoveMatrix();
    }
    CHECK(gMatrixList.GetNumFree() == 2);

    // SetMatrix: zz == 1 stays simple, zz != 1 allocates, existing
    // matrix is overwritten.
    {
        CPlaceable p;
        CMatrix m;
        m.SetRotateZOnly(0.75f);
        m.tx = 4; m.ty = 5; m.tz = 6;
        p.SetMatrix(m);
        CHECK(p.m_pMat == nullptr);
        CHECK(p.m_transform.m_translate.x == 4 &&
              Near(p.m_transform.m_heading, 0.75f));

        m.zz = 0.999999f;  // not exactly 1: forces allocation
        p.SetMatrix(m);
        CHECK(p.m_pMat && p.m_pMat->zz == 0.999999f && p.m_pMat->tx == 4);

        CMatrix m2;
        m2.SetUnity();
        m2.tx = 42;
        p.SetMatrix(m2);
        CHECK(p.m_pMat->tx == 42 && gMatrixList.GetNumUsed1() == 1);
        p.RemoveMatrix();
    }

    // Static allocation: existing matrix moves to list2 WITHOUT
    // SetUnity; FreeStaticMatrix moves to list1 and keeps m_pMat.
    {
        CPlaceable s;
        s.AllocateStaticMatrix();
        CHECK(s.m_pMat && gMatrixList.GetNumUsed2() == 1 &&
              gMatrixList.GetNumUsed1() == 0);
        s.m_pMat->tx = 7;
        s.AllocateStaticMatrix();  // already static: move only
        CHECK(s.m_pMat->tx == 7 && gMatrixList.GetNumUsed2() == 1);
        s.FreeStaticMatrix();
        CHECK(s.m_pMat != nullptr);  // quirk: not cleared
        CHECK(gMatrixList.GetNumUsed1() == 1 &&
              gMatrixList.GetNumUsed2() == 0);
        s.AllocateStaticMatrix();  // back to list2, still no unity
        CHECK(s.m_pMat->tx == 7 && gMatrixList.GetNumUsed2() == 1);
        s.RemoveMatrix();
        CHECK(gMatrixList.GetNumFree() == 2);
    }

    // IsWithinArea: transform pos, matrix pos, reversed bounds,
    // inclusive edges, NaN.
    {
        CPlaceable p;
        p.m_transform.m_translate = CVector(5, 5, 5);
        CHECK(p.IsWithinArea(0, 0, 10, 10));
        CHECK(p.IsWithinArea(10, 10, 0, 0));   // reversed
        CHECK(p.IsWithinArea(5, 5, 5, 5));     // inclusive edge
        CHECK(!p.IsWithinArea(6, 0, 10, 10));
        CHECK(p.IsWithinArea(0, 0, 0, 10, 10, 10));
        CHECK(!p.IsWithinArea(0, 0, 6, 10, 10, 10));
        p.AllocateMatrix();
        p.m_pMat->tx = 100; p.m_pMat->ty = 5; p.m_pMat->tz = 5;
        CHECK(!p.IsWithinArea(0, 0, 10, 10));  // matrix pos wins
        CHECK(p.IsWithinArea(90, 0, 110, 10));
        p.RemoveMatrix();
        p.m_transform.m_translate.x =
            std::numeric_limits<float>::quiet_NaN();
        CHECK(!p.IsWithinArea(0, 0, 10, 10));
    }

    // Destructor: frees matrix, decrements numMatrices, leaves
    // m_pMat at gDummyMatrix (also when it held no matrix).
    {
        numMatrices = 5;
        alignas(CPlaceable) char buf[sizeof(CPlaceable)];
        CPlaceable* p = new (buf) CPlaceable;
        p->AllocateMatrix();
        p->~CPlaceable();
        CMatrix* afterP;
        std::memcpy(&afterP, buf + offsetof(CPlaceable, m_pMat),
                    sizeof(afterP)); // post-dtor read via buffer
        CHECK(afterP == &gDummyMatrix);
        CHECK(numMatrices == 4);
        CHECK(gMatrixList.GetNumFree() == 2);

        CPlaceable* q = new (buf) CPlaceable;
        q->~CPlaceable();
        CMatrix* afterQ;
        std::memcpy(&afterQ, buf + offsetof(CPlaceable, m_pMat),
                    sizeof(afterQ));
        CHECK(afterQ == &gDummyMatrix);
        CHECK(numMatrices == 4);  // no matrix held: no decrement

        CPlaceable* r = new CPlaceable;  // deleting dtor path
        r->AllocateMatrix();
        delete r;
        CHECK(numMatrices == 3);
        CHECK(gMatrixList.GetNumFree() == 2);
    }
    gMatrixList.Shutdown();
    CHECK(gMatrixList.m_pStore == nullptr);

    // Real entry points: 900-slot pool.
    CPlaceable::InitMatrixArray();
    CHECK(gMatrixList.GetNumFree() == 900);
    {
        CPlaceable p;
        p.AllocateMatrix();
        CHECK(gMatrixList.GetNumUsed1() == 1 &&
              gMatrixList.GetNumFree() == 899);
        p.RemoveMatrix();
    }
    CPlaceable::ShutdownMatrixArray();
    CHECK(gMatrixList.m_pStore == nullptr);

    if (failures == 0)
        std::printf("test_placeable: all checks passed\n");
    return failures ? 1 : 0;
}
