#include "ColPrimitives.h"

#include <cmath>
#include <utility>

#include "../Core/General.h"

// Reimplemented from arm64 disassembly of the locked target build
// (addresses per function below). External calls in the original:
//   CGeneral::SolveQuadratic 0x4D70A8 (via PLT 0x21EC40) — reversed
//     in Core/General.cpp, called directly.
//   CVector::Normalise 0x5390C8 (via PLT 0x22B8A0) — Core/Vector.cpp.


// 0x39C1A4
void CBox::Set(const CVector& min, const CVector& max) {
    m_vecMin = min;
    m_vecMax = max;
}

// 0x39C1C8. fcmp min,max / b.le skip: swap only when min > max
// (ordered), so a NaN component never swaps (TERAMATI, device A/B
// round 1: both NaN cases kept their side).
void CBox::Recalc() {
    if (m_vecMin.x > m_vecMax.x)
        std::swap(m_vecMin.x, m_vecMax.x);
    if (m_vecMin.y > m_vecMax.y)
        std::swap(m_vecMin.y, m_vecMax.y);
    if (m_vecMin.z > m_vecMax.z)
        std::swap(m_vecMin.z, m_vecMax.z);
}

// 0x39C214
void CColBox::Set(const CVector& min, const CVector& max,
                  uint8 surfaceType, uint8 pieceType, uint8 lighting) {
    m_vecMin = min;
    m_vecMax = max;
    m_data.m_nSurfaceType = surfaceType;
    m_data.m_nPieceType = pieceType;
    m_data.m_lighting = lighting;
}

// 0x39C244. Copies box + 3 data bytes; tail padding byte untouched.
CColBox& CColBox::operator=(const CColBox& other) {
    m_vecMin = other.m_vecMin;
    m_vecMax = other.m_vecMax;
    m_data = other.m_data;
    return *this;
}

// 0x39C278 (C1/C2 same address). Pads untouched, as in the original.
CColLine::CColLine(const CVector& start, const CVector& end) {
    m_vecStart = start;
    m_vecEnd = end;
}

// 0x39C29C
void CColLine::Set(const CVector& start, const CVector& end) {
    m_vecStart = start;
    m_vecEnd = end;
}

// 0x3A3DC0 (C1/C2 same address). Inverted unit box; sphere untouched.
CBoundingBox::CBoundingBox() {
    m_boxBound.m_vecMin = CVector(1.0f, 1.0f, 1.0f);
    m_boxBound.m_vecMax = CVector(-1.0f, -1.0f, -1.0f);
}

// 0x3A4CA8. pad/pad2 are NOT copied (TERAMATI: no load/store at
// 0xC/0x1C); everything else is, byte for byte.
CColPoint& CColPoint::operator=(const CColPoint& other) {
    m_vecPosition = other.m_vecPosition;
    m_vecNormal = other.m_vecNormal;
    m_dataA = other.m_dataA;
    m_dataB = other.m_dataB;
    m_fDepth = other.m_fDepth;
    return *this;
}

// 0x3A4CF4
void CSphere::Set(float radius, const CVector& centre) {
    m_vecCentre = centre;
    m_fRadius = radius;
}

// 0x3A4D0C
void CColSphere::Set(float radius, const CVector& centre,
                     uint8 surfaceType, uint8 pieceType, uint8 lighting) {
    m_vecCentre = centre;
    m_fRadius = radius;
    m_data.m_nSurfaceType = surfaceType;
    m_data.m_nPieceType = pieceType;
    m_data.m_lighting = lighting;
}

// 0x3A4D30. d = start - centre; SolveQuadratic(1, 2*d.dir,
// |d|^2 - r^2). fmadd grouping kept: dot = dz*dirz + (dx*dirx +
// dy*diry), |d|^2 = dz^2 + (dx^2 + dy^2).
bool CColSphere::IntersectRay(const CVector& start, const CVector& dir,
                              CVector& outNear, CVector& outFar) const {
    const float dx = start.x - m_vecCentre.x;
    const float dy = start.y - m_vecCentre.y;
    const float dz = start.z - m_vecCentre.z;
    const float b = 2.0f * (dz * dir.z + (dx * dir.x + dy * dir.y));
    const float c = dz * dz + (dx * dx + dy * dy) - m_fRadius * m_fRadius;
    float tNear, tFar;
    if (!CGeneral::SolveQuadratic(1.0f, b, c, tNear, tFar))
        return false;
    outNear = CVector(start.x + tNear * dir.x, start.y + tNear * dir.y,
                      start.z + tNear * dir.z);
    outFar = CVector(start.x + tFar * dir.x, start.y + tFar * dir.y,
                     start.z + tFar * dir.z);
    return true;
}

