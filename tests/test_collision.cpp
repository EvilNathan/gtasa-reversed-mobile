// Host tests for CCollision. No device, no game process.
// Externals not yet reversed are stubbed here; geometry, link
// cache, LOS and ProcessColModels run against the real code.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "../source/game/Collision/Collision.h"
#include "../source/game/Collision/ColModel.h"
#include "../source/game/Collision/ColStore.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)
static bool Near(float a, float b) { return std::fabs(a - b) < 1e-5f; }

// ---- stubs ----
void* CMemoryMgr::Malloc(unsigned long size) { return std::malloc(size); }
void CMemoryMgr::Free(void* ptr) { std::free(ptr); }
CColModelPool* CPools::ms_pColModelPool = nullptr;

static int g_colStoreInit = 0, g_colStoreShutdown = 0, g_loadCollision = 0;
void CColStore::Initialise() { ++g_colStoreInit; }
void CColStore::Shutdown() { ++g_colStoreShutdown; }
void CColStore::LoadCollision(CVector, bool) { ++g_loadCollision; }
void CStreaming::LoadAllRequestedModels(bool) {}

CCamera TheCamera;
bool CCamera::IsExtraEntityToIgnore(CEntity*) { return false; }
SurfaceInfos_c g_surfaceInfos;
bool SurfaceInfos_c::IsSeeThrough(uint32 surface) { return surface == 200; }
bool SurfaceInfos_c::IsShootThrough(uint32 surface) { return surface == 201; }

CSector CWorld::ms_aSectors[120 * 120];
CRepeatSector CWorld::ms_aRepeatSectors[16 * 16];
CEntity* CWorld::pIgnoreEntity = nullptr;
uint16 CWorld::ms_nCurrentScanCode = 0;
void CWorld::ClearScanCodes() {}
bool CWorld::CameraToIgnoreThisObject(CEntity*) { return false; }

CColModel& CEntity::GetColModel() {
    static CColModel model;
    return model;
}
bool CEntity::DoesNotCollideWithFlyers() { return false; }
CVector CEntity::GetBoundCentre() const { return CVector(); }
void CEntity::RegisterReference(CEntity**) {}
void CEntity::CleanUpOldReference(CEntity**) {}
bool CPed::IsPlayer() const { return false; }
CTask* CTaskManager::FindActiveTaskByType(int) const { return nullptr; }
CTask* CPedIntelligence::GetTaskHold(bool) const { return nullptr; }
CEntity* CTaskComplexEnterCar::GetCameraAvoidVehicle() { return nullptr; }
CPed* FindPlayerPed(int) { return nullptr; }
CVehicle* FindPlayerVehicle(int, bool) { return nullptr; }
CVector* FindPlayerSpeed(int) {
    static CVector speed;
    return &speed;
}
float GetNearestDistanceOfPedSphereToCameraNearClip(CPed*) { return 1.0f; }
RwMatrixTag* RwMatrixUpdate(RwMatrixTag* matrix) { return matrix; }
int32 RwMatrixDestroy(RwMatrixTag*) { return 1; }

static CMatrix Identity() {
    CMatrix m;
    m.xx = m.yy = m.zz = 1.0f;
    return m;
}
static CColSphere Sphere(float r, CVector c, uint8 surface = 0) {
    CColSphere s;
    s.Set(r, c, surface, 0, 0xFF);
    return s;
}

