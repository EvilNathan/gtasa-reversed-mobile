// Host tests for CPostEffectsSaveStructure (reversed, NOT
// verified on device). CopyValues only touches CPostEffects
// statics, already reversed in PostEffects.cpp, so their
// definitions here are weak out-of-line stubs that yield to
// the real ones when linked. m_extraMultiplier is deliberately
// absent: neither side of it is copied (quirk) and the
// CPostEffects static has no symbol in the binary.

#undef NDEBUG
#include "../source/game/Renderer/PostEffectsSaveStructure.h"

#include <cstdio>
#include <cstring>

// ---- weak stubs: already reversed in PostEffects.cpp -------------

__attribute__((weak)) float CPostEffects::m_colour1Multiplier;
__attribute__((weak)) float CPostEffects::m_colour2Multiplier;
__attribute__((weak)) float CPostEffects::SCREEN_EXTRA_MULT_CHANGE_RATE;
__attribute__((weak)) float CPostEffects::SCREEN_EXTRA_MULT_BASE_CAP;
__attribute__((weak)) float CPostEffects::SCREEN_EXTRA_MULT_BASE_MULT;
__attribute__((weak)) int32 CPostEffects::m_colourLeftUOffset;
__attribute__((weak)) int32 CPostEffects::m_colourRightUOffset;
__attribute__((weak)) int32 CPostEffects::m_colourTopVOffset;
__attribute__((weak)) int32 CPostEffects::m_colourBottomVOffset;
__attribute__((weak)) bool CPostEffects::m_bSeamRemover;
__attribute__((weak)) bool CPostEffects::m_bSeamRemoverSeamSearchMode;
__attribute__((weak)) bool CPostEffects::m_bSeamRemoverDebugMode;
__attribute__((weak)) int32 CPostEffects::m_SeamRemoverMode;
__attribute__((weak)) int32 CPostEffects::m_SeamRemoverShiftTopLeft;
__attribute__((weak)) int32 CPostEffects::m_SeamRemoverShiftBottomRight;
__attribute__((weak)) bool CPostEffects::m_smokeyEnable;
__attribute__((weak)) int32 CPostEffects::m_smokeyStrength;
__attribute__((weak)) int32 CPostEffects::m_smokeyDistance;
__attribute__((weak)) bool CPostEffects::m_waterEnable;
__attribute__((weak)) float CPostEffects::m_VisionFXDayNightBalance;
__attribute__((weak)) bool CPostEffects::m_bHeatHazeFX;
__attribute__((weak)) bool CPostEffects::m_bHeatHazeMaskModeTest;
__attribute__((weak)) int32 CPostEffects::m_HeatHazeFXHourOfDayStart;
__attribute__((weak)) int32 CPostEffects::m_HeatHazeFXHourOfDayEnd;
__attribute__((weak)) float CPostEffects::m_fHeatHazeFXFadeSpeed;
__attribute__((weak)) float CPostEffects::m_fHeatHazeFXInsideBuildingFadeSpeed;
__attribute__((weak)) int32 CPostEffects::m_HeatHazeFXType;
__attribute__((weak)) int32 CPostEffects::m_HeatHazeFXTypeLast;
__attribute__((weak)) int32 CPostEffects::m_HeatHazeFXIntensity;
__attribute__((weak)) int32 CPostEffects::m_HeatHazeFXRandomShift;
__attribute__((weak)) int32 CPostEffects::m_HeatHazeFXSpeedMin;
__attribute__((weak)) int32 CPostEffects::m_HeatHazeFXSpeedMax;
__attribute__((weak)) int32 CPostEffects::m_HeatHazeFXScanSizeX;
__attribute__((weak)) int32 CPostEffects::m_HeatHazeFXScanSizeY;
__attribute__((weak)) int32 CPostEffects::m_HeatHazeFXRenderSizeX;
__attribute__((weak)) int32 CPostEffects::m_HeatHazeFXRenderSizeY;
__attribute__((weak)) bool CPostEffects::m_bDarknessFilter;
__attribute__((weak)) int32 CPostEffects::m_DarknessFilterAlpha;
__attribute__((weak)) int32 CPostEffects::m_DarknessFilterAlphaDefault;
__attribute__((weak)) int32 CPostEffects::m_DarknessFilterRadiosityIntensityLimit;
__attribute__((weak)) bool CPostEffects::m_bCCTV;
__attribute__((weak)) CRGBA CPostEffects::m_CCTVcol;
__attribute__((weak)) bool CPostEffects::m_bFog;
__attribute__((weak)) bool CPostEffects::m_bSpeedFX;
__attribute__((weak)) bool CPostEffects::m_bSpeedFXTestMode;
__attribute__((weak)) int32 CPostEffects::m_SpeedFXAlpha;
__attribute__((weak)) bool CPostEffects::m_bSpeedFXUserFlag;
__attribute__((weak)) bool CPostEffects::m_bSpeedFXUserFlagCurrentFrame;
__attribute__((weak)) float CPostEffects::m_fSpeedFXManualSpeedCurrentFrame;
__attribute__((weak)) bool CPostEffects::m_bInCutscene;
__attribute__((weak)) bool CPostEffects::m_bNightVision;
__attribute__((weak)) int32 CPostEffects::m_NightVisionGrainStrength;
__attribute__((weak)) CRGBA CPostEffects::m_NightVisionMainCol;
__attribute__((weak)) float CPostEffects::m_fNightVisionSwitchOnFXTime;
__attribute__((weak)) float CPostEffects::m_fNightVisionSwitchOnFXCount;
__attribute__((weak)) float CPostEffects::m_fInfraredVisionSwitchOnFXCount;
__attribute__((weak)) bool CPostEffects::m_bInfraredVision;
__attribute__((weak)) int32 CPostEffects::m_InfraredVisionGrainStrength;
__attribute__((weak)) float CPostEffects::m_fInfraredVisionFilterRadius;
__attribute__((weak)) RwRGBAReal CPostEffects::m_fInfraredVisionHeatObjectCol;
__attribute__((weak)) CRGBA CPostEffects::m_InfraredVisionCol;
__attribute__((weak)) CRGBA CPostEffects::m_InfraredVisionMainCol;
__attribute__((weak)) bool CPostEffects::m_bRadiosity;
__attribute__((weak)) bool CPostEffects::m_bRadiosityLinearFilter;
__attribute__((weak)) bool CPostEffects::m_bRadiosityStripCopyMode;
__attribute__((weak)) int32 CPostEffects::m_RadiosityPixelsX;
__attribute__((weak)) int32 CPostEffects::m_RadiosityPixelsY;
__attribute__((weak)) int32 CPostEffects::m_RadiosityFilterPasses;
__attribute__((weak)) int32 CPostEffects::m_RadiosityRenderPasses;
__attribute__((weak)) int32 CPostEffects::m_RadiosityIntensityLimit;
__attribute__((weak)) int32 CPostEffects::m_RadiosityIntensity;
__attribute__((weak)) int32 CPostEffects::m_RadiosityFilterUCorrection;
__attribute__((weak)) int32 CPostEffects::m_RadiosityFilterVCorrection;
__attribute__((weak)) bool CPostEffects::m_bRadiosityDebug;
__attribute__((weak)) bool CPostEffects::m_bRadiosityBypassTimeCycleIntensityLimit;
__attribute__((weak)) bool CPostEffects::m_bDisableAllPostEffect;
__attribute__((weak)) bool CPostEffects::m_bSavePhotoFromScript;
__attribute__((weak)) bool CPostEffects::m_bGrainEnable;
__attribute__((weak)) int32 CPostEffects::m_grainStrength;
__attribute__((weak)) bool CPostEffects::m_bHilightEnable;
__attribute__((weak)) int32 CPostEffects::m_hilightStrength;
__attribute__((weak)) int32 CPostEffects::m_hilightScale;
__attribute__((weak)) int32 CPostEffects::m_hilightOffset;
__attribute__((weak)) bool CPostEffects::m_hilightMblur;
__attribute__((weak)) int32 CPostEffects::m_waterStrength;
__attribute__((weak)) float CPostEffects::m_xoffset;
__attribute__((weak)) float CPostEffects::m_yoffset;
__attribute__((weak)) float CPostEffects::m_waterSpeed;
__attribute__((weak)) float CPostEffects::m_waterFreq;
__attribute__((weak)) CRGBA CPostEffects::m_waterCol;
__attribute__((weak)) bool CPostEffects::m_bWaterDepthDarkness;
__attribute__((weak)) float CPostEffects::m_fWaterFullDarknessDepth;
__attribute__((weak)) float CPostEffects::m_fWaterFXStartUnderWaterness;
__attribute__((weak)) bool CPostEffects::m_bRainEnable;
__attribute__((weak)) bool CPostEffects::m_bColorEnable;
__attribute__((weak)) int32 CPostEffects::m_defScreenXPosn;
__attribute__((weak)) int32 CPostEffects::m_defScreenYPosn;

