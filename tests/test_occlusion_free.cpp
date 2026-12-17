// Host tests for OcclusionFree (reversed, not
// device-verified). Externals already reversed in other TUs
// (TheCamera, operator*(CMatrix, CVector), RsGlobal,
// CDraw::ms_fFOV) get weak stubs; the strong definitions
// there win when integrated. No libc/libm/std:: stubs:
// std::fma/fabs are the real ones.

#include "../source/game/Renderer/OcclusionFree.h"
#include "../source/game/Core/Camera.h"   // CCamera/TheCamera
#include "../source/game/Core/Skeleton.h" // RsGlobal
#include "../source/game/Maths/Maths.h"   // operator*(CMatrix, CVector)

#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>

#undef NDEBUG
static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

static const float kNaN = std::numeric_limits<float>::quiet_NaN();

// ---- weak stubs (already reversed elsewhere) ------------------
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
// CMatrix::~CMatrix (Maths/Matrix.cpp); the test's stack
// CMatrix needs it, nothing else of CMatrix is called.
__attribute__((weak)) CMatrix::~CMatrix() {}
// RsGlobal (Core/Skeleton.cpp).
__attribute__((weak)) RsGlobalType stub_RsGlobal asm("RsGlobal");
// CDraw::ms_fFOV (Renderer/Draw.cpp).
__attribute__((weak)) float stub_msFOV asm("_ZN5CDraw7ms_fFOVE");

static void ResetCamera() {
    std::memset(static_cast<void*>(&TheCamera), 0, sizeof(CCamera));
    TheCamera.m_viewMatrix.xx = 1.0f;
    TheCamera.m_viewMatrix.yy = 1.0f;
    TheCamera.m_viewMatrix.zz = 1.0f;
    RsGlobal.maximumWidth = 800;
    RsGlobal.maximumHeight = 600;
    stub_msFOV = 70.0f;
}

static void TestCalcScreenCoors() {
    ResetCamera();
    CVector result(-1.0f, -1.0f, -1.0f);
    float scaleX = -1.0f, scaleY = -1.0f;
    // recipZ = 0.25; x = 2*0.25*800, y = 3*0.25*600,
    // scales 0.25*800 / 0.25*600 times 70/70.
    CHECK(CalcScreenCoors(CVector(2.0f, 3.0f, 4.0f), &result,
                          &scaleX, &scaleY));
    CHECK(result.x == 400.0f && result.y == 450.0f &&
          result.z == 4.0f);
    CHECK(scaleX == 200.0f && scaleY == 150.0f);

    // FOV 35 doubles only the scales, not the coordinates.
    stub_msFOV = 35.0f;
    CHECK(CalcScreenCoors(CVector(2.0f, 3.0f, 4.0f), &result,
                          &scaleX, &scaleY));
    CHECK(result.x == 400.0f && result.y == 450.0f);
    CHECK(scaleX == 400.0f && scaleY == 300.0f);
    stub_msFOV = 70.0f;

    // pScaleX == pScaleY alias quirk: the height store wins
    // and the FOV factor is applied twice (150 * 2 * 2).
    stub_msFOV = 35.0f;
    float scale = -1.0f;
    CHECK(CalcScreenCoors(CVector(2.0f, 3.0f, 4.0f), &result,
                          &scale, &scale));
    CHECK(scale == 600.0f);
    stub_msFOV = 70.0f;

    // z == 1 exactly, z < 1, z negative and z NaN all
    // reject, leave the raw camera-space point in *pResult
    // and do not touch the scales.
    const float badZ[] = {1.0f, 0.5f, -5.0f, kNaN};
    for (float z : badZ) {
        result = CVector(-1.0f, -1.0f, -1.0f);
        scaleX = scaleY = -7.0f;
        CHECK(!CalcScreenCoors(CVector(2.0f, 3.0f, z), &result,
                               &scaleX, &scaleY));
        // For z NaN the 0 * NaN terms in operator* poison
        // x/y too; the finite cases keep the raw point.
        CHECK(std::isnan(z) ? std::isnan(result.x) &&
                                  std::isnan(result.y)
                            : result.x == 2.0f &&
                                  result.y == 3.0f);
        CHECK(result.z == z || std::isnan(result.z));
        CHECK(scaleX == -7.0f && scaleY == -7.0f);
    }

    // The view matrix is really applied (translation here).
    TheCamera.m_viewMatrix.tx = 2.0f;
    TheCamera.m_viewMatrix.ty = -1.0f;
    TheCamera.m_viewMatrix.tz = 2.0f;
    CHECK(CalcScreenCoors(CVector(0.0f, 1.0f, 2.0f), &result,
                          &scaleX, &scaleY));
    CHECK(result.x == 400.0f && result.y == 0.0f &&
          result.z == 4.0f);

    // Two-argument overload: same projection, no scales.
    ResetCamera();
    CHECK(CalcScreenCoors(CVector(2.0f, 3.0f, 4.0f), &result));
    CHECK(result.x == 400.0f && result.y == 450.0f &&
          result.z == 4.0f);
    result = CVector(-1.0f, -1.0f, -1.0f);
    CHECK(!CalcScreenCoors(CVector(2.0f, 3.0f, 1.0f), &result));
    CHECK(result.x == 2.0f && result.y == 3.0f &&
          result.z == 1.0f);
    CHECK(!CalcScreenCoors(CVector(2.0f, 3.0f, kNaN), &result));
    CHECK(std::isnan(result.z));
}

