#include "TimeCycle.h"

#include <cmath>
#include <cstdio>

// CTimeCycle — see TimeCycle.h. Bodies from the arm64
// disassembly of the locked target; addresses per function.
// Status: reversed, NOT verified on device.

// ---- statics (BSS in the original) -------------------------------------
uint8 CTimeCycle::m_nAmbientRed[8][23];
uint8 CTimeCycle::m_nAmbientGreen[8][23];
uint8 CTimeCycle::m_nAmbientBlue[8][23];
uint8 CTimeCycle::m_nAmbientRed_Obj[8][23];
uint8 CTimeCycle::m_nAmbientGreen_Obj[8][23];
uint8 CTimeCycle::m_nAmbientBlue_Obj[8][23];
uint8 CTimeCycle::m_nSkyTopRed[8][23];
uint8 CTimeCycle::m_nSkyTopGreen[8][23];
uint8 CTimeCycle::m_nSkyTopBlue[8][23];
uint8 CTimeCycle::m_nSkyBottomRed[8][23];
uint8 CTimeCycle::m_nSkyBottomGreen[8][23];
uint8 CTimeCycle::m_nSkyBottomBlue[8][23];
uint8 CTimeCycle::m_nSunCoreRed[8][23];
uint8 CTimeCycle::m_nSunCoreGreen[8][23];
uint8 CTimeCycle::m_nSunCoreBlue[8][23];
uint8 CTimeCycle::m_nSunCoronaRed[8][23];
uint8 CTimeCycle::m_nSunCoronaGreen[8][23];
uint8 CTimeCycle::m_nSunCoronaBlue[8][23];
int8 CTimeCycle::m_fSunSize[8][23];
int8 CTimeCycle::m_fSpriteSize[8][23];
int8 CTimeCycle::m_fSpriteBrightness[8][23];
uint8 CTimeCycle::m_nShadowStrength[8][23];
uint8 CTimeCycle::m_nLightShadowStrength[8][23];
uint8 CTimeCycle::m_nPoleShadowStrength[8][23];
int16 CTimeCycle::m_fFarClip[8][23];
int16 CTimeCycle::m_fFogStart[8][23];
uint8 CTimeCycle::m_fLightsOnGroundBrightness[8][23];
uint8 CTimeCycle::m_nLowCloudsRed[8][23];
uint8 CTimeCycle::m_nLowCloudsGreen[8][23];
uint8 CTimeCycle::m_nLowCloudsBlue[8][23];
uint8 CTimeCycle::m_nFluffyCloudsBottomRed[8][23];
uint8 CTimeCycle::m_nFluffyCloudsBottomGreen[8][23];
uint8 CTimeCycle::m_nFluffyCloudsBottomBlue[8][23];
uint8 CTimeCycle::m_fWaterRed[8][23];
uint8 CTimeCycle::m_fWaterGreen[8][23];
uint8 CTimeCycle::m_fWaterBlue[8][23];
uint8 CTimeCycle::m_fWaterAlpha[8][23];
uint8 CTimeCycle::m_fPostFx1Red[8][23];
uint8 CTimeCycle::m_fPostFx1Green[8][23];
uint8 CTimeCycle::m_fPostFx1Blue[8][23];
uint8 CTimeCycle::m_fPostFx1Alpha[8][23];
uint8 CTimeCycle::m_fPostFx2Red[8][23];
uint8 CTimeCycle::m_fPostFx2Green[8][23];
uint8 CTimeCycle::m_fPostFx2Blue[8][23];
uint8 CTimeCycle::m_fPostFx2Alpha[8][23];
uint8 CTimeCycle::m_fCloudAlpha[8][23];
uint8 CTimeCycle::m_nHighLightMinIntensity[8][23];
uint8 CTimeCycle::m_nWaterFogAlpha[8][23];
uint8 CTimeCycle::m_nDirectionalMult[8][23];
RQVector CTimeCycle::m_vRedGrade[8][23];
RQVector CTimeCycle::m_vGreenGrade[8][23];
RQVector CTimeCycle::m_vBlueGrade[8][23];
CColourSet CTimeCycle::m_CurrentColours;
CTimeCycleBox CTimeCycle::m_aBoxes[32];
int32 CTimeCycle::m_NumBoxes;
uint32 CTimeCycle::m_CurrentStoredValue;
CVector CTimeCycle::m_VectorToSun[16];
float CTimeCycle::m_fShadowFrontX[16];
float CTimeCycle::m_fShadowFrontY[16];
float CTimeCycle::m_fShadowSideX[16];
float CTimeCycle::m_fShadowSideY[16];
float CTimeCycle::m_fShadowDisplacementX[16];
float CTimeCycle::m_fShadowDisplacementY[16];
int32 CTimeCycle::m_FogReduction;
int32 CTimeCycle::m_ExtraColour;
int32 CTimeCycle::m_ExtraColourWeatherType;
int32 CTimeCycle::m_bExtraColourOn;
float CTimeCycle::m_ExtraColourInter;
CRGBA CTimeCycle::m_BelowHorizonGrey;
float CTimeCycle::m_BrightnessAddedToAmbientRed;
float CTimeCycle::m_BrightnessAddedToAmbientGreen;
float CTimeCycle::m_BrightnessAddedToAmbientBlue;
CVector CTimeCycle::m_vecDirnLightToSun;

// ---- externals (original mangled names) --------------------------------
// TheCamera (0xBBA8D0) and gfLaRiotsLightMult (0x885D9C) are
// unmangled in the binary (TERAMATI).
extern char ext_TheCamera[] asm("TheCamera");
extern float ext_gfLaRiotsLightMult asm("gfLaRiotsLightMult");
extern uint8 ext_clockHours
    asm("_ZN6CClock18ms_nGameClockHoursE"); // 0xBBBC1A
extern uint8 ext_clockMinutes
    asm("_ZN6CClock20ms_nGameClockMinutesE"); // 0xBBBC1B
extern uint16 ext_clockSeconds
    asm("_ZN6CClock20ms_nGameClockSecondsE"); // 0xBBBC1C
extern int16 ext_oldWeather
    asm("_ZN8CWeather14OldWeatherTypeE"); // 0xD216F0
extern int16 ext_newWeather
    asm("_ZN8CWeather14NewWeatherTypeE"); // 0xD216F2