// CRGBA ctor already reversed in Renderer/RGBA.cpp (0x6C5998).
__attribute__((weak)) CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { \
    std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); \
    failures++; } } while (0)

// Distinct value per member so cross-wiring cannot pass; bools
// alternate by offset and are flipped for a second round.
static void fillStruct(CPostEffectsSaveStructure& s) {
    s.m_colour1Multiplier = 0.5f;
    s.m_colour2Multiplier = 4.5f;
    s.m_extraMultiplier = 8.5f;
    s.SCREEN_EXTRA_MULT_CHANGE_RATE = 12.5f;
    s.SCREEN_EXTRA_MULT_BASE_CAP = 16.5f;
    s.SCREEN_EXTRA_MULT_BASE_MULT = 20.5f;
    s.m_colourLeftUOffset = 0x1018;
    s.m_colourRightUOffset = 0x101C;
    s.m_colourTopVOffset = 0x1020;
    s.m_colourBottomVOffset = 0x1024;
    s.m_bSeamRemover = false;
    s.m_bSeamRemoverSeamSearchMode = true;
    s.m_bSeamRemoverDebugMode = false;
    s.m_SeamRemoverMode = 0x102C;
    s.m_SeamRemoverShiftTopLeft = 0x1030;
    s.m_SeamRemoverShiftBottomRight = 0x1034;
    s.m_smokeyEnable = false;
    s.m_smokeyStrength = 0x103C;
    s.m_smokeyDistance = 0x1040;
    s.m_waterEnable = false;
    s.m_VisionFXDayNightBalance = 72.5f;
    s.m_bHeatHazeFX = false;
    s.m_bHeatHazeMaskModeTest = true;
    s.m_HeatHazeFXHourOfDayStart = 0x1050;
    s.m_HeatHazeFXHourOfDayEnd = 0x1054;
    s.m_fHeatHazeFXFadeSpeed = 88.5f;
    s.m_fHeatHazeFXInsideBuildingFadeSpeed = 92.5f;
    s.m_HeatHazeFXType = 0x1060;
    s.m_HeatHazeFXTypeLast = 0x1064;
    s.m_HeatHazeFXIntensity = 0x1068;
    s.m_HeatHazeFXRandomShift = 0x106C;
    s.m_HeatHazeFXSpeedMin = 0x1070;
    s.m_HeatHazeFXSpeedMax = 0x1074;
    s.m_HeatHazeFXScanSizeX = 0x1078;
    s.m_HeatHazeFXScanSizeY = 0x107C;
    s.m_HeatHazeFXRenderSizeX = 0x1080;
    s.m_HeatHazeFXRenderSizeY = 0x1084;
    s.m_bDarknessFilter = false;
    s.m_DarknessFilterAlpha = 0x108C;
    s.m_DarknessFilterAlphaDefault = 0x1090;
    s.m_DarknessFilterRadiosityIntensityLimit = 0x1094;
    s.m_bCCTV = false;
    s.m_CCTVcol = CRGBA{0x99, 0x9A, 0x9B, 0x9C};
    s.m_bFog = true;
    s.m_bSpeedFX = false;
    s.m_bSpeedFXTestMode = true;
    s.m_SpeedFXAlpha = 0x10A0;
    s.m_bSpeedFXUserFlag = false;
    s.m_bSpeedFXUserFlagCurrentFrame = true;
    s.m_fSpeedFXManualSpeedCurrentFrame = 168.5f;
    s.m_bInCutscene = false;
    s.m_bNightVision = true;
    s.m_NightVisionGrainStrength = 0x10B0;
    s.m_NightVisionMainCol = CRGBA{0xB4, 0xB5, 0xB6, 0xB7};
    s.m_fNightVisionSwitchOnFXTime = 184.5f;
    s.m_fNightVisionSwitchOnFXCount = 188.5f;
    s.m_fInfraredVisionSwitchOnFXCount = 192.5f;
    s.m_bInfraredVision = false;
    s.m_InfraredVisionGrainStrength = 0x10C8;
    s.m_fInfraredVisionFilterRadius = 204.5f;
    s.m_fInfraredVisionHeatObjectCol = RwRGBAReal{1.5f, 2.5f, 3.5f, 4.5f};
    s.m_InfraredVisionCol = CRGBA{0xE0, 0xE1, 0xE2, 0xE3};
    s.m_InfraredVisionMainCol = CRGBA{0xE4, 0xE5, 0xE6, 0xE7};
    s.m_bRadiosity = false;
    s.m_bRadiosityLinearFilter = true;
    s.m_bRadiosityStripCopyMode = false;
    s.m_RadiosityPixelsX = 0x10EC;
    s.m_RadiosityPixelsY = 0x10F0;
    s.m_RadiosityFilterPasses = 0x10F4;
    s.m_RadiosityRenderPasses = 0x10F8;
    s.m_RadiosityIntensityLimit = 0x10FC;
    s.m_RadiosityIntensity = 0x1100;
    s.m_RadiosityFilterUCorrection = 0x1104;
    s.m_RadiosityFilterVCorrection = 0x1108;
    s.m_bRadiosityDebug = false;
    s.m_bRadiosityBypassTimeCycleIntensityLimit = true;
    s.m_bDisableAllPostEffect = false;
    s.m_bSavePhotoFromScript = true;
    s.m_bGrainEnable = false;
    s.m_grainStrength = 0x1114;
    s.m_bHilightEnable = false;
    s.m_hilightStrength = 0x111C;
    s.m_hilightScale = 0x1120;
    s.m_hilightOffset = 0x1124;
    s.m_hilightMblur = false;
    s.m_waterStrength = 0x112C;
    s.m_xoffset = 304.5f;
    s.m_yoffset = 308.5f;
    s.m_waterSpeed = 312.5f;
    s.m_waterFreq = 316.5f;
    s.m_waterCol = CRGBA{0x40, 0x41, 0x42, 0x43};
    s.m_bWaterDepthDarkness = false;
    s.m_fWaterFullDarknessDepth = 328.5f;
    s.m_fWaterFXStartUnderWaterness = 332.5f;
    s.m_bRainEnable = false;
    s.m_bColorEnable = true;
    s.m_defScreenXPosn = 0x1154;
    s.m_defScreenYPosn = 0x1158;
}

