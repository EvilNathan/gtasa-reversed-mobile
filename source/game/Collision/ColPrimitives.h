#pragma once

#include "../Core/Vector.h"

// Derived classes below are non-standard-layout (base + members), so
// offsetof in VALIDATE_OFFSET warns; offsets are still pinned.
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"

// Collision primitives — originals in Collision/ColBox.cpp, ColLine.cpp,
// ColSphere.cpp, ColPoint.cpp, ColModel.cpp (DWARF decl files). Layouts
// below are DWARF byte_size/member offsets from the locked target build;
// bodies reimplemented in ColPrimitives.cpp from the arm64 disassembly.
// Status: reversed, NOT yet verified on device (see ledger).
//
// ColData (Collision/ColData.h:10, size 0x3, anonymous struct typedef).
struct ColData {
    uint8 m_nSurfaceType;
    uint8 m_nPieceType;
    uint8 m_lighting;
};

VALIDATE_SIZE(ColData, 0x3);
VALIDATE_OFFSET(ColData, m_nSurfaceType, 0x0);
VALIDATE_OFFSET(ColData, m_nPieceType, 0x1);
VALIDATE_OFFSET(ColData, m_lighting, 0x2);

// CBox (ColBox.h:18, size 0x18). Set 0x39C1A4, Recalc 0x39C1C8.
class CBox {
public:
    CVector m_vecMin; // 0x00
    CVector m_vecMax; // 0x0C

    void Set(const CVector& min, const CVector& max);
    // Swaps min/max per component when min > max; a NaN component also
    // swaps (original branches on b.le, TERAMATI 0x39C1D4).
    void Recalc();
};

VALIDATE_SIZE(CBox, 0x18);
VALIDATE_OFFSET(CBox, m_vecMin, 0x0);
VALIDATE_OFFSET(CBox, m_vecMax, 0xC);

// CColBox (ColBox.h:40, size 0x1C): CBox base + ColData at 0x18 (byte
// 0x1B is tail padding). Set 0x39C214, operator= 0x39C244.
class CColBox : public CBox {
public:
    ColData m_data; // 0x18

    void Set(const CVector& min, const CVector& max,
             uint8 surfaceType, uint8 pieceType, uint8 lighting);
    CColBox& operator=(const CColBox& other);
};

VALIDATE_SIZE(CColBox, 0x1C);
VALIDATE_OFFSET(CColBox, m_data, 0x18);

// CColLine (ColLine.h:11, size 0x20). Ctor 0x39C278, Set 0x39C29C;
// neither writes m_pad/m_pad2 (TERAMATI: stores only start/end).
class CColLine {
public:
    CVector m_vecStart; // 0x00
    uint32 m_pad;       // 0x0C
    CVector m_vecEnd;   // 0x10
    uint32 m_pad2;      // 0x1C

    CColLine(const CVector& start, const CVector& end);
    void Set(const CVector& start, const CVector& end);
};

VALIDATE_SIZE(CColLine, 0x20);
VALIDATE_OFFSET(CColLine, m_vecStart, 0x0);
VALIDATE_OFFSET(CColLine, m_pad, 0xC);
VALIDATE_OFFSET(CColLine, m_vecEnd, 0x10);
VALIDATE_OFFSET(CColLine, m_pad2, 0x1C);

// CSphere (ColSphere.h:11, size 0x10). Set 0x3A4CF4.
class CSphere {
public:
    CVector m_vecCentre; // 0x00
    float m_fRadius;     // 0x0C

    void Set(float radius, const CVector& centre);
};

VALIDATE_SIZE(CSphere, 0x10);
VALIDATE_OFFSET(CSphere, m_vecCentre, 0x0);
VALIDATE_OFFSET(CSphere, m_fRadius, 0xC);

// CColSphere (ColSphere.h:26, size 0x14): CSphere base + ColData at
// 0x10. Set 0x3A4D0C, IntersectRay 0x3A4D30, IntersectEdge 0x3A4E1C,
// IntersectPoint 0x3A5010, IntersectSphere 0x3A504C.
class CColSphere : public CSphere {
public:
    ColData m_data; // 0x10

