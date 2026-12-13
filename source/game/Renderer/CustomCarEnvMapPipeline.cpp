#include "CustomCarEnvMapPipeline.h"

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>

// Bodies from the arm64 disassembly at 0x38CCA4..0x38EA2C of
// the locked target. External dependencies are declared
// minimally with their original mangled names (addresses
// TERAMATI via PLT/GOT); placeholder types below collide with
// the real RenderWare/game headers when those land — dedupe
// then. RenderWare struct fields are reached by byte offset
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

// Inlined CPool<T, T> allocation (TERAMATI in every caller):
// scan from m_nFreeIndex + 1, wrap once, give up after a full
// second pass. The caller stores the result (possibly null)
// into its slot. Generation counter (flag low 7 bits) is
// incremented on allocation; bit 7 set = free.
template <typename T>
T* PoolAlloc(CustomCarEnvMapPool<T>* pool) {
    bool wrapped = false;
    for (;;) {
        int32 index = pool->m_nFreeIndex + 1;
        if (index == pool->m_nSize) {
            pool->m_nFreeIndex = 0;
            if (wrapped)
                return nullptr;
            index = 0;
            wrapped = true;
        } else {
            pool->m_nFreeIndex = index;
        }
        int8 flag = static_cast<int8>(pool->m_aFlags[index]);
        if (flag >= 0)
            continue;
        pool->m_aFlags[index] = static_cast<uint8>(flag & 0x7F);
        uint8 generation = pool->m_aFlags[pool->m_nFreeIndex];
        pool->m_aFlags[pool->m_nFreeIndex] = static_cast<uint8>(
            (generation & 0x80) | ((generation + 1) & 0x7F));
        return &pool->m_pObjects[pool->m_nFreeIndex];
    }
}

// Inlined CPool free (TERAMATI): mark free, rewind the scan
// start when freeing an earlier slot.
template <typename T>
void PoolFree(CustomCarEnvMapPool<T>* pool, T* object) {
    int32 index = static_cast<int32>(
        (reinterpret_cast<char*>(object) -
         reinterpret_cast<char*>(pool->m_pObjects)) /
        static_cast<std::ptrdiff_t>(sizeof(T)));
    pool->m_aFlags[index] |= 0x80;
    if (pool->m_nFreeIndex > index)
        pool->m_nFreeIndex = index;
}

// Inlined CPool constructor (TERAMATI in CreatePipe). Quirk:
// flag[1] keeps its uninitialised low 7 bits; flag[0] and
// flag[2..] end up exactly 0x80. m_bDealWithNoMemory is left
// uninitialised.
template <typename T>
CustomCarEnvMapPool<T>* PoolCreate(int32 size) {
    auto* pool = static_cast<CustomCarEnvMapPool<T>*>(
        ::operator new(sizeof(CustomCarEnvMapPool<T>)));
    pool->m_pObjects =
        static_cast<T*>(::operator new[](sizeof(T) * size));
    pool->m_aFlags =
        static_cast<uint8*>(::operator new[](size));
    pool->m_aFlags[1] |= 0x80;
    pool->m_nSize = size;
    pool->m_nFreeIndex = -1;
    pool->m_aFlags[0] = 0x80;
    pool->m_bOwnsArrays = true;
    for (int32 i = 2; i < size; i++) {
        pool->m_aFlags[i] |= 0x80;
        pool->m_aFlags[i] &= 0x80;
    }
    return pool;
}

// Inlined CPool destructor (TERAMATI in DestroyPipe). Quirks:
// size < 1 skips freeing the arrays entirely, and a pool that
// does not own its arrays still has both pointers nulled.
template <typename T>
void PoolDestroy(CustomCarEnvMapPool<T>* pool) {
    if (!pool)
        return;
    if (pool->m_nSize >= 1) {
        if (pool->m_bOwnsArrays) {
            if (pool->m_pObjects)
                ::operator delete[](pool->m_pObjects);
            if (pool->m_aFlags)
                ::operator delete[](pool->m_aFlags);
        }
        pool->m_pObjects = nullptr;
        pool->m_aFlags = nullptr;
    }
    ::operator delete(pool);
}

} // namespace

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

// Minimal declarations; real classes live in
// Renderer/VisibilityPlugins.h and
// Renderer/TextureDatabaseRuntime.h — dedupe on integration.
class CVisibilityPlugins {
public:
    static int32 GetAtomicId(RpAtomic* atomic); // 0x6F9D68
};
class TextureDatabaseRuntime {
public:
    static TextureDatabaseRuntime* GetDatabase(const char* name);
    // Return value (if any) is ignored by the caller in this
    // TU (BELUM TERBUKTI).
    static void Register(TextureDatabaseRuntime* database);
};

extern int32 MatFXMaterialDataOffset asm("MatFXMaterialDataOffset");
extern uint8 RwHackNoCompressedTexCoords
    asm("RwHackNoCompressedTexCoords");
extern int32 _rwOpenGLLightingEnabled asm("_rwOpenGLLightingEnabled");
extern int32 _rwOpenGLColorMaterialEnabled
    asm("_rwOpenGLColorMaterialEnabled");
extern float _rwOpenGLOpaqueBlack[4] asm("_rwOpenGLOpaqueBlack");
extern void* pDirect asm("pDirect"); // byte +0x2 bit 0 read
extern char ext_gRealTimeShadowMan[] asm("g_realTimeShadowMan");
extern char ext_mobileSettings[] asm("_ZN14MobileSettings8settingsE");
extern int32 ext_typeOfMirror asm("_ZN8CMirrors12TypeOfMirrorE");
extern float carLodLerp asm("carLodLerp");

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
int32 RpMaterialRegisterPlugin(
    int32 size, uint32 id, void* (*constructor)(void*, int32, int32),
    void* (*destructor)(void*, int32, int32),
    void* (*copy)(void*, const void*, int32, int32))
    asm("_Z24RpMaterialRegisterPluginijPFPvS_iiES1_PFS_S_PKviiE");
