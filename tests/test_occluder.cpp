// Host tests for COccluder (reversed, not device-verified).
// Symbols already reversed in other TUs get weak out-of-line
// stubs up front (strong definitions there win);
// operator*(CMatrix, CMatrix) is still unmapped, so its stub
// is strong, with the composition the view/rotation use
// implies. RsGlobal has no reversed definition yet, so that
// data stub is strong too.

#include "../source/game/Renderer/Occluder.h"
#include "../source/game/Core/Camera.h" // CCamera/TheCamera
#include "../source/game/Maths/Maths.h" // CrossProduct, operator*

#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>

#undef NDEBUG
static int failures;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)

static bool Near(float a, float b, float eps = 0.01f) {
    return std::fabs(a - b) <= eps;
}

// ---- weak stubs (already reversed elsewhere) --------------------------
// TheCamera (Core/Camera.cpp). Plain storage: fields are set
// directly, no virtual call is made through it.
__attribute__((weak)) alignas(16) char stub_TheCamera[sizeof(CCamera)]
    asm("TheCamera");

// operator*(CMatrix, CVector) (Maths/Maths.cpp), same formula.
__attribute__((weak)) CVector operator*(const CMatrix& matrix,
                                        const CVector& vec) {
    return CVector(matrix.xx * vec.x + matrix.xy * vec.y +
                       matrix.xz * vec.z + matrix.tx,
                   matrix.yx * vec.x + matrix.yy * vec.y +
                       matrix.yz * vec.z + matrix.ty,
                   matrix.zx * vec.x + matrix.zy * vec.y +
                       matrix.zz * vec.z + matrix.tz);
}

// CrossProduct (Maths/Maths.cpp), same formula.
__attribute__((weak)) CVector CrossProduct(const CVector& a,
                                           const CVector& b) {
    return CVector(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z,
                   a.x * b.y - a.y * b.x);
}

// CVector::Normalise (Core/Vector.cpp), same formula/quirk.
__attribute__((weak)) void CVector::Normalise() {
    const float magSq = y * y + x * x + z * z;
    if (magSq <= 0.0f) {
        x = 1.0f;
        return;
    }
    const float invMag = 1.0f / std::sqrt(magSq);
    x *= invMag;
    y *= invMag;
    z *= invMag;
}

// CMatrix copy/assign/dtor + SetRotateX/Y/Z
// (Maths/Matrix.cpp), same formulas.
__attribute__((weak)) CMatrix::CMatrix(const CMatrix& other) {
    *this = other;
}
__attribute__((weak)) CMatrix& CMatrix::operator=(const CMatrix& other) {
    xx = other.xx; yx = other.yx; zx = other.zx; pad1 = other.pad1;
    xy = other.xy; yy = other.yy; zy = other.zy; pad2 = other.pad2;
    xz = other.xz; yz = other.yz; zz = other.zz; pad3 = other.pad3;
    tx = other.tx; ty = other.ty; tz = other.tz; pad4 = other.pad4;
    m_pRwMat = other.m_pRwMat;
    m_owner = other.m_owner;
    return *this;
}
__attribute__((weak)) CMatrix::~CMatrix() {}
__attribute__((weak)) void CMatrix::SetRotateX(float angle) {
    const float c = std::cos(angle), s = std::sin(angle);
    xx = 1.0f; yx = 0.0f; zx = 0.0f;
    xy = 0.0f; yy = c;    zy = s;
    xz = 0.0f; yz = -s;   zz = c;
    tx = ty = tz = 0.0f;
}
__attribute__((weak)) void CMatrix::SetRotateY(float angle) {
    const float c = std::cos(angle), s = std::sin(angle);
    xx = c;    yx = 0.0f; zx = -s;
    xy = 0.0f; yy = 1.0f; zy = 0.0f;
    xz = s;    yz = 0.0f; zz = c;
    tx = ty = tz = 0.0f;
}
__attribute__((weak)) void CMatrix::SetRotateZ(float angle) {
    const float c = std::cos(angle), s = std::sin(angle);
    xx = c;    yx = s;    zx = 0.0f;
    xy = -s;   yy = c;    zy = 0.0f;
    xz = 0.0f; yz = 0.0f; zz = 1.0f;
    tx = ty = tz = 0.0f;
}

