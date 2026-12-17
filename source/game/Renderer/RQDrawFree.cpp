#include "RQDrawFree.h"

// RQDraw free functions, reversed from libGTASA.so arm64
// (locked SHA-256 12527bfd...). Status: reversed, NOT
// verified on device. Quirks of the original are kept and
// noted in the header. The original reloads the renderQueue
// global for every field queued; the helpers below do the
// same (ApplyQueued loads it once, as in the original).

namespace rqdrawext { // external symbols, original mangled names
void OS_MutexObtain(void* mutex) asm("_Z14OS_MutexObtainPv");
void OS_MutexRelease(void* mutex) asm("_Z15OS_MutexReleasePv");
} // namespace rqdrawext

namespace {

// shader->Select(): virtual slot 6 (vtable +0x30, TERAMATI).
// RQShader is incomplete here (see header CONFLICTS), so the
// slot is called directly; no null check, as in the original.
void SelectShader(RQShader* shader) {
    using SelectFn = void (*)(RQShader*);
    void** vtable = *reinterpret_cast<void***>(shader);
    reinterpret_cast<SelectFn>(vtable[6])(shader);
}

void QueueCommand(RQCommand command) {
    RenderQueue* queue = renderQueue;
    queue->curQueueingCommand = command;
    *reinterpret_cast<uint32*>(queue->mainWorkPointer) =
        (uint32)command;
    renderQueue->mainWorkPointer += 4;
}

template <typename T> void QueueData(T value) {
    *reinterpret_cast<T*>(renderQueue->mainWorkPointer) = value;
    renderQueue->mainWorkPointer += sizeof(T);
}

void ApplyQueued() {
    RenderQueue* queue = renderQueue;
    if (queue->useMutex)
        rqdrawext::OS_MutexObtain(queue->commandMutex);
    int64 delta = queue->mainWorkPointer - queue->mainPointer;
    __atomic_fetch_add(
        reinterpret_cast<int64*>(&queue->mainPointer), delta,
        __ATOMIC_ACQ_REL);
    if (queue->useMutex)
        rqdrawext::OS_MutexRelease(queue->commandMutex);
    if (!queue->multiThread)
        queue->Process();
    if (queue->mainPointer + 0x400 > queue->queueEnd)
        queue->Flush();
}

} // namespace

// 0x268D54.
void RQDrawIndexed(RQShader* shader, RQDrawMode mode,
                   uint32 count, void* indexOffset) {
    SelectShader(shader);
    QueueCommand(rqDrawIndexed);
    QueueData(mode);
    QueueData(count);
    QueueData(indexOffset);
    ApplyQueued();
}

// 0x268E78.
void RQDrawNonIndexed(RQShader* shader, RQDrawMode mode,
                      uint32 first, uint32 count) {
    SelectShader(shader);
    QueueCommand(rqDrawNonIndexed);
    QueueData(mode);
    QueueData(first);
    QueueData(count);
    ApplyQueued();
}
