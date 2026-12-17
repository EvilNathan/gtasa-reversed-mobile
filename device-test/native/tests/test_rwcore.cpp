// Differential A/B: RenderWare core pure math/helpers.
//
// Scope: only paths that touch no RwEngineInstance globals, device or
// render state (the harness never opens the engine in either library),
// so the following are deliberately NOT called here:
//  - RwV3d/RwV2d length/normalize/transform, _rwSqrt/_rwInvSqrt,
//    RwMatrixMultiply/OrthoNormalize/Rotate/QueryRotate/Invert and the
//    pre/post-concat paths of RwMatrixTransform /
//    RwMatrixRotateOneMinusCosineSine: sqrt tables / multFn /
//    optimizations live in engine globals.
//  - Invalid combine types and RwGeometryTriangleSetMaterial's append
//    path: RwErrorSet / engine realloc.
//  - RwRGBA pixel/gamma helpers (engine fn pointers / gamma table),
//    RwRect (no pure helper symbol exists in the ledger).
// RpMorphTargetCalcBoundingSphere is exercised only with identical
// verts (maxDistSq == 0), the one path that never calls _rwSqrt.
// Layouts are local ABI adapters from the reversed headers
// (Maths/Quaternion.h, Renderer/RwMatrix.h, RwVector.h, RwColorFree.h,
// RwBBoxFree.h, RwGeometry.h, Peds/ClothesBuilder.h); no source header
// is included. Mangled names are verbatim from ledger/functions-arm64.csv.
#include "../framework.h"
#include <cstddef>

