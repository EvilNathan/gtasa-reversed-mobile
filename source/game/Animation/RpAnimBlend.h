#pragma once

#include "../../core/Types.h"
#include "AnimBlendAssociation.h" // CAnimBlendAssociation,
                                  // CAnimBlendClumpData,
                                  // AnimBlendFrameData, RwV3d,
                                  // RwMatrixTag

// Animation/RpAnimBlend.h + RpAnimBlendClump.cpp in the original.
// Layouts from DWARF in the target build; bodies in RpAnimBlend.cpp
// from the arm64 disassembly at 0x46A154..0x46B02C (46 ledger
// symbols: 10 in RpAnimBlend.cpp, 36 in RpAnimBlendClump.cpp).
// Status: reversed, NOT yet verified on device (see ledger).
//
// The CAnimBlendClumpData* for a clump lives at
// (char*)clump + ClumpOffset (int32 global @ 0xBA962C, set by
// RpAnimBlendPluginAttach). Its m_list is the sentinel head of the
// association list: head = m_list.pNext, each node is
// &assoc->m_list (assoc = node - 8), the first node's pPrev points
// back at the sentinel. Association flag bit 0x10 = partial,
// bit 0x1 = playing (TERAMATI usage below).

using RwBool = int32; // RenderWare boolean

struct RpSkin;   // RenderWare, incomplete here
struct RwStream; // RenderWare, incomplete here

// DWARF RtQuat (rtquat.h), size 0x10.
struct RtQuat {
    float x = 0.0f; // 0x00
    float y = 0.0f; // 0x04
    float z = 0.0f; // 0x08
    float w = 0.0f; // 0x0C
};
VALIDATE_SIZE(RtQuat, 0x10);
VALIDATE_OFFSET(RtQuat, w, 0xC);

// DWARF RpAnimBlend.h:26, size 0x1C. The interpolated keyframe.
struct RpHAnimBlendInterpFrame {
    RtQuat q; // 0x00
    RwV3d t;  // 0x10
};
VALIDATE_SIZE(RpHAnimBlendInterpFrame, 0x1C);
VALIDATE_OFFSET(RpHAnimBlendInterpFrame, t, 0x10);

// DWARF RwFrame (baframe.h), size 0xC8; only modelling is touched
// here, the rest is padding at the DWARF offsets.
struct RwFrame {
    uint8 pad0[0x20];      // object + inDirtyListLink
    RwMatrixTag modelling; // 0x20
    uint8 pad1[0x68];      // ltm 0x60, objectList, child, next, root
};
VALIDATE_SIZE(RwFrame, 0xC8);
VALIDATE_OFFSET(RwFrame, modelling, 0x20);

// DWARF RpClump (baclump.h), size 0x60. object is
// RwObjectHasFrame: RwObject (0x08) + frame pointer.
struct RpClump {
    uint8 pad0[0x8];
    RwFrame* frame; // 0x08 (object.frame)
    uint8 pad1[0x50];
};
VALIDATE_SIZE(RpClump, 0x60);
VALIDATE_OFFSET(RpClump, frame, 0x8);

// DWARF RpAtomic (baclump.h), size 0xA8; only geometry is touched.
struct RpAtomic {
    uint8 pad0[0x30];
    void* geometry; // 0x30 (RpGeometry*)
    uint8 pad1[0x70];
};
VALIDATE_SIZE(RpAtomic, 0xA8);
VALIDATE_OFFSET(RpAtomic, geometry, 0x30);

// DWARF RpHAnimNodeInfo (rphanim.h), size 0x18.
struct RpHAnimNodeInfo {
    int32 nodeID;   // 0x00
    int32 nodeIndex; // 0x04
    int32 flags;    // 0x08
    uint32 pad0;    // 0x0C
    RwFrame* pFrame; // 0x10
};
VALIDATE_SIZE(RpHAnimNodeInfo, 0x18);
VALIDATE_OFFSET(RpHAnimNodeInfo, pFrame, 0x10);

// DWARF RtAnimInterpolator (rtanim.h), size 0x80; only
// currentInterpKeyFrameSize is touched. Interp frames live in a
// trailing array right after the struct (TERAMATI +0x80).
struct RtAnimInterpolator {
    uint8 pad0[0x44];
    int32 currentInterpKeyFrameSize; // 0x44
    uint8 pad1[0x38];
};
VALIDATE_SIZE(RtAnimInterpolator, 0x80);
VALIDATE_OFFSET(RtAnimInterpolator, currentInterpKeyFrameSize, 0x44);

