#pragma once

#include "../Collision/ColPrimitives.h" // CBox (0x18)
#include "Vector.h"

// CTimeCycle / CColourSet / CTimeCycleBox — original in
// Core/TimeCycle.cpp (DWARF decl Core/TimeCycle.h:48/147, sizes
// CColourSet 0xDC, CTimeCycle 0x01 all-static, CTimeCycleBox 0x28;
// Initialise is in Core/Init_overlay.cpp per DWARF). All 20 ledger
// CTimeCycle functions reimplemented in TimeCycle.cpp from the
// arm64 disassembly of the locked target (0x502ADC..0x50432C and
// Initialise 0x55D4A0). Status: reversed, NOT verified on device.
// Claims are TERAMATI (DWARF/disassembly/relocations) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// CColourSet::CColourSet(int,int) (0x501E6C) and
// CColourSet::Interpolate (0x5023E8) are a separate ledger class
// and stay external here. The many inline getters in the original
// header (GetSkyTopRed etc.) have no ledger symbols and are not
// declared (ponytail: add when a caller in this repo needs one).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CRGBA below is a local trivial copy (Renderer/color.h,
//   size 4), like Clouds.h/PlantMgr.h; Sprite2d.h's copy declares
//   user ctor/dtor with no symbols in the binary, which would
//   make the m_BelowHorizonGrey BSS static reference them.
// - Physical.h / Entity.cpp / GameLogic.cpp / Automobile.h /
//   Bike.h declare minimal local CTimeCycle views (m_CurrentColours
//   as uint8[], a few getters); Cam.cpp, WaterLevel.cpp,
//   Renderer.cpp, Clouds.cpp, Shadows.cpp, PostEffects.cpp,
//   Object.cpp, Ped.cpp, Building.cpp reach the statics through
//   asm-label externals. This header is the canonical layout.
// - CWeather / CCoronas / CCutsceneMgr / MobileSettings /
//   CPostEffects statics and TheCamera are reached through
//   asm-label externals in TimeCycle.cpp (no canonical header
//   for CWeather yet; Camera.h is not included to avoid pulling
//   its whole layout for three offset reads).
//
// Quirks preserved (TERAMATI): see TimeCycle.cpp per function;
// headline ones: Initialise's bool argument is unused and three
// sscanf fields per TIMECYC.DAT line are parsed then discarded;
// AddOne has no m_NumBoxes bounds check; FindFarClipForCoors
// normalises m_bExtraColourOn to 0/1 on restore; CalcColoursForPoint
// caps FogReduction at 65 (not 64) and its vision-FX tail writes
// m_CurrentColours, not the output set.

// CRGBA (Renderer/color.h, size 4). Local copy, see header note.
class CRGBA {
public:
    uint8 r; // 0x00
    uint8 g; // 0x01
    uint8 b; // 0x02
    uint8 a; // 0x03

    CRGBA() = default;
    CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_); // external 0x6C5998
};
VALIDATE_SIZE(CRGBA, 0x4);
VALIDATE_OFFSET(CRGBA, r, 0x0);
VALIDATE_OFFSET(CRGBA, a, 0x3);

// RQVector (DWARF size 0x10): one colour-grade row.
struct RQVector {
    float arr[4]; // 0x00
};
VALIDATE_SIZE(RQVector, 0x10);
VALIDATE_OFFSET(RQVector, arr, 0x0);

