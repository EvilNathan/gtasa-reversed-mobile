#include "CustomBuildingDNPipeline.h"

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>

// Bodies from the arm64 disassembly at 0x38B7A8..0x38C69C of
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


// RpGeometry extra-vert-colour plugin data, size 0x18
// (TERAMATI register size).
struct ExtraVertColourData {
    uint8* dayColours;   // 0x00
    uint8* nightColours; // 0x08
    float field10;       // 0x10, set 1.0f on stream read
    uint32 pad14;        // 0x14
};
VALIDATE_SIZE(ExtraVertColourData, 0x18);
VALIDATE_OFFSET(ExtraVertColourData, nightColours, 0x8);
VALIDATE_OFFSET(ExtraVertColourData, field10, 0x10);

bool doPop; // file static @ 0x8EABEC: texture matrix pushed

} // namespace

// CCustomCarEnvMapPipeline's material plugin data; only the
// fields this TU touches (offsets TERAMATI). Full size
// BELUM TERBUKTI from this TU.
struct CustomEnvMapPipeMaterialData {
    int8 scaleX;     // 0x00, fixed point x8
    int8 scaleY;     // 0x01
    int8 transSclX;  // 0x02
    int8 transSclY;  // 0x03
    uint8 shininess; // 0x04, 0..255
    uint8 pad5[3];   // 0x05
    RwTexture* texture; // 0x08
};
VALIDATE_OFFSET(CustomEnvMapPipeMaterialData, texture, 0x8);

struct RxNodeDefinition;
struct RxPipelineNode;
struct RwFrame;
struct RwMatrixTag;
struct RwRGBA;

enum RwRenderState : int32;

// Minimal definition only so DrawStored can be called; the
// real layout (mesh stride 0x58 TERAMATI in RenderCB) belongs
// to the RenderWare headers — dedupe when they land.
struct RxOpenGLMeshInstanceData {
    void DrawStored(); // _ZN24RxOpenGLMeshInstanceData10DrawStoredEv
};

class CMemoryMgr {
public:
    static void* Malloc(std::size_t size); // 0x6F7A68
    static void Free(void* ptr);           // 0x6F7A64
};

extern int32 ext_ms_envMapPluginOffset
    asm("_ZN24CCustomCarEnvMapPipeline21ms_envMapPluginOffsetE");
extern int32 MatFXMaterialDataOffset asm("MatFXMaterialDataOffset");
extern int32 RasterExtOffset asm("RasterExtOffset");
extern uint8 RwHackNoCompressedTexCoords
    asm("RwHackNoCompressedTexCoords");
extern int32 _rwOpenGLLightingEnabled asm("_rwOpenGLLightingEnabled");
extern int32 _rwOpenGLColorMaterialEnabled
    asm("_rwOpenGLColorMaterialEnabled");
extern float _rwOpenGLOpaqueBlack[4] asm("_rwOpenGLOpaqueBlack");
extern void* RwEngineInstance asm("RwEngineInstance"); // 0x89A358
extern void* ext_reflBuffer asm("_ZN8CMirrors10reflBufferE");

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
void RxOpenGLAllInOneSetInstanceCallBack(
    RxPipelineNode* node,
    RwBool (*callback)(void*, RxOpenGLMeshInstanceData*, int32, int32))
    asm("_Z35RxOpenGLAllInOneSetInstanceCallBackP14RxPipelineNodePFiPvP24RxOpenGLMeshInstanceDataiiE");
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
void emu_ArraysDelete(uint64 id) asm("_Z16emu_ArraysDeletey");
void _rxOpenGLAllInOneAtomicInstanceVertexArray(
    RxOpenGLMeshInstanceData* instance, const RpAtomic* atomic,
    const RpGeometry* geometry, int32 flags, int32 numTexCoordSets,
    int32 a, uint8* buffer, RwRGBA* nightColours, RwRGBA* dayColours)
    asm("_Z42_rxOpenGLAllInOneAtomicInstanceVertexArrayP24RxOpenGLMeshInstanceDataPK8RpAtomicPK10RpGeometry14RpGeometryFlagiiPhP6RwRGBASA_");
