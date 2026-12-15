#pragma once

#include "../../core/Types.h"

// RenderQueue — original RWMBR/SDK/rq/RenderQueue.h:63
// (DWARF), size 0x430, no vtable. All 11 ledger symbols
// (0x266F94..0x267CD4, C1/C2 and D1/D2 share addresses) are
// reimplemented in RenderQueue.cpp from the arm64
// disassembly of the locked target (SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device (verified
// only by Farhan after a real-device test).
// Claims are TERAMATI (DWARF/disassembly of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI.
//
// CONFLICTS / DEDUPE for the coordinator:
// - Renderer/ES2Shader.h carries a minimal RenderQueue
//   declaration (void Process()/Flush()) that conflicts
//   with this full definition if both headers are included
//   (Process really returns bool, DWARF; the mangling is
//   the same). Remove that declaration and include this
//   header there instead. RQTexture.cpp / EmuShader.cpp /
//   Streaming.cpp / Camera.cpp / Widget.cpp reach the queue
//   by offset or local declarations (BELUM TERBUKTI in
//   detail here); they should migrate to this header.
// - OSMutex (= void*, OSMutex.h:13) is also aliased in
//   Audio/AEAudioHardware.h and Audio/AEStreamThread.h;
//   identical alias redeclaration is legal C++.
// - The original header's inline queueing helpers
//   (ApplyQueued, QueueCommand, QueueDataAligned,
//   QueueAlign, QueueData, QueueMalloc, PrepareFor,
//   HasFree; RenderQueue.h:107..209, DWARF) have no
//   out-of-line symbols and are NOT reimplemented here:
//   their bodies only exist inlined at call sites in other
//   TUs (e.g. ES2Shader.cpp hand-rolls the same push).
//   BELUM TERBUKTI as standalone bodies.
// - The 50 RQ_Command_* handlers and the TU globals
//   (renderQueue, GraphicsThreadHandle,
//   GraphicsFlushSemaphore, GraphicsFinishSemaphore,
//   KillGraphicsThread, GraphicsThread) are external;
//   defined in the original RenderQueue.cpp / rq TUs.

// RenderQueue.h:52. Values TERAMATI (DWARF enumerators).
enum RQCommand : int32 {
    rqVertexBufferSelect = 0,
    rqVertexBufferCreate = 1,
    rqVertexBufferUpdate = 2,
    rqVertexBufferCPU = 3,
    rqVertexBufferDelete = 4,
    rqIndexBufferSelect = 5,
    rqIndexBufferCreate = 6,
    rqIndexBufferUpdate = 7,
    rqIndexBufferCPU = 8,
    rqIndexBufferDelete = 9,
    rqVertexStateCreate = 10,
    rqVertexStateApply = 11,
    rqVertexStateDelete = 12,
    rqSetVertexDescription = 13,
    rqDrawIndexed = 14,
    rqDrawNonIndexed = 15,
    rqBuildShader = 16,
    rqSelectShader = 17,
    rqDeleteShader = 18,
    rqInitTexture = 19,
    rqTextureMipMode = 20,
    rqTextureWrap = 21,
    rqTextureMip = 22,
    rqTextureAniso = 23,
    rqSelectTexture = 24,
    rqDeleteTexture = 25,
    rqTargetCreate = 26,
    rqTargetSelect = 27,
    rqTargetDelete = 28,
    rqTargetViewport = 29,
    rqTargetClear = 30,
    rqTargetScissor = 31,
    rqEnableDepthRead = 32,
    rqEnableDepthWrite = 33,
    rqEnableBlend = 34,
    rqBlendFunc = 35,
    rqDepthFunc = 36,
    rqSetCull = 37,
    rqDisableCull = 38,
    rqSetAlphaTest = 39,
    rqSetZBias = 40,
    rqSetWindingOrder = 41,
    rqFree = 42,
    rqCopy = 43,
    rqInit = 44,
    rqReadPixels = 45,
    rqSwapBuffers = 46,
    rqDebugMarker = 47,
    rqShutdown = 48,
    rqCleanup = 49,
    RQC_MAX = 50,
};

