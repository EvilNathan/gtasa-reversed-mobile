// CClouds — reimplemented from the arm64 disassembly of the
// locked target (0x6C2710..0x6C5998). Reversed, NOT verified.
// All offsets/constants TERAMATI unless marked otherwise.

#include "Clouds.h"

#include <cmath>
#include <cstdlib>
#include <cstring>

// ---- statics (addresses in Clouds.h) -------------------------------
float CClouds::CloudRotation;
uint32 CClouds::IndividualRotation;
CRGBA CClouds::ms_colourTop;
CRGBA CClouds::ms_colourBottom;
float CClouds::ms_horizonZ;
float CClouds::ms_cameraRoll;
float CClouds::ms_HorizonTilt;
float CClouds::m_fFrothIntensity;
CVector CClouds::m_FrothCoors;
float CClouds::m_fVolumetricCloudDensity = 1.0f;
int32 CClouds::m_VolumetricCloudsUsedNum;
bool CClouds::m_bVolumetricCloudHeightSwitch = true;
float CClouds::m_fVolumetricCloudMaxDistance;
float CClouds::m_fVolumetricCloudWindMoveFactor = 0.1f;
CClouds::volumeClouds CClouds::ms_vc;
CClouds::movingFog CClouds::ms_mf;

// File-scope statics in the original TU.
static float WindShift; // 0xCC69D8, RenderBottomFromHeight
static float gfVolumetricCloudFader; // 0xCC69F0
static float fgMovingFogAlphaFader = 1.0f; // 0x88DFEC

// ---- externals (asm-label = original mangled name) -----------------
extern RwTexture* gpCloudTex[2] asm("gpCloudTex");
extern RwTexture* gpMoonMask asm("gpMoonMask");
extern RwTexture* gpCoronaTexture[] asm("gpCoronaTexture");
extern char TheCamera[] asm("TheCamera");
extern char Scene[] asm("Scene");
extern char g_fx[] asm("g_fx");

extern float ext_wind asm("_ZN8CWeather4WindE");
extern float ext_windDir[2] asm("_ZN8CWeather7WindDirE");
extern float ext_foggyness asm("_ZN8CWeather9FoggynessE");
extern float ext_foggynessSF asm("_ZN8CWeather12Foggyness_SFE");
extern float ext_cloudCoverage asm("_ZN8CWeather13CloudCoverageE");
extern float ext_extraSunnyness asm("_ZN8CWeather14ExtraSunnynessE");
extern float ext_rainbow asm("_ZN8CWeather7RainbowE");
extern float ext_underWaterness asm("_ZN8CWeather14UnderWaternessE");
extern uint16 ext_oldWeatherType asm("_ZN8CWeather14OldWeatherTypeE");
extern uint16 ext_newWeatherType asm("_ZN8CWeather14NewWeatherTypeE");
extern char ext_colours[] asm("_ZN10CTimeCycle16m_CurrentColoursE");
extern uint8 ext_belowHorizonGrey[3]
    asm("_ZN10CTimeCycle18m_BelowHorizonGreyE");
extern uint8 ext_clockDays asm("_ZN6CClock17ms_nGameClockDaysE");
extern uint8 ext_clockHours asm("_ZN6CClock18ms_nGameClockHoursE");
extern uint8 ext_clockMinutes asm("_ZN6CClock20ms_nGameClockMinutesE");
extern uint16 ext_clockSeconds asm("_ZN6CClock20ms_nGameClockSecondsE");
extern float ext_timeStep asm("_ZN6CTimer12ms_fTimeStepE");
extern uint32 ext_timeMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern int32 ext_currArea asm("_ZN5CGame8currAreaE");
extern uint8 ext_moonSize asm("_ZN8CCoronas8MoonSizeE");
extern uint8 ext_sunBlockedByClouds
    asm("_ZN8CCoronas18SunBlockedByCloudsE");
extern float ext_farClipZ asm("_ZN5CDraw12ms_fFarClipZE");
extern float ext_waterFXStart
    asm("_ZN12CPostEffects29m_fWaterFXStartUnderWaternessE");
extern char ext_mobileSettings[] asm("_ZN14MobileSettings8settingsE");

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

void ext_pushTxd() asm("_ZN9CTxdStore14PushCurrentTxdEv");
void ext_popTxd() asm("_ZN9CTxdStore13PopCurrentTxdEv");
int32 ext_findTxdSlot(const char*) asm("_ZN9CTxdStore11FindTxdSlotEPKc");
void ext_setCurrentTxd(int32, const char*)
    asm("_ZN9CTxdStore13SetCurrentTxdEiPKc");
RwTexture* ext_textureRead(const char*, const char*)
    asm("_Z13RwTextureReadPKcS0_");
void ext_textureDestroy(RwTexture*) asm("_Z16RwTextureDestroyP9RwTexture");
void ext_renderStateSet(int32, void*)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");
void* ext_im3dTransform(TempVertex*, uint32, void*, uint32)
    asm("_Z15RwIm3DTransformP18RxObjSpace3DVertexjP11RwMatrixTagj");
void ext_im3dRenderIndexedPrimitive(int32, uint16*, int32)
    asm("_Z28RwIm3DRenderIndexedPrimitive15RwPrimitiveTypePti");
void ext_im3dRenderPrimitive(int32)
    asm("_Z21RwIm3DRenderPrimitive15RwPrimitiveType");
void ext_im3dEnd() asm("_Z9RwIm3DEndv");
bool ext_canSeeOutside() asm("_ZN5CGame25CanSeeOutSideFromCurrAreaEv");
void* ext_findPlayerPed(int32) asm("_Z13FindPlayerPedi");
void* ext_findPlayerVehicle(int32, bool) asm("_Z17FindPlayerVehicleib");
CVector ext_findPlayerCoors(int32) asm("_Z15FindPlayerCoorsi");
void ext_renderOutGeometryBuffer()
    asm("_ZN13CBrightLights23RenderOutGeometryBufferEv");
void* ext_getTaskSwim(const void*)
    asm("_ZNK16CPedIntelligence11GetTaskSwimEv");
void* ext_getTaskJetPack(const void*)
    asm("_ZNK16CPedIntelligence14GetTaskJetPackEv");
int32 ext_getFxQuality(void*) asm("_ZN4Fx_c12GetFxQualityEv");
bool ext_camNoRain() asm("_ZN10CCullZones9CamNoRainEv");
bool ext_playerNoRain() asm("_ZN10CCullZones12PlayerNoRainEv");
void ext_immediateStore()
    asm("_ZN12CPostEffects30ImmediateModeRenderStatesStoreEv");
void ext_immediateSet()
    asm("_ZN12CPostEffects28ImmediateModeRenderStatesSetEv");
void ext_immediateReStore()
    asm("_ZN12CPostEffects32ImmediateModeRenderStatesReStoreEv");

// CSprite (Renderer/Sprite.h, reversed there; asm-label here, see
// the CRGBA conflict note in Clouds.h). RwV3d duplicates Sprite.h.
struct RwV3d {
    float x, y, z;
};
VALIDATE_SIZE(RwV3d, 0xC);
bool ext_calcScreenCoors(const RwV3d&, RwV3d*, float*, float*, bool,
                         bool)
    asm("_ZN7CSprite15CalcScreenCoorsERK5RwV3dPS0_PfS4_bb");
void ext_initSpriteBuffer() asm("_ZN7CSprite16InitSpriteBufferEv");
void ext_flushSpriteBuffer() asm("_ZN7CSprite17FlushSpriteBufferEv");
void ext_renderOneXLUSprite(float, float, float, float, float, uint8,
                            uint8, uint8, int16, float, uint8, uint8,
                            uint8, float, float)
    asm("_ZN7CSprite18RenderOneXLUSpriteEfffffhhhsfhhhff");