// DWARF RpHAnimHierarchy (rphanim.h), size 0x40.
struct RpHAnimHierarchy {
    int32 flags;      // 0x00
    int32 numNodes;   // 0x04
    RwMatrixTag* pMatrixArray; // 0x08
    void* pMatrixArrayUnaligned; // 0x10
    RpHAnimNodeInfo* pNodeInfo;  // 0x18
    RwFrame* parentFrame;        // 0x20
    RpHAnimHierarchy* parentHierarchy; // 0x28
    int32 rootParentOffset;      // 0x30
    uint32 pad0;                 // 0x34
    RtAnimInterpolator* currentAnim; // 0x38
};
VALIDATE_SIZE(RpHAnimHierarchy, 0x40);
VALIDATE_OFFSET(RpHAnimHierarchy, numNodes, 0x4);
VALIDATE_OFFSET(RpHAnimHierarchy, pNodeInfo, 0x18);
VALIDATE_OFFSET(RpHAnimHierarchy, currentAnim, 0x38);

// Callback types from DWARF rtanim.h (signatures from the mangled
// names of the registered functions; return types INFERENSI).
using RtAnimKeyFrameApplyCallBack = void (*)(void*, void*);
using RtAnimKeyFrameBlendCallBack = void (*)(void*, void*, void*, float);
using RtAnimKeyFrameInterpolateCallBack =
    void (*)(void*, void*, void*, float, void*);
using RtAnimKeyFrameAddCallBack = void (*)(void*, void*, void*);
using RtAnimKeyFrameMulRecipCallBack = void (*)(void*, void*);

struct RtAnimAnimation;
// DWARF RtAnimAnimation (rtanim.h), size 0x28.
struct RtAnimAnimation {
    void* interpInfo; // 0x00 (RtAnimInterpolatorInfo*)
    int32 numFrames;  // 0x08
    int32 flags;      // 0x0C
    float duration;   // 0x10
    uint32 pad0;      // 0x14
    void* pFrames;    // 0x18
    void* customData; // 0x20
};
VALIDATE_SIZE(RtAnimAnimation, 0x28);
VALIDATE_OFFSET(RtAnimAnimation, numFrames, 0x8);
VALIDATE_OFFSET(RtAnimAnimation, pFrames, 0x18);
using RpHAnimAnimation = RtAnimAnimation; // DWARF spelling

using RtAnimKeyFrameStreamReadCallBack = void* (*)(RwStream*,
                                                   RtAnimAnimation*);
using RtAnimKeyFrameStreamWriteCallBack =
    void* (*)(const RtAnimAnimation*, RwStream*);
using RtAnimKeyFrameStreamGetSizeCallBack =
    int32 (*)(const RtAnimAnimation*);

// DWARF RtAnimInterpolatorInfo (rtanim.h), size 0x58.
struct RtAnimInterpolatorInfo {
    int32 typeID;             // 0x00
    int32 interpKeyFrameSize; // 0x04
    int32 animKeyFrameSize;   // 0x08
    uint32 pad0;              // 0x0C
    RtAnimKeyFrameApplyCallBack keyFrameApplyCB;         // 0x10
    RtAnimKeyFrameBlendCallBack keyFrameBlendCB;         // 0x18
    RtAnimKeyFrameInterpolateCallBack keyFrameInterpolateCB; // 0x20
    RtAnimKeyFrameAddCallBack keyFrameAddCB;             // 0x28
    RtAnimKeyFrameMulRecipCallBack keyFrameMulRecipCB;   // 0x30
    RtAnimKeyFrameStreamReadCallBack keyFrameStreamReadCB;   // 0x38
    RtAnimKeyFrameStreamWriteCallBack keyFrameStreamWriteCB; // 0x40
    RtAnimKeyFrameStreamGetSizeCallBack keyFrameStreamGetSizeCB; // 0x48
    int32 customDataSize; // 0x50
    uint32 pad1;          // 0x54
};
VALIDATE_SIZE(RtAnimInterpolatorInfo, 0x58);
VALIDATE_OFFSET(RtAnimInterpolatorInfo, interpKeyFrameSize, 0x4);
VALIDATE_OFFSET(RtAnimInterpolatorInfo, keyFrameApplyCB, 0x10);
VALIDATE_OFFSET(RtAnimInterpolatorInfo, customDataSize, 0x50);

// --- RpAnimBlend.cpp -------------------------------------------------
const char* RpAnimBlendFrameGetName(RwFrame* frame); // 0x46A154
RwFrame* RpAnimBlendFrameSetName(RwFrame* frame, char* name); // 0x46A158
void RpAnimBlendAllocateData(RpClump* clump);                 // 0x46A17C
void RtAnimBlendKeyFrameApply(void* matrix, void* keyFrame);  // 0x46A1B8
void RpAnimBlendKeyFrameInterpolate(void* out, void* in1, void* in2,
                                    float time, void* customData);
                                                              // 0x46A2F4
