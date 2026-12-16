// CCustomCarPlateMgr bodies from the arm64 disassembly of the
// locked target, 0x6C863C..0x6C908C. See CustomCarPlateMgr.h
// for layout/conflict notes. Status: reversed, NOT verified.
#include "CustomCarPlateMgr.h"

#include "../Core/FileLoader.h" // CFileLoader::LoadLine (reversed)
#include "../Core/FileMgr.h"    // CFileMgr (reversed)

#include <cstdlib>  // rand, atoi
#include <cstring>  // memcpy, strcmp, strtok
#include <strings.h> // strcasecmp

RwTexture* CCustomCarPlateMgr::pCharsetTex;         // 0xCC7E90
RwTexture* CCustomCarPlateMgr::pPlatebackTexTab[3]; // 0xCC7E98
uint16* CCustomCarPlateMgr::pPalette1555Tab[3];     // 0xCC7EB0

namespace {

// File statics (names/types/addresses TERAMATI via DWARF+nm).
uint8* pLockedCharsetRaster;   // 0xCC7EC8
uint8 currentCarPlateDesign;   // 0xCC7ED0
RpMaterial* pPlateMaterial;    // 0xCC7ED8

// Glyph source offsets in the locked charset raster, indexed
// by (char - 0x20) for char in 0x20..0x7A. Two int64 tables
// in .rodata at 0x763540 / 0x763820 (TERAMATI contents; the
// split into X/Y components is INFERENSI — only their sum is
// used, at 0x6C8BCC). Out-of-range chars use offset 0x4800
// (TERAMATI 0x6C8BC8).
const int64 glyphOffsetX[91] = {
    0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0,
    0, 0, 64, 96, 0, 32, 64,
    96, 0, 32, 64, 96, 0, 0,
    0, 0, 0, 0, 0, 0, 32,
    64, 96, 0, 32, 64, 96, 0,
    32, 64, 96, 0, 32, 64, 96,
    0, 32, 64, 96, 0, 32, 64,
    96, 0, 32, 0, 0, 0, 0,
    0, 0, 0, 32, 64, 96, 0,
    32, 64, 96, 0, 32, 64, 96,
    0, 32, 64, 96, 0, 32, 64,
    96, 0, 32, 64, 96, 0, 32,
};
const int64 glyphOffsetY[91] = {
    18432, 18432, 18432, 18432, 18432, 18432, 18432,
    18432, 18432, 18432, 18432, 18432, 18432, 18432,
    18432, 18432, 12288, 12288, 14336, 14336, 14336,
    14336, 16384, 16384, 16384, 16384, 18432, 18432,
    18432, 18432, 18432, 18432, 18432, 0, 0,
    0, 0, 2048, 2048, 2048, 2048, 4096,
    4096, 4096, 4096, 6144, 6144, 6144, 6144,
    8192, 8192, 8192, 8192, 10240, 10240, 10240,
    10240, 12288, 12288, 18432, 18432, 18432, 18432,
    18432, 18432, 0, 0, 0, 0, 2048,
    2048, 2048, 2048, 4096, 4096, 4096, 4096,
    6144, 6144, 6144, 6144, 8192, 8192, 8192,
    8192, 10240, 10240, 10240, 10240, 12288, 12288,
};

} // namespace

// External dependencies reached via asm labels with the
// original mangled names (addresses TERAMATI via PLT
// relocations). CTxdStore is already reversed in this repo;
// its header clashes with the RwTexture layout used here,
// hence the labels. The RenderWare helpers are not reversed
// yet.
int32 CTxdStore_FindTxdSlot(const char* name)
    asm("_ZN9CTxdStore11FindTxdSlotEPKc"); // 0x6F8EA0
void CTxdStore_PushCurrentTxd()
    asm("_ZN9CTxdStore14PushCurrentTxdEv"); // 0x6F92A8
void CTxdStore_SetCurrentTxd(int32 slot, const char* dbname)
    asm("_ZN9CTxdStore13SetCurrentTxdEiPKc"); // 0x6F91EC
