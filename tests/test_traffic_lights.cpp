// Host tests for CTrafficLights (reversed, NOT verified on
// device). Stubs for symbols already reversed in other repo
// files are weak (attribute in front, out-of-line
// definitions); stubs for not-yet-reversed symbols are
// strong so they win over weak inert copies in
// tests/collision_stubs.cpp.
#include "../source/game/Control/TrafficLights.h"
#include "../source/game/Core/Entity.h"
#include "../source/game/Core/PathFind.h"

#include <cmath>
#include <cstdio>
#include <cstring>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 1e-4f)

template <typename T>
static T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + off);
}

// ---- fake state ------------------------------------------------------
alignas(16) static char g_entity[0x100];
alignas(16) static char g_matrix[0x50];
alignas(16) static char g_vehicle[0x800];
alignas(16) static char g_modelInfo[0x40];
alignas(16) static char g_effects[4][0x40];
static CCarPathLink g_links[4];
static char g_nodeDummy[16];
static bool g_riots = false;
static int g_riotsCalls = 0;
static int32 g_appearance = 1;
static int g_appearanceCalls = 0;
static float g_atan = 0.0f;
static int g_coronas = 0, g_brights = 0, g_points = 0;
static int g_shadows = 0, g_shinys = 0;
static unsigned long long g_coronaId = 0;
static int g_coronaRgb[4] = {};
static float g_coronaRadius = 0, g_coronaRange = 0;
static CVector g_coronaPos, g_brightPos, g_pointPos, g_shadowPos;
static int g_brightA = -1;
static float g_pointRgb[3] = {};
static int g_shadowRgb[3] = {};
static int g_shinyH[4] = {};
static float g_shinyF[9] = {};
static CVector g_shinyA;

// ---- weak stubs: already reversed elsewhere ---------------------------
__attribute__((weak)) uint32 stub_timer
    asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 0;
__attribute__((weak)) uint8 stub_cheats[128]
    asm("_ZN6CCheat15m_aCheatsActiveE") = {};
__attribute__((weak)) bool stub_riots()
    asm("_ZN10CGameLogic17LaRiotsActiveHereEv");
bool stub_riots() {
    ++g_riotsCalls;
    return g_riots;
}
__attribute__((weak)) float stub_atan(float, float)
    asm("_ZN8CGeneral11GetATanOfXYEff");
float stub_atan(float, float) { return g_atan; }
__attribute__((weak)) void stub_allocateMatrix(void* self)
    asm("_ZN10CPlaceable14AllocateMatrixEv");
void stub_allocateMatrix(void* self) {
    At<void*>(self, 0x18) = g_matrix;
}
__attribute__((weak)) void stub_updateMatrix(const void*, void*)
    asm("_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix");
void stub_updateMatrix(const void*, void*) {}
__attribute__((weak)) int32 stub_appearance(const void*)
    asm("_ZNK8CVehicle20GetVehicleAppearanceEv");
int32 stub_appearance(const void*) {
    ++g_appearanceCalls;
    return g_appearance;
}
alignas(16) __attribute__((weak)) char stub_ThePaths[0x4CA8]
    asm("ThePaths") = {};
alignas(16) __attribute__((weak)) char stub_TheCamera[0x1000]
    asm("TheCamera") = {};
alignas(16) __attribute__((weak)) char stub_msVc[0x16B0]
    asm("_ZN7CClouds5ms_vcE") = {};
__attribute__((weak)) float stub_brightness
    asm("_ZN8CWeather23TrafficLightsBrightnessE") = 0.0f;
__attribute__((weak)) void* stub_modelInfoPtrs[20000]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE") = {};
__attribute__((weak)) void* stub_get2dEffect(void*, int32 i)
    asm("_ZN14CBaseModelInfo11Get2dEffectEi");
void* stub_get2dEffect(void*, int32 i) { return g_effects[i]; }
__attribute__((weak)) CVector stub_matMul(const void* m,
                                          const CVector& v)
    asm("_ZmlRK7CMatrixRK7CVector");
CVector stub_matMul(const void* m, const CVector& v) {
    const float* f = static_cast<const float*>(m);
    return CVector(f[0] * v.x + f[4] * v.y + f[8] * v.z + f[12],
                   f[1] * v.x + f[5] * v.y + f[9] * v.z + f[13],
                   f[2] * v.x + f[6] * v.y + f[10] * v.z + f[14]);
}
__attribute__((weak)) bool stub_storeShadow(
    unsigned long long, uint8, void*, CVector* pos, float, float,
    float, float, int16, uint8 r, uint8 g, uint8 b, float, float,
    float, bool, float)
    asm("_ZN8CShadows17StoreStaticShadowEyhP9RwTextureP7CVector"
        "ffffshhhfffbf");
