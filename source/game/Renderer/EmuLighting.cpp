#include "EmuLighting.h"

#include <cmath>

// EmuLighting, reversed from libGTASA.so arm64 (locked
// SHA-256 12527bfd...). Status: reversed, NOT verified on
// device. Quirks of the original are kept and noted inline.
// GL enum values below are the raw constants the disassembly
// compares against (TERAMATI); their GL names are INFERENSI
// from the standard GL fixed-function lighting enums.

namespace emuext { // external symbols, original mangled names
extern uint32 curShaderStateFlags asm("curShaderStateFlags");
extern uint32 curEmulatorStateFlags
    asm("curEmulatorStateFlags");
RQMatrix* GetCurrentObjectMatrix()
    asm("_Z22GetCurrentObjectMatrixv");
int32 GetMobileEffectSetting()
    asm("_Z22GetMobileEffectSettingv");
} // namespace emuext

namespace {

// Default light, TERAMATI inlined eight times in
// _GLOBAL__sub_I_EmuLighting.cpp (0x231AE4): inactive, not
// dirty, ambient/specular (0,0,0,1), diffuse (1,1,1,1),
// position (0,0,1,0), spotDirection (0,0,-1,0),
// spotExponent 0, spotCutoff 180, attenuation (1,0,0,1).
EmuLight DefaultLight() {
    return EmuLight{false,
                    false,
                    RQVector(0.0f, 0.0f, 0.0f, 1.0f),
                    RQVector(1.0f, 1.0f, 1.0f, 1.0f),
                    RQVector(0.0f, 0.0f, 0.0f, 1.0f),
                    RQVector(0.0f, 0.0f, 1.0f, 0.0f),
                    RQVector(0.0f, 0.0f, -1.0f, 0.0f),
                    0.0f,
                    180.0f,
                    RQVector(1.0f, 0.0f, 0.0f, 1.0f)};
}

// The compare-then-store pattern used by every setter below:
// store (and report a change) only when some component
// differs. NaN compares unequal, exactly like the original's
// fcmp/b.ne chain.
bool SetVec4(float* dst, const float* src) {
    if (dst[0] == src[0] && dst[1] == src[1] &&
        dst[2] == src[2] && dst[3] == src[3])
        return false;
    dst[0] = src[0];
    dst[1] = src[1];
    dst[2] = src[2];
    dst[3] = src[3];
    return true;
}

bool SetScalar(float& dst, float src) {
    if (dst == src)
        return false;
    dst = src;
    return true;
}

// Light type from position.w / spotCutoff, TERAMATI inlined
// in emu_glLightfv (and in SetLightToTypeIndex, emulight.h):
// directional when w == 0, point when cutoff >= 180, else
// spot. A NaN cutoff is not >= 180, so it classifies spot
// (TERAMATI A/B gl2_light_getters 2026-12-21: orig leaves
// AssignedLights[ELT_POINT][4] null for the NaN-cutoff light
// where the old `< 180 ? SPOT : POINT` rev stored it).
int32 LightType(float positionW, float spotCutoff) {
    if (positionW == 0.0f)
        return ELT_DIRECTIONAL;
    return spotCutoff >= 180.0f ? ELT_POINT : ELT_SPOT;
}

void SetAmbientLight(const float* scaled) {
    if (SetVec4(AmbientLightColor.arr, scaled))
        AmbientLightDirty = true;
}

} // namespace

// TU globals. Initial values TERAMATI from
// _GLOBAL__sub_I_EmuLighting.cpp and the .data image
// (AmbientLightDirty = true, curAlphaModulate = 1.0f; the
// rest are BSS zeroes apart from the vectors below).
EmuLight EmulatorLights[8] = {
    DefaultLight(), DefaultLight(), DefaultLight(),
    DefaultLight(), DefaultLight(), DefaultLight(),
    DefaultLight(), DefaultLight()};
EmuLight* AssignedLights[ELT_MAX][8];
RQVector AmbientLightColor(0.2f, 0.2f, 0.2f, 1.0f);
RQVector MaterialAmbient(0.2f, 0.2f, 0.2f, 1.0f);
RQVector MaterialDiffuse(0.8f, 0.8f, 0.8f, 1.0f);
RQVector MaterialSpecular(0.0f, 0.0f, 0.0f, 1.0f);
RQVector MaterialEmissive(0.0f, 0.0f, 0.0f, 1.0f);
float MaterialShininess;
bool MaterialDirty;
int32 alphaStack;
bool AmbientLightDirty = true;
float curAlphaModulate = 1.0f;

RQVector& GetMaterialParameter(uint32 pname) {
    // Quirk: MaterialDiffuse is the fallthrough for every
    // pname except these three (including GL_DIFFUSE 0x1201
    // itself and any garbage value).
    switch (pname) {
    case 0x1200: // GL_AMBIENT
        return MaterialAmbient;
    case 0x1202: // GL_SPECULAR
        return MaterialSpecular;
    case 0x1600: // GL_EMISSION
        return MaterialEmissive;
    default:
        return MaterialDiffuse;
    }
}

