#pragma once

#include "../../core/Types.h"

// RpMatFX material-effects plugin — original
// RWMBR/SDK/plugin/matfx/rpmatfx.cpp (57 ledger functions,
// 0x259788..0x25B790), reimplemented in RpMatFx.cpp from the
// arm64 disassembly + DWARF of the locked target (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device (verified only by Farhan after a real-device test).
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Layouts (TERAMATI, DWARF effectPipes.h / effectPipesMBR.h):
// rpMatFXMaterialData is 0x58: MatFXEffectData data[2] (0x28
// each: union at 0x00, RpMatFXMaterialFlags flag at 0x20) and
// flags at 0x50. The material/atomic/world-sector plugin data
// lives at (char*)obj + <X>DataOffset (int32 globals set by
// RpMatFXPluginAttach); material data is a pointer to a
// free-list block, atomic/world-sector data is an int32 bool.
//
// Slot selection quirks (TERAMATI, kept as-is):
// - "Fast" accessors (bump/env frame+coef, dual texture get,
//   UV set, ...) pick slot (data[0].flag != type) ? 1 : 0 with
//   no check that slot 1 really holds that type and no null
//   data check: a material without the effect reads/writes
//   slot 1 blindly (and crashes if it has no data at all).
// - "Checked" accessors (env/dual texture set, dual blend
//   modes, UV get, ...) return nullptr when neither slot has
//   the type, and their callers then dereference it.
// - GetBumpMapBumpedTexture returns bump.texture (+0x08) and
//   GetBumpMapTexture returns bump.bumpTexture (+0x10): the
//   names are swapped relative to the DWARF field names.
// - Bump coef is stored negated (set/get/stream all negate).
// - MatFXClose destroys the material-data free list on every
//   close (even when numInstances stays > 0); only the
//   pipelines are gated on reaching zero.
//
// CONFLICTS / DEDUPE for the coordinator:
// - No canonical RenderWare header exists in the repo yet:
//   RwTexture/RwRaster are defined in Renderer/Sprite2d.h
//   (reused by RpMatFx.cpp and the test, not duplicated here;
//   this header only forward-declares them), RpMaterial /
//   RpAtomic layouts live in Renderer/CarFXRenderer.h and
//   Animation/RpAnimBlend.h, RwRenderState is also defined in
//   Renderer/PostEffects.h. Including those next to this
//   header is a redefinition until deduped. RpMaterial's
//   texture field (+0x00) is reached by byte offset in the
//   .cpp for that reason.
// - ModelInfo/VehicleModelInfo.h declares RpMatFXMaterial*
//   with int32 flags / non-const material where the real
//   signatures below use RpMatFXMaterialFlags / const; its
//   asm-label-free declarations mangle differently and must
//   be replaced by an include of this header.
// - tests/collision_stubs.cpp weak-stubs some of these names
//   unmangled; the strong definitions here win where linked.
//
// BELUM TERBUKTI: exact source spelling of the inlined helpers
// (slot selection, texture ref/destroy/store, name merge);
// RwModuleInfo member names; union member names in
// MatFXEffectData (offsets are TERAMATI); return types of the
// external RW calls are INFERENSI from usage/mangling.

struct RwTexture;       // RenderWare, Sprite2d.h
struct RwRaster;        // RenderWare, Sprite2d.h
struct RpMaterial;      // RenderWare, incomplete here
struct RpAtomic;        // RenderWare, incomplete here
struct RpWorldSector;   // RenderWare, incomplete here
struct RwFrame;         // RenderWare, incomplete here
struct RwStream;        // RenderWare, incomplete here
struct RwMatrixTag;     // RenderWare, incomplete here
struct RwTexDictionary; // RenderWare, incomplete here

using RwBool = int32; // RenderWare boolean (RpAnimBlend.h too)

// matfx.h:41 (DWARF values TERAMATI).
enum RpMatFXMaterialFlags : int32 {
    rpMATFXEFFECTNULL = 0,
    rpMATFXEFFECTBUMPMAP = 1,
    rpMATFXEFFECTENVMAP = 2,
    rpMATFXEFFECTBUMPENVMAP = 3,
    rpMATFXEFFECTDUAL = 4,
    rpMATFXEFFECTUVTRANSFORM = 5,
    rpMATFXEFFECTDUALUVTRANSFORM = 6,
    rpMATFXEFFECTMAX = 7,
    rpMATFXNUMEFFECTS = 6,
    rpMATFXFORCEENUMSIZEINT = 2147483647,
};

