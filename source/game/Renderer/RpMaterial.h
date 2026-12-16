#pragma once

#include "RwWorldObj.h" // canonical RpMaterial (0x28, via
                        // Peds/ClothesBuilder.h) / RwTexture /
                        // RwRGBA / RwBool / RwModuleInfo /
                        // RwFreeList / RwError layouts, reused

// RpMaterial — original RWMBR/SDK/world/bamateri.cpp
// (bamateri.h). All 18 ledger symbols of that TU
// (0x2BE3E4..0x2BECC0) reimplemented in RpMaterial.cpp from
// the arm64 disassembly/DWARF of the locked target
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device (verified only by Farhan after a
// real-device test). Claims are TERAMATI (DWARF/disassembly/
// nm of the locked build) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Layouts: RpMaterial itself is defined in
// Peds/ClothesBuilder.h (size 0x28; texture 0x00, color 0x08,
// pipeline 0x10, surfaceProps ambient/specular/diffuse at
// 0x18/0x1C/0x20, refCount int16 at 0x24). RwSurfaceProperties
// (batypes.h:634, size 0x0C) and RpMaterialChunkInfo
// (bamateri.h:49, size 0x1C) below are DWARF sizes; chunk-info
// member names are INFERENSI (classic RenderWare spelling,
// members not in this DWARF CU — BELUM TERBUKTI), offsets are
// TERAMATI from stream read/write. Module state (TERAMATI):
// defaultSurfaceProperties {1,1,1} at 0x85BF08,
// _rpMaterialFreeListBlockSize = 0x100 /
// _rpMaterialFreeListPreallocBlocks = 1 at 0x85BF14/0x85BF18,
// materialTKList RwPluginRegistry static at 0x85BF20
// (sizeOfStruct = origSizeOfStruct = 0x28, rest zero),
// _rpMaterialFreeList storage 0x89B168 (0x38 bytes),
// materialModule {globalsOffset, numInstances} at 0x89B1A0
// (split .0/.1 in the binary); the globals block at
// RwEngineInstance + globalsOffset holds
// { RwFreeList* materialFreeList; }. Engine fields (TERAMATI
// offsets, INFERENSI names): +0x268 freeListAlloc,
// +0x270 freeListFree.
//
// Quirks preserved (TERAMATI, details in RpMaterial.cpp):
// - RpMaterialDestroy only destroys when the unsigned-half
//   refCount is exactly 1; any other value (including 0) is
//   decremented, stored truncated to int16, and 1 returned.
//   On the destroy path refCount is left at 1.
// - RpMaterialCreate/Clone/StreamRead share one inlined init:
//   color = 0xFFFFFFFF, pipeline = nullptr, surfaceProps =
//   defaultSurfaceProperties, refCount = 1; the pad half at
//   +0x26 is never written and the
//   _rwPluginRegistryInitObject result is ignored.
// - RpMaterialClone copies texture (refCount++ only, no
//   destroy of the fresh null), color, pipeline and
//   surfaceProps, then plugin-copies; a null source texture
//   skips the texture step entirely.
// - _rpMaterialChunkInfoRead restores the color word after
//   RwMemNative32 over the whole chunk length and defaults
//   surfaceProps to {1,1,1} when length <= 0x10;
//   RpMaterialStreamRead does neither (fixed 0x1C native
//   conversion, unconditional float conversion) and reads
//   `length` bytes into the 0x1C chunk-info buffer as-is.
// - RpMaterialStreamRead version gate ((v - 0x34000) >> 2) >
//   0x800 reports _rwerror(0x80000004) via RwErrorSet with
//   pluginID 0; the texture-chunk gate destroys the material
//   before reporting. Plugin-read failure destroys it too.
// - RpMaterialStreamWrite leaves chunkInfo.unused (+0x08)
//   unwritten in the original (stack residue on the wire);
//   zeroed here (BELUM TERBUKTI whether source-level).
// - _rpMaterialClose always returns its instance argument
//   and decrements numInstances even if never opened.
//
// CONFLICTS / DEDUPE for the coordinator:
// - Renderer/CarFXRenderer.h and Peds/ClothesBuilder.h both
//   define RpMaterial (same DWARF layout); this header reuses
//   the ClothesBuilder one via RwWorldObj.h, so do not
//   include CarFXRenderer.h next to it. VehicleModelInfo.h /
//   VisibilityPlugins.h / GrassRenderer.cpp declare
//   RpMaterialSetTexture compatibly; CustomRoadsignMgr.cpp
//   declares RpMaterialCreate compatibly but RpMaterialDestroy
//   as void (return type differs, mangling identical);
//   RpUvAnim.cpp / RpMatFx.cpp / MultiTex.cpp declare the
//   register functions compatibly (RegisterPluginStream as
//   RwBool here and in RpUvAnim.cpp, int32 in
//   CustomCarEnvMapPipeline.cpp — same mangling).
// - tests/collision_stubs.cpp may weak-stub some of these
//   names; the strong definitions here win where linked.
//
// BELUM TERBUKTI: exact DWARF spellings of the chunk-info
// members and of the shared create init; return types of the
// external RW calls are INFERENSI from usage/mangling.

// RwSurfaceProperties (batypes.h:634, size 0x0C, DWARF).
struct RwSurfaceProperties {
    float ambient;  // 0x00
    float specular; // 0x04
    float diffuse;  // 0x08
};
VALIDATE_SIZE(RwSurfaceProperties, 0xC);
VALIDATE_OFFSET(RwSurfaceProperties, specular, 0x4);
VALIDATE_OFFSET(RwSurfaceProperties, diffuse, 0x8);

// RpMaterialChunkInfo (bamateri.h:49, size 0x1C, DWARF;
// member names INFERENSI, offsets TERAMATI).
struct RpMaterialChunkInfo {
    int32 flags;    // 0x00 (written 0, ignored on read)
    RwRGBA color;   // 0x04
    int32 unused;   // 0x08 (unwritten on write, ignored)
    int32 textured; // 0x0C
    RwSurfaceProperties surfaceProps; // 0x10
};
VALIDATE_SIZE(RpMaterialChunkInfo, 0x1C);
VALIDATE_OFFSET(RpMaterialChunkInfo, color, 0x4);
VALIDATE_OFFSET(RpMaterialChunkInfo, textured, 0xC);
VALIDATE_OFFSET(RpMaterialChunkInfo, surfaceProps, 0x10);

struct RwPluginRegistry; // batkreg.h, size 0x20 (RwTexture.h)

// ---- bamateri.cpp API (addresses TERAMATI) ------------------
// nullptr resets the default to {1,1,1}.
void _rpMaterialSetDefaultSurfaceProperties(
    const RwSurfaceProperties* surfaceProps);       // 0x2BE3E4
void RpMaterialSetFreeListCreateParams(
    int32 blockSize, int32 preallocBlocks);         // 0x2BE420
void* _rpMaterialOpen(void* instance, int32 offset,
                      int32 size);                  // 0x2BE434
void* _rpMaterialClose(void* instance, int32 offset,
                       int32 size);                 // 0x2BE4C0
RpMaterial* RpMaterialCreate();                     // 0x2BE528
RwBool RpMaterialDestroy(RpMaterial* material);     // 0x2BE5A8
RpMaterial* RpMaterialSetTexture(RpMaterial* material,
                                 RwTexture* texture); // 0x2BE620
RpMaterial* RpMaterialClone(RpMaterial* material);  // 0x2BE670
int32 RpMaterialRegisterPlugin(
    int32 size, uint32 pluginID,
    void* (*constructCB)(void*, int32, int32),
    void* (*destructCB)(void*, int32, int32),
    void* (*copyCB)(void*, const void*, int32, int32)); // 0x2BE768
RwBool RpMaterialRegisterPluginStream(
    uint32 pluginID,
    RwStream* (*readCB)(RwStream*, int32, void*, int32, int32),
    RwStream* (*writeCB)(RwStream*, int32, const void*, int32,
                         int32),
    int32 (*getSizeCB)(const void*, int32, int32)); // 0x2BE7A0
RwBool RpMaterialSetStreamAlwaysCallBack(
    uint32 pluginID,
    int32 (*alwaysCB)(void*, int32, int32));        // 0x2BE7D0
RwBool RpMaterialSetStreamRightsCallBack(
    uint32 pluginID,
    int32 (*rightsCB)(void*, int32, int32, uint32)); // 0x2BE7F0
int32 RpMaterialGetPluginOffset(uint32 pluginID);   // 0x2BE810
RwBool RpMaterialValidatePlugins(
    const RpMaterial* material);                    // 0x2BE828, =1
RpMaterialChunkInfo* _rpMaterialChunkInfoRead(
    RwStream* stream, RpMaterialChunkInfo* chunkInfo,
    int32* bytesRead);                              // 0x2BE830
RpMaterial* RpMaterialStreamRead(RwStream* stream); // 0x2BE8F4
int32 RpMaterialStreamGetSize(
    const RpMaterial* material);                    // 0x2BEB54
const RpMaterial* RpMaterialStreamWrite(
    const RpMaterial* material, RwStream* stream);  // 0x2BEB9C
