#pragma once

#include "../../core/Types.h"
#include "AnimBlendNode.h" // CAnimBlendNode
#include "RpAnimBlend.h"   // RpClump, RwFrame, RpHAnimBlendInterpFrame,
                           // CAnimBlendAssociation, AnimBlendFrameData

// Animation/AnimBlendUpdate.cpp in the original (DWARF decl lines
// 203..1866). Bodies in AnimBlendUpdate.cpp from the arm64
// disassembly at 0x464624..0x466664. Status: reversed, NOT yet
// verified on device (see ledger).
//
// AnimBlendFrameData::Flags bits used here (TERAMATI usage; names
// INFERENSI, so no enum is invented):
//   0x02 rotation write skipped
//   0x04 translation write skipped
//   0x08 velocity-extraction frame (root): with a velocity pointer
//        set on gpAnimBlendClump the velocity paths run instead
//   0x10 full (xyz) velocity extraction; without it only x/y are
//        extracted (and the skinned z translation is clamped)
//   0x20 was offscreen (set by the offscreen path, cleared after
//        the next on-screen update; triggers node resync)
//   0x40 compressed animations (callback selection)
//   0x80 set on frame 0 by every RpAnimBlendClumpUpdateAnimations
//        call that has at least one association
// Association m_bitsFlag bits used here (TERAMATI): 0x0001 playing,
// 0x0002 repeat, 0x0004 blend-out, 0x0008 blend out on finish,
// 0x0010 partial, 0x0020 sync, 0x0040 velocity extraction,
// 0x0080 extract x velocity too, 0x0400 excluded from the partial
// blend sum in the skinned velocity paths, 0x2000 excluded from
// translation accumulation in the partial velocity paths.

// DWARF AnimBlendUpdate.cpp:203, size 0x68. Passed as the void*
// data to every frame callback; the node pointers are advanced by
// one node per frame callback (TERAMATI), so after ForAllFrames
// each entry points past the last frame's node.
struct AnimBlendUpdateData {
    int32 includePartial = 0; // 0x00
    uint32 pad0 = 0;          // 0x04
    CAnimBlendNode* apAnimBlendNodeArrays[12] = {}; // 0x08, null-term.
};
VALIDATE_SIZE(AnimBlendUpdateData, 0x68);
VALIDATE_OFFSET(AnimBlendUpdateData, includePartial, 0x0);
VALIDATE_OFFSET(AnimBlendUpdateData, apAnimBlendNodeArrays, 0x8);

// 0x464624. bOnScreen=false runs only the velocity frame.
void RpAnimBlendClumpUpdateAnimations(RpClump* pClump, float fTimeStep,
                                      bool bOnScreen);

// 0x46623C. First association, or nullptr when the clump is not
// initialised or has none. (Overload of the flags version in
// RpAnimBlend.h, which lives in RpAnimBlendClump.cpp.)
CAnimBlendAssociation* RpAnimBlendClumpGetFirstAssociation(RpClump* pClump);

// Frame callbacks. Static in the original (_ZL mangling, kept via
// asm labels in the .cpp); declared here so tests can call them.
void FrameUpdateCallBackCompressedSkinned(AnimBlendFrameData* pFrameData,
                                          void* pData); // 0x4649B0
void FrameUpdateCallBackCompressedNonSkinned(AnimBlendFrameData* pFrameData,
                                             void* pData); // 0x464F10
void FrameUpdateCallBackSkinned(AnimBlendFrameData* pFrameData,
                                void* pData); // 0x465448
void FrameUpdateCallBackNonSkinned(AnimBlendFrameData* pFrameData,
                                   void* pData); // 0x4659E8
void FrameUpdateCallBackOffscreen(AnimBlendFrameData* pFrameData,
                                  void* pData); // 0x46621C
void FrameUpdateCallBackWithVelocityExtractionSkinned(
    AnimBlendFrameData* pFrameData, void* pData); // 0x466280

// Animation/MemoryHeap.cpp:797 in the original, 0x6F7350: a tail
// call to memcpy. Declared/defined here only because this batch
// may not touch MemoryHeap.h/.cpp; move it there when integrating.
void ScratchPadMemcpy(void* dest, void* src, unsigned long size);
