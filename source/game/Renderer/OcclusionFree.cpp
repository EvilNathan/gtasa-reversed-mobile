#include "OcclusionFree.h"

#include "../Core/Camera.h"   // CCamera/TheCamera (m_viewMatrix
                              // at +0xA10, m_pMat, m_transform)
#include "../Core/Skeleton.h" // RsGlobal (maximumWidth/Height)
#include "../Maths/Maths.h"   // operator*(CMatrix, CVector)

#include <cmath>

// Bodies from the arm64 disassembly at 0x6D2D80..0x6D2FF0,
// 0x6D3274 and 0x6D4A78..0x6D4B80 of the locked target
// (SHA-256 12527bfd...). Status: reversed, NOT yet verified
// on device. Claims TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Externals: TheCamera (Core/Camera.cpp, GOT 0x851738),
// operator*(CMatrix, CVector) (Maths/Maths.cpp, PLT
// _ZmlRK7CMatrixRK7CVector), RsGlobal (Core/Skeleton.cpp,
// GOT 0x850240, int32 width/height at +0x8/+0xC read as int
// bits and converted), CDraw::ms_fFOV (Renderer/Draw.cpp,
// GOT 0x84B740; protected in Draw.h, so reached through an
// asm-labelled extern like Core/MainFree.h does). The 70.0f
// constant is the .rodata float at 0x739180 (TERAMATI).
//
// NaN handling follows the ARM condition codes literally:
// after fcmp, lt/le are true when unordered and ge/gt are
// false, so "b.le reject" is written !(z > 1.0f), "cset lt"
// is !(product >= 0.0f), and "b.lt reject" is
// !(value >= Radius). Plain C++ <= / < would differ on NaN.

extern float occlusionFreeMsFOV asm("_ZN5CDraw7ms_fFOVE");

// 0x6D2D80
bool CalcScreenCoors(const CVector& In, CVector* pResult,
                     float* pScaleX, float* pScaleY) {
    const CVector camSpace = TheCamera.m_viewMatrix * In;
    // Stored before the depth test (quirk): a rejected point
    // leaves the raw camera-space xyz in *pResult.
    pResult->x = camSpace.x;
    pResult->y = camSpace.y;
    pResult->z = camSpace.z;
    if (!(camSpace.z > 1.0f))
        return false;

    const float recipZ = 1.0f / camSpace.z;
    pResult->x = camSpace.x *
                 (recipZ * static_cast<float>(RsGlobal.maximumWidth));
    pResult->y =
        camSpace.y *
        (recipZ * static_cast<float>(RsGlobal.maximumHeight));
    // Sequential stores/loads as in the original: if
    // pScaleX == pScaleY the second store wins and the FOV
    // factor is then applied twice (quirk). ms_fFOV is
    // re-read for the second scale.
    *pScaleX = recipZ * static_cast<float>(RsGlobal.maximumWidth);
    *pScaleY = recipZ * static_cast<float>(RsGlobal.maximumHeight);
    *pScaleX = *pScaleX * (70.0f / occlusionFreeMsFOV);
    *pScaleY = *pScaleY * (70.0f / occlusionFreeMsFOV);
    return true;
}

// 0x6D2E70
bool CalcScreenCoors(const CVector& In, CVector* pResult) {
    const CVector camSpace = TheCamera.m_viewMatrix * In;
    pResult->x = camSpace.x;
    pResult->y = camSpace.y;
    pResult->z = camSpace.z;
    if (!(camSpace.z > 1.0f))
        return false;

    const float recipZ = 1.0f / camSpace.z;
    pResult->x = camSpace.x *
                 (recipZ * static_cast<float>(RsGlobal.maximumWidth));
    pResult->y =
        camSpace.y *
        (recipZ * static_cast<float>(RsGlobal.maximumHeight));
    return true;
}

// 0x6D2EF8
bool DoesInfiniteLineCrossFiniteLine(float Finite1X, float Finite1Y,
                                     float Finite2X, float Finite2Y,
                                     float BaseX, float BaseY,
                                     float DeltaX, float DeltaY) {
    // fnmsub Sa,Sn,Sm = Sn*Sm - Sa (TERAMATI 0x6D2EF8):
    // side = (FiniteX - BaseX) * DeltaY -
    //        (FiniteY - BaseY) * DeltaX.
    const float side1 = std::fma(Finite1X - BaseX, DeltaY,
                                 -(Finite1Y - BaseY) * DeltaX);
    const float side2 = std::fma(Finite2X - BaseX, DeltaY,
                                 -(Finite2Y - BaseY) * DeltaX);
    // cset lt: a NaN product returns true (quirk).
    return !(side1 * side2 >= 0.0f);
}

