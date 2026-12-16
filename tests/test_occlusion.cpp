// Host tests for COcclusion (reversed, not device-verified).
// Symbols already reversed in other TUs get weak stubs up front
// (strong definitions there win); COccluder::ProcessOneOccluder
// is still unmapped, so its stub is strong and scripted.
// CDraw::ms_fFOV / RsGlobal have no reversed definition yet,
// so those data stubs are strong too.

#include "../source/game/Renderer/Occlusion.h"
#include "../source/game/Core/Camera.h" // CCamera/TheCamera
#include "../source/game/Core/Game.h"   // CGame::currArea
#include "../source/game/Maths/Maths.h" // operator*(CMatrix, CVector)

#include <cmath>
#include <cstdio>
#include <cstring>

#undef NDEBUG
static int failures;
#define CHECK(cond)                                                        \
    do {                                                                   \
        if (!(cond)) {                                                     \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            failures++;                                                    \
        }                                                                  \
    } while (0)

// ---- weak stubs (already reversed elsewhere) --------------------------
// TheCamera (Core/Camera.cpp). Plain storage: fields are set
// directly, no virtual call is made through it.
__attribute__((weak)) alignas(16) char stub_TheCamera[sizeof(CCamera)]
    asm("TheCamera");
// CGame::currArea (Core/Game.cpp).
__attribute__((weak)) eVisibleArea stub_currArea
    asm("_ZN5CGame8currAreaE");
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

// ---- strong stubs (unmapped externals) --------------------------------
static int g_processCalls;
static int g_callIndex[64];
static bool g_callInterior[64];
static bool g_processResult[64];
static int16 g_processDist[64];
static int8 g_processLinesUsed[64];

bool COccluder::ProcessOneOccluder(CActiveOccluder* active) {
    const int call = g_processCalls++;
    const bool interior =
        this >= COcclusion::aInteriorOccluders &&
        this < COcclusion::aInteriorOccluders + 40;
    if (call < 64) {
        g_callInterior[call] = interior;
        g_callIndex[call] = static_cast<int>(
            interior ? this - COcclusion::aInteriorOccluders
                     : this - COcclusion::aOccluders);
    }
    std::memset(static_cast<void*>(active), 0, sizeof(*active));
    active->DistToCam = g_processDist[call < 64 ? call : 63];
    // A small square far from every other call's square, so
    // the duplicate-cull phase leaves these alone unless a
    // test scripts LinesUsed=0.
    active->LinesUsed = g_processLinesUsed[call < 64 ? call : 63];
    const float lo = call * 10000.0f - 5.0f;
    const float hi = call * 10000.0f + 5.0f;
    active->Lines[0] = COcclusionLine{lo, lo, 1.0f, 0.0f, 1.0f};
    active->Lines[1] = COcclusionLine{hi, lo, 0.0f, 1.0f, 1.0f};
    active->Lines[2] = COcclusionLine{hi, hi, -1.0f, 0.0f, 1.0f};
    active->Lines[3] = COcclusionLine{lo, hi, 0.0f, -1.0f, 1.0f};
    return g_processResult[call < 64 ? call : 63];
}

float stub_msFOV asm("_ZN5CDraw7ms_fFOVE") = 70.0f;
struct TestRsGlobal {
    uint8 pad[0x8];
    int32 maximumWidth;
    int32 maximumHeight;
};
TestRsGlobal stub_RsGlobal asm("RsGlobal") = {{}, 1000, 1000};

