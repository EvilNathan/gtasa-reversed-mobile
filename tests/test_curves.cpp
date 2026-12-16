// Host tests for CCurves (reversed, NOT verified on device).
// Stub policy: CCollision::DistToMathematicalLine2D is already
// reversed elsewhere (Collision/Collision.cpp), so its stub is
// weak (attribute in front of the out-of-line definition) and
// mirrors the reversed semantics. No libc/libm/std::/new/delete/
// vtable/typeinfo stubs; no vptr is asserted (there is none).
#undef NDEBUG
#include "../source/game/Control/Curves.h"
#include "../source/game/Collision/Collision.h"

#include <cmath>
#include <cstdio>
#include <limits>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)
#define CHECK_NEAR(a, b) CHECK(std::fabs((a) - (b)) < 0.001f)
#define WEAK __attribute__((weak))

// ---- recording stub (weak: already reversed elsewhere) ----
static int g_sideDistCalls;
static float g_sideDistArgs[6];
WEAK float CCollision::DistToMathematicalLine2D(float x1, float y1,
                                                float dirX, float dirY,
                                                float x2, float y2) {
    g_sideDistCalls++;
    g_sideDistArgs[0] = x1;
    g_sideDistArgs[1] = y1;
    g_sideDistArgs[2] = dirX;
    g_sideDistArgs[3] = dirY;
    g_sideDistArgs[4] = x2;
    g_sideDistArgs[5] = y2;
    const float dx = x2 - x1, dy = y2 - y1;
    const float along = dx * dirX + dy * dirY;
    const float result = dx * dx + dy * dy - along * along;
    return std::sqrt(result > 0.0f ? result : 0.0f);
}