extern float ext_weatherInter
    asm("_ZN8CWeather18InterpolationValueE"); // 0xD216FC
extern float ext_underWaterness
    asm("_ZN8CWeather14UnderWaternessE"); // 0xD21714
extern float ext_inTunnelness
    asm("_ZN8CWeather12InTunnelnessE"); // 0xD2171C
extern bool ext_scriptsForceRain
    asm("_ZN8CWeather17bScriptsForceRainE"); // 0xD217A8
extern float ext_lightsMult
    asm("_ZN8CCoronas10LightsMultE"); // 0x88DFF0
extern float ext_timeStep
    asm("_ZN6CTimer12ms_fTimeStepE"); // 0xBDC580
extern bool ext_cutsceneRunning
    asm("_ZN12CCutsceneMgr10ms_runningE"); // 0xBA8925
extern char ext_mobileSettings[]
    asm("_ZN14MobileSettings8settingsE"); // 0x8BEB38
extern bool ext_nightVision
    asm("_ZN12CPostEffects14m_bNightVisionE"); // 0xCEA6A4
extern bool ext_infraredVision
    asm("_ZN12CPostEffects17m_bInfraredVisionE"); // 0xCEA6B4

extern bool ext_isVisionFXActive()
    asm("_ZN12CPostEffects16IsVisionFXActiveEv"); // 0x6DB0D8
extern void ext_calcPedShadowValues(CVector, float*, float*,
                                    float*, float*, float*,
                                    float*)
    asm("_ZN8CShadows19CalcPedShadowValuesE7CVectorPfS1_S1_S1_S1_S1_");
extern bool ext_playerNoRain()
    asm("_ZN10CCullZones12PlayerNoRainEv"); // 0x6F457C
extern bool ext_camNoRain()
    asm("_ZN10CCullZones9CamNoRainEv"); // 0x6F4568
extern void ext_setDir(const char*)
    asm("_ZN8CFileMgr6SetDirEPKc"); // 0x4D293C
extern unsigned long long ext_openFile(const char*, const char*)
    asm("_ZN8CFileMgr8OpenFileEPKcS1_"); // 0x4D2B74
extern int32 ext_closeFile(unsigned long long)
    asm("_ZN8CFileMgr9CloseFileEy"); // 0x4D2F4C
extern char* ext_loadLine(unsigned long long)
    asm("_ZN11CFileLoader8LoadLineEy"); // 0x4D007C

namespace {

// Camera position: m_pMat (+0x18) ? m_pMat->t (+0x30) :
// m_transform.m_translate (+0x08) (TERAMATI in Update and twice
// in CalcColoursForPoint; layout per Placeable.h).
CVector CameraPos() {
    char* mat = *reinterpret_cast<char**>(ext_TheCamera + 0x18);
    const float* p = reinterpret_cast<const float*>(
        mat ? mat + 0x30 : ext_TheCamera + 0x8);
    return CVector(p[0], p[1], p[2]);
}

void PresetGrades(CColourSet& set) {
    const RQVector grade{{0.0f, 0.0f, 0.0f, 1.0f}};
    set.m_vRedGrade = grade;
    set.m_vGreenGrade = grade;
    set.m_vBlueGrade = grade;
}

// Vision-FX constant colours (SetConstantParametersForPostFX
// 0x503FFC; CalcColoursForPoint's tail repeats it verbatim on
// m_CurrentColours). Night/infrared both run if both flags set,
// infrared last (TERAMATI).
void ApplyVisionFX(CColourSet& c) {
    if (!ext_isVisionFXActive())
        return;
    if (ext_nightVision) {
        c.m_fAmbientRed = 0.0f;
        c.m_fAmbientGreen = 0.4f;
        c.m_fAmbientBlue = 0.0f;
        c.m_fAmbientRed_Obj = 0.0f;
        c.m_fAmbientGreen_Obj = 0.4f;
        c.m_fAmbientBlue_Obj = 0.0f;
        c.m_nSkyTopRed = 0;
        c.m_nSkyTopGreen = 128;
        c.m_nSkyTopBlue = 0;
        c.m_nSkyBottomRed = 0;
        c.m_nSkyBottomGreen = 128;
        c.m_nSkyBottomBlue = 0;
        c.m_nShadowStrength = 0;
        c.m_nLightShadowStrength = 0;
        c.m_nPoleShadowStrength = 0;
    }
    if (ext_infraredVision) {
        c.m_fAmbientRed = 0.0f;
        c.m_fAmbientGreen = 0.0f;
        c.m_fAmbientBlue = 1.0f;
        c.m_fAmbientRed_Obj = 0.0f;
        c.m_fAmbientGreen_Obj = 0.0f;
        c.m_fAmbientBlue_Obj = 1.0f;
        c.m_nSkyTopRed = 0;
        c.m_nSkyTopGreen = 0;
        c.m_nSkyTopBlue = 128;
        c.m_nSkyBottomRed = 0;
        c.m_nSkyBottomGreen = 0;
        c.m_nSkyBottomBlue = 128;
        c.m_nShadowStrength = 0;
        c.m_nLightShadowStrength = 0;
        c.m_nPoleShadowStrength = 0;
        c.m_fLightsOnGroundBrightness = 0.0f;
        c.m_nHighLightMinIntensity = 0;
        c.m_nWaterFogAlpha = 0;
    }
}

} // namespace

// 0x50421C: empty.
void CTimeCycle::Shutdown() {}

// 0x504220.
void CTimeCycle::InitForRestart() {
    m_bExtraColourOn = 0;
    m_ExtraColourInter = 0.0f;
}

// 0x504194: flag true keeps m_ExtraColourInter (TERAMATI).
void CTimeCycle::StopExtraColour(bool flag) {
    m_bExtraColourOn = 0;
    if (!flag)
        m_ExtraColourInter = 0.0f;
}

// 0x504130: colour split as time = colour % 8, weather =
// colour / 8 + 21 (signed, TERAMATI); flag selects inter 0/1.
void CTimeCycle::StartExtraColour(int32 colour, bool flag) {
    m_bExtraColourOn = 1;
    m_ExtraColour = colour % 8;
    m_ExtraColourWeatherType = colour / 8 + 21;
    m_ExtraColourInter = flag ? 0.0f : 1.0f;
}