int32 RpMaterialRegisterPluginStream(
    uint32 id,
    RwStream* (*read)(RwStream*, int32, void*, int32, int32),
    RwStream* (*write)(RwStream*, int32, const void*, int32, int32),
    int32 (*getSize)(const void*, int32, int32))
    asm("_Z30RpMaterialRegisterPluginStreamjPFP8RwStreamS0_iPviiEPFS0_S0_iPKviiEPFiS5_iiE");
int32 RpAtomicRegisterPlugin(
    int32 size, uint32 id, void* (*constructor)(void*, int32, int32),
    void* (*destructor)(void*, int32, int32),
    void* (*copy)(void*, const void*, int32, int32))
    asm("_Z22RpAtomicRegisterPluginijPFPvS_iiES1_PFS_S_PKviiE");
RwStream* RwStreamRead(RwStream* stream, void* buffer, uint32 length)
    asm("_Z12RwStreamReadP8RwStreamPvj");
RwStream* RwStreamWrite(RwStream* stream, const void* buffer, uint32 length)
    asm("_Z13RwStreamWriteP8RwStreamPKvj");
RwTexture* RwTextureRead(const char* name, const char* maskName)
    asm("_Z13RwTextureReadPKcS0_");
RwTexture* RwTextureDestroy(RwTexture* texture)
    asm("_Z16RwTextureDestroyP9RwTexture");
RwMatrixTag* RwFrameGetLTM(RwFrame* frame)
    asm("_Z13RwFrameGetLTMP7RwFrame");
// Free functions of the CustomBuildingDNPipeline TU.
void SetEnvMapTexture(RwTexture* texture, float shininess, float scaleX,
                      float scaleY, RwV2d trans)
    asm("_Z16SetEnvMapTextureP9RwTexturefff5RwV2d");
void ResetEnvMap() asm("_Z11ResetEnvMapv");
void SetReflMap(float shininess) asm("_Z10SetReflMapf");

RxPipeline* CCustomCarEnvMapPipeline::ObjPipeline;
int32 CCustomCarEnvMapPipeline::ms_envMapPluginOffset = -1;
CustomEnvMapPipeMaterialDataPool*
    CCustomCarEnvMapPipeline::m_gEnvMapPipeMatDataPool;
CustomEnvMapPipeMaterialData
    CCustomCarEnvMapPipeline::fakeEnvMapPipeMatData;
float CCustomCarEnvMapPipeline::m_EnvMapLightingMult = 1.0f;
int32 CCustomCarEnvMapPipeline::ms_envMapAtmPluginOffset = -1;
CustomEnvMapPipeAtomicDataPool*
    CCustomCarEnvMapPipeline::m_gEnvMapPipeAtmDataPool;
int32 CCustomCarEnvMapPipeline::ms_specularMapPluginOffset = -1;
CustomSpecMapPipeMaterialDataPool*
    CCustomCarEnvMapPipeline::m_gSpecMapPipeMatDataPool;

CCustomCarEnvMapPipeline::CCustomCarEnvMapPipeline() {}
CCustomCarEnvMapPipeline::~CCustomCarEnvMapPipeline() {}

namespace {

CustomEnvMapPipeMaterialData** EnvMapDataSlot(RpMaterial* material) {
    return reinterpret_cast<CustomEnvMapPipeMaterialData**>(
        static_cast<char*>(static_cast<void*>(material)) +
        CCustomCarEnvMapPipeline::ms_envMapPluginOffset);
}
CustomEnvMapPipeMaterialData* EnvMapData(RpMaterial* material) {
    return *EnvMapDataSlot(material);
}
CustomSpecMapPipeMaterialData** SpecDataSlot(RpMaterial* material) {
    return reinterpret_cast<CustomSpecMapPipeMaterialData**>(
        static_cast<char*>(static_cast<void*>(material)) +
        CCustomCarEnvMapPipeline::ms_specularMapPluginOffset);
}
CustomSpecMapPipeMaterialData* SpecData(RpMaterial* material) {
    return *SpecDataSlot(material);
}
// RwTexture filter/address word at +0x60 (TERAMATI).
void SetTextureFilterWord(RwTexture* texture) {
    At<uint16>(texture, 0x60) = 0x1102;
}

} // namespace

// 0x38D88C. Pools are created only when the pipeline exists;
// pool sizes 4096 / 1024 / 4096 (TERAMATI).
RwBool CCustomCarEnvMapPipeline::CreatePipe() {
    ObjPipeline = CreateCustomOpenGLObjPipe();
    if (!ObjPipeline)
        return 0;
    m_gEnvMapPipeMatDataPool =
        PoolCreate<CustomEnvMapPipeMaterialData>(4096);
    m_gEnvMapPipeAtmDataPool =
        PoolCreate<CustomEnvMapPipeAtomicData>(1024);
    m_gSpecMapPipeMatDataPool =
        PoolCreate<CustomSpecMapPipeMaterialData>(4096);
    return 1;
}

// 0x38DA78. Pool order env / atomic / specular, pipeline last.
void CCustomCarEnvMapPipeline::DestroyPipe() {
    PoolDestroy(m_gEnvMapPipeMatDataPool);
    m_gEnvMapPipeMatDataPool = nullptr;
    PoolDestroy(m_gEnvMapPipeAtmDataPool);
    m_gEnvMapPipeAtmDataPool = nullptr;
    PoolDestroy(m_gSpecMapPipeMatDataPool);
    m_gSpecMapPipeMatDataPool = nullptr;
    if (ObjPipeline) {
        _rxPipelineDestroy(ObjPipeline);
        ObjPipeline = nullptr;
    }
}

