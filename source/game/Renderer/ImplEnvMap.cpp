#include "ImplEnvMap.h"

#include "RQTexture.h" // canonical RQTexture vtable (reused)

#include <cmath>

// ImplEnvMap.cpp — see ImplEnvMap.h. Every body below is
// TERAMATI from the arm64 disassembly at the address in its
// comment; parameter names are DWARF TERAMATI where the
// header does not say otherwise.

// External, owned by ImplState.cpp:11 (0x8944A8, .bss, so
// zero-initialised); not yet reversed.
extern uint32 curShaderStateFlags asm("curShaderStateFlags");

// TU globals, initial values TERAMATI (.data/.bss).
float envMapCoefficient = 1.0f; // :18, 0x8521B0
float emu_cameraPosition[3];    // :61, 0x89116C (.bss)
uint8 emu_cameraPositionDirty = 1;        // :62, 0x8521B4
float emu_fogdistances[3] = {50.0f, 200.0f,
                             1.0f / 150.0f}; // :93, 0x8521B8
float emu_fogcolor[3] = {1.0f, 1.0f, 1.0f};  // :94, 0x8521C4
uint8 emu_fogdirty = 1;                      // :95, 0x8521D0

// 0x252A40 (:20)
float emu_GetEnvMapCoefficient() { return envMapCoefficient; }

// 0x252A50 (:25). Mode 0 sets flag 0x40; mode 1 sets
// 0x1000000 and, unless the coefficient is exactly 0,
// rescales it to clamp(coefficient, 0.01, 0.32) * 1.4
// (constants TERAMATI at 0x7109B0..0x7109B8; fminnm/fmaxnm
// order, so NaN becomes 0.32 * 1.4). Any other mode sets no
// flag and does not clamp (quirk). In every mode the texture
// is then selected on stage 1 and set to repeat wrapping
// (vtable slots +0x30 Select / +0x18 SetWrap, DWARF local
// "tex" is RQTexture*), and the coefficient is stored last.
void emu_SetEnvMap(void* texture, float coefficient,
                   int32 mode) {
    if (mode == 0) {
        curShaderStateFlags |= 0x40;
    } else if (mode == 1) {
        if (coefficient != 0.0f)
            coefficient =
                std::fmax(std::fmin(coefficient, 0.32f), 0.01f) *
                1.4f;
        curShaderStateFlags |= 0x1000000;
    }
    RQTexture* tex = static_cast<RQTexture*>(texture);
    tex->Select(1);
    tex->SetWrap(WM_Repeat, WM_Repeat);
    envMapCoefficient = coefficient;
}

// 0x252B08 (:48). Clears both env-map mode bits; the
// coefficient is left alone (quirk).
void emu_ResetEnvMap() {
    curShaderStateFlags &= ~(0x40u | 0x1000000u);
}

// 0x252B28 (:52). The direction pointer is never read
// (quirk); only flag 0x800000 follows `with`.
void emu_SetRenderingSphere(float* direction, uint8 with) {
    (void)direction;
    if (with)
        curShaderStateFlags |= 0x800000;
    else
        curShaderStateFlags &= ~0x800000u;
}

// 0x252B4C (:64). Flag 0x200. Parameter name INFERENSI.
void emu_SetCameraBasedNormals(uint8 enable) {
    if (enable)
        curShaderStateFlags |= 0x200;
    else
        curShaderStateFlags &= ~0x200u;
}

// 0x252B70 (:73). Copies the position and marks it dirty
// only when a component differs (fcmp/b.ne, so NaN counts
// as changed and -0.0 equals 0.0). Parameter name
// INFERENSI.
void emu_SetCameraPosition(float* position) {
    if (position[0] != emu_cameraPosition[0] ||
        position[1] != emu_cameraPosition[1] ||
        position[2] != emu_cameraPosition[2]) {
        emu_cameraPosition[0] = position[0];
        emu_cameraPosition[1] = position[1];
        emu_cameraPosition[2] = position[2];
        emu_cameraPositionDirty = 1;
    }
}

// 0x252BCC (:80)
float* emu_GetCameraPosition() { return emu_cameraPosition; }

// 0x252BD8 (:84)
uint8 emu_CameraPositionIsDirty() {
    return emu_cameraPositionDirty;
}

// 0x252BE8 (:88). Stores the raw byte (quirk). Parameter
// name INFERENSI.
void emu_CameraPositionSetDirty(uint8 dirty) {
    emu_cameraPositionDirty = dirty;
}

// 0x252BF8 (:97). Distances and colour are updated (and
// emu_fogdirty set) only when they actually change;
// distances[2] caches 1 / (max - min) with no zero guard
// (quirk). NaN counts as changed.
void emu_DistanceFogSetup(float minDistance, float maxDistance,
                          float red, float green, float blue) {
    if (emu_fogdistances[0] != minDistance ||
        emu_fogdistances[1] != maxDistance) {
        emu_fogdistances[0] = minDistance;
        emu_fogdistances[1] = maxDistance;
        emu_fogdistances[2] = 1.0f / (maxDistance - minDistance);
        emu_fogdirty = 1;
    }
    if (emu_fogcolor[0] != red || emu_fogcolor[1] != green ||
        emu_fogcolor[2] != blue) {
        emu_fogcolor[0] = red;
        emu_fogcolor[1] = green;
        emu_fogcolor[2] = blue;
        emu_fogdirty = 1;
    }
}

// 0x252C88 (:113). Flag 0x400. Parameter name INFERENSI.
void emu_DistanceFogSetEnabled(uint8 enable) {
    if (enable)
        curShaderStateFlags |= 0x400;
    else
        curShaderStateFlags &= ~0x400u;
}

// 0x252CAC (:121)
float* emu_DistanceFogGetColor() { return emu_fogcolor; }

// 0x252CB8 (:125)
float* emu_DistanceFogGetParameters() {
    return emu_fogdistances;
}

// 0x252CC4 (:129)
uint8 emu_DistanceFogIsDirty() { return emu_fogdirty; }

// 0x252CD4 (:133). Stores the raw byte (quirk). Parameter
// name INFERENSI.
void emu_DistanceFogSetDirty(uint8 dirty) {
    emu_fogdirty = dirty;
}

// 0x252CE4 (:137). Flag 0x4000000. Parameter name
// INFERENSI.
void emu_GammaSet(uint8 enable) {
    if (enable)
        curShaderStateFlags |= 0x4000000;
    else
        curShaderStateFlags &= ~0x4000000u;
}