// 0x5041B4: no m_NumBoxes bounds check (quirk, TERAMATI);
// percentage stored * 0.01f; lodMult byte is 128 when lod > 4,
// else trunc(lod * 32).
void CTimeCycle::AddOne(CBox& box, int16 farClip, int32 index,
                        float percentage, float range,
                        float lodMult) {
    CTimeCycleBox& out = m_aBoxes[m_NumBoxes];
    out.m_bBox = box;
    out.m_farClip = farClip;
    out.m_lodMult = lodMult > 4.0f
                        ? static_cast<uint8>(128)
                        : static_cast<uint8>(
                              static_cast<int32>(lodMult * 32.0f));
    out.m_index = index;
    out.m_percentage = percentage * 0.01f;
    out.m_range = range;
    m_NumBoxes++;
}

// 0x50423C / 0x50425C / 0x50427C: scaled by gfLaRiotsLightMult.
float CTimeCycle::GetAmbientRed() {
    return m_CurrentColours.m_fAmbientRed * ext_gfLaRiotsLightMult;
}
float CTimeCycle::GetAmbientGreen() {
    return m_CurrentColours.m_fAmbientGreen *
           ext_gfLaRiotsLightMult;
}
float CTimeCycle::GetAmbientBlue() {
    return m_CurrentColours.m_fAmbientBlue * ext_gfLaRiotsLightMult;
}

// 0x50429C / 0x5042AC / 0x5042BC: unscaled.
float CTimeCycle::GetAmbientRed_Obj() {
    return m_CurrentColours.m_fAmbientRed_Obj;
}
float CTimeCycle::GetAmbientGreen_Obj() {
    return m_CurrentColours.m_fAmbientGreen_Obj;
}
float CTimeCycle::GetAmbientBlue_Obj() {
    return m_CurrentColours.m_fAmbientBlue_Obj;
}

// 0x5042CC / 0x5042EC / 0x50430C: scaled like GetAmbient*.
float CTimeCycle::GetAmbientRed_BeforeBrightness() {
    return m_CurrentColours.m_fAmbientRed_BeforeBrightness *
           ext_gfLaRiotsLightMult;
}
float CTimeCycle::GetAmbientGreen_BeforeBrightness() {
    return m_CurrentColours.m_fAmbientGreen_BeforeBrightness *
           ext_gfLaRiotsLightMult;
}
float CTimeCycle::GetAmbientBlue_BeforeBrightness() {
    return m_CurrentColours.m_fAmbientBlue_BeforeBrightness *
           ext_gfLaRiotsLightMult;
}

// 0x502ADC: tail-call CalcColoursForPoint(camera pos,
// &m_CurrentColours).
void CTimeCycle::Update() {
    CalcColoursForPoint(CameraPos(), &m_CurrentColours);
}

// 0x503FFC.
void CTimeCycle::SetConstantParametersForPostFX() {
    ApplyVisionFX(m_CurrentColours);
}

// 0x5040AC: extra colour disabled during the probe and restored
// after; m_bExtraColourOn is normalised to 0/1 on restore
// (quirk, TERAMATI). Only the local set's grades are preset;
// the rest is filled by CalcColoursForPoint.
float CTimeCycle::FindFarClipForCoors(CVector pos) {
    const int32 extraOn = m_bExtraColourOn;
    const float extraInter = m_ExtraColourInter;
    CColourSet colours;
    PresetGrades(colours);
    m_bExtraColourOn = 0;
    m_ExtraColourInter = 0.0f;
    CalcColoursForPoint(pos, &colours);
    const float farClip = colours.m_fFarClip;
    m_bExtraColourOn = extraOn != 0 ? 1 : 0;
    m_ExtraColourInter = extraInter;
    return farClip;
}

// 0x503E58: nearest box by falloff percentage. Range expands
// x/y by m_range, z by m_range/3 (TERAMATI). Inside a box the
// result is written unconditionally with percentage 1 (quirk:
// a later inside-box overwrites an earlier one); outside, only
// a strictly greater percentage wins. lod=true skips boxes with
// m_lodMult == 32; farClip=true skips boxes with m_farClip == 0
// (compared unsigned); exclude is always skipped.
void CTimeCycle::FindTimeCycleBox(CVector pos,
                                  CTimeCycleBox** box,
                                  float* percentage, bool lod,
                                  bool farClip,
                                  CTimeCycleBox* exclude) {
    *box = nullptr;
    *percentage = 0.0f;
    if (m_NumBoxes < 1)
        return;
    float best = 0.0f;
    for (int32 i = 0; i < m_NumBoxes; i++) {
        CTimeCycleBox* candidate = &m_aBoxes[i];
        if (lod && candidate->m_lodMult == 32)
            continue;
        if (candidate == exclude)
            continue;
        if (farClip &&
            static_cast<uint16>(candidate->m_farClip) == 0)
            continue;
        const float range = candidate->m_range;
        const CVector& min = candidate->m_bBox.m_vecMin;
        const CVector& max = candidate->m_bBox.m_vecMax;
        if (pos.x < min.x - range)
            continue;
        if (pos.y < min.y - range)
            continue;
        if (pos.z < min.z - range / 3.0f)
            continue;
        if (pos.x > max.x + range)
            continue;
        if (pos.y > max.y + range)
            continue;
        if (pos.z > max.z + range / 3.0f)
            continue;
        const float dx = pos.x > max.x ? pos.x - max.x
                         : pos.x < min.x ? min.x - pos.x
                                         : 0.0f;
        const float dy = pos.y > max.y ? pos.y - max.y
                         : pos.y < min.y ? min.y - pos.y
                                         : 0.0f;
        const float dz = pos.z > max.z ? pos.z - max.z
                         : pos.z < min.z ? min.z - pos.z
                                         : 0.0f;
        const float dist =
            std::sqrt(dx * dx + dy * dy + (dz * 3.0f) * (dz * 3.0f));
        if (dist <= 0.0f) {
            *box = candidate;
            *percentage = 1.0f;
            best = 1.0f;
        } else {
            const float perc = 1.0f - dist / range;
            if (perc <= best)
                continue;
            best = perc;
            *box = candidate;
            *percentage = perc;
        }
    }
}

