// Bodies for CustomCarPlateMgrFree.h; see there for
// addresses, layout and quirks. Status: reversed, NOT
// verified on device.
#include "CustomCarPlateMgrFree.h"

#include <strings.h> // strcasecmp

// Shared file statics (original _ZL symbols, BSS).
uint8 currentCarPlateDesign;   // 0xCC7ED0
RpMaterial* pPlateMaterial;    // 0xCC7ED8

// External dependencies via asm labels with the original
// mangled names (PLT targets TERAMATI in the disassembly;
// same declarations as CustomCarPlateMgr.cpp, dedupe at
// integration). CreatePlateTexture is called directly
// (0x6C8F68) through the canonical class header.
RpGeometry* RpGeometryForAllMaterials(
    RpGeometry* geometry,
    RpMaterial* (*callback)(RpMaterial*, void*), void* data)
    asm("_Z25RpGeometryForAllMaterialsP10RpGeometryPFP10RpMaterialS2_PvES3_");
RpMaterial* RpMaterialSetTexture(RpMaterial* material,
                                 RwTexture* texture)
    asm("_Z20RpMaterialSetTextureP10RpMaterialP9RwTexture");
void RwTextureDestroy(RwTexture* texture)
    asm("_Z16RwTextureDestroyP9RwTexture");
void RpGeometryReplaceOldMaterialWithNewMaterial(
    RpGeometry* geometry, RpMaterial* oldMaterial,
    RpMaterial* newMaterial)
    asm("_Z43RpGeometryReplaceOldMaterialWithNewMaterialP10RpGeometryP10RpMaterialS2_");

namespace {

// Inlined GetMapRegionPlateDesign + unchecked plateback
// lookup, shared by both material callbacks (TERAMATI
// 0x6C8F18..0x6C8FA4 and 0x6C9008..0x6C9074: identical
// sequences). design 0xFF -> map region; the packed
// constant shift relies on the uint8 truncation.
void SetPlatebackTexture(RpMaterial* material) {
    uint32 design = currentCarPlateDesign;
    if (design == 0xFF) {
        const int32 region = CWeather::WeatherRegion - 1;
        design = static_cast<uint32>(region) > 3
                     ? 0
                     : (0x01010002u >> (region * 8)) & 0xFF;
    }
    RpMaterialSetTexture(
        material, CCustomCarPlateMgr::pPlatebackTexTab[design]);
}

} // namespace

// 0x6C896C
RpAtomic* SetCustomCarPlateCB(RpAtomic* atomic, void* data) {
    RpGeometryForAllMaterials(atomic->geometry, SetCarPlateMatCB,
                              data);
    return atomic;
}

// 0x6C89E4: data ignored, geometry passed as callback data.
RpAtomic* SetCustomCarPlateAfterUpgradeCB(RpAtomic* atomic,
                                          void* /*data*/) {
    RpGeometry* geometry = atomic->geometry;
    RpGeometryForAllMaterials(geometry,
                              SetCarPlateMatAfterUpgradeCB,
                              geometry);
    return atomic;
}

// 0x6C8ECC
RpMaterial* SetCarPlateMatCB(RpMaterial* material, void* data) {
    RwTexture* texture = material->texture;
    if (!texture)
        return material;
    if (strcasecmp("carplate", texture->name) == 0) {
        pPlateMaterial = material;
        RwTexture* plate = CCustomCarPlateMgr::CreatePlateTexture(
            static_cast<char*>(data), currentCarPlateDesign);
        if (plate) {
            RpMaterialSetTexture(material, plate);
            RwTextureDestroy(plate);
        }
    } else if (strcasecmp("carpback", texture->name) == 0) {
        SetPlatebackTexture(material);
    }
    return material;
}

// 0x6C8FBC
RpMaterial* SetCarPlateMatAfterUpgradeCB(RpMaterial* material,
                                         void* data) {
    RwTexture* texture = material->texture;
    if (!texture)
        return material;
    if (strcasecmp("carplate", texture->name) == 0) {
        RpGeometryReplaceOldMaterialWithNewMaterial(
            static_cast<RpGeometry*>(data), material,
            pPlateMaterial);
    } else if (strcasecmp("carpback", texture->name) == 0) {
        SetPlatebackTexture(material);
    }
    return material;
}
