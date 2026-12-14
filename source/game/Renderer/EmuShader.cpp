#include "EmuShader.h"

#include <cstring>

// EmuShader, reversed from libGTASA.so arm64 (locked SHA-256
// 12527bfd...). Status: reversed, NOT verified on device.
// Quirks of the original are kept and noted inline.
//
// RenderQueue pushes here have NO reserve/flush-up-front
// check (TERAMATI, unlike ES2Shader): opcode mirrored at
// queue+0x428, int32 words written at the cursor (+0x420),
// then under the optional mutex (+0x3E9 flag, +0x3F0 mutex)
// the committed pointer (+0x418) is atomically advanced,
// Process runs unless +0x3E8 is set, Flush when committed +
// 0x400 passes the end pointer (+0x400). Field names BELUM
// TERBUKTI (same shape as ES2Shader.cpp/RQTexture.cpp).

// EmuLight: only the offsets EmuShader touches are TERAMATI;
// total size and field names BELUM TERBUKTI.
enum EmuLightType : int32 { EmuLightType0 = 0 };
struct EmuLight {
    uint8 enabled;   // 0x00 (INFERENSI name)
    uint8 dirty;     // 0x01 (INFERENSI name)
    char pad02[0x12];
    float vec14[3];  // 0x14
    char pad20[0x14];
    float vec34[3];  // 0x34
    float field40;   // 0x40
    char pad44[0x14];
    float field58;   // 0x58
};
VALIDATE_OFFSET(EmuLight, dirty, 0x01);
VALIDATE_OFFSET(EmuLight, vec14, 0x14);
VALIDATE_OFFSET(EmuLight, vec34, 0x34);
VALIDATE_OFFSET(EmuLight, field40, 0x40);
VALIDATE_OFFSET(EmuLight, field58, 0x58);