    void Set(float radius, const CVector& centre,
             uint8 surfaceType, uint8 pieceType, uint8 lighting);
    // dir is used as-is (not normalised, no t >= 0 check: a sphere
    // behind start still "hits", TERAMATI 0x3A4D30). On hit outNear /
    // outFar are start + t*dir for the smaller / larger root; on miss
    // the outputs are untouched.
    bool IntersectRay(const CVector& start, const CVector& dir,
                      CVector& outNear, CVector& outFar) const;
    // Segment start..end; hit points are clamped to the segment ends
    // (outNear = start when start is inside, outFar = end when end is
    // inside). On miss the outputs are untouched.
    bool IntersectEdge(const CVector& start, const CVector& end,
                       CVector& outNear, CVector& outFar) const;
    // Strict <: a point exactly on the surface does not intersect.
    bool IntersectPoint(const CVector& point) const;
    bool IntersectSphere(const CColSphere& other) const;
};

VALIDATE_SIZE(CColSphere, 0x14);
VALIDATE_OFFSET(CColSphere, m_data, 0x10);

// CColDisk (ColSphere.h:45, size 0x24): CColSphere base, thickness
// vector at 0x14, thickness at 0x20. Set 0x3A5090.
class CColDisk : public CColSphere {
public:
    CVector m_vecThickness; // 0x14
    float m_fThickness;     // 0x20

    void Set(float radius, const CVector& centre,
             const CVector& thicknessVec, float thickness,
             uint8 surfaceType, uint8 pieceType, uint8 lighting);
};

VALIDATE_SIZE(CColDisk, 0x24);
VALIDATE_OFFSET(CColDisk, m_vecThickness, 0x14);
VALIDATE_OFFSET(CColDisk, m_fThickness, 0x20);

// CColPoint (ColPoint.h:63, size 0x2C). operator= 0x3A4CA8 copies
// position/normal/data/depth but NOT pad/pad2 (TERAMATI).
class CColPoint {
public:
    CVector m_vecPosition; // 0x00
    float pad;             // 0x0C
    CVector m_vecNormal;   // 0x10
    float pad2;            // 0x1C
    ColData m_dataA;       // 0x20
    ColData m_dataB;       // 0x23
    float m_fDepth;        // 0x28

    CColPoint& operator=(const CColPoint& other);
};

VALIDATE_SIZE(CColPoint, 0x2C);
VALIDATE_OFFSET(CColPoint, m_vecPosition, 0x0);
VALIDATE_OFFSET(CColPoint, pad, 0xC);
VALIDATE_OFFSET(CColPoint, m_vecNormal, 0x10);
VALIDATE_OFFSET(CColPoint, pad2, 0x1C);
VALIDATE_OFFSET(CColPoint, m_dataA, 0x20);
VALIDATE_OFFSET(CColPoint, m_dataB, 0x23);
VALIDATE_OFFSET(CColPoint, m_fDepth, 0x28);

// CBoundingBox (ColModel.h:36, size 0x28). Ctor 0x3A3DC0 sets only
// m_boxBound, to the inverted box min=(1,1,1) max=(-1,-1,-1)
// (rodata 0x73E8E0 + immediates, TERAMATI); m_sphereBound is left
// uninitialised in the original — here its centre is zeroed by
// CVector's default ctor and m_fRadius stays uninitialised.
class CBoundingBox {
public:
    CBox m_boxBound;       // 0x00
    CSphere m_sphereBound; // 0x18

    CBoundingBox();
};

VALIDATE_SIZE(CBoundingBox, 0x28);
VALIDATE_OFFSET(CBoundingBox, m_boxBound, 0x0);
VALIDATE_OFFSET(CBoundingBox, m_sphereBound, 0x18);

#pragma GCC diagnostic pop
