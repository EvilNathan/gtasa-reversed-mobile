// Host tests for CPlantLocTri::Add/Release (reversed, not
// device-verified). Symbols already reversed in other TUs get
// weak out-of-line stubs up front (strong definitions there win
// when linked together); libc rand is used for real.

#undef NDEBUG
#include "../source/game/Renderer/PlantLocTri.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "../source/game/Maths/Maths.h"   // CrossProduct decl
#include "../source/game/Renderer/PlantMgr.h" // list heads

static int failures;
#define CHECK(cond)                                                        \
    do {                                                                   \
        if (!(cond)) {                                                     \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            failures++;                                                    \
        }                                                                  \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 0.0001f)

// Layout-only view of CPlantSurfProp (canonical header cannot be
// included with ProcObjects.h, see PlantLocTri.h).
struct TestPlantData {
    uint8 m_pad[0x1C];
    float m_fDensity;
    uint8 m_pad2[0x8];
};
struct TestSurfProp {
    uint16 m_nPlantSlotID;
    uint8 m_pad[0x2];
    TestPlantData m_PlantData[3];
};
static_assert(sizeof(TestSurfProp) == 0x7C, "TestSurfProp size");

static TestSurfProp g_prop;
static TestSurfProp* g_propResult = &g_prop;
static int g_getSurfCalls;
static uint16 g_getSurfArg;
static int g_removedCalls;
static CPlantLocTri* g_removedTri;

// ---- weak stubs (already reversed elsewhere) ------------------------
__attribute__((weak)) CPlantLocTri* CPlantMgr::m_UnusedLocTriListHead;
__attribute__((weak)) CPlantLocTri* CPlantMgr::m_CloseLocTriListHead[4];
__attribute__((weak)) alignas(16) char stub_gProcObjMan[sizeof(
    ProcObjectMan_c)] asm("g_procObjMan");

__attribute__((weak)) void ProcObjectMan_c::ProcessTriangleRemoved(
    CPlantLocTri* tri) {
    g_removedCalls++;
    g_removedTri = tri;
}

__attribute__((weak)) TestSurfProp* stub_getSurfProperties(uint16)
    asm("_ZN17CPlantSurfPropMgr17GetSurfPropertiesEt");
__attribute__((weak)) TestSurfProp* stub_getSurfProperties(
    uint16 surfaceType) {
    g_getSurfCalls++;
    g_getSurfArg = surfaceType;
    return g_propResult;
}

__attribute__((weak)) CVector CrossProduct(const CVector& a,
                                           const CVector& b) {
    return CVector(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z,
                   a.x * b.y - a.y * b.x);
}

// ---- helpers ----------------------------------------------------------
static CPlantLocTri g_tris[4];

static void resetAll() {
    std::memset(static_cast<void*>(g_tris), 0, sizeof(g_tris));
    std::memset(&g_prop, 0, sizeof(g_prop));
    g_propResult = &g_prop;
    g_getSurfCalls = 0;
    g_getSurfArg = 0;
    g_removedCalls = 0;
    g_removedTri = nullptr;
    CPlantMgr::m_UnusedLocTriListHead = nullptr;
    for (CPlantLocTri*& head : CPlantMgr::m_CloseLocTriListHead)
        head = nullptr;
}

// Link tris[first..last] as a list and return its head.
static CPlantLocTri* linkList(int first, int last) {
    for (int i = first; i <= last; i++) {
        g_tris[i].m_pNextTri = i < last ? &g_tris[i + 1] : nullptr;
        g_tris[i].m_pPrevTri = i > first ? &g_tris[i - 1] : nullptr;
    }
    return &g_tris[first];
}

static void setDensities(float d0, float d1, float d2) {
    g_prop.m_PlantData[0].m_fDensity = d0;
    g_prop.m_PlantData[1].m_fDensity = d1;
    g_prop.m_PlantData[2].m_fDensity = d2;
}

