#pragma once

#include "PostEffects.h" // CRGBA, RwRGBAReal, CPostEffects statics

// CPostEffectsSaveStructure — original decl Renderer/posteffects.h:743
// (DWARF byte_size 0x15C, all members public). The single ledger
// symbol CopyValues(bool) at 0x582A8C is reimplemented in
// PostEffectsSaveStructure.cpp from the arm64 disassembly of the
// locked target build (SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device (verified only by Farhan after a
// real-device test).
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Layout mirrors the CPostEffects statics of the same names
// (PostEffects.h); DWARF spells some int32 members "Int32"
// (same type). CopyValues copies every member to/from the
// same-named CPostEffects static EXCEPT m_extraMultiplier
// (0x08), which is never copied in either direction (quirk,
// TERAMATI); CPostEffects::m_extraMultiplier has no symbol in
// the binary either (see PostEffects.h).

class CPostEffectsSaveStructure {
public:
    float m_colour1Multiplier;                    // 0x000
    float m_colour2Multiplier;                    // 0x004
    float m_extraMultiplier;                      // 0x008
    float SCREEN_EXTRA_MULT_CHANGE_RATE;          // 0x00C
    float SCREEN_EXTRA_MULT_BASE_CAP;             // 0x010
    float SCREEN_EXTRA_MULT_BASE_MULT;            // 0x014
    int32 m_colourLeftUOffset;                    // 0x018
    int32 m_colourRightUOffset;                   // 0x01C
    int32 m_colourTopVOffset;                     // 0x020
    int32 m_colourBottomVOffset;                  // 0x024
    bool m_bSeamRemover;                          // 0x028
    bool m_bSeamRemoverSeamSearchMode;            // 0x029
    bool m_bSeamRemoverDebugMode;                 // 0x02A
    int32 m_SeamRemoverMode;                      // 0x02C
    int32 m_SeamRemoverShiftTopLeft;              // 0x030
    int32 m_SeamRemoverShiftBottomRight;          // 0x034
    bool m_smokeyEnable;                          // 0x038
    int32 m_smokeyStrength;                       // 0x03C
    int32 m_smokeyDistance;                       // 0x040
    bool m_waterEnable;                           // 0x044
    float m_VisionFXDayNightBalance;              // 0x048
    bool m_bHeatHazeFX;                           // 0x04C
    bool m_bHeatHazeMaskModeTest;                 // 0x04D
    int32 m_HeatHazeFXHourOfDayStart;             // 0x050
    int32 m_HeatHazeFXHourOfDayEnd;               // 0x054
    float m_fHeatHazeFXFadeSpeed;                 // 0x058
    float m_fHeatHazeFXInsideBuildingFadeSpeed;   // 0x05C
    int32 m_HeatHazeFXType;                       // 0x060
    int32 m_HeatHazeFXTypeLast;                   // 0x064
    int32 m_HeatHazeFXIntensity;                  // 0x068
    int32 m_HeatHazeFXRandomShift;                // 0x06C
    int32 m_HeatHazeFXSpeedMin;                   // 0x070
    int32 m_HeatHazeFXSpeedMax;                   // 0x074
    int32 m_HeatHazeFXScanSizeX;                  // 0x078
    int32 m_HeatHazeFXScanSizeY;                  // 0x07C
    int32 m_HeatHazeFXRenderSizeX;                // 0x080
    int32 m_HeatHazeFXRenderSizeY;                // 0x084
    bool m_bDarknessFilter;                       // 0x088
    int32 m_DarknessFilterAlpha;                  // 0x08C
    int32 m_DarknessFilterAlphaDefault;           // 0x090
    int32 m_DarknessFilterRadiosityIntensityLimit;// 0x094
    bool m_bCCTV;                                 // 0x098
    CRGBA m_CCTVcol;                              // 0x099
    bool m_bFog;                                  // 0x09D
    bool m_bSpeedFX;                              // 0x09E
    bool m_bSpeedFXTestMode;                      // 0x09F
    int32 m_SpeedFXAlpha;                         // 0x0A0
    bool m_bSpeedFXUserFlag;                      // 0x0A4
    bool m_bSpeedFXUserFlagCurrentFrame;          // 0x0A5
    float m_fSpeedFXManualSpeedCurrentFrame;      // 0x0A8
    bool m_bInCutscene;                           // 0x0AC
    bool m_bNightVision;                          // 0x0AD
    int32 m_NightVisionGrainStrength;             // 0x0B0
    CRGBA m_NightVisionMainCol;                   // 0x0B4
    float m_fNightVisionSwitchOnFXTime;           // 0x0B8
    float m_fNightVisionSwitchOnFXCount;          // 0x0BC
    float m_fInfraredVisionSwitchOnFXCount;       // 0x0C0
    bool m_bInfraredVision;                       // 0x0C4
    int32 m_InfraredVisionGrainStrength;          // 0x0C8
    float m_fInfraredVisionFilterRadius;          // 0x0CC
    RwRGBAReal m_fInfraredVisionHeatObjectCol;    // 0x0D0
    CRGBA m_InfraredVisionCol;                    // 0x0E0
    CRGBA m_InfraredVisionMainCol;                // 0x0E4
    bool m_bRadiosity;                            // 0x0E8
    bool m_bRadiosityLinearFilter;                // 0x0E9
    bool m_bRadiosityStripCopyMode;               // 0x0EA
    int32 m_RadiosityPixelsX;                     // 0x0EC
    int32 m_RadiosityPixelsY;                     // 0x0F0
    int32 m_RadiosityFilterPasses;                // 0x0F4
    int32 m_RadiosityRenderPasses;                // 0x0F8
    int32 m_RadiosityIntensityLimit;              // 0x0FC
    int32 m_RadiosityIntensity;                   // 0x100
    int32 m_RadiosityFilterUCorrection;           // 0x104
    int32 m_RadiosityFilterVCorrection;           // 0x108
    bool m_bRadiosityDebug;                       // 0x10C
    bool m_bRadiosityBypassTimeCycleIntensityLimit;// 0x10D
    bool m_bDisableAllPostEffect;                 // 0x10E
    bool m_bSavePhotoFromScript;                  // 0x10F
    bool m_bGrainEnable;                          // 0x110
    int32 m_grainStrength;                        // 0x114
    bool m_bHilightEnable;                        // 0x118
    int32 m_hilightStrength;                      // 0x11C
    int32 m_hilightScale;                         // 0x120
    int32 m_hilightOffset;                        // 0x124
    bool m_hilightMblur;                          // 0x128
    int32 m_waterStrength;                        // 0x12C
    float m_xoffset;                              // 0x130
    float m_yoffset;                              // 0x134
    float m_waterSpeed;                           // 0x138
    float m_waterFreq;                            // 0x13C
    CRGBA m_waterCol;                             // 0x140
    bool m_bWaterDepthDarkness;                   // 0x144
    float m_fWaterFullDarknessDepth;              // 0x148
    float m_fWaterFXStartUnderWaterness;          // 0x14C
    bool m_bRainEnable;                           // 0x150
    bool m_bColorEnable;                          // 0x151
    int32 m_defScreenXPosn;                       // 0x154
    int32 m_defScreenYPosn;                       // 0x158