void CTxdStore_PopCurrentTxd()
    asm("_ZN9CTxdStore13PopCurrentTxdEv"); // 0x6F92D4
void CTxdStore_RemoveTxd(int32 slot)
    asm("_ZN9CTxdStore9RemoveTxdEi"); // 0x6F9130

RwTexture* RwTextureRead(const char* name, const char* maskName)
    asm("_Z13RwTextureReadPKcS0_"); // 0x2742C8
void RwTextureDestroy(RwTexture* texture)
    asm("_Z16RwTextureDestroyP9RwTexture"); // 0x273E2C
RwTexture* RwTextureCreate(RwRaster* raster)
    asm("_Z15RwTextureCreateP8RwRaster"); // 0x273F74
void RwTextureSetName(RwTexture* texture, const char* name)
    asm("_Z16RwTextureSetNameP9RwTexturePKc"); // 0x274000
RwRaster* RwRasterCreate(int32 width, int32 height, int32 depth,
                         int32 flags)
    asm("_Z14RwRasterCreateiiii"); // 0x272E34
void RwRasterDestroy(RwRaster* raster)
    asm("_Z15RwRasterDestroyP8RwRaster"); // 0x272B24
uint8* RwRasterLock(RwRaster* raster, uint8 mipLevel,
                    int32 lockMode)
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
void RpGeometryReplaceOldMaterialWithNewMaterial(
    RpGeometry* geometry, RpMaterial* oldMaterial,
    RpMaterial* newMaterial)
    asm("_Z43RpGeometryReplaceOldMaterialWithNewMaterialP10RpGeometryP10RpMaterialS2_"); // 0x6F5CDC

namespace {

// File-static callbacks of the original TU (ledger symbols,
// internal linkage in the original: _ZL...). Forward-declared
// so the Setup* bodies can pass them before their definitions
// below, matching the original order.
RpAtomic* SetCustomCarPlateCB(RpAtomic* atomic, void* data);
RpAtomic* SetCustomCarPlateAfterUpgradeCB(RpAtomic* atomic,
                                          void* data);
RpMaterial* SetCarPlateMatCB(RpMaterial* material, void* data);
RpMaterial* SetCarPlateMatAfterUpgradeCB(RpMaterial* material,
                                        void* data);

} // namespace

// 0x6C863C: loads platecharset + plateback1..3 from the
// "vehicle" TXD, then locks the charset raster (mode 2) for
// the lifetime of the manager. Quirks kept (TERAMATI): no null
// checks anywhere (a failed RwTextureRead is dereferenced at
// +0x60), the filterAddressing stores are 16-bit (0x3301 for
// the charset, 0x3302 for the platebacks) into the uint32
// field, and the return is just "lock succeeded".
bool8 CCustomCarPlateMgr::Initialise() {
    const int32 slot = CTxdStore_FindTxdSlot("vehicle");
    CTxdStore_PushCurrentTxd();
    CTxdStore_SetCurrentTxd(slot, nullptr);
    RwTexture* charset = RwTextureRead("platecharset", nullptr);
    { const uint16 filter = 0x3301;
      std::memcpy(&charset->filterAddressing, &filter, 2); }
    pCharsetTex = charset;
    RwTexture* plateback1 = RwTextureRead("plateback1", nullptr);
    { const uint16 filter = 0x3302;
      std::memcpy(&plateback1->filterAddressing, &filter, 2); }
    pPlatebackTexTab[0] = plateback1;
    RwTexture* plateback2 = RwTextureRead("plateback2", nullptr);
    { const uint16 filter = 0x3302;
      std::memcpy(&plateback2->filterAddressing, &filter, 2); }
    pPlatebackTexTab[1] = plateback2;
    RwTexture* plateback3 = RwTextureRead("plateback3", nullptr);
    { const uint16 filter = 0x3302;
      std::memcpy(&plateback3->filterAddressing, &filter, 2); }
    pPlatebackTexTab[2] = plateback3;
    CTxdStore_PopCurrentTxd();
    pLockedCharsetRaster = RwRasterLock(pCharsetTex->raster, 0, 2);
    return pLockedCharsetRaster != nullptr;
}

