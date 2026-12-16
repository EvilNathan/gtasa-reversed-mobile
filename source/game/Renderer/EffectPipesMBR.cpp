// EffectPipesMBR — from arm64 disassembly at
// 0x2570B4..0x257B14 of the locked target (see
// EffectPipesMBR.h). Status: reversed, NOT verified on device.
//
// The four static render functions keep their original
// internal linkage, so their mangled names match the _ZL*
// symbols in the binary. openglMatFXApplyEnvMapES2 and
// openglMatFXCalcBumpUVs were inlined in the original and stay
// anonymous-namespace helpers here (their static locals keep
// the original names: texMat, lastBumpUVDataSize).

#include "EffectPipesMBR.h"

#include <cstring>

// ---- globals (TERAMATI addresses in EffectPipesMBR.h) -------

_rpMatFXOpenGLEnvMapRenderCB _rpMatFXOpenGLEnvMapRender;   // 0x8944F8
_rpMatFXOpenGLBumpMapRenderCB _rpMatFXOpenGLBumpMapRender; // 0x894500
_rpMatFXOpenGLDualRenderCB _rpMatFXOpenGLDualRender;       // 0x894508
_rpMatFXOpenGLUVAnimRenderCB _rpMatFXOpenGLUVAnimRender;   // 0x894510
static RxPipeline* openglMatFXAtomicPipeline;       // 0x894518
static RxPipeline* openglMatFXWorldSectorPipeline;  // 0x894520
static RwTexCoords* openglBumpMapUVData;            // 0x894528

// ---- externals (other RW/emu files, not reversed here) ------

extern int32 RasterExtOffset asm("RasterExtOffset"); // 0x890108
int32 GetMobileEffectSetting();                      // 0x70AD80

RxPipeline* RxPipelineCreate();
RxPipeline* RxPipelineLock(RxPipeline* pipeline);
RxPipeline* RxLockedPipeUnlock(RxPipeline* pipeline);
RxPipeline* RxLockedPipeAddFragment(RxPipeline* pipeline,
                                    RwUInt32* fragment,
                                    RxNodeDefinition* first, ...);
RxNodeDefinition* RxNodeDefinitionGetOpenGLAtomicAllInOne();
RxNodeDefinition* RxNodeDefinitionGetOpenGLWorldSectorAllInOne();
RxPipelineNode* RxPipelineFindNodeByName(RxPipeline* pipeline,
                                         const char* name,
                                         RxPipelineNode* start,
                                         int32* nodeIndex);
RxPipeline* _rxPipelineDestroy(RxPipeline* pipeline);
// RxOpenGLAllInOneSetRenderCallBack / SetInstanceDLandVA and
// _rwOpenGLSetRenderState(NoExtras) / _rwOpenGLLightsSet-
// MaterialProperties / emu_glDisable / emu_glIsEnabled /
// emu_glColor4fv are declared in OpenGLPipe.h.
void _rwOpenGLGetRenderState(RwRenderState state, void* value);
RwTexture* _rpMatFXTextureMaskCreate(const RwTexture* baseTexture,
                                     const RwTexture* maskTexture);

void emu_SetEnvMap(void* rasterExt, float coef, int32 refl);
void emu_ResetEnvMap();
void emu_glMatrixMode(RwUInt32 mode);
void emu_glPushMatrix();
void emu_glPopMatrix();
void emu_glLoadIdentity();
void emu_glEnable(RwUInt32 cap);
uint8 emu_ArraysGetShareResource();
void emu_SetTextureMatrixEnabled(float* matrix, uint8 enabled);

RwMatrixTag* RwMatrixCreate();
RwBool RwMatrixDestroy(RwMatrixTag* matrix);
RwMatrixTag* RwMatrixMultiply(RwMatrixTag* dst,
                              const RwMatrixTag* src1,
                              const RwMatrixTag* src2);
RwMatrixTag* RwFrameGetLTM(RwFrame* frame);
void _rwOpenGLApplyRwMatrix(RwMatrixTag* matrix);

// Static render functions defined below (original internal
// linkage; _rpMatFXPipelinesCreate stores their addresses).
static void openglMatFXEnvMapRenderMP(
    RxOpenGLMeshInstanceData* instanceData,
    RwTexture* baseTexture, const RwUInt32 flags,
    const void* envMapDataVoid);
static void openglMatFXBumpMapRenderMP(
    RxOpenGLMeshInstanceData* instanceData,
    RwTexture* baseTexture, const RwUInt32 flags,
    const void* bumpMapDataVoid, const void* envMapDataVoid);