namespace {

// ---- ABI adapters (sizes/offsets per reversed headers) ----
struct V3 { float x, y, z; };                       // RwV3d, 0x0C
struct V2 { float x, y; };                          // RwV2d, 0x08 (no pure symbol)
struct Rect { int32_t x, y, w, h; };                // RwRect, 0x10 (no pure symbol)
struct RGBA { uint8_t r, g, b, a; };                // RwRGBA/CRGBA, 0x04
struct RGBAReal { float r, g, b, a; };              // RwRGBAReal, 0x10 (no pure symbol)
struct Mat {                                        // RwMatrixTag, 0x40
    V3 right; uint32_t flags;                       // 0x00 / 0x0C
    V3 up;    uint32_t pad1;                        // 0x10 / 0x1C
    V3 at;    uint32_t pad2;                        // 0x20 / 0x2C
    V3 pos;   uint32_t pad3;                        // 0x30 / 0x3C
};
struct Tol { float normal, orthogonal, identity; }; // RwMatrixTolerance, 0x0C
struct BBox { V3 sup, inf; };                       // RwBBox, 0x18
struct Sphere { V3 center; float radius; };         // RwSphere, 0x10
struct Tri { uint16_t v[3]; int16_t matIndex; };    // RpTriangle, 0x08
struct Geom {                                       // RpGeometry, 0xA8
    uint8_t object[0x10];                           // 0x00
    uint32_t flags;                                 // 0x10
    uint16_t lockedSinceLastInst;                   // 0x14
    int16_t refCount;                               // 0x16
    int32_t numTriangles;                           // 0x18
    int32_t numVertices;                            // 0x1C
    int32_t numMorphTargets;                        // 0x20
    int32_t numTexCoordSets;                        // 0x24
    void** materials;                               // 0x28 matList.materials
    int32_t numMaterials;                           // 0x30 matList.numMaterials
    int32_t matListSpace;                           // 0x34 matList.space
    Tri* triangles;                                 // 0x38
    void* preLitLum;                                // 0x40
    void* texCoords[8];                             // 0x48
    void* vertexBuffer;                             // 0x88
    void* mesh;                                     // 0x90
    void* repEntry;                                 // 0x98
    void* morphTarget;                              // 0xA0
};
struct Morph {                                      // RpMorphTarget, 0x28
    Geom* parentGeom;                               // 0x00
    Sphere boundingSphere;                          // 0x08
    V3* verts;                                      // 0x18
    V3* normals;                                    // 0x20
};
struct Mesh {                                       // RpMesh, 0x20
    void* indices; uint32_t numIndices; uint32_t pad0C;
    void* material; uint32_t indexOffset; uint32_t pad1C;
};
struct MeshHeader {                                 // RpMeshHeader, 0x18
    uint32_t flags; uint16_t numMeshes; uint16_t serialNum;
    uint32_t totalIndicesInMesh; uint32_t firstMeshOffset;
    void* indexBuffer;
};

static_assert(sizeof(V3) == 0xC && sizeof(V2) == 0x8 && sizeof(Rect) == 0x10);
static_assert(sizeof(RGBA) == 0x4 && sizeof(RGBAReal) == 0x10);
static_assert(sizeof(Mat) == 0x40 && offsetof(Mat, flags) == 0xC &&
              offsetof(Mat, up) == 0x10 && offsetof(Mat, at) == 0x20 &&
              offsetof(Mat, pos) == 0x30);
static_assert(sizeof(Tol) == 0xC && sizeof(BBox) == 0x18 &&
              offsetof(BBox, inf) == 0xC);
static_assert(sizeof(Sphere) == 0x10 && offsetof(Sphere, radius) == 0xC);
static_assert(sizeof(Tri) == 0x8 && offsetof(Tri, matIndex) == 0x6);
static_assert(sizeof(Geom) == 0xA8 && offsetof(Geom, flags) == 0x10 &&
              offsetof(Geom, lockedSinceLastInst) == 0x14 &&
              offsetof(Geom, refCount) == 0x16 &&
              offsetof(Geom, numTriangles) == 0x18 &&
              offsetof(Geom, numVertices) == 0x1C &&
              offsetof(Geom, materials) == 0x28 &&
              offsetof(Geom, numMaterials) == 0x30 &&
              offsetof(Geom, triangles) == 0x38 &&
              offsetof(Geom, mesh) == 0x90 &&
              offsetof(Geom, morphTarget) == 0xA0);
static_assert(sizeof(Morph) == 0x28 && offsetof(Morph, boundingSphere) == 0x8 &&
              offsetof(Morph, verts) == 0x18 && offsetof(Morph, normals) == 0x20);
static_assert(sizeof(Mesh) == 0x20 && sizeof(MeshHeader) == 0x18 &&
              offsetof(MeshHeader, numMeshes) == 0x4 &&
              offsetof(MeshHeader, firstMeshOffset) == 0xC);

float fbits(uint32_t b) { float f; std::memcpy(&f, &b, 4); return f; }
const float kNaN = fbits(0x7FC00000u);
const float kInf = fbits(0x7F800000u);
const float kNegZero = fbits(0x80000000u);

Mat identityMat(uint32_t flags = 0x20003u) {
    Mat m{};
    m.right = {1, 0, 0}; m.up = {0, 1, 0}; m.at = {0, 0, 1}; m.pos = {0, 0, 0};
    m.flags = flags;
    // Pad sentinels must be large as floats: small bit patterns
    // (0x11111111 ~ 1e-28) pass expectMem's near-float tolerance
    // against a zeroed pad, which hid the Scale/Translate REPLACE
    // pad1 bug in the edge cases of round 1.
    m.pad1 = 0x40490FDBu; m.pad2 = 0xC0490FDBu; m.pad3 = 0x42F60000u;
    return m;
}
Mat randMat(dt::Ctx& c, float scale = 10.f) {
    Mat m;
    float* f = reinterpret_cast<float*>(&m);
    for (int i = 0; i < 16; ++i) f[i] = c.frand(-scale, scale);
    m.flags = static_cast<uint32_t>(c.irand(0, 0x7FFFFFFF));
    return m;
}
V3 randV3(dt::Ctx& c, float scale = 10.f) {
    return {c.frand(-scale, scale), c.frand(-scale, scale), c.frand(-scale, scale)};
}
// Compare defined fields only (pads may hold uninitialised stack bytes,
// e.g. RwMatrixRotateOneMinusCosineSine REPLACE memcpy's its rotation).
void expectMatDefined(dt::Ctx& c, const Mat& a, const Mat& b, const char* what) {
    c.expectMem(&a.right, &b.right, 16, what); // right + flags
    c.expectMem(&a.up, &b.up, sizeof(V3), what);
    c.expectMem(&a.at, &b.at, sizeof(V3), what);
    c.expectMem(&a.pos, &b.pos, sizeof(V3), what);
}

using MatScalarFn = float (*)(const Mat*);
using OptimizeFn = Mat* (*)(Mat*, const Tol*);
using UpdateFn = Mat* (*)(Mat*);
using ScaleFn = Mat* (*)(Mat*, const V3*, int32_t);
using TransformFn = Mat* (*)(Mat*, const Mat*, int32_t);
using RotateOMCSFn = Mat* (*)(Mat*, const V3*, float, float, int32_t);

} // namespace

