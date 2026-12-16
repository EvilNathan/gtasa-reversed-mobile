#pragma once

#include "ArrayState.h" // canonical SharedGPUResource/ArrayState

// SharedGPUResource -- original
// RWMBR/SDK/gl2toes2/ImplArrays.cpp:98 (DWARF), size 0x28.
// All 3 ledger SharedGPUResource symbols are reimplemented
// in SharedGPUResource.cpp from the arm64 disassembly of
// the locked target (SHA-256 12527bfd...): GetCurrentSize
// 0x250004, Construct 0x25004C, ctor 0x250BC0 (weak C2 in
// the original; no C1 symbol there, defining the ctor here
// also emits a weak C1). Status: reversed, NOT yet verified
// on device (verified only by Farhan after a real-device
// test).
// Claims are TERAMATI (DWARF/disassembly of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI. DWARF
// carries no member list for either class below, so member
// names are INFERENSI; offsets/sizes are TERAMATI.
//
// The SharedGPUResource layout itself (referenceCount
// +0x00, bufferSource +0x08, vertexGPU +0x10, indexGPU
// +0x18, firstArray +0x20) is reused from ArrayState.h,
// its current canonical owner, instead of being redefined
// here. A shared resource owns one preallocated vertex and
// one preallocated index buffer; Construct() packs every
// ArrayState in the firstArray list (nextGPUArray chain)
// into them, back to front.
//
// CONFLICTS / DEDUPE for the coordinator:
// - ArrayState.h still defines SharedGPUResource minimally
//   and says to move it out when reversed as its own class;
//   that move is NOT done here (only the 3 new files), so
//   ArrayState.h remains the layout owner for now.
// - tests/test_array_state.cpp defines strong
//   SharedGPUResource ctor/Construct stubs; they will
//   duplicate-symbol once SharedGPUResource.cpp joins the
//   test library and must become weak or be removed.
// - tests/collision_stubs.cpp has weak Construct/C1 stubs;
//   the real definitions win over those.
// - ArrayState.cpp reaches curPreallocSource through a
//   local asm-labelled declaration; it can include this
//   header instead. The global itself (0x891078, TU
//   ImplArrays.cpp) stays external/undefined here.
// - RQIndexBuffer.h cannot be included together with
//   ArrayState.h (ES2Shader.h's minimal RenderQueue
//   redefines RenderQueue.h's), so SharedGPUResource.cpp
//   reaches RQIndexBuffer/RQVertexBuffer Create/Update
//   through asm-labelled declarations, as ArrayState.cpp
//   does; switch to the canonical headers once that
//   RenderQueue dedupe lands.

// PreallocatedBuffers -- ImplArrays.cpp:28 (DWARF), size
// 0x110. Its ctor (:34) has no out-of-line symbol: it is
// inlined into SharedGPUResource's ctor (DWARF inlined
// subroutine at 0x250BF8) and reproduced there.
// ForceDeallocate (0x250CA0) is a separate, still
// unreversed ledger row and stays external.
class PreallocatedBuffers {
public:
    RQIndexBuffer* indexBuffers[16];   // 0x00
    RQVertexBuffer* vertexBuffers[16]; // 0x80
    int32 vertexBuffersUsed;           // 0x100, next slot
    int32 indexBuffersUsed;            // 0x104, next slot
    // 0x108: zeroed by the inlined ctor; ForceDeallocate
    // increments it and compares against vertexBuffersUsed
    // (TERAMATI there), hence the name (INFERENSI).
    int32 numDeallocated; // 0x108 (pad 0x10C..0x10F)

    // 0x250CA0, external (unreversed).
    bool ForceDeallocate(RQIndexBuffer* indexBuffer,
                         RQVertexBuffer* vertexBuffer);
};
VALIDATE_SIZE(PreallocatedBuffers, 0x110);
VALIDATE_OFFSET(PreallocatedBuffers, indexBuffers, 0x00);
VALIDATE_OFFSET(PreallocatedBuffers, vertexBuffers, 0x80);
VALIDATE_OFFSET(PreallocatedBuffers, vertexBuffersUsed,
                0x100);
VALIDATE_OFFSET(PreallocatedBuffers, indexBuffersUsed,
                0x104);
VALIDATE_OFFSET(PreallocatedBuffers, numDeallocated, 0x108);

// ImplArrays.cpp TU global, 0x891078, external.
extern PreallocatedBuffers* curPreallocSource
    asm("curPreallocSource");
