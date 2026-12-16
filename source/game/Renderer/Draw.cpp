#include "Draw.h"

// CDraw — reversed from the locked arm64 target, 0x6C9C88..0x6C9D0C.
// Status: reversed, NOT yet verified on device.

// Externals (not yet reversed; PLT/GOT relocations TERAMATI).
uint32 OS_ScreenGetWidth();  // _Z17OS_ScreenGetWidthv, 0x31E0B8
uint32 OS_ScreenGetHeight(); // _Z18OS_ScreenGetHeightv, 0x31E0C8

float CDraw::ms_fNearClipZ;
float CDraw::ms_fFarClipZ;
float CDraw::ms_fLODDistance;
float CDraw::ms_fFOV = 45.0f; // .data init at 0x88E6BC (TERAMATI)
float CDraw::ms_fAspectRatio;
int32 CDraw::Drawn;
int32 CDraw::NotDrawn;
uint8 CDraw::FadeRed;
uint8 CDraw::FadeGreen;
uint8 CDraw::FadeBlue;
uint8 CDraw::FadeValue;

// 0x6C9C88. Constants are the exact .rodata floats at
// 0x76412C (-1.3333334f) and 0x764130 (0.44444f); 11.0f is an
// fmov immediate. The bool parameter is never read (quirk).
void CDraw::SetFOV(float fov, bool) {
    ms_fFOV = (ms_fAspectRatio - 1.3333334f) * 11.0f / 0.44444f + fov;
}

// 0x6C9CC8. Zeroes ms_fAspectRatio before the OS queries (quirk),
// converts both dimensions unsigned, stores and returns the ratio.
float CDraw::CalculateAspectRatio() {
    ms_fAspectRatio = 0.0f;
    ms_fAspectRatio = static_cast<float>(OS_ScreenGetWidth()) /
                      static_cast<float>(OS_ScreenGetHeight());
    return ms_fAspectRatio;
}