// 0x38D7D0. Quirk: RxLockedPipeUnlock is called on the
// AddFragment result even when it is null (TERAMATI).
RxPipeline* CCustomCarEnvMapPipeline::CreateCustomOpenGLObjPipe() {
    RxPipeline* pipe = RxPipelineCreate();
    if (pipe) {
        RxPipeline* locked = RxPipelineLock(pipe);
        if (locked) {
            RxNodeDefinition* nodeDef =
                RxNodeDefinitionGetOpenGLAtomicAllInOne();
            if (RxLockedPipeUnlock(RxLockedPipeAddFragment(
                    locked, nullptr, nodeDef, nullptr))) {
                RxPipelineNode* node = RxPipelineFindNodeByName(
                    pipe, At<const char*>(nodeDef, 0x0), nullptr,
                    nullptr);
                RxOpenGLAllInOneSetInstanceCallBack(
                    node, CustomPipeInstanceCB);
                RxOpenGLAllInOneSetRenderCallBack(node,
                                                  CustomPipeRenderCB);
                // Two plugin ids at +0x40/+0x44 (TERAMATI).
                At<uint32>(pipe, 0x40) = 0x53F2009A;
                At<uint32>(pipe, 0x44) = 0x53F2009A;
                return pipe;
            }
        }
        _rxPipelineDestroy(pipe);
        return nullptr;
    }
    return pipe;
}

// 0x38E01C. Plugin ids 0x253F2FC (env material), 0x253F2F4
// (env atomic), 0x253F2F6 (specular material); each slot is 8
// bytes. A failed stream registration resets only that
// plugin's offset to -1 (TERAMATI).
RwBool CCustomCarEnvMapPipeline::RegisterPlugin() {
    ms_envMapPluginOffset = RpMaterialRegisterPlugin(
        8, 0x253F2FC, pluginEnvMatConstructorCB,
        pluginEnvMatDestructorCB, pluginEnvMatCopyConstructorCB);
    if (ms_envMapPluginOffset < 0)
        return 0;
    if (RpMaterialRegisterPluginStream(
            0x253F2FC, pluginEnvMatStreamReadCB,
            pluginEnvMatStreamWriteCB,
            pluginEnvMatStreamGetSizeCB) < 0) {
        ms_envMapPluginOffset = -1;
        return 0;
    }
    SetCustomEnvMapPipeMaterialDataDefaults(&fakeEnvMapPipeMatData);
    ms_envMapAtmPluginOffset = RpAtomicRegisterPlugin(
        8, 0x253F2F4, pluginEnvAtmConstructorCB,
        pluginEnvAtmDestructorCB, pluginEnvAtmCopyConstructorCB);
    if (ms_envMapAtmPluginOffset < 0)
        return 0;
    ms_specularMapPluginOffset = RpMaterialRegisterPlugin(
        8, 0x253F2F6, pluginSpecMatConstructorCB,
        pluginSpecMatDestructorCB, pluginSpecMatCopyConstructorCB);
    if (ms_specularMapPluginOffset < 0)
        return 0;
    if (RpMaterialRegisterPluginStream(
            0x253F2F6, pluginSpecMatStreamReadCB,
            pluginSpecMatStreamWriteCB,
            pluginSpecMatStreamGetSizeCB) < 0) {
        ms_specularMapPluginOffset = -1;
        return 0;
    }
    return 1;
}

// 0x38D1CC
void CCustomCarEnvMapPipeline::PreRenderUpdate() {}

// 0x38CCAC. The void* argument is never read (TERAMATI).
// Material flags at +0x1C low 3 bits: 1 = env map, 2 = env
// map texture byte +0x20 == 0x78 ('x', INFERENSI name), 4 =
// specular. A texture pointer of 0xCCCC... counts as present
// without the byte test (TERAMATI sentinel).
RpMaterial* CCustomCarEnvMapPipeline::CustomPipeMaterialSetup(
    RpMaterial* material, void*) {
    At<int32>(material, 0x1C) = 0;
    if (RpMatFXMaterialGetEffects(material) == 2)
        SetFxEnvTexture(material, nullptr);
    RwBool flags = 0;
    CustomEnvMapPipeMaterialData* env = EnvMapData(material);
    if (env) {
        float shininess = env->cfShininess * (1.0f / 255.0f);
        if (shininess != 0.0f) {
            RwTexture* texture = env->pEnvTexture;
            if (reinterpret_cast<uintptr_t>(texture) ==
                static_cast<uintptr_t>(0xCCCCCCCCCCCCCCCCull))
                flags = 1;
            else if (texture)
                flags = At<uint8>(texture, 0x20) == 0x78 ? 2 : 1;
        }
    }
    CustomSpecMapPipeMaterialData* spec = SpecData(material);
    if (spec && spec->fSpecularity != 0.0f && spec->pSpecularTexture)
        flags |= 4;
    At<int32>(material, 0x1C) =
        (At<int32>(material, 0x1C) & ~7) | flags;
    return material;
}

// 0x38CF7C. Quirk: the atomic null check happens after the
// geometry/pipeline dereferences (TERAMATI).
RpAtomic* CCustomCarEnvMapPipeline::CustomPipeAtomicSetup(
    RpAtomic* atomic) {
    RpGeometryForAllMaterials(At<RpGeometry*>(atomic, 0x30),
                              CustomPipeMaterialSetup, nullptr);
    At<RxPipeline*>(atomic, 0xA0) = ObjPipeline;
    if (atomic)
        SetPipelineID(atomic, 0x53F2009A);
    return atomic;
}

