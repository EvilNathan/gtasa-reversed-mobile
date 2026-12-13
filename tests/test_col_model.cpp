// Host tests for CColModel/CCollisionData/CColTrianglePlane.
// No device, no game process. Externals are stubbed here:
// CMemoryMgr::Malloc/Free wrap malloc/free with counters,
// CCollision::RemoveTrianglePlanes only counts calls, and
// CrossProduct reproduces the original's flipped sign (b x a,
// TERAMATI 0x538EC4) until Maths/Vector.cpp is reversed.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>

#include "../source/game/Collision/ColModel.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

static bool Near(float a, float b) { return std::fabs(a - b) < 1e-5f; }

static int g_mgrMallocs = 0;
static int g_mgrFrees = 0;
static int g_removePlanesCalls = 0;

void* CMemoryMgr::Malloc(unsigned long size) {
    ++g_mgrMallocs;
    return std::malloc(size);
}
void CMemoryMgr::Free(void* ptr) {
    ++g_mgrFrees;
    std::free(ptr);
}
void CCollision::RemoveTrianglePlanes(CCollisionData*) {
    ++g_removePlanesCalls;
}
CVector CrossProduct(const CVector& a, const CVector& b) {
    return CVector(b.y * a.z - b.z * a.y, b.z * a.x - b.x * a.z,
                   b.x * a.y - b.y * a.x);
}
CColModelPool* CPools::ms_pColModelPool = nullptr;

