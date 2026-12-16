#pragma once

#include "RwWorldObj.h" // canonical RpLight (0x68) / RwObjectHasFrame /
                        // RwLinkList / RwError layouts, reused as-is

// RpLight — original RWMBR/SDK/world/balight.cpp (balight.h).
// All 20 ledger symbols of that TU (0x2BD900..0x2BE3E4)
// reimplemented in RpLight.cpp from the arm64 disassembly /
// DWARF of the locked target (libGTASA.so SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device (verified only
// by Farhan after a real-device test). Claims are TERAMATI
// (DWARF/disassembly/nm of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Layouts: RpLight itself is defined in RwWorldObj.h (size
// 0x68; radius 0x28, color 0x2C, minusCosAngle 0x3C,
// WorldSectorsInLight 0x40, inWorld 0x50, lightFrame 0x60,
// isMainLight 0x62). RpLightChunkInfo / RpLightType below are
// DWARF (balight.h:32 / :56). Module state (TERAMATI):
// lightTKList RwPluginRegistry static at 0x85BEE0
// (sizeOfStruct = origSizeOfStruct = 0x68, rest zero),
// _rpLightFreeListBlockSize = 32 / _rpLightFreeListPreallocBlocks
// = 1 at 0x85BF00/0x85BF04, _rpLightFreeList storage 0x89B128,
// lightModule {globalsOffset, numInstances} at 0x89B160 (split
// .0/.1 in the binary); the globals block at RwEngineInstance +
// globalsOffset holds { RwFreeList* lightFreeList; }. Engine
// fields (TERAMATI offsets, INFERENSI names): +0x12 renderFrame
// (uint16), +0x268 freeListAlloc, +0x270 freeListFree.
//
// Quirks preserved (TERAMATI, details in RpLight.cpp):
// - RpLightSetColor / RpLightStreamRead overwrite the whole
//   privateFlags byte with (red == green && red == blue);
//   alpha is ignored. RpLightCreate sets it to 1.
// - RpLightCreate / RpLightStreamRead store flags = 0 then
//   flags = 3, never initialise lFrame (+0x10) or the pad at
//   +0x63, set lightFrame = engine renderFrame - 1, and ignore
//   the _rwPluginRegistryInitObject result. StreamRead then
//   overwrites flags with the streamed byte; on plugin-read
//   failure the half-built light leaks (no destroy).
// - RpLightSetConeAngle returns nullptr outside [0, pi] and
//   leaves minusCosAngle untouched; NaN passes both compares
//   and is stored as -cosf(NaN).
// - RpLightStreamRead old-version path ((version >> 8) <=
//   0x302) converts the streamed value v to
//   minusCosAngle = -sqrt(1 / (1 + v*v)) via _rwSqrt, but it
//   is unreachable: the earlier range check only accepts
//   versions in [0x34000, 0x36003] (dead legacy code, kept).
// - _rpLightChunkInfoRead byte-swaps RwMemNative32 over the
//   whole chunk length (not 0x18) and ignores the RwStreamSkip
//   result; RpLightStreamRead reads `length` bytes into the
//   0x18 chunk-info buffer as-is.
// - _rpLightClose always returns its instance argument and
//   decrements numInstances even if never opened; LightSync
//   is a bare ret (returns the object unchanged).
//
// CONFLICTS / DEDUPE for the coordinator:
// - RwRGBAReal below duplicates PostEffects.h / PlayerSkin.cpp
//   minimal definitions; do not include them together.
//   RwClump.h forward-declares RpLight and declares
//   RpLightDestroy / RpLightStreamGetSize / RpLightStreamWrite /
//   RpLightStreamRead / RpLightRegisterPlugin compatibly, but
//   its RwLinkList / RwObjectHasFrame / callback typedefs
//   collide with RwWorldObj.h (already noted there), so the
//   plugin callback types are spelled inline below.
//   RealTimeShadow.cpp asm-labels RpLightCreate /
//   RpLightSetColor / RpLightDestroy compatibly.
// - tests/collision_stubs.cpp may weak-stub some of these
//   names; the strong definitions here win where linked.
//
// BELUM TERBUKTI: exact source spelling of the inlined
// acosf in RpLightGetConeAngle (implemented as acosf of
// -minusCosAngle) and of the create/stream-read shared init
// sequence; return types of the external RW calls are
// INFERENSI from usage/mangling.

