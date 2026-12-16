#pragma once

#include "ES2Shader.h" // canonical RQVector / RQMatrix layouts

// EmuLighting — original RWMBR/SDK/gl2toes2/EmuLighting.cpp
// (emulight.h for EmuLight/EmuLightType). All 22 ledger game
// symbols of that TU (0x24CDDC..0x24D868) are reimplemented in
// EmuLighting.cpp from the arm64 disassembly/DWARF of the
// locked target (libGTASA.so SHA-256 12527bfd...). The TU's
// _GLOBAL__sub_I_EmuLighting.cpp (0x231AE4, library scope) is
// not a ledger game symbol; its initial values are replicated
// by the global initialisers in EmuLighting.cpp. Status:
// reversed, NOT yet verified on device (verified only by
// Farhan after a real-device test). Claims are TERAMATI
// (DWARF/disassembly of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// CONFLICTS / DEDUPE for the coordinator:
// - EmuShader.cpp carries a local minimal EmuLight (size
//   0x5C, fields enabled/dirty/vec14/vec34/field40/field58)
//   and EmuLightType { EmuLightType0 } because this header did
//   not exist yet. The canonical layout below is size 0x6C
//   (DWARF emulight.h:18); EmuShader.cpp should drop its local
//   copy and include this header at integration. It does not
//   include this header today, so both TUs still compile.
// - EmuLight's ctor/IsActive/SetActive/GetType and
//   SetLightToTypeIndex are emulight.h ledger rows, NOT part
//   of this TU, and stay external/undefined here. The ctor's
//   defaults (TERAMATI inlined in _GLOBAL__sub_I) are spelled
//   out in the EmulatorLights initialiser instead; constructing
//   a fresh EmuLight elsewhere does not get them yet.
// - EmuShader.cpp declares GetMaterialParameter /
//   GetAmbientLightColor as returning float* (same mangling
//   and ABI); DWARF says RQVector& / const RQVector&
//   (TERAMATI), which is what this header uses.
// - tests/collision_stubs.cpp has weak inert stubs for some
//   of these symbols (GetLight, GetLightByType,
//   GetMaterialParameter, GetMaterialDirty,
//   GetAmbientLightColor/Dirty, GetAlphaModulate,
//   emu_Enable/DisableAlphaModulate); the strong definitions
//   here win at link time.
// - Globals curShaderStateFlags / curEmulatorStateFlags and
//   functions GetCurrentObjectMatrix (EmuMatrices.cpp) /
//   GetMobileEffectSetting (osw.cpp) are unreversed externals,
//   declared in the .cpp only.
//
// Quirks preserved (TERAMATI, see EmuLighting.cpp):
// emu_glMaterialfv ignores face 0x0405 (GL_FRONT_AND_BACK)
// outright and accepts any other face; GetMaterialParameter
// returns MaterialDiffuse for every pname except
// 0x1200/0x1202/0x1600; emu_glLightModelf scales the first
// ambient component by 1.5 but the rest by 2.25;
// emu_glLightModeli is empty; diffuse light colour is scaled
// by 1.5 (ambient/specular are not) and the light-type
// recompute after a diffuse change tests the scaled blue
// component instead of position.w; emu_glLightiv converts
// only 3 components for GL_SPOT_DIRECTION (w is whatever was
// on the stack) and forwards even invalid pnames to
// emu_glLightfv with an uninitialised buffer; no index or
// pname is bounds-checked anywhere; alphaStack is a plain
// counter that emu_DisableAlphaModulate can drive negative.

// emulight.h:11 (DWARF enumerators TERAMATI).
enum EmuLightType : int32 {
    ELT_DIRECTIONAL = 0,
    ELT_POINT = 1,
    ELT_SPOT = 2,
    ELT_MAX = 3,
};

// emulight.h:18, size 0x6C, no vtable (DWARF). Member names
// and offsets TERAMATI. attenuation.arr[3] (0x68) is padding
// in practice: only [0..2] are written by emu_glLightfv
// (INFERENSI from the scalar cases 0x1207..0x1209).
struct EmuLight {
    bool active;                // 0x00 (emulight.h:80)
    bool dirty;                 // 0x01 (emulight.h:83)
    // pad 0x02..0x03
    RQVector ambientIntensity;  // 0x04 (emulight.h:86)
    RQVector diffuseIntensity;  // 0x14 (emulight.h:87)
    RQVector specularIntensity; // 0x24 (emulight.h:88)
    RQVector position;          // 0x34 (emulight.h:89)
    RQVector spotDirection;     // 0x44 (emulight.h:93)
    float spotExponent;         // 0x54 (emulight.h:94)
    float spotCutoff;           // 0x58 (emulight.h:95)
    RQVector attenuation;       // 0x5C (emulight.h:98)
};
VALIDATE_SIZE(EmuLight, 0x6C);
VALIDATE_OFFSET(EmuLight, active, 0x00);
VALIDATE_OFFSET(EmuLight, dirty, 0x01);
VALIDATE_OFFSET(EmuLight, ambientIntensity, 0x04);
VALIDATE_OFFSET(EmuLight, diffuseIntensity, 0x14);
VALIDATE_OFFSET(EmuLight, specularIntensity, 0x24);
VALIDATE_OFFSET(EmuLight, position, 0x34);
VALIDATE_OFFSET(EmuLight, spotDirection, 0x44);
VALIDATE_OFFSET(EmuLight, spotExponent, 0x54);
VALIDATE_OFFSET(EmuLight, spotCutoff, 0x58);
VALIDATE_OFFSET(EmuLight, attenuation, 0x5C);

// TU globals (symbol names TERAMATI via nm/relocations;
// extents INFERENSI from adjacent symbol addresses:
// EmulatorLights[8] fills 0x890300..0x890660, AssignedLights
// [ELT_MAX][8] fills 0x890660..0x890720, then the four-float
// material/ambient vectors back to back).
extern EmuLight EmulatorLights[8];
extern EmuLight* AssignedLights[ELT_MAX][8];
extern RQVector AmbientLightColor;
extern RQVector MaterialAmbient;
extern RQVector MaterialDiffuse;
extern RQVector MaterialSpecular;
extern RQVector MaterialEmissive;
extern float MaterialShininess;
extern bool MaterialDirty;
extern int32 alphaStack;
extern bool AmbientLightDirty;
extern float curAlphaModulate;

RQVector& GetMaterialParameter(uint32 pname);
float GetMaterialShininess();
bool GetMaterialDirty();
void SetMaterialDirty(bool dirty);
EmuLight* GetLight(uint32 index);
EmuLight* GetLightByType(EmuLightType type, uint32 index);
const RQVector& GetAmbientLightColor();
bool* GetAmbientLightDirty();
void emu_glLightModelf(uint32 pname, float param);
void emu_glLightModelfv(uint32 pname, const float* params);
void emu_glLightModeli(uint32 pname, int32 param);
void emu_glLightModeliv(uint32 pname, const int32* params);
void emu_glLightf(uint32 light, uint32 pname, float param);
void emu_glLightfv(uint32 light, uint32 pname,
                   const float* params);
void emu_glLighti(uint32 light, uint32 pname, int32 param);
void emu_glLightiv(uint32 light, uint32 pname,
                   const int32* params);
void emu_glMaterialf(uint32 face, uint32 pname, float param);
void emu_glMaterialfv(uint32 face, uint32 pname,
                      const float* params);
void emu_LightingSetBackLight(uint8 enable);
float GetAlphaModulate();
void emu_DisableAlphaModulate();
void emu_EnableAlphaModulate(float alpha);
