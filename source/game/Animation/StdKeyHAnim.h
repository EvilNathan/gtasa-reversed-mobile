#pragma once

#include "../Maths/Quaternion.h" // RwV3d, RwMatrixTag
#include "RpAnimBlend.h" // RtQuat, RtAnimAnimation, RwStream

// RWMBR/SDK/plugin/hanim/stdkey_hanim.cpp free functions (8 ledger
// symbols, 0x256440..0x2570B4) reimplemented in StdKeyHAnim.cpp
// from the arm64 disassembly of the locked target (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device (see ledger). Claims are TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Layouts DWARF rphanim.h:111 / :135 (both size 0x30). The
// quaternion multiply is the Hamilton product, matching
// CQuaternion::Multiply (TERAMATI in Add/MulRecip; corrected
// after device A/B round 1, identity Add w sign).
//
// Integration conflicts (do not edit those files from here):
// - RpAnimBlend.cpp / RpHAnim.cpp declare these 8 functions
//   locally with identical signatures; compatible, dedupe by
//   including this header at integration.

// DWARF RpHAnimKeyFrame (rphanim.h:111), size 0x30.
struct RpHAnimKeyFrame {
    RpHAnimKeyFrame* prevFrame; // 0x00
    float time;                 // 0x08
    uint32 padding;             // 0x0C
    RtQuat q;                   // 0x10
    RwV3d t;                    // 0x20
    uint32 pad0;                // 0x2C
};
VALIDATE_SIZE(RpHAnimKeyFrame, 0x30);
VALIDATE_OFFSET(RpHAnimKeyFrame, time, 0x8);
VALIDATE_OFFSET(RpHAnimKeyFrame, q, 0x10);
VALIDATE_OFFSET(RpHAnimKeyFrame, t, 0x20);

// DWARF RpHAnimInterpFrame (rphanim.h:135), size 0x30.
struct RpHAnimInterpFrame {
    RpHAnimKeyFrame* keyFrame1; // 0x00
    RpHAnimKeyFrame* keyFrame2; // 0x08
    RtQuat q;                   // 0x10
    RwV3d t;                    // 0x20
    uint32 pad0;                // 0x2C
};
VALIDATE_SIZE(RpHAnimInterpFrame, 0x30);
VALIDATE_OFFSET(RpHAnimInterpFrame, q, 0x10);
VALIDATE_OFFSET(RpHAnimInterpFrame, t, 0x20);

// --- stdkey_hanim.cpp API (addresses TERAMATI) -------------------
// void* parameters are the original callback signatures; the
// frames behind them are RpHAnimKeyFrame (Interpolate inputs,
// StreamRead/Write elements) and RpHAnimInterpFrame (all other
// frame arguments). Blend/Interpolate negate in2's quaternion
// IN PLACE when the dot product is negative (quirk, TERAMATI).
void RpHAnimKeyFrameApply(void* matrix, void* keyFrame);
                                    // 0x256440, flags = 3
void RpHAnimKeyFrameInterpolate(void* out, void* in1, void* in2,
                                float time, void* customData);
                                    // 0x256500, customData unused
void RpHAnimKeyFrameBlend(void* out, void* in1, void* in2,
                          float alpha); // 0x25694C
void* RpHAnimKeyFrameStreamRead(RwStream* stream,
                                RtAnimAnimation* animation);
                                    // 0x256D84, null on failure
void* RpHAnimKeyFrameStreamWrite(const RtAnimAnimation* animation,
                                 RwStream* stream);
                                    // 0x256E58, returns 1 / 0
int32 RpHAnimKeyFrameStreamGetSize(const RtAnimAnimation* animation);
                                    // 0x256EEC, numFrames * 36
void RpHAnimKeyFrameMulRecip(void* out, void* in); // 0x256EFC
void RpHAnimKeyFrameAdd(void* out, void* in1, void* in2);
                                    // 0x256FB8
