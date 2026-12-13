#include "PedGeometryAnalyser.h"

#include <cmath>
#include <cstdint>

#include "../Collision/ColModel.h"      // CColModel, CCollisionData
#include "../Collision/ColPrimitives.h" // CColSphere, CColLine, CColPoint
#include "../Core/SurfaceInfos.h"       // g_surfaceInfos
#include "../Core/WaterLevel.h"         // CWaterLevel
#include "Ped.h"                        // CPed, CPhysical, CEntity

// CPedGeometryAnalyser — see header. Bodies from the arm64
// disassembly 0x5A6F1C..0x5AAD04 of the locked target build.
// Status: reversed, NOT verified on device.
//
// Externals reached by asm label (classes not reversed yet, or
// their headers collide with Ped.h's stand-ins — dedupe when
// integrating): CWorld/CCollision statics, CModelInfo::
// ms_modelInfoPtrs, InteriorManager_c, CPedGroups, CTaskManager,
// CPedIntelligence task getters, CPools::ms_pPedPool.
extern void* g_interiorManPtr asm("g_interiorMan");
extern void* ms_modelInfoPtrs[] asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
extern void* ms_pPedPool asm("_ZN6CPools11ms_pPedPoolE");
extern int32 ms_iProcessLineNumCrossings
    asm("_ZN6CWorld27ms_iProcessLineNumCrossingsE");

