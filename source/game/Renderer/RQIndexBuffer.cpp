#include "RQIndexBuffer.h"

#include <cstdlib>
#include <cstring>

// RQIndexBuffer, reversed from libGTASA.so arm64 (locked
// SHA-256 12527bfd...). Status: reversed, NOT verified on
// device. Quirks of the original are kept and noted inline.
//
// Every command goes through the inlined RenderQueue push
// (RenderQueue.h:107..209 helpers, no out-of-line symbols):
// write at mainWorkPointer, then under the optional mutex
// (useMutex/commandMutex) atomically advance mainPointer by
// the bytes written, Process unless multiThread, Flush when
// mainPointer + 0x400 passes queueEnd. The data commands
// first PrepareFor: Flush when mainPointer + reserve + 7
// passes queueEnd (unsigned compare), with reserve
// size + 0x40 for Update and size + 0xC for SetCPU
// (TERAMATI constants; why they differ is BELUM TERBUKTI).

namespace rqindexext { // external symbols, original names
void OS_MutexObtain(void* mutex) asm("_Z14OS_MutexObtainPv");
void OS_MutexRelease(void* mutex) asm("_Z15OS_MutexReleasePv");
// RQVertexState::curState (0x89A248) / ::Apply (0x267FD8),
// unreversed; declared as free symbols so a null state is
// passed through exactly as in the original.
extern void* curState asm("_ZN13RQVertexState8curStateE");
void RQVertexStateApply(void* state)
    asm("_ZN13RQVertexState5ApplyEPS_");
} // namespace rqindexext

namespace {
// Inlined RenderQueue commit shared by all commands. The
// original reloads renderQueue for every field written;
// the observable stream is identical.
void Commit(RenderQueue* queue) {
    if (queue->useMutex)
        rqindexext::OS_MutexObtain(queue->commandMutex);
    int64 delta = (int64)queue->mainWorkPointer -
                  (int64)queue->mainPointer;
    __atomic_fetch_add(
        reinterpret_cast<int64*>(&queue->mainPointer), delta,
        __ATOMIC_ACQ_REL);
    if (queue->useMutex)
        rqindexext::OS_MutexRelease(queue->commandMutex);
    if (!queue->multiThread)
        queue->Process();
    if (queue->mainPointer + 0x400 > queue->queueEnd)
        queue->Flush();
}

// {opcode, ptr} command (select/create/delete).
void EnqueuePtr(RQCommand opcode, RQIndexBuffer* buffer) {
    RenderQueue* queue = renderQueue;
    queue->curQueueingCommand = opcode;
    *reinterpret_cast<uint32*>(queue->mainWorkPointer) =
        (uint32)opcode;
    queue->mainWorkPointer += 4;
    *reinterpret_cast<RQIndexBuffer**>(queue->mainWorkPointer) =
        buffer;
    queue->mainWorkPointer += 8;
    Commit(queue);
}

// {opcode, [ptr], sizeField, data...} command. The data
// block starts 8-aligned; copySize bytes are copied and
// the cursor advances by copySize rounded up to 8. With
// skipEmpty (Update) a zero sizeField copies/aligns
// nothing; without it (SetCPU) memcpy runs unconditionally
// (even for size 0: quirk kept).
void EnqueueData(RQCommand opcode, RQIndexBuffer* buffer,
                 bool hasBuffer, uint32 reserve, uint32 sizeField,
                 const void* data, uint32 copySize,
                 bool skipEmpty) {
    RenderQueue* queue = renderQueue;
    if (queue->mainPointer + reserve + 7 > queue->queueEnd) {
        queue->Flush();
        queue = renderQueue; // reloaded in the original
    }
    queue->curQueueingCommand = opcode;
    *reinterpret_cast<uint32*>(queue->mainWorkPointer) =
        (uint32)opcode;
    queue->mainWorkPointer += 4;
    if (hasBuffer) {
        *reinterpret_cast<RQIndexBuffer**>(
            queue->mainWorkPointer) = buffer;
        queue->mainWorkPointer += 8;
    }
    *reinterpret_cast<uint32*>(queue->mainWorkPointer) =
        sizeField;
    queue->mainWorkPointer += 4;
    if (!skipEmpty || sizeField != 0) {
        queue->mainWorkPointer = reinterpret_cast<char*>(
            (reinterpret_cast<uintptr_t>(queue->mainWorkPointer) +
             7) &
            ~(uintptr_t)7);
        std::memcpy(queue->mainWorkPointer, data, copySize);
        queue->mainWorkPointer += (copySize + 7) & ~7u;
    }
    Commit(queue);
}

uint32 Align4(uint32 size) {
    return size & 3 ? (size + 3) & ~3u : size;
}

// Set/SetCPU prologue: un-apply the current vertex state.
void UnapplyVertexState() {
    if (rqindexext::curState)
        rqindexext::RQVertexStateApply(nullptr);
}
} // namespace

