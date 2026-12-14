// CWeather — reimplemented from the arm64 disassembly of the
// locked target (0x6F0B1C..0x6F2FA4). Reversed, NOT verified.
// All offsets/constants TERAMATI unless marked otherwise.

#include "Weather.h"

#include <cmath>
#include <cstdlib>
#include <cstring>

// ---- statics (addresses in Weather.h) ------------------------------
CAEWeatherAudioEntity CWeather::m_WeatherAudioEntity;
int16 CWeather::OldWeatherType;
int16 CWeather::NewWeatherType;
int16 CWeather::ForcedWeatherType;
int16 CWeather::WeatherRegion;
int32 CWeather::WeatherTypeInList;
float CWeather::InterpolationValue;
float CWeather::WetRoads;
float CWeather::CloudCoverage;
float CWeather::Foggyness;
float CWeather::Foggyness_SF;
float CWeather::ExtraSunnyness;
float CWeather::UnderWaterness;
float CWeather::WaterDepth;
float CWeather::InTunnelness;
float CWeather::Rain;
float CWeather::Sandstorm;
float CWeather::Wind;
CVector CWeather::WindDir;
float CWeather::WindClipped;
float CWeather::Wavyness;
float CWeather::Rainbow;
float CWeather::SunGlare;
float CWeather::HeatHaze;
float CWeather::HeatHazeFXControl;
float CWeather::WaterFog;
float CWeather::WaterFogFXControl;
float CWeather::HeadLightsSpectrum;
bool CWeather::LightningBurst;
bool CWeather::LightningFlash;
int32 CWeather::LightningStart;
int32 CWeather::LightningDuration;
uint32 CWeather::WhenToPlayLightningSound;
uint32 CWeather::LightningFlashLastChange;
float CWeather::LightningStartX;
float CWeather::LightningStartY;
int32 CWeather::CurrentRainParticleStrength;
CVector CWeather::TwisterPos[3];
int32 CWeather::TwisterIndex;
float CWeather::Earthquake;
bool CWeather::bScriptsForceRain;
float CWeather::TrafficLightsBrightness;
int32 CWeather::StreamAfterRainTimer = 800; // .data 0x88EE1C

// Weather type lists (int8[64] each, .data contents TERAMATI)
// and per-type windyness (float[23], 0x88EDC0).
int8 WeatherTypesListDefault[64] = {
    13, 13, 13, 13, 13, 13, 13, 13, 14, 15, 9,  9,  15, 14, 13, 14,
    14, 13, 13, 13, 13, 14, 14, 13, 13, 13, 13, 13, 13, 13, 13, 13,
    13, 13, 14, 14, 14, 14, 14, 14, 15, 9,  9,  15, 16, 16, 16, 16,
    15, 14, 14, 14, 14, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13};
int8 WeatherTypesListLA[64] = {
    2, 2, 0, 0, 0, 2, 2, 2, 3, 0, 3, 2, 0, 0, 3, 3,
    3, 4, 4, 0, 0, 1, 1, 0, 2, 2, 2, 2, 2, 2, 2, 2,
    2, 2, 3, 3, 3, 3, 3, 3, 2, 2, 3, 3, 0, 0, 16, 0,
    4, 1, 1, 1, 1, 0, 0, 2, 2, 2, 2, 2, 2, 2, 2, 2};
int8 WeatherTypesListSF[64] = {
    5, 5, 5, 5, 5, 7, 7, 9, 9, 7, 5, 5, 5, 5, 5, 7,
    7, 7, 8, 8, 7, 7, 5, 5, 5, 5, 6, 6, 5, 7, 9, 9,
    7, 5, 5, 7, 5, 5, 6, 6, 5, 5, 5, 7, 7, 8, 8, 7,
    7, 9, 9, 5, 5, 6, 6, 6, 5, 5, 6, 7, 7, 6, 6, 5};
int8 WeatherTypesListVegas[64] = {
    11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11,
    11, 11, 11, 10, 10, 10, 10, 10, 11, 11, 11, 11, 11, 11, 11, 11,
    11, 11, 10, 11, 11, 11, 11, 10, 11, 11, 11, 11, 10, 11, 11, 11,
    11, 11, 11, 11, 11, 11, 11, 11, 10, 10, 12, 12, 10, 12, 10, 10};
int8 WeatherTypesListDesert[64] = {
    17, 17, 17, 19, 19, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17,
    17, 17, 17, 18, 18, 18, 18, 18, 17, 17, 17, 17, 17, 17, 17, 17,
    17, 17, 17, 17, 17, 17, 19, 19, 19, 17, 17, 17, 17, 17, 17, 17,
    17, 17, 17, 18, 18, 18, 17, 17, 17, 17, 17, 17, 19, 19, 19, 17};
float Windyness[23] = {0.0f, 0.25f, 0.0f, 0.2f,  0.7f, 0.25f, 0.0f,
                       0.7f, 1.0f,  0.0f, 0.2f,  0.0f, 0.4f,  0.0f,
                       0.3f, 0.7f,  1.0f, 0.0f,  0.3f, 1.5f,  0.0f,
                       0.0f, 0.0f};

