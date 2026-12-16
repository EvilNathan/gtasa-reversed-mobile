// CCurves — reimplemented from the arm64 disassembly of
// Control/curves.cpp in the locked target build
// (SHA-256 12527bfd...), 0x3C7F3C..0x3C85E8.
// Status: reversed, NOT yet verified on device.
// Claims TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// Externals: CCollision::DistToMathematicalLine2D (0x39D8A4,
// reversed in Collision/Collision.cpp), sinf/cosf (libc).
// std::fma mirrors the original FMADD/FMSUB/FNMADD/FNMSUB
// contraction; plain * / + / - mirror FMUL/FADD/FSUB.

#include "Curves.h"

#include <cmath>

#include "../Collision/Collision.h" // CCollision

namespace {

// CalcSpeedVariationInBend body, inlined by the original into
// CalcSpeedScaleFactor and CalcCurvePoint (identical code).
float SpeedVariationInBend(const CVector& startCoors,
                           const CVector& endCoors, float StartDirX,
                           float StartDirY, float EndDirX,
                           float EndDirY) {
    const float DotProduct =
        std::fma(StartDirX, EndDirX, StartDirY * EndDirY);
    if (DotProduct <= 0.0f) {
        return 0.3333333f;
    }
    if (DotProduct <= 0.7f) {
        // Fraction = DotProduct / -0.7f; ReturnVal =
        // Fraction * 0.3333333f + 0.3333333f (local names
        // INFERENSI assignment).
        const float Fraction = DotProduct / -0.7f;
        return std::fma(Fraction, 0.3333333f, 0.3333333f);
    }
    const float SideDist = CCollision::DistToMathematicalLine2D(
        endCoors.x, endCoors.y, EndDirX, EndDirY, startCoors.x,
        startCoors.y);
    const float dx = startCoors.x - endCoors.x;
    const float dy = startCoors.y - endCoors.y;
    const float LengthDist = std::sqrt(std::fma(dx, dx, dy * dy));
    return SideDist / LengthDist * 0.3333333f;
}

// Straight-line fallback shared by CalcSpeedScaleFactor and
// CalcCurvePoint's speed computation is written out at each site
// to keep the original float operation order.

} // namespace

// 0x3C7F3C
void CCurves::TestCurves() {}

// 0x3C7F40
float CCurves::DistForLineToCrossOtherLine(float LineBaseX,
                                           float LineBaseY,
                                           float LineDirX,
                                           float LineDirY,
                                           float OtherLineBaseX,
                                           float OtherLineBaseY,
                                           float OtherLineDirX,
                                           float OtherLineDirY) {
    // Dir = LineDirX * OtherLineDirY - LineDirY * OtherLineDirX
    // (FNMSUB; local name INFERENSI assignment).
    const float Dir = std::fma(LineDirX, OtherLineDirY,
                               -(LineDirY * OtherLineDirX));
    if (Dir == 0.0f) {
        return -1.0f;
    }
    const float DistOfCrossing = std::fma(
        -(LineBaseX - OtherLineBaseX), OtherLineDirY,
        (LineBaseY - OtherLineBaseY) * OtherLineDirX);
    return DistOfCrossing / Dir;
}

// 0x3C7F70
float CCurves::CalcSpeedVariationInBend(const CVector& startCoors,
                                        const CVector& endCoors,
                                        float StartDirX,
                                        float StartDirY,
                                        float EndDirX,
                                        float EndDirY) {
    return SpeedVariationInBend(startCoors, endCoors, StartDirX,
                                StartDirY, EndDirX, EndDirY);
}

// 0x3C8010
float CCurves::CalcSpeedScaleFactor(const CVector& startCoors,
                                    const CVector& endCoors,
                                    float StartDirX, float StartDirY,
                                    float EndDirX, float EndDirY) {
    const float SpeedVariation = SpeedVariationInBend(
        startCoors, endCoors, StartDirX, StartDirY, EndDirX,
        EndDirY);

    // DistForLineToCrossOtherLine inlined twice; the parallel
    // check is on Dir only, the -1.0f return is not produced
    // here (quirk).
    const float Dir = std::fma(StartDirX, EndDirY,
                               -(StartDirY * EndDirX));
    if (Dir != 0.0f) {
        const float DistToPoint1 =
            std::fma(-(startCoors.x - endCoors.x), EndDirY,
                     (startCoors.y - endCoors.y) * EndDirX) /
            Dir;
        if (DistToPoint1 > 0.0f) {
            const float DistToPoint2 =
                std::fma(-(endCoors.x - startCoors.x), StartDirY,
                         (endCoors.y - startCoors.y) * StartDirX) /
                Dir;
            if (DistToPoint2 > 0.0f) {
                const float BendDistOneSegment = std::fmin(
                    std::fmin(DistToPoint1, DistToPoint2), 5.0f);
                const float StraightDist1 =
                    DistToPoint1 - BendDistOneSegment;
                const float StraightDist2 =
                    DistToPoint2 - BendDistOneSegment;
                const float BendDist =
                    BendDistOneSegment + BendDistOneSegment;
                // Original order: BendDist + (StraightDist1 +
                // StraightDist2) via two FADDs (TERAMATI).
                return BendDist + (StraightDist1 + StraightDist2);
            }
        }
    }

    const float dx = startCoors.x - endCoors.x;
    const float dy = startCoors.y - endCoors.y;
    const float LengthDist = std::sqrt(std::fma(dx, dx, dy * dy));
    // Original adds two literal 0.0f StraightDist terms.
    return LengthDist / (1.0f - SpeedVariation) + (0.0f + 0.0f);
}

