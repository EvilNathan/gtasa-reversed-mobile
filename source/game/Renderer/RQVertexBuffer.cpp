#include "RQVertexBuffer.h"
#include "RenderQueue.h"

#include <cstdlib>
#include <cstring>

// RQVertexBuffer, reversed from libGTASA.so arm64 (locked
// SHA-256 12527bfd...). Status: reversed, NOT verified on
// device. Quirks of the original are kept and noted inline.
//
// Every function enqueues through the RenderQueue inline
// helpers (QueueCommand/QueueData/QueueDataAligned/
// PrepareFor/ApplyQueued, RenderQueue.h:107..209, no
// out-of-line symbols): write at mainWorkPointer, then under
// the optional mutex atomically advance mainPointer by the
// bytes written, Process unless multiThread, Flush when
// mainPointer + 0x400 passes queueEnd. The original reloads
// the renderQueue global for every field written; the
// helpers below do the same. Opcodes TERAMATI:
// rqVertexBufferSelect/Create/Update/CPU/Delete = 0..4.

namespace rqvertexbufferext { // external, original mangled names
void OS_MutexObtain(void* mutex) asm("_Z14OS_MutexObtainPv");
void OS_MutexRelease(void* mutex) asm("_Z15OS_MutexReleasePv");
// RQBuffer.cpp:10. Written by Set/Set(CPU); defined by the
// coordinator's RQBuffer TU (see header CONFLICTS).
extern bool bufferChanged asm("bufferChanged"); // 0x852498
// RQVertexState (RQBuffer.h:170) is a separate class; only
// its curState/Apply are reached here.
extern void* RQVertexState_curState
    asm("_ZN13RQVertexState8curStateE"); // 0x89A248
void RQVertexState_Apply(void* state)
    asm("_ZN13RQVertexState5ApplyEPS_"); // 0x267FD8
} // namespace rqvertexbufferext

namespace {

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

// Aligns the cursor to 8, copies size bytes, advances by
// size rounded up to 8. Runs even for size 0 when called
// (Set(CPU) quirk); Update skips it for size 0.
void QueueDataAligned(const void* data, uint32 size) {
    RenderQueue* queue = renderQueue;
    queue->mainWorkPointer = reinterpret_cast<char*>(
        (reinterpret_cast<uintptr_t>(queue->mainWorkPointer) + 7) &
        ~(uintptr_t)7);
    std::memcpy(queue->mainWorkPointer, data, size);
    queue->mainWorkPointer += (size + 7) & ~7u;
}

// Flushes first when mainPointer + size + 7 would pass
// queueEnd (unsigned compare; size wraps as uint32: quirk).
void PrepareFor(uint32 size) {
    RenderQueue* queue = renderQueue;
    if (queue->mainPointer + size + 7 > queue->queueEnd)
        queue->Flush();
}

void ApplyQueued() {
    RenderQueue* queue = renderQueue;
    if (queue->useMutex)
        rqvertexbufferext::OS_MutexObtain(queue->commandMutex);
    int64 delta = queue->mainWorkPointer - queue->mainPointer;
    __atomic_fetch_add(
        reinterpret_cast<int64*>(&queue->mainPointer), delta,
        __ATOMIC_ACQ_REL);
    if (queue->useMutex)
        rqvertexbufferext::OS_MutexRelease(queue->commandMutex);
    if (!queue->multiThread)
        queue->Process();
    if (queue->mainPointer + 0x400 > queue->queueEnd)
        queue->Flush();
}

// Shared head of both Set overloads: any applied vertex
// state is unapplied first, even when the buffer turns out
// to be unchanged (quirk kept).
void UnapplyVertexState() {
    if (rqvertexbufferext::RQVertexState_curState)
        rqvertexbufferext::RQVertexState_Apply(nullptr);
}

void QueueSelect(RQVertexBuffer* buffer) {
    QueueCommand(rqVertexBufferSelect);
    QueueData(buffer);
    ApplyQueued();
}

} // namespace

// 0x2610B0 (weak D2 in the original). Empty.
RQVertexBuffer::~RQVertexBuffer() {}

RQVertexBuffer* RQVertexBuffer::curBuffer;
const void* ES2VertexBuffer::curCPUBuffer;
uint32 ES2VertexBuffer::curCPUSize;
void* ES2VertexBuffer::safeCPUBuffer;
uint32 ES2VertexBuffer::safeCPUSize;