void ext_renderBufferedOneXLUSprite(float, float, float, float, float,
                                    uint8, uint8, uint8, int16, float,
                                    uint8)
    asm("_ZN7CSprite26RenderBufferedOneXLUSpriteEfffffhhhsfh");
void ext_renderBufferedRotateDimension(float, float, float, float,
                                       float, uint8, uint8, uint8,
                                       int16, float, float, uint8)
    asm("_ZN7CSprite43RenderBufferedOneXLUSprite_Rotate_DimensionE"
        "fffffhhhsffh");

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
static CVector placeablePos(const void* placeable) {
    const char* mat = fieldAt<const char*>(placeable, 0x18);
    const char* base =
        mat ? mat + 0x30 : static_cast<const char*>(placeable) + 0x8;
    return {fieldAt<float>(base, 0), fieldAt<float>(base, 4),
            fieldAt<float>(base, 8)};
}
static CVector cameraPos() { return placeablePos(TheCamera); }
static const char* cameraMatrix() {
    return fieldAt<const char*>(TheCamera, 0x18);
}
// RwTexture's first field is its raster (INFERENSI from every
// RwRenderStateSet(1, *texture) call site).
static void* textureRaster(RwTexture* texture) {
    return fieldAt<void*>(texture, 0);
}
static void renderState(int32 state, uintptr_t value) {
    ext_renderStateSet(state, reinterpret_cast<void*>(value));
}
static uint16 colour16(int32 byteOffset) {
    return fieldAt<uint16>(ext_colours, byteOffset);
}
static float rand01() { return std::rand() * 0x1p-31f; }
static float rand16() { return (std::rand() & 0xFFFF) * 0x1p-16f; }

// ---- Init / Shutdown / Update ---------------------------------------
void CClouds::Init() {
    ext_pushTxd();
    ext_setCurrentTxd(ext_findTxdSlot("particle"), nullptr);
    gpCloudTex[0] = ext_textureRead("cloud1", nullptr);
    gpCloudTex[1] = ext_textureRead("cloudmasked", nullptr);
    gpMoonMask = ext_textureRead("lunar", "lunarm");
    ms_vc.pTexture[0] = ext_textureRead("cloudhigh", "cloudhighm");
    ext_popTxd();
    CloudRotation = 0.0f;
    VolumetricCloudsInit();
    MovingFogInit(); // inlined in the original Init
}

void CClouds::VolumetricCloudsInit() {
    // quadNormal / model arrays, values TERAMATI store by store.
    ms_vc.quadNormal[0] = {0.0f, 1.0f, 0.0f};
    ms_vc.quadNormal[1] = {0.0f, 0.0f, 1.0f};
    ms_vc.quadNormal[2] = {1.0f, 0.0f, 0.0f};
    static const float modelX[18] = {
        0.5f, -0.5f, 0.5f, -0.5f, 0.5f, -0.5f, -0.5f, 0.5f, -0.5f,
        0.5f, 0.5f,  -0.5f, 0.0f, 0.0f, 0.0f, 0.0f,  0.0f, 0.0f};
    static const float modelY[18] = {
        0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.5f, 0.5f, -0.5f,
        0.5f, -0.5f, -0.5f, -0.5f, 0.5f, -0.5f, 0.5f, 0.5f, -0.5f};
    static const float modelZ[18] = {
        0.5f, 0.5f, 0.5f, -0.5f, -0.5f, -0.5f, 0.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 0.0f, 0.5f, 0.5f, -0.5f, 0.5f, -0.5f, -0.5f};
    static const float modelU[18] = {0, 1, 0, 1, 1, 0, 0, 1, 0,
                                     1, 1, 0, 0, 1, 0, 1, 1, 0};
    static const float modelV[18] = {0, 0, 1, 0, 1, 1, 0, 0, 1,
                                     0, 1, 1, 0, 0, 1, 0, 1, 1};
    std::memcpy(ms_vc.modelX, modelX, sizeof(modelX));
    std::memcpy(ms_vc.modelY, modelY, sizeof(modelY));
    std::memcpy(ms_vc.modelZ, modelZ, sizeof(modelZ));
    std::memcpy(ms_vc.modelU, modelU, sizeof(modelU));
    std::memcpy(ms_vc.modelV, modelV, sizeof(modelV));
    std::memset(ms_vc.bUsed, 0, 0x168); // bUsed + bJustCreated
}

void CClouds::MovingFogInit() {
    ms_mf.quadVT[0] = 0;
    ms_mf.quadVT[1] = 1;
    ms_mf.quadVT[2] = 2;
    ms_mf.quadVT[3] = 0;
    ms_mf.quadVT[4] = 2;
    ms_mf.quadVT[5] = 3;
    std::memset(ms_mf.bUsed, 0, sizeof(ms_mf.bUsed));
    ms_mf.windVector = {0.06f, 0.06f, 0.0f};
}

void CClouds::Shutdown() {
    ext_textureDestroy(gpCloudTex[0]);
    RwTexture* second = gpCloudTex[1];
    gpCloudTex[0] = nullptr;
    ext_textureDestroy(second);
    gpCloudTex[1] = nullptr;
    ext_textureDestroy(ms_vc.pTexture[0]);
    ms_vc.pTexture[0] = nullptr;
    // gpMoonMask is never destroyed (quirk).
}

void CClouds::Update() {
    const float orientation = fieldAt<float>(TheCamera, 0x154);
    CloudRotation += std::sin(orientation - 0.85f) * 0.001f * ext_wind;
    IndividualRotation = static_cast<uint32>(
        static_cast<float>(IndividualRotation) +
        (ext_wind * ext_timeStep * 0.5f + 0.3f) * 60.0f);
}

// ---- Render (moon / stars / low clouds / rainbow / shooting) -------
static const float StarCoorsX[9] = {0.0f, 0.05f, 0.13f, 0.4f, 0.7f,
                                    0.6f, 0.27f, 0.55f, 0.75f};
static const float StarCoorsY[9] = {0.0f, 0.45f, 0.9f, 1.0f, 0.85f,
                                    0.52f, 0.48f, 0.35f, 0.2f};
static const float StarSizes[9] = {1.0f, 1.4f, 0.9f, 1.0f, 0.6f,
                                   1.5f, 1.3f, 1.0f, 0.8f};
static const float LowCloudsX[12] = {1.0f, 0.7f, 0.0f, -0.7f, -1.0f,
                                     -0.7f, 0.0f, 0.7f, 0.8f, -0.8f,
                                     0.4f, -0.4f};
static const float LowCloudsY[12] = {0.0f, -0.7f, -1.0f, -0.7f, 0.0f,
                                     0.7f, 1.0f, 0.7f, 0.4f, 0.4f,
                                     -0.8f, -0.8f};
static const float LowCloudsZ[12] = {0.0f, 1.0f, 0.5f, 0.0f, 1.0f,
                                     0.3f, 0.9f, 0.4f, 1.3f, 1.4f,
                                     1.2f, 1.7f};
static const uint8 BowRed[6] = {30, 30, 30, 10, 0, 15};
static const uint8 BowGreen[6] = {0, 15, 30, 30, 0, 0};
static const uint8 BowBlue[6] = {0, 0, 0, 10, 30, 30};