// 0x6D2F28
bool DoesInfiniteLineTouchScreen(float BaseX, float BaseY,
                                 float DeltaX, float DeltaY) {
    const float width = static_cast<float>(RsGlobal.maximumWidth);
    // Base strictly inside the screen: Delta is not even
    // looked at. NaN comparisons fall through to the edge
    // tests, which then return true on the NaN product.
    if (BaseX > 0.0f && BaseY > 0.0f && width > BaseX &&
        static_cast<float>(RsGlobal.maximumHeight) > BaseY)
        return true;

    // The four screen edges, in the original's order:
    // (0,0)-(W,0), (0,0)-(0,H), (W,0)-(W,H), (0,H)-(W,H)
    // (DWARF inlined DoesInfiniteLineCrossFiniteLine calls
    // at occlusion.cpp:130..133). The inlined algebra uses
    // plain multiply/subtract on negated side values, no
    // fnmsub, unlike the out-of-line helper.
    const float negBaseXDeltaY = (0.0f - BaseX) * DeltaY;
    const float negBaseYDeltaX = (0.0f - BaseY) * DeltaX;
    const float negSide00 = negBaseXDeltaY - negBaseYDeltaX;
    const float negSideW0 =
        (width - BaseX) * DeltaY - negBaseYDeltaX;
    if (!(negSide00 * negSideW0 >= 0.0f))
        return true;
    const float height = static_cast<float>(RsGlobal.maximumHeight);
    const float negSide0H =
        negBaseXDeltaY - (height - BaseY) * DeltaX;
    if (!(negSide00 * negSide0H >= 0.0f))
        return true;
    const float negSideWH =
        (width - BaseX) * DeltaY - (height - BaseY) * DeltaX;
    if (!(negSideW0 * negSideWH >= 0.0f))
        return true;
    return !(negSide0H * negSideWH >= 0.0f);
}

// 0x6D3274
bool IsPointInsideLine(float LineBaseX, float LineBaseY,
                       float LineDeltaX, float LineDeltaY,
                       float TestPointX, float TestPointY,
                       float Radius) {
    // cset ge: NaN on either side returns false.
    // fnmsub (TERAMATI 0x6D3274): s1=(TestY-BaseY)*DeltaX,
    // fnmsub s0,s0,s3,s1 with s0=(TestX-BaseX), s3=DeltaY.
    // FNMSUB Sd,Sn,Sm,Sa = Sn*Sm - Sa (batch67: the old
    // reading Sa - Sn*Sm is FMSUB, sign-flipped; A/B
    // batch66 world2 sprite_gxt_geometry_4 disagreed on
    // ~every IsPointInsideLine sample, orig=0 rev=1
    // first, exactly the flipped-sign prediction).
    return std::fma(TestPointX - LineBaseX, LineDeltaY,
                    -(TestPointY - LineBaseY) * LineDeltaX) >= Radius;
}

// 0x6D4A78
bool CActiveOccluder::IsPointWithinOcclusionArea(float PointX,
                                                 float PointY,
                                                 float Radius) {
    // Quirk: no lines (or a negative count) counts as
    // within. LinesUsed > 6 reads past Lines[6], as the
    // original does.
    if (LinesUsed < 1)
        return true;
    for (int32 i = 0; i < LinesUsed; ++i) {
        // Inlined IsPointInsideLine (occlusion.cpp:925);
        // a NaN side value or Radius fails the >= test.
        if (!IsPointInsideLine(Lines[i].BaseX, Lines[i].BaseY,
                               Lines[i].DeltaX, Lines[i].DeltaY,
                               PointX, PointY, Radius))
            return false;
    }
    return true;
}

// 0x6D4AD4
bool CActiveOccluder::IsPointBehindOccluder(CVector Pos,
                                            float Radius) {
    // Quirk: no faces (or a negative count) counts as
    // behind, and TheCamera is not even read then.
    // FacesUsed > 3 reads past FaceNormals[3]/FaceOffset[3],
    // as the original does.
    if (FacesUsed < 1)
        return true;
    const CVector camPos =
        TheCamera.m_pMat
            ? CVector(TheCamera.m_pMat->tx, TheCamera.m_pMat->ty,
                      TheCamera.m_pMat->tz)
            : TheCamera.m_transform.m_translate;
    for (int32 i = 0; i < FacesUsed; ++i) {
        const CVector& normal = FaceNormals[i];
        const float dotPr =
            std::fma(Pos.z, normal.z,
                     std::fma(Pos.x, normal.x, Pos.y * normal.y)) -
            FaceOffset[i];
        // b.lt reject: |dotPr| < Radius, or NaN on either
        // side, is not behind.
        if (!(std::fabs(dotPr) >= Radius))
            return false;
        const float dotPrCam =
            std::fma(normal.z, camPos.z,
                     std::fma(normal.x, camPos.x,
                              normal.y * camPos.y)) -
            FaceOffset[i];
        // b.ge reject: same side (or on the plane) is not
        // behind; a NaN product slips through (quirk).
        if (dotPr * dotPrCam >= 0.0f)
            return false;
    }
    return true;
}
