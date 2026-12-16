#pragma once

#include "RtAnim.h" // RtAnimAnimation, RtAnimInterpolator (0x80),
                    // RtAnimInterpolatorInfo, RwStream, RwBool,
                    // RwFreeList (incomplete), RwV3d/RwMatrixTag
                    // via RpAnimBlend.h -> Quaternion.h

// RWMBR/SDK/plugin/uvanim/rpuvanim.cpp free functions (27 ledger
// symbols, 0x25E8A0..0x25FB28) reimplemented in RpUvAnim.cpp from
// the arm64 disassembly + DWARF of the locked target. Status:
// reversed, NOT yet verified on device. Claims are TERAMATI
// unless marked INFERENSI / BELUM TERBUKTI.
//
// The material extension lives at (char*)material +
// RpUVAnimMaterialGlobals.engineOffset (plugin 0x135, size 0x50).
// An animation's customData (RtAnimAnimation +0x20) points to an
// _rpUVAnimCustomData (0x44) whose refCount gates destruction;
// the name is its first member, so RpUVAnimGetName returns the
// customData pointer itself (TERAMATI).
//
// Interpolated keyframes trail RtAnimInterpolator at +0x80,
// stride currentInterpKeyFrameSize (+0x44); numNodes is +0x4C
// and keyFrameApplyCB +0x60 (offsets TERAMATI, cf. RtAnim.h).
// In an interpolated UV keyframe the six data floats sit at
// +0x10..+0x24, except param theta which sits at +0x0C
// (TERAMATI in RpMaterialUVAnimApplyUpdate and in the inlined
// linear/param apply bodies; field names INFERENSI).
//
// Quirks preserved (TERAMATI): no null/bounds checks on the
// material, animation or channel index in the accessors;
// RpMaterialSetUVAnim leaks any previous interpolator in the
// slot and leaves a destroyed interpolator pointer in the slot
// when matrix creation fails; UVAnimRead likewise leaves the
// failed interpolator in its slot; UVAnimWrite ignores the
// per-name RwStreamWrite results; the stack matrix built by
// RpMaterialUVAnimApplyUpdate has uninitialized flags/pads;
// CreateDummyAnim's identity matrix has flags = -1;
// UVAnimClose destroys the custom-data free list on every close
// (not gated on numInstances reaching zero).
//
// Integration conflicts (do not edit those files from here):
// - Core/Streaming.cpp declares _rpUVAnimDictSchema as an
//   RtDictSchema* pointer through an asm label; the symbol is
//   the 0x60 schema object itself (TERAMATI), so that
//   declaration reads the name pointer as the schema pointer.
// - Core/MainFree.h declares RpUVAnimPluginAttach returning
//   RwBool; compatible with the declaration below.
// - RwModuleInfo is also defined in Renderer/RwWorldObj.h and
//   RwOpCombineType in Renderer/RwFrame.h; including either
//   next to this header is a redefinition until deduped (the
//   .cpp forward-declares RwOpCombineType instead).
// - tests/collision_stubs.cpp weak-stubs _rpUVAnimDictSchema;
//   the strong definition here wins where linked.
//
// BELUM TERBUKTI: exact source spellings of the inlined
// add-ref/destroy/identity helpers; return types marked
// INFERENSI below where the original merely leaves the argument
// in x0.

struct RpMaterial; // RenderWare, incomplete here (size 0x28)
struct RtDict;     // RenderWare, incomplete here
struct RwSList;    // RenderWare, incomplete here

// rpuvanim.h:134 (DWARF values TERAMATI).
enum RpUVAnimKeyFrameType : int32 {
    rpUVANIMLINEARKEYFRAMES = 0,
    rpUVANIMPARAMKEYFRAMES = 1,
    rpUVANIMFORCEENUMSIZEINT = 2147483647,
};

// rpuvanim.h:161 / :186 / :208 / :227 (DWARF, TERAMATI).
struct RpUVAnimLinearKeyFrameData {
    float uv[6]; // 0x00
};
VALIDATE_SIZE(RpUVAnimLinearKeyFrameData, 0x18);

