// Host tests for CPedGeometryAnalyser (reversed, NOT verified
// on device). Externals not yet reversed are stubbed here
// (strong only in this test); stubs for already-reversed
// symbols are weak so the real definitions win when linked.
// No libc/std::/new/delete/vtable/typeinfo stubs.
#include "../source/game/Peds/PedGeometryAnalyser.h"

#include <cmath>
#include <cstdio>
#include <cstring>

#include "../source/game/Collision/ColModel.h"
#include "../source/game/Collision/ColPrimitives.h"
#include "../source/game/Core/SurfaceInfos.h"
#include "../source/game/Peds/Ped.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 1e-4f)

// ---- controllable stub state ----
static bool stub_losClear = true;
static bool stub_verticalHit = true;
static float stub_groundZ = 0.0f;

// ---- weak stubs for already-reversed symbols ----
extern "C" __attribute__((weak)) void
stub_Normalise(CVector* v) asm("_ZN7CVector9NormaliseEv");
extern "C" __attribute__((weak)) void stub_Normalise(CVector* v) {
    const float mag =
        std::sqrt(v->x * v->x + v->y * v->y + v->z * v->z);
    if (mag > 0.0f) {
        v->x /= mag;
        v->y /= mag;
        v->z /= mag;
    } else {
        v->x = 1.0f;
    }
}
extern "C" __attribute__((weak)) float
stub_NormaliseAndMag(CVector* v) asm("_ZN7CVector15NormaliseAndMagEv");
extern "C" __attribute__((weak)) float
stub_NormaliseAndMag(CVector* v) {
    const float mag =
        std::sqrt(v->x * v->x + v->y * v->y + v->z * v->z);
    if (mag > 0.0f) {
        v->x /= mag;
        v->y /= mag;
        v->z /= mag;
    } else {
        v->x = 1.0f;
    }
    return mag;
}
extern "C" __attribute__((weak)) void stub_FromMultiply(
    CVector* out, const CMatrix& m, const CVector& v)
    asm("_ZN7CVector12FromMultiplyERK7CMatrixRKS_");
extern "C" __attribute__((weak)) void stub_FromMultiply(
    CVector* out, const CMatrix& m, const CVector& v) {
    const float x = m.xx * v.x + m.xy * v.y + m.xz * v.z + m.tx;
    const float y = m.yx * v.x + m.yy * v.y + m.yz * v.z + m.ty;
    const float z = m.zx * v.x + m.zy * v.y + m.zz * v.z + m.tz;
    *out = CVector(x, y, z);
}
alignas(16) static char stub_matrixStorage[sizeof(CMatrix)];
static CMatrix& stub_matrix =
    *reinterpret_cast<CMatrix*>(stub_matrixStorage);
extern "C" __attribute__((weak)) void
stub_AllocateMatrix(CPlaceable* p) asm("_ZN10CPlaceable14AllocateMatrixEv");
extern "C" __attribute__((weak)) void stub_AllocateMatrix(CPlaceable* p) {
    p->m_pMat = &stub_matrix;
}
extern "C" __attribute__((weak)) void stub_UpdateMatrix(
    const CSimpleTransform* t, CMatrix* m)
    asm("_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix");
extern "C" __attribute__((weak)) void stub_UpdateMatrix(
    const CSimpleTransform* t, CMatrix* m) {
    const float s = std::sin(t->m_heading);
    const float c = std::cos(t->m_heading);
    std::memset(static_cast<void*>(m), 0, sizeof(CMatrix));
    m->xx = c;
    m->yx = s;
    m->xy = -s;
    m->yy = c;
    m->zz = 1.0f;
    m->tx = t->m_translate.x;
    m->ty = t->m_translate.y;
    m->tz = t->m_translate.z;
}
extern "C" __attribute__((weak)) void stub_ColSphereSet(
    CColSphere* s, float radius, const CVector& centre, uint8, uint8,
    uint8) asm("_ZN10CColSphere3SetEfRK7CVectorhhh");