static void TestCrossFiniteLine() {
    // Infinite line y = 0 (Base 0,0 Delta 1,0): side = y.
    CHECK(DoesInfiniteLineCrossFiniteLine(0.0f, 1.0f, 0.0f, -1.0f,
                                          0.0f, 0.0f, 1.0f, 0.0f));
    CHECK(!DoesInfiniteLineCrossFiniteLine(0.0f, 1.0f, 0.0f, 2.0f,
                                           0.0f, 0.0f, 1.0f, 0.0f));
    // Endpoint exactly on the line: product 0, no cross.
    CHECK(!DoesInfiniteLineCrossFiniteLine(0.0f, 0.0f, 0.0f, -1.0f,
                                           0.0f, 0.0f, 1.0f, 0.0f));
    // Zero Delta: both sides 0.
    CHECK(!DoesInfiniteLineCrossFiniteLine(0.0f, 1.0f, 0.0f, -1.0f,
                                           0.0f, 0.0f, 0.0f, 0.0f));
    // NaN product returns true (cset lt quirk).
    CHECK(DoesInfiniteLineCrossFiniteLine(kNaN, 1.0f, 0.0f, -1.0f,
                                          0.0f, 0.0f, 1.0f, 0.0f));
    // Vertical line x = 10: side = -(x - 10).
    CHECK(DoesInfiniteLineCrossFiniteLine(5.0f, 0.0f, 15.0f, 0.0f,
                                          10.0f, 0.0f, 0.0f, 1.0f));
    CHECK(!DoesInfiniteLineCrossFiniteLine(5.0f, 0.0f, 6.0f, 0.0f,
                                           10.0f, 0.0f, 0.0f, 1.0f));
}

static void TestTouchScreen() {
    ResetCamera(); // 800x600
    // Base strictly inside: Delta ignored, even zero/NaN.
    CHECK(DoesInfiniteLineTouchScreen(400.0f, 300.0f, 0.0f, 0.0f));
    CHECK(DoesInfiniteLineTouchScreen(400.0f, 300.0f, kNaN, kNaN));
    // Lines through the screen from outside / on the edge.
    CHECK(DoesInfiniteLineTouchScreen(-100.0f, 300.0f, 1.0f, 0.0f));
    CHECK(DoesInfiniteLineTouchScreen(0.0f, 300.0f, 1.0f, 0.0f));
    CHECK(DoesInfiniteLineTouchScreen(400.0f, -100.0f, 0.0f, 1.0f));
    CHECK(DoesInfiniteLineTouchScreen(-100.0f, -100.0f, 1.0f, 1.0f));
    // Lines missing the screen.
    CHECK(!DoesInfiniteLineTouchScreen(-100.0f, -100.0f, 1.0f, 0.0f));
    CHECK(!DoesInfiniteLineTouchScreen(900.0f, 300.0f, 0.0f, 1.0f));
    CHECK(!DoesInfiniteLineTouchScreen(400.0f, 700.0f, 1.0f, 0.0f));
    // Zero Delta outside: no edge is crossed.
    CHECK(!DoesInfiniteLineTouchScreen(-100.0f, 300.0f, 0.0f, 0.0f));
    // NaN base "touches" (NaN product quirk).
    CHECK(DoesInfiniteLineTouchScreen(kNaN, 300.0f, 1.0f, 0.0f));
}

static void TestIsPointInsideLine() {
    // Line y = 0, Delta (1,0): side = TestPointY.
    CHECK(IsPointInsideLine(0.0f, 0.0f, 1.0f, 0.0f, 5.0f, 2.0f,
                            2.0f)); // equality counts
    CHECK(!IsPointInsideLine(0.0f, 0.0f, 1.0f, 0.0f, 5.0f, 2.0f,
                             2.5f));
    CHECK(!IsPointInsideLine(0.0f, 0.0f, 1.0f, 0.0f, 5.0f, -1.0f,
                             0.0f));
    // Line x = 0, Delta (0,1): side = -TestPointX.
    CHECK(IsPointInsideLine(0.0f, 0.0f, 0.0f, 1.0f, -3.0f, 0.0f,
                            1.0f));
    CHECK(!IsPointInsideLine(0.0f, 0.0f, 0.0f, 1.0f, 3.0f, 0.0f,
                             1.0f));
    // NaN never counts as inside.
    CHECK(!IsPointInsideLine(0.0f, 0.0f, 1.0f, 0.0f, 5.0f, kNaN,
                             0.0f));
    CHECK(!IsPointInsideLine(0.0f, 0.0f, 1.0f, 0.0f, 5.0f, 2.0f,
                             kNaN));
}

