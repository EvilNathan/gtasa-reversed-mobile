#pragma once

#include "../../core/Types.h"

// CPostEffects — original in Renderer/PostEffects.cpp (+ Save/Load in
// SaveLoad/savegame_overlay.cpp). DWARF decl PostEffects.h:368, size
// 0x01, static-only. Bodies in PostEffects.cpp from the arm64
// disassembly of the locked target: the 46 ledger CPostEffects
// symbols (0x582A10 Save, 0x5837A8 Load, 0x6D68C0..0x6DB11C rest).
// Status: reversed, NOT yet verified on device (verified only by
// Farhan after a real-device test).
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// CONFLICTS / DEDUPE for the coordinator (do not include together):
// - CRGBA / RwRGBA / RwRGBAReal / RwRect / RwRaster / RwIm2DVertex
//   are defined locally here (minimal, DWARF layout). Other local
//   definitions exist: CRGBA+CSprite2d in HUD/Radar.h, CRGBA in
//   Core/WaterLevel.h and Vehicles/Automobile.h, RwRGBA in
//   ModelInfo/VehicleModelInfo.h and Objects/ProcObjects.h.
//   Dedupe into one shared header at integration time.
// - Partial CPostEffects declarations exist in Core/Cheat.cpp
//   (m_bHeatHazeFX as uint8; DWARF says bool, same symbol/size),
//   Core/Streaming.cpp, Core/Camera.cpp, Core/Cam.cpp and
//   Core/WaterLevel.cpp (asm-label statics). Replace with this
//   header at integration.
// - FindPlayerSpeed: Collision/Collision.h has the correct
//   CVector* return (0x4F0378); Core/Camera.cpp and
//   Vehicles/CarCtrl.cpp declare a CVector return (wrong).

// ---- RenderWare minimal types (DWARF layout, TERAMATI) ----

struct RwRGBA { // 4 bytes, trivial: passed packed in one register
    uint8 r, g, b, a;
};
VALIDATE_SIZE(RwRGBA, 0x4);

struct RwRGBAReal {
    float red, green, blue, alpha;
};
VALIDATE_SIZE(RwRGBAReal, 0x10);
VALIDATE_OFFSET(RwRGBAReal, alpha, 0xC);

struct RwRect {
    int32 x, y, w, h;
};
VALIDATE_SIZE(RwRect, 0x10);
VALIDATE_OFFSET(RwRect, w, 0x8);

struct RwRaster { // DWARF size 0x48; only fields this TU touches
    RwRaster* parent;   // 0x00
    uint8* cpPixels;    // 0x08
    uint8* palette;     // 0x10
    int32 width;        // 0x18
    int32 height;       // 0x1C
    int32 depth;        // 0x20
    int32 stride;       // 0x24
    int16 nOffsetX;     // 0x28
    int16 nOffsetY;     // 0x2A
    uint8 _pad2C[0x48 - 0x2C];
};
VALIDATE_SIZE(RwRaster, 0x48);
VALIDATE_OFFSET(RwRaster, width, 0x18);
VALIDATE_OFFSET(RwRaster, depth, 0x20);

struct RwCamera; // incomplete; accessed by offset in the .cpp

// RwIm2DVertex is a typedef of RwOpenGLVertex (DWARF), size 0x1C.
struct RwOpenGLVertex {
    float x, y, z, rhw;     // 0x00..0x0C
    uint8 r, g, b, a;       // 0x10..0x13
    float s, t;             // 0x14, 0x18
};
using RwIm2DVertex = RwOpenGLVertex;
VALIDATE_SIZE(RwOpenGLVertex, 0x1C);
VALIDATE_OFFSET(RwOpenGLVertex, r, 0x10);
VALIDATE_OFFSET(RwOpenGLVertex, s, 0x14);
VALIDATE_OFFSET(RwOpenGLVertex, t, 0x18);

struct RwUInt128 { // INFERENSI size; only used as pointer here
    uint64 v[2];
};
VALIDATE_SIZE(RwUInt128, 0x10);

