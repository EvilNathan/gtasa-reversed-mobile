// Lights — RwStuff/lights.cpp reimplementation. See Lights.h
// for scope, quirks and conflicts. Bodies follow the arm64
// disassembly of the locked target; float operation order
// matches the instruction sequence (fmadd contraction may
// differ by compiler, as in the original build).

#include "Lights.h"

#include "../Core/Game.h"   // CGame::currArea
#include "../Core/Timer.h"  // CTimer::m_snTimeInMilliseconds
#include "../Maths/Maths.h" // CrossProduct, RwMatrixTag/RwV3d
                            // (Quaternion.h), RwMatrixUpdate
#include "Weather.h"        // CWeather::LightningFlash

#include <cmath>

// ---- externals ------------------------------------------------
// RenderWare (not reversed yet / wrapper-known in the ledger).
struct RwFrame; // baframe.h, size 0xC8
enum RwOpCombineType : int32;
RpLight* RpLightSetColor(RpLight* light,
                         const RwRGBAReal* colour); // 0x2BD930
RpWorld* RpWorldRemoveLight(RpWorld* world,
                            RpLight* light);        // 0x2C85F4
int32 RpLightDestroy(RpLight* light);               // 0x2BE210 (RwBool)
void RwFrameDestroy(RwFrame* frame);                // 0x26FD08
RwFrame* RwFrameUpdateObjects(RwFrame* frame);      // 0x26F7B4
RwFrame* RwFrameTransform(RwFrame* frame,
                          const RwMatrixTag* matrix,
                          RwOpCombineType combine); // 0x270178 

// CTimeCycle / CCoronas are reached through asm labels:
// Core/TimeCycle.h and Renderer/Coronas.h cannot be included
// next to PostEffects.h (duplicate CRGBA / RwRGBA layouts).
// The getters are already reversed (Core/TimeCycle.cpp).
float ext_GetAmbientRed() asm("_ZN10CTimeCycle13GetAmbientRedEv");
float ext_GetAmbientGreen()
    asm("_ZN10CTimeCycle15GetAmbientGreenEv");
float ext_GetAmbientBlue()
    asm("_ZN10CTimeCycle14GetAmbientBlueEv");
float ext_GetAmbientRed_Obj()
    asm("_ZN10CTimeCycle17GetAmbientRed_ObjEv");
float ext_GetAmbientGreen_Obj()
    asm("_ZN10CTimeCycle19GetAmbientGreen_ObjEv");
float ext_GetAmbientBlue_Obj()
    asm("_ZN10CTimeCycle18GetAmbientBlue_ObjEv");
// CColourSet m_CurrentColours (size 0xDC): only
// m_nSkyTopRed/Green/Blue (uint16 0x24/0x26/0x28) and
// m_fDirectionalLightMultiplier (float 0xA4) are read here.
extern uint8 ext_CurrentColours[]
    asm("_ZN10CTimeCycle16m_CurrentColoursE");
extern CVector ext_vecDirnLightToSun
    asm("_ZN10CTimeCycle19m_vecDirnLightToSunE");
extern float ext_BrightnessAddedToAmbientRed
    asm("_ZN10CTimeCycle29m_BrightnessAddedToAmbientRedE");
extern float ext_BrightnessAddedToAmbientGreen
    asm("_ZN10CTimeCycle31m_BrightnessAddedToAmbientGreenE");
extern float ext_BrightnessAddedToAmbientBlue
    asm("_ZN10CTimeCycle30m_BrightnessAddedToAmbientBlueE");
extern float ext_LightsMult asm("_ZN8CCoronas10LightsMultE");

// ---- globals (DWARF lights.cpp:46..59, 260, 515..517) --------
RpLight* pAmbient;
RpLight* pDirect;
RpLight* pExtraDirectionals[3];
int32 NumExtraDirLightsInWorld;
RwRGBAReal AmbientLightColourForFrame;
RwRGBAReal AmbientLightColourForFrame_PedsCarsAndObjects;
RwRGBAReal DirectionalLightColourForFrame;
RwRGBAReal DirectionalLightColourFromDay;
float LightStrengths[3];
RwRGBAReal FullLight = {1.0f, 1.0f, 1.0f, 1.0f};
uint8 IndicateR[7] = {0, 255, 0, 0, 255, 255, 0};
uint8 IndicateG[7] = {0, 0, 255, 0, 255, 0, 255};
uint8 IndicateB[7] = {0, 0, 0, 255, 0, 255, 255};

// File-static colours (nm _ZL18AmbientLightColour etc.).
// Alpha is never written anywhere in this TU (quirk).
static RwRGBAReal AmbientLightColour;     // 0xD28328
static RwRGBAReal DirectionalLightColour; // 0xD28338
static RwRGBAReal originalAmbientColour;     // 0xD28348
static RwRGBAReal originalDirectionalColour; // 0xD28358

