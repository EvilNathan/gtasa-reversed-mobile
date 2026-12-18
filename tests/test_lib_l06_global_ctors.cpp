// Host test for L06 global constructors (reversed, not
// device-verified). All externals from L06GlobalCtors.h are stubbed
// here; stub ctors/dtors log (kind, object, args) so call order and
// arguments can be checked against the disassembly. __cxa_atexit
// is also stubbed to record registrations instead of running them
// (the test process has no static dtors that must run).

#include "../source/library/global_ctors/L06GlobalCtors.h"

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

using namespace gtasa_lib_l06;

static int failures;
#define CHECK(cond)                                                        \
    do {                                                                   \
        if (!(cond)) {                                                     \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            failures++;                                                    \
        }                                                                  \
    } while (0)

// ---- call log -------------------------------------------------------
struct Call {
    std::string kind;
    const void* self;
    int a, b, c, d;
};
static std::vector<Call> g_calls;
static void Log(const char* kind, const void* self, int a = 0, int b = 0,
                int c = 0, int d = 0) {
    g_calls.push_back({kind, self, a, b, c, d});
}

// ---- __cxa_atexit stub ----------------------------------------------
struct AtexitReg {
    void (*func)(void*);
    void* arg;
    void* dso;
};
static std::vector<AtexitReg> g_atexit;
extern "C" int __cxa_atexit(void (*func)(void*), void* arg, void* dso) {
    g_atexit.push_back({func, arg, dso});
    Log("atexit", arg);
    return 0;
}
extern "C" void* __dso_handle;

// ---- stub objects (poisoned before each run) -------------------------
namespace gtasa_lib_l06 {
C3dMarkerStorage m_aMarkerArray[32];
CRGBA m_colDiamond;
CAEWeatherAudioEntityStorage m_WeatherAudioEntity;
const char CAEWeatherAudioEntity_vtable[0x18] = {};
CMemoryHeapStorage gMainHeap, gSmallHeap, gScratchPadHeap;
MemIdStackStorage m_idStack;
CColModelStorage ms_PelletTestCol;
WinJoyEntryStorage AllValidWinJoys[2];
CMatrixStorage MarketingCamBaseRotation;

// ---- stub ctors/dtors -------------------------------------------------
void CRGBA_ctor(CRGBA* self, std::uint8_t r, std::uint8_t g,
                std::uint8_t b, std::uint8_t a) {
    self->r = r; self->g = g; self->b = b; self->a = a;
    Log("CRGBA", self, r, g, b, a);
}
void CMatrix_dtor(void* self) { Log("CMatrixDtor", self); }
void CAEAudioEntity_dtor(void* self) { Log("CAEAudioEntityDtor", self); }
void CMemoryHeap_ctor(CMemoryHeapStorage* self) {
    Log("CMemoryHeap", self);
}
void CColModel_ctor(CColModelStorage* self) { Log("CColModel", self); }
void CColModel_dtor(void* self) { Log("CColModelDtor", self); }
} // namespace gtasa_lib_l06

// ---- helpers ----------------------------------------------------------
static bool ColourIs(const CRGBA& c, int r, int g, int b, int a) {
    return c.r == r && c.g == g && c.b == b && c.a == a;
}
static void CheckMissionColours(const CRGBA& marker, const CRGBA& arrow,
                                const CRGBA& tube, const CRGBA& torus) {
    CHECK(ColourIs(marker, 255, 0, 0, 255));
    CHECK(ColourIs(arrow, 255, 255, 0, 255));
    CHECK(ColourIs(tube, 255, 0, 0, 100));
    CHECK(ColourIs(torus, 255, 0, 0, 255));
}
// First 4 logged calls must be the mission colours in order.
static void CheckColourCallOrder(const CRGBA* objs[4]) {
    const int want[4][4] = {{255, 0, 0, 255}, {255, 255, 0, 255},
                            {255, 0, 0, 100}, {255, 0, 0, 255}};
    CHECK(g_calls.size() >= 4);
    for (int i = 0; i < 4 && i < (int)g_calls.size(); ++i) {
        CHECK(g_calls[i].kind == "CRGBA");
        CHECK(g_calls[i].self == objs[i]);
        CHECK(g_calls[i].a == want[i][0] && g_calls[i].b == want[i][1] &&
              g_calls[i].c == want[i][2] && g_calls[i].d == want[i][3]);
    }
}
static void Reset() {
    g_calls.clear();
    g_atexit.clear();
}