DT_TEST(rwcore, matrix_errors,
        "_Z20_rwMatrixDeterminantPK11RwMatrixTag",
        "_Z24_rwMatrixOrthogonalErrorPK11RwMatrixTag",
        "_Z20_rwMatrixNormalErrorPK11RwMatrixTag",
        "_Z22_rwMatrixIdentityErrorPK11RwMatrixTag",
        "_Z16RwMatrixOptimizeP11RwMatrixTagPK17RwMatrixTolerance",
        "_Z14RwMatrixUpdateP11RwMatrixTag") {
    MatScalarFn oDet, rDet, oOrth, rOrth, oNorm, rNorm, oIdent, rIdent;
    OptimizeFn oOpt, rOpt;
    UpdateFn oUpd, rUpd;
    if (!c.pair("_Z20_rwMatrixDeterminantPK11RwMatrixTag", oDet, rDet)) return;
    if (!c.pair("_Z24_rwMatrixOrthogonalErrorPK11RwMatrixTag", oOrth, rOrth)) return;
    if (!c.pair("_Z20_rwMatrixNormalErrorPK11RwMatrixTag", oNorm, rNorm)) return;
    if (!c.pair("_Z22_rwMatrixIdentityErrorPK11RwMatrixTag", oIdent, rIdent)) return;
    if (!c.pair("_Z16RwMatrixOptimizeP11RwMatrixTagPK17RwMatrixTolerance", oOpt, rOpt)) return;
    if (!c.pair("_Z14RwMatrixUpdateP11RwMatrixTag", oUpd, rUpd)) return;

    Mat edges[10];
    edges[0] = identityMat();
    edges[1] = Mat{};                                   // all zero
    edges[2] = identityMat(0xFFFFFFFFu);
    edges[2].right.x = 2; edges[2].up.y = 3; edges[2].at.z = 4;
    edges[2].pos = {5, -6, 7};
    edges[3] = identityMat(0x3u);                       // rotZ 90 + pos
    edges[3].right = {0, 1, 0}; edges[3].up = {-1, 0, 0}; edges[3].pos = {1, 2, 3};
    edges[4] = identityMat(0u);                         // shear
    edges[4].right.y = 0.5f; edges[4].up.z = -2.f; edges[4].at.x = 3.f;
    edges[5] = identityMat(0x20000u);                   // -0 entries
    edges[5].right.y = kNegZero; edges[5].pos = {kNegZero, kNegZero, kNegZero};
    edges[6] = identityMat(0u);                         // huge
    edges[6].right.x = 1e30f; edges[6].up.y = 1e30f; edges[6].at.z = -1e30f;
    edges[7] = identityMat(0u);                         // tiny / denormal
    edges[7].right.x = 1e-30f; edges[7].up.y = fbits(1u); edges[7].at.z = 1e-45f;
    edges[8] = identityMat(0u);                         // inf
    edges[8].right.x = kInf; edges[8].up.y = -kInf;
    edges[9] = identityMat(0u);                         // NaN entry
    edges[9].up.x = kNaN;

    const Tol tols[] = {{0.01f, 0.01f, 0.01f}, {0, 0, 0}, {1e30f, 1e30f, 1e30f},
                        {-1, -1, -1}, {kNaN, kNaN, kNaN}, {0.5f, 0.25f, 2.f}};
    auto run = [&](const Mat& m, const Tol& tol, const char* tag) {
        c.expectF32(oDet(&m), rDet(&m), tag);
        c.expectF32(oOrth(&m), rOrth(&m), tag);
        c.expectF32(oNorm(&m), rNorm(&m), tag);
        c.expectF32(oIdent(&m), rIdent(&m), tag);
        Mat a = m, b = m;
        c.expectEq(oOpt(&a, &tol) == &a, rOpt(&b, &tol) == &b, tag);
        c.expectMem(&a, &b, sizeof(Mat), tag);
        Mat d = m, e = m;
        c.expectEq(oUpd(&d) == &d, rUpd(&e) == &e, tag);
        c.expectMem(&d, &e, sizeof(Mat), tag);
    };
    for (const Mat& m : edges)
        for (const Tol& t : tols) run(m, t, "matrix errors edge");
    for (int i = 0; i < 2000; ++i) {
        Mat m = randMat(c, (i % 4 == 0) ? 100.f : 2.f);
        run(m, tols[i % 6], "matrix errors random");
    }
}