float GetMaterialShininess() { return MaterialShininess; }

bool GetMaterialDirty() { return MaterialDirty; }

void SetMaterialDirty(bool dirty) { MaterialDirty = dirty; }

EmuLight* GetLight(uint32 index) {
    // No bounds check in the original.
    return &EmulatorLights[index];
}

EmuLight* GetLightByType(EmuLightType type, uint32 index) {
    // No bounds check in the original.
    return AssignedLights[type][index];
}

const RQVector& GetAmbientLightColor() {
    return AmbientLightColor;
}

bool* GetAmbientLightDirty() { return &AmbientLightDirty; }

void emu_glLightModelf(uint32 pname, float param) {
    if (pname != 0x0B53) // GL_LIGHT_MODEL_AMBIENT
        return;
    // Quirk: first component scaled by 1.5, the other three
    // by 1.5 again (2.25 total) — the scalar is treated like
    // the first element of a vec4 that then gets the vec4
    // 1.5x treatment.
    float first = param * 1.5f;
    float rest = first * 1.5f;
    float scaled[4] = {first, rest, rest, rest};
    SetAmbientLight(scaled);
}

void emu_glLightModelfv(uint32 pname, const float* params) {
    if (pname != 0x0B53) // GL_LIGHT_MODEL_AMBIENT
        return;
    float scaled[4] = {params[0] * 1.5f, params[1] * 1.5f,
                       params[2] * 1.5f, params[3] * 1.5f};
    SetAmbientLight(scaled);
}

void emu_glLightModeli(uint32, int32) {
    // Empty in the original (single ret).
}

void emu_glLightModeliv(uint32 pname, const int32* params) {
    if (pname != 0x0B53) // GL_LIGHT_MODEL_AMBIENT
        return;
    // int -> float via (float)value * 2^-31, then the usual
    // 1.5x ambient scale.
    float scaled[4];
    for (int i = 0; i < 4; i++)
        scaled[i] = (float)params[i] * 0x1p-31f * 1.5f;
    SetAmbientLight(scaled);
}

void emu_glLightf(uint32 light, uint32 pname, float param) {
    // Only the scalar pnames 0x1205..0x1209 are forwarded;
    // vector pnames are silently dropped.
    if (pname - 0x1205 > 4)
        return;
    emu_glLightfv(light, pname, &param);
}

void emu_glLightfv(uint32 light, uint32 pname,
                   const float* params) {
    // Signed index, no bounds check in the original.
    EmuLight& emuLight =
        EmulatorLights[(int32)(light - 0x4000)]; // GL_LIGHT0
    int32 oldType = LightType(emuLight.position.arr[3],
                              emuLight.spotCutoff);
    // The value the type recompute tests against zero. It is
    // position.w for every pname except GL_DIFFUSE, where the
    // original's register reuse leaves the scaled blue
    // component there (quirk, TERAMATI); GL_POSITION leaves
    // the transformed w.
    float typeW = emuLight.position.arr[3];
    bool changed;
    switch (pname) {
    case 0x1200: // GL_AMBIENT
        changed =
            SetVec4(emuLight.ambientIntensity.arr, params);
        break;
    case 0x1201: { // GL_DIFFUSE, scaled by 1.5
        float scaled[4] = {params[0] * 1.5f, params[1] * 1.5f,
                           params[2] * 1.5f, params[3] * 1.5f};
        typeW = scaled[2];
        changed =
            SetVec4(emuLight.diffuseIntensity.arr, scaled);
        break;
    }
    case 0x1202: // GL_SPECULAR
        changed =
            SetVec4(emuLight.specularIntensity.arr, params);
        break;
    case 0x1203: { // GL_POSITION, through the object matrix
        const float* m =
            emuext::GetCurrentObjectMatrix()->arr;
        float out[4];
        for (int i = 0; i < 4; i++) {
            // Row-vector times matrix, fma chain in the
            // original's order.
            float acc = params[1] * m[4 + i];
            acc = std::fma(params[0], m[i], acc);
            acc = std::fma(params[2], m[8 + i], acc);
            acc = std::fma(params[3], m[12 + i], acc);
            out[i] = acc;
        }
        typeW = out[3];
        changed = SetVec4(emuLight.position.arr, out);
        break;
    }
    case 0x1204: // GL_SPOT_DIRECTION
        changed = SetVec4(emuLight.spotDirection.arr, params);
        break;
    case 0x1205: // GL_SPOT_EXPONENT
        changed = SetScalar(emuLight.spotExponent, params[0]);
        break;
    case 0x1206: // GL_SPOT_CUTOFF
        changed = SetScalar(emuLight.spotCutoff, params[0]);
        break;
    case 0x1207: // GL_CONSTANT_ATTENUATION
        changed =
            SetScalar(emuLight.attenuation.arr[0], params[0]);
        break;
    case 0x1208: // GL_LINEAR_ATTENUATION
        changed =
            SetScalar(emuLight.attenuation.arr[1], params[0]);
        break;
    case 0x1209: // GL_QUADRATIC_ATTENUATION
        changed =
            SetScalar(emuLight.attenuation.arr[2], params[0]);
        break;
    default:
        return;
    }
    if (!changed || !emuLight.active)
        return;
    emuLight.dirty = true;
    if (LightType(typeW, emuLight.spotCutoff) != oldType)
        emuext::curEmulatorStateFlags |= 0x10000000;
}