namespace {

// RpLight byte offsets (layout in RwWorldObj.h, TERAMATI).
uint8& LightFlags(RpLight* light) {
    return *reinterpret_cast<uint8*>(
        reinterpret_cast<char*>(light) + 0x02);
}
RwFrame* LightFrame(RpLight* light) {
    return *reinterpret_cast<RwFrame**>(
        reinterpret_cast<char*>(light) + 0x08);
}
uint8& LightIsMain(RpLight* light) {
    return *reinterpret_cast<uint8*>(
        reinterpret_cast<char*>(light) + 0x62);
}

void SetColourRGB(RwRGBAReal& colour, float red, float green,
                  float blue) {
    colour.red = red;
    colour.green = green;
    colour.blue = blue;
}

} // namespace

// 0x6F5DDC. The world argument is unused.
void SetLightsWithTimeOfDayColour(RpWorld*) {
    LightIsMain(pDirect) = 1; // dereferenced before any check
    if (pAmbient) {
        AmbientLightColourForFrame.red =
            ext_GetAmbientRed() * ext_LightsMult;
        AmbientLightColourForFrame.green =
            ext_GetAmbientGreen() * ext_LightsMult;
        AmbientLightColourForFrame.blue =
            ext_GetAmbientBlue() * ext_LightsMult;
        AmbientLightColourForFrame_PedsCarsAndObjects.red =
            ext_GetAmbientRed_Obj() * ext_LightsMult * 1.5f;
        AmbientLightColourForFrame_PedsCarsAndObjects.green =
            ext_GetAmbientGreen_Obj() * ext_LightsMult * 1.5f;
        AmbientLightColourForFrame_PedsCarsAndObjects.blue =
            ext_GetAmbientBlue_Obj() * ext_LightsMult * 1.5f;
        if (CWeather::LightningFlash) {
            SetColourRGB(AmbientLightColourForFrame, 1.0f, 1.0f,
                         1.0f);
            SetColourRGB(
                AmbientLightColourForFrame_PedsCarsAndObjects,
                1.0f, 1.0f, 1.0f);
        }
        RpLightSetColor(pAmbient, &AmbientLightColourForFrame);
    }
    if (pDirect) {
        const uint16* skyTop = reinterpret_cast<const uint16*>(
            ext_CurrentColours + 0x24);
        const float skyRed = skyTop[0] / 255.0f;
        const float skyGreen = skyTop[1] / 255.0f;
        const float skyBlue = skyTop[2] / 255.0f;
        const float directionalMultiplier =
            *reinterpret_cast<const float*>(ext_CurrentColours +
                                            0xA4);
        float grey = directionalMultiplier * 255.0f;
        grey *= 1.0f / 256.0f;
        grey = ext_LightsMult * grey;
        grey *= 1.5f;
        SetColourRGB(DirectionalLightColourForFrame, grey, grey,
                     grey);
        SetColourRGB(DirectionalLightColourFromDay,
                     skyRed + (0.33f - skyRed) * 0.65f,
                     skyGreen + (0.23f - skyGreen) * 0.75f,
                     skyBlue + (0.23f - skyBlue) * 0.75f);
        RpLightSetColor(pDirect,
                        &DirectionalLightColourForFrame);

        const CVector sun = ext_vecDirnLightToSun;
        CVector up = CrossProduct(CVector(0.0f, 0.0f, 1.0f), sun);
        up.Normalise();
        const CVector right = CrossProduct(up, sun);
        // flags/pads/pos stay uninitialised, as in the original.
        RwMatrixTag matrix;
        matrix.right = {right.x, right.y, right.z};
        matrix.up = {up.x, up.y, up.z};
        matrix.at = {-sun.x, -sun.y, -sun.z};
        RwFrameTransform(LightFrame(pDirect), &matrix,
                         static_cast<RwOpCombineType>(0));
    }
}

// 0x6F6054. Empty in the original.
void LightsEnable(int32) {}

// 0x6F6058. Returns the world argument (DWARF return type).
RpWorld* LightsDestroy(RpWorld* world) {
    if (world) {
        if (pAmbient) {
            RpWorldRemoveLight(world, pAmbient);
            RpLightDestroy(pAmbient); // frame NOT destroyed
            pAmbient = nullptr;
        }
        if (pDirect) {
            RpWorldRemoveLight(world, pDirect);
            RwFrameDestroy(LightFrame(pDirect));
            RpLightDestroy(pDirect);
            pDirect = nullptr;
        }
        for (RpLight*& extra : pExtraDirectionals) {
            if (extra) {
                RpWorldRemoveLight(world, extra);
                RwFrameDestroy(LightFrame(extra));
                RpLightDestroy(extra);
                extra = nullptr;
            }
        }
    }
    return world;
}

