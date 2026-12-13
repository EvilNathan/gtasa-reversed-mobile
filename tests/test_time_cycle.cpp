// Host tests for CTimeCycle (reversed, not device-verified).
// Symbols already reversed in other TUs get weak stubs first
// (strong definitions there win when linked together);
// not-yet-reversed externals get strong stubs below.

#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "../source/game/Core/TimeCycle.h"

// ---- weak stubs for already-reversed symbols -------------------
static bool g_visionActive;
static bool g_playerNoRain;
static bool g_camNoRain;
static std::vector<std::string> g_dirs;
static std::vector<std::string> g_opened;
static std::vector<std::string> g_lines;
static size_t g_lineIndex;
static int g_shadowCalls;

__attribute__((weak)) void CVector::Normalise() {
    const float mag = std::sqrt(x * x + y * y + z * z);
    if (mag > 0.0f) {
        x /= mag;
        y /= mag;
        z /= mag;
    } else {
        x = 1.0f;
    }
}
extern "C" __attribute__((weak)) void
stub_setDir(const char* dir) asm("_ZN8CFileMgr6SetDirEPKc");
extern "C" __attribute__((weak)) void
stub_setDir(const char* dir) {
    g_dirs.emplace_back(dir);
}
extern "C" __attribute__((weak)) unsigned long long
stub_openFile(const char* name,
              const char*) asm("_ZN8CFileMgr8OpenFileEPKcS1_");
extern "C" __attribute__((weak)) unsigned long long
stub_openFile(const char* name, const char*) {
    g_opened.emplace_back(name);
    return 1;
}
extern "C" __attribute__((weak)) int32
stub_closeFile(unsigned long long) asm("_ZN8CFileMgr9CloseFileEy");
extern "C" __attribute__((weak)) int32
stub_closeFile(unsigned long long) {
    return 0;
}
extern "C" __attribute__((weak)) char*
stub_loadLine(unsigned long long) asm("_ZN11CFileLoader8LoadLineEy");
extern "C" __attribute__((weak)) char*
stub_loadLine(unsigned long long) {
    if (g_lineIndex >= g_lines.size())
        return nullptr;
    return g_lines[g_lineIndex++].data();
}
extern "C" __attribute__((weak)) bool
stub_isVisionFXActive() asm("_ZN12CPostEffects16IsVisionFXActiveEv");
extern "C" __attribute__((weak)) bool stub_isVisionFXActive() {
    return g_visionActive;
}
extern "C" __attribute__((weak)) bool
stub_playerNoRain() asm("_ZN10CCullZones12PlayerNoRainEv");
extern "C" __attribute__((weak)) bool stub_playerNoRain() {
    return g_playerNoRain;
}
extern "C" __attribute__((weak)) bool
stub_camNoRain() asm("_ZN10CCullZones9CamNoRainEv");
extern "C" __attribute__((weak)) bool stub_camNoRain() {
    return g_camNoRain;
}
extern "C" __attribute__((weak)) void stub_calcPedShadowValues(
    CVector, float*, float*, float*, float*, float*,
    float*) asm(
    "_ZN8CShadows19CalcPedShadowValuesE7CVectorPfS1_S1_S1_S1_S1_");
extern "C" __attribute__((weak)) void stub_calcPedShadowValues(
    CVector, float* a, float* b, float* c, float* d, float* e,
    float* f) {
    g_shadowCalls++;
    *a = *b = *c = *d = *e = *f = 1.0f;
}

// ---- strong stubs for not-yet-reversed externals ---------------
alignas(16) char g_camera[0x1000] asm("TheCamera");
float g_riotsMult asm("gfLaRiotsLightMult");
uint8 g_hours asm("_ZN6CClock18ms_nGameClockHoursE");
uint8 g_minutes asm("_ZN6CClock20ms_nGameClockMinutesE");
uint16 g_seconds asm("_ZN6CClock20ms_nGameClockSecondsE");
int16 g_oldWeather asm("_ZN8CWeather14OldWeatherTypeE");
int16 g_newWeather asm("_ZN8CWeather14NewWeatherTypeE");
float g_weatherInter
    asm("_ZN8CWeather18InterpolationValueE");
float g_under asm("_ZN8CWeather14UnderWaternessE");
float g_tunnel asm("_ZN8CWeather12InTunnelnessE");
bool g_forceRain asm("_ZN8CWeather17bScriptsForceRainE");
float g_lightsMult asm("_ZN8CCoronas10LightsMultE");
float g_timeStep asm("_ZN6CTimer12ms_fTimeStepE");
bool g_cutscene asm("_ZN12CCutsceneMgr10ms_runningE");
alignas(16) char g_settings[0x400]
    asm("_ZN14MobileSettings8settingsE");