void CClouds::Render() {
    if (!ext_canSeeOutside())
        return;
    ext_sunBlockedByClouds = 0;
    renderState(8, 0);
    renderState(6, 0);
    renderState(12, 1);
    renderState(10, 2);
    renderState(11, 2);
    ext_initSpriteBuffer();

    // Moon: visible around midnight, |minutes - 220| <= 219.
    const float moonTime = ext_clockHours * 60 + ext_clockMinutes +
                           ext_clockSeconds / 60.0f - 220.0f;
    const int32 moonAbs = static_cast<int32>(std::fabs(moonTime));
    if (moonAbs <= 219) {
        const float coverage =
            std::fmax(ext_cloudCoverage, ext_foggyness);
        const int32 intensity = static_cast<int32>(
            (220 - moonAbs) - coverage * (220 - moonAbs));
        if (intensity >= 1) {
            const CVector cam = cameraPos();
            RwV3d pos{cam.x, cam.y - 100.0f, cam.z + 15.0f};
            RwV3d screen;
            float w, h;
            if (ext_calcScreenCoors(pos, &screen, &w, &h, false,
                                         true)) {
                const float phase = ext_clockDays / 31.0f;
                const float size = ext_moonSize * 2.0f + 4.0f;
                renderState(1, 0);
                renderState(10, 5);
                renderState(11, 2);
                ext_renderOneXLUSprite(
                    screen.x, screen.y, ext_farClipZ, w * size,
                    h * size, 0, 0, 0, 255, 1.0f / ext_farClipZ, 255,
                    0, 0, 0.0f, 0.0f);
                ext_renderStateSet(1, textureRaster(gpMoonMask));
                renderState(10, 5);
                renderState(11, 2);
                ext_renderOneXLUSprite(
                    screen.x + (phase - 0.5f) * (2.0f * (w * size * 2.7f)),
                    screen.y + h * size * 0.7f, ext_farClipZ,
                    w * (size * 1.7f), h * (size * 1.7f), 0, 0, 0, 0,
                    1.0f / ext_farClipZ, 255, 0, 0, 0.0f, 0.0f);
                renderState(10, 7);
                renderState(11, 2);
                renderState(8, 0);
                ext_renderStateSet(1,
                                   textureRaster(gpCoronaTexture[2]));
                ext_renderOneXLUSprite(
                    screen.x, screen.y, ext_farClipZ, w * size,
                    h * size, static_cast<uint8>(intensity),
                    static_cast<uint8>(intensity), 255,
                    static_cast<int16>(intensity * 0.85f),
                    1.0f / ext_farClipZ, 255, 0, 0, 0.0f, 0.0f);
                renderState(10, 2);
                renderState(11, 2);
            }
            // Failed CalcScreenCoors: blend states left as-is.
        }
    }

    // Stars: full at night, fading in/out at 22:xx / 05:xx.
    const uint32 hours = ext_clockHours;
    int32 starBase = -1;
    if (hours - 6u >= 16u) {
        if (hours - 5u <= 17u) {
            if (hours == 22)
                starBase = ext_clockMinutes * 255 / 60;
            else
                starBase = (60 - ext_clockMinutes) * 255 / 60;
            if (starBase == 0)
                starBase = -1;
        } else {
            starBase = 255;
        }
    }
    if (starBase >= 0) {
        const float coverage =
            std::fmax(ext_cloudCoverage, ext_foggyness);
        const int32 starIntensity = static_cast<int32>(
            starBase - coverage * starBase);
        ext_renderStateSet(1, textureRaster(gpCoronaTexture[0]));
        for (int32 i = 0; i < 11; i++) {
            const CVector cam = cameraPos();
            const int32 idx = i % 9;
            RwV3d pos{cam.x + (i < 9 ? 100.0f : -100.0f),
                      cam.y + StarCoorsX[idx] * -90.0f,
                      cam.z + 10.0f + StarCoorsY[idx] * 80.0f};
            RwV3d screen;
            float w, h;
            if (!ext_calcScreenCoors(pos, &screen, &w, &h, false,
                                          true))
                continue;
            const int32 bright = static_cast<int32>(
                starIntensity +
                (std::rand() & 0x1F) * -0.015f * starIntensity);
            const float size = StarSizes[idx] * 0.8f;
            ext_renderBufferedOneXLUSprite(
                screen.x, screen.y, screen.z, size * w, size * h,
                static_cast<uint8>(bright),
                static_cast<uint8>(bright), 255, 255,
                1.0f / screen.z, 0);
        }
        const CVector cam = cameraPos();
        RwV3d pos{cam.x + 100.0f, cam.y - 90.0f, cam.z + 10.0f};
        const int32 random = std::rand();
        RwV3d screen;
        float w, h;
        if (ext_calcScreenCoors(pos, &screen, &w, &h, false,
                                     true)) {
            const int32 bright = static_cast<int32>(
                ((random & 0x7F) * 0.0015625f + 0.5f) * starIntensity);
            ext_renderOneXLUSprite(
                screen.x, screen.y, screen.z, w * 5.0f, h * 5.0f,
                static_cast<uint8>(bright),
                static_cast<uint8>(bright), 255, 255,
                1.0f / screen.z, 0, 0, 0, 0.0f, 0.0f);
        }
        ext_flushSpriteBuffer();
    }

    // Low clouds.
    {
        const float factor =
            1.0f - std::fmax(ext_extraSunnyness,
                             std::fmax(ext_foggyness,
                                       ext_cloudCoverage));
        const int32 r = static_cast<int32>(factor * colour16(0x5C));
        const int32 g = static_cast<int32>(factor * colour16(0x5E));
        const int32 b = static_cast<int32>(factor * colour16(0x60));
        ext_renderStateSet(1, textureRaster(gpCloudTex[0]));
        const char* mat = cameraMatrix();
        if (mat) {
            const float rx = fieldAt<float>(mat, 0x00);
            const float ry = fieldAt<float>(mat, 0x04);
            const float rz = fieldAt<float>(mat, 0x08);
            const float upZ = fieldAt<float>(mat, 0x28);
            float len = std::sqrt(rx * rx + ry * ry);
            if (upZ < 0.0f)
                len = -len;
            ms_cameraRoll = std::atan2(rz, len);
        } else {
            ms_cameraRoll = 0.0f;
        }
        for (int32 i = 0; i < 12; i++) {
            const CVector cam = cameraPos();
            RwV3d pos{cam.x + LowCloudsX[i] * 800.0f,
                      cam.y + LowCloudsY[i] * 800.0f,
                      cam.z + LowCloudsZ[i] * 60.0f + 40.0f};
            RwV3d screen;
            float w, h;
            if (!ext_calcScreenCoors(pos, &screen, &w, &h, false,
                                          true))
                continue;
            ext_renderBufferedRotateDimension(
                screen.x, screen.y, screen.z, w * 320.0f, h * 40.0f,
                static_cast<uint8>(r), static_cast<uint8>(g),
                static_cast<uint8>(b), 255, 1.0f / screen.z,
                ms_cameraRoll, 255);
        }
        ext_flushSpriteBuffer();
    }

    // Rainbow.
    if (ext_rainbow != 0.0f) {
        ext_renderStateSet(1, textureRaster(gpCoronaTexture[0]));
        for (int32 i = 0; i < 6; i++) {
            const CVector cam = cameraPos();
            RwV3d pos{cam.x + i * 1.5f, cam.y + 100.0f, cam.z + 5.0f};
            RwV3d screen;
            float w, h;
            if (!ext_calcScreenCoors(pos, &screen, &w, &h, false,
                                          true))
                continue;
            ext_renderBufferedOneXLUSprite(
                screen.x, screen.y, screen.z, w + w, h * 50.0f,
                static_cast<uint8>(ext_rainbow * BowRed[i]),
                static_cast<uint8>(ext_rainbow * BowGreen[i]),
                static_cast<uint8>(ext_rainbow * BowBlue[i]), 255,
                1.0f / screen.z, 255);
        }
        ext_flushSpriteBuffer();
    }

    renderState(10, 5);
    renderState(11, 6);

    // Shooting star: clear-ish weather, 00:00-04:59, brief window
    // every 8192 ms.
    if (ext_clockHours > 4)
        return;
    const uint32 weatherBits = 0x22845; // types 0,2,6,9,13,17
    if (ext_oldWeatherType > 0x11 ||
        !(weatherBits & (1u << ext_oldWeatherType)))
        return;
    if (ext_newWeatherType > 0x11 ||
        !(weatherBits & (1u << ext_newWeatherType)))
        return;
    const uint32 phase = ext_timeMs & 0x1FFF;
    if (phase > 0x31F)
        return;
    const int32 slot = (ext_timeMs >> 13) & 0x3F;
    CVector dirA{(slot % 7 - 3) * 0.1f,
                 (static_cast<int32>((ext_timeMs >> 13) & 7) - 4) *
                     0.1f,
                 1.0f};
    dirA.Normalise();
    CVector dirB{static_cast<float>(slot % 9 - 5),
                 static_cast<float>(slot % 10 - 5), 0.01f};
    dirB.Normalise();
    const CVector cam = cameraPos();
    const CVector base{cam.x + dirB.x * 1000.0f,
                       cam.y + dirB.y * 1000.0f,
                       cam.z + dirB.z * 1000.0f};
    const float length = 2.0f * (400 - static_cast<int32>(phase));
    TempVertexBuffer[0].x = base.x + dirA.x * length;
    TempVertexBuffer[0].y = base.y + dirA.y * length;
    TempVertexBuffer[0].z = base.z + dirA.z * length;
    TempVertexBuffer[0].colour = 0xE1FFFFFF;
    TempVertexBuffer[1].x = base.x + dirA.x * (50.0f + length);
    TempVertexBuffer[1].y = base.y + dirA.y * (50.0f + length);
    TempVertexBuffer[1].z = base.z + dirA.z * (50.0f + length);
    TempVertexBuffer[1].colour = 0x00FFFFFF;
    if (ext_im3dTransform(TempVertexBuffer, 2, nullptr, 0x18)) {
        static uint16 trailIndices[2] = {0, 1}; // 0x88DFE8
        ext_im3dRenderIndexedPrimitive(2, trailIndices, 2);
        ext_im3dEnd();
    }
}