void emu_ArraysReset() asm("_Z15emu_ArraysResetv");
void emu_ArraysIndices(void* indices, uint32 type, uint32 count)
    asm("_Z17emu_ArraysIndicesPvjj");
void emu_ArraysVertex(void* buffer, uint32 a, uint32 b, uint32 stride)
    asm("_Z16emu_ArraysVertexPvjjj");
void emu_ArraysVertexAttrib(uint32 index, int32 size, uint32 type,
                            uint8 normalized, int32 offset)
    asm("_Z22emu_ArraysVertexAttribjijhi");
void* emu_ArraysStore(uint8 a, uint8 b) asm("_Z15emu_ArraysStorehh");
void emu_SetSecondVertexColor(uint8 enable, float balance)
    asm("_Z24emu_SetSecondVertexColorhf");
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
void emu_SetEnvMap(void* rasterExt, float shininess, int32 refl)
    asm("_Z13emu_SetEnvMapPvfi");
void emu_ResetEnvMap() asm("_Z15emu_ResetEnvMapv");
void emu_glPopMatrix() asm("_Z15emu_glPopMatrixv");
void emu_glPushMatrix() asm("_Z16emu_glPushMatrixv");
void emu_glMatrixMode(uint32 mode) asm("_Z16emu_glMatrixModej");
void emu_glLoadIdentity() asm("_Z18emu_glLoadIdentityv");
int32 RpGeometryRegisterPlugin(
    int32 size, uint32 id, void* (*constructor)(void*, int32, int32),
    void* (*destructor)(void*, int32, int32),
    void* (*copy)(void*, const void*, int32, int32))
    asm("_Z24RpGeometryRegisterPluginijPFPvS_iiES1_PFS_S_PKviiE");
int32 RpGeometryRegisterPluginStream(
    uint32 id,
    RwStream* (*read)(RwStream*, int32, void*, int32, int32),
    RwStream* (*write)(RwStream*, int32, const void*, int32, int32),
    int32 (*getSize)(const void*, int32, int32))
    asm("_Z30RpGeometryRegisterPluginStreamjPFP8RwStreamS0_iPviiEPFS0_S0_iPKviiEPFiS5_iiE");
RwStream* RwStreamRead(RwStream* stream, void* buffer, uint32 length)
    asm("_Z12RwStreamReadP8RwStreamPvj");
RwStream* RwStreamWrite(RwStream* stream, const void* buffer, uint32 length)
    asm("_Z13RwStreamWriteP8RwStreamPKvj");
RwMatrixTag* RwMatrixCreate() asm("_Z14RwMatrixCreatev");
void RwMatrixDestroy(RwMatrixTag* matrix)
    asm("_Z15RwMatrixDestroyP11RwMatrixTag");
RwMatrixTag* RwFrameGetLTM(RwFrame* frame)
    asm("_Z13RwFrameGetLTMP7RwFrame");
RwMatrixTag* RwMatrixMultiply(RwMatrixTag* out, const RwMatrixTag* a,
                              const RwMatrixTag* b)
    asm("_Z16RwMatrixMultiplyP11RwMatrixTagPKS_S2_");
void _rwOpenGLApplyRwMatrix(RwMatrixTag* matrix)
    asm("_Z22_rwOpenGLApplyRwMatrixP11RwMatrixTag");

RxPipeline* CCustomBuildingDNPipeline::ObjPipeline;
float CCustomBuildingDNPipeline::m_fDNBalanceParam = 1.0f;
uint32 CCustomBuildingDNPipeline::m_AtmDNWorkingIndex;
RwBool CCustomBuildingDNPipeline::m_bCameraChange;
RwBool CCustomBuildingDNPipeline::m_bDeviceSupportsVS11;
int32 CCustomBuildingDNPipeline::ms_extraVertColourPluginOffset = -1;