static void flipBools(CPostEffectsSaveStructure& s) {
    s.m_bSeamRemover = !s.m_bSeamRemover;
    s.m_bSeamRemoverSeamSearchMode = !s.m_bSeamRemoverSeamSearchMode;
    s.m_bSeamRemoverDebugMode = !s.m_bSeamRemoverDebugMode;
    s.m_smokeyEnable = !s.m_smokeyEnable;
    s.m_waterEnable = !s.m_waterEnable;
    s.m_bHeatHazeFX = !s.m_bHeatHazeFX;
    s.m_bHeatHazeMaskModeTest = !s.m_bHeatHazeMaskModeTest;
    s.m_bDarknessFilter = !s.m_bDarknessFilter;
    s.m_bCCTV = !s.m_bCCTV;
    s.m_bFog = !s.m_bFog;
    s.m_bSpeedFX = !s.m_bSpeedFX;
    s.m_bSpeedFXTestMode = !s.m_bSpeedFXTestMode;
    s.m_bSpeedFXUserFlag = !s.m_bSpeedFXUserFlag;
    s.m_bSpeedFXUserFlagCurrentFrame = !s.m_bSpeedFXUserFlagCurrentFrame;
    s.m_bInCutscene = !s.m_bInCutscene;
    s.m_bNightVision = !s.m_bNightVision;
    s.m_bInfraredVision = !s.m_bInfraredVision;
    s.m_bRadiosity = !s.m_bRadiosity;
    s.m_bRadiosityLinearFilter = !s.m_bRadiosityLinearFilter;
    s.m_bRadiosityStripCopyMode = !s.m_bRadiosityStripCopyMode;
    s.m_bRadiosityDebug = !s.m_bRadiosityDebug;
    s.m_bRadiosityBypassTimeCycleIntensityLimit = !s.m_bRadiosityBypassTimeCycleIntensityLimit;
    s.m_bDisableAllPostEffect = !s.m_bDisableAllPostEffect;
    s.m_bSavePhotoFromScript = !s.m_bSavePhotoFromScript;
    s.m_bGrainEnable = !s.m_bGrainEnable;
    s.m_bHilightEnable = !s.m_bHilightEnable;
    s.m_hilightMblur = !s.m_hilightMblur;
    s.m_bWaterDepthDarkness = !s.m_bWaterDepthDarkness;
    s.m_bRainEnable = !s.m_bRainEnable;
    s.m_bColorEnable = !s.m_bColorEnable;
}

