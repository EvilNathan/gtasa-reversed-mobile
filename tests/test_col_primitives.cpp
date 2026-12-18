// Host tests for the collision primitives. No device, no game process.
#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>
#include <new>

#include "../source/game/Collision/ColPrimitives.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

static bool Near(float a, float b) { return std::fabs(a - b) < 1e-5f; }
static bool VecNear(const CVector& v, float x, float y, float z) {
    return Near(v.x, x) && Near(v.y, y) && Near(v.z, z);
}

int main() {
    // CBox::Set + Recalc (inverted components swap, ordered stay).
    {
        CBox box;
        box.Set(CVector(5.0f, -1.0f, 3.0f), CVector(1.0f, 2.0f, 3.0f));
        box.Recalc();
        CHECK(VecNear(box.m_vecMin, 1.0f, -1.0f, 3.0f));
        CHECK(VecNear(box.m_vecMax, 5.0f, 2.0f, 3.0f));
        // NaN quirk: no swap; b.le is taken for unordered
        // (Z=0, N=0, V=1; TERAMATI 0x39C1D0).
        const float nan = std::numeric_limits<float>::quiet_NaN();
        box.Set(CVector(nan, 0.0f, 0.0f), CVector(7.0f, 0.0f, 0.0f));
        box.Recalc();
        CHECK(std::isnan(box.m_vecMin.x) && box.m_vecMax.x == 7.0f);
    }

    // CColBox::Set + operator= (data bytes copied, return *this).
    {
        CColBox a, b;
        a.Set(CVector(0, 0, 0), CVector(1, 2, 3), 10, 20, 30);
        CHECK(&(b = a) == &b);
        CHECK(VecNear(b.m_vecMax, 1, 2, 3));
        CHECK(b.m_data.m_nSurfaceType == 10 &&
              b.m_data.m_nPieceType == 20 && b.m_data.m_lighting == 30);
    }

    // CColLine ctor/Set leave pads untouched (placement on 0xFF).
    {
        alignas(CColLine) unsigned char buf[sizeof(CColLine)];
        std::memset(buf, 0xFF, sizeof(buf));
        CColLine* line = new (buf) CColLine(CVector(1, 2, 3),
                                            CVector(4, 5, 6));
        CHECK(VecNear(line->m_vecStart, 1, 2, 3));
        CHECK(VecNear(line->m_vecEnd, 4, 5, 6));
        CHECK(line->m_pad == 0xFFFFFFFFu && line->m_pad2 == 0xFFFFFFFFu);
        line->Set(CVector(7, 8, 9), CVector(10, 11, 12));
        CHECK(VecNear(line->m_vecStart, 7, 8, 9));
        CHECK(line->m_pad == 0xFFFFFFFFu);
        line->~CColLine();
    }

    // CBoundingBox: inverted unit box, sphere radius untouched.
    {
        alignas(CBoundingBox) unsigned char buf[sizeof(CBoundingBox)];
        std::memset(buf, 0xFF, sizeof(buf));
        CBoundingBox* bb = new (buf) CBoundingBox();
        CHECK(VecNear(bb->m_boxBound.m_vecMin, 1, 1, 1));
        CHECK(VecNear(bb->m_boxBound.m_vecMax, -1, -1, -1));
        unsigned char radiusBytes[4];
        std::memcpy(radiusBytes, &bb->m_sphereBound.m_fRadius, 4);
        CHECK(radiusBytes[0] == 0xFF && radiusBytes[3] == 0xFF);
        bb->~CBoundingBox();
    }

    // CColPoint::operator= copies all but pad/pad2.
    {
        CColPoint a, b;
        a.m_vecPosition = CVector(1, 2, 3);
        a.pad = 111.0f;
        a.m_vecNormal = CVector(0, 0, 1);
        a.pad2 = 222.0f;
        a.m_dataA = ColData{1, 2, 3};
        a.m_dataB = ColData{4, 5, 6};
        a.m_fDepth = 0.5f;
        b.pad = 999.0f;
        b.pad2 = 888.0f;
        CHECK(&(b = a) == &b);
        CHECK(VecNear(b.m_vecPosition, 1, 2, 3));
        CHECK(VecNear(b.m_vecNormal, 0, 0, 1));
        CHECK(b.pad == 999.0f && b.pad2 == 888.0f); // not copied
        CHECK(b.m_dataA.m_nSurfaceType == 1 && b.m_dataA.m_lighting == 3);
        CHECK(b.m_dataB.m_nSurfaceType == 4 && b.m_dataB.m_lighting == 6);
        CHECK(b.m_fDepth == 0.5f);
    }

    // CSphere / CColSphere / CColDisk Set.
    {
        CSphere s;
        s.Set(2.5f, CVector(1, 2, 3));
        CHECK(s.m_fRadius == 2.5f && VecNear(s.m_vecCentre, 1, 2, 3));
        CColDisk d;
        d.Set(3.0f, CVector(0, 0, 0), CVector(0, 0, 1), 0.25f, 7, 8, 9);
        CHECK(d.m_fRadius == 3.0f && VecNear(d.m_vecThickness, 0, 0, 1));
        CHECK(d.m_fThickness == 0.25f);
        CHECK(d.m_data.m_nSurfaceType == 7 && d.m_data.m_lighting == 9);
    }

    // Sphere at origin, r=1 for the intersect tests.
    CColSphere sphere;
    sphere.Set(1.0f, CVector(0, 0, 0), 0, 0, 0);

    // IntersectRay: through, tangent, miss (outputs untouched),
    // behind-start quirk, unnormalised dir scales t.
    {
        CVector nearP, farP;
        CHECK(sphere.IntersectRay(CVector(-3, 0, 0), CVector(1, 0, 0),
                                  nearP, farP));
        CHECK(VecNear(nearP, -1, 0, 0) && VecNear(farP, 1, 0, 0));
        CHECK(sphere.IntersectRay(CVector(-3, 1, 0), CVector(1, 0, 0),
                                  nearP, farP));
        CHECK(VecNear(nearP, 0, 1, 0) && VecNear(farP, 0, 1, 0));
        nearP = CVector(9, 9, 9);
        farP = CVector(8, 8, 8);
        CHECK(!sphere.IntersectRay(CVector(-3, 2, 0), CVector(1, 0, 0),
                                   nearP, farP));
        CHECK(VecNear(nearP, 9, 9, 9) && VecNear(farP, 8, 8, 8));
        // No t >= 0 check: sphere behind start still hits.
        CHECK(sphere.IntersectRay(CVector(3, 0, 0), CVector(1, 0, 0),
                                  nearP, farP));
        CHECK(VecNear(nearP, -1, 0, 0) && VecNear(farP, 1, 0, 0));
        // dir not normalised but a=1 is assumed (quirk): |dir|=2
        // gives b=-12, c=8, roots (12-+sqrt(112))/2, wrong points.
        CHECK(sphere.IntersectRay(CVector(-3, 0, 0), CVector(2, 0, 0),
                                  nearP, farP));
        CHECK(VecNear(nearP, -1.583005f, 0, 0));
        CHECK(VecNear(farP, 19.583005f, 0, 0));
    }

    // IntersectEdge: through, start inside, end inside, miss,
    // segment short of sphere, segment past sphere, zero-length.
    {
        CVector nearP, farP;
        CHECK(sphere.IntersectEdge(CVector(-3, 0, 0), CVector(3, 0, 0),
                                   nearP, farP));
        CHECK(VecNear(nearP, -1, 0, 0) && VecNear(farP, 1, 0, 0));
        CHECK(sphere.IntersectEdge(CVector(0, 0, 0), CVector(3, 0, 0),
                                   nearP, farP));
        CHECK(VecNear(nearP, 0, 0, 0) && VecNear(farP, 1, 0, 0));
        CHECK(sphere.IntersectEdge(CVector(-3, 0, 0), CVector(0, 0, 0),
                                   nearP, farP));
        CHECK(VecNear(nearP, -1, 0, 0) && VecNear(farP, 0, 0, 0));
        nearP = CVector(9, 9, 9);
        farP = CVector(8, 8, 8);
        CHECK(!sphere.IntersectEdge(CVector(-3, 2, 0), CVector(3, 2, 0),
                                    nearP, farP));
        CHECK(VecNear(nearP, 9, 9, 9) && VecNear(farP, 8, 8, 8));
        CHECK(!sphere.IntersectEdge(CVector(-3, 0, 0), CVector(-2, 0, 0),
                                    nearP, farP)); // stops short
        CHECK(!sphere.IntersectEdge(CVector(2, 0, 0), CVector(3, 0, 0),
                                    nearP, farP)); // starts past
        // Zero-length edge at centre: Normalise quirk edge=(1,0,0),
        // length 0, still reports hit with both points = start.
        CHECK(sphere.IntersectEdge(CVector(0, 0, 0), CVector(0, 0, 0),
                                   nearP, farP));
        CHECK(VecNear(nearP, 0, 0, 0) && VecNear(farP, 0, 0, 0));
    }

    // IntersectPoint / IntersectSphere: strict <, boundary misses.
    {
        CHECK(sphere.IntersectPoint(CVector(0.5f, 0, 0)));
        CHECK(!sphere.IntersectPoint(CVector(1, 0, 0)));
        CHECK(!sphere.IntersectPoint(CVector(2, 0, 0)));
        CColSphere other;
        other.Set(1.0f, CVector(1.5f, 0, 0), 0, 0, 0);
        CHECK(sphere.IntersectSphere(other));
        other.Set(1.0f, CVector(2, 0, 0), 0, 0, 0);
        CHECK(!sphere.IntersectSphere(other)); // touching exactly
        other.Set(1.0f, CVector(3, 0, 0), 0, 0, 0);
        CHECK(!sphere.IntersectSphere(other));
    }

    if (failures == 0) {
        std::printf("all col primitive tests passed\n");
        return 0;
    }
    std::printf("%d check(s) failed\n", failures);
    return 1;
}
