#include "SharedGPUResource.h"

#include <cstdlib>
#include <cstring>

// SharedGPUResource, reversed from libGTASA.so arm64
// (locked SHA-256 12527bfd...). Status: reversed, NOT
// verified on device. Quirks of the original are kept and
// noted inline. External calls TERAMATI via PLT
// relocations: malloc/memcpy/free, operator new,
// RQIndexBuffer::Create/Update, RQVertexBuffer::Create/
// Update, and the curPreallocSource global (0x891078).

namespace sgreext { // external symbols, original names
// RQIndexBuffer::Create (0x260740) / ::Update (0x2684C0)
// and RQVertexBuffer::Create (0x260420) / ::Update
// (0x267D5C), all already reversed; asm-labelled because
// RQIndexBuffer.h cannot co-include with ArrayState.h
// (see header). The format argument is RQIndexBufferFormat
// (IBF_16bit == 0, TERAMATI in RQIndexBuffer.h).
RQIndexBuffer* RQIndexBufferCreate(int32 format,
                                   const void* data,
                                   uint32 size)
    asm("_ZN13RQIndexBuffer6CreateE19RQIndexBufferFormatPKvj");
RQVertexBuffer* RQVertexBufferCreate(const void* data,
                                     uint32 size)
    asm("_ZN14RQVertexBuffer6CreateEPKvj");
void RQIndexBufferUpdate(RQIndexBuffer* self,
                         const void* data, uint32 size)
    asm("_ZN13RQIndexBuffer6UpdateEPKvj");
void RQVertexBufferUpdate(RQVertexBuffer* self,
                          const void* data, uint32 size)
    asm("_ZN14RQVertexBuffer6UpdateEPKvj");

} // namespace sgreext

namespace {
// 16-byte-aligned vertex size, wrapping in uint32 exactly
// as the original add/and does.
uint32 AlignedVertexSize(const ArrayState* array) {
    return (array->vertexBuffSize + 15) & ~15u;
}
} // namespace

// 0x250004. Sum over the firstArray list of the aligned
// vertexBuffSize plus 2 bytes per index; an empty list
// returns 0. vertexCount plays no part: a node with
// vertexCount == 0 still contributes its aligned size
// (quirk, matches Construct's allocation). All arithmetic
// wraps in uint32 and is returned as int32.
int32 SharedGPUResource::GetCurrentSize() {
    uint32 vertexSize = 0;
    uint32 indexCount = 0;
    for (ArrayState* array = firstArray; array;
         array = array->nextGPUArray) {
        vertexSize += AlignedVertexSize(array);
        indexCount += array->indexCount;
    }
    return static_cast<int32>(indexCount * 2 + vertexSize);
}

