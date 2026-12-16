// CPostEffectsSaveStructure::CopyValues — from arm64 disassembly
// at 0x582A8C (3356 bytes) of the locked target (see
// PostEffectsSaveStructure.h). Status: reversed, NOT verified.
//
// TERAMATI shape: tbz w1,#0 -> save half at 0x58311C; the load
// half (0x582A90) runs first in the binary. Both halves are 112
// plain copies with identical member<->static mapping: word
// copies for float/int32, byte copies for bool and for each
// CRGBA channel, one 16-byte q copy for the RwRGBAReal. No
// calls, no other branches. Padding bytes are never touched.
// Quirk kept: m_extraMultiplier (0x08) is copied in NEITHER
// direction, so a save/load round-trip leaves it (and the
// CPostEffects function-local of the same name) untouched.
#include "PostEffectsSaveStructure.h"

// 0x582A8C
void CPostEffectsSaveStructure::CopyValues(bool load) {
#define COPY(member)                                                   \
    do {                                                               \
        if (load)                                                      \
            CPostEffects::member = member;                             \
        else                                                           \
            member = CPostEffects::member;                             \
    } while (0)
    COPY(m_colour1Multiplier);
    COPY(m_colour2Multiplier);
    COPY(SCREEN_EXTRA_MULT_CHANGE_RATE);
    COPY(SCREEN_EXTRA_MULT_BASE_CAP);
    COPY(SCREEN_EXTRA_MULT_BASE_MULT);
    COPY(m_colourLeftUOffset);
    COPY(m_colourRightUOffset);
    COPY(m_colourTopVOffset);
    COPY(m_colourBottomVOffset);
    COPY(m_bSeamRemover);
    COPY(m_bSeamRemoverSeamSearchMode);
    COPY(m_bSeamRemoverDebugMode);
    COPY(m_SeamRemoverMode);
    COPY(m_SeamRemoverShiftTopLeft);
    COPY(m_SeamRemoverShiftBottomRight);
    COPY(m_smokeyEnable);
    COPY(m_smokeyStrength);
    COPY(m_smokeyDistance);
    COPY(m_waterEnable);
    COPY(m_VisionFXDayNightBalance);
    COPY(m_bHeatHazeFX);
    COPY(m_bHeatHazeMaskModeTest);
    COPY(m_HeatHazeFXHourOfDayStart);
    COPY(m_HeatHazeFXHourOfDayEnd);
    COPY(m_fHeatHazeFXFadeSpeed);
    COPY(m_fHeatHazeFXInsideBuildingFadeSpeed);
    COPY(m_HeatHazeFXType);
    COPY(m_HeatHazeFXTypeLast);
    COPY(m_HeatHazeFXIntensity);
    COPY(m_HeatHazeFXRandomShift);
    COPY(m_HeatHazeFXSpeedMin);
    COPY(m_HeatHazeFXSpeedMax);
    COPY(m_HeatHazeFXScanSizeX);
    COPY(m_HeatHazeFXScanSizeY);
    COPY(m_HeatHazeFXRenderSizeX);
    COPY(m_HeatHazeFXRenderSizeY);
    COPY(m_bDarknessFilter);
    COPY(m_DarknessFilterAlpha);
    COPY(m_DarknessFilterAlphaDefault);
    COPY(m_DarknessFilterRadiosityIntensityLimit);
    COPY(m_bCCTV);
    COPY(m_CCTVcol);
    COPY(m_bFog);
    COPY(m_bSpeedFX);
    COPY(m_bSpeedFXTestMode);
    COPY(m_SpeedFXAlpha);
    COPY(m_bSpeedFXUserFlag);
    COPY(m_bSpeedFXUserFlagCurrentFrame);
    COPY(m_fSpeedFXManualSpeedCurrentFrame);
    COPY(m_bInCutscene);
    COPY(m_bNightVision);
    COPY(m_NightVisionGrainStrength);
    COPY(m_NightVisionMainCol);
    COPY(m_fNightVisionSwitchOnFXTime);
    COPY(m_fNightVisionSwitchOnFXCount);
    COPY(m_fInfraredVisionSwitchOnFXCount);
    COPY(m_bInfraredVision);
    COPY(m_InfraredVisionGrainStrength);
    COPY(m_fInfraredVisionFilterRadius);
    COPY(m_fInfraredVisionHeatObjectCol);
    COPY(m_InfraredVisionCol);
    COPY(m_InfraredVisionMainCol);
    COPY(m_bRadiosity);
    COPY(m_bRadiosityLinearFilter);
    COPY(m_bRadiosityStripCopyMode);
    COPY(m_RadiosityPixelsX);
    COPY(m_RadiosityPixelsY);
    COPY(m_RadiosityFilterPasses);
    COPY(m_RadiosityRenderPasses);
    COPY(m_RadiosityIntensityLimit);
    COPY(m_RadiosityIntensity);
    COPY(m_RadiosityFilterUCorrection);
    COPY(m_RadiosityFilterVCorrection);
    COPY(m_bRadiosityDebug);
    COPY(m_bRadiosityBypassTimeCycleIntensityLimit);
    COPY(m_bDisableAllPostEffect);
    COPY(m_bSavePhotoFromScript);
    COPY(m_bGrainEnable);
    COPY(m_grainStrength);
    COPY(m_bHilightEnable);
    COPY(m_hilightStrength);
    COPY(m_hilightScale);
    COPY(m_hilightOffset);
    COPY(m_hilightMblur);
    COPY(m_waterStrength);
    COPY(m_xoffset);
    COPY(m_yoffset);
    COPY(m_waterSpeed);
    COPY(m_waterFreq);
    COPY(m_waterCol);
    COPY(m_bWaterDepthDarkness);
    COPY(m_fWaterFullDarknessDepth);
    COPY(m_fWaterFXStartUnderWaterness);
    COPY(m_bRainEnable);
    COPY(m_bColorEnable);
    COPY(m_defScreenXPosn);
    COPY(m_defScreenYPosn);
#undef COPY
}