static void checkStatics(const CPostEffectsSaveStructure& s) {
    CHECK(CPostEffects::m_colour1Multiplier == s.m_colour1Multiplier);
    CHECK(CPostEffects::m_colour2Multiplier == s.m_colour2Multiplier);
    CHECK(CPostEffects::SCREEN_EXTRA_MULT_CHANGE_RATE == s.SCREEN_EXTRA_MULT_CHANGE_RATE);
    CHECK(CPostEffects::SCREEN_EXTRA_MULT_BASE_CAP == s.SCREEN_EXTRA_MULT_BASE_CAP);
    CHECK(CPostEffects::SCREEN_EXTRA_MULT_BASE_MULT == s.SCREEN_EXTRA_MULT_BASE_MULT);
    CHECK(CPostEffects::m_colourLeftUOffset == s.m_colourLeftUOffset);
    CHECK(CPostEffects::m_colourRightUOffset == s.m_colourRightUOffset);
    CHECK(CPostEffects::m_colourTopVOffset == s.m_colourTopVOffset);
    CHECK(CPostEffects::m_colourBottomVOffset == s.m_colourBottomVOffset);
    CHECK(CPostEffects::m_bSeamRemover == s.m_bSeamRemover);
    CHECK(CPostEffects::m_bSeamRemoverSeamSearchMode == s.m_bSeamRemoverSeamSearchMode);
    CHECK(CPostEffects::m_bSeamRemoverDebugMode == s.m_bSeamRemoverDebugMode);
    CHECK(CPostEffects::m_SeamRemoverMode == s.m_SeamRemoverMode);
    CHECK(CPostEffects::m_SeamRemoverShiftTopLeft == s.m_SeamRemoverShiftTopLeft);
    CHECK(CPostEffects::m_SeamRemoverShiftBottomRight == s.m_SeamRemoverShiftBottomRight);
    CHECK(CPostEffects::m_smokeyEnable == s.m_smokeyEnable);
    CHECK(CPostEffects::m_smokeyStrength == s.m_smokeyStrength);
    CHECK(CPostEffects::m_smokeyDistance == s.m_smokeyDistance);
    CHECK(CPostEffects::m_waterEnable == s.m_waterEnable);
    CHECK(CPostEffects::m_VisionFXDayNightBalance == s.m_VisionFXDayNightBalance);
    CHECK(CPostEffects::m_bHeatHazeFX == s.m_bHeatHazeFX);
    CHECK(CPostEffects::m_bHeatHazeMaskModeTest == s.m_bHeatHazeMaskModeTest);
    CHECK(CPostEffects::m_HeatHazeFXHourOfDayStart == s.m_HeatHazeFXHourOfDayStart);
    CHECK(CPostEffects::m_HeatHazeFXHourOfDayEnd == s.m_HeatHazeFXHourOfDayEnd);
    CHECK(CPostEffects::m_fHeatHazeFXFadeSpeed == s.m_fHeatHazeFXFadeSpeed);
    CHECK(CPostEffects::m_fHeatHazeFXInsideBuildingFadeSpeed == s.m_fHeatHazeFXInsideBuildingFadeSpeed);
    CHECK(CPostEffects::m_HeatHazeFXType == s.m_HeatHazeFXType);
    CHECK(CPostEffects::m_HeatHazeFXTypeLast == s.m_HeatHazeFXTypeLast);
    CHECK(CPostEffects::m_HeatHazeFXIntensity == s.m_HeatHazeFXIntensity);
    CHECK(CPostEffects::m_HeatHazeFXRandomShift == s.m_HeatHazeFXRandomShift);
    CHECK(CPostEffects::m_HeatHazeFXSpeedMin == s.m_HeatHazeFXSpeedMin);
    CHECK(CPostEffects::m_HeatHazeFXSpeedMax == s.m_HeatHazeFXSpeedMax);
    CHECK(CPostEffects::m_HeatHazeFXScanSizeX == s.m_HeatHazeFXScanSizeX);
    CHECK(CPostEffects::m_HeatHazeFXScanSizeY == s.m_HeatHazeFXScanSizeY);
    CHECK(CPostEffects::m_HeatHazeFXRenderSizeX == s.m_HeatHazeFXRenderSizeX);
    CHECK(CPostEffects::m_HeatHazeFXRenderSizeY == s.m_HeatHazeFXRenderSizeY);
    CHECK(CPostEffects::m_bDarknessFilter == s.m_bDarknessFilter);
    CHECK(CPostEffects::m_DarknessFilterAlpha == s.m_DarknessFilterAlpha);
    CHECK(CPostEffects::m_DarknessFilterAlphaDefault == s.m_DarknessFilterAlphaDefault);
    CHECK(CPostEffects::m_DarknessFilterRadiosityIntensityLimit == s.m_DarknessFilterRadiosityIntensityLimit);
    CHECK(CPostEffects::m_bCCTV == s.m_bCCTV);
    CHECK(std::memcmp(&CPostEffects::m_CCTVcol, &s.m_CCTVcol, 4) == 0);
    CHECK(CPostEffects::m_bFog == s.m_bFog);
    CHECK(CPostEffects::m_bSpeedFX == s.m_bSpeedFX);
    CHECK(CPostEffects::m_bSpeedFXTestMode == s.m_bSpeedFXTestMode);
    CHECK(CPostEffects::m_SpeedFXAlpha == s.m_SpeedFXAlpha);
    CHECK(CPostEffects::m_bSpeedFXUserFlag == s.m_bSpeedFXUserFlag);
    CHECK(CPostEffects::m_bSpeedFXUserFlagCurrentFrame == s.m_bSpeedFXUserFlagCurrentFrame);
    CHECK(CPostEffects::m_fSpeedFXManualSpeedCurrentFrame == s.m_fSpeedFXManualSpeedCurrentFrame);
    CHECK(CPostEffects::m_bInCutscene == s.m_bInCutscene);
    CHECK(CPostEffects::m_bNightVision == s.m_bNightVision);
    CHECK(CPostEffects::m_NightVisionGrainStrength == s.m_NightVisionGrainStrength);
    CHECK(std::memcmp(&CPostEffects::m_NightVisionMainCol, &s.m_NightVisionMainCol, 4) == 0);
    CHECK(CPostEffects::m_fNightVisionSwitchOnFXTime == s.m_fNightVisionSwitchOnFXTime);
    CHECK(CPostEffects::m_fNightVisionSwitchOnFXCount == s.m_fNightVisionSwitchOnFXCount);
    CHECK(CPostEffects::m_fInfraredVisionSwitchOnFXCount == s.m_fInfraredVisionSwitchOnFXCount);
    CHECK(CPostEffects::m_bInfraredVision == s.m_bInfraredVision);
    CHECK(CPostEffects::m_InfraredVisionGrainStrength == s.m_InfraredVisionGrainStrength);
    CHECK(CPostEffects::m_fInfraredVisionFilterRadius == s.m_fInfraredVisionFilterRadius);
    CHECK(std::memcmp(&CPostEffects::m_fInfraredVisionHeatObjectCol, &s.m_fInfraredVisionHeatObjectCol, 16) == 0);
    CHECK(std::memcmp(&CPostEffects::m_InfraredVisionCol, &s.m_InfraredVisionCol, 4) == 0);
    CHECK(std::memcmp(&CPostEffects::m_InfraredVisionMainCol, &s.m_InfraredVisionMainCol, 4) == 0);
    CHECK(CPostEffects::m_bRadiosity == s.m_bRadiosity);
    CHECK(CPostEffects::m_bRadiosityLinearFilter == s.m_bRadiosityLinearFilter);
    CHECK(CPostEffects::m_bRadiosityStripCopyMode == s.m_bRadiosityStripCopyMode);
    CHECK(CPostEffects::m_RadiosityPixelsX == s.m_RadiosityPixelsX);
    CHECK(CPostEffects::m_RadiosityPixelsY == s.m_RadiosityPixelsY);
    CHECK(CPostEffects::m_RadiosityFilterPasses == s.m_RadiosityFilterPasses);
    CHECK(CPostEffects::m_RadiosityRenderPasses == s.m_RadiosityRenderPasses);
    CHECK(CPostEffects::m_RadiosityIntensityLimit == s.m_RadiosityIntensityLimit);
    CHECK(CPostEffects::m_RadiosityIntensity == s.m_RadiosityIntensity);
    CHECK(CPostEffects::m_RadiosityFilterUCorrection == s.m_RadiosityFilterUCorrection);
    CHECK(CPostEffects::m_RadiosityFilterVCorrection == s.m_RadiosityFilterVCorrection);
    CHECK(CPostEffects::m_bRadiosityDebug == s.m_bRadiosityDebug);
    CHECK(CPostEffects::m_bRadiosityBypassTimeCycleIntensityLimit == s.m_bRadiosityBypassTimeCycleIntensityLimit);
    CHECK(CPostEffects::m_bDisableAllPostEffect == s.m_bDisableAllPostEffect);
    CHECK(CPostEffects::m_bSavePhotoFromScript == s.m_bSavePhotoFromScript);
    CHECK(CPostEffects::m_bGrainEnable == s.m_bGrainEnable);
    CHECK(CPostEffects::m_grainStrength == s.m_grainStrength);
    CHECK(CPostEffects::m_bHilightEnable == s.m_bHilightEnable);
    CHECK(CPostEffects::m_hilightStrength == s.m_hilightStrength);
    CHECK(CPostEffects::m_hilightScale == s.m_hilightScale);
    CHECK(CPostEffects::m_hilightOffset == s.m_hilightOffset);
    CHECK(CPostEffects::m_hilightMblur == s.m_hilightMblur);
    CHECK(CPostEffects::m_waterStrength == s.m_waterStrength);
    CHECK(CPostEffects::m_xoffset == s.m_xoffset);
    CHECK(CPostEffects::m_yoffset == s.m_yoffset);
    CHECK(CPostEffects::m_waterSpeed == s.m_waterSpeed);
    CHECK(CPostEffects::m_waterFreq == s.m_waterFreq);
    CHECK(std::memcmp(&CPostEffects::m_waterCol, &s.m_waterCol, 4) == 0);
    CHECK(CPostEffects::m_bWaterDepthDarkness == s.m_bWaterDepthDarkness);
    CHECK(CPostEffects::m_fWaterFullDarknessDepth == s.m_fWaterFullDarknessDepth);
    CHECK(CPostEffects::m_fWaterFXStartUnderWaterness == s.m_fWaterFXStartUnderWaterness);
    CHECK(CPostEffects::m_bRainEnable == s.m_bRainEnable);
    CHECK(CPostEffects::m_bColorEnable == s.m_bColorEnable);
    CHECK(CPostEffects::m_defScreenXPosn == s.m_defScreenXPosn);
    CHECK(CPostEffects::m_defScreenYPosn == s.m_defScreenYPosn);
}