// ---- strong stubs (unmapped externals) --------------------------------
// operator*(CMatrix, CMatrix) 0x5382B0: composition
// (a*b)*v == a*(b*v) under operator*(CMatrix, CVector).
CMatrix operator*(const CMatrix& a, const CMatrix& b) {
    CMatrix out;
    out.xx = a.xx * b.xx + a.xy * b.yx + a.xz * b.zx;
    out.xy = a.xx * b.xy + a.xy * b.yy + a.xz * b.zy;
    out.xz = a.xx * b.xz + a.xy * b.yz + a.xz * b.zz;
    out.yx = a.yx * b.xx + a.yy * b.yx + a.yz * b.zx;
    out.yy = a.yx * b.xy + a.yy * b.yy + a.yz * b.zy;
    out.yz = a.yx * b.xz + a.yy * b.yz + a.yz * b.zz;
    out.zx = a.zx * b.xx + a.zy * b.yx + a.zz * b.zx;
    out.zy = a.zx * b.xy + a.zy * b.yy + a.zz * b.zy;
    out.zz = a.zx * b.xz + a.zy * b.yz + a.zz * b.zz;
    out.tx = a.xx * b.tx + a.xy * b.ty + a.xz * b.tz + a.tx;
    out.ty = a.yx * b.tx + a.yy * b.ty + a.yz * b.tz + a.ty;
    out.tz = a.zx * b.tx + a.zy * b.ty + a.zz * b.tz + a.tz;
    return out;
}

struct TestRsGlobal {
    uint8 pad[0x8];
    int32 maximumWidth;
    int32 maximumHeight;
};
TestRsGlobal stub_RsGlobal asm("RsGlobal") = {{}, 1000, 1000};

// ---- helpers ----------------------------------------------------------
// View matrix with the projection offset the original
// carries (xz = yz = 0.5), camera at the origin, 1000x1000
// screen: screen = (500 + 1000*x/z, 500 + 1000*y/z).
static void Reset() {
    std::memset(static_cast<void*>(&TheCamera), 0, sizeof(CCamera));
    TheCamera.m_viewMatrix.xx = 1.0f;
    TheCamera.m_viewMatrix.yy = 1.0f;
    TheCamera.m_viewMatrix.zz = 1.0f;
    TheCamera.m_viewMatrix.xz = 0.5f;
    TheCamera.m_viewMatrix.yz = 0.5f;
    stub_RsGlobal.maximumWidth = 1000;
    stub_RsGlobal.maximumHeight = 1000;
    std::memset(gOccluderCoors, 0, sizeof(gOccluderCoors));
    std::memset(gOccluderCoorsOnScreen, 0,
                sizeof(gOccluderCoorsOnScreen));
    std::memset(gOccluderCoorsValid, 0, sizeof(gOccluderCoorsValid));
    gCenterOnScreen = CVector(0.0f, 0.0f, 0.0f);
    gMinXInOccluder = gMinYInOccluder = 999999.9f;
    gMaxXInOccluder = gMaxYInOccluder = -999999.9f;
}

// Centre/dims in world units (stored x4 in the occluder).
static COccluder MakeOccluder(float cx, float cy, float cz, float length,
                              float width, float height) {
    COccluder occ{};
    occ.iCenterX = static_cast<int16>(cx * 4.0f);
    occ.iCenterY = static_cast<int16>(cy * 4.0f);
    occ.iCenterZ = static_cast<int16>(cz * 4.0f);
    occ.iLength = static_cast<int16>(length * 4.0f);
    occ.iWidth = static_cast<int16>(width * 4.0f);
    occ.iHeight = static_cast<int16>(height * 4.0f);
    return occ;
}