namespace emuext { // external symbols, original mangled names
extern EmuShader* curAssignedShader asm("curAssignedShader");
extern bool ShaderClosetInitialized
    asm("ShaderClosetInitialized");
extern uint32 curShaderStateFlags asm("curShaderStateFlags");
extern uint32 curEmulatorStateFlags
    asm("curEmulatorStateFlags");
extern uint8 RQCaps[] asm("RQCaps");
extern RenderQueue* renderQueue asm("renderQueue");
extern bool emu_InternalBlendEnabled
    asm("emu_InternalBlendEnabled");
extern float detailTilingFactor asm("detailTilingFactor");
extern float waterVars[] asm("waterVars");
extern float colorInterp asm("colorInterp");
extern float DirectionalLightColourFromDay[]
    asm("DirectionalLightColourFromDay");

void OS_MutexObtain(void*) asm("_Z14OS_MutexObtainPv");
void OS_MutexRelease(void*) asm("_Z15OS_MutexReleasePv");
void InitShaderCache() asm("_Z15InitShaderCachev");
float GetAlphaModulate() asm("_Z16GetAlphaModulatev");
EmuLight* GetLight(uint32) asm("_Z8GetLightj");
void SetLightToTypeIndex(EmuLight*, uint32)
    asm("_Z19SetLightToTypeIndexP8EmuLightj");
EmuLight* GetLightByType(EmuLightType, uint32)
    asm("_Z14GetLightByType12EmuLightTypej");
int32 GetMobileEffectSetting()
    asm("_Z22GetMobileEffectSettingv");
bool rwIsDepthWriteOn() asm("_Z16rwIsDepthWriteOnv");
bool emu_IsAltRenderTarget() asm("_Z21emu_IsAltRenderTargetv");
uint8 emu_IsAltDrawing() asm("_Z16emu_IsAltDrawingv");
uint32 HashString(const char*) asm("_Z10HashStringPKc");
// RQShader::BuildSource (static, 0x2251E0 via PLT): fills
// pixel/vertex source pointers for a flag word (INFERENSI
// order from pCodeHash/vCodeHash stores).
void RQShaderBuildSource(uint32, const char**, const char**)
    asm("_ZN8RQShader11BuildSourceEjPPKcS2_");
RQShader* RQCreateShader(const char*, const char*, uint32)
    asm("_Z14RQCreateShaderPKcS0_j");
void RegisterShader(uint32) asm("_Z14RegisterShaderj");
void RQDeleteShader(RQShader*) asm("_Z14RQDeleteShaderP8RQShader");
RQMatrix* GetCurrentObjectMatrix()
    asm("_Z22GetCurrentObjectMatrixv");
RQMatrix* GetCurrentViewMatrix()
    asm("_Z20GetCurrentViewMatrixv");
RQMatrix* GetCurrentProjectionMatrix()
    asm("_Z26GetCurrentProjectionMatrixv");
RQMatrix* GetCurrentTextureMatrix()
    asm("_Z23GetCurrentTextureMatrixv");
float emu_GetEnvMapCoefficient()
    asm("_Z24emu_GetEnvMapCoefficientv");
uint8 emu_DistanceFogIsDirty()
    asm("_Z22emu_DistanceFogIsDirtyv");
float* emu_DistanceFogGetParameters()
    asm("_Z28emu_DistanceFogGetParametersv");
float* emu_DistanceFogGetColor()
    asm("_Z23emu_DistanceFogGetColorv");
void emu_DistanceFogSetDirty(uint8)
    asm("_Z23emu_DistanceFogSetDirtyh");
uint8 emu_CameraPositionIsDirty()
    asm("_Z25emu_CameraPositionIsDirtyv");
float* emu_GetCameraPosition()
    asm("_Z21emu_GetCameraPositionv");
void emu_CameraPositionSetDirty(uint8)
    asm("_Z26emu_CameraPositionSetDirtyh");
bool emu_InternalSkinMatricesDirty()
    asm("_Z29emu_InternalSkinMatricesDirtyv");
int32 emu_InternalSkinGetVectorCount()
    asm("_Z30emu_InternalSkinGetVectorCountv");
float* emu_InternalSkinGetMatrices()
    asm("_Z27emu_InternalSkinGetMatricesv");
bool* GetAmbientLightDirty() asm("_Z20GetAmbientLightDirtyv");
float* GetAmbientLightColor() asm("_Z20GetAmbientLightColorv");
bool GetMaterialDirty() asm("_Z16GetMaterialDirtyv");
float* GetMaterialParameter(uint32)
    asm("_Z20GetMaterialParameterj");
void SetMaterialDirty(bool) asm("_Z16SetMaterialDirtyb");
bool* GetGlobalColorDirty() asm("_Z19GetGlobalColorDirtyv");
float* GetGlobalColor() asm("_Z14GetGlobalColorv");
} // namespace emuext

extern "C" char* strdup(const char*);

namespace {
template <typename T> T& Field(void* p, int off) {
    return *reinterpret_cast<T*>(static_cast<char*>(p) + off);
}

// One queued command: opcode + up to two int32 words, then
// the shared commit tail. The original reloads renderQueue
// for every word written (kept).
void QueueCommand(int32 opcode, int32 a, int32 b, int words) {
    Field<int32>(emuext::renderQueue, 0x428) = opcode;
    int32 vals[3] = {opcode, a, b};
    for (int i = 0; i < words; i++) {
        char*& cursor = Field<char*>(emuext::renderQueue, 0x420);
        *reinterpret_cast<int32*>(cursor) = vals[i];
        cursor += 4;
    }
    void* queue = emuext::renderQueue;
    if (Field<uint8>(queue, 0x3E9))
        emuext::OS_MutexObtain(Field<void*>(queue, 0x3F0));
    int64 delta = (int64)Field<char*>(queue, 0x420) -
                  (int64)Field<char*>(queue, 0x418);
    __atomic_fetch_add(&Field<int64>(queue, 0x418), delta,
                       __ATOMIC_ACQ_REL);
    if (Field<uint8>(queue, 0x3E9))
        emuext::OS_MutexRelease(Field<void*>(queue, 0x3F0));
    if (!Field<uint8>(queue, 0x3E8))
        emuext::renderQueue->Process();
    if (Field<char*>(queue, 0x418) + 0x400 >
        Field<char*>(queue, 0x400))
        emuext::renderQueue->Flush();
}
} // namespace