// ---- sky polys -------------------------------------------------------
void CClouds::SetUpOneSkyPoly(CVector v1, CVector v2, CVector v3,
                              CVector v4, uint8 r1, uint8 g1, uint8 b1,
                              uint8 r2, uint8 g2, uint8 b2) {
    const int32 vertexBase = TempBufferVerticesStored;
    const int32 indexBase = TempBufferIndicesStored;
    uint16* indices = TempBufferRenderIndexList + indexBase;
    indices[0] = static_cast<uint16>(vertexBase);
    indices[1] = static_cast<uint16>(vertexBase + 2);
    indices[2] = static_cast<uint16>(vertexBase + 1);
    indices[3] = static_cast<uint16>(vertexBase + 1);
    indices[4] = static_cast<uint16>(vertexBase + 2);
    indices[5] = static_cast<uint16>(vertexBase + 3);
    const uint32 colour1 = r1 | (g1 << 8) | (b1 << 16) | 0xFF000000u;
    const uint32 colour2 = r2 | (g2 << 8) | (b2 << 16) | 0xFF000000u;
    const CVector verts[4] = {v1, v2, v3, v4};
    for (int32 i = 0; i < 4; i++) {
        TempVertex& v = TempVertexBuffer[vertexBase + i];
        v.x = verts[i].x;
        v.y = verts[i].y;
        v.z = verts[i].z;
        v.colour = i < 2 ? colour1 : colour2;
        v.u = 0.0f;
        v.v = 0.0f;
    }
    TempBufferIndicesStored = indexBase + 6;
    TempBufferVerticesStored = vertexBase + 4;
}

void CClouds::RenderSkyPolys() {
    // Forward vector, flattened and normalised.
    CVector front;
    const char* mat = cameraMatrix();
    if (mat) {
        front = {fieldAt<float>(mat, 0x10), fieldAt<float>(mat, 0x14),
                 0.0f};
    } else {
        const float heading = fieldAt<float>(TheCamera, 0x14);
        front = {-std::sin(heading), std::cos(heading), 0.0f};
    }
    front.Normalise();
    const CVector cam = cameraPos();

    float factor = (cam.z - 25.0f) / 80.0f;
    factor = std::fmin(factor, 1.0f);
    factor = std::fmax(factor, 0.0f);
    factor = std::fmax(factor, ext_foggyness);
    const int32 greyR = static_cast<int32>(
        (1.0f - factor) * ext_belowHorizonGrey[0] +
        factor * colour16(0x2A));
    const int32 greyG = static_cast<int32>(
        (1.0f - factor) * ext_belowHorizonGrey[1] +
        factor * colour16(0x2C));
    const int32 greyB = static_cast<int32>(
        (1.0f - factor) * ext_belowHorizonGrey[2] +
        factor * colour16(0x2E));

    renderState(1, 0);
    renderState(6, 0);
    renderState(8, 0);
    renderState(12, 0);
    renderState(10, 5);
    renderState(11, 6);
    renderState(14, 0);
    renderState(20, 1);
    TempBufferIndicesStored = 0;
    TempBufferVerticesStored = 0;

    void* player = ext_findPlayerPed(-1);
    float playerZ = 0.0f;
    float scale = 1.0f;
    if (player) {
        playerZ = placeablePos(player).z;
        if (playerZ > 0.0f)
            scale = 1.0f + playerZ / 40.0f;
    }

    const float a = front.y * 1.4f;
    const float b = front.x * -1.4f;
    const float fx = front.x, fy = front.y, fz = front.z;
    auto polyPoint = [&](float dx, float dy, float dz) {
        return CVector{cam.x + dx * 30.0f, cam.y + dy * 30.0f,
                       cam.z + dz * 30.0f};
    };
    const uint8 topR = static_cast<uint8>(colour16(0x24));
    const uint8 topG = static_cast<uint8>(colour16(0x26));
    const uint8 topB = static_cast<uint8>(colour16(0x28));
    const uint8 midR = static_cast<uint8>(colour16(0x2A));
    const uint8 midG = static_cast<uint8>(colour16(0x2C));
    const uint8 midB = static_cast<uint8>(colour16(0x2E));

    SetUpOneSkyPoly(polyPoint(fx - a, fy - b, fz + 0.5f),
                    polyPoint(fx + a, fy + b, fz + 0.5f),
                    polyPoint(fx - a, fy - b, fz),
                    polyPoint(fx + a, fy + b, fz), topR, topG, topB,
                    midR, midG, midB);
    SetUpOneSkyPoly(polyPoint(fx - a, fy - b, fz),
                    polyPoint(fx + a, fy + b, fz),
                    polyPoint(fx - a, fy - b, fz - 0.05f),
                    polyPoint(fx + a, fy + b, fz - 0.05f), midR, midG,
                    midB, midR, midG, midB);
    // Bottom strip; note v4's z lacks the -0.05 (TERAMATI).
    SetUpOneSkyPoly(polyPoint(fx - a, fy - b, fz - 0.05f),
                    polyPoint(fx + a, fy + b, fz - 0.05f),
                    polyPoint(fx - a, fy - b,
                              fz - 0.15f * scale - 0.05f),
                    polyPoint(fx + a, fy + b, fz - 0.15f * scale),
                    midR, midG, midB, static_cast<uint8>(greyR),
                    static_cast<uint8>(greyG),
                    static_cast<uint8>(greyB));
    SetUpOneSkyPoly(polyPoint(fx - a, fy - b, fz + 0.5f),
                    polyPoint(fx + a, fy + b, fz + 0.5f),
                    polyPoint(-fx - a, -fy - b, 0.5f - fz),
                    polyPoint(a - fx, b - fy, 0.5f - fz), topR, topG,
                    topB, topR, topG, topB);

    bool bottom = false;
    if (player) {
        bool highOrSwim = true;
        if (playerZ <= 105.0f && playerZ >= 0.0f) {
            const void* rwCamera = fieldAt<const void*>(TheCamera,
                                                        0x930);
            highOrSwim =
                ext_getTaskSwim(fieldAt<const void*>(player, 0x538)) !=
                    nullptr ||
                fieldAt<float>(rwCamera, 0xAC) < 300.0f;
        }
        bool vehicleType = false;
        void* vehicle = ext_findPlayerVehicle(-1, false);
        if (vehicle) {
            if (fieldAt<int32>(vehicle, 0x738) == 4) {
                vehicleType = true;
            } else {
                // Called again in the original (quirk).
                vehicle = ext_findPlayerVehicle(-1, false);
                vehicleType = fieldAt<int32>(vehicle, 0x738) == 3;
            }
        }
        const bool jetPack =
            ext_getTaskJetPack(fieldAt<const void*>(player, 0x538)) !=
            nullptr;
        bool field46 = false;
        if (!jetPack) {
            const int8 index = fieldAt<int8>(player, 0x8DC);
            const char* entry =
                static_cast<const char*>(player) + index * 32;
            field46 = fieldAt<int32>(entry, 0x730) == 0x2E;
        }
        bottom = jetPack || field46 || vehicleType || highOrSwim;
    }
    if (bottom) {
        const float drop = scale * -0.15f;
        SetUpOneSkyPoly(polyPoint(fx - a, fy - b, drop + fz),
                        polyPoint(fx + a, fy + b, drop + fz),
                        polyPoint(-fx - a, -fy - b, drop - fz),
                        polyPoint(a - fx, b - fy, drop - fz),
                        static_cast<uint8>(greyR),
                        static_cast<uint8>(greyG),
                        static_cast<uint8>(greyB),
                        static_cast<uint8>(greyR),
                        static_cast<uint8>(greyG),
                        static_cast<uint8>(greyB));
    }
    ext_renderOutGeometryBuffer();
}