// baimmedi.h:257 (DWARF values TERAMATI).
enum RwBlendFunction : int32 {
    rwBLENDNABLEND = 0,
    rwBLENDZERO = 1,
    rwBLENDONE = 2,
    rwBLENDSRCCOLOR = 3,
    rwBLENDINVSRCCOLOR = 4,
    rwBLENDSRCALPHA = 5,
    rwBLENDINVSRCALPHA = 6,
    rwBLENDDESTALPHA = 7,
    rwBLENDINVDESTALPHA = 8,
    rwBLENDDESTCOLOR = 9,
    rwBLENDINVDESTCOLOR = 10,
    rwBLENDSRCALPHASAT = 11,
    rwBLENDFUNCTIONFORCEENUMSIZEINT = 2147483647,
};

// baimmedi.h RwRenderState (DWARF values TERAMATI; only the
// ones this TU passes are named, the rest is padding values).
enum RwRenderState : int32 {
    rwRENDERSTATENARENDERSTATE = 0,
    rwRENDERSTATETEXTURERASTER = 1,
    rwRENDERSTATETEXTUREADDRESS = 2,
    rwRENDERSTATESRCBLEND = 10,
    rwRENDERSTATEDESTBLEND = 11,
    rwRENDERSTATEFORCEENUMSIZEINT = 2147483647,
};

// bamemory.h:487 (DWARF size 0x38; field types INFERENSI,
// only the size and the static instance matter here).
struct RwFreeList {
    int32 entrySize;       // 0x00
    int32 entriesPerBlock; // 0x04
    int32 heapSize;        // 0x08
    int32 alignment;       // 0x0C
    void* blockList;       // 0x10
    uint8 pad18[0x20 - 0x18];
    int32 flags;           // 0x20
    uint8 pad24[0x38 - 0x24]; // link 0x28
};
VALIDATE_SIZE(RwFreeList, 0x38);
VALIDATE_OFFSET(RwFreeList, blockList, 0x10);
VALIDATE_OFFSET(RwFreeList, flags, 0x20);

// baimage.h RwImage (DWARF size 0x28; only stride/cpPixels
// are touched here, by _rpMatFXTextureMaskCreate's white fill).
struct RwImage {
    int32 flags;    // 0x00
    int32 width;    // 0x04
    int32 height;   // 0x08
    int32 depth;    // 0x0C
    int32 stride;   // 0x10
    uint8 pad14[4];
    uint8* cpPixels; // 0x18
    uint8* palette;  // 0x20
};
VALIDATE_SIZE(RwImage, 0x28);
VALIDATE_OFFSET(RwImage, stride, 0x10);
VALIDATE_OFFSET(RwImage, cpPixels, 0x18);

// baerr.h RwError (DWARF size 0x08).
struct RwError {
    int32 pluginID;  // 0x00
    int32 errorCode; // 0x04
};
VALIDATE_SIZE(RwError, 0x8);
VALIDATE_OFFSET(RwError, errorCode, 0x4);

// effectPipesMBR.h:48 (DWARF size 0x20).
struct MatFXBumpMapData {
    RwFrame* frame;        // 0x00
    RwTexture* texture;    // 0x08 (the masked/base texture)
    RwTexture* bumpTexture; // 0x10
    float coef;            // 0x18 (stored negated)
    float invBumpWidth;    // 0x1C
};
VALIDATE_SIZE(MatFXBumpMapData, 0x20);
VALIDATE_OFFSET(MatFXBumpMapData, texture, 0x8);
VALIDATE_OFFSET(MatFXBumpMapData, bumpTexture, 0x10);
VALIDATE_OFFSET(MatFXBumpMapData, coef, 0x18);
VALIDATE_OFFSET(MatFXBumpMapData, invBumpWidth, 0x1C);