CCustomBuildingDNPipeline::CCustomBuildingDNPipeline() {}
CCustomBuildingDNPipeline::~CCustomBuildingDNPipeline() {}

// 0x38B7B0
RwBool CCustomBuildingDNPipeline::CreatePipe() {
    ObjPipeline = CreateCustomObjPipe();
    return ObjPipeline != nullptr;
}

// 0x38B7DC
RxPipeline* CCustomBuildingDNPipeline::CreateCustomObjPipe() {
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
        RxOpenGLAllInOneSetInstanceCallBack(node, CustomPipeInstanceCB);
        RxOpenGLAllInOneSetRenderCallBack(node, CustomPipeRenderCB);
        // Two plugin ids at +0x40/+0x44 (TERAMATI constant).
        At<uint32>(pipe, 0x40) = 0x53F20098;
        At<uint32>(pipe, 0x44) = 0x53F20098;
    }
    return pipe;
}

// 0x38B8A0
void CCustomBuildingDNPipeline::DestroyPipe() {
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

} // namespace

// 0x38B8D0. The void* argument is never read (TERAMATI).
RpMaterial* CCustomBuildingDNPipeline::CustomPipeMaterialSetup(
    RpMaterial* material, void*) {
    At<int32>(material, 0x1C) = 0;
    if (RpMatFXMaterialGetEffects(material) == 2) {
        CustomEnvMapPipeMaterialData* env =
            DuplicateCustomEnvMapPipeMaterialData(
                EnvMapDataSlot(material));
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

// 0x38B990. Quirk: a null texture copies the MatFX texture
// instead of clearing; the material null check only exists on
// that path (TERAMATI).
void CCustomBuildingDNPipeline::SetFxEnvTexture(RpMaterial* material,
                                                RwTexture* texture) {
    CustomEnvMapPipeMaterialData* env =
        DuplicateCustomEnvMapPipeMaterialData(EnvMapDataSlot(material));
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

// 0x38BA04
float CCustomBuildingDNPipeline::GetFxEnvShininess(RpMaterial* material) {
    CustomEnvMapPipeMaterialData* env = EnvMapData(material);
    if (env)
        return env->shininess * (1.0f / 255.0f);
    return 0.0f;
}

// 0x38BA38
RwTexture* CCustomBuildingDNPipeline::GetFxEnvTexture(
    RpMaterial* material) {
    CustomEnvMapPipeMaterialData* env = EnvMapData(material);
    if (env)
        return env->texture;
    return nullptr;
}

// 0x38BA5C
RpAtomic* CCustomBuildingDNPipeline::CustomPipeAtomicSetup(
    RpAtomic* atomic) {
    RpGeometryForAllMaterials(At<RpGeometry*>(atomic, 0x30),
                              CustomPipeMaterialSetup, nullptr);
    At<RxPipeline*>(atomic, 0xA0) = ObjPipeline;
    SetPipelineID(atomic, 0x53F20098);
    return atomic;
}

// 0x38BAB0
RwBool CCustomBuildingDNPipeline::UsesThisPipeline(RpAtomic* atomic) {
    return At<RxPipeline*>(atomic, 0xA0) == ObjPipeline;
}

// 0x38BACC. The third argument is never read; the fourth
// selects re-instance (TERAMATI).
RwBool CCustomBuildingDNPipeline::CustomPipeInstanceCB(
    void* object, RxOpenGLMeshInstanceData* instance, const RwBool,
    const RwBool reinstance) {
    RpGeometry* geometry = At<RpGeometry*>(object, 0x30);
    int32 flags = At<int32>(geometry, 0x10);
    int32 numTexCoordSets = At<int32>(geometry, 0x24);
    At<int32>(instance, 0x4) = flags;
    if (reinstance && (At<uint16>(geometry, 0x14) & 0xFFF) == 0)
        return 1;
    if (At<uint8>(geometry, 0x13) & 1) {
        At<void*>(instance, 0x28) = At<void*>(geometry, 0x88);
        return 1;
    }
    ExtraVertColourData* extra = reinterpret_cast<ExtraVertColourData*>(
        static_cast<char*>(static_cast<void*>(geometry)) +
        ms_extraVertColourPluginOffset);
    int32 bufferSize;
    if (reinstance) {
        if (At<void*>(instance, 0x18))
            emu_ArraysDelete(
                reinterpret_cast<uint64>(At<void*>(instance, 0x18)));
        bufferSize = At<int32>(instance, 0x10);
    } else {
        int32 stride = (flags & 0x10) ? 0x18 : 0xC;
        if (!(flags & 0x8))
            stride += 8;
        int32 shift = 2 + (RwHackNoCompressedTexCoords != 0);
        stride += numTexCoordSets << shift;
        At<int32>(instance, 0x8) = stride;
        bufferSize = stride * At<int32>(instance, 0xC);
        At<int32>(instance, 0x10) = bufferSize;
    }
    uint8* buffer = static_cast<uint8*>(std::malloc(bufferSize));
    _rxOpenGLAllInOneAtomicInstanceVertexArray(
        instance, static_cast<RpAtomic*>(object), geometry, flags,
        numTexCoordSets, reinstance, buffer,
        reinterpret_cast<RwRGBA*>(extra->nightColours),
        reinterpret_cast<RwRGBA*>(extra->dayColours));
    emu_ArraysReset();
    if (At<void*>(instance, 0x40))
        emu_ArraysIndices(At<void*>(instance, 0x40), 0x1403,
                          At<uint32>(instance, 0x3C));
    emu_ArraysVertex(buffer, At<uint32>(instance, 0xC),
                     At<uint32>(instance, 0x10),
                     At<uint32>(instance, 0x8));
    emu_ArraysVertexAttrib(0, 3, 0x1406, 0, 0);
    int32 offset = 0xC;
    if (flags & 0x10) {
        emu_ArraysVertexAttrib(2, 3, 0x1406, 0, 0xC);
        offset = 0x18;
    }
    if (flags & 0x8) {
        emu_ArraysVertexAttrib(3, 4, 0x1401, 1, offset);
        emu_ArraysVertexAttrib(6, 4, 0x1401, 1, offset + 4);
        offset += 8;
    }
    if (numTexCoordSets >= 1)
        emu_ArraysVertexAttrib(
            1, 2, RwHackNoCompressedTexCoords ? 0x1406 : 0x1403, 0,
            offset);
    At<void*>(instance, 0x18) = emu_ArraysStore(reinstance != 0, 1);
    return 1;
}

// 0x38BCF8. object/type are never read (TERAMATI). Meshes are
// 0x58 bytes starting at resEntry+0x34, count is the uint16 at
// +0x32. Quirks kept: the raster-flag skip path leaves the env
// map / texture matrix set, and alpha==0 meshes are skipped
// before any state change.
void CCustomBuildingDNPipeline::CustomPipeRenderCB(RwResEntry* resEntry,
                                                   void*, uint8,
                                                   uint32 flags) {
    emu_SetSecondVertexColor(1, m_fDNBalanceParam);
    uint16 count = At<uint16>(resEntry, 0x32);
    if (count) {
        char* mesh = static_cast<char*>(static_cast<void*>(resEntry)) +
                     0x34;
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
                reinterpret_cast<void*>(
                    static_cast<uintptr_t>(useAlpha)));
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
            int32 materialFlags = At<int32>(material, 0x1C);
            if (materialFlags & 1) {
                CustomEnvMapPipeMaterialData* env = EnvMapData(material);
                RwTexture* texture = env->texture;
                void* raster = At<void*>(texture, 0x0);
                At<uint8>(texture, 0x61) = 0x11;
                emu_SetEnvMap(At<void*>(raster, RasterExtOffset),
                              env->shininess * (1.0f / 255.0f) * 1.5f,
                              0);
                SetNormalMatrix(env->scaleX * 0.125f,
                                env->scaleY * 0.125f, RwV2d{0.0f, 0.0f});
                doPop = false;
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
            reinterpret_cast<RxOpenGLMeshInstanceData*>(mesh)
                ->DrawStored();
            mesh += 0x58;
            if (useAlpha)
                emu_DisableAlphaModulate();
            if (materialFlags & 1) {
                emu_ResetEnvMap();
                if (!doPop) {
                    emu_glPopMatrix();
                    emu_glMatrixMode(0x1700);
                }
            }
        } while (count != 0);
    }
    emu_SetSecondVertexColor(0, 0.0f);
}

// 0x38BF50
void SetEnvMapTexture(RwTexture* texture, float shininess, float scaleX,
                      float scaleY, RwV2d trans) {
    At<uint8>(texture, 0x61) = 0x11;
    void* raster = At<void*>(texture, 0x0);
    emu_SetEnvMap(At<void*>(raster, RasterExtOffset), shininess * 1.5f,
                  0);
    SetNormalMatrix(scaleX, scaleY, trans);
    doPop = false;
}

// 0x38BFC8
void ResetEnvMap() {
    emu_ResetEnvMap();
    if (!doPop) {
        emu_glPopMatrix();
        emu_glMatrixMode(0x1700);
    }
}

// 0x38BFF8
RwBool CCustomBuildingDNPipeline::ExtraVertColourPluginAttach() {
    ms_extraVertColourPluginOffset = -1;
    ms_extraVertColourPluginOffset = RpGeometryRegisterPlugin(
        0x18, 0x253F2F9, pluginExtraVertColourConstructorCB,
        pluginExtraVertColourDestructorCB, nullptr);
    if (ms_extraVertColourPluginOffset == -1)
        return 0;
    if (RpGeometryRegisterPluginStream(
            0x253F2F9, pluginExtraVertColourStreamReadCB,
            pluginExtraVertColourStreamWriteCB,
            pluginExtraVertColourStreamGetSizeCB) < 0) {
        ms_extraVertColourPluginOffset = -1;
        return 0;
    }
    return ms_extraVertColourPluginOffset != -1;
}

// 0x38C09C. Quirk: offsets < 1 (including a valid 0) skip the
// zeroing (TERAMATI).
void* CCustomBuildingDNPipeline::pluginExtraVertColourConstructorCB(
    void* geometry, int32, int32) {
    if (ms_extraVertColourPluginOffset >= 1) {
        ExtraVertColourData* data =
            reinterpret_cast<ExtraVertColourData*>(
                static_cast<char*>(geometry) +
                ms_extraVertColourPluginOffset);
        data->nightColours = nullptr;
        data->field10 = 0.0f;
        data->pad14 = 0;
        data->dayColours = nullptr;
    }
    return geometry;
}

// 0x38C0C0
void* CCustomBuildingDNPipeline::pluginExtraVertColourDestructorCB(
    void* geometry, int32, int32) {
    ExtraVertColourData* data = reinterpret_cast<ExtraVertColourData*>(
        static_cast<char*>(geometry) + ms_extraVertColourPluginOffset);
    if (data->dayColours) {
        CMemoryMgr::Free(data->dayColours);
        data = reinterpret_cast<ExtraVertColourData*>(
            static_cast<char*>(geometry) +
            ms_extraVertColourPluginOffset);
        data->dayColours = nullptr;
    }
    if (data->nightColours) {
        CMemoryMgr::Free(data->nightColours);
        data = reinterpret_cast<ExtraVertColourData*>(
            static_cast<char*>(geometry) +
            ms_extraVertColourPluginOffset);
        data->nightColours = nullptr;
    }
    return geometry;
}

// 0x38C11C
RwStream* CCustomBuildingDNPipeline::pluginExtraVertColourStreamReadCB(
    RwStream* stream, int32 length, void* geometry, int32, int32) {
    uint32 hasColours;
    RwStreamRead(stream, &hasColours, 4);
    if (hasColours) {
        int32 numVertices = At<int32>(geometry, 0x1C);
        At<int32>(geometry, 0x10) |= 0x200;
        ExtraVertColourData* data =
            reinterpret_cast<ExtraVertColourData*>(
                static_cast<char*>(geometry) +
                ms_extraVertColourPluginOffset);
        data->dayColours = static_cast<uint8*>(
            CMemoryMgr::Malloc(static_cast<std::size_t>(numVertices) * 4));
        data->nightColours = static_cast<uint8*>(
            CMemoryMgr::Malloc(static_cast<std::size_t>(numVertices) * 4));
        data->field10 = 1.0f;
        RwStreamRead(stream, data->dayColours, numVertices * 4);
        uint8* prelit = At<uint8*>(geometry, 0x40);
        if (prelit && numVertices >= 1)
            std::memcpy(data->nightColours, prelit, numVertices * 4);
    } else if (length >= 5) {
        // Skip the rest in 4-byte reads (TERAMATI loop; a length
        // not divisible by 4 never terminates in the
        // original either).
        uint32 skip;
        for (int32 i = 4 - length;; i += 4) {
            RwStreamRead(stream, &skip, 4);
            if (i + 4 == 0)
                break;
        }
    }
    return stream;
}

// 0x38C2C4. Quirk: the 8-byte header written is the first 8
// bytes of the colour array itself (or a null-pointer read of
// length 8 when there are no colours), not a flag (TERAMATI).
RwStream* CCustomBuildingDNPipeline::pluginExtraVertColourStreamWriteCB(
    RwStream* stream, int32, const void* geometry, int32, int32) {
    uint8* colours = At<uint8*>(
        const_cast<void*>(geometry), ms_extraVertColourPluginOffset);
    RwStreamWrite(stream, colours, 8);
    if (colours)
        RwStreamWrite(stream, colours, At<int32>(geometry, 0x1C) * 4);
    return stream;
}

// 0x38C324
int32 CCustomBuildingDNPipeline::pluginExtraVertColourStreamGetSizeCB(
    const void* geometry, int32, int32) {
    if (geometry &&
        At<uint8*>(const_cast<void*>(geometry),
                   ms_extraVertColourPluginOffset))
        return At<int32>(geometry, 0x1C) * 4 + 4;
    return 0;
}

// 0x38C354
void SwapColors(RpAtomic* atomic) {
    RpGeometry* geometry = At<RpGeometry*>(atomic, 0x30);
    uint32* extra = At<uint32*>(
        geometry, CCustomBuildingDNPipeline::
                      ms_extraVertColourPluginOffset);
    uint32* prelit = At<uint32*>(geometry, 0x40);
    if (extra && prelit) {
        for (uint32 i = 0;
             i < static_cast<uint32>(At<int32>(geometry, 0x1C)); i++) {
            uint32 tmp = extra[i];
            extra[i] = prelit[i];
            prelit[i] = tmp;
        }
    }
}

// 0x38C3AC
uint8* CCustomBuildingDNPipeline::GetExtraVertColourPtr(
    RpGeometry* geometry) {
    return At<uint8*>(geometry, ms_extraVertColourPluginOffset);
}

// 0x38C3C0
uint8* GetExtraColorPtr(RpGeometry* geometry) {
    return At<uint8*>(
        geometry,
        CCustomBuildingDNPipeline::ms_extraVertColourPluginOffset);
}

namespace {

// Setters go through Duplicate...; a null result is a no-op.
// Fixed-point x8 conversion truncates toward zero (fcvtzs
// with 3 fraction bits, TERAMATI).
CustomEnvMapPipeMaterialData* DuplicateEnv(RpMaterial* material) {
    return DuplicateCustomEnvMapPipeMaterialData(EnvMapDataSlot(material));
}

} // namespace

// 0x38C3D4
void CCustomBuildingDNPipeline::SetFxEnvScale(RpMaterial* material,
                                              float x, float y) {
    CustomEnvMapPipeMaterialData* env = DuplicateEnv(material);
    if (env) {
        env->scaleX = static_cast<int8>(static_cast<int32>(x * 8.0f));
        env->scaleY = static_cast<int8>(static_cast<int32>(y * 8.0f));
    }
}

// 0x38C41C
float CCustomBuildingDNPipeline::GetFxEnvScaleX(RpMaterial* material) {
    CustomEnvMapPipeMaterialData* env = EnvMapData(material);
    if (env)
        return env->scaleX * 0.125f;
    return 0.0f;
}

// 0x38C44C
float CCustomBuildingDNPipeline::GetFxEnvScaleY(RpMaterial* material) {
    CustomEnvMapPipeMaterialData* env = EnvMapData(material);
    if (env)
        return env->scaleY * 0.125f;
    return 0.0f;
}

// 0x38C47C
void CCustomBuildingDNPipeline::SetFxEnvTransScl(RpMaterial* material,
                                                 float x, float y) {
    CustomEnvMapPipeMaterialData* env = DuplicateEnv(material);
    if (env) {
        env->transSclX = static_cast<int8>(static_cast<int32>(x * 8.0f));
        env->transSclY = static_cast<int8>(static_cast<int32>(y * 8.0f));
    }
}

// 0x38C4C4
float CCustomBuildingDNPipeline::GetFxEnvTransSclX(RpMaterial* material) {
    CustomEnvMapPipeMaterialData* env = EnvMapData(material);
    if (env)
        return env->transSclX * 0.125f;
    return 0.0f;
}

// 0x38C4F4
float CCustomBuildingDNPipeline::GetFxEnvTransSclY(RpMaterial* material) {
    CustomEnvMapPipeMaterialData* env = EnvMapData(material);
    if (env)
        return env->transSclY * 0.125f;
    return 0.0f;
}

// 0x38C524
void CCustomBuildingDNPipeline::SetFxEnvShininess(RpMaterial* material,
                                                  float shininess) {
    CustomEnvMapPipeMaterialData* env = DuplicateEnv(material);
    if (env)
        env->shininess =
            static_cast<uint8>(static_cast<int32>(shininess * 255.0f));
}

// 0x38C56C. The stack matrix has scaleX/scaleY on the diagonal
// AND in the translation row (TERAMATI); the RwV2d translation
// goes into the copied camera LTM instead.
void SetNormalMatrix(float scaleX, float scaleY, RwV2d trans) {
    float matrix[16] = {};
    matrix[0] = scaleX;
    matrix[5] = scaleY;
    matrix[10] = 1.0f;
    matrix[12] = scaleX;
    matrix[13] = scaleY;
    emu_glMatrixMode(0x1702);
    emu_glPushMatrix();
    emu_glLoadIdentity();
    RwMatrixTag* ltmCopy = RwMatrixCreate();
    RwMatrixTag* result = RwMatrixCreate();
    // Camera frame: (*(void**)RwEngineInstance)[1] (TERAMATI).
    RwFrame* frame = reinterpret_cast<RwFrame*>(
        reinterpret_cast<void**>(*reinterpret_cast<void**>(
            RwEngineInstance))[1]);
    std::memcpy(ltmCopy, RwFrameGetLTM(frame), 0x40);
    At<float>(ltmCopy, 0xC) = 0.0f;
    At<float>(ltmCopy, 0x30) = trans.x;
    At<float>(ltmCopy, 0x34) = trans.y;
    At<float>(ltmCopy, 0x38) = 0.0f;
    RwMatrixMultiply(result, ltmCopy,
                     reinterpret_cast<const RwMatrixTag*>(matrix));
    _rwOpenGLApplyRwMatrix(result);
    RwMatrixDestroy(ltmCopy);
    RwMatrixDestroy(result);
}

// 0x38C650. doPop is set even when there is no reflection
// buffer (TERAMATI).
void SetReflMap(float shininess) {
    if (ext_reflBuffer) {
        void* rasterExt = At<void*>(
            static_cast<char*>(ext_reflBuffer) + RasterExtOffset, 0x20);
        emu_SetEnvMap(At<void*>(rasterExt, 0x0), shininess, 1);
    }
    doPop = true;
}
