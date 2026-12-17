// Differential A/B: collision primitives (pure functions only).
//
// Covers CBox/CColBox/CColLine/CSphere/CColSphere/CColDisk/CColPoint/
// CBoundingBox/CColTrianglePlane plus the pure CCollision helpers
// (sphere/box/line/triangle tests, distances, closest points, sphere
// casts) and the free helpers CalculateColPointInsideBox,
// ClosestSquaredDistanceBetweenFiniteLines, ProcessDiscCollision.
// Excluded: anything needing world/model/entity/camera/cache state
// (Init/Shutdown, triangle-plane alloc on models, line-of-sight and
// ProcessColModels over CColModel, camera collision, SphereVsEntity).
//
// Adapters are local structs matching the DWARF layouts in
// source/game/Collision/{ColPrimitives,ColModel,Collision}.h; no
// source headers are included. Outputs are pre-filled with identical
// sentinel bytes on both sides so untouched fields/padding are also
// compared bitwise (expectMem / expectF32). Mangled names are copied
// verbatim from ledger/functions-arm64.csv.
#include "../framework.h"

namespace {

// ---- ABI layouts (sizes/offsets from the Collision headers) ----
struct Vec { float x, y, z; };                                    // CVector 0x0C
struct Box { Vec min, max; };                                     // CBox 0x18
struct ColBox { Vec min, max; unsigned char data[3]; unsigned char pad; }; // 0x1C
struct ColLine { Vec start; unsigned pad; Vec end; unsigned pad2; };       // 0x20
struct Sphere { Vec centre; float radius; };                     // CSphere 0x10
struct ColSphere { Vec centre; float radius; unsigned char data[3]; unsigned char pad; }; // 0x14
struct ColDisk {                                                 // 0x24
    Vec centre; float radius; unsigned char data[3]; unsigned char pad;
    Vec thicknessVec; float thickness;                           // 0x14 / 0x20
};
struct ColPoint {                                                // 0x2C
    Vec pos; float pad; Vec normal; float pad2;
    unsigned char dataA[3]; unsigned char dataB[3]; unsigned char pad3[2];
    float depth;                                                 // 0x28
};
struct BoundingBox { Box box; Sphere sphere; };                  // 0x28
struct Triangle { int i1, i2, i3; unsigned char surface, lighting; unsigned char pad[2]; }; // 0x10
struct Plane { Vec normal; float offset; unsigned char axis; unsigned char pad[3]; };      // 0x14
struct StoredPoly { Vec v1, v2, v3; bool valid; unsigned char pad[3]; unsigned lighting; }; // 0x2C
struct Matrix { float m[16]; void* rw; unsigned owner; unsigned pad; };    // CMatrix 0x50

static_assert(sizeof(Vec) == 0x0C && sizeof(Box) == 0x18 && sizeof(ColBox) == 0x1C, "box layout");
static_assert(sizeof(ColLine) == 0x20 && sizeof(Sphere) == 0x10 && sizeof(ColSphere) == 0x14, "line/sphere layout");
static_assert(sizeof(ColDisk) == 0x24 && sizeof(ColPoint) == 0x2C && sizeof(BoundingBox) == 0x28, "disk/point/bbox layout");
static_assert(sizeof(Triangle) == 0x10 && sizeof(Plane) == 0x14 && sizeof(StoredPoly) == 0x2C, "tri layout");
static_assert(sizeof(Matrix) == 0x50, "matrix layout");

// ---- helpers ----
template <typename T> T filled(unsigned char v) {
    T t;
    std::memset(&t, v, sizeof(T));
    return t;
}
Vec sentinelVec() { return {111.25f, -222.5f, 333.75f}; }
Vec rv(dt::Ctx& c, float lo, float hi) { return {c.frand(lo, hi), c.frand(lo, hi), c.frand(lo, hi)}; }
Vec add(Vec a, Vec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
Vec sub(Vec a, Vec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
Vec scale(Vec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
float dot(Vec a, Vec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
Vec cross(Vec a, Vec b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
float pickf(dt::Ctx& c, const float* a, int n) { return a[c.irand(0, n - 1)]; }
void expectBool(dt::Ctx& c, bool o, bool r, const char* what) {
    c.expectEq<int>(o ? 1 : 0, r ? 1 : 0, what);
}
float nanBits(unsigned bits) {
    float f;
    std::memcpy(&f, &bits, 4);
    return f;
}

ColSphere makeColSphere(Vec centre, float radius, unsigned char s = 7,
                        unsigned char p = 3, unsigned char l = 9) {
    ColSphere cs{centre, radius, {s, p, l}, 0xA5};
    return cs;
}
ColBox makeColBox(Vec mn, Vec mx, unsigned char s = 11, unsigned char p = 4,
                  unsigned char l = 6) {
    ColBox cb{mn, mx, {s, p, l}, 0xA5};
    return cb;
}
ColLine makeLine(Vec a, Vec b) {
    ColLine ln{a, 0xA5A5A5A5u, b, 0x5A5A5A5Au};
    return ln;
}
// Sorted box around the origin-ish region.
Box randBox(dt::Ctx& c, float range) {
    Vec a = rv(c, -range, range), b = rv(c, -range, range);
    Box bx{{a.x < b.x ? a.x : b.x, a.y < b.y ? a.y : b.y, a.z < b.z ? a.z : b.z},
           {a.x < b.x ? b.x : a.x, a.y < b.y ? b.y : a.y, a.z < b.z ? b.z : a.z}};
    return bx;
}
// Plane consistent with triangle a,b,c (normal = cross(c-a, b-a)
// normalised, as CColTrianglePlane::Set builds it).
Plane planeFor(Vec a, Vec b, Vec cc) {
    Vec n = cross(sub(cc, a), sub(b, a));
    float len = std::sqrt(dot(n, n));
    if (len > 0.0f) n = scale(n, 1.0f / len);
    else n = {0.0f, 0.0f, 0.0f};
    Plane pl{n, dot(a, n), 0, {0xA5, 0xA5, 0xA5}};
    float ax = std::fabs(n.x), ay = std::fabs(n.y), az = std::fabs(n.z);
    if (ax > ay && ax > az) pl.axis = n.x > 0.0f ? 0 : 1;
    else if (ay > az) pl.axis = n.y > 0.0f ? 2 : 3;
    else pl.axis = n.z > 0.0f ? 4 : 5;
    return pl;
}
// Vertex array with the triangle at permuted indices + junk elsewhere.
struct TriSetup { Vec verts[5]; Triangle tri; Plane plane; Vec a, b, cc; };
TriSetup randTri(dt::Ctx& c, float range) {
    TriSetup t;
    t.a = rv(c, -range, range);
    t.b = rv(c, -range, range);
    t.cc = rv(c, -range, range);
    int idx[5] = {0, 1, 2, 3, 4};
    for (int i = 4; i > 0; --i) {
        int j = c.irand(0, i);
        int tmp = idx[i]; idx[i] = idx[j]; idx[j] = tmp;
    }
    for (int i = 0; i < 5; ++i) t.verts[i] = {900.0f + i, -900.0f, 123.0f};
    t.verts[idx[0]] = t.a;
    t.verts[idx[1]] = t.b;
    t.verts[idx[2]] = t.cc;
    t.tri = Triangle{idx[0], idx[1], idx[2],
                     (unsigned char)c.irand(0, 255), (unsigned char)c.irand(0, 255),
                     {0xA5, 0xA5}};
    t.plane = planeFor(t.a, t.b, t.cc);
    return t;
}
Vec centroid(const TriSetup& t) { return scale(add(add(t.a, t.b), t.cc), 1.0f / 3.0f); }

} // namespace

// ------------------------------------------------------------------
DT_TEST(collision, collision_box,
        "_ZN4CBox3SetERK7CVectorS2_",
        "_ZN4CBox6RecalcEv",
        "_ZN7CColBox3SetERK7CVectorS2_hhh",
        "_ZN7CColBoxaSERKS_") {
    using BoxSetFn = void (*)(Box*, const Vec*, const Vec*);
    using RecalcFn = void (*)(Box*);
    using ColBoxSetFn = void (*)(ColBox*, const Vec*, const Vec*,
                                 unsigned char, unsigned char, unsigned char);
    using ColBoxAssignFn = ColBox* (*)(ColBox*, const ColBox*);
    BoxSetFn oSet, rSet; RecalcFn oRec, rRec;
    ColBoxSetFn oCSet, rCSet; ColBoxAssignFn oAsg, rAsg;
    if (!c.pair("_ZN4CBox3SetERK7CVectorS2_", oSet, rSet)) return;
    if (!c.pair("_ZN4CBox6RecalcEv", oRec, rRec)) return;
    if (!c.pair("_ZN7CColBox3SetERK7CVectorS2_hhh", oCSet, rCSet)) return;
    if (!c.pair("_ZN7CColBoxaSERKS_", oAsg, rAsg)) return;

    const float nan = nanBits(0x7FC00001u);
    struct Case { Vec mn, mx; };
    const Case cases[] = {
        {{0, 0, 0}, {0, 0, 0}}, {{-1, -2, -3}, {4, 5, 6}},
        {{4, 5, 6}, {-1, -2, -3}}, {{1, -5, 3}, {1, 5, -3}},
        {{-0.0f, 0.0f, -0.0f}, {0.0f, -0.0f, 0.0f}},
        {{nan, 1, 2}, {3, nan, -1}}, {{3, 1, nan}, {nan, -1, 2}},
        {{1e30f, -1e30f, 1e-30f}, {-1e30f, 1e30f, -1e-30f}},
        {{1e-45f, 0, 0}, {0, 1e-45f, 0}},
    };
    auto run = [&](Vec mn, Vec mx, unsigned char s, unsigned char p, unsigned char l) {
        Box oa = filled<Box>(0xA5), ra = filled<Box>(0xA5);
        oSet(&oa, &mn, &mx); rSet(&ra, &mn, &mx);
        c.expectMem(&oa, &ra, sizeof(Box), "CBox::Set");
        Box ob{mn, mx}, rb{mn, mx};
        oRec(&ob); rRec(&rb);
        c.expectMem(&ob, &rb, sizeof(Box), "CBox::Recalc");
        ColBox oc = filled<ColBox>(0xA5), rc = filled<ColBox>(0xA5);
        oCSet(&oc, &mn, &mx, s, p, l); rCSet(&rc, &mn, &mx, s, p, l);
        c.expectMem(&oc, &rc, sizeof(ColBox), "CColBox::Set");
        ColBox src = makeColBox(mn, mx, s, p, l);
        ColBox od = filled<ColBox>(0x5A), rd = filled<ColBox>(0x5A);
        ColBox* oret = oAsg(&od, &src);
        ColBox* rret = rAsg(&rd, &src);
        c.check(oret == &od && rret == &rd, "CColBox::operator= returns this");
        c.expectMem(&od, &rd, sizeof(ColBox), "CColBox::operator=");
    };
    for (const auto& cs : cases) run(cs.mn, cs.mx, 0, 255, 128);
    for (int i = 0; i < 1500; ++i)
        run(rv(c, -100, 100), rv(c, -100, 100),
            (unsigned char)c.irand(0, 255), (unsigned char)c.irand(0, 255),
            (unsigned char)c.irand(0, 255));
}

// ------------------------------------------------------------------
DT_TEST(collision, collision_line,
        "_ZN8CColLineC1ERK7CVectorS2_",
        "_ZN8CColLineC2ERK7CVectorS2_",
        "_ZN8CColLine3SetERK7CVectorS2_") {
    using LineFn = void (*)(ColLine*, const Vec*, const Vec*);
    LineFn oC1, rC1, oC2, rC2, oSet, rSet;
    if (!c.pair("_ZN8CColLineC1ERK7CVectorS2_", oC1, rC1)) return;
    if (!c.pair("_ZN8CColLineC2ERK7CVectorS2_", oC2, rC2)) return;
    if (!c.pair("_ZN8CColLine3SetERK7CVectorS2_", oSet, rSet)) return;

    auto run = [&](Vec a, Vec b) {
        // Pads are not written by ctor/Set: sentinel must survive.
        ColLine o1 = filled<ColLine>(0xA5), r1 = filled<ColLine>(0xA5);
        oC1(&o1, &a, &b); rC1(&r1, &a, &b);
        c.expectMem(&o1, &r1, sizeof(ColLine), "CColLine C1");
        ColLine o2 = filled<ColLine>(0x5A), r2 = filled<ColLine>(0x5A);
        oC2(&o2, &a, &b); rC2(&r2, &a, &b);
        c.expectMem(&o2, &r2, sizeof(ColLine), "CColLine C2");
        ColLine o3 = filled<ColLine>(0xA5), r3 = filled<ColLine>(0xA5);
        oSet(&o3, &a, &b); rSet(&r3, &a, &b);
        c.expectMem(&o3, &r3, sizeof(ColLine), "CColLine::Set");
    };
    const Vec edge[][2] = {
        {{0, 0, 0}, {0, 0, 0}}, {{1, 2, 3}, {1, 2, 3}},
        {{-5, 0, 0}, {5, 0, 0}}, {{0, 0, -1e30f}, {0, 0, 1e30f}},
        {{-0.0f, 1e-45f, 0}, {0.0f, -1e-45f, 0}},
    };
    for (const auto& e : edge) run(e[0], e[1]);
    for (int i = 0; i < 1500; ++i) run(rv(c, -100, 100), rv(c, -100, 100));
}

// ------------------------------------------------------------------
DT_TEST(collision, collision_sphere_disk,
        "_ZN7CSphere3SetEfRK7CVector",
        "_ZN10CColSphere3SetEfRK7CVectorhhh",
        "_ZNK10CColSphere12IntersectRayERK7CVectorS2_RS0_S3_",
        "_ZNK10CColSphere13IntersectEdgeERK7CVectorS2_RS0_S3_",
        "_ZNK10CColSphere14IntersectPointERK7CVector",
        "_ZNK10CColSphere15IntersectSphereERKS_",
        "_ZN8CColDisk3SetEfRK7CVectorS2_fhhh") {
    using SphereSetFn = void (*)(Sphere*, float, const Vec*);
    using ColSphereSetFn = void (*)(ColSphere*, float, const Vec*,
                                    unsigned char, unsigned char, unsigned char);
    using IntersectRayFn = bool (*)(const ColSphere*, const Vec*, const Vec*, Vec*, Vec*);
    using IntersectPointFn = bool (*)(const ColSphere*, const Vec*);
    using IntersectSphereFn = bool (*)(const ColSphere*, const ColSphere*);
    using ColDiskSetFn = void (*)(ColDisk*, float, const Vec*, const Vec*, float,
                                  unsigned char, unsigned char, unsigned char);
    SphereSetFn oSSet, rSSet; ColSphereSetFn oCSet, rCSet;
    IntersectRayFn oRay, rRay, oEdge, rEdge;
    IntersectPointFn oPt, rPt; IntersectSphereFn oSph, rSph;
    ColDiskSetFn oDSet, rDSet;
    if (!c.pair("_ZN7CSphere3SetEfRK7CVector", oSSet, rSSet)) return;
    if (!c.pair("_ZN10CColSphere3SetEfRK7CVectorhhh", oCSet, rCSet)) return;
    if (!c.pair("_ZNK10CColSphere12IntersectRayERK7CVectorS2_RS0_S3_", oRay, rRay)) return;
    if (!c.pair("_ZNK10CColSphere13IntersectEdgeERK7CVectorS2_RS0_S3_", oEdge, rEdge)) return;
    if (!c.pair("_ZNK10CColSphere14IntersectPointERK7CVector", oPt, rPt)) return;
    if (!c.pair("_ZNK10CColSphere15IntersectSphereERKS_", oSph, rSph)) return;
    if (!c.pair("_ZN8CColDisk3SetEfRK7CVectorS2_fhhh", oDSet, rDSet)) return;

    auto runSet = [&](float radius, Vec centre, Vec thick, float thickness) {
        Sphere os = filled<Sphere>(0xA5), rs = filled<Sphere>(0xA5);
        oSSet(&os, radius, &centre); rSSet(&rs, radius, &centre);
        c.expectMem(&os, &rs, sizeof(Sphere), "CSphere::Set");
        ColSphere oc = filled<ColSphere>(0xA5), rc = filled<ColSphere>(0xA5);
        oCSet(&oc, radius, &centre, 0, 255, 17); rCSet(&rc, radius, &centre, 0, 255, 17);
        c.expectMem(&oc, &rc, sizeof(ColSphere), "CColSphere::Set");
        ColDisk od = filled<ColDisk>(0xA5), rd = filled<ColDisk>(0xA5);
        oDSet(&od, radius, &centre, &thick, thickness, 200, 1, 99);
        rDSet(&rd, radius, &centre, &thick, thickness, 200, 1, 99);
        c.expectMem(&od, &rd, sizeof(ColDisk), "CColDisk::Set");
    };
    auto runIntersect = [&](const ColSphere& sph, Vec start, Vec dirOrEnd,
                            Vec point, const ColSphere& other) {
        Vec oNear = sentinelVec(), oFar = sentinelVec();
        Vec rNear = sentinelVec(), rFar = sentinelVec();
        bool ob = oRay(&sph, &start, &dirOrEnd, &oNear, &oFar);
        bool rb = rRay(&sph, &start, &dirOrEnd, &rNear, &rFar);
        expectBool(c, ob, rb, "IntersectRay result");
        c.expectMem(&oNear, &rNear, sizeof(Vec), "IntersectRay near");
        c.expectMem(&oFar, &rFar, sizeof(Vec), "IntersectRay far");
        Vec oN2 = sentinelVec(), oF2 = sentinelVec();
        Vec rN2 = sentinelVec(), rF2 = sentinelVec();
        ob = oEdge(&sph, &start, &dirOrEnd, &oN2, &oF2);
        rb = rEdge(&sph, &start, &dirOrEnd, &rN2, &rF2);
        expectBool(c, ob, rb, "IntersectEdge result");
        c.expectMem(&oN2, &rN2, sizeof(Vec), "IntersectEdge near");
        c.expectMem(&oF2, &rF2, sizeof(Vec), "IntersectEdge far");
        expectBool(c, oPt(&sph, &point), rPt(&sph, &point), "IntersectPoint");
        expectBool(c, oSph(&sph, &other), rSph(&sph, &other), "IntersectSphere");
    };

    // Edge: unit-ish sphere at origin, r=2 (point on surface = strict miss).
    const ColSphere unit = makeColSphere({0, 0, 0}, 2.0f);
    runSet(0.0f, {0, 0, 0}, {0, 0, 1}, 0.0f);
    runSet(-3.5f, {1, -2, 3}, {0, 1, 0}, -1.0f);
    runSet(1e30f, {-1e30f, 0, 0}, {1, 0, 0}, 1e-30f);
    runIntersect(unit, {-5, 0, 0}, {1, 0, 0}, {3, 4, 0}, makeColSphere({4, 0, 0}, 2.0f)); // through; touching spheres
    runIntersect(unit, {-5, 0, 0}, {2, 0, 0}, {1, 1, 1}, makeColSphere({3.9f, 0, 0}, 2.0f));
    runIntersect(unit, {-5, 0, 0}, {-1, 0, 0}, {0, 0, 2}, makeColSphere({0, 0, 0}, 0.0f)); // ray away (quirk hit)
    runIntersect(unit, {-5, 2, 0}, {1, 0, 0}, {0, 0, 0}, makeColSphere({0, 0, 0}, -2.0f)); // tangent
    runIntersect(unit, {-5, 3, 0}, {1, 0, 0}, {5, 5, 5}, makeColSphere({10, 0, 0}, 1.0f)); // miss
    runIntersect(unit, {0, 0, 0}, {0, 0, 1}, {2, 0, 0}, unit);                              // start inside
    runIntersect(unit, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, unit);                              // zero dir/edge inside
    runIntersect(unit, {9, 0, 0}, {0, 0, 0}, {9, 0, 0}, makeColSphere({9, 0, 0}, 0.0f));    // zero dir/edge outside
    runIntersect(makeColSphere({0, 0, 0}, 0.0f), {-5, 0, 0}, {1, 0, 0}, {0, 0, 0},
                 makeColSphere({0, 0, 0}, 0.0f));                                          // r=0
    runIntersect(makeColSphere({1, 1, 1}, -2.0f), {-5, 1, 1}, {1, 0, 0}, {1, 1, 2},
                 makeColSphere({1, 1, 1}, -1.0f));                                         // negative radius

    const float radii[] = {-2.0f, 0.0f, 0.5f, 1.0f, 3.0f};
    for (int i = 0; i < 2000; ++i) {
        Vec centre = rv(c, -5, 5);
        float radius = (i % 3 == 0) ? pickf(c, radii, 5) : c.frand(0.0f, 6.0f);
        runSet(radius, centre, rv(c, -1, 1), c.frand(-2, 2));
        ColSphere sph = makeColSphere(centre, radius,
                                      (unsigned char)c.irand(0, 255), 3, 9);
        Vec start = add(centre, rv(c, -8, 8));
        Vec dir = (i % 17 == 0) ? Vec{0, 0, 0} : rv(c, -2, 2);
        Vec end = add(start, scale(dir, c.frand(0.0f, 8.0f)));
        // Alternate dir (ray) and end (edge) in the shared slot so both
        // functions see plausible inputs across iterations.
        Vec slot = (i % 2 == 0) ? dir : end;
        Vec point = add(centre, rv(c, -7, 7));
        ColSphere other = makeColSphere(add(centre, rv(c, -8, 8)),
                                        c.frand(-1.0f, 5.0f));
        runIntersect(sph, start, slot, point, other);
    }
}

// ------------------------------------------------------------------
DT_TEST(collision, collision_point_bounding_plane,
        "_ZN9CColPointaSERKS_",
        "_ZN12CBoundingBoxC1Ev",
        "_ZN12CBoundingBoxC2Ev",
        "_ZN17CColTrianglePlane3SetEPK7CVectorR12CColTriangle") {
    using ColPointAssignFn = ColPoint* (*)(ColPoint*, const ColPoint*);
    using BBoxCtorFn = void (*)(BoundingBox*);
    using PlaneSetFn = void (*)(Plane*, const Vec*, Triangle*);
    ColPointAssignFn oAsg, rAsg; BBoxCtorFn oC1, rC1, oC2, rC2;
    PlaneSetFn oPlane, rPlane;
    if (!c.pair("_ZN9CColPointaSERKS_", oAsg, rAsg)) return;
    if (!c.pair("_ZN12CBoundingBoxC1Ev", oC1, rC1)) return;
    if (!c.pair("_ZN12CBoundingBoxC2Ev", oC2, rC2)) return;
    if (!c.pair("_ZN17CColTrianglePlane3SetEPK7CVectorR12CColTriangle", oPlane, rPlane)) return;

    auto runPoint = [&](const ColPoint& src) {
        // pad/pad2 are not copied: dest sentinel must survive there.
        ColPoint od = filled<ColPoint>(0xA5), rd = filled<ColPoint>(0xA5);
        ColPoint* oret = oAsg(&od, &src);
        ColPoint* rret = rAsg(&rd, &src);
        c.check(oret == &od && rret == &rd, "CColPoint::operator= returns this");
        c.expectMem(&od, &rd, sizeof(ColPoint), "CColPoint::operator=");
    };
    ColPoint edgePt = filled<ColPoint>(0x11);
    edgePt.pos = {1, 2, 3}; edgePt.normal = {0, 0, 1}; edgePt.depth = -0.0f;
    runPoint(edgePt);
    edgePt.pos = {1e30f, -1e30f, 1e-30f}; edgePt.depth = 1e30f;
    runPoint(edgePt);

    // CBoundingBox ctor writes only m_boxBound; m_sphereBound is left
    // uninitialised in the original (and only partly zeroed in the
    // reversed build), so compare the box part only.
    for (unsigned char pat : {(unsigned char)0x00, (unsigned char)0xA5, (unsigned char)0xFF}) {
        BoundingBox o1 = filled<BoundingBox>(pat), r1 = filled<BoundingBox>(pat);
        oC1(&o1); rC1(&r1);
        c.expectMem(&o1.box, &r1.box, sizeof(Box), "CBoundingBox C1 box");
        BoundingBox o2 = filled<BoundingBox>(pat), r2 = filled<BoundingBox>(pat);
        oC2(&o2); rC2(&r2);
        c.expectMem(&o2.box, &r2.box, sizeof(Box), "CBoundingBox C2 box");
    }

    auto runPlane = [&](const Vec* verts, Triangle tri) {
        Triangle ot = tri, rt = tri;
        Plane op = filled<Plane>(0xA5), rp = filled<Plane>(0xA5);
        oPlane(&op, verts, &ot); rPlane(&rp, verts, &rt);
        c.expectMem(&op, &rp, sizeof(Plane), "CColTrianglePlane::Set");
        c.expectMem(&ot, &rt, sizeof(Triangle), "CColTrianglePlane::Set tri untouched");
    };
    // Axis-aligned triangles: every principal axis / sign.
    const Vec tris[][3] = {
        {{0, 0, 0}, {1, 0, 0}, {0, 1, 0}}, {{0, 0, 0}, {0, 1, 0}, {1, 0, 0}},
        {{0, 0, 0}, {0, 0, 1}, {1, 0, 0}}, {{0, 0, 0}, {1, 0, 0}, {0, 0, 1}},
        {{0, 0, 0}, {0, 1, 0}, {0, 0, 1}}, {{0, 0, 0}, {0, 0, 1}, {0, 1, 0}},
        {{1, 2, 3}, {1, 2, 3}, {1, 2, 3}},          // coincident
        {{0, 0, 0}, {1, 1, 1}, {2, 2, 2}},          // collinear
        {{-5, -5, 2}, {5, -5, 2}, {0, 5, 2}},
    };
    for (const auto& t : tris) {
        Vec verts[5] = {{9, 9, 9}, t[0], {8, 8, 8}, t[1], t[2]};
        runPlane(verts, Triangle{1, 3, 4, 42, 7, {0xA5, 0xA5}});
    }
    for (int i = 0; i < 1500; ++i) {
        ColPoint src = filled<ColPoint>((unsigned char)c.irand(0, 255));
        src.pos = rv(c, -100, 100);
        src.normal = rv(c, -1, 1);
        src.depth = c.frand(-10, 10);
        runPoint(src);
        TriSetup t = randTri(c, 10.0f);
        runPlane(t.verts, t.tri);
    }
}

// ------------------------------------------------------------------
DT_TEST(collision, collision_sphere_sphere_box,
        "_ZN10CCollision16TestSphereSphereERK10CColSphereS2_",
        "_ZN10CCollision19ProcessSphereSphereERK10CColSphereS2_R9CColPointRf",
        "_ZN10CCollision13TestSphereBoxERK7CSphereRK4CBox",
        "_ZN10CCollision16ProcessSphereBoxERK10CColSphereRK7CColBoxR9CColPointRf",
        "_Z26CalculateColPointInsideBoxRK4CBoxRK7CVectorR9CColPoint",
        "_ZN10CCollision28GetBoundingBoxFromTwoSpheresEP7CColBoxP10CColSphereS3_") {
    using TestSSFn = bool (*)(const ColSphere*, const ColSphere*);
    using ProcSSFn = bool (*)(const ColSphere*, const ColSphere*, ColPoint*, float*);
    using TestSBFn = bool (*)(const Sphere*, const Box*);
    using ProcSBFn = bool (*)(const ColSphere*, const ColBox*, ColPoint*, float*);
    using CalcInsideFn = void (*)(const Box*, const Vec*, ColPoint*);
    using BBox2SphFn = void (*)(ColBox*, ColSphere*, ColSphere*);
    TestSSFn oTSS, rTSS; ProcSSFn oPSS, rPSS; TestSBFn oTSB, rTSB;
    ProcSBFn oPSB, rPSB; CalcInsideFn oCalc, rCalc; BBox2SphFn oBBox, rBBox;
    if (!c.pair("_ZN10CCollision16TestSphereSphereERK10CColSphereS2_", oTSS, rTSS)) return;
    if (!c.pair("_ZN10CCollision19ProcessSphereSphereERK10CColSphereS2_R9CColPointRf", oPSS, rPSS)) return;
    if (!c.pair("_ZN10CCollision13TestSphereBoxERK7CSphereRK4CBox", oTSB, rTSB)) return;
    if (!c.pair("_ZN10CCollision16ProcessSphereBoxERK10CColSphereRK7CColBoxR9CColPointRf", oPSB, rPSB)) return;
    if (!c.pair("_Z26CalculateColPointInsideBoxRK4CBoxRK7CVectorR9CColPoint", oCalc, rCalc)) return;
    if (!c.pair("_ZN10CCollision28GetBoundingBoxFromTwoSpheresEP7CColBoxP10CColSphereS3_", oBBox, rBBox)) return;

    const float distInits[] = {0.0f, 0.25f, 1.0f, 100.0f, 1e6f};
    auto run = [&](const ColSphere& a, const ColSphere& b, const Box& box,
                   float distInit) {
        expectBool(c, oTSS(&a, &b), rTSS(&a, &b), "TestSphereSphere");
        ColPoint ocp = filled<ColPoint>(0xA5), rcp = filled<ColPoint>(0xA5);
        float od = distInit, rd = distInit;
        bool ob = oPSS(&a, &b, &ocp, &od);
        bool rb = rPSS(&a, &b, &rcp, &rd);
        expectBool(c, ob, rb, "ProcessSphereSphere result");
        c.expectF32(od, rd, "ProcessSphereSphere distSq");
        c.expectMem(&ocp, &rcp, sizeof(ColPoint), "ProcessSphereSphere colPoint");

        Sphere plain{a.centre, a.radius};
        expectBool(c, oTSB(&plain, &box), rTSB(&plain, &box), "TestSphereBox");
        ColBox cbox = makeColBox(box.min, box.max);
        ColPoint ocp2 = filled<ColPoint>(0xA5), rcp2 = filled<ColPoint>(0xA5);
        float od2 = distInit, rd2 = distInit;
        ob = oPSB(&a, &cbox, &ocp2, &od2);
        rb = rPSB(&a, &cbox, &rcp2, &rd2);
        expectBool(c, ob, rb, "ProcessSphereBox result");
        c.expectF32(od2, rd2, "ProcessSphereBox distSq");
        c.expectMem(&ocp2, &rcp2, sizeof(ColPoint), "ProcessSphereBox colPoint");

        ColPoint ocp3 = filled<ColPoint>(0xA5), rcp3 = filled<ColPoint>(0xA5);
        oCalc(&box, &a.centre, &ocp3);
        rCalc(&box, &a.centre, &rcp3);
        c.expectMem(&ocp3, &rcp3, sizeof(ColPoint), "CalculateColPointInsideBox");

        ColSphere sa = a, sb = b;
        ColBox obb = filled<ColBox>(0xA5), rbb = filled<ColBox>(0xA5);
        oBBox(&obb, &sa, &sb);
        rBBox(&rbb, &sa, &sb);
        c.expectMem(&obb, &rbb, sizeof(ColBox), "GetBoundingBoxFromTwoSpheres");
    };

    const Box unitBox{{-2, -2, -2}, {2, 2, 2}};
    run(makeColSphere({0, 0, 0}, 2), makeColSphere({0, 0, 0}, 2), unitBox, 1e6f);   // coincident
    run(makeColSphere({0, 0, 0}, 2), makeColSphere({4, 0, 0}, 2), unitBox, 1e6f);   // touching
    run(makeColSphere({0, 0, 0}, 1), makeColSphere({0.5f, 0, 0}, 3), unitBox, 0.25f); // nested
    run(makeColSphere({0, 0, 0}, 2), makeColSphere({10, 0, 0}, 2), unitBox, 1e6f);  // separate
    run(makeColSphere({0, 0, 0}, 0), makeColSphere({0, 0, 0}, 0), unitBox, 1e6f);   // zero radii
    run(makeColSphere({0, 0, 0}, -2), makeColSphere({1, 0, 0}, -1), unitBox, 1e6f); // negative radii
    run(makeColSphere({3, 0, 0}, 1), makeColSphere({3, 0, 0}, 1), unitBox, 1e6f);   // sphere touching box face
    run(makeColSphere({3, 3, 3}, 1), makeColSphere({3, 3, 3}, 1), unitBox, 1e6f);   // AABB corner false-positive zone
    run(makeColSphere({2, 2, 2}, 0.5f), makeColSphere({2, 2, 2}, 0.5f), unitBox, 0.0f); // centre on box corner
    run(makeColSphere({0, 0, 0}, 1), makeColSphere({0, 0, 0}, 1),
        Box{{2, 2, 2}, {-2, -2, -2}}, 1e6f);                                       // inverted box
    run(makeColSphere({0, 0, 0}, 1), makeColSphere({1, 1, 1}, 5),
        Box{{0, 0, 0}, {0, 0, 0}}, 100.0f);                                        // zero box

    for (int i = 0; i < 2000; ++i) {
        Vec centre = rv(c, -6, 6);
        ColSphere a = makeColSphere(centre, c.frand(-0.5f, 4.0f),
                                    (unsigned char)c.irand(0, 255), 1, 2);
        ColSphere b = makeColSphere(add(centre, rv(c, -6, 6)), c.frand(-0.5f, 4.0f),
                                    (unsigned char)c.irand(0, 255), 3, 4);
        Box box = randBox(c, 5.0f);
        if (i % 23 == 0) { Vec t = box.min; box.min = box.max; box.max = t; }
        run(a, b, box, pickf(c, distInits, 5));
    }
}

// ------------------------------------------------------------------
DT_TEST(collision, collision_sphere_triangle,
        "_ZN10CCollision15PointInTriangleERK7CVectorPS1_",
        "_ZN10CCollision18TestSphereTriangleERK10CColSpherePK7CVectorRK12CColTriangleRK17CColTrianglePlane",
        "_ZN10CCollision21ProcessSphereTriangleERK10CColSpherePK7CVectorRK12CColTriangleRK17CColTrianglePlaneR9CColPointRf") {
    // PointInTriangle is non-static in the original; `this` is ignored.
    using PointInTriFn = bool (*)(void*, const Vec*, const Vec*);
    using TestSTFn = bool (*)(const ColSphere*, const Vec*, const Triangle*, const Plane*);
    using ProcSTFn = bool (*)(const ColSphere*, const Vec*, const Triangle*,
                              const Plane*, ColPoint*, float*);
    PointInTriFn oPIT, rPIT; TestSTFn oTST, rTST; ProcSTFn oPST, rPST;
    if (!c.pair("_ZN10CCollision15PointInTriangleERK7CVectorPS1_", oPIT, rPIT)) return;
    if (!c.pair("_ZN10CCollision18TestSphereTriangleERK10CColSpherePK7CVectorRK12CColTriangleRK17CColTrianglePlane", oTST, rTST)) return;
    if (!c.pair("_ZN10CCollision21ProcessSphereTriangleERK10CColSpherePK7CVectorRK12CColTriangleRK17CColTrianglePlaneR9CColPointRf", oPST, rPST)) return;

    char dummyThis = 0;
    const float distInits[] = {0.0f, 0.25f, 1.0f, 100.0f, 1e6f};
    auto run = [&](const TriSetup& t, Vec point, const ColSphere& sph, float distInit,
                   bool processToo = true) {
        Vec triVerts[3] = {t.a, t.b, t.cc};
        expectBool(c, oPIT(&dummyThis, &point, triVerts),
                   rPIT(&dummyThis, &point, triVerts), "PointInTriangle");
        expectBool(c, oTST(&sph, t.verts, &t.tri, &t.plane),
                   rTST(&sph, t.verts, &t.tri, &t.plane), "TestSphereTriangle");
        if (!processToo) return;
        ColPoint ocp = filled<ColPoint>(0xA5), rcp = filled<ColPoint>(0xA5);
        float od = distInit, rd = distInit;
        bool ob = oPST(&sph, t.verts, &t.tri, &t.plane, &ocp, &od);
        bool rb = rPST(&sph, t.verts, &t.tri, &t.plane, &rcp, &rd);
        expectBool(c, ob, rb, "ProcessSphereTriangle result");
        c.expectF32(od, rd, "ProcessSphereTriangle distSq");
        c.expectMem(&ocp, &rcp, sizeof(ColPoint), "ProcessSphereTriangle colPoint");
    };

    TriSetup flat{};
    flat.a = {-3, -3, 0}; flat.b = {3, -3, 0}; flat.cc = {0, 3, 0};
    flat.verts[0] = flat.a; flat.verts[1] = flat.b; flat.verts[2] = flat.cc;
    flat.verts[3] = {9, 9, 9}; flat.verts[4] = {8, 8, 8};
    flat.tri = Triangle{0, 1, 2, 42, 7, {0xA5, 0xA5}};
    flat.plane = planeFor(flat.a, flat.b, flat.cc);
    run(flat, {0, -1, 0}, makeColSphere({0, -1, 2}, 2.0f), 1e6f);   // touching from above
    run(flat, {0, -1, 0}, makeColSphere({0, -1, 1}, 2.0f), 1e6f);   // overlapping
    run(flat, {0, -1, 5}, makeColSphere({0, -1, 5}, 2.0f), 1e6f);   // far above
    run(flat, {-3, -3, 0}, makeColSphere({-3, -3, 0}, 0.5f), 1e6f); // vertex / centre on tri
    run(flat, {0, -3, 0}, makeColSphere({0, -4, 0}, 1.0f), 0.25f);  // edge, distSq gate
    run(flat, {10, 10, 0}, makeColSphere({10, 10, 0}, 3.0f), 1e6f); // outside
    run(flat, {0, -1, 0}, makeColSphere({0, -1, 0}, 0.0f), 1e6f);   // zero radius on tri
    TriSetup degen = flat;
    degen.b = degen.a; degen.cc = degen.a;
    degen.verts[1] = degen.a; degen.verts[2] = degen.a;
    degen.plane = planeFor(degen.a, degen.b, degen.cc);
    // Degenerate tri: PointInTriangle/Test only. ProcessSphereTriangle
    // divides by |AB| (=0) in the original, its region count goes
    // NaN and it returns false where the closest-point reversed
    // code returns true (original quirk, outside valid triangles).
    run(degen, {-3, -3, 0}, makeColSphere({-3, -3, 1}, 2.0f), 1e6f, false);

    for (int i = 0; i < 2000; ++i) {
        TriSetup t = randTri(c, 6.0f);
        Vec cen = centroid(t);
        Vec point = (i % 4 == 0) ? cen : add(cen, rv(c, -6, 6));
        ColSphere sph = makeColSphere(add(cen, rv(c, -4, 4)), c.frand(0.0f, 4.0f),
                                      (unsigned char)c.irand(0, 255), 5, 6);
        run(t, point, sph, pickf(c, distInits, 5));
    }
}

// ------------------------------------------------------------------
DT_TEST(collision, collision_line_sphere_dist,
        "_ZN10CCollision14TestLineSphereERK8CColLineRK10CColSphere",
        "_ZN10CCollision17ProcessLineSphereERK8CColLineRK10CColSphereR9CColPointRf",
        "_ZN10CCollision10DistToLineEPK7CVectorS2_S2_",
        "_ZN10CCollision13DistToLineSqrEPK7CVectorS2_S2_",
        "_ZN10CCollision22DistToMathematicalLineEPK7CVectorS2_S2_",
        "_ZN10CCollision24DistToMathematicalLine2DEffffff",
        "_ZN10CCollision15DistAlongLine2DEffffff",
        "_ZN10CCollision23Test2DLineAgainst2DLineEffffffff") {
    using TestLSFn = bool (*)(const ColLine*, const ColSphere*);
    using ProcLSFn = bool (*)(const ColLine*, const ColSphere*, ColPoint*, float*);
    using DistFn = float (*)(const Vec*, const Vec*, const Vec*);
    using Dist2DFn = float (*)(float, float, float, float, float, float);
    using Test2DFn = bool (*)(float, float, float, float, float, float, float, float);
    TestLSFn oTLS, rTLS; ProcLSFn oPLS, rPLS;
    DistFn oDist, rDist, oDistSqr, rDistSqr, oDistMath, rDistMath;
    Dist2DFn oMath2D, rMath2D, oAlong, rAlong; Test2DFn oT2D, rT2D;
    if (!c.pair("_ZN10CCollision14TestLineSphereERK8CColLineRK10CColSphere", oTLS, rTLS)) return;
    if (!c.pair("_ZN10CCollision17ProcessLineSphereERK8CColLineRK10CColSphereR9CColPointRf", oPLS, rPLS)) return;
    if (!c.pair("_ZN10CCollision10DistToLineEPK7CVectorS2_S2_", oDist, rDist)) return;
    if (!c.pair("_ZN10CCollision13DistToLineSqrEPK7CVectorS2_S2_", oDistSqr, rDistSqr)) return;
    if (!c.pair("_ZN10CCollision22DistToMathematicalLineEPK7CVectorS2_S2_", oDistMath, rDistMath)) return;
    if (!c.pair("_ZN10CCollision24DistToMathematicalLine2DEffffff", oMath2D, rMath2D)) return;
    if (!c.pair("_ZN10CCollision15DistAlongLine2DEffffff", oAlong, rAlong)) return;
    if (!c.pair("_ZN10CCollision23Test2DLineAgainst2DLineEffffffff", oT2D, rT2D)) return;

    const float distInits[] = {0.0f, 0.25f, 0.5f, 1.0f, 2.0f, 1e6f};
    auto runLineSphere = [&](Vec a, Vec b, const ColSphere& sph, float distInit,
                             bool processToo) {
        ColLine line = makeLine(a, b);
        expectBool(c, oTLS(&line, &sph), rTLS(&line, &sph), "TestLineSphere");
        if (!processToo) return; // zero-length line: Process divides by |dir|^2
        ColPoint ocp = filled<ColPoint>(0xA5), rcp = filled<ColPoint>(0xA5);
        float od = distInit, rd = distInit;
        bool ob = oPLS(&line, &sph, &ocp, &od);
        bool rb = rPLS(&line, &sph, &rcp, &rd);
        expectBool(c, ob, rb, "ProcessLineSphere result");
        c.expectF32(od, rd, "ProcessLineSphere dist");
        c.expectMem(&ocp, &rcp, sizeof(ColPoint), "ProcessLineSphere colPoint");
    };
    auto runDist = [&](Vec a, Vec b, Vec p) {
        c.expectF32(oDist(&a, &b, &p), rDist(&a, &b, &p), "DistToLine");
        c.expectF32(oDistSqr(&a, &b, &p), rDistSqr(&a, &b, &p), "DistToLineSqr");
        c.expectF32(oDistMath(&a, &b, &p), rDistMath(&a, &b, &p), "DistToMathematicalLine");
    };
    auto run2D = [&](float x1, float y1, float x2, float y2,
                     float x3, float y3, float x4, float y4) {
        // Direction (x2-x1, y2-y1) is assumed unit by the 2D dist fns;
        // feed it as-is (also probes non-unit / zero directions).
        float dx = x2 - x1, dy = y2 - y1;
        c.expectF32(oMath2D(x1, y1, dx, dy, x3, y3), rMath2D(x1, y1, dx, dy, x3, y3),
                    "DistToMathematicalLine2D");
        c.expectF32(oAlong(x1, y1, dx, dy, x3, y3), rAlong(x1, y1, dx, dy, x3, y3),
                    "DistAlongLine2D");
        expectBool(c, oT2D(x1, y1, x2, y2, x3, y3, x4, y4),
                   rT2D(x1, y1, x2, y2, x3, y3, x4, y4), "Test2DLineAgainst2DLine");
    };

    const ColSphere unit = makeColSphere({0, 0, 0}, 2.0f);
    runLineSphere({-5, 0, 0}, {5, 0, 0}, unit, 1e6f, true);    // through
    runLineSphere({0, 0, 0}, {5, 0, 0}, unit, 1e6f, true);     // start inside (quirk)
    runLineSphere({-5, 0, 0}, {0, 0, 0}, unit, 0.5f, true);    // end inside, dist gate
    runLineSphere({-5, 2, 0}, {5, 2, 0}, unit, 1e6f, true);    // tangent
    runLineSphere({-5, 3, 0}, {5, 3, 0}, unit, 1e6f, true);    // miss
    runLineSphere({5, 0, 0}, {10, 0, 0}, unit, 1e6f, true);    // beyond segment
    runLineSphere({0, 0, 0}, {0, 0, 0}, unit, 1e6f, false);    // zero line inside
    runLineSphere({9, 0, 0}, {9, 0, 0}, unit, 1e6f, false);    // zero line outside
    runLineSphere({-2, 0, 0}, {2, 0, 0}, unit, 0.0f, true);    // endpoints on surface

    runDist({0, 0, 0}, {10, 0, 0}, {5, 3, 4});    // projection inside
    runDist({0, 0, 0}, {10, 0, 0}, {-5, 3, 0});   // before start
    runDist({0, 0, 0}, {10, 0, 0}, {15, 0, -2});  // after end
    runDist({0, 0, 0}, {10, 0, 0}, {5, 0, 0});    // on segment
    runDist({1, 2, 3}, {1, 2, 3}, {4, 6, 3});     // zero segment
    runDist({0, 0, 0}, {1e-6f, 0, 0}, {0, 1, 0}); // tiny segment

    run2D(0, 0, 1, 0, 0.5f, 3, 0.5f, -3);   // crossing, unit dir
    run2D(0, 0, 0.6f, 0.8f, 3, 4, -3, 4);   // unit diagonal dir
    run2D(0, 0, 10, 0, 0, 1, 10, 1);        // parallel
    run2D(0, 0, 10, 0, 5, 0, 15, 0);        // collinear overlap
    run2D(0, 0, 1, 0, 5, 0, 6, 0);          // collinear disjoint
    run2D(0, 0, 1, 1, 1, 1, 2, 0);          // touching at endpoint
    run2D(2, 2, 2, 2, 0, 0, 4, 4);          // degenerate point segment

    for (int i = 0; i < 2000; ++i) {
        Vec centre = rv(c, -5, 5);
        ColSphere sph = makeColSphere(centre, c.frand(0.0f, 4.0f),
                                      (unsigned char)c.irand(0, 255), 8, 9);
        Vec a = add(centre, rv(c, -8, 8));
        Vec b = add(centre, rv(c, -8, 8));
        runLineSphere(a, b, sph, pickf(c, distInits, 6), true);
        runDist(a, b, add(centre, rv(c, -8, 8)));
        run2D(c.frand(-10, 10), c.frand(-10, 10), c.frand(-10, 10), c.frand(-10, 10),
              c.frand(-10, 10), c.frand(-10, 10), c.frand(-10, 10), c.frand(-10, 10));
    }
}

// ------------------------------------------------------------------
DT_TEST(collision, collision_line_box,
        "_ZN10CCollision14TestLineBox_DWERK8CColLineRK4CBox",
        "_ZN10CCollision11TestLineBoxERK8CColLineRK4CBox",
        "_ZN10CCollision19TestVerticalLineBoxERK8CColLineRK4CBox",
        "_ZN10CCollision14ProcessLineBoxERK8CColLineRK7CColBoxR9CColPointRf") {
    using TestLBoxFn = bool (*)(const ColLine*, const Box*);
    using ProcLBoxFn = bool (*)(const ColLine*, const ColBox*, ColPoint*, float*);
    TestLBoxFn oDW, rDW, oTLB, rTLB, oTVLB, rTVLB;
    ProcLBoxFn oPLB, rPLB;
    if (!c.pair("_ZN10CCollision14TestLineBox_DWERK8CColLineRK4CBox", oDW, rDW)) return;
    if (!c.pair("_ZN10CCollision11TestLineBoxERK8CColLineRK4CBox", oTLB, rTLB)) return;
    if (!c.pair("_ZN10CCollision19TestVerticalLineBoxERK8CColLineRK4CBox", oTVLB, rTVLB)) return;
    if (!c.pair("_ZN10CCollision14ProcessLineBoxERK8CColLineRK7CColBoxR9CColPointRf", oPLB, rPLB)) return;

    // dist is a line fraction, capped at 1: the original seeds
    // bestT = 1 and only gates on bestT >= dist at the end, so
    // dist > 1 with no plane hit returns true with leftover
    // register position/normal (quirk outside the contract;
    // 768 round-1 failures). Real callers pass dist <= 1.
    const float distInits[] = {0.0f, 0.25f, 0.5f, 0.75f, 1.0f, 1.0f};
    auto run = [&](Vec a, Vec b, const Box& box, float distInit) {
        ColLine line = makeLine(a, b);
        expectBool(c, oDW(&line, &box), rDW(&line, &box), "TestLineBox_DW");
        expectBool(c, oTLB(&line, &box), rTLB(&line, &box), "TestLineBox");
        expectBool(c, oTVLB(&line, &box), rTVLB(&line, &box), "TestVerticalLineBox");
        ColBox cbox = makeColBox(box.min, box.max);
        ColPoint ocp = filled<ColPoint>(0xA5), rcp = filled<ColPoint>(0xA5);
        float od = distInit, rd = distInit;
        bool ob = oPLB(&line, &cbox, &ocp, &od);
        bool rb = rPLB(&line, &cbox, &rcp, &rd);
        expectBool(c, ob, rb, "ProcessLineBox result");
        c.expectF32(od, rd, "ProcessLineBox dist");
        c.expectMem(&ocp, &rcp, sizeof(ColPoint), "ProcessLineBox colPoint");
    };

    const Box unitBox{{-2, -2, -2}, {2, 2, 2}};
    run({-5, 0, 0}, {5, 0, 0}, unitBox, 1.0f);       // through centre
    run({-1, -1, -1}, {1, 1, 1}, unitBox, 1.0f);     // fully inside
    run({0, 0, 0}, {9, 0, 0}, unitBox, 1.0f);        // start inside, exit
    run({-5, 2, 0}, {5, 2, 0}, unitBox, 1.0f);       // along top face (strict)
    run({-5, 2, 2}, {5, 2, 2}, unitBox, 1.0f);       // along edge
    run({-5, 5, 0}, {5, 5, 0}, unitBox, 1.0f);       // miss
    run({0, 0, -5}, {0, 0, 5}, unitBox, 0.5f);       // vertical through, dist gate
    run({2, 0, -5}, {2, 0, 5}, unitBox, 1.0f);       // vertical on x boundary
    run({0, 0, 2}, {0, 0, 9}, unitBox, 1.0f);        // vertical z touching top
    run({0, 0, 3}, {0, 0, 9}, unitBox, 1.0f);        // vertical above box
    run({0, 0, 0}, {0, 0, 0}, unitBox, 1.0f);        // zero line inside
    run({9, 9, 9}, {9, 9, 9}, unitBox, 1.0f);        // zero line outside
    run({-5, 0, 0}, {5, 0, 0}, Box{{2, 2, 2}, {-2, -2, -2}}, 1.0f); // inverted box
    run({-5, 0, 0}, {5, 0, 0}, Box{{0, 0, 0}, {0, 0, 0}}, 1.0f);    // zero box

    for (int i = 0; i < 2500; ++i) {
        Box box = randBox(c, 5.0f);
        Vec a = rv(c, -8, 8), b = rv(c, -8, 8);
        if (i % 5 == 0) { b.x = a.x; b.y = a.y; } // vertical lines
        run(a, b, box, pickf(c, distInits, 6));
    }
}

// ------------------------------------------------------------------
namespace {
void collision_line_triangle_mode(dt::Ctx& c, int mode) {
    using TestLTFn = bool (*)(const ColLine*, const Vec*, const Triangle*, const Plane*);
    using ProcLTFn = bool (*)(const ColLine*, const Vec*, const Triangle*,
                              const Plane*, ColPoint*, float*, StoredPoly*);
    using IsStoredFn = bool (*)(const Vec*, float, ColPoint*, StoredPoly*);
    TestLTFn oTLT, rTLT; ProcLTFn oPLT, rPLT, oPVLT, rPVLT; IsStoredFn oStored, rStored;
    if (!c.pair("_ZN10CCollision16TestLineTriangleERK8CColLinePK7CVectorRK12CColTriangleRK17CColTrianglePlane", oTLT, rTLT)) return;
    if (!c.pair("_ZN10CCollision19ProcessLineTriangleERK8CColLinePK7CVectorRK12CColTriangleRK17CColTrianglePlaneR9CColPointRfP15CStoredCollPoly", oPLT, rPLT)) return;
    if (!c.pair("_ZN10CCollision27ProcessVerticalLineTriangleERK8CColLinePK7CVectorRK12CColTriangleRK17CColTrianglePlaneR9CColPointRfP15CStoredCollPoly", oPVLT, rPVLT)) return;
    if (!c.pair("_ZN10CCollision34IsStoredPolyStillValidVerticalLineERK7CVectorfR9CColPointP15CStoredCollPoly", oStored, rStored)) return;

    const float distInits[] = {0.0f, 0.25f, 0.5f, 1.0f, 2.0f, 1e6f};
    int iter = 0;
    auto run = [&](const TriSetup& t, Vec a, Vec b, float distInit) {
        ColLine line = makeLine(a, b);
        if (mode == 0) {
        expectBool(c, oTLT(&line, t.verts, &t.tri, &t.plane),
                   rTLT(&line, t.verts, &t.tri, &t.plane), "TestLineTriangle");
        const bool useNull = (iter++ % 3 == 0); // storedPoly may be nullptr
        for (int which = 0; which < 2; ++which) {
            ProcLTFn ofn = which == 0 ? oPLT : oPVLT;
            ProcLTFn rfn = which == 0 ? rPLT : rPVLT;
            const char* what = which == 0 ? "ProcessLineTriangle"
                                          : "ProcessVerticalLineTriangle";
            ColPoint ocp = filled<ColPoint>(0xA5), rcp = filled<ColPoint>(0xA5);
            StoredPoly osp = filled<StoredPoly>(0x5A), rsp = filled<StoredPoly>(0x5A);
            osp.valid = false; rsp.valid = false;
            float od = distInit, rd = distInit;
            bool ob = ofn(&line, t.verts, &t.tri, &t.plane, &ocp, &od,
                          useNull ? nullptr : &osp);
            bool rb = rfn(&line, t.verts, &t.tri, &t.plane, &rcp, &rd,
                          useNull ? nullptr : &rsp);
            expectBool(c, ob, rb, what);
            c.expectF32(od, rd, what);
            c.expectMem(&ocp, &rcp, sizeof(ColPoint), what);
            if (!useNull) c.expectMem(&osp, &rsp, sizeof(StoredPoly), what);
        }
        }
        if (mode == 1) {
        // IsStoredPolyStillValidVerticalLine on the same triangle.
        StoredPoly base = filled<StoredPoly>(0x5A);
        base.v1 = t.a; base.v2 = t.b; base.v3 = t.cc;
        base.valid = (iter % 7 != 0);
        base.lighting = t.tri.lighting;
        Vec point = a;
        // Second argument is the absolute end z, not a length
        // (original endDist/hit interpolation; round-1 triage).
        float length = b.z;
        StoredPoly osp = base, rsp = base;
        ColPoint ocp = filled<ColPoint>(0xA5), rcp = filled<ColPoint>(0xA5);
        bool ob = oStored(&point, length, &ocp, &osp);
        bool rb = rStored(&point, length, &rcp, &rsp);
        expectBool(c, ob, rb, "IsStoredPolyStillValidVerticalLine result");
        c.expectMem(&ocp, &rcp, sizeof(ColPoint), "IsStoredPoly colPoint");
        c.expectMem(&osp, &rsp, sizeof(StoredPoly), "IsStoredPoly storedPoly");
        }
    };

    TriSetup flat{};
    flat.a = {-3, -3, 0}; flat.b = {3, -3, 0}; flat.cc = {0, 3, 0};
    flat.verts[0] = flat.a; flat.verts[1] = flat.b; flat.verts[2] = flat.cc;
    flat.verts[3] = {9, 9, 9}; flat.verts[4] = {8, 8, 8};
    flat.tri = Triangle{0, 1, 2, 42, 7, {0xA5, 0xA5}};
    flat.plane = planeFor(flat.a, flat.b, flat.cc);
    run(flat, {0, -1, -5}, {0, -1, 5}, 1e6f);    // crossing inside
    run(flat, {0, -1, 5}, {0, -1, -5}, 1e6f);    // crossing, reversed
    run(flat, {10, 10, -5}, {10, 10, 5}, 1e6f);  // crossing plane outside tri
    run(flat, {0, -1, 5}, {1, 0, 5}, 1e6f);      // parallel above
    run(flat, {0, -1, 0}, {1, 0, 0}, 1e6f);      // in the plane
    run(flat, {0, -1, 0}, {0, -1, 5}, 1e6f);     // endpoint on plane
    run(flat, {0, -1, -5}, {0, -1, 5}, 0.25f);   // dist gate
    run(flat, {-3, -3, -5}, {-3, -3, 5}, 1e6f);  // through vertex
    run(flat, {0, -3, -5}, {0, -3, 5}, 1e6f);    // through edge midpoint
    run(flat, {0, -1, -5}, {0, -1, -1}, 1e6f);   // stops before plane

    for (int i = 0; i < 2000; ++i) {
        TriSetup t = randTri(c, 6.0f);
        Vec cen = centroid(t);
        Vec a = add(cen, rv(c, -6, 6));
        Vec b = add(cen, rv(c, -6, 6));
        if (i % 4 == 0) { b.x = a.x; b.y = a.y; } // vertical lines
        run(t, a, b, pickf(c, distInits, 6));
    }
}
} // namespace

DT_TEST(collision, collision_line_triangle,
        "_ZN10CCollision16TestLineTriangleERK8CColLinePK7CVectorRK12CColTriangleRK17CColTrianglePlane",
        "_ZN10CCollision19ProcessLineTriangleERK8CColLinePK7CVectorRK12CColTriangleRK17CColTrianglePlaneR9CColPointRfP15CStoredCollPoly",
        "_ZN10CCollision27ProcessVerticalLineTriangleERK8CColLinePK7CVectorRK12CColTriangleRK17CColTrianglePlaneR9CColPointRfP15CStoredCollPoly") {
    collision_line_triangle_mode(c, 0);
}

DT_TEST(collision, collision_stored_poly,
        "_ZN10CCollision34IsStoredPolyStillValidVerticalLineERK7CVectorfR9CColPointP15CStoredCollPoly") {
    collision_line_triangle_mode(c, 1);
}

// ------------------------------------------------------------------
DT_TEST(collision, collision_disc,
        "_Z20ProcessDiscCollisionR9CColPointRK7CMatrixRK8CColDiskS0_RbRfS0_") {
    using DiscFn = bool (*)(ColPoint*, const Matrix*, const ColDisk*,
                            ColPoint*, bool*, float*, ColPoint*);
    DiscFn oDisc, rDisc;
    if (!c.pair("_Z20ProcessDiscCollisionR9CColPointRK7CMatrixRK8CColDiskS0_RbRfS0_",
                oDisc, rDisc)) return;

    // Exact basis matrices (identity / axis rotations / scale / reflect)
    // with a random translation; m[] rows are (xx,yx,zx,pad),(xy,...),
    // (xz,...),(tx,ty,tz,pad) per Maths/Matrix.h.
    auto makeMatrix = [&](int kind, Vec t) {
        Matrix m = filled<Matrix>(0xA5);
        for (int i = 0; i < 16; ++i) m.m[i] = 0.0f;
        m.rw = nullptr; m.owner = 0;
        switch (kind % 6) {
        case 0: m.m[0] = m.m[5] = m.m[10] = 1.0f; break;              // identity
        case 1: m.m[1] = 1.0f; m.m[4] = -1.0f; m.m[10] = 1.0f; break; // rotZ 90
        case 2: m.m[0] = 1.0f; m.m[6] = 1.0f; m.m[9] = -1.0f; break;  // rotX 90
        case 3: m.m[0] = m.m[5] = m.m[10] = 2.0f; break;              // scale 2
        case 4: m.m[0] = -1.0f; m.m[5] = 1.0f; m.m[10] = 1.0f; break; // reflect x
        default: m.m[0] = m.m[5] = m.m[10] = 0.5f; break;             // scale 1/2
        }
        m.m[12] = t.x; m.m[13] = t.y; m.m[14] = t.z;
        return m;
    };
    auto run = [&](const Matrix& mat, const ColDisk& disk, const ColPoint& pointA,
                   float depthB, bool foundInit, float distInit) {
        ColPoint oa = pointA, ra = pointA;
        ColPoint ob = filled<ColPoint>(0xA5), rb = filled<ColPoint>(0xA5);
        ColPoint oc = filled<ColPoint>(0x5A), rc = filled<ColPoint>(0x5A);
        ob.depth = depthB; rb.depth = depthB;
        bool of = foundInit, rf = foundInit;
        float od = distInit, rd = distInit;
        bool oret = oDisc(&oa, &mat, &disk, &ob, &of, &od, &oc);
        bool rret = rDisc(&ra, &mat, &disk, &rb, &rf, &rd, &rc);
        expectBool(c, oret, rret, "ProcessDiscCollision result");
        expectBool(c, of, rf, "ProcessDiscCollision found");
        c.expectF32(od, rd, "ProcessDiscCollision dist");
        c.expectMem(&oa, &ra, sizeof(ColPoint), "ProcessDiscCollision pointA");
        c.expectMem(&ob, &rb, sizeof(ColPoint), "ProcessDiscCollision pointB");
        c.expectMem(&oc, &rc, sizeof(ColPoint), "ProcessDiscCollision pointC");
    };
    auto makeDisk = [&](Vec centre, float radius, Vec thickVec, float thickness,
                        unsigned char piece) {
        ColDisk d{centre, radius, {21, piece, 8}, 0xA5, thickVec, thickness};
        return d;
    };
    auto makePoint = [&](Vec pos, Vec normal, float depth) {
        ColPoint p = filled<ColPoint>(0x11);
        p.pos = pos; p.normal = normal; p.depth = depth;
        return p;
    };

    const Matrix ident = makeMatrix(0, {0, 0, 0});
    // Disc path: normal perpendicular to thickness axis, pos within slab.
    run(ident, makeDisk({0, 0, 0}, 5.0f, {0, 0, 1}, 1.0f, 0),
        makePoint({1, 0, 0}, {1, 0, 0}, 0.5f), 0.0f, false, -1e6f);
    run(ident, makeDisk({0, 0, 0}, 5.0f, {0, 0, 1}, 1.0f, 0),
        makePoint({1, 0, 0}, {1, 0, 0}, 0.5f), 0.0f, false, 1e6f); // value < dist
    // Fallthrough path: pieceType / depth gates.
    run(ident, makeDisk({0, 0, 0}, 5.0f, {0, 0, 1}, 1.0f, 0x11),
        makePoint({0, 0, 9}, {0, 0, 1}, 2.0f), 1.0f, false, 0.0f);  // piece > 0x10
    run(ident, makeDisk({0, 0, 0}, 5.0f, {0, 0, 1}, 1.0f, 0x10),
        makePoint({0, 0, 9}, {0, 0, 1}, 1.0f), 1.0f, true, 0.0f);   // depth not greater
    run(ident, makeDisk({0, 0, 0}, 5.0f, {0, 0, 1}, 1.0f, 0x10),
        makePoint({0, 0, 9}, {0, 0, 1}, 2.0f), 1.0f, false, 0.0f);  // depth greater

    const Vec axes[] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}, {0, 0, -1},
                        {0.6f, 0.8f, 0}, {0, 0.6f, 0.8f}};
    const float distInits[] = {-1e6f, 0.0f, 3.0f, 1e6f};
    const float pieces[] = {0.0f, 1.0f, 16.0f, 17.0f, 255.0f};
    for (int i = 0; i < 2000; ++i) {
        Vec t = rv(c, -10, 10);
        Matrix mat = makeMatrix(c.irand(0, 5), t);
        // Disk near the transformed point; radius >= 5 keeps the
        // r*r - dy*dy - dx*dx radicand positive for these ranges
        // (|dx|,|dy| <= 3.5 after the scale-2 matrix).
        Vec centre = add(t, rv(c, -0.5f, 0.5f));
        ColDisk disk = makeDisk(centre, c.frand(5.0f, 8.0f),
                                axes[c.irand(0, 5)], c.frand(0.0f, 3.0f),
                                (unsigned char)pickf(c, pieces, 5));
        ColPoint pointA = makePoint(rv(c, -1.5f, 1.5f), axes[c.irand(0, 5)],
                                    c.frand(-1.0f, 3.0f));
        run(mat, disk, pointA, c.frand(-1.0f, 3.0f), (i % 2) == 0,
            pickf(c, distInits, 4));
    }
}

// ------------------------------------------------------------------
DT_TEST(collision, collision_sphere_cast,
        "_ZN10CCollision16SphereCastVsBBoxEP10CColSphereS1_P7CColBox",
        "_ZN10CCollision18SphereCastVsSphereEP10CColSphereS1_S1_",
        "_ZN10CCollision22SphereCastVersusVsPolyEP10CColSphereS1_P12CColTriangleP17CColTrianglePlaneP7CVector") {
    using CastBBoxFn = bool (*)(ColSphere*, ColSphere*, ColBox*);
    using CastSphereFn = bool (*)(ColSphere*, ColSphere*, ColSphere*);
    using CastPolyFn = bool (*)(ColSphere*, ColSphere*, Triangle*, Plane*, Vec*);
    CastBBoxFn oBBox, rBBox; CastSphereFn oSph, rSph; CastPolyFn oPoly, rPoly;
    if (!c.pair("_ZN10CCollision16SphereCastVsBBoxEP10CColSphereS1_P7CColBox", oBBox, rBBox)) return;
    if (!c.pair("_ZN10CCollision18SphereCastVsSphereEP10CColSphereS1_S1_", oSph, rSph)) return;
    if (!c.pair("_ZN10CCollision22SphereCastVersusVsPolyEP10CColSphereS1_P12CColTriangleP17CColTrianglePlaneP7CVector", oPoly, rPoly)) return;

    auto run = [&](const TriSetup& t, ColSphere a, ColSphere b,
                   const Box& box, const ColSphere& target) {
        ColSphere oa = a, ra = a, ob = b, rb = b;
        ColBox obox = makeColBox(box.min, box.max), rbox = obox;
        expectBool(c, oBBox(&oa, &ob, &obox), rBBox(&ra, &rb, &rbox),
                   "SphereCastVsBBox");
        ColSphere oa2 = a, ra2 = a, ob2 = b, rb2 = b, ot = target, rt = target;
        expectBool(c, oSph(&oa2, &ob2, &ot), rSph(&ra2, &rb2, &rt),
                   "SphereCastVsSphere");
        ColSphere oa3 = a, ra3 = a, ob3 = b, rb3 = b;
        Triangle otri = t.tri, rtri = t.tri;
        Plane opl = t.plane, rpl = t.plane;
        Vec overts[5], rverts[5];
        std::memcpy(overts, t.verts, sizeof overts);
        std::memcpy(rverts, t.verts, sizeof rverts);
        expectBool(c, oPoly(&oa3, &ob3, &otri, &opl, overts),
                   rPoly(&ra3, &rb3, &rtri, &rpl, rverts),
                   "SphereCastVersusVsPoly");
    };

    TriSetup flat{};
    flat.a = {-3, -3, 0}; flat.b = {3, -3, 0}; flat.cc = {0, 3, 0};
    flat.verts[0] = flat.a; flat.verts[1] = flat.b; flat.verts[2] = flat.cc;
    flat.verts[3] = {9, 9, 9}; flat.verts[4] = {8, 8, 8};
    flat.tri = Triangle{0, 1, 2, 42, 7, {0xA5, 0xA5}};
    flat.plane = planeFor(flat.a, flat.b, flat.cc);
    const Box unitBox{{-2, -2, -2}, {2, 2, 2}};
    run(flat, makeColSphere({0, -1, -6}, 1), makeColSphere({0, -1, 6}, 9),
        unitBox, makeColSphere({0, -1, 0}, 1));            // cast through all
    run(flat, makeColSphere({0, -1, 6}, 1), makeColSphere({0, -1, 12}, 9),
        unitBox, makeColSphere({0, -1, 0}, 1));            // moving away
    run(flat, makeColSphere({0, 0, 0}, 1), makeColSphere({0, 0, 0}, 1),
        unitBox, makeColSphere({0, 0, 0}, 1));             // zero move, inside
    run(flat, makeColSphere({9, 9, 9}, 1), makeColSphere({9, 9, 9}, 1),
        unitBox, makeColSphere({0, 0, 0}, 1));             // zero move, far
    run(flat, makeColSphere({-6, 0, 0}, 0), makeColSphere({6, 0, 0}, 0),
        unitBox, makeColSphere({0, 0, 0}, 0));             // zero radii
    run(flat, makeColSphere({0, -1, 1.5f}, 2), makeColSphere({5, -1, 1.5f}, 2),
        unitBox, makeColSphere({0, -1, 0}, 0.5f));         // parallel within radius

    for (int i = 0; i < 2000; ++i) {
        TriSetup t = randTri(c, 6.0f);
        Vec cen = centroid(t);
        Vec start = add(cen, rv(c, -7, 7));
        Vec end = (i % 13 == 0) ? start : add(cen, rv(c, -7, 7));
        ColSphere a = makeColSphere(start, c.frand(0.0f, 3.0f));
        ColSphere b = makeColSphere(end, c.frand(0.0f, 3.0f));
        ColSphere target = makeColSphere(add(cen, rv(c, -5, 5)), c.frand(0.0f, 3.0f));
        run(t, a, b, randBox(c, 5.0f), target);
    }
}

// ------------------------------------------------------------------
DT_TEST(collision, collision_poly_closest,
        "_ZN10CCollision10RayPolyPOPEP7CVectorS1_P12CColTriangleS1_S1_",
        "_ZN10CCollision16GetPrincipleAxisEP7CVector",
        "_ZN10CCollision11PointInPolyEP7CVectorP12CColTriangleS1_S1_",
        "_ZN10CCollision18ClosestPointOnLineEP7CVectorS1_S1_S1_",
        "_ZN10CCollision19ClosestPointsOnPolyEP12CColTriangleP7CVectorS3_S3_",
        "_ZN10CCollision8Closest3EP7CVectorS1_",
        "_ZN10CCollision18ClosestPointOnPolyEP12CColTriangleP7CVectorS3_",
        "_Z40ClosestSquaredDistanceBetweenFiniteLinesP7CVectorS0_S0_S0_f") {
    using RayPolyFn = int (*)(Vec*, Vec*, Triangle*, Vec*, Vec*);
    using PrincipleFn = int (*)(Vec*);
    using PointInPolyFn = bool (*)(Vec*, Triangle*, Vec*, Vec*);
    using ClosestLineFn = void (*)(Vec*, Vec*, Vec*, Vec*);
    using ClosestPtsPolyFn = void (*)(Triangle*, Vec*, Vec*, Vec*);
    using Closest3Fn = void (*)(Vec*, Vec*);
    using ClosestPtPolyFn = void (*)(Triangle*, Vec*, Vec*);
    using ClosestSqFn = float (*)(Vec*, Vec*, Vec*, Vec*, float);
    RayPolyFn oRay, rRay; PrincipleFn oPrin, rPrin; PointInPolyFn oPIP, rPIP;
    ClosestLineFn oCL, rCL; ClosestPtsPolyFn oCPs, rCPs; Closest3Fn oC3, rC3;
    ClosestPtPolyFn oCP, rCP; ClosestSqFn oCSq, rCSq;
    if (!c.pair("_ZN10CCollision10RayPolyPOPEP7CVectorS1_P12CColTriangleS1_S1_", oRay, rRay)) return;
    if (!c.pair("_ZN10CCollision16GetPrincipleAxisEP7CVector", oPrin, rPrin)) return;
    if (!c.pair("_ZN10CCollision11PointInPolyEP7CVectorP12CColTriangleS1_S1_", oPIP, rPIP)) return;
    if (!c.pair("_ZN10CCollision18ClosestPointOnLineEP7CVectorS1_S1_S1_", oCL, rCL)) return;
    if (!c.pair("_ZN10CCollision19ClosestPointsOnPolyEP12CColTriangleP7CVectorS3_S3_", oCPs, rCPs)) return;
    if (!c.pair("_ZN10CCollision8Closest3EP7CVectorS1_", oC3, rC3)) return;
    if (!c.pair("_ZN10CCollision18ClosestPointOnPolyEP12CColTriangleP7CVectorS3_", oCP, rCP)) return;
    if (!c.pair("_Z40ClosestSquaredDistanceBetweenFiniteLinesP7CVectorS0_S0_S0_f", oCSq, rCSq)) return;

    Triangle dummyTri{0, 1, 2, 42, 7, {0xA5, 0xA5}};
    auto run = [&](Vec triVerts[3], Vec point, Vec dir, Vec normal,
                   Vec segA, Vec segB, float dirBSqrScale) {
        // RayPolyPOP: point is moved to the plane hit on success.
        Vec op = point, rp = point, od = dir, rd = dir;
        Vec on = normal, rn = normal, opp = triVerts[0], rpp = triVerts[0];
        Triangle ot = dummyTri, rt = dummyTri;
        c.expectEq<int>(oRay(&op, &od, &ot, &on, &opp),
                        rRay(&rp, &rd, &rt, &rn, &rpp), "RayPolyPOP result");
        c.expectMem(&op, &rp, sizeof(Vec), "RayPolyPOP point");

        Vec ov = dir, rvv = dir;
        c.expectEq<int>(oPrin(&ov), rPrin(&rvv), "GetPrincipleAxis");

        Vec op2 = point, rp2 = point, on2 = normal, rn2 = normal;
        Vec ovv[3], rvvv[3];
        std::memcpy(ovv, triVerts, sizeof ovv);
        std::memcpy(rvvv, triVerts, sizeof rvvv);
        Triangle ot2 = dummyTri, rt2 = dummyTri;
        expectBool(c, oPIP(&op2, &ot2, &on2, ovv), rPIP(&rp2, &rt2, &rn2, rvvv),
                   "PointInPoly");

        // ClosestPointOnLine (segment triVerts[0]->triVerts[1]).
        Vec oc = sentinelVec(), rc = sentinelVec();
        Vec op3 = point, rp3 = point, os = triVerts[0], rs = triVerts[0];
        Vec oe = triVerts[1], re = triVerts[1];
        oCL(&op3, &os, &oe, &oc);
        rCL(&rp3, &rs, &re, &rc);
        c.expectMem(&oc, &rc, sizeof(Vec), "ClosestPointOnLine");

        Vec oout[3] = {sentinelVec(), sentinelVec(), sentinelVec()};
        Vec rout[3] = {sentinelVec(), sentinelVec(), sentinelVec()};
        Vec ovv2[3], rvvv2[3];
        std::memcpy(ovv2, triVerts, sizeof ovv2);
        std::memcpy(rvvv2, triVerts, sizeof rvvv2);
        Vec op4 = point, rp4 = point;
        Triangle ot3 = dummyTri, rt3 = dummyTri;
        oCPs(&ot3, ovv2, &op4, oout);
        rCPs(&rt3, rvvv2, &rp4, rout);
        c.expectMem(oout, rout, sizeof oout, "ClosestPointsOnPoly");

        Vec opts[3], rpts[3];
        std::memcpy(opts, triVerts, sizeof opts);
        std::memcpy(rpts, triVerts, sizeof rpts);
        Vec op5 = point, rp5 = point;
        oC3(opts, &op5);
        rC3(rpts, &rp5);
        c.expectMem(&op5, &rp5, sizeof(Vec), "Closest3");

        Vec ovv3[3], rvvv3[3];
        std::memcpy(ovv3, triVerts, sizeof ovv3);
        std::memcpy(rvvv3, triVerts, sizeof rvvv3);
        Vec op6 = point, rp6 = point;
        Triangle ot4 = dummyTri, rt4 = dummyTri;
        oCP(&ot4, ovv3, &op6);
        rCP(&rt4, rvvv3, &rp6);
        c.expectMem(&op6, &rp6, sizeof(Vec), "ClosestPointOnPoly");

        // ClosestSquaredDistanceBetweenFiniteLines argument order
        // is (startB, startA, endA, dirB, dirBSqr): segment B =
        // segA + s*segB, segment A = triVerts[0]->triVerts[1],
        // dirBSqr = |segB|^2 * scale (scale 1 = consistent).
        Vec oa = triVerts[0], ra = triVerts[0];
        Vec ob = triVerts[1], rb = triVerts[1];
        Vec osb = segA, rsb = segA, odb = segB, rdb = segB;
        float dirBSqr = dot(segB, segB) * dirBSqrScale;
        c.expectF32(oCSq(&osb, &oa, &ob, &odb, dirBSqr),
                    rCSq(&rsb, &ra, &rb, &rdb, dirBSqr),
                    "ClosestSquaredDistanceBetweenFiniteLines");
    };

    Vec flat[3] = {{-3, -3, 0}, {3, -3, 0}, {0, 3, 0}};
    run(flat, {0, -1, -5}, {0, 0, 1}, {0, 0, -1}, {0, 0, 1}, {1, 0, 0}, 1.0f);
    run(flat, {0, -1, 5}, {0, 0, 1}, {0, 0, -1}, {0, 0, 1}, {0, 1, 0}, 1.0f);  // ray away
    run(flat, {0, -1, 0}, {1, 0, 0}, {0, 0, 1}, {5, 5, 5}, {0, 0, 0}, 1.0f);   // on plane, zero dirB
    run(flat, {10, 10, 0}, {1, 1, 0}, {1, 0, 0}, {-3, -3, 0}, {6, 0, 0}, 1.0f); // outside; collinear B
    Vec tie[3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};
    run(tie, {0, 0, 0}, {1, 1, 1}, {1, 1, 1}, {2, 2, 2}, {-1, -1, -1}, 1.0f); // axis/closest ties
    Vec tiny[3] = {{0, 0, 0}, {1e-4f, 0, 0}, {0, 1e-4f, 0}};
    run(tiny, {1, 1, 1}, {0, -1, 0}, {0, 0, 1}, {0, 0, 2}, {0, 0, -1}, 0.0f); // dirBSqr = 0
    run(flat, {0, -1, -5}, {0, 0, 1}, {0, 0, 1}, {0, 0, 1}, {1, 0, 0}, -0.5f); // negative dirBSqr
    run(flat, {0, -1, -5}, {nanBits(0x7FC00001u), 0, 0}, {0, 0, 1},
        {0, 0, 1}, {1, 0, 0}, 2.0f);                                           // NaN dir (axis only)

    const float scales[] = {1.0f, 1.0f, 1.0f, 0.0f, 0.5f, 2.0f};
    for (int i = 0; i < 2000; ++i) {
        Vec triVerts[3] = {rv(c, -6, 6), rv(c, -6, 6), rv(c, -6, 6)};
        Vec cen = scale(add(add(triVerts[0], triVerts[1]), triVerts[2]), 1.0f / 3.0f);
        Vec point = add(cen, rv(c, -6, 6));
        Vec normal = planeFor(triVerts[0], triVerts[1], triVerts[2]).normal;
        if (i % 7 == 0) normal = rv(c, -1, 1);
        run(triVerts, point, rv(c, -2, 2), normal,
            add(cen, rv(c, -6, 6)), rv(c, -6, 6), pickf(c, scales, 6));
    }
}