EmuShader* EmuShader::curCustomShader;
RQShader* EmuShader::curSelectedShader;
EmuShader* EmuShader::ShaderCloset[256];

// Shared ctor/Recompile body (inlined at every original call
// site): build sources for programFlags, hash them, create
// the RQShader from strdup'd copies (the copies leak into
// RQCreateShader; the old shader is never deleted — quirk
// kept in Recompile/RecompileShaders).
void EmuShader::Recompile() { // 0x253DD0
    const char* pixelSource;
    const char* vertexSource;
    emuext::RQShaderBuildSource(programFlags, &pixelSource,
                                &vertexSource);
    pCodeHash = emuext::HashString(pixelSource);
    vCodeHash = emuext::HashString(vertexSource);
    char* pixelCopy = strdup(pixelSource);
    char* vertexCopy = strdup(vertexSource);
    shader = emuext::RQCreateShader(pixelCopy, vertexCopy,
                                    programFlags);
    ownsShader = true;
}

// 0x253E50.
EmuShader::EmuShader(uint32 flags) : programFlags(flags),
                                     nextShader(nullptr) {
    Recompile();
    emuext::RegisterShader(flags);
}

// 0x253EEC. programFlags = 0, RQCreateShader flags = -1;
// pCodeHash/vCodeHash are NOT initialised (quirk kept).
EmuShader::EmuShader(const char* pixelSource,
                     const char* vertexSource)
    : programFlags(0), nextShader(nullptr) {
    char* pixelCopy = strdup(pixelSource);
    char* vertexCopy = strdup(vertexSource);
    shader = emuext::RQCreateShader(pixelCopy, vertexCopy,
                                    0xFFFFFFFFu);
    ownsShader = true;
}

// 0x253F4C (D1/D2). ownsShader is ignored (quirk kept).
EmuShader::~EmuShader() { emuext::RQDeleteShader(shader); }

// 0x253D1C. Walks every closet bucket/list and recompiles in
// place; old RQShaders leak (see Recompile).
void EmuShader::RecompileShaders() {
    for (int i = 0; i < 256; i++)
        for (EmuShader* node = ShaderCloset[i]; node;
             node = node->nextShader)
            node->Recompile();
}

// 0x2531C0. Only runs the light census when the lighting bit
// (0x2) is set AND force is true; otherwise clears the three
// light-count bits. Either way force clears emulator bit 28
// at the end (TERAMATI).
void EmuShader::ReevaluateLightingFlags(bool force) {
    if ((emuext::curShaderStateFlags & 0x2) && force) {
        // counts[3] is the spot bucket: the original zeroes
        // only 12 bytes, leaving counts[3] uninitialised
        // (TERAMATI disassembly quirk); zeroed here instead
        // of reproducing an uninitialised read.
        int32 counts[4] = {0, 0, 0, 0};
        for (uint32 i = 0; i < 8; i++) {
            if (!emuext::GetLight(i)->enabled)
                continue;
            EmuLight* light = emuext::GetLight(i); // re-fetched
            int32 type = 0;
            if (light->field40 != 0.0f && light->field58 < 180.0f)
                type = 3;
            emuext::SetLightToTypeIndex(
                emuext::GetLight(i), (uint32)counts[type]);
            counts[type]++;
        }
        if (counts[0] > 0) {
            emuext::curShaderStateFlags |= 0x2000;
            emuext::GetLightByType(EmuLightType0, 0)->dirty = true;
            if (counts[0] == 1) {
                emuext::curShaderStateFlags &= ~0x4000u;
                emuext::curShaderStateFlags &= ~0x8000u;
            } else {
                emuext::curShaderStateFlags |= 0x4000;
                emuext::GetLightByType(EmuLightType0, 1)->dirty =
                    true;
                if (counts[0] >= 3 &&
                    emuext::GetMobileEffectSetting() >= 1) {
                    emuext::curShaderStateFlags |= 0x8000;
                    emuext::GetLightByType(EmuLightType0, 2)
                        ->dirty = true;
                } else {
                    emuext::curShaderStateFlags &= ~0x8000u;
                }
            }
        } else {
            emuext::curShaderStateFlags &= ~0x2000u;
            emuext::curShaderStateFlags &= ~0x4000u;
            emuext::curShaderStateFlags &= ~0x8000u;
        }
    } else {
        emuext::curShaderStateFlags &= ~0xE000u;
    }
    if (force)
        emuext::curEmulatorStateFlags &= ~(1u << 28);
}

