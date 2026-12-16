// CRegisteredCorona::Update — reimplemented from the arm64
// disassembly of the locked target at 0x6C59AC (564 bytes).
// Reversed, NOT verified. All offsets/constants TERAMATI
// unless marked otherwise. See RegisteredCorona.h.

#include "RegisteredCorona.h"

#include <cmath>

// ---- externals (asm-label = original mangled name) -----------------
extern char TheCamera[] asm("TheCamera"); // 0xBBA8D0
extern float ext_timeStep asm("_ZN6CTimer12ms_fTimeStepE"); // 0xBDC580

// CWorld::GetIsLineOfSightClear (0x5075A4, reversed in
// Core/World.cpp); bool order TERAMATI from the call site:
// buildings=true, the other six false.
bool ext_getIsLineOfSightClear(const CVector& start,
                               const CVector& end, bool buildings,
                               bool vehicles, bool peds, bool objects,
                               bool dummies, bool seeThrough,
                               bool shootThrough)
    asm("_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb");

template <typename T>
static const T& fieldAt(const void* base, int32 offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

// Camera world position: matrix translation (TheCamera+0x18 ->
// +0x30) when a matrix exists, else the simple transform at
// TheCamera+0x08 (TERAMATI, same pattern as Coronas.cpp).
static const CVector& CamPos() {
    const void* matrix = fieldAt<const void*>(TheCamera, 0x18);
    if (!matrix)
        return fieldAt<const CVector>(TheCamera, 0x08);
    return fieldAt<const CVector>(matrix, 0x30);
}

void CRegisteredCorona::Update() {
    if (!RegisteredThisFrame)
        Intensity = 0;

    // Attached but the entity reference was nulled: kill now.
    // Quirk (TERAMATI): returns without clearing JustCreated /
    // RegisteredThisFrame, and NumCoronas is decremented
    // unconditionally (it can go negative).
    if (bIsAttachedToEntity && !pEntityAttachedTo) {
        Identifier = 0;
        CCoronas::NumCoronas--;
        return;
    }

    bool fadeOut = false;
    if (LOSCheck) {
        // Sun corona blocked by clouds: fade without the LOS
        // call (TERAMATI; only inside the LOSCheck branch).
        if (CCoronas::SunBlockedByClouds && Identifier == 2) {
            fadeOut = true;
        } else {
            // The original passes a stack copy of the camera
            // position (TERAMATI).
            const CVector camPos = CamPos();
            if (!ext_getIsLineOfSightClear(Coordinates, camPos, true,
                                           false, false, false, false,
                                           false, false))
                fadeOut = true;
        }
    }
    if (!fadeOut) {
        if (OffScreen)
            fadeOut = true;
        // Camera position is reloaded here (TERAMATI); a NaN
        // comparison takes the fade-in path in the original
        // (fcmp + b.le) and here (`>` is false for NaN).
        else if (OnlyFromBelow && CamPos().z > Coordinates.z)
            fadeOut = true;
    }

    // The kill test below uses this full int32, not the stored
    // byte (TERAMATI): a computed value of e.g. 256 or a
    // negative (negative FadeSpeed/timeStep) truncates in the
    // byte but does not kill the corona.
    int32 faded = FadedIntensity;
    if (fadeOut) {
        faded = static_cast<int32>(std::fmax(
            static_cast<float>(FadedIntensity) -
                ext_timeStep * FadeSpeed,
            0.0f));
        FadedIntensity = static_cast<uint8>(faded);
    } else {
        if (Intensity > FadedIntensity) {
            faded = static_cast<int32>(std::fmin(
                static_cast<float>(FadedIntensity) +
                    ext_timeStep * FadeSpeed,
                static_cast<float>(Intensity)));
        } else if (Intensity < FadedIntensity) {
            faded = static_cast<int32>(std::fmax(
                static_cast<float>(FadedIntensity) -
                    ext_timeStep * FadeSpeed,
                static_cast<float>(Intensity)));
        }
        if (Intensity != FadedIntensity) {
            FadedIntensity = static_cast<uint8>(faded);
            // Quirk (TERAMATI): the snap to Intensity happens
            // when bChangeBrightnessImmediately is 0, and only
            // on this fade-in path.
            if (CCoronas::bChangeBrightnessImmediately == 0) {
                faded = Intensity;
                FadedIntensity = Intensity;
            }
        }
        // Sun corona: ScreenMult sinks toward 0.6 while it is
        // fading in (constants TERAMATI from .rodata).
        if (Identifier == 2) {
            CCoronas::ScreenMult =
                std::fmax(CCoronas::ScreenMult +
                              ext_timeStep * -0.06f,
                          0.6f);
        }
    }

    if (!faded && !JustCreated) {
        Identifier = 0;
        CCoronas::NumCoronas--;
    }
    JustCreated = 0;
    RegisteredThisFrame = 0;
}
