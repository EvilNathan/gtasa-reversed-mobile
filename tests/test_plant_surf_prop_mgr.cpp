// Host tests for CPlantSurfPropMgr (reversed, not
// device-verified). CRGBA::CRGBA(uint8,uint8,uint8,uint8) is
// still unmapped, so it gets a strong stub here (original
// mangled name via asm label, out-of-line).

#undef NDEBUG
#include "../source/game/Renderer/PlantSurfPropMgr.h"

#include <cstdio>
#include <cstring>

static int failures;
#define CHECK(cond)                                                        \
    do {                                                                   \
        if (!(cond)) {                                                     \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            failures++;                                                    \
        }                                                                  \
    } while (0)

// ---- strong stub: CRGBA ctor (unmapped) -----------------------------
static int g_rgbaCalls;
static uint8 g_rgbaArgs[4];

void stub_rgbaConstruct(void* self, uint8 r, uint8 g, uint8 b, uint8 a)
    asm("_ZN5CRGBAC1Ehhhh");
void stub_rgbaConstruct(void* self, uint8 r, uint8 g, uint8 b, uint8 a) {
    g_rgbaCalls++;
    g_rgbaArgs[0] = r;
    g_rgbaArgs[1] = g;
    g_rgbaArgs[2] = b;
    g_rgbaArgs[3] = a;
    uint8* bytes = static_cast<uint8*>(self);
    bytes[0] = r;
    bytes[1] = g;
    bytes[2] = b;
    bytes[3] = a;
}

using Mgr = CPlantSurfPropMgr;

static void CheckDefaults() {
    for (int i = 0; i < 57; i++) {
        const CPlantSurfProp& prop = Mgr::m_SurfPropTab[i];
        CHECK(prop.m_nPlantSlotID == 0);
        // Padding bytes are never written by Initialise.
        const uint8* raw = reinterpret_cast<const uint8*>(&prop);
        CHECK(raw[0x02] == 0xAB && raw[0x03] == 0xAB);
        for (int j = 0; j < 3; j++) {
            const CPlantSurfPropPlantData& d = prop.m_PlantData[j];
            CHECK(d.m_nModelID == 0xFFFF);
            CHECK(d.m_nTextureID == 0);
            CHECK(d.m_rgbaColor.r == 0xFF && d.m_rgbaColor.g == 0xFF &&
                  d.m_rgbaColor.b == 0xFF && d.m_rgbaColor.a == 0xFF);
            CHECK(d.m_nIntensity == 0xFF);
            CHECK(d.m_nIntensityVar == 0);
            const uint8* draw = reinterpret_cast<const uint8*>(&d);
            CHECK(draw[0x0A] == 0xAB && draw[0x0B] == 0xAB);
            CHECK(d.m_fScaleXY == 1.0f && d.m_fScaleZ == 1.0f);
            CHECK(d.m_fScaleVarXY == 0.0f && d.m_fScaleVarZ == 0.0f);
            CHECK(d.m_fDensity == 0.0f);
            CHECK(d.m_fWindBendScale == 0.0f && d.m_fWindBendVar == 0.0f);
        }
    }
}

