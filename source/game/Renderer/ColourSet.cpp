#include "ColourSet.h"

#include <cmath>
#include <cstddef>
#include <cstdint>

// CColourSet — see ColourSet.h. Bodies from the arm64
// disassembly of the locked target. Status: reversed, NOT
// verified on device.

// ---- externals (original mangled names) -------------------------------
// FindPlayerVehicle (0x4EFDEC, Core/player.cpp) is not yet
// reversed; RQCaps (0x896130) and MobileSettings::settings
// (0x8BEB38) are reached by offset, like Renderer.cpp does,
// to avoid pulling Vehicle.h / MobileSettings.h layouts in
// for two field reads.
extern "C" {
extern void* ext_FindPlayerVehicle(int32 player, bool)
    asm("_Z17FindPlayerVehicleib");
extern uint8 ext_RQCaps[] asm("RQCaps"); // 0x896130
extern char ext_MobileSettings[]
    asm("_ZN14MobileSettings8settingsE"); // 0x8BEB38
}

namespace {
template <typename T>
T At(const void* base, std::ptrdiff_t offset) {
    return *reinterpret_cast<const T*>(
        reinterpret_cast<uintptr_t>(base) + offset);
}

// a*f1 + b*f2, the fmadd order TERAMATI throughout
// Interpolate. Integer fields go through fcvtzs (signed
// truncation toward zero) then a 16-bit store, so negative
// or oversized blends wrap in the low 16 bits.
float Lerp(float a, float b, float f1, float f2) {
    return a * f1 + b * f2;
}
uint16 LerpU16(uint16 a, uint16 b, float f1, float f2) {
    return static_cast<uint16>(static_cast<int32>(
        static_cast<float>(a) * f1 + static_cast<float>(b) * f2));
}
int16 LerpI16(int16 a, int16 b, float f1, float f2) {
    return static_cast<int16>(static_cast<int32>(
        static_cast<float>(a) * f1 + static_cast<float>(b) * f2));
}
} // namespace