// CRGBA: 4 bytes. The (r,g,b,a) ctor is external (0x6C5998,
// _ZN5CRGBAC1Ehhhh); no default ctor symbol exists in the binary,
// statics are zero-initialised in .bss (TERAMATI).
struct CRGBA {
    uint8 r, g, b, a;
    CRGBA() = default;
    CRGBA(uint8 r, uint8 g, uint8 b, uint8 a);
};
VALIDATE_SIZE(CRGBA, 0x4);

struct CPed; // incomplete; accessed by offset in the .cpp

// Render-state enum values used by this TU (TERAMATI from the
// ImmediateModeRenderStates* bodies): 1 texture, 2 textureAddress,
// 6 zTest, 7 shadeMode, 8 zWrite, 9 textureFilter, 10 blendSrc,
// 11 blendDst, 12 vertexAlpha, 14 fog, 20 cullMode, 21..26
// stencil-ish states in HeatHazeFX (names BELUM TERBUKTI).
enum RwRenderState : int32 {
    rwRENDERSTATETEXTURERASTER = 1,
    rwRENDERSTATETEXTUREADDRESS = 2,
    rwRENDERSTATEZTESTENABLE = 6,
    rwRENDERSTATESHADEMODE = 7,
    rwRENDERSTATEZWRITEENABLE = 8,
    rwRENDERSTATETEXTUREFILTER = 9,
    rwRENDERSTATESRCBLEND = 10,
    rwRENDERSTATEDESTBLEND = 11,
    rwRENDERSTATEVERTEXALPHAENABLE = 12,
    rwRENDERSTATEFOGENABLE = 14,
    rwRENDERSTATECULLMODE = 20,
};

class CPostEffects {
public:
    // Immediate-mode filter state (DWARF PostEffects.h:500,
    // size 0x160). Rw* enum fields are int32 in DWARF (RwBool too).
    struct imf {
        float screenZ;              // 0x00
        float recipCameraZ;         // 0x04
        RwRaster* pRasterDrawBuffer; // 0x08
        int32 sizeDrawBufferX;      // 0x10
        int32 sizeDrawBufferY;      // 0x14
        float fFrontBufferU1;       // 0x18
        float fFrontBufferV1;       // 0x1C
        float fFrontBufferU2;       // 0x20
        float fFrontBufferV2;       // 0x24
        RwIm2DVertex triangle[3];   // 0x28
        float uMinTri;              // 0x7C
        float uMaxTri;              // 0x80
        float vMinTri;              // 0x84
        float vMaxTri;              // 0x88
        RwIm2DVertex quad[6];       // 0x8C (only [0..3] used here)
        int32 blendSrc;             // 0x134 RwBlendFunction
        int32 blendDst;             // 0x138
        int32 bFog;                 // 0x13C RwBool
        int32 cullMode;             // 0x140 RwCullMode
        int32 bZTest;               // 0x144 RwBool
        int32 bZWrite;              // 0x148 RwBool
        int32 shadeMode;            // 0x14C RwShadeMode
        int32 bVertexAlpha;         // 0x150 RwBool
        int32 textureAddress;       // 0x154 RwTextureAddressMode
        int32 textureFilter;        // 0x158 RwTextureFilterMode
    };

