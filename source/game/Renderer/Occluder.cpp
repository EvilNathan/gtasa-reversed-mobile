#include "Occluder.h"

#include "../Core/Camera.h" // CCamera/TheCamera (m_pMat, m_transform,
                            // m_viewMatrix at +0xA10)
#include "../Maths/Maths.h" // CrossProduct, operator*(CMatrix, CVector)

#include <cmath>

// Bodies from the arm64 disassembly at 0x6D3754..0x6D4A78 of
// the locked target (SHA-256 12527bfd...). Status: reversed,
// NOT yet verified on device. Claims TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Externals: TheCamera (Core/Camera.cpp), CMatrix
// SetRotateX/Y/Z + copy/assign/dtor (Maths/Matrix.cpp),
// CrossProduct + operator*(CMatrix, CVector)
// (Maths/Maths.cpp), CVector::Normalise (Core/Vector.cpp),
// and operator*(CMatrix, CMatrix) 0x5382B0, still unmapped
// in the ledger. CalcScreenCoors(const CVector&, CVector*)
// 0x6D2E70 and DoesInfiniteLineTouchScreen 0x6D2F28 are
// inlined in the original at every use here (TERAMATI: no
// calls to either), so they are transcribed as local
// helpers, not called. RsGlobal has no canonical header yet
// (Occlusion.cpp declares it the same way); dedupe then.

// operator*(CMatrix, CMatrix) — 0x5382B0, unmapped.
CMatrix operator*(const CMatrix& a, const CMatrix& b);

// RsGlobal (0xC9B320): int32 width/height at +0x8/+0xC, read
// as int bits and converted (TERAMATI).
struct OccluderRsGlobal {
    uint8 pad[0x8];
    int32 maximumWidth;  // 0x08
    int32 maximumHeight; // 0x0C
};
extern OccluderRsGlobal RsGlobal asm("RsGlobal");

COccVector gOccluderCoors[8];
COccVector gCenterOnScreen;
COccVector gOccluderCoorsOnScreen[8];
bool gOccluderCoorsValid[8];
float gMinXInOccluder;
float gMaxXInOccluder;
float gMinYInOccluder;
float gMaxYInOccluder;

namespace {

CVector CameraPosition() {
    return TheCamera.m_pMat
               ? CVector(TheCamera.m_pMat->tx, TheCamera.m_pMat->ty,
                         TheCamera.m_pMat->tz)
               : TheCamera.m_transform.m_translate;
}

// CalcScreenCoors(const CVector&, CVector*) 0x6D2E70,
// inlined in the original: out is always written (camera
// space), x/y are replaced by screen coordinates only when
// z > 1; z itself is left as the camera-space depth.
bool CalcScreenCoors(const CVector& in, CVector& out) {
    out = TheCamera.m_viewMatrix * in;
    if (out.z <= 1.0f)
        return false;
    const float invZ = 1.0f / out.z;
    out.x = out.x * (invZ * static_cast<float>(RsGlobal.maximumWidth));
    out.y = out.y * (invZ * static_cast<float>(RsGlobal.maximumHeight));
    return true;
}

// ARM fcvtzs semantics (TERAMATI): truncate toward zero, NaN
// becomes 0, overflow saturates.
int32 Fcvtzs(float value) {
    if (!(value > -2147483648.0f))
        return value < 0.0f ? INT32_MIN : 0; // NaN/-0 land here
    if (value >= 2147483648.0f)
        return INT32_MAX;
    return static_cast<int32>(value);
}

CVector Add(const CVector& a, const CVector& b) {
    return CVector(a.x + b.x, a.y + b.y, a.z + b.z);
}
CVector Sub(const CVector& a, const CVector& b) {
    return CVector(a.x - b.x, a.y - b.y, a.z - b.z);
}
CVector Neg(const CVector& a) { return CVector(-a.x, -a.y, -a.z); }

// Dot product in the fma order the face-offset stores use
// (TERAMATI): fma(z, fma(x, y*..)).
float Dot(const CVector& a, const CVector& b) {
    return std::fma(a.z, b.z, std::fma(a.x, b.x, a.y * b.y));
}

} // namespace

// 0x6D3754. Centre distance to the camera, minus half the
// larger of length/width, strictly below 250. NaN distance
// is not near (fcmp/cset lt, TERAMATI).
bool COccluder::NearCamera() {
    const CVector cam = CameraPosition();
    const float dx = cam.x - iCenterX * 0.25f;
    const float dy = cam.y - iCenterY * 0.25f;
    const float dz = cam.z - iCenterZ * 0.25f;
    const float dist =
        std::sqrt(std::fma(dx, dx, dz * dz) + dy * dy);
    const float maxDim = std::fmax(iLength * 0.25f, iWidth * 0.25f);
    return std::fma(maxDim, -0.5f, dist) < 250.0f;
}