int main() {
    // ctor/dtor/Shutdown are empty and touch no state.
    {
        Mgr mgr;
        Mgr::m_countSurfPropsAllocated = 7;
        Mgr::Shutdown();
        CHECK(Mgr::m_countSurfPropsAllocated == 7);
    }
    CHECK(Mgr::m_countSurfPropsAllocated == 7);

    // Initialise: count reset, pointer tab cleared, pool
    // defaults rewritten field by field (padding survives),
    // one CRGBA(255,255,255,255) call per plant data.
    std::memset(Mgr::m_SurfPropTab, 0xAB, sizeof(Mgr::m_SurfPropTab));
    for (int i = 0; i < 178; i++)
        Mgr::m_SurfPropPtrTab[i] = &Mgr::m_SurfPropTab[0];
    Mgr::m_countSurfPropsAllocated = 999;
    g_rgbaCalls = 0;
    CHECK(Mgr::Initialise() == 1);
    CHECK(Mgr::m_countSurfPropsAllocated == 0);
    for (int i = 0; i < 178; i++)
        CHECK(Mgr::m_SurfPropPtrTab[i] == nullptr);
    CHECK(g_rgbaCalls == 57 * 3);
    CHECK(g_rgbaArgs[0] == 0xFF && g_rgbaArgs[1] == 0xFF &&
          g_rgbaArgs[2] == 0xFF && g_rgbaArgs[3] == 0xFF);
    CheckDefaults();

    // GetSurfProperties: bounds are id > 177 (unsigned).
    CHECK(Mgr::GetSurfProperties(0) == nullptr);
    CHECK(Mgr::GetSurfProperties(177) == nullptr);
    CHECK(Mgr::GetSurfProperties(178) == nullptr);
    CHECK(Mgr::GetSurfProperties(0xFFFF) == nullptr);

    // AllocSurfProperties with flag == 0 hands out pool entries
    // in order and registers them under the surface id.
    CPlantSurfProp* p0 = Mgr::AllocSurfProperties(5, 0);
    CHECK(p0 == &Mgr::m_SurfPropTab[0]);
    CHECK(Mgr::m_countSurfPropsAllocated == 1);
    CHECK(Mgr::GetSurfProperties(5) == p0);
    CPlantSurfProp* p1 = Mgr::AllocSurfProperties(177, 0);
    CHECK(p1 == &Mgr::m_SurfPropTab[1]);
    CHECK(Mgr::GetSurfProperties(177) == p1);
    // Re-allocating the same id overwrites the pointer; the
    // entry contents are not reinitialised.
    p0->m_nPlantSlotID = 42;
    CPlantSurfProp* p2 = Mgr::AllocSurfProperties(5, 0);
    CHECK(p2 == &Mgr::m_SurfPropTab[2]);
    CHECK(Mgr::GetSurfProperties(5) == p2);
    CHECK(p0->m_nPlantSlotID == 42);
    CHECK(Mgr::m_countSurfPropsAllocated == 3);

    // Quirk: a nonzero flag allocates nothing, resets the
    // count to 0 and leaves the pointer tab untouched.
    CHECK(Mgr::AllocSurfProperties(9, 1) == nullptr);
    CHECK(Mgr::m_countSurfPropsAllocated == 0);
    CHECK(Mgr::GetSurfProperties(5) == p2);
    CHECK(Mgr::GetSurfProperties(177) == p1);
    CHECK(Mgr::AllocSurfProperties(9, 0x80) == nullptr);
    CHECK(Mgr::m_countSurfPropsAllocated == 0);
    // The pool restarts from entry 0 after the reset.
    CHECK(Mgr::AllocSurfProperties(9, 0) == &Mgr::m_SurfPropTab[0]);
    CHECK(Mgr::m_countSurfPropsAllocated == 1);

    // Pool exhaustion: 57 entries, then nullptr with the
    // count (and pointer tab) unchanged.
    Mgr::Initialise();
    for (int i = 0; i < 57; i++) {
        CHECK(Mgr::AllocSurfProperties(static_cast<uint16>(i), 0) ==
              &Mgr::m_SurfPropTab[i]);
        CHECK(Mgr::m_countSurfPropsAllocated ==
              static_cast<uint32>(i + 1));
    }
    CHECK(Mgr::AllocSurfProperties(100, 0) == nullptr);
    CHECK(Mgr::m_countSurfPropsAllocated == 57);
    CHECK(Mgr::GetSurfProperties(100) == nullptr);
    // The count check is unsigned: a huge count also fails.
    Mgr::m_countSurfPropsAllocated = 0xFFFFFFFFu;
    CHECK(Mgr::AllocSurfProperties(100, 0) == nullptr);
    CHECK(Mgr::m_countSurfPropsAllocated == 0xFFFFFFFFu);
    // ...but a nonzero flag still resets even that.
    CHECK(Mgr::AllocSurfProperties(100, 1) == nullptr);
    CHECK(Mgr::m_countSurfPropsAllocated == 0);
    // Boundary: count == 56 allocates the last entry.
    Mgr::m_countSurfPropsAllocated = 56;
    CHECK(Mgr::AllocSurfProperties(100, 0) == &Mgr::m_SurfPropTab[56]);
    CHECK(Mgr::m_countSurfPropsAllocated == 57);
    CHECK(Mgr::GetSurfProperties(100) == &Mgr::m_SurfPropTab[56]);

    // LoadPlantsDat ignores its argument and returns 1.
    CHECK(Mgr::LoadPlantsDat(nullptr) == 1);
    CHECK(Mgr::LoadPlantsDat("data/plants.dat") == 1);
    CHECK(Mgr::m_countSurfPropsAllocated == 57);

    if (failures == 0)
        std::printf("test_plant_surf_prop_mgr: all checks passed\n");
    return failures ? 1 : 0;
}