// 0x6C8720: fills text with LLDD groups separated by spaces.
// Quirks kept (TERAMATI): letters span only 23 values
// ('A'..'W') and digits only 9 ('0'..'8') because the scale
// constants are 23.0f/9.0f, the random source is
// (rand() & 0xFFFF) * (1/65536), no NUL terminator is ever
// written, and the loop condition (i + 8 < length, checked
// after writing 4 chars at i+4..i+7) writes past `length`
// when length % 4 == 1 and length > 4.
bool8 CCustomCarPlateMgr::GeneratePlateText(char* text,
                                            int32 length) {
    if (length < 4)
        return 0;
    auto letter = []() {
        return static_cast<char>(
            'A' + static_cast<int32>(
                      static_cast<float>(rand() & 0xFFFF) *
                      0.0000152587890625f * 23.0f));
    };
    auto digit = []() {
        return static_cast<char>(
            '0' + static_cast<int32>(
                      static_cast<float>(rand() & 0xFFFF) *
                      0.0000152587890625f * 9.0f));
    };
    text[0] = letter();
    text[1] = letter();
    text[2] = digit();
    text[3] = digit();
    if (length == 4)
        return 1;
    int32 i = 0;
    do {
        text[i + 4] = ' ';
        text[i + 5] = digit();
        text[i + 6] = letter();
        text[i + 7] = letter();
        i += 4;
    } while (i + 4 < length); // original compares (i-4)+8 < length
    return 1;
}

// 0x6C8890: unlocks/destroys the charset and plateback
// textures (nulling each slot), then removes the "vehicle"
// TXD slot if it still exists (TERAMATI). The unlock runs
// whenever pCharsetTex is set, even if the lock had failed
// (quirk).
void CCustomCarPlateMgr::Shutdown() {
    if (pCharsetTex) {
        RwRasterUnlock(pCharsetTex->raster);
        pLockedCharsetRaster = nullptr;
        RwTextureDestroy(pCharsetTex);
        pCharsetTex = nullptr;
    }
    for (RwTexture*& texture : pPlatebackTexTab) {
        if (texture) {
            RwTextureDestroy(texture);
            texture = nullptr;
        }
    }
    const int32 slot = CTxdStore_FindTxdSlot("vehicle");
    if (slot != -1)
        CTxdStore_RemoveTxd(slot);
}

// 0x6C892C: stashes the design, clears the found-material
// slot, walks every atomic/material; SetCarPlateMatCB fills
// pPlateMaterial when it replaces a "carplate" material.
// Returns that material (or null). TERAMATI.
RpMaterial* CCustomCarPlateMgr::SetupClump(RpClump* clump,
                                           char* text,
                                           uint8 design) {
    currentCarPlateDesign = design;
    pPlateMaterial = nullptr;
    RpClumpForAllAtomics(clump, SetCustomCarPlateCB, text);
    return pPlateMaterial;
}

namespace {

// 0x6C896C: data (the plate text) is forwarded untouched.
RpAtomic* SetCustomCarPlateCB(RpAtomic* atomic, void* data) {
    RpGeometryForAllMaterials(atomic->geometry, SetCarPlateMatCB,
                              data);
    return atomic;
}

} // namespace

// 0x6C89A4: null material is the only rejection (clump is not
// checked, quirk); the upgrade walk then swaps every
// "carplate" material for `material`. TERAMATI.
bool8 CCustomCarPlateMgr::SetupClumpAfterVehicleUpgrade(
    RpClump* clump, RpMaterial* material, uint8 design) {
    if (!material)
        return 0;
    pPlateMaterial = material;
    currentCarPlateDesign = design;
    RpClumpForAllAtomics(clump, SetCustomCarPlateAfterUpgradeCB,
                         nullptr);
    return 1;
}

