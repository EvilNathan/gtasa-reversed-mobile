#pragma once

#include "RpLight.h" // canonical RpLight / RpWorld / RpMaterial /
                     // RwRGBAReal / RwBool layouts, reused as-is

// OpenGLLights — original RWMBR/SDK/world/pipe/p2/mbr/
// opengllights.cpp (opengllights.h). All 16 ledger symbols of
// that TU (0x2CC584..0x2CD0EC) reimplemented in
// OpenGLLights.cpp from the arm64 disassembly / DWARF of the
// locked target (libGTASA.so SHA-256 12527bfd...). Status:
// reversed, NOT verified on device (verified only by Farhan
// after a real-device test). Claims are TERAMATI (DWARF /
// disassembly / GOT-PLT relocations of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Layouts / module state (TERAMATI):
// - RpOpenGLLightAttentuation (opengllights.h:188, DWARF size
//   0x0C; member names INFERENSI from the GL attenuation
//   pnames they feed). The RpLight plugin data (plugin id
//   0x505, size 0x10) is { float softSpotExponent;
//   RpOpenGLLightAttentuation attenuation; } with constructor
//   default { 5, 1, 0, 5 } (rodata 0x71A250).
// - openglLightApplied RwUInt32[8] at 0x89B2A0,
//   openglAmbientLight RwRGBAReal at 0x89B2C0,
//   _rwOpenGLOpaqueBlack float[4] at 0x89B2D0,
//   _rwOpenGLLightingEnabled / _rwOpenGLColorMaterialEnabled /
//   _rwOpenGLNormalizeEnabled RwBool at 0x89B2E0/E4/E8,
//   rpOpenGLLightOffset RwInt32 static at 0x89B2EC,
//   openglOpaqueWhite float[4] static at 0x89B300,
//   openglLightStatus RwBool* static at 0x89B310, plus the
//   static bool bytes openglLightsMaxLights at 0x89B2F0
//   (set to 1 by Open, gates the status-array size/loop) and
//   openglUseAmbientLight at 0x89B318 (ambient light was
//   applied, selects the light-model ambient colour); both
//   names are TERAMATI from nm, neither has a DWARF entry.
// - Engine fields (TERAMATI offsets, INFERENSI names):
//   RwEngineInstance+0x08 currentWorld, +0x248 malloc,
//   +0x250 free. RwMatrixTag at/right/up/at/pos are reached
//   by offset (+0x20 at, +0x30 pos) because the canonical
//   definition in Maths/Quaternion.h carries its own RwV3d
//   and cannot sit next to ClothesBuilder.h's.
//
// Quirks preserved verbatim (TERAMATI, details in the .cpp):
// - GetNextLightApplied never checks slot 0, returns -1 when
//   slot 7 is FREE and 7 when slot 7 is taken (inverted last
//   test). The inlined copies differ: GlobalLightsEnable
//   skips the light when all of 1..7 are taken, while
//   LocalLightEnable then returns 1 (success) without
//   applying anything.
// - LocalLightEnable returns 1 for radius == 0 without
//   marking the slot, and returns 0 for an unknown light
//   type only after diffuse/position/attenuation were
//   already sent to GL. Point lights get no spot-exponent
//   call. Spot direction is the frame at-vector, unnegated.
// - GlobalLightsEnable treats every non-directional light
//   in the directional list as ambient (alpha never
//   accumulated) and disables every GL light not applied.
// - SetMaterialProperties ignores material specular; the
//   ambient alpha is colour alpha/255 on the vertex-colour
//   path and 1.0 otherwise, and diffuse alpha is not scaled
//   by the diffuse coefficient.
// - Open sets the 0x89B2F0 byte before reading it, so the
//   status allocation is always 0x20 bytes / 8 entries; on
//   malloc failure it returns 0 with the enable globals
//   already overwritten. Close always returns 1.
// - openglLightCopy returns nullptr when either side is
//   null (not the destination).
//
// CONFLICTS / DEDUPE for the coordinator: OpenGLPipe.h
// declares _rwOpenGLLightingEnabled /
// _rwOpenGLColorMaterialEnabled / _rwOpenGLOpaqueBlack and
// _rwOpenGLLightsSetMaterialProperties compatibly, and
// EmuLighting.h declares the emu_gl* functions below with
// the same signatures; this header does not include either
// (EmuLighting.h pulls ES2Shader.h layouts, OpenGLPipe.h
// pulls RwGeometry.h). tests/collision_stubs.cpp may
// weak-stub some of these names; the strong definitions
// here win where linked.
//
// BELUM TERBUKTI: RpLightFlag enumerator names/values (only
// the flags byte test is observed),
// RpOpenGLLightAttentuation member names, and the
// exact return types of ClearLightApplied /
// _rwOpenGLLightsEnable / the setters (void, INFERENSI).