extern "C" __attribute__((weak)) void stub_ColSphereSet(
    CColSphere* s, float radius, const CVector& centre, uint8, uint8,
    uint8) {
    s->m_vecCentre = centre;
    s->m_fRadius = radius;
}
extern "C" __attribute__((weak)) bool stub_IntersectPoint(
    const CColSphere* s, const CVector& p)
    asm("_ZNK10CColSphere14IntersectPointERK7CVector");
extern "C" __attribute__((weak)) bool stub_IntersectPoint(
    const CColSphere* s, const CVector& p) {
    const float dx = p.x - s->m_vecCentre.x;
    const float dy = p.y - s->m_vecCentre.y;
    const float dz = p.z - s->m_vecCentre.z;
    return dx * dx + dy * dy + dz * dz <=
           s->m_fRadius * s->m_fRadius;
}
extern "C" __attribute__((weak)) bool stub_IntersectRay(
    const CColSphere* s, const CVector& start, const CVector& dir,
    CVector& outNear, CVector& outFar)
    asm("_ZNK10CColSphere12IntersectRayERK7CVectorS2_RS0_S3_");
extern "C" __attribute__((weak)) bool stub_IntersectRay(
    const CColSphere* s, const CVector& start, const CVector& dir,
    CVector& outNear, CVector& outFar) {
    const CVector oc(start.x - s->m_vecCentre.x,
                     start.y - s->m_vecCentre.y,
                     start.z - s->m_vecCentre.z);
    const float b = oc.x * dir.x + oc.y * dir.y + oc.z * dir.z;
    const float c = oc.x * oc.x + oc.y * oc.y + oc.z * oc.z -
                    s->m_fRadius * s->m_fRadius;
    const float disc = b * b - c;
    if (disc < 0.0f) {
        return false;
    }
    const float root = std::sqrt(disc);
    outNear = CVector(start.x + dir.x * (-b - root),
                      start.y + dir.y * (-b - root),
                      start.z + dir.z * (-b - root));
    outFar = CVector(start.x + dir.x * (-b + root),
                     start.y + dir.y * (-b + root),
                     start.z + dir.z * (-b + root));
    return true;
}
extern "C" __attribute__((weak)) void stub_ColLineCtor(
    CColLine* line, const CVector& start, const CVector& end)
    asm("_ZN8CColLineC1ERK7CVectorS2_");
extern "C" __attribute__((weak)) void stub_ColLineCtor(
    CColLine* line, const CVector& start, const CVector& end) {
    line->m_vecStart = start;
    line->m_vecEnd = end;
}
extern "C" __attribute__((weak)) bool stub_GetWaterLevel(
    float, float, float, float*, bool, CVector*)
    asm("_ZN11CWaterLevel13GetWaterLevelEfffPfbP7CVector");
extern "C" __attribute__((weak)) bool stub_GetWaterLevel(
    float, float, float, float*, bool, CVector*) {
    return false;
}
extern "C" __attribute__((weak)) uint8 stub_IsShallowWater(void*,
                                                            uint32)
    asm("_ZN14SurfaceInfos_c14IsShallowWaterEj");
extern "C" __attribute__((weak)) uint8 stub_IsShallowWater(void*,
                                                            uint32) {
    return 0;
}

// ---- strong stubs for not-yet-reversed externals ----
extern "C" bool stub_WorldLOS(const CVector&, const CVector&, bool,
                              bool, bool, bool, bool, bool, bool)
    asm("_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb");
extern "C" bool stub_WorldLOS(const CVector&, const CVector&, bool,
                              bool, bool, bool, bool, bool, bool) {
    return stub_losClear;
}
extern "C" bool stub_ProcessLOS(const CVector&, const CVector&,
                                CColPoint&, CEntity*&, bool, bool, bool,
                                bool, bool, bool, bool, bool)
    asm("_ZN6CWorld18ProcessLineOfSightERK7CVectorS2_R9CColPointRP7CEntitybbbbbbbb");
extern "C" bool stub_ProcessLOS(const CVector&, const CVector&,
                                CColPoint&, CEntity*& hit, bool, bool,
                                bool, bool, bool, bool, bool, bool) {
    hit = nullptr;
    return false;
}
extern "C" bool stub_ProcessVertical(const CVector& pos, float,
                                     CColPoint& colPoint, CEntity*& hit,
                                     bool, bool, bool, bool, bool, bool,
                                     void*)
    asm("_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPointRP7CEntitybbbbbbP15CStoredCollPoly");