DT_TEST(rwcore, matrix_combine,
        "_Z13RwMatrixScaleP11RwMatrixTagPK5RwV3d15RwOpCombineType",
        "_Z17RwMatrixTranslateP11RwMatrixTagPK5RwV3d15RwOpCombineType",
        "_Z17RwMatrixTransformP11RwMatrixTagPKS_15RwOpCombineType",
        "_Z32RwMatrixRotateOneMinusCosineSineP11RwMatrixTagPK5RwV3dff15RwOpCombineType") {
    ScaleFn oScale, rScale, oTrans, rTrans;
    TransformFn oXform, rXform;
    RotateOMCSFn oRot, rRot;
    if (!c.pair("_Z13RwMatrixScaleP11RwMatrixTagPK5RwV3d15RwOpCombineType", oScale, rScale)) return;
    if (!c.pair("_Z17RwMatrixTranslateP11RwMatrixTagPK5RwV3d15RwOpCombineType", oTrans, rTrans)) return;
    if (!c.pair("_Z17RwMatrixTransformP11RwMatrixTagPKS_15RwOpCombineType", oXform, rXform)) return;
    if (!c.pair("_Z32RwMatrixRotateOneMinusCosineSineP11RwMatrixTagPK5RwV3dff15RwOpCombineType", oRot, rRot)) return;

    const V3 vecs[] = {{0, 0, 0}, {1, 1, 1}, {-1, 2, -3},
                       {1e20f, 1e-20f, kNegZero}, {kInf, 1, -1}};
    // Scale / Translate: all three combine ops are engine-free.
    for (int32_t op = 0; op <= 2; ++op) {
        for (const V3& v : vecs) {
            Mat base = identityMat(0x20003u);
            base.right = {1, 2, 3}; base.up = {4, 5, 6};
            base.at = {7, 8, 9}; base.pos = {10, 11, 12};
            Mat a = base, b = base;
            c.expectEq(oScale(&a, &v, op) == &a, rScale(&b, &v, op) == &b, "Scale ret edge");
            c.expectMem(&a, &b, sizeof(Mat), "Scale edge");
            Mat d = base, e = base;
            c.expectEq(oTrans(&d, &v, op) == &d, rTrans(&e, &v, op) == &e, "Translate ret edge");
            c.expectMem(&d, &e, sizeof(Mat), "Translate edge");
        }
    }
    for (int i = 0; i < 1500; ++i) {
        Mat base = randMat(c);
        V3 v = randV3(c);
        int32_t op = c.irand(0, 2);
        Mat a = base, b = base;
        oScale(&a, &v, op); rScale(&b, &v, op);
        c.expectMem(&a, &b, sizeof(Mat), "Scale random");
        Mat d = base, e = base;
        oTrans(&d, &v, op); rTrans(&e, &v, op);
        c.expectMem(&d, &e, sizeof(Mat), "Translate random");
    }
    // Transform: REPLACE only (pre/post go through engine multFn).
    for (int i = 0; i < 500; ++i) {
        Mat src = randMat(c), base = randMat(c);
        Mat a = base, b = base;
        c.expectEq(oXform(&a, &src, 0) == &a, rXform(&b, &src, 0) == &b, "Transform ret");
        c.expectMem(&a, &b, sizeof(Mat), "Transform replace random");
        Mat s1 = src, s2 = src; // self-replace
        oXform(&s1, &s1, 0); rXform(&s2, &s2, 0);
        c.expectMem(&s1, &s2, sizeof(Mat), "Transform self replace");
    }
    // RotateOneMinusCosineSine: REPLACE only; pads are uninitialised
    // stack bytes in the copied rotation, so compare defined fields.
    const V3 axes[] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}, {0, 0, 0}, {-1, -2, -3}};
    const float pairs[][2] = {{0, 0}, {2, 0}, {1, 1}, {1, -1}, {0.5f, 0.8660254f}};
    for (const V3& ax : axes)
        for (const auto& p : pairs) {
            Mat a = identityMat(0xFFFFFFFFu), b = a;
            c.expectEq(oRot(&a, &ax, p[0], p[1], 0) == &a,
                       rRot(&b, &ax, p[0], p[1], 0) == &b, "RotateOMCS ret edge");
            expectMatDefined(c, a, b, "RotateOMCS edge");
        }
    for (int i = 0; i < 1000; ++i) {
        V3 ax = randV3(c, 2.f);
        float omc = c.frand(-2.f, 2.f), sine = c.frand(-1.f, 1.f);
        Mat a = randMat(c), b = a;
        oRot(&a, &ax, omc, sine, 0); rRot(&b, &ax, omc, sine, 0);
        expectMatDefined(c, a, b, "RotateOMCS random");
    }
}

namespace {
using BBoxInitFn = BBox* (*)(BBox*, const V3*);
using BBoxCalcFn = BBox* (*)(BBox*, const V3*, int32_t);
using BBoxContainsFn = int32_t (*)(const BBox*, const V3*);
using CalcSphereFn = const Morph* (*)(const Morph*, Sphere*);
} // namespace