int main() {
    // ---- specialfx ----
    Reset();
    std::memset(m_aMarkerArray, 0xAA, sizeof(m_aMarkerArray));
    std::memset(&m_colDiamond, 0xAA, sizeof(m_colDiamond));
    GlobalSubI_specialfx_cpp();
    CheckMissionColours(COLMISSIONMARKER_specialfx,
                        COLMISSIONARROW_specialfx,
                        COLMISSIONTUBE_specialfx,
                        COLMISSIONTORUS_specialfx);
    {
        const CRGBA* objs[4] = {&COLMISSIONMARKER_specialfx,
                                &COLMISSIONARROW_specialfx,
                                &COLMISSIONTUBE_specialfx,
                                &COLMISSIONTORUS_specialfx};
        CheckColourCallOrder(objs);
    }
    for (int i = 0; i < 32; ++i) {
        CHECK(m_aMarkerArray[i].mat_pRwMat == nullptr);
        CHECK(m_aMarkerArray[i].mat_owner == 0);
        // Untouched bytes stay poisoned: only +0x40/+0x48 written.
        CHECK((unsigned char)m_aMarkerArray[i].pad00[0] == 0xAA);
        CHECK((unsigned char)m_aMarkerArray[i].pad4c[0] == 0xAA);
    }
    CHECK(ColourIs(m_colDiamond, 255, 255, 255, 255));
    // atexit(array dtor, nullptr) registered before m_colDiamond ctor.
    CHECK(g_atexit.size() == 1);
    CHECK(g_atexit[0].func ==
          reinterpret_cast<void (*)(void*)>(&GlobalArrayDtor_specialfx));
    CHECK(g_atexit[0].arg == nullptr);
    CHECK(g_atexit[0].dso == __dso_handle);
    CHECK(g_calls.size() == 6);
    CHECK(g_calls[4].kind == "atexit");
    CHECK(g_calls[5].kind == "CRGBA" && g_calls[5].self == &m_colDiamond);
    // Array dtor: CMatrix dtor on the matrix subobject
    // (+0x40) of elements 31..0 (orig disasm 0x2398D4:
    // first arg base+0x1648 = 31*0xB8+0x40).
    Reset();
    GlobalArrayDtor_specialfx();
    CHECK(g_calls.size() == 32);
    for (int i = 0; i < 32 && i < (int)g_calls.size(); ++i) {
        CHECK(g_calls[i].kind == "CMatrixDtor");
        CHECK(g_calls[i].self ==
              reinterpret_cast<char*>(&m_aMarkerArray[31 - i]) +
                  0x40);
    }

    // ---- weather ----
    Reset();
    std::memset(&m_WeatherAudioEntity, 0xAA,
                sizeof(m_WeatherAudioEntity));
    GlobalSubI_weather_cpp();
    CheckMissionColours(COLMISSIONMARKER_weather, COLMISSIONARROW_weather,
                        COLMISSIONTUBE_weather, COLMISSIONTORUS_weather);
    {
        const CRGBA* objs[4] = {&COLMISSIONMARKER_weather,
                                &COLMISSIONARROW_weather,
                                &COLMISSIONTUBE_weather,
                                &COLMISSIONTORUS_weather};
        CheckColourCallOrder(objs);
    }
    CHECK(m_WeatherAudioEntity.vtable ==
          CAEWeatherAudioEntity_vtable + 0x10);
    CHECK(m_WeatherAudioEntity.scratchPhysical == nullptr);
    CHECK(m_WeatherAudioEntity.lastThunderIndex == 0);
    CHECK((unsigned char)m_WeatherAudioEntity.pad08[0] == 0xAA);
    CHECK(g_atexit.size() == 1);
    CHECK(g_atexit[0].func == &CAEAudioEntity_dtor);
    CHECK(g_atexit[0].arg == &m_WeatherAudioEntity);
    CHECK(g_atexit[0].dso == __dso_handle);

    // ---- MemoryMgr ----
    Reset();
    m_idStack.count = 12345;
    GlobalSubI_MemoryMgr_cpp();
    CHECK(g_calls.size() == 3);
    CHECK(g_calls[0].kind == "CMemoryHeap" && g_calls[0].self == &gMainHeap);
    CHECK(g_calls[1].kind == "CMemoryHeap" &&
          g_calls[1].self == &gSmallHeap);
    CHECK(g_calls[2].kind == "CMemoryHeap" &&
          g_calls[2].self == &gScratchPadHeap);
    CHECK(m_idStack.count == 0);
    CHECK(g_atexit.empty());

    // ---- ProjectileInfo ----
    Reset();
    GlobalSubI_ProjectileInfo_cpp();
    CheckMissionColours(COLMISSIONMARKER_ProjectileInfo,
                        COLMISSIONARROW_ProjectileInfo,
                        COLMISSIONTUBE_ProjectileInfo,
                        COLMISSIONTORUS_ProjectileInfo);
    {
        const CRGBA* objs[4] = {&COLMISSIONMARKER_ProjectileInfo,
                                &COLMISSIONARROW_ProjectileInfo,
                                &COLMISSIONTUBE_ProjectileInfo,
                                &COLMISSIONTORUS_ProjectileInfo};
        CheckColourCallOrder(objs);
    }
    CHECK(g_calls.size() == 4);
    CHECK(g_atexit.empty());

    // ---- Weapon ----
    Reset();
    GlobalSubI_Weapon_cpp();
    CheckMissionColours(COLMISSIONMARKER_Weapon, COLMISSIONARROW_Weapon,
                        COLMISSIONTUBE_Weapon, COLMISSIONTORUS_Weapon);
    {
        const CRGBA* objs[4] = {&COLMISSIONMARKER_Weapon,
                                &COLMISSIONARROW_Weapon,
                                &COLMISSIONTUBE_Weapon,
                                &COLMISSIONTORUS_Weapon};
        CheckColourCallOrder(objs);
    }
    CHECK(g_calls.size() == 6);
    CHECK(g_calls[4].kind == "CColModel" &&
          g_calls[4].self == &ms_PelletTestCol);
    CHECK(g_calls[5].kind == "atexit");
    CHECK(g_atexit.size() == 1);
    CHECK(g_atexit[0].func == &CColModel_dtor);
    CHECK(g_atexit[0].arg == &ms_PelletTestCol);
    CHECK(g_atexit[0].dso == __dso_handle);

    // ---- WeaponEffects / WeaponInfo ----
    Reset();
    GlobalSubI_WeaponEffects_cpp();
    CHECK(g_calls.size() == 1 && g_calls[0].kind == "atexit");
    CHECK(g_atexit.size() == 1);
    CHECK(g_atexit[0].func ==
          reinterpret_cast<void (*)(void*)>(
              &GlobalArrayDtor_WeaponEffects));
    CHECK(g_atexit[0].arg == nullptr);
    CHECK(g_atexit[0].dso == __dso_handle);
    Reset();
    GlobalSubI_WeaponInfo_cpp();
    CHECK(g_calls.size() == 1 && g_calls[0].kind == "atexit");
    CHECK(g_atexit.size() == 1);
    CHECK(g_atexit[0].func ==
          reinterpret_cast<void (*)(void*)>(&GlobalArrayDtor_WeaponInfo));
    CHECK(g_atexit[0].arg == nullptr);
    CHECK(g_atexit[0].dso == __dso_handle);
    // The array dtors themselves are empty.
    Reset();
    GlobalArrayDtor_WeaponEffects();
    GlobalArrayDtor_WeaponInfo();
    CHECK(g_calls.empty());

    // ---- osw ----
    Reset();
    std::memset(AllValidWinJoys, 0xAA, sizeof(AllValidWinJoys));
    std::memset(&MarketingCamBaseRotation, 0xAA,
                sizeof(MarketingCamBaseRotation));
    GlobalSubI_osw_cpp();
    for (int i = 0; i < 2; ++i) {
        CHECK(AllValidWinJoys[i].field00 == 0);
        CHECK(AllValidWinJoys[i].field04 == 0);
        CHECK(AllValidWinJoys[i].field06 == 0);
        CHECK((unsigned char)AllValidWinJoys[i].pad07[0] == 0xAA);
    }
    CHECK(MarketingCamBaseRotation.m_pRwMat == nullptr);
    CHECK(MarketingCamBaseRotation.m_owner == 0);
    CHECK((unsigned char)MarketingCamBaseRotation.pad00[0] == 0xAA);
    CHECK(g_calls.size() == 1 && g_calls[0].kind == "atexit");
    CHECK(g_atexit.size() == 1);
    CHECK(g_atexit[0].func == &CMatrix_dtor);
    CHECK(g_atexit[0].arg == &MarketingCamBaseRotation);
    CHECK(g_atexit[0].dso == __dso_handle);

    if (failures == 0)
        std::printf("PASS test_lib_l06_global_ctors (8/8 global ctors)\n");
    else
        std::printf("FAILURES: %d\n", failures);
    return failures ? 1 : 0;
}
