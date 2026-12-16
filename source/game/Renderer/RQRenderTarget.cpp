#include "RQRenderTarget.h"

#include <cstring>

// RQRenderTarget, reversed from libGTASA.so arm64 (locked
// SHA-256 12527bfd...). Status: reversed, NOT verified on
// device. Quirks of the original are kept and noted inline.
//
// RenderQueue command opcodes TERAMATI: 26 = rqTargetCreate,
// 27 = rqTargetSelect, 28 = rqTargetDelete, 29 =
// rqTargetViewport, 30 = rqTargetClear, 38 = rqDisableCull (enum
// names from RenderQueue.h). Every function enqueues
// {opcode, payload...} through the inlined RenderQueue push
// (same shape as RQTexture.cpp): write at mainWorkPointer,
// then under the optional mutex (useMutex/commandMutex)
// atomically advance mainPointer by the bytes written,
// Process unless multiThread is set, Flush when
// mainPointer + 0x400 passes queueEnd.

namespace rqtargetext { // external symbols, original mangled names
void OS_MutexObtain(void* mutex) asm("_Z14OS_MutexObtainPv");
void OS_MutexRelease(void* mutex) asm("_Z15OS_MutexReleasePv");
} // namespace rqtargetext

namespace {
// Inlined RenderQueue push shared by all six functions. The
// original reloads renderQueue and the cursor for every field
// written; the observable stream is identical.
void Enqueue(uint32 opcode, const void* payload, uint32 payloadSize) {
    RenderQueue* queue = renderQueue;
    queue->curQueueingCommand = (RQCommand)opcode;
    char*& cursor = queue->mainWorkPointer;
    std::memcpy(cursor, &opcode, 4);
    cursor += 4;
    std::memcpy(cursor, payload, payloadSize);
    cursor += payloadSize;
    if (queue->useMutex)
        rqtargetext::OS_MutexObtain(queue->commandMutex);
    int64 delta = (int64)queue->mainWorkPointer -
                  (int64)queue->mainPointer;
    __atomic_fetch_add(
        reinterpret_cast<int64*>(&queue->mainPointer), delta,
        __ATOMIC_ACQ_REL);
    if (queue->useMutex)
        rqtargetext::OS_MutexRelease(queue->commandMutex);
    if (!queue->multiThread)
        queue->Process();
    if (queue->mainPointer + 0x400 > queue->queueEnd)
        queue->Flush();
}

void EnqueueTarget(uint32 opcode, RQRenderTarget* target) {
    Enqueue(opcode, &target, sizeof(target));
}
} // namespace

RQRenderTarget* RQRenderTarget::selected; // 0x89A308

// 0x265D88. Allocates an ES2RenderTarget (which allocates its
// ES2Texture) and enqueues rqTargetCreate; the GL buffers
// themselves are created by the queue handler (INFERENSI from
// color/depth/frameBuffer starting at 0).
RQRenderTarget* RQRenderTarget::Create(uint32 width, uint32 height,
                                       RQTargetColorType colorType,
                                       RQTargetDepthType depthType) {
    RQRenderTarget* target =
        new ES2RenderTarget(width, height, colorType, depthType);
    EnqueueTarget(rqTargetCreate, target);
    return target;
}

// 0x265ED4. Same, sharing sharedDepthTarget's depth buffer:
// depthType is copied from it and sharedDepth points at it.
// Quirk TERAMATI: sharedDepthTarget is dereferenced unchecked
// (in the ES2RenderTarget ctor), so nullptr crashes.
RQRenderTarget* RQRenderTarget::Create(
    uint32 width, uint32 height, RQTargetColorType colorType,
    RQRenderTarget* sharedDepthTarget) {
    RQRenderTarget* target = new ES2RenderTarget(
        width, height, colorType,
        static_cast<ES2RenderTarget*>(sharedDepthTarget));
    EnqueueTarget(rqTargetCreate, target);
    return target;
}

// 0x266024. Early-out when target is already selected and
// force is false (only bit 0 of the bool is tested, TERAMATI).
// Otherwise records selected, enqueues rqTargetSelect, then
// enqueues rqDisableCull with 1 when the target texture is square
// and 0 otherwise (including a nullptr target, TERAMATI).
void RQRenderTarget::Select(RQRenderTarget* target, bool force) {
    if (selected == target && !force)
        return;
    selected = target;
    EnqueueTarget(rqTargetSelect, target);
    uint32 cull = 0;
    if (target && target->GetWidth() == target->GetHeight())
        cull = 1;
    Enqueue(rqDisableCull, &cull, sizeof(cull));
}

// 0x269728. Static: enqueues rqTargetViewport {x, y, width,
// height} as four uint32 words.
void RQRenderTarget::Viewport(int32 x, int32 y, uint32 width,
                              uint32 height) {
    uint32 payload[4] = {(uint32)x, (uint32)y, width, height};
    Enqueue(rqTargetViewport, payload, sizeof(payload));
}

// 0x269840. Static: enqueues rqTargetClear {flags, color[4],
// depth, stencil}. Quirk TERAMATI: color is dereferenced
// unchecked and copied as 16 bytes even when flags say the
// color buffer is not being cleared.
void RQRenderTarget::Clear(uint32 flags, float* color, float depth,
                           int32 stencil) {
    struct Payload {
        uint32 flags;
        float color[4];
        float depth;
        int32 stencil;
    } payload;
    payload.flags = flags;
    std::memcpy(payload.color, color, sizeof(payload.color));
    payload.depth = depth;
    payload.stencil = stencil;
    Enqueue(rqTargetClear, &payload, sizeof(payload));
}

// 0x266250. If target is the selected one, enqueues
// rqTargetSelect(nullptr) first and clears selected only
// after that enqueue returns (TERAMATI order); then enqueues
// rqTargetDelete. No direct delete: the queue handler owns
// destruction (INFERENSI, same as RQTexture::Delete). Quirk
// TERAMATI: no null check, so Delete(nullptr) with nothing
// selected enqueues both commands.
void RQRenderTarget::Delete(RQRenderTarget* target) {
    if (selected == target) {
        EnqueueTarget(rqTargetSelect, nullptr);
        selected = nullptr;
    }
    EnqueueTarget(rqTargetDelete, target);
}