// 0x38CFD4. The third argument is never read; the fourth
// selects re-instance (TERAMATI). One vertex colour set
// (attrib 3), unlike the building DN pipeline.
RwBool CCustomCarEnvMapPipeline::CustomPipeInstanceCB(
    void* object, RxOpenGLMeshInstanceData* instance, int32,
    int32 reinstance) {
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
    int32 bufferSize;
    if (reinstance) {
        if (At<void*>(instance, 0x18))
            emu_ArraysDelete(
                reinterpret_cast<uint64>(At<void*>(instance, 0x18)));
        bufferSize = At<int32>(instance, 0x10);
    } else {
        int32 stride = (flags & 0x10) ? 0x18 : 0xC;
        if (!(flags & 0x8))
            stride += 4;
        int32 shift = 2 + (RwHackNoCompressedTexCoords != 0);
        stride += numTexCoordSets << shift;
        At<int32>(instance, 0x8) = stride;
        bufferSize = stride * At<int32>(instance, 0xC);
        At<int32>(instance, 0x10) = bufferSize;
    }
    uint8* buffer = static_cast<uint8*>(std::malloc(bufferSize));
    _rxOpenGLAllInOneAtomicInstanceVertexArray(
        instance, static_cast<RpAtomic*>(object), geometry, flags,
        numTexCoordSets, reinstance, buffer, nullptr, nullptr);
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
        offset += 4;
    }
    if (numTexCoordSets >= 1)
        emu_ArraysVertexAttrib(
            1, 2, RwHackNoCompressedTexCoords ? 0x1406 : 0x1403, 0,
            offset);
    At<void*>(instance, 0x18) = emu_ArraysStore(reinstance != 0, 1);
    return 1;
}

// 0x38D1D0. type is never read (TERAMATI). Meshes are 0x58
// bytes starting at resEntry+0x34, count is the uint16 at
// +0x32. Quirks kept: an alpha==0 mesh is skipped without
// restoring the darkened material colour, and the raster-flag
// skip path leaves the env map set (no ResetEnvMap).
void CCustomCarEnvMapPipeline::CustomPipeRenderCB(RwResEntry* resEntry,
                                                  void* object, uint8,
                                                  uint32 flags) {
    RpGeometry* geometry = At<RpGeometry*>(object, 0x30);
    if (At<uint8>(geometry, 0x11) & 4)
        return;
    int32 atomicId = CVisibilityPlugins::GetAtomicId(
        static_cast<RpAtomic*>(object));
    bool hiDetail = (atomicId & 0x6000) != 0;
    atomicId = CVisibilityPlugins::GetAtomicId(
        static_cast<RpAtomic*>(object));
    bool lodFlag = (atomicId & 0x4000) != 0;
    bool darken = (At<uint8>(pDirect, 0x2) & 1) == 0 && lodFlag;
    bool useReflection = false;
    uint8 shadow = At<uint8>(ext_gRealTimeShadowMan, 0x148);
    if (!hiDetail || lodFlag) {
        if (At<int32>(ext_mobileSettings, 0x128) >= 1 && !shadow)
            useReflection = ext_typeOfMirror != 3;
    }
    uint16 count = At<uint16>(resEntry, 0x32);
    if (!count)
        return;
    char* mesh = static_cast<char*>(static_cast<void*>(resEntry)) + 0x34;
    do {
        RpMaterial* material = At<RpMaterial*>(mesh, 0x48);
        uint32 savedColour = 0;
        float saved18 = 0.0f, saved20 = 0.0f;
        if (darken) {
            savedColour = At<uint32>(material, 0x8);
            saved20 = At<float>(material, 0x20);
            saved18 = At<float>(material, 0x18);
            At<uint8>(material, 0x8) =
                static_cast<uint8>((savedColour >> 3) & 0x1F);
            At<uint8>(material, 0x9) >>= 3;
            At<uint8>(material, 0xA) >>= 3;
            At<float>(material, 0x20) = 0.0f;
            At<float>(material, 0x18) = 0.0f;
        }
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
        int32 materialFlags = At<int32>(material, 0x1C);
        CustomEnvMapPipeMaterialData* env = EnvMapData(material);
        bool envMap = useReflection && (materialFlags & 3) != 0;
        float shininess =
            env ? env->cfShininess * (1.0f / 255.0f) : 0.0f;
        if (At<int32>(ext_mobileSettings, 0x128) >= 2 &&
            materialFlags == 4 &&
            static_cast<double>(shininess) < 0.9 && useReflection) {
            uint8 r = At<uint8>(material, 0x8);
            bool nearWhite = r >= 0xF0 &&
                             At<uint8>(material, 0x9) >= 0xF0 &&
                             At<uint8>(material, 0xA) >= 0xF0;
            if (r != 0 && !nearWhite) {
                RwTexture* texture = At<RwTexture*>(material, 0x0);
                if (!texture ||
                    !std::strstr(
                        reinterpret_cast<const char*>(texture) + 0x20,
                        "interior")) {
                    shininess = 0.2f;
                    envMap = true;
                }
            }
        }
        envMap = envMap && env != nullptr;
        if (envMap && carLodLerp < 1.0f) {
            float amount = 0.05f;
            if (!darken) {
                if (materialFlags == 2) {
                    amount = shininess * 0.125f;
                } else if (useAlpha) {
                    amount = shininess;
                } else {
                    int32 sum = At<uint8>(material, 0x8) +
                                At<uint8>(material, 0x9) +
                                At<uint8>(material, 0xA);
                    float factor = (255.0f - sum) * 2.0f / 255.0f;
                    if (factor < 1.0f)
                        factor = 1.0f;
                    if (At<uint8>(material, 0x8) != 0xFF &&
                        factor == 1.0f) {
                        factor = (sum / 600.0f) * (sum / 600.0f);
                        if (factor < 1.0f)
                            factor = 1.0f;
                    }
                    amount = shininess * factor;
                }
            }
            if (carLodLerp > 0.0f) {
                float fade = 1.0f - carLodLerp;
                if (fade < 0.0f)
                    fade = 0.0f;
                amount *= fade;
            }
            if (At<int32>(ext_mobileSettings, 0x128) >= 2) {
                SetReflMap(useAlpha ? amount : amount * 5.0f);
            } else {
                // Frame: atomic+0x58 points at a frame whose
                // +0x8 is used, unless it is null, in which
                // case atomic+0x8 is the frame (TERAMATI;
                // field names INFERENSI).
                void* parent = At<void*>(object, 0x58);
                RwFrame* frame = parent
                    ? At<RwFrame*>(parent, 0x8)
                    : At<RwFrame*>(object, 0x8);
                RwMatrixTag* ltm = RwFrameGetLTM(frame);
                float posX = At<float>(ltm, 0x30);
                float posY = At<float>(ltm, 0x34);
                float periodX = env->cfEnvTransSclX * 0.125f * 50.0f;
                float periodY = env->cfEnvTransSclY * 0.125f * 50.0f;
                RwV2d trans;
                trans.x = -((posX - static_cast<int32>(posX / periodX) *
                                         periodX) /
                            periodX);
                trans.y = -((posY - static_cast<int32>(posY / periodY) *
                                         periodY) /
                            periodY);
                SetEnvMapTexture(env->pEnvTexture, amount,
                                 env->cfEnvScaleX * 0.125f,
                                 env->cfEnvScaleY * 0.125f, trans);
            }
        }
        if (darken) {
            At<uint32>(material, 0x8) = savedColour;
            At<float>(material, 0x20) = saved20;
            At<float>(material, 0x18) = saved18;
        }
        bool skipDraw = false;
        if (flags & 0x84) {
            RwTexture* texture = At<RwTexture*>(material, 0x0);
            void* raster = nullptr;
            bool bind = false;
            if (shadow) {
                if (texture && (raster = At<void*>(texture, 0x0))) {
                    void* ext = At<void*>(raster, 0x38);
                    if (ext && (At<uint8>(ext, 0xC) & 0xF0))
                        bind = true;
                }
            } else if (texture) {
                raster = At<void*>(texture, 0x0);
                if (!raster)
                    skipDraw = true;
                else
                    bind = true;
            }
            if (bind && (At<uint8>(raster, 0x40) & 1)) {
                skipDraw = true;
                bind = false;
            }
            if (skipDraw) {
                if (useAlpha)
                    emu_DisableAlphaModulate();
                mesh += 0x58;
                continue;
            }
            if (bind) {
                _rwOpenGLSetRenderStateNoExtras(
                    static_cast<RwRenderState>(1), raster);
                _rwOpenGLSetRenderState(
                    static_cast<RwRenderState>(9),
                    reinterpret_cast<void*>(static_cast<uintptr_t>(
                        At<uint8>(texture, 0x60))));
            } else {
                _rwOpenGLSetRenderState(
                    static_cast<RwRenderState>(1), nullptr);
            }
        } else {
            _rwOpenGLSetRenderState(static_cast<RwRenderState>(1),
                                    nullptr);
        }
        if (!(shadow && useAlpha) && (alpha > 0xC0 || !darken))
            reinterpret_cast<RxOpenGLMeshInstanceData*>(mesh)
                ->DrawStored();
        mesh += 0x58;
        if (useAlpha)
            emu_DisableAlphaModulate();
        if (envMap && carLodLerp < 1.0f)
            ResetEnvMap();
    } while ((count & 0xFFFF) != 0);
}

