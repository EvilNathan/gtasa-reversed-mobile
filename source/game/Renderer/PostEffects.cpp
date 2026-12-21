// CPostEffects bodies — from arm64 disassembly of the locked
// target (see PostEffects.h). Status: reversed, NOT verified.
// Quirks of the original are kept and marked "quirk".
#include "PostEffects.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

// ---- externals (asm-label = exact mangled name in the binary) ----
using u8 = uint8;
RwRaster* ext_RwRasterCreate(int, int, int, int) __asm__("_Z14RwRasterCreateiiii");
void ext_RwRasterDestroy(RwRaster*) __asm__("_Z15RwRasterDestroyP8RwRaster");
void ext_RwRenderStateSet(int, void*) __asm__("_Z16RwRenderStateSet13RwRenderStatePv");
void ext_RwRenderStateGet(int, void*) __asm__("_Z16RwRenderStateGet13RwRenderStatePv");
float ext_RwIm2DGetNearScreenZ() __asm__("_Z20RwIm2DGetNearScreenZv");
void ext_RenderPrim(int, RwIm2DVertex*, int)
    __asm__("_Z28RwIm2DRenderPrimitive_BUGFIX15RwPrimitiveTypeP14RwOpenGLVertexi");
void ext_RenderIndexed(int, RwIm2DVertex*, int, uint16*, int)
    __asm__("_Z28RwIm2DRenderIndexedPrimitive15RwPrimitiveTypeP14RwOpenGLVertexiPti");
void ext_RenderIndexedBugfix(int, RwIm2DVertex*, int, uint16*, int)
    __asm__("_Z35RwIm2DRenderIndexedPrimitive_BUGFIX15RwPrimitiveTypeP14RwOpenGLVertexiPti");