bool g_night asm("_ZN12CPostEffects14m_bNightVisionE");
bool g_infrared
    asm("_ZN12CPostEffects17m_bInfraredVisionE");

static int g_ctorCalls;
static int g_interpolateCalls;
static bool g_lastInterpolateFlag;

// CColourSet is a separate ledger class; deterministic stub:
// ambient encodes (time, weather), sky 100, far clip 800.
CColourSet::CColourSet(int32 time, int32 weather) {
    g_ctorCalls++;
    std::memset(this, 0, sizeof(*this));
    m_fAmbientRed = 100.0f + static_cast<float>(time * 10 + weather);
    m_fAmbientGreen = 50.0f;
    m_fAmbientBlue = 25.0f;
    m_fAmbientRed_Obj = 10.0f;
    m_fAmbientGreen_Obj = 20.0f;
    m_fAmbientBlue_Obj = 30.0f;
    m_nSkyTopRed = m_nSkyTopGreen = m_nSkyTopBlue = 100;
    m_nSkyBottomRed = m_nSkyBottomGreen = m_nSkyBottomBlue = 80;
    m_fFarClip = 800.0f;
    m_fFogStart = 100.0f;
    m_fLODMultiplier = 1.0f;
    const RQVector grade{{0.0f, 0.0f, 0.0f, 1.0f}};
    m_vRedGrade = m_vGreenGrade = m_vBlueGrade = grade;
}

void CColourSet::Interpolate(CColourSet* a, CColourSet* b,
                             float f1, float f2, bool flag) {
    g_interpolateCalls++;
    g_lastInterpolateFlag = flag;
    auto blendF = [&](float& out, float x, float y) {
        out = x * f1 + y * f2;
    };
    auto blendU = [&](uint16& out, uint16 x, uint16 y) {
        out = static_cast<uint16>(static_cast<int32>(
            static_cast<float>(x) * f1 +
            static_cast<float>(y) * f2));
    };
    blendF(m_fAmbientRed, a->m_fAmbientRed, b->m_fAmbientRed);
    blendF(m_fAmbientGreen, a->m_fAmbientGreen,
           b->m_fAmbientGreen);
    blendF(m_fAmbientBlue, a->m_fAmbientBlue, b->m_fAmbientBlue);
    blendF(m_fAmbientRed_Obj, a->m_fAmbientRed_Obj,
           b->m_fAmbientRed_Obj);
    blendF(m_fAmbientGreen_Obj, a->m_fAmbientGreen_Obj,
           b->m_fAmbientGreen_Obj);
    blendF(m_fAmbientBlue_Obj, a->m_fAmbientBlue_Obj,
           b->m_fAmbientBlue_Obj);
    blendU(m_nSkyTopRed, a->m_nSkyTopRed, b->m_nSkyTopRed);
    blendU(m_nSkyTopGreen, a->m_nSkyTopGreen, b->m_nSkyTopGreen);
    blendU(m_nSkyTopBlue, a->m_nSkyTopBlue, b->m_nSkyTopBlue);
    blendU(m_nSkyBottomRed, a->m_nSkyBottomRed,
           b->m_nSkyBottomRed);
    blendU(m_nSkyBottomGreen, a->m_nSkyBottomGreen,
           b->m_nSkyBottomGreen);
    blendU(m_nSkyBottomBlue, a->m_nSkyBottomBlue,
           b->m_nSkyBottomBlue);
    blendF(m_fFarClip, a->m_fFarClip, b->m_fFarClip);
    blendF(m_fFogStart, a->m_fFogStart, b->m_fFogStart);
    blendF(m_fWaterRed, a->m_fWaterRed, b->m_fWaterRed);
    blendF(m_fWaterGreen, a->m_fWaterGreen, b->m_fWaterGreen);
    blendF(m_fWaterBlue, a->m_fWaterBlue, b->m_fWaterBlue);
    blendF(m_fWaterAlpha, a->m_fWaterAlpha, b->m_fWaterAlpha);
    blendF(m_fLODMultiplier, a->m_fLODMultiplier,
           b->m_fLODMultiplier);
    RQVector* out[3] = {&m_vRedGrade, &m_vGreenGrade,
                        &m_vBlueGrade};
    const RQVector* av[3] = {&a->m_vRedGrade, &a->m_vGreenGrade,
                             &a->m_vBlueGrade};
    const RQVector* bv[3] = {&b->m_vRedGrade, &b->m_vGreenGrade,
                             &b->m_vBlueGrade};
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 4; j++)
            out[i]->arr[j] =
                av[i]->arr[j] * f1 + bv[i]->arr[j] * f2;
}