// ---- RenderBottomFromHeight ------------------------------------------
static const float RandomArray[32] = {
    0.36f, 0.12f, 0.94f, 0.34f, 0.83f, 0.75f, 0.28f, 0.10f,
    0.03f, 0.85f, 0.52f, 0.92f, 0.36f, 0.83f, 0.09f, 0.26f,
    0.43f, 0.27f, 0.95f, 0.02f, 0.64f, 0.23f, 0.49f, 0.55f,
    0.30f, 0.88f, 0.37f, 0.94f, 0.58f, 0.67f, 0.21f, 0.47f};
static const float FluffyCloudsX[30] = {
    100, 50, 156, 123, 232, 12, 76, 203, 164, 120,
    64, 164, 94, 195, 125, 71, 243, 123, 176, 65,
    132, 54, 94, 12, 234, 167, 165, 200, 100, 40};
static const float FluffyCloudsY[30] = {
    54, 105, 203, 65, 213, 154, 169, 54, 76, 10,
    119, 204, 176, 154, 132, 190, 200, 37, 193, 154,
    71, 111, 234, 12, 195, 165, 104, 94, 23, 222};

void CClouds::RenderBottomFromHeight() {
    const CVector cam = cameraPos();
    if (cam.z < -90.0f)
        return;
    WindShift += ext_wind * ext_timeStep * 0.25f;
    const float height = (cam.z - 190.0f - 10.0f) * 0.3f;
    const float zLow = height > 0.0f ? height + 160.0f : 160.0f;
    const float zHigh = height > 0.0f ? height + 190.0f : 190.0f;
    const int32 colourR = colour16(0x62);
    const int32 colourG = colour16(0x64);
    const int32 colourB = colour16(0x66);

    renderState(8, 0);
    renderState(6, 1);
    renderState(12, 1);
    renderState(14, 0);
    renderState(10, 5);
    renderState(11, 6);
    ext_renderStateSet(1, textureRaster(gpCloudTex[1]));

    const int32 alphaBase =
        static_cast<int32>(fieldAt<float>(ext_colours, 0x98));
    const int32 alphaScaled = 2 * alphaBase / 3;

    if (static_cast<uint32>(2 * alphaBase + 2) >= 5u) {
        const uint32 colourNear =
            static_cast<uint32>(
                std::fmin(colourR * 2.0f + 20.0f, 255.0f)) |
            (static_cast<uint32>(
                 std::fmin(colourG * 1.5f, 255.0f))
             << 8) |
            (static_cast<uint32>(
                 std::fmin(colourB * 1.5f, 255.0f))
             << 16);
        const uint32 colourFar =
            ((3 * colourR >> 2) & 0xFF) |
            (static_cast<uint32>(3 * colourG >> 2) << 8) |
            (static_cast<uint32>(3 * colourB >> 2) << 16);
        TempBufferIndicesStored = 0;
        TempBufferVerticesStored = 0;
        int32 vertexCount = 0;
        int32 indexCount = 0;
        for (int32 i = 0; i < 16; i++) {
            const float z = zLow + (zHigh - zLow) * RandomArray[i + 2];
            const float shift =
                WindShift + RandomArray[i + 6] * 0.5f * WindShift;
            float diffX = shift + 1024.0f * RandomArray[i] - cam.x;
            float diffY = shift + 1024.0f * RandomArray[i + 1] - cam.y;
            diffX -= static_cast<float>(
                (static_cast<int32>(diffX) & ~255) | 256);
            diffY -= static_cast<float>(
                (static_cast<int32>(diffY) & ~255) | 256);
            const float posX = cam.x + diffX;
            const float posY = cam.y + diffY;
            int32 alpha = alphaScaled;
            if (z - cam.z > 0.0f)
                alpha = static_cast<int32>(
                    alphaScaled +
                    (z - cam.z) / -250.0f * alphaScaled);
            if (alpha <= 0)
                continue;
            const float dist =
                std::fmax(std::fabs(cam.x - posX),
                          std::fabs(cam.y - posY)) *
                0.00390625f;
            if (dist > 0.75f) {
                alpha = static_cast<int32>(
                    alpha + (dist - 0.75f) * -4.0f * alpha);
                if (alpha < 1)
                    continue;
            }
            const float sizeX = RandomArray[i + 3] * 100.0f + 60.0f;
            const float sizeY = RandomArray[i + 4] * 100.0f + 60.0f;
            uint16* indices = TempBufferRenderIndexList + indexCount;
            indices[0] = static_cast<uint16>(vertexCount + 2);
            indices[1] = static_cast<uint16>(vertexCount + 1);
            indices[2] = static_cast<uint16>(vertexCount);
            indices[3] = static_cast<uint16>(vertexCount + 2);
            indices[4] = static_cast<uint16>(vertexCount + 3);
            indices[5] = static_cast<uint16>(vertexCount + 1);
            const float xs[4] = {posX - sizeX, posX + sizeX,
                                 posX - sizeX, posX + sizeX};
            const float ys[4] = {posY + sizeY, posY + sizeY,
                                 posY - sizeY, posY - sizeY};
            const float us[4] = {0.0f, 0.0f, 1.0f, 1.0f};
            const float vs[4] = {0.0f, 1.0f, 0.0f, 1.0f};
            for (int32 k = 0; k < 4; k++) {
                TempVertex& v = TempVertexBuffer[vertexCount + k];
                v.x = xs[k];
                v.y = ys[k];
                v.z = z;
                v.colour = (k == 0 ? colourNear : colourFar) |
                           (static_cast<uint32>(alpha) << 24);
                v.u = us[k];
                v.v = vs[k];
            }
            indexCount += 6;
            TempBufferIndicesStored = indexCount;
            vertexCount += 4;
            TempBufferVerticesStored = vertexCount;
        }
        if (indexCount != 0) {
            if (ext_im3dTransform(TempVertexBuffer,
                                  static_cast<uint32>(vertexCount),
                                  nullptr, 0x19)) {
                ext_im3dRenderIndexedPrimitive(
                    3, TempBufferRenderIndexList,
                    TempBufferIndicesStored);
                ext_im3dEnd();
            }
        }
        TempBufferIndicesStored = 0;
        TempBufferVerticesStored = 0;
    }

    ext_initSpriteBuffer();
    if (alphaBase >= 2) {
        for (int32 i = 0; i < 30; i++) {
            const CVector camNow = cameraPos();
            float diffX =
                FluffyCloudsX[i] + WindShift * 0.5f - camNow.x;
            float diffY =
                FluffyCloudsY[i] + WindShift * 0.5f - camNow.y;
            diffX -= static_cast<float>(
                (static_cast<int32>(diffX) & ~255) | 128);
            diffY -= static_cast<float>(
                (static_cast<int32>(diffY) & ~255) | 128);
            RwV3d pos{camNow.x + diffX, camNow.y + diffY,
                      zLow + (zHigh - zLow) * RandomArray[i]};
            int32 alpha = static_cast<int32>(
                alphaScaled +
                std::fabs(camNow.z - pos.z) / -250.0f * alphaScaled);
            if (alpha < 1)
                continue;
            float dist = std::fmin(
                std::fmax(std::fabs(camNow.x - pos.x),
                          std::fabs(camNow.y - pos.y)) *
                    0.0078125f,
                1.0f);
            if (dist > 0.75f)
                alpha = static_cast<int32>(
                    alpha + (dist - 0.75f) * -4.0f * alpha);
            if (dist <= 0.05f)
                continue;
            if (dist < 0.1f)
                alpha = static_cast<int32>((dist - 0.05f) * 20.0f *
                                           alpha);
            RwV3d screen;
            float w, h;
            if (!ext_calcScreenCoors(pos, &screen, &w, &h, false,
                                          true))
                continue;
            const float size = RandomArray[i + 1] * 12.0f + 12.0f;
            ext_renderBufferedOneXLUSprite(
                screen.x, screen.y, screen.z, size * w, size * h,
                static_cast<uint8>(3 * colourR >> 2),
                static_cast<uint8>(3 * colourG >> 2),
                static_cast<uint8>(3 * colourB >> 2), 256,
                1.0f / screen.z, static_cast<uint8>(alpha));
        }
    }
    ext_flushSpriteBuffer();
    renderState(1, 0);
    renderState(12, 0);
    renderState(8, 1);
    renderState(6, 1);
}