static void checkStruct(const CPostEffectsSaveStructure& out,
                        const CPostEffectsSaveStructure& s) {
    CHECK(out.m_colour1Multiplier == s.m_colour1Multiplier);
    CHECK(out.m_colour2Multiplier == s.m_colour2Multiplier);
    CHECK(out.SCREEN_EXTRA_MULT_CHANGE_RATE == s.SCREEN_EXTRA_MULT_CHANGE_RATE);
    CHECK(out.SCREEN_EXTRA_MULT_BASE_CAP == s.SCREEN_EXTRA_MULT_BASE_CAP);
    CHECK(out.SCREEN_EXTRA_MULT_BASE_MULT == s.SCREEN_EXTRA_MULT_BASE_MULT);
    CHECK(out.m_colourLeftUOffset == s.m_colourLeftUOffset);
    CHECK(out.m_colourRightUOffset == s.m_colourRightUOffset);
    CHECK(out.m_colourTopVOffset == s.m_colourTopVOffset);
    CHECK(out.m_colourBottomVOffset == s.m_colourBottomVOffset);
    CHECK(out.m_bSeamRemover == s.m_bSeamRemover);
    CHECK(out.m_bSeamRemoverSeamSearchMode == s.m_bSeamRemoverSeamSearchMode);
    CHECK(out.m_bSeamRemoverDebugMode == s.m_bSeamRemoverDebugMode);
    CHECK(out.m_SeamRemoverMode == s.m_SeamRemoverMode);
    CHECK(out.m_SeamRemoverShiftTopLeft == s.m_SeamRemoverShiftTopLeft);
    CHECK(out.m_SeamRemoverShiftBottomRight == s.m_SeamRemoverShiftBottomRight);
    CHECK(out.m_smokeyEnable == s.m_smokeyEnable);
    CHECK(out.m_smokeyStrength == s.m_smokeyStrength);
    CHECK(out.m_smokeyDistance == s.m_smokeyDistance);
    CHECK(out.m_waterEnable == s.m_waterEnable);
    CHECK(out.m_VisionFXDayNightBalance == s.m_VisionFXDayNightBalance);
    CHECK(out.m_bHeatHazeFX == s.m_bHeatHazeFX);
    CHECK(out.m_bHeatHazeMaskModeTest == s.m_bHeatHazeMaskModeTest);
    CHECK(out.m_HeatHazeFXHourOfDayStart == s.m_HeatHazeFXHourOfDayStart);
    CHECK(out.m_HeatHazeFXHourOfDayEnd == s.m_HeatHazeFXHourOfDayEnd);
    CHECK(out.m_fHeatHazeFXFadeSpeed == s.m_fHeatHazeFXFadeSpeed);
    CHECK(out.m_fHeatHazeFXInsideBuildingFadeSpeed == s.m_fHeatHazeFXInsideBuildingFadeSpeed);
    CHECK(out.m_HeatHazeFXType == s.m_HeatHazeFXType);
    CHECK(out.m_HeatHazeFXTypeLast == s.m_HeatHazeFXTypeLast);
    CHECK(out.m_HeatHazeFXIntensity == s.m_HeatHazeFXIntensity);
    CHECK(out.m_HeatHazeFXRandomShift == s.m_HeatHazeFXRandomShift);
    CHECK(out.m_HeatHazeFXSpeedMin == s.m_HeatHazeFXSpeedMin);
    CHECK(out.m_HeatHazeFXSpeedMax == s.m_HeatHazeFXSpeedMax);
    CHECK(out.m_HeatHazeFXScanSizeX == s.m_HeatHazeFXScanSizeX);
    CHECK(out.m_HeatHazeFXScanSizeY == s.m_HeatHazeFXScanSizeY);
    CHECK(out.m_HeatHazeFXRenderSizeX == s.m_HeatHazeFXRenderSizeX);
    CHECK(out.m_HeatHazeFXRenderSizeY == s.m_HeatHazeFXRenderSizeY);
    CHECK(out.m_bDarknessFilter == s.m_bDarknessFilter);
    CHECK(out.m_DarknessFilterAlpha == s.m_DarknessFilterAlpha);
    CHECK(out.m_DarknessFilterAlphaDefault == s.m_DarknessFilterAlphaDefault);
    CHECK(out.m_DarknessFilterRadiosityIntensityLimit == s.m_DarknessFilterRadiosityIntensityLimit);
    CHECK(out.m_bCCTV == s.m_bCCTV);
    CHECK(std::memcmp(&out.m_CCTVcol, &s.m_CCTVcol, 4) == 0);
    CHECK(out.m_bFog == s.m_bFog);
    CHECK(out.m_bSpeedFX == s.m_bSpeedFX);
    CHECK(out.m_bSpeedFXTestMode == s.m_bSpeedFXTestMode);
    CHECK(out.m_SpeedFXAlpha == s.m_SpeedFXAlpha);
    CHECK(out.m_bSpeedFXUserFlag == s.m_bSpeedFXUserFlag);
    CHECK(out.m_bSpeedFXUserFlagCurrentFrame == s.m_bSpeedFXUserFlagCurrentFrame);
    CHECK(out.m_fSpeedFXManualSpeedCurrentFrame == s.m_fSpeedFXManualSpeedCurrentFrame);
    CHECK(out.m_bInCutscene == s.m_bInCutscene);
    CHECK(out.m_bNightVision == s.m_bNightVision);
    CHECK(out.m_NightVisionGrainStrength == s.m_NightVisionGrainStrength);
    CHECK(std::memcmp(&out.m_NightVisionMainCol, &s.m_NightVisionMainCol, 4) == 0);
    CHECK(out.m_fNightVisionSwitchOnFXTime == s.m_fNightVisionSwitchOnFXTime);
    CHECK(out.m_fNightVisionSwitchOnFXCount == s.m_fNightVisionSwitchOnFXCount);
    CHECK(out.m_fInfraredVisionSwitchOnFXCount == s.m_fInfraredVisionSwitchOnFXCount);
    CHECK(out.m_bInfraredVision == s.m_bInfraredVision);
    CHECK(out.m_InfraredVisionGrainStrength == s.m_InfraredVisionGrainStrength);
    CHECK(out.m_fInfraredVisionFilterRadius == s.m_fInfraredVisionFilterRadius);
    CHECK(std::memcmp(&out.m_fInfraredVisionHeatObjectCol, &s.m_fInfraredVisionHeatObjectCol, 16) == 0);
    CHECK(std::memcmp(&out.m_InfraredVisionCol, &s.m_InfraredVisionCol, 4) == 0);
    CHECK(std::memcmp(&out.m_InfraredVisionMainCol, &s.m_InfraredVisionMainCol, 4) == 0);
    CHECK(out.m_bRadiosity == s.m_bRadiosity);
    CHECK(out.m_bRadiosityLinearFilter == s.m_bRadiosityLinearFilter);
    CHECK(out.m_bRadiosityStripCopyMode == s.m_bRadiosityStripCopyMode);
    CHECK(out.m_RadiosityPixelsX == s.m_RadiosityPixelsX);
    CHECK(out.m_RadiosityPixelsY == s.m_RadiosityPixelsY);
    CHECK(out.m_RadiosityFilterPasses == s.m_RadiosityFilterPasses);
    CHECK(out.m_RadiosityRenderPasses == s.m_RadiosityRenderPasses);
    CHECK(out.m_RadiosityIntensityLimit == s.m_RadiosityIntensityLimit);
    CHECK(out.m_RadiosityIntensity == s.m_RadiosityIntensity);
    CHECK(out.m_RadiosityFilterUCorrection == s.m_RadiosityFilterUCorrection);
    CHECK(out.m_RadiosityFilterVCorrection == s.m_RadiosityFilterVCorrection);
    CHECK(out.m_bRadiosityDebug == s.m_bRadiosityDebug);
    CHECK(out.m_bRadiosityBypassTimeCycleIntensityLimit == s.m_bRadiosityBypassTimeCycleIntensityLimit);
    CHECK(out.m_bDisableAllPostEffect == s.m_bDisableAllPostEffect);
    CHECK(out.m_bSavePhotoFromScript == s.m_bSavePhotoFromScript);
    CHECK(out.m_bGrainEnable == s.m_bGrainEnable);
    CHECK(out.m_grainStrength == s.m_grainStrength);
    CHECK(out.m_bHilightEnable == s.m_bHilightEnable);
    CHECK(out.m_hilightStrength == s.m_hilightStrength);
    CHECK(out.m_hilightScale == s.m_hilightScale);
    CHECK(out.m_hilightOffset == s.m_hilightOffset);
    CHECK(out.m_hilightMblur == s.m_hilightMblur);
    CHECK(out.m_waterStrength == s.m_waterStrength);
    CHECK(out.m_xoffset == s.m_xoffset);
    CHECK(out.m_yoffset == s.m_yoffset);
    CHECK(out.m_waterSpeed == s.m_waterSpeed);
    CHECK(out.m_waterFreq == s.m_waterFreq);
    CHECK(std::memcmp(&out.m_waterCol, &s.m_waterCol, 4) == 0);
    CHECK(out.m_bWaterDepthDarkness == s.m_bWaterDepthDarkness);
    CHECK(out.m_fWaterFullDarknessDepth == s.m_fWaterFullDarknessDepth);
    CHECK(out.m_fWaterFXStartUnderWaterness == s.m_fWaterFXStartUnderWaterness);
    CHECK(out.m_bRainEnable == s.m_bRainEnable);
    CHECK(out.m_bColorEnable == s.m_bColorEnable);
    CHECK(out.m_defScreenXPosn == s.m_defScreenXPosn);
    CHECK(out.m_defScreenYPosn == s.m_defScreenYPosn);
    // Quirk: m_extraMultiplier (0x08) and padding never written
    // by the save direction; sentinel must survive.
    const unsigned char* bytes =
        reinterpret_cast<const unsigned char*>(&out);
    CHECK(bytes[0x08] == 0xA5 && bytes[0x09] == 0xA5 &&
          bytes[0x0A] == 0xA5 && bytes[0x0B] == 0xA5);
    CHECK(bytes[0x2B] == 0xA5); // padding
    CHECK(bytes[0x39] == 0xA5); // padding
    CHECK(bytes[0x3A] == 0xA5); // padding
    CHECK(bytes[0x3B] == 0xA5); // padding
    CHECK(bytes[0x45] == 0xA5); // padding
    CHECK(bytes[0x46] == 0xA5); // padding
    CHECK(bytes[0x47] == 0xA5); // padding
    CHECK(bytes[0x4E] == 0xA5); // padding
    CHECK(bytes[0x4F] == 0xA5); // padding
    CHECK(bytes[0x89] == 0xA5); // padding
    CHECK(bytes[0x8A] == 0xA5); // padding
    CHECK(bytes[0x8B] == 0xA5); // padding
    CHECK(bytes[0xA6] == 0xA5); // padding
    CHECK(bytes[0xA7] == 0xA5); // padding
    CHECK(bytes[0xAE] == 0xA5); // padding
    CHECK(bytes[0xAF] == 0xA5); // padding
    CHECK(bytes[0xC5] == 0xA5); // padding
    CHECK(bytes[0xC6] == 0xA5); // padding
    CHECK(bytes[0xC7] == 0xA5); // padding
    CHECK(bytes[0xEB] == 0xA5); // padding
    CHECK(bytes[0x111] == 0xA5); // padding
    CHECK(bytes[0x112] == 0xA5); // padding
    CHECK(bytes[0x113] == 0xA5); // padding
    CHECK(bytes[0x119] == 0xA5); // padding
    CHECK(bytes[0x11A] == 0xA5); // padding
    CHECK(bytes[0x11B] == 0xA5); // padding
    CHECK(bytes[0x129] == 0xA5); // padding
    CHECK(bytes[0x12A] == 0xA5); // padding
    CHECK(bytes[0x12B] == 0xA5); // padding
    CHECK(bytes[0x145] == 0xA5); // padding
    CHECK(bytes[0x146] == 0xA5); // padding
    CHECK(bytes[0x147] == 0xA5); // padding
    CHECK(bytes[0x152] == 0xA5); // padding
    CHECK(bytes[0x153] == 0xA5); // padding
}

int main() {
    CPostEffectsSaveStructure s;
    std::memset(&s, 0xA5, sizeof(s));
    fillStruct(s);
    for (int round = 0; round < 2; round++) {
        s.CopyValues(true); // load: struct -> statics
        checkStatics(s);
        CPostEffectsSaveStructure out;
        std::memset(&out, 0xA5, sizeof(out));
        out.CopyValues(false); // save: statics -> struct
        checkStruct(out, s);
        flipBools(s);
    }
    if (failures == 0)
        std::printf("test_post_effects_save_structure: all checks passed\n");
    return failures != 0;
}