void emu_glLighti(uint32 light, uint32 pname, int32 param) {
    // Same scalar-only gate as emu_glLightf; the int is
    // converted with a plain (float) cast, no 2^-31 scaling.
    if (pname - 0x1205 > 4)
        return;
    float value = (float)param;
    emu_glLightfv(light, pname, &value);
}

void emu_glLightiv(uint32 light, uint32 pname,
                   const int32* params) {
    // Quirk: the buffer is only partly filled depending on
    // pname (GL_SPOT_DIRECTION converts 3 components, the
    // scalar pnames 1, an invalid pname none) and
    // emu_glLightfv is called unconditionally, so it reads
    // whatever was on the stack for the rest — exactly like
    // the original.
    float buffer[4];
    switch (pname) {
    case 0x1200: // GL_AMBIENT
    case 0x1201: // GL_DIFFUSE
    case 0x1202: // GL_SPECULAR
        for (int i = 0; i < 4; i++)
            buffer[i] = (float)params[i] * 0x1p-31f;
        break;
    case 0x1203: // GL_POSITION
        for (int i = 0; i < 4; i++)
            buffer[i] = (float)params[i];
        break;
    case 0x1204: // GL_SPOT_DIRECTION: w left uninitialised
        for (int i = 0; i < 3; i++)
            buffer[i] = (float)params[i];
        break;
    default: // scalar pnames and anything else
        if (pname - 0x1200 <= 9)
            buffer[0] = (float)params[0];
        break;
    }
    emu_glLightfv(light, pname, buffer);
}

void emu_glMaterialf(uint32 face, uint32 pname, float param) {
    // Forwarded unconditionally; for vector pnames
    // emu_glMaterialfv reads past the single float, as in
    // the original.
    emu_glMaterialfv(face, pname, &param);
}

void emu_glMaterialfv(uint32 face, uint32 pname,
                      const float* params) {
    // Quirk: GL_FRONT_AND_BACK (0x0405) is ignored outright;
    // every other face value is accepted.
    if (face == 0x0405)
        return;
    switch (pname) {
    case 0x1200: // GL_AMBIENT
        if (SetVec4(MaterialAmbient.arr, params))
            MaterialDirty = true;
        break;
    case 0x1201: // GL_DIFFUSE
        if (SetVec4(MaterialDiffuse.arr, params))
            MaterialDirty = true;
        break;
    case 0x1202: // GL_SPECULAR
        if (SetVec4(MaterialSpecular.arr, params))
            MaterialDirty = true;
        break;
    case 0x1600: // GL_EMISSION
        if (SetVec4(MaterialEmissive.arr, params))
            MaterialDirty = true;
        break;
    case 0x1601: // GL_SHININESS
        if (SetScalar(MaterialShininess, params[0]))
            MaterialDirty = true;
        break;
    case 0x1602: // GL_AMBIENT_AND_DIFFUSE
        if (SetVec4(MaterialAmbient.arr, params))
            MaterialDirty = true;
        if (SetVec4(MaterialDiffuse.arr, params))
            MaterialDirty = true;
        break;
    default:
        break;
    }
}

void emu_LightingSetBackLight(uint8 enable) {
    // Back light only on the highest mobile effect setting
    // (INFERENSI name for the == 3 test); every other path
    // clears the flag bit.
    if (enable && emuext::GetMobileEffectSetting() == 3)
        emuext::curShaderStateFlags |= 0x1000;
    else
        emuext::curShaderStateFlags &= ~0x1000u;
}

float GetAlphaModulate() { return curAlphaModulate; }

void emu_DisableAlphaModulate() {
    // Plain counter: it can go negative, and the flag bit is
    // cleared whenever the count drops to zero or below.
    if (--alphaStack <= 0)
        emuext::curShaderStateFlags &= ~0x4u;
}

void emu_EnableAlphaModulate(float alpha) {
    curAlphaModulate = alpha;
    emuext::curShaderStateFlags |= 0x4;
    alphaStack++;
}