// 0x6D4658. Builds one screen-space edge of the active
// occluder from corners a/b of gOccluderCoors. Returns true
// when the whole occluder must be rejected; false when the
// line was added, and also false (without adding) when the
// infinite line misses the screen but the screen centre is
// on the same side as the occluder centre (quirk, TERAMATI).
// `this` is never read (TERAMATI).
bool COccluder::ProcessLineSegment(int32 a, int32 b,
                                   CActiveOccluder* active) {
    float baseX, baseY, endX, endY;
    if (gOccluderCoorsValid[a] && gOccluderCoorsValid[b]) {
        baseX = gOccluderCoorsOnScreen[a].x;
        baseY = gOccluderCoorsOnScreen[a].y;
        endX = gOccluderCoorsOnScreen[b].x;
        endY = gOccluderCoorsOnScreen[b].y;
    } else if (!gOccluderCoorsValid[a] && !gOccluderCoorsValid[b]) {
        return true;
    } else {
        // One endpoint behind the camera: interpolate the
        // world segment to depth 1.1 and project that point
        // instead (TERAMATI). The interpolation weight is
        // |zValid-1.1| / (|zInvalid-1.1| + |zValid-1.1|)
        // applied to the invalid endpoint.
        const int32 invalid = gOccluderCoorsValid[a] ? b : a;
        const int32 valid = gOccluderCoorsValid[a] ? a : b;
        const CVector camInvalid =
            TheCamera.m_viewMatrix * gOccluderCoors[invalid];
        const CVector camValid =
            TheCamera.m_viewMatrix * gOccluderCoors[valid];
        const float distInvalid = std::fabs(camInvalid.z - 1.1f);
        const float distValid = std::fabs(camValid.z - 1.1f);
        const float ratio = distValid / (distInvalid + distValid);
        const float rest = 1.0f - ratio;
        const CVector& pInvalid = gOccluderCoors[invalid];
        const CVector& pValid = gOccluderCoors[valid];
        const CVector interp(
            std::fma(pInvalid.x, ratio, pValid.x * rest),
            std::fma(pInvalid.y, ratio, pValid.y * rest),
            std::fma(pInvalid.z, ratio, pValid.z * rest));
        const CVector cam = TheCamera.m_viewMatrix * interp;
        if (cam.z <= 1.0f)
            return true;
        const float invZ = 1.0f / cam.z;
        const float clipX =
            cam.x * (invZ * static_cast<float>(RsGlobal.maximumWidth));
        const float clipY =
            cam.y * (invZ * static_cast<float>(RsGlobal.maximumHeight));
        if (invalid == a) {
            baseX = clipX;
            baseY = clipY;
            endX = gOccluderCoorsOnScreen[b].x;
            endY = gOccluderCoorsOnScreen[b].y;
        } else {
            baseX = gOccluderCoorsOnScreen[a].x;
            baseY = gOccluderCoorsOnScreen[a].y;
            endX = clipX;
            endY = clipY;
        }
    }

    gMinXInOccluder = std::fmin(std::fmin(gMinXInOccluder, baseX), endX);
    gMaxXInOccluder = std::fmax(std::fmax(gMaxXInOccluder, baseX), endX);
    gMinYInOccluder = std::fmin(std::fmin(gMinYInOccluder, baseY), endY);
    gMaxYInOccluder = std::fmax(std::fmax(gMaxYInOccluder, baseY), endY);

    float deltaX = endX - baseX;
    float deltaY = endY - baseY;
    // Orient the line so the occluder centre is on the
    // non-negative side (fnmsub form, TERAMATI); NaN never
    // swaps.
    const float centreSide = std::fma(
        deltaY, gCenterOnScreen.x - baseX,
        -(deltaX * (gCenterOnScreen.y - baseY)));
    if (centreSide < 0.0f) {
        baseX += deltaX;
        baseY += deltaY;
        deltaX = -deltaX;
        deltaY = -deltaY;
    }

    const float length =
        std::sqrt(std::fma(deltaY, deltaY, deltaX * deltaX));
    // Signed index, no bounds check (quirk): a LinesUsed
    // outside 0..5 writes outside Lines[].
    COcclusionLine& line = active->Lines[active->LinesUsed];
    line.Length = length;
    line.BaseX = baseX;
    line.BaseY = baseY;
    line.DeltaX = deltaX / length;
    line.DeltaY = deltaY / length;

    const float width = static_cast<float>(RsGlobal.maximumWidth);
    const float height = static_cast<float>(RsGlobal.maximumHeight);
    bool keep = baseX > 0.0f && baseY > 0.0f && baseX < width &&
                baseY < height;
    if (!keep) {
        // DoesInfiniteLineTouchScreen(baseX, baseY, deltaX,
        // deltaY) 0x6D2F28, inlined (TERAMATI), with the
        // unnormalised delta.
        const float v0 = (-baseX) * deltaY - (-baseY) * deltaX;
        const float v1 = (width - baseX) * deltaY - (-baseY) * deltaX;
        const float v2 = (-baseX) * deltaY - deltaX * (height - baseY);
        const float v3 =
            (width - baseX) * deltaY - deltaX * (height - baseY);
        keep = v0 * v1 < 0.0f || v0 * v2 < 0.0f || v1 * v3 < 0.0f ||
               v2 * v3 < 0.0f;
    }
    if (keep) {
        // Byte increment: 255 wraps to 0 (TERAMATI).
        active->LinesUsed = static_cast<int8>(
            static_cast<uint8>(active->LinesUsed) + 1);
        return false;
    }
    // Line misses the screen entirely: reject the occluder
    // only when the screen centre is on the opposite side
    // of the line from the occluder centre.
    return std::fma(deltaY, width * 0.5f - baseX,
                    -(deltaX * (height * 0.5f - baseY))) < 0.0f;
}

