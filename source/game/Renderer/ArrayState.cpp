#include "ArrayState.h"

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <new>

// ArrayState, reversed from libGTASA.so arm64 (locked
// SHA-256 12527bfd...). Status: reversed, NOT verified on
// device. Quirks of the original are kept and noted inline.

namespace arrayext { // external symbols, original names
extern uint8 sharingGPUResource asm("sharingGPUResource");
extern SharedGPUResource* curGPUResource asm("curGPUResource");
extern PreallocatedBuffers* curPreallocSource
    asm("curPreallocSource");
extern uint32 curShaderStateFlags asm("curShaderStateFlags");
extern uint32 curEmulatorStateFlags
    asm("curEmulatorStateFlags");

// RQVertexBuffer::Set (0x267EC8 / 0x2680F4). Declared as
// free functions so a null buffer is passed through exactly
// as in the original (static-ness INFERENSI from the call
// sites, which pass only the buffer).
void RQVertexBufferSet(RQVertexBuffer* buffer)
    asm("_ZN14RQVertexBuffer3SetEPS_");
void RQVertexBufferSetCPU(const void* data, uint32 size,
                          void (*callback)())
    asm("_ZN14RQVertexBuffer3SetEPKvjPFvvE");
// RQIndexBuffer::Set (0x268644 / 0x268748).
void RQIndexBufferSet(RQIndexBuffer* buffer)
    asm("_ZN13RQIndexBuffer3SetEPS_");
void RQIndexBufferSetCPU(const void* data, uint32 size)
    asm("_ZN13RQIndexBuffer3SetEPKvj");
// RQSetDescription (0x268B18).
void RQSetDescription(const RQVertexBufferDescription& desc)
    asm("_Z16RQSetDescriptionRK25RQVertexBufferDescription");
// RQDrawIndexed (0x268D54) / RQDrawNonIndexed (0x268E78).
void RQDrawIndexed(RQShader* shader, RQDrawMode mode,
                   uint32 count, void* indexOffset)
    asm("_Z13RQDrawIndexedP8RQShader10RQDrawModejPv");
void RQDrawNonIndexed(RQShader* shader, RQDrawMode mode,
                      uint32 first, uint32 count)
    asm("_Z16RQDrawNonIndexedP8RQShader10RQDrawModejj");
// RQVertexState::Delete (0x268C64).
void RQVertexStateDelete(RQVertexState* state)
    asm("_ZN13RQVertexState6DeleteEPS_");
// PreallocatedBuffers::ForceDeallocate (0x250CA0), called
// with a possibly-null `this` in the original (quirk kept
// by declaring it as a free function here).
bool ForceDeallocate(PreallocatedBuffers* self,
                     RQIndexBuffer* indexBuffer,
                     RQVertexBuffer* vertexBuffer)
    asm("_ZN19PreallocatedBuffers15ForceDeallocateEP13RQIndexBufferP14RQVertexBuffer");
} // namespace arrayext

namespace {
// GLDrawModeToRQ (0x24FFDC) inlined at both draw sites:
// cModes[mode - 1] for GL modes 1..7, RDM_Tris otherwise
// (GL_LINE_LOOP and out-of-range modes map to RDM_Tris:
// quirk kept). Table TERAMATI from .rodata 0x70C1C0.
RQDrawMode GLDrawModeToRQ(GLenum mode) {
    static const int32 cModes[7] = {4, 0, 5, 0, 1, 2, 3};
    uint32 index = mode - 1;
    return index <= 6 ? (RQDrawMode)cModes[index] : RDM_Tris;
}
} // namespace