// 0x55D4A0 (Init_overlay.cpp): loads DATA/TIMECYC.DAT (23
// weathers x 8 times) then data/colorcycle.dat (grades).
// Quirks (TERAMATI): the bool argument is unused; comment/empty
// lines are skipped only in TIMECYC.DAT; a null LoadLine result
// is passed straight to sscanf; three %d fields per line
// (arguments 6..8) are parsed and discarded; the last %f local
// is preset to 1.28f once before the loops, so a short line
// reuses the previous value (other locals likewise retain the
// previous iteration's values on a short line); sscanf results
// are unchecked; no SetDir after colorcycle.dat.
void CTimeCycle::Initialise(bool) {
    ext_setDir("DATA");
    unsigned long long file = ext_openFile("TIMECYC.DAT", "rb");
    ext_setDir("");

    int32 ambR, ambG, ambB, ambRObj, ambGObj, ambBObj;
    int32 discarded1, discarded2, discarded3;
    int32 skyTopR, skyTopG, skyTopB, skyBotR, skyBotG, skyBotB;
    int32 sunCoreR, sunCoreG, sunCoreB;
    int32 sunCoronaR, sunCoronaG, sunCoronaB;
    float sunSize, spriteSize, spriteBrightness;
    int32 shadow, lightShadow, poleShadow;
    float farClip, fogStart, lightsOnGround;
    int32 lowR, lowG, lowB, fluffyR, fluffyG, fluffyB;
    float waterR, waterG, waterB, waterA;
    float postFx1R, postFx1G, postFx1B, postFx1A;
    float postFx2R, postFx2G, postFx2B, postFx2A;
    float cloudAlpha;
    int32 highlight, waterFog;
    float directional = 1.28f;

    for (int32 weather = 0; weather < 23; weather++) {
        for (int32 time = 0; time < 8; time++) {
            char* line;
            do {
                line = ext_loadLine(file);
            } while (line && (line[0] == '/' || line[0] == '\0'));
            std::sscanf(
                line,
                "%d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d "
                "%d %d %d %d %d %f %f %f %d %d %d %f %f %f %d %d "
                "%d %d %d %d %f %f %f %f  %f %f %f %f  %f %f %f "
                "%f %f %d %d %f",
                &ambR, &ambG, &ambB, &ambRObj, &ambGObj, &ambBObj,
                &discarded1, &discarded2, &discarded3, &skyTopR,
                &skyTopG, &skyTopB, &skyBotR, &skyBotG, &skyBotB,
                &sunCoreR, &sunCoreG, &sunCoreB, &sunCoronaR,
                &sunCoronaG, &sunCoronaB, &sunSize, &spriteSize,
                &spriteBrightness, &shadow, &lightShadow,
                &poleShadow, &farClip, &fogStart, &lightsOnGround,
                &lowR, &lowG, &lowB, &fluffyR, &fluffyG, &fluffyB,
                &waterR, &waterG, &waterB, &waterA, &postFx1R,
                &postFx1G, &postFx1B, &postFx1A, &postFx2R,
                &postFx2G, &postFx2B, &postFx2A, &cloudAlpha,
                &highlight, &waterFog, &directional);

            m_nAmbientRed[time][weather] = static_cast<uint8>(ambR);
            m_nAmbientGreen[time][weather] =
                static_cast<uint8>(ambG);
            m_nAmbientBlue[time][weather] = static_cast<uint8>(ambB);
            m_nAmbientRed_Obj[time][weather] =
                static_cast<uint8>(ambRObj);
            m_nAmbientGreen_Obj[time][weather] =
                static_cast<uint8>(ambGObj);
            m_nAmbientBlue_Obj[time][weather] =
                static_cast<uint8>(ambBObj);
            m_nSkyTopRed[time][weather] =
                static_cast<uint8>(skyTopR);
            m_nSkyTopGreen[time][weather] =
                static_cast<uint8>(skyTopG);
            m_nSkyTopBlue[time][weather] =
                static_cast<uint8>(skyTopB);
            m_nSkyBottomRed[time][weather] =
                static_cast<uint8>(skyBotR);
            m_nSkyBottomGreen[time][weather] =
                static_cast<uint8>(skyBotG);
            m_nSkyBottomBlue[time][weather] =
                static_cast<uint8>(skyBotB);
            m_nSunCoreRed[time][weather] =
                static_cast<uint8>(sunCoreR);
            m_nSunCoreGreen[time][weather] =
                static_cast<uint8>(sunCoreG);
            m_nSunCoreBlue[time][weather] =
                static_cast<uint8>(sunCoreB);
            m_nSunCoronaRed[time][weather] =
                static_cast<uint8>(sunCoronaR);
            m_nSunCoronaGreen[time][weather] =
                static_cast<uint8>(sunCoronaG);
            m_nSunCoronaBlue[time][weather] =
                static_cast<uint8>(sunCoronaB);
            m_fSunSize[time][weather] = static_cast<int8>(
                static_cast<int32>(sunSize * 10.0f + 0.5f));
            m_fSpriteSize[time][weather] = static_cast<int8>(
                static_cast<int32>(spriteSize * 10.0f + 0.5f));
            m_fSpriteBrightness[time][weather] = static_cast<int8>(
                static_cast<int32>(spriteBrightness * 10.0f + 0.5f));
            m_nShadowStrength[time][weather] =
                static_cast<uint8>(shadow);
            m_nLightShadowStrength[time][weather] =
                static_cast<uint8>(lightShadow);
            m_nPoleShadowStrength[time][weather] =
                static_cast<uint8>(poleShadow);
            m_fFarClip[time][weather] =
                static_cast<int16>(static_cast<int32>(farClip));
            m_fFogStart[time][weather] =
                static_cast<int16>(static_cast<int32>(fogStart));
            m_fLightsOnGroundBrightness[time][weather] =
                static_cast<int8>(static_cast<int32>(
                    lightsOnGround * 10.0f + 0.5f));
            m_nLowCloudsRed[time][weather] =
                static_cast<uint8>(lowR);
            m_nLowCloudsGreen[time][weather] =
                static_cast<uint8>(lowG);
            m_nLowCloudsBlue[time][weather] =
                static_cast<uint8>(lowB);
            m_nFluffyCloudsBottomRed[time][weather] =
                static_cast<uint8>(fluffyR);
            m_nFluffyCloudsBottomGreen[time][weather] =
                static_cast<uint8>(fluffyG);
            m_nFluffyCloudsBottomBlue[time][weather] =
                static_cast<uint8>(fluffyB);
            m_fWaterRed[time][weather] =
                static_cast<uint8>(static_cast<int32>(waterR));
            m_fWaterGreen[time][weather] =
                static_cast<uint8>(static_cast<int32>(waterG));
            m_fWaterBlue[time][weather] =
                static_cast<uint8>(static_cast<int32>(waterB));
            m_fWaterAlpha[time][weather] =
                static_cast<uint8>(static_cast<int32>(waterA));
            m_fPostFx1Red[time][weather] =
                static_cast<uint8>(static_cast<int32>(postFx1R));
            m_fPostFx1Green[time][weather] =
                static_cast<uint8>(static_cast<int32>(postFx1G));
            m_fPostFx1Blue[time][weather] =
                static_cast<uint8>(static_cast<int32>(postFx1B));
            m_fPostFx1Alpha[time][weather] =
                static_cast<uint8>(static_cast<int32>(postFx1A));
            m_fPostFx2Red[time][weather] =
                static_cast<uint8>(static_cast<int32>(postFx2R));
            m_fPostFx2Green[time][weather] =
                static_cast<uint8>(static_cast<int32>(postFx2G));
            m_fPostFx2Blue[time][weather] =
                static_cast<uint8>(static_cast<int32>(postFx2B));
            m_fPostFx2Alpha[time][weather] =
                static_cast<uint8>(static_cast<int32>(postFx2A));
            m_fCloudAlpha[time][weather] =
                static_cast<uint8>(static_cast<int32>(cloudAlpha));
            m_nHighLightMinIntensity[time][weather] =
                static_cast<uint8>(highlight);
            m_nWaterFogAlpha[time][weather] =
                static_cast<uint8>(waterFog);
            m_nDirectionalMult[time][weather] =
                static_cast<uint8>(
                    static_cast<int32>(directional * 100.0f));
        }
    }
    ext_closeFile(file);

    file = ext_openFile("data/colorcycle.dat", "rb");
    for (int32 weather = 0; weather < 23; weather++) {
        for (int32 time = 0; time < 8; time++) {
            RQVector& red = m_vRedGrade[time][weather];
            RQVector& green = m_vGreenGrade[time][weather];
            RQVector& blue = m_vBlueGrade[time][weather];
            char* line = ext_loadLine(file);
            std::sscanf(line,
                        "%f %f %f %f %f %f %f %f %f %f %f %f",
                        &red.arr[0], &red.arr[1], &red.arr[2],
                        &red.arr[3], &green.arr[0], &green.arr[1],
                        &green.arr[2], &green.arr[3], &blue.arr[0],
                        &blue.arr[1], &blue.arr[2], &blue.arr[3]);
            // xyz *= 0.67; w = (w - excess) * 0.67 where excess
            // is (sum(xyz) - 1.7) * 0.13 when sum > 1.7, else 0
            // (TERAMATI 0x55DC04..0x55DCD0).
            RQVector* grades[3] = {&red, &green, &blue};
            for (RQVector* grade : grades) {
                const float sum =
                    grade->arr[0] + grade->arr[1] + grade->arr[2];
                const float excess =
                    sum > 1.7f ? (sum - 1.7f) * 0.13f : 0.0f;
                grade->arr[0] *= 0.67f;
                grade->arr[1] *= 0.67f;
                grade->arr[2] *= 0.67f;
                grade->arr[3] = (grade->arr[3] - excess) * 0.67f;
            }
        }
    }
    ext_closeFile(file);

    // Exact bits 0xBEFFFFFF / 0xBEFFFFFF / 0x3F3504F3
    // (TERAMATI), i.e. just above -0.5, not -0.5f itself.
    m_vecDirnLightToSun =
        CVector(-0.49999997f, -0.49999997f, 0.70710677f);
    m_vecDirnLightToSun.Normalise();
    m_FogReduction = 0;
    m_bExtraColourOn = 0;
}

