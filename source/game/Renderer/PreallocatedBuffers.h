#pragma once

#include "SharedGPUResource.h" // canonical PreallocatedBuffers

// PreallocatedBuffers::ForceDeallocate — original
// RWMBR/SDK/gl2toes2/ImplArrays.cpp:77 (DWARF), weak symbol
// _ZN19PreallocatedBuffers15ForceDeallocateEP13RQIndexBuffer
// P14RQVertexBuffer at 0x250CA0 (208 bytes), the only ledger
// PreallocatedBuffers symbol, reimplemented in
// PreallocatedBuffers.cpp from the arm64 disassembly of the
// locked target (SHA-256 12527bfd...). The ctor (:34),
// VAllocate (:44), IAllocate (:48), Full (:52) and
// Deallocate (:56) have no out-of-line symbols (inline in
// the original) and are not reimplemented here.
// Status: reversed, NOT yet verified on device (verified
// only by Farhan after a real-device test).
// Claims are TERAMATI (DWARF/disassembly of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI.
//
// Layout (TERAMATI, DWARF ImplArrays.cpp:28, size 0x110,
// no vtable): indexBuffers RQIndexBuffer*[16] at 0x00,
// vertexBuffers RQVertexBuffer*[16] at 0x80, curVHandout
// int at 0x100, curIHandout int at 0x104, numDeallocated
// int at 0x108 (pad 0x10C..0x10F). The definition is reused
// from SharedGPUResource.h, its current canonical owner,
// instead of being duplicated here; that header names the
// 0x100/0x104 members vertexBuffersUsed/indexBuffersUsed
// (INFERENSI names, same offsets/types).
//
// Behaviour (TERAMATI): ++numDeallocated is stored first,
// then compared against curVHandout ONLY (curIHandout is
// never read: quirk/asymmetry kept).
// - Equal: every non-null slot of both arrays is passed to
//   RQIndexBuffer::Delete (0x26897C) / RQVertexBuffer::
//   Delete (0x268328), interleaved per slot (index then
//   vertex), and nulled; null slots are skipped. The two
//   arguments are ignored entirely. Returns true (the
//   caller in ~ArrayState then deletes this object).
//   numDeallocated is NOT reset, so later calls keep
//   counting past curVHandout and never purge again unless
//   the counters are changed externally (quirk kept).
// - Not equal: each slot equal to the matching argument is
//   Deleted and nulled, interleaved per slot. There is no
//   null check on this path: a null argument matches every
//   null slot and Delete(nullptr) is called once per such
//   slot, and a duplicated pointer is Deleted once per
//   matching slot (quirks kept). Returns false.
// The increment wraps as 32-bit (signed overflow in the
// original; reproduced with unsigned arithmetic).
//
// CONFLICTS / DEDUPE for the coordinator:
// - SharedGPUResource.h owns the PreallocatedBuffers
//   definition and declares ForceDeallocate; this header
//   only documents/re-pins it. Rename vertexBuffersUsed /
//   indexBuffersUsed there to the DWARF names curVHandout /
//   curIHandout when convenient (SharedGPUResource.cpp and
//   its test use the current names).
// - RQIndexBuffer.h cannot be included together with
//   ArrayState.h (pulled in via SharedGPUResource.h), so
//   the .cpp reaches the two Delete functions through
//   asm-labelled declarations, as ArrayState.cpp does;
//   switch to the canonical headers once that RenderQueue
//   dedupe lands.
// - ArrayState.cpp already calls this through its own
//   asm-labelled free-function declaration; compatible.
//
// BELUM TERBUKTI: the exact source spelling of the loops
// (only the interleaved per-slot order is observable), and
// whether the curVHandout-only comparison is intentional
// source logic or an original bug (kept either way).

VALIDATE_SIZE(PreallocatedBuffers, 0x110);
VALIDATE_OFFSET(PreallocatedBuffers, indexBuffers, 0x00);
VALIDATE_OFFSET(PreallocatedBuffers, vertexBuffers, 0x80);
VALIDATE_OFFSET(PreallocatedBuffers, vertexBuffersUsed,
                0x100);
VALIDATE_OFFSET(PreallocatedBuffers, indexBuffersUsed,
                0x104);
VALIDATE_OFFSET(PreallocatedBuffers, numDeallocated, 0x108);