// ---- helpers ----------------------------------------------------------
static void Reset() {
    COcclusion::Init();
    COcclusion::NumActiveOccluders = 0;
    COcclusion::bRenderShadows = false;
    std::memset(COcclusion::aOccluders, 0,
                sizeof(COcclusion::aOccluders));
    std::memset(COcclusion::aInteriorOccluders, 0,
                sizeof(COcclusion::aInteriorOccluders));
    std::memset(static_cast<void*>(COcclusion::aActiveOccluders), 0,
                sizeof(COcclusion::aActiveOccluders));
    CGame::currArea = AREA_MAIN_MAP;
    std::memset(static_cast<void*>(&TheCamera), 0, sizeof(CCamera));
    TheCamera.m_viewMatrix.xx = 1.0f;
    TheCamera.m_viewMatrix.yy = 1.0f;
    TheCamera.m_viewMatrix.zz = 1.0f;
    stub_msFOV = 70.0f;
    stub_RsGlobal.maximumWidth = 1000;
    stub_RsGlobal.maximumHeight = 1000;
    g_processCalls = 0;
    for (int i = 0; i < 64; ++i) {
        g_processResult[i] = true;
        g_processDist[i] = static_cast<int16>(10 + i * 10);
        g_processLinesUsed[i] = 4;
    }
}

// Square [lo,hi]x[lo,hi] as 4 lines, inside = value >= 0.
static void SetSquare(CActiveOccluder& active, float lo, float hi) {
    active.LinesUsed = 4;
    active.Lines[0] = COcclusionLine{lo, lo, 1.0f, 0.0f, 1.0f};
    active.Lines[1] = COcclusionLine{hi, lo, 0.0f, 1.0f, 1.0f};
    active.Lines[2] = COcclusionLine{hi, hi, -1.0f, 0.0f, 1.0f};
    active.Lines[3] = COcclusionLine{lo, hi, 0.0f, -1.0f, 1.0f};
}

