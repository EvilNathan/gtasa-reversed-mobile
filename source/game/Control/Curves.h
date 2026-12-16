#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h" // CVector

// CCurves — original in Control/curves.h (DWARF decl curves.h:24,
// byte_size 0x01: all-static, no members), bodies in
// Control/curves.cpp. All 6 ledger CCurves symbols reimplemented
// in Curves.cpp from the arm64 disassembly of the locked target
// build (SHA-256 12527bfd...). Status: reversed, NOT yet verified
// on device. Claims are TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI. Parameter/local names are DWARF TERAMATI.
//
// CONFLICTS for the coordinator (do not include together):
// - Vehicles/CarCtrl.cpp carries placeholder `class CCurves`
//   (CalcCurvePoint only, signature matches) and a separate
//   `class CCurvesSpeed` + asm alias for CalcSpeedScaleFactor.
// - tests/collision_stubs.cpp and tests/test_car_ctrl.cpp carry
//   weak-inert stubs for CalcCurvePoint / CalcSpeedScaleFactor.

class CCurves {
public:
    static void TestCurves(); // 0x3C7F3C, empty (single ret)
    // Inlined into CalcSpeedScaleFactor / CalcCurvePoint in the
    // original. Returns -1.0f when the directions are parallel
    // (cross == 0, quirk: also the result for a genuine crossing
    // at distance -1).
    static float DistForLineToCrossOtherLine(float LineBaseX,
                                             float LineBaseY,
                                             float LineDirX,
                                             float LineDirY,
                                             float OtherLineBaseX,
                                             float OtherLineBaseY,
                                             float OtherLineDirX,
                                             float OtherLineDirY); // 0x3C7F40
    // DotProduct <= 0: 1/3. DotProduct <= 0.7: 1/3 scaled down
    // linearly. Above: (SideDist / LengthDist) * 1/3, SideDist
    // from CCollision::DistToMathematicalLine2D. NaN DotProduct
    // falls into the last branch (fcmp/b.le, quirk).
    static float CalcSpeedVariationInBend(const CVector& startCoors,
                                          const CVector& endCoors,
                                          float StartDirX,
                                          float StartDirY,
                                          float EndDirX,
                                          float EndDirY); // 0x3C7F70
    // Total path distance: StraightDist1 + BendDist +
    // StraightDist2 when both crossing distances are positive,
    // else LengthDist / (1 - SpeedVariation) (quirk: the bend
    // segment is capped at 5.0f, so the sum is just
    // DistToPoint1 + DistToPoint2 in float arithmetic order
    // BendDist + (StraightDist1 + StraightDist2) — see .cpp).
    static float CalcSpeedScaleFactor(const CVector& startCoors,
                                      const CVector& endCoors,
                                      float StartDirX, float StartDirY,
                                      float EndDirX,
                                      float EndDirY); // 0x3C8010
    // Time is clamped to [0, 1] (fmaxnm/fminnm: NaN becomes 0).
    // resultSpeed.z is always 0 (quirk); resultSpeed xy is the
    // blended direction scaled by TotalDist / (millis * 0.001),
    // so TraverselTimeInMillis == 0 yields inf/NaN (quirk).
    static void CalcCurvePoint(const CVector& startCoors,
                               const CVector& endCoors,
                               const CVector& startDir,
                               const CVector& endDir, float Time,
                               int32 TraverselTimeInMillis,
                               CVector& resultCoor,
                               CVector& resultSpeed); // 0x3C817C
    // Total < 1e-5: returns 0 and *pInterPol = 0.5 (quirk).
    // Otherwise returns the sine-eased distance and
    // *pInterPol = 0.5 - 0.5 * cos(pi * Current / Total).
    // Inlined into CalcCurvePoint's straight path.
    static float CalcCorrectedDist(float Current, float Total,
                                   float SpeedVariation,
                                   float* pInterPol); // 0x3C8538
};

VALIDATE_SIZE(CCurves, 0x1);