// 0x253368. Mutates curShaderStateFlags in place; AssignShader
// restores the old value afterwards (quirk there).
void EmuShader::EvaluateRenderFlags() {
    uint32 flags = emuext::curShaderStateFlags;
    if ((flags & 0x201) == 0x200)
        emuext::curShaderStateFlags = flags & ~0x200u;
    if (!emuext::rwIsDepthWriteOn() ||
        (emuext::emu_IsAltRenderTarget() &&
         !(emuext::emu_IsAltDrawing() & 0xFF))) {
        flags = emuext::curShaderStateFlags;
        if ((flags & 0x201) == 0x1)
            emuext::curShaderStateFlags = flags & ~0x1u;
    }
    flags = emuext::curShaderStateFlags;
    if ((flags & 0x3000) == 0x1000) {
        flags &= ~0x1000u;
        emuext::curShaderStateFlags = flags;
    }
    // Bit 5 clear: drop bits 11/16/17. Then bit 16 is dropped
    // whenever bits 6/16 are present. (The original skips the
    // store only when it would write the same value.)
    if (!(flags & 0x20))
        flags &= 0xFFFCF7FFu;
    if (flags & 0x10040)
        flags &= ~0x10000u;
    emuext::curShaderStateFlags = flags;
    if ((flags & 0x4) && !emuext::emu_InternalBlendEnabled) {
        QueueCommand(34, 1, 0, 2);
        emuext::emu_InternalBlendEnabled = true;
    }
    if (!(emuext::curEmulatorStateFlags & (1u << 23)))
        emuext::curShaderStateFlags &= ~0x4u;
    flags = emuext::curShaderStateFlags;
    uint32 evaluated = flags;
    if ((emuext::curEmulatorStateFlags & (1u << 27)) &&
        (flags & 0x2))
        evaluated = (flags | 0x8) & ~0x10u;
    else
        evaluated = (flags | 0x10) & ~0x8u;
    if (flags & 0x800000)
        evaluated &= 0xFEFEE5BBu;
    emuext::curShaderStateFlags = evaluated;
}