int main() {
    // Init quirk: NumActiveOccluders/bRenderShadows untouched.
    Reset();
    COcclusion::NumOccludersOnMap = 7;
    COcclusion::NumInteriorOccludersOnMap = 3;
    COcclusion::NumActiveOccluders = 5;
    COcclusion::bRenderShadows = true;
    COcclusion::FarAwayList = 1;
    COcclusion::NearbyList = 2;
    COcclusion::ListWalkThroughFA = 3;
    COcclusion::PreviousListWalkThroughFA = 4;
    COcclusion::Init();
    CHECK(COcclusion::NumOccludersOnMap == 0);
    CHECK(COcclusion::NumInteriorOccludersOnMap == 0);
    CHECK(COcclusion::FarAwayList == -1);
    CHECK(COcclusion::NearbyList == -1);
    CHECK(COcclusion::ListWalkThroughFA == -1);
    CHECK(COcclusion::PreviousListWalkThroughFA == -1);
    CHECK(COcclusion::NumActiveOccluders == 5);
    CHECK(COcclusion::bRenderShadows);

    // AddOne: fixed-point centre/dims, rotation bytes, list push.
    Reset();
    COcclusion::AddOne(10.26f, -3.7f, 100.0f, 5.9f, 10.2f, 3.99f,
                       90.0f, -90.0f, 765.0f, 1, false);
    CHECK(COcclusion::NumOccludersOnMap == 1);
    CHECK(COcclusion::FarAwayList == 0);
    const COccluder& occ0 = COcclusion::aOccluders[0];
    CHECK(occ0.iCenterX == 41);   // trunc(10.26*4)
    CHECK(occ0.iCenterY == -14);  // trunc(-3.7*4)
    CHECK(occ0.iCenterZ == 400);
    CHECK(occ0.iWidth == 20);     // trunc(5.9)*4
    CHECK(occ0.iLength == 40);    // trunc(10.2)*4
    CHECK(occ0.iHeight == 12);    // trunc(3.99)*4
    CHECK(occ0.iRotZ == 64);      // 90 deg
    CHECK(occ0.iRotY == 192);     // -90 -> 270 deg
    CHECK(occ0.iRotX == 32);      // 765 -> 45 deg
    CHECK(occ0.NextInList == -1);
    CHECK(occ0.bDontStream != 0);
    COcclusion::AddOne(0, 0, 0, 5, 5, 5, 360.0f, 359.9f, -360.0f, 0,
                       false);
    CHECK(COcclusion::NumOccludersOnMap == 2);
    CHECK(COcclusion::FarAwayList == 1);
    CHECK(COcclusion::aOccluders[1].NextInList == 0);
    CHECK(COcclusion::aOccluders[1].bDontStream == 0);
    CHECK(COcclusion::aOccluders[1].iRotZ == 0);   // 360 -> 256 -> 0
    CHECK(COcclusion::aOccluders[1].iRotY == 255); // 359.9 deg
    CHECK(COcclusion::aOccluders[1].iRotX == 0);   // -360 -> 0

    // AddOne zero-dimension quirk table (width, length, height).
    struct {
        float w, l, h;
        bool added;
    } zeroCases[] = {
        {5, 5, 5, true},       {0.5f, 5, 5, true},
        {5, 0.5f, 5, false},   {5, 5, 0.5f, false},
        {0.5f, 0.5f, 5, true}, {0.5f, 5, 0.5f, true},
        {5, 0.5f, 0.5f, false},{0.5f, 0.5f, 0.5f, false},
    };
    for (const auto& c : zeroCases) {
        Reset();
        COcclusion::AddOne(0, 0, 0, c.w, c.l, c.h, 0, 0, 0, 0, false);
        CHECK((COcclusion::NumOccludersOnMap == 1) == c.added);
    }

    // AddOne interior: no list linking, slot word preserved.
    Reset();
    COcclusion::aInteriorOccluders[0].NextInList = 7;
    COcclusion::aInteriorOccluders[0].bDontStream = 1;
    COcclusion::AddOne(1, 2, 3, 4, 5, 6, 0, 0, 0, 0, true);
    CHECK(COcclusion::NumInteriorOccludersOnMap == 1);
    CHECK(COcclusion::NumOccludersOnMap == 0);
    CHECK(COcclusion::FarAwayList == -1);
    CHECK(COcclusion::aInteriorOccluders[0].NextInList == 7);
    CHECK(COcclusion::aInteriorOccluders[0].bDontStream != 0);
    CHECK(COcclusion::aInteriorOccluders[0].iCenterX == 4);
    // Caps: 40 interior / 1000 map reject.
    COcclusion::NumInteriorOccludersOnMap = 40;
    COcclusion::AddOne(0, 0, 0, 5, 5, 5, 0, 0, 0, 0, true);
    CHECK(COcclusion::NumInteriorOccludersOnMap == 40);
    COcclusion::NumOccludersOnMap = 1000;
    COcclusion::AddOne(0, 0, 0, 5, 5, 5, 0, 0, 0, 0, false);
    CHECK(COcclusion::NumOccludersOnMap == 1000);

    // OccluderHidesBehind.
    Reset();
    CActiveOccluder a{}, b{};
    SetSquare(b, 0.0f, 10.0f);
    a.LinesUsed = 1;
    a.Lines[0] = COcclusionLine{2, 2, 1, 0, 3}; // (2,2)->(5,2)
    CHECK(COcclusion::OccluderHidesBehind(&a, &b));
    a.Lines[0] = COcclusionLine{8, 5, 1, 0, 5}; // end (13,5) outside
    CHECK(!COcclusion::OccluderHidesBehind(&a, &b));
    a.LinesUsed = 0;
    b.LinesUsed = 0;
    CHECK(COcclusion::OccluderHidesBehind(&a, &b));
    b.LinesUsed = -1; // unsigned re-read quirk
    CHECK(!COcclusion::OccluderHidesBehind(&a, &b));
    a.LinesUsed = -1;
    b.LinesUsed = 4;
    CHECK(COcclusion::OccluderHidesBehind(&a, &b));
    a.LinesUsed = 1;
    b.LinesUsed = 0;
    CHECK(COcclusion::OccluderHidesBehind(&a, &b));
    b.LinesUsed = -2;
    CHECK(COcclusion::OccluderHidesBehind(&a, &b));

    // IsPositionOccluded.
    Reset();
    COcclusion::NumActiveOccluders = 1;
    CActiveOccluder& active = COcclusion::aActiveOccluders[0];
    SetSquare(active, -200.0f, 200.0f);
    active.DistToCam = 5;
    active.FacesUsed = 1;
    active.FaceNormals[0] = CVector(0, 0, 1);
    active.FaceOffset[0] = 5.0f;
    CHECK(COcclusion::IsPositionOccluded(CVector(0, 0, 10), 1.0f));
    active.DistToCam = 9; // depth 9 <= 9
    CHECK(!COcclusion::IsPositionOccluded(CVector(0, 0, 10), 1.0f));
    active.DistToCam = 5;
    // screenRadius 300 > line value 200.
    CHECK(!COcclusion::IsPositionOccluded(CVector(0, 0, 10), 3.0f));
    active.FacesUsed = 0; // line test alone occludes
    CHECK(COcclusion::IsPositionOccluded(CVector(0, 0, 10), 1.0f));
    active.FacesUsed = 1;
    active.FaceOffset[0] = 9.5f; // |side| 0.5 < radius
    CHECK(!COcclusion::IsPositionOccluded(CVector(0, 0, 10), 1.0f));
    active.FaceOffset[0] = -5.0f; // camera same side as pos
    CHECK(!COcclusion::IsPositionOccluded(CVector(0, 0, 10), 1.0f));
    active.FaceOffset[0] = 5.0f;
    CHECK(!COcclusion::IsPositionOccluded(CVector(0, 0, 0.5f), 1.0f));
    COcclusion::NumActiveOccluders = 0;
    CHECK(!COcclusion::IsPositionOccluded(CVector(0, 0, 10), 1.0f));
    COcclusion::NumActiveOccluders = -1;
    CHECK(!COcclusion::IsPositionOccluded(CVector(0, 0, 10), 1.0f));
    // Camera position via m_pMat: camera past the face plane.
    COcclusion::NumActiveOccluders = 1;
    alignas(16) static char camMatStorage[sizeof(CMatrix)] = {};
    CMatrix* camMat = reinterpret_cast<CMatrix*>(camMatStorage);
    camMat->tz = 20.0f;
    TheCamera.m_pMat = camMat;
    CHECK(!COcclusion::IsPositionOccluded(CVector(0, 0, 10), 1.0f));
    TheCamera.m_pMat = nullptr;
    CHECK(COcclusion::IsPositionOccluded(CVector(0, 0, 10), 1.0f));

    // ProcessBeforeRendering, interior area.
    Reset();
    CGame::currArea = AREA_HOTEL;
    COcclusion::NumInteriorOccludersOnMap = 3;
    g_processResult[1] = false;
    COcclusion::ProcessBeforeRendering();
    CHECK(g_processCalls == 3);
    CHECK(g_callInterior[0] && g_callIndex[0] == 0);
    CHECK(g_callInterior[2] && g_callIndex[2] == 2);
    CHECK(COcclusion::NumActiveOccluders == 2);
    CHECK(COcclusion::aActiveOccluders[0].DistToCam == 10);
    CHECK(COcclusion::aActiveOccluders[1].DistToCam == 30);
    // Active cap: 40 interior, only 28 processed.
    Reset();
    CGame::currArea = AREA_HOTEL;
    COcclusion::NumInteriorOccludersOnMap = 40;
    COcclusion::ProcessBeforeRendering();
    CHECK(g_processCalls == 28);
    CHECK(COcclusion::NumActiveOccluders == 28);

    // Duplicate cull: DistToCam 30/10/20 with no lines; each
    // farther active is hidden by a nearer one, leaving only
    // the nearest.
    Reset();
    CGame::currArea = AREA_HOTEL;
    COcclusion::NumInteriorOccludersOnMap = 3;
    g_processDist[0] = 30;
    g_processDist[1] = 10;
    g_processDist[2] = 20;
    g_processLinesUsed[0] = g_processLinesUsed[1] =
        g_processLinesUsed[2] = 0;
    COcclusion::ProcessBeforeRendering();
    CHECK(COcclusion::NumActiveOccluders == 1);
    CHECK(COcclusion::aActiveOccluders[0].DistToCam == 10);

    // ProcessBeforeRendering, main map list walk.
    Reset();
    // [0] far (centre x=1000), [1] near (10), [2] near (20).
    COcclusion::aOccluders[0].iCenterX = 4000;
    COcclusion::aOccluders[1].iCenterX = 40;
    COcclusion::aOccluders[2].iCenterX = 80;
    for (int i = 0; i < 3; ++i) {
        COcclusion::aOccluders[i].iLength = 40;
        COcclusion::aOccluders[i].iWidth = 40;
    }
    COcclusion::aOccluders[0].NextInList = 1;
    COcclusion::aOccluders[1].NextInList = 2;
    COcclusion::aOccluders[2].NextInList = -1;
    COcclusion::FarAwayList = 0;
    COcclusion::ProcessBeforeRendering();
    CHECK(COcclusion::FarAwayList == 0);
    CHECK(COcclusion::aOccluders[0].NextInList == -1);
    CHECK(COcclusion::NearbyList == 2);
    CHECK(COcclusion::aOccluders[2].NextInList == 1);
    CHECK(COcclusion::aOccluders[1].NextInList == -1);
    CHECK(COcclusion::ListWalkThroughFA == -1);
    CHECK(g_processCalls == 2);
    CHECK(g_callIndex[0] == 2 && g_callIndex[1] == 1);
    CHECK(COcclusion::NumActiveOccluders == 2);
    // Camera jumps away: nearby occluders move back to far list
    // (still processed first this call).
    TheCamera.m_transform.m_translate = CVector(10000, 0, 0);
    COcclusion::ProcessBeforeRendering();
    CHECK(g_processCalls == 4);
    CHECK(COcclusion::NumActiveOccluders == 2);
    CHECK(COcclusion::NearbyList == -1);
    CHECK(COcclusion::FarAwayList == 1);
    CHECK(COcclusion::aOccluders[1].NextInList == 2);
    CHECK(COcclusion::aOccluders[2].NextInList == 0);
    CHECK(COcclusion::aOccluders[0].NextInList == -1);

    // Far-away walk cap: 16 entries per call, then resume.
    Reset();
    for (int i = 0; i < 20; ++i) {
        COcclusion::aOccluders[i].iCenterX = 4000; // far
        COcclusion::aOccluders[i].NextInList =
            static_cast<int16>(i < 19 ? i + 1 : -1);
    }
    COcclusion::FarAwayList = 0;
    COcclusion::ProcessBeforeRendering();
    CHECK(COcclusion::ListWalkThroughFA == 16);
    CHECK(COcclusion::PreviousListWalkThroughFA == 15);
    CHECK(COcclusion::NearbyList == -1);
    CHECK(COcclusion::NumActiveOccluders == 0);
    COcclusion::ProcessBeforeRendering();
    CHECK(COcclusion::ListWalkThroughFA == -1);
    CHECK(COcclusion::PreviousListWalkThroughFA == 19);

    // Nearby list with nothing hiding: order/distances kept.
    Reset();
    for (int i = 0; i < 3; ++i) {
        COcclusion::aOccluders[i].iCenterX = 40;
        COcclusion::aOccluders[i].NextInList =
            static_cast<int16>(i < 2 ? i + 1 : -1);
    }
    COcclusion::NearbyList = 0;
    g_processDist[0] = 30;
    g_processDist[1] = 10;
    g_processDist[2] = 20;
    COcclusion::ProcessBeforeRendering();
    CHECK(COcclusion::NumActiveOccluders == 3);
    CHECK(COcclusion::aActiveOccluders[0].DistToCam == 30);
    CHECK(COcclusion::NearbyList == 0);

    if (failures == 0)
        std::printf("test_occlusion: all checks passed\n");
    return failures ? 1 : 0;
}