namespace {

extern "C" {
bool World_GetIsLineOfSightClear(const CVector&, const CVector&, bool,
                                 bool, bool, bool, bool, bool, bool)
    asm("_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb");
bool World_ProcessLineOfSight(const CVector&, const CVector&, CColPoint&,
                              CEntity*&, bool, bool, bool, bool, bool,
                              bool, bool, bool)
    asm("_ZN6CWorld18ProcessLineOfSightERK7CVectorS2_R9CColPointRP7CEntitybbbbbbbb");
bool World_ProcessVerticalLine(const CVector&, float, CColPoint&,
                               CEntity*&, bool, bool, bool, bool, bool,
                               bool, void*)
    asm("_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPointRP7CEntitybbbbbbP15CStoredCollPoly");
float World_FindGroundZFor3DCoord(float, float, float, bool*, CEntity**)
    asm("_ZN6CWorld21FindGroundZFor3DCoordEfffPbPP7CEntity");
CEntity* World_TestSphereAgainstWorld(CVector, float, CEntity*, bool,
                                      bool, bool, bool, bool, bool)
    asm("_ZN6CWorld22TestSphereAgainstWorldE7CVectorfP7CEntitybbbbbb");
bool Collision_TestLineOfSight(const CColLine&, const CMatrix&,
                               CColModel&, bool, bool)
    asm("_ZN10CCollision15TestLineOfSightERK8CColLineRK7CMatrixR9CColModelbb");
bool Interior_GetBoundingBox(void*, CEntity*, CVector*)
    asm("_ZN17InteriorManager_c14GetBoundingBoxEP7CEntityP7CVector");
bool PedGroups_IsInPlayersGroup(const CPed*)
    asm("_ZN10CPedGroups16IsInPlayersGroupEPK4CPed");
void* TaskManager_GetActiveTask(const void*)
    asm("_ZNK12CTaskManager13GetActiveTaskEv");
void* TaskManager_GetSimplestActiveTask(const void*)
    asm("_ZNK12CTaskManager21GetSimplestActiveTaskEv");
void* TaskManager_GetTaskSecondary(const void*, int32)
    asm("_ZNK12CTaskManager16GetTaskSecondaryEi");
void* PedIntelligence_GetTaskSwim(const void*)
    asm("_ZNK16CPedIntelligence11GetTaskSwimEv");
void* PedIntelligence_GetTaskJetPack(const void*)
    asm("_ZNK16CPedIntelligence14GetTaskJetPackEv");
} // extern "C"

// Position pattern used throughout the original: matrix
// translation when allocated, else the simple transform.
const CVector& PosOf(const CEntity& entity) {
    return entity.m_pMat
               ? *reinterpret_cast<const CVector*>(&entity.m_pMat->tx)
               : entity.m_transform.m_translate;
}

// CPlaceable::GetMatrix inlined in the original.
CMatrix& MatrixOf(CEntity& entity) {
    if (!entity.m_pMat) {
        entity.AllocateMatrix();
        entity.m_transform.UpdateMatrix(entity.m_pMat);
    }
    return *entity.m_pMat;
}

// CModelInfo::ms_modelInfoPtrs[modelIndex]->m_pColModel (+0x30),
// no null checks in the original.
CColModel* ColModelOf(const CEntity& entity) {
    void* modelInfo = ms_modelInfoPtrs[entity.m_nModelIndex];
    return *reinterpret_cast<CColModel**>(
        static_cast<char*>(modelInfo) + 0x30);
}

float Dot(const CVector& a, const CVector& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

// Entity dirs {up, -right, -up, right}; without a matrix the
// heading gives right=(cos,sin,0), up=(-sin,cos,0) (TERAMATI
// 0x5A6FEC / 0x5A70BC). The original inlines this everywhere.
void EntityDirs(const CEntity& entity, CVector* dirs) {
    CVector right, up;
    if (entity.m_pMat) {
        const CMatrix& m = *entity.m_pMat;
        right = CVector(m.xx, m.yx, m.zx);
        up = CVector(m.xy, m.yy, m.zy);
    } else {
        const float heading = entity.m_transform.m_heading;
        const float s = std::sin(heading);
        const float c = std::cos(heading);
        right = CVector(c, s, 0.0f);
        up = CVector(-s, c, 0.0f);
    }
    dirs[0] = up;
    dirs[1] = CVector(-right.x, -right.y, -right.z);
    dirs[2] = CVector(-up.x, -up.y, -up.z);
    dirs[3] = right;
}

// Side from four corner cross products (TERAMATI 0x5A7160):
// first i with cross(corner[i-1]) >= 0 and cross(corner[i]) < 0,
// where cross(c) = (c-centre) x (vec-centre) in 2D; default 0.
int32 HitSideFromCorners(const CVector& vec, const CVector* corners) {
    const float cx =
        (0.0f + corners[0].x + corners[1].x + corners[2].x +
         corners[3].x) *
        0.25f;
    const float cy =
        (0.0f + corners[0].y + corners[1].y + corners[2].y +
         corners[3].y) *
        0.25f;
    float cross[4];
    for (int i = 0; i < 4; i++) {
        cross[i] = (vec.y - cy) * (corners[i].x - cx) -
                   (vec.x - cx) * (corners[i].y - cy);
    }
    for (int i = 0; i < 4; i++) {
        if (cross[(i + 3) & 3] >= 0.0f && cross[i] < 0.0f) {
            return i;
        }
    }
    return 0;
}

} // namespace

const bool CPedGeometryAnalyser::ms_bUseEntityBoundsCaching = false;
const bool CPedGeometryAnalyser::ms_bUseLineOfSightCaching = false;
const bool CPedGeometryAnalyser::ms_bDisplayProfilingInfo = false;
const float CPedGeometryAnalyser::ms_fTargetRange = 40.0f;
const float CPedGeometryAnalyser::ms_fInAirOffset = 1.5f;
const float CPedGeometryAnalyser::ms_fClearTargetSearchDistance = 5.0f;
float CPedGeometryAnalyser::ms_fPedNominalRadius = 0.35f;

// 0x5A6F1C. Constants TERAMATI: pi/4, 2*pi, pi/2 (float bits
// 0x3F490FDB / 0x40C90FDB / 0x3FC90FDB).
int32 CPedGeometryAnalyser::ComputePedShotSide(const CPed& ped,
                                               const CVector& vec) {
    const CVector& pos = PosOf(ped);
    float angle = std::atan2(-(vec.x - pos.x), vec.y - pos.y);
    angle = angle - ped.m_fCurrentHeading + 0.7853981852531433f;
    if (angle < 0.0f) {
        angle += 6.2831854820251465f;
    }
    return static_cast<int32>(angle / 1.5707963705062866f);
}

// 0x5A6F9C: tail-call with the physical's move speed (+0x68).
int32 CPedGeometryAnalyser::ComputePedHitSide(
    const CPed& ped, const CPhysical& physical) {
    return ComputePedHitSide(ped, physical.m_vecMoveSpeed);
}

// 0x5A6FA4. Argmax of dot(-normalised(vec), dir[i]) with the
// running best seeded at max(dot0, -1) and ties going to the
// later index (TERAMATI).
int32 CPedGeometryAnalyser::ComputePedHitSide(const CPed& ped,
                                              const CVector& vec) {
    CVector v(-vec.x, -vec.y, -vec.z);
    v.Normalise();
    CVector dirs[4];
    EntityDirs(ped, dirs);
    float best = std::fmax(Dot(v, dirs[0]), -1.0f);
    int32 side = 0;
    for (int i = 1; i < 4; i++) {
        const float d = Dot(v, dirs[i]);
        if (d >= best) {
            side = i;
        }
        best = d < best ? best : d;
    }
    return side;
}

// 0x5A70A8.
void CPedGeometryAnalyser::ComputeEntityDirs(const CEntity& entity,
                                             CVector* dirs) {
    EntityDirs(entity, dirs);
}

// 0x5A7148: tail-call with the ped position.
int32 CPedGeometryAnalyser::ComputeEntityHitSide(const CPed& ped,
                                                 CEntity& entity) {
    return ComputeEntityHitSide(PosOf(ped), entity);
}

// 0x5A7160.
int32 CPedGeometryAnalyser::ComputeEntityHitSide(const CVector& vec,
                                                 CEntity& entity) {
    CVector corners[4];
    ComputeEntityBoundingBoxCornersUncached(vec.z, entity, corners);
    return HitSideFromCorners(vec, corners);
}

// 0x5A72E8: tail-call.
void CPedGeometryAnalyser::ComputeEntityBoundingBoxSegmentPlanes(
    float z, CEntity& entity, CVector* dirs, float* planes) {
    ComputeEntityBoundingBoxSegmentPlanesUncachedAll(z, entity, dirs,
                                                     planes);
}

// 0x5A72EC. First i with d[i-1] >= 0 and d[i] < 0, where
// d[i] = dot(vec, dirs[i]) + planes[i]; default 0.
int32 CPedGeometryAnalyser::ComputeEntityHitSide(
    const CVector& vec, const CVector* dirs, const float* planes) {
    float d[4];
    for (int i = 0; i < 4; i++) {
        d[i] = Dot(vec, dirs[i]) + planes[i];
    }
    for (int i = 0; i < 4; i++) {
        if (d[(i + 3) & 3] >= 0.0f && d[i] < 0.0f) {
            return i;
        }
    }
    return 0;
}

// 0x5A73D4 and 0x5A7454 have identical bodies in this build
// (TERAMATI): centre z is the input z, x/y the corner average.
void CPedGeometryAnalyser::ComputeEntityBoundingBoxCentre(
    float z, CEntity& entity, CVector& centre) {
    CVector corners[4];
    ComputeEntityBoundingBoxCornersUncached(z, entity, corners);
    centre.z = z;
    centre.x = (0.0f + corners[0].x + corners[1].x + corners[2].x +
                corners[3].x) *
               0.25f;
    centre.y = (0.0f + corners[0].y + corners[1].y + corners[2].y +
                corners[3].y) *
               0.25f;
}

void CPedGeometryAnalyser::ComputeEntityBoundingBoxCentreUncachedAll(
    float z, CEntity& entity, CVector& centre) {
    CVector corners[4];
    ComputeEntityBoundingBoxCornersUncached(z, entity, corners);
    centre.z = z;
    centre.x = (0.0f + corners[0].x + corners[1].x + corners[2].x +
                corners[3].x) *
               0.25f;
    centre.y = (0.0f + corners[0].y + corners[1].y + corners[2].y +
                corners[3].y) *
               0.25f;
}

// 0x5A74D4: tail-call.
bool CPedGeometryAnalyser::ComputeEntityBoundingBoxCorners(
    float z, CEntity& entity, CVector* corners) {
    return ComputeEntityBoundingBoxCornersUncached(z, entity, corners);
}

// 0x5A74D8.
void CPedGeometryAnalyser::ComputeEntityBoundingBoxCentreUncached(
    float z, const CVector* corners, CVector& centre) {
    centre = CVector(0.0f, 0.0f, z);
    for (int i = 0; i < 4; i++) {
        centre.x += corners[i].x;
        centre.y += corners[i].y;
    }
    centre.x *= 0.25f;
    centre.y *= 0.25f;
}

// 0x5A7554. Interior buildings (type 1 with flag bit 22) take
// the interior manager's box with z overwritten. Otherwise the
// col model box, expanded by ms_fPedNominalRadius; tall objects
// (type 4, box height > 6) with collision volumes instead union
// the volumes whose world z range overlaps z +/- 1. The four
// corners lie at height z around the longest projected axis.
bool CPedGeometryAnalyser::ComputeEntityBoundingBoxCornersUncached(
    float z, CEntity& entity, CVector* corners) {
    if (entity.GetType() == 1 &&
        (entity.m_nFlags.bIsTempBuilding)) {
        if (Interior_GetBoundingBox(&g_interiorManPtr, &entity,
                                    corners)) {
            for (int i = 0; i < 4; i++) {
                corners[i].z = z;
            }
            return true;
        }
    }
    CMatrix& matrix = MatrixOf(entity);
    CColModel* colModel = ColModelOf(entity);
    CVector min = colModel->m_boxBound.m_vecMin;
    CVector max = colModel->m_boxBound.m_vecMax;
    CCollisionData* colData = colModel->m_pColData;
    if (max.z - min.z > 6.0f && colData && entity.GetType() == 4 &&
        (colData->m_nNoOfBoxes != 0 || colData->m_nNoOfSpheres != 0)) {
        min = CVector(3.4028234663852886e38f, 3.4028234663852886e38f,
                      3.4028234663852886e38f);
        max = CVector(-3.4028234663852886e38f, -3.4028234663852886e38f,
                      -3.4028234663852886e38f);
        // Boxes first (count at +0x02, stride 0x1C), then spheres
        // (count at +0x00, stride 0x14) — TERAMATI order.
        for (int32 i = 0; i < colData->m_nNoOfBoxes; i++) {
            const CColBox& box = colData->m_pBoxArray[i];
            CVector a, b;
            a.FromMultiply(matrix, box.m_vecMin);
            b.FromMultiply(matrix, box.m_vecMax);
            if ((a.z < z - 1.0f && b.z < z - 1.0f) ||
                (a.z > z + 1.0f && b.z > z + 1.0f)) {
                continue;
            }
            min.x = std::fmin(min.x, box.m_vecMin.x);
            min.y = std::fmin(min.y, box.m_vecMin.y);
            min.z = std::fmin(min.z, box.m_vecMin.z);
            max.x = std::fmax(max.x, box.m_vecMax.x);
            max.y = std::fmax(max.y, box.m_vecMax.y);
            max.z = std::fmax(max.z, box.m_vecMax.z);
        }
        for (int32 i = 0; i < colData->m_nNoOfSpheres; i++) {
            const CColSphere& sphere = colData->m_pSphereArray[i];
            const float r = sphere.m_fRadius;
            const CVector lo(sphere.m_vecCentre.x - r,
                             sphere.m_vecCentre.y - r,
                             sphere.m_vecCentre.z - r);
            const CVector hi(sphere.m_vecCentre.x + r,
                             sphere.m_vecCentre.y + r,
                             sphere.m_vecCentre.z + r);
            CVector a, b;
            a.FromMultiply(matrix, lo);
            b.FromMultiply(matrix, hi);
            if ((a.z < z - 1.0f && b.z < z - 1.0f) ||
                (a.z > z + 1.0f && b.z > z + 1.0f)) {
                continue;
            }
            min.x = std::fmin(min.x, lo.x);
            min.y = std::fmin(min.y, lo.y);
            min.z = std::fmin(min.z, lo.z);
            max.x = std::fmax(max.x, hi.x);
            max.y = std::fmax(max.y, hi.y);
            max.z = std::fmax(max.z, hi.z);
        }
    }
    const float pad = ms_fPedNominalRadius;
    min.x -= pad;
    min.y -= pad;
    min.z -= pad;
    max.x += pad;
    max.y += pad;
    max.z += pad;
    const float half[3] = {(max.x - min.x) * 0.5f,
                           (max.y - min.y) * 0.5f,
                           (max.z - min.z) * 0.5f};
    CVector centreLocal((max.x + min.x) * 0.5f, (max.y + min.y) * 0.5f,
                        (max.z + min.z) * 0.5f);
    CVector centre;
    centre.FromMultiply(matrix, centreLocal);
    // Projected axis lengths use only the x/y components.
    const CVector axes[3] = {CVector(matrix.xx, matrix.yx, matrix.zx),
                             CVector(matrix.xy, matrix.yy, matrix.zy),
                             CVector(matrix.xz, matrix.yz, matrix.zz)};
    float score[3];
    for (int i = 0; i < 3; i++) {
        score[i] = 2.0f * half[i] *
                   (axes[i].x * axes[i].x + axes[i].y * axes[i].y);
    }
    int32 axis;
    if (score[0] > score[1] && score[0] > score[2]) {
        axis = 0;
    } else if (score[1] > score[2]) {
        axis = 1;
    } else {
        axis = 2;
    }
    const int32 other1 = (axis + 1) % 3;
    const int32 other2 = (axis + 2) % 3;
    CVector dir(axes[axis].x, axes[axis].y, 0.0f);
    dir.Normalise();
    const float px = centre.x + half[axis] * axes[axis].x;
    const float py = centre.y + half[axis] * axes[axis].y;
    const float qx = centre.x - half[axis] * axes[axis].x;
    const float qy = centre.y - half[axis] * axes[axis].y;
    // Other axes in the original's fixed order per branch:
    // axis 0 -> (up, at), axis 1 -> (right, at), axis 2 ->
    // (right, up). (axis+1)%3 / (axis+2)%3 would give
    // (up,at) / (at,right) / (right,up); branch 1 differs.
    const int32 o1 = axis == 1 ? 0 : other1;
    const int32 o2 = axis == 1 ? 2 : other2;
    const float along =
        std::fabs(half[o1] * (dir.x * axes[o1].x + dir.y * axes[o1].y)) +
        std::fabs(half[o2] * (dir.x * axes[o2].x + dir.y * axes[o2].y));
    const float across =
        std::fabs(half[o1] * (axes[o1].y * dir.x - dir.y * axes[o1].x)) +
        std::fabs(half[o2] * (dir.x * axes[o2].y - dir.y * axes[o2].x));
    const float ox = dir.x * along;
    const float oy = dir.y * along;
    const float tx = -dir.y * across;
    const float ty = dir.x * across;
    corners[0] = CVector(px + ox + tx, py + oy + ty, z);
    corners[1] = CVector(qx - ox + tx, qy - oy + ty, z);
    corners[2] = CVector(qx - ox - tx, qy - oy - ty, z);
    corners[3] = CVector(px + ox - tx, py + oy - ty, z);
    return true;
}

// 0x5A7B38 and 0x5A7B78 have identical bodies (TERAMATI).
void CPedGeometryAnalyser::ComputeEntityBoundingBoxPlanes(
    float z, CEntity& entity, CVector* dirs, float* planes) {
    CVector corners[4];
    ComputeEntityBoundingBoxCornersUncached(z, entity, corners);
    ComputeEntityBoundingBoxPlanesUncached(z, corners, dirs, planes);
}

void CPedGeometryAnalyser::ComputeEntityBoundingBoxPlanesUncachedAll(
    float z, CEntity& entity, CVector* dirs, float* planes) {
    CVector corners[4];
    ComputeEntityBoundingBoxCornersUncached(z, entity, corners);
    ComputeEntityBoundingBoxPlanesUncached(z, corners, dirs, planes);
}

// 0x5A7BB8. dirs[i] is the outward 2D normal of edge
// corners[i-1] -> corners[i]; planes[i] = -dot(dirs[i],
// corners[i-1]) so dot(dirs[i], p) + planes[i] == 0 on the edge.
void CPedGeometryAnalyser::ComputeEntityBoundingBoxPlanesUncached(
    float /*z*/, const CVector* corners, CVector* dirs, float* planes) {
    for (int i = 0; i < 4; i++) {
        const CVector& prev = corners[(i + 3) & 3];
        CVector edge(corners[i].x - prev.x, corners[i].y - prev.y,
                     corners[i].z - prev.z);
        edge.Normalise();
        dirs[i] = CVector(edge.y, -edge.x, 0.0f);
        planes[i] = prev.y * edge.x - prev.x * edge.y;
    }
}

// 0x5A7D54.
void CPedGeometryAnalyser::
    ComputeEntityBoundingBoxSegmentPlanesUncachedAll(float z,
                                                     CEntity& entity,
                                                     CVector* dirs,
                                                     float* planes) {
    CVector corners[4];
    ComputeEntityBoundingBoxCornersUncached(z, entity, corners);
    CVector centre((0.0f + corners[0].x + corners[1].x + corners[2].x +
                    corners[3].x) *
                       0.25f,
                   (0.0f + corners[0].y + corners[1].y + corners[2].y +
                    corners[3].y) *
                       0.25f,
                   0.0f);
    ComputeEntityBoundingBoxSegmentPlanesUncached(corners, centre, dirs,
                                                  planes);
}

// 0x5A7E64. dirs[i] = (-(corner.y-centre.y), corner.x-centre.x,
// 0), not normalised; planes[i] makes dot+plane vanish at the
// corner. Only centre x/y are read.
void CPedGeometryAnalyser::ComputeEntityBoundingBoxSegmentPlanesUncached(
    const CVector* corners, CVector& centre, CVector* dirs,
    float* planes) {
    for (int i = 0; i < 4; i++) {
        dirs[i] = CVector(-(corners[i].y - centre.y),
                          corners[i].x - centre.x, 0.0f);
        planes[i] = centre.x * corners[i].y - corners[i].x * centre.y;
    }
}

// 0x5A7F3C. Corners are computed twice in the original
// (TERAMATI quirk): centre from the second set, radius from
// the first, scaled by 1.1 (float bits 0x3F8CCCCD).
void CPedGeometryAnalyser::ComputeEntityBoundingSphere(
    const CPed& ped, CEntity& entity, CColSphere& sphere) {
    const float z = PosOf(ped).z;
    CVector cornersA[4];
    CVector cornersB[4];
    ComputeEntityBoundingBoxCornersUncached(z, entity, cornersA);
    ComputeEntityBoundingBoxCornersUncached(z, entity, cornersB);
    CVector centre((0.0f + cornersB[0].x + cornersB[1].x +
                    cornersB[2].x + cornersB[3].x) *
                       0.25f,
                   (0.0f + cornersB[0].y + cornersB[1].y +
                    cornersB[2].y + cornersB[3].y) *
                       0.25f,
                   z);
    float best = 0.0f;
    for (int i = 0; i < 4; i++) {
        const float dx = cornersA[i].x - centre.x;
        const float dy = cornersA[i].y - centre.y;
        const float dz = cornersA[i].z - z;
        const float d2 = dx * dx + dy * dy + dz * dz;
        best = std::fmax(d2, best);
    }
    sphere.Set(std::sqrt(best) * 1.100000023841858f, centre, 0, 0,
               0xFF);
}

// 0x5A80A0: tail-call with the ped position as start.
int32 CPedGeometryAnalyser::ComputeRouteRoundEntityBoundingBox(
    const CPed& ped, CEntity& entity, const CVector& target,
    CPointRoute& route, int32 mode) {
    return ComputeRouteRoundEntityBoundingBox(ped, PosOf(ped), entity,
                                              target, route, mode);
}

namespace {

// Route candidate validation (mode 0, TERAMATI 0x5A8B18 /
// 0x5A8DD0): each segment is offset sideways by 0.5 away from
// the box centre and line-of-sight tested both ways. Returns
// the truncated point count (segment index + 1) and sets
// hitEntity when blocked by something other than the entity /
// ped themselves (a ped facing away does not block).
int32 ValidateRoute(const CVector* points, int32 count,
                    const CVector& centre, float centreZ,
                    const CEntity& entity, const CPed& ped,
                    bool& valid, CEntity*& hitEntity) {
    valid = true;
    if (count < 2) {
        return count + 1;
    }
    CVector prev = points[0];
    for (int32 i = 1; i < count; i++) {
        const CVector& next = points[i];
        CVector dir(next.x - prev.x, next.y - prev.y, 0.0f);
        dir.Normalise();
        CVector perp(dir.y * 0.5f, -dir.x * 0.5f, 0.0f);
        const float side = (next.x - centre.x) * perp.x +
                           (next.y - centre.y) * perp.y +
                           (next.z - centreZ) * 0.0f;
        if (side < 0.0f) {
            perp = CVector(-perp.x, -perp.y, -0.0f);
        }
        CVector a(prev.x + perp.x, prev.y + perp.y, prev.z + perp.z);
        CVector b(next.x + perp.x, next.y + perp.y, next.z + perp.z);
        CColPoint colPoint;
        CEntity* hit = nullptr;
        bool blocked = World_ProcessLineOfSight(
            a, b, colPoint, hit, true, true, true, true, false, false,
            false, false);
        if (!blocked) {
            blocked = World_ProcessLineOfSight(
                b, a, colPoint, hit, true, true, true, true, false,
                false, false, false);
        }
        if (blocked) {
            if (hit == &entity || hit == &ped) {
                hitEntity = nullptr;
            } else if (hit->GetType() == 3 &&
                       *reinterpret_cast<int32*>(
                           reinterpret_cast<char*>(hit) + 0x550) != 1 &&
                       (next.x - prev.x) * MatrixOf(*hit).xy +
                               (next.y - prev.y) * MatrixOf(*hit).yy +
                               (next.z - prev.z) * MatrixOf(*hit).zy <
                           0.0f) {
                // Ped facing away: does not block (TERAMATI).
            } else {
                hitEntity = hit;
                valid = false;
                return i + 1;
            }
        }
        prev = next;
    }
    return count + 1;
}

float RouteLength(const CVector* points, int32 count) {
    float length = 0.0f;
    for (int32 i = 1; i < count; i++) {
        const float dx = points[i].x - points[i - 1].x;
        const float dy = points[i].y - points[i - 1].y;
        const float dz = points[i].z - points[i - 1].z;
        length += std::sqrt(dx * dx + dy * dy + dz * dz);
    }
    return length;
}

void AppendPoint(CPointRoute& route, const CVector& point) {
    if (route.m_nNumPoints <= 7) {
        route.m_aPoints[route.m_nNumPoints] = point;
        route.m_nNumPoints++;
    }
}

} // namespace

// 0x5A80DC.
int32 CPedGeometryAnalyser::ComputeRouteRoundEntityBoundingBox(
    const CPed& ped, const CVector& start, CEntity& entity,
    const CVector& target, CPointRoute& route, int32 mode) {
    route.m_nNumPoints = 0;
    const float z = PosOf(ped).z;
    // Corners/planes with a reduced nominal radius, restored
    // afterwards (TERAMATI; 0.175 = float bits 0x3E333333).
    const float savedRadius = ms_fPedNominalRadius;
    ms_fPedNominalRadius = 0.17500000298023224f;
    CVector corners[4];
    CVector corners2[4];
    ComputeEntityBoundingBoxCornersUncached(z, entity, corners);
    ComputeEntityBoundingBoxCornersUncached(z, entity, corners2);
    CVector dirs[4];
    float planes[4];
    ComputeEntityBoundingBoxPlanesUncached(z, corners2, dirs, planes);
    ms_fPedNominalRadius = savedRadius;
    // Both points outside the same plane: no route.
    for (int i = 0; i < 4; i++) {
        if (Dot(dirs[i], start) + planes[i] > 0.0f &&
            Dot(dirs[i], target) + planes[i] > 0.0f) {
            return 0;
        }
    }
    // Hit sides from a third corners computation (TERAMATI).
    ComputeEntityBoundingBoxCornersUncached(z, entity, corners2);
    const int32 startSide = HitSideFromCorners(start, corners2);
    const int32 targetSide = HitSideFromCorners(target, corners2);
    if (startSide == targetSide) {
        return 0;
    }
    // Full-radius corners/planes for clipping.
    ComputeEntityBoundingBoxCornersUncached(z, entity, corners);
    ComputeEntityBoundingBoxCornersUncached(z, entity, corners2);
    ComputeEntityBoundingBoxPlanesUncached(z, corners2, dirs, planes);
    CVector segDir(target.x - start.x, target.y - start.y,
                   target.z - start.z);
    segDir.Normalise();
    CVector startCopy = start;
    CVector targetCopy = target;
    // Push endpoints that lie more than 0.2 inside a plane back
    // out along the segment direction (TERAMATI). The original
    // also has a bounding-sphere fallback when nothing was
    // clipped; its flag is set on every path through this loop
    // in this build, so that path is dead (BELUM TERBUKTI).
    for (int i = 0; i < 4; i++) {
        const float dStart = Dot(dirs[i], startCopy) + planes[i];
        const float dTarget = Dot(dirs[i], targetCopy) + planes[i];
        if (dStart < -0.20000000298023224f) {
            const float t = 0.20000000298023224f - dStart;
            startCopy.x += segDir.x * t;
            startCopy.y += segDir.y * t;
            startCopy.z += segDir.z * t;
            if (dTarget < -0.20000000298023224f) {
                const float t2 = 0.20000000298023224f - dTarget;
                targetCopy.x += segDir.x * t2;
                targetCopy.y += segDir.y * t2;
                targetCopy.z += segDir.z * t2;
            }
        } else if (dTarget < -0.20000000298023224f) {
            const float t = 0.20000000298023224f - dTarget;
            targetCopy.x += segDir.x * t;
            targetCopy.y += segDir.y * t;
            targetCopy.z += segDir.z * t;
        }
    }
    CVector clipDir(targetCopy.x - startCopy.x,
                    targetCopy.y - startCopy.y,
                    targetCopy.z - startCopy.z);
    clipDir.Normalise();
    int32 startPlane = -1;
    int32 targetPlane = -1;
    for (int i = 0; i < 4; i++) {
        const float dStart = Dot(dirs[i], startCopy) + planes[i];
        const float dTarget = Dot(dirs[i], targetCopy) + planes[i];
        if (dStart == 0.0f && dTarget == 0.0f) {
            continue;
        }
        if (dStart >= 0.0f && dTarget <= 0.0f) {
            const float t = -(planes[i] + Dot(dirs[i], startCopy)) /
                            Dot(dirs[i], clipDir);
            startCopy = CVector(startCopy.x + clipDir.x * t,
                                startCopy.y + clipDir.y * t,
                                startCopy.z + clipDir.z * t);
            startPlane = i;
        } else if (dStart <= 0.0f && dTarget >= 0.0f) {
            const float t = -(planes[i] + Dot(dirs[i], startCopy)) /
                            Dot(dirs[i], clipDir);
            targetCopy = CVector(startCopy.x + clipDir.x * t,
                                 startCopy.y + clipDir.y * t,
                                 startCopy.z + clipDir.z * t);
            targetPlane = i;
        }
    }
    if (startPlane < 0 || targetPlane < 0) {
        return 0;
    }
    // Two candidate routes round the corners (TERAMATI index
    // arithmetic): A from corner (startPlane+3)%4 stepping +1
    // to targetPlane, B from corner startPlane stepping +1 to
    // (targetPlane+3)%4, each bracketed by start/target.
    CVector routeA[8];
    CVector routeB[8];
    int32 countA = 0;
    int32 countB = 0;
    routeA[countA++] = start;
    for (int32 idx = (startPlane + 3) & 3;; idx = (idx + 1) & 3) {
        routeA[countA++] = corners[idx];
        if (idx == targetPlane) {
            break;
        }
    }
    routeA[countA++] = target;
    routeB[countB++] = start;
    for (int32 idx = startPlane;; idx = (idx + 1) & 3) {
        routeB[countB++] = corners[idx];
        if (idx == ((targetPlane + 3) & 3)) {
            break;
        }
    }
    routeB[countB++] = target;
    int32 chosen;
    if (mode == 1) {
        chosen = 1;
    } else if (mode != 0) {
        chosen = 2;
    } else {
        CVector centre((0.0f + corners[0].x + corners[1].x +
                        corners[2].x + corners[3].x) *
                           0.25f,
                       (0.0f + corners[0].y + corners[1].y +
                        corners[2].y + corners[3].y) *
                           0.25f,
                       0.0f);
        // centreZ quirk: corner z sum times start z (TERAMATI
        // 0x5A8B8C; only used multiplied by 0.0f).
        const float centreZ =
            (0.0f + corners[0].z + corners[1].z + corners[2].z +
             corners[3].z) *
            start.z;
        bool validA, validB;
        CEntity* hitA = nullptr;
        CEntity* hitB = nullptr;
        const int32 truncA = ValidateRoute(routeA, countA, centre,
                                           centreZ, entity, ped,
                                           validA, hitA);
        const int32 truncB = ValidateRoute(routeB, countB, centre,
                                           centreZ, entity, ped,
                                           validB, hitB);
        const float lengthA = RouteLength(routeA, countA);
        const float lengthB = RouteLength(routeB, countB);
        if (validA && validB) {
            chosen = lengthA < lengthB ? 1 : 2;
        } else if (validA || validB) {
            chosen = validA ? 1 : 2;
        } else if (truncA == 1 && truncB > 1) {
            chosen = 2;
        } else if (truncA >= 2 && truncB == 1) {
            chosen = 1;
        } else if (hitA == hitB) {
            chosen = lengthA < lengthB ? 1 : 2;
        } else {
            const float radiusA =
                ColModelOf(*hitA)->m_sphereBound.m_fRadius;
            const float radiusB =
                ColModelOf(*hitB)->m_sphereBound.m_fRadius;
            chosen = radiusA < radiusB ? 1 : 2;
        }
    }
    const CVector* points = chosen == 1 ? routeA : routeB;
    const int32 count = chosen == 1 ? countA : countB;
    for (int32 i = 1; i < count; i++) {
        AppendPoint(route, points[i]);
    }
    const int32 beforeTarget = route.m_nNumPoints;
    AppendPoint(route, target);
    if (beforeTarget < 1) {
        route.m_nNumPoints--;
        return chosen;
    }
    // Drop the first route point when it is on the same side
    // as the start (TERAMATI tail).
    if (ComputeEntityHitSide(start, entity) !=
        ComputeEntityHitSide(route.m_aPoints[1], entity)) {
        route.m_nNumPoints--;
        return chosen;
    }
    if (route.m_nNumPoints >= 2) {
        for (int32 i = 1; i + 1 < route.m_nNumPoints; i++) {
            route.m_aPoints[i] = route.m_aPoints[i + 1];
        }
    }
    route.m_nNumPoints -= 2;
    return chosen;
}

// 0x5A92D0.
bool CPedGeometryAnalyser::ComputeRouteRoundSphere(
    const CPed& ped, const CColSphere& sphere, const CVector& start,
    const CVector& target, CVector& outTarget, CVector& outPoint) {
    outTarget = target;
    const CVector& pedPos = PosOf(ped);
    if (sphere.IntersectPoint(target)) {
        CVector dir(target.x - start.x, target.y - start.y,
                    target.z - start.z);
        dir.Normalise();
        CVector nearPoint, farPoint;
        if (sphere.IntersectRay(pedPos, dir, nearPoint, farPoint)) {
            outTarget = farPoint;
        }
    }
    CVector dir(outTarget.x - pedPos.x, outTarget.y - pedPos.y,
                outTarget.z - pedPos.z);
    dir.Normalise();
    CVector nearPoint, farPoint;
    if (!sphere.IntersectRay(outTarget, dir, nearPoint, farPoint)) {
        outPoint = outTarget;
        return false;
    }
    const float dTarget = (outTarget.x - pedPos.x) *
                              (outTarget.x - pedPos.x) +
                          (outTarget.y - pedPos.y) *
                              (outTarget.y - pedPos.y) +
                          (outTarget.z - pedPos.z) *
                              (outTarget.z - pedPos.z);
    const float dNear = (nearPoint.x - pedPos.x) *
                            (nearPoint.x - pedPos.x) +
                        (nearPoint.y - pedPos.y) *
                            (nearPoint.y - pedPos.y) +
                        (nearPoint.z - pedPos.z) *
                            (nearPoint.z - pedPos.z);
    if (dTarget < dNear) {
        outPoint = outTarget;
        return false;
    }
    if (!sphere.IntersectRay(pedPos, dir, nearPoint, farPoint)) {
        return true; // outPoint untouched (TERAMATI)
    }
    const CVector& centre = sphere.m_vecCentre;
    const float t = (centre.x - pedPos.x) * dir.x +
                    (centre.y - pedPos.y) * dir.y +
                    (centre.z - pedPos.z) * dir.z;
    CVector v(pedPos.x + dir.x * t - centre.x,
              pedPos.y + dir.y * t - centre.y,
              pedPos.z + dir.z * t - centre.z);
    v.Normalise();
    outPoint = CVector(centre.x + sphere.m_fRadius * v.x,
                       centre.y + sphere.m_fRadius * v.y,
                       centre.z + sphere.m_fRadius * v.z);
    return true;
}

// 0x5A9554 / 0x5A95B4 wrappers.
bool CPedGeometryAnalyser::ComputeClosestSurfacePoint(
    const CPed& ped, CEntity& entity, CVector& point) {
    CVector corners[4];
    ComputeEntityBoundingBoxCornersUncached(PosOf(ped).z, entity,
                                            corners);
    return ComputeClosestSurfacePoint(PosOf(ped), corners, point);
}

bool CPedGeometryAnalyser::ComputeClosestSurfacePoint(
    const CVector& vec, CEntity& entity, CVector& point) {
    CVector corners[4];
    ComputeEntityBoundingBoxCornersUncached(vec.z, entity, corners);
    return ComputeClosestSurfacePoint(vec, corners, point);
}

// 0x5A9604. Closest point on the four corner edges; if no edge
// projection falls inside its segment, the closest corner.
bool CPedGeometryAnalyser::ComputeClosestSurfacePoint(
    const CVector& vec, const CVector* corners, CVector& point) {
    float best = 3.4028234663852886e38f;
    bool found = false;
    for (int i = 0; i < 4; i++) {
        const CVector& a = corners[i];
        const CVector& b = corners[(i + 1) & 3];
        CVector edge(b.x - a.x, b.y - a.y, b.z - a.z);
        const float length =
            std::sqrt(edge.x * edge.x + edge.y * edge.y +
                      edge.z * edge.z);
        const float inv = 1.0f / length;
        edge = CVector(edge.x * inv, edge.y * inv, edge.z * inv);
        const float t = (vec.x - a.x) * edge.x + (vec.y - a.y) * edge.y +
                        (vec.z - a.z) * edge.z;
        if (t < 0.0f || t > length) {
            continue;
        }
        const CVector p(a.x + edge.x * t, a.y + edge.y * t,
                        a.z + edge.z * t);
        const float d2 = (vec.x - p.x) * (vec.x - p.x) +
                         (vec.y - p.y) * (vec.y - p.y) +
                         (vec.z - p.z) * (vec.z - p.z);
        if (d2 < best) {
            best = d2;
            point = p;
            found = true;
        }
    }
    if (found) {
        return true;
    }
    for (int i = 0; i < 4; i++) {
        const float d2 = (corners[i].x - vec.x) * (corners[i].x - vec.x) +
                         (corners[i].y - vec.y) * (corners[i].y - vec.y) +
                         (corners[i].z - vec.z) * (corners[i].z - vec.z);
        if (d2 < best) {
            best = d2;
            point = corners[i];
            found = true;
        }
    }
    return found;
}

// 0x5A9868. Bounding-sphere reject, then segment clipping
// against the four box planes with a nominal-radius margin.
// Quirk (TERAMATI): a plane where neither endpoint is more
// than the radius inside returns clear immediately, even if
// earlier planes were crossed; only a full crossing of every
// plane reaches the blocked exit with dist set.
bool CPedGeometryAnalyser::GetIsLineOfSightClear(const CPed& ped,
                                                 const CVector& target,
                                                 CEntity& entity,
                                                 float& dist) {
    CVector start = PosOf(ped);
    CColSphere sphere;
    ComputeEntityBoundingSphere(ped, entity, sphere);
    CVector dir(target.x - start.x, target.y - start.y,
                target.z - start.z);
    dir.NormaliseAndMag();
    CVector nearPoint, farPoint;
    if (!sphere.IntersectRay(start, dir, nearPoint, farPoint)) {
        return true;
    }
    CVector corners[4];
    ComputeEntityBoundingBoxCornersUncached(start.z, entity, corners);
    CVector dirs[4];
    float planes[4];
    ComputeEntityBoundingBoxPlanesUncached(start.z, corners, dirs,
                                           planes);
    dist = 0.0f;
    const float radius = ms_fPedNominalRadius;
    CVector end = target;
    for (int i = 0; i < 4; i++) {
        const float dStart = Dot(dirs[i], start) + planes[i];
        const float dEnd = Dot(dirs[i], end) + planes[i];
        const int32 classStart =
            dStart > radius ? 1 : (dStart < -radius ? -1 : 0);
        const int32 classEnd =
            dEnd > radius ? 1 : (dEnd < -radius ? -1 : 0);
        if ((classStart | classEnd) >= 0) {
            return true;
        }
        const float denom = Dot(dirs[i], dir);
        if (denom > 0.0010000000474974513f) {
            const float t = -dStart / denom;
            if (classStart >= 1) {
                start = CVector(start.x + dir.x * t,
                                start.y + dir.y * t,
                                start.z + dir.z * t);
            } else if (classEnd >= 1) {
                end = CVector(start.x + dir.x * t, start.y + dir.y * t,
                              start.z + dir.z * t);
            }
        }
    }
    const float dx = end.x - start.x;
    const float dy = end.y - start.y;
    const float dz = end.z - start.z;
    dist = std::sqrt(dx * dx + dy * dy + dz * dz);
    return false;
}

// 0x5A9AE0.
bool CPedGeometryAnalyser::GetIsLineOfSightClear(const CVector& start,
                                                 const CVector& end,
                                                 CEntity& entity) {
    CColLine line(start, end);
    return !Collision_TestLineOfSight(line, MatrixOf(entity),
                                      *ColModelOf(entity), false,
                                      false);
}

// 0x5A9B68.
int32 CPedGeometryAnalyser::IsWanderPathClear(const CVector& start,
                                              const CVector& target,
                                              float maxHeightDiff,
                                              int32 maxSteps) {
    if (std::fabs(start.z - target.z) > maxHeightDiff) {
        return 0;
    }
    const float z = start.z < target.z ? start.z : target.z;
    if (!World_GetIsLineOfSightClear(
            CVector(start.x, start.y, z), CVector(target.x, target.y, z),
            true, false, false, false, false, false, false)) {
        return 1;
    }
    CVector dir(target.x - start.x, target.y - start.y,
                target.z - start.z);
    const float dist =
        std::sqrt(dir.x * dir.x + dir.y * dir.y + dir.z * dir.z);
    int32 steps = static_cast<int32>(std::floor(dist));
    if (steps > maxSteps) {
        steps = maxSteps;
    }
    if (steps == 0) {
        return 4;
    }
    dir.Normalise();
    CColPoint colPoint;
    CEntity* hit = nullptr;
    for (int32 i = 1; i < steps; i++) {
        const CVector p(start.x + dir.x * i, start.y + dir.y * i,
                        start.z + dir.z * i);
        float level;
        if (CWaterLevel::GetWaterLevel(p.x, p.y, p.z, &level, false,
                                       nullptr)) {
            const float top = start.z > target.z ? start.z : target.z;
            if (!World_ProcessVerticalLine(
                    CVector(p.x, p.y, level), top, colPoint, hit, true,
                    false, false, false, false, false, nullptr)) {
                return 2;
            }
        }
    }
    if (!World_ProcessVerticalLine(start, start.z - 5.0f, colPoint, hit,
                                   true, false, false, false, false,
                                   false, nullptr)) {
        return 3;
    }
    float groundZ = colPoint.m_vecPosition.z + 0.5f;
    for (int32 i = 1; i < steps; i++) {
        const CVector p(start.x + dir.x * i, start.y + dir.y * i,
                        groundZ);
        if (!World_ProcessVerticalLine(p, groundZ - 2.0f, colPoint, hit,
                                       true, false, false, false, false,
                                       false, nullptr) ||
            std::fabs(colPoint.m_vecPosition.z - groundZ) > 1.0f) {
            return 3;
        }
        groundZ = colPoint.m_vecPosition.z + 0.5f;
    }
    return 4;
}

// 0x5A9DFC. Only planes 1 and 3 are considered (TERAMATI).
void CPedGeometryAnalyser::ComputeMoveDirToAvoidEntity(
    const CPed& ped, CEntity& entity, CVector& dir) {
    CVector corners[4];
    ComputeEntityBoundingBoxCornersUncached(PosOf(ped).z, entity,
                                            corners);
    CVector dirs[4];
    float planes[4];
    ComputeEntityBoundingBoxPlanesUncached(PosOf(ped).z, corners, dirs,
                                           planes);
    const float d1 = Dot(dirs[1], PosOf(ped)) + planes[1];
    const float d3 = Dot(dirs[3], PosOf(ped)) + planes[3];
    if (d1 > 0.0f) {
        dir = dirs[1];
    } else if (d3 > 0.0f) {
        dir = dirs[3];
    } else {
        dir = d1 <= d3 ? dirs[3] : dirs[1];
    }
}

// 0x5A9EF8. vec2 is unused in this build (TERAMATI). The ped
// matrix is dereferenced without a null check, as in the
// original. Constants: 0.17 / 0.9 / -0.15 (float bits
// 0x3E2E147B / 0x3F666666 / 0xBE19999A).
bool CPedGeometryAnalyser::CanPedJumpObstacle(const CPed& ped,
                                              const CEntity& entity,
                                              const CVector& vec,
                                              const CVector& /*vec2*/) {
    CVector pos = PosOf(ped);
    if (entity.m_nFlags.bIsTempBuilding) {
        return false;
    }
    const CMatrix& matrix = *ped.m_pMat;
    CVector up(matrix.xy, matrix.yy, matrix.zy);
    if (g_surfaceInfos.IsShallowWater(
            ped.m_LastMaterialToHaveBeenStandingOn)) {
        return true;
    }
    if (vec.z > 0.17000000178813934f) {
        if (vec.z > 0.8999999761581421f) {
            return false;
        }
        const CColSphere& sphere =
            ColModelOf(ped)->m_pColData->m_pSphereArray[0];
        pos.z += sphere.m_vecCentre.z - vec.z * sphere.m_fRadius;
        const float length = std::sqrt(vec.x * vec.x + vec.y * vec.y);
        if (vec.z > 0.5f) {
            const float scale = std::fmin(2.0f / length, 4.0f);
            CVector d(vec.x / length, vec.y / length, 0.0f);
            d = CVector(-(d.x + vec.x * sphere.m_fRadius),
                        -(d.y + vec.y * sphere.m_fRadius), 0.0f);
            up = CVector(scale * d.x, scale * d.y, scale * d.z);
        } else {
            up = CVector(up.x + up.x * length * sphere.m_fRadius,
                         up.y + up.y * length * sphere.m_fRadius,
                         up.z + up.z * length * sphere.m_fRadius);
        }
    } else if (!PedGroups_IsInPlayersGroup(&ped)) {
        pos.z += -0.15000000596046448f;
    }
    const CVector target(pos.x + up.x, pos.y + up.y, pos.z + up.z);
    if (!World_GetIsLineOfSightClear(pos, target, true, false, false,
                                     false, true, false, false)) {
        return false;
    }
    bool found = false;
    const float groundZ = World_FindGroundZFor3DCoord(
        pos.x + up.x * 3.0f, pos.y + up.y * 3.0f, pos.z + up.z * 3.0f,
        &found, nullptr);
    if (pos.z + up.z * 3.0f - groundZ >= 3.0f) {
        return false;
    }
    return found;
}

// 0x5AA128.
bool CPedGeometryAnalyser::CanPedJumpObstacle(const CPed& ped,
                                              const CEntity& entity) {
    if (entity.m_nFlags.bIsTempBuilding) {
        return false;
    }
    const CVector& pos = PosOf(ped);
    const CMatrix& matrix = *ped.m_pMat;
    const CVector target(pos.x + matrix.xy, pos.y + matrix.yy,
                         pos.z + matrix.zy);
    return World_GetIsLineOfSightClear(pos, target, true, false, false,
                                       false, true, false, false);
}

namespace {

// Shared tail of CanPedTargetPoint / CanPedTargetPed
// (TERAMATI): range 40 (1600 squared, float bits 0x44C80000).
bool CanTarget(const CPed& ped, const CVector& point, bool checkDir) {
    const CVector& pos = PosOf(ped);
    const CVector d(point.x - pos.x, point.y - pos.y, point.z - pos.z);
    if (checkDir) {
        const CMatrix& matrix = *ped.m_pMat;
        if (d.x * matrix.xy + d.y * matrix.yy + d.z * matrix.zy <
            0.0f) {
            return false;
        }
    }
    if (d.x * d.x + d.y * d.y + d.z * d.z > 1600.0f) {
        return false;
    }
    const CVector from(pos.x, pos.y, pos.z + 0.75f);
    return World_GetIsLineOfSightClear(from, point, true, false, false,
                                       true, false, true, false);
}

} // namespace

// 0x5AA1C0.
bool CPedGeometryAnalyser::CanPedTargetPoint(const CPed& ped,
                                             const CVector& point,
                                             bool checkDir) {
    return CanTarget(ped, point, checkDir);
}

// 0x5AA2A0. Target point is target pos + 0.75 z, lowered by 1
// when the target has a secondary task 1 (TERAMATI).
bool CPedGeometryAnalyser::CanPedTargetPed(CPed& ped, CPed& targetPed,
                                           bool checkDir) {
    CVector point = PosOf(targetPed);
    point.z += 0.75f;
    const void* taskManager =
        reinterpret_cast<const char*>(targetPed.m_pPedIntelligence) +
        0x8;
    if (TaskManager_GetTaskSecondary(taskManager, 1)) {
        point.z -= 1.0f;
    }
    return CanTarget(ped, point, checkDir);
}

// 0x5AA3E0. Task type via vtable slot +0x28 (TERAMATI);
// 0xFE / 0xD3 type values BELUM TERBUKTI by name.
bool CPedGeometryAnalyser::IsInAir(const CPed& ped) {
    if (ped.m_nPedFlags.bInVehicle) {
        return false;
    }
    const void* taskManager =
        reinterpret_cast<const char*>(ped.m_pPedIntelligence) + 0x8;
    if (TaskManager_GetActiveTask(taskManager)) {
        if (PedIntelligence_GetTaskSwim(ped.m_pPedIntelligence) ||
            PedIntelligence_GetTaskJetPack(ped.m_pPedIntelligence)) {
            return false;
        }
        const void* task = TaskManager_GetSimplestActiveTask(taskManager);
        const auto getType = *reinterpret_cast<int32 (*const*)(const void*)>(
            *reinterpret_cast<const char* const*>(task) + 0x28);
        if (getType(task) == 0xFE) {
            return false;
        }
    }
    bool isJump = false;
    if (TaskManager_GetActiveTask(taskManager)) {
        const void* task = TaskManager_GetActiveTask(taskManager);
        const auto getType = *reinterpret_cast<int32 (*const*)(const void*)>(
            *reinterpret_cast<const char* const*>(task) + 0x28);
        isJump = getType(task) == 0xD3;
    }
    const CVector& pos = PosOf(ped);
    CColPoint colPoint;
    CEntity* hit = nullptr;
    const bool grounded = World_ProcessVerticalLine(
        pos, pos.z - ms_fInAirOffset, colPoint, hit, true, true, false,
        true, false, false, nullptr);
    if (isJump || grounded) {
        return !grounded;
    }
    const CVector below(pos.x, pos.y, pos.z - 1.0f);
    return World_TestSphereAgainstWorld(below, 0.15000000596046448f,
                                        const_cast<CPed*>(&ped), true,
                                        false, false, false, false,
                                        false) == nullptr;
}

// 0x5AA544. Ped pool stride 0x9C8, flag byte sign = free slot
// (TERAMATI); strict less-than keeps the first nearest.
const CPed* CPedGeometryAnalyser::GetNearestPed(const CVector& vec) {
    struct Pool {
        char* objects;   // 0x00
        int8* byteMap;   // 0x08
        int32 size;      // 0x10
    };
    const Pool* pool = static_cast<const Pool*>(ms_pPedPool);
    const CPed* nearest = nullptr;
    float best = 3.4028234663852886e38f;
    for (int32 i = 0; i < pool->size; i++) {
        if (pool->byteMap[i] < 0) {
            continue;
        }
        const CPed* ped = reinterpret_cast<const CPed*>(
            pool->objects + static_cast<int64>(i) * 0x9C8);
        const CVector& pos = PosOf(*ped);
        const float d2 = (vec.x - pos.x) * (vec.x - pos.x) +
                         (vec.y - pos.y) * (vec.y - pos.y) +
                         (vec.z - pos.z) * (vec.z - pos.z);
        const bool closer = d2 < best;
        best = std::fmin(d2, best);
        if (closer) {
            nearest = ped;
        }
    }
    return nearest;
}

// 0x5AA608. Scanner entity arrays at intelligence +0x190 and
// +0x228, 16 entries each (TERAMATI).
void CPedGeometryAnalyser::ComputeClearTarget(const CPed& ped,
                                              const CVector& target,
                                              CVector& clearTarget) {
    clearTarget = target;
    const CVector& pedPos = PosOf(ped);
    const char* intelligence =
        reinterpret_cast<const char*>(ped.m_pPedIntelligence);
    for (int array = 0; array < 2; array++) {
        const CEntity* const* entities =
            reinterpret_cast<const CEntity* const*>(
                intelligence + (array == 0 ? 0x190 : 0x228));
        for (int i = 0; i < 16; i++) {
            CEntity* entity = const_cast<CEntity*>(entities[i]);
            if (!entity) {
                continue;
            }
            const CVector& entityPos = PosOf(*entity);
            const float d2 =
                (entityPos.x - clearTarget.x) *
                    (entityPos.x - clearTarget.x) +
                (entityPos.y - clearTarget.y) *
                    (entityPos.y - clearTarget.y) +
                (entityPos.z - clearTarget.z) *
                    (entityPos.z - clearTarget.z);
            if (d2 >= 25.0f) {
                continue;
            }
            if (!LiesInsideBoundingBox(ped, clearTarget, *entity)) {
                continue;
            }
            float dist;
            if (GetIsLineOfSightClear(ped, clearTarget, *entity,
                                      dist)) {
                continue;
            }
            CVector dir(clearTarget.x - pedPos.x,
                        clearTarget.y - pedPos.y,
                        clearTarget.z - pedPos.z);
            dir.Normalise();
            const float back = dist + ms_fPedNominalRadius;
            clearTarget = CVector(clearTarget.x - dir.x * back,
                                  clearTarget.y - dir.y * back,
                                  clearTarget.z - dir.z * back);
        }
    }
    // Walk the target back towards the ped in nominal-radius
    // steps while the line crosses an odd number of surfaces
    // (TERAMATI), at most ms_fClearTargetSearchDistance worth.
    CVector step(pedPos.x - clearTarget.x, pedPos.y - clearTarget.y,
                 pedPos.z - clearTarget.z);
    step.Normalise();
    step = CVector(step.x * ms_fPedNominalRadius,
                   step.y * ms_fPedNominalRadius,
                   step.z * ms_fPedNominalRadius);
    const int32 maxSteps = static_cast<int32>(
        ms_fClearTargetSearchDistance / ms_fPedNominalRadius);
    for (int32 i = -1; i < maxSteps; i++) {
        const float d2 = (pedPos.x - clearTarget.x) *
                             (pedPos.x - clearTarget.x) +
                         (pedPos.y - clearTarget.y) *
                             (pedPos.y - clearTarget.y) +
                         (pedPos.z - clearTarget.z) *
                             (pedPos.z - clearTarget.z);
        if (d2 >= 25.0f) {
            break;
        }
        const float dot = (pedPos.x - clearTarget.x) * step.x +
                          (pedPos.y - clearTarget.y) * step.y +
                          (pedPos.z - clearTarget.z) * step.z;
        if (dot < 0.0f) {
            break;
        }
        CColPoint colPoint;
        CEntity* hit = nullptr;
        World_ProcessLineOfSight(pedPos, clearTarget, colPoint, hit,
                                 true, false, false, false, false,
                                 false, false, true);
        const int32 crossings = ms_iProcessLineNumCrossings;
        const int32 odd =
            crossings -
            ((crossings < 0 ? crossings + 1 : crossings) & ~1);
        if (odd != 1) {
            break;
        }
        clearTarget = CVector(clearTarget.x + step.x,
                              clearTarget.y + step.y,
                              clearTarget.z + step.z);
    }
}

// 0x5AA9E0. Returns true when the point is outside any box
// plane (TERAMATI; the name reads the other way).
bool CPedGeometryAnalyser::LiesInsideBoundingBox(const CPed& ped,
                                                 const CVector& vec,
                                                 CEntity& entity) {
    const CVector& entityPos = PosOf(entity);
    const float radius = ColModelOf(entity)->m_sphereBound.m_fRadius;
    const float d2 = (vec.x - entityPos.x) * (vec.x - entityPos.x) +
                     (vec.y - entityPos.y) * (vec.y - entityPos.y) +
                     (vec.z - entityPos.z) * (vec.z - entityPos.z);
    if (d2 >= radius * radius) {
        return false;
    }
    CVector corners[4];
    ComputeEntityBoundingBoxCornersUncached(PosOf(ped).z, entity,
                                            corners);
    CVector dirs[4];
    float planes[4];
    ComputeEntityBoundingBoxPlanesUncached(PosOf(ped).z, corners, dirs,
                                           planes);
    for (int i = 0; i < 4; i++) {
        if (Dot(dirs[i], vec) + planes[i] < 0.0f) {
            return true;
        }
    }
    return false;
}

// 0x5AAB3C.
int32 CPedGeometryAnalyser::ComputeBuildingHitPoints(
    const CVector& start, const CVector& end) {
    CColPoint colPoint;
    CEntity* hit = nullptr;
    World_ProcessLineOfSight(start, end, colPoint, hit, true, false,
                             false, false, false, false, false, true);
    return ms_iProcessLineNumCrossings;
}

// 0x5AAB90. Quirk (TERAMATI): 2D distance is compared against
// the sum of squared radii, not its square root.
bool CPedGeometryAnalyser::IsEntityBlockingTarget(CEntity* entity,
                                                  const CVector& target,
                                                  float radius) {
    const CVector& entityPos = PosOf(*entity);
    if (std::fabs(entityPos.z - target.z) > 3.0f) {
        return false;
    }
    const float sphereRadius =
        ColModelOf(*entity)->m_sphereBound.m_fRadius;
    const float dist2D =
        std::sqrt((entityPos.x - target.x) * (entityPos.x - target.x) +
                  (entityPos.y - target.y) * (entityPos.y - target.y));
    if (dist2D > sphereRadius * sphereRadius + radius * radius) {
        return false;
    }
    CVector corners[4];
    ComputeEntityBoundingBoxCornersUncached(target.z, *entity, corners);
    CVector dirs[4];
    float planes[4];
    ComputeEntityBoundingBoxPlanesUncached(target.z, corners, dirs,
                                           planes);
    for (int i = 0; i < 4; i++) {
        if (Dot(dirs[i], target) + planes[i] + radius * 0.5f > 0.0f) {
            return false;
        }
    }
    return true;
}