// 0x38DBC4. Copy-on-write: only the shared fake data is
// duplicated; anything else (including null) is returned
// as-is. Pool exhaustion stores null into the slot.
CustomEnvMapPipeMaterialData*
CCustomCarEnvMapPipeline::DuplicateCustomEnvMapPipeMaterialData(
    CustomEnvMapPipeMaterialData** data) {
    if (*data != &fakeEnvMapPipeMatData)
        return *data;
    CustomEnvMapPipeMaterialData* copy =
        PoolAlloc(m_gEnvMapPipeMatDataPool);
    *data = copy;
    if (copy)
        *copy = fakeEnvMapPipeMatData;
    return copy;
}

// 0x38CD8C. A null texture copies the MatFX texture; if that
// leaves no texture or zero shininess, the duplicated data is
// freed back to the pool and the slot reset to the fake data,
// whose texture (if any) still gets its filter word set
// (TERAMATI quirks).
void CCustomCarEnvMapPipeline::SetFxEnvTexture(RpMaterial* material,
                                                RwTexture* texture) {
    CustomEnvMapPipeMaterialData* env =
        DuplicateCustomEnvMapPipeMaterialData(EnvMapDataSlot(material));
    if (!env)
        return;
    if (texture) {
        env->pEnvTexture = texture;
    } else {
        void* matFx = At<void*>(material, MatFXMaterialDataOffset);
        texture = At<RwTexture*>(matFx, 0x8);
        env->pEnvTexture = texture;
        if (!texture ||
            env->cfShininess * (1.0f / 255.0f) == 0.0f) {
            PoolFree(m_gEnvMapPipeMatDataPool, env);
            *EnvMapDataSlot(material) = &fakeEnvMapPipeMatData;
            texture = fakeEnvMapPipeMatData.pEnvTexture;
            if (!texture)
                return;
        }
    }
    SetTextureFilterWord(texture);
}

// 0x38CEDC
float CCustomCarEnvMapPipeline::GetFxEnvShininess(RpMaterial* material) {
    CustomEnvMapPipeMaterialData* env = EnvMapData(material);
    if (env)
        return env->cfShininess * (1.0f / 255.0f);
    return 0.0f;
}

// 0x38CF10
RwTexture* CCustomCarEnvMapPipeline::GetFxEnvTexture(
    RpMaterial* material) {
    CustomEnvMapPipeMaterialData* env = EnvMapData(material);
    if (env)
        return env->pEnvTexture;
    return nullptr;
}

// 0x38CF34
float CCustomCarEnvMapPipeline::GetFxSpecSpecularity(
    RpMaterial* material) {
    CustomSpecMapPipeMaterialData* spec = SpecData(material);
    if (spec)
        return spec->fSpecularity;
    return 0.0f;
}