// 0x501E6C (C1 and C2 share the address). Fills every field
// from the CTimeCycle [time][weather] tables. No bounds
// check on either index (TERAMATI). Quirks:
// - m_fAmbient*_BeforeBrightness (0x18..0x20) and the
//   padding holes are never written.
// - Ambient/water/postfx/cloud values are the raw table
//   bytes as float (no /255 scaling); sun/sprite sizes are
//   signed bytes; far clip/fog start are signed 16-bit.
// - m_fDirectionalLightMultiplier = table byte / 100.0f,
//   m_fLODMultiplier = 1.0f unconditionally.
// - The grades are first stored {0,0,0,1} then overwritten
//   from the grade tables (dead stores, not reproduced).
CColourSet::CColourSet(int32 time, int32 weather) {
    m_fAmbientRed = CTimeCycle::m_nAmbientRed[time][weather];
    m_fAmbientGreen = CTimeCycle::m_nAmbientGreen[time][weather];
    m_fAmbientBlue = CTimeCycle::m_nAmbientBlue[time][weather];
    m_fAmbientRed_Obj =
        CTimeCycle::m_nAmbientRed_Obj[time][weather];
    m_fAmbientGreen_Obj =
        CTimeCycle::m_nAmbientGreen_Obj[time][weather];
    m_fAmbientBlue_Obj =
        CTimeCycle::m_nAmbientBlue_Obj[time][weather];
    m_nSkyTopRed = CTimeCycle::m_nSkyTopRed[time][weather];
    m_nSkyTopGreen = CTimeCycle::m_nSkyTopGreen[time][weather];
    m_nSkyTopBlue = CTimeCycle::m_nSkyTopBlue[time][weather];
    m_nSkyBottomRed = CTimeCycle::m_nSkyBottomRed[time][weather];
    m_nSkyBottomGreen =
        CTimeCycle::m_nSkyBottomGreen[time][weather];
    m_nSkyBottomBlue = CTimeCycle::m_nSkyBottomBlue[time][weather];
    m_nSunCoreRed = CTimeCycle::m_nSunCoreRed[time][weather];
    m_nSunCoreGreen = CTimeCycle::m_nSunCoreGreen[time][weather];
    m_nSunCoreBlue = CTimeCycle::m_nSunCoreBlue[time][weather];
    m_nSunCoronaRed = CTimeCycle::m_nSunCoronaRed[time][weather];
    m_nSunCoronaGreen =
        CTimeCycle::m_nSunCoronaGreen[time][weather];
    m_nSunCoronaBlue = CTimeCycle::m_nSunCoronaBlue[time][weather];
    m_fSunSize = CTimeCycle::m_fSunSize[time][weather];
    m_fSpriteSize = CTimeCycle::m_fSpriteSize[time][weather];
    m_fSpriteBrightness =
        CTimeCycle::m_fSpriteBrightness[time][weather];
    m_nShadowStrength =
        CTimeCycle::m_nShadowStrength[time][weather];
    m_nLightShadowStrength =
        CTimeCycle::m_nLightShadowStrength[time][weather];
    m_nPoleShadowStrength =
        CTimeCycle::m_nPoleShadowStrength[time][weather];
    m_fFarClip = CTimeCycle::m_fFarClip[time][weather];
    m_fFogStart = CTimeCycle::m_fFogStart[time][weather];
    m_fLightsOnGroundBrightness =
        CTimeCycle::m_fLightsOnGroundBrightness[time][weather];
    m_nLowCloudsRed = CTimeCycle::m_nLowCloudsRed[time][weather];
    m_nLowCloudsGreen =
        CTimeCycle::m_nLowCloudsGreen[time][weather];
    m_nLowCloudsBlue = CTimeCycle::m_nLowCloudsBlue[time][weather];
    m_nFluffyCloudsBottomRed =
        CTimeCycle::m_nFluffyCloudsBottomRed[time][weather];
    m_nFluffyCloudsBottomGreen =
        CTimeCycle::m_nFluffyCloudsBottomGreen[time][weather];
    m_nFluffyCloudsBottomBlue =
        CTimeCycle::m_nFluffyCloudsBottomBlue[time][weather];
    m_fWaterRed = CTimeCycle::m_fWaterRed[time][weather];
    m_fWaterGreen = CTimeCycle::m_fWaterGreen[time][weather];
    m_fWaterBlue = CTimeCycle::m_fWaterBlue[time][weather];
    m_fWaterAlpha = CTimeCycle::m_fWaterAlpha[time][weather];
    m_fPostFx1Red = CTimeCycle::m_fPostFx1Red[time][weather];
    m_fPostFx1Green = CTimeCycle::m_fPostFx1Green[time][weather];
    m_fPostFx1Blue = CTimeCycle::m_fPostFx1Blue[time][weather];
    m_fPostFx1Alpha = CTimeCycle::m_fPostFx1Alpha[time][weather];
    m_fPostFx2Red = CTimeCycle::m_fPostFx2Red[time][weather];
    m_fPostFx2Green = CTimeCycle::m_fPostFx2Green[time][weather];
    m_fPostFx2Blue = CTimeCycle::m_fPostFx2Blue[time][weather];
    m_fPostFx2Alpha = CTimeCycle::m_fPostFx2Alpha[time][weather];
    m_fCloudAlpha = CTimeCycle::m_fCloudAlpha[time][weather];
    m_nHighLightMinIntensity =
        CTimeCycle::m_nHighLightMinIntensity[time][weather];
    m_nWaterFogAlpha = CTimeCycle::m_nWaterFogAlpha[time][weather];
    m_fDirectionalLightMultiplier =
        CTimeCycle::m_nDirectionalMult[time][weather] / 100.0f;
    m_fLODMultiplier = 1.0f;
    m_vRedGrade = CTimeCycle::m_vRedGrade[time][weather];
    m_vGreenGrade = CTimeCycle::m_vGreenGrade[time][weather];
    m_vBlueGrade = CTimeCycle::m_vBlueGrade[time][weather];
}

