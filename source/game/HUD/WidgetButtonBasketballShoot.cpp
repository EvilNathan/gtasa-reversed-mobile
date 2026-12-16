#include "WidgetButtonBasketballShoot.h"

// CWidgetButtonBasketballShoot, reversed from libGTASA.so
// arm64 0x37461C..0x374820 (locked SHA-256 12527bfd...).
// Status: reversed, NOT verified on device. Quirks of the
// original are kept and noted inline.

namespace ext { // external symbols, original mangled names
// CStats::GetStatValue(uint16) 0x4FADBC. Reached through an
// asm-labelled external instead of Core/Stats.h, following
// the sibling WidgetButton TUs.
float GetStatValue(uint16 stat)
    asm("_ZN6CStats12GetStatValueEt");
// CTimer::ms_fTimeStep 0xBDC580.
extern float ms_fTimeStep asm("_ZN6CTimer12ms_fTimeStepE");
} // namespace ext

namespace {
// The original truncates to int32 (fcvtzs: NaN -> 0, overflow
// saturates) then clamps to [0, 255] before the byte store
// (TERAMATI). Clamping the float first gives the same byte
// for every input, NaN included, without the undefined
// behaviour of an out-of-range float->int cast in C++.
uint8 ClampByte(float value) {
    if (!(value > 0.0f))
        return 0;
    if (value >= 255.0f)
        return 255;
    return (uint8)(int32)value;
}
} // namespace

// 0x37461C. Button flags are hardcoded to
// BUTTON_FLAGS_TURNS_RED (1, value TERAMATI), widget flags to
// 4 (value TERAMATI; the flag's name is BELUM TERBUKTI, it is
// not declared in Widget.h's DWARF) and the mapping to
// HID_MAPPING_BASKETBALL_SHOOT (94, TERAMATI).
CWidgetButtonBasketballShoot::CWidgetButtonBasketballShoot(
    char const* textureName, WidgetPosition const& pos)
    : CWidgetButton(textureName, pos, BUTTON_FLAGS_TURNS_RED, 4,
                    HID_MAPPING_BASKETBALL_SHOOT) {}

// 0x374658. Base update, then the button colour shows how
// long it has been held against a target hold time that
// grows with stat 23 (which stat that is, is BELUM TERBUKTI
// here; the id 23 is TERAMATI). fTimeDown is a function
// static (TERAMATI, 0x8D8EA8), shared by every instance, and
// only ever reset by an update in which the button is not
// touched. IsTouched is called virtually with nullptr
// (TERAMATI, vtable slot 0x14), and ManageAlpha runs on both
// paths (tail call, TERAMATI). The alpha channel is never
// written here (TERAMATI).
void CWidgetButtonBasketballShoot::Update() {
    CWidgetButton::Update();

    static float fTimeDown; // 0x8D8EA8

    if (IsTouched(nullptr)) {
        fTimeDown += ext::ms_fTimeStep / 50.0f;

        // Target hold time and its +-15% window (arithmetic
        // order TERAMATI; variable names INFERENSI).
        float fPerfectTime =
            (1.0f + ext::GetStatValue(23) / 1000.0f) * 0.15f +
            0.4f;
        float fMinTime = fPerfectTime - fPerfectTime * 0.15f;
        float fMaxTime = fPerfectTime + fPerfectTime * 0.15f;

        // Red: ramps 200 -> 0 up to the window, 0 inside it,
        // then climbs at twice the green fall rate past it.
        // Quirk kept: the early ramp tops out at 200, not 255
        // (TERAMATI). The negated comparisons keep the
        // original's NaN behaviour (fcmp + b.ge/b.le send NaN
        // down the early-ramp formulas, which yield 0 after
        // truncation, TERAMATI).
        float fRed;
        if (!(fTimeDown >= fMinTime))
            fRed = 200.0f - (fTimeDown / fMinTime) * 200.0f;
        else if (!(fTimeDown <= fMaxTime)) {
            float fOver = (fTimeDown - fMaxTime) / fMaxTime *
                          255.0f;
            fRed = fOver + fOver;
        } else
            fRed = 0.0f;
        m_Color.r = ClampByte(fRed);

        // Green: ramps 0 -> 200 up to the window, 255 inside
        // it, then falls past it. Blue is 0 while touched
        // (TERAMATI).
        float fGreen;
        if (!(fTimeDown >= fMinTime))
            fGreen = (fTimeDown / fMinTime) * 200.0f;
        else if (!(fTimeDown <= fMaxTime))
            fGreen = ((fTimeDown - fMaxTime) / fMaxTime *
                      255.0f) *
                         -2.0f +
                     255.0f;
        else
            fGreen = 255.0f;
        m_Color.g = ClampByte(fGreen);
        m_Color.b = 0;
    } else {
        fTimeDown = 0.0f;
        m_Color.r = 255;
        m_Color.g = 255;
        m_Color.b = 255;
    }

    ManageAlpha();
}