// effectPipes.h:35 (DWARF size 0x18).
struct MatFXEnvMapData {
    RwFrame* frame;          // 0x00
    RwTexture* texture;      // 0x08
    float coef;              // 0x10
    RwBool useFrameBufferAlpha; // 0x14
};
VALIDATE_SIZE(MatFXEnvMapData, 0x18);
VALIDATE_OFFSET(MatFXEnvMapData, texture, 0x8);
VALIDATE_OFFSET(MatFXEnvMapData, coef, 0x10);
VALIDATE_OFFSET(MatFXEnvMapData, useFrameBufferAlpha, 0x14);

// effectPipesMBR.h:61 (DWARF size 0x10).
struct MatFXDualData {
    RwTexture* texture;          // 0x00
    RwBlendFunction srcBlendMode; // 0x08
    RwBlendFunction dstBlendMode; // 0x0C
};
VALIDATE_SIZE(MatFXDualData, 0x10);
VALIDATE_OFFSET(MatFXDualData, srcBlendMode, 0x8);
VALIDATE_OFFSET(MatFXDualData, dstBlendMode, 0xC);

// effectPipes.h:44 (DWARF size 0x10). RwMatrix in the DWARF
// spelling; the mangled name uses RwMatrixTag.
struct MatFXUVAnimData {
    RwMatrixTag* baseTransform; // 0x00
    RwMatrixTag* dualTransform; // 0x08
};
VALIDATE_SIZE(MatFXUVAnimData, 0x10);
VALIDATE_OFFSET(MatFXUVAnimData, dualTransform, 0x8);

// effectPipes.h MatFXEffectData (DWARF size 0x28): union
// `data` at 0x00 (member names INFERENSI), flag at 0x20.
struct MatFXEffectData {
    union {
        MatFXBumpMapData bump;
        MatFXEnvMapData env;
        MatFXDualData dual;
        MatFXUVAnimData uv;
    } data;                     // 0x00
    RpMatFXMaterialFlags flag;  // 0x20
    uint8 pad24[4];
};
VALIDATE_SIZE(MatFXEffectData, 0x28);
VALIDATE_OFFSET(MatFXEffectData, flag, 0x20);

// effectPipes.h:77 (DWARF size 0x58).
struct rpMatFXMaterialData {
    MatFXEffectData data[2];    // 0x00
    RpMatFXMaterialFlags flags; // 0x50
    uint8 pad54[4];
};
VALIDATE_SIZE(rpMatFXMaterialData, 0x58);
VALIDATE_OFFSET(rpMatFXMaterialData, flags, 0x50);

// matfx.h:61 RwMatFXInfo (DWARF size 0x10): RwModuleInfo
// Module at 0x00 (numInstances at +0x04, TERAMATI usage),
// RwFreeList* MaterialData at 0x08.
struct RwMatFXInfo {
    int32 moduleGlobalsOffset; // 0x00 (name INFERENSI)
    int32 numInstances;        // 0x04
    RwFreeList* MaterialData;  // 0x08
};
VALIDATE_SIZE(RwMatFXInfo, 0x10);
VALIDATE_OFFSET(RwMatFXInfo, numInstances, 0x4);
VALIDATE_OFFSET(RwMatFXInfo, MaterialData, 0x8);

// Globals (addresses TERAMATI via nm): MatFXInfo 0x894748,
// MatFXMaterialDataOffset 0x894740. The atomic/world-sector
// offsets and the free-list statics are file-static in the
// original and stay static in RpMatFx.cpp.
extern RwMatFXInfo MatFXInfo;
extern int32 MatFXMaterialDataOffset;

// ---- the 57 rpmatfx.cpp functions ---------------------------

void RpMatFXMaterialDataSetFreeListCreateParams(
    int32 blockSize, int32 numBlocksToPrealloc); // 0x259788
RwStream* _rpMatFXStreamWriteTexture(
    RwStream* stream, const RwTexture* texture); // 0x25979C
RwStream* _rpMatFXStreamReadTexture(
    RwStream* stream, RwTexture** texture); // 0x259800
int32 _rpMatFXStreamSizeTexture(
    const RwTexture* texture); // 0x2598A8
RwTexture* _rpMatFXTextureMaskCreate(
    const RwTexture* baseTexture,
    const RwTexture* maskTexture); // 0x2598CC
RwBool RpMatFXPluginAttach();      // 0x259BC0

RpAtomic* RpMatFXAtomicEnableEffects(RpAtomic* atomic); // 0x25AAE4
RwBool RpMatFXAtomicQueryEffects(RpAtomic* atomic);     // 0x25AB30
RpWorldSector* RpMatFXWorldSectorEnableEffects(
    RpWorldSector* worldSector); // 0x25AB40
