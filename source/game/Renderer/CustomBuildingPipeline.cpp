#include "CustomBuildingPipeline.h"

#include <cstddef>
#include <cstdint>

// Bodies from the arm64 disassembly at 0x38C69C..0x38CCA4 of
// the locked target. External dependencies are declared
// minimally with their original mangled names (addresses
// TERAMATI via PLT/GOT); placeholder types below collide with
// the real RenderWare headers when those land — dedupe then.
// RenderWare struct fields are reached by byte offset
// (TERAMATI), so no full RW layouts are invented here.

namespace {

template <typename T>
T& At(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
template <typename T>
T At(const void* base, std::size_t offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

} // namespace

// CCustomCarEnvMapPipeline's material plugin data; only the
// fields this TU touches (offsets TERAMATI, full layout in
// CustomCarEnvMapPipeline.h). Global like the DN TU's copy;
// dedupe against CustomCarEnvMapPipeline.h when integrating.
struct CustomEnvMapPipeMaterialData {
    int8 scaleX;        // 0x00, fixed point x8
    int8 scaleY;        // 0x01
    int8 transSclX;     // 0x02
    int8 transSclY;     // 0x03
    uint8 shininess;    // 0x04, 0..255
    uint8 pad5[3];      // 0x05
    RwTexture* texture; // 0x08
};
VALIDATE_OFFSET(CustomEnvMapPipeMaterialData, shininess, 0x4);
VALIDATE_OFFSET(CustomEnvMapPipeMaterialData, texture, 0x8);

// Minimal definition only so DrawStored can be called; the
// real layout (mesh stride 0x58 TERAMATI in RenderCB) belongs
// to the RenderWare headers — dedupe when they land.
struct RxOpenGLMeshInstanceData {
    void DrawStored();
};

struct RxNodeDefinition;
struct RxPipelineNode;
enum RwRenderState : int32;

extern int32 ext_ms_envMapPluginOffset
    asm("_ZN24CCustomCarEnvMapPipeline21ms_envMapPluginOffsetE");
extern int32 MatFXMaterialDataOffset asm("MatFXMaterialDataOffset");
extern int32 _rwOpenGLLightingEnabled asm("_rwOpenGLLightingEnabled");
extern int32 _rwOpenGLColorMaterialEnabled
    asm("_rwOpenGLColorMaterialEnabled");
extern float _rwOpenGLOpaqueBlack[4] asm("_rwOpenGLOpaqueBlack");

RxPipeline* RxPipelineCreate() asm("_Z16RxPipelineCreatev");
RxNodeDefinition* RxNodeDefinitionGetOpenGLAtomicAllInOne()
    asm("_Z39RxNodeDefinitionGetOpenGLAtomicAllInOnev");
RxPipeline* RxPipelineLock(RxPipeline* pipe)
    asm("_Z14RxPipelineLockP10RxPipeline");
RxPipeline* RxLockedPipeAddFragment(RxPipeline* pipe, uint32* a,
                                    RxNodeDefinition* node, ...)
    asm("_Z23RxLockedPipeAddFragmentP10RxPipelinePjP16RxNodeDefinitionz");
RxPipeline* RxLockedPipeUnlock(RxPipeline* pipe)
    asm("_Z18RxLockedPipeUnlockP10RxPipeline");
RxPipelineNode* RxPipelineFindNodeByName(RxPipeline* pipe, const char* name,
                                         RxPipelineNode* node, int32* index)
    asm("_Z24RxPipelineFindNodeByNameP10RxPipelinePKcP14RxPipelineNodePi");
void RxOpenGLAllInOneSetRenderCallBack(
    RxPipelineNode* node,
    void (*callback)(RwResEntry*, void*, uint8, uint32))
    asm("_Z33RxOpenGLAllInOneSetRenderCallBackP14RxPipelineNodePFvP10RwResEntryPvhjE");
void _rxPipelineDestroy(RxPipeline* pipe)
    asm("_Z18_rxPipelineDestroyP10RxPipeline");
int32 RpMatFXMaterialGetEffects(const RpMaterial* material)
    asm("_Z25RpMatFXMaterialGetEffectsPK10RpMaterial");
CustomEnvMapPipeMaterialData* DuplicateCustomEnvMapPipeMaterialData(
    CustomEnvMapPipeMaterialData** data)
    asm("_ZN24CCustomCarEnvMapPipeline37DuplicateCustomEnvMapPipeMaterialDataEPP28CustomEnvMapPipeMaterialData");
RpGeometry* RpGeometryForAllMaterials(
    RpGeometry* geometry, RpMaterial* (*callback)(RpMaterial*, void*),
    void* data)
    asm("_Z25RpGeometryForAllMaterialsP10RpGeometryPFP10RpMaterialS2_PvES3_");
void SetPipelineID(RpAtomic* atomic, uint32 id)
    asm("_Z13SetPipelineIDP8RpAtomicj");
void emu_EnableAlphaModulate(float alpha)
    asm("_Z23emu_EnableAlphaModulatef");
void emu_DisableAlphaModulate() asm("_Z24emu_DisableAlphaModulatev");
void _rwOpenGLSetRenderState(RwRenderState state, void* value)
    asm("_Z23_rwOpenGLSetRenderState13RwRenderStatePv");
void _rwOpenGLSetRenderStateNoExtras(RwRenderState state, void* value)
    asm("_Z31_rwOpenGLSetRenderStateNoExtras13RwRenderStatePv");
void _rwOpenGLLightsSetMaterialProperties(const RpMaterial* material,
                                          uint32 flags)
    asm("_Z36_rwOpenGLLightsSetMaterialPropertiesPK10RpMaterialj");
void emu_glDisable(uint32 cap) asm("_Z13emu_glDisablej");
void emu_glColor4fv(const float* colour) asm("_Z14emu_glColor4fvPKf");

RxPipeline* CCustomBuildingPipeline::ObjPipeline;

// 0x38C69C / 0x38C6A0: empty.
CCustomBuildingPipeline::CCustomBuildingPipeline() {}
CCustomBuildingPipeline::~CCustomBuildingPipeline() {}

// 0x38C6A4
RwBool CCustomBuildingPipeline::CreatePipe() {
    ObjPipeline = CreateCustomObjPipe();
    return ObjPipeline != nullptr;
}

// 0x38C6D0. No instance callback (unlike the DN pipeline);
// a missing node destroys the pipe (TERAMATI).
RxPipeline* CCustomBuildingPipeline::CreateCustomObjPipe() {
    RxPipeline* pipe = RxPipelineCreate();
    RxNodeDefinition* nodeDef = RxNodeDefinitionGetOpenGLAtomicAllInOne();
    if (pipe) {
        RxPipeline* locked = RxPipelineLock(pipe);
        if (!locked || !RxLockedPipeAddFragment(locked, nullptr, nodeDef,
                                                nullptr) ||
            !RxLockedPipeUnlock(locked)) {
            _rxPipelineDestroy(pipe);
            return nullptr;
        }
        // Node name is the first field of the node definition.
        RxPipelineNode* node = RxPipelineFindNodeByName(
            pipe, At<const char*>(nodeDef, 0x0), nullptr, nullptr);
        if (!node) {
            _rxPipelineDestroy(pipe);
            return nullptr;
        }
        RxOpenGLAllInOneSetRenderCallBack(node, CustomPipeRenderCB);
        // Two plugin ids at +0x40/+0x44 (TERAMATI constant).
        At<uint32>(pipe, 0x40) = 0x53F2009C;
        At<uint32>(pipe, 0x44) = 0x53F2009C;
    }
    return pipe;
}

// 0x38C780
void CCustomBuildingPipeline::DestroyPipe() {
    if (ObjPipeline) {
        _rxPipelineDestroy(ObjPipeline);
        ObjPipeline = nullptr;
    }
}

namespace {

CustomEnvMapPipeMaterialData** EnvMapDataSlot(RpMaterial* material) {
    return reinterpret_cast<CustomEnvMapPipeMaterialData**>(
        static_cast<char*>(static_cast<void*>(material)) +
        ext_ms_envMapPluginOffset);
}
CustomEnvMapPipeMaterialData* EnvMapData(RpMaterial* material) {
    return *EnvMapDataSlot(material);
}
// RwTexture filter/address word at +0x60 (TERAMATI).
void SetTextureFilterWord(RwTexture* texture) {
    At<uint16>(texture, 0x60) = 0x1102;
}
// Setters go through Duplicate...; a null result is a no-op.
CustomEnvMapPipeMaterialData* DuplicateEnv(RpMaterial* material) {
    return DuplicateCustomEnvMapPipeMaterialData(EnvMapDataSlot(material));
}

} // namespace

// 0x38C7B0. The void* argument is never read (TERAMATI).
RpMaterial* CCustomBuildingPipeline::CustomPipeMaterialSetup(
    RpMaterial* material, void*) {
    At<int32>(material, 0x1C) = 0;
    if (RpMatFXMaterialGetEffects(material) == 2) {
        CustomEnvMapPipeMaterialData* env = DuplicateEnv(material);
        if (env) {
            void* matFx = At<void*>(material, MatFXMaterialDataOffset);
            RwTexture* texture = At<RwTexture*>(matFx, 0x8);
            env->texture = texture;
            if (texture)
                SetTextureFilterWord(texture);
        }
    }
    RwBool hasEnvMap = 0;
    CustomEnvMapPipeMaterialData* env = EnvMapData(material);
    if (env) {
        float shininess = env->shininess * (1.0f / 255.0f);
        if (shininess != 0.0f)
            hasEnvMap = env->texture != nullptr;
    }
    At<int32>(material, 0x1C) =
        (At<int32>(material, 0x1C) & ~7) | hasEnvMap;
    return material;
}

// 0x38C870. Quirk: a null texture copies the MatFX texture
// instead of clearing; the material null check only exists on
// that path (TERAMATI).
void CCustomBuildingPipeline::SetFxEnvTexture(RpMaterial* material,
                                              RwTexture* texture) {
    CustomEnvMapPipeMaterialData* env = DuplicateEnv(material);
    if (!env)
        return;
    if (!texture) {
        if (material) {
            void* matFx = At<void*>(material, MatFXMaterialDataOffset);
            texture = At<RwTexture*>(matFx, 0x8);
        }
        env->texture = texture;
        if (!texture)
            return;
    } else {
        env->texture = texture;
    }
    SetTextureFilterWord(texture);
}

// 0x38C8E4
float CCustomBuildingPipeline::GetFxEnvShininess(RpMaterial* material) {
    CustomEnvMapPipeMaterialData* env = EnvMapData(material);
    if (env)
        return env->shininess * (1.0f / 255.0f);
    return 0.0f;
}

// 0x38C918
RwTexture* CCustomBuildingPipeline::GetFxEnvTexture(RpMaterial* material) {
    CustomEnvMapPipeMaterialData* env = EnvMapData(material);
    if (env)
        return env->texture;
    return nullptr;
}

// 0x38C93C
RpAtomic* CCustomBuildingPipeline::CustomPipeAtomicSetup(
    RpAtomic* atomic) {
    RpGeometryForAllMaterials(At<RpGeometry*>(atomic, 0x30),
                              CustomPipeMaterialSetup, nullptr);
    At<RxPipeline*>(atomic, 0xA0) = ObjPipeline;
    SetPipelineID(atomic, 0x53F2009C);
    return atomic;
}

// 0x38C990. object/type are never read (TERAMATI). Meshes are
// 0x58 bytes starting at resEntry+0x34, count is the uint16 at
// +0x32. Quirks kept: alpha==0 meshes are skipped before any
// state change, and the raster-flag skip path still disables
// alpha modulation but leaves the render state as set.
void CCustomBuildingPipeline::CustomPipeRenderCB(RwResEntry* resEntry,
                                                 void*, uint8,
                                                 uint32 flags) {
    uint16 count = At<uint16>(resEntry, 0x32);
    if (!count)
        return;
    char* mesh = static_cast<char*>(static_cast<void*>(resEntry)) + 0x34;
    do {
        RpMaterial* material = At<RpMaterial*>(mesh, 0x48);
        uint8 alpha = At<uint8>(material, 0xB);
        count--;
        RwBool useAlpha = 0;
        if (At<int32>(mesh, 0x50) != 0 || alpha != 0xFF) {
            if (alpha == 0) {
                mesh += 0x58;
                continue;
            }
            emu_EnableAlphaModulate(alpha / 255.0f);
            useAlpha = 1;
        }
        _rwOpenGLSetRenderState(
            static_cast<RwRenderState>(12),
            reinterpret_cast<void*>(static_cast<uintptr_t>(useAlpha)));
        if (_rwOpenGLLightingEnabled) {
            _rwOpenGLLightsSetMaterialProperties(material, flags);
        } else {
            if (_rwOpenGLColorMaterialEnabled) {
                emu_glDisable(0xB57);
                _rwOpenGLColorMaterialEnabled = 0;
            }
            if (!(flags & 0x8))
                emu_glColor4fv(_rwOpenGLOpaqueBlack);
        }
        RwTexture* texture = At<RwTexture*>(material, 0x0);
        if ((flags & 0x84) && texture) {
            void* raster = At<void*>(texture, 0x0);
            if (At<uint8>(raster, 0x40) & 1) {
                if (useAlpha)
                    emu_DisableAlphaModulate();
                mesh += 0x58;
                continue;
            }
            _rwOpenGLSetRenderStateNoExtras(
                static_cast<RwRenderState>(1), raster);
            _rwOpenGLSetRenderState(
                static_cast<RwRenderState>(9),
                reinterpret_cast<void*>(static_cast<uintptr_t>(
                    At<uint8>(texture, 0x60))));
        } else {
            _rwOpenGLSetRenderState(static_cast<RwRenderState>(1),
                                    nullptr);
        }
        reinterpret_cast<RxOpenGLMeshInstanceData*>(mesh)->DrawStored();
        mesh += 0x58;
        if (useAlpha)
            emu_DisableAlphaModulate();
    } while (count != 0);
}

// Fixed-point x8 conversion truncates toward zero (fcvtzs
// with 3 fraction bits, TERAMATI).

// 0x38CB0C
void CCustomBuildingPipeline::SetFxEnvScale(RpMaterial* material, float x,
                                            float y) {
    CustomEnvMapPipeMaterialData* env = DuplicateEnv(material);
    if (env) {
        env->scaleX = static_cast<int8>(static_cast<int32>(x * 8.0f));
        env->scaleY = static_cast<int8>(static_cast<int32>(y * 8.0f));
    }
}

// 0x38CB54
float CCustomBuildingPipeline::GetFxEnvScaleX(RpMaterial* material) {
    CustomEnvMapPipeMaterialData* env = EnvMapData(material);
    if (env)
        return env->scaleX * 0.125f;
    return 0.0f;
}

// 0x38CB84
float CCustomBuildingPipeline::GetFxEnvScaleY(RpMaterial* material) {
    CustomEnvMapPipeMaterialData* env = EnvMapData(material);
    if (env)
        return env->scaleY * 0.125f;
    return 0.0f;
}

// 0x38CBB4
void CCustomBuildingPipeline::SetFxEnvTransScl(RpMaterial* material,
                                               float x, float y) {
    CustomEnvMapPipeMaterialData* env = DuplicateEnv(material);
    if (env) {
        env->transSclX = static_cast<int8>(static_cast<int32>(x * 8.0f));
        env->transSclY = static_cast<int8>(static_cast<int32>(y * 8.0f));
    }
}

// 0x38CBFC
float CCustomBuildingPipeline::GetFxEnvTransSclX(RpMaterial* material) {
    CustomEnvMapPipeMaterialData* env = EnvMapData(material);
    if (env)
        return env->transSclX * 0.125f;
    return 0.0f;
}

// 0x38CC2C
float CCustomBuildingPipeline::GetFxEnvTransSclY(RpMaterial* material) {
    CustomEnvMapPipeMaterialData* env = EnvMapData(material);
    if (env)
        return env->transSclY * 0.125f;
    return 0.0f;
}

// 0x38CC5C
void CCustomBuildingPipeline::SetFxEnvShininess(RpMaterial* material,
                                                float shininess) {
    CustomEnvMapPipeMaterialData* env = DuplicateEnv(material);
    if (env)
        env->shininess =
            static_cast<uint8>(static_cast<int32>(shininess * 255.0f));
}