// RenderQueue.h:60.
using RQCommandFunction = void (*)(char*&);
// OSMutex.h:13 (typedef void*).
using OSMutex = void*;

class RenderQueue {
public:
    RQCommandFunction commands[50]; // 0x000
    int32 commandSizes[50];         // 0x190 (-1 = variable)
    const char* commandNames[50];   // 0x258
    bool multiThread;               // 0x3E8
    bool useMutex;                  // 0x3E9
    // pad 0x3EA..0x3EF (uninitialised by the ctor)
    OSMutex commandMutex;           // 0x3F0
    char* queueStart;               // 0x3F8
    char* queueEnd;                 // 0x400
    char* renderPointer;            // 0x408 (consumer)
    bool flushQueue;                // 0x410
    bool finishQueue;               // 0x411
    // pad 0x412..0x417 (uninitialised by the ctor)
    char* mainPointer;              // 0x418 (committed)
    char* mainWorkPointer;          // 0x420 (producer cursor)
    RQCommand curQueueingCommand;   // 0x428 (ctor does NOT
                                    // initialise it: quirk)

    RenderQueue();                  // RenderQueue.h:88
    ~RenderQueue();                 // RenderQueue.h:89
    // Reads a uint16 opcode at p, advances p by 4 (upper
    // two bytes ignored: quirk), calls commands[opcode]
    // with p by reference, returns the advanced p. No
    // bounds check on the opcode (quirk).
    char* ProcessCommand(char* p);  // RenderQueue.h:92
    // Drains commands while renderPointer < mainPointer
    // (unsigned compare); returns whether any ran.
    bool Process();                 // RenderQueue.h:95
    // Atomically rewinds main/mainWork/render pointers to
    // queueStart (fetch_sub of the snapshot delta, so a
    // concurrent advance is preserved: quirk).
    void Reset();                   // RenderQueue.h:98
    // multiThread: sets flushQueue and waits on
    // GraphicsFlushSemaphore (the graphics thread rewinds
    // the pointers). Otherwise identical to Reset().
    void Flush();                   // RenderQueue.h:101
    // multiThread only: sets finishQueue and waits on
    // GraphicsFinishSemaphore; otherwise a no-op.
    void Finish();                  // RenderQueue.h:104
    // Static (DWARF: no this). Allocates renderQueue; if
    // multiThread, creates both semaphores and launches
    // GraphicsThread.
    static void Initialize();       // RenderQueue.h:220
    // Static. Stops the graphics thread if multiThread,
    // then frees the queue buffer and deletes renderQueue
    // WITHOUT calling its destructor and without nulling
    // the global (quirks). Dereferences renderQueue
    // unchecked first (quirk).
    static void Kill();             // RenderQueue.h:223
};
VALIDATE_SIZE(RenderQueue, 0x430);
VALIDATE_OFFSET(RenderQueue, commands, 0x000);
VALIDATE_OFFSET(RenderQueue, commandSizes, 0x190);
VALIDATE_OFFSET(RenderQueue, commandNames, 0x258);
VALIDATE_OFFSET(RenderQueue, multiThread, 0x3E8);
VALIDATE_OFFSET(RenderQueue, useMutex, 0x3E9);
VALIDATE_OFFSET(RenderQueue, commandMutex, 0x3F0);
VALIDATE_OFFSET(RenderQueue, queueStart, 0x3F8);
VALIDATE_OFFSET(RenderQueue, queueEnd, 0x400);
VALIDATE_OFFSET(RenderQueue, renderPointer, 0x408);
VALIDATE_OFFSET(RenderQueue, flushQueue, 0x410);
VALIDATE_OFFSET(RenderQueue, finishQueue, 0x411);
VALIDATE_OFFSET(RenderQueue, mainPointer, 0x418);
VALIDATE_OFFSET(RenderQueue, mainWorkPointer, 0x420);
VALIDATE_OFFSET(RenderQueue, curQueueingCommand, 0x428);

// TU globals (RenderQueue.cpp:42..46, DWARF), external.
extern RenderQueue* renderQueue;    // 0x89A238
