#include "CarCtrlFree.h"

#include <cmath>
#include <cstddef>

#include "../Collision/ColPrimitives.h" // CColPoint

// CarCtrlFree — reimplemented from the arm64 disassembly of
// the locked target build (SHA-256 12527bfd...c6af11),
// functions at 0x3B36D4, 0x3BD1A4 and 0x3BD2F0. Status:
// reversed, NOT yet verified on device. Claims are TERAMATI
// unless marked INFERENSI / BELUM TERBUKTI. Quirks are kept
// as-is and noted where they look like original bugs.
//
// CWorld / CCollision are declared minimally with their
// original mangled names rather than including World.h /
// Collision.h next to CarCtrl.h (dedupe is the coordinator's,
// same practice as VehicleFree.cpp). Note the existing
// Collision.cpp body of Test2DLineAgainst2DLine treats its
// 2nd/4th points as absolute; the original disassembly
// (0x39E2BC) treats them as deltas, which is what the
// arguments below assume — flagged for the coordinator, not
// fixed here (out of scope). The compiler may merge each
// cosf/sinf pair into sincosf (ulp-level, accepted precedent).

class CCollision {
public:
    // 0x39E2BC. (x2,y2) and (x4,y4) are deltas (TERAMATI).
    static bool Test2DLineAgainst2DLine(float x1, float y1,
                                        float x2, float y2,
                                        float x3, float y3,
                                        float x4, float y4);
};

class CWorld {
public:
    // 0x508C7C.
    static bool ProcessLineOfSight(const CVector& start,
                                   const CVector& end,
                                   CColPoint& colPoint,
                                   CEntity*& entity,
                                   bool buildings, bool vehicles,
                                   bool peds, bool objects,
                                   bool dummies,
                                   bool seeThrough,
                                   bool shootThrough, bool extra);
};

namespace {

// Partial CPlane view: only the fields these functions touch
// (offsets TERAMATI from the disassembly; canonical layout in
// Vehicles/Plane.h, size 0xC68, and Core/Physical.h
// m_vecMoveSpeed +0x68). m_pMat->t is at matrix +0x30
// (Maths/Matrix.h), reached raw here.
struct CPlaneView {
    uint8 pad00[0x08];
    CVector m_transformPos; // 0x08 (CSimpleTransform translate)
    uint8 pad14[0x04];
    void* m_pMat;           // 0x18
    uint8 pad20[0x48];
    CVector m_vecMoveSpeed; // 0x68
};
VALIDATE_OFFSET(CPlaneView, m_transformPos, 0x08);
VALIDATE_OFFSET(CPlaneView, m_pMat, 0x18);
VALIDATE_OFFSET(CPlaneView, m_vecMoveSpeed, 0x68);

template <typename T>
T& At(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) +
                                 offset);
}

} // namespace

// 0x3B36D4
bool TestForThisAngle(float angle, CVector* p0, CVector* p1,
                      CVector* p2, CVector* p3, CVector* p4,
                      CVector* p5, CVector* p6, CVector* p7,
                      float f1, float f2, float f3, bool swap) {
    // fmsub order TERAMATI: f1 - cos(angle)*f3, then *100.
    float dx = (f1 - cosf(angle) * f3) * 100.0f;
    float dy = (f2 - sinf(angle) * f3) * 100.0f;
    CVector* seg[4];
    CVector* quad[4];
    if (swap) {
        dx = -dx;
        dy = -dy;
        seg[0] = p4; seg[1] = p5; seg[2] = p6; seg[3] = p7;
        quad[0] = p0; quad[1] = p1; quad[2] = p2; quad[3] = p3;
    } else {
        seg[0] = p0; seg[1] = p1; seg[2] = p2; seg[3] = p3;
        quad[0] = p4; quad[1] = p5; quad[2] = p6; quad[3] = p7;
    }
    for (int32 q = 0; q < 2; q++) {
        const float ax = quad[q * 2]->x;
        const float ay = quad[q * 2]->y;
        const float bx = ax + quad[q * 2 + 1]->x;
        const float by = ay + quad[q * 2 + 1]->y;
        const float cx = ax + dx;
        const float cy = ay + dy;
        const float ex = bx + dx;
        const float ey = by + dy;
        const float px[4] = {ax, bx, cx, ex};
        const float py[4] = {ay, by, cy, ey};
        const float qx[4] = {bx - ax, cx - bx, ex - cx, ax - ex};
        const float qy[4] = {by - ay, cy - by, ey - cy, ay - ey};
        for (int32 s = 0; s < 2; s++) {
            for (int32 e = 0; e < 4; e++) {
                // The original re-reads the segment vectors
                // for every test (TERAMATI); the quad corners
                // are read once per quad.
                if (CCollision::Test2DLineAgainst2DLine(
                        seg[s * 2]->x, seg[s * 2]->y,
                        seg[s * 2 + 1]->x, seg[s * 2 + 1]->y,
                        px[e], py[e], qx[e], qy[e]))
                    return true;
            }
        }
    }
    return false;
}

// 0x3BD1A4
bool FindHeightForVerticalAngle(CPlane* pPlane, float vertical,
                                float dir, float* pHeight) {
    CPlaneView& plane = *reinterpret_cast<CPlaneView*>(pPlane);
    const CVector& pos =
        plane.m_pMat
            ? At<CVector>(plane.m_pMat, 0x30)
            : plane.m_transformPos;
    const CVector start(
        pos.x + plane.m_vecMoveSpeed.x * 50.0f,
        pos.y + plane.m_vecMoveSpeed.y * 50.0f,
        pos.z + plane.m_vecMoveSpeed.z * 50.0f);
    CVector flat(cosf(dir), sinf(dir), 0.0f);
    flat.Normalise();
    const float cosV = cosf(vertical);
    const float sinV = sinf(vertical);
    // fmadd order TERAMATI, including the dead 0.0f term the
    // original adds to the x/y components.
    const CVector end(
        start.x + (cosV * flat.x + sinV * 0.0f) * 200.0f,
        start.y + (cosV * flat.y + sinV * 0.0f) * 200.0f,
        start.z + (cosV * flat.z + sinV) * 200.0f);
    CColPoint colPoint;
    CEntity* entity;
    if (!CWorld::ProcessLineOfSight(start, end, colPoint, entity,
                                    true, false, false, false,
                                    false, false, false, true))
        return false;
    *pHeight = colPoint.m_vecPosition.z;
    return true;
}

// 0x3BD2F0
float FindFlightHeight(CPlane* pPlane, float dir) {
    float height;
    // Quirk kept: a hit looking ~6 deg up means "blocked",
    // reported as 100000 regardless of the actual height.
    if (FindHeightForVerticalAngle(pPlane, 0x1.aceeap-4f, dir,
                                   &height))
        return 100000.0f;
    float best = 0.0f;
    if (FindHeightForVerticalAngle(pPlane, 0x1.aceeap-5f, dir,
                                   &height))
        best = std::fmax(height, 0.0f);
    if (FindHeightForVerticalAngle(pPlane, 0.0f, dir, &height))
        best = std::fmax(best, height);
    if (FindHeightForVerticalAngle(pPlane, -0x1.657186p-2f, dir,
                                   &height))
        best = std::fmax(best, height);
    if (FindHeightForVerticalAngle(pPlane, -0x1.657186p-1f, dir,
                                   &height))
        best = std::fmax(best, height);
    if (FindHeightForVerticalAngle(pPlane, -0x1.0c1524p+0f, dir,
                                   &height))
        best = std::fmax(best, height);
    return best;
}