static CActiveOccluder MakeSquare() {
    CActiveOccluder occ;
    std::memset(static_cast<void*>(&occ), 0, sizeof(occ));
    occ.Lines[0] = COcclusionLine{0.0f, 0.0f, 1.0f, 0.0f, 1.0f};
    occ.Lines[1] = COcclusionLine{10.0f, 0.0f, 0.0f, 1.0f, 1.0f};
    occ.Lines[2] = COcclusionLine{10.0f, 10.0f, -1.0f, 0.0f, 1.0f};
    occ.Lines[3] = COcclusionLine{0.0f, 10.0f, 0.0f, -1.0f, 1.0f};
    occ.LinesUsed = 4;
    return occ;
}

static void TestWithinOcclusionArea() {
    CActiveOccluder occ = MakeSquare();
    CHECK(occ.IsPointWithinOcclusionArea(5.0f, 5.0f, 0.0f));
    CHECK(occ.IsPointWithinOcclusionArea(5.0f, 5.0f, 5.0f));
    CHECK(!occ.IsPointWithinOcclusionArea(5.0f, 5.0f, 5.5f));
    CHECK(!occ.IsPointWithinOcclusionArea(-1.0f, 5.0f, 0.0f));
    CHECK(!occ.IsPointWithinOcclusionArea(5.0f, 11.0f, 0.0f));
    CHECK(!occ.IsPointWithinOcclusionArea(kNaN, 5.0f, 0.0f));
    CHECK(!occ.IsPointWithinOcclusionArea(5.0f, 5.0f, kNaN));
    // Quirk: zero / negative LinesUsed counts as within.
    occ.LinesUsed = 0;
    CHECK(occ.IsPointWithinOcclusionArea(-100.0f, -100.0f, 0.0f));
    occ.LinesUsed = -1;
    CHECK(occ.IsPointWithinOcclusionArea(-100.0f, -100.0f, 0.0f));
}

static void TestBehindOccluder() {
    ResetCamera();
    // Camera at (-10,0,0) via the simple transform.
    TheCamera.m_transform.m_translate = CVector(-10.0f, 0.0f, 0.0f);
    CActiveOccluder occ;
    std::memset(static_cast<void*>(&occ), 0, sizeof(occ));
    occ.FaceNormals[0] = CVector(1.0f, 0.0f, 0.0f); // plane x = 0
    occ.FaceOffset[0] = 0.0f;
    occ.FacesUsed = 1;

    CHECK(occ.IsPointBehindOccluder(CVector(10.0f, 0.0f, 0.0f),
                                    1.0f));
    // Same side as the camera: not behind.
    CHECK(!occ.IsPointBehindOccluder(CVector(-10.0f, 0.0f, 0.0f),
                                     1.0f));
    // Within Radius of the plane: not behind; exactly
    // Radius away still counts.
    CHECK(!occ.IsPointBehindOccluder(CVector(0.5f, 0.0f, 0.0f),
                                     1.0f));
    CHECK(occ.IsPointBehindOccluder(CVector(1.0f, 0.0f, 0.0f),
                                    1.0f));
    // NaN position / radius: not behind.
    CHECK(!occ.IsPointBehindOccluder(CVector(kNaN, 0.0f, 0.0f),
                                     1.0f));
    CHECK(!occ.IsPointBehindOccluder(CVector(10.0f, 0.0f, 0.0f),
                                     kNaN));

    // m_pMat wins over m_transform for the camera position:
    // matrix says camera at (+10,0,0), same side as the
    // point, so no longer behind.
    CMatrix camMat;
    std::memset(static_cast<void*>(&camMat), 0, sizeof(camMat));
    camMat.tx = 10.0f;
    TheCamera.m_pMat = &camMat;
    CHECK(!occ.IsPointBehindOccluder(CVector(10.0f, 0.0f, 0.0f),
                                     1.0f));
    TheCamera.m_pMat = nullptr;

    // A second face can veto: plane y = 0, camera y = 0 is
    // on the plane, product 0 counts as not behind.
    occ.FaceNormals[1] = CVector(0.0f, 1.0f, 0.0f);
    occ.FaceOffset[1] = 0.0f;
    occ.FacesUsed = 2;
    CHECK(!occ.IsPointBehindOccluder(CVector(10.0f, 10.0f, 0.0f),
                                     1.0f));

    // Quirk: zero / negative FacesUsed counts as behind.
    occ.FacesUsed = 0;
    CHECK(occ.IsPointBehindOccluder(CVector(kNaN, kNaN, kNaN),
                                    kNaN));
    occ.FacesUsed = -1;
    CHECK(occ.IsPointBehindOccluder(CVector(0.0f, 0.0f, 0.0f),
                                    1.0f));
}

int main() {
    TestCalcScreenCoors();
    TestCrossFiniteLine();
    TestTouchScreen();
    TestIsPointInsideLine();
    TestWithinOcclusionArea();
    TestBehindOccluder();
    if (failures == 0)
        std::printf("test_occlusion_free: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
