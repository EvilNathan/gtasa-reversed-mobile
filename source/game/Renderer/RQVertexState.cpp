#include "RQVertexState.h"

#include <cstring>

// RQVertexState, reversed from libGTASA.so arm64 (locked
// SHA-256 12527bfd...). Status: reversed, NOT verified on
// device. Quirks of the original are kept and noted inline.
//
// Every function enqueues through the RenderQueue inline
// helpers (QueueCommand/QueueData/ApplyQueued,
// RenderQueue.h:107..209, no out-of-line symbols): write at
// mainWorkPointer, then under the optional mutex atomically
// advance mainPointer by the bytes written, Process unless
// multiThread, Flush when mainPointer + 0x400 passes
// queueEnd. None of the three commands does a PrepareFor
// reserve first (TERAMATI; the data commands in
// RQVertexBuffer/RQIndexBuffer do). The original reloads
// the renderQueue global for every field written; the
// helpers below do the same. Opcodes TERAMATI:
// rqVertexStateCreate/Apply/Delete = 10/11/12.

namespace rqvertexstateext { // external, original mangled names
void OS_MutexObtain(void* mutex) asm("_Z14OS_MutexObtainPv");
void OS_MutexRelease(void* mutex) asm("_Z15OS_MutexReleasePv");
// RQBuffer.cpp:178, 0x89A258. Apply writes only the uint32
// at +0x04 (attributes[0].count in the ArrayState.h
// layout); declared opaque here so this TU does not pull
// in the description definition (see header CONFLICTS).
extern char cachedDescription[0x8C] asm("cachedDescription");
// Protected statics of the sibling classes; Apply stores
// the (void*)-1 sentinel into both (TERAMATI 8-byte
// stores). RQVertexBuffer::curBuffer 0x89A240,
// RQIndexBuffer::curBuffer 0x89A250.
extern void* RQVertexBuffer_curBuffer
    asm("_ZN14RQVertexBuffer9curBufferE");
extern void* RQIndexBuffer_curBuffer
    asm("_ZN13RQIndexBuffer9curBufferE");
} // namespace rqvertexstateext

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

void ApplyQueued() {
    RenderQueue* queue = renderQueue;
    if (queue->useMutex)
        rqvertexstateext::OS_MutexObtain(queue->commandMutex);
    int64 delta = queue->mainWorkPointer - queue->mainPointer;
    __atomic_fetch_add(
        reinterpret_cast<int64*>(&queue->mainPointer), delta,
        __ATOMIC_ACQ_REL);
    if (queue->useMutex)
        rqvertexstateext::OS_MutexRelease(queue->commandMutex);
    if (!queue->multiThread)
        queue->Process();
    if (queue->mainPointer + 0x400 > queue->queueEnd)
        queue->Flush();
}

// {opcode, state} command (apply/delete).
void QueueState(RQCommand command, RQVertexState* state) {
    QueueCommand(command);
    QueueData(state);
    ApplyQueued();
}

} // namespace

// 0x2610C4 (weak D2 in the original). Empty.
RQVertexState::~RQVertexState() {}

RQVertexState* RQVertexState::curState;

// 0x260A6C. The description block is copied at the raw
// cursor (queue offset 28, unaligned) and the cursor
// advances by exactly 0x8C with no alignment or rounding
// (quirk kept; RQ_Command_rqVertexStateCreate skips the
// 0xA4-byte payload). curState is not touched.
RQVertexState* RQVertexState::Create(
    RQVertexBuffer* vertexBuffer, RQIndexBuffer* indexBuffer,
    RQVertexBufferDescription* description) {
    ES2VertexState* state = new ES2VertexState();
    QueueCommand(rqVertexStateCreate);
    QueueData<RQVertexState*>(state);
    QueueData(vertexBuffer);
    QueueData(indexBuffer);
    std::memcpy(renderQueue->mainWorkPointer, description, 0x8C);
    renderQueue->mainWorkPointer += 0x8C;
    ApplyQueued();
    return state;
}

// 0x267FD8. The cache invalidation runs after the command
// is queued/applied and after curState is recorded, and
// only for a non-null state (quirks kept). The 0xFFFF
// count / (void*)-1 sentinels presumably force the next
// RQSetDescription / buffer Set to re-queue instead of
// matching the cache (INFERENSI; RQSetDescription itself
// is a separate ledger row, BELUM TERBUKTI here).
void RQVertexState::Apply(RQVertexState* state) {
    if (curState == state)
        return;
    QueueState(rqVertexStateApply, state);
    curState = state;
    if (state) {
        *reinterpret_cast<uint32*>(
            rqvertexstateext::cachedDescription + 4) = 0xFFFF;
        rqvertexstateext::RQVertexBuffer_curBuffer =
            reinterpret_cast<void*>(-1);
        rqvertexstateext::RQIndexBuffer_curBuffer =
            reinterpret_cast<void*>(-1);
    }
}

// 0x268C64. Deleting nullptr while nothing is current
// still queues the delete (the Apply(nullptr) above it
// no-ops); deleting nullptr while a state is current
// leaves curState untouched (quirks kept).
void RQVertexState::Delete(RQVertexState* state) {
    if (curState == state)
        Apply(nullptr);
    QueueState(rqVertexStateDelete, state);
}
