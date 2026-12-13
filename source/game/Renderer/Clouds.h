#pragma once

#include "../Core/Vector.h"

// CClouds — original in Renderer/clouds.cpp (DWARF decl
// Renderer/clouds.h:24, size 0x01, all-static). All 21 ledger
// CClouds functions reimplemented in Clouds.cpp from the arm64
// disassembly of the locked target at 0x6C2710..0x6C5998.
// Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (DWARF/disassembly/relocations of the
// locked build) unless marked INFERENSI / BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CRGBA below is a local trivial copy (Renderer/color.h,
//   size 4): Sprite2d.h's canonical copy declares a user
//   default ctor/dtor with no symbols in the binary, which
//   would make the BSS statics below reference them. For the
//   same reason Clouds.cpp reaches CSprite and
//   CPostEffects::ImmediateModeRenderStates* through asm-label
//   externals instead of including Sprite.h/PostEffects.h
//   (both define CRGBA). One definition must win.
// - TheCamera / Scene / gpCloudTex / gpMoonMask /
//   gpCoronaTexture / TempVertexBuffer and the CWeather /
//   CTimeCycle / CClock / CTimer / CGame / CCullZones /
//   MobileSettings statics are reached through asm-label
//   externals with minimal local views (fields by offset);
//   fuller declarations exist in Core/Camera.h, Core/Game.h,
//   Core/Clock.h, Core/Timer.h and HUD/SelectScreen.h.
// - CRGBA(uint8,uint8,uint8,uint8) (0x6C5998, right after this
//   TU) has no strong definition in the repo yet; Clouds.cpp
//   calls it as an external.
//
// Quirks preserved (TERAMATI):
// - Shutdown destroys gpCloudTex[0..1] and ms_vc.pTexture[0]
//   but never gpMoonMask.
// - Update: CloudRotation is not scaled by the time step,
//   IndividualRotation is (and truncates through uint32).
// - Render moon: a failed CalcScreenCoors leaves blend states
//   (10,5)/(11,2) unrestored; the star sprites pass alpha 0.
// - VolumetricClouds_Create always returns -1; with a null
//   position it (re)creates all 180 slots around the camera,
//   with a position it creates up to 5 and the z offset
//   accumulates across them (x/y do not).
// - VolumetricClouds_GetFirstFreeSlot only scans
//   m_VolumetricCloudsUsedNum slots; Delete clamps the index
//   into [0,179] (MovingFog_Delete into [0,49]) instead of
//   rejecting it, so Delete(-1) clears slot 0.
// - RenderSkyPolys calls FindPlayerVehicle twice when the
//   first call returns a vehicle whose type field is not 4.
// - MovingFogRender tail-calls MovingFog_Update, but only on
//   the path that actually rendered; early-outs skip it.
// - MovingFog_Update creates fog at the camera position in
//   every unused slot below the quality count, every call.

struct RwTexture; // RenderWare, incomplete here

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

class CClouds {
public:
    // volumeClouds (clouds.h:82, size 0x16B0, DWARF).
    struct volumeClouds {
        bool bUsed[180];        // 0x0000
        bool bJustCreated[180]; // 0x00B4
        CVector pos[180];       // 0x0168
        CVector size[180];      // 0x09D8
        int32 alpha[180];       // 0x1248
        RwTexture* pTexture[1]; // 0x1518
        CVector quadNormal[3];  // 0x1520
        float modelX[18];       // 0x1544
        float modelY[18];       // 0x158C
        float modelZ[18];       // 0x15D4
        float modelU[18];       // 0x161C
        float modelV[18];       // 0x1664
    };

    // movingFog (clouds.h:135, size 0x0600, DWARF).
    struct movingFog {
        bool bUsed[50];       // 0x0000
        // 0x0032..0x0033 padding
        CVector pos[50];      // 0x0034
        float fSize[50];      // 0x028C
        float fAlpha[50];     // 0x0354
        float fAlphaMax[50];  // 0x041C
        CVector windVector;   // 0x04E4
        float fSpeedFactor[50]; // 0x04F0
        float modelU[6];      // 0x05B8, never written here
        float modelV[6];      // 0x05D0, never written here
        int32 quadVT[6];      // 0x05E8
    };

    // Statics (addresses TERAMATI via nm; .data initial values
    // density 1.0, heightSwitch true, windMoveFactor 0.1).
    static float CloudRotation;       // 0xCC4CF0
    static uint32 IndividualRotation; // 0xCC4CF4
    static CRGBA ms_colourTop;        // 0xCC4CF8, unused here
    static CRGBA ms_colourBottom;     // 0xCC4CFC, unused here
    static float ms_horizonZ;         // 0xCC4D00, unused here
    static float ms_cameraRoll;       // 0xCC4D04
    static float ms_HorizonTilt;      // 0xCC4D08, unused here
    static float m_fFrothIntensity;   // 0xCC4D0C, unused here
    static CVector m_FrothCoors;      // 0xCC4D10, unused here
    static float m_fVolumetricCloudDensity;    // 0x88DFDC = 1
    static int32 m_VolumetricCloudsUsedNum;    // 0xCC4D1C
    static bool m_bVolumetricCloudHeightSwitch; // 0x88DFE0 = 1
    static float m_fVolumetricCloudMaxDistance; // 0xCC4D20
    static float m_fVolumetricCloudWindMoveFactor; // 0x88DFE4
    static volumeClouds ms_vc; // 0xCC4D28
    static movingFog ms_mf;    // 0xCC63D8