bool stub_storeShadow(unsigned long long, uint8, void*,
                      CVector* pos, float, float, float, float,
                      int16, uint8 r, uint8 g, uint8 b, float,
                      float, float, bool, float) {
    ++g_shadows;
    g_shadowPos = *pos;
    g_shadowRgb[0] = r; g_shadowRgb[1] = g; g_shadowRgb[2] = b;
    return true;
}

// ---- strong stubs: not yet reversed -----------------------------------
extern "C" char stub_MobileSettings[]
    asm("_ZN14MobileSettings8settingsE");
alignas(16) char stub_MobileSettings[0x5C8] = {};
uint16 MI_TRAFFICLIGHTS = 100;
uint16 MI_TRAFFICLIGHTS_VERTICAL = 101;
uint16 MI_TRAFFICLIGHTS_MIAMI = 102;
uint16 MI_TRAFFICLIGHTS_VEGAS = 103;
uint16 MI_TRAFFICLIGHTS_TWOVERTICAL = 104;
uint16 MI_TRAFFICLIGHTS_3 = 105;
uint16 MI_TRAFFICLIGHTS_4 = 106;
uint16 MI_TRAFFICLIGHTS_5 = 107;
uint16 MI_TRAFFICLIGHTS_GAY = 108;
uint8 aTrafficLightColoursR[4] = {0, 255, 255, 255};
uint8 aTrafficLightColoursG[4] = {255, 128, 0, 0};
uint8 aTrafficLightColoursB[4] = {0, 0, 0, 0};
void* gpShadowExplosionTex = g_nodeDummy;

void stub_corona(unsigned long long id, void*, uint8 r, uint8 g,
                 uint8 b, uint8 a, const CVector& pos, float radius,
                 float range, uint8, uint8, uint8, uint8, uint8,
                 float, bool, float, bool, float, bool, bool)
    asm("_ZN8CCoronas14RegisterCoronaEyP7CEntityhhhhRK7CVector"
        "ffhhhhhfbfbfbb");
void stub_corona(unsigned long long id, void*, uint8 r, uint8 g,
                 uint8 b, uint8 a, const CVector& pos, float radius,
                 float range, uint8, uint8, uint8, uint8, uint8,
                 float, bool, float, bool, float, bool, bool) {
    ++g_coronas;
    g_coronaId = id;
    g_coronaRgb[0] = r; g_coronaRgb[1] = g;
    g_coronaRgb[2] = b; g_coronaRgb[3] = a;
    g_coronaPos = pos;
    g_coronaRadius = radius;
    g_coronaRange = range;
}
void stub_bright(CVector pos, CVector, CVector, CVector, uint8 a,
                 uint8, uint8, uint8)
    asm("_ZN13CBrightLights11RegisterOneE7CVectorS0_S0_S0_hhhh");
void stub_bright(CVector pos, CVector, CVector, CVector, uint8 a,
                 uint8, uint8, uint8) {
    ++g_brights;
    g_brightPos = pos;
    g_brightA = a;
}
void stub_point(uint8, CVector pos, CVector, float, float r,
                float g, float b, uint8, bool, void*)
    asm("_ZN12CPointLights8AddLightEh7CVectorS0_ffffhbP7CEntity");
void stub_point(uint8, CVector pos, CVector, float, float r,
                float g, float b, uint8, bool, void*) {
    ++g_points;
    g_pointPos = pos;
    g_pointRgb[0] = r; g_pointRgb[1] = g; g_pointRgb[2] = b;
}
void stub_shiny(CVector a, CVector, CVector, CVector, float f0,
                float f1, float f2, float f3, float f4, float f5,
                float f6, float f7, uint8 h0, uint8 h1, uint8 h2,
                uint8 h3, float f8)
    asm("_ZN11CShinyTexts11RegisterOneE7CVectorS0_S0_S0_"
        "ffffffffhhhhf");
void stub_shiny(CVector a, CVector, CVector, CVector, float f0,
                float f1, float f2, float f3, float f4, float f5,
                float f6, float f7, uint8 h0, uint8 h1, uint8 h2,
                uint8 h3, float f8) {
    ++g_shinys;
    g_shinyA = a;
    g_shinyF[0] = f0; g_shinyF[1] = f1; g_shinyF[2] = f2;
    g_shinyF[3] = f3; g_shinyF[4] = f4; g_shinyF[5] = f5;
    g_shinyF[6] = f6; g_shinyF[7] = f7; g_shinyF[8] = f8;
    g_shinyH[0] = h0; g_shinyH[1] = h1;
    g_shinyH[2] = h2; g_shinyH[3] = h3;
}