// File-scope static in the original TU (0xD217BC).
static bool pPrevRain;

// ---- externals (asm-label = original mangled name) -----------------
extern char TheCamera[] asm("TheCamera");
extern char g_fx[] asm("g_fx");
extern int32 TempBufferIndicesStored asm("TempBufferIndicesStored");
extern int32 TempBufferVerticesStored asm("TempBufferVerticesStored");
extern uint16 TempBufferRenderIndexList[]
    asm("TempBufferRenderIndexList");
// TempVertexBuffer: 0x24-byte vertices (pos, pad, colour, u, v).
struct TempVertex {
    float x, y, z;
    uint32 pad0C[3];
    uint32 colour; // 0x18
    float u;       // 0x1C
    float v;       // 0x20
};
VALIDATE_SIZE(TempVertex, 0x24);
extern TempVertex TempVertexBuffer[] asm("TempVertexBuffer");

extern uint32 ext_frameCounter asm("_ZN6CTimer14m_FrameCounterE");
extern uint32 ext_timeMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern float ext_timeStep asm("_ZN6CTimer12ms_fTimeStepE");
extern bool ext_codePause asm("_ZN6CTimer11m_CodePauseE");
extern uint8 ext_clockHours asm("_ZN6CClock18ms_nGameClockHoursE");
extern uint8 ext_clockMinutes asm("_ZN6CClock20ms_nGameClockMinutesE");
// Read as one byte in the original (see Weather.h note).
extern uint8 ext_clockSeconds asm("_ZN6CClock20ms_nGameClockSecondsE");
extern int32 ext_currArea asm("_ZN5CGame8currAreaE");
extern bool ext_cutsceneRunning asm("_ZN12CCutsceneMgr10ms_runningE");
extern bool ext_snapShotActive
    asm("_ZN10CSpecialFX15bSnapShotActiveE");
extern int32 ext_storedValue
    asm("_ZN10CTimeCycle20m_CurrentStoredValueE");
extern CVector ext_vectorToSun[] asm("_ZN10CTimeCycle13m_VectorToSunE");
extern char ext_currentColours[]
    asm("_ZN10CTimeCycle16m_CurrentColoursE");
extern int32 ext_fogReduction asm("_ZN10CTimeCycle14m_FogReductionE");
extern int32 ext_heatHazeStart
    asm("_ZN12CPostEffects26m_HeatHazeFXHourOfDayStartE");
extern int32 ext_heatHazeEnd
    asm("_ZN12CPostEffects24m_HeatHazeFXHourOfDayEndE");
extern float ext_heatHazeFade
    asm("_ZN12CPostEffects22m_fHeatHazeFXFadeSpeedE");
extern float ext_heatHazeInsideFade
    asm("_ZN12CPostEffects36m_fHeatHazeFXInsideBuildingFadeSpeedE");
extern uint8 ext_currentFlagsCamera[]
    asm("_ZN10CCullZones19CurrentFlags_CameraE");
extern char ext_mobileSettings[] asm("_ZN14MobileSettings8settingsE");

bool ext_camNoRain() asm("_ZN10CCullZones9CamNoRainEv");
bool ext_playerNoRain() asm("_ZN10CCullZones12PlayerNoRainEv");
void* ext_findPlayerPed(int32) asm("_Z13FindPlayerPedi");
void* ext_findPlayerVehicle(int32, bool) asm("_Z17FindPlayerVehicleib");
CVector ext_findPlayerCoors(int32) asm("_Z15FindPlayerCoorsi");
bool ext_carHasRoof(const void*) asm("_ZNK8CVehicle10CarHasRoofEv");
bool ext_lookingFirstPerson(void*)
    asm("_ZN7CCamera24GetLookingLRBFirstPersonEv");
void* ext_getPad(int32) asm("_ZN4CPad6GetPadEi");
void ext_startShake(void*, int16, uint8, uint32)
    asm("_ZN4CPad10StartShakeEshj");
void* ext_getSimplestTask(const void*)
    asm("_ZNK12CTaskManager21GetSimplestActiveTaskEv");
float ext_distToLine(const CVector*, const CVector*, const CVector*)
    asm("_ZN10CCollision10DistToLineEPK7CVectorS2_S2_");
void ext_rgbaCtor(void*, uint8, uint8, uint8, uint8)
    asm("_ZN5CRGBAC1Ehhhh");
bool ext_processVerticalLine(const CVector&, float, void*, void**,
                             bool, bool, bool, bool, bool, bool,
                             void*)
    asm("_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPoint"
        "RP7CEntitybbbbbbP15CStoredCollPoly");
void ext_renderStateSet(int32, void*)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");
void* ext_im3dTransform(TempVertex*, uint32, void*, uint32)
    asm("_Z15RwIm3DTransformP18RxObjSpace3DVertexjP11RwMatrixTagj");
void ext_im3dRenderIndexedPrimitive(int32, uint16*, int32)
    asm("_Z28RwIm3DRenderIndexedPrimitive15RwPrimitiveTypePti");
void ext_im3dEnd() asm("_Z9RwIm3DEndv");

