// Host tests for CPlaneTrails (reversed, not device-verified).
// Externals are stubbed here only; symbols already reversed in
// other TUs and not-yet-reversed sibling functions alike get
// weak out-of-line stubs so a future strong definition wins.

#include "../source/game/Renderer/PlaneTrails.h"

#include "../source/game/Core/Clock.h"
#include "../source/game/Core/TimeCycle.h"
#include "../source/game/Core/Timer.h"
#include "../source/game/Renderer/Weather.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>

#undef NDEBUG
static int failures;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)

// ---- stub state -------------------------------------------------------
struct RegCall {
    int trail;
    CVector point;
};
static RegCall g_reg[16];
static int g_regCount;
struct RenderCall {
    int trail;
    float alpha;
};
static RenderCall g_render[16];
static int g_renderCount;
struct CoronaCall {
    bool registered; // true RegisterCorona, false UpdateCoronaCoors
    unsigned long long id;
    uint8 r, g, b, intensity, type;
    CVector pos;
    float size, range, normalAngle, pull, fade;
    bool tailBools; // any of the 5 bool args set
    uint8 tailBytes; // flare|reflection|los|unused ORed
};
static CoronaCall g_corona[16];
static int g_coronaCount;
// Side effects a stub can apply, to prove Update re-reads
// time/hours per trail.
static uint32 g_regTimeBump;
static uint8 g_regHourSet; // 0xFF = leave hours alone

// ---- weak function stubs ----------------------------------------------
__attribute__((weak)) void stub_trailRegisterPoint(CPlaneTrail* self,
                                                   CVector point)
    asm("_ZN11CPlaneTrail13RegisterPointE7CVector");
__attribute__((weak)) void stub_trailRegisterPoint(CPlaneTrail* self,
                                                   CVector point) {
    g_reg[g_regCount++] = {static_cast<int>(self - CPlaneTrails::aArray),
                           point};
    CTimer::m_snTimeInMilliseconds += g_regTimeBump;
    if (g_regHourSet != 0xFF)
        CClock::ms_nGameClockHours = g_regHourSet;
}

__attribute__((weak)) void stub_trailRender(CPlaneTrail* self,
                                            float alpha)
    asm("_ZN11CPlaneTrail6RenderEf");
__attribute__((weak)) void stub_trailRender(CPlaneTrail* self,
                                            float alpha) {
    g_render[g_renderCount++] = {
        static_cast<int>(self - CPlaneTrails::aArray), alpha};
}

__attribute__((weak)) void stub_registerCorona(
    unsigned long long id, CEntity* entity, uint8 r, uint8 g, uint8 b,
    uint8 intensity, const CVector& pos, float size, float range,
    uint8 type, uint8 flare, uint8 reflection, uint8 los, uint8 unused,
    float normalAngle, bool neon, float pull, bool faded, float fade,
    bool below, bool white)
    asm("_ZN8CCoronas14RegisterCoronaEyP7CEntityhhhhRK7CVectorff"
        "hhhhhfbfbfbb");
__attribute__((weak)) void stub_registerCorona(
    unsigned long long id, CEntity* entity, uint8 r, uint8 g, uint8 b,
    uint8 intensity, const CVector& pos, float size, float range,
    uint8 type, uint8 flare, uint8 reflection, uint8 los, uint8 unused,
    float normalAngle, bool neon, float pull, bool faded, float fade,
    bool below, bool white) {
    CHECK(entity == nullptr);
    CoronaCall& c = g_corona[g_coronaCount++];
    c = {true, id, r, g, b, intensity, type, pos, size, range,
         normalAngle, pull, fade,
         neon || faded || below || white,
         static_cast<uint8>(flare | reflection | los | unused)};
}

__attribute__((weak)) void stub_updateCoronaCoors(unsigned int id,
                                                  const CVector& pos,
                                                  float range,
                                                  float normalAngle)
    asm("_ZN8CCoronas17UpdateCoronaCoorsEjRK7CVectorff");
__attribute__((weak)) void stub_updateCoronaCoors(unsigned int id,
                                                  const CVector& pos,
                                                  float range,
                                                  float normalAngle) {
    CoronaCall& c = g_corona[g_coronaCount++];
    c = {false, id, 0, 0, 0, 0, 0, pos, 0.0f, range, normalAngle,
         0.0f, 0.0f, false, 0};
}

// ---- external statics (owned here for the host test) ------------------
uint32 CTimer::m_snTimeInMilliseconds;
uint8 CClock::ms_nGameClockHours;
float CWeather::CloudCoverage;
float CWeather::Foggyness;
float CWeather::Rain;
CColourSet CTimeCycle::m_CurrentColours;
char g_settings[0x28 * 37]
    asm("_ZN14MobileSettings8settingsE");
static int32& visuals() {
    return *reinterpret_cast<int32*>(g_settings + 0x10);
}