// ---- helpers ----------------------------------------------------------
static void Reset() {
    std::memset(g_entity, 0, sizeof(g_entity));
    std::memset(g_matrix, 0, sizeof(g_matrix));
    std::memset(g_vehicle, 0, sizeof(g_vehicle));
    std::memset(g_modelInfo, 0, sizeof(g_modelInfo));
    std::memset(g_effects, 0, sizeof(g_effects));
    std::memset(stub_ThePaths, 0, sizeof(stub_ThePaths));
    std::memset(stub_TheCamera, 0, sizeof(stub_TheCamera));
    std::memset(stub_msVc, 0, sizeof(stub_msVc));
    std::memset(stub_cheats, 0, sizeof(stub_cheats));
    for (auto& link : g_links)
        link = CCarPathLink{};
    g_riots = false;
    g_appearance = 1;
    g_atan = 0.0f;
    stub_timer = 0;
    stub_brightness = 0.0f;
    g_coronas = g_brights = g_points = g_shadows = g_shinys = 0;
    // identity matrix at (10,20,30)
    float* m = reinterpret_cast<float*>(g_matrix);
    m[0] = m[5] = m[10] = 1.0f;
    m[12] = 10.0f; m[13] = 20.0f; m[14] = 30.0f;
    At<void*>(g_entity, 0x18) = g_matrix;
    At<void*>(g_vehicle, 0x18) = g_matrix;
    At<int32>(stub_MobileSettings, 0x10) = 2;
    At<float>(stub_TheCamera, 0x988) = 1.0f; // camera up z
    At<float>(stub_msVc, 0x40) = 10.0f;
    At<float>(stub_msVc, 0x44) = 10.0f;
    At<float>(stub_msVc, 0x58) = 10.0f;
    for (int i = 0; i < 20000; ++i)
        stub_modelInfoPtrs[i] = g_modelInfo;
}
static CEntity* Ent() {
    return reinterpret_cast<CEntity*>(g_entity);
}
static CVehicle* Veh() {
    return reinterpret_cast<CVehicle*>(g_vehicle);
}
static void SetLink(int slot, uint16 region, uint16 index) {
    At<CLinkAddress>(g_vehicle, 0x4D4 + slot * 2)
        .Set(region, index);
    At<void*>(stub_ThePaths, 0x1008 + region * 8) = g_nodeDummy;
    At<void*>(stub_ThePaths, 0x1248 + region * 8) = g_links;
}