int main() {
    // Sphere/sphere: touching is false (strict <).
    CHECK(!CCollision::TestSphereSphere(Sphere(1, CVector(0, 0, 0)),
                                        Sphere(1, CVector(2, 0, 0))));
    CHECK(CCollision::TestSphereSphere(Sphere(1, CVector(0, 0, 0)),
                                       Sphere(1, CVector(1.5f, 0, 0))));
    {
        CColPoint point;
        float distSq = 1e24f;
        CHECK(CCollision::ProcessSphereSphere(Sphere(1, CVector(0, 0, 0)),
                                              Sphere(1, CVector(1.5f, 0, 0)),
                                              point, distSq));
        CHECK(Near(point.m_vecNormal.x, -1));
        CHECK(Near(point.m_vecPosition.x, 0.5f));
        CHECK(Near(point.m_fDepth, 0.5f));
        // Same centre: Normalise quirk normal (1,0,0).
        distSq = 1e24f;
        CHECK(CCollision::ProcessSphereSphere(Sphere(1, CVector(0, 0, 0)),
                                              Sphere(1, CVector(0, 0, 0)),
                                              point, distSq));
        CHECK(Near(point.m_vecNormal.x, 1));
    }
    // Inside box: nearest face, tie falls to later axis.
    {
        CBox box;
        box.Set(CVector(-1, -1, -1), CVector(1, 1, 1));
        CColPoint point;
        CalculateColPointInsideBox(box, CVector(0.5f, 0, 0), point);
        CHECK(Near(point.m_vecNormal.x, 1) && Near(point.m_fDepth, 0.5f));
        CalculateColPointInsideBox(box, CVector(0, 0, 0), point);
        CHECK(Near(point.m_vecNormal.z, -1));  // tie -> z, below centre
    }
    // Sphere/box outside, tangent accepted; inside ignores best.
    {
        CColBox box;
        box.Set(CVector(-1, -1, -1), CVector(1, 1, 1), 7, 0, 0xFF);
        CColPoint point;
        float distSq = 1e24f;
        CHECK(CCollision::ProcessSphereBox(Sphere(1, CVector(2, 0, 0)), box,
                                           point, distSq));
        CHECK(Near(point.m_vecPosition.x, 1) && Near(point.m_fDepth, 0));
        distSq = 0.0f;  // inside path ignores previous best
        CHECK(CCollision::ProcessSphereBox(Sphere(1, CVector(0, 0, 0)), box,
                                           point, distSq));
        CHECK(Near(distSq, 0));
    }
    // Triangle tests.
    {
        CVector verts[3] = {CVector(0, 0, 0), CVector(2, 0, 0),
                            CVector(0, 2, 0)};
        CColTriangle tri{0, 1, 2, 9, 3};
        CColTrianglePlane plane;
        // Plane normal is Cross(v3-v1, v2-v1): -z for this
        // CCW triangle, principal axis 5.
        plane.m_compressedNormal = CVector(0, 0, -1);
        plane.m_compressedNormalOffset = 0;
        plane.m_nPrincipalAxis = 5;
        CCollision collision;
        CHECK(collision.PointInTriangle(CVector(0.5f, 0.5f, 0), verts));
        CHECK(!collision.PointInTriangle(CVector(1.5f, 1.5f, 0), verts));
        CHECK(CCollision::TestSphereTriangle(Sphere(1, CVector(0.5f, 0.5f, 1)),
                                             verts, tri, plane));
        CHECK(!CCollision::TestSphereTriangle(
            Sphere(1, CVector(0.5f, 0.5f, 2)), verts, tri, plane));
        CColPoint point;
        float distSq = 1e24f;
        CHECK(CCollision::ProcessSphereTriangle(
            Sphere(1, CVector(0.5f, 0.5f, 0.5f)), verts, tri, plane, point,
            distSq));
        CHECK(Near(point.m_vecNormal.z, 1) && Near(point.m_fDepth, 0.5f));
        CHECK(point.m_dataB.m_nSurfaceType == 9);
        // Line vs triangle + stored poly.
        CColLine line(CVector(0.5f, 0.5f, 2), CVector(0.5f, 0.5f, -2));
        CHECK(CCollision::TestLineTriangle(line, verts, tri, plane));
        float dist = 1.0f;
        CStoredCollPoly stored{};
        CHECK(CCollision::ProcessLineTriangle(line, verts, tri, plane, point,
                                              dist, &stored));
        CHECK(Near(dist, 0.5f) && stored.bValidPolyStored);
        CHECK(CCollision::IsStoredPolyStillValidVerticalLine(
            CVector(0.5f, 0.5f, 2), -4.0f, point, &stored));
        CHECK(Near(point.m_vecPosition.z, 0));
        CHECK(!CCollision::IsStoredPolyStillValidVerticalLine(
            CVector(5, 5, 2), -4.0f, point, &stored));
        CHECK(!stored.bValidPolyStored);
    }
    // Line/sphere start-inside quirk; crossings += 2.
    {
        CColLine line(CVector(0, 0, 0), CVector(10, 0, 0));
        CHECK(!CCollision::TestLineSphere(line, Sphere(1, CVector(0, 0, 0))));
        CHECK(CCollision::TestLineSphere(line, Sphere(1, CVector(5, 0, 0))));
        CCollision::ms_iProcessLineNumCrossings = 0;
        CColPoint point;
        float dist = 1.0f;
        CHECK(CCollision::ProcessLineSphere(line, Sphere(1, CVector(5, 0, 0)),
                                            point, dist));
        CHECK(Near(dist, 0.4f));
        CHECK(CCollision::ms_iProcessLineNumCrossings == 2);
    }
    // Distances.
    {
        CVector a(0, 0, 0), b(2, 0, 0), p(1, 3, 0), beyond(5, 0, 0);
        CHECK(Near(CCollision::DistToLine(&a, &b, &p), 3));
        CHECK(Near(CCollision::DistToLineSqr(&a, &b, &p), 9));
        CHECK(Near(CCollision::DistToLine(&a, &b, &beyond), 3));
        CHECK(Near(CCollision::DistToMathematicalLine(&a, &b, &beyond), 0));
        CHECK(Near(CCollision::DistToMathematicalLine2D(0, 0, 1, 0, 1, 3), 3));
        CHECK(Near(CCollision::DistAlongLine2D(0, 0, 1, 0, 4, 3), 4));
    }
    // Line/box strict edge quirk + vertical box.
    {
        CBox box;
        box.Set(CVector(-1, -1, -1), CVector(1, 1, 1));
        CColLine through(CVector(-2, 0, 0), CVector(2, 0, 0));
        CColLine edge(CVector(-2, 1, 0), CVector(2, 1, 0));
        CHECK(CCollision::TestLineBox(through, box));
        CHECK(!CCollision::TestLineBox(edge, box));
        CColLine vertical(CVector(0, 0, 2), CVector(0, 0, -2));
        CHECK(CCollision::TestVerticalLineBox(vertical, box));
        CColBox colBox;
        colBox.Set(CVector(-1, -1, -1), CVector(1, 1, 1), 5, 0, 0xFF);
        CColPoint point;
        float dist = 1.0f;
        CHECK(CCollision::ProcessLineBox(through, colBox, point, dist));
        CHECK(Near(dist, 0.25f) && Near(point.m_vecNormal.x, -1));
    }
    CHECK(CCollision::Test2DLineAgainst2DLine(0, 0, 2, 2, 0, 2, 2, 0));
    CHECK(!CCollision::Test2DLineAgainst2DLine(0, 0, 1, 0, 0, 1, 1, 1));
    // Disc collision: disc path returns false but sets found.
    {
        CColDisk disk;
        disk.Set(2.0f, CVector(0, 0, 0), CVector(0, 0, 1), 1.0f, 0, 0,
                 0xFF);
        CColPoint pointA, pointB, pointC;
        pointA.m_vecPosition = CVector(0, 0, 0);
        pointA.m_vecNormal = CVector(1, 0, 0);
        pointA.m_fDepth = 1.0f;
        pointB.m_fDepth = 0.0f;
        bool found = false;
        float dist = -100.0f;
        CMatrix identity = Identity();
        CHECK(!ProcessDiscCollision(pointA, identity, disk, pointB, found,
                                    dist, pointC));
        CHECK(found && Near(dist, 2.0f));
        // Non-disc path: normal parallel to thickness.
        pointA.m_vecNormal = CVector(0, 0, 1);
        found = false;
        CHECK(ProcessDiscCollision(pointA, identity, disk, pointB, found,
                                   dist, pointC));
        CHECK(pointB.m_dataB.m_nSurfaceType == 0x3C);
    }
    // Closest helpers / ray / axis / point-in-poly.
    {
        CVector verts[3] = {CVector(0, 0, 0), CVector(2, 0, 0),
                            CVector(0, 2, 0)};
        CColTriangle tri{0, 1, 2, 0, 0};
        CVector point(0.5f, 0.5f, 3);
        CCollision::ClosestPointOnPoly(&tri, verts, &point);
        CHECK(Near(point.z, 0));  // edge closest, not face
        CVector axis(0, 5, 1);
        CHECK(CCollision::GetPrincipleAxis(&axis) == 2);
        CVector normal(0, 0, 1), inside(0.5f, 0.5f, 0);
        CHECK(CCollision::PointInPoly(&inside, &tri, &normal, verts));
        CVector rayPoint(0, 0, 0.5f), rayDir(0, 0, -2), planePoint(0, 0, 0);
        CHECK(CCollision::RayPolyPOP(&rayPoint, &rayDir, &tri, &normal,
                                     &planePoint) == 1);
        CHECK(Near(rayPoint.z, 0));
        CVector startA(0, 0, 0), endA(2, 0, 0), startB(1, 3, 0),
            dirB(0, 0, 2);
        // Param order is (startB, startA, endA, dirB, dirBSqr).
        CHECK(Near(ClosestSquaredDistanceBetweenFiniteLines(
                       &startB, &startA, &endA, &dirB, 4.0f),
                   9.0f));
    }
    // Sphere cast helpers + bounding box quirk (radius of A only).
    {
        CColSphere a = Sphere(1, CVector(0, 0, 0));
        CColSphere b = Sphere(1, CVector(10, 0, 0));
        CColSphere target = Sphere(1, CVector(5, 0, 0));
        CHECK(CCollision::SphereCastVsSphere(&a, &b, &target));
        CColBox box;
        box.Set(CVector(4, -1, -1), CVector(6, 1, 1), 0, 0, 0xFF);
        CHECK(CCollision::SphereCastVsBBox(&a, &b, &box));
        CColSphere big = Sphere(5, CVector(10, 0, 0));
        CColBox bound;
        CCollision::GetBoundingBoxFromTwoSpheres(&bound, &a, &big);
        CHECK(Near(bound.m_vecMax.x, 11));  // 10 + radiusA(1), not 15
    }
    // Link cache: Init 48 free, calculate, remove, shutdown.
    {
        CCollision::Init();
        CHECK(g_colStoreInit == 1);
        CCollisionData data;
        CVector verts[3] = {CVector(0, 0, 0), CVector(1, 0, 0),
                            CVector(0, 1, 0)};
        CColTriangle tri{0, 1, 2, 0, 0};
        data.m_nNoOfTriangles = 1;
        data.m_pTriCompressedVectorArray = verts;
        data.m_pTriangleArray = &tri;
        CCollision::CalculateTrianglePlanes(&data);
        CHECK(data.m_pTrianglePlaneArray != nullptr);
        CCollision::CalculateTrianglePlanes(&data);  // LRU hit
        CCollision::RemoveTrianglePlanes(&data);
        CHECK(data.m_pTrianglePlaneArray == nullptr);
        CCollision::Shutdown();
        CHECK(g_colStoreShutdown == 1);
    }
    // LOS + vertical line against a model with one sphere.
    {
        CCollision::Init();
        CCollisionData data;
        CColSphere spheres[1] = {Sphere(1, CVector(5, 0, 0))};
        data.m_nNoOfSpheres = 1;
        data.m_pSphereArray = spheres;
        CColModel model;
        model.m_boxBound.Set(CVector(0, -2, -2), CVector(10, 2, 2));
        model.m_sphereBound.m_vecCentre = CVector(5, 0, 0);
        model.m_sphereBound.m_fRadius = 6;
        model.m_pColData = &data;
        CMatrix identity = Identity();
        CColLine line(CVector(0, 0, 0), CVector(10, 0, 0));
        CHECK(CCollision::TestLineOfSight(line, identity, model, false,
                                          false));
        CColPoint point;
        float dist = 1.0f;
        CHECK(CCollision::ProcessLineOfSight(line, identity, model, point,
                                             dist, false, false));
        CHECK(Near(dist, 0.4f) && Near(point.m_vecPosition.x, 4));
        // See-through surface filter.
        spheres[0].m_data.m_nSurfaceType = 200;
        CHECK(!CCollision::TestLineOfSight(line, identity, model, true,
                                           false));
        spheres[0].m_data.m_nSurfaceType = 0;
        CColLine vertical(CVector(5, 0, 5), CVector(5, 0, -5));
        dist = 1.0f;
        CHECK(CCollision::ProcessVerticalLine(vertical, identity, model,
                                              point, dist, false, false,
                                              nullptr));
        model.m_pColData = nullptr;
        CHECK(!CCollision::TestLineOfSight(line, identity, model, false,
                                           false));
        CCollision::Shutdown();
    }
    // ProcessColModels: sphere A vs sphere B, and no-data reject.
    {
        CCollision::Init();
        CCollisionData dataA, dataB;
        CColSphere spheresA[1] = {Sphere(1, CVector(0, 0, 0))};
        CColSphere spheresB[1] = {Sphere(1, CVector(1.5f, 0, 0))};
        dataA.m_nNoOfSpheres = 1;
        dataA.m_pSphereArray = spheresA;
        dataB.m_nNoOfSpheres = 1;
        dataB.m_pSphereArray = spheresB;
        CColModel modelA, modelB;
        modelA.m_boxBound.Set(CVector(-2, -2, -2), CVector(2, 2, 2));
        modelA.m_sphereBound.m_vecCentre = CVector(0, 0, 0);
        modelA.m_sphereBound.m_fRadius = 2;
        modelA.m_pColData = &dataA;
        modelB.m_boxBound.Set(CVector(-1, -2, -2), CVector(4, 2, 2));
        modelB.m_sphereBound.m_vecCentre = CVector(1.5f, 0, 0);
        modelB.m_sphereBound.m_fRadius = 2;
        modelB.m_pColData = &dataB;
        CMatrix identity = Identity();
        CColPoint points[32], points2[16];
        float floats[16] = {};
        int32 num = CCollision::ProcessColModels(identity, modelA, identity,
                                                 modelB, points, points2,
                                                 floats, false);
        CHECK(num >= 1);
        CHECK(Near(points[0].m_vecNormal.x, -1));
        modelB.m_pColData = nullptr;
        CHECK(CCollision::ProcessColModels(identity, modelA, identity, modelB,
                                           points, points2, floats,
                                           false) == 0);
        modelA.m_pColData = nullptr;  // stack data, skip dtor free
        CCollision::Shutdown();
    }
    // Cache entry cap.
    {
        CColCacheEntry entries[128];
        gpColCache = entries;
        gNumColCacheEntries = 0;
        CHECK(entries[0].AddNewEnt(nullptr));
        CHECK(entries[0].AddNewTri(7));
        CHECK(entries[0].type == 1 && entries[0].triId == 7);
        gNumColCacheEntries = 200;
        CHECK(!entries[0].AddNewEnt(nullptr));
        gpColCache = nullptr;
        gNumColCacheEntries = 0;
    }
    std::printf("%s (%d failures)\n", failures ? "FAIL" : "PASS", failures);
    return failures;
}
