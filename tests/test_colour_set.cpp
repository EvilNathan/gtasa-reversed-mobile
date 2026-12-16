// Host tests for CColourSet (reversed, not device-verified).
// CTimeCycle tables and MobileSettings::settings are already
// reversed in other TUs, so their definitions here are weak
// (strong definitions there win when linked together).
// FindPlayerVehicle and RQCaps are not yet reversed and have
// weak-inert stubs in collision_stubs.cpp, so their stubs
// here are strong. No libc/libm/std::/new/delete/vtable/
// typeinfo stubs.

#undef NDEBUG
#include "../source/game/Renderer/ColourSet.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>
#include <new>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

// ---- weak definitions: already-reversed storage -----------------
__attribute__((weak)) uint8 CTimeCycle::m_nAmbientRed[8][23];
__attribute__((weak)) uint8 CTimeCycle::m_nAmbientGreen[8][23];
__attribute__((weak)) uint8 CTimeCycle::m_nAmbientBlue[8][23];
__attribute__((weak)) uint8 CTimeCycle::m_nAmbientRed_Obj[8][23];
__attribute__((weak)) uint8 CTimeCycle::m_nAmbientGreen_Obj[8][23];
__attribute__((weak)) uint8 CTimeCycle::m_nAmbientBlue_Obj[8][23];
__attribute__((weak)) uint8 CTimeCycle::m_nSkyTopRed[8][23];
__attribute__((weak)) uint8 CTimeCycle::m_nSkyTopGreen[8][23];
__attribute__((weak)) uint8 CTimeCycle::m_nSkyTopBlue[8][23];
__attribute__((weak)) uint8 CTimeCycle::m_nSkyBottomRed[8][23];
__attribute__((weak)) uint8 CTimeCycle::m_nSkyBottomGreen[8][23];
__attribute__((weak)) uint8 CTimeCycle::m_nSkyBottomBlue[8][23];
__attribute__((weak)) uint8 CTimeCycle::m_nSunCoreRed[8][23];
__attribute__((weak)) uint8 CTimeCycle::m_nSunCoreGreen[8][23];
__attribute__((weak)) uint8 CTimeCycle::m_nSunCoreBlue[8][23];
__attribute__((weak)) uint8 CTimeCycle::m_nSunCoronaRed[8][23];
__attribute__((weak)) uint8 CTimeCycle::m_nSunCoronaGreen[8][23];
__attribute__((weak)) uint8 CTimeCycle::m_nSunCoronaBlue[8][23];
__attribute__((weak)) int8 CTimeCycle::m_fSunSize[8][23];
__attribute__((weak)) int8 CTimeCycle::m_fSpriteSize[8][23];
__attribute__((weak)) int8 CTimeCycle::m_fSpriteBrightness[8][23];
__attribute__((weak)) uint8 CTimeCycle::m_nShadowStrength[8][23];
__attribute__((weak)) uint8 CTimeCycle::m_nLightShadowStrength[8][23];
__attribute__((weak)) uint8 CTimeCycle::m_nPoleShadowStrength[8][23];
__attribute__((weak)) int16 CTimeCycle::m_fFarClip[8][23];
__attribute__((weak)) int16 CTimeCycle::m_fFogStart[8][23];
__attribute__((weak)) uint8 CTimeCycle::m_fLightsOnGroundBrightness[8][23];
__attribute__((weak)) uint8 CTimeCycle::m_nLowCloudsRed[8][23];
__attribute__((weak)) uint8 CTimeCycle::m_nLowCloudsGreen[8][23];
__attribute__((weak)) uint8 CTimeCycle::m_nLowCloudsBlue[8][23];
__attribute__((weak)) uint8 CTimeCycle::m_nFluffyCloudsBottomRed[8][23];
__attribute__((weak)) uint8 CTimeCycle::m_nFluffyCloudsBottomGreen[8][23];
__attribute__((weak)) uint8 CTimeCycle::m_nFluffyCloudsBottomBlue[8][23];
__attribute__((weak)) uint8 CTimeCycle::m_fWaterRed[8][23];
__attribute__((weak)) uint8 CTimeCycle::m_fWaterGreen[8][23];
__attribute__((weak)) uint8 CTimeCycle::m_fWaterBlue[8][23];
__attribute__((weak)) uint8 CTimeCycle::m_fWaterAlpha[8][23];
__attribute__((weak)) uint8 CTimeCycle::m_fPostFx1Red[8][23];
__attribute__((weak)) uint8 CTimeCycle::m_fPostFx1Green[8][23];
__attribute__((weak)) uint8 CTimeCycle::m_fPostFx1Blue[8][23];
__attribute__((weak)) uint8 CTimeCycle::m_fPostFx1Alpha[8][23];
__attribute__((weak)) uint8 CTimeCycle::m_fPostFx2Red[8][23];
__attribute__((weak)) uint8 CTimeCycle::m_fPostFx2Green[8][23];
__attribute__((weak)) uint8 CTimeCycle::m_fPostFx2Blue[8][23];
__attribute__((weak)) uint8 CTimeCycle::m_fPostFx2Alpha[8][23];
__attribute__((weak)) uint8 CTimeCycle::m_fCloudAlpha[8][23];
__attribute__((weak)) uint8 CTimeCycle::m_nHighLightMinIntensity[8][23];
__attribute__((weak)) uint8 CTimeCycle::m_nWaterFogAlpha[8][23];
__attribute__((weak)) uint8 CTimeCycle::m_nDirectionalMult[8][23];
__attribute__((weak)) RQVector CTimeCycle::m_vRedGrade[8][23];
__attribute__((weak)) RQVector CTimeCycle::m_vGreenGrade[8][23];
__attribute__((weak)) RQVector CTimeCycle::m_vBlueGrade[8][23];
__attribute__((weak)) alignas(16) char
    stub_MobileSettings_settings[0x28 * 37]
    asm("_ZN14MobileSettings8settingsE");