// 0x3C817C
void CCurves::CalcCurvePoint(const CVector& startCoors,
                             const CVector& endCoors,
                             const CVector& startDir,
                             const CVector& endDir, float Time,
                             int32 TraverselTimeInMillis,
                             CVector& resultCoor,
                             CVector& resultSpeed) {
    const float SpeedVariation = SpeedVariationInBend(
        startCoors, endCoors, startDir.x, startDir.y, endDir.x,
        endDir.y);
    // fmaxnm/fminnm: NaN Time becomes 0 (quirk).
    const float OurTime = std::fmin(std::fmax(Time, 0.0f), 1.0f);

    float StraightDist1 = 0.0f;
    float StraightDist2 = 0.0f;
    float BendDist = 0.0f; // total-distance term for resultSpeed

    const float Dir =
        std::fma(startDir.x, endDir.y, -(startDir.y * endDir.x));
    bool bend = false;
    float DistToPoint1 = 0.0f;
    float DistToPoint2 = 0.0f;
    if (Dir != 0.0f) {
        DistToPoint1 =
            std::fma(-(startCoors.x - endCoors.x), endDir.y,
                     (startCoors.y - endCoors.y) * endDir.x) /
            Dir;
        if (DistToPoint1 > 0.0f) {
            DistToPoint2 =
                std::fma(-(endCoors.x - startCoors.x), startDir.y,
                         (endCoors.y - startCoors.y) * startDir.x) /
                Dir;
            bend = DistToPoint2 > 0.0f;
        }
    }

    if (bend) {
        const float BendDistOneSegment =
            std::fmin(std::fmin(DistToPoint1, DistToPoint2), 5.0f);
        StraightDist1 = DistToPoint1 - BendDistOneSegment;
        StraightDist2 = DistToPoint2 - BendDistOneSegment;
        BendDist = BendDistOneSegment + BendDistOneSegment;
        const float TotalDist_Time =
            StraightDist2 + (StraightDist1 + BendDist);
        const float CurrentDist_Time = OurTime * TotalDist_Time;

        if (CurrentDist_Time < StraightDist1) {
            resultCoor.x = std::fma(CurrentDist_Time, startDir.x,
                                    startCoors.x);
            resultCoor.y = std::fma(CurrentDist_Time, startDir.y,
                                    startCoors.y);
            resultCoor.z = std::fma(CurrentDist_Time, startDir.z,
                                    startCoors.z);
        } else if (CurrentDist_Time < StraightDist1 + BendDist) {
            // Quadratic blend between BendStartCoors and
            // BendEndCoors (names TERAMATI, formula TERAMATI).
            const float BendInter =
                (CurrentDist_Time - StraightDist1) / BendDist;
            const CVector BendStartCoors(
                std::fma(StraightDist1, startDir.x, startCoors.x),
                std::fma(StraightDist1, startDir.y, startCoors.y),
                std::fma(StraightDist1, startDir.z, startCoors.z));
            const CVector BendEndCoors(
                std::fma(-StraightDist2, endDir.x, endCoors.x),
                std::fma(-StraightDist2, endDir.y, endCoors.y),
                std::fma(-StraightDist2, endDir.z, endCoors.z));
            const float inv = 1.0f - BendInter;
            const CVector CoorsOnLine1(
                std::fma(BendDistOneSegment, BendInter * startDir.x,
                         BendStartCoors.x),
                std::fma(BendDistOneSegment, BendInter * startDir.y,
                         BendStartCoors.y),
                std::fma(BendDistOneSegment, BendInter * startDir.z,
                         BendStartCoors.z));
            const CVector CoorsOnLine2(
                std::fma(-BendDistOneSegment, inv * endDir.x,
                         BendEndCoors.x),
                std::fma(-BendDistOneSegment, inv * endDir.y,
                         BendEndCoors.y),
                std::fma(-BendDistOneSegment, inv * endDir.z,
                         BendEndCoors.z));
            resultCoor.x = std::fma(inv, CoorsOnLine1.x,
                                    BendInter * CoorsOnLine2.x);
            resultCoor.y = std::fma(inv, CoorsOnLine1.y,
                                    BendInter * CoorsOnLine2.y);
            resultCoor.z = std::fma(inv, CoorsOnLine1.z,
                                    BendInter * CoorsOnLine2.z);
        } else {
            const float rest = CurrentDist_Time - TotalDist_Time;
            resultCoor.x =
                std::fma(rest, endDir.x, endCoors.x);
            resultCoor.y =
                std::fma(rest, endDir.y, endCoors.y);
            resultCoor.z =
                std::fma(rest, endDir.z, endCoors.z);
        }
    } else {
        // Straight path; CalcCorrectedDist inlined.
        const float dx = startCoors.x - endCoors.x;
        const float dy = startCoors.y - endCoors.y;
        const float LengthDist =
            std::sqrt(std::fma(dx, dx, dy * dy));
        BendDist = LengthDist;
        const float TotalDist_Time =
            LengthDist / (1.0f - SpeedVariation);
        float BendDist_Time = 0.0f;
        float Interpol = 0.5f;
        if (TotalDist_Time >= 0.00001f) {
            const float CurrentDist_Time =
                OurTime * TotalDist_Time;
            const float AverageSpeed = std::fma(
                std::fma(SpeedVariation, -2.0f, 1.0f), 0.5f, 0.5f);
            BendDist_Time = std::fma(
                AverageSpeed, CurrentDist_Time,
                SpeedVariation * (TotalDist_Time / 6.2831855f) *
                    std::sin(CurrentDist_Time * 6.2831855f /
                             TotalDist_Time));
            Interpol = std::fma(
                -0.5f,
                std::cos(CurrentDist_Time / TotalDist_Time *
                         3.1415927f),
                0.5f);
        }
        const float rest = BendDist_Time - LengthDist;
        const CVector CoorsOnLine1(
            std::fma(BendDist_Time, startDir.x, startCoors.x),
            std::fma(BendDist_Time, startDir.y, startCoors.y),
            std::fma(BendDist_Time, startDir.z, startCoors.z));
        const CVector CoorsOnLine2(
            std::fma(rest, endDir.x, endCoors.x),
            std::fma(rest, endDir.y, endCoors.y),
            std::fma(rest, endDir.z, endCoors.z));
        const float inv = 1.0f - Interpol;
        resultCoor.x =
            std::fma(inv, CoorsOnLine1.x, Interpol * CoorsOnLine2.x);
        resultCoor.y =
            std::fma(inv, CoorsOnLine1.y, Interpol * CoorsOnLine2.y);
        resultCoor.z =
            std::fma(inv, CoorsOnLine1.z, Interpol * CoorsOnLine2.z);
    }

    // resultSpeed: blended direction * TotalDist /
    // (TraverselTimeInMillis * 0.001f); z always 0 (quirk).
    // Original total order: StraightDist2 + (BendDist +
    // StraightDist1) (TERAMATI).
    const float TotalDist =
        StraightDist2 + (BendDist + StraightDist1);
    const float invTime = 1.0f - OurTime;
    const float scale =
        static_cast<float>(TraverselTimeInMillis) * 0.001f;
    resultSpeed.x =
        TotalDist *
        std::fma(invTime, startDir.x, OurTime * endDir.x) / scale;
    resultSpeed.y =
        TotalDist *
        std::fma(invTime, startDir.y, OurTime * endDir.y) / scale;
    resultSpeed.z = 0.0f;
}

// 0x3C8538
float CCurves::CalcCorrectedDist(float Current, float Total,
                                 float SpeedVariation,
                                 float* pInterPol) {
    if (Total < 0.00001f) {
        *pInterPol = 0.5f;
        return 0.0f;
    }
    const float AverageSpeed =
        std::fma(std::fma(SpeedVariation, -2.0f, 1.0f), 0.5f, 0.5f);
    const float CorrectedDist = std::fma(
        AverageSpeed, Current,
        SpeedVariation * (Total / 6.2831855f) *
            std::sin(Current * 6.2831855f / Total));
    *pInterPol = std::fma(
        -0.5f, std::cos(Current / Total * 3.1415927f), 0.5f);
    return CorrectedDist;
}