struct RpUVAnimParamKeyFrameData {
    float theta; // 0x00
    float s0;    // 0x04
    float s1;    // 0x08
    float skew;  // 0x0C
    float x;     // 0x10
    float y;     // 0x14
};
VALIDATE_SIZE(RpUVAnimParamKeyFrameData, 0x18);
VALIDATE_OFFSET(RpUVAnimParamKeyFrameData, skew, 0xC);
VALIDATE_OFFSET(RpUVAnimParamKeyFrameData, y, 0x14);

union RpUVAnimKeyFrameData {
    RpUVAnimLinearKeyFrameData linear;
    RpUVAnimParamKeyFrameData param;
};
VALIDATE_SIZE(RpUVAnimKeyFrameData, 0x18);

struct RpUVAnimKeyFrame {
    RpUVAnimKeyFrame* prevFrame; // 0x00
    float time;                  // 0x08
    RpUVAnimKeyFrameData data;   // 0x0C
    uint32 pad24;                // 0x24
};
VALIDATE_SIZE(RpUVAnimKeyFrame, 0x28);
VALIDATE_OFFSET(RpUVAnimKeyFrame, time, 0x8);
VALIDATE_OFFSET(RpUVAnimKeyFrame, data, 0xC);

// rpuvanim.h:97 (DWARF, TERAMATI). Streamed as name (0x20) +
// nodeToUVChannelMap (0x20); refCount is not streamed.
struct _rpUVAnimCustomData {
    char name[32];                // 0x00
    int32 nodeToUVChannelMap[8];  // 0x20
    int32 refCount;               // 0x40
};
VALIDATE_SIZE(_rpUVAnimCustomData, 0x44);
VALIDATE_OFFSET(_rpUVAnimCustomData, nodeToUVChannelMap, 0x20);
VALIDATE_OFFSET(_rpUVAnimCustomData, refCount, 0x40);

// rpuvanim.h:273 (DWARF, TERAMATI).
struct RpUVAnimMaterialExtension {
    RwMatrixTag* uv[2];              // 0x00
    RtAnimInterpolator* interp[8];   // 0x10
};
VALIDATE_SIZE(RpUVAnimMaterialExtension, 0x50);
VALIDATE_OFFSET(RpUVAnimMaterialExtension, interp, 0x10);

// rpuvanim.h:90 (DWARF, TERAMATI).
struct RpUVAnimMaterialGlobalVars {
    int32 engineOffset; // 0x00
};
VALIDATE_SIZE(RpUVAnimMaterialGlobalVars, 0x4);

// batypes.h:131 (DWARF, TERAMATI); also in Renderer/RwWorldObj.h.
struct RwModuleInfo {
    int32 globalsOffset; // 0x00
    int32 numInstances;  // 0x04
};
VALIDATE_SIZE(RwModuleInfo, 0x8);
VALIDATE_OFFSET(RwModuleInfo, numInstances, 0x4);

// rtdict.h:200 (DWARF, TERAMATI). Callback signatures from the
// DWARF typedefs at rtdict.h:66..228.
using RtDictEntryType = void*;
using RtDictEntryConstType = const void*;
using RtDictEntryAddRefCallBack = RtDictEntryType (*)(RtDictEntryType);
using RtDictEntryDestroyCallBack = RwBool (*)(RtDictEntryType);
using RtDictEntryGetNameCallBack =
    const char* (*)(RtDictEntryConstType);
using RtDictEntryStreamGetSizeCallBack =
    uint32 (*)(RtDictEntryConstType);
using RtDictEntryStreamReadCallBack = RtDictEntryType (*)(RwStream*);
using RtDictEntryStreamReadCompatibilityCallBack =
    RtDictEntryType (*)(RwStream*);
using RtDictEntryStreamWriteCallBack =
    RtDictEntryConstType (*)(RtDictEntryConstType, RwStream*);