// 0x2506B8. desc is default-constructed first (enabled =
// false for all 7 attributes), then the source is copied
// over everything except `state` (0xD8 bytes).
ArrayState::ArrayState(const ArrayState& src,
                       GLboolean skipGPU,
                       GLboolean shareVertex) {
    __builtin_memcpy((void*)this, &src, 0xD8);
    isCopy = 1;
    state = nullptr;
    GPUresource = nullptr;
    nextGPUArray = nullptr;

    if (indexPtr) {
        if (indexType == 0x1405) { // GL_UNSIGNED_INT
            // Convert to 16-bit indices. indexType is NOT
            // updated to GL_UNSIGNED_SHORT (quirk kept);
            // malloc result is unchecked (quirk kept).
            uint16* converted = (uint16*)std::malloc(
                indexCount * sizeof(uint16));
            const uint32* from = (const uint32*)indexPtr;
            for (uint32 i = 0; i < indexCount; i++)
                converted[i] = (uint16)from[i];
            indexPtr = converted;
            indexSize = indexCount * sizeof(uint16);
        } else {
            void* copy = std::malloc(indexSize);
            std::memcpy(copy, indexPtr, indexSize);
            indexPtr = copy;
        }
    }
    if (!shareVertex && vertexPtr) {
        void* copy = std::malloc(vertexBuffSize);
        std::memcpy(copy, vertexPtr, vertexBuffSize);
        vertexPtr = copy;
    }
    if (skipGPU)
        return;

    // GPUresource is never assigned here (quirk kept);
    // linking into curGPUResource's list is all that
    // happens. Construct() presumably fills it in later
    // (INFERENSI, BELUM TERBUKTI).
    if (arrayext::sharingGPUResource) {
        if (!arrayext::curGPUResource) {
            arrayext::curGPUResource = new SharedGPUResource;
            arrayext::curGPUResource->firstArray = this;
            arrayext::curGPUResource->referenceCount = 1;
        } else {
            nextGPUArray =
                arrayext::curGPUResource->firstArray;
            arrayext::curGPUResource->firstArray = this;
            arrayext::curGPUResource->referenceCount++;
        }
    } else {
        if (arrayext::curGPUResource) {
            arrayext::curGPUResource->Construct();
            arrayext::curGPUResource = nullptr;
        }
        arrayext::curGPUResource = new SharedGPUResource;
        arrayext::curGPUResource->firstArray = this;
        arrayext::curGPUResource->referenceCount = 1;
        arrayext::curGPUResource->Construct();
        arrayext::curGPUResource = nullptr;
    }
}

// 0x2508E0.
ArrayState::~ArrayState() {
    // A non-copy owns nothing and is not even unlinked
    // from curGPUResource's list (quirk kept).
    if (!isCopy)
        return;
    if (indexPtr) {
        std::free(indexPtr);
        indexPtr = nullptr;
    }
    if (vertexPtr) {
        std::free(vertexPtr);
        vertexPtr = nullptr;
    }
    if (GPUresource) {
        SharedGPUResource* resource = GPUresource;
        // SharedGPUResource::DecRefCount, inlined.
        if (--resource->referenceCount == 0) {
            if (arrayext::ForceDeallocate(
                    resource->bufferSource,
                    resource->indexGPU,
                    resource->vertexGPU)) {
                PreallocatedBuffers* source =
                    resource->bufferSource;
                if (source)
                    ::operator delete(source);
                if (source == arrayext::curPreallocSource)
                    arrayext::curPreallocSource = nullptr;
            }
            ::operator delete(resource);
        }
        GPUresource = nullptr;
    }
    if (state)
        arrayext::RQVertexStateDelete(state);
    if (arrayext::curGPUResource) {
        ArrayState** link =
            &arrayext::curGPUResource->firstArray;
        while (*link && *link != this)
            link = &(*link)->nextGPUArray;
        if (*link == this)
            *link = nextGPUArray;
    }
}

// 0x2509E4.
bool ArrayState::SetupVertexState(ArrayState* other,
                                  bool indexFromOther) {
    // Only attribute 0's stride is tested, then every
    // attribute's stride is overwritten (quirk kept).
    if (desc.attributes[0].stride == 0)
        for (int i = 0; i < VAT_MAX; i++)
            desc.attributes[i].stride = vertexStride;

    if (GPUresource)
        arrayext::RQVertexBufferSet(GPUresource->vertexGPU);
    else
        arrayext::RQVertexBufferSetCPU(
            vertexPtr, vertexCount * vertexStride, nullptr);

    if (indexFromOther) {
        if (other) {
            if (other->GPUresource)
                arrayext::RQIndexBufferSet(
                    other->GPUresource->indexGPU);
            else
                // Always 2 bytes per index, whatever
                // indexType says (quirk kept).
                arrayext::RQIndexBufferSetCPU(
                    other->indexPtr, other->indexCount * 2);
        }
    } else if (indexPtr) {
        if (GPUresource)
            arrayext::RQIndexBufferSet(GPUresource->indexGPU);
        else
            arrayext::RQIndexBufferSetCPU(indexPtr,
                                         indexCount * 2);
    }
    arrayext::RQSetDescription(desc);
    return false; // always (quirk kept)
}