// 0x252D60.
void EmuShader::AssignShader(bool force) {
    if (curCustomShader) {
        if (emuext::RQCaps[0xB])
            QueueCommand(39, 0, 0, 3);
        return;
    }
    if (!emuext::ShaderClosetInitialized) {
        std::memset(ShaderCloset, 0, sizeof(ShaderCloset));
        emuext::ShaderClosetInitialized = true;
        emuext::curAssignedShader = nullptr;
        emuext::InitShaderCache();
    }
    if ((emuext::curEmulatorStateFlags & (1u << 28)) || !force)
        ReevaluateLightingFlags(force);
    // Evaluate into a local copy, then restore the global
    // (quirk kept): the closet search below uses the
    // evaluated flags, curShaderStateFlags keeps the old ones.
    uint32 oldFlags = emuext::curShaderStateFlags;
    EvaluateRenderFlags();
    uint32 flags = emuext::curShaderStateFlags;
    emuext::curShaderStateFlags = oldFlags;
    if (emuext::RQCaps[0xB]) {
        if (!(flags & 0x1)) {
            QueueCommand(39, 0, 0, 3);
        } else {
            float alpha = (flags & 0x4)
                              ? emuext::GetAlphaModulate()
                              : 1.0f;
            float scale = (flags & 0x800)  ? 0.8f
                          : (flags & 0x200) ? 0.2f
                                            : 0.5f;
            alpha *= scale;
            flags &= ~0x1u;
            int32 bits;
            std::memcpy(&bits, &alpha, sizeof(bits));
            QueueCommand(39, 4, bits, 3);
        }
    }
    EmuShader* assigned = emuext::curAssignedShader;
    if (assigned && assigned->programFlags == flags) {
        assigned->Select(false);
        return;
    }
    uint32 bucket = flags & 0xFF;
    for (EmuShader* node = ShaderCloset[bucket]; node;
         node = node->nextShader) {
        if (node->programFlags == flags) {
            node->Select(true); // before curAssignedShader set
            emuext::curAssignedShader = node;
            return;
        }
    }
    EmuShader* created = new EmuShader(flags);
    created->nextShader = ShaderCloset[bucket];
    emuext::curAssignedShader = created;
    ShaderCloset[bucket] = created;
    created->Select(true);
}

