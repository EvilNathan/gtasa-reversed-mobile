#include "MBlur.h"

#include "../Core/Timer.h" // CTimer::ms_fTimeScale (already reversed)

#include <cmath>

// CMBlur bodies from the arm64 disassembly of the locked target
// (0x39109C..0x391114). Status: reversed, NOT device-verified.
// TERAMATI unless marked otherwise.

// Static storage (original addresses in MBlur.h). BlurOn starts
// true: .data byte at libGTASA+0x85EBD4 is 1 (TERAMATI); the
// rest are .bss (zero).
bool CMBlur::BlurOn = true;
float CMBlur::Drunkness = 0.0f;
bool CMBlur::ms_bJustInitialised = false;
int32 CMBlur::pBufVertCount = 0;
RwRaster* CMBlur::pFrontBuffer = nullptr;

// 0x39109C: str xzr, [pFrontBuffer]; ret. Nothing else —
// BlurOn/Drunkness/ms_bJustInitialised/pBufVertCount untouched.
CMBlur::CMBlur() {
    pFrontBuffer = nullptr;
}

// 0x3910AC: bare ret.
CMBlur::~CMBlur() = default;

// 0x3910C8: bare ret (motion blur compiled out on mobile).
void CMBlur::MotionBlurRender(RwCamera*, uint32, uint32, uint32, uint32,
                              int32, uint32) {}

// 0x3910CC: orr w0, wzr, #1; ret. Camera ignored, no state set
// (ms_bJustInitialised/pFrontBuffer untouched — quirk kept).
RwBool CMBlur::MotionBlurOpen(RwCamera*) {
    return 1;
}

// 0x3910B0: orr w0, wzr, #1; ret. pFrontBuffer NOT freed/nulled.
RwBool CMBlur::MotionBlurClose() {
    return 1;
}

// 0x3910C4: bare ret.
void CMBlur::OverlayRenderFx(RwCamera*, RwRaster*) {}

// 0x3910D4: Drunkness = fmaxnm(fminnm(x, 1.0f), 0.0f).
// fminf/fmaxf keep the NaN quirk: fminnm(NaN, 1) = 1, so
// SetDrunkBlur(NaN) leaves Drunkness = 1.0f (TERAMATI from the
// fminnm/fmaxnm encoding; a ternary clamp would differ).
void CMBlur::SetDrunkBlur(float drunkness) {
    Drunkness = std::fmax(std::fmin(drunkness, 1.0f), 0.0f);
}

// 0x3910F4: CTimer::ms_fTimeScale = 1.0f (0x3F800000 stored via
// GOT slot for _ZN6CTimer13ms_fTimeScaleE); Drunkness = 0.
// BlurOn/ms_bJustInitialised untouched (quirk kept).
void CMBlur::ClearDrunkBlur() {
    CTimer::ms_fTimeScale = 1.0f;
    Drunkness = 0.0f;
}

// 0x3910C0: bare ret.
void CMBlur::OverlayRender(RwCamera*, RwRaster*, RwRGBA, int32, int32) {}

// 0x3910B8: bare ret.
void CMBlur::CreateImmediateModeData(RwCamera*, RwRect*) {}

// 0x3910BC: bare ret.
void CMBlur::CreateImmediateModeData(RwCamera*, RwRect*, RwOpenGLVertex*,
                                     RwRGBA, float, float, float, float,
                                     float, int32) {}