// ---- strong stubs: not yet reversed ------------------------------
alignas(16) static char g_vehicle[0x740];
static bool g_hasVehicle;
static int g_vehicleCalls;
extern "C" void* stub_FindPlayerVehicle(int32 player, bool)
    asm("_Z17FindPlayerVehicleib");
extern "C" void* stub_FindPlayerVehicle(int32 player, bool) {
    CHECK(player == -1);
    g_vehicleCalls++;
    return g_hasVehicle ? static_cast<void*>(g_vehicle) : nullptr;
}
alignas(16) uint8 stub_RQCaps[64] asm("RQCaps");

static void SetSetting(int32 value) {
    std::memcpy(stub_MobileSettings_settings + 0x10, &value,
                sizeof(value));
}
static void SetVehicle(bool present, int32 type) {
    g_hasVehicle = present;
    std::memcpy(g_vehicle + 0x738, &type, sizeof(type));
}
static void SetCaps(uint8 v) {
    std::memset(stub_RQCaps, 0, sizeof(stub_RQCaps));
    stub_RQCaps[4] = v;
}

int main() {
    // ---- ctor: fills from [time][weather], BeforeBrightness
    // and padding untouched (poisoned buffer) ----
    const int t = 2, w = 3;
    CTimeCycle::m_nAmbientRed[t][w] = 200;
    CTimeCycle::m_nAmbientGreen[t][w] = 100;
    CTimeCycle::m_nAmbientBlue[t][w] = 50;
    CTimeCycle::m_nAmbientRed_Obj[t][w] = 11;
    CTimeCycle::m_nAmbientGreen_Obj[t][w] = 22;
    CTimeCycle::m_nAmbientBlue_Obj[t][w] = 33;
    CTimeCycle::m_nSkyTopRed[t][w] = 1;
    CTimeCycle::m_nSkyTopGreen[t][w] = 2;
    CTimeCycle::m_nSkyTopBlue[t][w] = 3;
    CTimeCycle::m_nSkyBottomRed[t][w] = 4;
    CTimeCycle::m_nSkyBottomGreen[t][w] = 5;
    CTimeCycle::m_nSkyBottomBlue[t][w] = 6;
    CTimeCycle::m_nSunCoreRed[t][w] = 7;
    CTimeCycle::m_nSunCoreGreen[t][w] = 8;
    CTimeCycle::m_nSunCoreBlue[t][w] = 9;
    CTimeCycle::m_nSunCoronaRed[t][w] = 10;
    CTimeCycle::m_nSunCoronaGreen[t][w] = 11;
    CTimeCycle::m_nSunCoronaBlue[t][w] = 12;
    CTimeCycle::m_fSunSize[t][w] = -5; // signed byte
    CTimeCycle::m_fSpriteSize[t][w] = 6;
    CTimeCycle::m_fSpriteBrightness[t][w] = -7;
    CTimeCycle::m_nShadowStrength[t][w] = 80;
    CTimeCycle::m_nLightShadowStrength[t][w] = 90;
    CTimeCycle::m_nPoleShadowStrength[t][w] = 100;
    CTimeCycle::m_fFarClip[t][w] = -800; // signed 16-bit
    CTimeCycle::m_fFogStart[t][w] = 300;
    CTimeCycle::m_fLightsOnGroundBrightness[t][w] = 44;
    CTimeCycle::m_nLowCloudsRed[t][w] = 21;
    CTimeCycle::m_nLowCloudsGreen[t][w] = 22;
    CTimeCycle::m_nLowCloudsBlue[t][w] = 23;
    CTimeCycle::m_nFluffyCloudsBottomRed[t][w] = 24;
    CTimeCycle::m_nFluffyCloudsBottomGreen[t][w] = 25;
    CTimeCycle::m_nFluffyCloudsBottomBlue[t][w] = 26;
    CTimeCycle::m_fWaterRed[t][w] = 31;
    CTimeCycle::m_fWaterGreen[t][w] = 32;
    CTimeCycle::m_fWaterBlue[t][w] = 33;
    CTimeCycle::m_fWaterAlpha[t][w] = 34;
    CTimeCycle::m_fPostFx1Red[t][w] = 41;
    CTimeCycle::m_fPostFx1Green[t][w] = 42;
    CTimeCycle::m_fPostFx1Blue[t][w] = 43;
    CTimeCycle::m_fPostFx1Alpha[t][w] = 44;
    CTimeCycle::m_fPostFx2Red[t][w] = 45;
    CTimeCycle::m_fPostFx2Green[t][w] = 46;
    CTimeCycle::m_fPostFx2Blue[t][w] = 47;
    CTimeCycle::m_fPostFx2Alpha[t][w] = 48;
    CTimeCycle::m_fCloudAlpha[t][w] = 99;
    CTimeCycle::m_nHighLightMinIntensity[t][w] = 77;
    CTimeCycle::m_nWaterFogAlpha[t][w] = 66;
    CTimeCycle::m_nDirectionalMult[t][w] = 50;
    CTimeCycle::m_vRedGrade[t][w] = {{1, 2, 3, 4}};
    CTimeCycle::m_vGreenGrade[t][w] = {{5, 6, 7, 8}};
    CTimeCycle::m_vBlueGrade[t][w] = {{9, 10, 11, 12}};
    // Neighbour cell must not leak in (index order).
    CTimeCycle::m_nAmbientRed[w][t] = 1;

    alignas(CColourSet) char buf[sizeof(CColourSet)];
    std::memset(buf, 0xAB, sizeof(buf));
    CColourSet* c = new (buf) CColourSet(t, w);
    CHECK(c->m_fAmbientRed == 200.0f); // raw byte, no /255
    CHECK(c->m_fAmbientGreen == 100.0f);
    CHECK(c->m_fAmbientBlue == 50.0f);
    CHECK(c->m_fAmbientRed_Obj == 11.0f);
    CHECK(c->m_fAmbientGreen_Obj == 22.0f);
    CHECK(c->m_fAmbientBlue_Obj == 33.0f);
    // BeforeBrightness untouched: still poison bits.
    uint32 poison;
    std::memset(&poison, 0xAB, sizeof(poison));
    CHECK(std::memcmp(&c->m_fAmbientRed_BeforeBrightness, &poison,
                      4) == 0);
    CHECK(std::memcmp(&c->m_fAmbientGreen_BeforeBrightness,
                      &poison, 4) == 0);
    CHECK(std::memcmp(&c->m_fAmbientBlue_BeforeBrightness,
                      &poison, 4) == 0);
    CHECK(c->m_nSkyTopRed == 1 && c->m_nSkyTopGreen == 2 &&
          c->m_nSkyTopBlue == 3);
    CHECK(c->m_nSkyBottomRed == 4 && c->m_nSkyBottomGreen == 5 &&
          c->m_nSkyBottomBlue == 6);
    CHECK(c->m_nSunCoreRed == 7 && c->m_nSunCoreGreen == 8 &&
          c->m_nSunCoreBlue == 9);
    CHECK(c->m_nSunCoronaRed == 10 && c->m_nSunCoronaGreen == 11 &&
          c->m_nSunCoronaBlue == 12);
    CHECK(c->m_fSunSize == -5.0f);
    CHECK(c->m_fSpriteSize == 6.0f);
    CHECK(c->m_fSpriteBrightness == -7.0f);
    CHECK(c->m_nShadowStrength == 80);
    CHECK(c->m_nLightShadowStrength == 90);
    CHECK(c->m_nPoleShadowStrength == 100);
    CHECK(c->m_fFarClip == -800.0f);
    CHECK(c->m_fFogStart == 300.0f);
    CHECK(c->m_fLightsOnGroundBrightness == 44.0f);
    CHECK(c->m_nLowCloudsRed == 21 && c->m_nLowCloudsGreen == 22 &&
          c->m_nLowCloudsBlue == 23);
    CHECK(c->m_nFluffyCloudsBottomRed == 24 &&
          c->m_nFluffyCloudsBottomGreen == 25 &&
          c->m_nFluffyCloudsBottomBlue == 26);
    CHECK(c->m_fWaterRed == 31.0f && c->m_fWaterGreen == 32.0f &&
          c->m_fWaterBlue == 33.0f && c->m_fWaterAlpha == 34.0f);
    CHECK(c->m_fPostFx1Red == 41.0f && c->m_fPostFx1Green == 42.0f &&
          c->m_fPostFx1Blue == 43.0f && c->m_fPostFx1Alpha == 44.0f);
    CHECK(c->m_fPostFx2Red == 45.0f && c->m_fPostFx2Green == 46.0f &&
          c->m_fPostFx2Blue == 47.0f && c->m_fPostFx2Alpha == 48.0f);
    CHECK(c->m_fCloudAlpha == 99.0f);
    CHECK(c->m_nHighLightMinIntensity == 77);
    CHECK(c->m_nWaterFogAlpha == 66);
    CHECK(c->m_fDirectionalLightMultiplier == 0.5f); // 50/100
    CHECK(c->m_fLODMultiplier == 1.0f);
    CHECK(c->m_vRedGrade.arr[0] == 1.0f &&
          c->m_vRedGrade.arr[3] == 4.0f);
    CHECK(c->m_vGreenGrade.arr[0] == 5.0f &&
          c->m_vGreenGrade.arr[3] == 8.0f);
    CHECK(c->m_vBlueGrade.arr[0] == 9.0f &&
          c->m_vBlueGrade.arr[3] == 12.0f);

    // ---- Interpolate, flag=false: everything blended ----
    CColourSet a{}, b{}, out{};
    a.m_fAmbientRed = 100; b.m_fAmbientRed = 200;
    a.m_nSkyTopRed = 100; b.m_nSkyTopRed = 101;
    a.m_fSunSize = 4; b.m_fSunSize = 8;
    a.m_nLowCloudsRed = 10; b.m_nLowCloudsRed = 20;
    a.m_nShadowStrength = -10; b.m_nShadowStrength = 30;
    a.m_fFarClip = 400; b.m_fFarClip = 400;
    a.m_nHighLightMinIntensity = 10; b.m_nHighLightMinIntensity = 20;
    a.m_nWaterFogAlpha = 100; b.m_nWaterFogAlpha = 101;
    a.m_fWaterRed = 10; b.m_fWaterRed = 20;
    a.m_vRedGrade = {{0, 4, 8, 12}};
    b.m_vRedGrade = {{4, 8, 12, 16}};
    out.m_fAmbientRed_BeforeBrightness = 123.0f;
    SetVehicle(false, 0); SetCaps(0); SetSetting(3);
    g_vehicleCalls = 0;
    out.Interpolate(&a, &b, 0.25f, 0.75f, false);
    CHECK(out.m_fAmbientRed == 175.0f);
    CHECK(out.m_nSkyTopRed == 100); // 100.75 truncates
    CHECK(out.m_fSunSize == 7.0f);
    CHECK(out.m_nLowCloudsRed == 17); // 17.5 truncates
    CHECK(out.m_nShadowStrength == 20);
    CHECK(out.m_fFarClip == 400.0f); // under the 800 cap
    CHECK(out.m_nHighLightMinIntensity == 17);
    CHECK(out.m_nWaterFogAlpha == 100);
    CHECK(out.m_fWaterRed == 17.5f);
    CHECK(out.m_vRedGrade.arr[0] == 3.0f &&
          out.m_vRedGrade.arr[3] == 15.0f);
    CHECK(out.m_fAmbientRed_BeforeBrightness == 123.0f);
    CHECK(g_vehicleCalls == 1); // null vehicle: one call

    // ---- Interpolate, flag=true: sky/sun/clouds kept ----
    out.m_nSkyTopRed = 999;
    out.m_fSunSize = 999.0f;
    out.m_nLowCloudsRed = 999;
    out.m_nFluffyCloudsBottomBlue = 999;
    out.Interpolate(&a, &b, 0.25f, 0.75f, true);
    CHECK(out.m_nSkyTopRed == 999);
    CHECK(out.m_fSunSize == 999.0f);
    CHECK(out.m_nLowCloudsRed == 999);
    CHECK(out.m_nFluffyCloudsBottomBlue == 999);
    CHECK(out.m_fAmbientRed == 175.0f); // still blended

    // ---- integer wrap: fcvtzs + 16-bit store ----
    a.m_nSkyTopRed = 10; b.m_nSkyTopRed = 0;
    a.m_nShadowStrength = 10; b.m_nShadowStrength = 0;
    out.Interpolate(&a, &b, -1.0f, 0.0f, false);
    CHECK(out.m_nSkyTopRed == 65526); // -10 in low 16 bits
    CHECK(out.m_nShadowStrength == -10);

    // ---- FarClip cap truth table (blend = 1000) ----
    a.m_fFarClip = 1000; b.m_fFarClip = 1000;
    struct Case { bool veh; int32 type; uint8 caps; int32 setting;
                  float limit; };
    const Case cases[] = {
        {false, 0, 0, 0, 450}, {false, 0, 0, 1, 625},
        {false, 0, 0, 2, 700}, {false, 0, 0, 3, 800},
        {false, 0, 1, 0, 450}, {false, 0, 1, 1, 450},
        {false, 0, 1, 2, 625}, {false, 0, 1, 3, 800},
        {true, 0, 0, 0, 450},  {true, 3, 0, 0, 625},
        {true, 4, 0, 0, 625},  {true, 3, 1, 0, 625},
        {true, 4, 1, 1, 625},  {true, 3, 0, 2, 700},
        {true, 4, 1, 3, 800},
    };
    for (const Case& cs : cases) {
        SetVehicle(cs.veh, cs.type);
        SetCaps(cs.caps);
        SetSetting(cs.setting);
        out.Interpolate(&a, &b, 0.5f, 0.5f, true);
        CHECK(out.m_fFarClip == cs.limit);
    }
    // RQCaps[5] and [14] count too, other indices do not.
    SetVehicle(false, 0); SetSetting(1);
    std::memset(stub_RQCaps, 0, sizeof(stub_RQCaps));
    stub_RQCaps[5] = 1;
    out.Interpolate(&a, &b, 0.5f, 0.5f, true);
    CHECK(out.m_fFarClip == 450.0f);
    std::memset(stub_RQCaps, 0, sizeof(stub_RQCaps));
    stub_RQCaps[14] = 1;
    out.Interpolate(&a, &b, 0.5f, 0.5f, true);
    CHECK(out.m_fFarClip == 450.0f);
    std::memset(stub_RQCaps, 0, sizeof(stub_RQCaps));
    stub_RQCaps[0] = 1;
    out.Interpolate(&a, &b, 0.5f, 0.5f, true);
    CHECK(out.m_fFarClip == 625.0f);
    // Vehicle type 4: two FindPlayerVehicle calls; type 3: 3.
    SetVehicle(true, 4); g_vehicleCalls = 0;
    out.Interpolate(&a, &b, 0.5f, 0.5f, true);
    CHECK(g_vehicleCalls == 2);
    SetVehicle(true, 3); g_vehicleCalls = 0;
    out.Interpolate(&a, &b, 0.5f, 0.5f, true);
    CHECK(g_vehicleCalls == 3);
    // fminnm semantics: NaN blend becomes the limit.
    a.m_fFarClip = std::numeric_limits<float>::quiet_NaN();
    b.m_fFarClip = 0;
    SetVehicle(false, 0); SetCaps(0); SetSetting(0);
    out.Interpolate(&a, &b, 1.0f, 0.0f, true);
    CHECK(out.m_fFarClip == 450.0f);

    if (failures == 0)
        std::printf("test_colour_set: all checks passed\n");
    return failures ? 1 : 0;
}