namespace {

// 0x6C89E4: data is ignored; the geometry itself is passed as
// the material callback's data (TERAMATI 0x6C8A00), which is
// what RpGeometryReplaceOldMaterialWithNewMaterial needs.
RpAtomic* SetCustomCarPlateAfterUpgradeCB(RpAtomic* atomic,
                                          void* /*data*/) {
    RpGeometry* geometry = atomic->geometry;
    RpGeometryForAllMaterials(geometry,
                              SetCarPlateMatAfterUpgradeCB,
                              geometry);
    return atomic;
}

} // namespace

// 0x6C8A18: design 0xFF means "from the map region"
// (GetMapRegionPlateDesign inlined, TERAMATI); any other
// design indexes pPlatebackTexTab unchecked, so design > 2
// reads out of bounds (quirk kept).
RpMaterial* CCustomCarPlateMgr::SetupMaterialPlatebackTexture(
    RpMaterial* material, uint8 design) {
    if (design == 0xFF)
        design = GetMapRegionPlateDesign();
    RpMaterialSetTexture(material, pPlatebackTexTab[design]);
    return material;
}

// 0x6C8A8C: WeatherRegion 1->2, 2->0, 3->1, 4->1, anything
// else (including 0) -> 0. The original shifts the packed
// constant 0x01010002 right by (region-1)*8 and relies on the
// uint8 return truncation (TERAMATI).
uint8 CCustomCarPlateMgr::GetMapRegionPlateDesign() {
    const int32 region = CWeather::WeatherRegion - 1;
    if (static_cast<uint32>(region) > 3)
        return 0;
    return static_cast<uint8>(0x01010002u >> (region * 8));
}

// 0x6C8AC0: null material or failed texture creation returns
// null; on success the texture is set on the material and the
// caller's reference destroyed (TERAMATI).
RpMaterial* CCustomCarPlateMgr::SetupMaterialPlateTexture(
    RpMaterial* material, char* text, uint8 design) {
    if (!material)
        return nullptr;
    RwTexture* texture = CreatePlateTexture(text, design);
    if (!texture)
        return nullptr;
    RpMaterialSetTexture(material, texture);
    RwTextureDestroy(texture);
    return material;
}

// 0x6C8B14: renders 8 glyphs of `text` into a fresh 64x16
// raster by copying 32x16-byte blocks out of the locked
// charset raster. Quirks kept (TERAMATI): `design` is never
// read; pCharsetTex is dereferenced unchecked; on the
// locked-null / zero-stride paths the destination raster is
// destroyed without being unlocked first; exactly 8 chars are
// read from `text` (no length/NUL check); chars outside
// 0x20..0x7A fall back to glyph offset 0x4800; row advance
// uses each raster's stride field, not its width; the
// privateFlags 0x200 bit is set after unlocking; a failed
// RwTextureCreate leaks the raster; the filterAddressing
// store is a single byte (1).
RwTexture* CCustomCarPlateMgr::CreatePlateTexture(char* text,
                                                  uint8 /*design*/) {
    RwRaster* raster = RwRasterCreate(64, 16, 32, 0x1504);
    if (!raster)
        return nullptr;
    RwRaster* charsetRaster = pCharsetTex->raster;
    if (!charsetRaster) {
        RwRasterDestroy(raster);
        return nullptr;
    }
    uint8* pixels = RwRasterLock(raster, 0, 5);
    if (!pixels || !pLockedCharsetRaster ||
        charsetRaster->stride == 0 || raster->stride == 0) {
        RwRasterDestroy(raster);
        return nullptr;
    }
    for (int32 i = 0; i < 8; i++) {
        const uint32 c =
            static_cast<uint8>(text[i]) - 0x20u;
        const int64 offset =
            c <= 0x5A ? glyphOffsetX[c] + glyphOffsetY[c] : 0x4800;
        const uint8* src = pLockedCharsetRaster + offset;
        uint8* dst = pixels + i * 0x20;
        for (int32 row = 0; row < 16; row++) {
            for (int32 byte = 0; byte < 32; byte++)
                dst[byte] = src[byte];
            src += charsetRaster->stride;
            dst += raster->stride;
        }
    }
    RwRasterUnlock(raster);
    raster->privateFlags |= 0x200;
    RwTexture* texture = RwTextureCreate(raster);
    if (!texture)
        return nullptr;
    RwTextureSetName(texture, text);
    { const uint8 filter = 1;
      std::memcpy(&texture->filterAddressing, &filter, 1); }
    return texture;
}