int main() {
    // CColTrianglePlane::Set: CCW triangle in z=2 plane -> +z normal,
    // offset 2, principal axis 4. Reversed winding -> -z, axis 5.
    {
        CVector verts[3] = {CVector(0, 0, 2), CVector(1, 0, 2),
                            CVector(0, 1, 2)};
        CColTriangle tri{0, 1, 2, 0, 0};
        CColTrianglePlane plane;
        plane.Set(verts, tri);
        CHECK(Near(plane.m_compressedNormal.x, 0) &&
              Near(plane.m_compressedNormal.y, 0) &&
              Near(plane.m_compressedNormal.z, 1));
        CHECK(Near(plane.m_compressedNormalOffset, 2));
        CHECK(plane.m_nPrincipalAxis == 4);
        CColTriangle rev{0, 2, 1, 0, 0};
        plane.Set(verts, rev);
        CHECK(Near(plane.m_compressedNormal.z, -1));
        CHECK(Near(plane.m_compressedNormalOffset, -2));
        CHECK(plane.m_nPrincipalAxis == 5);
        // Degenerate triangle: Normalise quirk gives normal (1,0,0).
        CColTriangle deg{0, 0, 0, 0, 0};
        plane.Set(verts, deg);
        CHECK(Near(plane.m_compressedNormal.x, 1));
        CHECK(plane.m_nPrincipalAxis == 0);
    }

    // CCollisionData ctor zeroes counts/pointers; flag byte high
    // bits survive (and #0xf8 in the original).
    {
        alignas(CCollisionData) unsigned char buf[sizeof(CCollisionData)];
        std::memset(buf, 0xFF, sizeof(buf));
        CCollisionData* d = new (buf) CCollisionData();
        CHECK(d->m_nNoOfSpheres == 0 && d->m_nNoOfLines == 0);
        CHECK(d->m_pSphereArray == nullptr && d->m_modelSec == nullptr);
        CHECK(d->m_nNoOfShadTriangles == 0);
        CHECK((buf[7] & 0x07) == 0 && (buf[7] & 0xF8) == 0xF8);
    }

    // CColModel ctor: inverted box, level 0, no data, flag byte
    // high bits preserved.
    {
        alignas(CColModel) unsigned char buf[sizeof(CColModel)];
        std::memset(buf, 0xFF, sizeof(buf));
        CColModel* m = ::new (buf) CColModel();
        CHECK(Near(m->m_boxBound.m_vecMin.x, 1) &&
              Near(m->m_boxBound.m_vecMax.x, -1));
        CHECK(m->m_level == 0 && m->m_pColData == nullptr);
        CHECK((buf[0x29] & 0x07) == 0 && (buf[0x29] & 0xF8) == 0xF8);
        m->~CColModel();
    }

    // AllocateData(6-arg): single block layout, sphere array always
    // set, zero-count arrays null, shadow fields uninitialised
    // (not checked), then MakeMultipleAlloc deep-copies out.
    {
        CColModel model;
        model.AllocateData(2, 1, 3, 4, 2, false);
        CHECK(model.m_useSingleAlloc == 1);
        CCollisionData* d = model.m_pColData;
        CHECK(d->m_nNoOfSpheres == 2 && d->m_nNoOfBoxes == 1 &&
              d->m_nNoOfLines == 3 && d->m_nNoOfTriangles == 2);
        CHECK(d->m_useDisksNotLines == 0);
        char* base = reinterpret_cast<char*>(d);
        CHECK(reinterpret_cast<char*>(d->m_pSphereArray) == base + 0x58);
        CHECK(reinterpret_cast<char*>(d->m_pLineArray) ==
              base + 0x58 + 2 * 0x14);
        CHECK(reinterpret_cast<char*>(d->m_pBoxArray) ==
              base + 0x58 + 2 * 0x14 + 3 * 0x20);
        CHECK(d->m_pTrianglePlaneArray == nullptr);
        d->m_pSphereArray[0].Set(5.0f, CVector(1, 2, 3), 7, 8, 9);
        d->m_pTriCompressedVectorArray[0] = CVector(0, 0, 0);
        d->m_pTriCompressedVectorArray[1] = CVector(1, 0, 0);
        d->m_pTriCompressedVectorArray[2] = CVector(0, 1, 0);
        d->m_pTriCompressedVectorArray[3] = CVector(0, 0, 1);
        d->m_pTriangleArray[0] = CColTriangle{0, 1, 2, 3, 4};
        d->m_pTriangleArray[1] = CColTriangle{0, 2, 3, 5, 6};
        // Shadow fields are garbage in a single alloc; give Copy a
        // sane state before converting.
        d->m_nNoOfShadTriangles = 0;
        d->m_pTriCompressedShadVectorArray = nullptr;
        d->m_pShadTriangleArray = nullptr;
        d->m_hasShadowTris = 0;

        model.CalculateTrianglePlanes();
        CHECK(d->m_pTrianglePlaneArray != nullptr);
        CHECK(Near(d->m_pTrianglePlaneArray[0].m_compressedNormal.z, 1));
        CLink<CCollisionData*>* link =
            reinterpret_cast<CLink<CCollisionData*>*>(0x1234);
        d->SetLinkPtr(link);
        CHECK(d->GetLinkPtr() == link);
        CHECK(d->GetNoVectors() == 4);
        CVector point;
        d->GetTrianglePoint(point, 3);
        CHECK(Near(point.z, 1));

        model.RemoveTrianglePlanes();
        CHECK(d->m_pTrianglePlaneArray == nullptr);
        const int freesBefore = g_mgrFrees;
        model.MakeMultipleAlloc();
        CHECK(model.m_useSingleAlloc == 0);
        CHECK(model.m_pColData != d);
        CHECK(g_mgrFrees > freesBefore);  // single block freed
        CCollisionData* nd = model.m_pColData;
        CHECK(nd->m_nNoOfSpheres == 2 && nd->m_nNoOfTriangles == 2);
        CHECK(Near(nd->m_pSphereArray[0].m_fRadius, 5.0f));
        CHECK(nd->m_pSphereArray[0].m_data.m_nSurfaceType == 7);
        CHECK(nd->m_pTriangleArray[1].m_nIndex3 == 3);
        CHECK(Near(nd->m_pTriCompressedVectorArray[3].z, 1));
        // MakeMultipleAlloc again is a no-op (not single-alloc).
        CCollisionData* keep = model.m_pColData;
        model.MakeMultipleAlloc();
        CHECK(model.m_pColData == keep);
        model.RemoveCollisionVolumes();
        CHECK(model.m_pColData == nullptr);
    }

    // Copy: realloc on count change, reuse on equal count, zero
    // source frees; useColModelSections preserved; shadow copied
    // only with m_hasShadowTris.
    {
        CCollisionData src, dst;
        src.m_useColModelSections = 0;
        dst.m_useColModelSections = 1;
        src.m_nNoOfSpheres = 1;
        src.m_pSphereArray = static_cast<CColSphere*>(
            CMemoryMgr::Malloc(sizeof(CColSphere)));
        src.m_pSphereArray[0].Set(2.0f, CVector(9, 9, 9), 1, 2, 3);
        dst.Copy(src);
        CHECK(dst.m_nNoOfSpheres == 1);
        CHECK(Near(dst.m_pSphereArray[0].m_vecCentre.x, 9));
        CHECK(dst.m_useColModelSections == 1);
        CColSphere* reused = dst.m_pSphereArray;
        src.m_pSphereArray[0].m_fRadius = 3.0f;
        dst.Copy(src);
        CHECK(dst.m_pSphereArray == reused);
        CHECK(Near(dst.m_pSphereArray[0].m_fRadius, 3.0f));
        src.m_nNoOfSpheres = 0;
        dst.Copy(src);
        CHECK(dst.m_nNoOfSpheres == 0 && dst.m_pSphereArray == nullptr);
        src.RemoveCollisionVolumes();
        dst.RemoveCollisionVolumes();
    }

    // RemoveCollisionVolumes: CCollision::RemoveTrianglePlanes is
    // called; shadow counts/flags/modelSec survive (quirk).
    {
        CCollisionData d;
        d.m_nNoOfShadTriangles = 7;
        d.m_hasShadowTris = 1;
        const int callsBefore = g_removePlanesCalls;
        d.RemoveCollisionVolumes();
        CHECK(g_removePlanesCalls == callsBefore + 1);
        CHECK(d.m_nNoOfShadTriangles == 7 && d.m_hasShadowTris == 1);
        CHECK(d.GetNoVectors() == 1);
    }

    // AllocateData() / AllocateData(size) modes and cleanup paths.
    {
        CColModel model;
        model.AllocateData();
        CHECK(model.m_useSingleAlloc == 0 && model.m_pColData != nullptr);
        CHECK(model.m_pColData->m_nNoOfSpheres == 0);
        model.RemoveCollisionVolumes();
        CHECK(model.m_pColData == nullptr);
        model.AllocateData(0x100);
        CHECK(model.m_useSingleAlloc == 1 && model.m_pColData != nullptr);
        const int callsBefore = g_removePlanesCalls;
        model.RemoveCollisionVolumes();
        CHECK(g_removePlanesCalls == callsBefore + 1);
        CHECK(model.m_pColData == nullptr);
    }

    // operator= copies the box and the data, not level/flags.
    {
        CColModel a, b;
        a.AllocateData();
        b.AllocateData();
        a.m_boxBound.Set(CVector(0, 0, 0), CVector(4, 5, 6));
        a.m_level = 9;
        b = a;
        CHECK(Near(b.m_boxBound.m_vecMax.z, 6));
        CHECK(b.m_level == 0);
        a.RemoveCollisionVolumes();
        b.RemoveCollisionVolumes();
    }

    // Pool operator new/delete: scan, generation counter, wrap,
    // full pool returns nullptr, delete rewinds the scan start.
    {
        alignas(CColModel) static unsigned char storage[3 * sizeof(CColModel)];
        int8 flags[3] = {static_cast<int8>(0x80), static_cast<int8>(0x85),
                         0x02};
        CColModelPool pool{reinterpret_cast<CColModel*>(storage), flags,
                           3, -1};
        CPools::ms_pColModelPool = &pool;
        void* p0 = CColModel::operator new(sizeof(CColModel));
        CHECK(p0 == storage);
        CHECK(flags[0] == 1);  // free bit cleared, generation 0 -> 1
        void* p1 = CColModel::operator new(sizeof(CColModel));
        CHECK(p1 == storage + sizeof(CColModel));
        CHECK(flags[1] == 6);  // generation 5 -> 6
        // Slot 2 occupied and the rest now taken: full pool.
        CHECK(CColModel::operator new(sizeof(CColModel)) == nullptr);
        CColModel::operator delete(p0);
        CHECK((flags[0] & 0x80) != 0);
        CHECK(pool.m_nFirstFree == 0);
        void* p2 = CColModel::operator new(sizeof(CColModel));
        CHECK(p2 == storage);
        CHECK(flags[0] == 2);
        CPools::ms_pColModelPool = nullptr;
    }

    if (failures == 0)
        std::printf("test_col_model: PASS\n");
    return failures ? 1 : 0;
}
