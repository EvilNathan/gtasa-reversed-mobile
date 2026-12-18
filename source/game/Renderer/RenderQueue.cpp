#include "RenderQueue.h"

#include <cstdlib>
#include <cstring>
#include <new>

// RenderQueue, reversed from libGTASA.so arm64 (locked
// SHA-256 12527bfd...). Status: reversed, NOT verified on
// device. Quirks of the original are kept and noted inline.

namespace rqext { // external symbols, original mangled names
// Command handlers (rq TUs, unreversed here). The ctor
// table below is TERAMATI slot by slot from the GOT
// relocations the original ctor loads.
void RQ_Command_rqVertexBufferSelect(char*& p)
    asm("_Z31RQ_Command_rqVertexBufferSelectRPc");
void RQ_Command_rqVertexBufferCreate(char*& p)
    asm("_Z31RQ_Command_rqVertexBufferCreateRPc");
void RQ_Command_rqVertexBufferUpdate(char*& p)
    asm("_Z31RQ_Command_rqVertexBufferUpdateRPc");
void RQ_Command_rqVertexBufferCPU(char*& p)
    asm("_Z28RQ_Command_rqVertexBufferCPURPc");
void RQ_Command_rqVertexBufferDelete(char*& p)
    asm("_Z31RQ_Command_rqVertexBufferDeleteRPc");
void RQ_Command_rqIndexBufferSelect(char*& p)
    asm("_Z30RQ_Command_rqIndexBufferSelectRPc");
void RQ_Command_rqIndexBufferCreate(char*& p)
    asm("_Z30RQ_Command_rqIndexBufferCreateRPc");
void RQ_Command_rqIndexBufferUpdate(char*& p)
    asm("_Z30RQ_Command_rqIndexBufferUpdateRPc");
void RQ_Command_rqIndexBufferCPU(char*& p)
    asm("_Z27RQ_Command_rqIndexBufferCPURPc");
void RQ_Command_rqIndexBufferDelete(char*& p)
    asm("_Z30RQ_Command_rqIndexBufferDeleteRPc");
void RQ_Command_rqVertexStateCreate(char*& p)
    asm("_Z30RQ_Command_rqVertexStateCreateRPc");
void RQ_Command_rqVertexStateApply(char*& p)
    asm("_Z29RQ_Command_rqVertexStateApplyRPc");
void RQ_Command_rqVertexStateDelete(char*& p)
    asm("_Z30RQ_Command_rqVertexStateDeleteRPc");
void RQ_Command_rqSetVertexDescription(char*& p)
    asm("_Z33RQ_Command_rqSetVertexDescriptionRPc");
void RQ_Command_rqDrawIndexed(char*& p)
    asm("_Z24RQ_Command_rqDrawIndexedRPc");
void RQ_Command_rqDrawNonIndexed(char*& p)
    asm("_Z27RQ_Command_rqDrawNonIndexedRPc");
void RQ_Command_rqBuildShader(char*& p)
    asm("_Z24RQ_Command_rqBuildShaderRPc");
void RQ_Command_rqSelectShader(char*& p)
    asm("_Z25RQ_Command_rqSelectShaderRPc");
void RQ_Command_rqDeleteShader(char*& p)
    asm("_Z25RQ_Command_rqDeleteShaderRPc");
void RQ_Command_rqInitTexture(char*& p)
    asm("_Z24RQ_Command_rqInitTextureRPc");
void RQ_Command_rqTextureMipMode(char*& p)
    asm("_Z27RQ_Command_rqTextureMipModeRPc");
void RQ_Command_rqTextureWrap(char*& p)
    asm("_Z24RQ_Command_rqTextureWrapRPc");
void RQ_Command_rqTextureMip(char*& p)
    asm("_Z23RQ_Command_rqTextureMipRPc");
void RQ_Command_rqTextureAniso(char*& p)
    asm("_Z25RQ_Command_rqTextureAnisoRPc");
void RQ_Command_rqSelectTexture(char*& p)
    asm("_Z26RQ_Command_rqSelectTextureRPc");
void RQ_Command_rqDeleteTexture(char*& p)
    asm("_Z26RQ_Command_rqDeleteTextureRPc");
void RQ_Command_rqTargetCreate(char*& p)
    asm("_Z25RQ_Command_rqTargetCreateRPc");
void RQ_Command_rqTargetSelect(char*& p)
    asm("_Z25RQ_Command_rqTargetSelectRPc");
void RQ_Command_rqTargetDelete(char*& p)
    asm("_Z25RQ_Command_rqTargetDeleteRPc");
void RQ_Command_rqTargetViewport(char*& p)
    asm("_Z27RQ_Command_rqTargetViewportRPc");
void RQ_Command_rqTargetClear(char*& p)
    asm("_Z24RQ_Command_rqTargetClearRPc");
void RQ_Command_rqTargetScissor(char*& p)
    asm("_Z26RQ_Command_rqTargetScissorRPc");
void RQ_Command_rqEnableDepthRead(char*& p)
    asm("_Z28RQ_Command_rqEnableDepthReadRPc");
void RQ_Command_rqEnableDepthWrite(char*& p)
    asm("_Z29RQ_Command_rqEnableDepthWriteRPc");
void RQ_Command_rqEnableBlend(char*& p)
    asm("_Z24RQ_Command_rqEnableBlendRPc");
void RQ_Command_rqBlendFunc(char*& p)
    asm("_Z22RQ_Command_rqBlendFuncRPc");
void RQ_Command_rqDepthFunc(char*& p)
    asm("_Z22RQ_Command_rqDepthFuncRPc");
void RQ_Command_rqSetCull(char*& p)
    asm("_Z20RQ_Command_rqSetCullRPc");
void RQ_Command_rqDisableCull(char*& p)
    asm("_Z24RQ_Command_rqDisableCullRPc");
void RQ_Command_rqSetAlphaTest(char*& p)
    asm("_Z25RQ_Command_rqSetAlphaTestRPc");
void RQ_Command_rqSetZBias(char*& p)
    asm("_Z21RQ_Command_rqSetZBiasRPc");
void RQ_Command_rqSetWindingOrder(char*& p)
    asm("_Z28RQ_Command_rqSetWindingOrderRPc");
void RQ_Command_rqFree(char*& p)
    asm("_Z17RQ_Command_rqFreeRPc");
void RQ_Command_rqCopy(char*& p)
    asm("_Z17RQ_Command_rqCopyRPc");
void RQ_Command_rqInit(char*& p)
    asm("_Z17RQ_Command_rqInitRPc");
void RQ_Command_rqReadPixels(char*& p)
    asm("_Z23RQ_Command_rqReadPixelsRPc");
void RQ_Command_rqSwapBuffers(char*& p)
    asm("_Z24RQ_Command_rqSwapBuffersRPc");
void RQ_Command_rqDebugMarker(char*& p)
    asm("_Z24RQ_Command_rqDebugMarkerRPc");
void RQ_Command_rqShutdown(char*& p)
    asm("_Z21RQ_Command_rqShutdownRPc");
void RQ_Command_rqCleanup(char*& p)
    asm("_Z20RQ_Command_rqCleanupRPc");

// OS wrapper (unreversed).
OSMutex OS_MutexCreate(const char* name)
    asm("_Z14OS_MutexCreatePKc"); // 0x31B4C0
void OS_MutexObtain(void* mutex) asm("_Z14OS_MutexObtainPv");
void OS_MutexRelease(void* mutex) asm("_Z15OS_MutexReleasePv");
void* OS_SemaphoreCreate() asm("_Z18OS_SemaphoreCreatev");
void OS_SemaphoreWait(void* sem) asm("_Z16OS_SemaphoreWaitPv");
void OS_ThreadUnmakeCurrent()
    asm("_Z22OS_ThreadUnmakeCurrentv"); // 0x31E1CC
void OS_ThreadWait(void* thread) asm("_Z13OS_ThreadWaitPv");
void OS_ThreadClose(void* thread) asm("_Z14OS_ThreadClosePv");
// OSThread.h:14 (DWARF); enumerators as in
// Audio/AEStreamThread.cpp.
enum OSThreadPriority : int32 {
    OSTP_LOW = 0,
    OSTP_NORMAL = 1,
    OSTP_HIGH = 2,
    OSTP_MAX = 3,
};
void* OS_ThreadLaunch(uint32 (*func)(void*), void* arg,
                      uint32 stackSize, const char* name,
                      int32 a, OSThreadPriority priority)
    asm("_Z15OS_ThreadLaunchPFjPvES_jPKci16OSThreadPriority");

bool IsLowSpecDevice() asm("_Z15IsLowSpecDevicev"); // 0x285130
uint32 GraphicsThread(void* arg)
    asm("_Z14GraphicsThreadPv"); // 0x267968, same TU

// TU globals (RenderQueue.cpp:42..46), external so
// integration does not duplicate them.
extern void* GraphicsThreadHandle asm("GraphicsThreadHandle");
extern void* GraphicsFlushSemaphore
    asm("GraphicsFlushSemaphore");
extern void* GraphicsFinishSemaphore
    asm("GraphicsFinishSemaphore");
extern bool KillGraphicsThread asm("KillGraphicsThread");
} // namespace rqext