static bool Near(float a, float b) {
    return std::fabs(a - b) < 0.001f;
}

static void Reset() {
    std::memset(g_camera, 0, sizeof(g_camera));
    std::memset(g_settings, 0, sizeof(g_settings));
    *reinterpret_cast<int32*>(g_settings + 0x290) = 30;
    float* camPos = reinterpret_cast<float*>(g_camera + 8);
    camPos[0] = 0.0f;
    camPos[1] = 0.0f;
    camPos[2] = 0.0f;
    g_riotsMult = 2.0f;
    g_hours = 12;
    g_minutes = 0;
    g_seconds = 0;
    g_oldWeather = g_newWeather = 0;
    g_weatherInter = 0.0f;
    g_under = g_tunnel = 0.0f;
    g_forceRain = false;
    g_lightsMult = 1.0f;
    g_timeStep = 1.0f;
    g_cutscene = false;
    g_night = g_infrared = false;
    g_visionActive = false;
    g_playerNoRain = g_camNoRain = false;
    CTimeCycle::m_NumBoxes = 0;
    CTimeCycle::m_FogReduction = 0;
    CTimeCycle::m_bExtraColourOn = 0;
    CTimeCycle::m_ExtraColourInter = 0.0f;
    CTimeCycle::m_CurrentStoredValue = 0;
    std::memset(&CTimeCycle::m_CurrentColours, 0,
                sizeof(CColourSet));
}