// 0x38CF58
RwTexture* CCustomCarEnvMapPipeline::GetFxSpecTexture(
    RpMaterial* material) {
    CustomSpecMapPipeMaterialData* spec = SpecData(material);
    if (spec)
        return spec->pSpecularTexture;
    return nullptr;
}

namespace {

// Setters go through Duplicate...; a null result is a no-op.
// Fixed-point x8 conversion truncates toward zero (fcvtzs
// with 3 fraction bits, TERAMATI).
CustomEnvMapPipeMaterialData* DuplicateEnv(RpMaterial* material) {
    return CCustomCarEnvMapPipeline::
        DuplicateCustomEnvMapPipeMaterialData(
            reinterpret_cast<CustomEnvMapPipeMaterialData**>(
                static_cast<char*>(static_cast<void*>(material)) +
                CCustomCarEnvMapPipeline::ms_envMapPluginOffset));
}

} // namespace

// 0x38DC74
void CCustomCarEnvMapPipeline::SetFxEnvScale(RpMaterial* material,
                                             float x, float y) {
    CustomEnvMapPipeMaterialData* env = DuplicateEnv(material);
    if (env) {
        env->cfEnvScaleX = static_cast<int8>(static_cast<int32>(x * 8.0f));
        env->cfEnvScaleY = static_cast<int8>(static_cast<int32>(y * 8.0f));
    }
}

// 0x38DD40
float CCustomCarEnvMapPipeline::GetFxEnvScaleX(RpMaterial* material) {
    CustomEnvMapPipeMaterialData* env = EnvMapData(material);
    if (env)
        return env->cfEnvScaleX * 0.125f;
    return 0.0f;
}

// 0x38DD70
float CCustomCarEnvMapPipeline::GetFxEnvScaleY(RpMaterial* material) {
    CustomEnvMapPipeMaterialData* env = EnvMapData(material);
    if (env)
        return env->cfEnvScaleY * 0.125f;
    return 0.0f;
}

// 0x38DDA0
void CCustomCarEnvMapPipeline::SetFxEnvTransScl(RpMaterial* material,
                                                float x, float y) {
    CustomEnvMapPipeMaterialData* env = DuplicateEnv(material);
    if (env) {
        env->cfEnvTransSclX =
            static_cast<int8>(static_cast<int32>(x * 8.0f));
        env->cfEnvTransSclY =
            static_cast<int8>(static_cast<int32>(y * 8.0f));
    }
}

// 0x38DE6C
float CCustomCarEnvMapPipeline::GetFxEnvTransSclX(RpMaterial* material) {
    CustomEnvMapPipeMaterialData* env = EnvMapData(material);
    if (env)
        return env->cfEnvTransSclX * 0.125f;
    return 0.0f;
}

// 0x38DE9C
float CCustomCarEnvMapPipeline::GetFxEnvTransSclY(RpMaterial* material) {
    CustomEnvMapPipeMaterialData* env = EnvMapData(material);
    if (env)
        return env->cfEnvTransSclY * 0.125f;
    return 0.0f;
}

// 0x38DECC
void CCustomCarEnvMapPipeline::SetFxEnvShininess(RpMaterial* material,
                                                 float shininess) {
    CustomEnvMapPipeMaterialData* env = DuplicateEnv(material);
    if (env)
        env->cfShininess =
            static_cast<uint8>(static_cast<int32>(shininess * 255.0f));
}

// 0x38DF9C. A null texture does not clear the old one; the
// filter word is (re)set on whatever texture remains. The
// replaced texture is destroyed, the new one refcounted at
// +0x64 (TERAMATI).
void CCustomCarEnvMapPipeline::SetFxSpecTexture(RpMaterial* material,
                                                RwTexture* texture) {
    CustomSpecMapPipeMaterialData* spec = SpecData(material);
    if (!spec)
        return;
    if (texture) {
        if (spec->pSpecularTexture) {
            RwTextureDestroy(spec->pSpecularTexture);
            spec->pSpecularTexture = nullptr;
        }
        spec->pSpecularTexture = texture;
        At<int32>(texture, 0x64)++;
    }
    if (spec->pSpecularTexture)
        SetTextureFilterWord(spec->pSpecularTexture);
}

// 0x38E000
void CCustomCarEnvMapPipeline::SetFxSpecSpecularity(RpMaterial* material,
                                                    float specularity) {
    CustomSpecMapPipeMaterialData* spec = SpecData(material);
    if (spec)
        spec->fSpecularity = specularity;
}

// 0x38E180. The slot starts as the shared fake data.
void* CCustomCarEnvMapPipeline::pluginEnvMatConstructorCB(void* material,
                                                          int32 offset,
                                                          int32) {
    At<CustomEnvMapPipeMaterialData*>(material, offset) =
        &fakeEnvMapPipeMatData;
    return material;
}

// 0x38E190. Fake/null data is left in the slot (TERAMATI).
void* CCustomCarEnvMapPipeline::pluginEnvMatDestructorCB(void* material,
                                                         int32 offset,
                                                         int32) {
    CustomEnvMapPipeMaterialData* env =
        At<CustomEnvMapPipeMaterialData*>(material, offset);
    if (env && env != &fakeEnvMapPipeMatData) {
        PoolFree(m_gEnvMapPipeMatDataPool, env);
        At<CustomEnvMapPipeMaterialData*>(material, offset) = nullptr;
    }
    return material;
}

// 0x38E1EC. Copies `size` bytes from the source data; a null
// source leaves the destination slot untouched, and pool
// exhaustion falls back to the fake data (TERAMATI).
void* CCustomCarEnvMapPipeline::pluginEnvMatCopyConstructorCB(
    void* dst, const void* src, int32 offset, int32 size) {
    CustomEnvMapPipeMaterialData* srcData =
        At<CustomEnvMapPipeMaterialData*>(const_cast<void*>(src), offset);
    if (!srcData)
        return dst;
    CustomEnvMapPipeMaterialData* dstData =
        At<CustomEnvMapPipeMaterialData*>(dst, offset);
    if (!dstData) {
        dstData = PoolAlloc(m_gEnvMapPipeMatDataPool);
        At<CustomEnvMapPipeMaterialData*>(dst, offset) = dstData;
        if (!dstData) {
            At<CustomEnvMapPipeMaterialData*>(dst, offset) =
                &fakeEnvMapPipeMatData;
            return dst;
        }
    }
    std::memcpy(dstData, srcData, size);
    return dst;
}