// RwRGBAReal (bacolor.h, size 0x10, DWARF).
struct RwRGBAReal {
    float red;   // 0x00
    float green; // 0x04
    float blue;  // 0x08
    float alpha; // 0x0C
};
VALIDATE_SIZE(RwRGBAReal, 0x10);
VALIDATE_OFFSET(RwRGBAReal, alpha, 0xC);

// RpLightType (balight.h:56, DWARF values TERAMATI). Stored
// truncated into object.subType; RpLightCreate takes int32
// (mangled `i`, TERAMATI).
enum RpLightType : int32 {
    rpNALIGHTTYPE = 0,
    rpLIGHTDIRECTIONAL = 1,
    rpLIGHTAMBIENT = 2,
    rpLIGHTPOINT = 128,
    rpLIGHTSPOT = 129,
    rpLIGHTSPOTSOFT = 130,
    rpLIGHTTYPEFORCEENUMSIZEINT = 2147483647,
};

// RpLightChunkInfo (balight.h:32, size 0x18, DWARF).
// typeAndFlags: low byte = object.flags, byte 2 =
// object.subType (TERAMATI from stream write/read).
struct RpLightChunkInfo {
    float radius;        // 0x00
    float red;           // 0x04
    float green;         // 0x08
    float blue;          // 0x0C
    float minusCosAngle; // 0x10
    uint32 typeAndFlags; // 0x14
};
VALIDATE_SIZE(RpLightChunkInfo, 0x18);
VALIDATE_OFFSET(RpLightChunkInfo, minusCosAngle, 0x10);
VALIDATE_OFFSET(RpLightChunkInfo, typeAndFlags, 0x14);

struct RwPluginRegistry; // batkreg.h, size 0x20 (RwTexture.h)
struct RwFreeList;       // bamemory.h, size 0x38 (RpMatFx.h)
struct RwFrame;          // babinfrm.h (ClothesBuilder.h)

// ---- balight.cpp API (addresses TERAMATI) -------------------
RpLight* RpLightSetRadius(RpLight* light, float radius);
                                                        // 0x2BD900
RpLight* RpLightSetColor(RpLight* light,
                         const RwRGBAReal* color);      // 0x2BD930
float RpLightGetConeAngle(const RpLight* light);        // 0x2BD968
RpLight* RpLightSetConeAngle(RpLight* light,
                             float angle);              // 0x2BDBE8
int32 RpLightRegisterPlugin(
    int32 size, uint32 pluginID,
    void* (*constructCB)(void*, int32, int32),
    void* (*destructCB)(void*, int32, int32),
    void* (*copyCB)(void*, const void*, int32, int32)); // 0x2BDC30
RwBool RpLightRegisterPluginStream(
    uint32 pluginID,
    RwStream* (*readCB)(RwStream*, int32, void*, int32, int32),
    RwStream* (*writeCB)(RwStream*, int32, const void*, int32,
                         int32),
    int32 (*getSizeCB)(const void*, int32, int32));     // 0x2BDC68
RwBool RpLightSetStreamAlwaysCallBack(
    uint32 pluginID,
    int32 (*alwaysCB)(void*, int32, int32));            // 0x2BDC98
int32 RpLightGetPluginOffset(uint32 pluginID);          // 0x2BDCB8
RwBool RpLightValidatePlugins(const RpLight* light);    // 0x2BDCD0
int32 RpLightStreamGetSize(const RpLight* light);       // 0x2BDCD8
const RpLight* RpLightStreamWrite(const RpLight* light,
                                  RwStream* stream);    // 0x2BDD00
RpLight* RpLightStreamRead(RwStream* stream);           // 0x2BDE34
RpLight* RpLightCreate(int32 type);                     // 0x2BE078
RpLightChunkInfo* _rpLightChunkInfoRead(
    RwStream* stream, RpLightChunkInfo* chunkInfo,
    int32* bytesRead);                                  // 0x2BE140
RwBool RpLightDestroy(RpLight* light);                  // 0x2BE210
static RwObjectHasFrame* LightSync(RwObjectHasFrame* object);
                                                        // 0x2BE26C
void* _rpLightClose(void* instance, int32 offset,
                    int32 size);                        // 0x2BE270
static void LightTidyDestroyLight(void* light, void* data);
                                                        // 0x2BE2F0
void RpLightSetFreeListCreateParams(
    int32 blockSize, int32 numBlocksToPrealloc);        // 0x2BE344
void* _rpLightOpen(void* instance, int32 offset,
                   int32 size);                         // 0x2BE358
