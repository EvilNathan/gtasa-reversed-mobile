#include "PreallocatedBuffers.h"

// PreallocatedBuffers::ForceDeallocate (0x250CA0), reversed
// from libGTASA.so arm64 (locked target, SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on
// device. See PreallocatedBuffers.h for layout, behaviour
// and quirks.

namespace preallocext {
// RQIndexBuffer::Delete (0x26897C) and
// RQVertexBuffer::Delete (0x268328), reached through
// asm-labelled declarations because RQIndexBuffer.h cannot
// be included together with ArrayState.h yet (see header).
void RQIndexBufferDelete(RQIndexBuffer* buffer)
    asm("_ZN13RQIndexBuffer6DeleteEPS_");
void RQVertexBufferDelete(RQVertexBuffer* buffer)
    asm("_ZN14RQVertexBuffer6DeleteEPS_");
} // namespace preallocext

// 0x250CA0. Weak in the original (defined in-class in
// ImplArrays.cpp, INFERENSI from the W symbol).
__attribute__((weak)) bool PreallocatedBuffers::ForceDeallocate(
    RQIndexBuffer* indexBuffer, RQVertexBuffer* vertexBuffer) {
    // Stored before the comparison; wraps as 32-bit.
    numDeallocated =
        (int32)((uint32)numDeallocated + 1u);
    if (numDeallocated == vertexBuffersUsed) {
        // curVHandout reached: purge everything, arguments
        // ignored, null slots skipped.
        for (int i = 0; i < 16; i++) {
            if (indexBuffers[i]) {
                preallocext::RQIndexBufferDelete(
                    indexBuffers[i]);
                indexBuffers[i] = nullptr;
            }
            if (vertexBuffers[i]) {
                preallocext::RQVertexBufferDelete(
                    vertexBuffers[i]);
                vertexBuffers[i] = nullptr;
            }
        }
        return true;
    }
    // No null check here: a null argument matches null
    // slots and Delete(nullptr) runs per match (quirk).
    for (int i = 0; i < 16; i++) {
        if (indexBuffers[i] == indexBuffer) {
            preallocext::RQIndexBufferDelete(indexBuffer);
            indexBuffers[i] = nullptr;
        }
        if (vertexBuffers[i] == vertexBuffer) {
            preallocext::RQVertexBufferDelete(vertexBuffer);
            vertexBuffers[i] = nullptr;
        }
    }
    return false;
}