int main() {
    CActiveOccluder active;

    // NearCamera: distance minus half the larger dim < 250.
    Reset();
    CHECK(MakeOccluder(0, 0, 100, 8, 8, 8).NearCamera());
    CHECK(!MakeOccluder(0, 0, 300, 8, 8, 8).NearCamera());
    // Exactly 250 is not near; larger dim wins (width here).
    CHECK(!MakeOccluder(0, 0, 254, 8, 8, 8).NearCamera());
    CHECK(MakeOccluder(0, 0, 260, 8, 40, 8).NearCamera());
    // Camera position from m_pMat when allocated.
    {
        CMatrix camMat;
        camMat.tx = 0.0f;
        camMat.ty = 0.0f;
        camMat.tz = 200.0f;
        TheCamera.m_pMat = &camMat;
        CHECK(MakeOccluder(0, 0, 100, 8, 8, 8).NearCamera());
        TheCamera.m_pMat = nullptr;
    }
    // NaN camera position is not near.
    TheCamera.m_transform.m_translate.x =
        std::numeric_limits<float>::quiet_NaN();
    CHECK(!MakeOccluder(0, 0, 100, 8, 8, 8).NearCamera());
    Reset();

    // Flat occluder, height == 0: 20x20 at z=100, screen
    // corners (500+-100, 500+-100).
    std::memset(&active, 0, sizeof(active));
    CHECK(MakeOccluder(0, 0, 100, 20, 20, 0)
              .ProcessOneOccluder(&active));
    CHECK(active.LinesUsed == 4);
    CHECK(active.FacesUsed == 1);
    CHECK(active.DistToCam == 71); // trunc(100 - sqrt(800))
    CHECK(Near(gCenterOnScreen.x, 500.0f));
    CHECK(Near(gCenterOnScreen.y, 500.0f));
    CHECK(Near(gCenterOnScreen.z, 100.0f));
    CHECK(Near(gOccluderCoors[0].x, 10.0f));
    CHECK(Near(gOccluderCoors[0].y, 10.0f));
    CHECK(Near(gOccluderCoors[1].x, 10.0f));
    CHECK(Near(gOccluderCoors[1].y, -10.0f));
    CHECK(Near(gOccluderCoors[2].x, -10.0f));
    CHECK(Near(gOccluderCoors[3].y, 10.0f));
    CHECK(gOccluderCoorsValid[0] && gOccluderCoorsValid[3]);
    CHECK(Near(gOccluderCoorsOnScreen[0].x, 600.0f));
    CHECK(Near(gOccluderCoorsOnScreen[0].y, 600.0f));
    CHECK(Near(gOccluderCoorsOnScreen[0].z, 100.0f));
    CHECK(Near(gMinXInOccluder, 400.0f));
    CHECK(Near(gMaxXInOccluder, 600.0f));
    CHECK(Near(gMinYInOccluder, 400.0f));
    CHECK(Near(gMaxYInOccluder, 600.0f));
    // First edge (600,600)->(600,400), already oriented.
    CHECK(Near(active.Lines[0].BaseX, 600.0f));
    CHECK(Near(active.Lines[0].BaseY, 600.0f));
    CHECK(Near(active.Lines[0].DeltaX, 0.0f));
    CHECK(Near(active.Lines[0].DeltaY, -1.0f));
    CHECK(Near(active.Lines[0].Length, 200.0f));
    // Face normal Cross(a, b) with a=(0,10,0), b=(10,0,0).
    CHECK(Near(active.FaceNormals[0].x, 0.0f));
    CHECK(Near(active.FaceNormals[0].y, 0.0f));
    CHECK(Near(active.FaceNormals[0].z, -1.0f));
    CHECK(Near(active.FaceOffset[0], -100.0f));

    // Early rejects: LinesUsed zeroed, DistToCam/FacesUsed
    // untouched, gCenterOnScreen still written.
    Reset();
    std::memset(&active, 0, sizeof(active));
    active.DistToCam = 123;
    active.FacesUsed = 7;
    active.LinesUsed = 5;
    CHECK(!MakeOccluder(0, 0, 0.5f, 20, 20, 0)
               .ProcessOneOccluder(&active));
    CHECK(active.LinesUsed == 0);
    CHECK(active.DistToCam == 123);
    CHECK(active.FacesUsed == 7);
    CHECK(Near(gCenterOnScreen.z, 0.5f));
    CHECK(!MakeOccluder(0, 0, 400, 20, 20, 0)
               .ProcessOneOccluder(&active));
    CHECK(active.DistToCam == 123);
    CHECK(Near(gCenterOnScreen.z, 400.0f));
    CHECK(Near(gCenterOnScreen.x, 500.0f)); // screen xy computed

    // z == 300 passes the range test, then fails the flat
    // minimum screen size; DistToCam/LinesUsed are written.
    Reset();
    std::memset(&active, 0, sizeof(active));
    active.FacesUsed = 7;
    CHECK(!MakeOccluder(0, 0, 300, 20, 20, 0)
               .ProcessOneOccluder(&active));
    CHECK(active.DistToCam == 271); // trunc(300 - sqrt(800))
    CHECK(active.LinesUsed == 4);
    CHECK(active.FacesUsed == 7);

    // Flat size reject at z=100 (40px wide < 100).
    Reset();
    std::memset(&active, 0, sizeof(active));
    CHECK(!MakeOccluder(0, 0, 100, 4, 4, 0)
               .ProcessOneOccluder(&active));
    CHECK(active.LinesUsed == 4);

    // length == 0 with rotX 90 degrees: width/height plane
    // facing the camera.
    Reset();
    std::memset(&active, 0, sizeof(active));
    {
        COccluder occ = MakeOccluder(0, 0, 100, 0, 20, 20);
        occ.iRotX = 64;
        CHECK(occ.ProcessOneOccluder(&active));
    }
    CHECK(active.LinesUsed == 4);
    CHECK(active.FacesUsed == 1);
    CHECK(Near(active.FaceNormals[0].z, -1.0f, 0.001f));
    CHECK(Near(active.FaceOffset[0], -100.0f, 0.01f));

    // width == 0 with rotY 90 degrees: length/height plane.
    Reset();
    std::memset(&active, 0, sizeof(active));
    {
        COccluder occ = MakeOccluder(0, 0, 100, 20, 0, 20);
        occ.iRotY = 64;
        CHECK(occ.ProcessOneOccluder(&active));
    }
    CHECK(active.LinesUsed == 4);
    CHECK(active.FacesUsed == 1);

    // All dims zero: degenerate corners at the screen
    // centre, zero-length lines kept (base inside), then
    // size reject. DistToCam is the centre depth.
    Reset();
    std::memset(&active, 0, sizeof(active));
    CHECK(!MakeOccluder(0, 0, 100, 0, 0, 0)
               .ProcessOneOccluder(&active));
    CHECK(active.LinesUsed == 4);
    CHECK(active.DistToCam == 100);

    // Box occluder head-on: only the near (-height) face is
    // camera-facing, 4 silhouette edges.
    Reset();
    std::memset(&active, 0, sizeof(active));
    CHECK(MakeOccluder(0, 0, 100, 20, 20, 20)
              .ProcessOneOccluder(&active));
    CHECK(active.LinesUsed == 4);
    CHECK(active.FacesUsed == 1);
    CHECK(active.DistToCam == 65); // trunc(100 - sqrt(1200))
    CHECK(Near(gOccluderCoors[0].x, 10.0f));
    CHECK(Near(gOccluderCoors[0].y, 10.0f));
    CHECK(Near(gOccluderCoors[0].z, 110.0f));
    CHECK(Near(gOccluderCoors[7].x, -10.0f));
    CHECK(Near(gOccluderCoors[7].y, -10.0f));
    CHECK(Near(gOccluderCoors[7].z, 90.0f));
    CHECK(Near(active.FaceNormals[0].z, -1.0f));
    CHECK(Near(active.FaceOffset[0], -90.0f));
    CHECK(Near(gMaxXInOccluder, 500.0f + 1000.0f * 10.0f / 90.0f, 0.1f));

    // Box off to the side: near + side faces visible,
    // 6 silhouette edges, faces in axis order.
    Reset();
    std::memset(&active, 0, sizeof(active));
    CHECK(MakeOccluder(30, 0, 100, 20, 20, 20)
              .ProcessOneOccluder(&active));
    CHECK(active.LinesUsed == 6);
    CHECK(active.FacesUsed == 2);
    CHECK(Near(active.FaceNormals[0].x, -1.0f));
    CHECK(Near(active.FaceOffset[0], -20.0f));
    CHECK(Near(active.FaceNormals[1].z, -1.0f));
    CHECK(Near(active.FaceOffset[1], -90.0f));

    // Box size reject uses 0.15/0.10 (stricter than flat):
    // 12-unit box at z=100 spans ~126px wide.
    Reset();
    std::memset(&active, 0, sizeof(active));
    CHECK(!MakeOccluder(0, 0, 100, 12, 12, 12)
               .ProcessOneOccluder(&active));

    // ProcessLineSegment direct.
    Reset();
    std::memset(&active, 0, sizeof(active));
    {
        COccluder occ{};
        // Both endpoints invalid: reject, nothing touched.
        CHECK(occ.ProcessLineSegment(0, 1, &active));
        CHECK(active.LinesUsed == 0);
        CHECK(Near(gMinXInOccluder, 999999.9f));

        // Both valid, base inside the screen: kept.
        gOccluderCoorsValid[0] = gOccluderCoorsValid[1] = true;
        gOccluderCoorsOnScreen[0] = CVector(100, 100, 50);
        gOccluderCoorsOnScreen[1] = CVector(100, 300, 50);
        gCenterOnScreen = CVector(500, 500, 50);
        CHECK(!occ.ProcessLineSegment(0, 1, &active));
        CHECK(active.LinesUsed == 1);
        CHECK(Near(active.Lines[0].BaseX, 100.0f));
        CHECK(Near(active.Lines[0].DeltaY, 1.0f));
        CHECK(Near(active.Lines[0].Length, 200.0f));
        CHECK(Near(gMinXInOccluder, 100.0f));
        CHECK(Near(gMaxYInOccluder, 300.0f));

        // Reversed endpoints swap so the centre side is
        // non-negative; same stored line.
        Reset();
        std::memset(&active, 0, sizeof(active));
        gOccluderCoorsValid[0] = gOccluderCoorsValid[1] = true;
        gOccluderCoorsOnScreen[0] = CVector(100, 300, 50);
        gOccluderCoorsOnScreen[1] = CVector(100, 100, 50);
        gCenterOnScreen = CVector(500, 500, 50);
        CHECK(!occ.ProcessLineSegment(0, 1, &active));
        CHECK(Near(active.Lines[0].BaseY, 100.0f));
        CHECK(Near(active.Lines[0].DeltaY, 1.0f));

        // Base outside but the infinite line crosses the
        // screen: kept.
        Reset();
        std::memset(&active, 0, sizeof(active));
        gOccluderCoorsValid[0] = gOccluderCoorsValid[1] = true;
        gOccluderCoorsOnScreen[0] = CVector(-100, 500, 50);
        gOccluderCoorsOnScreen[1] = CVector(1100, 500, 50);
        gCenterOnScreen = CVector(500, 500, 50);
        CHECK(!occ.ProcessLineSegment(0, 1, &active));
        CHECK(active.LinesUsed == 1);

        // Line misses the screen, screen centre on the far
        // side from the occluder centre: reject, not kept.
        Reset();
        std::memset(&active, 0, sizeof(active));
        gOccluderCoorsValid[0] = gOccluderCoorsValid[1] = true;
        gOccluderCoorsOnScreen[0] = CVector(-100, -100, 50);
        gOccluderCoorsOnScreen[1] = CVector(-50, -100, 50);
        gCenterOnScreen = CVector(-1000, -1000, 50);
        CHECK(occ.ProcessLineSegment(0, 1, &active));
        CHECK(active.LinesUsed == 0);
        // Same line, occluder centre on the screen side:
        // no reject, still not kept (quirk).
        gCenterOnScreen = CVector(500, 500, 50);
        CHECK(!occ.ProcessLineSegment(0, 1, &active));
        CHECK(active.LinesUsed == 0);

        // One endpoint behind the camera: clipped to depth
        // 1.1 and projected.
        Reset();
        std::memset(&active, 0, sizeof(active));
        gOccluderCoors[0] = CVector(10, 0, 0);
        gOccluderCoors[1] = CVector(20, 10, 100);
        gOccluderCoorsValid[0] = false;
        gOccluderCoorsValid[1] = true;
        gOccluderCoorsOnScreen[1] = CVector(200, 100, 100);
        gCenterOnScreen = CVector(500, 500, 100);
        CHECK(!occ.ProcessLineSegment(0, 1, &active));
        CHECK(active.LinesUsed == 1);
        // interp=(10.11, 0.11, 1.1), camera space
        // (10.66, 0.66, 1.1) -> screen x ~9690.9.
        CHECK(Near(active.Lines[0].BaseX, 9690.9f, 1.0f));
        CHECK(Near(gMaxXInOccluder, 9690.9f, 1.0f));

        // Clip that still lands at z <= 1: reject.
        Reset();
        std::memset(&active, 0, sizeof(active));
        gOccluderCoors[0] = CVector(0, 0, 0);
        gOccluderCoors[1] = CVector(0, 0, 0.8f);
        gOccluderCoorsValid[0] = false;
        gOccluderCoorsValid[1] = true;
        gOccluderCoorsOnScreen[1] = CVector(0, 0, 0.8f);
        CHECK(occ.ProcessLineSegment(0, 1, &active));
        CHECK(active.LinesUsed == 0);
        CHECK(Near(gMinXInOccluder, 999999.9f));
    }

    if (failures == 0)
        std::printf("test_occluder: all checks passed\n");
    return failures != 0;
}