// 0x6D37FC. Projects this occluder into `active`; returns
// true when it is usable. LinesUsed is zeroed up front and
// DistToCam written before any segment work, but FacesUsed
// is only written on the success paths (quirk, TERAMATI).
bool COccluder::ProcessOneOccluder(CActiveOccluder* active) {
    active->LinesUsed = 0;
    const CVector centre(iCenterX * 0.25f, iCenterY * 0.25f,
                         iCenterZ * 0.25f);
    if (!CalcScreenCoors(centre, gCenterOnScreen))
        return false;
    // The -150 test is dead after z > 1 except for NaN,
    // which passes all three comparisons (quirk, TERAMATI).
    if (gCenterOnScreen.z < -150.0f)
        return false;
    if (gCenterOnScreen.z > 300.0f)
        return false;

    const float length = iLength * 0.25f;
    const float width = iWidth * 0.25f;
    const float height = iHeight * 0.25f;
    active->DistToCam = static_cast<int16>(static_cast<uint16>(Fcvtzs(
        gCenterOnScreen.z -
        std::sqrt(std::fma(height, height,
                           std::fma(length, length, width * width))))));

    // Rotation bytes are turns/256. Composition order is
    // (rotY * rotX) * rotZ (TERAMATI).
    constexpr float kByteToRad = 0.02454369328916073f; // 2*pi/256
    CMatrix rotX, rotY, rotZ;
    rotX.SetRotateX(iRotX * kByteToRad);
    rotY.SetRotateY(iRotY * kByteToRad);
    rotZ.SetRotateZ(iRotZ * kByteToRad);
    const CMatrix matrix = (rotY * rotX) * rotZ;

    gMinXInOccluder = 999999.9f;
    gMinYInOccluder = 999999.9f;
    gMaxXInOccluder = -999999.9f;
    gMaxYInOccluder = -999999.9f;

    const float screenWidth =
        static_cast<float>(RsGlobal.maximumWidth);
    const float screenHeight =
        static_cast<float>(RsGlobal.maximumHeight);

    if (length == 0.0f || width == 0.0f || height == 0.0f) {
        // Flat occluder: two half-extent vectors, the pair
        // depending on which dimension is zero (TERAMATI).
        // length==0 wins over width==0, which wins over
        // height==0.
        CVector a, b;
        if (length == 0.0f) {
            a = matrix * CVector(width * 0.5f, 0.0f, 0.0f);
            b = matrix * CVector(0.0f, 0.0f, height * 0.5f);
        } else if (width == 0.0f) {
            a = matrix * CVector(0.0f, length * 0.5f, 0.0f);
            b = matrix * CVector(0.0f, 0.0f, height * 0.5f);
        } else {
            a = matrix * CVector(0.0f, length * 0.5f, 0.0f);
            b = matrix * CVector(width * 0.5f, 0.0f, 0.0f);
        }
        gOccluderCoors[0] = Add(Add(centre, a), b);
        gOccluderCoors[1] = Add(Sub(centre, a), b);
        gOccluderCoors[2] = Sub(Sub(centre, a), b);
        gOccluderCoors[3] = Sub(Add(centre, a), b);
        for (int32 i = 0; i < 4; ++i)
            gOccluderCoorsValid[i] = CalcScreenCoors(
                gOccluderCoors[i], gOccluderCoorsOnScreen[i]);
        if (ProcessLineSegment(0, 1, active) ||
            ProcessLineSegment(1, 2, active) ||
            ProcessLineSegment(2, 3, active) ||
            ProcessLineSegment(3, 0, active))
            return false;
        if (gMaxXInOccluder - gMinXInOccluder < screenWidth * 0.1f)
            return false;
        if (gMaxYInOccluder - gMinYInOccluder < screenHeight * 0.07f)
            return false;
        CVector normal = CrossProduct(a, b);
        normal.Normalise();
        active->FaceNormals[0] = normal;
        active->FacesUsed = 1;
        active->FaceOffset[0] = Dot(centre, normal);
        return true;
    }

    // Box occluder: half-extents along length/width/height.
    const CVector a = matrix * CVector(0.0f, length * 0.5f, 0.0f);
    const CVector b = matrix * CVector(width * 0.5f, 0.0f, 0.0f);
    const CVector d = matrix * CVector(0.0f, 0.0f, height * 0.5f);
    const CVector faceVec[6] = {a, Neg(a), b, Neg(b), d, Neg(d)};

    // Corner i is centre +/- a +/- b +/- d with bit0/1/2
    // selecting the negative half-extent (TERAMATI).
    for (int32 i = 0; i < 8; ++i) {
        CVector corner = centre;
        corner = (i & 1) ? Sub(corner, a) : Add(corner, a);
        corner = (i & 2) ? Sub(corner, b) : Add(corner, b);
        corner = (i & 4) ? Sub(corner, d) : Add(corner, d);
        gOccluderCoors[i] = corner;
    }

    // A face is camera-facing when the camera is strictly
    // on the outer side of its plane. The original computes
    // this in expanded form (compiler reassociation); the
    // direct form here can differ in rounding exactly on
    // the plane (BELUM TERBUKTI at the boundary).
    const CVector cam = CameraPosition();
    bool faceVisible[6];
    for (int32 i = 0; i < 6; ++i)
        faceVisible[i] =
            Dot(Sub(cam, Add(centre, faceVec[i])), faceVec[i]) > 0.0f;

    for (int32 i = 0; i < 8; ++i)
        gOccluderCoorsValid[i] = CalcScreenCoors(
            gOccluderCoors[i], gOccluderCoorsOnScreen[i]);

    // Silhouette edges: each box edge is processed only
    // when exactly one of its two adjacent faces is
    // camera-facing. Call order is the original's
    // (TERAMATI); the first rejection stops everything.
    struct Edge {
        int32 faceA, faceB, cornerA, cornerB;
    };
    static constexpr Edge kEdges[12] = {
        {0, 2, 0, 4}, {0, 3, 2, 6}, {0, 4, 0, 2}, {0, 5, 4, 6},
        {1, 2, 1, 5}, {1, 3, 3, 7}, {1, 4, 1, 3}, {1, 5, 5, 7},
        {2, 4, 0, 1}, {3, 4, 2, 3}, {3, 5, 6, 7}, {2, 5, 4, 5},
    };
    for (const Edge& edge : kEdges) {
        if (faceVisible[edge.faceA] != faceVisible[edge.faceB] &&
            ProcessLineSegment(edge.cornerA, edge.cornerB, active))
            return false;
    }

    if (gMaxXInOccluder - gMinXInOccluder < screenWidth * 0.15f)
        return false;
    if (gMaxYInOccluder - gMinYInOccluder < screenHeight * 0.1f)
        return false;

    active->FacesUsed = 0;
    for (int32 i = 0; i < 6; ++i) {
        if (!faceVisible[i])
            continue;
        CVector normal = faceVec[i];
        const CVector point = Add(centre, normal);
        normal.Normalise();
        // Signed index, no bounds check (quirk): more than
        // 3 visible faces would write past FaceNormals[3].
        active->FaceNormals[active->FacesUsed] = normal;
        active->FaceOffset[active->FacesUsed] = Dot(point, normal);
        active->FacesUsed = static_cast<int8>(
            static_cast<uint8>(active->FacesUsed) + 1);
    }
    return true;
}