extern "C" bool stub_ProcessVertical(const CVector& pos, float,
                                     CColPoint& colPoint, CEntity*& hit,
                                     bool, bool, bool, bool, bool, bool,
                                     void*) {
    hit = nullptr;
    colPoint.m_vecPosition = CVector(pos.x, pos.y, stub_groundZ);
    return stub_verticalHit;
}
extern "C" float stub_FindGround(float, float, float, bool* found,
                                 CEntity**)
    asm("_ZN6CWorld21FindGroundZFor3DCoordEfffPbPP7CEntity");
extern "C" float stub_FindGround(float, float, float, bool* found,
                                 CEntity**) {
    *found = true;
    return stub_groundZ;
}
extern "C" CEntity* stub_TestSphere(CVector, float, CEntity*, bool,
                                    bool, bool, bool, bool, bool)
    asm("_ZN6CWorld22TestSphereAgainstWorldE7CVectorfP7CEntitybbbbbb");
extern "C" CEntity* stub_TestSphere(CVector, float, CEntity*, bool,
                                    bool, bool, bool, bool, bool) {
    return nullptr;
}
extern "C" bool stub_CollisionLOS(const CColLine&, const CMatrix&,
                                  CColModel&, bool, bool)
    asm("_ZN10CCollision15TestLineOfSightERK8CColLineRK7CMatrixR9CColModelbb");
extern "C" bool stub_CollisionLOS(const CColLine&, const CMatrix&,
                                  CColModel&, bool, bool) {
    return false;
}
extern "C" bool stub_InteriorBox(void*, CEntity*, CVector*)
    asm("_ZN17InteriorManager_c14GetBoundingBoxEP7CEntityP7CVector");
extern "C" bool stub_InteriorBox(void*, CEntity*, CVector*) {
    return false;
}
extern "C" bool stub_IsInPlayersGroup(const CPed*)
    asm("_ZN10CPedGroups16IsInPlayersGroupEPK4CPed");
extern "C" bool stub_IsInPlayersGroup(const CPed*) {
    return false;
}
extern "C" void* stub_GetActiveTask(const void*)
    asm("_ZNK12CTaskManager13GetActiveTaskEv");
extern "C" void* stub_GetActiveTask(const void*) {
    return nullptr;
}
extern "C" void* stub_GetSimplestTask(const void*)
    asm("_ZNK12CTaskManager21GetSimplestActiveTaskEv");
extern "C" void* stub_GetSimplestTask(const void*) {
    return nullptr;
}
extern "C" void* stub_GetTaskSecondary(const void*, int32)
    asm("_ZNK12CTaskManager16GetTaskSecondaryEi");
extern "C" void* stub_GetTaskSecondary(const void*, int32) {
    return nullptr;
}
extern "C" void* stub_GetTaskSwim(const void*)
    asm("_ZNK16CPedIntelligence11GetTaskSwimEv");
extern "C" void* stub_GetTaskSwim(const void*) {
    return nullptr;
}
extern "C" void* stub_GetTaskJetPack(const void*)
    asm("_ZNK16CPedIntelligence14GetTaskJetPackEv");
extern "C" void* stub_GetTaskJetPack(const void*) {
    return nullptr;
}

// ---- data stubs ----
extern "C" char stub_g_interiorMan[16] asm("g_interiorMan");
char stub_g_interiorMan[16] = {};
extern "C" void* stub_ms_modelInfoPtrs[20000]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
void* stub_ms_modelInfoPtrs[20000] = {};
static char stub_pedPool[32];
extern "C" void* stub_ms_pPedPool asm("_ZN6CPools11ms_pPedPoolE");
void* stub_ms_pPedPool = stub_pedPool;
extern "C" int32 stub_ms_crossings
    asm("_ZN6CWorld27ms_iProcessLineNumCrossingsE");
int32 stub_ms_crossings = 0;
extern "C" char stub_g_surfaceInfos[64] asm("g_surfaceInfos");
char stub_g_surfaceInfos[64] = {};