// Right triangle, legs 2: area = 2, centre (2/3, 2/3, 0).
static const RwV3d kV1{0.0f, 0.0f, 0.0f};
static const RwV3d kV2{2.0f, 0.0f, 0.0f};
static const RwV3d kV3{0.0f, 2.0f, 0.0f};

int main() {
    // Add plants+objects, success: counts trunc(density * area),
    // seeds from rand() * 2^-31, moved unused -> close[slot].
    {
        resetAll();
        CPlantMgr::m_UnusedLocTriListHead = linkList(0, 1);
        g_prop.m_nPlantSlotID = 1;
        setDensities(1.5f, 0.5f, 2.25f); // counts 3, 1, 4
        g_tris[0].m_pad = 0x15;
        g_tris[0].m_createdObjects = 1;
        float expectedSeed[3];
        std::srand(42);
        for (float& seed : expectedSeed)
            seed = static_cast<float>(std::rand()) * 4.656612873077393e-10f;
        std::srand(42);
        CPlantLocTri* result =
            PlantLocTriAdd(&g_tris[0], kV1, kV2, kV3, 7, 200, 1, 1);
        CHECK(result == &g_tris[0]);
        CHECK(g_getSurfCalls == 1 && g_getSurfArg == 7);
        CHECK(CPlantMgr::m_UnusedLocTriListHead == &g_tris[1]);
        CHECK(g_tris[1].m_pPrevTri == nullptr);
        CHECK(CPlantMgr::m_CloseLocTriListHead[1] == &g_tris[0]);
        CHECK(g_tris[0].m_pNextTri == nullptr);
        CHECK(g_tris[0].m_pPrevTri == nullptr);
        CHECK_F(g_tris[0].m_Center.x, 2.0f / 3.0f);
        CHECK_F(g_tris[0].m_Center.y, 2.0f / 3.0f);
        CHECK_F(g_tris[0].m_Center.z, 0.0f);
        CHECK_F(g_tris[0].m_SphereRadius,
                std::sqrt(8.0f / 9.0f) * 1.75f);
        CHECK(g_tris[0].m_nMaxNumPlants[0] == 3);
        CHECK(g_tris[0].m_nMaxNumPlants[1] == 1);
        CHECK(g_tris[0].m_nMaxNumPlants[2] == 4);
        for (int i = 0; i < 3; i++)
            CHECK(g_tris[0].m_Seed[i] == expectedSeed[i]);
        CHECK(g_tris[0].m_nSurfaceType == 7);
        CHECK(g_tris[0].m_nLighting == 200);
        CHECK(g_tris[0].m_createsPlants == 1);
        CHECK(g_tris[0].m_createsObjects == 1);
        CHECK(g_tris[0].m_createdObjects == 0);
        CHECK(g_tris[0].m_pad == 0x15);
    }

    // Add objects-only (flag bytes truncated to bit 0): close[3],
    // no surface lookup, seeds/counts stale.
    {
        resetAll();
        CPlantMgr::m_UnusedLocTriListHead = linkList(0, 1);
        g_propResult = nullptr;
        g_tris[0].m_nMaxNumPlants[0] = 99;
        g_tris[0].m_Seed[0] = 0.25f;
        CPlantLocTri* result =
            PlantLocTriAdd(&g_tris[0], kV1, kV2, kV3, 9, 3, 2, 3);
        CHECK(result == &g_tris[0]);
        CHECK(g_getSurfCalls == 0);
        CHECK(CPlantMgr::m_CloseLocTriListHead[3] == &g_tris[0]);
        CHECK(CPlantMgr::m_UnusedLocTriListHead == &g_tris[1]);
        CHECK(g_tris[0].m_createsPlants == 0);
        CHECK(g_tris[0].m_createsObjects == 1);
        CHECK(g_tris[0].m_nMaxNumPlants[0] == 99);
        CHECK(g_tris[0].m_Seed[0] == 0.25f);
    }

    // Add plants-only with zero total count: nullptr, still in
    // the unused list but already mutated, seeds/counts stale.
    {
        resetAll();
        CPlantMgr::m_UnusedLocTriListHead = linkList(0, 1);
        g_prop.m_nPlantSlotID = 2;
        setDensities(0.1f, 0.1f, 0.1f); // counts 0, 0, 0
        g_tris[0].m_nMaxNumPlants[1] = 77;
        g_tris[0].m_Seed[1] = 0.5f;
        CPlantLocTri* result =
            PlantLocTriAdd(&g_tris[0], kV1, kV2, kV3, 5, 6, 1, 0);
        CHECK(result == nullptr);
        CHECK(CPlantMgr::m_UnusedLocTriListHead == &g_tris[0]);
        CHECK(g_tris[0].m_pNextTri == &g_tris[1]);
        CHECK(g_tris[1].m_pPrevTri == &g_tris[0]);
        CHECK(CPlantMgr::m_CloseLocTriListHead[2] == nullptr);
        CHECK(g_tris[0].m_nSurfaceType == 5);
        CHECK(g_tris[0].m_createsPlants == 1);
        CHECK_F(g_tris[0].m_Center.x, 2.0f / 3.0f);
        CHECK(g_tris[0].m_nMaxNumPlants[1] == 77);
        CHECK(g_tris[0].m_Seed[1] == 0.5f);
    }

    // Add plants+objects with zero count: demoted to
    // objects-only on close[3], seeds/counts stale.
    {
        resetAll();
        CPlantMgr::m_UnusedLocTriListHead = linkList(0, 0);
        g_prop.m_nPlantSlotID = 0;
        setDensities(0.0f, 0.0f, 0.0f);
        g_tris[0].m_nMaxNumPlants[2] = 55;
        CPlantLocTri* result =
            PlantLocTriAdd(&g_tris[0], kV1, kV2, kV3, 5, 6, 1, 1);
        CHECK(result == &g_tris[0]);
        CHECK(CPlantMgr::m_CloseLocTriListHead[3] == &g_tris[0]);
        CHECK(CPlantMgr::m_CloseLocTriListHead[0] == nullptr);
        CHECK(CPlantMgr::m_UnusedLocTriListHead == nullptr);
        CHECK(g_tris[0].m_createsPlants == 0);
        CHECK(g_tris[0].m_createsObjects == 1);
        CHECK(g_tris[0].m_nMaxNumPlants[2] == 55);
    }

    // Add with no surface properties: nullptr, still unused.
    // Negative density: count wraps through uint16.
    {
        resetAll();
        CPlantMgr::m_UnusedLocTriListHead = linkList(0, 0);
        g_propResult = nullptr;
        CHECK(PlantLocTriAdd(&g_tris[0], kV1, kV2, kV3, 250, 6, 1, 0) ==
              nullptr);
        CHECK(CPlantMgr::m_UnusedLocTriListHead == &g_tris[0]);
        CHECK(g_tris[0].m_nSurfaceType == 250);

        resetAll();
        CPlantMgr::m_UnusedLocTriListHead = linkList(0, 0);
        g_prop.m_nPlantSlotID = 2;
        setDensities(-0.75f, 0.0f, 0.0f); // count -1
        CHECK(PlantLocTriAdd(&g_tris[0], kV1, kV2, kV3, 5, 6, 1, 0) ==
              &g_tris[0]);
        CHECK(g_tris[0].m_nMaxNumPlants[0] == 0xFFFF);
        CHECK(CPlantMgr::m_CloseLocTriListHead[2] == &g_tris[0]);
    }

    // Release a head plants triangle with created objects:
    // ProcessTriangleRemoved, counts zeroed, surface 0xFF,
    // pushed on the unused list, pad/lighting/seeds untouched.
    {
        resetAll();
        CPlantMgr::m_CloseLocTriListHead[2] = linkList(0, 1);
        CPlantMgr::m_UnusedLocTriListHead = linkList(2, 2);
        g_prop.m_nPlantSlotID = 2;
        g_tris[0].m_nSurfaceType = 11;
        g_tris[0].m_nLighting = 123;
        g_tris[0].m_createsPlants = 1;
        g_tris[0].m_createsObjects = 1;
        g_tris[0].m_createdObjects = 1;
        g_tris[0].m_pad = 0x0A;
        g_tris[0].m_nMaxNumPlants[0] = 3;
        g_tris[0].m_nMaxNumPlants[1] = 4;
        g_tris[0].m_nMaxNumPlants[2] = 5;
        g_tris[0].m_Seed[0] = 0.75f;
        PlantLocTriRelease(&g_tris[0]);
        CHECK(g_removedCalls == 1 && g_removedTri == &g_tris[0]);
        CHECK(g_getSurfCalls == 1 && g_getSurfArg == 11);
        CHECK(CPlantMgr::m_CloseLocTriListHead[2] == &g_tris[1]);
        CHECK(g_tris[1].m_pPrevTri == nullptr);
        CHECK(CPlantMgr::m_UnusedLocTriListHead == &g_tris[0]);
        CHECK(g_tris[0].m_pNextTri == &g_tris[2]);
        CHECK(g_tris[2].m_pPrevTri == &g_tris[0]);
        CHECK(g_tris[0].m_nSurfaceType == 0xFF);
        CHECK(g_tris[0].m_nMaxNumPlants[0] == 0);
        CHECK(g_tris[0].m_nMaxNumPlants[1] == 0);
        CHECK(g_tris[0].m_nMaxNumPlants[2] == 0);
        CHECK(g_tris[0].m_createsPlants == 0);
        CHECK(g_tris[0].m_createsObjects == 0);
        CHECK(g_tris[0].m_createdObjects == 0);
        CHECK(g_tris[0].m_pad == 0x0A);
        CHECK(g_tris[0].m_nLighting == 123);
        CHECK(g_tris[0].m_Seed[0] == 0.75f);
    }

    // Release a non-head plants triangle with null surface
    // properties: prop is never dereferenced (quirk), neighbours
    // are relinked.
    {
        resetAll();
        CPlantMgr::m_CloseLocTriListHead[1] = linkList(0, 2);
        g_propResult = nullptr;
        g_tris[1].m_nSurfaceType = 250;
        g_tris[1].m_createsPlants = 1;
        PlantLocTriRelease(&g_tris[1]);
        CHECK(g_getSurfCalls == 1);
        CHECK(g_removedCalls == 0);
        CHECK(g_tris[0].m_pNextTri == &g_tris[2]);
        CHECK(g_tris[2].m_pPrevTri == &g_tris[0]);
        CHECK(CPlantMgr::m_UnusedLocTriListHead == &g_tris[1]);
        CHECK(g_tris[1].m_nSurfaceType == 0xFF);
    }

    // Release objects-only: close[3], surface 0xFE, no surface
    // lookup; created objects still removed. Bits 0 take the
    // plants path (surface 0xFF).
    {
        resetAll();
        CPlantMgr::m_CloseLocTriListHead[3] = linkList(0, 1);
        g_propResult = nullptr;
        g_tris[0].m_createsObjects = 1;
        g_tris[0].m_createdObjects = 1;
        PlantLocTriRelease(&g_tris[0]);
        CHECK(g_getSurfCalls == 0);
        CHECK(g_removedCalls == 1);
        CHECK(CPlantMgr::m_CloseLocTriListHead[3] == &g_tris[1]);
        CHECK(g_tris[0].m_nSurfaceType == 0xFE);
        CHECK(CPlantMgr::m_UnusedLocTriListHead == &g_tris[0]);

        resetAll();
        CPlantMgr::m_CloseLocTriListHead[0] = linkList(0, 0);
        g_prop.m_nPlantSlotID = 0;
        PlantLocTriRelease(&g_tris[0]);
        CHECK(g_getSurfCalls == 1);
        CHECK(g_tris[0].m_nSurfaceType == 0xFF);
        CHECK(CPlantMgr::m_UnusedLocTriListHead == &g_tris[0]);
    }

    if (failures == 0)
        std::printf("test_plant_loc_tri: all checks passed\n");
    return failures ? 1 : 0;
}