DT_TEST(rwcore, bbox_sphere,
        "_Z16RwBBoxInitializeP6RwBBoxPK5RwV3d",
        "_Z14RwBBoxAddPointP6RwBBoxPK5RwV3d",
        "_Z15RwBBoxCalculateP6RwBBoxPK5RwV3di",
        "_Z19RwBBoxContainsPointPK6RwBBoxPK5RwV3d") {
    // RpMorphTargetCalcBoundingSphere exercised degenerate-only: not
    // claimed for verified (general radius path untested).
    BBoxInitFn oInit, rInit, oAdd, rAdd;
    BBoxCalcFn oCalc, rCalc;
    BBoxContainsFn oContains, rContains;
    CalcSphereFn oSphere, rSphere;
    if (!c.pair("_Z16RwBBoxInitializeP6RwBBoxPK5RwV3d", oInit, rInit)) return;
    if (!c.pair("_Z14RwBBoxAddPointP6RwBBoxPK5RwV3d", oAdd, rAdd)) return;
    if (!c.pair("_Z15RwBBoxCalculateP6RwBBoxPK5RwV3di", oCalc, rCalc)) return;
    if (!c.pair("_Z19RwBBoxContainsPointPK6RwBBoxPK5RwV3d", oContains, rContains)) return;
    if (!c.pair("_Z31RpMorphTargetCalcBoundingSpherePK13RpMorphTargetP8RwSphere", oSphere, rSphere)) return;

    // Initialize + AddPoint sequence, incl. NaN/inf/-0 points (the
    // original's NaN asymmetry is part of what is compared).
    const V3 seq[] = {{1, 2, 3}, {-4, 5, 0}, {kNaN, 0, 9}, {kInf, -kInf, kNegZero},
                      {0, 0, 0}, {-1e30f, 1e30f, 1e-30f}};
    {
        BBox a, b;
        std::memset(&a, 0xA5, sizeof a); std::memset(&b, 0xA5, sizeof b);
        c.expectEq(oInit(&a, &seq[0]) == &a, rInit(&b, &seq[0]) == &b, "BBoxInit ret");
        c.expectMem(&a, &b, sizeof(BBox), "BBoxInit edge");
        for (int i = 1; i < 6; ++i) {
            c.expectEq(oAdd(&a, &seq[i]) == &a, rAdd(&b, &seq[i]) == &b, "BBoxAdd ret");
            c.expectMem(&a, &b, sizeof(BBox), "BBoxAdd edge");
        }
    }
    for (int i = 0; i < 500; ++i) {
        V3 pts[8];
        for (auto& p : pts) p = randV3(c, 100.f);
        BBox a, b;
        oInit(&a, &pts[0]); rInit(&b, &pts[0]);
        for (int j = 1; j < 8; ++j) { oAdd(&a, &pts[j]); rAdd(&b, &pts[j]); }
        c.expectMem(&a, &b, sizeof(BBox), "BBox init/add random");
        BBox d, e;
        std::memset(&d, 0x5A, sizeof d); std::memset(&e, 0x5A, sizeof e);
        int32_t n = c.irand(1, 8);
        c.expectEq(oCalc(&d, pts, n) == &d, rCalc(&e, pts, n) == &e, "BBoxCalc ret");
        c.expectMem(&d, &e, sizeof(BBox), "BBoxCalc random");
    }
    // Calculate edges: single point, identical points, NaN inside.
    const V3 calcEdges[][4] = {
        {{3, -2, 1}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}},
        {{7, 7, 7}, {7, 7, 7}, {7, 7, 7}, {7, 7, 7}},
        {{0, 0, 0}, {kNaN, 5, -5}, {2, 2, 2}, {-3, 9, 1}},
        {{kNegZero, kNegZero, kNegZero}, {0, 0, 0}, {1, -1, 1}, {0, 0, 0}},
    };
    const int32_t calcN[] = {1, 4, 4, 4};
    for (int i = 0; i < 4; ++i) {
        BBox a, b;
        oCalc(&a, calcEdges[i], calcN[i]); rCalc(&b, calcEdges[i], calcN[i]);
        c.expectMem(&a, &b, sizeof(BBox), "BBoxCalc edge");
    }
    // ContainsPoint: boundary, outside, inverted box, NaN point/box.
    const BBox boxes[] = {
        {{10, 10, 10}, {-10, -10, -10}},
        {{-10, -10, -10}, {10, 10, 10}},       // inverted
        {{kNaN, 1, 1}, {-1, -1, -1}},
        {{1, 1, 1}, {kNaN, -1, -1}},
        {{0, 0, 0}, {0, 0, 0}},
    };
    const V3 probe[] = {{0, 0, 0}, {10, 10, 10}, {-10, 0, 0}, {10.5f, 0, 0},
                        {kNaN, 0, 0}, {kInf, 0, 0}, {kNegZero, kNegZero, kNegZero}};
    for (const BBox& box : boxes)
        for (const V3& p : probe)
            c.expectEq(oContains(&box, &p), rContains(&box, &p), "BBoxContains edge");
    for (int i = 0; i < 1000; ++i) {
        BBox box{randV3(c), randV3(c)};
        V3 p = randV3(c);
        c.expectEq(oContains(&box, &p), rContains(&box, &p), "BBoxContains random");
    }
    // Bounding sphere, degenerate only: identical verts keep
    // maxDistSq == 0 so _rwSqrt (engine sqrt table) is never called.
    const V3 centres[] = {{0, 0, 0}, {3, -4, 5}, {kNegZero, kNegZero, kNegZero},
                          {1e30f, -1e30f, 1e-30f}};
    for (const V3& ctr : centres) {
        for (int32_t n : {1, 2, 8}) {
            V3 verts[8];
            for (auto& v : verts) v = ctr;
            Geom geom{};
            geom.numVertices = n;
            Morph morph{};
            morph.parentGeom = &geom;
            morph.verts = verts;
            Sphere a, b;
            std::memset(&a, 0xA5, sizeof a); std::memset(&b, 0xA5, sizeof b);
            c.expectEq(oSphere(&morph, &a) == &morph, rSphere(&morph, &b) == &morph,
                       "CalcBoundingSphere ret");
            c.expectMem(&a, &b, sizeof(Sphere), "CalcBoundingSphere degenerate");
        }
    }
    for (int i = 0; i < 300; ++i) {
        V3 ctr = randV3(c, 1000.f);
        V3 verts[6];
        for (auto& v : verts) v = ctr;
        Geom geom{};
        geom.numVertices = c.irand(1, 6);
        Morph morph{};
        morph.parentGeom = &geom;
        morph.verts = verts;
        Sphere a, b;
        oSphere(&morph, &a); rSphere(&morph, &b);
        c.expectMem(&a, &b, sizeof(Sphere), "CalcBoundingSphere random degenerate");
    }
}