// ---- volumetric clouds ------------------------------------------------
int32 CClouds::VolumetricClouds_GetFirstFreeSlot() {
    if (m_VolumetricCloudsUsedNum < 1)
        return -1;
    for (int32 i = 0; i < m_VolumetricCloudsUsedNum; i++)
        if (!ms_vc.bUsed[i])
            return i;
    return -1;
}

void CClouds::VolumetricClouds_Delete(int32 index) {
    const int32 clamped = index < 0 ? 0 : (index < 179 ? index : 179);
    ms_vc.bUsed[clamped] = false;
    ms_vc.bJustCreated[clamped] = false;
}

int32 CClouds::VolumetricClouds_Create(CVector* pos) {
    const float scale = 1.0f + rand01() * 4.0f;
    const float sizeMin = scale * 20.0f;
    const float sizeMaxXY = scale * 100.0f;
    const float sizeMaxZ = scale * 40.0f;
    if (pos) {
        const int32 spread = static_cast<int32>(scale * 3.0f);
        float z = pos->z; // accumulates across the 5 (quirk)
        for (int32 n = 0; n < 5; n++) {
            const int32 slot = VolumetricClouds_GetFirstFreeSlot();
            if (slot < 0)
                break;
            ms_vc.bUsed[slot] = true;
            ms_vc.bJustCreated[slot] = true;
            ms_vc.alpha[slot] =
                static_cast<int32>(rand16() * 92.0f) + 36;
            ms_vc.size[slot].x =
                sizeMin + rand01() * (sizeMaxXY - sizeMin);
            ms_vc.size[slot].y =
                sizeMin + rand01() * (sizeMaxXY - sizeMin);
            ms_vc.size[slot].z =
                sizeMin + rand01() * (sizeMaxZ - sizeMin);
            ms_vc.pos[slot].x =
                pos->x +
                (static_cast<int32>(rand16() * (2 * spread)) - spread);
            ms_vc.pos[slot].y =
                pos->y +
                (static_cast<int32>(rand16() * (2 * spread)) - spread);
            z += static_cast<int32>(rand16() * (2 * spread)) - spread;
            ms_vc.pos[slot].z = z;
        }
    } else {
        const float maxDistance = m_fVolumetricCloudMaxDistance;
        const CVector cam = cameraPos();
        for (int32 slot = 0; slot < 180; slot++) {
            ms_vc.bUsed[slot] = true;
            ms_vc.bJustCreated[slot] = true;
            ms_vc.alpha[slot] =
                static_cast<int32>(rand16() * 92.0f) + 36;
            ms_vc.size[slot].x =
                sizeMin + rand01() * (sizeMaxXY - sizeMin);
            ms_vc.size[slot].y =
                sizeMin + rand01() * (sizeMaxXY - sizeMin);
            ms_vc.size[slot].z =
                sizeMin + rand01() * (sizeMaxZ - sizeMin);
            ms_vc.pos[slot].x =
                cam.x + (maxDistance - rand01() * (2.0f * maxDistance));
            ms_vc.pos[slot].y =
                cam.y + (maxDistance - rand01() * (2.0f * maxDistance));
            ms_vc.pos[slot].z =
                cam.z +
                (maxDistance * 0.25f - rand01() * (maxDistance * 0.5f));
        }
    }
    return -1;
}

float CClouds::VolumetricCloudsGetMaxDistance() {
    const void* rwCamera = fieldAt<const void*>(Scene, 0x8);
    return std::fmin(fieldAt<float>(rwCamera, 0xAC), 600.0f);
}

