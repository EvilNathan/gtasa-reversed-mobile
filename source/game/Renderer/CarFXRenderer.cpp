// CCarFXRenderer bodies from the arm64 disassembly of the
// locked target, 0x38B080..0x38B4F4. See CarFXRenderer.h for
// layout/conflict notes. Status: reversed, NOT verified.
#include "CarFXRenderer.h"

RwTexture* CCarFXRenderer::ms_aDirtTextures[16]; // 0x8EAB48

// External dependencies reached via asm labels with the
// original mangled names (addresses TERAMATI via PLT/GOT
// relocations). CTxdStore/CClothesBuilder are already reversed
// in this repo; their headers clash with the layouts in
// CarFXRenderer.h, hence the labels. The RenderWare helpers
// and GetPipelineID are not reversed yet.
int32 CTxdStore_FindTxdSlot(const char* name)
    asm("_ZN9CTxdStore11FindTxdSlotEPKc"); // 0x6F8EA0
void CTxdStore_PushCurrentTxd()
    asm("_ZN9CTxdStore14PushCurrentTxdEv"); // 0x6F92A8
void CTxdStore_SetCurrentTxd(int32 slot, const char* dbname)
    asm("_ZN9CTxdStore13SetCurrentTxdEiPKc"); // 0x6F91EC
void CTxdStore_PopCurrentTxd()
    asm("_ZN9CTxdStore13PopCurrentTxdEv"); // 0x6F92D4
RwTexture* CClothesBuilder_CopyTexture(RwTexture* texture)
    asm("_ZN15CClothesBuilder11CopyTextureEP9RwTexture"); // 0x543950

RwTexture* RwTextureRead(const char* name, const char* maskName)
    asm("_Z13RwTextureReadPKcS0_"); // 0x2742C8
void RwTextureDestroy(RwTexture* texture)
    asm("_Z16RwTextureDestroyP9RwTexture"); // 0x273E2C
void RwTextureSetName(RwTexture* texture, const char* name)
    asm("_Z16RwTextureSetNameP9RwTexturePKc"); // 0x274000
uint8* RwRasterLock(RwRaster* raster, uint8 mipLevel, int32 lockMode)
    asm("_Z12RwRasterLockP8RwRasterhi"); // 0x272F18
void RwRasterUnlock(RwRaster* raster)
    asm("_Z14RwRasterUnlockP8RwRaster"); // 0x272954
RpMaterial* RpMaterialSetTexture(RpMaterial* material,
                                 RwTexture* texture)
    asm("_Z20RpMaterialSetTextureP10RpMaterialP9RwTexture"); // 0x2BE620
RpGeometry* RpGeometryForAllMaterials(
    RpGeometry* geometry,
    RpMaterial* (*callback)(RpMaterial*, void*), void* data)
    asm("_Z25RpGeometryForAllMaterialsP10RpGeometryPFP10RpMaterialS2_PvES3_"); // 0x2BCE78
RpClump* RpClumpForAllAtomics(RpClump* clump,
                              RpAtomic* (*callback)(RpAtomic*, void*),
                              void* data)
    asm("_Z20RpClumpForAllAtomicsP7RpClumpPFP8RpAtomicS2_PvES3_"); // 0x2BA020
int32 GetPipelineID(RpAtomic* atomic)
    asm("_Z13GetPipelineIDP8RpAtomic"); // 0x574380

extern void* RwEngineInstance asm("RwEngineInstance"); // 0x89A358

namespace {

// File-static callback of the original TU at 0x38B210 (not a
// ledger symbol): bare tail-call to CustomPipeAtomicSetup,
// data ignored (TERAMATI).
RpAtomic* customCarPipelineSetupAtomicCB(RpAtomic* atomic, void*) {
    return CCustomCarEnvMapPipeline::CustomPipeAtomicSetup(atomic);
}

} // namespace

// 0x38B080: bool-ifies CreatePipe's RwBool (TERAMATI).
bool CCarFXRenderer::Initialise() {
    return CCustomCarEnvMapPipeline::CreatePipe() != 0;
}

// 0x38B09C: destroys each non-null dirt texture and nulls the
// slot, then tail-calls DestroyPipe (TERAMATI).
void CCarFXRenderer::Shutdown() {
    for (RwTexture*& texture : ms_aDirtTextures) {
        if (texture) {
            RwTextureDestroy(texture);
            texture = nullptr;
        }
    }
    CCustomCarEnvMapPipeline::DestroyPipe();
}

// 0x38B1BC
bool CCarFXRenderer::RegisterPlugins() {
    return CCustomCarEnvMapPipeline::RegisterPlugin() != 0;
}

// 0x38B1D8: tail-call; the pipeline body is empty (TERAMATI).
void CCarFXRenderer::PreRenderUpdate() {
    CCustomCarEnvMapPipeline::PreRenderUpdate();
}

// 0x38B1DC: tail-call; the returned atomic is dropped
// (TERAMATI, matches the void spelling in ClumpModelInfo.h).
void CCarFXRenderer::CustomCarPipeAtomicSetup(RpAtomic* atomic) {
    CCustomCarEnvMapPipeline::CustomPipeAtomicSetup(atomic);
}

// 0x38B1E0
RpClump* CCarFXRenderer::CustomCarPipeClumpSetup(RpClump* clump) {
    RpClumpForAllAtomics(clump, customCarPipelineSetupAtomicCB,
                         nullptr);
    return clump;
}

