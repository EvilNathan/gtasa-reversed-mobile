#pragma once

#include "../../core/Types.h"
#include "RenderQueue.h" // canonical RenderQueue, renderQueue

// RenderQueueCppFree — the 2 remaining free functions of
// RWMBR/SDK/rq/RenderQueue.cpp (the RenderQueue class
// itself is in RenderQueue.cpp, the RQ_Command_* handlers
// attributed to RenderQueue.h in RenderQueueFree.cpp),
// reimplemented in RenderQueueCppFree.cpp from the arm64
// disassembly of the locked target (SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device (verified
// only by Farhan after a real-device test). Claims are
// TERAMATI (DWARF/disassembly/relocations of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI.
//
// CONFLICTS / DEDUPE for the coordinator:
// - RenderQueue.cpp reaches GraphicsThread through an
//   asm-labelled declaration in namespace rqext, and
//   ES2Shader.cpp / RQES2ShaderFree.cpp do the same for
//   RQ_CheckThread; all are compatible with the plain
//   declarations below and can include this header
//   instead. tests/test_render_queue.cpp stubs
//   GraphicsThread strong (separate test binary, fine).
// - The TU globals below are external: defined in the
//   original RenderQueue.cpp (DWARF lines 42..46), not
//   redefined here, so integration does not duplicate
//   them. OSSemaphore/OSThreadHandle are the DWARF type
//   names; void* is how RenderQueue.cpp already treats
//   them (INFERENSI typedefs).

// RenderQueue.cpp:43/44/45 (DWARF), external.
extern void* GraphicsFlushSemaphore;  // 0x89A220
extern void* GraphicsFinishSemaphore; // 0x89A228
extern bool KillGraphicsThread;       // 0x89A230
// ANDMain.cpp:113 (DWARF: int), external.
extern int32 IsAndroidPaused;         // 0x85DC5C

// 0x267968, RenderQueue.cpp:320, uint32 (DWARF). The
// graphics-thread main loop; arg is ignored (quirk).
// OS_ThreadMakeCurrent, OS_ThreadSetValue(renderQueue),
// then, unless KillGraphicsThread is already set, loops:
// while IsAndroidPaused, unmake-current and sleep 10000
// until unpaused, then make-current again; Process() the
// queue; if flushQueue, Process() again,
// RQIndexBuffer::SetSafe, RQVertexBuffer::SetSafe (that
// order), Reset(), clear flushQueue, post
// GraphicsFlushSemaphore; if finishQueue, Process()
// again, clear finishQueue, post
// GraphicsFinishSemaphore; sleep 30 only if the FIRST
// Process() of the iteration ran nothing (the flush/
// finish Process() results do not count: quirk); repeat
// until KillGraphicsThread. Exit unmakes current and
// returns 0; the thread value is never cleared (quirk).
// Sleep units are BELUM TERBUKTI here.
uint32 GraphicsThread(void* arg);

// 0x267D58, RenderQueue.cpp:426. A bare ret in this
// build: no thread check at all (quirk).
void RQ_CheckThread();