void CClouds::VolumetricCloudsRender() {
    if (ext_currArea != 0)
        return;
    void* player = ext_findPlayerPed(-1);
    if (fieldAt<uint8>(player, 0x4B) != 0)
        return;
    const int32 quality = ext_getFxQuality(g_fx);
    m_fVolumetricCloudDensity =
        quality == 1 ? 0.66f : (quality == 0 ? 0.5f : 1.0f);
    m_VolumetricCloudsUsedNum =
        static_cast<int32>(m_fVolumetricCloudDensity * 180.0f);
    if (m_VolumetricCloudsUsedNum < 1)
        return;
    if (m_VolumetricCloudsUsedNum >= 181)
        m_VolumetricCloudsUsedNum = 180;
    m_fVolumetricCloudMaxDistance = VolumetricCloudsGetMaxDistance();
    const CVector cam = cameraPos();

    static CVector gPosLastCamera; // 0xCC69DC, guard-initialised
    if (m_bVolumetricCloudHeightSwitch) {
        if (cam.z >= 220.0f) {
            gfVolumetricCloudFader -= ext_timeStep * 4.0f;
            if (gfVolumetricCloudFader < 0.0f)
                gfVolumetricCloudFader = 0.0f;
        } else {
            gfVolumetricCloudFader += ext_timeStep * 4.0f;
            if (gfVolumetricCloudFader >= 255.0f) {
                gfVolumetricCloudFader = 255.0f;
                return;
            }
        }
    } else {
        gfVolumetricCloudFader = 0.0f;
    }

    ext_immediateStore();
    ext_immediateSet();
    renderState(6, 1);
    ext_renderStateSet(1, textureRaster(ms_vc.pTexture[0]));
    renderState(9, 2);

    void* vehicle = ext_findPlayerVehicle(-1, false);
    const CVector playerPos = ext_findPlayerCoors(-1);
    static CVector gPosLastPlayer; // 0xCC69F4, guard-initialised
    const bool moved = cam.x != gPosLastCamera.x ||
                       cam.y != gPosLastCamera.y ||
                       cam.z != gPosLastCamera.z ||
                       playerPos.x != gPosLastPlayer.x ||
                       playerPos.y != gPosLastPlayer.y ||
                       playerPos.z != gPosLastPlayer.z;
    gPosLastCamera = cam;
    gPosLastPlayer = playerPos;
    if (moved) {
        const float dist = m_fVolumetricCloudMaxDistance + 200.0f;
        CVector spawn;
        if (vehicle) {
            const char* vehMat = fieldAt<const char*>(vehicle, 0x18);
            const CVector vehPos = placeablePos(vehicle);
            // Forward column (xy, yy, zy); no null check (TERAMATI:
            // the matrix fields are read before the pos select).
            spawn = {vehPos.x + fieldAt<float>(vehMat, 0x10) * dist,
                     vehPos.y + fieldAt<float>(vehMat, 0x14) * dist,
                     vehPos.z + fieldAt<float>(vehMat, 0x18) * dist};
        } else {
            spawn = {cam.x + fieldAt<float>(TheCamera, 0x980) * dist,
                     cam.y + fieldAt<float>(TheCamera, 0x984) * dist,
                     cam.z + fieldAt<float>(TheCamera, 0x988) * dist};
        }
        spawn.x += rand01() * 400.0f - 200.0f;
        spawn.y += rand01() * 400.0f - 200.0f;
        spawn.z += rand01() * 100.0f - 50.0f;
        VolumetricClouds_Create(&spawn);
    }

    const int32 greySum = colour16(0x24) + colour16(0x26) +
                          colour16(0x28) + colour16(0x2A) +
                          colour16(0x2C) + colour16(0x2E);
    const int32 grey = greySum / 6 + 64 < 255 ? greySum / 6 + 64 : 255;
    int32 vertexCount = 0;

    for (int32 i = 0; i < m_VolumetricCloudsUsedNum; i++) {
        if (!ms_vc.bUsed[i])
            continue;
        const CVector oldPos = ms_vc.pos[i];
        ms_vc.pos[i].x += ext_windDir[0] *
                          m_fVolumetricCloudWindMoveFactor;
        ms_vc.pos[i].y += ext_windDir[1] *
                          m_fVolumetricCloudWindMoveFactor;
        const float dx = oldPos.x - cam.x;
        const float dy = oldPos.y - cam.y;
        const float dz = oldPos.z - cam.z;
        const float dist = std::sqrt(dx * dx + dy * dy + dz * dz);
        const float maxDistance = m_fVolumetricCloudMaxDistance;
        if (!ms_vc.bJustCreated[i] && dist > maxDistance) {
            VolumetricClouds_Delete(i);
            continue;
        }
        if (dist < maxDistance || dist > maxDistance + 200.0f)
            ms_vc.bJustCreated[i] = false;

        int32 alpha = ms_vc.alpha[i] -
                      static_cast<int32>(gfVolumetricCloudFader);
        int32 alphaClamped = alpha < 0 ? 0 : alpha;
        if (dist > maxDistance - 100.0f) {
            if (dist > maxDistance || alpha < 1)
                continue;
            const int32 faded = static_cast<int32>(
                (maxDistance - dist) * alphaClamped / 100.0f);
            alphaClamped = faded < 0 ? 0 : faded;
            if (alphaClamped > alpha)
                alphaClamped = alpha;
            if (alphaClamped == 0)
                continue;
        }

        const CVector pos = ms_vc.pos[i];
        CVector dir{pos.x - cam.x, pos.y - cam.y, pos.z - cam.z};
        const bool dirNonZero =
            dir.x != 0.0f || dir.y != 0.0f || dir.z != 0.0f;
        CRGBA colours[3];
        for (int32 k = 0; k < 3; k++) {
            CVector normalDir = dir;
            if (dirNonZero)
                normalDir.Normalise();
            const CVector& normal = ms_vc.quadNormal[k];
            const float dot = normal.x * normalDir.x +
                              normal.y * normalDir.y +
                              normal.z * normalDir.z;
            const int32 a = static_cast<int32>(
                std::fabs(dot) * static_cast<float>(alphaClamped));
            colours[k] = CRGBA(static_cast<uint8>(grey),
                               static_cast<uint8>(grey),
                               static_cast<uint8>(grey),
                               static_cast<uint8>(a));
        }
        int32 colourIndex = 0;
        int32 inQuad = 0;
        for (int32 j = 0; j < 18; j++) {
            TempVertex& v = TempVertexBuffer[vertexCount];
            v.x = pos.x + ms_vc.size[i].x * ms_vc.modelX[j];
            v.y = pos.y + ms_vc.size[i].y * ms_vc.modelY[j];
            v.z = pos.z + ms_vc.size[i].z * ms_vc.modelZ[j];
            const CRGBA& c = colours[colourIndex];
            v.colour = c.r | (c.g << 8) | (c.b << 16) |
                       (static_cast<uint32>(c.a) << 24);
            v.u = ms_vc.modelU[j];
            v.v = ms_vc.modelV[j];
            vertexCount++;
            if (++inQuad == 6) {
                inQuad = 0;
                colourIndex++;
            }
            if (vertexCount == 0x7F2) {
                if (ext_im3dTransform(TempVertexBuffer, 0x7F2,
                                      nullptr, 9)) {
                    ext_im3dRenderPrimitive(3);
                    ext_im3dEnd();
                }
                vertexCount = 0;
            }
        }
    }
    if (vertexCount >= 1) {
        if (ext_im3dTransform(TempVertexBuffer,
                              static_cast<uint32>(vertexCount), nullptr,
                              9)) {
            ext_im3dRenderPrimitive(3);
            ext_im3dEnd();
        }
    }
    ext_immediateReStore();
}

// ---- moving fog --------------------------------------------------------
float CClouds::MovingFog_GetFXIntensity() { return ext_foggynessSF; }

CVector CClouds::MovingFog_GetWind() { return ms_mf.windVector; }