// 0x250AC8. Flag bit meanings BELUM TERBUKTI; the stores
// to the globals happen in the original's order.
void ArrayState::SetupDrawState() {
    const RQVertexAttributeDescription& texCoord =
        desc.attributes[VAT_TexCoord];
    uint32 flags = arrayext::curShaderStateFlags;
    if (texCoord.enabled) {
        flags = texCoord.count == 4 ? flags | 0x40000
                                    : flags & ~0x40000u;
        arrayext::curShaderStateFlags = flags;
        flags = texCoord.format == VAF_Short ? flags | 0x20000
                                     : flags & ~0x20000u;
    } else {
        flags &= ~0x40000u;
        arrayext::curShaderStateFlags = flags;
        flags &= ~0x20000u;
    }
    arrayext::curShaderStateFlags = flags;

    const RQVertexAttributeDescription& normal =
        desc.attributes[VAT_Normal];
    if (normal.enabled && normal.format == VAF_UByte)
        flags |= 0x400000;
    else
        flags &= ~0x400000u;
    arrayext::curShaderStateFlags = flags;

    if (desc.attributes[VAT_Color].enabled) {
        arrayext::curEmulatorStateFlags |= 0x800000;
        flags &= ~0x200000u;
    } else {
        arrayext::curEmulatorStateFlags &= ~0x800000u;
        flags |= 0x200000;
    }
    flags &= ~0x180u;
    arrayext::curShaderStateFlags = flags;

    if (desc.attributes[VAT_BoneIndices].enabled &&
        desc.attributes[VAT_BoneWeight].enabled) {
        flags |= desc.attributes[VAT_BoneWeight].count == 4
                     ? 0x100
                     : 0x80;
        arrayext::curShaderStateFlags = flags;
    }
    EmuShader::AssignShader(normal.enabled);
}

// 0x2503BC.
void ArrayState::Draw(GLenum mode) {
    if (arrayext::sharingGPUResource)
        return;
    SetupVertexState(this, indexCount != 0);
    SetupDrawState();
    if (indexCount)
        // Offset is 0 without a GPU resource; indexPtr is
        // never passed here (quirk kept).
        arrayext::RQDrawIndexed(
            EmuShader::curSelectedShader,
            GLDrawModeToRQ(mode), indexCount,
            GPUresource ? (void*)(uintptr_t)indexGPUOffset
                        : nullptr);
    else
        arrayext::RQDrawNonIndexed(
            EmuShader::curSelectedShader,
            GLDrawModeToRQ(mode), 0, vertexCount);
}

// 0x2504B0.
void ArrayState::DrawWithIndex(ArrayState* other,
                               GLenum mode,
                               GLuint startIndex,
                               GLuint count) {
    if (arrayext::sharingGPUResource)
        return;
    SetupVertexState(other, true);
    SetupDrawState();
    if (other)
        arrayext::RQDrawIndexed(
            EmuShader::curSelectedShader,
            GLDrawModeToRQ(mode), count,
            other->GPUresource
                ? (void*)(uintptr_t)(other->indexGPUOffset +
                                     (uint32)(startIndex << 1))
                : (void*)(uintptr_t)(uint32)(startIndex
                                             << 1));
    else
        // `count` is ignored; vertexCount is drawn instead
        // (quirk kept).
        arrayext::RQDrawNonIndexed(
            EmuShader::curSelectedShader,
            GLDrawModeToRQ(mode), 0, vertexCount);
}