// 0x5023E8. *this = a*f1 + b*f2 per field. Quirks:
// - flag=true skips the sky/sun (0x24..0x3A), m_fSunSize
//   and low/fluffy clouds (0x5C..0x66) entirely, keeping
//   this's previous values there.
// - m_fAmbient*_BeforeBrightness is never blended.
// - After blending, m_fFarClip is capped (fminnm) by a
//   limit from RQCaps[4]|RQCaps[5]|RQCaps[14], the
//   MobileSettings settings[0].value int at +0x10
//   (INFERENSI: MS_Visuals) and whether the player vehicle
//   type (+0x738) is 3 or 4. FindPlayerVehicle(-1, false)
//   is called up to three times and the 2nd/3rd results are
//   dereferenced without a null check (TERAMATI).
void CColourSet::Interpolate(CColourSet* a, CColourSet* b,
                             float f1, float f2, bool flag) {
    if (!flag) {
        m_nSkyTopRed = LerpU16(a->m_nSkyTopRed, b->m_nSkyTopRed, f1, f2);
        m_nSkyTopGreen =
            LerpU16(a->m_nSkyTopGreen, b->m_nSkyTopGreen, f1, f2);
        m_nSkyTopBlue =
            LerpU16(a->m_nSkyTopBlue, b->m_nSkyTopBlue, f1, f2);
        m_nSkyBottomRed =
            LerpU16(a->m_nSkyBottomRed, b->m_nSkyBottomRed, f1, f2);
        m_nSkyBottomGreen = LerpU16(a->m_nSkyBottomGreen,
                                    b->m_nSkyBottomGreen, f1, f2);
        m_nSkyBottomBlue =
            LerpU16(a->m_nSkyBottomBlue, b->m_nSkyBottomBlue, f1, f2);
        m_nSunCoreRed =
            LerpU16(a->m_nSunCoreRed, b->m_nSunCoreRed, f1, f2);
        m_nSunCoreGreen =
            LerpU16(a->m_nSunCoreGreen, b->m_nSunCoreGreen, f1, f2);
        m_nSunCoreBlue =
            LerpU16(a->m_nSunCoreBlue, b->m_nSunCoreBlue, f1, f2);
        m_nSunCoronaRed =
            LerpU16(a->m_nSunCoronaRed, b->m_nSunCoronaRed, f1, f2);
        m_nSunCoronaGreen = LerpU16(a->m_nSunCoronaGreen,
                                    b->m_nSunCoronaGreen, f1, f2);
        m_nSunCoronaBlue =
            LerpU16(a->m_nSunCoronaBlue, b->m_nSunCoronaBlue, f1, f2);
        m_fSunSize = Lerp(a->m_fSunSize, b->m_fSunSize, f1, f2);
        m_nLowCloudsRed =
            LerpU16(a->m_nLowCloudsRed, b->m_nLowCloudsRed, f1, f2);
        m_nLowCloudsGreen = LerpU16(a->m_nLowCloudsGreen,
                                    b->m_nLowCloudsGreen, f1, f2);
        m_nLowCloudsBlue =
            LerpU16(a->m_nLowCloudsBlue, b->m_nLowCloudsBlue, f1, f2);
        m_nFluffyCloudsBottomRed = LerpU16(
            a->m_nFluffyCloudsBottomRed, b->m_nFluffyCloudsBottomRed,
            f1, f2);
        m_nFluffyCloudsBottomGreen = LerpU16(
            a->m_nFluffyCloudsBottomGreen,
            b->m_nFluffyCloudsBottomGreen, f1, f2);
        m_nFluffyCloudsBottomBlue = LerpU16(
            a->m_nFluffyCloudsBottomBlue, b->m_nFluffyCloudsBottomBlue,
            f1, f2);
    }

    m_fAmbientRed = Lerp(a->m_fAmbientRed, b->m_fAmbientRed, f1, f2);
    m_fAmbientGreen =
        Lerp(a->m_fAmbientGreen, b->m_fAmbientGreen, f1, f2);
    m_fAmbientBlue = Lerp(a->m_fAmbientBlue, b->m_fAmbientBlue, f1, f2);
    m_fAmbientRed_Obj =
        Lerp(a->m_fAmbientRed_Obj, b->m_fAmbientRed_Obj, f1, f2);
    m_fAmbientGreen_Obj =
        Lerp(a->m_fAmbientGreen_Obj, b->m_fAmbientGreen_Obj, f1, f2);
    m_fAmbientBlue_Obj =
        Lerp(a->m_fAmbientBlue_Obj, b->m_fAmbientBlue_Obj, f1, f2);
    m_fSpriteSize = Lerp(a->m_fSpriteSize, b->m_fSpriteSize, f1, f2);
    m_fSpriteBrightness =
        Lerp(a->m_fSpriteBrightness, b->m_fSpriteBrightness, f1, f2);
    m_nShadowStrength =
        LerpI16(a->m_nShadowStrength, b->m_nShadowStrength, f1, f2);
    m_nLightShadowStrength = LerpI16(a->m_nLightShadowStrength,
                                     b->m_nLightShadowStrength, f1, f2);
    m_nPoleShadowStrength = LerpI16(a->m_nPoleShadowStrength,
                                    b->m_nPoleShadowStrength, f1, f2);
    m_fFarClip = Lerp(a->m_fFarClip, b->m_fFarClip, f1, f2);

    bool vehicleCap = false;
    if (ext_FindPlayerVehicle(-1, false)) {
        if (At<int32>(ext_FindPlayerVehicle(-1, false), 0x738) == 4)
            vehicleCap = true;
        else
            vehicleCap =
                At<int32>(ext_FindPlayerVehicle(-1, false), 0x738) == 3;
    }
    const uint8 caps = ext_RQCaps[4] | ext_RQCaps[5] | ext_RQCaps[14];
    const int32 setting = At<int32>(ext_MobileSettings, 0x10);
    float limit;
    if (caps) {
        if (!vehicleCap && setting <= 1)
            limit = 450.0f;
        else
            limit = setting < 3 ? 625.0f : 800.0f;
    } else {
        if (!vehicleCap && setting <= 0)
            limit = 450.0f;
        else if (setting >= 2)
            limit = setting == 2 ? 700.0f : 800.0f;
        else
            limit = 625.0f;
    }
    m_fFarClip = std::fmin(m_fFarClip, limit);

    m_fFogStart = Lerp(a->m_fFogStart, b->m_fFogStart, f1, f2);
    m_fPostFx1Red = Lerp(a->m_fPostFx1Red, b->m_fPostFx1Red, f1, f2);
    m_fPostFx1Green =
        Lerp(a->m_fPostFx1Green, b->m_fPostFx1Green, f1, f2);
    m_fPostFx1Blue = Lerp(a->m_fPostFx1Blue, b->m_fPostFx1Blue, f1, f2);
    m_fPostFx1Alpha =
        Lerp(a->m_fPostFx1Alpha, b->m_fPostFx1Alpha, f1, f2);
    m_fPostFx2Red = Lerp(a->m_fPostFx2Red, b->m_fPostFx2Red, f1, f2);
    m_fPostFx2Green =
        Lerp(a->m_fPostFx2Green, b->m_fPostFx2Green, f1, f2);
    m_fPostFx2Blue = Lerp(a->m_fPostFx2Blue, b->m_fPostFx2Blue, f1, f2);
    m_fPostFx2Alpha =
        Lerp(a->m_fPostFx2Alpha, b->m_fPostFx2Alpha, f1, f2);
    m_fLightsOnGroundBrightness = Lerp(a->m_fLightsOnGroundBrightness,
                                       b->m_fLightsOnGroundBrightness,
                                       f1, f2);
    m_fCloudAlpha = Lerp(a->m_fCloudAlpha, b->m_fCloudAlpha, f1, f2);
    m_nHighLightMinIntensity = static_cast<int32>(
        static_cast<float>(a->m_nHighLightMinIntensity) * f1 +
        static_cast<float>(b->m_nHighLightMinIntensity) * f2);
    m_nWaterFogAlpha =
        LerpU16(a->m_nWaterFogAlpha, b->m_nWaterFogAlpha, f1, f2);
    m_fDirectionalLightMultiplier =
        Lerp(a->m_fDirectionalLightMultiplier,
             b->m_fDirectionalLightMultiplier, f1, f2);
    m_fLODMultiplier =
        Lerp(a->m_fLODMultiplier, b->m_fLODMultiplier, f1, f2);
    m_fWaterRed = Lerp(a->m_fWaterRed, b->m_fWaterRed, f1, f2);
    m_fWaterGreen = Lerp(a->m_fWaterGreen, b->m_fWaterGreen, f1, f2);
    m_fWaterBlue = Lerp(a->m_fWaterBlue, b->m_fWaterBlue, f1, f2);
    m_fWaterAlpha = Lerp(a->m_fWaterAlpha, b->m_fWaterAlpha, f1, f2);
    for (int i = 0; i < 4; i++) {
        m_vRedGrade.arr[i] =
            Lerp(a->m_vRedGrade.arr[i], b->m_vRedGrade.arr[i], f1, f2);
        m_vGreenGrade.arr[i] = Lerp(a->m_vGreenGrade.arr[i],
                                    b->m_vGreenGrade.arr[i], f1, f2);
        m_vBlueGrade.arr[i] =
            Lerp(a->m_vBlueGrade.arr[i], b->m_vBlueGrade.arr[i], f1, f2);
    }
}