int main() {
    // Start/Stop/InitForRestart/AddOne.
    Reset();
    CTimeCycle::StartExtraColour(13, false);
    assert(CTimeCycle::m_bExtraColourOn == 1);
    assert(CTimeCycle::m_ExtraColour == 5);
    assert(CTimeCycle::m_ExtraColourWeatherType == 22);
    assert(Near(CTimeCycle::m_ExtraColourInter, 1.0f));
    CTimeCycle::StartExtraColour(-9, true);
    assert(CTimeCycle::m_ExtraColour == -1);
    assert(CTimeCycle::m_ExtraColourWeatherType == 20);
    assert(Near(CTimeCycle::m_ExtraColourInter, 0.0f));
    CTimeCycle::m_ExtraColourInter = 0.5f;
    CTimeCycle::StopExtraColour(true);
    assert(CTimeCycle::m_bExtraColourOn == 0);
    assert(Near(CTimeCycle::m_ExtraColourInter, 0.5f));
    CTimeCycle::StopExtraColour(false);
    assert(Near(CTimeCycle::m_ExtraColourInter, 0.0f));
    CTimeCycle::m_bExtraColourOn = 7;
    CTimeCycle::m_ExtraColourInter = 0.5f;
    CTimeCycle::InitForRestart();
    assert(CTimeCycle::m_bExtraColourOn == 0);
    assert(Near(CTimeCycle::m_ExtraColourInter, 0.0f));
    CTimeCycle::Shutdown();

    CBox box;
    box.m_vecMin = CVector(-10.0f, -10.0f, -10.0f);
    box.m_vecMax = CVector(10.0f, 10.0f, 10.0f);
    CTimeCycle::AddOne(box, 500, 3, 50.0f, 20.0f, 1.0f);
    assert(CTimeCycle::m_NumBoxes == 1);
    assert(CTimeCycle::m_aBoxes[0].m_farClip == 500);
    assert(CTimeCycle::m_aBoxes[0].m_index == 3);
    assert(Near(CTimeCycle::m_aBoxes[0].m_percentage, 0.5f));
    assert(Near(CTimeCycle::m_aBoxes[0].m_range, 20.0f));
    assert(CTimeCycle::m_aBoxes[0].m_lodMult == 32);
    CTimeCycle::AddOne(box, 0, -1, 100.0f, 10.0f, 5.0f);
    assert(CTimeCycle::m_aBoxes[1].m_lodMult == 128);

    // FindTimeCycleBox: inside, falloff, filters, exclude.
    CTimeCycleBox* found;
    float perc;
    CTimeCycle::FindTimeCycleBox(CVector(0, 0, 0), &found, &perc,
                                 false, false, nullptr);
    assert(found == &CTimeCycle::m_aBoxes[1]); // later inside wins
    assert(Near(perc, 1.0f));
    CTimeCycle::FindTimeCycleBox(CVector(20, 0, 0), &found, &perc,
                                 false, false, nullptr);
    assert(found == &CTimeCycle::m_aBoxes[0]);
    assert(Near(perc, 0.5f)); // dx=10, range=20
    CTimeCycle::FindTimeCycleBox(CVector(0, 0, 0), &found, &perc,
                                 true, false, nullptr);
    assert(found == &CTimeCycle::m_aBoxes[1]); // lodMult 32 skipped
    CTimeCycle::FindTimeCycleBox(CVector(0, 0, 0), &found, &perc,
                                 false, true, nullptr);
    assert(found == &CTimeCycle::m_aBoxes[0]); // farClip 0 skipped
    CTimeCycle::FindTimeCycleBox(
        CVector(0, 0, 0), &found, &perc, false, false,
        &CTimeCycle::m_aBoxes[1]);
    assert(found == &CTimeCycle::m_aBoxes[0]);
    CTimeCycle::FindTimeCycleBox(CVector(1000, 0, 0), &found,
                                 &perc, false, false, nullptr);
    assert(found == nullptr && Near(perc, 0.0f));

    // Ambient getters.
    Reset();
    CTimeCycle::m_CurrentColours.m_fAmbientRed = 10.0f;
    CTimeCycle::m_CurrentColours.m_fAmbientGreen = 20.0f;
    CTimeCycle::m_CurrentColours.m_fAmbientBlue = 30.0f;
    CTimeCycle::m_CurrentColours.m_fAmbientRed_Obj = 1.0f;
    CTimeCycle::m_CurrentColours.m_fAmbientGreen_Obj = 2.0f;
    CTimeCycle::m_CurrentColours.m_fAmbientBlue_Obj = 3.0f;
    CTimeCycle::m_CurrentColours.m_fAmbientRed_BeforeBrightness =
        4.0f;
    CTimeCycle::m_CurrentColours.m_fAmbientGreen_BeforeBrightness =
        5.0f;
    CTimeCycle::m_CurrentColours.m_fAmbientBlue_BeforeBrightness =
        6.0f;
    assert(Near(CTimeCycle::GetAmbientRed(), 20.0f));
    assert(Near(CTimeCycle::GetAmbientGreen(), 40.0f));
    assert(Near(CTimeCycle::GetAmbientBlue(), 60.0f));
    assert(Near(CTimeCycle::GetAmbientRed_Obj(), 1.0f));
    assert(Near(CTimeCycle::GetAmbientGreen_Obj(), 2.0f));
    assert(Near(CTimeCycle::GetAmbientBlue_Obj(), 3.0f));
    assert(Near(CTimeCycle::GetAmbientRed_BeforeBrightness(),
                8.0f));
    assert(Near(CTimeCycle::GetAmbientGreen_BeforeBrightness(),
                10.0f));
    assert(Near(CTimeCycle::GetAmbientBlue_BeforeBrightness(),
                12.0f));

    // SetConstantParametersForPostFX.
    g_visionActive = true;
    g_night = true;
    CTimeCycle::SetConstantParametersForPostFX();
    assert(Near(CTimeCycle::m_CurrentColours.m_fAmbientGreen,
                0.4f));
    assert(CTimeCycle::m_CurrentColours.m_nSkyTopGreen == 128);
    g_night = false;
    g_infrared = true;
    CTimeCycle::SetConstantParametersForPostFX();
    assert(Near(CTimeCycle::m_CurrentColours.m_fAmbientBlue,
                1.0f));
    assert(CTimeCycle::m_CurrentColours.m_nSkyBottomBlue == 128);

    // CalcColoursForPoint basic path (12:00, weather 0).
    Reset();
    CColourSet out;
    CTimeCycle::CalcColoursForPoint(CVector(0, 0, 0), &out);
    // time index 4, ambient red 140 quantised, brightness 0.6.
    assert(Near(out.m_fAmbientRed_BeforeBrightness,
                140.0f / 255.0f));
    assert(Near(out.m_fAmbientRed, 140.0f / 255.0f * 0.6f));
    assert(out.m_nSkyTopRed == 100);
    assert(Near(out.m_fFarClip, 800.0f));
    assert(CTimeCycle::m_BelowHorizonGrey.r == 60);
    assert(CTimeCycle::m_CurrentStoredValue == 1);
    const CVector& sun = CTimeCycle::m_VectorToSun[1];
    assert(Near(std::sqrt(sun.x * sun.x + sun.y * sun.y +
                          sun.z * sun.z),
                1.0f));
    assert(g_shadowCalls >= 1);

    // FogReduction: decrement, cap quirk at 65.
    CTimeCycle::m_FogReduction = 10;
    g_forceRain = true;
    CTimeCycle::CalcColoursForPoint(CVector(0, 0, 0), &out);
    assert(CTimeCycle::m_FogReduction == 9);
    g_forceRain = false;
    g_playerNoRain = true;
    CTimeCycle::m_FogReduction = 63;
    CTimeCycle::CalcColoursForPoint(CVector(0, 0, 0), &out);
    assert(CTimeCycle::m_FogReduction == 65);
    g_playerNoRain = false;

    // Extra colour fade completes and applies.
    Reset();
    CTimeCycle::StartExtraColour(0, true);
    g_timeStep = 120.0f;
    const int before = g_interpolateCalls;
    CTimeCycle::CalcColoursForPoint(CVector(0, 0, 0), &out);
    assert(Near(CTimeCycle::m_ExtraColourInter, 1.0f));
    assert(g_interpolateCalls > before);

    // Vision tail writes m_CurrentColours, not the output.
    Reset();
    g_visionActive = true;
    g_night = true;
    CTimeCycle::CalcColoursForPoint(CVector(0, 0, 0), &out);
    assert(Near(CTimeCycle::m_CurrentColours.m_fAmbientGreen,
                0.4f));
    assert(!Near(out.m_fAmbientGreen, 0.4f));

    // FindFarClipForCoors restores (normalising) extra colour.
    Reset();
    CTimeCycle::m_bExtraColourOn = 7;
    CTimeCycle::m_ExtraColourInter = 0.25f;
    assert(Near(CTimeCycle::FindFarClipForCoors(CVector(0, 0, 0)),
                800.0f));
    assert(CTimeCycle::m_bExtraColourOn == 1);
    assert(Near(CTimeCycle::m_ExtraColourInter, 0.25f));

    // Update goes through the camera position.
    Reset();
    CTimeCycle::Update();
    assert(Near(CTimeCycle::m_CurrentColours.m_fFarClip, 800.0f));

    // Initialise: TIMECYC.DAT + colorcycle.dat.
    Reset();
    g_dirs.clear();
    g_opened.clear();
    g_lines.clear();
    g_lineIndex = 0;
    g_lines.emplace_back("// comment");
    g_lines.emplace_back("");
    for (int weather = 0; weather < 23; weather++) {
        for (int time = 0; time < 8; time++) {
            char buf[512];
            std::snprintf(
                buf, sizeof(buf),
                "%d %d 3 4 5 6 90 91 92 10 11 12 13 14 15 16 17 "
                "18 19 20 21 1.25 2.0 0.5 22 23 24 800.9 100.5 "
                "1.0 25 26 27 28 29 30 31 32 33 34 35 36 37 38 "
                "39 40 41 42 43 44 45 1.5",
                weather, time);
            g_lines.emplace_back(buf);
        }
    }
    for (int i = 0; i < 23 * 8; i++)
        g_lines.emplace_back("1 0 0 0 0 1 0 0 0 0 1 2");
    CTimeCycle::Initialise(true);
    assert(g_dirs.size() == 2 && g_dirs[0] == "DATA" &&
           g_dirs[1].empty());
    assert(g_opened.size() == 2 &&
           g_opened[0] == "TIMECYC.DAT" &&
           g_opened[1] == "data/colorcycle.dat");
    assert(CTimeCycle::m_nAmbientRed[3][7] == 7);
    assert(CTimeCycle::m_nAmbientGreen[3][7] == 3);
    assert(CTimeCycle::m_nSkyTopRed[0][0] == 10);
    assert(CTimeCycle::m_fSunSize[0][0] == 13);
    assert(CTimeCycle::m_fFarClip[0][0] == 800);
    assert(CTimeCycle::m_fFogStart[0][0] == 100);
    assert(CTimeCycle::m_nDirectionalMult[0][0] == 150);
    assert(Near(CTimeCycle::m_vRedGrade[0][0].arr[0], 0.67f));
    assert(Near(CTimeCycle::m_vBlueGrade[0][0].arr[3], 1.34f));
    assert(CTimeCycle::m_FogReduction == 0);
    assert(CTimeCycle::m_bExtraColourOn == 0);
    const CVector& dirn = CTimeCycle::m_vecDirnLightToSun;
    assert(Near(std::sqrt(dirn.x * dirn.x + dirn.y * dirn.y +
                          dirn.z * dirn.z),
                1.0f));

    std::printf("test_time_cycle: all checks passed\n");
    return 0;
}