// 0x6C8D58: parses "r g b" lines from DATA/<name> into buf as
// uint32s r | g<<8 | b<<16 | 0x80000000. Quirks kept
// (TERAMATI): the two int32 parameters are never read; the
// file handle is never null-checked; a line with fewer than 3
// tokens returns 0 WITHOUT closing the file; extra tokens are
// consumed but ignored; each component is
// min(atoi(token) & 0xFFFF, 0xFF) so negatives become 0xFF;
// ';' comment lines are skipped but the terminator must match
// ";the end" exactly (strcmp, checked before the ';' test);
// EOF or ";the end" closes the file and returns 1. There is
// no bound on the number of entries written to buf.
bool8 CCustomCarPlateMgr::LoadPlatecharsetDat(const char* name,
                                              uint8* buf,
                                              int32 /*unused1*/,
                                              int32 /*unused2*/) {
    CFileMgr::SetDir("DATA");
    const unsigned long long file = CFileMgr::OpenFile(name, "r");
    CFileMgr::SetDir("");
    uint32 index = 0;
    for (;;) {
        char* line = CFileLoader::LoadLine(file);
        if (!line)
            break;
        if (std::strcmp(line, ";the end") == 0)
            break;
        if (line[0] == ';')
            continue;
        uint32 component[3] = {0, 0, 0};
        int32 count = 0;
        char* token = std::strtok(line, " \t");
        // Do-while: the original dereferences the first token
        // unchecked, so a blank line reaches atoi(nullptr)
        // (quirk kept, TERAMATI 0x6C8E34).
        do {
            if (count < 3) {
                const uint32 value =
                    static_cast<uint32>(std::atoi(token)) & 0xFFFF;
                component[count] = value < 0xFF ? value : 0xFF;
            }
            token = std::strtok(nullptr, " \t");
            count++;
        } while (token);
        if (count < 3)
            return 0; // file left open (quirk)
        const uint32 packed = component[0] | (component[1] << 8) |
                              (component[2] << 16) | 0x80000000u;
        reinterpret_cast<uint32*>(buf)[index++] = packed;
    }
    CFileMgr::CloseFile(file);
    return 1;
}

namespace {

// 0x6C8ECC: data is the plate text. "carplate" materials get
// a freshly created plate texture (and are remembered in
// pPlateMaterial); "carpback" materials get the plateback
// texture for currentCarPlateDesign (0xFF = map region,
// unchecked index otherwise). Name compares are strcasecmp
// with the literal first (TERAMATI argument order).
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
        uint8 design = currentCarPlateDesign;
        if (design == 0xFF)
            design = CCustomCarPlateMgr::GetMapRegionPlateDesign();
        RpMaterialSetTexture(
            material,
            CCustomCarPlateMgr::pPlatebackTexTab[design]);
    }
    return material;
}

// 0x6C8FBC: data is the RpGeometry (see
// SetCustomCarPlateAfterUpgradeCB). "carplate" materials are
// replaced wholesale by pPlateMaterial; "carpback" handling
// matches SetCarPlateMatCB. TERAMATI.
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
        uint8 design = currentCarPlateDesign;
        if (design == 0xFF)
            design = CCustomCarPlateMgr::GetMapRegionPlateDesign();
        RpMaterialSetTexture(
            material,
            CCustomCarPlateMgr::pPlatebackTexTab[design]);
    }
    return material;
}

} // namespace
