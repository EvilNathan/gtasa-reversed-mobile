#pragma once

#include "../../core/Types.h"

// ImplEnvMap — original RWMBR/SDK/gl2toes2/ImplEnvMap.cpp.
// All 16 ledger game symbols of that TU (0x252A40..0x252D08)
// are reimplemented in ImplEnvMap.cpp from the arm64
// disassembly/DWARF of the locked target (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device (verified only by Farhan after a real-device test).
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// The TU owns the env-map coefficient, camera position and
// distance-fog state below and toggles bits in the external
// curShaderStateFlags (ImplState.cpp:11, 0x8944A8, not yet
// reversed; declared in the .cpp only). Bit meanings are
// INFERENSI from the setter names; the bits themselves are
// TERAMATI: 0x40 env map mode 0, 0x1000000 env map mode 1,
// 0x800000 rendering sphere, 0x200 camera-based normals,
// 0x400 distance fog, 0x4000000 gamma.
//
// CONFLICTS / DEDUPE for the coordinator (all same mangling
// and ABI, so every TU still links against the definitions
// here; the local declarations can be dropped for this
// header at integration):
// - CustomBuildingDNPipeline.cpp declares emu_SetEnvMap /
//   emu_ResetEnvMap locally (asm-labelled).
// - EmuShader.cpp declares emu_GetEnvMapCoefficient,
//   emu_DistanceFogIsDirty/GetParameters/GetColor/SetDirty,
//   emu_CameraPositionIsDirty and emu_GetCameraPosition in
//   namespace emuext.
// - Mirrors.cpp declares emu_SetCameraPosition locally;
//   MainFree.h declares emu_GammaSet / emu_SetCameraPosition
//   at global scope (identical signatures).
// - Hud.cpp / WidgetPlayerInfo.cpp / LoadingScreen.cpp
//   declare emu_GammaSet locally.
// - tests/collision_stubs.cpp has weak inert stubs for some
//   of these symbols; the strong definitions here win.
//
// Quirks preserved (TERAMATI, see ImplEnvMap.cpp):
// emu_SetEnvMap with a mode other than 0/1 sets no flag and
// does not clamp, but still selects/wraps the texture and
// stores the coefficient; mode 1 with coefficient 0 stores 0
// unclamped; emu_ResetEnvMap clears both mode bits but not
// the coefficient; emu_SetRenderingSphere ignores its
// direction pointer entirely; the dirty setters store the
// raw byte (no boolean normalisation); NaN counts as
// "changed" in the camera/fog comparisons, and a NaN
// coefficient in mode 1 clamps to 0.32 * 1.4.

// TU globals (names/types/decl lines TERAMATI via DWARF;
// initial values TERAMATI from .data/.bss of the locked
// build: envMapCoefficient 0x8521B0 = 1.0f,
// emu_cameraPosition 0x89116C = {0,0,0} (.bss),
// emu_cameraPositionDirty 0x8521B4 = 1,
// emu_fogdistances 0x8521B8 = {50, 200, 1/150},
// emu_fogcolor 0x8521C4 = {1,1,1}, emu_fogdirty
// 0x8521D0 = 1). GLboolean/GLfloat are uint8/float here.
extern float envMapCoefficient;       // ImplEnvMap.cpp:18
extern float emu_cameraPosition[3];   // :61
extern uint8 emu_cameraPositionDirty; // :62
extern float emu_fogdistances[3];     // :93
extern float emu_fogcolor[3];         // :94
extern uint8 emu_fogdirty;            // :95

static_assert(sizeof(envMapCoefficient) == 4, "coeff size");
static_assert(sizeof(emu_cameraPosition) == 12, "campos size");
static_assert(sizeof(emu_cameraPositionDirty) == 1,
              "camdirty size");
static_assert(sizeof(emu_fogdistances) == 12, "fogdist size");
static_assert(sizeof(emu_fogcolor) == 12, "fogcolor size");
static_assert(sizeof(emu_fogdirty) == 1, "fogdirty size");

float emu_GetEnvMapCoefficient(); // 0x252A40, :20
void emu_SetEnvMap(void* texture, float coefficient,
                   int32 mode); // 0x252A50, :25
void emu_ResetEnvMap();         // 0x252B08, :48
void emu_SetRenderingSphere(float* direction,
                            uint8 with); // 0x252B28, :52
void emu_SetCameraBasedNormals(uint8 enable); // 0x252B4C, :64
void emu_SetCameraPosition(float* position);  // 0x252B70, :73
float* emu_GetCameraPosition();               // 0x252BCC, :80
uint8 emu_CameraPositionIsDirty();            // 0x252BD8, :84
void emu_CameraPositionSetDirty(uint8 dirty); // 0x252BE8, :88
void emu_DistanceFogSetup(float minDistance, float maxDistance,
                          float red, float green,
                          float blue); // 0x252BF8, :97
void emu_DistanceFogSetEnabled(uint8 enable); // 0x252C88, :113
float* emu_DistanceFogGetColor();             // 0x252CAC, :121
float* emu_DistanceFogGetParameters();        // 0x252CB8, :125
uint8 emu_DistanceFogIsDirty();               // 0x252CC4, :129
void emu_DistanceFogSetDirty(uint8 dirty);    // 0x252CD4, :133
void emu_GammaSet(uint8 enable);              // 0x252CE4, :137
