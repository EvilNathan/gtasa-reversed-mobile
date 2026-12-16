#pragma once

#include "PostEffects.h" // canonical RwRGBAReal (bacolor.h, 0x10)
                         // + CPostEffects statics

// Lights — original RwStuff/lights.cpp (lights.h). All 25
// ledger symbols of that TU (0x6F5DDC..0x6F69FC)
// reimplemented in Lights.cpp from the arm64 disassembly /
// DWARF of the locked target (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device
// (verified only by Farhan after a real-device test). Claims
// are TERAMATI (DWARF/disassembly/nm of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// LightsCreate (0x55BDCC) is NOT part of this batch: the
// ledger assigns it to Core/Init_overlay.cpp (wrapper-known),
// so the creation of pAmbient/pDirect/pExtraDirectionals
// stays external. Only the globals below (DWARF lights.cpp
// decl lines 46..59, 260, 515..517) are defined here.
//
// RpWorld/RpLight stay incomplete in this header: their
// canonical layouts live in Renderer/RwWorldObj.h, which
// cannot be included next to PostEffects.h (duplicate
// RwRGBA/RwRaster definitions; dedupe at integration).
// Lights.cpp reaches RpLight::object.flags (+0x02),
// object.parent/frame (+0x08) and isMainLight (+0x62) by
// byte offset (TERAMATI; layout in RwWorldObj.h).
//
// Quirks preserved (TERAMATI, details in Lights.cpp):
// - LightsEnable is an empty function; several RpWorld*
//   parameters are ignored entirely (scorched/extra-light
//   functions act on the globals only).
// - SetLightsWithTimeOfDayColour dereferences pDirect
//   (isMainLight = 1) before any null check.
// - Colour writes touch red/green/blue only; alpha of the
//   file-static colours and of the *ForFrame globals is
//   never written (stays 0), and the stack colours in
//   WorldReplaceNormalLightsWithScorched /
//   AddAnExtraDirectionalLight pass an uninitialised alpha
//   to RpLightSetColor. The RwMatrixTag built for
//   RwFrameTransform likewise leaves flags/pads/pos
//   uninitialised.
// - LightsDestroy destroys the frames of pDirect and the
//   extra directionals but not of pAmbient, and is the only
//   function here returning a value (the world argument).
// - SetBrightMarkerColours ignores its float argument;
//   SetAmbientColoursToIndicateRoadGroup indexes the
//   7-entry Indicate tables with group % 7 (negative groups
//   index out of bounds, as in the original).
//
// BELUM TERBUKTI: the original parameter names (INFERENSI
// below from use) and whether lights.h declared the globals
// or only the functions.

struct RpWorld; // baworld.h, size 0xA8 (RwWorldObj.h)
struct RpLight; // balight.h, size 0x68 (RwWorldObj.h)

// ---- lights.cpp globals (DWARF, TERAMATI) -------------------
extern RpLight* pAmbient;                    // 0xD282B0
extern RpLight* pDirect;                     // 0xD282B8
extern RpLight* pExtraDirectionals[3];       // 0xD282C0
extern int32 NumExtraDirLightsInWorld;       // 0xD282D8
extern RwRGBAReal AmbientLightColourForFrame; // 0xD282DC
extern RwRGBAReal
    AmbientLightColourForFrame_PedsCarsAndObjects; // 0xD282EC
extern RwRGBAReal DirectionalLightColourForFrame;  // 0xD282FC
extern RwRGBAReal DirectionalLightColourFromDay;   // 0xD2830C
extern float LightStrengths[3];                    // 0xD2831C
extern RwRGBAReal FullLight; // 0x88F5F8, init {1,1,1,1}
extern uint8 IndicateR[7];   // 0x88F608
extern uint8 IndicateG[7];   // 0x88F60F
extern uint8 IndicateB[7];   // 0x88F616

// ---- lights.cpp API (addresses TERAMATI) --------------------
// The file-static colours AmbientLightColour /
// DirectionalLightColour / originalAmbientColour /
// originalDirectionalColour (0xD28328/0xD28338/0xD28348/
// 0xD28358) are declared only in Lights.cpp.
void SetLightsWithTimeOfDayColour(RpWorld* world); // 0x6F5DDC
void LightsEnable(int32 enable);                   // 0x6F6054
RpWorld* LightsDestroy(RpWorld* world);            // 0x6F6058
void WorldReplaceNormalLightsWithScorched(RpWorld* world,
                                          float intensity);
                                                   // 0x6F6150
void WorldReplaceScorchedLightsWithNormal(RpWorld* world);
                                                   // 0x6F6194
void AddAnExtraDirectionalLight(RpWorld* world, float dirX,
                                float dirY, float dirZ,
                                float red, float green,
                                float blue);       // 0x6F61D0
void RemoveExtraDirectionalLights(RpWorld* world); // 0x6F6300
void SetAmbientAndDirectionalColours(float mult);  // 0x6F6330
void SetFlashyColours(float mult);                 // 0x6F63C0
void SetFlashyColours_Mild(float mult);            // 0x6F64B0
void SetBrightMarkerColours(float mult);           // 0x6F65B0
void ReSetAmbientAndDirectionalColours();          // 0x6F6628
void DeActivateDirectional();                      // 0x6F6664
void ActivateDirectional();                        // 0x6F6678
void SetAmbientColoursToIndicateRoadGroup(int32 group);
                                                   // 0x6F6690
void SetFullAmbient();                             // 0x6F6720
void SetAmbientColours();                          // 0x6F6738
void SetAmbientColours(RwRGBAReal* colour);        // 0x6F6750
void SetDirectionalColours(RwRGBAReal* colour);    // 0x6F676C
void SetLightColoursForPedsCarsAndObjects(float mult);
                                                   // 0x6F6788
void SetLightsForInfraredVisionHeatObjects();      // 0x6F686C
void StoreAndSetLightsForInfraredVisionHeatObjects();
                                                   // 0x6F68B0
void RestoreLightsForInfraredVisionHeatObjects();  // 0x6F6924
void SetLightsForInfraredVisionDefaultObjects();   // 0x6F6960
void SetLightsForNightVision();                    // 0x6F69B0