// 0x38E2B8. Stream layout: 5 floats (scaleX, scaleY, transX,
// transY, shininess) + texture pointer (0x20 bytes read into
// a zeroed tail). Shininess keeps only its fractional part.
// Data equal to the fake defaults is not pooled; the slot
// points at the fake data instead. __pad0 of the pooled copy
// is uninitialised stack (quirk, kept).
RwStream* CCustomCarEnvMapPipeline::pluginEnvMatStreamReadCB(
    RwStream* stream, int32 length, void* material, int32 offset,
    int32) {
    struct StreamData {
        float scaleX, scaleY, transX, transY, shininess;
        uint32 pad14;
        RwTexture* texture;
    } data = {};
    RwStreamRead(stream, &data, length);
    int32 shininessInt = static_cast<int32>(data.shininess);
    if (shininessInt)
        data.shininess -= shininessInt;
    CustomEnvMapPipeMaterialData local;
    local.cfEnvScaleX =
        static_cast<int8>(static_cast<int32>(data.scaleX * 8.0f));
    local.cfEnvScaleY =
        static_cast<int8>(static_cast<int32>(data.scaleY * 8.0f));
    local.cfEnvTransSclX =
        static_cast<int8>(static_cast<int32>(data.transX * 8.0f));
    local.cfEnvTransSclY =
        static_cast<int8>(static_cast<int32>(data.transY * 8.0f));
    local.cfShininess = static_cast<uint8>(
        static_cast<int32>(data.shininess * 255.0f));
    local.nCurrentRenderFrame = 0;
    local.pEnvTexture = data.texture;
    if (std::memcmp(&local, &fakeEnvMapPipeMatData,
                    sizeof(local)) != 0) {
        CustomEnvMapPipeMaterialData* pooled =
            PoolAlloc(m_gEnvMapPipeMatDataPool);
        At<CustomEnvMapPipeMaterialData*>(material, offset) = pooled;
        if (pooled) {
            *pooled = local;
            return stream;
        }
    }
    At<CustomEnvMapPipeMaterialData*>(material, offset) =
        &fakeEnvMapPipeMatData;
    return stream;
}

// 0x38E418. Null slot data crashes in the original (kept).
RwStream* CCustomCarEnvMapPipeline::pluginEnvMatStreamWriteCB(
    RwStream* stream, int32 length, const void* material, int32 offset,
    int32) {
    CustomEnvMapPipeMaterialData* env =
        At<CustomEnvMapPipeMaterialData*>(const_cast<void*>(material),
                                          offset);
    struct StreamData {
        float scaleX, scaleY, transX, transY, shininess;
        uint32 pad14;
        RwTexture* texture;
    } data;
    data.scaleX = env->cfEnvScaleX * 0.125f;
    data.scaleY = env->cfEnvScaleY * 0.125f;
    data.transX = env->cfEnvTransSclX * 0.125f;
    data.transY = env->cfEnvTransSclY * 0.125f;
    data.shininess = env->cfShininess * (1.0f / 255.0f);
    data.texture = env->pEnvTexture;
    RwStreamWrite(stream, &data, length);
    return stream;
}

// 0x38E4B8
int32 CCustomCarEnvMapPipeline::pluginEnvMatStreamGetSizeCB(
    const void* material, int32, int32) {
    return material ? 0x20 : 0;
}

// 0x38E4C8. __pad0 (+0x05) is not written (quirk, kept).
void CCustomCarEnvMapPipeline::SetCustomEnvMapPipeMaterialDataDefaults(
    CustomEnvMapPipeMaterialData* data) {
    data->pEnvTexture = nullptr;
    data->cfEnvScaleX = 8;
    data->cfEnvScaleY = 8;
    data->cfEnvTransSclX = 8;
    data->cfEnvTransSclY = 8;
    data->cfShininess = 0xFF;
    data->nCurrentRenderFrame = 0;
}

// 0x38E4E4
void* CCustomCarEnvMapPipeline::pluginEnvAtmConstructorCB(void* atomic,
                                                          int32 offset,
                                                          int32) {
    At<CustomEnvMapPipeAtomicData*>(atomic, offset) = nullptr;
    return atomic;
}

// 0x38E4EC
void* CCustomCarEnvMapPipeline::pluginEnvAtmDestructorCB(void* atomic,
                                                         int32 offset,
                                                         int32) {
    CustomEnvMapPipeAtomicData* data =
        At<CustomEnvMapPipeAtomicData*>(atomic, offset);
    if (data) {
        PoolFree(m_gEnvMapPipeAtmDataPool, data);
        At<CustomEnvMapPipeAtomicData*>(atomic, offset) = nullptr;
    }
    return atomic;
}

// 0x38E544. Copies `size` bytes; pool exhaustion stores null
// (no fake fallback, unlike the material callback).
void* CCustomCarEnvMapPipeline::pluginEnvAtmCopyConstructorCB(
    void* dst, const void* src, int32 offset, int32 size) {
    CustomEnvMapPipeAtomicData* srcData =
        At<CustomEnvMapPipeAtomicData*>(const_cast<void*>(src), offset);
    if (!srcData)
        return dst;
    CustomEnvMapPipeAtomicData* dstData =
        At<CustomEnvMapPipeAtomicData*>(dst, offset);
    if (!dstData) {
        dstData = PoolAlloc(m_gEnvMapPipeAtmDataPool);
        At<CustomEnvMapPipeAtomicData*>(dst, offset) = dstData;
        if (!dstData)
            return dst;
    }
    std::memcpy(dstData, srcData, size);
    return dst;
}