int main() {
    // Light cycles.
    Reset();
    stub_timer = 0;
    CHECK(CTrafficLights::LightForCars1() == 0);
    CHECK(CTrafficLights::LightForCars2() == 2);
    CHECK(CTrafficLights::LightForPeds() == 2);
    stub_timer = 10000;
    CHECK(CTrafficLights::LightForCars1() == 1);
    stub_timer = 12000;
    CHECK(CTrafficLights::LightForCars1() == 2);
    CHECK(CTrafficLights::LightForCars2() == 0);
    stub_timer = 22000;
    CHECK(CTrafficLights::LightForCars2() == 1);
    stub_timer = 24000;
    CHECK(CTrafficLights::LightForCars2() == 2);
    CHECK(CTrafficLights::LightForPeds() == 0);
    stub_timer = 30768;
    CHECK(CTrafficLights::LightForPeds() == 1);
    stub_timer = 32768 + 5000; // wraps
    CHECK(CTrafficLights::LightForCars1() == 0);
    stub_cheats[37] = 1;
    stub_timer = 15000;
    CHECK(CTrafficLights::LightForCars1() == 0);
    CHECK(CTrafficLights::LightForCars2() == 0);
    stub_cheats[37] = 0;
    g_riots = true;
    CHECK(CTrafficLights::LightForCars1() == 0);
    stub_timer = 0x400;
    CHECK(CTrafficLights::LightForCars1_Visual() == 4);
    stub_timer = 0;
    CHECK(CTrafficLights::LightForCars2_Visual() == 1);

    // Orientation / type / MI.
    CHECK(CTrafficLights::FindTrafficLightTypeFromOrientation(
              60.0f) == 2);
    CHECK(CTrafficLights::FindTrafficLightTypeFromOrientation(
              61.0f) == 1);
    CHECK(CTrafficLights::FindTrafficLightTypeFromOrientation(
              150.0f) == 2);
    CHECK(CTrafficLights::FindTrafficLightTypeFromOrientation(
              300.0f) == 1);
    CHECK(CTrafficLights::FindTrafficLightTypeFromOrientation(
              330.0f) == 2);
    Reset();
    g_atan = 1.745329f; // ~100 degrees in radians
    CHECK_F(CTrafficLights::FindOrientationForTrafficLightType(
                Ent()),
            100.0f);
    CHECK(CTrafficLights::FindTrafficLightType(Ent()) == 1);
    CHECK(CTrafficLights::IsMITrafficLight(100));
    CHECK(CTrafficLights::IsMITrafficLight(108));
    CHECK(!CTrafficLights::IsMITrafficLight(999));

    // Bridge.
    Reset();
    SetLink(0, 1, 0); // OldLink
    SetLink(1, 1, 1); // NewLink
    g_links[1].BridgeLights = 1;
    CHECK(CTrafficLights::ShouldCarStopForBridge(Veh()));
    g_links[0].BridgeLights = 1;
    CHECK(!CTrafficLights::ShouldCarStopForBridge(Veh()));
    g_links[0].BridgeLights = 0;
    g_appearance = 3;
    g_appearanceCalls = 0;
    CHECK(!CTrafficLights::ShouldCarStopForBridge(Veh()));
    CHECK(g_appearanceCalls == 1); // heli short-circuits
    g_appearance = 1;
    At<CLinkAddress>(g_vehicle, 0x4D6).SetEmpty();
    CHECK(!CTrafficLights::ShouldCarStopForBridge(Veh()));

    // ShouldCarStopForLight: OldLink cycle 1, red phase.
    Reset();
    SetLink(0, 1, 0);
    g_links[0].TrafficLightsCycle = 1;
    g_links[0].Node1.Set(9, 9); // != OldNode (0,0), no-more flag
    g_links[0].SetCoorsX(0.0f);
    g_links[0].SetCoorsY(0.0f);
    g_links[0].DirXb = 100; // dir (1,0)
    g_links[0].DirYb = 0;
    // vehicle pos from matrix t=(10,20,30): dot=10, invert=0
    // requires -12<dot<0, so no stop; invert=-1 stops.
    stub_timer = 15000; // Cars1 red
    CHECK(!CTrafficLights::ShouldCarStopForLight(Veh(), false));
    At<int8>(g_vehicle, 0x4E5) = -1;
    CHECK(CTrafficLights::ShouldCarStopForLight(Veh(), false));
    stub_timer = 0; // green: whole function false
    CHECK(!CTrafficLights::ShouldCarStopForLight(Veh(), false));
    CHECK(CTrafficLights::ShouldCarStopForLight(Veh(), true));
    // cycle 3 never stops without checkDistance
    g_links[0].TrafficLightsCycle = 3;
    stub_timer = 15000;
    CHECK(!CTrafficLights::ShouldCarStopForLight(Veh(), false));
    CHECK(CTrafficLights::ShouldCarStopForLight(Veh(), true));
    // has-more-neighbours: node must match Node1
    g_links[0].TrafficLightsCycle = 1;
    g_links[0].TrafficLightsNode1HasMoreNeighbours = 1;
    CHECK(!CTrafficLights::ShouldCarStopForLight(Veh(), true));
    At<CNodeAddress>(g_vehicle, 0x4C0).Set(9, 9);
    CHECK(CTrafficLights::ShouldCarStopForLight(Veh(), true));
    // VeryOldLink: status gate + distance 6
    Reset();
    SetLink(2, 1, 0);
    g_links[0].TrafficLightsCycle = 1;
    g_links[0].Node1.Set(9, 9);
    g_links[0].DirXb = 100;
    At<int8>(g_vehicle, 0x4E4) = -1; // dot=10 not < 6
    At<uint8>(g_vehicle, 0x5A) = 3 << 3;
    CHECK(!CTrafficLights::ShouldCarStopForLight(Veh(), true));
    reinterpret_cast<float*>(g_matrix)[12] = 5.0f; // dot=5
    CHECK(CTrafficLights::ShouldCarStopForLight(Veh(), true));
    At<uint8>(g_vehicle, 0x5A) = 0; // status != 3
    CHECK(!CTrafficLights::ShouldCarStopForLight(Veh(), true));

    // DisplayActualLight: green corona + bright + point +
    // shadow + ped red quad (plain MI model).
    Reset();
    At<int16>(g_entity, 0x32) = 100;
    At<uint8>(g_modelInfo, 0x27) = 1;
    At<CVector>(g_effects[0], 0) = CVector(1.0f, 2.0f, 3.0f);
    At<uint8>(g_effects[0], 0x10) = 0;   // green effect
    At<uint8>(g_effects[0], 0x11) = 255;
    g_atan = 1.745329f; // type 1
    stub_timer = 0;     // Cars1 green, peds red
    stub_brightness = 1.0f;
    CTrafficLights::DisplayActualLight(Ent());
    CHECK(g_coronas == 1 && g_brights == 1);
    CHECK(g_coronaId ==
          reinterpret_cast<unsigned long long>(g_entity));
    CHECK(g_coronaRgb[0] == 0 && g_coronaRgb[1] == 178 &&
          g_coronaRgb[2] == 0 && g_coronaRgb[3] == 255);
    CHECK_F(g_coronaRadius, 1.75f);
    CHECK_F(g_coronaRange, 50.0f);
    CHECK_F(g_coronaPos.x, 11.0f);
    CHECK_F(g_coronaPos.y, 22.0f);
    CHECK_F(g_coronaPos.z, 33.0f);
    CHECK(g_brightA == 1); // base 1 + state 0
    CHECK(g_points == 1 && g_shadows == 1);
    CHECK_F(g_pointRgb[1], 50.0f * 0.0015686274f);
    CHECK_F(g_pointRgb[2], 0.07843137f);
    CHECK(g_shadowRgb[1] == 31);
    CHECK(g_shinys == 1 && g_shinyH[1] == 255 &&
          g_shinyH[2] == 0);
    CHECK_F(g_shinyF[8], 60.0f);
    // gates: zz < 0.96, damaged flag
    reinterpret_cast<float*>(g_matrix)[10] = 0.5f;
    CTrafficLights::DisplayActualLight(Ent());
    CHECK(g_coronas == 1);
    reinterpret_cast<float*>(g_matrix)[10] = 1.0f;
    At<uint32>(g_entity, 0x28) = 1u << 9;
    CTrafficLights::DisplayActualLight(Ent());
    CHECK(g_coronas == 1);
    At<uint32>(g_entity, 0x28) = 0;
    // MobileSettings gate + sign reject
    At<int32>(stub_MobileSettings, 0x10) = 1;
    CTrafficLights::DisplayActualLight(Ent());
    CHECK(g_coronas == 1);
    At<int32>(stub_MobileSettings, 0x10) = 2;
    At<float>(stub_TheCamera, 0x988) = 0.0f;
    reinterpret_cast<float*>(g_matrix)[6] = 1.0f; // zy
    At<float>(stub_TheCamera, 0x980) = 0.0f;
    At<float>(stub_TheCamera, 0x988) = 1.0f; // upDot = 1 > 0,
    // effect z > 0: same sign, rejected (but still averaged)
    CTrafficLights::DisplayActualLight(Ent());
    CHECK(g_coronas == 1);
    CHECK(g_points == 3); // avg still registered
    // ped green quad
    Reset();
    At<int16>(g_entity, 0x32) = 106; // MI_TRAFFICLIGHTS_4
    g_atan = 0.0f;                   // type 2
    stub_timer = 25000; // Cars2 red, peds green
    CTrafficLights::DisplayActualLight(Ent());
    CHECK(g_shinys == 1 && g_shinyH[1] == 255 &&
          g_shinyH[2] == 255 && g_shinyH[3] == 255);
    CHECK_F(g_shinyF[0], 1.0f);
    // ped amber flashing: only when timer bit 8 set
    stub_timer = 30768; // peds 1, timer bit 8 clear
    CHECK((30768 & 0x100) == 0);
    CTrafficLights::DisplayActualLight(Ent());
    CHECK(g_shinys == 1);
    stub_timer = 30768 | 0x100;
    CTrafficLights::DisplayActualLight(Ent());
    CHECK(g_shinys == 2);
    // riot flash state 3: no corona/point/shadow
    Reset();
    At<int16>(g_entity, 0x32) = 105;
    At<uint8>(g_modelInfo, 0x27) = 1;
    At<CVector>(g_effects[0], 0) = CVector(0.0f, 0.0f, 1.0f);
    At<uint8>(g_effects[0], 0x10) = 255;
    At<uint8>(g_effects[0], 0x11) = 0;
    g_riots = true;
    stub_timer = 0x400;
    stub_brightness = 1.0f;
    CTrafficLights::DisplayActualLight(Ent());
    CHECK(g_coronas == 0 && g_points == 0 && g_shadows == 0);

    if (failures == 0)
        std::printf("test_traffic_lights: all checks passed\n");
    return failures ? 1 : 0;
}