// 0x260420. Allocates an ES2VertexBuffer, makes it current
// BEFORE queueing rqVertexBufferCreate (quirk), then
// Update()s it with the initial data. No null check on
// renderQueue (quirk).
RQVertexBuffer* RQVertexBuffer::Create(const void* data,
                                       uint32 size) {
    ES2VertexBuffer* buffer = new ES2VertexBuffer();
    curBuffer = buffer;
    QueueCommand(rqVertexBufferCreate);
    QueueData<RQVertexBuffer*>(buffer);
    ApplyQueued();
    buffer->Update(data, size);
    return buffer;
}

// 0x260534. Copies the current CPU vertex data into the
// safe buffer, growing it to (curCPUSize * 4) / 3 first
// when too small (uint32 wrap in the multiply: quirk), then
// points curCPUBuffer at the safe buffer, so the two alias
// until the next CPU command (quirk). No-op when there is
// no current CPU buffer. malloc result unchecked (quirk).
void RQVertexBuffer::SetSafe() {
    if (!ES2VertexBuffer::curCPUBuffer)
        return;
    if (ES2VertexBuffer::safeCPUSize <
        ES2VertexBuffer::curCPUSize) {
        if (ES2VertexBuffer::safeCPUBuffer)
            std::free(ES2VertexBuffer::safeCPUBuffer);
        ES2VertexBuffer::safeCPUSize =
            (ES2VertexBuffer::curCPUSize * 4) / 3;
        ES2VertexBuffer::safeCPUBuffer =
            std::malloc(ES2VertexBuffer::safeCPUSize);
    }
    std::memcpy(ES2VertexBuffer::safeCPUBuffer,
                ES2VertexBuffer::curCPUBuffer,
                ES2VertexBuffer::curCPUSize);
    ES2VertexBuffer::curCPUBuffer =
        ES2VertexBuffer::safeCPUBuffer;
}

// 0x267D5C. Selects this buffer, then queues
// rqVertexBufferUpdate {this, size, data}. Size 0 queues no
// data block at all (quirk; Set(CPU) still aligns).
void RQVertexBuffer::Update(const void* data, uint32 size) {
    Set(this);
    PrepareFor(size + 0x40);
    QueueCommand(rqVertexBufferUpdate);
    QueueData(this);
    QueueData(size);
    if (size)
        QueueDataAligned(data, size);
    ApplyQueued();
}

// 0x267EC8. No-op when buffer is already current (after
// unapplying any vertex state: quirk). bufferChanged is set
// BEFORE the command is queued/applied (quirk; Set(CPU)
// sets it after).
void RQVertexBuffer::Set(RQVertexBuffer* buffer) {
    UnapplyVertexState();
    if (curBuffer == buffer)
        return;
    curBuffer = buffer;
    rqvertexbufferext::bufferChanged = true;
    QueueSelect(buffer);
}

// 0x2680F4. CPU-side vertex data: deselects any current
// GPU buffer, queues rqVertexBufferCPU {size, data}. With
// a callback the data is NOT copied; the callback runs
// after the size is queued and before ApplyQueued, and is
// presumably expected to fill the queue itself (INFERENSI;
// data is ignored then: quirk). bufferChanged is set after
// applying (quirk, opposite of Set(buffer)).
void RQVertexBuffer::Set(const void* data, uint32 size,
                         void (*callback)()) {
    UnapplyVertexState();
    if (curBuffer) {
        curBuffer = nullptr;
        QueueSelect(nullptr);
    }
    PrepareFor(size + 0x18);
    QueueCommand(rqVertexBufferCPU);
    QueueData(size);
    if (callback)
        callback();
    else
        QueueDataAligned(data, size);
    ApplyQueued();
    rqvertexbufferext::bufferChanged = true;
}

// 0x268328. Deselects first when buffer is current, then
// queues rqVertexBufferDelete; the queue handler owns the
// actual destruction (INFERENSI). No null check: deleting
// nullptr while nothing is current still queues a select
// of nullptr plus the delete (quirk).
void RQVertexBuffer::Delete(RQVertexBuffer* buffer) {
    if (curBuffer == buffer) {
        curBuffer = nullptr;
        QueueSelect(nullptr);
    }
    QueueCommand(rqVertexBufferDelete);
    QueueData(buffer);
    ApplyQueued();
}