    // 0x582A8C: load=true copies this -> CPostEffects statics,
    // load=false copies CPostEffects statics -> this.
    void CopyValues(bool load);
};

VALIDATE_SIZE(CPostEffectsSaveStructure, 0x15C);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_colour1Multiplier, 0x0);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_colour2Multiplier, 0x4);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_extraMultiplier, 0x8);
VALIDATE_OFFSET(CPostEffectsSaveStructure, SCREEN_EXTRA_MULT_CHANGE_RATE, 0xC);
VALIDATE_OFFSET(CPostEffectsSaveStructure, SCREEN_EXTRA_MULT_BASE_CAP, 0x10);
VALIDATE_OFFSET(CPostEffectsSaveStructure, SCREEN_EXTRA_MULT_BASE_MULT, 0x14);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_colourLeftUOffset, 0x18);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_colourRightUOffset, 0x1C);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_colourTopVOffset, 0x20);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_colourBottomVOffset, 0x24);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_bSeamRemover, 0x28);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_bSeamRemoverSeamSearchMode, 0x29);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_bSeamRemoverDebugMode, 0x2A);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_SeamRemoverMode, 0x2C);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_SeamRemoverShiftTopLeft, 0x30);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_SeamRemoverShiftBottomRight, 0x34);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_smokeyEnable, 0x38);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_smokeyStrength, 0x3C);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_smokeyDistance, 0x40);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_waterEnable, 0x44);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_VisionFXDayNightBalance, 0x48);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_bHeatHazeFX, 0x4C);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_bHeatHazeMaskModeTest, 0x4D);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_HeatHazeFXHourOfDayStart, 0x50);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_HeatHazeFXHourOfDayEnd, 0x54);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_fHeatHazeFXFadeSpeed, 0x58);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_fHeatHazeFXInsideBuildingFadeSpeed, 0x5C);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_HeatHazeFXType, 0x60);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_HeatHazeFXTypeLast, 0x64);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_HeatHazeFXIntensity, 0x68);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_HeatHazeFXRandomShift, 0x6C);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_HeatHazeFXSpeedMin, 0x70);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_HeatHazeFXSpeedMax, 0x74);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_HeatHazeFXScanSizeX, 0x78);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_HeatHazeFXScanSizeY, 0x7C);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_HeatHazeFXRenderSizeX, 0x80);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_HeatHazeFXRenderSizeY, 0x84);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_bDarknessFilter, 0x88);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_DarknessFilterAlpha, 0x8C);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_DarknessFilterAlphaDefault, 0x90);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_DarknessFilterRadiosityIntensityLimit, 0x94);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_bCCTV, 0x98);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_CCTVcol, 0x99);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_bFog, 0x9D);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_bSpeedFX, 0x9E);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_bSpeedFXTestMode, 0x9F);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_SpeedFXAlpha, 0xA0);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_bSpeedFXUserFlag, 0xA4);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_bSpeedFXUserFlagCurrentFrame, 0xA5);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_fSpeedFXManualSpeedCurrentFrame, 0xA8);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_bInCutscene, 0xAC);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_bNightVision, 0xAD);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_NightVisionGrainStrength, 0xB0);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_NightVisionMainCol, 0xB4);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_fNightVisionSwitchOnFXTime, 0xB8);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_fNightVisionSwitchOnFXCount, 0xBC);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_fInfraredVisionSwitchOnFXCount, 0xC0);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_bInfraredVision, 0xC4);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_InfraredVisionGrainStrength, 0xC8);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_fInfraredVisionFilterRadius, 0xCC);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_fInfraredVisionHeatObjectCol, 0xD0);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_InfraredVisionCol, 0xE0);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_InfraredVisionMainCol, 0xE4);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_bRadiosity, 0xE8);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_bRadiosityLinearFilter, 0xE9);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_bRadiosityStripCopyMode, 0xEA);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_RadiosityPixelsX, 0xEC);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_RadiosityPixelsY, 0xF0);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_RadiosityFilterPasses, 0xF4);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_RadiosityRenderPasses, 0xF8);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_RadiosityIntensityLimit, 0xFC);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_RadiosityIntensity, 0x100);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_RadiosityFilterUCorrection, 0x104);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_RadiosityFilterVCorrection, 0x108);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_bRadiosityDebug, 0x10C);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_bRadiosityBypassTimeCycleIntensityLimit, 0x10D);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_bDisableAllPostEffect, 0x10E);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_bSavePhotoFromScript, 0x10F);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_bGrainEnable, 0x110);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_grainStrength, 0x114);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_bHilightEnable, 0x118);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_hilightStrength, 0x11C);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_hilightScale, 0x120);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_hilightOffset, 0x124);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_hilightMblur, 0x128);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_waterStrength, 0x12C);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_xoffset, 0x130);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_yoffset, 0x134);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_waterSpeed, 0x138);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_waterFreq, 0x13C);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_waterCol, 0x140);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_bWaterDepthDarkness, 0x144);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_fWaterFullDarknessDepth, 0x148);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_fWaterFXStartUnderWaterness, 0x14C);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_bRainEnable, 0x150);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_bColorEnable, 0x151);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_defScreenXPosn, 0x154);
VALIDATE_OFFSET(CPostEffectsSaveStructure, m_defScreenYPosn, 0x158);