static void openglMatFXDualRenderMP(
    RxOpenGLMeshInstanceData* instanceData,
    RwTexture* baseTexture, const RwUInt32 flags,
    const void* dualDataVoid);
static void openglUVAnimRender(
    RxOpenGLMeshInstanceData* instanceData,
    RwTexture* baseTexture, const RwUInt32 flags,
    const void* uvanimDataVoid);

namespace {

// Render-state values RpMatFx.h does not name (TERAMATI,
// RwRenderState.h has the full enum; including it here would
// redefine the enum).
constexpr RwRenderState kZWriteEnable =
    static_cast<RwRenderState>(8);
constexpr RwRenderState kTextureFilter =
    static_cast<RwRenderState>(9);
constexpr RwRenderState kVertexAlphaEnable =
    static_cast<RwRenderState>(12);
// flags bits that gate the base-raster set (TERAMATI 0x84;
// INFERENSI: rpGEOMETRYTEXTURED | rpGEOMETRYTEXTURED2).
constexpr RwUInt32 kTexturedFlags = 0x84;

template <typename T>
T& At(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
template <typename T>
T At(const void* base, std::size_t offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

// Set a texture's raster + filter, or clear the raster
// (inlined everywhere, incl. inside DefaultRender; the filter
// is the low byte of filterAddressing, TERAMATI).
void SetTextureRaster(RwTexture* texture) {
    _rwOpenGLSetRenderStateNoExtras(rwRENDERSTATETEXTURERASTER,
                                    texture->raster);
    _rwOpenGLSetRenderState(
        kTextureFilter,
        reinterpret_cast<void*>(static_cast<uintptr_t>(
            static_cast<uint8>(texture->filterAddressing))));
}
void SetBaseRaster(RwTexture* baseTexture, RwUInt32 flags) {
    if ((flags & kTexturedFlags) && baseTexture)
        SetTextureRaster(baseTexture);
    else
        _rwOpenGLSetRenderState(rwRENDERSTATETEXTURERASTER,
                                nullptr);
}

// Engine malloc/free function pointers (TERAMATI +0x248 /
// +0x250 on RwEngineInstance).
void* EngineMalloc(std::size_t size) {
    using MallocFn = void* (*)(std::size_t);
    return At<MallocFn>(RwEngineInstance, 0x248)(size);
}
void EngineFree(void* ptr) {
    using FreeFn = void (*)(void*);
    At<FreeFn>(RwEngineInstance, 0x250)(ptr);
}

// openglMatFXApplyEnvMapES2 (inlined at 0x2572D8): build the
// env-map texture matrix from the camera frame LTM. The
// envMapData frame is only null-tested by the caller; the
// matrix itself comes from the camera (TERAMATI).
void openglMatFXApplyEnvMapES2(
    RxOpenGLMeshInstanceData* /*instanceData*/,
    const MatFXEnvMapData* /*envMapData*/) {
    // .rodata 0x710A58 (TERAMATI floats; RwMatrixTag is
    // incomplete here, so the constant is a float array).
    alignas(8) static const float texMatValues[16] = {
        0.5f, 0.0f, 0.0f, 0.0f,  //
        0.0f, -0.5f, 0.0f, 0.0f, //
        0.0f, 0.0f, 1.0f, 0.0f,  //
        0.5f, 0.5f, 0.0f, 0.0f,
    };
    const RwMatrixTag* texMat =
        reinterpret_cast<const RwMatrixTag*>(texMatValues);
    RwMatrixTag* tmpMatrix = RwMatrixCreate();
    RwMatrixTag* result = RwMatrixCreate();
    // camFrame = (*RwEngineInstance)->field_08 (INFERENSI name).
    RwFrame* camFrame =
        At<RwFrame*>(At<void*>(RwEngineInstance, 0x00), 0x08);
    RwMatrixTag* camLTM = RwFrameGetLTM(camFrame);
    std::memcpy(tmpMatrix, camLTM, 0x40);
    float* tmp = reinterpret_cast<float*>(tmpMatrix);
    tmp[3] = 0.0f;  // right pad / flags word at +0x0C
    tmp[12] = 0.5f; // pos.x at +0x30
    tmp[13] = 0.5f; // pos.y at +0x34
    tmp[14] = 0.0f; // pos.z at +0x38 (pos pad +0x3C kept)
    RwMatrixMultiply(result, tmpMatrix, texMat);
    _rwOpenGLApplyRwMatrix(result);
    RwMatrixDestroy(tmpMatrix);
    RwMatrixDestroy(result);
}

// openglMatFXCalcBumpUVs (inlined at 0x2574E0): in this build
// it computes nothing — it allocates and zeroes a per-vertex
// flag byte array, grows openglBumpMapUVData to numVerts
// RwTexCoords when needed, then frees the flags (TERAMATI;
// bumpMapData and the result are unused).
RwBool openglMatFXCalcBumpUVs(
    RxOpenGLMeshInstanceData* instanceData,
    const MatFXBumpMapData* /*bumpMapData*/) {
    static RwUInt32 lastBumpUVDataSize; // 0x894530
    const RwUInt32 numVerts = instanceData->numVertices;
    uint8* processedFlags =
        static_cast<uint8*>(EngineMalloc(numVerts));
    std::memset(processedFlags, 0, numVerts);
    if (numVerts > lastBumpUVDataSize) {
        if (openglBumpMapUVData)
            EngineFree(openglBumpMapUVData);
        openglBumpMapUVData = static_cast<RwTexCoords*>(
            EngineMalloc(numVerts * sizeof(RwTexCoords)));
        lastBumpUVDataSize = numVerts;
    }
    EngineFree(processedFlags);
    return 1; // INFERENSI: caller ignores the result
}

// Shared pipeline construction (the world-sector creator was
// inlined into _rpMatFXPipelinesCreate; the atomic one is the
// exported function below — they differ only in the node
// definition getter and in the world path re-querying it).
RxPipeline* CreateMatFXPipeline(bool worldSector) {
    RxPipeline* pipe = RxPipelineCreate();
    if (!pipe)
        return nullptr;
    At<uint32>(pipe, 0x40) = 0x120; // pluginId
    RxPipeline* lockedPipe = RxPipelineLock(pipe);
    if (!lockedPipe) {
        _rxPipelineDestroy(pipe);
        return nullptr;
    }
    RxNodeDefinition* allinoneNodeDef =
        worldSector ? RxNodeDefinitionGetOpenGLWorldSectorAllInOne()
                    : RxNodeDefinitionGetOpenGLAtomicAllInOne();
    RxLockedPipeAddFragment(lockedPipe, nullptr, allinoneNodeDef,
                            nullptr);
    RxLockedPipeUnlock(lockedPipe);
    if (worldSector)
        allinoneNodeDef =
            RxNodeDefinitionGetOpenGLWorldSectorAllInOne();
    RxPipelineNode* allinonePipeNode = RxPipelineFindNodeByName(
        pipe, At<const char*>(allinoneNodeDef, 0x00), nullptr,
        nullptr);
    RxOpenGLAllInOneSetRenderCallBack(
        allinonePipeNode, _rpMatFXOpenGLAllInOneRenderCB);
    RxOpenGLAllInOneSetInstanceDLandVA(allinonePipeNode, 1);
    return pipe;
}

} // namespace

// 0x2571B8
RxPipeline* _rpMatFXOpenGLAtomicPipelineCreate() {
    return CreateMatFXPipeline(false);
}

// 0x2570B4
RwBool _rpMatFXPipelinesCreate() {
    openglMatFXAtomicPipeline =
        _rpMatFXOpenGLAtomicPipelineCreate();
    openglMatFXWorldSectorPipeline = CreateMatFXPipeline(true);
    _rpMatFXOpenGLEnvMapRender = &openglMatFXEnvMapRenderMP;
    _rpMatFXOpenGLBumpMapRender = &openglMatFXBumpMapRenderMP;
    _rpMatFXOpenGLDualRender = &openglMatFXDualRenderMP;
    _rpMatFXOpenGLUVAnimRender = &openglUVAnimRender;
    return 1;
}

// 0x257ABC (also inlined into the other render functions)
void _rpMatFXOpenGLDefaultRender(
    RxOpenGLMeshInstanceData* instanceData,
    RwTexture* baseTexture, const RwUInt32 flags) {
    SetBaseRaster(baseTexture, flags);
    instanceData->DrawStored();
}

// 0x257260 (static)
static void openglMatFXEnvMapRenderMP(
    RxOpenGLMeshInstanceData* instanceData,
    RwTexture* baseTexture, const RwUInt32 flags,
    const void* envMapDataVoid) {
    const MatFXEnvMapData* envMapData =
        static_cast<const MatFXEnvMapData*>(envMapDataVoid);
    RwTexture* envMapTexture = envMapData->texture;
    if (!envMapTexture) {
        _rpMatFXOpenGLDefaultRender(instanceData, baseTexture,
                                    flags);
        return;
    }
    RwRaster* envRaster = envMapTexture->raster;
    if (GetMobileEffectSetting() != 0)
        emu_SetEnvMap(
            At<void*>(envRaster, RasterExtOffset),
            envMapData->coef, 0);
    emu_glMatrixMode(0x1702); // GL_TEXTURE (INFERENSI name)
    emu_glPushMatrix();
    emu_glLoadIdentity();
    if (envMapData->frame &&
        (emu_ArraysGetShareResource() & 0xFF) == 0)
        openglMatFXApplyEnvMapES2(instanceData, envMapData);
    _rpMatFXOpenGLDefaultRender(instanceData, baseTexture, flags);
    emu_ResetEnvMap();
    emu_glPopMatrix();
    emu_glMatrixMode(0x1700); // GL_MODELVIEW (INFERENSI name)
}

// 0x257408 (static). envMapDataVoid is never read (TERAMATI).
static void openglMatFXBumpMapRenderMP(
    RxOpenGLMeshInstanceData* instanceData,
    RwTexture* baseTexture, const RwUInt32 flags,
    const void* bumpMapDataVoid,
    const void* /*envMapDataVoid*/) {
    const MatFXBumpMapData* bumpMapData =
        static_cast<const MatFXBumpMapData*>(bumpMapDataVoid);
    RwTexture* bumpTexture = bumpMapData->texture;
    if (!bumpTexture) {
        _rpMatFXOpenGLDefaultRender(instanceData, baseTexture,
                                    flags);
        return;
    }
    SetTextureRaster(bumpTexture);
    RwBool vertexAlphaEnabled;
    RwBlendFunction srcBlend, destBlend;
    RwBool zWriteEnabled;
    _rwOpenGLGetRenderState(kVertexAlphaEnable,
                            &vertexAlphaEnabled);
    _rwOpenGLGetRenderState(rwRENDERSTATESRCBLEND, &srcBlend);
    _rwOpenGLGetRenderState(rwRENDERSTATEDESTBLEND, &destBlend);
    _rwOpenGLSetRenderState(kVertexAlphaEnable,
                            reinterpret_cast<void*>(1));
    _rwOpenGLSetRenderState(rwRENDERSTATESRCBLEND,
                            reinterpret_cast<void*>(6));
    _rwOpenGLSetRenderState(rwRENDERSTATEDESTBLEND,
                            reinterpret_cast<void*>(1));
    const uint8 alphaTestEnabled =
        emu_glIsEnabled(0x0BC0); // GL_ALPHA_TEST (INFERENSI)
    emu_glDisable(0x0BC0);
    instanceData->DrawStored();
    _rwOpenGLGetRenderState(kZWriteEnable, &zWriteEnabled);
    _rwOpenGLSetRenderState(rwRENDERSTATESRCBLEND,
                            reinterpret_cast<void*>(5));
    _rwOpenGLSetRenderState(rwRENDERSTATEDESTBLEND,
                            reinterpret_cast<void*>(2));
    _rwOpenGLSetRenderState(kZWriteEnable, nullptr);
    openglMatFXCalcBumpUVs(instanceData, bumpMapData);
    instanceData->DrawStored();
    if (alphaTestEnabled & 0xFF)
        emu_glEnable(0x0BC0);
    _rwOpenGLSetRenderState(
        kVertexAlphaEnable,
        reinterpret_cast<void*>(
            static_cast<intptr_t>(vertexAlphaEnabled)));
    _rwOpenGLSetRenderState(
        rwRENDERSTATESRCBLEND,
        reinterpret_cast<void*>(static_cast<uintptr_t>(srcBlend)));
    _rwOpenGLSetRenderState(
        rwRENDERSTATEDESTBLEND,
        reinterpret_cast<void*>(static_cast<uintptr_t>(destBlend)));
    _rwOpenGLSetRenderState(
        kZWriteEnable,
        reinterpret_cast<void*>(
            static_cast<intptr_t>(zWriteEnabled)));
}

// 0x257600 (static)
static void openglMatFXDualRenderMP(
    RxOpenGLMeshInstanceData* instanceData,
    RwTexture* baseTexture, const RwUInt32 flags,
    const void* dualDataVoid) {
    const MatFXDualData* dualData =
        static_cast<const MatFXDualData*>(dualDataVoid);
    _rpMatFXOpenGLDefaultRender(instanceData, baseTexture, flags);
    RwTexture* dualTexture = dualData->texture;
    if (!dualTexture)
        return;
    RwBool vertexAlphaEnabled;
    RwBlendFunction srcBlend, destBlend;
    RwBool zWriteEnabled;
    _rwOpenGLGetRenderState(kVertexAlphaEnable,
                            &vertexAlphaEnabled);
    _rwOpenGLGetRenderState(rwRENDERSTATESRCBLEND, &srcBlend);
    _rwOpenGLGetRenderState(rwRENDERSTATEDESTBLEND, &destBlend);
    _rwOpenGLGetRenderState(kZWriteEnable, &zWriteEnabled);
    _rwOpenGLSetRenderState(kVertexAlphaEnable,
                            reinterpret_cast<void*>(1));
    _rwOpenGLSetRenderState(
        rwRENDERSTATESRCBLEND,
        reinterpret_cast<void*>(
            static_cast<uintptr_t>(dualData->srcBlendMode)));
    _rwOpenGLSetRenderState(
        rwRENDERSTATEDESTBLEND,
        reinterpret_cast<void*>(
            static_cast<uintptr_t>(dualData->dstBlendMode)));
    _rwOpenGLSetRenderState(kZWriteEnable, nullptr);
    if (flags & kTexturedFlags)
        SetTextureRaster(dualTexture);
    else
        _rwOpenGLSetRenderState(rwRENDERSTATETEXTURERASTER,
                                nullptr);
    instanceData->DrawStored();
    _rwOpenGLSetRenderState(
        kVertexAlphaEnable,
        reinterpret_cast<void*>(
            static_cast<intptr_t>(vertexAlphaEnabled)));
    _rwOpenGLSetRenderState(
        rwRENDERSTATESRCBLEND,
        reinterpret_cast<void*>(static_cast<uintptr_t>(srcBlend)));
    _rwOpenGLSetRenderState(
        rwRENDERSTATEDESTBLEND,
        reinterpret_cast<void*>(static_cast<uintptr_t>(destBlend)));
    _rwOpenGLSetRenderState(
        kZWriteEnable,
        reinterpret_cast<void*>(
            static_cast<intptr_t>(zWriteEnabled)));
}

// 0x257738 (static)
static void openglUVAnimRender(
    RxOpenGLMeshInstanceData* instanceData,
    RwTexture* baseTexture, const RwUInt32 flags,
    const void* uvanimDataVoid) {
    const MatFXUVAnimData* uvanimData =
        static_cast<const MatFXUVAnimData*>(uvanimDataVoid);
    RwMatrixTag* baseTransform = uvanimData->baseTransform;
    // Matrix flags byte at +0x0E bit 1 (TERAMATI); when set (or
    // no transform) the texture matrix is left alone.
    if (!baseTransform ||
        (At<uint8>(baseTransform, 0x0E) & 0x02)) {
        _rpMatFXOpenGLDefaultRender(instanceData, baseTexture,
                                    flags);
        return;
    }
    emu_SetTextureMatrixEnabled(
        reinterpret_cast<float*>(baseTransform), 1);
    _rpMatFXOpenGLDefaultRender(instanceData, baseTexture, flags);
    emu_SetTextureMatrixEnabled(nullptr, 0);
}

// 0x25780C. lastBumpUVDataSize is not reset (quirk, TERAMATI).
RwBool _rpMatFXPipelinesDestroy() {
    if (openglBumpMapUVData) {
        EngineFree(openglBumpMapUVData);
        openglBumpMapUVData = nullptr;
    }
    if (openglMatFXWorldSectorPipeline) {
        _rxPipelineDestroy(openglMatFXWorldSectorPipeline);
        openglMatFXWorldSectorPipeline = nullptr;
    }
    if (openglMatFXAtomicPipeline) {
        _rxPipelineDestroy(openglMatFXAtomicPipeline);
        openglMatFXAtomicPipeline = nullptr;
    }
    return 1;
}

// 0x257874: pipeline at RpAtomic +0xA0 (TERAMATI).
RpAtomic* _rpMatFXPipelineAtomicSetup(RpAtomic* atomic) {
    At<RxPipeline*>(atomic, 0xA0) = openglMatFXAtomicPipeline;
    return atomic;
}

// 0x257884: pipeline at RpWorldSector +0xD8 (TERAMATI).
RpWorldSector* _rpMatFXPipelineWorldSectorSetup(
    RpWorldSector* worldSector) {
    At<RxPipeline*>(worldSector, 0xD8) =
        openglMatFXWorldSectorPipeline;
    return worldSector;
}

// 0x257894: tail call (TERAMATI).
RwTexture* _rpMatFXSetupBumpMapTexture(
    const RwTexture* baseTexture,
    const RwTexture* effectTexture) {
    return _rpMatFXTextureMaskCreate(baseTexture, effectTexture);
}

// 0x257898: arguments ignored (TERAMATI).
RwBool _rpMatFXSetupDualRenderState(MatFXDualData* /*dualData*/,
                                    RwRenderState /*nState*/) {
    return 1;
}

// 0x2578A0
RxPipeline* RpMatFXGetOpenGLPipeline(
    RpMatFXOpenGLPipeline openglPipeline) {
    switch (openglPipeline) {
    case rpMATFXOPENGLATOMICPIPELINE:
        return openglMatFXAtomicPipeline;
    case rpMATFXOPENGLWORLDSECTORPIPELINE:
        return openglMatFXWorldSectorPipeline;
    default:
        return nullptr;
    }
}

// 0x2578D0. object/type are unused (TERAMATI).
void _rpMatFXOpenGLAllInOneRenderCB(RwResEntry* repEntry,
                                    void* /*object*/,
                                    const uint8 /*type*/,
                                    const RwUInt32 flags) {
    RxOpenGLResEntryHeader* resEntryHeader =
        reinterpret_cast<RxOpenGLResEntryHeader*>(repEntry + 1);
    RxOpenGLMeshInstanceData* instanceData =
        reinterpret_cast<RxOpenGLMeshInstanceData*>(
            resEntryHeader + 1);
    RwUInt16 numMeshes = resEntryHeader->numMeshes;
    while (numMeshes != 0) {
        numMeshes--;
        RpMaterial* material = instanceData->material;
        const uint8 matAlpha = material->color.a;
        if (instanceData->vertexAlpha == 0 && matAlpha == 0xFF) {
            _rwOpenGLSetRenderState(kVertexAlphaEnable, nullptr);
        } else if (matAlpha == 0) {
            instanceData++;
            continue;
        } else {
            _rwOpenGLSetRenderState(kVertexAlphaEnable,
                                    reinterpret_cast<void*>(1));
        }
        if (_rwOpenGLLightingEnabled != 0) {
            _rwOpenGLLightsSetMaterialProperties(material, flags);
        } else {
            if (_rwOpenGLColorMaterialEnabled != 0) {
                emu_glDisable(0x0B57); // GL_COLOR_MATERIAL
                _rwOpenGLColorMaterialEnabled = 0;
            }
            if ((flags & 0x08) == 0)
                emu_glColor4fv(_rwOpenGLOpaqueBlack);
        }
        const rpMatFXMaterialData* matfxData =
            At<const rpMatFXMaterialData*>(
                material, MatFXMaterialDataOffset);
        const RpMatFXMaterialFlags effectType =
            matfxData ? matfxData->flags : rpMATFXEFFECTNULL;
        switch (effectType) {
        case rpMATFXEFFECTBUMPMAP:
            _rpMatFXOpenGLBumpMapRender(
                instanceData, material->texture, flags,
                &matfxData->data[0].data.bump, nullptr);
            break;
        case rpMATFXEFFECTENVMAP:
            _rpMatFXOpenGLEnvMapRender(
                instanceData, material->texture, flags,
                &matfxData->data[0].data.env);
            break;
        case rpMATFXEFFECTBUMPENVMAP:
            _rpMatFXOpenGLBumpMapRender(
                instanceData, material->texture, flags,
                &matfxData->data[0].data.bump,
                &matfxData->data[1].data.env);
            break;
        case rpMATFXEFFECTDUAL:
            _rpMatFXOpenGLDualRender(
                instanceData, material->texture, flags,
                &matfxData->data[0].data.dual);
            break;
        case rpMATFXEFFECTUVTRANSFORM:
            _rpMatFXOpenGLUVAnimRender(
                instanceData, material->texture, flags,
                &matfxData->data[0].data.uv);
            break;
        default:
            _rpMatFXOpenGLDefaultRender(instanceData,
                                        material->texture, flags);
            break;
        }
        instanceData++;
    }
}