// ---- fixtures ----
alignas(16) static char pedStorage[sizeof(CPed)];
alignas(16) static char entityStorage[sizeof(CEntity)];
alignas(16) static char intelligenceStorage[0x440];
alignas(16) static char colModelStorage[sizeof(CColModel)];
static CColModel& colModel =
    *reinterpret_cast<CColModel*>(colModelStorage);
static char modelInfoStorage[0x38];

static CPed& MakePed(const CVector& pos, float heading) {
    std::memset(pedStorage, 0, sizeof(pedStorage));
    std::memset(intelligenceStorage, 0, sizeof(intelligenceStorage));
    CPed& ped = *reinterpret_cast<CPed*>(pedStorage);
    ped.m_transform.m_translate = pos;
    ped.m_transform.m_heading = heading;
    ped.m_fCurrentHeading = heading;
    ped.m_pPedIntelligence =
        reinterpret_cast<CPedIntelligence*>(intelligenceStorage);
    return ped;
}

static CEntity& MakeEntity(const CVector& pos, int32 type) {
    std::memset(entityStorage, 0, sizeof(entityStorage));
    CEntity& entity = *reinterpret_cast<CEntity*>(entityStorage);
    entity.m_transform.m_translate = pos;
    entity.m_nModelIndex = 7;
    entity.SetType(type);
    colModel.m_boxBound.m_vecMin = CVector(-1.0f, -2.0f, 0.0f);
    colModel.m_boxBound.m_vecMax = CVector(1.0f, 2.0f, 3.0f);
    colModel.m_sphereBound.m_vecCentre = CVector(0.0f, 0.0f, 1.5f);
    colModel.m_sphereBound.m_fRadius = 2.5f;
    colModel.m_pColData = nullptr;
    std::memset(modelInfoStorage, 0, sizeof(modelInfoStorage));
    *reinterpret_cast<CColModel**>(modelInfoStorage + 0x30) = &colModel;
    stub_ms_modelInfoPtrs[7] = modelInfoStorage;
    return entity;
}