// Definisi storage TU ini (0x89A238, 8 B .bss): sebelumnya
// hanya extern di semua TU, sehingga referensi rev mengikat
// objek libGTASA.so asli dan rev_renderQueue adapter tidak
// ada. rqInit mengalokasikannya.
RenderQueue* renderQueue asm("renderQueue"); // 0x89A238

namespace {
// Command table TERAMATI from the ctor: handler, payload
// size (-1 = variable-length, INFERENSI from the values),
// and name per opcode, in RQCommand order.
const RQCommandFunction kCommands[50] = {
        rqext::RQ_Command_rqVertexBufferSelect,
        rqext::RQ_Command_rqVertexBufferCreate,
        rqext::RQ_Command_rqVertexBufferUpdate,
        rqext::RQ_Command_rqVertexBufferCPU,
        rqext::RQ_Command_rqVertexBufferDelete,
        rqext::RQ_Command_rqIndexBufferSelect,
        rqext::RQ_Command_rqIndexBufferCreate,
        rqext::RQ_Command_rqIndexBufferUpdate,
        rqext::RQ_Command_rqIndexBufferCPU,
        rqext::RQ_Command_rqIndexBufferDelete,
        rqext::RQ_Command_rqVertexStateCreate,
        rqext::RQ_Command_rqVertexStateApply,
        rqext::RQ_Command_rqVertexStateDelete,
        rqext::RQ_Command_rqSetVertexDescription,
        rqext::RQ_Command_rqDrawIndexed,
        rqext::RQ_Command_rqDrawNonIndexed,
        rqext::RQ_Command_rqBuildShader,
        rqext::RQ_Command_rqSelectShader,
        rqext::RQ_Command_rqDeleteShader,
        rqext::RQ_Command_rqInitTexture,
        rqext::RQ_Command_rqTextureMipMode,
        rqext::RQ_Command_rqTextureWrap,
        rqext::RQ_Command_rqTextureMip,
        rqext::RQ_Command_rqTextureAniso,
        rqext::RQ_Command_rqSelectTexture,
        rqext::RQ_Command_rqDeleteTexture,
        rqext::RQ_Command_rqTargetCreate,
        rqext::RQ_Command_rqTargetSelect,
        rqext::RQ_Command_rqTargetDelete,
        rqext::RQ_Command_rqTargetViewport,
        rqext::RQ_Command_rqTargetClear,
        rqext::RQ_Command_rqTargetScissor,
        rqext::RQ_Command_rqEnableDepthRead,
        rqext::RQ_Command_rqEnableDepthWrite,
        rqext::RQ_Command_rqEnableBlend,
        rqext::RQ_Command_rqBlendFunc,
        rqext::RQ_Command_rqDepthFunc,
        rqext::RQ_Command_rqSetCull,
        rqext::RQ_Command_rqDisableCull,
        rqext::RQ_Command_rqSetAlphaTest,
        rqext::RQ_Command_rqSetZBias,
        rqext::RQ_Command_rqSetWindingOrder,
        rqext::RQ_Command_rqFree,
        rqext::RQ_Command_rqCopy,
        rqext::RQ_Command_rqInit,
        rqext::RQ_Command_rqReadPixels,
        rqext::RQ_Command_rqSwapBuffers,
        rqext::RQ_Command_rqDebugMarker,
        rqext::RQ_Command_rqShutdown,
        rqext::RQ_Command_rqCleanup,
};
const char* const kCommandNames[50] = {
        "rqVertexBufferSelect",
        "rqVertexBufferCreate",
        "rqVertexBufferUpdate",
        "rqVertexBufferCPU",
        "rqVertexBufferDelete",
        "rqIndexBufferSelect",
        "rqIndexBufferCreate",
        "rqIndexBufferUpdate",
        "rqIndexBufferCPU",
        "rqIndexBufferDelete",
        "rqVertexStateCreate",
        "rqVertexStateApply",
        "rqVertexStateDelete",
        "rqSetVertexDescription",
        "rqDrawIndexed",
        "rqDrawNonIndexed",
        "rqBuildShader",
        "rqSelectShader",
        "rqDeleteShader",
        "rqInitTexture",
        "rqTextureMipMode",
        "rqTextureWrap",
        "rqTextureMip",
        "rqTextureAniso",
        "rqSelectTexture",
        "rqDeleteTexture",
        "rqTargetCreate",
        "rqTargetSelect",
        "rqTargetDelete",
        "rqTargetViewport",
        "rqTargetClear",
        "rqTargetScissor",
        "rqEnableDepthRead",
        "rqEnableDepthWrite",
        "rqEnableBlend",
        "rqBlendFunc",
        "rqDepthFunc",
        "rqSetCull",
        "rqDisableCull",
        "rqSetAlphaTest",
        "rqSetZBias",
        "rqSetWindingOrder",
        "rqFree",
        "rqCopy",
        "rqInit",
        "rqReadPixels",
        "rqSwapBuffers",
        "rqDebugMarker",
        "rqShutdown",
        "rqCleanup",
};
const int32 kCommandSizes[50] = {
    8, 8, -1, -1, 8, 8, 8, -1, -1, 8, 152, 8, 8, 144, 16,
    12, 28, -1, 8, 8, 12, 16, -1, 12, 12, 8, 8, 8, 8, 16,
    28, 16, 4, 4, 4, 8, 4, 4, 4, 8, 4, 4, 4, 12, 0, 20, 0,
    0, 0, 0};

// Shared body of Reset() and single-threaded Flush()
// (identical code in the original). Each pointer is
// rewound by atomically subtracting its snapshot offset
// from queueStart, in main/mainWork/render order, under
// the optional mutex.
void RewindPointers(RenderQueue& q) {
    if (q.useMutex)
        rqext::OS_MutexObtain(q.commandMutex);
    __atomic_fetch_sub(
        reinterpret_cast<int64*>(&q.mainPointer),
        (int64)(q.mainPointer - q.queueStart),
        __ATOMIC_ACQ_REL);
    __atomic_fetch_sub(
        reinterpret_cast<int64*>(&q.mainWorkPointer),
        (int64)(q.mainWorkPointer - q.queueStart),
        __ATOMIC_ACQ_REL);
    __atomic_fetch_sub(
        reinterpret_cast<int64*>(&q.renderPointer),
        (int64)(q.renderPointer - q.queueStart),
        __ATOMIC_ACQ_REL);
    if (q.useMutex)
        rqext::OS_MutexRelease(q.commandMutex);
}
} // namespace