// FxPrtMult_c (Effects/fxUtils.h, size 0x1C). Local copy;
// ctor is external. RwV3d duplicates the RenderWare type.
struct RwV3d {
    float x, y, z;
};
VALIDATE_SIZE(RwV3d, 0xC);
class FxPrtMult_c {
public:
    FxPrtMult_c(float, float, float, float, float, float, float);

private:
    uint8 m_pad[0x1C];
};
VALIDATE_SIZE(FxPrtMult_c, 0x1C);
void ext_addParticle(void*, RwV3d*, RwV3d*, float, FxPrtMult_c*,
                     float, float, float, uint8)
    asm("_ZN10FxSystem_c11AddParticleEP5RwV3dS1_fP11FxPrtMult_c"
        "fffh");

// ---- helpers --------------------------------------------------------
template <typename T>
static T& fieldAt(void* base, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
template <typename T>
static T fieldAt(const void* base, int32 offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

// CPlaceable position: m_pMat->t (0x30) or m_transform (0x08).
static const CVector& cameraPos() {
    const char* mat = fieldAt<const char*>(TheCamera, 0x18);
    const char* base = mat ? mat + 0x30 : TheCamera + 0x8;
    return *reinterpret_cast<const CVector*>(base);
}
static float rand01() { return std::rand() * 0x1p-31f; }
// Move cur toward target by at most step (original pattern in
// Rain/Sandstorm/InTunnelness smoothing).
static float moveToward(float cur, float target, float step) {
    const float diff = target - cur;
    if (std::fabs(diff) < step)
        return target;
    return cur + (diff > 0.0f ? step : -step);
}
// (old in set ? 1-interp : 0) + (new in set ? interp : 0).
static float blendSet(bool oldSet, bool newSet, float interp,
                      float inv) {
    float v = oldSet ? inv : 0.0f;
    if (newSet)
        v += interp;
    return v;
}
static bool inMask(int32 type, uint32 mask, int32 maxType) {
    return type >= 0 && type <= maxType && ((mask >> type) & 1u);
}
static int32 mod64(int32 v) {
    int32 r = v % 64;
    return r < 0 ? r + 64 : r;
}

// ---- Init / region / list -------------------------------------------
void CWeather::Init() {
    ForcedWeatherType = -1;
    NewWeatherType = 0;
    OldWeatherType = 0;
    WeatherRegion = 0;
    InterpolationValue = 0.0f;
    WeatherTypeInList = 0;
    WhenToPlayLightningSound = 0;
    bScriptsForceRain = false;
    Rain = 0.0f;
    Sandstorm = 0.0f;
    CurrentRainParticleStrength = 0;
    InTunnelness = 0.0f;
    LightningStartX = 0.0f;
    LightningStartY = 0.0f;
    StreamAfterRainTimer = 0;
}

void CWeather::UpdateWeatherRegion(CVector* pos) {
    const CVector& p = pos ? *pos : cameraPos();
    const float x = p.x;
    const float y = p.y;
    int32 region;
    if (x > 1000.0f && y > 910.0f)
        region = 3; // Vegas
    else if (x > -850.0f && x < 1000.0f && y > 1280.0f)
        region = 4; // Desert
    else if (y < 1430.0f && x < -1430.0f && y > -580.0f)
        region = 2; // SF
    else
        region = (x > 250.0f && x < 3000.0f && y > -3000.0f &&
                  y < -850.0f)
                     ? 1 // LA
                     : 0;
    WeatherRegion = static_cast<int16>(region);
}

int8* CWeather::FindWeatherTypesList() {
    switch (WeatherRegion) {
    case 1:
        return WeatherTypesListLA;
    case 2:
        return WeatherTypesListSF;
    case 3:
        return WeatherTypesListVegas;
    case 4:
        return WeatherTypesListDesert;
    default:
        return WeatherTypesListDefault;
    }
}

void CWeather::ForceWeather(int16 type) { ForcedWeatherType = type; }

void CWeather::ForceWeatherNow(int16 type) {
    ForcedWeatherType = type;
    OldWeatherType = type;
    NewWeatherType = type;
}

void CWeather::ReleaseWeather() { ForcedWeatherType = -1; }

void CWeather::AddHeatHaze() {}
void CWeather::AddStreamAfterRain() {}

void CWeather::SetWeatherToAppropriateTypeNow() {
    const CVector coors = ext_findPlayerCoors(-1);
    CVector pos = coors;
    UpdateWeatherRegion(&pos); // inlined in the original
    ForcedWeatherType = -1;
    const int8 type = FindWeatherTypesList()[0];
    OldWeatherType = type;
    NewWeatherType = type;
}

bool CWeather::ForecastWeather(int32 type, int32 count) {
    if (count < 0)
        return false;
    const int8* list = FindWeatherTypesList(); // inlined
    for (int32 i = -1; i < count; i++) {
        if (list[mod64(WeatherTypeInList + i + 1)] == type)
            return true;
    }
    return false;
}

// ---- Update ----------------------------------------------------------
void CWeather::Update() {
    if ((ext_frameCounter & 0xF) == 0)
        UpdateWeatherRegion(nullptr); // inlined in the original

    const float interp = (ext_clockMinutes +
                          ext_clockSeconds / 60.0f) /
                         60.0f;
    if (interp < InterpolationValue) {
        UpdateWeatherRegion(nullptr); // inlined in the original
        OldWeatherType = NewWeatherType;
        if (ForcedWeatherType >= 0) {
            NewWeatherType = ForcedWeatherType;
        } else if (cameraPos().z < 950.0f) {
            WeatherTypeInList = mod64(WeatherTypeInList + 1);
            NewWeatherType =
                FindWeatherTypesList()[WeatherTypeInList];
        }
    }
    InterpolationValue = interp;
    const int32 oldType = OldWeatherType;
    const int32 newType = NewWeatherType;
    const float inv = 1.0f - interp;

    // Lightning (only when both types are rainy 8/16).
    const auto rainy = [](int32 t) { return t == 8 || t == 16; };
    bool lightningDone = false;
    if (rainy(newType) && rainy(oldType) && !ext_camNoRain()) {
        const bool playerNoRain = ext_playerNoRain();
        if (!(UnderWaterness > 0.0f) && !playerNoRain &&
            ext_currArea == 0) {
            lightningDone = true;
            const bool burst = LightningBurst;
            const int32 r = std::rand();
            if (!burst) {
                if ((r & 0xFFF8) <= 0xC7) {
                    LightningBurst = true;
                    LightningFlash = true;
                    LightningStart =
                        static_cast<int32>(ext_frameCounter);
                    LightningFlashLastChange = ext_timeMs;
                } else {
                    LightningFlash = false;
                }
            } else if ((r & 0xF8) > 0x17) {
                if (ext_timeMs - LightningFlashLastChange >=
                    0x33) {
                    const bool flash = (std::rand() & 1) != 0;
                    if (flash != LightningFlash)
                        LightningFlashLastChange = ext_timeMs;
                    LightningFlash = flash;
                }
            } else {
                LightningBurst = false;
                const uint32 elapsed = ext_frameCounter -
                    static_cast<uint32>(LightningStart);
                LightningDuration = static_cast<int32>(
                    elapsed < 20 ? elapsed : 20);
                WhenToPlayLightningSound = ext_timeMs +
                    static_cast<uint32>(20 - LightningDuration) *
                        150;
                LightningFlash = false;
            }
        }
    }
    if (!lightningDone) {
        LightningFlash = false;
        LightningBurst = false;
    }
    if (WhenToPlayLightningSound != 0 &&
        ext_timeMs > WhenToPlayLightningSound) {
        m_WeatherAudioEntity.AddAudioEvent(141);
        void* pad = ext_getPad(0);
        ext_startShake(pad,
                       static_cast<int16>(LightningDuration * 40 +
                                          100),
                       static_cast<uint8>(LightningDuration * 2 +
                                          80),
                       0);
        WhenToPlayLightningSound = 0;
    }

    WetRoads = blendSet(rainy(oldType), rainy(newType), interp, inv);

    // Rain / sandstorm chase their targets at 0.005*timeStep.
    const float factor =
        static_cast<float>((ext_timeMs >> 13) & 3) * 0.1f + 0.7f;
    const float step = ext_timeStep * 0.005f;
    Rain = moveToward(Rain,
                      blendSet(rainy(oldType), rainy(newType),
                               interp, inv) *
                          factor,
                      step);
    Sandstorm = moveToward(
        Sandstorm,
        blendSet(oldType == 19, newType == 19, interp, inv) *
            factor,
        step);

    // Sunny types mask 0x66C6F; cloud is the complement.
    const auto sunny = [](int32 t) {
        return inMask(t, 0x66C6F, 18);
    };
    CloudCoverage = blendSet(!sunny(oldType), !sunny(newType),
                             interp, inv);
    Foggyness = blendSet(oldType == 9 || oldType == 19,
                         newType == 9 || newType == 19, interp, inv);
    Foggyness_SF =
        blendSet(oldType == 9, newType == 9, interp, inv);
    ExtraSunnyness = blendSet(inMask(oldType, 0x22845, 17),
                              inMask(newType, 0x22845, 17), interp,
                              inv);

    Rainbow = 0.0f;
    if (inMask(oldType, 0x9090, 15) &&
        inMask(newType, 0x4442A, 18) && interp < 0.5f &&
        static_cast<uint32>(ext_clockHours - 7) <= 13) {
        Rainbow = 1.0f - std::fabs(interp - 0.25f) * 4.0f;
    }

    const float glareBase =
        blendSet(sunny(oldType), sunny(newType), interp, inv);
    SunGlare = glareBase;
    if (glareBase > 0.0f) {
        float scale = ext_vectorToSun[ext_storedValue].z * 7.0f;
        scale = std::fmin(scale, 1.0f);
        SunGlare = std::fmin(std::fmax(glareBase * scale, 0.0f),
                             1.0f);
        if (!ext_snapShotActive) {
            SunGlare += SunGlare *
                        (static_cast<float>(std::rand() & 0x1F) *
                         -0.007f);
        }
    }

    HeatHaze = blendSet(inMask(oldType, 0x6801, 18),
                        inMask(newType, 0x6801, 18), interp, inv);
    if (HeatHaze > 0.0f) {
        static float fHeatHaze;   // 0xD217B0
        static int32 mLast = -1;  // 0x88EF60 (.data)
        const int32 hours = ext_clockHours;
        const int32 minutes = ext_clockMinutes;
        const bool inHours =
            ext_heatHazeStart <= hours && ext_heatHazeEnd > hours;
        HeatHazeFXControl = 0.0f;
        const auto fadeOut = [&](float speed) {
            if (mLast != minutes)
                fHeatHaze -= speed;
            if (fHeatHaze < 0.0f)
                fHeatHaze = 0.0f;
            HeatHazeFXControl = fHeatHaze;
            mLast = minutes;
            HeatHazeFXControl = HeatHaze * fHeatHaze;
        };
        bool outside = false;
        if (ext_currArea == 0) {
            void* ped = ext_findPlayerPed(-1);
            outside = fieldAt<uint8>(ped, 0x4B) == 0 &&
                      !ext_camNoRain() && !ext_playerNoRain();
        }
        if (!outside) {
            fadeOut(ext_heatHazeInsideFade);
        } else if (inHours) {
            if (mLast != minutes)
                fHeatHaze += ext_heatHazeFade;
            if (fHeatHaze > 1.0f)
                fHeatHaze = 1.0f;
            HeatHazeFXControl = fHeatHaze;
            mLast = minutes;
            HeatHazeFXControl = HeatHaze * fHeatHaze;
        } else if (ext_heatHazeEnd <= hours) {
            fadeOut(ext_heatHazeFade);
        } else {
            // Before the start hour: control was just zeroed,
            // so this forces it to 0 (quirk).
            const float v = HeatHazeFXControl;
            mLast = minutes;
            HeatHazeFXControl = HeatHaze * v;
        }
    }

    // Water fog from the current colours' fog value (+0xA0).
    {
        static float fWaterFogProcessed; // 0xD217B8
        static bool bMaximumWaterFogIntensityReached; // 0xD217B4
        const uint16 fog =
            fieldAt<uint16>(ext_currentColours, 0xA0);
        const float fogF = fog / 100.0f;
        if (fog == 0) {
            fWaterFogProcessed = 0.0f;
        } else if (fog >= 95) {
            bMaximumWaterFogIntensityReached = true;
            if (fogF < fWaterFogProcessed)
                fWaterFogProcessed = fogF;
        } else if (bMaximumWaterFogIntensityReached) {
            if (fogF < fWaterFogProcessed)
                fWaterFogProcessed = fogF;
        } else if (fogF > fWaterFogProcessed) {
            fWaterFogProcessed = fogF;
        }
        if (fWaterFogProcessed <= 0.0f)
            bMaximumWaterFogIntensityReached = false;
        WaterFogFXControl = std::fmin(
            std::fmax(fWaterFogProcessed * 1.4f, 0.0f), 1.0f);
    }

    // Wind: interpolate Windyness, then direction variation.
    {
        const float oldWind = Windyness[oldType];
        Wind = Windyness[newType] * interp +
               (oldWind - interp * oldWind);
        WindClipped = std::fmin(Wind, 1.0f);
        static const float WindVariation[16] = {
            0.5f, -0.3f, 0.8f, 0.0f, -0.4f, -0.8f, 0.3f, -0.1f,
            -0.9f, -0.5f, 0.7f, 0.7f, 0.3f, 0.7f, 0.0f, -0.5f};
        static const float DyingDown[16] = {
            1.0f, 0.5f, 1.0f, 0.2f, 0.4f, 1.0f, 1.0f, 1.0f,
            1.0f, 0.8f, 0.0f, 1.0f, 1.0f, 0.7f, 1.0f, 1.0f};
        const uint32 timeMs = ext_timeMs;
        const float pi = 3.1415927410125732f;
        const auto variation = [&](uint32 base, float t) {
            // Interpolated triple at base, base+3, base+6
            // (offsets +0/+1, +3/+4, +6/+7 in the original).
            const float u = 1.0f - t;
            CVector v;
            v.x = WindVariation[base & 15] * u +
                  WindVariation[(base + 1) & 15] * t;
            v.y = WindVariation[(base + 3) & 15] * u +
                  WindVariation[(base + 4) & 15] * t;
            v.z = WindVariation[(base + 6) & 15] * u +
                  WindVariation[(base + 7) & 15] * t;
            return v;
        };
        float t = 0.5f - std::cos(static_cast<float>(
                                  timeMs & 0x3FF) *
                              0.0009765625f * pi) *
                             0.5f;
        const CVector var = variation(timeMs >> 10, t);
        const float base = WindClipped * ext_timeStep;
        WindDir.x = base + WindClipped * 0.4f * var.x;
        WindDir.y = base + WindClipped * 0.4f * var.y;
        WindDir.z = WindClipped * 0.2f * var.z;
        const float extra = (WindClipped - 0.5f) * 0.4f;
        if (extra > 0.0f) {
            const float frac =
                static_cast<float>(timeMs & 0xFF) * 0.00390625f;
            const CVector var2 = variation(timeMs >> 8, frac);
            WindDir.x += extra * var2.x;
            WindDir.y += extra * var2.y;
            WindDir.z += extra * var2.z;
        }
        t = 0.5f - std::cos(static_cast<float>(timeMs & 0x7FF) *
                            0.00048828125f * pi) *
                       0.5f;
        const uint32 dyingIdx = (timeMs >> 11) & 15;
        const float dying = DyingDown[dyingIdx] -
                            t * DyingDown[dyingIdx] +
                            DyingDown[(dyingIdx + 1) & 15] * t;
        Wavyness = std::fmin(WindClipped + 0.3f, 1.0f);
        Rain = std::fmin(Rain, 1.0f - UnderWaterness);
        WindDir.x *= dying;
        WindDir.y *= dying;
        WindDir.z *= dying;
    }

    // Headlight / traffic-light brightness.
    {
        const int32 hours = ext_clockHours;
        float brightness;
        if (hours == 20)
            brightness = ext_clockMinutes / 60.0f;
        else if (hours > 20 || hours < 6)
            brightness = 1.0f;
        else if (hours == 6)
            brightness = 1.0f - ext_clockMinutes / 60.0f;
        else
            brightness = 0.0f;
        HeadLightsSpectrum =
            std::fmin(std::fmax(HeatHaze, Rain), 1.0f);
        TrafficLightsBrightness = std::fmax(
            std::fmax(std::fmax(brightness, WetRoads), HeatHaze),
            Rain);
    }

    AddRain();

    // Discarded FindPlayerPed call (quirk, see Weather.h).
    {
        void* ped = ext_findPlayerPed(-1);
        void* taskMgr = fieldAt<void*>(ped, 0x538);
        void* task = ext_getSimplestTask(
            static_cast<char*>(taskMgr) + 8);
        bool taskOk = true;
        if (task) {
            ped = ext_findPlayerPed(-1);
            taskMgr = fieldAt<void*>(ped, 0x538);
            task = ext_getSimplestTask(
                static_cast<char*>(taskMgr) + 8);
            using TaskTypeFn = int32 (*)(void*);
            const TaskTypeFn fn =
                fieldAt<TaskTypeFn>(fieldAt<void*>(task, 0), 0x28);
            taskOk = fn(task) != 254;
        }
        if ((inMask(newType, 0x22845, 18) ||
             inMask(newType, 0x4442A, 18)) &&
            ext_currArea == 0 && !ext_cutsceneRunning &&
            taskOk && (ext_frameCounter & 7) == 0) {
            ext_findPlayerPed(-1);
        }
    }

    UpdateInTunnelness();
    m_WeatherAudioEntity.Service();
}

// ---- AddRain / AddSandStormParticles ---------------------------------
// Shared splash/sandstorm particle spawn (inlined twice in the
// original with different mult/velocity scale).
static void addSplashParticle(const FxPrtMult_c& mult,
                              float velScale) {
    const CVector& cam = cameraPos();
    CVector pos;
    pos.x = cam.x + fieldAt<float>(TheCamera, 0x980) * 10.0f +
            rand01() * 40.0f - 20.0f;
    pos.y = cam.y + fieldAt<float>(TheCamera, 0x984) * 10.0f +
            rand01() * 40.0f - 20.0f;
    pos.z = cam.z + rand01() * 7.0f - 2.0f;
    RwV3d vel{CWeather::WindDir.x * velScale,
              CWeather::WindDir.y * velScale,
              CWeather::WindDir.z * velScale};
    RwV3d p{pos.x, pos.y, pos.z};
    ext_addParticle(fieldAt<void*>(g_fx, 0x38), &p, &vel, 0.0f,
                    const_cast<FxPrtMult_c*>(&mult), -1.0f, 1.2f,
                    0.6f, 0);
}

void CWeather::AddSandStormParticles() {
    const FxPrtMult_c mult(0.67f, 0.65f, 0.55f, 0.25f, 1.0f, 0.0f,
                           0.2f);
    if (fieldAt<int32>(ext_mobileSettings, 0x10) == 0 &&
        !(std::rand() & 1))
        return;
    if (std::rand() % 3 != 0)
        return;
    addSplashParticle(mult, 25.0f);
}

void CWeather::AddRain() {
    if (ext_camNoRain() || ext_playerNoRain() ||
        UnderWaterness > 0.0f || ext_currArea != 0)
        return;
    if (ext_findPlayerPed(-1) &&
        fieldAt<uint8>(ext_findPlayerPed(-1), 0x4B) != 0)
        return;
    if (cameraPos().z > 900.0f)
        return;
    if (ext_lookingFirstPerson(TheCamera)) {
        void* vehicle = ext_findPlayerVehicle(-1, false);
        if (vehicle && ext_carHasRoof(vehicle))
            return;
    }

    if (Rain > 0.0f) {
        StreamAfterRainTimer = 800;
        pPrevRain = true;
    } else if (pPrevRain) {
        if (--StreamAfterRainTimer < 0) {
            StreamAfterRainTimer = 800;
            pPrevRain = false;
        }
    }

    if (Wind > 1.01f && !ext_camNoRain()) {
        const bool playerNoRain = ext_playerNoRain();
        if (!(UnderWaterness > 0.0f) && !playerNoRain)
            AddSandStormParticles();
    }

    static float rainAlpha; // 0xD217C0
    if (Rain <= 0.1f && rainAlpha == 0.0f)
        return;
    alignas(4) char colour[4];
    ext_rgbaCtor(colour, 0, 0, 0, 0); // dead in the original

    const int32 count = static_cast<int32>(Rain * 5.0f);
    if (count >= 1) {
        const float range =
            std::fmax(Rain * 10.0f, 40.0f) * 0.5f;
        const int32 inner = static_cast<int32>(Rain * 2.0f);
        for (int32 i = 0; i < count; i++) {
            FxPrtMult_c mult(1.0f, 1.0f, 1.0f, 0.25f, 0.02f, 0.0f,
                             0.03f);
            RwV3d vel{0.0f, 0.0f, 0.0f};
            const float dist = rand01() * range;
            float angle;
            const int32 r = std::rand();
            if (r & 1) {
                angle = static_cast<float>(std::rand() & 0xFF) *
                        0.024531250819563866f;
            } else {
                angle = fieldAt<float>(TheCamera, 0x154) +
                        static_cast<float>(
                            static_cast<int32>(
                                (static_cast<uint32>(r) >> 16) &
                                0xFF) -
                            128) *
                            0.00625f;
            }
            const CVector& cam = cameraPos();
            CVector pos{cam.x + dist * std::sin(angle),
                        cam.y + dist * std::cos(angle), 0.0f};
            const CVector start{pos.x, pos.y, 40.0f};
            alignas(16) char colPoint[0x2C];
            void* entity = nullptr;
            if (ext_processVerticalLine(start, -40.0f, colPoint,
                                        &entity, true, false,
                                        false, false, true, false,
                                        nullptr) &&
                inner >= -14) {
                pos.z = fieldAt<float>(colPoint, 0x8) + 0.1f;
                for (int32 j = -1; j < inner + 14; j++) {
                    RwV3d p{pos.x + rand01() * 30.0f - 15.0f,
                            pos.y + rand01() * 30.0f - 15.0f,
                            pos.z};
                    std::rand(); // discarded in the original
                    ext_addParticle(fieldAt<void*>(g_fx, 0x60), &p,
                                    &vel, 0.0f, &mult, -1.0f,
                                    1.2f, 0.6f, 0);
                }
            }
        }
    }

    const float target = Rain * 0.2f;
    if (rainAlpha < target)
        rainAlpha += 0.0025f;
    if (rainAlpha > target)
        rainAlpha -= 0.0025f;
    rainAlpha = std::fmin(std::fmax(rainAlpha, 0.0f), 1.0f);
    const FxPrtMult_c mult(0.9f, 0.9f, 1.0f, rainAlpha, 1.0f,
                           0.0f, 0.2f);
    if (std::rand() % 3 != 0)
        return;
    addSplashParticle(mult, 15.0f);
}

// ---- UpdateInTunnelness ----------------------------------------------
void CWeather::UpdateInTunnelness() {
    float target = 0.0f;
    if (ext_currentFlagsCamera[1] & 0x20) {
        const CVector& cam = cameraPos();
        const CVector start{cam.x, cam.y, 0.0f};
        CVector dir;
        const char* mat = fieldAt<const char*>(TheCamera, 0x18);
        if (mat) {
            dir = {fieldAt<float>(mat, 0x10),
                   fieldAt<float>(mat, 0x14), 0.0f};
        } else {
            const float heading = fieldAt<float>(TheCamera, 0x14);
            dir = {-std::sin(heading), std::cos(heading), 0.0f};
        }
        dir.Normalise();
        const CVector end{start.x + dir.x * 100.0f,
                          start.y + dir.y * 100.0f, 0.0f};
        static const CVector TunnelEnd1{85.0f, -1020.0f, 0.0f};
        static const CVector TunnelEnd2{1683.0f, -1956.0f, 0.0f};
        float d = std::fmin(
            ext_distToLine(&start, &end, &TunnelEnd1), 100.0f);
        d = std::fmin(d, ext_distToLine(&start, &end, &TunnelEnd2));
        target = std::fmin(d / 100.0f, 1.0f);
    }
    InTunnelness = moveToward(InTunnelness, target,
                              ext_timeStep * 0.01f);
}

// ---- RenderRainStreaks -----------------------------------------------
void CWeather::RenderRainStreaks() {
    if (ext_codePause)
        return;
    const int32 target = static_cast<int32>(
        (64.0f - static_cast<float>(ext_fogReduction)) *
        0.015625f *
        static_cast<float>(static_cast<int32>(Rain * 110.0f)));
    int32 strength = CurrentRainParticleStrength;
    if (strength < target)
        strength++;
    if (strength > target)
        strength--;
    if (strength < 0)
        strength = 0;
    CurrentRainParticleStrength = strength;
    if (strength < 1)
        return;
    if (ext_camNoRain() || ext_playerNoRain() ||
        UnderWaterness > 0.0f || ext_currArea != 0 ||
        cameraPos().z > 900.0f)
        return;

    TempBufferIndicesStored = 0;
    TempBufferVerticesStored = 0;
    static int32 xCoor[128];
    static int32 yCoor[128];
    static int32 zCoor[128];
    static uint8 rainAlpha[128];
    static bool initialised; // xCoor.init in the original
    if (!initialised) {
        initialised = true;
        std::memset(yCoor, 0, sizeof(yCoor));
        std::memset(xCoor, 0, sizeof(xCoor));
        std::memset(zCoor, 0, sizeof(zCoor));
        std::memset(rainAlpha,
                    static_cast<int32>(strength * 0.6f),
                    sizeof(rainAlpha));
    }

    for (int32 i = 0; i <= 127;
         i += fieldAt<int32>(ext_mobileSettings, 0x10) == 0 ? 2
                                                             : 1) {
        const CVector& cam = cameraPos();
        bool respawn = true;
        if (zCoor[i] >= 1 && rainAlpha[i] != 0) {
            const float dx = xCoor[i] - cam.x;
            const float dy = yCoor[i] - cam.y;
            const float dz = zCoor[i] - cam.z;
            respawn =
                std::sqrt(dx * dx + dy * dy + dz * dz) > 8.0f;
        }
        if (respawn) {
            xCoor[i] = static_cast<int32>(
                cam.x + fieldAt<float>(TheCamera, 0x980) * 6.0f +
                rand01() * 5.0f - 2.5f);
            yCoor[i] = static_cast<int32>(
                cam.y + fieldAt<float>(TheCamera, 0x984) * 6.0f +
                rand01() * 5.0f - 2.5f);
            zCoor[i] = static_cast<int32>(
                cam.z + fieldAt<float>(TheCamera, 0x988) * 6.0f +
                rand01() * 5.0f - 2.5f);
            rainAlpha[i] = static_cast<uint8>(
                static_cast<int32>(strength * 0.6f));
        }

        const float factor = (i & 1) ? Wind * 0.1f
                                     : Wind * (Rain * 0.1f);
        const float baseX = xCoor[i] - factor * WindDir.x;
        const float baseY = yCoor[i] - factor * WindDir.y;
        const float baseZ = zCoor[i] - factor * WindDir.z;
        const float jitterZ = 0.1f + rand01() * 0.4f;
        TempBufferRenderIndexList[TempBufferIndicesStored] =
            static_cast<uint16>(TempBufferVerticesStored);
        TempBufferRenderIndexList[TempBufferIndicesStored + 1] =
            static_cast<uint16>(TempBufferVerticesStored + 1);
        const float jitterX = -0.2f + rand01() * 0.4f;
        const float jitterY = -0.2f + rand01() * 0.4f;
        const float jitterTopZ = -0.1f + rand01() * 0.2f;

        TempVertex& v0 = TempVertexBuffer[TempBufferVerticesStored];
        TempVertex& v1 =
            TempVertexBuffer[TempBufferVerticesStored + 1];
        v0.x = xCoor[i] + jitterX;
        v0.y = yCoor[i] + jitterY;
        v0.z = zCoor[i] + jitterTopZ;
        v0.colour = 0xE6D2D2u |
                    (static_cast<uint32>(rainAlpha[i]) << 24);
        v1.x = baseX + jitterX;
        v1.y = baseY + jitterY;
        v1.z = baseZ + jitterZ;
        v1.colour = 0xE6D2D2u |
                    ((static_cast<uint32>(rainAlpha[i]) << 23) &
                     0x7F000000u);
        TempBufferVerticesStored += 2;
        TempBufferIndicesStored += 2;

        zCoor[i] = static_cast<int32>(
            zCoor[i] - (0.01f + rand01() * 0.09f));
        const int32 fade = static_cast<int32>(
                               static_cast<float>(
                                   std::rand() & 0xFFFF) *
                               0x1p-16f * 3.0f) +
                           2;
        rainAlpha[i] = static_cast<uint8>(
            fade < rainAlpha[i] ? rainAlpha[i] - fade : 0);
    }

    if (TempBufferIndicesStored != 0) {
        const auto state = [](int32 s, uintptr_t v) {
            ext_renderStateSet(s, reinterpret_cast<void*>(v));
        };
        state(8, 0);
        state(6, 1);
        state(14, 0);
        state(16, 1);
        state(10, 5);
        state(11, 6);
        state(12, 1);
        state(1, 0);
        if (ext_im3dTransform(TempVertexBuffer,
                              static_cast<uint32>(
                                  TempBufferVerticesStored),
                              nullptr, 8)) {
            ext_im3dRenderIndexedPrimitive(
                1, TempBufferRenderIndexList,
                TempBufferIndicesStored);
            ext_im3dEnd();
        }
        state(8, 1);
        state(6, 1);
        state(10, 5);
        state(11, 6);
        state(14, 0);
        state(12, 0);
    }
    TempBufferIndicesStored = 0;
    TempBufferVerticesStored = 0;
}