// 0x25004C. Packs the whole firstArray list into the
// preallocated GPU buffers, back to front: the first list
// node lands at the highest offsets, the last at 0.
// malloc results are unchecked (quirk) and the size
// arguments are the int32 totals sign-extended, so a total
// >= 2^31 asks malloc for a huge size. The index staging
// buffer is 2*totalIndex rounded up to a multiple of 4,
// but Update is handed the unrounded 2*totalIndex. Index
// Update runs before vertex Update; both run (and the
// staging buffers are freed) even for an empty list, and
// firstArray is cleared at the end.
void SharedGPUResource::Construct() {
    uint32 totalVertexSize = 0;
    uint32 totalIndexCount = 0;
    for (ArrayState* array = firstArray; array;
         array = array->nextGPUArray) {
        totalVertexSize += AlignedVertexSize(array);
        totalIndexCount += array->indexCount;
    }

    uint8* vertexData = static_cast<uint8*>(std::malloc(
        static_cast<size_t>(static_cast<int64>(
            static_cast<int32>(totalVertexSize)))));
    const uint32 indexAllocSize =
        ((totalIndexCount & 1) + totalIndexCount) * 2;
    uint8* indexData = static_cast<uint8*>(std::malloc(
        static_cast<size_t>(static_cast<int64>(
            static_cast<int32>(indexAllocSize)))));

    uint32 vertexOffset = totalVertexSize;
    uint32 indexOffset = totalIndexCount;
    for (ArrayState* array = firstArray; array;
         array = array->nextGPUArray) {
        const uint32 vertexCount = array->vertexCount;
        const uint32 indexCount = array->indexCount;
        // A vertexCount == 0 node is counted in the total
        // above but vertexOffset is NOT decremented for it:
        // nothing is copied, its attribute offsets are NOT
        // rebased, copied nodes shift up by its aligned
        // size and an unwritten gap is left at the start
        // of the buffer (quirk).
        if (vertexCount != 0) {
            const uint32 size = array->vertexBuffSize;
            vertexOffset -= (size + 15) & ~15u;
            std::memcpy(
                vertexData +
                    static_cast<int64>(
                        static_cast<int32>(vertexOffset)),
                array->vertexPtr, size);
            for (int i = 0; i < VAT_MAX; i++)
                array->desc.attributes[i].offset +=
                    vertexOffset;
        }
        // Index space is reserved even when indexPtr is
        // null; then nothing is copied and indexGPUOffset
        // is left untouched (quirk).
        void* indexPtr = array->indexPtr;
        indexOffset -= indexCount;
        if (indexPtr) {
            const uint32 byteOffset = indexOffset * 2;
            std::memcpy(
                indexData +
                    static_cast<int64>(
                        static_cast<int32>(byteOffset)),
                indexPtr, indexCount * 2);
            array->indexGPUOffset =
                static_cast<u_native>(static_cast<int64>(
                    static_cast<int32>(byteOffset)));
        }
        // Only attribute 0's stride is tested, then every
        // attribute's stride is overwritten (quirk).
        if (array->desc.attributes[0].stride == 0)
            for (int i = 0; i < VAT_MAX; i++)
                array->desc.attributes[i].stride =
                    array->vertexStride;
        array->GPUresource = this;
        if (array->isCopy) {
            if (array->indexPtr) {
                std::free(array->indexPtr);
                array->indexPtr = nullptr;
            }
            if (array->vertexPtr) {
                std::free(array->vertexPtr);
                array->vertexPtr = nullptr;
            }
        }
    }

    sgreext::RQIndexBufferUpdate(indexGPU, indexData,
                        totalIndexCount * 2);
    sgreext::RQVertexBufferUpdate(vertexGPU, vertexData,
                         totalVertexSize);
    std::free(vertexData);
    std::free(indexData);
    firstArray = nullptr;
}

// 0x250BC0. Takes the next vertex/index buffer pair from
// curPreallocSource, creating that pool first when null:
// operator new(0x110), then 16 interleaved
// RQIndexBuffer::Create(IBF_16bit, nullptr, 0) /
// RQVertexBuffer::Create(nullptr, 0) calls (the inlined
// PreallocatedBuffers ctor), counters zeroed only after
// the loop, then the pool becomes curPreallocSource.
// The vertex slot is taken before the index slot; each
// counter is incremented before its slot is read, with
// no bounds check (a counter already at 16 reads past
// the array: quirk). Once either counter reaches 16 the
// pool is retired (curPreallocSource = nullptr) so the
// next resource allocates a fresh one. referenceCount
// and firstArray are NOT initialised here (quirk): the
// caller (ArrayState's copy ctor, TERAMATI) sets both.
SharedGPUResource::SharedGPUResource() {
    if (!curPreallocSource) {
        PreallocatedBuffers* source = new PreallocatedBuffers;
        for (int i = 0; i < 16; i++) {
            source->indexBuffers[i] =
                sgreext::RQIndexBufferCreate(0, nullptr, 0);
            source->vertexBuffers[i] =
                sgreext::RQVertexBufferCreate(nullptr, 0);
        }
        source->vertexBuffersUsed = 0;
        source->indexBuffersUsed = 0;
        source->numDeallocated = 0;
        curPreallocSource = source;
    }
    bufferSource = curPreallocSource;
    const int32 vertexSlot = bufferSource->vertexBuffersUsed;
    bufferSource->vertexBuffersUsed = vertexSlot + 1;
    vertexGPU = bufferSource->vertexBuffers[vertexSlot];
    const int32 indexSlot = bufferSource->indexBuffersUsed;
    bufferSource->indexBuffersUsed = indexSlot + 1;
    indexGPU = bufferSource->indexBuffers[indexSlot];
    if (bufferSource->vertexBuffersUsed == 16 ||
        bufferSource->indexBuffersUsed == 16)
        curPreallocSource = nullptr;
}