void ext_RwCameraEndUpdate(RwCamera*) __asm__("_Z17RwCameraEndUpdateP8RwCamera");
void ext_RsCameraBeginUpdate(RwCamera*) __asm__("_Z19RsCameraBeginUpdateP8RwCamera");
void ext_RwRasterPushContext(RwRaster*) __asm__("_Z19RwRasterPushContextP8RwRaster");
void ext_RwRasterPopContext() __asm__("_Z18RwRasterPopContextv");
void ext_RwRasterRenderFast(RwRaster*, int, int) __asm__("_Z18RwRasterRenderFastP8RwRasterii");
void ext_RwCameraClear(RwCamera*, RwRGBA*, int) __asm__("_Z13RwCameraClearP8RwCameraP6RwRGBAi");
void ext_SaveData(void*, int) __asm__("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ext_LoadData(void*, int) __asm__("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
// this = save-structure buffer (0x15C bytes on the stack)
void ext_CopyValues(void*, bool) __asm__("_ZN25CPostEffectsSaveStructure10CopyValuesEb");
float ext_GetLightingFromCol(const void*, bool) __asm__("_ZNK9CPhysical18GetLightingFromColEb");
void* ext_FindPlayerPed(int) __asm__("_Z13FindPlayerPedi");
void* ext_FindPlayerVehicle(int, bool) __asm__("_Z17FindPlayerVehicleib");
float* ext_FindPlayerSpeed(int) __asm__("_Z15FindPlayerSpeedi"); // CVector*
bool ext_CamNoRain() __asm__("_ZN10CCullZones9CamNoRainEv");
bool ext_PlayerNoRain() __asm__("_ZN10CCullZones12PlayerNoRainEv");
void ext_SetLightsNV() __asm__("_Z23SetLightsForNightVisionv");
void ext_SetLightsIRHeat() __asm__("_Z37SetLightsForInfraredVisionHeatObjectsv");
void ext_StoreSetLightsIRHeat() __asm__("_Z45StoreAndSetLightsForInfraredVisionHeatObjectsv");
void ext_RestoreLightsIRHeat() __asm__("_Z41RestoreLightsForInfraredVisionHeatObjectsv");
void ext_SetLightsIRDefault() __asm__("_Z40SetLightsForInfraredVisionDefaultObjectsv");
void ext_FxRender(void*, RwCamera*, u8) __asm__("_ZN4Fx_c6RenderEP8RwCamerah");
void ext_RenderWeaponPedsForPC() __asm__("_ZN18CVisibilityPlugins21RenderWeaponPedsForPCEv");
void ext_CTimerSuspend() __asm__("_ZN6CTimer7SuspendEv");
void ext_CTimerResume() __asm__("_ZN6CTimer6ResumeEv");
void ext_SetDirMyDocuments() __asm__("_ZN8CFileMgr17SetDirMyDocumentsEv");
void ext_SetDir(const char*) __asm__("_ZN8CFileMgr6SetDirEPKc");
void ext_JPegCompressScreenToFile(RwCamera*, const char*)
    __asm__("_Z24JPegCompressScreenToFileP8RwCameraPKc");
void ext_emuSetAltRTContrast(float, float, float, float, float, float)
    __asm__("_Z20emu_SetAltRTContrastffffff");
struct RQVector { float v[4]; }; // 16B rows passed by const&
void ext_emuSetAltRTGrading(const RQVector&, const RQVector&, const RQVector&)
    __asm__("_Z19emu_SetAltRTGradingRK8RQVectorS1_S1_");
void ext_emuSetAltBlurAmt(float) __asm__("_Z17emu_SetAltBlurAmtf");

extern float ext_CWeatherRain __asm__("_ZN8CWeather4RainE");
extern float ext_CWeatherHeatHaze __asm__("_ZN8CWeather8HeatHazeE");
extern float ext_CWeatherHeatHazeFXControl __asm__("_ZN8CWeather17HeatHazeFXControlE");
extern float ext_CWeatherUnderWaterness __asm__("_ZN8CWeather14UnderWaternessE");
extern float ext_CWeatherWaterDepth __asm__("_ZN8CWeather10WaterDepthE");
extern float ext_ms_fTimeStep __asm__("_ZN6CTimer12ms_fTimeStepE");
extern uint32 ext_m_snTimeInMilliseconds __asm__("_ZN6CTimer22m_snTimeInMillisecondsE");
extern bool ext_CTimerUserPause __asm__("_ZN6CTimer11m_UserPauseE");
extern bool ext_CTimerCodePause __asm__("_ZN6CTimer11m_CodePauseE");
extern char ext_m_CurrentColours[] __asm__("_ZN10CTimeCycle16m_CurrentColoursE");
extern char ext_CCloudsMsVc[] __asm__("_ZN7CClouds5ms_vcE");
extern bool ext_ms_running __asm__("_ZN12CCutsceneMgr10ms_runningE");
extern bool ext_ms_cutsceneProcessing __asm__("_ZN12CCutsceneMgr21ms_cutsceneProcessingE");
extern bool ext_m_bWaterFogScript __asm__("_ZN11CWaterLevel17m_bWaterFogScriptE");
extern float ext_m_fDNBalanceParam __asm__("_ZN25CCustomBuildingDNPipeline17m_fDNBalanceParamE");
extern bool ext_ms_bTakePhoto __asm__("_ZN7CWeapon13ms_bTakePhotoE");
extern bool ext_bSnapShotActive __asm__("_ZN10CSpecialFX15bSnapShotActiveE");
extern int32 ext_SnapShotFrames __asm__("_ZN10CSpecialFX14SnapShotFramesE");
extern char ext_MobileSettings[] __asm__("_ZN14MobileSettings8settingsE");
extern char ext_ms_weaponPedsForPC[] __asm__("_ZN18CVisibilityPlugins18ms_weaponPedsForPCE");

extern "C" {
extern char Scene[];              // camera pointer at +8
extern char RsGlobal[];           // width +8, height +0xC (INFERENSI names)
extern char TheCamera[];          // m_pRwCamera +0x930, cam index +0x5F
extern char TempVertexBuffer[];
extern int32 TempBufferVerticesStored;
extern int32 TempBufferIndicesStored;
extern uint16 TempBufferRenderIndexList[];
extern char FX_SPEED_VARS[];      // 7 entries x 16B, see SpeedFX
extern char FrontEndMenuManager[];
extern char gMobileMenu[];
extern char gString[];
extern char g_fx[];
extern char g_fxMan[];
extern float gfLaRiotsLightMult;
}

// ---- statics (initial values TERAMATI from .data/.bss) ----
CPostEffects::imf CPostEffects::ms_imf;
float CPostEffects::m_colour1Multiplier = 1.0f;
float CPostEffects::m_colour2Multiplier = 1.0f;
float CPostEffects::SCREEN_EXTRA_MULT_CHANGE_RATE = 0.0005f;
float CPostEffects::SCREEN_EXTRA_MULT_BASE_CAP = 0.35f;
float CPostEffects::SCREEN_EXTRA_MULT_BASE_MULT = 1.0f;
int32 CPostEffects::m_colourLeftUOffset = 8;
int32 CPostEffects::m_colourRightUOffset = 8;
int32 CPostEffects::m_colourTopVOffset = 8;
int32 CPostEffects::m_colourBottomVOffset = 8;
bool CPostEffects::m_bSeamRemover = true;
bool CPostEffects::m_bSeamRemoverSeamSearchMode;
bool CPostEffects::m_bSeamRemoverDebugMode;
int32 CPostEffects::m_SeamRemoverMode = 1;
int32 CPostEffects::m_SeamRemoverShiftTopLeft;
int32 CPostEffects::m_SeamRemoverShiftBottomRight = 1;
bool CPostEffects::m_smokeyEnable;
int32 CPostEffects::m_smokeyStrength = 128;
int32 CPostEffects::m_smokeyDistance = 75;
bool CPostEffects::m_waterEnable;
float CPostEffects::m_VisionFXDayNightBalance = 1.0f;
bool CPostEffects::m_bHeatHazeFX;
bool CPostEffects::m_bHeatHazeMaskModeTest;
int32 CPostEffects::m_HeatHazeFXHourOfDayStart = 10;
int32 CPostEffects::m_HeatHazeFXHourOfDayEnd = 19;
float CPostEffects::m_fHeatHazeFXFadeSpeed = 0.05f;
float CPostEffects::m_fHeatHazeFXInsideBuildingFadeSpeed = 0.5f;
int32 CPostEffects::m_HeatHazeFXType;
int32 CPostEffects::m_HeatHazeFXTypeLast = -1;
int32 CPostEffects::m_HeatHazeFXIntensity = 150;
int32 CPostEffects::m_HeatHazeFXRandomShift;
int32 CPostEffects::m_HeatHazeFXSpeedMin = 6;
int32 CPostEffects::m_HeatHazeFXSpeedMax = 10;
int32 CPostEffects::m_HeatHazeFXScanSizeX;
int32 CPostEffects::m_HeatHazeFXScanSizeY;
int32 CPostEffects::m_HeatHazeFXRenderSizeX;
int32 CPostEffects::m_HeatHazeFXRenderSizeY;
bool CPostEffects::m_bDarknessFilter;
// Dynamic initializers below are TERAMATI from the original
// _GLOBAL__sub_I_PostEffects.cpp (0x239574): these statics are
// NOT zero at load even though their .data slots are.
int32 CPostEffects::m_DarknessFilterAlpha = 170; // = AlphaDefault
int32 CPostEffects::m_DarknessFilterAlphaDefault = 170;
int32 CPostEffects::m_DarknessFilterRadiosityIntensityLimit = 45;
bool CPostEffects::m_bCCTV;
CRGBA CPostEffects::m_CCTVcol = CRGBA(0, 0, 0, 0x40);
bool CPostEffects::m_bFog;
bool CPostEffects::m_bSpeedFX = true;
bool CPostEffects::m_bSpeedFXTestMode;
int32 CPostEffects::m_SpeedFXAlpha = 36;
bool CPostEffects::m_bSpeedFXUserFlag = true;
bool CPostEffects::m_bSpeedFXUserFlagCurrentFrame = true;
float CPostEffects::m_fSpeedFXManualSpeedCurrentFrame;
bool CPostEffects::m_bInCutscene;
bool CPostEffects::m_bNightVision;
int32 CPostEffects::m_NightVisionGrainStrength = 48;
CRGBA CPostEffects::m_NightVisionMainCol = CRGBA(0, 0x82, 0, 255);
float CPostEffects::m_fNightVisionSwitchOnFXTime = 50.0f;
float CPostEffects::m_fNightVisionSwitchOnFXCount = 50.0f;
float CPostEffects::m_fInfraredVisionSwitchOnFXCount = 50.0f;
bool CPostEffects::m_bInfraredVision;
int32 CPostEffects::m_InfraredVisionGrainStrength = 64;
float CPostEffects::m_fInfraredVisionFilterRadius = 0.003f;
RwRGBAReal CPostEffects::m_fInfraredVisionHeatObjectCol = {1.0f, 0.0f, 0.0f, 1.0f};
CRGBA CPostEffects::m_InfraredVisionCol = CRGBA(0x6E, 0x28, 0x3C, 255);
CRGBA CPostEffects::m_InfraredVisionMainCol =
    CRGBA(0x64, 0, 0xC8, 255);
bool CPostEffects::m_bRadiosity;
bool CPostEffects::m_bRadiosityLinearFilter = true;
bool CPostEffects::m_bRadiosityStripCopyMode = true;
int32 CPostEffects::m_RadiosityPixelsX;
int32 CPostEffects::m_RadiosityPixelsY;
int32 CPostEffects::m_RadiosityFilterPasses = 2;
int32 CPostEffects::m_RadiosityRenderPasses = 1;
int32 CPostEffects::m_RadiosityIntensityLimit = 220;
int32 CPostEffects::m_RadiosityIntensity = 35;
int32 CPostEffects::m_RadiosityFilterUCorrection = 2;
int32 CPostEffects::m_RadiosityFilterVCorrection = 2;
bool CPostEffects::m_bRadiosityDebug;
bool CPostEffects::m_bRadiosityBypassTimeCycleIntensityLimit;
bool CPostEffects::m_bDisableAllPostEffect;
bool CPostEffects::m_bSavePhotoFromScript;
RwUInt128* CPostEffects::m_pDmaPkt;
bool CPostEffects::m_bGrainEnable;
int32 CPostEffects::m_grainStrength = 64;
bool CPostEffects::m_bHilightEnable;
int32 CPostEffects::m_hilightStrength = 128;
int32 CPostEffects::m_hilightScale = 3;
int32 CPostEffects::m_hilightOffset = 2;
bool CPostEffects::m_hilightMblur;
int32 CPostEffects::m_waterStrength = 64;
float CPostEffects::m_xoffset = 4.0f;
float CPostEffects::m_yoffset = 24.0f;
float CPostEffects::m_waterSpeed = 0.0015f;
float CPostEffects::m_waterFreq = 0.04f;
CRGBA CPostEffects::m_waterCol = CRGBA(0x40, 0x40, 0x40, 0x40);
bool CPostEffects::m_bWaterDepthDarkness = true;
float CPostEffects::m_fWaterFullDarknessDepth = 90.0f;
float CPostEffects::m_fWaterFXStartUnderWaterness = 0.535f;
bool CPostEffects::m_bRainEnable;
RwRaster* CPostEffects::pRasterFrontBuffer;
bool CPostEffects::m_bColorEnable = true;
int32 CPostEffects::m_defScreenXPosn;
int32 CPostEffects::m_defScreenYPosn;

// ---- file statics (TERAMATI addresses in locked build) ----
namespace {
RwIm2DVertex pe_vertex[4];              // 0xCEA720
uint16 pe_index[6] = {0, 1, 2, 0, 2, 3}; // 0x88ECC2
int32 hpX[180];                         // 0xCEA7C0
int32 hpY[180];                         // 0xCEAA90
int32 hpS[180];                         // 0xCEAD60
float gfFogRadius;                      // 0xCEB030
float gfFogAngle;                       // 0xCEB034
float fDayNightBalanceParamOld;         // 0xCEB038

RwCamera* sceneCamera() { return *reinterpret_cast<RwCamera**>(Scene + 8); }
RwRaster* camRaster() {
    return *reinterpret_cast<RwRaster**>(reinterpret_cast<char*>(sceneCamera()) + 0x80);
}
float recipNearClip() { // camera+0xA8 (nearClip INFERENSI)
    return 1.0f / *reinterpret_cast<float*>(reinterpret_cast<char*>(sceneCamera()) + 0xA8);
}
int32 rsW() { return *reinterpret_cast<int32*>(RsGlobal + 8); }
int32 rsH() { return *reinterpret_cast<int32*>(RsGlobal + 0xC); }
void setState(int32 state, void* value) { ext_RwRenderStateSet(state, value); }
void setStateI(int32 state, intptr_t value) {
    ext_RwRenderStateSet(state, reinterpret_cast<void*>(value));
}
void setVert(RwIm2DVertex& v, float x, float y, float z, uint8 r, uint8 g, uint8 b, uint8 a) {
    v.x = x; v.y = y; v.z = z; v.r = r; v.g = g; v.b = b; v.a = a;
}
// imf quad: positions/colour/z set, rhw+UV left as-is, render 4 verts
void drawImfQuad(float x, float y, float w, float h, uint8 r, uint8 g, uint8 b, uint8 a) {
    auto& q = CPostEffects::ms_imf.quad;
    float z = CPostEffects::ms_imf.screenZ;
    setVert(q[0], x, y, z, r, g, b, a);
    setVert(q[1], x + w, y, z, r, g, b, a);
    setVert(q[2], x, y + h, z, r, g, b, a);
    setVert(q[3], x + w, y + h, z, r, g, b, a);
    ext_RenderPrim(4, q, 4);
}
void copyCamToFront() {
    ext_RwCameraEndUpdate(sceneCamera());
    ext_RwRasterPushContext(CPostEffects::pRasterFrontBuffer);
    ext_RwRasterRenderFast(camRaster(), 0, 0);
    ext_RwRasterPopContext();
    ext_RsCameraBeginUpdate(sceneCamera());
}
float rand01() { return (std::rand() & 0xFFFF) / 65536.0f; } // TERAMATI form
} // namespace

// 0x582A10
void CPostEffects::Save() {
    char buf[0x15C];
    ext_CopyValues(buf, false);
    int32* size = static_cast<int32*>(std::malloc(4));
    *size = 0x15C;
    ext_SaveData(size, 4);
    std::free(size);
    // quirk: malloc + memcpy instead of saving the stack buffer
    void* copy = std::malloc(0x15C);
    std::memcpy(copy, buf, 0x15C);
    ext_SaveData(copy, 0x15C);
    std::free(copy);
}

// 0x5837A8
void CPostEffects::Load() {
    int32 size;
    ext_LoadData(&size, 4); // result ignored (quirk)
    char buf[0x15C];
    ext_LoadData(buf, 0x15C);
    ext_CopyValues(buf, true);
}

// 0x6D68C0
RwRaster* CPostEffects::RasterCreatePostEffects(RwRect rect) {
    return ext_RwRasterCreate(rect.w, rect.h, camRaster()->depth, 5);
}

// 0x6D68E8
void CPostEffects::SetupBackBufferVertex() {
    if (!pRasterFrontBuffer || pRasterFrontBuffer->width != 64 ||
        pRasterFrontBuffer->height != 64) {
        if (pRasterFrontBuffer)
            ext_RwRasterDestroy(pRasterFrontBuffer);
        pRasterFrontBuffer = ext_RwRasterCreate(64, 64, camRaster()->depth, 5);
        if (!pRasterFrontBuffer)
            ext_RwRasterDestroy(nullptr); // quirk: destroy null
    }
    const float uv[4][2] = {{0.0078125f, 0.0078125f}, {0.0078125f, 1.0078125f},
                            {1.0078125f, 1.0078125f}, {1.0078125f, 0.0078125f}};
    const float pos[4][2] = {{0, 0}, {0, 64}, {64, 64}, {64, 0}};
    for (int i = 0; i < 4; i++) {
        pe_vertex[i].x = pos[i][0];
        pe_vertex[i].y = pos[i][1];
        pe_vertex[i].z = ext_RwIm2DGetNearScreenZ();
        pe_vertex[i].rhw = recipNearClip();
        pe_vertex[i].s = uv[i][0];
        pe_vertex[i].t = uv[i][1];
        // colour untouched
    }
    if (pRasterFrontBuffer) {
        ImmediateModeFilterStuffInitialize();
        HeatHazeFXInit();
    }
}

// 0x6D6A3C
void CPostEffects::ImmediateModeFilterStuffInitialize() {
    ms_imf.screenZ = ext_RwIm2DGetNearScreenZ();
    ms_imf.recipCameraZ = recipNearClip();
    ms_imf.pRasterDrawBuffer = pRasterFrontBuffer;
    ms_imf.sizeDrawBufferX = pRasterFrontBuffer->width;
    ms_imf.sizeDrawBufferY = pRasterFrontBuffer->height;
    ms_imf.fFrontBufferU1 = 0.0f;
    ms_imf.fFrontBufferV1 = 0.0f;
    // quirk: strict next power of two (1024 -> 2048)
    auto nextPow2 = [](int32 n) {
        return std::ldexp(1.0f, static_cast<int>(std::log(static_cast<float>(n)) / 0.693147f) + 1);
    };
    ms_imf.fFrontBufferU2 = rsW() / nextPow2(camRaster()->width);
    ms_imf.fFrontBufferV2 = rsH() / nextPow2(camRaster()->height);
    float z = ms_imf.screenZ, rhw = ms_imf.recipCameraZ;
    auto& tri = ms_imf.triangle;
    tri[0].x = 0; tri[0].y = 0; tri[0].s = 0; tri[0].t = 0;
    tri[1].x = 2.0f * ms_imf.sizeDrawBufferX; tri[1].y = 0;
    // TERAMATI batch45 disasm 0x6D6AA0: 64-bit store
    // 0x40000000 at tri[1].s => s = 2.0f, t = 0. (Packed
    // colour 0xFF00C800 stores are at quad[i] colour
    // +0x9C/+0xB8/+0xD4/+0xF0, not here.)
    tri[1].s = 2.0f;
    tri[1].t = 0.0f;
    tri[2].x = 0; tri[2].y = 2.0f * ms_imf.sizeDrawBufferY;
    tri[2].s = 0; tri[2].t = 2.0f;
    ms_imf.uMinTri = 0; ms_imf.uMaxTri = 2.0f;
    ms_imf.vMinTri = 0; ms_imf.vMaxTri = 2.0f;
    for (int i = 0; i < 3; i++) { tri[i].z = z; tri[i].rhw = rhw; }
    // batch46 A/B: quad[4..5] tidak disentuh orig (diff
    // ms_imf @0xFC = quad[4].x pattern utuh vs rev 0).
    for (int i = 0; i < 4; i++) {
        ms_imf.quad[i].x = 0; ms_imf.quad[i].y = 0;
        ms_imf.quad[i].z = z; ms_imf.quad[i].rhw = rhw;
    }
    DrawQuadSetDefaultUVs();
    for (int i = 0; i < 4; i++) { // packed 0xFF00C800 = (0,200,0,255)
        ms_imf.quad[i].r = 0; ms_imf.quad[i].g = 200;
        ms_imf.quad[i].b = 0; ms_imf.quad[i].a = 255;
    }
}

// 0x6D6BC8
void CPostEffects::HeatHazeFXInit() {
    if (m_HeatHazeFXType == m_HeatHazeFXTypeLast)
        return;
    if (static_cast<uint32>(m_HeatHazeFXType) <= 4) {
        static const int32 intensity[5] = {80, 32, 32, 150, 150};
        static const int32 randomShift[5] = {0, 0, 0, 0, 1};
        static const int32 speedMin[5] = {12, 6, 4, 5, 5};
        static const int32 speedMax[5] = {18, 10, 8, 8, 8};
        static const float scanX[5] = {47, 100, 70, 60, 60};
        static const float scanY[5] = {47, 52, 70, 24, 24};
        static const float renderX[5] = {50, 100, 80, 62, 62};
        static const float renderY[5] = {50, 60, 80, 24, 24};
        int t = m_HeatHazeFXType;
        m_HeatHazeFXIntensity = intensity[t];
        m_HeatHazeFXRandomShift = randomShift[t];
        m_HeatHazeFXSpeedMin = speedMin[t];
        m_HeatHazeFXSpeedMax = speedMax[t];
        m_HeatHazeFXScanSizeX = static_cast<int32>(scanX[t] * rsW() / 640.0f);
        m_HeatHazeFXScanSizeY = static_cast<int32>(scanY[t] * rsH() / 448.0f);
        m_HeatHazeFXRenderSizeX = static_cast<int32>(renderX[t] * rsW() / 640.0f);
        m_HeatHazeFXRenderSizeY = static_cast<int32>(renderY[t] * rsH() / 448.0f);
    }
    m_HeatHazeFXTypeLast = m_HeatHazeFXType;
    // pRasterFrontBuffer dereferenced without null check (quirk)
    for (int i = 0; i < 180; i++) {
        hpX[i] = static_cast<int32>(rand01() * (pRasterFrontBuffer->width - m_HeatHazeFXScanSizeX));
        hpY[i] = static_cast<int32>(rand01() * (pRasterFrontBuffer->height - m_HeatHazeFXScanSizeY));
        hpS[i] = m_HeatHazeFXSpeedMin +
                 static_cast<int32>(rand01() * (m_HeatHazeFXSpeedMax - m_HeatHazeFXSpeedMin));
    }
}

// 0x6D6E30
void CPostEffects::Initialise() { SetupBackBufferVertex(); }

// 0x6D6E34
void CPostEffects::Update() {
    m_bRainEnable = ext_CWeatherRain > 0.0f;
    if (!pRasterFrontBuffer)
        SetupBackBufferVertex();
}

// 0x6D6E6C
void CPostEffects::DoScreenModeDependentInitializations() {
    ImmediateModeFilterStuffInitialize();
    HeatHazeFXInit();
}

// 0x6D6E80
void CPostEffects::DrawQuadSetDefaultUVs() {
    auto& q = ms_imf.quad;
    q[0].s = 0; q[0].t = 0;
    q[1].s = 1; q[1].t = 0;
    q[2].s = 0; q[2].t = 1;
    q[3].s = 1; q[3].t = 1;
}

// 0x6D6EA8 / 0x6D6F3C / 0x6D6FC0
void CPostEffects::ImmediateModeRenderStatesStore() {
    ext_RwRenderStateGet(10, &ms_imf.blendSrc);
    ext_RwRenderStateGet(11, &ms_imf.blendDst);
    ext_RwRenderStateGet(14, &ms_imf.bFog);
    ext_RwRenderStateGet(20, &ms_imf.cullMode);
    ext_RwRenderStateGet(6, &ms_imf.bZTest);
    ext_RwRenderStateGet(8, &ms_imf.bZWrite);
    ext_RwRenderStateGet(7, &ms_imf.shadeMode);
    ext_RwRenderStateGet(12, &ms_imf.bVertexAlpha);
    ext_RwRenderStateGet(2, &ms_imf.textureAddress);
    ext_RwRenderStateGet(9, &ms_imf.textureFilter);
}
void CPostEffects::ImmediateModeRenderStatesSet() {
    setStateI(10, 5); setStateI(11, 6); setStateI(14, 0); setStateI(20, 1);
    setStateI(6, 0); setStateI(8, 0); setStateI(7, 2); setStateI(12, 1);
    setStateI(2, 3); setStateI(9, 1);
}
void CPostEffects::ImmediateModeRenderStatesReStore() {
    setStateI(10, static_cast<uint32>(ms_imf.blendSrc));
    setStateI(11, static_cast<uint32>(ms_imf.blendDst));
    // RwBool fields sign-extended, others zero-extended (TERAMATI)
    setStateI(14, static_cast<intptr_t>(ms_imf.bFog));
    setStateI(20, static_cast<uint32>(ms_imf.cullMode));
    setStateI(6, static_cast<intptr_t>(ms_imf.bZTest));
    setStateI(8, static_cast<intptr_t>(ms_imf.bZWrite));
    setStateI(7, static_cast<uint32>(ms_imf.shadeMode));
    setStateI(12, static_cast<intptr_t>(ms_imf.bVertexAlpha));
    setStateI(2, static_cast<uint32>(ms_imf.textureAddress));
    setStateI(9, static_cast<uint32>(ms_imf.textureFilter));
}

// 0x6D7054
void CPostEffects::DrawQuad(float x, float y, float w, float h,
                            uint8 r, uint8 g, uint8 b, uint8 a, RwRaster* raster) {
    setState(1, raster);
    drawImfQuad(x, y, w, h, r, g, b, a);
}

// 0x6D7134 (quirk: quad2 takes (g,h), quad3 takes (e,f))
void CPostEffects::DrawQuadSetUVs(float a, float b, float c, float d,
                                  float e, float f, float g, float h) {
    auto& q = ms_imf.quad;
    q[0].s = a; q[0].t = b;
    q[1].s = c; q[1].t = d;
    q[2].s = g; q[2].t = h;
    q[3].s = e; q[3].t = f;
}

// 0x6D7150
void CPostEffects::DrawQuadSetPixelUVs(float a, float b, float c, float d,
                                       float e, float f, float g, float h) {
    float invX = 1.0f / ms_imf.sizeDrawBufferX;
    float invY = 1.0f / ms_imf.sizeDrawBufferY;
    DrawQuadSetUVs(a * invX, b * invY, c * invX, d * invY,
                   e * invX, f * invY, g * invX, h * invY);
}

// 0x6D71A4
void CPostEffects::Close() {
    if (pRasterFrontBuffer) {
        ext_RwRasterDestroy(pRasterFrontBuffer);
        pRasterFrontBuffer = nullptr;
    }
}

// 0x6D71D4
void CPostEffects::ScriptResetForEffects() {
    m_bNightVision = false;
    m_bInfraredVision = false;
    m_bHeatHazeFX = false;
    m_bDarknessFilter = false;
    m_bCCTV = false;
    ext_m_bWaterFogScript = true;
}

// 0x6D7224
void CPostEffects::ScriptNightVisionSwitch(bool on) {
    if (on) {
        m_bNightVision = true;
        m_bInfraredVision = false;
    } else {
        m_bNightVision = false;
    }
}

// 0x6D7248
void CPostEffects::ScriptInfraredVisionSwitch(bool on) {
    if (on) {
        m_bInfraredVision = true;
        m_bNightVision = false;
    } else {
        m_bInfraredVision = false;
    }
}

// 0x6D726C
void CPostEffects::ScriptHeatHazeFXSwitch(bool on) { m_bHeatHazeFX = on; }

// 0x6D7280
void CPostEffects::ScriptDarknessFilterSwitch(bool on, int32 alpha) {
    m_bDarknessFilter = on;
    if (alpha == -1)
        m_DarknessFilterAlpha = m_DarknessFilterAlphaDefault;
    else
        m_DarknessFilterAlpha = alpha < 0 ? 0 : (alpha > 255 ? 255 : alpha);
}

// 0x6D72C8
void CPostEffects::ScriptCCTVSwitch(bool on) { m_bCCTV = on; }

// 0x6D9064 / 0x6DB118: empty in the binary
void CPostEffects::Grain(int32, bool) {}
void CPostEffects::UnderWaterRippleFadeToFX() {}

// 0x6DB0D8
bool CPostEffects::IsVisionFXActive() {
    return !m_bInCutscene && (m_bNightVision || m_bInfraredVision);
}

// 0x6DADC0
void CPostEffects::NightVisionSetLights() {
    if (m_bNightVision && !m_bInCutscene)
        ext_SetLightsNV();
}

// 0x6DAF3C
void CPostEffects::InfraredVisionSetLightsForHeatObjects() {
    if (m_bInfraredVision && !m_bInCutscene)
        ext_SetLightsIRHeat();
}

// 0x6DB020
void CPostEffects::InfraredVisionRestoreLightsForHeatObjects() {
    if (m_bInfraredVision && !m_bInCutscene)
        ext_RestoreLightsIRHeat();
}

// 0x6DB048
void CPostEffects::InfraredVisionSetLightsForDefaultObjects() {
    if (m_bInfraredVision && !m_bInCutscene)
        ext_SetLightsIRDefault();
}

// 0x6DAF64
void CPostEffects::InfraredVisionStoreAndSetLightsForHeatObjects(CPed* ped) {
    if (!m_bInfraredVision || m_bInCutscene)
        return;
    RwRGBAReal saved = m_fInfraredVisionHeatObjectCol;
    char* p = reinterpret_cast<char*>(ped);
    // ped+0x54C == 55: meaning INFERENSI (dead/dying state?)
    if (*reinterpret_cast<int32*>(p + 0x54C) == 0x37) {
        m_fInfraredVisionHeatObjectCol.green = 0.0f;
        float d = std::fabs(static_cast<float>(static_cast<int32>(ext_m_snTimeInMilliseconds) -
                                               *reinterpret_cast<int32*>(p + 0x92C))) /
                  10000.0f;
        float red = m_fInfraredVisionHeatObjectCol.red - d;
        m_fInfraredVisionHeatObjectCol.red = red < 0.0f ? 0.0f : red;
        float blue = m_fInfraredVisionHeatObjectCol.blue + d;
        m_fInfraredVisionHeatObjectCol.blue = blue > 1.0f ? 1.0f : blue;
    }
    ext_StoreSetLightsIRHeat();
    m_fInfraredVisionHeatObjectCol = saved;
}

// 0x6DB070
void CPostEffects::FilterFX_StoreAndSetDayNightBalance() {
    if (m_bInCutscene)
        return;
    fDayNightBalanceParamOld = ext_m_fDNBalanceParam;
    ext_m_fDNBalanceParam = m_VisionFXDayNightBalance;
}

// 0x6DB0AC
void CPostEffects::FilterFX_RestoreDayNightBalance() {
    if (m_bInCutscene)
        return;
    ext_m_fDNBalanceParam = fDayNightBalanceParamOld;
}

// 0x6D82C8
void CPostEffects::ColourFilter(RwRGBA col1, RwRGBA col2) {
    setStateI(9, 1); setStateI(14, 0); setStateI(6, 0); setStateI(8, 0);
    setState(1, pRasterFrontBuffer);
    setStateI(12, 1); setStateI(10, 5); setStateI(11, 2);
    for (int pass = 0; pass < 2; pass++) {
        RwRGBA col = pass == 0 ? col1 : col2;
        for (int i = 0; i < 4; i++) {
            pe_vertex[i].r = col.r; pe_vertex[i].g = col.g;
            pe_vertex[i].b = col.b; pe_vertex[i].a = col.a;
        }
        ext_RenderIndexed(3, pe_vertex, 4, pe_index, 6);
    }
    setStateI(9, 2); setStateI(6, 1); setStateI(8, 1);
    setState(1, nullptr);
    setStateI(10, 5); setStateI(11, 6);
}

// 0x6DADE8 (quirk: raster argument ignored, front buffer used)
void CPostEffects::SetFilterMainColour(RwRaster*, RwRGBA col) {
    setStateI(9, 1); setStateI(14, 0); setStateI(6, 0); setStateI(8, 0);
    setState(1, pRasterFrontBuffer);
    setStateI(12, 1); setStateI(10, 2); setStateI(11, 7);
    for (int i = 0; i < 4; i++) {
        pe_vertex[i].r = col.r; pe_vertex[i].g = col.g;
        pe_vertex[i].b = col.b; pe_vertex[i].a = col.a;
    }
    ext_RenderIndexed(3, pe_vertex, 4, pe_index, 6);
    setStateI(14, 0); setStateI(6, 1); setStateI(8, 1);
    setState(1, nullptr);
    setStateI(12, 0); setStateI(10, 5); setStateI(11, 6);
}

// 0x6D848C
void CPostEffects::DarknessFilter(int32 alpha) {
    ImmediateModeRenderStatesStore();
    ImmediateModeRenderStatesSet();
    setState(1, nullptr);
    drawImfQuad(0, 0, static_cast<float>(rsW()), static_cast<float>(rsH()),
                0, 0, 0, static_cast<uint8>(alpha));
    ImmediateModeRenderStatesReStore();
}

// 0x6D8EC8 (colour argument unused in the binary)
void CPostEffects::NightVision(RwRGBA) {
    if (m_fNightVisionSwitchOnFXCount > 0.0f) {
        float count = m_fNightVisionSwitchOnFXCount - ext_ms_fTimeStep;
        m_fNightVisionSwitchOnFXCount = count < 0.0f ? 0.0f : count;
        ImmediateModeRenderStatesStore();
        ImmediateModeRenderStatesSet();
        setStateI(10, 2); setStateI(11, 2);
        for (int i = 0; i < static_cast<int>(m_fNightVisionSwitchOnFXCount); i++) {
            setState(1, ms_imf.pRasterDrawBuffer);
            drawImfQuad(0, 0, static_cast<float>(ms_imf.sizeDrawBufferX),
                        static_cast<float>(ms_imf.sizeDrawBufferY), 8, 8, 8, 255);
        }
        ImmediateModeRenderStatesReStore();
    }
    ImmediateModeRenderStatesStore();
    ImmediateModeRenderStatesSet();
    setStateI(10, 1); setStateI(11, 3);
    setState(1, nullptr);
    drawImfQuad(0, 0, static_cast<float>(rsW()), static_cast<float>(rsH()),
                32, 255, 32, 255);
    ImmediateModeRenderStatesReStore();
}

// 0x6D9068
void CPostEffects::InfraredVision(RwRGBA col1, RwRGBA col2) {
    ImmediateModeRenderStatesStore();
    ImmediateModeRenderStatesSet();
    setStateI(10, 2); setStateI(11, 2);
    float radius = m_fInfraredVisionFilterRadius * 100.0f;
    for (int i = 1; i <= 4; i++) {
        float off = radius * i;
        auto& q = ms_imf.quad;
        q[0].s = ms_imf.fFrontBufferU1; q[0].t = ms_imf.fFrontBufferV1;
        q[1].s = ms_imf.fFrontBufferU2; q[1].t = ms_imf.fFrontBufferV1;
        q[2].s = ms_imf.fFrontBufferU1; q[2].t = ms_imf.fFrontBufferV2;
        q[3].s = ms_imf.fFrontBufferU2; q[3].t = ms_imf.fFrontBufferV2;
        setState(1, ms_imf.pRasterDrawBuffer);
        drawImfQuad(-off, -off, rsW() + 2.0f * off, rsH() + 2.0f * off,
                    col1.r, col1.g, col1.b, 255);
    }
    DrawQuadSetDefaultUVs();
    setStateI(10, 1); setStateI(11, 3);
    setState(1, nullptr);
    drawImfQuad(0, 0, static_cast<float>(rsW()), static_cast<float>(rsH()),
                255, 64, 255, 255);
    ImmediateModeRenderStatesReStore();
    // quirk: original passes leftover x0 as raster; it is ignored
    SetFilterMainColour(nullptr, col2);
}

// 0x6DA0B4
void CPostEffects::CCTV() {
    setStateI(2, 3);
    copyCamToFront();
    int32 stripH = static_cast<int32>(2.0f * rsH() / 448.0f);
    int32 step = 2 * stripH;
    int32 count = rsH() / step;
    setStateI(9, 1); setStateI(14, 0); setStateI(6, 1); setStateI(8, 0);
    setState(1, pRasterFrontBuffer);
    setStateI(12, 1); setStateI(10, 5); setStateI(11, 6);
    // quirk: states set before Store, so ReStore restores these
    ImmediateModeRenderStatesStore();
    ImmediateModeRenderStatesSet();
    for (int i = 0; i < count; i++) {
        setState(1, pRasterFrontBuffer);
        drawImfQuad(0, static_cast<float>(i * step), static_cast<float>(rsW()),
                    static_cast<float>(stripH), m_CCTVcol.r, m_CCTVcol.g, m_CCTVcol.b, 255);
    }
    ImmediateModeRenderStatesReStore();
}

// 0x6D7EDC
void CPostEffects::Fog() {
    // cloud texture pointer at ms_vc+0x1518 (meaning INFERENSI)
    void* cloudTex = **reinterpret_cast<void***>(ext_CCloudsMsVc + 0x1518);
    ImmediateModeRenderStatesStore();
    ImmediateModeRenderStatesSet();
    setStateI(9, 2);
    float W = static_cast<float>(rsW()), H = static_cast<float>(rsH());
    float cx = W / 2.0f, cy = H / 2.0f;
    float qw = W / 1.5f, qh = H / 1.5f;
    float* vel = ext_FindPlayerSpeed(-1);
    float speed = std::sqrt(vel[0] * vel[0] + vel[1] * vel[1] + vel[2] * vel[2]);
    if (speed > 0.06f) {
        gfFogRadius += 0.25f * ext_ms_fTimeStep;
        if (gfFogRadius > 160.0f)
            gfFogRadius = 160.0f;
    } else {
        gfFogRadius -= 0.25f * ext_ms_fTimeStep;
        if (gfFogRadius < 0.0f)
            gfFogRadius = 0.0f;
    }
    // colour: low bytes of uint16s at m_CurrentColours+0x2A/2C/2E
    uint8 r = static_cast<uint8>(*reinterpret_cast<uint16*>(ext_m_CurrentColours + 0x2A));
    uint8 g = static_cast<uint8>(*reinterpret_cast<uint16*>(ext_m_CurrentColours + 0x2C));
    uint8 b = static_cast<uint8>(*reinterpret_cast<uint16*>(ext_m_CurrentColours + 0x2E));
    const float piOver180 = 3.14159265f / 180.0f;
    for (int i = 0; i < 10; i++) {
        float angle = (i * 36.0f + gfFogAngle) * piOver180;
        float x = cx + (W / 4.0f + gfFogRadius) * std::cos(angle) - qw / 2.0f;
        float y = cy + (H / 4.0f + gfFogRadius) * std::sin(angle) - qh / 2.0f;
        setState(1, cloudTex);
        drawImfQuad(x, y, qw, qh, r, g, b, 11);
    }
    for (int i = 0; i < 10; i++) {
        // asymmetry TERAMATI: negative angle, H/4 for x, 0.7*cy for y
        float angle = (i * 36.0f + gfFogAngle) * -piOver180;
        float x = cx + (H / 4.0f + gfFogRadius) * std::cos(angle) - qw / 2.0f;
        float y = cy + (0.7f * cy + gfFogRadius) * std::sin(angle) - qh / 2.0f;
        setState(1, cloudTex);
        drawImfQuad(x, y, qw, qh, r, g, b, 11);
    }
    gfFogAngle += ext_ms_fTimeStep / 6.0f;
    ImmediateModeRenderStatesReStore();
}

// 0x6D8548 (arg names INFERENSI from the Render call site)
void CPostEffects::Radiosity(int32 intensityLimit, int32 filterPasses,
                             int32 renderPasses, int32 intensity) {
    setStateI(9, 1); setStateI(14, 0); setStateI(6, 1); setStateI(8, 0);
    setState(1, pRasterFrontBuffer);
    setStateI(12, 0); setStateI(10, 5); setStateI(11, 6);
    RwIm2DVertex* verts =
        reinterpret_cast<RwIm2DVertex*>(TempVertexBuffer + 0x12000);
    TempBufferVerticesStored = 0;
    float rhw = recipNearClip();
    auto put = [&](float x, float y, float s, float t, bool colour,
                   uint8 r, uint8 g, uint8 b, uint8 a) {
        RwIm2DVertex& v = verts[TempBufferVerticesStored];
        v.x = x; v.y = y; v.z = 0.0f; v.rhw = rhw; v.s = s; v.t = t;
        if (colour) { v.r = r; v.g = g; v.b = b; v.a = a; }
        TempBufferVerticesStored++;
    };
    // first pair installed but stored reset to 0 (quirk): the
    // filter loop below overwrites them
    put(0, 0, 0, 0, false, 0, 0, 0, 0);
    put(m_bRadiosityStripCopyMode ? static_cast<float>(rsW())
                                  : static_cast<float>(m_RadiosityPixelsX),
        m_bRadiosityStripCopyMode ? static_cast<float>(rsH())
                                  : static_cast<float>(m_RadiosityPixelsY),
        1.0f, 1.0f, false, 0, 0, 0, 0);
    TempBufferVerticesStored = 0;
    setStateI(6, 1);
    int32 pixelsX = m_RadiosityPixelsX, pixelsY = m_RadiosityPixelsY;
    if (filterPasses >= 1) {
        setStateI(9, 2);
        for (int i = 0; i < filterPasses; i++) {
            put(0, 0,
                static_cast<float>(m_RadiosityFilterUCorrection) / pRasterFrontBuffer->width,
                static_cast<float>(m_RadiosityFilterVCorrection) / pRasterFrontBuffer->height,
                true, 255, 255, 255, 255);
            put(pixelsX / 2.0f + 1.0f, pixelsY / 2.0f + 1.0f,
                static_cast<float>(pixelsX) / pRasterFrontBuffer->width,
                static_cast<float>(pixelsY) / pRasterFrontBuffer->height,
                true, 255, 255, 255, 255);
            pixelsX /= 2;
            pixelsY /= 2;
        }
    }
    setStateI(10, 5); setStateI(11, 6);
    int32 storedBefore = TempBufferVerticesStored;
    // UVs of this pair untouched (quirk)
    {
        RwIm2DVertex& v0 = verts[TempBufferVerticesStored];
        v0.x = 0; v0.y = 0; v0.z = 0; v0.rhw = rhw;
        v0.r = v0.g = v0.b = static_cast<uint8>(intensityLimit); v0.a = 128;
        TempBufferVerticesStored++;
        RwIm2DVertex& v1 = verts[TempBufferVerticesStored];
        v1.x = pixelsX + 1.0f; v1.y = pixelsY + 1.0f; v1.z = 0; v1.rhw = rhw;
        v1.r = v1.g = v1.b = static_cast<uint8>(intensityLimit); v1.a = 128;
        TempBufferVerticesStored++;
    }
    if (renderPasses >= 1) {
        if (storedBefore >= 1)
            ext_RenderPrim(4, verts, storedBefore);
        setStateI(9, m_bRadiosityLinearFilter ? 2 : 3);
        TempBufferVerticesStored = 0;
        for (int i = 0; i < renderPasses; i++) {
            uint8 c, a;
            if (m_bRadiosityStripCopyMode) {
                c = 0; a = static_cast<uint8>(intensity);
            } else {
                c = m_bRadiosityDebug ? 255 : 0;
                a = static_cast<uint8>(m_bRadiosityDebug ? ~intensity : intensity);
            }
            put(0, 0, 0, 0, true, c, c, c, a);
            put(static_cast<float>(rsW()), static_cast<float>(rsH()),
                static_cast<float>(pixelsX) / pRasterFrontBuffer->width,
                static_cast<float>(pixelsY) / pRasterFrontBuffer->height,
                true, c, c, c, a);
        }
        if (TempBufferVerticesStored >= 3)
            ext_RenderPrim(4, verts, TempBufferVerticesStored);
    }
    setStateI(14, 0); setStateI(6, 1); setStateI(8, 1);
    setState(1, nullptr);
    setStateI(12, 0); setStateI(10, 5); setStateI(11, 6);
    TempBufferVerticesStored = 0;
}

// 0x6D8B00
void CPostEffects::SpeedFX(float speed) {
    // FX_SPEED_VARS: 7 x {float threshold; int passes; int w9; int jitter}
    struct SpeedVar { float threshold; int32 passes; int32 w9; int32 jitter; };
    const SpeedVar* vars = reinterpret_cast<const SpeedVar*>(FX_SPEED_VARS);
    int idx = -1;
    for (int i = 6; i >= 0; i--) {
        if (vars[i].threshold <= speed) { idx = i; break; }
    }
    if (idx < 0)
        return;
    int32 camMode = *reinterpret_cast<int32*>(
        TheCamera + TheCamera[0x5F] * 0x228 + 0x198);
    int32 jitterAmt, uvScale;
    if (static_cast<uint32>(camMode - 1) < 2) {
        jitterAmt = 0;
        uvScale = (vars[idx].w9 + (vars[idx].w9 < 0 ? 1 : 0)) / 2;
    } else {
        jitterAmt = vars[idx].jitter;
        uvScale = vars[idx].w9;
    }
    int32 passes = vars[idx].passes;
    if (passes - 1 < 0)
        return;
    ImmediateModeRenderStatesStore();
    ImmediateModeRenderStatesSet();
    float jitterX = 0, jitterY = 0;
    if (jitterAmt >= 1) {
        // signed rand scaled by 1/2^31 (TERAMATI)
        auto srand01 = [] {
            return static_cast<float>(static_cast<int32>(std::rand())) *
                   (1.0f / 2147483648.0f);
        };
        jitterX = srand01() * ms_imf.fFrontBufferU2 * (jitterAmt / 250.0f);
        jitterY = srand01() * ms_imf.fFrontBufferV2 * (jitterAmt / 250.0f);
    }
    float du = ms_imf.fFrontBufferU2 * uvScale / 400.0f;
    float dv = ms_imf.fFrontBufferV2 * uvScale / 400.0f;
    // UV offset state machine reproduced literally (TERAMATI);
    // intent BELUM TERBUKTI. h starts at 400.0 (quirk).
    float a = du, c = -du, g = -du, e = du;
    float b = dv, d = dv, f = -dv, h = 400.0f;
    float accA = 0.0f;
    for (int pass = 0; pass < passes; pass++) {
        float ua = a, uc = c, ug = g, ue = e;
        float ub = b, ud = d, uf = f, uh = h;
        float jx = jitterX, jy = jitterY;
        if (camMode == 1) { uc = 0; ug = 0; }
        if (camMode == 2) { ua = 0; ue = 0; }
        if (camMode == 1 || camMode == 2) { ub = ud = uf = uh = 0; jx = jy = 0; }
        auto& q = ms_imf.quad;
        q[0].s = ms_imf.fFrontBufferU1 + ua + jx;
        q[0].t = ms_imf.fFrontBufferV1 + ub + jy;
        q[1].s = ms_imf.fFrontBufferU2 + uc - jx;
        q[1].t = ms_imf.fFrontBufferV1 + ud + jy;
        q[2].s = ms_imf.fFrontBufferU1 + ue + jx;
        q[2].t = ms_imf.fFrontBufferV2 + uf - jx; // jitterX in V (quirk)
        q[3].s = ms_imf.fFrontBufferU2 + ug - jx;
        q[3].t = ms_imf.fFrontBufferV2 + uh - jy;
        setState(1, pRasterFrontBuffer);
        drawImfQuad(0, 0, static_cast<float>(rsW()), static_cast<float>(rsH()),
                    255, 255, 255, static_cast<uint8>(m_SpeedFXAlpha));
        accA += ua;
        a = accA;
        c -= du; g -= du; e += du;
        b += dv; d += dv; f -= dv; h -= dv;
    }
    DrawQuadSetDefaultUVs();
    ImmediateModeRenderStatesReStore();
}

// 0x6D9284
void CPostEffects::HeatHazeFX(float intensity, bool maskMode) {
    int32 depth = camRaster()->depth;
    if (maskMode) {
        RwRGBA clear = {0, 0, 0, 0};
        ext_RwCameraClear(sceneCamera(), &clear, 2);
        ImmediateModeRenderStatesStore();
        ImmediateModeRenderStatesSet();
        setStateI(10, 5); setStateI(11, 2);
        if (depth != 16) { // stencil states, names BELUM TERBUKTI
            setStateI(21, 1); setStateI(22, 1); setStateI(23, 1);
            setStateI(24, 3); setStateI(26, 0); setStateI(25, 8);
        }
        setState(1, nullptr);
        drawImfQuad(0, 0, static_cast<float>(rsW()), static_cast<float>(rsH()),
                    0, 0, 0, 255);
        if (depth != 16)
            setStateI(26, 1);
        RwCamera* rwCam = *reinterpret_cast<RwCamera**>(TheCamera + 0x930);
        ext_FxRender(g_fx, rwCam, 1);
        ImmediateModeRenderStatesReStore();
    } else {
        m_bHeatHazeMaskModeTest = false;
    }
    float clamped = intensity < 0.0f ? 0.0f : (intensity > 1.0f ? 1.0f : intensity);
    int32 alpha = static_cast<int32>(clamped * m_HeatHazeFXIntensity);
    HeatHazeFXInit();
    setStateI(2, 3);
    copyCamToFront();
    TempBufferVerticesStored = 0;
    TempBufferIndicesStored = 0;
    setStateI(14, 0); setStateI(12, 1);
    TempBufferVerticesStored = 0;
    if (depth != 16) {
        setStateI(24, 1); setStateI(26, 1); setStateI(25, 3);
    }
    setStateI(6, 0); setStateI(8, 0);
    setState(1, pRasterFrontBuffer);
    setStateI(9, 2); setStateI(10, 5); setStateI(11, 6);
    RwIm2DVertex* verts =
        reinterpret_cast<RwIm2DVertex*>(TempVertexBuffer + 0x12000);
    float z = ext_RwIm2DGetNearScreenZ();
    float rhw = recipNearClip();
    int32 frontW = pRasterFrontBuffer->width;
    int32 frontH = pRasterFrontBuffer->height;
    auto pushVert = [&](float x, float y, float s, float t,
                        uint8 r, uint8 g, uint8 b) {
        RwIm2DVertex& v = verts[TempBufferVerticesStored++];
        v.x = x; v.y = y; v.z = z; v.rhw = rhw; v.s = s; v.t = t;
        v.r = r; v.g = g; v.b = b; v.a = static_cast<uint8>(alpha);
    };
    auto pushQuadIndices = [&](int32 base) {
        const uint16 idx[6] = {0, 2, 1, 1, 2, 3};
        for (int i = 0; i < 6; i++)
            TempBufferRenderIndexList[TempBufferIndicesStored++] =
                static_cast<uint16>(base + idx[i]);
    };
    if (m_bHeatHazeMaskModeTest) {
        int32 base = TempBufferVerticesStored;
        // UVs untouched in this branch (quirk)
        pushVert(0, 0, verts[base].s, verts[base].t, 255, 255, 0);
        pushVert(static_cast<float>(frontW), 0, verts[base + 1].s, verts[base + 1].t, 255, 255, 0);
        pushVert(0, static_cast<float>(frontH), verts[base + 2].s, verts[base + 2].t, 255, 255, 0);
        pushVert(static_cast<float>(frontW), static_cast<float>(frontH),
                 verts[base + 3].s, verts[base + 3].t, 255, 255, 0);
        pushQuadIndices(base);
    } else {
        int32 dx = (m_HeatHazeFXRenderSizeX - m_HeatHazeFXScanSizeX) / 2;
        int32 dy = (m_HeatHazeFXRenderSizeY - m_HeatHazeFXScanSizeY) / 2;
        for (int i = 0; i < 180; i++) {
            int32 sx = hpX[i] - dx;
            int32 sy = hpY[i] - dy;
            if (m_HeatHazeFXRandomShift >= 1) {
                int32 shift = m_HeatHazeFXRandomShift;
                sx += -shift + static_cast<int32>(rand01() * 2 * shift);
                shift = m_HeatHazeFXRandomShift; // re-read (TERAMATI)
                sy += -shift + static_cast<int32>(rand01() * 2 * shift);
            }
            int32 cx0 = sx < 0 ? 0 : (sx > frontW - m_HeatHazeFXRenderSizeX
                                           ? frontW - m_HeatHazeFXRenderSizeX : sx);
            int32 cy0 = sy < 0 ? 0 : (sy > frontH - m_HeatHazeFXRenderSizeY
                                           ? frontH - m_HeatHazeFXRenderSizeY : sy);
            int32 uvNumX = hpX[i] + (sx < 0 ? dx : 0) +
                           ((sx > 0 ? sx : 0) > frontW - m_HeatHazeFXRenderSizeX ? -dx : 0);
            int32 uvNumY = hpY[i] + (sy < 0 ? dy : 0) +
                           ((sy > 0 ? sy : 0) > frontH - m_HeatHazeFXRenderSizeY ? -dy : 0);
            int32 base = TempBufferVerticesStored;
            float u0 = static_cast<float>(uvNumX) / frontW;
            float u1 = static_cast<float>(uvNumX + m_HeatHazeFXScanSizeX) / frontW;
            float v0 = static_cast<float>(uvNumY) / frontH;
            float v1 = static_cast<float>(uvNumY + m_HeatHazeFXScanSizeY) / frontH;
            pushVert(static_cast<float>(cx0), static_cast<float>(cy0), u0, v0, 255, 255, 255);
            pushVert(static_cast<float>(cx0 + m_HeatHazeFXRenderSizeX),
                     static_cast<float>(cy0), u1, v0, 255, 255, 255);
            pushVert(static_cast<float>(cx0),
                     static_cast<float>(cy0 + m_HeatHazeFXRenderSizeY), u0, v1, 255, 255, 255);
            pushVert(static_cast<float>(cx0 + m_HeatHazeFXRenderSizeX),
                     static_cast<float>(cy0 + m_HeatHazeFXRenderSizeY), u1, v1, 255, 255, 255);
            pushQuadIndices(base);
            hpY[i] -= static_cast<int32>(0.5f * ext_ms_fTimeStep * hpS[i]);
            if (hpY[i] < 0) {
                hpX[i] = static_cast<int32>(rand01() * (frontW - m_HeatHazeFXScanSizeX));
                hpY[i] = frontH - m_HeatHazeFXScanSizeY;
                hpS[i] = m_HeatHazeFXSpeedMin +
                         static_cast<int32>(rand01() *
                                            (m_HeatHazeFXSpeedMax - m_HeatHazeFXSpeedMin));
            }
        }
    }
    setState(1, pRasterFrontBuffer);
    if (TempBufferVerticesStored != 0)
        ext_RenderIndexedBugfix(3, verts, TempBufferVerticesStored,
                                TempBufferRenderIndexList, TempBufferIndicesStored);
    TempBufferVerticesStored = 0;
    setStateI(14, 0); setStateI(6, 1); setStateI(8, 1);
    setState(1, nullptr);
    setStateI(12, 0); setStateI(10, 5); setStateI(11, 6);
    if (depth != 16)
        setStateI(21, 0);
}

// 0x6D9D54 (int argument unused)
void CPostEffects::UnderWaterRipple(RwRGBA col, float xoff, float ystep,
                                    int32, float speed, float freq) {
    ext_RwCameraEndUpdate(sceneCamera());
    ext_RsCameraBeginUpdate(sceneCamera());
    TempBufferVerticesStored = 0;
    TempBufferIndicesStored = 0;
    ImmediateModeRenderStatesStore();
    ImmediateModeRenderStatesSet();
    setState(1, pRasterFrontBuffer);
    RwIm2DVertex* verts =
        reinterpret_cast<RwIm2DVertex*>(TempVertexBuffer + 0x12000);
    float z = ext_RwIm2DGetNearScreenZ();
    float rhw = recipNearClip();
    int32 frontW = pRasterFrontBuffer->width;
    int32 frontH = pRasterFrontBuffer->height;
    float time = static_cast<float>(ext_m_snTimeInMilliseconds);
    auto pushPair = [&](float y, float shift) {
        RwIm2DVertex& v0 = verts[TempBufferVerticesStored++];
        v0.x = 0; v0.y = y; v0.z = z; v0.rhw = rhw;
        v0.r = col.r; v0.g = col.g; v0.b = col.b; v0.a = 255;
        v0.s = (shift + xoff) / frontW;
        v0.t = y / frontH;
        RwIm2DVertex& v1 = verts[TempBufferVerticesStored++];
        v1.x = frontW + 2.0f * xoff; v1.y = y; v1.z = z; v1.rhw = rhw;
        v1.r = col.r; v1.g = col.g; v1.b = col.b; v1.a = 255;
        v1.s = (shift + frontW - xoff) / frontW;
        v1.t = y / frontH;
    };
    float y = 0.0f;
    if (frontH >= 1) {
        for (;;) {
            float shift = std::sin(y * freq + time * speed) * xoff;
            pushPair(y, shift);
            y += ystep;
            if (!(frontH > static_cast<int32>(y)))
                break;
        }
    }
    int32 storedBefore = TempBufferVerticesStored;
    float lastY = static_cast<float>(static_cast<int32>(y));
    if (frontH < 1)
        lastY = 0.0f;
    // quirk: final strip shift is sin(...) without * xoff
    float shift = std::sin(lastY * freq + time * speed);
    pushPair(lastY, shift);
    if (storedBefore >= 1)
        ext_RenderPrim(4, verts, TempBufferVerticesStored);
    ImmediateModeRenderStatesReStore();
}

namespace {
// Shared Render/MobileRender colour computation (TERAMATI in both).
// col1 from m_CurrentColours+0x78, col2 from +0x88 (floats, trunc).
void computeColours(CRGBA& col1, CRGBA& col2, float& extraMultiplierLocal) {
    auto tcFloat = [](int off) {
        return *reinterpret_cast<float*>(ext_m_CurrentColours + off);
    };
    col1 = CRGBA(static_cast<uint8>(static_cast<int32>(tcFloat(0x78))),
                 static_cast<uint8>(static_cast<int32>(tcFloat(0x7C))),
                 static_cast<uint8>(static_cast<int32>(tcFloat(0x80))),
                 static_cast<uint8>(static_cast<int32>(tcFloat(0x84))));
    col2 = CRGBA(static_cast<uint8>(static_cast<int32>(tcFloat(0x88))),
                 static_cast<uint8>(static_cast<int32>(tcFloat(0x8C))),
                 static_cast<uint8>(static_cast<int32>(tcFloat(0x90))),
                 static_cast<uint8>(static_cast<int32>(tcFloat(0x94))));
    if (CPostEffects::m_bNightVision) {
        col1.r = col1.g = col1.b = 64;
        col2.r = col2.g = col2.b = 64;
    }
    if (CPostEffects::m_bInfraredVision) {
        col1.r = col1.g = col1.b = 64;
        col2.r = col2.g = col2.b = 64;
    }
    col1.r = static_cast<uint8>(static_cast<int32>(col1.r * gfLaRiotsLightMult));
    col1.g = static_cast<uint8>(static_cast<int32>(col1.g * gfLaRiotsLightMult));
    col1.b = static_cast<uint8>(static_cast<int32>(col1.b * gfLaRiotsLightMult));
    float extra = 1.0f;
    if (ext_FindPlayerPed(-1)) {
        float step = CPostEffects::SCREEN_EXTRA_MULT_CHANGE_RATE * ext_ms_fTimeStep;
        float lighting = ext_GetLightingFromCol(ext_FindPlayerPed(-1), false);
        float diff = lighting - extraMultiplierLocal;
        // second call result is what gets stored (TERAMATI)
        lighting = ext_GetLightingFromCol(ext_FindPlayerPed(-1), false);
        if (std::fabs(diff) >= step) {
            // quirk: diff compared against extraMultiplierLocal
            extraMultiplierLocal += (diff > extraMultiplierLocal) ? step : -step;
        } else {
            extraMultiplierLocal = lighting;
        }
        if (extraMultiplierLocal > CPostEffects::SCREEN_EXTRA_MULT_BASE_CAP)
            extraMultiplierLocal = CPostEffects::SCREEN_EXTRA_MULT_BASE_CAP;
        extra = 1.0f + CPostEffects::SCREEN_EXTRA_MULT_BASE_MULT *
                           (1.0f - extraMultiplierLocal /
                                       CPostEffects::SCREEN_EXTRA_MULT_BASE_CAP);
    }
    auto scale = [](uint8 v, float mult) {
        float f = v * mult;
        f = f < 0.0f ? 0.0f : (f > 255.0f ? 255.0f : f);
        return static_cast<uint8>(static_cast<int32>(f));
    };
    float m1 = extra * CPostEffects::m_colour1Multiplier;
    col1.r = scale(col1.r, m1); col1.g = scale(col1.g, m1); col1.b = scale(col1.b, m1);
    float m2 = extra * CPostEffects::m_colour2Multiplier;
    col2.r = scale(col2.r, m2); col2.g = scale(col2.g, m2); col2.b = scale(col2.b, m2);
}
} // namespace

// 0x6D72DC
void CPostEffects::Render() {
    if (m_bDisableAllPostEffect)
        return;
    setStateI(2, 3);
    copyCamToFront();
    static float extraMultiplierLocal = SCREEN_EXTRA_MULT_BASE_CAP;
    static bool done_wait_one_frame;
    static float gfWaterGreen;
    static int32 currentStrength;
    static bool m_SavePhotoInGalleryLocal; // DWARF m_SavePhotoInGallery
    if (m_bFog)
        Fog();
    CRGBA col1, col2;
    computeColours(col1, col2, extraMultiplierLocal);
    if (m_bColorEnable)
        ColourFilter({col2.r, col2.g, col2.b, col2.a},
                     {col1.r, col1.g, col1.b, col1.a});
    if (m_bDarknessFilter && !m_bNightVision && !m_bInfraredVision) {
        // inlined DarknessFilter; alpha read as uint8 (quirk)
        DarknessFilter(static_cast<uint8>(m_DarknessFilterAlpha));
        Radiosity(m_DarknessFilterRadiosityIntensityLimit, 0, 2, 255);
    }
    if (m_bSpeedFXTestMode)
        m_fSpeedFXManualSpeedCurrentFrame = 1.0f;
    if (m_bSpeedFX && m_bSpeedFXUserFlag && m_bSpeedFXUserFlagCurrentFrame) {
        char* veh = static_cast<char*>(ext_FindPlayerVehicle(-1, false));
        if (m_fSpeedFXManualSpeedCurrentFrame != 0.0f) {
            SpeedFX(m_fSpeedFXManualSpeedCurrentFrame);
        } else if (veh && static_cast<uint32>(*reinterpret_cast<int32*>(veh + 0x738) - 3) >= 4 &&
                   *reinterpret_cast<int32*>(veh + 0x738) == 0 && (veh[0x4BA] & 8) &&
                   *reinterpret_cast<float*>(veh + 0xAC0) < 0.0f &&
                   [&] {
                       float* vel = reinterpret_cast<float*>(veh + 0x68);
                       float* mat = *reinterpret_cast<float**>(veh + 0x18);
                       float dot = vel[0] * mat[4] + vel[1] * mat[5] + vel[2] * mat[6];
                       if (dot <= 0.2f)
                           return false;
                       float manual = 2.0f * dot +
                                      *reinterpret_cast<float*>(veh + 0x608) * 2.0f * dot;
                       manual = manual < 0.0f ? 0.0f : (manual > 1.0f ? 1.0f : manual);
                       m_fSpeedFXManualSpeedCurrentFrame = manual;
                       SpeedFX(manual);
                       return true;
                   }()) {
            // vehicle path handled above; nothing else
        } else if (!ext_ms_running) {
            float* vel = ext_FindPlayerSpeed(-1);
            SpeedFX(std::sqrt(vel[0] * vel[0] + vel[1] * vel[1] + vel[2] * vel[2]));
        }
    }
    m_fSpeedFXManualSpeedCurrentFrame = 0.0f;
    m_bSpeedFXUserFlagCurrentFrame = true;
    m_bInCutscene = ext_ms_running || ext_ms_cutsceneProcessing;
    if (m_bNightVision && !m_bInCutscene)
        NightVision({col1.r, col1.g, col1.b, col1.a}); // arg unused
    if (!m_bNightVision)
        m_fNightVisionSwitchOnFXCount = m_fNightVisionSwitchOnFXTime;
    if (m_bInfraredVision && !m_bInCutscene)
        InfraredVision({m_InfraredVisionCol.r, m_InfraredVisionCol.g,
                        m_InfraredVisionCol.b, m_InfraredVisionCol.a},
                       {m_InfraredVisionMainCol.r, m_InfraredVisionMainCol.g,
                        m_InfraredVisionMainCol.b, m_InfraredVisionMainCol.a});
    if (m_bRadiosity && !m_bDarknessFilter) {
        int32 limit = m_bRadiosityBypassTimeCycleIntensityLimit
                          ? m_RadiosityIntensityLimit
                          : *reinterpret_cast<int32*>(ext_m_CurrentColours + 0x9C);
        Radiosity(limit, m_RadiosityFilterPasses, m_RadiosityRenderPasses,
                  m_RadiosityIntensity);
    }
    if (m_bRainEnable || currentStrength != 0) {
        float target = ext_CWeatherRain * 128.0f;
        if (target > currentStrength)
            currentStrength++;
        if (target < currentStrength)
            currentStrength--;
        if (currentStrength < 0)
            currentStrength = 0;
        if (!ext_CamNoRain())
            ext_PlayerNoRain(); // result ignored (TERAMATI)
    }
    bool heatGate = ext_CWeatherHeatHaze > 0.0f || m_bHeatHazeFX ||
                    g_fxMan[0x110] != 0;
    if (heatGate || ext_CWeatherUnderWaterness >= m_fWaterFXStartUnderWaterness) {
        if (m_bHeatHazeFX ||
            ext_CWeatherUnderWaterness >= m_fWaterFXStartUnderWaterness) {
            HeatHazeFX(1.0f, false);
        } else if (ext_CWeatherHeatHaze > 0.0f) {
            HeatHazeFX(ext_CWeatherHeatHazeFXControl, false);
        } else if (g_fxMan[0x110] != 0) {
            HeatHazeFX(1.0f, true);
        }
    }
    if (!m_waterEnable && ext_CWeatherUnderWaterness < m_fWaterFXStartUnderWaterness) {
        gfWaterGreen = 0.0f;
    } else {
        float darkness = 1.0f;
        if (m_bWaterDepthDarkness) {
            float depth = ext_CWeatherWaterDepth < m_fWaterFullDarknessDepth
                              ? ext_CWeatherWaterDepth
                              : m_fWaterFullDarknessDepth;
            darkness = 1.0f - depth / m_fWaterFullDarknessDepth;
        }
        gfWaterGreen += ext_ms_fTimeStep;
        if (gfWaterGreen > 24.0f)
            gfWaterGreen = 24.0f;
        float ratio = gfWaterGreen / 24.0f;
        auto waterChan = [&](int32 base) {
            int32 v = base + 184;
            if (v > 255)
                v = 255;
            return static_cast<uint8>(static_cast<int32>(darkness * v));
        };
        RwRGBA wcol;
        wcol.r = waterChan(m_waterCol.r);
        wcol.g = waterChan(static_cast<int32>(gfWaterGreen + 184.0f) + m_waterCol.g - 184);
        wcol.b = waterChan(m_waterCol.b);
        wcol.a = 255;
        UnderWaterRipple(wcol, m_xoffset * ratio * (rsW() / 640.0f),
                         m_yoffset * (rsH() / 448.0f), 0, m_waterSpeed, m_waterFreq);
    }
    if (m_bCCTV)
        CCTV();
    if (ext_ms_bTakePhoto) {
        if (*reinterpret_cast<int32*>(gMobileMenu + 0x24) == 0 &&
            *reinterpret_cast<void**>(gMobileMenu + 0x30) == nullptr) {
            if (done_wait_one_frame) {
                done_wait_one_frame = false;
                ext_CTimerSuspend();
                if (m_SavePhotoInGalleryLocal) {
                    ext_RenderWeaponPedsForPC();
                    // clear ms_weaponPedsForPC list (inline in binary;
                    // list layout INFERENSI: head +0x10, sentinel +0x18,
                    // node next +8, prev +0x10)
                    char* list = ext_ms_weaponPedsForPC;
                    while (*reinterpret_cast<char**>(list + 0x10) != list + 0x18) {
                        char* node = *reinterpret_cast<char**>(list + 0x10);
                        char* next = *reinterpret_cast<char**>(node + 8);
                        char* prev = *reinterpret_cast<char**>(node + 0x10);
                        *reinterpret_cast<char**>(prev + 8) = next;
                        *reinterpret_cast<char**>(next + 0x10) = prev;
                        *reinterpret_cast<char**>(list + 0x40) =
                            *reinterpret_cast<char**>(list + 0x40);
                        char* tail = *reinterpret_cast<char**>(list + 0x40);
                        *reinterpret_cast<char**>(node + 0x10) = tail;
                        *reinterpret_cast<char**>(tail + 8) = node;
                        *reinterpret_cast<char**>(node + 8) = list + 0x30;
                        *reinterpret_cast<char**>(list + 0x40) = node;
                    }
                    ext_SetDirMyDocuments();
                    std::sprintf(gString, "Gallery\\gallery%d.jpg", 1);
                    std::FILE* f = std::fopen(gString, "r");
                    int n = 2;
                    while (f) {
                        std::sprintf(gString, "Gallery\\gallery%d.jpg", n);
                        std::fclose(f);
                        f = std::fopen(gString, "r");
                        n++;
                    }
                    RwCamera* rwCam =
                        *reinterpret_cast<RwCamera**>(TheCamera + 0x930);
                    ext_JPegCompressScreenToFile(rwCam, gString);
                    ext_SetDir("");
                }
                ext_CTimerResume();
                if (*reinterpret_cast<int32*>(gMobileMenu + 0x24) == 0 &&
                    *reinterpret_cast<void**>(gMobileMenu + 0x30) == nullptr) {
                    ext_bSnapShotActive = true;
                    ext_SnapShotFrames = 0;
                }
                m_SavePhotoInGalleryLocal = false;
            } else {
                if (FrontEndMenuManager[0xB8] != 0)
                    m_SavePhotoInGalleryLocal = true;
                done_wait_one_frame = true;
            }
        }
        ext_ms_bTakePhoto = false;
        m_bSavePhotoFromScript = false;
    }
}

// 0x6DA2B8
void CPostEffects::MobileRender() {
    // grading matrix: 3 rows x 4 floats copied from
    // m_CurrentColours+0xAC (TERAMATI); row meaning INFERENSI
    float m[12];
    std::memcpy(m, ext_m_CurrentColours + 0xAC, sizeof(m));
    static float extraMultiplierLocal = SCREEN_EXTRA_MULT_BASE_CAP;
    static float pauseAmt;
    static float camFlash;
    CRGBA col1, col2;
    computeColours(col1, col2, extraMultiplierLocal);
    // combine colours weighted by alpha, normalise, bias 1.5
    float x = col1.g * col1.a + col2.g * col2.a;
    float y = col1.r * col1.a + col2.r * col2.a;
    float z = col1.b * col1.a + col2.b * col2.a;
    float invLen = 1.0f / std::sqrt(x * x + y * y + z * z);
    x = 1.5f + x * invLen * 1.732f;
    y = 1.5f + y * invLen * 1.732f;
    z = 1.5f + z * invLen * 1.732f;
    m[8] *= y * 0.4f;
    m[5] *= x * 0.4f;
    m[2] *= z * 0.4f;
    if (m_bDarknessFilter && !m_bNightVision && !m_bInfraredVision) {
        float factor = (255.0f - m_DarknessFilterAlpha) / 255.0f;
        for (float& v : m)
            v *= factor;
    }
    m_bInCutscene = ext_ms_running || ext_ms_cutsceneProcessing;
    float fade = 0.0f; // s4 in the binary
    if (!m_bInCutscene) {
        if (m_bNightVision) {
            if (m_fNightVisionSwitchOnFXCount > 0.0f) {
                m_fNightVisionSwitchOnFXCount -= ext_ms_fTimeStep;
                if (m_fNightVisionSwitchOnFXCount < 0.0f)
                    m_fNightVisionSwitchOnFXCount = 0.0f;
            }
            float count = m_fNightVisionSwitchOnFXCount;
            float k = 1.0f + count * 0.02f;
            m[0] *= 0.125f; m[4] *= k; m[5] *= k; m[8] *= 0.125f;
            m[9] *= 0.125f; m[6] *= k; m[10] *= 0.125f; m[1] *= 0.125f;
            m[2] *= 0.125f; m[7] = k * m[7] + count * 0.007f;
            m[3] *= 0.125f; m[11] *= 0.125f;
            fade = 0.0f;
        } else {
            float count = m_fNightVisionSwitchOnFXCount;
            if (count != m_fNightVisionSwitchOnFXTime) {
                count += 0.5f * ext_ms_fTimeStep;
                if (count > m_fNightVisionSwitchOnFXTime)
                    count = m_fNightVisionSwitchOnFXTime;
                m_fNightVisionSwitchOnFXCount = count;
            }
            fade = m_bDarknessFilter ? 0.0f : (50.0f - count) / 100.0f;
        }
        if (m_bInfraredVision) {
            if (m_fInfraredVisionSwitchOnFXCount > 0.0f) {
                m_fInfraredVisionSwitchOnFXCount -= ext_ms_fTimeStep;
                if (m_fInfraredVisionSwitchOnFXCount < 0.0f)
                    m_fInfraredVisionSwitchOnFXCount = 0.0f;
            }
            float count = m_fInfraredVisionSwitchOnFXCount;
            m[4] *= 0.125f; m[0] *= 6.0f; m[8] *= 6.0f; m[9] *= 6.0f;
            m[5] *= 0.125f; m[6] *= 0.125f; m[2] *= 6.0f; m[10] *= 6.0f;
            m[1] *= 6.0f; m[7] *= 0.125f;
            m[3] = 6.0f * m[3] + count * 0.017f;
            m[11] = 6.0f * m[11] + count * 0.017f;
        } else {
            float count = m_fInfraredVisionSwitchOnFXCount;
            if (count != m_fNightVisionSwitchOnFXTime) {
                count += 0.5f * ext_ms_fTimeStep;
                if (count > m_fNightVisionSwitchOnFXTime)
                    count = m_fNightVisionSwitchOnFXTime;
                m_fInfraredVisionSwitchOnFXCount = count;
            }
            fade = (50.0f - count) / 180.0f;
        }
        if (fade != 0.0f) {
            float add = fade * 2.6f;
            m[8] += add; m[5] += add; m[2] += add;
            float add2 = fade * 1.732f;
            m[11] += add2; m[7] += add2; m[3] += add2;
        }
    }
    if (m_bCCTV)
        CCTV();
    int32 brightness = *reinterpret_cast<int32*>(ext_MobileSettings + 0x290);
    if (brightness != 60) {
        float v = brightness - 60.0f;
        if (v < 0.0f) {
            float scale = 1.0f + v / 240.0f;
            for (float& e : m)
                e *= scale;
        } else {
            float add = v / 320.0f;
            m[11] += add; m[7] += add; m[3] += add;
        }
    }
    if (ext_ms_bTakePhoto) {
        camFlash = 3.0f;
    }
    if (camFlash != 0.0f) {
        camFlash = camFlash / 1.9f - 0.06f;
        if (camFlash < 0.0f)
            camFlash = 0.0f;
        float add = camFlash < 1.0f ? camFlash : 1.0f;
        m[11] += add; m[7] += add; m[3] += add;
    }
    bool paused = ext_CTimerUserPause || ext_CTimerCodePause;
    if (paused && *reinterpret_cast<int32*>(ext_MobileSettings + 0x380) == 0) {
        pauseAmt += 0.032f;
        if (pauseAmt > 0.8f)
            pauseAmt = 0.8f;
        float keep = 1.0f - pauseAmt;
        // blend toward grey; per-element targets TERAMATI
        const float target[12] = {0.33f, 0.33f, 0.54f, 0.0f,
                                  0.33f, 0.54f, 0.33f, 0.0f,
                                  0.54f, 0.33f, 0.33f, 0.0f};
        for (int i = 0; i < 12; i++)
            m[i] = m[i] * keep + pauseAmt * target[i];
    } else {
        pauseAmt = 0.0f;
    }
    if (*reinterpret_cast<int32*>(ext_MobileSettings + 0x10) <= 2) {
        ext_emuSetAltRTContrast(m[8] + m[9] + m[10], m[4] + m[5] + m[6],
                                m[0] + m[1] + m[2], m[11], m[7], m[3]);
    } else {
        RQVector row2, row1, row0;
        std::memcpy(row2.v, m + 8, 16);
        std::memcpy(row1.v, m + 4, 16);
        std::memcpy(row0.v, m, 16);
        ext_emuSetAltRTGrading(row2, row1, row0);
        ext_emuSetAltBlurAmt(pauseAmt * 3.4f);
    }
}