RwBool RpAnimBlendPluginAttach();                             // 0x46A30C
RpHAnimAnimation* RpAnimBlendCreateAnimationForHierarchy(
    RpHAnimHierarchy* hierarchy);                             // 0x46A460

// --- RpAnimBlendClump.cpp --------------------------------------------
AnimBlendFrameData* RpAnimBlendClumpFindFrame(RpClump* clump,
                                              const char* name);
                                                              // 0x46A4A4
AnimBlendFrameData* RpAnimBlendClumpFindFrameFromHashKey(
    RpClump* clump, uint32 hashKey);                          // 0x46A5A0
AnimBlendFrameData* RpAnimBlendClumpFindBone(RpClump* clump,
                                             uint32 boneTag); // 0x46A694
void RpAnimBlendClumpFillFrameArray(RpClump* clump,
                                    AnimBlendFrameData** frameArray);
                                                              // 0x46A6F0
void RpAnimBlendClumpInit(RpClump* clump);                    // 0x46A7D4
bool RpAnimBlendClumpIsInitialized(RpClump* clump);           // 0x46A974
CAnimBlendAssociation* RpAnimBlendClumpAddAssociation(
    RpClump* clump, CAnimBlendAssociation* association, uint32 flags,
    float startTime, float blendAmount);                      // 0x46A9A0
void RpAnimBlendClumpSetBlendDeltas(RpClump* clump, uint32 flags,
                                    float blendDelta);        // 0x46AA14
void RpAnimBlendClumpRemoveAllAssociations(RpClump* clump);   // 0x46AA50
void RpAnimBlendClumpRemoveAssociations(RpClump* clump, uint32 flags);
                                                              // 0x46AA98
CAnimBlendAssociation* RpAnimBlendClumpGetAssociation(
    RpClump* clump, const char* name);                        // 0x46AAF4
CAnimBlendAssociation* RpAnimBlendClumpGetAssociation(RpClump* clump,
                                                      uint32 animId);
                                                              // 0x46AB48
CAnimBlendAssociation* RpAnimBlendClumpGetAssociation(
    RpClump* clump, bool partial, CAnimBlendHierarchy* hierarchy);
                                                              // 0x46AB7C
// Returns the non-partial association with the highest blend
// amount (> 0); *secondAssociation / *secondBlendAmount (either may
// be null) receive the runner-up and its blend amount (TERAMATI).
CAnimBlendAssociation* RpAnimBlendClumpGetMainAssociation(
    RpClump* clump, CAnimBlendAssociation** secondAssociation,
    float* secondBlendAmount);                                // 0x46ABB0
CAnimBlendAssociation* RpAnimBlendClumpGetMainPartialAssociation(
    RpClump* clump);                                          // 0x46AC80
CAnimBlendAssociation* RpAnimBlendClumpGetMainAssociation_N(
    RpClump* clump, int32 n);                                 // 0x46ACE8
CAnimBlendAssociation* RpAnimBlendClumpGetMainPartialAssociation_N(
    RpClump* clump, int32 n);                                 // 0x46AD28
CAnimBlendAssociation* RpAnimBlendClumpGetFirstAssociation(
    RpClump* clump, uint32 flags);                            // 0x46AD68
CAnimBlendAssociation* RpAnimBlendGetNextAssociation(
    CAnimBlendAssociation* association);                      // 0x46ADAC
CAnimBlendAssociation* RpAnimBlendGetNextAssociation(
    CAnimBlendAssociation* association, uint32 flags);        // 0x46ADC0
void RpAnimBlendClumpPauseAllAnimations(RpClump* clump);      // 0x46ADF4
void RpAnimBlendClumpUnPauseAllAnimations(RpClump* clump);    // 0x46AE24
int32 RpAnimBlendClumpGetNumAssociations(RpClump* clump);     // 0x46AE54
int32 RpAnimBlendClumpGetNumPartialAssociations(RpClump* clump);
                                                              // 0x46AE78
int32 RpAnimBlendClumpGetNumNonPartialAssociations(RpClump* clump);
                                                              // 0x46AEB4
CAnimBlendAssociation* RpAnimBlendClumpExtractAssociations(
    RpClump* clump);                                          // 0x46AEF4
void RpAnimBlendClumpGiveAssociations(
    RpClump* clump, CAnimBlendAssociation* association);      // 0x46AF18
