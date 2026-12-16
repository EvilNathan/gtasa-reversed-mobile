#pragma once

#include "MultiTexEffect.h" // canonical RwPlatformID/RpMTEffect/
// RwModuleInfo/_rpMultiTextureModule + RpMatFx.h RwBool/RwError

// RpMultiTexture material plugin — original
// RWMBR/SDK/plugin/matfx/multiTex.cpp (21 ledger functions,
// 0x257B14..0x258574), reimplemented in MultiTex.cpp from
// the arm64 disassembly + DWARF of the locked target
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device (verified only by Farhan after a
// real-device test). Claims are TERAMATI (DWARF/disassembly
// of the locked build) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Layouts (TERAMATI, DWARF multiTex.h): rpMultiTextureRegEntry
// 0x10 {platformID 0x00, pluginID 0x04, materialOffset 0x08,
// extensionSize 0x0C}; RpMultiTexture 0x68 {regEntry 0x00,
// numTextures 0x08, textures[8] 0x10, coordMap[8] 0x50,
// effect 0x58, extension 0x60}. The allocation is
// 0x68+extensionSize with extension pointing just past the
// struct (or null when extensionSize is 0). RegEntries[9]
// (0x894534) is indexed by platformID with no bounds check
// everywhere (quirk: platform IDs 9..13 overrun into
// _rpMultiTextureModule at 0x8945C4 and beyond; the stream
// header's platform byte indexes it too).
//
// Quirks (TERAMATI, kept as-is):
// - Accessors never bounds-check the texture index or
//   numTextures (textures/coordMap hold 8; stream read
//   reads numTextures coord bytes straight into coordMap).
// - Copy with a null source leaves the destination slot
//   untouched; alloc failure in Copy/StreamRead also
//   leaves the slot untouched, but Create stores the null.
// - Register stores materialOffset before the stream
//   registration can fail, leaving a half-registered entry
//   (pluginID still 0, so Get/Query report unregistered).
// - Open increments numInstances before _rpMTEffectOpen
//   (result ignored); Close calls _rpMTEffectClose first,
//   then decrements. Neither gates on the count.
// - StreamWrite ignores _rpMatFXStreamWriteTexture
//   failures; StreamRead's effect path AddRefs then
//   Destroys the found/created effect (net refcount of
//   the stored effect unchanged from the find).
// - Get/Query test pluginID != 0, not platformID.
//
// CONFLICTS / DEDUPE for the coordinator:
// - RwTexture layout comes via MultiTexEffect.h ->
//   Peds/ClothesBuilder.h (Sprite2d.h duplicates it, so
//   including both is a redefinition); RpMaterial stays
//   incomplete (RpMatFx.h), plugin data reached by offset.
// - tests/collision_stubs.cpp may weak-stub some of these
//   names; the strong definitions here win where linked.
//
// BELUM TERBUKTI: exact source spelling of the inlined
// MultiTextureDestroy/Create helpers (DWARF names
// MultiTextureDestroy/MultiTextureExt seen inlined);
// return types of external RW calls are INFERENSI from
// usage/mangling; chunk/version semantics of the stream
// header beyond the bytes written.

// multiTex.h:32 (DWARF size 0x10).
struct rpMultiTextureRegEntry {
    RwPlatformID platformID; // 0x00
    uint32 pluginID;         // 0x04
    uint32 materialOffset;   // 0x08
    uint32 extensionSize;    // 0x0C
};
VALIDATE_SIZE(rpMultiTextureRegEntry, 0x10);
VALIDATE_OFFSET(rpMultiTextureRegEntry, pluginID, 0x4);
VALIDATE_OFFSET(rpMultiTextureRegEntry, materialOffset, 0x8);
VALIDATE_OFFSET(rpMultiTextureRegEntry, extensionSize, 0xC);

// multiTex.h:43 (DWARF size 0x68).
struct RpMultiTexture {
    rpMultiTextureRegEntry* regEntry; // 0x00
    uint32 numTextures;               // 0x08
    uint8 pad0C[4];
    RwTexture* textures[8]; // 0x10
    uint8 coordMap[8];      // 0x50
    RpMTEffect* effect;     // 0x58
    void* extension;        // 0x60
};
VALIDATE_SIZE(RpMultiTexture, 0x68);
VALIDATE_OFFSET(RpMultiTexture, numTextures, 0x8);
VALIDATE_OFFSET(RpMultiTexture, textures, 0x10);
VALIDATE_OFFSET(RpMultiTexture, coordMap, 0x50);
VALIDATE_OFFSET(RpMultiTexture, effect, 0x58);
VALIDATE_OFFSET(RpMultiTexture, extension, 0x60);

// Globals (addresses TERAMATI): RegEntries 0x894534,
// _rpMultiTextureModule 0x8945C4 (declared in
// MultiTexEffect.h, defined in MultiTex.cpp).
extern rpMultiTextureRegEntry RegEntries[9] asm("RegEntries");

// ---- the 21 multiTex.cpp functions --------------------------
// (8 file-static plugin callbacks live in MultiTex.cpp.)

RwBool _rpMultiTexturePluginAttach(); // 0x257B14
RwBool _rpMaterialRegisterMultiTexturePlugin( // 0x257BE0
    RwPlatformID platformID, uint32 pluginID,
    uint32 extensionSize);

uint32 RpMultiTextureGetNumTextures( // 0x258288
    const RpMultiTexture* multiTexture);
RpMultiTexture* RpMultiTextureSetEffect( // 0x258290
    RpMultiTexture* multiTexture, RpMTEffect* effect);
RpMTEffect* RpMultiTextureGetEffect( // 0x2582D0
    const RpMultiTexture* multiTexture);
RpMultiTexture* RpMultiTextureSetTexture( // 0x2582D8
    RpMultiTexture* multiTexture, uint32 index,
    RwTexture* texture);
RwTexture* RpMultiTextureGetTexture( // 0x258328
    const RpMultiTexture* multiTexture, uint32 index);
RpMultiTexture* RpMultiTextureSetCoords( // 0x258334
    RpMultiTexture* multiTexture, uint32 index,
    uint32 coords);
uint32 RpMultiTextureGetCoords( // 0x258340
    const RpMultiTexture* multiTexture, uint32 index);

RpMaterial* RpMaterialCreateMultiTexture( // 0x25834C
    RpMaterial* material, RwPlatformID platformID,
    uint32 numTextures);
RpMaterial* RpMaterialDestroyMultiTexture( // 0x258484
    RpMaterial* material, RwPlatformID platformID);
RpMultiTexture* RpMaterialGetMultiTexture( // 0x258528
    const RpMaterial* material, RwPlatformID platformID);
RwBool RpMaterialQueryMultiTexturePlatform( // 0x258558
    RwPlatformID platformID);