// CColourSet (TimeCycle.h:48, size 0xDC). Member order/offsets
// DWARF. Note the 0x4E..0x4F and 0xA2..0xA3 padding holes.
class CColourSet {
public:
    float m_fAmbientRed;                      // 0x00
    float m_fAmbientGreen;                    // 0x04
    float m_fAmbientBlue;                     // 0x08
    float m_fAmbientRed_Obj;                  // 0x0C
    float m_fAmbientGreen_Obj;                // 0x10
    float m_fAmbientBlue_Obj;                 // 0x14
    float m_fAmbientRed_BeforeBrightness;     // 0x18
    float m_fAmbientGreen_BeforeBrightness;   // 0x1C
    float m_fAmbientBlue_BeforeBrightness;    // 0x20
    uint16 m_nSkyTopRed;                      // 0x24
    uint16 m_nSkyTopGreen;                    // 0x26
    uint16 m_nSkyTopBlue;                     // 0x28
    uint16 m_nSkyBottomRed;                   // 0x2A
    uint16 m_nSkyBottomGreen;                  // 0x2C
    uint16 m_nSkyBottomBlue;                   // 0x2E
    uint16 m_nSunCoreRed;                     // 0x30
    uint16 m_nSunCoreGreen;                   // 0x32
    uint16 m_nSunCoreBlue;                    // 0x34
    uint16 m_nSunCoronaRed;                   // 0x36
    uint16 m_nSunCoronaGreen;                  // 0x38
    uint16 m_nSunCoronaBlue;                   // 0x3A
    float m_fSunSize;                         // 0x3C
    float m_fSpriteSize;                      // 0x40
    float m_fSpriteBrightness;                // 0x44
    int16 m_nShadowStrength;                  // 0x48
    int16 m_nLightShadowStrength;             // 0x4A
    int16 m_nPoleShadowStrength;              // 0x4C
    float m_fFarClip;                         // 0x50
    float m_fFogStart;                        // 0x54
    float m_fLightsOnGroundBrightness;        // 0x58
    uint16 m_nLowCloudsRed;                   // 0x5C
    uint16 m_nLowCloudsGreen;                 // 0x5E
    uint16 m_nLowCloudsBlue;                  // 0x60
    uint16 m_nFluffyCloudsBottomRed;          // 0x62
    uint16 m_nFluffyCloudsBottomGreen;        // 0x64
    uint16 m_nFluffyCloudsBottomBlue;         // 0x66
    float m_fWaterRed;                        // 0x68
    float m_fWaterGreen;                      // 0x6C
    float m_fWaterBlue;                       // 0x70
    float m_fWaterAlpha;                      // 0x74
    float m_fPostFx1Red;                      // 0x78
    float m_fPostFx1Green;                    // 0x7C
    float m_fPostFx1Blue;                     // 0x80
    float m_fPostFx1Alpha;                    // 0x84
    float m_fPostFx2Red;                      // 0x88
    float m_fPostFx2Green;                     // 0x8C
    float m_fPostFx2Blue;                     // 0x90
    float m_fPostFx2Alpha;                    // 0x94
    float m_fCloudAlpha;                      // 0x98
    int32 m_nHighLightMinIntensity;           // 0x9C
    uint16 m_nWaterFogAlpha;                  // 0xA0
    float m_fDirectionalLightMultiplier;      // 0xA4
    float m_fLODMultiplier;                   // 0xA8
    RQVector m_vRedGrade;                     // 0xAC
    RQVector m_vGreenGrade;                   // 0xBC
    RQVector m_vBlueGrade;                    // 0xCC

    CColourSet() = default;
    // External (separate ledger class): fills from the
    // [time][weather] tables below. 0x501E6C.
    CColourSet(int32 time, int32 weather);
    // External: *this = a*f1 + b*f2 (per-field, 0x5023E8).
    void Interpolate(CColourSet* a, CColourSet* b, float f1,
                     float f2, bool flag);
};
VALIDATE_SIZE(CColourSet, 0xDC);
VALIDATE_OFFSET(CColourSet, m_fAmbientRed_Obj, 0xC);
VALIDATE_OFFSET(CColourSet, m_nSkyTopRed, 0x24);
VALIDATE_OFFSET(CColourSet, m_fSunSize, 0x3C);
VALIDATE_OFFSET(CColourSet, m_nShadowStrength, 0x48);
VALIDATE_OFFSET(CColourSet, m_fFarClip, 0x50);
VALIDATE_OFFSET(CColourSet, m_fWaterRed, 0x68);
VALIDATE_OFFSET(CColourSet, m_fPostFx1Red, 0x78);
VALIDATE_OFFSET(CColourSet, m_nHighLightMinIntensity, 0x9C);
VALIDATE_OFFSET(CColourSet, m_fLODMultiplier, 0xA8);
VALIDATE_OFFSET(CColourSet, m_vRedGrade, 0xAC);
VALIDATE_OFFSET(CColourSet, m_vBlueGrade, 0xCC);