RenderQueue::RenderQueue() { // 0x266F94
    multiThread = true;
    useMutex = true;
    commandMutex = rqext::OS_MutexCreate("RenderCommand");
    // IsLowSpecDevice is queried twice (once for the
    // allocation, once for queueEnd): quirk kept. The
    // malloc result is unchecked (quirk).
    queueStart = static_cast<char*>(
        std::malloc(rqext::IsLowSpecDevice() ? 0x80000
                                             : 0x100000));
    flushQueue = false;
    finishQueue = false;
    queueEnd = queueStart +
               (rqext::IsLowSpecDevice() ? 0x80000 : 0x100000);
    renderPointer = queueStart;
    mainPointer = queueStart;
    mainWorkPointer = queueStart;
    std::memcpy(commands, kCommands, sizeof(commands));
    std::memcpy(commandSizes, kCommandSizes,
                sizeof(commandSizes));
    std::memcpy(commandNames, kCommandNames,
                sizeof(commandNames));
    // curQueueingCommand and the padding are left
    // uninitialised (quirk).
}

RenderQueue::~RenderQueue() { // 0x2676D0
    std::free(queueStart);
    queueStart = nullptr;
    queueEnd = nullptr;
    // commandMutex is never destroyed (quirk).
}

char* RenderQueue::ProcessCommand(char* p) { // 0x267700
    uint16 opcode = *reinterpret_cast<uint16*>(p);
    p += 4;
    commands[opcode](p);
    return p;
}

