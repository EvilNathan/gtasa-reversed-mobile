// Host tests for the Control/carctrl.cpp free functions
// (CarCtrlFree, reversed, not device-verified). Weak stubs
// for the already-reversed externals
// (CCollision::Test2DLineAgainst2DLine with the original
// delta semantics from 0x39E2BC, CWorld::ProcessLineOfSight
// scripted, CVector::Normalise with its zero quirk). No
// libc/libm/std::/new/delete/vtable/typeinfo stubs: cosf,
// sinf and fmax are the real ones. The plane is a raw buffer
// reached by the TERAMATI offsets, so no constructor or
// vptr is involved.

#undef NDEBUG
#include "../source/game/Core/CarCtrlFree.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

static bool Near(float a, float b) {
    return std::fabs(a - b) < 1e-4f;
}
template <typename T>
static T& At(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) +
                                 offset);
}

// ---- weak stubs: reversed externals ----
// Original semantics (0x39E2BC): segments (x1,y1)+t*(x2,y2)
// and (x3,y3)+t*(x4,y4); touching/collinear counts.
static int32 ctlLineCalls;
static float ctlLineArgs[16][8];
__attribute__((weak)) bool stubTest2DLine(float x1, float y1,
                                          float x2, float y2,
                                          float x3, float y3,
                                          float x4, float y4)
    asm("_ZN10CCollision23Test2DLineAgainst2DLineEffffffff");
__attribute__((weak)) bool stubTest2DLine(float x1, float y1,
                                          float x2, float y2,
                                          float x3, float y3,
                                          float x4, float y4) {
    if (ctlLineCalls < 16) {
        float* a = ctlLineArgs[ctlLineCalls];
        a[0] = x1; a[1] = y1; a[2] = x2; a[3] = y2;
        a[4] = x3; a[5] = y3; a[6] = x4; a[7] = y4;
    }
    ctlLineCalls++;
    auto cross = [](float ax, float ay, float bx, float by) {
        return ax * by - ay * bx;
    };
    if (cross(x3 - x1, y3 - y1, x2, y2) *
            cross(x3 + x4 - x1, y3 + y4 - y1, x2, y2) >
        0.0f)
        return false;
    if (cross(x1 - x3, y1 - y3, x4, y4) *
            cross(x1 + x2 - x3, y1 + y2 - y3, x4, y4) >
        0.0f)
        return false;
    return true;
}

static int32 ctlLosCalls;
static float ctlLosStart[8][3], ctlLosEnd[8][3];
static bool ctlLosBools[8][8];
static bool ctlLosHit[8];
static float ctlLosZ[8];
__attribute__((weak)) bool stubProcessLineOfSight(
    const CVector& start, const CVector& end, void* colPoint,
    void*& entity, bool b0, bool b1, bool b2, bool b3, bool b4,
    bool b5, bool b6, bool b7)
    asm("_ZN6CWorld18ProcessLineOfSightERK7CVectorS2_R9CColPointRP7CEntitybbbbbbbb");
__attribute__((weak)) bool stubProcessLineOfSight(
    const CVector& start, const CVector& end, void* colPoint,
    void*& entity, bool b0, bool b1, bool b2, bool b3, bool b4,
    bool b5, bool b6, bool b7) {
    const int32 i = ctlLosCalls < 8 ? ctlLosCalls : 7;
    ctlLosStart[i][0] = start.x;
    ctlLosStart[i][1] = start.y;
    ctlLosStart[i][2] = start.z;
    ctlLosEnd[i][0] = end.x;
    ctlLosEnd[i][1] = end.y;
    ctlLosEnd[i][2] = end.z;
    bool bools[8] = {b0, b1, b2, b3, b4, b5, b6, b7};
    std::memcpy(ctlLosBools[i], bools, sizeof(bools));
    entity = nullptr;
    const bool hit = ctlLosHit[i];
    if (hit)
        At<float>(colPoint, 0x8) = ctlLosZ[i]; // position.z
    ctlLosCalls++;
    return hit;
}

__attribute__((weak)) void stubNormalise(CVector* v)
    asm("_ZN7CVector9NormaliseEv");
__attribute__((weak)) void stubNormalise(CVector* v) {
    const float magSq = v->y * v->y + v->x * v->x + v->z * v->z;
    if (magSq <= 0.0f) {
        v->x = 1.0f;
        return;
    }
    const float inv = 1.0f / std::sqrt(magSq);
    v->x *= inv;
    v->y *= inv;
    v->z *= inv;
}

static void ResetStubs() {
    ctlLineCalls = 0;
    ctlLosCalls = 0;
    std::memset(ctlLosHit, 0, sizeof(ctlLosHit));
    std::memset(ctlLosZ, 0, sizeof(ctlLosZ));
}

