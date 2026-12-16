#pragma once

#include "../../core/Types.h"
#include "RpAnimBlend.h" // RtAnimAnimation, RtAnimInterpolator
                         // (size 0x80), RtAnimInterpolatorInfo,
                         // callback types, RwStream, RwBool

// RWMBR/SDK/tool/anim/rtanim.cpp free functions (31 ledger
// symbols, 0x287D24..0x289034) reimplemented in RtAnim.cpp from
// the arm64 disassembly of the locked target. Status: reversed,
// NOT yet verified on device (see ledger). Claims are TERAMATI
// unless marked INFERENSI / BELUM TERBUKTI.
//
// RtAnimInterpolator layout (size 0x80, DWARF rtanim.h:377; the
// canonical definition in RpAnimBlend.h is pad-only, so fields
// are reached by byte offset in RtAnim.cpp -- dedupe at
// integration by fleshing out that struct, do not redefine it):
//   0x00 currentAnim        RtAnimAnimation*
//   0x08 currentTime        float
//   0x10 pNextFrame         void* (next anim keyframe, UV path)
//   0x18 animCallBack       RtAnimCallBack
//   0x20 animCallBackData   void*
//   0x28 animCallBackTime   float (init -1.0f)
//   0x30 animLoopCallBack   RtAnimCallBack
//   0x38 animLoopCallBackData void*
//   0x40 maxInterpKeyFrameSize     int32
//   0x44 currentInterpKeyFrameSize int32
//   0x48 currentAnimKeyFrameSize   int32 (init -1)
//   0x4C numNodes           int32
//   0x50 isSubInterpolator  int32
//   0x54 offsetInParent     int32 (name INFERENSI)
//   0x58 parentInterpolator RtAnimInterpolator* (self if not sub)
//   0x60 keyFrameApplyCB / 0x68 keyFrameBlendCB /
//   0x70 keyFrameInterpolateCB / 0x78 keyFrameAddCB
// Interpolated keyframes trail the struct at +0x80, numNodes of
// them, stride currentInterpKeyFrameSize; allocation reserves
// maxInterpKeyFrameSize per node. An interpolated keyframe's
// first two words are the prev/next anim keyframe pointers
// (TERAMATI); an anim keyframe's first word is its prev-frame
// pointer and the float at +0x08 is its time (TERAMATI).
//
// Integration conflicts (do not edit those files from here):
// - RpAnimBlend.cpp declares RtAnimRegisterInterpolationScheme
//   and RtAnimAnimationCreate through asm labels (void return
//   for the former; the original returns RwBool, TERAMATI).
// - AnimManager.h declares RwStreamClose/RwStreamReadInt32
//   returning bool; this TU reaches them as RwStream*-returning
//   (TERAMATI cbz on the full pointer). Same mangling.
// - ClumpModelInfo.h forward-declares RtAnimInterpolator /
//   RtAnimAnimation and RtAnimInterpolatorSetCurrentAnim with
//   the same signature; compatible.

VALIDATE_OFFSET(RtAnimAnimation, flags, 0xC);
VALIDATE_OFFSET(RtAnimAnimation, duration, 0x10);
VALIDATE_OFFSET(RtAnimAnimation, customData, 0x20);
VALIDATE_OFFSET(RtAnimInterpolatorInfo, typeID, 0x0);
VALIDATE_OFFSET(RtAnimInterpolatorInfo, animKeyFrameSize, 0x8);
VALIDATE_OFFSET(RtAnimInterpolatorInfo, keyFrameBlendCB, 0x18);
VALIDATE_OFFSET(RtAnimInterpolatorInfo, keyFrameInterpolateCB, 0x20);
VALIDATE_OFFSET(RtAnimInterpolatorInfo, keyFrameAddCB, 0x28);
VALIDATE_OFFSET(RtAnimInterpolatorInfo, keyFrameMulRecipCB, 0x30);
VALIDATE_OFFSET(RtAnimInterpolatorInfo, keyFrameStreamReadCB, 0x38);
VALIDATE_OFFSET(RtAnimInterpolatorInfo, keyFrameStreamWriteCB, 0x40);
VALIDATE_OFFSET(RtAnimInterpolatorInfo, keyFrameStreamGetSizeCB, 0x48);

struct RwFreeList; // RenderWare, incomplete here (size 0x38)

using RtAnimCallBack = RtAnimInterpolator* (*)(RtAnimInterpolator*,
                                               void*);

// Plain (unmangled) statics in the target (TERAMATI via nm).
extern "C" {
extern uint8 RunUVAnim; // 0x89AA88
extern RwFreeList* RtAnimAnimationFreeList;       // 0x89AA90
extern RwFreeList RtAnimAnimationFreeListSpace;   // 0x89AA98, 0x38
extern int32 RtAnimInterpolatorInfoBlockNumEntries; // 0x89AAD0
extern RtAnimInterpolatorInfo
    RtAnimInterpolatorInfoBlock[16]; // 0x89AAD8, 0x580
}