// 0x3A4E1C. Same quadratic with a unit edge direction, roots checked
// against the segment length. Branch senses kept exactly so NaN
// behaviour matches (TERAMATI): disc NaN -> miss; near NaN passes the
// > length test and yields outNear = start.
bool CColSphere::IntersectEdge(const CVector& start, const CVector& end,
                               CVector& outNear, CVector& outFar) const {
    CVector edge(end.x - start.x, end.y - start.y, end.z - start.z);
    const float ex = edge.x, ey = edge.y, ez = edge.z;
    edge.Normalise(); // zero edge becomes (1,0,0), CVector quirk
    // fmadd grouping of the original (TERAMATI): length from the raw
    // edge, c/dot accumulated y,x,z. Matching it matters near
    // disc == 0, where sqrt amplifies grouping differences past the
    // A/B tolerance (2 device failures in round 1).
    const float length = std::sqrt(std::fma(
        ez, ez, std::fma(ex, ex, ey * ey)));

    const float rx = start.x - m_vecCentre.x;
    const float ry = start.y - m_vecCentre.y;
    const float rz = start.z - m_vecCentre.z;
    const float c = std::fma(
        -m_fRadius, m_fRadius,
        std::fma(rz, rz, std::fma(rx, rx, ry * ry)));
    const float dot = std::fma(
        rz, edge.z, std::fma(rx, edge.x, ry * edge.y));
    const float b = dot + dot;
    const float disc = std::fma(b, b, (-4.0f) * c);
    if (!(disc >= 0.0f))
        return false;
    const float root = std::sqrt(disc);
    const float tNear = (-b - root) * 0.5f;
    if (tNear > length)
        return false;
    const float tFar = (root - b) * 0.5f;
    if (tFar < 0.0f)
        return false;
    // Original writes outFar before outNear.
    if (tFar >= length)
        outFar = end;
    else
        outFar = CVector(start.x + tFar * edge.x,
                         start.y + tFar * edge.y,
                         start.z + tFar * edge.z);
    if (tNear > 0.0f)
        outNear = CVector(start.x + tNear * edge.x,
                          start.y + tNear * edge.y,
                          start.z + tNear * edge.z);
    else
        outNear = start;
    return true;
}

// 0x3A5010. Strict <.
bool CColSphere::IntersectPoint(const CVector& point) const {
    const float dx = m_vecCentre.x - point.x;
    const float dy = m_vecCentre.y - point.y;
    const float dz = m_vecCentre.z - point.z;
    return dx * dx + dy * dy + dz * dz < m_fRadius * m_fRadius;
}

// 0x3A504C. Strict < against (r1 + r2)^2.
bool CColSphere::IntersectSphere(const CColSphere& other) const {
    const float dx = m_vecCentre.x - other.m_vecCentre.x;
    const float dy = m_vecCentre.y - other.m_vecCentre.y;
    const float dz = m_vecCentre.z - other.m_vecCentre.z;
    const float r = m_fRadius + other.m_fRadius;
    return dx * dx + dy * dy + dz * dz < r * r;
}

// 0x3A5090
void CColDisk::Set(float radius, const CVector& centre,
                   const CVector& thicknessVec, float thickness,
                   uint8 surfaceType, uint8 pieceType, uint8 lighting) {
    m_vecCentre = centre;
    m_fRadius = radius;
    m_data.m_nSurfaceType = surfaceType;
    m_data.m_nPieceType = pieceType;
    m_data.m_lighting = lighting;
    m_vecThickness = thicknessVec;
    m_fThickness = thickness;
}