struct RtDictSchema {
    const char* name;              // 0x00
    uint32 dictChunkType;          // 0x08
    uint32 entryChunkType;         // 0x0C
    uint32 compatibilityVersion;   // 0x10
    uint32 pad14;                  // 0x14
    RwSList* dictionaries;         // 0x18
    RtDict* current;               // 0x20
    RtDictEntryAddRefCallBack addRefCB;       // 0x28
    RtDictEntryDestroyCallBack destroyCB;     // 0x30
    RtDictEntryGetNameCallBack getNameCB;     // 0x38
    RtDictEntryStreamGetSizeCallBack streamGetSizeCB; // 0x40
    RtDictEntryStreamReadCallBack streamReadCB;       // 0x48
    RtDictEntryStreamReadCompatibilityCallBack
        streamReadCompatibilityCB;                    // 0x50
    RtDictEntryStreamWriteCallBack streamWriteCB;     // 0x58
};
VALIDATE_SIZE(RtDictSchema, 0x60);
VALIDATE_OFFSET(RtDictSchema, dictChunkType, 0x8);
VALIDATE_OFFSET(RtDictSchema, current, 0x20);
VALIDATE_OFFSET(RtDictSchema, addRefCB, 0x28);
VALIDATE_OFFSET(RtDictSchema, streamWriteCB, 0x58);

// Plain (unmangled) statics in the target (TERAMATI via nm).
extern "C" {
extern RwModuleInfo rpUVAnimModule; // 0x896048
extern RpUVAnimMaterialGlobalVars RpUVAnimMaterialGlobals; // 0x896050
extern const RwV3d rpUVAnimPivot;    // 0x710B08, (-0.5,-0.5,0)
extern const RwV3d rpUVAnimInvPivot; // 0x710B14, (0.5,0.5,0)
extern RtDictSchema _rpUVAnimDictSchema; // 0x8521F0
extern RtAnimInterpolatorInfo _rpUVAnimLinearInterpolatorInfo;
                                     // 0x852250, typeID 0x1C0
extern RtAnimInterpolatorInfo _rpUVAnimParamInterpolatorInfo;
                                     // 0x8522A8, typeID 0x1C1
}

// --- rpuvanim.cpp API (addresses TERAMATI) -----------------------
// Return type RpMaterial* is INFERENSI where the original leaves
// the material in x0 (SetInterpolator, the time setters,
// ApplyUpdate).
RtAnimAnimation* RpUVAnimAddRef(RtAnimAnimation* animation);
                                    // 0x25E8A0
RwBool RpUVAnimDestroy(RtAnimAnimation* animation); // 0x25E8B4
const char* RpUVAnimGetName(const RtAnimAnimation* animation);
                                    // 0x25E910
RwBool RpUVAnimPluginAttach();      // 0x25E918, plugin 0x135
void RpUVAnimSetFreeListCreateParams(int32 blockSize,
                                     int32 preallocBlocks);
                                    // 0x25F144, defaults 128 / 1
_rpUVAnimCustomData* _rpUVAnimCustomDataStreamRead(RwStream* stream);
                                    // 0x25F158
const _rpUVAnimCustomData* _rpUVAnimCustomDataStreamWrite(
    const _rpUVAnimCustomData* customData, RwStream* stream);
                                    // 0x25F1D8
int32 _rpUVAnimCustomDataStreamGetSize(
    const _rpUVAnimCustomData* customData); // 0x25F224, always 0x40
RtAnimAnimation* RpUVAnimCreate(const char* name, uint32 numNodes,
                                uint32 numFrames, float duration,
                                uint32* nodeToUVChannelMap,
                                RpUVAnimKeyFrameType type);
                                    // 0x25F22C
RpMaterial* RpMaterialUVAnimApplyUpdate(RpMaterial* material);
                                    // 0x25F2FC
RpMaterial* RpMaterialSetUVAnim(RpMaterial* material,
                                RtAnimAnimation* animation,
                                uint32 index); // 0x25F580
RtAnimInterpolator* RpMaterialUVAnimGetInterpolator(
    RpMaterial* material, uint32 index);       // 0x25F74C
RpMaterial* RpMaterialUVAnimSetInterpolator(
    RpMaterial* material, RtAnimInterpolator* interpolator,
    uint32 index);                             // 0x25F768
RpMaterial* RpMaterialUVAnimSetCurrentTime(RpMaterial* material,
                                           float time); // 0x25F784
RpMaterial* RpMaterialUVAnimAddAnimTime(RpMaterial* material,
                                        float deltaTime); // 0x25F840
RpMaterial* RpMaterialUVAnimSubAnimTime(RpMaterial* material,
                                        float deltaTime); // 0x25F8FC
RwBool RpMaterialUVAnimExists(const RpMaterial* material);
                                    // 0x25F9B8