namespace {
using TriSetIdxFn = void (*)(const Geom*, Tri*, uint16_t, uint16_t, uint16_t);
using TriGetIdxFn = void (*)(const Geom*, const Tri*, uint16_t*, uint16_t*, uint16_t*);
using TriGetMatFn = void* (*)(const Geom*, const Tri*);
using TriSetMatFn = Geom* (*)(Geom*, Tri*, void*);
using LockFn = Geom* (*)(Geom*, int32_t);
using AddRefFn = Geom* (*)(Geom*);
struct MatLog { void* seen[16]; int n; int stopAt; };
void* matCallback(void* material, void* data) {
    auto* log = static_cast<MatLog*>(data);
    log->seen[log->n++] = material;
    return (log->stopAt >= 0 && log->n > log->stopAt) ? nullptr : material;
}
using ForAllMatFn = Geom* (*)(Geom*, void* (*)(void*, void*), void*);
struct MeshLog { int32_t numIndices[16]; int64_t offset[16]; int n; int stopAt; };
void* meshCallback(Mesh* mesh, MeshHeader* header, void* data) {
    auto* log = static_cast<MeshLog*>(data);
    log->numIndices[log->n] = static_cast<int32_t>(mesh->numIndices);
    log->offset[log->n] = reinterpret_cast<char*>(mesh) -
                          reinterpret_cast<char*>(header);
    ++log->n;
    return (log->stopAt >= 0 && log->n > log->stopAt) ? nullptr
                                                      : static_cast<void*>(mesh);
}
using ForAllMeshFn = const Geom* (*)(const Geom*,
                                     void* (*)(Mesh*, MeshHeader*, void*), void*);
} // namespace