// ---- helpers ----------------------------------------------------------
static void resetState() {
    g_regCount = 0;
    g_renderCount = 0;
    g_coronaCount = 0;
    g_regTimeBump = 0;
    g_regHourSet = 0xFF;
    visuals() = 2;
    CTimer::m_snTimeInMilliseconds = 0;
    CClock::ms_nGameClockHours = 12; // daytime: no coronas
    CWeather::CloudCoverage = 0.0f;
    CWeather::Foggyness = 0.0f;
    CWeather::Rain = 0.0f;
    CTimeCycle::m_CurrentColours = CColourSet();
}
static bool near(float a, float b) { return std::fabs(a - b) < 0.01f; }
static float angleOf(uint32 t) {
    return static_cast<float>(t & 0x1FFFF) * 4.79369e-05f;
}

int main() {
    // Init: zeroes aTimeWhenAdded only, aPoints stale.
    resetState();
    for (auto& trail : CPlaneTrails::aArray) {
        for (auto& p : trail.aPoints)
            p = CVector(1.0f, 2.0f, 3.0f);
        for (auto& t : trail.aTimeWhenAdded)
            t = 12345;
    }
    CPlaneTrails::Init();
    for (auto& trail : CPlaneTrails::aArray) {
        for (auto& t : trail.aTimeWhenAdded)
            CHECK(t == 0);
        CHECK(trail.aPoints[0].x == 1.0f &&
              trail.aPoints[15].z == 3.0f);
    }

    // RegisterPoint forwards to the indexed trail.
    resetState();
    CPlaneTrails::RegisterPoint(CVector(7.0f, 8.0f, 9.0f), 2);
    CHECK(g_regCount == 1 && g_reg[0].trail == 2 &&
          g_reg[0].point.y == 8.0f);

    // Update gate: visuals < 2 does nothing at all.
    resetState();
    visuals() = 1;
    CPlaneTrails::Update();
    CHECK(g_regCount == 0 && g_coronaCount == 0);
    visuals() = -3;
    CPlaneTrails::Update();
    CHECK(g_regCount == 0);

    // Update at t=0, daytime: points on the +y/+x axes.
    resetState();
    CPlaneTrails::Update();
    CHECK(g_regCount == 3 && g_coronaCount == 0);
    CHECK(g_reg[0].trail == 0 && near(g_reg[0].point.x, 0.0f) &&
          near(g_reg[0].point.y, 2200.0f) &&
          g_reg[0].point.z == 550.0f);
    CHECK(g_reg[1].trail == 1 && near(g_reg[1].point.x, 0.0f) &&
          near(g_reg[1].point.y, -2600.0f) &&
          g_reg[1].point.z == 500.0f);
    CHECK(g_reg[2].trail == 2 && near(g_reg[2].point.x, 2100.0f) &&
          near(g_reg[2].point.y, 0.0f) &&
          g_reg[2].point.z == 600.0f);

    // Update at a masked time: angle wraps at 0x20000.
    resetState();
    CTimer::m_snTimeInMilliseconds = 0x20000 + 32768;
    CPlaneTrails::Update();
    float a = angleOf(32768);
    CHECK(near(g_reg[0].point.x, sinf(a) * 2590.0f));
    CHECK(near(g_reg[0].point.y, cosf(a) * 2200.0f));
    CHECK(near(g_reg[1].point.y, cosf(a) * -2600.0f));
    CHECK(near(g_reg[2].point.x, cosf(a) * 2100.0f));
    CHECK(near(g_reg[2].point.y, sinf(a) * 1300.0f));

    // Time is re-read per trail: bump inside RegisterPoint
    // shifts the later trails' angles.
    resetState();
    g_regTimeBump = 32768;
    CPlaneTrails::Update();
    CHECK(near(g_reg[0].point.y, 2200.0f));
    CHECK(near(g_reg[1].point.x, sinf(angleOf(32768)) * 2000.0f));
    CHECK(near(g_reg[2].point.x, cosf(angleOf(65536)) * 2100.0f));

    // Night coronas at hour 0, t=0: bit 9 clear for trail 0,
    // set via +350/+200 phase for trails 1/2? 350/200 < 512,
    // so all three take UpdateCoronaCoors.
    resetState();
    CClock::ms_nGameClockHours = 0;
    CPlaneTrails::Update();
    CHECK(g_coronaCount == 3);
    CHECK(!g_corona[0].registered && g_corona[0].id == 101 &&
          g_corona[0].range == 2000.0f &&
          g_corona[0].normalAngle == 0.0f);
    CHECK(!g_corona[1].registered && g_corona[1].id == 102);
    CHECK(!g_corona[2].registered && g_corona[2].id == 103);
    CHECK(g_corona[0].pos.z == 550.0f &&
          g_corona[1].pos.z == 500.0f &&
          g_corona[2].pos.z == 600.0f);

    // t=200: phase offsets split the trails — trail 0
    // updates (200), trail 1 registers (550, bit 9 set),
    // trail 2 updates (400).
    resetState();
    CClock::ms_nGameClockHours = 0;
    CTimer::m_snTimeInMilliseconds = 200;
    CPlaneTrails::Update();
    CHECK(g_coronaCount == 3);
    CHECK(!g_corona[0].registered);          // 200: bit9 clear
    CHECK(g_corona[1].registered);           // 550: bit9 set
    CHECK(!g_corona[2].registered);          // 400: bit9 clear
    const CoronaCall& c1 = g_corona[1];
    CHECK(c1.id == 102 && c1.r == 255 && c1.g == 255 &&
          c1.b == 128 && c1.intensity == 255 && c1.type == 1);
    CHECK(c1.size == 5.0f && c1.range == 2000.0f &&
          c1.normalAngle == 0.0f && c1.pull == 1.5f &&
          c1.fade == 15.0f && !c1.tailBools && c1.tailBytes == 0);

    // t=512: all three register; colours per trail.
    resetState();
    CClock::ms_nGameClockHours = 3;
    CTimer::m_snTimeInMilliseconds = 512;
    CPlaneTrails::Update();
    CHECK(g_coronaCount == 3);
    CHECK(g_corona[0].registered && g_corona[0].r == 255 &&
          g_corona[0].g == 0 && g_corona[0].b == 0);
    CHECK(g_corona[1].registered);
    CHECK(g_corona[2].registered && g_corona[2].r == 255 &&
          g_corona[2].g == 255 && g_corona[2].b == 255);

    // Night windows differ: hour 23 -> trails 0 skipped
    // (7..23), 1 and 2 active; hour 6 -> only trail 2
    // skipped (6..21); hour 22 -> trails 0,1 skipped.
    resetState();
    CClock::ms_nGameClockHours = 23;
    CPlaneTrails::Update();
    CHECK(g_coronaCount == 2 && g_corona[0].id == 102 &&
          g_corona[1].id == 103);
    resetState();
    CClock::ms_nGameClockHours = 6;
    CPlaneTrails::Update();
    CHECK(g_coronaCount == 2 && g_corona[0].id == 101 &&
          g_corona[1].id == 102);
    resetState();
    CClock::ms_nGameClockHours = 22;
    CPlaneTrails::Update();
    CHECK(g_coronaCount == 1 && g_corona[0].id == 103);
    resetState();
    CClock::ms_nGameClockHours = 7;
    CPlaneTrails::Update();
    CHECK(g_coronaCount == 0);

    // Hours are re-read after RegisterPoint, per trail: the
    // stub flips to daytime inside the first RegisterPoint,
    // so not even trail 0 gets a corona.
    resetState();
    CClock::ms_nGameClockHours = 0;
    g_regHourSet = 12;
    CPlaneTrails::Update();
    CHECK(g_regCount == 3 && g_coronaCount == 0);

    // Render: clear weather, sky bottom 128 -> alpha 0.5.
    resetState();
    CTimeCycle::m_CurrentColours.m_nSkyBottomRed = 10;
    CTimeCycle::m_CurrentColours.m_nSkyBottomGreen = 128;
    CTimeCycle::m_CurrentColours.m_nSkyBottomBlue = 30;
    CPlaneTrails::Render();
    CHECK(g_renderCount == 3);
    CHECK(g_render[0].trail == 0 && g_render[1].trail == 1 &&
          g_render[2].trail == 2);
    CHECK(g_render[0].alpha == 0.5f);

    // Weather caps alpha below the sky limit.
    resetState();
    CTimeCycle::m_CurrentColours.m_nSkyBottomBlue = 255;
    CWeather::CloudCoverage = 0.75f;
    CWeather::Foggyness = 0.25f;
    CPlaneTrails::Render();
    CHECK(g_renderCount == 3 && g_render[0].alpha == 0.25f);
    resetState();
    CTimeCycle::m_CurrentColours.m_nSkyBottomBlue = 255;
    CWeather::Foggyness = 0.9f;
    CWeather::Rain = 0.5f;
    CPlaneTrails::Render();
    CHECK(g_renderCount == 3 && near(g_render[0].alpha, 0.1f));
    resetState();
    CTimeCycle::m_CurrentColours.m_nSkyBottomBlue = 255;
    CWeather::Rain = 0.75f;
    CPlaneTrails::Render();
    CHECK(g_renderCount == 3 && g_render[0].alpha == 0.25f);

    // Alpha at/below 0.0001 renders nothing: dark sky, and
    // full cloud.
    resetState();
    CPlaneTrails::Render();
    CHECK(g_renderCount == 0);
    resetState();
    CTimeCycle::m_CurrentColours.m_nSkyBottomRed = 255;
    CWeather::CloudCoverage = 1.0f;
    CPlaneTrails::Render();
    CHECK(g_renderCount == 0);

    // NaN cloud falls through to foggyness; NaN rain is
    // dropped by fminnm. Alpha stays the sky limit.
    resetState();
    CTimeCycle::m_CurrentColours.m_nSkyBottomRed = 128;
    CWeather::CloudCoverage =
        std::numeric_limits<float>::quiet_NaN();
    CWeather::Foggyness = 0.0f;
    CWeather::Rain = std::numeric_limits<float>::quiet_NaN();
    CPlaneTrails::Render();
    CHECK(g_renderCount == 3 && g_render[0].alpha == 0.5f);

    if (failures == 0)
        std::printf("test_plane_trails: all checks passed\n");
    return failures ? 1 : 0;
}
