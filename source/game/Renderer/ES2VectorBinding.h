#pragma once

#include "ES2Shader.h" // canonical ES2VectorBinding (reused)

// ES2VectorBinding::Apply — original RWMBR/SDK/rq/es2/RQES2.h
// (struct decl line 42, ctor line 46, DWARF), symbol
// _ZN16ES2VectorBinding5ApplyEj at 0x263178 (472 bytes, weak
// in the original: defined in the header), reimplemented in
// ES2VectorBinding.cpp from the arm64 disassembly of the
// locked target (SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device (verified only
// by Farhan after a real-device test).
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Layout (TERAMATI, DWARF + ES2Shader.h): size 0x1C, derived
// from ES2RQShaderBinding; uniformID int32 at 0x00, isDirty
// bool at 0x04 (pad 0x05..0x07), value RQVector at 0x08,
// numVals uint32 at 0x18. Inline ctor (no symbol): uniformID
// = -2, isDirty = true, value = (1,1,1,1), numVals = 4. The
// definition lives in ES2Shader.h and is reused here, not
// duplicated; offsets are pinned again below.
//
// Behaviour (TERAMATI, whole 472-byte body): Apply(index)
// enqueues one vector subcommand into the renderQueue
// producer stream at mainWorkPointer (+0x420); it does NOT
// call glUniform*, reserve/flush/commit/process the queue,
// or mirror the opcode at +0x428 (the caller, ES2Shader::
// Select, reserves and commits — INFERENSI from that TU).
// - !isDirty: return, nothing touched.
// - uniformID == -1: return, isDirty stays set (quirk). Any
//   other value passes, including the ctor sentinel -2
//   (quirk); uniformID itself is never written to the stream,
//   the caller's index is written verbatim instead.
// - numVals outside 1..4 (unsigned switch on numVals-1):
//   nothing enqueued, but isDirty is cleared (quirk).
// - numVals 1..4: write int32 opcode numVals-1, int32 index,
//   align the cursor up to 8, write the payload below,
//   advance the cursor past the payload slot, clear isDirty.
//   Payload slots are 8 bytes (numVals 1..2) or 16 bytes
//   (numVals 3..4) and are only partly written (quirks kept
//   exactly; unwritten bytes keep whatever the stream held):
//     numVals 1: value.arr[0] at +0; +4..+7 unwritten.
//     numVals 2: value.arr[0] at +0; +4..+7 unwritten
//                (arr[1] is NOT written).
//     numVals 3: value.arr[2] at +8, then value.arr[0] at
//                +0; +4..+7 and +12..+15 unwritten
//                (arr[1] is NOT written).
//     numVals 4: all 16 bytes of value at +0.
//   Why arr[1] is missing for numVals 2..3 (original source
//   shape) is BELUM TERBUKTI; the writes above are TERAMATI.
//
// CONFLICTS for the coordinator:
// - ES2Shader.h's comment calls Apply "External 0x263178";
//   with this TU it is now defined here. tests/
//   test_es2_shader.cpp carries a strong Apply stub and
//   tests/collision_stubs.cpp a weak one: do not link the
//   strong stub together with this TU.
// - RenderQueue.h (canonical, mainWorkPointer at +0x420)
//   cannot be included together with ES2Shader.h (its minimal
//   RenderQueue declaration conflicts), so the .cpp reaches
//   the cursor by offset, as ES2Shader.cpp does.

VALIDATE_SIZE(ES2VectorBinding, 0x1C);
VALIDATE_OFFSET(ES2VectorBinding, uniformID, 0x00);
VALIDATE_OFFSET(ES2VectorBinding, isDirty, 0x04);
VALIDATE_OFFSET(ES2VectorBinding, value, 0x08);
VALIDATE_OFFSET(ES2VectorBinding, numVals, 0x18);