// --- rtanim.cpp API (addresses TERAMATI) -------------------------
// Return type void is INFERENSI where the original leaves the
// argument/result in w0 (Set360UVAnimHack, the callback setters).
void Set360UVAnimHack(bool enable); // 0x287D24, RunUVAnim = enable&1
void RtAnimAnimationFreeListCreateParams(int32 blockSize,
                                         int32 preallocBlocks);
                                    // 0x287D38, defaults 128 / 1
RwBool RtAnimInitialize();          // 0x287D4C, plugin 0x1B7
RwBool RtAnimRegisterInterpolationScheme(
    RtAnimInterpolatorInfo* info);  // 0x287E1C, max 16, no dup
RtAnimInterpolatorInfo* RtAnimGetInterpolatorInfo(int32 typeID);
                                    // 0x287EB0
RtAnimAnimation* RtAnimAnimationCreate(int32 typeID, int32 numFrames,
                                       int32 flags, float duration);
                                    // 0x287F04
RwBool RtAnimAnimationDestroy(RtAnimAnimation* animation);
                                    // 0x287FE8, always 1
RtAnimAnimation* RtAnimAnimationRead(const char* filename);
                                    // 0x288010, chunk 0x1B
RtAnimAnimation* RtAnimAnimationStreamRead(RwStream* stream);
                                    // 0x288080, version 0x100
RwBool RtAnimAnimationWrite(const RtAnimAnimation* animation,
                            const char* filename); // 0x28824C
RwBool RtAnimAnimationStreamWrite(const RtAnimAnimation* animation,
                                  RwStream* stream); // 0x2882A0
int32 RtAnimAnimationStreamGetSize(const RtAnimAnimation* animation);
                                    // 0x288374, CB size + 0x14
int32 RtAnimAnimationGetNumNodes(const RtAnimAnimation* animation);
                                    // 0x288394
RtAnimInterpolator* RtAnimInterpolatorCreate(
    int32 numNodes, int32 maxInterpKeyFrameSize); // 0x2883D8
RwBool RtAnimInterpolatorDestroy(RtAnimInterpolator* interpolator);
                                    // 0x28844C, tail-call engine free
RwBool RtAnimInterpolatorSetCurrentAnim(
    RtAnimInterpolator* interpolator,
    RtAnimAnimation* animation);    // 0x288460, always 1
RwBool RtAnimInterpolatorSetKeyFrameCallBacks(
    RtAnimInterpolator* interpolator, int32 typeID); // 0x288588
void RtAnimInterpolatorSetAnimLoopCallBack(
    RtAnimInterpolator* interpolator, RtAnimCallBack callBack,
    void* data);                    // 0x288608
void RtAnimInterpolatorSetAnimCallBack(
    RtAnimInterpolator* interpolator, RtAnimCallBack callBack,
    float time, void* data);        // 0x288610
RwBool RtAnimInterpolatorCopy(RtAnimInterpolator* dst,
                              RtAnimInterpolator* src); // 0x28861C
RwBool RtAnimInterpolatorSubAnimTime(
    RtAnimInterpolator* interpolator, float deltaTime); // 0x288648
RwBool RtAnimInterpolatorAddAnimTime(
    RtAnimInterpolator* interpolator, float deltaTime); // 0x2887B4
RwBool RtAnimInterpolatorSetCurrentTime(
    RtAnimInterpolator* interpolator, float time);      // 0x2889AC
RwBool RtAnimAnimationMakeDelta(RtAnimAnimation* animation,
                                int32 numNodes, float time);
                                    // 0x2889E0
RwBool RtAnimInterpolatorBlend(RtAnimInterpolator* dst,
                               RtAnimInterpolator* src1,
                               RtAnimInterpolator* src2,
                               float alpha);            // 0x288B84
RwBool RtAnimInterpolatorAddTogether(RtAnimInterpolator* dst,
                                     RtAnimInterpolator* src1,
                                     RtAnimInterpolator* src2);
                                    // 0x288C24
RtAnimInterpolator* RtAnimInterpolatorCreateSubInterpolator(
    RtAnimInterpolator* parent, int32 offsetInParent,
    int32 numNodes, int32 maxInterpKeyFrameSize);       // 0x288CB4
RwBool RtAnimInterpolatorBlendSubInterpolator(
    RtAnimInterpolator* dst, RtAnimInterpolator* src1,
    RtAnimInterpolator* src2, float alpha);             // 0x288D4C
RwBool RtAnimInterpolatorAddSubInterpolator(
    RtAnimInterpolator* dst, RtAnimInterpolator* src1,
    RtAnimInterpolator* src2);                          // 0x288F7C
