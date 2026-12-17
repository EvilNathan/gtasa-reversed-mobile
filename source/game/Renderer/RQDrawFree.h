#pragma once

#include "../../core/Types.h"
#include "RenderQueue.h" // RQCommand, RenderQueue, renderQueue

// RQDrawFree — the 2 free functions of the original
// RWMBR/SDK/rq/RQDraw.cpp (0x268D54, 0x268E78, 292 bytes
// each; the whole ledger file). Reimplemented in
// RQDrawFree.cpp from the arm64 disassembly of the locked
// target (SHA-256 12527bfd...). Status: reversed, NOT yet
// verified on device (verified only by Farhan after a
// real-device test). Claims are TERAMATI (DWARF/disassembly/
// relocations of the locked build) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Both functions first call shader->Select() (virtual slot
// 6, vtable +0x30; RQShader size 0x08, vptr only), then
// enqueue one command through the inlined RenderQueue push
// (QueueCommand/QueueData/ApplyQueued, RenderQueue.h:
// 107..209, no out-of-line symbols): curQueueingCommand and
// the uint32 opcode at mainWorkPointer, the payload fields
// in order, then under the optional mutex (useMutex 0x3E9 /
// commandMutex 0x3F0, OS_MutexObtain 0x31B5A0 /
// OS_MutexRelease 0x31B5B4) atomically advance mainPointer
// (0x418) by mainWorkPointer (0x420) - mainPointer
// (ldaxr/stlxr fetch_add), Process() (0x2677D4, bool result
// ignored) unless multiThread (0x3E8), and Flush()
// (0x267878, tail call) when mainPointer + 0x400 passes
// queueEnd (0x400, unsigned compare). Layout is pinned by
// VALIDATE_SIZE/OFFSET in RenderQueue.h; no new struct is
// mirrored here. Parameter names are INFERENSI from the
// ArrayState call sites (DWARF carries no parameter names).
//
// Quirks kept: no null check on shader (its vptr is
// dereferenced first) or on renderQueue (0x89A238); no
// PrepareFor/bounds check before writing, so a full queue
// is written past queueEnd and only flushed afterwards;
// mode/count/first/indexOffset are queued as-is with no
// validation (indexOffset is never dereferenced and may be
// a plain byte offset or nullptr); useMutex is read again
// for the release, so the obtain/release pair is not
// latched.
//
// CONFLICTS / DEDUPE for the coordinator:
// - RQShader (canonical in ES2Shader.h) and RQDrawMode
//   (canonical in ArrayState.h, RQEnums.h:39) are only
//   forward-declared here: both headers pull in ES2Shader.h,
//   whose minimal RenderQueue redefines the canonical
//   RenderQueue.h included above. The .cpp therefore calls
//   Select through its TERAMATI vtable slot. Once that
//   minimal declaration is removed, include ArrayState.h
//   and call shader->Select() directly; the mangling is
//   unchanged. Including ArrayState.h/ES2Shader.h alongside
//   this header completes both types.
// - ArrayState.cpp / EmuImmRendering.cpp reach these
//   functions through asm-labelled declarations; they are
//   compatible and can include this header instead.
// - tests/collision_stubs.cpp weak-stubs both symbols
//   (stub_we_arraystate__0/__1); the strong definitions
//   here win. tests/test_array_state.cpp defines STRONG
//   stubs of both: linking it together with RQDrawFree.cpp
//   duplicates the symbols, drop those stubs then.
// - The command handlers RQ_Command_rqDrawIndexed /
//   rqDrawNonIndexed (RQES2Buffer.cpp) consume the payloads
//   queued here; their layouts match (mode/count/offset
//   and mode/first/count).

class RQShader;
enum RQDrawMode : int32;

// 0x268D54, RQDraw.cpp:13. shader->Select(), then enqueue
// {rqDrawIndexed (14), mode, count, indexOffset} (20 bytes).
void RQDrawIndexed(RQShader* shader, RQDrawMode mode,
                   uint32 count, void* indexOffset);

// 0x268E78, RQDraw.cpp:30. shader->Select(), then enqueue
// {rqDrawNonIndexed (15), mode, first, count} (16 bytes).
void RQDrawNonIndexed(RQShader* shader, RQDrawMode mode,
                      uint32 first, uint32 count);