int main() {
    using PGA = CPedGeometryAnalyser;
    CPed& ped = MakePed(CVector(0.0f, 0.0f, 0.0f), 0.0f);
    // Several functions dereference the ped matrix unchecked
    // (as in the original); give the ped an identity matrix.
    alignas(16) static char pedMatrixStorage[sizeof(CMatrix)];
    CMatrix& pedMatrix =
        *reinterpret_cast<CMatrix*>(pedMatrixStorage);
    std::memset(static_cast<void*>(&pedMatrix), 0, sizeof(CMatrix));
    pedMatrix.xx = 1.0f;
    pedMatrix.yy = 1.0f;
    pedMatrix.zz = 1.0f;
    ped.m_pMat = &pedMatrix;
    CEntity& entity = MakeEntity(CVector(10.0f, 0.0f, 0.0f), 4);

    // Shot side: target ahead (+y) -> atan2(0,1)=0, +pi/4 -> 0.
    CHECK(PGA::ComputePedShotSide(ped, CVector(0.0f, 5.0f, 0.0f)) == 0);
    // Target to +x: atan2(-5,0) = -pi/2, +pi/4 <0, +2pi -> 7pi/4
    // / (pi/2) = 3.
    CHECK(PGA::ComputePedShotSide(ped, CVector(5.0f, 0.0f, 0.0f)) == 3);

    // Entity dirs at heading 0: up=(0,1,0), right=(1,0,0).
    CVector dirs[4];
    PGA::ComputeEntityDirs(entity, dirs);
    CHECK_F(dirs[0].y, 1.0f);
    CHECK_F(dirs[1].x, -1.0f);
    CHECK_F(dirs[2].y, -1.0f);
    CHECK_F(dirs[3].x, 1.0f);

    // Ped hit side: move speed +y -> v=-y, best dir is -up (2).
    CHECK(PGA::ComputePedHitSide(ped, CVector(0.0f, 1.0f, 0.0f)) == 2);
    CHECK(PGA::ComputePedHitSide(ped, CVector(1.0f, 0.0f, 0.0f)) == 1);

    // Corners of the box entity at z=1: pad 0.35, half extents
    // (1.35, 2.35, 1.85); longest projected axis is up (y).
    CVector corners[4];
    CHECK(PGA::ComputeEntityBoundingBoxCorners(1.0f, entity, corners));
    for (int i = 0; i < 4; i++) {
        CHECK_F(corners[i].z, 1.0f);
    }
    CVector centre;
    PGA::ComputeEntityBoundingBoxCentre(1.0f, entity, centre);
    CHECK_F(centre.x, 10.0f);
    CHECK_F(centre.y, 0.0f);
    CHECK_F(centre.z, 1.0f);
    CVector centre2;
    PGA::ComputeEntityBoundingBoxCentreUncached(1.0f, corners, centre2);
    CHECK_F(centre2.x, 10.0f);
    CHECK_F(centre2.y, 0.0f);

    // Planes: point far +x of the box has d[?] > 0 somewhere and
    // hit side from planes agrees with the corner version.
    CVector planeDirs[4];
    float planes[4];
    PGA::ComputeEntityBoundingBoxPlanes(0.0f, entity, planeDirs, planes);
    const CVector probe(20.0f, 0.0f, 0.0f);
    // The planes variant is offset by one side from the corner
    // variant in the original (TERAMATI).
    CHECK(PGA::ComputeEntityHitSide(probe, entity) == 3);
    CHECK(PGA::ComputeEntityHitSide(probe, planeDirs, planes) == 0);

    // Segment planes vanish at their corner.
    CVector segDirs[4];
    float segPlanes[4];
    PGA::ComputeEntityBoundingBoxSegmentPlanes(0.0f, entity, segDirs,
                                               segPlanes);
    for (int i = 0; i < 4; i++) {
        const float d = segDirs[i].x * corners[i].x +
                        segDirs[i].y * corners[i].y + segPlanes[i];
        CHECK(std::fabs(d) < 1e-3f);
    }

    // Bounding sphere centre at entity x/y, ped z.
    CColSphere sphere;
    PGA::ComputeEntityBoundingSphere(ped, entity, sphere);
    CHECK_F(sphere.m_vecCentre.x, 10.0f);
    CHECK_F(sphere.m_vecCentre.z, 0.0f);
    CHECK(sphere.m_fRadius > 2.0f);

    // Closest surface point from far +x lands on the +x edge.
    CVector point;
    CHECK(PGA::ComputeClosestSurfacePoint(CVector(20.0f, 0.0f, 0.0f),
                                          entity, point));
    CHECK(point.x > 10.0f && point.x < 12.0f);
    CHECK_F(point.y, 0.0f);

    // Route round sphere: target inside sphere.
    CColSphere ball;
    ball.m_vecCentre = CVector(5.0f, 0.0f, 0.0f);
    ball.m_fRadius = 2.0f;
    CVector outTarget, outPoint;
    PGA::ComputeRouteRoundSphere(ped, ball, CVector(0.0f, 0.0f, 0.0f),
                                 CVector(5.0f, 0.0f, 0.0f), outTarget,
                                 outPoint);
    CHECK_F(outTarget.x, 7.0f);

    // Wander path: clear LOS and ground -> 4; height diff -> 0.
    stub_losClear = true;
    stub_verticalHit = true;
    stub_groundZ = 0.0f;
    CHECK(PGA::IsWanderPathClear(CVector(0.0f, 0.0f, 0.0f),
                                 CVector(5.0f, 0.0f, 0.0f), 1.0f,
                                 10) == 4);
    CHECK(PGA::IsWanderPathClear(CVector(0.0f, 0.0f, 0.0f),
                                 CVector(5.0f, 0.0f, 3.0f), 1.0f,
                                 10) == 0);
    stub_losClear = false;
    CHECK(PGA::IsWanderPathClear(CVector(0.0f, 0.0f, 0.0f),
                                 CVector(5.0f, 0.0f, 0.0f), 1.0f,
                                 10) == 1);
    stub_losClear = true;

    // Target point range: 50 away -> false; 5 ahead -> LOS stub.
    CHECK(!PGA::CanPedTargetPoint(ped, CVector(0.0f, 50.0f, 0.0f),
                                  false));
    CHECK(PGA::CanPedTargetPoint(ped, CVector(0.0f, 5.0f, 0.0f), true));
    CHECK(!PGA::CanPedTargetPoint(ped, CVector(0.0f, -5.0f, 0.0f),
                                  true));

    // LiesInsideBoundingBox quirk: far point -> false (sphere
    // reject), centre point -> false (inside all planes).
    CHECK(!PGA::LiesInsideBoundingBox(ped, CVector(100.0f, 0.0f, 0.0f),
                                      entity));
    // Name reads inverted: true when outside a box plane,
    // which includes the centre (TERAMATI).
    CHECK(PGA::LiesInsideBoundingBox(ped, CVector(10.0f, 0.0f, 0.0f),
                                     entity));

    // Blocking target: centre blocks, far target does not.
    CHECK(PGA::IsEntityBlockingTarget(&entity,
                                      CVector(10.0f, 0.0f, 0.0f), 0.5f));
    CHECK(!PGA::IsEntityBlockingTarget(&entity,
                                       CVector(30.0f, 0.0f, 0.0f), 0.5f));

    // Building hit points returns the crossings global.
    stub_ms_crossings = 3;
    CHECK(PGA::ComputeBuildingHitPoints(CVector(0.0f, 0.0f, 0.0f),
                                        CVector(1.0f, 0.0f, 0.0f)) == 3);
    stub_ms_crossings = 0;

    // Move dir to avoid entity east of ped: plane 1 or 3 unit.
    CVector moveDir;
    PGA::ComputeMoveDirToAvoidEntity(ped, entity, moveDir);
    CHECK(std::fabs(moveDir.x) + std::fabs(moveDir.y) > 0.9f);

    // IsInAir: no tasks, vertical line hits -> not in air.
    stub_verticalHit = true;
    CHECK(!PGA::IsInAir(ped));
    stub_verticalHit = false;
    CHECK(PGA::IsInAir(ped));
    stub_verticalHit = true;

    // GetNearestPed over a fake pool of 2 (one free).
    alignas(16) static char poolObjects[0x9C8 * 2];
    static int8 poolMap[2] = {0, -1};
    std::memset(poolObjects, 0, sizeof(poolObjects));
    CPed& poolPed = *reinterpret_cast<CPed*>(poolObjects);
    poolPed.m_transform.m_translate = CVector(3.0f, 4.0f, 0.0f);
    *reinterpret_cast<char**>(stub_pedPool) = poolObjects;
    *reinterpret_cast<int8**>(stub_pedPool + 8) = poolMap;
    *reinterpret_cast<int32*>(stub_pedPool + 0x10) = 2;
    CHECK(PGA::GetNearestPed(CVector(0.0f, 0.0f, 0.0f)) == &poolPed);

    // ComputeClearTarget with no scanner entities: crossings 0
    // stops the walk-back immediately.
    CVector clearTarget;
    PGA::ComputeClearTarget(ped, CVector(5.0f, 0.0f, 0.0f),
                            clearTarget);
    CHECK_F(clearTarget.x, 5.0f);

    // Route round bounding box, forced route A: start west,
    // target east of the entity.
    CPointRoute route;
    const int32 chosen = PGA::ComputeRouteRoundEntityBoundingBox(
        ped, CVector(0.0f, -10.0f, 0.0f), entity,
        CVector(15.0f, -2.0f, 0.0f), route, 1);
    CHECK(chosen == 1);
    CHECK(route.m_nNumPoints >= 1);
    CHECK(route.m_nNumPoints <= 8);

    // LOS clear against entity (sphere miss).
    float dist = -1.0f;
    CHECK(PGA::GetIsLineOfSightClear(ped, CVector(0.0f, 5.0f, 0.0f),
                                     entity, dist));
    CHECK(PGA::GetIsLineOfSightClear(CVector(0.0f, 0.0f, 0.0f),
                                     CVector(1.0f, 0.0f, 0.0f),
                                     entity));

    if (failures == 0) {
        std::printf("all tests passed\n");
    }
    return failures ? 1 : 0;
}