// 0x6F6150. World unused; stack colour alpha uninitialised.
void WorldReplaceNormalLightsWithScorched(RpWorld*,
                                          float intensity) {
    RwRGBAReal colour;
    SetColourRGB(colour, intensity, intensity, intensity);
    RpLightSetColor(pAmbient, &colour);
    LightFlags(pDirect) = 0;
}

// 0x6F6194. World unused.
void WorldReplaceScorchedLightsWithNormal(RpWorld*) {
    RpLightSetColor(pAmbient, &AmbientLightColourForFrame);
    LightFlags(pDirect) = 1;
}

// 0x6F61D0. World unused. At most 2 extra directionals
// outdoors (currArea == 0), 3 indoors; when full, the weakest
// slot is reused only if the new light is strictly stronger
// than it (first minimum wins ties).
void AddAnExtraDirectionalLight(RpWorld*, float dirX, float dirY,
                                float dirZ, float red,
                                float green, float blue) {
    const float strength =
        std::fmax(std::fmax(red, green), blue);
    const int32 limit = CGame::currArea != 0 ? 3 : 2;
    int32 slot = NumExtraDirLightsInWorld;
    if (slot >= limit) {
        slot = -1;
        float weakest = strength;
        for (int32 i = 0; i < limit; i++) {
            if (LightStrengths[i] < weakest)
                slot = i;
            weakest = std::fmin(LightStrengths[i], weakest);
        }
    }
    if (slot < 0)
        return;
    RwRGBAReal colour; // alpha uninitialised, as in the original
    SetColourRGB(colour, red, green, blue);
    RpLightSetColor(pExtraDirectionals[slot], &colour);
    RwFrame* frame = LightFrame(pExtraDirectionals[slot]);
    // RwFrame::modelling matrix at +0x20, its at vector +0x40.
    RwMatrixTag* matrix = reinterpret_cast<RwMatrixTag*>(
        reinterpret_cast<char*>(frame) + 0x20);
    matrix->at = {-dirX, -dirY, -dirZ};
    RwMatrixUpdate(matrix);
    RwFrameUpdateObjects(frame);
    LightFlags(pExtraDirectionals[slot]) = 1;
    LightStrengths[slot] = strength;
    const int32 next = NumExtraDirLightsInWorld + 1;
    NumExtraDirLightsInWorld = next >= limit ? limit : next;
}

// 0x6F6300. World unused, no null checks.
void RemoveExtraDirectionalLights(RpWorld*) {
    for (RpLight* extra : pExtraDirectionals)
        LightFlags(extra) = 0;
    NumExtraDirLightsInWorld = 0;
}

// 0x6F6330
void SetAmbientAndDirectionalColours(float mult) {
    SetColourRGB(AmbientLightColour,
                 AmbientLightColourForFrame.red * mult,
                 AmbientLightColourForFrame.green * mult,
                 AmbientLightColourForFrame.blue * mult);
    SetColourRGB(DirectionalLightColour,
                 DirectionalLightColourForFrame.red * mult,
                 DirectionalLightColourForFrame.green * mult,
                 DirectionalLightColourForFrame.blue * mult);
    RpLightSetColor(pAmbient, &AmbientLightColour);
    RpLightSetColor(pDirect, &DirectionalLightColour);
}

namespace {

// Shared tail of the two flashy variants (0x6F63C0/0x6F64B0):
// bit 8 of the millisecond timer selects the flash colours.
void SetFlashy(float mult, float flashAmbient) {
    if (CTimer::m_snTimeInMilliseconds & 0x100) {
        SetColourRGB(AmbientLightColour, flashAmbient,
                     flashAmbient, flashAmbient);
        SetColourRGB(DirectionalLightColour,
                     DirectionalLightColourForFrame.red,
                     DirectionalLightColourForFrame.green,
                     DirectionalLightColourForFrame.blue);
    } else {
        SetColourRGB(AmbientLightColour,
                     mult * AmbientLightColourForFrame.red,
                     mult * AmbientLightColourForFrame.green,
                     mult * AmbientLightColourForFrame.blue);
        SetColourRGB(DirectionalLightColour,
                     mult * DirectionalLightColourForFrame.red,
                     mult * DirectionalLightColourForFrame.green,
                     mult * DirectionalLightColourForFrame.blue);
    }
    RpLightSetColor(pAmbient, &AmbientLightColour);
    RpLightSetColor(pDirect, &DirectionalLightColour);
}

} // namespace

// 0x6F63C0
void SetFlashyColours(float mult) {
    SetFlashy(mult * 0.75f, 1.0f);
}