bool RenderQueue::Process() { // 0x2677D4
    bool processed = false;
    for (;;) {
        // useMutex is re-read after obtaining to decide
        // the release (quirk kept).
        bool locked = false;
        if (useMutex) {
            rqext::OS_MutexObtain(commandMutex);
            locked = useMutex;
        }
        if (reinterpret_cast<uintptr_t>(renderPointer) >=
            reinterpret_cast<uintptr_t>(mainPointer)) {
            if (locked)
                rqext::OS_MutexRelease(commandMutex);
            return processed;
        }
        if (locked)
            rqext::OS_MutexRelease(commandMutex);
        char* p = renderPointer;
        uint16 opcode = *reinterpret_cast<uint16*>(p);
        p += 4;
        commands[opcode](p);
        renderPointer = p;
        processed = true;
    }
}

void RenderQueue::Reset() { // 0x267730
    RewindPointers(*this);
}

void RenderQueue::Flush() { // 0x267878
    if (multiThread) {
        flushQueue = true;
        rqext::OS_SemaphoreWait(
            rqext::GraphicsFlushSemaphore);
    } else {
        RewindPointers(*this);
    }
}

void RenderQueue::Finish() { // 0x267944
    if (multiThread) {
        finishQueue = true;
        rqext::OS_SemaphoreWait(
            rqext::GraphicsFinishSemaphore);
    }
}

