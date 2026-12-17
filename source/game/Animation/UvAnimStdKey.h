#pragma once

#include "UvAnimParam.h" // RpUVAnimKeyFrame (0x28, data at 0x0C),
                         // linear/param DataInitFromMatrix decls,
                         // _rpUVAnim{Linear,Param}InterpolatorInfo
                         // and _rpUVAnimCustomDataStream* via
                         // RpUvAnim.h

// RWMBR/SDK/plugin/uvanim/stdkey.cpp free functions (4 ledger
// symbols, 0x25FB28..0x25FD50) reimplemented in UvAnimStdKey.cpp
// from the arm64 disassembly + DWARF of the locked target
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT yet
// verified on device. Claims are TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// DWARF decl lines in stdkey.cpp: Init 83 (returns
// RpUVAnimKeyFrame*), StreamRead 127 (RtAnimAnimation*),
// StreamWrite 190 (RwBool), StreamGetSize 249 (RwInt32).
//
// Stream format (TERAMATI): a discarded int32 header, the
// _rpUVAnimCustomData block (0x40), then per keyframe 28 bytes
// of reals (time at +0x08, data +0x0C..+0x23; pad24 at +0x24 is
// neither read nor written) and prevFrame as an int32 frame
// INDEX. Read multiplies the index by the 0x28 frame size;
// Write recovers it as (uint32)((prevFrame - pFrames) >> 3) *
// 0xCCCCCCCD truncated to int32 (exact for in-array frames).
// StreamGetSize is customDataSize + numFrames * 32 + 4.
//
// Quirks preserved (TERAMATI):
// - Init always returns nullptr, on every path, although its
//   DWARF return type is RpUVAnimKeyFrame*. prevFrame/time are
//   stored before the type dispatch, so they are set even for
//   an unknown typeID (which then initialises no data). The
//   dispatch compares animation->interpInfo->typeID against
//   the two interpolator-info globals, not literal constants.
//   If the linear init were to return nullptr, control falls
//   through to the param type check (the real linear init
//   returns its data pointer, so this is unreachable in game).
// - StreamRead discards the header int32 unread, and stores
//   the customData pointer into the animation before reading
//   any frame, so a mid-loop failure leaves it installed.
//   numFrames < 1 still reads header + customData and returns
//   the animation. No bounds check on the prevFrame index.
// - StreamWrite with a null/out-of-array prevFrame feeds the
//   raw byte difference through the logical-shift multiply
//   above, yielding a deterministic garbage index instead of
//   a negative one. Failure at any stage returns 0; success
//   (including numFrames < 1, after header + customData) is 1.
// - No null checks anywhere.
//
// Integration conflicts (do not edit those files from here):
// - RpUvAnim.cpp declares these four locally as void/void*/
//   int32; same mangling, but the callback fields it fills are
//   void*-returning (RpAnimBlend.h typedefs), so deduping to
//   this header needs casts at the two interpolator-info
//   initialisers.
// - tests/test_rp_uv_anim.cpp strong-defines all four as
//   fakes; linking it with UvAnimStdKey.cpp would duplicate
//   symbols until those fakes are made weak/removed.
// - tests/collision_stubs.cpp weak-stubs all four; the strong
//   definitions here win where linked.

VALIDATE_OFFSET(RpUVAnimKeyFrame, prevFrame, 0x0);
VALIDATE_OFFSET(RpUVAnimKeyFrame, pad24, 0x24);
VALIDATE_OFFSET(RtAnimAnimation, interpInfo, 0x0);
VALIDATE_OFFSET(RtAnimAnimation, customData, 0x20);
VALIDATE_OFFSET(RtAnimInterpolatorInfo, typeID, 0x0);

// --- stdkey.cpp API (addresses TERAMATI) -------------------------
RpUVAnimKeyFrame* RpUVAnimKeyFrameInit(
    const RtAnimAnimation* animation, RpUVAnimKeyFrame* keyFrame,
    RpUVAnimKeyFrame* prevFrame, float time,
    const RwMatrixTag* matrix); // 0x25FB28, always nullptr
RtAnimAnimation* RpUVAnimKeyFrameStreamRead(
    RwStream* stream, RtAnimAnimation* animation);
                                    // 0x25FBB4, null on failure
RwBool RpUVAnimKeyFrameStreamWrite(const RtAnimAnimation* animation,
                                   RwStream* stream);
                                    // 0x25FC7C, 1 / 0
int32 RpUVAnimKeyFrameStreamGetSize(const RtAnimAnimation* animation);
                                    // 0x25FD50, custom + 32*n + 4