// 0x6F64B0
void SetFlashyColours_Mild(float mult) {
    SetFlashy(mult * 0.9f, 0.65f);
}

// 0x6F65B0. The argument is ignored.
void SetBrightMarkerColours(float) {
    SetColourRGB(AmbientLightColour, 0.6f, 0.6f, 0.6f);
    SetColourRGB(DirectionalLightColour, 1.0f, 1.0f, 1.0f);
    RpLightSetColor(pAmbient, &AmbientLightColour);
    RpLightSetColor(pDirect, &DirectionalLightColour);
}

// 0x6F6628
void ReSetAmbientAndDirectionalColours() {
    RpLightSetColor(pAmbient, &AmbientLightColourForFrame);
    RpLightSetColor(pDirect, &DirectionalLightColourForFrame);
}

// 0x6F6664
void DeActivateDirectional() {
    LightFlags(pDirect) = 0;
}

// 0x6F6678
void ActivateDirectional() {
    LightFlags(pDirect) = 1;
}

// 0x6F6690. Only the ambient light is recoloured.
void SetAmbientColoursToIndicateRoadGroup(int32 group) {
    const int32 index = group % 7;
    SetColourRGB(AmbientLightColour, IndicateR[index] / 255.0f,
                 IndicateG[index] / 255.0f,
                 IndicateB[index] / 255.0f);
    RpLightSetColor(pAmbient, &AmbientLightColour);
}

// 0x6F6720
void SetFullAmbient() {
    RpLightSetColor(pAmbient, &FullLight);
}

// 0x6F6738
void SetAmbientColours() {
    RpLightSetColor(pAmbient, &AmbientLightColourForFrame);
}

// 0x6F6750
void SetAmbientColours(RwRGBAReal* colour) {
    RpLightSetColor(pAmbient, colour);
}

// 0x6F676C
void SetDirectionalColours(RwRGBAReal* colour) {
    RpLightSetColor(pDirect, colour);
}

// 0x6F6788. Indoors (currArea != 0) the ambient colour is
// floored at 0.2 per channel.
void SetLightColoursForPedsCarsAndObjects(float mult) {
    SetColourRGB(
        AmbientLightColour,
        ext_BrightnessAddedToAmbientRed +
            AmbientLightColourForFrame_PedsCarsAndObjects.red *
                mult,
        ext_BrightnessAddedToAmbientGreen +
            AmbientLightColourForFrame_PedsCarsAndObjects.green *
                mult,
        ext_BrightnessAddedToAmbientBlue +
            AmbientLightColourForFrame_PedsCarsAndObjects.blue *
                mult);
    SetColourRGB(DirectionalLightColour,
                 DirectionalLightColourForFrame.red * mult,
                 DirectionalLightColourForFrame.green * mult,
                 DirectionalLightColourForFrame.blue * mult);
    if (CGame::currArea != 0) {
        AmbientLightColour.red =
            std::fmax(AmbientLightColour.red, 0.2f);
        AmbientLightColour.green =
            std::fmax(AmbientLightColour.green, 0.2f);
        AmbientLightColour.blue =
            std::fmax(AmbientLightColour.blue, 0.2f);
    }
    RpLightSetColor(pAmbient, &AmbientLightColour);
    RpLightSetColor(pDirect, &DirectionalLightColour);
}

// 0x6F686C
void SetLightsForInfraredVisionHeatObjects() {
    RpLightSetColor(
        pAmbient, &CPostEffects::m_fInfraredVisionHeatObjectCol);
    RpLightSetColor(
        pDirect, &CPostEffects::m_fInfraredVisionHeatObjectCol);
}

// 0x6F68B0. Stores the file-static colours (full 16-byte
// copies, alpha included), not the *ForFrame globals.
void StoreAndSetLightsForInfraredVisionHeatObjects() {
    originalAmbientColour = AmbientLightColour;
    originalDirectionalColour = DirectionalLightColour;
    SetLightsForInfraredVisionHeatObjects();
}

// 0x6F6924
void RestoreLightsForInfraredVisionHeatObjects() {
    RpLightSetColor(pAmbient, &originalAmbientColour);
    RpLightSetColor(pDirect, &originalDirectionalColour);
}

// 0x6F6960
void SetLightsForInfraredVisionDefaultObjects() {
    RwRGBAReal colour = {0.0f, 0.0f, 1.0f, 1.0f};
    RpLightSetColor(pAmbient, &colour);
    RpLightSetColor(pDirect, &colour);
}

// 0x6F69B0
void SetLightsForNightVision() {
    RwRGBAReal colour = {0.0f, 1.0f, 0.0f, 1.0f};
    RpLightSetColor(pAmbient, &colour);
    RpLightSetColor(pDirect, &colour);
}