void RenderQueue::Initialize() { // 0x267C44
    renderQueue = new RenderQueue();
    if (renderQueue->multiThread) {
        rqext::OS_ThreadUnmakeCurrent();
        rqext::GraphicsFlushSemaphore =
            rqext::OS_SemaphoreCreate();
        rqext::GraphicsFinishSemaphore =
            rqext::OS_SemaphoreCreate();
        rqext::GraphicsThreadHandle = rqext::OS_ThreadLaunch(
            &rqext::GraphicsThread, nullptr, 2, "RenderQueue",
            0, rqext::OSTP_MAX);
    }
}

void RenderQueue::Kill() { // 0x267CD4
    if (renderQueue->multiThread) {
        rqext::KillGraphicsThread = true;
        rqext::OS_ThreadWait(rqext::GraphicsThreadHandle);
        rqext::OS_ThreadClose(rqext::GraphicsThreadHandle);
        rqext::GraphicsThreadHandle = nullptr;
    }
    // The original reloads renderQueue once here (after
    // OS_ThreadClose) and caches it across free: a free
    // that swaps the global does not change the pointer
    // handed to operator delete (TERAMATI 0x267D20..44).
    RenderQueue* queue = renderQueue;
    if (queue) {
        // No destructor call, renderQueue not nulled
        // (quirks); the mutex and semaphores leak.
        std::free(queue->queueStart);
        operator delete(queue);
    }
}