// 0x38B214: data ignored (TERAMATI).
RpAtomic* CCarFXRenderer::SetCustomFXAtomicRenderPipelinesVMICB(
    RpAtomic* atomic, void*) {
    CCustomCarEnvMapPipeline::CustomPipeAtomicSetup(atomic);
    return atomic;
}

// 0x38B238: 0x53F2009A is the custom-car pipeline id
// (TERAMATI constant; INFERENSI it is the env-map pipe id,
// cf. plugin id 0x253F2FC in CustomCarEnvMapPipeline.h).
bool CCarFXRenderer::IsCCPCPipelineAttached(RpAtomic* atomic) {
    return GetPipelineID(atomic) == 0x53F2009A;
}

// 0x38B25C / 0x38B26C: direct access to the pipeline static
// (TERAMATI GOT 0x84FCA0 -> 0x85EBCC).
void CCarFXRenderer::SetFxEnvMapLightMult(float mult) {
    CCustomCarEnvMapPipeline::m_EnvMapLightingMult = mult;
}

float CCarFXRenderer::GetFxEnvMapLightMult() {
    return CCustomCarEnvMapPipeline::m_EnvMapLightingMult;
}

// 0x38B27C: builds the 16 dirt levels from "vehiclegrunge256"
// in the "vehicle" TXD. Quirks kept (all TERAMATI): no null
// checks anywhere, the source texture is never destroyed, the
// filter byte is set on the source only (before copying, so
// whether copies inherit it is CopyTexture's business), rows
// are assumed width*4 bytes (raster stride never read), the
// alpha byte of each pixel is left untouched, and the return
// is unconditionally true.
bool CCarFXRenderer::InitialiseDirtTexture() {
    const int32 slot = CTxdStore_FindTxdSlot("vehicle");
    CTxdStore_PushCurrentTxd();
    CTxdStore_SetCurrentTxd(slot, nullptr);
    RwTexture* source = RwTextureRead("vehiclegrunge256", nullptr);
    // Byte store into the uint32 field (quirk).
    *reinterpret_cast<uint8*>(&source->filterAddressing) = 2;
    const int32 width = source->raster->width;
    const int32 height = source->raster->height;
    for (int32 level = 0; level < 16; level++) {
        RwTexture* copy = CClothesBuilder_CopyTexture(source);
        ms_aDirtTextures[level] = copy;
        RwTextureSetName(copy, "vehiclegrunge256");
        uint8* pixels = RwRasterLock(copy->raster, 0, 3);
        if (height >= 1) {
            // ((16-level)*255)>>4, TERAMATI 0x38B32C..0x38B33C.
            const int32 add = ((16 - level) * 255) >> 4;
            for (int32 y = 0; y < height; y++) {
                uint8* row = pixels + y * width * 4;
                if (width >= 1) {
                    for (int32 x = 0; x < width; x++) {
                        for (int32 c = 0; c < 3; c++) {
                            uint8& byte = row[x * 4 + c];
                            // Signed truncating /16 (TERAMATI
                            // mul + bias-if-negative + lsr 4).
                            byte = static_cast<uint8>(
                                add + level * byte / 16);
                        }
                    }
                }
            }
        }
        RwRasterUnlock(copy->raster);
    }
    CTxdStore_PopCurrentTxd();
    return true;
}

// 0x38B408: data is the dirt level as a bare integer in the
// pointer slot (TERAMATI uxtw load), no bounds check (quirk).
// The name compare goes through the function pointer at
// RwEngineInstance+0x210 (TERAMATI); strcmp semantics
// INFERENSI (same pattern as VehicleModelInfo.cpp).
RpMaterial* CCarFXRenderer::MaterialRemapDirtCB(
    RpMaterial* material, void* data) {
    RwTexture* texture = material->texture;
    if (texture) {
        using Compare = int32 (*)(const char*, const char*);
        Compare compare = *reinterpret_cast<Compare*>(
            static_cast<char*>(RwEngineInstance) + 0x210);
        if (compare(texture->name, "vehiclegrunge256") == 0) {
            const uint32 level =
                static_cast<uint32>(reinterpret_cast<uintptr_t>(data));
            RpMaterialSetTexture(material, ms_aDirtTextures[level]);
        }
    }
    return material;
}

// 0x38B46C: callback pointer loaded from the GOT slot of
// MaterialRemapDirtCB itself (TERAMATI 0x84BED8).
RpAtomic* CCarFXRenderer::AtomicRemapDirtCB(RpAtomic* atomic,
                                            void* data) {
    RpGeometryForAllMaterials(atomic->geometry, MaterialRemapDirtCB,
                              data);
    return atomic;
}

// 0x38B4A4: dirtLevel indexes ms_aDirtTextures unchecked
// (quirk); null dirt materials are skipped (TERAMATI).
void CCarFXRenderer::RemapDirt(CVehicleModelInfo* modelInfo,
                               uint32 dirtLevel) {
    auto* dirt = reinterpret_cast<VehicleDirtMaterials*>(modelInfo);
    for (RpMaterial* material : dirt->m_aDirtMaterials) {
        if (material)
            RpMaterialSetTexture(material,
                                 ms_aDirtTextures[dirtLevel]);
    }
}