DT_TEST(rwcore, geometry_triangle,
        "_Z34RpGeometryTriangleSetVertexIndicesPK10RpGeometryP10RpTrianglettt",
        "_Z34RpGeometryTriangleGetVertexIndicesPK10RpGeometryPK10RpTrianglePtS5_S5_",
        "_Z29RpGeometryTriangleGetMaterialPK10RpGeometryPK10RpTriangle",
        "_Z29RpGeometryTriangleSetMaterialP10RpGeometryP10RpTriangleP10RpMaterial",
        "_Z14RpGeometryLockP10RpGeometryi",
        "_Z17_rpGeometryAddRefP10RpGeometry",
        "_Z25RpGeometryForAllMaterialsP10RpGeometryPFP10RpMaterialS2_PvES3_",
        "_Z22RpGeometryForAllMeshesPK10RpGeometryPFP6RpMeshS3_P12RpMeshHeaderPvES6_") {
    TriSetIdxFn oSetIdx, rSetIdx;
    TriGetIdxFn oGetIdx, rGetIdx;
    TriGetMatFn oGetMat, rGetMat;
    TriSetMatFn oSetMat, rSetMat;
    LockFn oLock, rLock;
    AddRefFn oAddRef, rAddRef;
    ForAllMatFn oForMat, rForMat;
    ForAllMeshFn oForMesh, rForMesh;
    if (!c.pair("_Z34RpGeometryTriangleSetVertexIndicesPK10RpGeometryP10RpTrianglettt", oSetIdx, rSetIdx)) return;
    if (!c.pair("_Z34RpGeometryTriangleGetVertexIndicesPK10RpGeometryPK10RpTrianglePtS5_S5_", oGetIdx, rGetIdx)) return;
    if (!c.pair("_Z29RpGeometryTriangleGetMaterialPK10RpGeometryPK10RpTriangle", oGetMat, rGetMat)) return;
    if (!c.pair("_Z29RpGeometryTriangleSetMaterialP10RpGeometryP10RpTriangleP10RpMaterial", oSetMat, rSetMat)) return;
    if (!c.pair("_Z14RpGeometryLockP10RpGeometryi", oLock, rLock)) return;
    if (!c.pair("_Z17_rpGeometryAddRefP10RpGeometry", oAddRef, rAddRef)) return;
    if (!c.pair("_Z25RpGeometryForAllMaterialsP10RpGeometryPFP10RpMaterialS2_PvES3_", oForMat, rForMat)) return;
    if (!c.pair("_Z22RpGeometryForAllMeshesPK10RpGeometryPFP6RpMeshS3_P12RpMeshHeaderPvES6_", oForMesh, rForMesh)) return;

    // Fake materials; entry 3 duplicates entry 1 (find scans backwards,
    // so the last match must win on both sides).
    static uint8_t matBlob[4][0x28];
    void* mats[5] = {matBlob[0], matBlob[1], matBlob[2], matBlob[1], matBlob[3]};
    auto makeGeom = [&]() {
        Geom g{};
        g.materials = mats;
        g.numMaterials = 5;
        g.matListSpace = 5;
        return g;
    };

    const uint16_t idxEdges[][3] = {{0, 0, 0}, {1, 2, 3}, {65535, 0, 32768}};
    for (const auto& e : idxEdges) {
        Geom g = makeGeom();
        Tri a{{9, 9, 9}, -7}, b = a;
        oSetIdx(&g, &a, e[0], e[1], e[2]);
        rSetIdx(&g, &b, e[0], e[1], e[2]);
        c.expectMem(&a, &b, sizeof(Tri), "TriSetVertexIndices edge");
        for (int nullMask = 0; nullMask < 8; ++nullMask) {
            uint16_t oa[3] = {0xBEEF, 0xBEEF, 0xBEEF};
            uint16_t ob[3] = {0xBEEF, 0xBEEF, 0xBEEF};
            oGetIdx(&g, &a, (nullMask & 1) ? nullptr : &oa[0],
                    (nullMask & 2) ? nullptr : &oa[1],
                    (nullMask & 4) ? nullptr : &oa[2]);
            rGetIdx(&g, &b, (nullMask & 1) ? nullptr : &ob[0],
                    (nullMask & 2) ? nullptr : &ob[1],
                    (nullMask & 4) ? nullptr : &ob[2]);
            c.expectMem(oa, ob, sizeof oa, "TriGetVertexIndices nulls edge");
        }
    }
    for (int i = 0; i < 1000; ++i) {
        Geom g = makeGeom();
        Tri a{{1, 1, 1}, static_cast<int16_t>(c.irand(-5, 5))}, b = a;
        uint16_t x = static_cast<uint16_t>(c.irand(0, 65535));
        uint16_t y = static_cast<uint16_t>(c.irand(0, 65535));
        uint16_t z = static_cast<uint16_t>(c.irand(0, 65535));
        oSetIdx(&g, &a, x, y, z);
        rSetIdx(&g, &b, x, y, z);
        c.expectMem(&a, &b, sizeof(Tri), "TriSetVertexIndices random");
        uint16_t oa[3], ob[3];
        oGetIdx(&g, &a, &oa[0], &oa[1], &oa[2]);
        rGetIdx(&g, &b, &ob[0], &ob[1], &ob[2]);
        c.expectMem(oa, ob, sizeof oa, "TriGetVertexIndices random");
    }
    // GetMaterial: -1 -> nullptr, otherwise unchecked materials[idx].
    for (int16_t mi : {-1, 0, 1, 3, 4}) {
        Geom g = makeGeom();
        Tri t{{0, 0, 0}, mi};
        c.expectEq(reinterpret_cast<int64_t>(oGetMat(&g, &t)),
                   reinterpret_cast<int64_t>(rGetMat(&g, &t)), "TriGetMaterial edge");
    }
    // SetMaterial: already-listed material (find path, no allocation)
    // and nullptr. The append path reallocs via the engine: excluded.
    for (void* m : {mats[0], mats[1], mats[3], mats[4], static_cast<void*>(nullptr)}) {
        Geom ga = makeGeom(), gb = makeGeom();
        Tri a{{4, 5, 6}, 2}, b = a;
        c.expectEq(oSetMat(&ga, &a, m) == &ga, rSetMat(&gb, &b, m) == &gb,
                   "TriSetMaterial ret");
        c.expectMem(&a, &b, sizeof(Tri), "TriSetMaterial listed/null");
        c.expectMem(&ga, &gb, sizeof(Geom), "TriSetMaterial geom untouched");
    }
    // Lock with no mesh: pure lockedSinceLastInst |= (uint16)lockMode.
    for (int32_t mode : {0, 1, 2, 6, -1, 0x10000, 0x1FFFF, INT32_MIN}) {
        Geom a = makeGeom(), b = makeGeom();
        a.lockedSinceLastInst = b.lockedSinceLastInst = 0x8001;
        c.expectEq(oLock(&a, mode) == &a, rLock(&b, mode) == &b, "GeometryLock ret");
        c.expectMem(&a, &b, sizeof(Geom), "GeometryLock edge");
    }
    for (int i = 0; i < 500; ++i) {
        Geom a = makeGeom(), b = makeGeom();
        a.lockedSinceLastInst = b.lockedSinceLastInst =
            static_cast<uint16_t>(c.irand(0, 65535));
        int32_t mode = c.irand(-1000000, 1000000);
        oLock(&a, mode); rLock(&b, mode);
        c.expectMem(&a, &b, sizeof(Geom), "GeometryLock random");
    }
    // AddRef: int16 wrap included.
    for (int16_t rc : {0, 1, -1, 32767, -32768}) {
        Geom a = makeGeom(), b = makeGeom();
        a.refCount = b.refCount = rc;
        c.expectEq(oAddRef(&a) == &a, rAddRef(&b) == &b, "GeometryAddRef ret");
        c.expectMem(&a, &b, sizeof(Geom), "GeometryAddRef edge");
    }
    // ForAllMaterials: order, early stop, empty/negative counts.
    for (int32_t num : {0, -3, 1, 5})
        for (int stopAt : {-1, 0, 2}) {
            Geom a = makeGeom(), b = makeGeom();
            a.numMaterials = b.numMaterials = num;
            MatLog la{}, lb{};
            la.stopAt = lb.stopAt = stopAt;
            c.expectEq(oForMat(&a, &matCallback, &la) == &a,
                       rForMat(&b, &matCallback, &lb) == &b, "ForAllMaterials ret");
            c.expectEq(la.n, lb.n, "ForAllMaterials count");
            c.expectMem(la.seen, lb.seen, sizeof(void*) * 5, "ForAllMaterials order");
        }
    // ForAllMeshes: no mesh -> nullptr; fake header+meshes otherwise.
    {
        Geom g = makeGeom();
        c.expectEq(oForMesh(&g, &meshCallback, nullptr) == nullptr,
                   rForMesh(&g, &meshCallback, nullptr) == nullptr,
                   "ForAllMeshes null mesh");
    }
    alignas(8) static uint8_t meshBuf[0x18 + 0x20 + 4 * sizeof(Mesh)];
    for (uint32_t firstOff : {0u, 0x20u})
        for (uint16_t numMeshes : {0, 1, 4})
            for (int stopAt : {-1, 1}) {
                std::memset(meshBuf, 0, sizeof meshBuf);
                auto* header = reinterpret_cast<MeshHeader*>(meshBuf);
                header->numMeshes = numMeshes;
                header->firstMeshOffset = firstOff;
                auto* meshes = reinterpret_cast<Mesh*>(
                    meshBuf + sizeof(MeshHeader) + firstOff);
                for (int i = 0; i < 4; ++i) meshes[i].numIndices = 100 + i;
                Geom a = makeGeom(), b = makeGeom();
                a.mesh = b.mesh = meshBuf;
                MeshLog la{}, lb{};
                la.stopAt = lb.stopAt = stopAt;
                c.expectEq(oForMesh(&a, &meshCallback, &la) == &a,
                           rForMesh(&b, &meshCallback, &lb) == &b, "ForAllMeshes ret");
                c.expectEq(la.n, lb.n, "ForAllMeshes count");
                c.expectMem(la.numIndices, lb.numIndices, sizeof la.numIndices,
                            "ForAllMeshes order");
                c.expectMem(la.offset, lb.offset, sizeof la.offset,
                            "ForAllMeshes offsets");
            }
}