int32 CClouds::MovingFog_GetFirstFreeSlot() {
    for (int32 i = 0; i < 50; i++)
        if (!ms_mf.bUsed[i])
            return i;
    return -1;
}

void CClouds::MovingFog_Delete(int32 index) {
    const int32 clamped = index < 0 ? 0 : (index < 49 ? index : 49);
    ms_mf.bUsed[clamped] = false;
}

void CClouds::MovingFog_Create(CVector* pos) {
    const int32 slot = MovingFog_GetFirstFreeSlot();
    if (slot < 0)
        return;
    ms_mf.pos[slot].x = rand01() * 116.0f - 58.0f;
    ms_mf.pos[slot].y = rand01() * 116.0f - 58.0f;
    ms_mf.pos[slot].z = pos->z + (rand01() * 10.0f - 5.0f);
    ms_mf.pos[slot].x += pos->x;
    ms_mf.pos[slot].y += pos->y;
    ms_mf.fSize[slot] = 4.0f + rand01() * 6.0f;
    ms_mf.fAlpha[slot] = 1.0f;
    ms_mf.fAlphaMax[slot] = 8.0f + rand01() * 12.0f;
    ms_mf.fSpeedFactor[slot] = 0.5f + rand01() * 0.7f;
    ms_mf.bUsed[slot] = true;
}

void CClouds::MovingFog_Update() {
    if (ext_foggynessSF == 0.0f)
        return;
    CVector cam = cameraPos();
    const int32 setting = fieldAt<int32>(ext_mobileSettings, 0x10);
    int32 count = setting == 0 ? 25 : 50;
    if (setting == 1)
        count = 3 * count >> 2;
    for (int32 i = 0; i < count; i++) {
        if (!ms_mf.bUsed[i]) {
            MovingFog_Create(&cam);
            continue;
        }
        const CVector oldPos = ms_mf.pos[i];
        ms_mf.pos[i].x += ms_mf.windVector.x * ms_mf.fSpeedFactor[i];
        ms_mf.pos[i].y += ms_mf.windVector.y * ms_mf.fSpeedFactor[i];
        const float dx = oldPos.x - cam.x;
        const float dy = oldPos.y - cam.y;
        const float dz = oldPos.z - cam.z;
        const float dist = std::sqrt(dx * dx + dy * dy + dz * dz);
        if (dist > 60.0f) {
            ms_mf.fAlpha[i] -= ext_timeStep;
            if (ms_mf.fAlpha[i] <= 0.0f)
                MovingFog_Delete(i);
        } else {
            ms_mf.fAlpha[i] += ext_timeStep;
            if (ms_mf.fAlpha[i] > ms_mf.fAlphaMax[i])
                ms_mf.fAlpha[i] = ms_mf.fAlphaMax[i];
        }
    }
}

void CClouds::MovingFogRender() {
    if (ext_foggynessSF == 0.0f || ext_currArea != 0)
        return;
    void* player = ext_findPlayerPed(-1);
    if (fieldAt<uint8>(player, 0x4B) != 0)
        return;
    const float step = ext_timeStep * 0.0033333334f;
    float fader;
    if (ext_camNoRain() && ext_playerNoRain()) {
        fader = fgMovingFogAlphaFader - step;
        fgMovingFogAlphaFader = fader < 0.0f ? 0.0f : fader;
        fader = fgMovingFogAlphaFader;
    } else {
        fader = fgMovingFogAlphaFader + step;
        fgMovingFogAlphaFader = fader > 1.0f ? 1.0f : fader;
        fader = fgMovingFogAlphaFader;
    }
    if (ext_underWaterness >= ext_waterFXStart) {
        fgMovingFogAlphaFader = 0.0f;
        return;
    }
    if (fader == 0.0f)
        return;

    CVector right, up;
    const char* mat = cameraMatrix();
    if (mat) {
        right = {fieldAt<float>(mat, 0x00), fieldAt<float>(mat, 0x04),
                 fieldAt<float>(mat, 0x08)};
        up = {fieldAt<float>(mat, 0x20), fieldAt<float>(mat, 0x24),
              fieldAt<float>(mat, 0x28)};
    } else {
        const float heading = fieldAt<float>(TheCamera, 0x14);
        right = {std::cos(heading), std::sin(heading), 0.0f};
        up = {0.0f, 0.0f, 1.0f};
    }

    ext_immediateStore();
    ext_immediateSet();
    renderState(6, 1);
    ext_renderStateSet(1, textureRaster(gpCloudTex[1]));
    renderState(9, 2);

    const int32 r = colour16(0x2A) + 132 < 255
                        ? colour16(0x2A) + 132
                        : 255;
    const int32 g = colour16(0x2C) + 132 < 255
                        ? colour16(0x2C) + 132
                        : 255;
    const int32 b = colour16(0x2E) + 132 < 255
                        ? colour16(0x2E) + 132
                        : 255;
    int32 vertexCount = 0;
    // Corner/UV leftovers for quadVT values above 3 (quirk: the
    // original reuses the previous vertex's registers).
    CVector corner{0.0f, 0.0f, 0.0f};
    float u = 0.0f, v = 0.0f;
    for (int32 i = 0; i < 50; i++) {
        if (!ms_mf.bUsed[i])
            continue;
        const float half = ms_mf.fSize[i] * 0.5f;
        const int32 alpha = static_cast<int32>(
            ms_mf.fAlpha[i] * ext_foggynessSF * fader);
        const CVector pos = ms_mf.pos[i];
        const CVector corners[4] = {
            {pos.x + right.x * half + up.x * half,
             pos.y + right.y * half + up.y * half,
             pos.z + right.z * half + up.z * half},
            {pos.x + right.x * half - up.x * half,
             pos.y + right.y * half - up.y * half,
             pos.z + right.z * half - up.z * half},
            {pos.x - right.x * half - up.x * half,
             pos.y - right.y * half - up.y * half,
             pos.z - right.z * half - up.z * half},
            {pos.x - right.x * half + up.x * half,
             pos.y - right.y * half + up.y * half,
             pos.z - right.z * half + up.z * half},
        };
        const float us[4] = {0.0f, 0.0f, 1.0f, 1.0f};
        const float vs[4] = {0.0f, 1.0f, 1.0f, 0.0f};
        for (int32 k = 0; k < 6; k++) {
            const int32 index = ms_mf.quadVT[k];
            if (index >= 0 && index <= 3) {
                corner = corners[index];
                u = us[index];
                v = vs[index];
            } else {
                v = 1.0f;
            }
            TempVertex& vertex = TempVertexBuffer[vertexCount];
            vertex.x = corner.x;
            vertex.y = corner.y;
            vertex.z = corner.z;
            vertex.colour = static_cast<uint32>(r) |
                            (static_cast<uint32>(g) << 8) |
                            (static_cast<uint32>(b) << 16) |
                            (static_cast<uint32>(alpha) << 24);
            vertex.u = u;
            vertex.v = v;
            vertexCount++;
            if (vertexCount == 0x7FE) {
                if (ext_im3dTransform(TempVertexBuffer, 0x7FE,
                                      nullptr, 9)) {
                    ext_im3dRenderPrimitive(3);
                    ext_im3dEnd();
                }
                vertexCount = 0;
            }
        }
    }
    if (vertexCount > 0) {
        if (ext_im3dTransform(TempVertexBuffer,
                              static_cast<uint32>(vertexCount), nullptr,
                              9)) {
            ext_im3dRenderPrimitive(3);
            ext_im3dEnd();
        }
    }
    ext_immediateReStore();
    MovingFog_Update(); // tail call in the original
}
