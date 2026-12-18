#include "ImplArrays.h"

#include "EmuImmRendering.h" // GLTypeToRQ (reversed)

#include <cstring>

// ImplArrays free functions, reversed from libGTASA.so
// arm64 (locked SHA-256 12527bfd...). Status: reversed,
// NOT verified on device. Quirks of the original are kept
// and noted inline. External calls TERAMATI via PLT
// relocations: memset/memcpy, operator new/delete,
// GLTypeToRQ (0x24CD38), and the already-reversed
// ArrayState copy ctor/dtor/Draw/DrawWithIndex and
// SharedGPUResource::Construct/GetCurrentSize (the latter
// is inlined in the original emu_ArraysShareResource;
// calling the reversed out-of-line copy is behaviourally
// identical).

// TU globals, in original address order. staticState's
// dynamic initialisation (default ctor = memset, dtor
// registered with __cxa_atexit) replicates
// _GLOBAL__sub_I_ImplArrays.cpp (0x232288, TERAMATI).
PreallocatedBuffers* curPreallocSource; // 0x891078
SharedGPUResource* curGPUResource;     // 0x891080
ArrayState staticState;                // 0x891088
GLboolean useGPUForArrays;             // 0x891168
GLboolean sharingGPUResource;          // 0x891169

namespace {
ArrayState* FromHandle(unsigned long long arrays) {
    return reinterpret_cast<ArrayState*>(
        static_cast<uintptr_t>(arrays));
}
unsigned long long ToHandle(const void* ptr) {
    return static_cast<unsigned long long>(
        reinterpret_cast<uintptr_t>(ptr));
}
} // namespace

// 0x24FFDC. Table TERAMATI from .rodata 0x70C1C0:
// GL_LINES, GL_LINE_LOOP, GL_LINE_STRIP, GL_TRIANGLES,
// GL_TRIANGLE_STRIP, GL_TRIANGLE_FAN, GL_QUADS. Note
// GL_LINE_LOOP and GL_TRIANGLES both map to RDM_Tris.
RQDrawMode GLDrawModeToRQ(GLenum mode) {
    static const int32 cModes[7] = {4, 0, 5, 0, 1, 2, 3};
    const uint32 index = mode - 1;
    return index <= 6 ? static_cast<RQDrawMode>(cModes[index])
                      : RDM_Tris;
}

// 0x250000. Empty in the original (single ret).
void emu_ArraysProcessQueue(GLboolean) {}

// 0x25022C.
void emu_ArraysReset() { staticState.Reset(); }

// 0x250240. The size switch has no default: an unknown
// type keeps the previous indexSize (quirk kept). The
// shifts wrap in uint32 exactly as the original lsl does.
void emu_ArraysIndices(void* indices, GLenum type,
                       GLuint count) {
    staticState.indexPtr = indices;
    staticState.indexType = type;
    staticState.indexCount = count;
    switch (type) {
    case 0x1401: // GL_UNSIGNED_BYTE
        staticState.indexSize = count;
        break;
    case 0x1403: // GL_UNSIGNED_SHORT
        staticState.indexSize = count << 1;
        break;
    case 0x1405: // GL_UNSIGNED_INT
        staticState.indexSize = count << 2;
        break;
    default:
        break;
    }
}

// 0x250288. isCopy path: memcpy over the existing
// vertexPtr using the *argument* buffSize, and
// vertexBuffSize/vertexCount/vertexStride are NOT
// updated (quirk kept).
void emu_ArraysVertex(void* vertices, GLuint buffSize,
                      GLuint vertexCount, GLuint vertexStride) {
    if (staticState.isCopy) {
        std::memcpy(staticState.vertexPtr, vertices, buffSize);
        return;
    }
    staticState.vertexPtr = vertices;
    staticState.vertexBuffSize = buffSize;
    staticState.vertexCount = vertexCount;
    staticState.vertexStride = vertexStride;
}

// 0x2502BC. GLTypeToRQ is called before any store; index
// is unchecked, so index >= VAT_MAX writes past desc into
// the rest of staticState (quirk kept). normalized is
// stored as a strict 0/1 boolean; count takes the signed
// size bit-for-bit; stride is cleared.
void emu_ArraysVertexAttrib(GLuint index, int32 size,
                            GLenum type,
                            GLboolean normalized,
                            int32 offset) {
    const RQVertexAttributeFormat format = GLTypeToRQ(type);
    RQVertexAttributeDescription& attrib =
        staticState.desc.attributes[index];
    attrib.offset = static_cast<uint32>(offset);
    attrib.format = format;
    attrib.enabled = true;
    attrib.normalized = normalized != 0;
    attrib.count = static_cast<uint32>(size);
    attrib.stride = 0;
}

// 0x250324.
unsigned long long emu_ArraysStore(GLboolean skipGPU,
                                   GLboolean shareVertex) {
    return ToHandle(
        new ArrayState(staticState, skipGPU, shareVertex));
}

// 0x250370. Whole-object copy over staticState, whatever
// it previously owned is leaked (quirk kept).
void* emu_ArraysLock(unsigned long long arrays) {
    __builtin_memcpy(static_cast<void*>(&staticState),
                     FromHandle(arrays), sizeof(staticState));
    return staticState.vertexPtr;
}

// 0x2503A8.
void emu_ArraysUnlock(unsigned long long arrays) {
    __builtin_memcpy(static_cast<void*>(FromHandle(arrays)),
                     &staticState, sizeof(staticState));
}

// 0x2503B8.
void emu_ArraysDrawStored(unsigned long long arrays,
                          GLenum mode) {
    FromHandle(arrays)->Draw(mode);
}

// 0x2504A0. Handles are swapped for DrawWithIndex: the
// second handle is the object, the first is `other`.
void emu_ArraysDrawStoredSeparate(
    unsigned long long indexArrays,
    unsigned long long vertexArrays, GLenum mode,
    GLuint startIndex, GLuint count) {
    FromHandle(vertexArrays)
        ->DrawWithIndex(FromHandle(indexArrays), mode,
                        startIndex, count);
}

// 0x2505C0.
void emu_ArraysDrawCurrent(GLenum mode) {
    staticState.Draw(mode);
}

// 0x2505D8.
void emu_ArraysDelete(unsigned long long arrays) {
    ArrayState* state = FromHandle(arrays);
    if (state)
        delete state;
}

// 0x250610. No null check: emu_ArraysGetID(0) faults in
// the original (quirk kept).
unsigned long long emu_ArraysGetID(unsigned long long arrays) {
    return ToHandle(FromHandle(arrays)->GPUresource);
}

// 0x250618.
void emu_ArraysSetUseGPU(GLboolean useGPU) {
    useGPUForArrays = useGPU;
}

// 0x250628. The size test is signed (b.le in the
// original), so a packed size that wraps negative also
// skips Construct. curGPUResource is only cleared on the
// Construct path (quirk kept). The original inlines
// GetCurrentSize's loop and additionally requires
// firstArray != nullptr; an empty list sizes to 0, which
// takes the same skip path.
void emu_ArraysShareResource(GLboolean share) {
    sharingGPUResource = share;
    if (!share && curGPUResource &&
        curGPUResource->firstArray &&
        curGPUResource->GetCurrentSize() > 0x4000) {
        curGPUResource->Construct();
        curGPUResource = nullptr;
    }
}

// 0x2506A8.
GLboolean emu_ArraysGetShareResource() {
    return sharingGPUResource;
}