    // ---- statics (address in locked build / initial value) ----
    static imf ms_imf;                              // 0xCEA540
    static float m_colour1Multiplier;               // 0x88EC38 = 1.0
    static float m_colour2Multiplier;               // 0x88EC3C = 1.0
    // DWARF members with NO symbol in the binary (TERAMATI): the
    // real storage is function-local statics in Render/MobileRender.
    // Declared only, never defined.
    static float m_extraMultiplier;
    static bool m_SavePhotoInGallery;
    static float SCREEN_EXTRA_MULT_CHANGE_RATE;     // 0x88EC40 = 0.0005
    static float SCREEN_EXTRA_MULT_BASE_CAP;        // 0x88EC44 = 0.35
    static float SCREEN_EXTRA_MULT_BASE_MULT;       // 0x88EC48 = 1.0
    static int32 m_colourLeftUOffset;               // 0x88EC28 = 8
    static int32 m_colourRightUOffset;              // 0x88EC2C = 8
    static int32 m_colourTopVOffset;                // 0x88EC30 = 8
    static int32 m_colourBottomVOffset;             // 0x88EC34 = 8
    static bool m_bSeamRemover;                     // 0x88EB74 = true
    static bool m_bSeamRemoverSeamSearchMode;       // 0xCEA538
    static bool m_bSeamRemoverDebugMode;            // 0xCEA539
    static int32 m_SeamRemoverMode;                 // 0x88EB78 = 1
    static int32 m_SeamRemoverShiftTopLeft;         // 0xCEA53C
    static int32 m_SeamRemoverShiftBottomRight;     // 0x88EB7C = 1
    static bool m_smokeyEnable;                     // 0xCEA6FD
    static int32 m_smokeyStrength;                  // 0x88EC00 = 128
    static int32 m_smokeyDistance;                  // 0x88EC04 = 75
    static bool m_waterEnable;                      // 0xCEA6FE
    static float m_VisionFXDayNightBalance;         // 0x88EB90 = 1.0
    static bool m_bHeatHazeFX;                      // 0xCEA6BD
    static bool m_bHeatHazeMaskModeTest;            // 0xCEA6BE
    static int32 m_HeatHazeFXHourOfDayStart;        // 0x88EBB4 = 10
    static int32 m_HeatHazeFXHourOfDayEnd;          // 0x88EBB8 = 19
    static float m_fHeatHazeFXFadeSpeed;            // 0x88EBBC = 0.05
    static float m_fHeatHazeFXInsideBuildingFadeSpeed; // 0x88EBC0 = 0.5
    static int32 m_HeatHazeFXType;                  // 0xCEA6C0
    static int32 m_HeatHazeFXTypeLast;              // 0x88EBC4 = -1
    static int32 m_HeatHazeFXIntensity;             // 0x88EBC8 = 150
    static int32 m_HeatHazeFXRandomShift;           // 0xCEA6C4
    static int32 m_HeatHazeFXSpeedMin;              // 0x88EBCC = 6
    static int32 m_HeatHazeFXSpeedMax;              // 0x88EBD0 = 10
    static int32 m_HeatHazeFXScanSizeX;             // 0xCEA6C8
    static int32 m_HeatHazeFXScanSizeY;             // 0xCEA6CC
    static int32 m_HeatHazeFXRenderSizeX;           // 0xCEA6D0
    static int32 m_HeatHazeFXRenderSizeY;           // 0xCEA6D4
    static bool m_bDarknessFilter;                  // 0xCEA6D8
    static int32 m_DarknessFilterAlpha;             // 0xCEA6DC
    static int32 m_DarknessFilterAlphaDefault;      // 0x88EBD4 = 170
    static int32 m_DarknessFilterRadiosityIntensityLimit; // 0x88EBD8 = 45
    static bool m_bCCTV;                            // 0xCEA6E0
    static CRGBA m_CCTVcol;                         // 0xCEA6E1
    static bool m_bFog;                             // 0xCEA6E5
    static bool m_bSpeedFX;                         // 0x88EBDC = true
    static bool m_bSpeedFXTestMode;                 // 0xCEA6E6
    static int32 m_SpeedFXAlpha;                    // 0x88EBE0 = 36
    static bool m_bSpeedFXUserFlag;                 // 0x88EBE4 = true
    static bool m_bSpeedFXUserFlagCurrentFrame;     // 0x88EBE5 = true
    static float m_fSpeedFXManualSpeedCurrentFrame; // 0xCEA6E8
    static bool m_bInCutscene;                      // 0xCEA6A3
    static bool m_bNightVision;                     // 0xCEA6A4
    static int32 m_NightVisionGrainStrength;        // 0x88EB94 = 48
    static CRGBA m_NightVisionMainCol;              // 0xCEA6A5
    static float m_fNightVisionSwitchOnFXTime;      // 0x88EB98 = 50.0
    static float m_fNightVisionSwitchOnFXCount;     // 0xCEA6AC
    static float m_fInfraredVisionSwitchOnFXCount;  // 0xCEA6B0
    static bool m_bInfraredVision;                  // 0xCEA6B4
    static int32 m_InfraredVisionGrainStrength;     // 0x88EB9C = 64
    static float m_fInfraredVisionFilterRadius;     // 0x88EBA0 = 0.003
    static RwRGBAReal m_fInfraredVisionHeatObjectCol; // 0x88EBA4 = {1,0,0,1}
    static CRGBA m_InfraredVisionCol;               // 0xCEA6B5
    static CRGBA m_InfraredVisionMainCol;           // 0xCEA6B9
    static bool m_bRadiosity;                       // 0xCEA6EC
    static bool m_bRadiosityLinearFilter;           // 0x88EBE6 = true
    static bool m_bRadiosityStripCopyMode;          // 0x88EBE7 = true
    static int32 m_RadiosityPixelsX;                // 0xCEA6F0
    static int32 m_RadiosityPixelsY;                // 0xCEA6F4
    static int32 m_RadiosityFilterPasses;           // 0x88EBE8 = 2
    static int32 m_RadiosityRenderPasses;           // 0x88EBEC = 1
    static int32 m_RadiosityIntensityLimit;         // 0x88EBF0 = 220
    static int32 m_RadiosityIntensity;              // 0x88EBF4 = 35
    static int32 m_RadiosityFilterUCorrection;      // 0x88EBF8 = 2
    static int32 m_RadiosityFilterVCorrection;      // 0x88EBFC = 2
    static bool m_bRadiosityDebug;                  // 0xCEA6F8
    static bool m_bRadiosityBypassTimeCycleIntensityLimit; // 0xCEA6F9
    static bool m_bDisableAllPostEffect;            // 0xCEA6FA
    static bool m_bSavePhotoFromScript;             // 0xCEA6FB
    static RwUInt128* m_pDmaPkt;                    // 0xCEA708
    static bool m_bGrainEnable;                     // 0xCEA6A0
    static int32 m_grainStrength;                   // 0x88EB80 = 64
    static bool m_bHilightEnable;                   // 0xCEA6A1
    static int32 m_hilightStrength;                 // 0x88EB84 = 128
    static int32 m_hilightScale;                    // 0x88EB88 = 3
    static int32 m_hilightOffset;                   // 0x88EB8C = 2
    static bool m_hilightMblur;                     // 0xCEA6A2
    static int32 m_waterStrength;                   // 0x88EC08 = 64
    static float m_xoffset;                         // 0x88EC0C = 4.0
    static float m_yoffset;                         // 0x88EC10 = 24.0
    static float m_waterSpeed;                      // 0x88EC14 = 0.0015
    static float m_waterFreq;                       // 0x88EC18 = 0.04
    static CRGBA m_waterCol;                        // 0xCEA6FF
    static bool m_bWaterDepthDarkness;              // 0x88EC1C = true
    static float m_fWaterFullDarknessDepth;         // 0x88EC20 = 90.0
    static float m_fWaterFXStartUnderWaterness;     // 0x88EC24 = 0.535
    static bool m_bRainEnable;                      // 0xCEA6FC
    static RwRaster* pRasterFrontBuffer;            // 0xCEA718
    static bool m_bColorEnable;                     // 0x88EC4C = true
    static int32 m_defScreenXPosn;                  // 0xCEA710
    static int32 m_defScreenYPosn;                  // 0xCEA714