// 0x38E608. Quirk: uses ms_specularMapPluginOffset, not the
// offset argument (TERAMATI; same in the other spec CBs).
void* CCustomCarEnvMapPipeline::pluginSpecMatConstructorCB(void* material,
                                                           int32, int32) {
    *SpecDataSlot(static_cast<RpMaterial*>(material)) = nullptr;
    return material;
}

// 0x38E61C
void* CCustomCarEnvMapPipeline::pluginSpecMatDestructorCB(void* material,
                                                          int32, int32) {
    CustomSpecMapPipeMaterialData** slot =
        SpecDataSlot(static_cast<RpMaterial*>(material));
    CustomSpecMapPipeMaterialData* spec = *slot;
    if (spec) {
        if (spec->pSpecularTexture) {
            RwTextureDestroy(spec->pSpecularTexture);
            spec->pSpecularTexture = nullptr;
        }
        PoolFree(m_gSpecMapPipeMatDataPool, spec);
        *slot = nullptr;
    }
    return material;
}

// 0x38E6A4. Copies specularity + texture (refcounted at
// +0x64); the padding bytes are not copied (TERAMATI).
void* CCustomCarEnvMapPipeline::pluginSpecMatCopyConstructorCB(
    void* dst, const void* src, int32, int32) {
    CustomSpecMapPipeMaterialData* srcData =
        SpecData(static_cast<RpMaterial*>(const_cast<void*>(src)));
    if (!srcData)
        return dst;
    CustomSpecMapPipeMaterialData** slot =
        SpecDataSlot(static_cast<RpMaterial*>(dst));
    CustomSpecMapPipeMaterialData* dstData = *slot;
    if (!dstData) {
        dstData = PoolAlloc(m_gSpecMapPipeMatDataPool);
        *slot = dstData;
        if (!dstData)
            return dst;
    }
    dstData->fSpecularity = srcData->fSpecularity;
    dstData->pSpecularTexture = srcData->pSpecularTexture;
    if (dstData->pSpecularTexture)
        At<int32>(dstData->pSpecularTexture, 0x64)++;
    return dst;
}

// 0x38E768. Stream layout: float specularity + 24-byte
// texture name. The "txd" texture database is registered
// unconditionally; data is pooled only when specularity is
// non-zero and the texture loads (pool exhaustion leaks the
// texture, TERAMATI).
RwStream* CCustomCarEnvMapPipeline::pluginSpecMatStreamReadCB(
    RwStream* stream, int32 length, void* material, int32, int32) {
    struct StreamData {
        float specularity;
        char textureName[0x18];
    } data;
    RwStreamRead(stream, &data, length);
    TextureDatabaseRuntime::Register(
        TextureDatabaseRuntime::GetDatabase("txd"));
    if (data.specularity != 0.0f) {
        RwTexture* texture = RwTextureRead(data.textureName, nullptr);
        if (texture) {
            CustomSpecMapPipeMaterialData* spec =
                PoolAlloc(m_gSpecMapPipeMatDataPool);
            *SpecDataSlot(static_cast<RpMaterial*>(material)) = spec;
            if (spec) {
                spec->pSpecularTexture = texture;
                spec->fSpecularity = data.specularity;
            }
        }
    }
    return stream;
}

// 0x38E8A0. Zero-filled 0x1C buffer; texture name copied with
// strncpy(..., 0x18) from texture+0x20 (TERAMATI).
RwStream* CCustomCarEnvMapPipeline::pluginSpecMatStreamWriteCB(
    RwStream* stream, int32 length, const void* material, int32, int32) {
    struct StreamData {
        float specularity;
        char textureName[0x18];
    } data = {};
    CustomSpecMapPipeMaterialData* spec =
        SpecData(static_cast<RpMaterial*>(const_cast<void*>(material)));
    if (spec) {
        data.specularity = spec->fSpecularity;
        if (spec->pSpecularTexture) {
            // strncpy(dst, texture + 0x20, 0x18) on the zeroed
            // buffer above.
            const char* name =
                reinterpret_cast<const char*>(spec->pSpecularTexture) +
                0x20;
            for (int32 i = 0; i < 0x18 && name[i]; i++)
                data.textureName[i] = name[i];
        }
    }
    RwStreamWrite(stream, &data, length);
    return stream;
}

// 0x38E948. Quirk: depends only on the plugin offset being
// registered, not on the material (TERAMATI).
int32 CCustomCarEnvMapPipeline::pluginSpecMatStreamGetSizeCB(
    const void*, int32, int32) {
    return ms_specularMapPluginOffset == -1 ? -1 : 0x1C;
}

// 0x38E964
void CCustomCarEnvMapPipeline::SetCustomEnvMapPipeAtomicDataDefaults(
    CustomEnvMapPipeAtomicData* data) {
    data->fOffsetU = 0.0f;
    data->fPrevMapPosX = 0.0f;
    data->fPrevMapPosY = 0.0f;
}

// 0x38E970. Existing data is returned as-is; new data is
// zeroed (defaults inlined in the original).
CustomEnvMapPipeAtomicData*
CCustomCarEnvMapPipeline::AllocEnvMapPipeAtomicData(RpAtomic* atomic) {
    CustomEnvMapPipeAtomicData** slot =
        reinterpret_cast<CustomEnvMapPipeAtomicData**>(
            static_cast<char*>(static_cast<void*>(atomic)) +
            ms_envMapAtmPluginOffset);
    if (*slot)
        return *slot;
    CustomEnvMapPipeAtomicData* data =
        PoolAlloc(m_gEnvMapPipeAtmDataPool);
    *slot = data;
    if (data)
        SetCustomEnvMapPipeAtomicDataDefaults(data);
    return data;
}