int main() {
    CCurves::TestCurves(); // empty in the original

    // DistForLineToCrossOtherLine: parallel quirk and crossing.
    CHECK(CCurves::DistForLineToCrossOtherLine(0, 0, 1, 0, 5, 5, 1,
                                               0) == -1.0f);
    CHECK_NEAR(CCurves::DistForLineToCrossOtherLine(0, 0, 1, 0, 5,
                                                    -3, 0, 1),
               5.0f);

    // CalcSpeedVariationInBend branches.
    const CVector origin(0, 0, 0), east(10, 0, 0);
    CHECK_NEAR(CCurves::CalcSpeedVariationInBend(origin, east, 1, 0,
                                                 -1, 0),
               0.3333333f);
    CHECK_NEAR(CCurves::CalcSpeedVariationInBend(
                   origin, east, 1, 0, 0.5f, 0.8660254f),
               0.0952381f);
    g_sideDistCalls = 0;
    CHECK_NEAR(CCurves::CalcSpeedVariationInBend(
                   origin, CVector(10, 3, 0), 1, 0, 1, 0),
               3.0f / 10.44031f * 0.3333333f);
    CHECK(g_sideDistCalls == 1);
    // Args: (endCoors, EndDir, startCoors) (TERAMATI).
    CHECK(g_sideDistArgs[0] == 10.0f && g_sideDistArgs[1] == 3.0f &&
          g_sideDistArgs[2] == 1.0f && g_sideDistArgs[3] == 0.0f &&
          g_sideDistArgs[4] == 0.0f && g_sideDistArgs[5] == 0.0f);

    // CalcSpeedScaleFactor: bend (segment capped at 5) and
    // straight fallbacks.
    CHECK_NEAR(CCurves::CalcSpeedScaleFactor(origin,
                                             CVector(10, 10, 0), 1,
                                             0, 0, 1),
               20.0f);
    CHECK_NEAR(CCurves::CalcSpeedScaleFactor(origin, east, 1, 0, 1,
                                             0),
               10.0f);
    CHECK_NEAR(CCurves::CalcSpeedScaleFactor(origin,
                                             CVector(-10, 10, 0), 1,
                                             0, 0, 1),
               21.21320f);

    // CalcCorrectedDist: tiny-Total quirk and endpoints.
    float interpol = -1.0f;
    CHECK(CCurves::CalcCorrectedDist(5.0f, 0.0f, 0.3333333f,
                                     &interpol) == 0.0f);
    CHECK(interpol == 0.5f);
    CHECK_NEAR(CCurves::CalcCorrectedDist(0.0f, 10.0f, 0.3333333f,
                                          &interpol),
               0.0f);
    CHECK_NEAR(interpol, 0.0f);
    CHECK_NEAR(CCurves::CalcCorrectedDist(10.0f, 10.0f, 0.3333333f,
                                          &interpol),
               6.666667f);
    CHECK_NEAR(interpol, 1.0f);

    // CalcCurvePoint straight path, Time clamping, NaN quirk.
    CVector coor, speed;
    CCurves::CalcCurvePoint(origin, CVector(10, 0, 5),
                            CVector(1, 0, 0), CVector(1, 0, 0),
                            0.5f, 1000, coor, speed);
    CHECK_NEAR(coor.x, 5.0f);
    CHECK_NEAR(coor.y, 0.0f);
    CHECK_NEAR(coor.z, 2.5f);
    CHECK_NEAR(speed.x, 10.0f);
    CHECK_NEAR(speed.y, 0.0f);
    CHECK(speed.z == 0.0f); // quirk: always zero
    CCurves::CalcCurvePoint(origin, CVector(10, 0, 5),
                            CVector(1, 0, 0), CVector(1, 0, 0),
                            2.0f, 1000, coor, speed);
    CHECK_NEAR(coor.x, 10.0f);
    CHECK_NEAR(coor.z, 5.0f);
    CCurves::CalcCurvePoint(
        origin, CVector(10, 0, 5), CVector(1, 0, 0),
        CVector(1, 0, 0),
        std::numeric_limits<float>::quiet_NaN(), 1000, coor, speed);
    CHECK_NEAR(coor.x, 0.0f);
    CHECK_NEAR(coor.z, 0.0f);

    // CalcCurvePoint bend path: three segments.
    const CVector bendEnd(10, 10, 0), dirX(1, 0, 0), dirY(0, 1, 0);
    CCurves::CalcCurvePoint(origin, bendEnd, dirX, dirY, 0.0f,
                            1000, coor, speed);
    CHECK_NEAR(coor.x, 0.0f);
    CHECK_NEAR(coor.y, 0.0f);
    CHECK_NEAR(speed.x, 20.0f);
    CHECK_NEAR(speed.y, 0.0f);
    CCurves::CalcCurvePoint(origin, bendEnd, dirX, dirY, 0.125f,
                            1000, coor, speed);
    CHECK_NEAR(coor.x, 2.5f);
    CHECK_NEAR(coor.y, 0.0f);
    CCurves::CalcCurvePoint(origin, bendEnd, dirX, dirY, 0.5f,
                            1000, coor, speed);
    CHECK_NEAR(coor.x, 8.75f);
    CHECK_NEAR(coor.y, 1.25f);
    CHECK_NEAR(speed.x, 10.0f);
    CHECK_NEAR(speed.y, 10.0f);
    CCurves::CalcCurvePoint(origin, bendEnd, dirX, dirY, 1.0f,
                            1000, coor, speed);
    CHECK_NEAR(coor.x, 10.0f);
    CHECK_NEAR(coor.y, 10.0f);
    CHECK_NEAR(speed.x, 0.0f);
    CHECK_NEAR(speed.y, 20.0f);
    // Zero traversal time: division by zero quirk.
    CCurves::CalcCurvePoint(origin, bendEnd, dirX, dirY, 0.0f, 0,
                            coor, speed);
    CHECK(std::isinf(speed.x));

    if (failures == 0)
        std::printf("all curves tests passed\n");
    return failures ? 1 : 0;
}