// 0x253578. programFlags and shader are re-read at every
// stage, as in the original.
void EmuShader::Select(bool force) {
    curSelectedShader = shader;
    auto doMatrix = [&](RQShaderMatrixConstantID id,
                        RQMatrix* matrix) {
        if (force || matrix->dirty) {
            shader->SetMatrixConstant(id, matrix->arr);
            matrix->dirty = false;
        }
    };
    doMatrix(SCM_ObjectMatrix,
             emuext::GetCurrentObjectMatrix());
    doMatrix(SCM_ViewMatrix, emuext::GetCurrentViewMatrix());
    doMatrix(SCM_ProjectionMatrix,
             emuext::GetCurrentProjectionMatrix());
    if (programFlags & (1u << 25))
        shader->SetMatrixConstant(
            SCM_NormalMatrix,
            emuext::GetCurrentTextureMatrix()->arr);
    if (programFlags & 0x10040) {
        float coeff = emuext::emu_GetEnvMapCoefficient();
        if (!(programFlags & 0x20))
            coeff *= 0.5f;
        shader->SetVectorConstant(SCV_EnvMapCoefficient, &coeff,
                                  1);
    }
    if (programFlags & 0x4) {
        float alpha = emuext::GetAlphaModulate();
        shader->SetVectorConstant(SCV_AlphaModulate, &alpha, 1);
    }
    if (programFlags & 0x10000)
        shader->SetVectorConstant(SCV_DetailTilingFactor,
                                  &emuext::detailTilingFactor, 1);
    if (programFlags & 0x400) {
        if (force || (emuext::emu_DistanceFogIsDirty() & 0xFF)) {
            shader->SetVectorConstant(
                SCV_FogDistances,
                emuext::emu_DistanceFogGetParameters(), 3);
            shader->SetVectorConstant(
                SCV_FogColor, emuext::emu_DistanceFogGetColor(),
                3);
            emuext::emu_DistanceFogSetDirty(0);
        }
    }
    if (programFlags & 0x80000)
        shader->SetVectorConstant(SCV_WaterSpecs,
                                  emuext::waterVars, 3);
    if (programFlags & 0x100000)
        shader->SetVectorConstant(SCV_ColorInterp,
                                  &emuext::colorInterp, 1);
    if (programFlags & 0x0188007C0u) {
        if (force ||
            (emuext::emu_CameraPositionIsDirty() & 0xFF)) {
            shader->SetVectorConstant(
                SCV_CameraPosition,
                emuext::emu_GetCameraPosition(), 3);
            emuext::emu_CameraPositionSetDirty(0);
        }
    }
    if (programFlags & 0x180) {
        if (force || emuext::emu_InternalSkinMatricesDirty()) {
            if (emuext::emu_InternalSkinGetVectorCount() != 0)
                // Count fetched twice (quirk kept).
                shader->SetBonesConstant(
                    emuext::emu_InternalSkinGetVectorCount(),
                    emuext::emu_InternalSkinGetMatrices());
        }
    }
    if (programFlags & 0x2) {
        static RQVector zero(0.0f, 0.0f, 0.0f, 1.0f);
        static RQVector one(0.0f, 0.0f, 1.0f, 1.0f);
        if (force || *emuext::GetAmbientLightDirty()) {
            shader->SetVectorConstant(
                SCV_AmbientLightColor,
                emuext::GetAmbientLightColor(), 3);
            *emuext::GetAmbientLightDirty() = false;
        }
        auto doLight = [&](int32 index, int32 idA, int32 idB,
                           bool special) {
            EmuLight* light =
                emuext::GetLightByType(EmuLightType0,
                                       (uint32)index);
            if (!light) {
                if (force) {
                    shader->SetVectorConstant(
                        (RQShaderVectorConstantID)idA, zero.arr,
                        3);
                    shader->SetVectorConstant(
                        (RQShaderVectorConstantID)idB, one.arr, 3);
                    if (special)
                        shader->SetVectorConstant(
                            (RQShaderVectorConstantID)(idB + 1),
                            one.arr, 3);
                }
                return;
            }
            if (!force && !light->dirty)
                return; // dirty flag left untouched
            if (special) {
                float scaled[4] = {light->vec34[0] * -0.2f,
                                   light->vec34[1] * -0.2f,
                                   light->vec34[2] * -0.2f,
                                   light->field40 * -0.2f};
                shader->SetVectorConstant(
                    (RQShaderVectorConstantID)idA, light->vec14,
                    3);
                shader->SetVectorConstant(
                    (RQShaderVectorConstantID)idB, light->vec34,
                    3);
                shader->SetVectorConstant(
                    (RQShaderVectorConstantID)(idB + 1), scaled,
                    3);
            } else {
                shader->SetVectorConstant(
                    (RQShaderVectorConstantID)idA, light->vec14,
                    3);
                shader->SetVectorConstant(
                    (RQShaderVectorConstantID)idB, light->vec34,
                    3);
            }
            light->dirty = false;
        };
        if (programFlags & 0x2000)
            doLight(0, SCV_DirLightDiffuseColor,
                    SCV_DirLightDirection, true);
        if (programFlags & 0x4000)
            doLight(1, SCV_DirLight2DiffuseColor,
                    SCV_DirLight2Direction, false);
        if (programFlags & 0x8000)
            doLight(2, SCV_DirLight3DiffuseColor,
                    SCV_DirLight3Direction, false);
        if (force || emuext::GetMaterialDirty()) {
            if (!(programFlags & 0x8))
                shader->SetVectorConstant(
                    SCV_MaterialEmissive,
                    emuext::GetMaterialParameter(0x1600), 4);
            shader->SetVectorConstant(
                SCV_MaterialAmbient,
                emuext::GetMaterialParameter(0x1200), 4);
            if (programFlags & 0xE000)
                shader->SetVectorConstant(
                    SCV_MaterialDiffuse,
                    emuext::GetMaterialParameter(0x1201), 4);
            emuext::SetMaterialDirty(false);
        }
    }
    if (force) {
        if (programFlags & 0x200) {
            float diffuse[4] = {
                1.0f, 1.0f, 1.0f,
                (programFlags & 0x4)
                    ? emuext::GetAlphaModulate()
                    : 1.0f};
            shader->SetVectorConstant(
                SCV_AmbientLightColor,
                emuext::DirectionalLightColourFromDay, 3);
            shader->SetVectorConstant(SCV_MaterialAmbient,
                                      diffuse, 4);
        }
    } else if (!*emuext::GetGlobalColorDirty()) {
        return;
    }
    if (!(emuext::curEmulatorStateFlags & (1u << 23))) {
        shader->SetColorAttribute(emuext::GetGlobalColor());
        *emuext::GetGlobalColorDirty() = false;
    }
}