RwBool RpMatFXWorldSectorQueryEffects(
    RpWorldSector* worldSector); // 0x25AB8C

RpMaterial* RpMatFXMaterialSetEffects(
    RpMaterial* material, RpMatFXMaterialFlags flags); // 0x25AB9C
RpMaterial* RpMatFXMaterialSetDualBlendModes(
    RpMaterial* material, RwBlendFunction srcBlendMode,
    RwBlendFunction dstBlendMode); // 0x25ADC8
RpMaterial* RpMatFXMaterialSetupBumpMap(
    RpMaterial* material, RwTexture* texture, RwFrame* frame,
    float coefficient); // 0x25AE48
RpMaterial* RpMatFXMaterialSetBumpMapTexture(
    RpMaterial* material, RwTexture* texture); // 0x25AED0
RpMaterial* RpMatFXMaterialSetBumpMapFrame(
    RpMaterial* material, RwFrame* frame); // 0x25B0EC
RpMaterial* RpMatFXMaterialSetBumpMapCoefficient(
    RpMaterial* material, float coefficient); // 0x25B118
RpMaterial* RpMatFXMaterialSetupEnvMap(
    RpMaterial* material, RwTexture* texture, RwFrame* frame,
    RwBool useFrameBufferAlpha, float coefficient); // 0x25B148
RpMaterial* RpMatFXMaterialSetEnvMapTexture(
    RpMaterial* material, RwTexture* texture); // 0x25B248
RpMaterial* RpMatFXMaterialSetEnvMapFrame(
    RpMaterial* material, RwFrame* frame); // 0x25B2D8
RpMaterial* RpMatFXMaterialSetEnvMapFrameBufferAlpha(
    RpMaterial* material, RwBool useFrameBufferAlpha); // 0x25B304
RpMaterial* RpMatFXMaterialSetEnvMapCoefficient(
    RpMaterial* material, float coefficient); // 0x25B330
RpMaterial* RpMatFXMaterialSetupDualTexture(
    RpMaterial* material, RwTexture* texture,
    RwBlendFunction srcBlendMode,
    RwBlendFunction dstBlendMode); // 0x25B35C
RpMaterial* RpMatFXMaterialSetDualTexture(
    RpMaterial* material, RwTexture* texture); // 0x25B44C

RpMatFXMaterialFlags RpMatFXMaterialGetEffects(
    const RpMaterial* material); // 0x25B4F4
RwTexture* RpMatFXMaterialGetBumpMapBumpedTexture(
    const RpMaterial* material); // 0x25B518 (returns +0x08)
RwTexture* RpMatFXMaterialGetBumpMapTexture(
    const RpMaterial* material); // 0x25B544 (returns +0x10)
RwFrame* RpMatFXMaterialGetBumpMapFrame(
    const RpMaterial* material); // 0x25B570
float RpMatFXMaterialGetBumpMapCoefficient(
    const RpMaterial* material); // 0x25B59C
RwTexture* RpMatFXMaterialGetEnvMapTexture(
    const RpMaterial* material); // 0x25B5CC
RwFrame* RpMatFXMaterialGetEnvMapFrame(
    const RpMaterial* material); // 0x25B5F8
RwBool RpMatFXMaterialGetEnvMapFrameBufferAlpha(
    const RpMaterial* material); // 0x25B624
float RpMatFXMaterialGetEnvMapCoefficient(
    const RpMaterial* material); // 0x25B650
RwTexture* RpMatFXMaterialGetDualTexture(
    const RpMaterial* material); // 0x25B67C
const RpMaterial* RpMatFXMaterialGetDualBlendModes(
    const RpMaterial* material, RwBlendFunction* srcBlendMode,
    RwBlendFunction* dstBlendMode); // 0x25B6A8
RpMaterial* RpMatFXMaterialSetUVTransformMatrices(
    RpMaterial* material, RwMatrixTag* baseTransform,
    RwMatrixTag* dualTransform); // 0x25B700
const RpMaterial* RpMatFXMaterialGetUVTransformMatrices(
    const RpMaterial* material, RwMatrixTag** baseTransform,
    RwMatrixTag** dualTransform); // 0x25B72C