    // ---- 46 ledger symbols (address in locked build) ----
    static void Save();                             // 0x582A10
    static void Load();                             // 0x5837A8
    static RwRaster* RasterCreatePostEffects(RwRect rect); // 0x6D68C0
    static void SetupBackBufferVertex();            // 0x6D68E8
    static void ImmediateModeFilterStuffInitialize(); // 0x6D6A3C
    static void HeatHazeFXInit();                   // 0x6D6BC8
    static void Initialise();                       // 0x6D6E30
    static void Update();                           // 0x6D6E34
    static void DoScreenModeDependentInitializations(); // 0x6D6E6C
    static void DrawQuadSetDefaultUVs();            // 0x6D6E80
    static void ImmediateModeRenderStatesStore();   // 0x6D6EA8
    static void ImmediateModeRenderStatesSet();     // 0x6D6F3C
    static void ImmediateModeRenderStatesReStore(); // 0x6D6FC0
    static void DrawQuad(float x, float y, float w, float h,
                         uint8 r, uint8 g, uint8 b, uint8 a,
                         RwRaster* raster);         // 0x6D7054
    static void DrawQuadSetUVs(float a, float b, float c, float d,
                               float e, float f, float g, float h); // 0x6D7134
    static void DrawQuadSetPixelUVs(float a, float b, float c, float d,
                                    float e, float f, float g, float h); // 0x6D7150
    static void Close();                            // 0x6D71A4
    static void ScriptResetForEffects();            // 0x6D71D4
    static void ScriptNightVisionSwitch(bool on);   // 0x6D7224
    static void ScriptInfraredVisionSwitch(bool on); // 0x6D7248
    static void ScriptHeatHazeFXSwitch(bool on);    // 0x6D726C
    static void ScriptDarknessFilterSwitch(bool on, int32 alpha); // 0x6D7280
    static void ScriptCCTVSwitch(bool on);          // 0x6D72C8
    static void Render();                           // 0x6D72DC
    static void Fog();                              // 0x6D7EDC
    static void ColourFilter(RwRGBA col1, RwRGBA col2); // 0x6D82C8
    static void DarknessFilter(int32 alpha);        // 0x6D848C
    static void Radiosity(int32 intensityLimit, int32 filterPasses,
                          int32 renderPasses, int32 intensity); // 0x6D8548
    static void SpeedFX(float speed);               // 0x6D8B00
    static void NightVision(RwRGBA col);            // 0x6D8EC8
    static void Grain(int32 strength, bool enable); // 0x6D9064 (empty)
    static void InfraredVision(RwRGBA col1, RwRGBA col2); // 0x6D9068
    static void HeatHazeFX(float intensity, bool maskMode); // 0x6D9284
    static void UnderWaterRipple(RwRGBA col, float xoff, float ystep,
                                 int32 unused, float speed, float freq); // 0x6D9D54
    static void CCTV();                             // 0x6DA0B4
    static void MobileRender();                     // 0x6DA2B8
    static void NightVisionSetLights();             // 0x6DADC0
    static void SetFilterMainColour(RwRaster* raster, RwRGBA col); // 0x6DADE8
    static void InfraredVisionSetLightsForHeatObjects(); // 0x6DAF3C
    static void InfraredVisionStoreAndSetLightsForHeatObjects(CPed* ped); // 0x6DAF64
    static void InfraredVisionRestoreLightsForHeatObjects(); // 0x6DB020
    static void InfraredVisionSetLightsForDefaultObjects(); // 0x6DB048
    static void FilterFX_StoreAndSetDayNightBalance(); // 0x6DB070
    static void FilterFX_RestoreDayNightBalance();  // 0x6DB0AC
    static bool IsVisionFXActive();                 // 0x6DB0D8
    static void UnderWaterRippleFadeToFX();         // 0x6DB118 (empty)

