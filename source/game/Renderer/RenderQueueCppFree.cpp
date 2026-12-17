#include "RenderQueueCppFree.h"

#include "RQIndexBuffer.h"  // RQIndexBuffer::SetSafe
#include "RQVertexBuffer.h" // RQVertexBuffer::SetSafe

// RenderQueueCppFree, reversed from libGTASA.so arm64
// (locked SHA-256 12527bfd...). Status: reversed, NOT
// verified on device. Quirks of the original are kept
// and noted in the header. The three Process() calls
// below are the three inlined copies of
// RenderQueue::Process in the original (0x267B7C main,
// 0x2679DC flush, 0x267AF0 finish; only the main copy
// records whether anything ran, in w24), and Reset() is
// the inlined rewind at 0x267A30.

namespace rqcppext { // external symbols, original names
void OS_ThreadMakeCurrent()
    asm("_Z20OS_ThreadMakeCurrentv"); // 0x31E0EC
void OS_ThreadUnmakeCurrent()
    asm("_Z22OS_ThreadUnmakeCurrentv"); // 0x31E1CC
void OS_ThreadSetValue(void* value)
    asm("_Z17OS_ThreadSetValuePv"); // 0x321DE0
void OS_ThreadSleep(int32 value)
    asm("_Z14OS_ThreadSleepi"); // 0x31FE08
void OS_SemaphorePost(void* sem)
    asm("_Z16OS_SemaphorePostPv"); // 0x321EFC
} // namespace rqcppext

uint32 GraphicsThread(void* /*arg*/) { // 0x267968
    rqcppext::OS_ThreadMakeCurrent();
    rqcppext::OS_ThreadSetValue(renderQueue);
    if (!KillGraphicsThread) {
        for (;;) {
            if (IsAndroidPaused) {
                rqcppext::OS_ThreadUnmakeCurrent();
                if (IsAndroidPaused) {
                    do {
                        rqcppext::OS_ThreadSleep(10000);
                    } while (IsAndroidPaused);
                }
                rqcppext::OS_ThreadMakeCurrent();
            }
            bool processed = renderQueue->Process();
            if (renderQueue->flushQueue) {
                renderQueue->Process();
                RQIndexBuffer::SetSafe();
                RQVertexBuffer::SetSafe();
                renderQueue->Reset();
                renderQueue->flushQueue = false;
                rqcppext::OS_SemaphorePost(
                    GraphicsFlushSemaphore);
            }
            if (renderQueue->finishQueue) {
                renderQueue->Process();
                renderQueue->finishQueue = false;
                rqcppext::OS_SemaphorePost(
                    GraphicsFinishSemaphore);
            }
            if (!processed)
                rqcppext::OS_ThreadSleep(30);
            if (KillGraphicsThread)
                break;
        }
    }
    rqcppext::OS_ThreadUnmakeCurrent();
    return 0;
}

void RQ_CheckThread() { // 0x267D58
    // Bare ret in the original: no check at all.
}