// 0x502B0C. Order and quirks TERAMATI unless noted:
// - three box searches up front (LOD, far-clip pair, blend box);
//   of the far-clip pair the wider box is applied first.
// - sky colours scaled by (3 + 1/LightsMult) * 0.25 and clamped
//   with an unsigned compare, so negative results become 255.
// - sun vector / shadow values written every call, rotating
//   m_CurrentStoredValue through 0..15.
// - blend-box groups are skipped whole when the first table
//   entry is 255 (or -1 for far clip / fog start).
// - FogReduction increments to at most 65, not 64 (csinc).
// - BelowHorizonGrey blends against m_CurrentColours' sky
//   bottom (not the output set) by UnderWaterness.
// - BrightnessAdded* only written when the brightness factor
//   exceeds 1.
// - vision-FX tail writes m_CurrentColours, not *colours.
void CTimeCycle::CalcColoursForPoint(CVector pos,
                                     CColourSet* colours) {
    CTimeCycleBox* lodBox;
    float lodPerc;
    FindTimeCycleBox(pos, &lodBox, &lodPerc, true, false,
                     nullptr);
    CTimeCycleBox* farBox;
    float farPerc;
    FindTimeCycleBox(pos, &farBox, &farPerc, false, true,
                     nullptr);
    CTimeCycleBox* farBox2 = nullptr;
    float farPerc2 = 0.0f;
    if (farBox) {
        FindTimeCycleBox(pos, &farBox2, &farPerc2, false, true,
                         farBox);
        if (farBox2 &&
            farBox->m_bBox.m_vecMax.x - farBox->m_bBox.m_vecMin.x <
                farBox2->m_bBox.m_vecMax.x -
                    farBox2->m_bBox.m_vecMin.x) {
            CTimeCycleBox* tmpBox = farBox;
            farBox = farBox2;
            farBox2 = tmpBox;
            const float tmpPerc = farPerc;
            farPerc = farPerc2;
            farPerc2 = tmpPerc;
        }
    }
    CTimeCycleBox* blendBox;
    float blendPerc;
    FindTimeCycleBox(pos, &blendBox, &blendPerc, false, false,
                     nullptr);

    // Time of day -> [time, nextTime] and interpolation factor.
    static const uint8 hoursTable[9] = {0, 5, 6, 7, 12,
                                        19, 20, 22, 24};
    float hours = static_cast<float>(ext_clockHours) +
                  static_cast<float>(ext_clockMinutes) / 60.0f +
                  static_cast<float>(ext_clockSeconds) / 3600.0f;
    hours = std::fmin(hours, 23.999f);
    int32 time = -1;
    const uint8* hourPtr = hoursTable + 1;
    uint8 nextHour;
    do {
        nextHour = *hourPtr++;
        time++;
    } while (hours >= static_cast<float>(nextHour));
    const int32 nextTime = (time + 1) % 8;
    const float timeInter =
        (hours - static_cast<float>(hoursTable[time])) /
        static_cast<float>(nextHour - hoursTable[time]);
    const float weatherInter = ext_weatherInter;

    // Blend-box table indices: time = index % 8, weather 21 or
    // 22 depending on index >= 8 (TERAMATI).
    int32 blendTime = 0;
    int32 blendWeather = 0;
    if (blendBox) {
        blendWeather = blendBox->m_index >= 8 ? 22 : 21;
        blendTime = blendBox->m_index % 8;
    }

    CColourSet oldTime(time, ext_oldWeather);
    CColourSet oldNext(nextTime, ext_oldWeather);
    CColourSet newTime(time, ext_newWeather);
    CColourSet newNext(nextTime, ext_newWeather);
    CColourSet oldSet;
    CColourSet newSet;
    PresetGrades(oldSet);
    PresetGrades(newSet);

    // Height blend towards weather 0/1 for weathers 2/3.
    const float camZ = CameraPos().z;
    const float heightInter =
        std::fmin(std::fmax((camZ - 20.0f) / 200.0f, 0.0f), 1.0f);
    if (heightInter > 0.0f) {
        const struct {
            int16 weather;
            CColourSet* a;
            CColourSet* b;
        } pairs[2] = {{ext_oldWeather, &oldTime, &oldNext},
                      {ext_newWeather, &newTime, &newNext}};
        for (const auto& pair : pairs) {
            if (pair.weather != 2 && pair.weather != 3)
                continue;
            const int32 target = pair.weather == 3 ? 1 : 0;
            CColourSet tempA(time, target);
            pair.a->Interpolate(pair.a, &tempA,
                                1.0f - heightInter, heightInter,
                                false);
            CColourSet tempB(nextTime, target);
            pair.b->Interpolate(pair.b, &tempB,
                                1.0f - heightInter, heightInter,
                                false);
        }
    }

    oldSet.Interpolate(&oldTime, &oldNext, 1.0f - timeInter,
                       timeInter, false);
    newSet.Interpolate(&newTime, &newNext, 1.0f - timeInter,
                       timeInter, false);
    colours->Interpolate(&oldSet, &newSet, 1.0f - weatherInter,
                         weatherInter, false);

    // Sky scale/clamp.
    const float skyFactor =
        (3.0f + 1.0f / ext_lightsMult) * 0.25f;
    uint16* sky[6] = {&colours->m_nSkyTopRed,
                      &colours->m_nSkyTopGreen,
                      &colours->m_nSkyTopBlue,
                      &colours->m_nSkyBottomRed,
                      &colours->m_nSkyBottomGreen,
                      &colours->m_nSkyBottomBlue};
    for (uint16* value : sky) {
        const int32 scaled =
            static_cast<int32>(skyFactor *
                               static_cast<float>(*value));
        *value = static_cast<uint32>(scaled) < 255
                     ? static_cast<uint16>(scaled)
                     : static_cast<uint16>(255);
    }

    if (m_FogReduction != 0) {
        colours->m_fFarClip = std::fmax(
            colours->m_fFarClip,
            static_cast<float>(m_FogReduction) * 10.15625f);
    }

    // Sun direction + shadow values, rotating stored slot.
    m_CurrentStoredValue = (m_CurrentStoredValue + 1) & 0xF;
    const float sunAngle =
        (static_cast<float>(ext_clockHours * 60 +
                            ext_clockMinutes) +
         static_cast<float>(ext_clockSeconds) / 60.0f) *
        0.004363323f;
    CVector& sun = m_VectorToSun[m_CurrentStoredValue];
    sun = CVector(std::sin(sunAngle) + 0.7f, -0.7f,
                  0.2f - std::cos(sunAngle));
    sun.Normalise();

    // Blend box (index >= 0 only).
    if (blendBox && blendBox->m_index >= 0) {
        const float blend = blendBox->m_percentage * blendPerc;
        const float inv = 1.0f - blend;
        const int32 t = blendTime;
        const int32 w = blendWeather;
        auto blendU16 = [&](uint16& out, uint8 table) {
            out = static_cast<uint16>(static_cast<int32>(
                inv * static_cast<float>(out) +
                blend * static_cast<float>(table)));
        };
        auto blendF = [&](float& out, uint8 table) {
            out = inv * out +
                  blend * static_cast<float>(table);
        };
        if (m_nSkyTopRed[t][w] != 255) {
            blendU16(colours->m_nSkyTopRed, m_nSkyTopRed[t][w]);
            blendU16(colours->m_nSkyTopGreen,
                     m_nSkyTopGreen[t][w]);
            blendU16(colours->m_nSkyTopBlue, m_nSkyTopBlue[t][w]);
        }
        if (m_nSkyBottomRed[t][w] != 255) {
            blendU16(colours->m_nSkyBottomRed,
                     m_nSkyBottomRed[t][w]);
            blendU16(colours->m_nSkyBottomGreen,
                     m_nSkyBottomGreen[t][w]);
            blendU16(colours->m_nSkyBottomBlue,
                     m_nSkyBottomBlue[t][w]);
        }
        if (m_fWaterRed[t][w] != 255) {
            blendF(colours->m_fWaterRed, m_fWaterRed[t][w]);
            blendF(colours->m_fWaterGreen, m_fWaterGreen[t][w]);
            blendF(colours->m_fWaterBlue, m_fWaterBlue[t][w]);
            blendF(colours->m_fWaterAlpha, m_fWaterAlpha[t][w]);
        }
        if (m_nAmbientRed[t][w] != 255) {
            blendF(colours->m_fAmbientRed, m_nAmbientRed[t][w]);
            blendF(colours->m_fAmbientGreen,
                   m_nAmbientGreen[t][w]);
            blendF(colours->m_fAmbientBlue, m_nAmbientBlue[t][w]);
        }
        if (m_nAmbientRed_Obj[t][w] != 255) {
            blendF(colours->m_fAmbientRed_Obj,
                   m_nAmbientRed_Obj[t][w]);
            blendF(colours->m_fAmbientGreen_Obj,
                   m_nAmbientGreen_Obj[t][w]);
            blendF(colours->m_fAmbientBlue_Obj,
                   m_nAmbientBlue_Obj[t][w]);
        }
        if (m_fFarClip[t][w] != -1) {
            colours->m_fFarClip =
                inv * colours->m_fFarClip +
                blend * std::fmin(colours->m_fFarClip,
                                  static_cast<float>(
                                      m_fFarClip[t][w]));
        }
        if (m_fFogStart[t][w] != -1) {
            colours->m_fFogStart =
                inv * colours->m_fFogStart +
                blend * static_cast<float>(m_fFogStart[t][w]);
        }
        if (m_fPostFx1Red[t][w] != 255) {
            blendF(colours->m_fPostFx1Red, m_fPostFx1Red[t][w]);
            blendF(colours->m_fPostFx1Green,
                   m_fPostFx1Green[t][w]);
            blendF(colours->m_fPostFx1Blue, m_fPostFx1Blue[t][w]);
            blendF(colours->m_fPostFx1Alpha,
                   m_fPostFx1Alpha[t][w]);
        }
        if (m_fPostFx2Red[t][w] != 255) {
            blendF(colours->m_fPostFx2Red, m_fPostFx2Red[t][w]);
            blendF(colours->m_fPostFx2Green,
                   m_fPostFx2Green[t][w]);
            blendF(colours->m_fPostFx2Blue, m_fPostFx2Blue[t][w]);
            blendF(colours->m_fPostFx2Alpha,
                   m_fPostFx2Alpha[t][w]);
        }
        RQVector* outGrades[3] = {&colours->m_vRedGrade,
                                  &colours->m_vGreenGrade,
                                  &colours->m_vBlueGrade};
        const RQVector* tableGrades[3] = {&m_vRedGrade[t][w],
                                          &m_vGreenGrade[t][w],
                                          &m_vBlueGrade[t][w]};
        for (int32 i = 0; i < 3; i++)
            for (int32 j = 0; j < 4; j++)
                outGrades[i]->arr[j] =
                    inv * outGrades[i]->arr[j] +
                    blend * tableGrades[i]->arr[j];
    }

    // LOD / far-clip boxes.
    if (lodBox) {
        colours->m_fLODMultiplier =
            (1.0f - lodPerc) * colours->m_fLODMultiplier +
            lodPerc * (static_cast<float>(lodBox->m_lodMult) *
                       0.03125f);
    }
    const struct {
        CTimeCycleBox* box;
        float perc;
    } farBoxes[2] = {{farBox, farPerc}, {farBox2, farPerc2}};
    for (const auto& entry : farBoxes) {
        if (!entry.box)
            continue;
        colours->m_fFarClip =
            (1.0f - entry.perc) * colours->m_fFarClip +
            entry.perc *
                std::fmin(colours->m_fFarClip,
                          static_cast<float>(entry.box->m_farClip));
    }

    // Extra colour fade.
    const float extraStep = ext_timeStep / 120.0f;
    float extraInter = m_ExtraColourInter;
    bool applyExtra = false;
    if (m_bExtraColourOn) {
        extraInter += extraStep;
        if (extraInter > 1.0f) {
            extraInter = 1.0f;
            m_ExtraColourInter = 1.0f;
            applyExtra = true;
        } else {
            m_ExtraColourInter = extraInter;
            applyExtra = extraInter > 0.0f;
        }
    } else {
        extraInter -= extraStep;
        if (extraInter < 0.0f) {
            m_ExtraColourInter = 0.0f;
        } else {
            m_ExtraColourInter = extraInter;
            applyExtra = extraInter > 0.0f;
        }
    }
    if (applyExtra) {
        CColourSet extra(m_ExtraColour, m_ExtraColourWeatherType);
        const bool allZero =
            m_nSkyTopRed[m_ExtraColour]
                        [m_ExtraColourWeatherType] == 0 &&
            m_nSkyTopGreen[m_ExtraColour]
                          [m_ExtraColourWeatherType] == 0 &&
            m_nSkyTopBlue[m_ExtraColour]
                         [m_ExtraColourWeatherType] == 0;
        const float inter = m_ExtraColourInter;
        colours->Interpolate(colours, &extra, 1.0f - inter,
                             inter, allZero);
    }

    if (ext_underWaterness > 0.0f) {
        CColourSet underA(time, 20);
        CColourSet underB(nextTime, 20);
        CColourSet underSet;
        PresetGrades(underSet);
        underSet.Interpolate(&underA, &underB, 1.0f - timeInter,
                             timeInter, false);
        const float under = ext_underWaterness;
        colours->Interpolate(colours, &underSet, 1.0f - under,
                             under, false);
    }

    if (ext_inTunnelness > 0.0f) {
        CColourSet tunnel(1, 22);
        const bool allZero = m_nSkyTopRed[1][22] == 0 &&
                             m_nSkyTopGreen[1][22] == 0 &&
                             m_nSkyTopBlue[1][22] == 0;
        const float tunnelness = ext_inTunnelness;
        colours->Interpolate(colours, &tunnel,
                             1.0f - tunnelness, tunnelness,
                             allZero);
    }

    // Ambient quantised to 1/255 steps (trunc first).
    float* ambient[6] = {&colours->m_fAmbientRed,
                         &colours->m_fAmbientGreen,
                         &colours->m_fAmbientBlue,
                         &colours->m_fAmbientRed_Obj,
                         &colours->m_fAmbientGreen_Obj,
                         &colours->m_fAmbientBlue_Obj};
    for (float* value : ambient)
        *value = static_cast<float>(static_cast<int32>(*value)) *
                 (1.0f / 255.0f);

    const uint32 stored = m_CurrentStoredValue;
    ext_calcPedShadowValues(
        m_VectorToSun[stored], &m_fShadowFrontX[stored],
        &m_fShadowFrontY[stored], &m_fShadowSideX[stored],
        &m_fShadowSideY[stored], &m_fShadowDisplacementX[stored],
        &m_fShadowDisplacementY[stored]);

    // Rain fog counter. The camera float at +0x988 is inside
    // m_cameraMatrix (Camera.h: m_cameraMatrix at 0x970); its
    // exact field name is BELUM TERBUKTI, the offset and the
    // -0.9f threshold are TERAMATI.
    const float cameraField =
        *reinterpret_cast<const float*>(ext_TheCamera + 0x988);
    bool increaseFog;
    if (cameraField < -0.9f) {
        increaseFog = true;
    } else if (ext_scriptsForceRain) {
        increaseFog = false;
    } else if (ext_playerNoRain() || ext_camNoRain()) {
        increaseFog = true;
    } else {
        increaseFog = ext_cutsceneRunning;
    }
    if (increaseFog) {
        // csinc: caps at 65, and pulls larger values down to 65.
        m_FogReduction =
            m_FogReduction + 1 >= 64 ? 65 : m_FogReduction + 1;
    } else {
        m_FogReduction =
            m_FogReduction - 1 < 0 ? 0 : m_FogReduction - 1;
    }

    // Far clip pulled in at height.
    if (camZ >= 200.0f) {
        if (camZ > 500.0f) {
            colours->m_fFarClip =
                std::fmin(colours->m_fFarClip, 1000.0f);
        } else if (colours->m_fFarClip > 1000.0f) {
            const float t = (camZ - 200.0f) / 300.0f;
            colours->m_fFarClip =
                colours->m_fFarClip +
                t * (1000.0f - colours->m_fFarClip);
        }
    }

    // Below-horizon grey.
    static const uint8 greyValues[8] = {30, 30, 30, 50,
                                        60, 60, 50, 35};
    const float greyTime =
        timeInter * static_cast<float>(greyValues[nextTime]) +
        (1.0f - timeInter) *
            static_cast<float>(greyValues[time]);
    const uint8 grey = static_cast<uint8>(
        static_cast<int32>(greyTime) & 0xFF);
    const float under = ext_underWaterness;
    m_BelowHorizonGrey.r = static_cast<uint8>(static_cast<int32>(
        (1.0f - under) * static_cast<float>(grey) +
        under * static_cast<float>(
                    m_CurrentColours.m_nSkyBottomRed)));
    m_BelowHorizonGrey.g = static_cast<uint8>(static_cast<int32>(
        (1.0f - under) * static_cast<float>(grey) +
        under * static_cast<float>(
                    m_CurrentColours.m_nSkyBottomGreen)));
    m_BelowHorizonGrey.b = static_cast<uint8>(static_cast<int32>(
        (1.0f - under) * static_cast<float>(grey) +
        under * static_cast<float>(
                    m_CurrentColours.m_nSkyBottomBlue)));

    colours->m_fAmbientRed_BeforeBrightness =
        colours->m_fAmbientRed;
    colours->m_fAmbientGreen_BeforeBrightness =
        colours->m_fAmbientGreen;
    colours->m_fAmbientBlue_BeforeBrightness =
        colours->m_fAmbientBlue;

    // Brightness setting at MobileSettings::settings + 0x290
    // (entry 16 value field, INFERENSI name; offset TERAMATI).
    const int32 brightness = *reinterpret_cast<const int32*>(
        ext_mobileSettings + 0x290);
    float factor;
    if (brightness <= 59) {
        factor = static_cast<float>(brightness) / 60.0f * 0.8f +
                 0.2f;
        colours->m_fAmbientRed *= factor;
        colours->m_fAmbientGreen *= factor;
        colours->m_fAmbientBlue *= factor;
    } else {
        factor = (static_cast<float>(brightness) - 60.0f) * 2.0f /
                     40.0f +
                 1.0f;
        const float maxAmbient =
            std::fmax(std::fmax(colours->m_fAmbientRed,
                                colours->m_fAmbientGreen),
                      colours->m_fAmbientBlue);
        const float add = maxAmbient - factor * maxAmbient;
        colours->m_fAmbientRed += add;
        colours->m_fAmbientGreen += add;
        colours->m_fAmbientBlue += add;
    }
    if (factor > 1.0f) {
        float newR = colours->m_fAmbientRed;
        float newG = colours->m_fAmbientGreen;
        float newB = colours->m_fAmbientBlue;
        float maxAmbient =
            std::fmax(std::fmax(newR, newG), newB);
        const float target = (factor * 0.12f - 0.12f) * 0.5f;
        if (maxAmbient == 0.0f) {
            newR = newG = newB = 0.001f;
            colours->m_fAmbientRed = 0.001f;
            colours->m_fAmbientGreen = 0.001f;
            colours->m_fAmbientBlue = 0.001f;
            maxAmbient = 0.001f;
        }
        if (target > maxAmbient) {
            const float scale = target / maxAmbient;
            newR *= scale;
            newG *= scale;
            newB *= scale;
            colours->m_fAmbientRed = newR;
            colours->m_fAmbientGreen = newG;
            colours->m_fAmbientBlue = newB;
        }
        m_BrightnessAddedToAmbientRed =
            newR - colours->m_fAmbientRed_BeforeBrightness;
        m_BrightnessAddedToAmbientGreen =
            newG - colours->m_fAmbientGreen_BeforeBrightness;
        m_BrightnessAddedToAmbientBlue =
            newB - colours->m_fAmbientBlue_BeforeBrightness;
    }

    // LOD multiplier grows away from the map centre.
    auto outside = [](float v) {
        if (v < -3000.0f)
            return -3000.0f - v;
        if (v > 3000.0f)
            return v - 3000.0f;
        return 0.0f;
    };
    const float outsideSum = outside(pos.x) + outside(pos.y);
    if (outsideSum >= 1000.0f) {
        colours->m_fLODMultiplier *= 2.0f;
    } else if (outsideSum >= 0.0f) {
        colours->m_fLODMultiplier *=
            1.0f + outsideSum / 1000.0f;
    }

    ApplyVisionFX(m_CurrentColours);
}