RQIndexBuffer* RQIndexBuffer::curBuffer;

// 0x2610B8. Empty.
RQIndexBuffer::~RQIndexBuffer() {}

// 0x2684C0
void RQIndexBuffer::Update(const void* data, uint32 size) {
    uint32 aligned = Align4(size);
    Set(this);
    EnqueueData(rqIndexBufferUpdate, this, true, aligned + 0x40,
                aligned, data, aligned, true);
}

// 0x260740. curBuffer is set before the create command is
// enqueued, so the Update below finds this buffer already
// selected and enqueues no select command.
RQIndexBuffer* RQIndexBuffer::Create(RQIndexBufferFormat format,
                                     const void* data,
                                     uint32 size) {
    RQIndexBuffer* buffer = new ES2IndexBuffer(format);
    curBuffer = buffer;
    EnqueuePtr(rqIndexBufferCreate, buffer);
    buffer->Update(data, size);
    return buffer;
}

// 0x268644
void RQIndexBuffer::Set(RQIndexBuffer* buffer) {
    UnapplyVertexState();
    if (curBuffer == buffer)
        return;
    curBuffer = buffer;
    EnqueuePtr(rqIndexBufferSelect, buffer);
}

// 0x268748. The deselect is inlined in the original (no
// second UnapplyVertexState); the size field carries the
// 4-aligned size while only `size` bytes are copied.
void RQIndexBuffer::Set(const void* data, uint32 size) {
    uint32 aligned = Align4(size);
    UnapplyVertexState();
    if (curBuffer) {
        curBuffer = nullptr;
        EnqueuePtr(rqIndexBufferSelect, nullptr);
    }
    EnqueueData(rqIndexBufferCPU, nullptr, false, aligned + 0xC,
                aligned, data, size, false);
}

// 0x260860
void RQIndexBuffer::SetSafe() {
    const void* cur = ES2IndexBuffer::curCPUBuffer;
    if (!cur)
        return;
    void* safe = ES2IndexBuffer::safeCPUBuffer;
    uint32 curSize = ES2IndexBuffer::curCPUSize;
    if (ES2IndexBuffer::safeCPUSize < curSize) {
        if (safe)
            std::free(safe);
        // ~4/3 growth via the original magic multiply;
        // the 32-bit (curSize << 2) wrap is kept (quirk).
        uint32 grown = (uint32)(((uint64)(uint32)(curSize << 2) *
                                 0xAAAAAAABu) >>
                                33);
        ES2IndexBuffer::safeCPUSize = grown;
        safe = std::malloc(grown); // unchecked (quirk kept)
        ES2IndexBuffer::safeCPUBuffer = safe;
    }
    std::memcpy(safe, cur, curSize);
    ES2IndexBuffer::curCPUBuffer = safe;
}

// 0x26897C
void RQIndexBuffer::Delete(RQIndexBuffer* buffer) {
    if (curBuffer == buffer) {
        curBuffer = nullptr;
        EnqueuePtr(rqIndexBufferSelect, nullptr);
    }
    EnqueuePtr(rqIndexBufferDelete, buffer);
}