    static void Init();     // 0x6C2710
    static void Shutdown(); // 0x6C2A10
    static void Update();   // 0x6C2A5C
    // Moon, stars, low clouds, rainbow, shooting star.
    static void Render();   // 0x6C2AF8
    // Appends one quad (indices v+0,v+2,v+1 / v+1,v+2,v+3) to
    // TempVertexBuffer; first colour on verts 0/1, second on
    // 2/3, alpha forced 255, UVs zeroed.
    static void SetUpOneSkyPoly(CVector v1, CVector v2,
                                CVector v3, CVector v4,
                                uint8 r1, uint8 g1, uint8 b1,
                                uint8 r2, uint8 g2,
                                uint8 b2); // 0x6C3700
    static void RenderSkyPolys();        // 0x6C37FC
    static void RenderBottomFromHeight(); // 0x6C3E80

    static void VolumetricCloudsInit(); // 0x6C2808
    static int32 VolumetricClouds_GetFirstFreeSlot(); // 0x6C4548
    static void VolumetricClouds_Delete(int32 index); // 0x6C4584
    // Always returns -1 (quirk). Null position: all 180 slots
    // around the camera. Otherwise up to 5 around *pos.
    static int32 VolumetricClouds_Create(CVector* pos); // 0x6C45AC
    // min(Scene camera far plane, 600).
    static float VolumetricCloudsGetMaxDistance(); // 0x6C4954
    static void VolumetricCloudsRender();          // 0x6C4974

    static void MovingFogInit(); // 0x6C29C8
    // CWeather::Foggyness_SF.
    static float MovingFog_GetFXIntensity(); // 0x6C51C0
    static CVector MovingFog_GetWind();      // 0x6C51D0
    static int32 MovingFog_GetFirstFreeSlot(); // 0x6C51E8
    static void MovingFog_Delete(int32 index); // 0x6C5210
    static void MovingFog_Create(CVector* pos); // 0x6C5230
    static void MovingFog_Update();             // 0x6C5384
    // Renders, then tail-calls MovingFog_Update.
    static void MovingFogRender(); // 0x6C552C
};

VALIDATE_SIZE(CClouds, 0x1);
VALIDATE_SIZE(CClouds::volumeClouds, 0x16B0);
VALIDATE_OFFSET(CClouds::volumeClouds, bUsed, 0x0);
VALIDATE_OFFSET(CClouds::volumeClouds, bJustCreated, 0xB4);
VALIDATE_OFFSET(CClouds::volumeClouds, pos, 0x168);
VALIDATE_OFFSET(CClouds::volumeClouds, size, 0x9D8);
VALIDATE_OFFSET(CClouds::volumeClouds, alpha, 0x1248);
VALIDATE_OFFSET(CClouds::volumeClouds, pTexture, 0x1518);
VALIDATE_OFFSET(CClouds::volumeClouds, quadNormal, 0x1520);
VALIDATE_OFFSET(CClouds::volumeClouds, modelX, 0x1544);
VALIDATE_OFFSET(CClouds::volumeClouds, modelY, 0x158C);
VALIDATE_OFFSET(CClouds::volumeClouds, modelZ, 0x15D4);
VALIDATE_OFFSET(CClouds::volumeClouds, modelU, 0x161C);
VALIDATE_OFFSET(CClouds::volumeClouds, modelV, 0x1664);
VALIDATE_SIZE(CClouds::movingFog, 0x600);
VALIDATE_OFFSET(CClouds::movingFog, bUsed, 0x0);
VALIDATE_OFFSET(CClouds::movingFog, pos, 0x34);
VALIDATE_OFFSET(CClouds::movingFog, fSize, 0x28C);
VALIDATE_OFFSET(CClouds::movingFog, fAlpha, 0x354);
VALIDATE_OFFSET(CClouds::movingFog, fAlphaMax, 0x41C);
VALIDATE_OFFSET(CClouds::movingFog, windVector, 0x4E4);
VALIDATE_OFFSET(CClouds::movingFog, fSpeedFactor, 0x4F0);
VALIDATE_OFFSET(CClouds::movingFog, modelU, 0x5B8);
VALIDATE_OFFSET(CClouds::movingFog, modelV, 0x5D0);
VALIDATE_OFFSET(CClouds::movingFog, quadVT, 0x5E8);