    // DWARF subprograms with NO symbol in the binary (TERAMATI;
    // inlined or dead in this build). Declared only, never defined.
    static void EffectsOff();
    static bool ShouldSeamRemoverBeUsed();
    static void SeamRemoverBegin();
    static void SeamRemoverEnd();
    static void ResetRwRenderState();
    static void MotionBlur();
    static void SpeedFXUserFlag(bool on);
    static void SpeedFXDisableForThisFrame();
    static void SpeedFXManualSpeedForThisFrame(float speed);
    static float GetWaterFXStartUnderWaterness();
    static void FilterFX_SetConstantParametersForTimeCycle();
    static void DepthOfFieldWithZFog();
    static void OutofFocus();
    static void HighlightGlow();
    static void HeatHaze();
    static void FlashBang();
    static void SmokeyFilter();
    static void SetGrayScaleCLUTRaster256();
    static void RainDropFilter();
    static void GetRasterInfo();
    static void GetZBufferRasterInfo();
    static void InitDMAPkt();
    static void SetUpVideoModeForEngine();
    static void SetDMAPkt();
};

VALIDATE_SIZE(CPostEffects, 0x1);
VALIDATE_SIZE(CPostEffects::imf, 0x160);
VALIDATE_OFFSET(CPostEffects::imf, pRasterDrawBuffer, 0x8);
VALIDATE_OFFSET(CPostEffects::imf, triangle, 0x28);
VALIDATE_OFFSET(CPostEffects::imf, quad, 0x8C);
VALIDATE_OFFSET(CPostEffects::imf, blendSrc, 0x134);
VALIDATE_OFFSET(CPostEffects::imf, textureFilter, 0x158);