int main() {
    // ---- TestForThisAngle ----
    // angle 0, f1=1, f2=f3=0 => d=(100,0). Quad1 rectangle
    // (0,0)-(0,10)-(100,0)-(100,10); quad2 far away.
    {
        ResetStubs();
        CVector seg0(-10, 5, 99), seg1(20, 0, 99);
        CVector seg2(500, 500, 0), seg3(1, 0, 0);
        CVector q0(0, 0, 0), q1(0, 10, 0);
        CVector q2(1000, 1000, 0), q3(0, 10, 0);
        // Segment 0 crosses edge A->B at (0,5): first test hits.
        CHECK(TestForThisAngle(0.0f, &seg0, &seg1, &seg2, &seg3,
                               &q0, &q1, &q2, &q3, 1.0f, 0.0f,
                               0.0f, false));
        CHECK(ctlLineCalls == 1);
        CHECK(Near(ctlLineArgs[0][4], 0) &&
              Near(ctlLineArgs[0][5], 0) &&
              Near(ctlLineArgs[0][6], 0) &&
              Near(ctlLineArgs[0][7], 10));
    }
    {
        ResetStubs();
        CVector seg0(-10, 5, 0), seg1(5, 0, 0); // stops short
        CVector seg2(500, 500, 0), seg3(1, 0, 0);
        CVector q0(0, 0, 0), q1(0, 10, 0);
        CVector q2(1000, 1000, 0), q3(0, 10, 0);
        CHECK(!TestForThisAngle(0.0f, &seg0, &seg1, &seg2, &seg3,
                                &q0, &q1, &q2, &q3, 1.0f, 0.0f,
                                0.0f, false));
        CHECK(ctlLineCalls == 16);
    }
    {
        // Only quad2 is hit, by segment 0 on its first edge:
        // 8 misses on quad1, then hit.
        ResetStubs();
        CVector seg0(990, 1005, 0), seg1(20, 0, 0);
        CVector seg2(500, 500, 0), seg3(1, 0, 0);
        CVector q0(0, 0, 0), q1(0, 10, 0);
        CVector q2(1000, 1000, 0), q3(0, 10, 0);
        CHECK(TestForThisAngle(0.0f, &seg0, &seg1, &seg2, &seg3,
                               &q0, &q1, &q2, &q3, 1.0f, 0.0f,
                               0.0f, false));
        CHECK(ctlLineCalls == 9);
    }
    {
        // Delta formula + edge order, recorded from a full
        // miss: angle 0, f1=2, f2=3, f3=1 => d=(100,300).
        // Call 3 is edge C->D: C=(100,300), delta (0,10).
        ResetStubs();
        CVector seg0(-500, -500, 0), seg1(1, 0, 0);
        CVector seg2(-600, -600, 0), seg3(1, 0, 0);
        CVector q0(0, 0, 0), q1(0, 10, 0);
        CVector q2(1000, 1000, 0), q3(0, 10, 0);
        CHECK(!TestForThisAngle(0.0f, &seg0, &seg1, &seg2, &seg3,
                                &q0, &q1, &q2, &q3, 2.0f, 3.0f,
                                1.0f, false));
        CHECK(ctlLineCalls == 16);
        CHECK(Near(ctlLineArgs[2][4], 100) &&
              Near(ctlLineArgs[2][5], 300) &&
              Near(ctlLineArgs[2][6], 0) &&
              Near(ctlLineArgs[2][7], 10));
        // Call 5 is segment 1 against edge A->B again.
        CHECK(Near(ctlLineArgs[4][0], -600) &&
              Near(ctlLineArgs[4][4], 0) &&
              Near(ctlLineArgs[4][5], 0));
    }
    {
        // swap=true: quads come from p0..p3, segments from
        // p4..p7, and d is negated: C=(-100,-300).
        ResetStubs();
        CVector q0(0, 0, 0), q1(0, 10, 0);
        CVector q2(1000, 1000, 0), q3(0, 10, 0);
        CVector seg0(-500, -500, 0), seg1(1, 0, 0);
        CVector seg2(-600, -600, 0), seg3(1, 0, 0);
        CHECK(!TestForThisAngle(0.0f, &q0, &q1, &q2, &q3, &seg0,
                                &seg1, &seg2, &seg3, 2.0f, 3.0f,
                                1.0f, true));
        CHECK(ctlLineCalls == 16);
        CHECK(Near(ctlLineArgs[0][0], -500));
        CHECK(Near(ctlLineArgs[2][4], -100) &&
              Near(ctlLineArgs[2][5], -300));
    }

    // ---- FindHeightForVerticalAngle ----
    alignas(16) char planeBuf[0xC68];
    alignas(16) char matBuf[0x50];
    std::memset(planeBuf, 0, sizeof(planeBuf));
    std::memset(matBuf, 0, sizeof(matBuf));
    CPlane* plane = reinterpret_cast<CPlane*>(planeBuf);
    // Simple-transform position (no matrix), move speed +0x68.
    At<float>(planeBuf, 0x08) = 10.0f;
    At<float>(planeBuf, 0x0C) = 20.0f;
    At<float>(planeBuf, 0x10) = 30.0f;
    At<float>(planeBuf, 0x68) = 1.0f;
    At<float>(planeBuf, 0x6C) = 2.0f;
    At<float>(planeBuf, 0x70) = 3.0f;
    {
        ResetStubs();
        ctlLosHit[0] = true;
        ctlLosZ[0] = 77.0f;
        float height = -1.0f;
        // vertical=dir=0: start=pos+vel*50=(60,120,180),
        // end=start+(200,0,0).
        CHECK(FindHeightForVerticalAngle(plane, 0.0f, 0.0f,
                                         &height));
        CHECK(Near(height, 77.0f));
        CHECK(ctlLosCalls == 1);
        CHECK(Near(ctlLosStart[0][0], 60) &&
              Near(ctlLosStart[0][1], 120) &&
              Near(ctlLosStart[0][2], 180));
        CHECK(Near(ctlLosEnd[0][0], 260) &&
              Near(ctlLosEnd[0][1], 120) &&
              Near(ctlLosEnd[0][2], 180));
        const bool want[8] = {true, false, false, false,
                              false, false, false, true};
        CHECK(std::memcmp(ctlLosBools[0], want, sizeof(want)) ==
              0);
    }
    {
        // Matrix position wins over the simple transform;
        // vertical=pi/2 casts straight up; miss leaves
        // *pHeight untouched.
        ResetStubs();
        At<float>(matBuf, 0x30) = 1.0f;
        At<float>(matBuf, 0x34) = 2.0f;
        At<float>(matBuf, 0x38) = 3.0f;
        At<void*>(planeBuf, 0x18) = matBuf;
        float height = 42.0f;
        CHECK(!FindHeightForVerticalAngle(
            plane, 1.5707963f, 0.0f, &height));
        CHECK(Near(height, 42.0f));
        CHECK(Near(ctlLosStart[0][0], 51) &&
              Near(ctlLosStart[0][1], 102) &&
              Near(ctlLosStart[0][2], 153));
        CHECK(Near(ctlLosEnd[0][0], 51) &&
              Near(ctlLosEnd[0][1], 102) &&
              Near(ctlLosEnd[0][2], 353));
        At<void*>(planeBuf, 0x18) = nullptr;
    }

    // ---- FindFlightHeight ----
    {
        // First probe hit: 100000 immediately, one cast.
        ResetStubs();
        ctlLosHit[0] = true;
        ctlLosZ[0] = 5.0f;
        CHECK(Near(FindFlightHeight(plane, 0.0f), 100000.0f));
        CHECK(ctlLosCalls == 1);
        // Direction z of the cast is sin(~6 deg)*200.
        CHECK(Near(ctlLosEnd[0][2] - ctlLosStart[0][2],
                   std::sin(0x1.aceeap-4f) * 200.0f));
    }
    {
        // All miss: 0 after six casts, vertical angles in
        // order ~3, 0, -20, -40, -60 deg after the first.
        ResetStubs();
        CHECK(Near(FindFlightHeight(plane, 0.0f), 0.0f));
        CHECK(ctlLosCalls == 6);
        const float wantSin[6] = {
            std::sin(0x1.aceeap-4f), std::sin(0x1.aceeap-5f),
            0.0f, std::sin(-0x1.657186p-2f),
            std::sin(-0x1.657186p-1f),
            std::sin(-0x1.0c1524p+0f)};
        for (int32 i = 0; i < 6; i++)
            CHECK(Near(ctlLosEnd[i][2] - ctlLosStart[i][2],
                       wantSin[i] * 200.0f));
    }
    {
        // Max of later hits, clamped below by 0: probe2 hit
        // at -5 counts as 0, then 30, 10, miss, 20 => 30.
        ResetStubs();
        ctlLosHit[1] = true; ctlLosZ[1] = -5.0f;
        ctlLosHit[2] = true; ctlLosZ[2] = 30.0f;
        ctlLosHit[3] = true; ctlLosZ[3] = 10.0f;
        ctlLosHit[5] = true; ctlLosZ[5] = 20.0f;
        CHECK(Near(FindFlightHeight(plane, 0.0f), 30.0f));
        CHECK(ctlLosCalls == 6);
    }
    {
        // Only negative hits: still 0.
        ResetStubs();
        ctlLosHit[1] = true; ctlLosZ[1] = -5.0f;
        ctlLosHit[4] = true; ctlLosZ[4] = -1.0f;
        CHECK(Near(FindFlightHeight(plane, 0.0f), 0.0f));
    }

    if (failures == 0)
        std::printf("test_car_ctrl_free: all checks passed\n");
    return failures ? 1 : 0;
}