// RpLightFlag (balight.h; values INFERENSI, only the byte
// AND against RpLight object.flags is TERAMATI).
enum RpLightFlag : int32 {
    rpNALIGHTFLAG = 0,
    rpLIGHTATOMICS = 1,
    rpLIGHTWORLD = 2,
    rpLIGHTFLAGFORCEENUMSIZEINT = 2147483647,
};

// RpOpenGLLightAttentuation (opengllights.h:188, size 0x0C,
// DWARF; spelling with the extra 't' is the original).
struct RpOpenGLLightAttentuation {
    float constant;  // 0x00
    float linear;    // 0x04
    float quadratic; // 0x08
};
VALIDATE_SIZE(RpOpenGLLightAttentuation, 0xC);
VALIDATE_OFFSET(RpOpenGLLightAttentuation, linear, 0x4);
VALIDATE_OFFSET(RpOpenGLLightAttentuation, quadratic, 0x8);

// RpLight plugin data for plugin 0x505 (size 0x10, TERAMATI;
// struct name INFERENSI).
struct RpOpenGLLightPlugin {
    float softSpotExponent;                 // 0x00
    RpOpenGLLightAttentuation attenuation;  // 0x04
};
VALIDATE_SIZE(RpOpenGLLightPlugin, 0x10);
VALIDATE_OFFSET(RpOpenGLLightPlugin, attenuation, 0x4);

// Globals defined in OpenGLLights.cpp (this TU).
extern uint32 openglLightApplied[8];       // 0x89B2A0
extern RwRGBAReal openglAmbientLight;      // 0x89B2C0
extern float _rwOpenGLOpaqueBlack[4];      // 0x89B2D0
extern RwBool _rwOpenGLLightingEnabled;    // 0x89B2E0
extern RwBool _rwOpenGLColorMaterialEnabled; // 0x89B2E4
extern RwBool _rwOpenGLNormalizeEnabled;   // 0x89B2E8

struct RwMatrixTag; // bamatrix.h, size 0x40 (Maths/Quaternion.h)

// Externals (TERAMATI addresses/types; defined elsewhere).
extern "C" void* RwEngineInstance; // 0x89A358
RwMatrixTag* RwFrameGetLTM(RwFrame* frame); // 0x26FE10
uint32 emu_glIsEnabled(uint32 cap);
void emu_glEnable(uint32 cap);
void emu_glDisable(uint32 cap);
void emu_glLightf(uint32 light, uint32 pname, float param);
void emu_glLightfv(uint32 light, uint32 pname,
                   const float* params);
void emu_glLightModelfv(uint32 pname, const float* params);
void emu_glMaterialfv(uint32 face, uint32 pname,
                      const float* params);
void emu_glColorMaterial(uint32 face, uint32 mode);

// ---- the 16 functions of this TU ----------------------------

int32 GetNextLightApplied();                    // 0x2CC584
void ClearLightApplied();                       // 0x2CC600
RwBool _rpOpenGLLightPluginAttach();            // 0x2CC614
static void* openglLightConstructor(void* object, int32 offset,
                                    int32 size); // 0x2CC65C
static void* openglLightDestructor(void* object, int32 offset,
                                   int32 size);  // 0x2CC678
static void* openglLightCopy(void* dst, const void* src,
                             int32 offset, int32 size);
                                                 // 0x2CC67C
RwBool _rwOpenGLLightsOpen();                   // 0x2CC6A4
RwBool _rwOpenGLLightsClose();                  // 0x2CC7BC
void _rwOpenGLLightsEnable(int32 enable);       // 0x2CC850
RwBool _rwOpenGLLightsGlobalLightsEnable(
    RpLightFlag flags);                         // 0x2CC8D8
RwBool _rwOpenGLLightsLocalLightEnable(
    const RpLight* light);                      // 0x2CCC48
void _rwOpenGLLightsSetMaterialProperties(
    const RpMaterial* material, uint32 flags);  // 0x2CCED0
void RpOpenGLLightSetAttenuationParams(
    void* light,
    const RpOpenGLLightAttentuation* params);   // 0x2CD07C
RpOpenGLLightAttentuation
RpOpenGLLightGetAttenuationParams(const void* light);
                                                // 0x2CD09C
void RpOpenGLLightSetSoftSpotExponent(void* light,
                                      float exponent);
                                                // 0x2CD0B4
float RpOpenGLLightGetSoftSpotExponent(const void* light);
                                                // 0x2CD0D0
