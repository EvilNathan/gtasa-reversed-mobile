// CPlaneTrails — reimplemented from the arm64 disassembly of
// the locked target (0x6C9D44..0x6CA8BC). Reversed, NOT
// verified. All offsets/constants TERAMATI unless marked
// otherwise.

#include "PlaneTrails.h"

#include "../Core/Clock.h"     // CClock::ms_nGameClockHours
#include "../Core/TimeCycle.h" // CTimeCycle::m_CurrentColours
#include "../Core/Timer.h"     // CTimer::m_snTimeInMilliseconds
#include "Weather.h"           // CWeather::{CloudCoverage,Foggyness,Rain}

#include <cmath> // sinf/cosf/fminf (PLT in the original)

// ---- statics ------------------------------------------------------
// 0xCCC01C. Also defined in MovingThings.cpp until the
// coordinator dedupes (see PlaneTrails.h conflict note).
CPlaneTrail CPlaneTrails::aArray[3];

// ---- externals (asm-label = original mangled name) ----------------
// Coronas.h / MobileSettings.h cannot be included here (see
// header conflict note); signatures are theirs (canonical).
void ext_registerCorona(unsigned long long id, CEntity* entity,
                        uint8 red, uint8 green, uint8 blue,
                        uint8 intensity, const CVector& pos,
                        float size, float range, uint8 type,
                        uint8 flareType, uint8 reflectionType,
                        uint8 losCheck, uint8 unused,
                        float normalAngle, bool neonFade,
                        float pullTowardsCam,
                        bool fadedIntensityInit, float fadeSpeed,
                        bool onlyFromBelow, bool whiteCore)
    asm("_ZN8CCoronas14RegisterCoronaEyP7CEntityhhhhRK7CVectorff"
        "hhhhhfbfbfbb");
void ext_updateCoronaCoors(unsigned int id, const CVector& pos,
                           float range, float normalAngle)
    asm("_ZN8CCoronas17UpdateCoronaCoorsEjRK7CVectorff");
// MobileSettings::settings, 0x8BEB38; only settings[0].value
// (+0x10, MS_Visuals INFERENSI) is read here.
extern char ext_mobileSettings[]
    asm("_ZN14MobileSettings8settingsE");

namespace {

// Night corona for one trail point (inlined thrice in the
// original). Skipped while (hours - skipBase) < skipCount
// unsigned; otherwise RegisterCorona when bit 9 of
// (time + phase) is set, else UpdateCoronaCoors. Hours and
// time are re-read here, after RegisterPoint (TERAMATI).
void corona(const CVector& point, unsigned int id, uint8 red,
            uint8 green, uint8 blue, uint8 skipBase,
            uint8 skipCount, uint32 phase) {
    if (static_cast<uint8>(CClock::ms_nGameClockHours - skipBase) <
        skipCount)
        return;
    if ((CTimer::m_snTimeInMilliseconds + phase) & 0x200) {
        ext_registerCorona(id, nullptr, red, green, blue, 255,
                           point, 5.0f, 2000.0f, 1, 0, 0, 0, 0,
                           0.0f, false, 1.5f, false, 15.0f, false,
                           false);
    } else {
        ext_updateCoronaCoors(id, point, 2000.0f, 0.0f);
    }
}

// Angle for the circling trail points, from a fresh time
// read per trail (TERAMATI). Constant bits 0x38490FDB
// (~2*pi/131072, INFERENSI).
float angle() {
    return static_cast<float>(
               CTimer::m_snTimeInMilliseconds & 0x1FFFF) *
           4.79369e-05f;
}

} // namespace

// 0x6C9D44 — zeroes aTimeWhenAdded only; aPoints left stale.
void CPlaneTrails::Init() {
    for (auto& trail : aArray)
        for (auto& time : trail.aTimeWhenAdded)
            time = 0;
}

// 0x6CA174 — gated on MobileSettings::settings[0].value >= 2.
// Three points circle at fixed heights; each registers into
// its trail, then maybe a night corona (ids 101/102/103).
void CPlaneTrails::Update() {
    if (*reinterpret_cast<int32*>(ext_mobileSettings + 0x10) < 2)
        return;

    {
        float a = angle();
        float s = sinf(a);
        float c = cosf(a);
        CVector point(s * 2590.0f, c * 2200.0f, 550.0f);
        aArray[0].RegisterPoint(point);
        corona(point, 101, 255, 0, 0, 7, 17, 0);
    }
    {
        float a = angle();
        float s = sinf(a);
        float c = cosf(a);
        CVector point(s * 2000.0f, c * -2600.0f, 500.0f);
        aArray[1].RegisterPoint(point);
        corona(point, 102, 255, 255, 128, 7, 16, 350);
    }
    {
        float a = angle();
        float c = cosf(a); // cos first, axes swapped (quirk)
        float s = sinf(a);
        CVector point(c * 2100.0f, s * 1300.0f, 600.0f);
        aArray[2].RegisterPoint(point);
        corona(point, 103, 255, 255, 255, 6, 16, 200);
    }
}

// 0x6CA4D8 — alpha from weather + sky-bottom brightness;
// renders all 3 trails unless alpha <= 0.0001f. Compare
// forms preserve the original NaN fall-through: a NaN
// CloudCoverage/Foggyness picks Foggyness, fminnm drops a
// NaN operand, a NaN alpha takes the sky limit, and only a
// true alpha <= 0.0001f suppresses rendering.
void CPlaneTrails::Render() {
    float cloud = CWeather::CloudCoverage;
    float fog = CWeather::Foggyness;
    float worst = (1.0f - cloud < 1.0f - fog) ? cloud : fog;
    float alpha = fminf(1.0f - worst, 1.0f - CWeather::Rain);

    const CColourSet& colours = CTimeCycle::m_CurrentColours;
    uint16 sky = colours.m_nSkyBottomRed;
    if (colours.m_nSkyBottomGreen > sky)
        sky = colours.m_nSkyBottomGreen;
    if (colours.m_nSkyBottomBlue > sky)
        sky = colours.m_nSkyBottomBlue;
    float limit = static_cast<float>(sky) * 0.00390625f;
    if (!(alpha < limit))
        alpha = limit;

    if (alpha <= 0.0001f)
        return;
    for (auto& trail : aArray)
        trail.Render(alpha);
}

// 0x6CA8A8 — tail call, no bounds check on trail.
void CPlaneTrails::RegisterPoint(CVector point, uint32 trail) {
    aArray[trail].RegisterPoint(point);
}