// CTimeCycleBox (DWARF size 0x28). m_lodMult is UInt8 in DWARF;
// AddOne stores 128 there for lod > 4 (see TimeCycle.cpp).
class CTimeCycleBox {
public:
    CBox m_bBox;        // 0x00
    int16 m_farClip;    // 0x18
    uint8 m_lodMult;    // 0x1A
    int32 m_index;      // 0x1C
    float m_percentage; // 0x20
    float m_range;      // 0x24
};
VALIDATE_SIZE(CTimeCycleBox, 0x28);
VALIDATE_OFFSET(CTimeCycleBox, m_farClip, 0x18);
VALIDATE_OFFSET(CTimeCycleBox, m_lodMult, 0x1A);
VALIDATE_OFFSET(CTimeCycleBox, m_index, 0x1C);
VALIDATE_OFFSET(CTimeCycleBox, m_percentage, 0x20);
VALIDATE_OFFSET(CTimeCycleBox, m_range, 0x24);

// CTimeCycle (TimeCycle.h:147, size 1, all-static). Tables are
// [8 times][23 weathers] (DWARF); addresses are libGTASA+offset.
class CTimeCycle {
public:
    static uint8 m_nAmbientRed[8][23];            // 0xBD76A4
    static uint8 m_nAmbientGreen[8][23];          // 0xBD775C
    static uint8 m_nAmbientBlue[8][23];           // 0xBD7814
    static uint8 m_nAmbientRed_Obj[8][23];        // 0xBD78CC
    static uint8 m_nAmbientGreen_Obj[8][23];      // 0xBD7984
    static uint8 m_nAmbientBlue_Obj[8][23];       // 0xBD7A3C
    static uint8 m_nSkyTopRed[8][23];             // 0xBD7AF4
    static uint8 m_nSkyTopGreen[8][23];           // 0xBD7BAC
    static uint8 m_nSkyTopBlue[8][23];            // 0xBD7C64
    static uint8 m_nSkyBottomRed[8][23];          // 0xBD7D1C
    static uint8 m_nSkyBottomGreen[8][23];        // 0xBD7DD4
    static uint8 m_nSkyBottomBlue[8][23];         // 0xBD7E8C
    static uint8 m_nSunCoreRed[8][23];            // 0xBD7F44
    static uint8 m_nSunCoreGreen[8][23];          // 0xBD7FFC
    static uint8 m_nSunCoreBlue[8][23];           // 0xBD80B4
    static uint8 m_nSunCoronaRed[8][23];          // 0xBD816C
    static uint8 m_nSunCoronaGreen[8][23];        // 0xBD8224
    static uint8 m_nSunCoronaBlue[8][23];         // 0xBD82DC
    static int8 m_fSunSize[8][23];                // 0xBD8394
    static int8 m_fSpriteSize[8][23];             // 0xBD844C
    static int8 m_fSpriteBrightness[8][23];       // 0xBD8504
    static uint8 m_nShadowStrength[8][23];        // 0xBD85BC
    static uint8 m_nLightShadowStrength[8][23];   // 0xBD8674
    static uint8 m_nPoleShadowStrength[8][23];    // 0xBD872C
    static int16 m_fFarClip[8][23];               // 0xBD87E4
    static int16 m_fFogStart[8][23];              // 0xBD8954
    static uint8 m_fLightsOnGroundBrightness[8][23]; // 0xBD8AC4
    static uint8 m_nLowCloudsRed[8][23];          // 0xBD8B7C
    static uint8 m_nLowCloudsGreen[8][23];        // 0xBD8C34
    static uint8 m_nLowCloudsBlue[8][23];         // 0xBD8CEC
    static uint8 m_nFluffyCloudsBottomRed[8][23];   // 0xBD8DA4
    static uint8 m_nFluffyCloudsBottomGreen[8][23]; // 0xBD8E5C
    static uint8 m_nFluffyCloudsBottomBlue[8][23];  // 0xBD8F14
    static uint8 m_fWaterRed[8][23];              // 0xBD8FCC
    static uint8 m_fWaterGreen[8][23];            // 0xBD9084
    static uint8 m_fWaterBlue[8][23];             // 0xBD913C
    static uint8 m_fWaterAlpha[8][23];            // 0xBD91F4
    static uint8 m_fPostFx1Red[8][23];            // 0xBD92AC
    static uint8 m_fPostFx1Green[8][23];          // 0xBD9364
    static uint8 m_fPostFx1Blue[8][23];           // 0xBD941C
    static uint8 m_fPostFx1Alpha[8][23];          // 0xBD94D4
    static uint8 m_fPostFx2Red[8][23];            // 0xBD958C
    static uint8 m_fPostFx2Green[8][23];          // 0xBD9644
    static uint8 m_fPostFx2Blue[8][23];           // 0xBD96FC
    static uint8 m_fPostFx2Alpha[8][23];          // 0xBD97B4
    static uint8 m_fCloudAlpha[8][23];            // 0xBD986C
    static uint8 m_nHighLightMinIntensity[8][23]; // 0xBD9924
    static uint8 m_nWaterFogAlpha[8][23];         // 0xBD99DC
    static uint8 m_nDirectionalMult[8][23];       // 0xBD9A94
    static RQVector m_vRedGrade[8][23];           // 0xBDA050
    static RQVector m_vGreenGrade[8][23];         // 0xBDABD0
    static RQVector m_vBlueGrade[8][23];          // 0xBDB750
    static CColourSet m_CurrentColours;           // 0xBD75C8
    static CTimeCycleBox m_aBoxes[32];            // 0xBD9B4C
    static int32 m_NumBoxes;                      // 0xBDA04C
    static uint32 m_CurrentStoredValue;           // 0xBDC2D0
    static CVector m_VectorToSun[16];             // 0xBDC2D4
    static float m_fShadowFrontX[16];             // 0xBDC394
    static float m_fShadowFrontY[16];             // 0xBDC3D4
    static float m_fShadowSideX[16];              // 0xBDC414
    static float m_fShadowSideY[16];              // 0xBDC454
    static float m_fShadowDisplacementX[16];       // 0xBDC494
    static float m_fShadowDisplacementY[16];       // 0xBDC4D4
    static int32 m_FogReduction;                  // 0xBDC514
    static int32 m_ExtraColour;                   // 0xBDC518
    static int32 m_ExtraColourWeatherType;        // 0xBDC51C
    static int32 m_bExtraColourOn; // DWARF bool32, 0xBDC520
    static float m_ExtraColourInter;              // 0xBDC524
    static CRGBA m_BelowHorizonGrey;              // 0xBDC528
    static float m_BrightnessAddedToAmbientRed;   // 0xBDC538
    static float m_BrightnessAddedToAmbientGreen; // 0xBDC53C
    static float m_BrightnessAddedToAmbientBlue;  // 0xBDC540
    static CVector m_vecDirnLightToSun;           // 0xBDC52C

