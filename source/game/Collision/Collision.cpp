// CCollision — reimplemented from the arm64 disassembly of the
// locked target at 0x39C2C0..0x3A3C2C. Status: reversed, NOT yet
// verified on device. Quirks of the original are preserved and
// marked TERAMATI; anything not read from the binary is INFERENSI.

#include "Collision.h"

#include <cmath>
#include <cstring>
#include <new>

#include "ColModel.h"
#include "ColStore.h"

namespace {

float Dot(const CVector& a, const CVector& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}
CVector Sub(const CVector& a, const CVector& b) {
    return CVector(a.x - b.x, a.y - b.y, a.z - b.z);
}
CVector Add(const CVector& a, const CVector& b) {
    return CVector(a.x + b.x, a.y + b.y, a.z + b.z);
}
CVector Scale(const CVector& a, float s) {
    return CVector(a.x * s, a.y * s, a.z * s);
}
float LenSqr(const CVector& a) { return Dot(a, a); }
float Comp(const CVector& v, int axis) {
    return axis == 0 ? v.x : axis == 1 ? v.y : v.z;
}
void SetComp(CVector& v, int axis, float value) {
    if (axis == 0) v.x = value;
    else if (axis == 1) v.y = value;
    else v.z = value;
}

// Entity field access by offset (layout TERAMATI in this batch;
// names INFERENSI). CEntity itself is not reversed yet.
template <typename T>
T& At(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
uint8& EntFlags(CEntity* e) { return At<uint8>(e, 0x28); }       // bit0 collision, bit7 visible
int16& EntModelIndex(CEntity* e) { return At<int16>(e, 0x32); }
uint16& EntScanCode(CEntity* e) { return At<uint16>(e, 0x48); }
CMatrix*& EntMatrix(CEntity* e) { return At<CMatrix*>(e, 0x18); }
CVector& EntMoveSpeed(CEntity* e) { return At<CVector>(e, 0x68); }

CMatrix& EnsureMatrix(CEntity* e) {
    if (!EntMatrix(e)) {
        reinterpret_cast<CPlaceable*>(e)->AllocateMatrix();
        reinterpret_cast<CSimpleTransform*>(static_cast<char*>(
            static_cast<void*>(e)) + 0x8)
            ->UpdateMatrix(EntMatrix(e));
    }
    return *EntMatrix(e);
}

bool SurfaceFiltered(uint8 surface, bool seeThrough, bool shootThrough) {
    if (seeThrough && g_surfaceInfos.IsSeeThrough(surface)) return true;
    if (shootThrough && g_surfaceInfos.IsShootThrough(surface)) return true;
    return false;
}

void SetTriDataB(CColPoint& colPoint, const CColTriangle& triangle) {
    colPoint.m_dataB.m_nSurfaceType = triangle.m_nSurfaceType;
    colPoint.m_dataB.m_nPieceType = 0;
    colPoint.m_dataB.m_lighting = triangle.m_nLighting;
}

void StorePoly(CStoredCollPoly* storedPoly, const CVector* vertices,
               const CColTriangle& triangle) {
    if (!storedPoly) return;
    storedPoly->V1 = vertices[triangle.m_nIndex1];
    storedPoly->V2 = vertices[triangle.m_nIndex2];
    storedPoly->V3 = vertices[triangle.m_nIndex3];
    storedPoly->bValidPolyStored = true;
    storedPoly->lighting = triangle.m_nLighting;
}

// Closest point on a triangle to p (standard region test; the
// original unrolls the same regions via edge projections,
// TERAMATI structure, tie behaviour INFERENSI).
CVector ClosestPointOnTriangle(const CVector& p, const CVector& a,
                               const CVector& b, const CVector& c) {
    CVector ab = Sub(b, a), ac = Sub(c, a), ap = Sub(p, a);
    float d1 = Dot(ab, ap), d2 = Dot(ac, ap);
    if (d1 <= 0.0f && d2 <= 0.0f) return a;
    CVector bp = Sub(p, b);
    float d3 = Dot(ab, bp), d4 = Dot(ac, bp);
    if (d3 >= 0.0f && d4 <= d3) return b;
    float vc = d1 * d4 - d3 * d2;
    if (vc <= 0.0f && d1 >= 0.0f && d3 <= 0.0f)
        return Add(a, Scale(ab, d1 / (d1 - d3)));
    CVector cp = Sub(p, c);
    float d5 = Dot(ab, cp), d6 = Dot(ac, cp);
    if (d6 >= 0.0f && d5 <= d6) return c;
    float vb = d5 * d2 - d1 * d6;
    if (vb <= 0.0f && d2 >= 0.0f && d6 <= 0.0f)
        return Add(a, Scale(ac, d2 / (d2 - d6)));
    float va = d3 * d6 - d5 * d4;
    if (va <= 0.0f && (d4 - d3) >= 0.0f && (d5 - d6) >= 0.0f) {
        CVector bc = Sub(c, b);
        return Add(b, Scale(bc, (d4 - d3) / ((d4 - d3) + (d5 - d6))));
    }
    float denom = 1.0f / (va + vb + vc);
    return Add(a, Add(Scale(ab, vb * denom), Scale(ac, vc * denom)));
}

// The ProcessLine* functions zero only dataA surface+piece with a
// 16-bit store; the lighting byte keeps its previous value
// (TERAMATI strh wzr,[colPoint,#0x20] in ProcessLineSphere/Box/
// Triangle/VerticalLineTriangle). Writing all three bytes was the
// bulk of the round-1 line_sphere/line_triangle A/B failures: the
// sentinel lighting byte is visible whenever dataB's surface byte
// makes the containing float lane large.
void ClearDataA(CColPoint& colPoint) {
    colPoint.m_dataA.m_nSurfaceType = 0;
    colPoint.m_dataA.m_nPieceType = 0;
}

// Principal-axis projection crosses used by the line/triangle
// functions (TERAMATI switch on plane axis 0..5 in
// Test/ProcessLineTriangle, ProcessVerticalLineTriangle and
// IsStoredPolyStillValidVerticalLine): axis pairs (y,z), (z,x),
// (x,y); odd axes swap the b/c roles. Inside is cross[0] >= 0,
// cross[1] <= 0, cross[2] >= 0; callers apply the exact branch
// senses of their original (they differ only for NaN crosses).
// This replaces a barycentric test, which disagrees with the
// original for off-plane/degenerate projections.
void TriangleAxisCrosses(const CVector& p, const CVector& a,
                         const CVector& b, const CVector& c, int axis,
                         float cross[3]) {
    const int u = (axis / 2 + 1) % 3;
    const int v = (axis / 2 + 2) % 3;
    const CVector& bb = (axis & 1) ? c : b;
    const CVector& cc = (axis & 1) ? b : c;
    const float pu = Comp(p, u), pv = Comp(p, v);
    const float au = Comp(a, u), av = Comp(a, v);
    const float bu = Comp(bb, u), bv = Comp(bb, v);
    const float cu = Comp(cc, u), cv = Comp(cc, v);
    cross[0] = std::fma(pv - av, cu - au, -((pu - au) * (cv - av)));
    cross[1] = std::fma(pv - av, bu - au, -((pu - au) * (bv - av)));
    cross[2] = std::fma(pv - cv, bu - cu, -((pu - cu) * (bv - cv)));
}

}  // namespace

bool CCollision::bCamCollideWithVehicles = true;
bool CCollision::bCamCollideWithObjects = true;
bool CCollision::bCamCollideWithBuildings = true;
bool CCollision::bCamCollideWithPeds = true;
float CCollision::relVelCamCollisionVehiclesSqr = 0.01f;
uint32 CCollision::ms_iProcessLineNumCrossings = 0;
CLinkList<CCollisionData*> CCollision::ms_colModelCache;
eLevelName CCollision::ms_collisionInMemory = LEVEL_GENERIC;

CColCacheEntry* gpColCache = nullptr;
CColCacheEntry* gpColCache2 = nullptr;
int32 gNumColCacheEntries = 0;
int32 gNumEntitiesSetInvisible = 0;
CEntity** gpMadeInvisibleEntities = nullptr;
int32 gnLeft = 0;
int32 gnBottom = 0;
int32 gnRight = 0;
int32 gnTop = 0;
bool gbTryDoubleSidedCollision = false;
float gLimitPrecisionOfBinarySearch = 0.001f;
float gPedCylinderWidth = 1.0f;
float gLastRadiusUsedInCollisionPreventionOfCamera = 0.0f;

// 0x39C2C0. 48 free links; the free list is built so the first
// link handed out is store[0] (TERAMATI loop order).
void CCollision::Init() {
    auto& cache = ms_colModelCache;
    cache.m_pStore = new CLink<CCollisionData*>[48];
    cache.m_firstLink.m_pPrev = &cache.m_firstLink;
    cache.m_firstLink.m_pNext = &cache.m_lastLink;
    cache.m_lastLink.m_pPrev = &cache.m_firstLink;
    cache.m_lastLink.m_pNext = &cache.m_lastLink;
    cache.m_firstFreeLink.m_pPrev = &cache.m_firstFreeLink;
    cache.m_firstFreeLink.m_pNext = &cache.m_lastFreeLink;
    cache.m_lastFreeLink.m_pPrev = &cache.m_firstFreeLink;
    cache.m_lastFreeLink.m_pNext = &cache.m_lastFreeLink;
    for (int i = 47; i >= 0; --i)
        cache.InsertFreeLink(&cache.m_pStore[i]);
    ms_collisionInMemory = LEVEL_GENERIC;
    CColStore::Initialise();
}

// 0x39C374. Walks the used list tail-to-head; sentinel links are
// not cleaned up (TERAMATI quirk).
void CCollision::Shutdown() {
    auto& cache = ms_colModelCache;
    for (auto* link = cache.m_lastLink.m_pPrev; link != &cache.m_firstLink;
         link = link->m_pPrev) {
        if (link->item) link->item->RemoveTrianglePlanes();
    }
    if (cache.m_pStore) delete[] cache.m_pStore;
    cache.m_pStore = nullptr;
    CColStore::Shutdown();
}

// 0x39C3D8: bare ret.
void CCollision::Update() {}

// 0x39C3DC. Camera position at TheCamera+0x9A0 (TERAMATI offset,
// field name INFERENSI).
void CCollision::SortOutCollisionAfterLoad() {
    CVector pos = At<CVector>(&TheCamera, 0x9A0);
    CColStore::LoadCollision(pos, false);
    CStreaming::LoadAllRequestedModels(false);
}

// 0x39C40C. model itself is not null-checked (TERAMATI).
void CCollision::CalculateTrianglePlanes(CColModel* model) {
    if (model->m_pColData) CalculateTrianglePlanes(model->m_pColData);
}

// 0x39C41C. LRU cache of at most 48 models with triangle planes:
// a hit moves the link to the head of the used list; on a full
// cache the tail entry's planes are removed and its link reused.
void CCollision::CalculateTrianglePlanes(CCollisionData* data) {
    if (data->m_nNoOfTriangles == 0) return;
    auto& cache = ms_colModelCache;
    if (data->m_pTrianglePlaneArray) {
        auto* link = data->GetLinkPtr();
        CLinkList<CCollisionData*>::RemoveLink(link);
        cache.InsertLink(link);
        return;
    }
    CLink<CCollisionData*>* link;
    if (cache.m_firstFreeLink.m_pNext != &cache.m_lastFreeLink) {
        link = cache.m_firstFreeLink.m_pNext;
        CLinkList<CCollisionData*>::RemoveLink(link);
    } else {
        link = cache.m_lastLink.m_pPrev;
        if (link == &cache.m_firstLink) {
            // No links at all: planes are calculated but no link
            // is stored (TERAMATI).
            data->CalculateTrianglePlanes();
            data->SetLinkPtr(nullptr);
            return;
        }
        link->item->RemoveTrianglePlanes();
        CLinkList<CCollisionData*>::RemoveLink(link);
    }
    link->item = data;
    cache.InsertLink(link);
    data->CalculateTrianglePlanes();
    data->SetLinkPtr(link);
}

// 0x39C564 / 0x39C5D8. The link's item is not cleared when it
// moves to the free list (TERAMATI quirk).
void CCollision::RemoveTrianglePlanes(CColModel* model) {
    if (model->m_pColData && model->m_pColData->m_pTrianglePlaneArray)
        RemoveTrianglePlanes(model->m_pColData);
}

void CCollision::RemoveTrianglePlanes(CCollisionData* data) {
    if (!data->m_pTrianglePlaneArray) return;
    auto* link = data->GetLinkPtr();
    CLinkList<CCollisionData*>::RemoveLink(link);
    ms_colModelCache.InsertFreeLink(link);
    data->RemoveTrianglePlanes();
}

// 0x39C648. Strict <: exactly touching is false (TERAMATI).
bool CCollision::TestSphereSphere(const CColSphere& a, const CColSphere& b) {
    float r = a.m_fRadius + b.m_fRadius;
    return LenSqr(Sub(a.m_vecCentre, b.m_vecCentre)) < r * r;
}

// 0x39C68C.
bool CCollision::ProcessSphereSphere(const CColSphere& a, const CColSphere& b,
                                     CColPoint& colPoint, float& distSq) {
    CVector delta = Sub(a.m_vecCentre, b.m_vecCentre);
    float dist = std::sqrt(LenSqr(delta)) - b.m_fRadius;
    float clamped = dist > 0.0f ? dist : 0.0f;
    if (clamped >= a.m_fRadius) return false;
    if (clamped * clamped >= distSq) return false;
    delta.Normalise();  // zero delta -> normal (1,0,0), quirk kept
    colPoint.m_vecPosition = Sub(a.m_vecCentre, Scale(delta, clamped));
    colPoint.m_vecNormal = delta;
    colPoint.m_dataA = a.m_data;
    colPoint.m_dataB = b.m_data;
    colPoint.m_fDepth = a.m_fRadius - dist;  // unclamped dist
    distSq = clamped * clamped;
    return true;
}

// 0x39C7A4 (free helper). Only position/normal/depth are written.
void CalculateColPointInsideBox(const CBox& box, const CVector& point,
                                CColPoint& colPoint) {
    colPoint.m_vecPosition = point;
    CVector centre = Scale(Add(box.m_vecMin, box.m_vecMax), 0.5f);
    float dist[3];
    for (int i = 0; i < 3; ++i) {
        dist[i] = Comp(point, i) > Comp(centre, i)
                      ? Comp(box.m_vecMax, i) - Comp(point, i)
                      : Comp(point, i) - Comp(box.m_vecMin, i);
    }
    // Tie-breaking falls through to the later axis (TERAMATI).
    int axis = 2;
    if (dist[0] < dist[1] && dist[0] < dist[2]) axis = 0;
    else if (dist[1] < dist[0] && dist[1] < dist[2]) axis = 1;
    colPoint.m_vecNormal = CVector(0.0f, 0.0f, 0.0f);
    SetComp(colPoint.m_vecNormal, axis,
            Comp(point, axis) > Comp(centre, axis) ? 1.0f : -1.0f);
    colPoint.m_fDepth = dist[axis];
}

// 0x39C8B8. AABB overlap only, not an exact sphere/box test
// (TERAMATI quirk: box corners can false-positive).
bool CCollision::TestSphereBox(const CSphere& sphere, const CBox& box) {
    for (int i = 0; i < 3; ++i) {
        float c = Comp(sphere.m_vecCentre, i);
        if (c + sphere.m_fRadius < Comp(box.m_vecMin, i)) return false;
        if (c - sphere.m_fRadius > Comp(box.m_vecMax, i)) return false;
    }
    return true;
}

// 0x39C960.
bool CCollision::ProcessSphereBox(const CColSphere& sphere,
                                  const CColBox& box, CColPoint& colPoint,
                                  float& distSq) {
    if (!TestSphereBox(sphere, box)) return false;
    CVector closest;
    bool inside = true;
    for (int i = 0; i < 3; ++i) {
        float c = Comp(sphere.m_vecCentre, i);
        float lo = Comp(box.m_vecMin, i), hi = Comp(box.m_vecMax, i);
        SetComp(closest, i, c < lo ? lo : c > hi ? hi : c);
        if (c < lo || c > hi) inside = false;
    }
    if (inside) {
        // No comparison against the previous best (TERAMATI quirk).
        CalculateColPointInsideBox(box, sphere.m_vecCentre, colPoint);
        colPoint.m_fDepth += sphere.m_fRadius;
        colPoint.m_vecPosition = Sub(
            colPoint.m_vecPosition,
            Scale(colPoint.m_vecNormal, sphere.m_fRadius));
        colPoint.m_dataA = sphere.m_data;
        colPoint.m_dataB = box.m_data;
        distSq = 0.0f;
        return true;
    }
    CVector delta = Sub(sphere.m_vecCentre, closest);
    float d2 = LenSqr(delta);
    if (d2 >= distSq) return false;
    float dist = std::sqrt(d2);
    if (dist > sphere.m_fRadius) return false;  // == accepted
    colPoint.m_vecPosition = closest;
    colPoint.m_vecNormal = Scale(delta, 1.0f / dist);
    colPoint.m_dataA = sphere.m_data;
    colPoint.m_dataB = box.m_data;
    colPoint.m_fDepth = sphere.m_fRadius - dist;
    distSq = d2;
    return true;
}

// 0x39CD88. Non-static, this ignored (TERAMATI). Barycentric
// products without division: denom*v >= 0, denom*w >= 0,
// denom*(v+w) <= denom, with y,x,z fmadd dot grouping. A
// degenerate triangle (all products 0) therefore returns true,
// unlike a divided barycentric test (device round 1).
bool CCollision::PointInTriangle(const CVector& point,
                                 const CVector* vertices) {
    const CVector& a = vertices[0];
    const CVector e1 = Sub(vertices[1], a);
    const CVector e2 = Sub(vertices[2], a);
    const CVector ap = Sub(point, a);
    auto dot = [](const CVector& x, const CVector& y) {
        return std::fma(x.z, y.z, std::fma(x.x, y.x, x.y * y.y));
    };
    const float d00 = dot(e1, e1), d01 = dot(e1, e2), d11 = dot(e2, e2);
    const float d20 = dot(ap, e1), d21 = dot(ap, e2);
    const float s5 = std::fma(d11, d20, -(d01 * d21));
    const float s1 = std::fma(d00, d21, -(d01 * d20));
    const float denom = std::fma(d00, d11, -(d01 * d01));
    return s5 >= 0.0f && s1 >= 0.0f && s5 + s1 <= denom;
}

// 0x39CE4C. The plane argument is not used; the normal is
// recomputed with CrossProduct (TERAMATI). Equivalent to a
// closest-point distance test with equality accepted.
bool CCollision::TestSphereTriangle(const CColSphere& sphere,
                                    const CVector* vertices,
                                    const CColTriangle& triangle,
                                    const CColTrianglePlane& plane) {
    (void)plane;
    CVector a = vertices[triangle.m_nIndex1];
    CVector b = vertices[triangle.m_nIndex2];
    CVector c = vertices[triangle.m_nIndex3];
    CVector closest = ClosestPointOnTriangle(sphere.m_vecCentre, a, b, c);
    return LenSqr(Sub(sphere.m_vecCentre, closest)) <=
           sphere.m_fRadius * sphere.m_fRadius;
}

// 0x39D164. Region logic transcribed from the disassembly: the
// original projects onto edge AB (unitAB + cross1 = unitAB x
// normal) and counts how many of three edge expressions are
// >= 0; it is NOT a generic closest-point test (A/B r2: 23
// failures, distSq larger in the original). Count decode
// TERAMATI (cset/csinc/csel @0x39D338): count starts at
// e1 >= 0 ? 2 : 1, e2 < 0 replaces it with (e1 >= 0 ? 1 : 0),
// then += (e3 >= 0). NaN expressions take the false/lt senses,
// so a degenerate triangle (lenAB = 0) lands in count 0.
bool CCollision::ProcessSphereTriangle(const CColSphere& sphere,
                                       const CVector* vertices,
                                       const CColTriangle& triangle,
                                       const CColTrianglePlane& plane,
                                       CColPoint& colPoint, float& distSq) {
    const CVector& centre = sphere.m_vecCentre;
    const CVector& normal = plane.m_compressedNormal;
    // fmadd grouping TERAMATI: ((cx*nx) + (cy*ny)) + (cz*nz).
    float signedDist =
        std::fma(centre.x, normal.x, centre.y * normal.y) +
        centre.z * normal.z - plane.m_compressedNormalOffset;
    if (std::fabs(signedDist) > sphere.m_fRadius) return false;
    if (signedDist * signedDist > distSq) return false;  // > not >=
    CVector a = vertices[triangle.m_nIndex1];
    CVector b = vertices[triangle.m_nIndex2];
    CVector c = vertices[triangle.m_nIndex3];
    CVector ab = Sub(b, a);
    // fmadd chain y, x, z (TERAMATI @0x39D26C).
    float lenAB = std::sqrt(std::fma(
        ab.z, ab.z, std::fma(ab.x, ab.x, ab.y * ab.y)));
    float invLen = 1.0f / lenAB;
    CVector unitAB(ab.x * invLen, ab.y * invLen, ab.z * invLen);
    CVector cross1 = CrossProduct(unitAB, normal);
    CVector ac = Sub(c, a);
    CVector dCentre = Sub(centre, a);
    // Dot grouping TERAMATI: ((y) + (x)) + (z) via fmadd.
    auto dotYXZ = [](const CVector& u, const CVector& v) {
        return std::fma(u.z, v.z, std::fma(u.x, v.x, u.y * v.y));
    };
    float s20 = dotYXZ(ac, cross1);
    float s24 = dotYXZ(ac, unitAB);
    float projAB = dotYXZ(dCentre, unitAB);
    float sideAB = dotYXZ(dCentre, cross1);
    float e1 = lenAB * sideAB;
    float e2 = s20 * projAB - s24 * sideAB;
    // fnmsub: (s24-len)*side - rounded(s20*(proj-len)).
    float e3 = std::fma(s24 - lenAB, sideAB,
                        -(s20 * (projAB - lenAB)));
    int count = e1 >= 0.0f ? 2 : 1;
    if (e2 < 0.0f) count = e1 >= 0.0f ? 1 : 0;
    if (e3 >= 0.0f) ++count;
    CVector closest;
    float dist;
    auto vertexDist = [&](const CVector& v) {
        CVector d = Sub(centre, v);
        return std::sqrt(std::fma(
            d.z, d.z, std::fma(d.x, d.x, d.y * d.y)));
    };
    if (count == 3) {
        // Interior: projection of centre onto the plane (fmsub).
        closest = CVector(
            std::fma(-signedDist, normal.x, centre.x),
            std::fma(-signedDist, normal.y, centre.y),
            std::fma(-signedDist, normal.z, centre.z));
        dist = std::fabs(signedDist);
    } else if (count == 1) {
        if (e1 >= 0.0f) {
            closest = c;
        } else if (e2 >= 0.0f) {
            closest = b;
        } else {
            closest = a;
        }
        dist = vertexDist(closest);
    } else if (count == 2 && e1 < 0.0f) {
        // Edge AB; t in the original's (len*proj)/(len*len) form.
        float t = (lenAB * projAB) / (lenAB * lenAB);
        if (t <= 0.0f) {
            closest = a;
            dist = vertexDist(a);
        } else if (t >= 1.0f) {
            closest = b;
            dist = vertexDist(b);
        } else {
            float perp = e1 / lenAB;
            dist = std::sqrt(std::fma(perp, perp,
                                      signedDist * signedDist));
            closest = CVector(std::fma(ab.x, t, a.x),
                              std::fma(ab.y, t, a.y),
                              std::fma(ab.z, t, a.z));
        }
    } else if (count == 2 && e2 < 0.0f) {
        // Edge AC.
        float denom = std::fma(s24, s24, s20 * s20);
        float t = std::fma(s24, projAB, s20 * sideAB) / denom;
        if (t <= 0.0f) {
            closest = a;
            dist = vertexDist(a);
        } else if (t >= 1.0f) {
            closest = c;
            dist = vertexDist(c);
        } else {
            float perp = -e2 / std::sqrt(denom);
            dist = std::sqrt(std::fma(perp, perp,
                                      signedDist * signedDist));
            closest = CVector(std::fma(ac.x, t, a.x),
                              std::fma(ac.y, t, a.y),
                              std::fma(ac.z, t, a.z));
        }
    } else if (count == 2) {
        // Edge BC.
        float denom = std::fma(s20, s20,
                               (s24 - lenAB) * (s24 - lenAB));
        float t = std::fma(s20, sideAB,
                           (s24 - lenAB) * (projAB - lenAB)) /
                  denom;
        if (t <= 0.0f) {
            closest = b;
            dist = vertexDist(b);
        } else if (t >= 1.0f) {
            closest = c;
            dist = vertexDist(c);
        } else {
            float perp = e3 / std::sqrt(denom);
            dist = std::sqrt(std::fma(perp, perp,
                                      signedDist * signedDist));
            CVector bc = Sub(c, b);
            closest = CVector(std::fma(bc.x, t, b.x),
                              std::fma(bc.y, t, b.y),
                              std::fma(bc.z, t, b.z));
        }
    } else {
        // Count 0 quirk (TERAMATI @0x39D408): dist = incoming
        // distSq and closest keeps leftover registers
        // (c.y, a.y, a.z); the gates below normally reject it.
        closest = CVector(c.y, a.y, a.z);
        dist = distSq;
    }
    if (dist >= sphere.m_fRadius) return false;
    if (dist * dist >= distSq) return false;
    CVector outNormal = Sub(sphere.m_vecCentre, closest);
    outNormal.Normalise();
    colPoint.m_vecPosition = closest;
    colPoint.m_vecNormal = outNormal;
    colPoint.m_dataA = sphere.m_data;
    // Unlike the line/triangle functions, the original does not
    // write dataB lighting here (TERAMATI: surface + piece=0 only);
    // the previous byte survives.
    colPoint.m_dataB.m_nSurfaceType = triangle.m_nSurfaceType;
    colPoint.m_dataB.m_nPieceType = 0;
    colPoint.m_fDepth = sphere.m_fRadius - dist;
    distSq = dist * dist;
    return true;
}

// 0x39D5C4. Only the near root is checked: a segment starting
// inside the sphere can return false (TERAMATI quirk).
bool CCollision::TestLineSphere(const CColLine& line,
                                const CColSphere& sphere) {
    CVector dir = Sub(line.m_vecEnd, line.m_vecStart);
    CVector toCentre = Sub(sphere.m_vecCentre, line.m_vecStart);
    float a = LenSqr(dir);
    if (std::sqrt(a) < 1e-6f)
        return LenSqr(toCentre) <= sphere.m_fRadius * sphere.m_fRadius;
    float b = Dot(dir, toCentre);
    float c = LenSqr(toCentre) - sphere.m_fRadius * sphere.m_fRadius;
    float disc = b * b - a * c;
    if (disc < 0.0f) return false;
    float t = (b - std::sqrt(disc)) / a;
    return t >= 0.0f && t <= 1.0f;
}

namespace {
float DistToLineSqrImpl(const CVector& start, const CVector& end,
                        const CVector& point, bool mathematical) {
    CVector seg = Sub(end, start);
    CVector toPoint = Sub(point, start);
    float segLenSqr = LenSqr(seg);
    float proj = Dot(toPoint, seg);
    if (!mathematical) {
        if (proj <= 0.0f) return LenSqr(toPoint);
        if (proj >= segLenSqr) return LenSqr(Sub(point, end));
    }
    float result = LenSqr(toPoint) - proj * proj / segLenSqr;
    return result > 0.0f ? result : 0.0f;
}
}  // namespace

// 0x39D6D0 / 0x39D784 / 0x39D830.
float CCollision::DistToLine(const CVector* start, const CVector* end,
                             const CVector* point) {
    return std::sqrt(DistToLineSqrImpl(*start, *end, *point, false));
}
float CCollision::DistToLineSqr(const CVector* start, const CVector* end,
                                const CVector* point) {
    return DistToLineSqrImpl(*start, *end, *point, false);
}
float CCollision::DistToMathematicalLine(const CVector* start,
                                         const CVector* end,
                                         const CVector* point) {
    return std::sqrt(DistToLineSqrImpl(*start, *end, *point, true));
}

// 0x39D8A4 / 0x39D8D4. Direction assumed unit (TERAMATI).
float CCollision::DistToMathematicalLine2D(float x1, float y1, float dirX,
                                           float dirY, float x2, float y2) {
    float dx = x2 - x1, dy = y2 - y1;
    float along = dx * dirX + dy * dirY;
    float result = dx * dx + dy * dy - along * along;
    return std::sqrt(result > 0.0f ? result : 0.0f);
}
float CCollision::DistAlongLine2D(float x1, float y1, float dirX, float dirY,
                                  float x2, float y2) {
    return (x2 - x1) * dirX + (y2 - y1) * dirY;
}

// 0x39D8E8. Depth is not written; crossings += 2 (TERAMATI).
bool CCollision::ProcessLineSphere(const CColLine& line,
                                   const CColSphere& sphere,
                                   CColPoint& colPoint, float& dist) {
    CVector dir = Sub(line.m_vecEnd, line.m_vecStart);
    CVector toCentre = Sub(sphere.m_vecCentre, line.m_vecStart);
    float a = LenSqr(dir);
    float b = Dot(dir, toCentre);
    float c = LenSqr(toCentre) - sphere.m_fRadius * sphere.m_fRadius;
    float disc = b * b - a * c;
    if (!(disc >= 0.0f)) return false; // b.ge: NaN disc is a miss
    float t = (b - std::sqrt(disc)) / a;
    if (t > 1.0f || t < 0.0f || t >= dist) return false;
    colPoint.m_vecPosition = Add(line.m_vecStart, Scale(dir, t));
    CVector normal = Sub(colPoint.m_vecPosition, sphere.m_vecCentre);
    normal.Normalise();
    colPoint.m_vecNormal = normal;
    ClearDataA(colPoint);
    colPoint.m_dataB = sphere.m_data;
    dist = t;
    ms_iProcessLineNumCrossings += 2;
    return true;
}

// 0x39DA3C. Cohen-Sutherland style slab test; the intersection
// point must be strictly inside on the other two axes, so a line
// merely touching an edge/corner can return false (TERAMATI).
bool CCollision::TestLineBox_DW(const CColLine& line, const CBox& box) {
    auto outcode = [&box](const CVector& p) {
        int code = 0;
        for (int i = 0; i < 3; ++i) {
            if (Comp(p, i) < Comp(box.m_vecMin, i)) code |= 1 << (i * 2);
            if (Comp(p, i) > Comp(box.m_vecMax, i)) code |= 2 << (i * 2);
        }
        return code;
    };
    int outStart = outcode(line.m_vecStart);
    int outEnd = outcode(line.m_vecEnd);
    if (outStart & outEnd) return false;
    if (!(outStart | outEnd)) return true;
    CVector dir = Sub(line.m_vecEnd, line.m_vecStart);
    for (int axis = 0; axis < 3; ++axis) {
        for (int side = 0; side < 2; ++side) {
            int bit = (side ? 2 : 1) << (axis * 2);
            if (!((outStart | outEnd) & bit)) continue;
            float plane = side ? Comp(box.m_vecMax, axis)
                               : Comp(box.m_vecMin, axis);
            float denom = Comp(dir, axis);
            if (denom == 0.0f) continue;
            float t = (plane - Comp(line.m_vecStart, axis)) / denom;
            CVector hit = Add(line.m_vecStart, Scale(dir, t));
            bool inside = true;
            for (int i = 0; i < 3; ++i) {
                if (i == axis) continue;
                if (Comp(hit, i) <= Comp(box.m_vecMin, i) ||
                    Comp(hit, i) >= Comp(box.m_vecMax, i))
                    inside = false;
            }
            if (inside) return true;
        }
    }
    return false;
}

// 0x39DCDC: tail branch to TestLineBox_DW.
bool CCollision::TestLineBox(const CColLine& line, const CBox& box) {
    return TestLineBox_DW(line, box);
}

// 0x39DCE0. Only the start x/y are checked (TERAMATI).
bool CCollision::TestVerticalLineBox(const CColLine& line, const CBox& box) {
    if (line.m_vecStart.x <= box.m_vecMin.x ||
        line.m_vecStart.x >= box.m_vecMax.x)
        return false;
    if (line.m_vecStart.y <= box.m_vecMin.y ||
        line.m_vecStart.y >= box.m_vecMax.y)
        return false;
    float lo = line.m_vecStart.z < line.m_vecEnd.z ? line.m_vecStart.z
                                                   : line.m_vecEnd.z;
    float hi = line.m_vecStart.z > line.m_vecEnd.z ? line.m_vecStart.z
                                                   : line.m_vecEnd.z;
    return lo <= box.m_vecMax.z && hi >= box.m_vecMin.z;
}

// 0x39DD7C. Depth is not written on the plane path (TERAMATI).
bool CCollision::ProcessLineBox(const CColLine& line, const CColBox& box,
                                CColPoint& colPoint, float& dist) {
    auto strictlyInside = [&box](const CVector& p) {
        for (int i = 0; i < 3; ++i)
            if (Comp(p, i) <= Comp(box.m_vecMin, i) ||
                Comp(p, i) >= Comp(box.m_vecMax, i))
                return false;
        return true;
    };
    auto insideInclusive = [&box](const CVector& p) {
        for (int i = 0; i < 3; ++i)
            if (Comp(p, i) < Comp(box.m_vecMin, i) ||
                Comp(p, i) > Comp(box.m_vecMax, i))
                return false;
        return true;
    };
    if (strictlyInside(line.m_vecStart)) {
        if (!insideInclusive(line.m_vecEnd))
            ms_iProcessLineNumCrossings += 1;
        CalculateColPointInsideBox(box, line.m_vecStart, colPoint);
        ClearDataA(colPoint);
        colPoint.m_dataB = box.m_data;
        dist = 0.0f;
        return true;
    }
    float bestT = 1.0f;
    CVector bestPos, bestNormal;
    for (int axis = 0; axis < 3; ++axis) {
        for (int side = 0; side < 2; ++side) {
            float plane = side ? Comp(box.m_vecMax, axis)
                               : Comp(box.m_vecMin, axis);
            float s = Comp(line.m_vecStart, axis) - plane;
            float e = Comp(line.m_vecEnd, axis) - plane;
            if (s * e >= 0.0f) continue;
            float t = s / (s - e);
            if (t >= bestT) continue;
            CVector hit = Add(line.m_vecStart,
                              Scale(Sub(line.m_vecEnd, line.m_vecStart), t));
            bool inside = true;
            for (int i = 0; i < 3; ++i) {
                if (i == axis) continue;
                if (Comp(hit, i) <= Comp(box.m_vecMin, i) ||
                    Comp(hit, i) >= Comp(box.m_vecMax, i))
                    inside = false;
            }
            if (!inside) continue;
            bestT = t;
            bestPos = hit;
            bestNormal = CVector(0.0f, 0.0f, 0.0f);
            SetComp(bestNormal, axis, side ? 1.0f : -1.0f);
        }
    }
    if (bestT >= dist) return false;
    colPoint.m_vecPosition = bestPos;
    colPoint.m_vecNormal = bestNormal;
    ClearDataA(colPoint);
    colPoint.m_dataB = box.m_data;
    dist = bestT;
    ms_iProcessLineNumCrossings += insideInclusive(line.m_vecEnd) ? 1 : 2;
    return true;
}

// 0x39E2BC. Parameters are point+direction, NOT two endpoints
// (TERAMATI disasm): segments are (x1,y1)+t*(dir1x,dir1y) and
// (x3,y3)+t*(dir2x,dir2y). Collinear/touching counts as
// intersecting; NaN products take the b.le/cset-le senses.
bool CCollision::Test2DLineAgainst2DLine(float x1, float y1,
                                         float dir1x, float dir1y,
                                         float x3, float y3,
                                         float dir2x, float dir2y) {
    // cross(dir, p) in the original's fnmsub form.
    auto cross = [](float dx, float dy, float px, float py) {
        return std::fma(py, dx, -(px * dy));
    };
    float a = cross(dir1x, dir1y, x3 - x1, y3 - y1);
    float b = cross(dir1x, dir1y, x3 - x1 + dir2x,
                    y3 - y1 + dir2y);
    if (a * b > 0.0f) return false;
    float c = cross(dir2x, dir2y, x1 - x3, y1 - y3);
    float d = cross(dir2x, dir2y, x1 - x3 + dir1x,
                    y1 - y3 + dir1y);
    return c * d <= 0.0f;
}

// 0x39E320 (free function). The disc path returns false even on
// success (TERAMATI quirk). Value is pos.z + sqrt(radius^2 - dy^2
// - dx^2) (fnmsub/fmsub at 0x39E3DC; an earlier reading had the
// signs flipped, which the device A/B caught: sqrt(26) vs the
// original sqrt(24) for dx=1, dy=0, radius=5). Gate branch senses
// are the original's: NaN dot/thickness enters the disc path,
// NaN depth falls through to false.
bool ProcessDiscCollision(CColPoint& pointA, const CMatrix& matrix,
                          const CColDisk& disk, CColPoint& pointB,
                          bool& found, float& dist, CColPoint& pointC) {
    CVector pos = matrix * pointA.m_vecPosition;
    CVector normal = Multiply3x3(matrix, pointA.m_vecNormal);
    if (!(std::fabs(Dot(normal, disk.m_vecThickness)) >= 0.77f) &&
        !(std::fabs(Dot(Sub(pos, disk.m_vecCentre), disk.m_vecThickness)) >=
          disk.m_fThickness)) {
        float dx = pos.x - disk.m_vecCentre.x;
        float dy = pos.y - disk.m_vecCentre.y;
        float value = pos.z + std::sqrt(std::fma(
                          -dx, dx,
                          std::fma(disk.m_fRadius, disk.m_fRadius,
                                   -(dy * dy))));
        if (value < dist) return false;
        found = true;
        dist = value;
        pointC = pointA;
        pointC.m_fDepth = pointA.m_fDepth;
        return false;
    }
    if (disk.m_data.m_nPieceType > 0x10) return false;
    if (!(pointA.m_fDepth > pointB.m_fDepth)) return false;
    pointB = pointA;
    pointB.m_fDepth = pointA.m_fDepth;
    pointB.m_dataB.m_nSurfaceType = 0x3C;
    return true;
}

namespace {
// Shared line/triangle plane crossing (TERAMATI grouping):
// start/end signed distances gate on their product, then
// t = (offset - dot(start, n)) / dot(dir, n) with the numerator
// accumulated as ((offset - nx*sx) - ny*sy) - nz*sz. The vertical
// variant divides by nz*dir.z only (see below).
bool LineTriangleT(const CColLine& line, const CColTrianglePlane& plane,
                   bool vertical, float& t, CVector& hit) {
    const CVector& n = plane.m_compressedNormal;
    const CVector& s = line.m_vecStart;
    const CVector& e = line.m_vecEnd;
    const float startDist =
        (n.x * s.x + n.y * s.y) + n.z * s.z -
        plane.m_compressedNormalOffset;
    const float endDist =
        std::fma(n.z, e.z, std::fma(n.x, e.x, n.y * e.y)) -
        plane.m_compressedNormalOffset;
    if (startDist * endDist > 0.0f) return false;
    const CVector dir = Sub(e, s);
    const float numerator =
        ((plane.m_compressedNormalOffset - n.x * s.x) - n.y * s.y) -
        n.z * s.z;
    const float denom =
        vertical ? n.z * dir.z
                 : std::fma(n.z, dir.z, std::fma(n.x, dir.x, n.y * dir.y));
    t = numerator / denom;
    hit = CVector(std::fma(dir.x, t, s.x), std::fma(dir.y, t, s.y),
                  std::fma(dir.z, t, s.z));
    return true;
}
}  // namespace

// 0x39E488.
bool CCollision::TestLineTriangle(const CColLine& line,
                                  const CVector* vertices,
                                  const CColTriangle& triangle,
                                  const CColTrianglePlane& plane) {
    float t;
    CVector hit;
    if (!LineTriangleT(line, plane, false, t, hit)) return false;
    float cross[3];
    TriangleAxisCrosses(hit, vertices[triangle.m_nIndex1],
                        vertices[triangle.m_nIndex2],
                        vertices[triangle.m_nIndex3],
                        plane.m_nPrincipalAxis, cross);
    return cross[0] >= 0.0f && cross[1] <= 0.0f && cross[2] >= 0.0f;
}

// 0x39E6BC. Depth is not written (TERAMATI). No t < 0 check in the
// original; the dist gate runs after the crosses.
bool CCollision::ProcessLineTriangle(const CColLine& line,
                                     const CVector* vertices,
                                     const CColTriangle& triangle,
                                     const CColTrianglePlane& plane,
                                     CColPoint& colPoint, float& dist,
                                     CStoredCollPoly* storedPoly) {
    float t;
    CVector hit;
    if (!LineTriangleT(line, plane, false, t, hit)) return false;
    float cross[3];
    TriangleAxisCrosses(hit, vertices[triangle.m_nIndex1],
                        vertices[triangle.m_nIndex2],
                        vertices[triangle.m_nIndex3],
                        plane.m_nPrincipalAxis, cross);
    if (!(cross[0] >= 0.0f) || cross[1] > 0.0f || cross[2] < 0.0f)
        return false;
    if (t >= dist) return false;
    colPoint.m_vecPosition = hit;
    colPoint.m_vecNormal = plane.m_compressedNormal;
    ClearDataA(colPoint);
    SetTriDataB(colPoint, triangle);
    StorePoly(storedPoly, vertices, triangle);
    dist = t;
    return true;
}

// 0x39E998.
bool CCollision::TestLineOfSight(const CColLine& line, const CMatrix& matrix,
                                 CColModel& model, bool bSeeThrough,
                                 bool bShootThrough) {
    CCollisionData* data = model.m_pColData;
    if (!data) return false;
    static CMatrix matTransform;  // 0x972F30
    Invert(matrix, matTransform);
    CColLine local(matTransform * line.m_vecStart,
                   matTransform * line.m_vecEnd);
    if (!TestLineBox_DW(local, model.m_boxBound)) return false;
    for (int i = 0; i < data->m_nNoOfSpheres; ++i) {
        const CColSphere& s = data->m_pSphereArray[i];
        if (SurfaceFiltered(s.m_data.m_nSurfaceType, bSeeThrough,
                            bShootThrough))
            continue;
        if (TestLineSphere(local, s)) return true;
    }
    for (int i = 0; i < data->m_nNoOfBoxes; ++i) {
        const CColBox& b = data->m_pBoxArray[i];
        if (SurfaceFiltered(b.m_data.m_nSurfaceType, bSeeThrough,
                            bShootThrough))
            continue;
        if (TestLineBox_DW(local, b)) return true;
    }
    CalculateTrianglePlanes(data);
    for (int i = 0; i < data->m_nNoOfTriangles; ++i) {
        const CColTriangle& tri = data->m_pTriangleArray[i];
        if (SurfaceFiltered(tri.m_nSurfaceType, bSeeThrough, bShootThrough))
            continue;
        if (TestLineTriangle(local, data->m_pTriCompressedVectorArray, tri,
                             data->m_pTrianglePlaneArray[i]))
            return true;
    }
    return false;
}

// 0x39EC3C.
bool CCollision::ProcessLineOfSight(const CColLine& line,
                                    const CMatrix& matrix, CColModel& model,
                                    CColPoint& colPoint, float& dist,
                                    bool bSeeThrough, bool bShootThrough) {
    CCollisionData* data = model.m_pColData;
    if (!data) return false;
    static CMatrix matTransform;  // 0x972F88
    Invert(matrix, matTransform);
    CColLine local(matTransform * line.m_vecStart,
                   matTransform * line.m_vecEnd);
    if (!TestLineBox_DW(local, model.m_boxBound)) return false;
    float bestT = dist;
    for (int i = 0; i < data->m_nNoOfSpheres; ++i) {
        const CColSphere& s = data->m_pSphereArray[i];
        if (SurfaceFiltered(s.m_data.m_nSurfaceType, bSeeThrough,
                            bShootThrough))
            continue;
        ProcessLineSphere(local, s, colPoint, bestT);
    }
    for (int i = 0; i < data->m_nNoOfBoxes; ++i) {
        const CColBox& b = data->m_pBoxArray[i];
        if (SurfaceFiltered(b.m_data.m_nSurfaceType, bSeeThrough,
                            bShootThrough))
            continue;
        ProcessLineBox(local, b, colPoint, bestT);
    }
    CalculateTrianglePlanes(data);
    for (int i = 0; i < data->m_nNoOfTriangles; ++i) {
        const CColTriangle& tri = data->m_pTriangleArray[i];
        if (SurfaceFiltered(tri.m_nSurfaceType, bSeeThrough, bShootThrough))
            continue;
        if (ProcessLineTriangle(local, data->m_pTriCompressedVectorArray,
                                tri, data->m_pTrianglePlaneArray[i],
                                colPoint, bestT, nullptr))
            ms_iProcessLineNumCrossings += 1;
    }
    if (bestT >= dist) return false;
    colPoint.m_vecPosition = matrix * colPoint.m_vecPosition;
    colPoint.m_vecNormal = Multiply3x3(matrix, colPoint.m_vecNormal);
    dist = bestT;
    return true;
}

// 0x39EF6C. Start x/y must lie in the triangle's x/y bounds
// (inclusive); t divides by nz*dir.z only, even for non-vertical
// lines (TERAMATI).  The inside crosses use (start.x,start.y,hit.z)
// -- only hit.z is interpolated before the switch -- while the
// stored colPoint position uses the full direction (TERAMATI
// 0x39F070 vs 0x39F1E0; r4 78 fails were rev using full hit x/y
// for the crosses on non-vertical lines).
bool CCollision::ProcessVerticalLineTriangle(
    const CColLine& line, const CVector* vertices,
    const CColTriangle& triangle, const CColTrianglePlane& plane,
    CColPoint& colPoint, float& dist, CStoredCollPoly* storedPoly) {
    const CVector& a = vertices[triangle.m_nIndex1];
    const CVector& b = vertices[triangle.m_nIndex2];
    const CVector& c = vertices[triangle.m_nIndex3];
    float minX = a.x < b.x ? (a.x < c.x ? a.x : c.x) : (b.x < c.x ? b.x : c.x);
    float maxX = a.x > b.x ? (a.x > c.x ? a.x : c.x) : (b.x > c.x ? b.x : c.x);
    float minY = a.y < b.y ? (a.y < c.y ? a.y : c.y) : (b.y < c.y ? b.y : c.y);
    float maxY = a.y > b.y ? (a.y > c.y ? a.y : c.y) : (b.y > c.y ? b.y : c.y);
    if (line.m_vecStart.x < minX || line.m_vecStart.x > maxX) return false;
    if (line.m_vecStart.y < minY || line.m_vecStart.y > maxY) return false;
    float t;
    CVector hit;
    if (!LineTriangleT(line, plane, true, t, hit)) return false;
    float cross[3];
    const CVector crossPoint(line.m_vecStart.x, line.m_vecStart.y, hit.z);
    TriangleAxisCrosses(crossPoint, a, b, c, plane.m_nPrincipalAxis, cross);
    if (cross[0] < 0.0f || cross[1] > 0.0f || cross[2] < 0.0f)
        return false;
    if (t >= dist) return false;
    colPoint.m_vecPosition = hit;
    colPoint.m_vecNormal = plane.m_compressedNormal;
    ClearDataA(colPoint);
    SetTriDataB(colPoint, triangle);
    StorePoly(storedPoly, vertices, triangle);
    dist = t;
    return true;
}

// 0x39F24C. bShootThrough is ignored (TERAMATI). Triangles go
// through ProcessLineTriangle, not the vertical variant.
bool CCollision::ProcessVerticalLine(const CColLine& line,
                                     const CMatrix& matrix, CColModel& model,
                                     CColPoint& colPoint, float& dist,
                                     bool bSeeThrough, bool bShootThrough,
                                     CStoredCollPoly* storedPoly) {
    (void)bShootThrough;
    CCollisionData* data = model.m_pColData;
    if (!data) return false;
    // World -> model via transpose basis (TERAMATI).
    auto toLocal = [&matrix](const CVector& p) {
        CVector d(p.x - matrix.tx, p.y - matrix.ty, p.z - matrix.tz);
        return CVector(d.x * matrix.xx + d.y * matrix.yx + d.z * matrix.zx,
                       d.x * matrix.xy + d.y * matrix.yy + d.z * matrix.zy,
                       d.x * matrix.xz + d.y * matrix.yz + d.z * matrix.zz);
    };
    CColLine local(toLocal(line.m_vecStart), toLocal(line.m_vecEnd));
    if (!TestLineBox_DW(local, model.m_boxBound)) return false;
    float bestT = dist;
    for (int i = 0; i < data->m_nNoOfSpheres; ++i) {
        const CColSphere& s = data->m_pSphereArray[i];
        if (bSeeThrough &&
            g_surfaceInfos.IsSeeThrough(s.m_data.m_nSurfaceType))
            continue;
        ProcessLineSphere(local, s, colPoint, bestT);
    }
    for (int i = 0; i < data->m_nNoOfBoxes; ++i) {
        const CColBox& b = data->m_pBoxArray[i];
        if (bSeeThrough &&
            g_surfaceInfos.IsSeeThrough(b.m_data.m_nSurfaceType))
            continue;
        ProcessLineBox(local, b, colPoint, bestT);
    }
    CalculateTrianglePlanes(data);
    static CStoredCollPoly tempStoredPoly;  // 0x972FE0
    tempStoredPoly.bValidPolyStored = false;
    for (int i = 0; i < data->m_nNoOfTriangles; ++i) {
        const CColTriangle& tri = data->m_pTriangleArray[i];
        if (bSeeThrough && g_surfaceInfos.IsSeeThrough(tri.m_nSurfaceType))
            continue;
        ProcessLineTriangle(local, data->m_pTriCompressedVectorArray, tri,
                            data->m_pTrianglePlaneArray[i], colPoint, bestT,
                            &tempStoredPoly);
    }
    if (bestT >= dist) return false;
    colPoint.m_vecPosition = matrix * colPoint.m_vecPosition;
    colPoint.m_vecNormal = Multiply3x3(matrix, colPoint.m_vecNormal);
    if (storedPoly && tempStoredPoly.bValidPolyStored) {
        *storedPoly = tempStoredPoly;
        storedPoly->V1 = matrix * storedPoly->V1;
        storedPoly->V2 = matrix * storedPoly->V2;
        storedPoly->V3 = matrix * storedPoly->V3;
    }
    dist = bestT;
    return true;
}

// 0x39F5C0. The float argument is the absolute end z of the
// vertical line, not a length (TERAMATI: endDist uses
// point.x*nx + point.y*ny + endZ*nz, hit z interpolates towards
// endZ; the CarCtrl caller passes centreZ - range). On success
// only colPoint.m_vecPosition is written; on failure after the
// flag check the flag is cleared.
bool CCollision::IsStoredPolyStillValidVerticalLine(
    const CVector& point, float endZ, CColPoint& colPoint,
    CStoredCollPoly* storedPoly) {
    if (!storedPoly->bValidPolyStored) return false;
    CVector normal = CrossProduct(Sub(storedPoly->V3, storedPoly->V1),
                                  Sub(storedPoly->V2, storedPoly->V1));
    normal.Normalise();
    const float offset = std::fma(
        normal.z, storedPoly->V1.z,
        std::fma(normal.x, storedPoly->V1.x,
                 normal.y * storedPoly->V1.y));
    const float xyDot = point.x * normal.x + point.y * normal.y;
    const float startDist = xyDot + point.z * normal.z - offset;
    const float endDist =
        std::fma(normal.z, endZ, xyDot) - offset;
    if (startDist * endDist > 0.0f) {
        storedPoly->bValidPolyStored = false;
        return false;
    }
    const float numerator =
        ((offset - point.x * normal.x) - point.y * normal.y) -
        point.z * normal.z;
    const float t = numerator / ((endZ - point.z) * normal.z);
    const CVector hit(point.x, point.y,
                      std::fma(endZ - point.z, t, point.z));
    // Principal axis of the normal, ties to the later axis.
    int axis;
    if (std::fabs(normal.x) > std::fabs(normal.y) &&
        std::fabs(normal.x) > std::fabs(normal.z))
        axis = normal.x <= 0.0f ? 1 : 0;
    else if (std::fabs(normal.y) > std::fabs(normal.z))
        axis = normal.y > 0.0f ? 2 : 3;
    else
        axis = normal.z > 0.0f ? 4 : 5;
    float cross[3];
    // A/B r3: axis-5 (hit.y,hit.z) projection quirk removed;
    // orig returns valid for xy-inside hits (136 fails, ~axis-5
    // share), so projection is the plain hit like ProcessLine.
    TriangleAxisCrosses(hit, storedPoly->V1, storedPoly->V2,
                        storedPoly->V3, axis, cross);
    if (cross[0] < 0.0f || cross[1] > 0.0f || !(cross[2] >= 0.0f)) {
        storedPoly->bValidPolyStored = false;
        return false;
    }
    colPoint.m_vecPosition = hit;
    return true;
}

namespace {
// (x * y) p == x (y p); operator*(CMatrix, CMatrix) at 0x225AF0
// in the original is not declared in Matrix.h yet.
CMatrix MultiplyMatrices(const CMatrix& x, const CMatrix& y) {
    CMatrix r;
    CVector colX = Multiply3x3(x, CVector(y.xx, y.yx, y.zx));
    CVector colY = Multiply3x3(x, CVector(y.xy, y.yy, y.zy));
    CVector colZ = Multiply3x3(x, CVector(y.xz, y.yz, y.zz));
    r.xx = colX.x; r.yx = colX.y; r.zx = colX.z;
    r.xy = colY.x; r.yy = colY.y; r.zy = colY.z;
    r.xz = colZ.x; r.yz = colZ.y; r.zz = colZ.z;
    CVector t = x * CVector(y.tx, y.ty, y.tz);
    r.tx = t.x; r.ty = t.y; r.tz = t.z;
    return r;
}

bool SphereOverlapsBox(const CVector& centre, float radius, const CBox& box) {
    for (int i = 0; i < 3; ++i) {
        if (Comp(centre, i) + radius < Comp(box.m_vecMin, i)) return false;
        if (Comp(centre, i) - radius > Comp(box.m_vecMax, i)) return false;
    }
    return true;
}
}  // namespace

// 0x39F854. Structure TERAMATI (broadphase index lists with caps
// 128 spheres / 64 boxes / 600 triangles, spheres-of-A phase,
// lines/discs-of-A phase, spheres-of-B phase); some ordering
// details inside the disc phase are INFERENSI. Points are capped
// by the original at index 30 (numPoints > 30 stops growth).
int32 CCollision::ProcessColModels(const CMatrix& matrixA, CColModel& modelA,
                                   const CMatrix& matrixB, CColModel& modelB,
                                   CColPoint* aColPoints,
                                   CColPoint* aColPoints2, float* aFloats,
                                   bool bDoMultiplePoints) {
    CCollisionData* dataA = modelA.m_pColData;
    CCollisionData* dataB = modelB.m_pColData;
    if (!dataA || !dataB) return 0;

    static CColSphere aSpheresA[128];   // 0x973018
    static CColSphere aSpheresB[128];   // 0x973A20
    alignas(CColLine) static unsigned char aLinesAStorage[16 * sizeof(CColLine)];
    CColLine* aLinesA = reinterpret_cast<CColLine*>(aLinesAStorage);  // 0x974428
    static int32 aSphereIndicesA[128];  // 0x974630
    static int32 aSphereIndicesB[128];  // 0x974830
    static int32 aBoxIndicesA[64];      // 0x974A30
    static int32 aBoxIndicesB[64];      // 0x974B30
    static int32 aTriangleIndicesA[600];  // 0x974C30
    static int32 aTriangleIndicesB[600];  // 0x975590
    static bool aCollided[16];            // 0x975F30
    static CMatrix matAB;                 // 0x975F40
    static CMatrix matBA;                 // 0x975F98

    matAB = MultiplyMatrices(Invert(matrixB), matrixA);
    // Bounding sphere of A in B space vs bounding box of B.
    CVector boundCentreA = matAB * modelA.m_sphereBound.m_vecCentre;
    if (!SphereOverlapsBox(boundCentreA, modelA.m_sphereBound.m_fRadius,
                           modelB.m_boxBound))
        return 0;
    matBA = MultiplyMatrices(Invert(matrixA), matrixB);

    // Spheres of A into B space, broadphase vs box B.
    int numSphereIndicesA = 0;
    for (int i = 0; i < dataA->m_nNoOfSpheres && i < 128; ++i) {
        aSpheresA[i] = dataA->m_pSphereArray[i];
        aSpheresA[i].m_vecCentre = matAB * dataA->m_pSphereArray[i].m_vecCentre;
        if (SphereOverlapsBox(aSpheresA[i].m_vecCentre,
                              aSpheresA[i].m_fRadius, modelB.m_boxBound))
            aSphereIndicesA[numSphereIndicesA++] = i;
    }
    // Spheres (and discs) of B into A space, broadphase vs box A.
    int numSphereIndicesB = 0;
    int numSpheresB = dataB->m_nNoOfSpheres;
    for (int i = 0; i < numSpheresB && i < 128; ++i) {
        aSpheresB[i] = dataB->m_pSphereArray[i];
        aSpheresB[i].m_vecCentre = matBA * dataB->m_pSphereArray[i].m_vecCentre;
        if (SphereOverlapsBox(aSpheresB[i].m_vecCentre,
                              aSpheresB[i].m_fRadius, modelA.m_boxBound) &&
            numSphereIndicesB < 128)
            aSphereIndicesB[numSphereIndicesB++] = i;
    }
    int numDiscsB = 0;
    if (dataB->m_useDisksNotLines) {
        for (int i = 0; i < dataB->m_nNoOfDisks; ++i) {
            int idx = numSpheresB + i;
            if (idx >= 128) break;
            aSpheresB[idx] = dataB->m_pDiskArray[i];
            aSpheresB[idx].m_vecCentre =
                matBA * dataB->m_pDiskArray[i].m_vecCentre;
            ++numDiscsB;
            if (SphereOverlapsBox(aSpheresB[idx].m_vecCentre,
                                  aSpheresB[idx].m_fRadius,
                                  modelA.m_boxBound) &&
                numSphereIndicesB < 128)
                aSphereIndicesB[numSphereIndicesB++] = idx;
        }
    }
    if (numSphereIndicesA == 0 &&
        !(dataA->m_nNoOfLines > 0))
        return 0;

    // Boxes of B vs bounding sphere of A (in B space).
    int numBoxIndicesB = 0;
    for (int i = 0; i < dataB->m_nNoOfBoxes; ++i) {
        if (SphereOverlapsBox(boundCentreA, modelA.m_sphereBound.m_fRadius,
                              dataB->m_pBoxArray[i]) &&
            numBoxIndicesB < 64)
            aBoxIndicesB[numBoxIndicesB++] = i;
    }
    // Triangles of B vs bounding sphere of A (sections honoured).
    CalculateTrianglePlanes(dataB);
    CColSphere boundSphereA;
    boundSphereA.m_vecCentre = boundCentreA;
    boundSphereA.m_fRadius = modelA.m_sphereBound.m_fRadius;
    int numTriangleIndicesB = 0;
    auto testTriB = [&](int i) {
        if (numTriangleIndicesB >= 600) return;
        if (TestSphereTriangle(boundSphereA,
                               dataB->m_pTriCompressedVectorArray,
                               dataB->m_pTriangleArray[i],
                               dataB->m_pTrianglePlaneArray[i]))
            aTriangleIndicesB[numTriangleIndicesB++] = i;
    };
    if (dataB->m_useColModelSections && dataB->m_modelSec) {
        // Section records are 0x1C bytes: box + first/last tri
        // (int16 at +0x18/+0x1A), count at modelSec[0] (TERAMATI).
        int numSections = dataB->m_modelSec[0];
        for (int s = 0; s < numSections; ++s) {
            const char* sec = reinterpret_cast<const char*>(dataB->m_modelSec) +
                              4 + s * 0x1C;
            CBox secBox;
            std::memcpy(&secBox, sec, sizeof(CBox));
            if (!SphereOverlapsBox(boundCentreA,
                                   modelA.m_sphereBound.m_fRadius, secBox))
                continue;
            int16 first = *reinterpret_cast<const int16*>(sec + 0x18);
            int16 last = *reinterpret_cast<const int16*>(sec + 0x1A);
            for (int i = first; i <= last; ++i) testTriB(i);
        }
    } else {
        for (int i = 0; i < dataB->m_nNoOfTriangles; ++i) testTriB(i);
    }
    if (numSphereIndicesB == 0 && numBoxIndicesB == 0 &&
        numTriangleIndicesB == 0)
        return 0;

    int numPoints = 0;
    aColPoints[0].m_fDepth = -1.0f;

    // Phase 1: spheres of A vs spheres/boxes/triangles of B.
    for (int si = 0; si < numSphereIndicesA; ++si) {
        int i = aSphereIndicesA[si];
        float best = 1e24f;
        bool hit = false;
        for (int sj = 0; sj < numSphereIndicesB; ++sj) {
            int j = aSphereIndicesB[sj];
            const CColSphere& other =
                j < numSpheresB
                    ? dataB->m_pSphereArray[j]
                    : static_cast<const CColSphere&>(
                          dataB->m_pDiskArray[j - numSpheresB]);
            hit |= ProcessSphereSphere(aSpheresA[i], other,
                                       aColPoints[numPoints], best);
        }
        for (int bj = 0; bj < numBoxIndicesB; ++bj) {
            if (!ProcessSphereBox(aSpheresA[i],
                                  dataB->m_pBoxArray[aBoxIndicesB[bj]],
                                  aColPoints[numPoints], best))
                continue;
            aColPoints[numPoints].m_dataA = aSpheresA[i].m_data;
            if (bDoMultiplePoints && numPoints <= 30 &&
                aSpheresA[i].m_data.m_nPieceType <= 2) {
                ++numPoints;
                aColPoints[numPoints].m_fDepth = -1.0f;
                best = 1e24f;
                hit = false;
            } else {
                hit = true;
            }
        }
        for (int tj = 0; tj < numTriangleIndicesB; ++tj) {
            int j = aTriangleIndicesB[tj];
            if (!ProcessSphereTriangle(
                    aSpheresA[i], dataB->m_pTriCompressedVectorArray,
                    dataB->m_pTriangleArray[j],
                    dataB->m_pTrianglePlaneArray[j], aColPoints[numPoints],
                    best))
                continue;
            if (bDoMultiplePoints && numPoints <= 30 &&
                aSpheresA[i].m_data.m_nPieceType <= 2) {
                ++numPoints;
                aColPoints[numPoints].m_fDepth = -1.0f;
                best = 1e24f;
                hit = false;
            } else {
                hit = true;
            }
        }
        if (hit && numPoints <= 30) {
            ++numPoints;
            aColPoints[numPoints].m_fDepth = -1.0f;
        }
    }

    // Phase 2: lines or discs of A vs B.
    if (!dataA->m_useDisksNotLines && dataA->m_nNoOfLines > 0) {
        int numLines = dataA->m_nNoOfLines < 16 ? dataA->m_nNoOfLines : 16;
        for (int i = 0; i < numLines; ++i) {
            aLinesA[i].m_vecStart = matAB * dataA->m_pLineArray[i].m_vecStart;
            aLinesA[i].m_vecEnd = matAB * dataA->m_pLineArray[i].m_vecEnd;
            aCollided[i] = false;
            for (int sj = 0; sj < numSphereIndicesB; ++sj) {
                int j = aSphereIndicesB[sj];
                if (j >= numSpheresB) continue;
                aCollided[i] |= ProcessLineSphere(
                    aLinesA[i], dataB->m_pSphereArray[j], aColPoints2[i],
                    aFloats[i]);
            }
            for (int bj = 0; bj < numBoxIndicesB; ++bj)
                aCollided[i] |= ProcessLineBox(
                    aLinesA[i], dataB->m_pBoxArray[aBoxIndicesB[bj]],
                    aColPoints2[i], aFloats[i]);
            for (int tj = 0; tj < numTriangleIndicesB; ++tj) {
                int j = aTriangleIndicesB[tj];
                aCollided[i] |= ProcessLineTriangle(
                    aLinesA[i], dataB->m_pTriCompressedVectorArray,
                    dataB->m_pTriangleArray[j],
                    dataB->m_pTrianglePlaneArray[j], aColPoints2[i],
                    aFloats[i], nullptr);
            }
            if (aCollided[i]) {
                aColPoints2[i].m_vecPosition =
                    matrixB * aColPoints2[i].m_vecPosition;
                aColPoints2[i].m_vecNormal =
                    Multiply3x3(matrixB, aColPoints2[i].m_vecNormal);
            }
        }
    } else if (dataA->m_useDisksNotLines && dataA->m_nNoOfDisks > 0) {
        int numDiscs = dataA->m_nNoOfDisks < 16 ? dataA->m_nNoOfDisks : 16;
        for (int i = 0; i < numDiscs; ++i) {
            CColDisk disk = dataA->m_pDiskArray[i];
            disk.m_vecCentre.z = aFloats[i];  // TERAMATI overwrite
            aSpheresA[i] = disk;
            aSpheresA[i].m_vecCentre = matAB * disk.m_vecCentre;
            aCollided[i] = false;
            aColPoints2[i].m_fDepth = -1.0f;
            if (!SphereOverlapsBox(aSpheresA[i].m_vecCentre,
                                   aSpheresA[i].m_fRadius, modelB.m_boxBound))
                continue;
            float best = 1e24f;
            CColPoint temp;
            temp.m_fDepth = -1.0f;
            bool hit = false;
            for (int sj = 0; sj < numSphereIndicesB; ++sj) {
                int j = aSphereIndicesB[sj];
                if (j >= numSpheresB) continue;
                hit |= ProcessSphereSphere(aSpheresA[i],
                                           dataB->m_pSphereArray[j], temp,
                                           best);
            }
            for (int bj = 0; bj < numBoxIndicesB; ++bj)
                hit |= ProcessSphereBox(aSpheresA[i],
                                        dataB->m_pBoxArray[aBoxIndicesB[bj]],
                                        temp, best);
            for (int tj = 0; tj < numTriangleIndicesB; ++tj) {
                int j = aTriangleIndicesB[tj];
                hit |= ProcessSphereTriangle(
                    aSpheresA[i], dataB->m_pTriCompressedVectorArray,
                    dataB->m_pTriangleArray[j],
                    dataB->m_pTrianglePlaneArray[j], temp, best);
            }
            if (hit) {
                bool found = false;
                if (ProcessDiscCollision(temp, matBA, disk, aColPoints2[i],
                                         found, aFloats[i],
                                         aColPoints[numPoints]) &&
                    numPoints <= 30) {
                    ++numPoints;
                    aColPoints[numPoints].m_fDepth = -1.0f;
                }
                aCollided[i] = found;
            }
            if (aCollided[i]) {
                aColPoints2[i].m_vecPosition =
                    matrixB * aColPoints2[i].m_vecPosition;
                aColPoints2[i].m_vecNormal =
                    Multiply3x3(matrixB, aColPoints2[i].m_vecNormal);
            } else if (!hit) {
                aFloats[i] = -100000000.0f;
            }
        }
    }

    // Phase 1/2 points are in B space: transform to world.
    for (int i = 0; i < numPoints; ++i) {
        aColPoints[i].m_vecPosition = matrixB * aColPoints[i].m_vecPosition;
        aColPoints[i].m_vecNormal =
            Multiply3x3(matrixB, aColPoints[i].m_vecNormal);
    }

    // Phase 3: spheres of B vs triangles/boxes of A.
    int firstPhase3 = numPoints;
    CVector boundCentreB = matBA * modelB.m_sphereBound.m_vecCentre;
    if (numSphereIndicesB > numDiscsB &&
        (dataA->m_nNoOfTriangles > 0 || dataA->m_nNoOfBoxes > 0)) {
        CalculateTrianglePlanes(dataA);
        CColSphere boundSphereB;
        boundSphereB.m_vecCentre = boundCentreB;
        boundSphereB.m_fRadius = modelB.m_sphereBound.m_fRadius;
        int numTriangleIndicesA = 0;
        for (int i = 0; i < dataA->m_nNoOfTriangles; ++i) {
            if (numTriangleIndicesA >= 600) break;
            if (TestSphereTriangle(boundSphereB,
                                   dataA->m_pTriCompressedVectorArray,
                                   dataA->m_pTriangleArray[i],
                                   dataA->m_pTrianglePlaneArray[i]))
                aTriangleIndicesA[numTriangleIndicesA++] = i;
        }
        int numBoxIndicesA = 0;
        for (int i = 0; i < dataA->m_nNoOfBoxes; ++i) {
            if (SphereOverlapsBox(boundCentreB,
                                  modelB.m_sphereBound.m_fRadius,
                                  dataA->m_pBoxArray[i]) &&
                numBoxIndicesA < 64)
                aBoxIndicesA[numBoxIndicesA++] = i;
        }
        for (int sj = 0; sj < numSphereIndicesB; ++sj) {
            int j = aSphereIndicesB[sj];
            if (j >= numSpheresB) continue;  // discs excluded
            float best = 1e24f;
            bool hit = false;
            for (int tj = 0; tj < numTriangleIndicesA; ++tj) {
                int i = aTriangleIndicesA[tj];
                hit |= ProcessSphereTriangle(
                    aSpheresB[j], dataA->m_pTriCompressedVectorArray,
                    dataA->m_pTriangleArray[i],
                    dataA->m_pTrianglePlaneArray[i], aColPoints[numPoints],
                    best);
            }
            if (hit) {
                // Normal points into B (TERAMATI negation).
                aColPoints[numPoints].m_vecNormal =
                    Scale(aColPoints[numPoints].m_vecNormal, -1.0f);
                if (numPoints <= 30) {
                    ++numPoints;
                    aColPoints[numPoints].m_fDepth = -1.0f;
                }
            }
            best = 1e24f;
            for (int bj = 0; bj < numBoxIndicesA; ++bj) {
                int i = aBoxIndicesA[bj];
                if (!ProcessSphereBox(aSpheresB[j], dataA->m_pBoxArray[i],
                                      aColPoints[numPoints], best))
                    continue;
                aColPoints[numPoints].m_vecNormal =
                    Scale(aColPoints[numPoints].m_vecNormal, -1.0f);
                ColData swap = aColPoints[numPoints].m_dataA;
                aColPoints[numPoints].m_dataA = aColPoints[numPoints].m_dataB;
                aColPoints[numPoints].m_dataB = swap;
                if (numPoints <= 30) {
                    ++numPoints;
                    aColPoints[numPoints].m_fDepth = -1.0f;
                }
                best = 1e24f;
            }
        }
    }
    // Phase 3 points are in A space: transform to world and swap
    // dataA/dataB back (TERAMATI).
    for (int i = firstPhase3; i < numPoints; ++i) {
        aColPoints[i].m_vecPosition = matrixA * aColPoints[i].m_vecPosition;
        aColPoints[i].m_vecNormal =
            Multiply3x3(matrixA, aColPoints[i].m_vecNormal);
        ColData swap = aColPoints[i].m_dataA;
        aColPoints[i].m_dataA = aColPoints[i].m_dataB;
        aColPoints[i].m_dataB = swap;
    }
    return numPoints;
}

// 0x3A1438. Only sphereA's radius is used for both spheres
// (TERAMATI quirk).
void CCollision::GetBoundingBoxFromTwoSpheres(CColBox* box,
                                              CColSphere* sphereA,
                                              CColSphere* sphereB) {
    for (int i = 0; i < 3; ++i) {
        float a = Comp(sphereA->m_vecCentre, i);
        float b = Comp(sphereB->m_vecCentre, i);
        float lo = a < b ? a : b;
        float hi = a < b ? b : a;
        SetComp(box->m_vecMin, i, lo - sphereA->m_fRadius);
        SetComp(box->m_vecMax, i, hi + sphereA->m_fRadius);
    }
}

namespace {
int ClampSector(int v) { return v < 0 ? 0 : v > 119 ? 119 : v; }

struct SectorNode {
    CEntity* item;
    SectorNode* next;
};

// Bounding sphere of an entity vs the "big sphere" passed in a
// CColBox* (centre at +0, radius at +0xC, TERAMATI).
bool EntityNearBigSphere(CEntity* entity, CColBox* bigSphere) {
    CVector centre = entity->GetBoundCentre();
    void* modelInfo = CModelInfo::ms_modelInfoPtrs[EntModelIndex(entity)];
    CColModel* colModel = At<CColModel*>(modelInfo, 0x30);
    float radius = colModel->m_sphereBound.m_fRadius;
    float r = radius + At<float>(bigSphere, 0xC);
    return LenSqr(Sub(At<CVector>(bigSphere, 0), centre)) < r * r;
}

bool ScanEntity(CEntity* entity) {
    if (EntScanCode(entity) == CWorld::ms_nCurrentScanCode) return false;
    EntScanCode(entity) = CWorld::ms_nCurrentScanCode;
    return true;
}

// Cache entry append with cap and pEnt-null-after-first rule
// (TERAMATI). Returns false when the cap is hit.
bool AddCacheEntry(CEntity* entity, bool& found, uint8 type, uint16 id) {
    if (gNumColCacheEntries > 0x62) return false;
    CColCacheEntry& entry = gpColCache[gNumColCacheEntries++];
    entry.type = type;
    entry.pEnt = found ? nullptr : entity;
    entry.triId = entry.sphId = entry.boxId = 0;
    if (type == 1) entry.triId = id;
    if (type == 2) entry.sphId = id;
    if (type == 3) entry.boxId = id;
    found = true;
    return true;
}
}  // namespace

bool CColCacheEntry::AddNewEnt(CEntity* entity) {
    if (gNumColCacheEntries > 0x62) return false;
    type = 0;
    pEnt = entity;
    ++gNumColCacheEntries;
    return true;
}
bool CColCacheEntry::AddNewTri(int32 tri) {
    type = 1;
    triId = static_cast<uint16>(tri);
    return true;
}
bool CColCacheEntry::AddNewSph(int32 sph) {
    type = 2;
    sphId = static_cast<uint16>(sph);
    return true;
}
bool CColCacheEntry::AddNewBox(int32 box) {
    type = 3;
    boxId = static_cast<uint16>(box);
    return true;
}

// 0x3A14C0.
bool CCollision::CheckCameraCollisionBuildings(int32 x, int32 y,
                                               CColBox* box,
                                               CColSphere* sphereA,
                                               CColSphere* sphereB,
                                               CColSphere* sphereC) {
    (void)sphereC;
    int sector = ClampSector(y) * 120 + ClampSector(x);
    CVehicle* playerVehicle = FindPlayerVehicle(-1, false);
    bool flyer = playerVehicle &&
                 (At<uint8>(playerVehicle, 0x67) & 1) != 0;
    bool found = false;
    auto* node = reinterpret_cast<SectorNode*>(
        CWorld::ms_aSectors[sector].buildings);
    for (; node; node = node->next) {
        CEntity* entity = node->item;
        if (!ScanEntity(entity)) continue;
        if (flyer && entity->DoesNotCollideWithFlyers()) continue;
        if (entity == CWorld::pIgnoreEntity) continue;
        if (EntityNearBigSphere(entity, box))
            found |= SphereCastVsEntity(sphereA, sphereB, entity);
    }
    return found;
}

// 0x3A1660.
bool CCollision::SphereCastVsEntity(CColSphere* sphereA, CColSphere* sphereB,
                                    CEntity* entity) {
    if (!(EntFlags(entity) & 1)) return false;
    if (TheCamera.IsExtraEntityToIgnore(entity)) return false;
    CMatrix& matrix = EnsureMatrix(entity);
    CMatrix inverse = Invert(matrix);
    CColLine localLine(inverse * sphereA->m_vecCentre,
                       inverse * sphereB->m_vecCentre);
    CColSphere localA, localB;
    localA.Set(sphereA->m_fRadius, localLine.m_vecStart, 0, 0, 0xFF);
    localB.Set(sphereA->m_fRadius, localLine.m_vecEnd, 0, 0, 0xFF);
    CColModel& model = entity->GetColModel();
    CCollisionData* data = model.m_pColData;
    if (!data) return false;
    CBox expanded = model.m_boxBound;
    for (int i = 0; i < 3; ++i) {
        SetComp(expanded.m_vecMin, i,
                Comp(expanded.m_vecMin, i) - sphereA->m_fRadius);
        SetComp(expanded.m_vecMax, i,
                Comp(expanded.m_vecMax, i) + sphereA->m_fRadius);
    }
    if (!TestLineBox_DW(localLine, expanded)) return false;
    bool found = false;
    for (int i = data->m_nNoOfSpheres - 1; i >= 0; --i) {
        if (SphereCastVsSphere(&localA, &localB, &data->m_pSphereArray[i]) &&
            !AddCacheEntry(entity, found, 2, static_cast<uint16>(i)))
            return true;  // cap hit: found forced true (TERAMATI)
    }
    bool doubleSided = gbTryDoubleSidedCollision;
    CalculateTrianglePlanes(data);
    auto testTri = [&](int i) {
        if (SphereCastVersusVsPoly(&localA, &localB,
                                   &data->m_pTriangleArray[i],
                                   &data->m_pTrianglePlaneArray[i],
                                   data->m_pTriCompressedVectorArray) &&
            !AddCacheEntry(entity, found, 1, static_cast<uint16>(i)))
            return false;
        if (doubleSided &&
            std::fabs(data->m_pTrianglePlaneArray[i]
                          .m_compressedNormal.z) < 0.05f &&
            SphereCastVersusVsPoly(&localB, &localA,
                                   &data->m_pTriangleArray[i],
                                   &data->m_pTrianglePlaneArray[i],
                                   data->m_pTriCompressedVectorArray) &&
            !AddCacheEntry(entity, found, 1,
                           static_cast<uint16>(~i)))
            return false;
        return true;
    };
    if (data->m_useColModelSections && data->m_modelSec) {
        int numSections = data->m_modelSec[0];
        for (int s = 0; s < numSections; ++s) {
            const char* sec =
                reinterpret_cast<const char*>(data->m_modelSec) + 4 + s * 0x1C;
            CBox secBox;
            std::memcpy(&secBox, sec, sizeof(CBox));
            for (int i = 0; i < 3; ++i) {
                SetComp(secBox.m_vecMin, i,
                        Comp(secBox.m_vecMin, i) - sphereA->m_fRadius);
                SetComp(secBox.m_vecMax, i,
                        Comp(secBox.m_vecMax, i) + sphereA->m_fRadius);
            }
            if (!TestLineBox_DW(localLine, secBox)) continue;
            int16 first = *reinterpret_cast<const int16*>(sec + 0x18);
            int16 last = *reinterpret_cast<const int16*>(sec + 0x1A);
            for (int i = first; i <= last; ++i)
                if (!testTri(i)) return true;
        }
    } else {
        for (int i = data->m_nNoOfTriangles - 1; i >= 0; --i)
            if (!testTri(i)) return true;
    }
    for (int i = data->m_nNoOfBoxes - 1; i >= 0; --i) {
        CBox box = data->m_pBoxArray[i];
        for (int axis = 0; axis < 3; ++axis) {
            SetComp(box.m_vecMin, axis,
                    Comp(box.m_vecMin, axis) - sphereA->m_fRadius);
            SetComp(box.m_vecMax, axis,
                    Comp(box.m_vecMax, axis) + sphereA->m_fRadius);
        }
        if (TestLineBox_DW(localLine, box) &&
            !AddCacheEntry(entity, found, 3, static_cast<uint16>(i)))
            return true;
    }
    return found;
}

// 0x3A1DC4. Vehicle type at +0x734, contact arrays at +0x9B0
// (type 9) and +0xB08 (type 0) (TERAMATI offsets).
bool CCollision::IsThisVehicleSittingOnMe(CVehicle* vehicle,
                                          CVehicle* other) {
    if (!vehicle || !other) return false;
    int32 type = At<int32>(other, 0x734);
    std::size_t base = type == 9 ? 0x9B0 : type == 0 ? 0xB08 : 0;
    if (!base) return false;
    for (int i = 0; i < 4; ++i)
        if (At<CEntity*>(other, base + i * 8) == vehicle) return true;
    return false;
}

// 0x3A1E64.
bool CCollision::CheckCameraCollisionVehicles(int32 x, int32 y, CColBox* box,
                                              CColSphere* sphereA,
                                              CColSphere* sphereB,
                                              CColSphere* sphereC,
                                              CVector* speed) {
    (void)sphereC;
    static CEntity* gpLastSittingOnEntity = nullptr;   // 0x976068
    static int32 gFramesSittingOnTimeOut = 0;          // 0x976070
    int sector = (x & 0xF) | ((y & 0xF) << 4);
    bool found = false;
    auto* node = reinterpret_cast<SectorNode*>(
        CWorld::ms_aRepeatSectors[sector].vehicles);
    for (; node; node = node->next) {
        CEntity* entity = node->item;
        if (!ScanEntity(entity)) continue;
        if (entity == CWorld::pIgnoreEntity) continue;
        if (CWorld::pIgnoreEntity &&
            IsThisVehicleSittingOnMe(
                static_cast<CVehicle*>(CWorld::pIgnoreEntity),
                static_cast<CVehicle*>(entity))) {
            gpLastSittingOnEntity = entity;
            gFramesSittingOnTimeOut = 30;
            continue;
        }
        if (entity == gpLastSittingOnEntity) {
            if (gFramesSittingOnTimeOut-- == 0)
                gpLastSittingOnEntity = nullptr;
            continue;
        }
        if (speed) {
            // Only relatively slow vehicles are checked (TERAMATI).
            if (LenSqr(Sub(*speed, EntMoveSpeed(entity))) >=
                relVelCamCollisionVehiclesSqr)
                continue;
        }
        if (EntityNearBigSphere(entity, box))
            found |= SphereCastVsEntity(sphereA, sphereB, entity);
    }
    return found;
}

// 0x3A20C8.
bool CCollision::CheckCameraCollisionObjects(int32 x, int32 y, CColBox* box,
                                             CColSphere* sphereA,
                                             CColSphere* sphereB,
                                             CColSphere* sphereC) {
    (void)sphereC;
    int sector = (x & 0xF) | ((y & 0xF) << 4);
    bool found = false;
    auto* node = reinterpret_cast<SectorNode*>(
        CWorld::ms_aRepeatSectors[sector].objects);
    for (; node; node = node->next) {
        CEntity* entity = node->item;
        if (!ScanEntity(entity)) continue;
        if (CWorld::CameraToIgnoreThisObject(entity)) continue;
        if (entity == CWorld::pIgnoreEntity) continue;
        if (EntityNearBigSphere(entity, box))
            found |= SphereCastVsEntity(sphereA, sphereB, entity);
    }
    return found;
}

// 0x3A2230. arg is not used (TERAMATI).
bool CCollision::CheckCameraCollisionPeds(int32 x, int32 y, CVector* pos,
                                          CVector* dir, float* arg) {
    (void)arg;
    int sector = (x & 0xF) | ((y & 0xF) << 4);
    CVector dir2D(dir->x, dir->y, 0.0f);
    dir2D.Normalise();
    float widthSqr = gPedCylinderWidth * gPedCylinderWidth;
    bool found = false;
    auto* node = reinterpret_cast<SectorNode*>(
        CWorld::ms_aRepeatSectors[sector].peds);
    for (; node; node = node->next) {
        CEntity* entity = node->item;
        if (!ScanEntity(entity)) continue;
        if (!(EntFlags(entity) & 0x80)) continue;
        if (entity == CWorld::pIgnoreEntity) continue;
        if (static_cast<CPed*>(entity)->IsPlayer()) continue;
        CVector centre = entity->GetBoundCentre();
        float dx = pos->x - centre.x, dy = pos->y - centre.y;
        if (dx * dx + dy * dy >= widthSqr) continue;
        if (GetNearestDistanceOfPedSphereToCameraNearClip(
                static_cast<CPed*>(entity)) > 0.0f)
            continue;
        gpMadeInvisibleEntities[gNumEntitiesSetInvisible] = entity;
        entity->RegisterReference(
            &gpMadeInvisibleEntities[gNumEntitiesSetInvisible]);
        ++gNumEntitiesSetInvisible;
        void* intelligence = At<void*>(entity, 0x538);
        CTask* hold = reinterpret_cast<CPedIntelligence*>(intelligence)
                          ->GetTaskHold(false);
        if (hold) {
            CEntity* held = At<CEntity*>(hold, 0x10);
            if (held && (EntFlags(held) & 0x80)) {
                EntFlags(held) &= static_cast<uint8>(~0x80);
                gpMadeInvisibleEntities[gNumEntitiesSetInvisible] = held;
                held->RegisterReference(
                    &gpMadeInvisibleEntities[gNumEntitiesSetInvisible]);
                ++gNumEntitiesSetInvisible;
            }
        }
        EntFlags(entity) &= static_cast<uint8>(~0x80);
        found = true;
    }
    return found;
}

// 0x3A23D8. Only sphereA's radius expands the combined box
// (TERAMATI quirk).
bool CCollision::BuildCacheOfCameraCollision(CColSphere* sphereA,
                                             CColSphere* sphereB) {
    CVector min, max;
    for (int i = 0; i < 3; ++i) {
        float a = Comp(sphereA->m_vecCentre, i);
        float b = Comp(sphereB->m_vecCentre, i);
        SetComp(min, i, (a < b ? a : b) - sphereA->m_fRadius);
        SetComp(max, i, (a < b ? b : a) + sphereA->m_fRadius);
    }
    CColSphere bigSphere;
    CVector centre = Scale(Add(min, max), 0.5f);
    float radius = 0.5f * std::sqrt(LenSqr(Sub(max, min)));
    bigSphere.Set(radius, centre, 0, 0, 0xFF);
    gnLeft = ClampSector(static_cast<int>(std::floor(min.x / 50.0f + 60.0f)));
    gnBottom =
        ClampSector(static_cast<int>(std::floor(min.y / 50.0f + 60.0f)));
    gnRight =
        ClampSector(static_cast<int>(std::floor(max.x / 50.0f + 60.0f)));
    gnTop = ClampSector(static_cast<int>(std::floor(max.y / 50.0f + 60.0f)));
    if (CWorld::ms_nCurrentScanCode == 0xFFFF) {
        CWorld::ClearScanCodes();
        CWorld::ms_nCurrentScanCode = 1;
    } else {
        ++CWorld::ms_nCurrentScanCode;
    }
    CEntity* oldIgnore = CWorld::pIgnoreEntity;
    gNumColCacheEntries = 0;
    if (!CWorld::pIgnoreEntity) {
        CPed* ped = FindPlayerPed(0);
        if (ped) {
            void* intelligence = At<void*>(ped, 0x538);
            auto* taskManager = reinterpret_cast<CTaskManager*>(
                static_cast<char*>(intelligence) + 8);
            CTask* task = taskManager->FindActiveTaskByType(0x2BD);
            if (!task) task = taskManager->FindActiveTaskByType(0x2BC);
            if (task)
                CWorld::pIgnoreEntity =
                    reinterpret_cast<CTaskComplexEnterCar*>(task)
                        ->GetCameraAvoidVehicle();
        }
    }
    CVector playerSpeed;
    CVector* speedPtr = nullptr;
    if (FindPlayerVehicle(0, false)) {
        playerSpeed = *FindPlayerSpeed(0);
        speedPtr = &playerSpeed;
    }
    bool found = false;
    for (int y = gnBottom; y <= gnTop; ++y) {
        for (int x = gnLeft; x <= gnRight; ++x) {
            if (bCamCollideWithBuildings) {
                gbTryDoubleSidedCollision = true;
                found |= CheckCameraCollisionBuildings(
                    x, y, reinterpret_cast<CColBox*>(&bigSphere), sphereA,
                    sphereB, nullptr);
                gbTryDoubleSidedCollision = false;
            }
            if (bCamCollideWithVehicles)
                found |= CheckCameraCollisionVehicles(
                    x, y, reinterpret_cast<CColBox*>(&bigSphere), sphereA,
                    sphereB, nullptr, speedPtr);
            if (bCamCollideWithObjects)
                found |= CheckCameraCollisionObjects(
                    x, y, reinterpret_cast<CColBox*>(&bigSphere), sphereA,
                    sphereB, nullptr);
        }
    }
    CWorld::pIgnoreEntity = oldIgnore;
    return found;
}

// 0x3A271C.
bool CCollision::CheckPeds(CVector* pos, CVector* dir, float* arg) {
    if (!bCamCollideWithPeds) return false;
    bool found = false;
    for (int y = gnBottom; y <= gnTop; ++y)
        for (int x = gnLeft; x <= gnRight; ++x)
            found |= CheckCameraCollisionPeds(x, y, pos, dir, arg);
    return found;
}

// 0x3A27E8 (free function).
void ResetMadeInvisibleObjects() {
    for (int i = 0; i < gNumEntitiesSetInvisible; ++i) {
        CEntity* entity = gpMadeInvisibleEntities[i];
        if (!entity) continue;
        EntFlags(entity) |= 0x80;
        entity->CleanUpOldReference(&gpMadeInvisibleEntities[i]);
        gpMadeInvisibleEntities[i] = nullptr;
    }
    gNumEntitiesSetInvisible = 0;
}

// 0x3A2868. Cache buffers live on the stack in the original
// (100 entries each, TERAMATI).
bool CCollision::CameraConeCastVsWorldCollision(CColSphere* sphereA,
                                                CColSphere* sphereB,
                                                float* outRatio,
                                                float startRatio) {
    CColCacheEntry cacheA[100];
    CColCacheEntry cacheB[100];
    gpColCache = cacheA;
    gpColCache2 = cacheB;
    if (!BuildCacheOfCameraCollision(sphereA, sphereB)) return false;
    CVector move = Sub(sphereB->m_vecCentre, sphereA->m_vecCentre);
    float lo = startRatio, hi = 1.0f, mid = lo;
    CColCacheEntry* cacheIn = gpColCache;
    CColCacheEntry* cacheOut = gpColCache2;
    int numIn = gNumColCacheEntries;
    CColSphere testSphere = *sphereA;
    while (hi - lo > gLimitPrecisionOfBinarySearch) {
        mid = lo + (hi - lo) * 0.5f;
        testSphere.m_fRadius = sphereA->m_fRadius * mid;
        CVector scaledMove = Scale(move, mid);
        int numOut = 0;
        bool hit = SphereCastVsCaches(&testSphere, &scaledMove, numIn,
                                      cacheIn, &numOut, cacheOut);
        if (hit) {
            hi = mid;
            CColCacheEntry* swap = cacheIn;
            cacheIn = cacheOut;
            cacheOut = swap;
            numIn = numOut;
        } else {
            lo = mid;
        }
    }
    *outRatio = mid;
    gLastRadiusUsedInCollisionPreventionOfCamera = testSphere.m_fRadius;
    return true;
}

// 0x3A29E0. *numOutEntries is not reset here (TERAMATI).
bool CCollision::SphereCastVsCaches(CColSphere* sphere, CVector* move,
                                    int32 numEntries, CColCacheEntry* cacheIn,
                                    int32* numOutEntries,
                                    CColCacheEntry* cacheOut) {
    CEntity* entity = nullptr;
    CCollisionData* data = nullptr;
    CColSphere localStart, localEnd;
    CColLine localLine{CVector(), CVector()};
    for (int i = 0; i < numEntries; ++i) {
        CColCacheEntry& entry = cacheIn[i];
        if (entry.pEnt && entry.pEnt != entity) {
            entity = entry.pEnt;
            CMatrix& matrix = EnsureMatrix(entity);
            CMatrix inverse = Invert(matrix);
            localStart.Set(sphere->m_fRadius,
                           inverse * sphere->m_vecCentre, 0, 0, 0xFF);
            CVector endCentre = Add(sphere->m_vecCentre, *move);
            localEnd.Set(sphere->m_fRadius, inverse * endCentre, 0, 0, 0xFF);
            localLine.m_vecStart = localStart.m_vecCentre;
            localLine.m_vecEnd = localEnd.m_vecCentre;
            data = entity->GetColModel().m_pColData;
            cacheOut[*numOutEntries].type = 0;
            cacheOut[*numOutEntries].pEnt = entity;
        }
        if (!data) continue;
        bool hit = false;
        if (entry.type == 1) {
            if (entry.triId <= 0x7FFE) {
                hit = SphereCastVersusVsPoly(
                    &localStart, &localEnd,
                    &data->m_pTriangleArray[entry.triId],
                    &data->m_pTrianglePlaneArray[entry.triId],
                    data->m_pTriCompressedVectorArray);
            } else {
                int tri = ~static_cast<int>(entry.triId) & 0xFFFF;
                hit = SphereCastVersusVsPoly(
                    &localEnd, &localStart, &data->m_pTriangleArray[tri],
                    &data->m_pTrianglePlaneArray[tri],
                    data->m_pTriCompressedVectorArray);
            }
        } else if (entry.type == 2) {
            hit = SphereCastVsSphere(&localStart, &localEnd,
                                     &data->m_pSphereArray[entry.sphId]);
        } else if (entry.type == 3) {
            CBox box = data->m_pBoxArray[entry.boxId];
            for (int axis = 0; axis < 3; ++axis) {
                SetComp(box.m_vecMin, axis,
                        Comp(box.m_vecMin, axis) - sphere->m_fRadius);
                SetComp(box.m_vecMax, axis,
                        Comp(box.m_vecMax, axis) + sphere->m_fRadius);
            }
            hit = TestLineBox_DW(localLine, box);
        }
        if (hit) {
            CColCacheEntry& out = cacheOut[*numOutEntries];
            out.type = entry.type;
            out.triId = entry.triId;
            out.sphId = entry.sphId;
            out.boxId = entry.boxId;
            ++(*numOutEntries);
            cacheOut[*numOutEntries].type = 0;
            cacheOut[*numOutEntries].pEnt = nullptr;
        }
    }
    return *numOutEntries > 0;
}

// 0x3A2DA4.
bool CCollision::SphereCastVsBBox(CColSphere* sphereA, CColSphere* sphereB,
                                  CColBox* box) {
    CBox expanded = *box;
    for (int i = 0; i < 3; ++i) {
        SetComp(expanded.m_vecMin, i,
                Comp(expanded.m_vecMin, i) - sphereA->m_fRadius);
        SetComp(expanded.m_vecMax, i,
                Comp(expanded.m_vecMax, i) + sphereA->m_fRadius);
    }
    CColLine line(sphereA->m_vecCentre, sphereB->m_vecCentre);
    return TestLineBox_DW(line, expanded);
}

// 0x3A2E40. Strict < on the endpoint tests (TERAMATI); the B
// endpoint uses sphereB's own radius, the swept line test grows
// the target by sphereA's radius only.
bool CCollision::SphereCastVsSphere(CColSphere* sphereA, CColSphere* sphereB,
                                    CColSphere* sphere) {
    float r = sphereA->m_fRadius + sphere->m_fRadius;
    if (LenSqr(Sub(sphereA->m_vecCentre, sphere->m_vecCentre)) < r * r)
        return true;
    float rB = sphereB->m_fRadius + sphere->m_fRadius;
    if (LenSqr(Sub(sphereB->m_vecCentre, sphere->m_vecCentre)) < rB * rB)
        return true;
    CColSphere grown = *sphere;
    grown.m_fRadius = r;
    CColLine line(sphereA->m_vecCentre, sphereB->m_vecCentre);
    return TestLineSphere(line, grown);
}

// 0x3A2F1C. Triangle argument unused; condition order preserved.
int32 CCollision::RayPolyPOP(CVector* point, CVector* dir,
                             CColTriangle* triangle, CVector* normal,
                             CVector* planePoint) {
    (void)triangle;
    float d = Dot(*normal, Sub(*planePoint, *point));
    if (d > 0.0f) return 0;
    float denom = Dot(*normal, *dir);
    if (d <= denom) return 0;
    *point = Add(*point, Scale(*dir, d / denom));
    return 1;
}

// 0x3A2FA0. Returns 0/2/4; ties prefer the later axis.
int32 CCollision::GetPrincipleAxis(CVector* vector) {
    float ax = std::fabs(vector->x), ay = std::fabs(vector->y),
          az = std::fabs(vector->z);
    if (ax > ay && ax > az) return 0;
    if (ay > az) return 2;
    return 4;
}

// 0x3A2FD4. Triangle argument unused (TERAMATI). Crosses in the
// original's fnmsub form per principal axis (0: y/z, 2: z/x,
// 4: x/y); the boolean is cross >= 0 for axes 0/4 and cross <= 0
// for axis 2, and the point is inside iff all three booleans are
// equal (TERAMATI cset/cmp/eor). A point exactly on an edge
// (one zero cross) therefore differs from a plain sign test.
bool CCollision::PointInPoly(CVector* point, CColTriangle* triangle,
                             CVector* normal, CVector* vertices) {
    (void)triangle;
    int axis = GetPrincipleAxis(normal);
    bool inside[3];
    for (int i = 0; i < 3; ++i) {
        const CVector& a = vertices[i];
        const CVector& b = vertices[(i + 1) % 3];
        float cross;
        if (axis == 0) {
            cross = std::fma(point->y - a.y, b.z - a.z,
                             -((point->z - a.z) * (b.y - a.y)));
            inside[i] = cross >= 0.0f;
        } else if (axis == 2) {
            cross = std::fma(point->x - a.x, b.z - a.z,
                             -((point->z - a.z) * (b.x - a.x)));
            inside[i] = cross <= 0.0f;
        } else {
            cross = std::fma(point->x - a.x, b.y - a.y,
                             -((point->y - a.y) * (b.x - a.x)));
            inside[i] = cross >= 0.0f;
        }
    }
    return inside[0] == inside[1] && inside[1] == inside[2];
}

// 0x3A3140. A zero-length segment divides by zero in the
// original; no guard added (TERAMATI quirk).
void CCollision::ClosestPointOnLine(CVector* point, CVector* start,
                                    CVector* end, CVector* out) {
    CVector seg = Sub(*end, *start);
    float length = std::sqrt(LenSqr(seg));
    CVector unit = Scale(seg, 1.0f / length);
    float along = Dot(Sub(*point, *start), unit);
    if (along < 0.0f) *out = *start;
    else if (along > length) *out = *end;
    else *out = Add(*start, Scale(unit, along));
}

// 0x3A31F0. Triangle argument unused (TERAMATI).
void CCollision::ClosestPointsOnPoly(CColTriangle* triangle,
                                     CVector* vertices, CVector* point,
                                     CVector* out) {
    (void)triangle;
    ClosestPointOnLine(point, &vertices[1], &vertices[0], &out[0]);
    ClosestPointOnLine(point, &vertices[2], &vertices[1], &out[1]);
    ClosestPointOnLine(point, &vertices[0], &vertices[2], &out[2]);
}

// 0x3A3400.
void CCollision::Closest3(CVector* points, CVector* point) {
    float d0 = LenSqr(Sub(points[0], *point));
    float d1 = LenSqr(Sub(points[1], *point));
    float d2 = LenSqr(Sub(points[2], *point));
    if (d0 < d1 && d0 < d2) *point = points[0];
    else if (d1 < d2) *point = points[1];
    else *point = points[2];
}

// 0x3A34CC.
void CCollision::ClosestPointOnPoly(CColTriangle* triangle,
                                    CVector* vertices, CVector* point) {
    CVector closest[3];
    ClosestPointsOnPoly(triangle, vertices, point, closest);
    Closest3(closest, point);
}

// 0x3A35A4 (free helper). Parameter order is (startB, startA,
// endA, dirB, dirBSqr): segment B is startB + s*dirB with
// dirBSqr = |dirB|^2 passed in, segment A is startA->endA
// (TERAMATI from the SphereCastVersusVsPoly call site, which
// passes sphere centre, tri vertex i, tri vertex i+1, move).
// Ericson closest-segment with numerator/denominator clamping
// and a 1e-5 epsilon on denom and on the final numerators;
// transcribed branch for branch, including the inconsistent-
// dirBSqr behaviour the A/B adapter probes.
float ClosestSquaredDistanceBetweenFiniteLines(CVector* startB,
                                               CVector* startA,
                                               CVector* endA,
                                               CVector* dirB,
                                               float dirBSqr) {
    const CVector d1 = Sub(*endA, *startA);
    const CVector r = Sub(*startB, *startA);
    auto dot = [](const CVector& x, const CVector& y) {
        return std::fma(x.z, y.z, std::fma(x.x, y.x, x.y * y.y));
    };
    const float a = dot(d1, d1);        // |segment A|^2
    const float b = dot(d1, *dirB);
    const float f = dot(r, *dirB);
    const float c = dot(d1, r);
    const float denom = std::fma(a, dirBSqr, -(b * b));
    float sNum = 0.0f, sDen = denom;
    float tNum = c, tDen = a;
    bool clampT0 = false;
    if (denom < 1e-5f) {
        sNum = 0.0f;
        sDen = 1.0f;
        clampT0 = tNum < 0.0f;
    } else {
        sNum = std::fma(c, b, -(a * f));
        if (sNum < 0.0f) {
            sNum = 0.0f;
            tNum = c;
            clampT0 = tNum < 0.0f;
        } else if (sNum <= denom) {
            tNum = std::fma(c, dirBSqr, -(b * f));
            tDen = denom;
            clampT0 = tNum < 0.0f;
        } else {
            tNum = c + b;
            sNum = denom;
            clampT0 = tNum < 0.0f;
        }
    }
    if (clampT0) {
        tNum = 0.0f;
        if (f <= 0.0f) {
            if (-f > dirBSqr) {
                sNum = sDen; // s = 1
            } else {
                sNum = -f;
                sDen = dirBSqr;
            }
        } else {
            sNum = 0.0f;
        }
    } else if (tNum > tDen) {
        const float sCandidate = b - f;
        tNum = tDen; // t = 1
        if (sCandidate < 0.0f) {
            sNum = 0.0f;
        } else if (sCandidate > dirBSqr) {
            sNum = sDen; // s = 1
        } else {
            sNum = sCandidate;
            sDen = dirBSqr;
        }
    }
    const float s = std::fabs(sNum) < 1e-5f ? 0.0f : sNum / sDen;
    const float t = std::fabs(tNum) < 1e-5f ? 0.0f : tNum / tDen;
    const CVector diff(
        std::fma(-d1.x, t, std::fma(dirB->x, s, r.x)),
        std::fma(-d1.y, t, std::fma(dirB->y, s, r.y)),
        std::fma(-d1.z, t, std::fma(dirB->z, s, r.z)));
    return std::fma(diff.z, diff.z,
                    std::fma(diff.x, diff.x, diff.y * diff.y));
}

// 0x3A3724.
bool CCollision::SphereCastVersusVsPoly(CColSphere* sphereA,
                                        CColSphere* sphereB,
                                        CColTriangle* triangle,
                                        CColTrianglePlane* plane,
                                        CVector* vertices) {
    CVector move = Sub(sphereB->m_vecCentre, sphereA->m_vecCentre);
    float signedDist = Dot(sphereA->m_vecCentre, plane->m_compressedNormal) -
                       plane->m_compressedNormalOffset;
    CVector contact;
    if (std::fabs(signedDist) > sphereA->m_fRadius) {
        contact = Sub(sphereA->m_vecCentre,
                      Scale(plane->m_compressedNormal, sphereA->m_fRadius));
        float d = Dot(Sub(vertices[triangle->m_nIndex1], contact),
                      plane->m_compressedNormal);
        if (d > 0.0f) return false;
        float denom = Dot(plane->m_compressedNormal, move);
        if (d <= denom) return false;
        contact = Add(contact, Scale(move, d / denom));
    } else {
        contact = Sub(sphereA->m_vecCentre,
                      Scale(plane->m_compressedNormal, signedDist));
    }
    CVector triVerts[3] = {vertices[triangle->m_nIndex1],
                           vertices[triangle->m_nIndex2],
                           vertices[triangle->m_nIndex3]};
    if (PointInPoly(&contact, triangle, &plane->m_compressedNormal, triVerts))
        return true;
    float moveSqr = LenSqr(move);
    float radiusSqr = sphereA->m_fRadius * sphereA->m_fRadius;
    for (int i = 0; i < 3; ++i) {
        if (ClosestSquaredDistanceBetweenFiniteLines(
                &sphereA->m_vecCentre, &triVerts[i],
                &triVerts[(i + 1) % 3], &move, moveSqr) < radiusSqr)
            return true;
    }
    return false;
}

// 0x3A3934. BELUM TERBUKTI: the original binary never reads the
// sphere argument after entry and tests against leftover
// register/stack state (observed in disassembly), i.e. it is
// broken/UB. This implements the evident intent instead:
// transform the sphere into entity space and test primitives.
bool CCollision::SphereVsEntity(CColSphere* sphere, CEntity* entity) {
    if (!(EntFlags(entity) & 1)) return false;
    if (TheCamera.IsExtraEntityToIgnore(entity)) return false;
    CMatrix& matrix = EnsureMatrix(entity);
    CMatrix inverse = Invert(matrix);
    CColSphere local = *sphere;
    local.m_vecCentre = inverse * sphere->m_vecCentre;
    CColModel& model = entity->GetColModel();
    CCollisionData* data = model.m_pColData;
    if (!data) return false;
    for (int i = 0; i < data->m_nNoOfSpheres; ++i)
        if (TestSphereSphere(local, data->m_pSphereArray[i])) return true;
    for (int i = 0; i < data->m_nNoOfBoxes; ++i)
        if (TestSphereBox(local, data->m_pBoxArray[i])) return true;
    CalculateTrianglePlanes(data);
    for (int i = 0; i < data->m_nNoOfTriangles; ++i)
        if (TestSphereTriangle(local, data->m_pTriCompressedVectorArray,
                               data->m_pTriangleArray[i],
                               data->m_pTrianglePlaneArray[i]))
            return true;
    return false;
}