namespace {
using RGBACtorFn = void (*)(RGBA*, uint8_t, uint8_t, uint8_t, uint8_t);
} // namespace

DT_TEST(rwcore, rw_rgba_ctor,
        "_ZN5CRGBAC1Ehhhh",
        "_ZN5CRGBAC2Ehhhh") {
    RGBACtorFn oC1, rC1, oC2, rC2;
    if (!c.pair("_ZN5CRGBAC1Ehhhh", oC1, rC1)) return;
    if (!c.pair("_ZN5CRGBAC2Ehhhh", oC2, rC2)) return;
    const uint8_t edges[][4] = {{0, 0, 0, 0}, {255, 255, 255, 255},
                                {1, 2, 3, 4}, {255, 0, 128, 64}};
    for (const auto& e : edges) {
        RGBA a, b;
        std::memset(&a, 0xA5, sizeof a); std::memset(&b, 0xA5, sizeof b);
        oC1(&a, e[0], e[1], e[2], e[3]);
        rC1(&b, e[0], e[1], e[2], e[3]);
        c.expectMem(&a, &b, sizeof(RGBA), "CRGBA C1 edge");
        std::memset(&a, 0x5A, sizeof a); std::memset(&b, 0x5A, sizeof b);
        oC2(&a, e[0], e[1], e[2], e[3]);
        rC2(&b, e[0], e[1], e[2], e[3]);
        c.expectMem(&a, &b, sizeof(RGBA), "CRGBA C2 edge");
    }
    for (int i = 0; i < 2000; ++i) {
        uint8_t v[4];
        for (auto& x : v) x = static_cast<uint8_t>(c.irand(0, 255));
        RGBA a, b;
        oC1(&a, v[0], v[1], v[2], v[3]);
        rC1(&b, v[0], v[1], v[2], v[3]);
        c.expectMem(&a, &b, sizeof(RGBA), "CRGBA C1 random");
    }
}