    static void Initialise(bool); // 0x55D4A0, arg unused
    static void Update();         // 0x502ADC
    static void CalcColoursForPoint(CVector pos,
                                    CColourSet* colours); // 0x502B0C
    static void FindTimeCycleBox(CVector pos,
                                 CTimeCycleBox** box,
                                 float* percentage, bool lod,
                                 bool farClip,
                                 CTimeCycleBox* exclude); // 0x503E58
    static void SetConstantParametersForPostFX(); // 0x503FFC
    static float FindFarClipForCoors(CVector pos); // 0x5040AC
    static void StartExtraColour(int32 colour, bool flag); // 0x504130
    static void StopExtraColour(bool flag);        // 0x504194
    static void AddOne(CBox& box, int16 farClip, int32 index,
                       float percentage, float range,
                       float lodMult); // 0x5041B4
    static void Shutdown();     // 0x50421C, empty
    static void InitForRestart(); // 0x504220
    static float GetAmbientRed();   // 0x50423C
    static float GetAmbientGreen(); // 0x50425C
    static float GetAmbientBlue();  // 0x50427C
    static float GetAmbientRed_Obj();   // 0x50429C
    static float GetAmbientGreen_Obj(); // 0x5042AC
    static float GetAmbientBlue_Obj();  // 0x5042BC
    static float GetAmbientRed_BeforeBrightness();   // 0x5042CC
    static float GetAmbientGreen_BeforeBrightness(); // 0x5042EC
    static float GetAmbientBlue_BeforeBrightness();  // 0x50430C
};

VALIDATE_SIZE(CTimeCycle, 0x1);
