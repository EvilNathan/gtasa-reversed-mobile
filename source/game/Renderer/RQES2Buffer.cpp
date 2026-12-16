#include "RQES2Buffer.h"

#include <cstdint>
#include <cstring>

// RQES2Buffer free functions, reversed from libGTASA.so
// arm64 (locked SHA-256 12527bfd...). Status: reversed,
// NOT verified on device. Quirks of the original are kept
// and noted in the header. GL entry points are the
// target's PLT imports (TERAMATI via .rela.plt); constants
// are the immediates in the disassembly.

extern "C" {
void glGenBuffers(int32 n, uint32* buffers);
void glDeleteBuffers(int32 n, const uint32* buffers);
void glBindBuffer(uint32 target, uint32 buffer);
void glBufferData(uint32 target, uint64 size,
                  const void* data, uint32 usage);
void glEnableVertexAttribArray(uint32 index);
void glDisableVertexAttribArray(uint32 index);
void glVertexAttribPointer(uint32 index, int32 size,
                           uint32 type, uint8 normalized,
                           uint32 stride,
                           const void* pointer);
void glDrawElements(uint32 mode, int32 count, uint32 type,
                    const void* indices);
void glDrawArrays(uint32 mode, int32 first, int32 count);
}

namespace {
constexpr uint32 kGLArrayBuffer = 0x8892;
constexpr uint32 kGLElementArrayBuffer = 0x8893;
constexpr uint32 kGLDynamicDraw = 0x88E4;
constexpr uint32 kGLUnsignedShort = 0x1403;
constexpr uint32 kGLFloat = 0x1406;
// GL primitive modes the RQDrawMode switch produces.
constexpr uint32 kGLLines = 1;
constexpr uint32 kGLLineStrip = 3;
constexpr uint32 kGLTriangles = 4;
constexpr uint32 kGLTriangleStrip = 5;
constexpr uint32 kGLTriangleFan = 6;

// RQVertexBufferDescription layout (see header CONFLICTS:
// the canonical definition in ArrayState.h cannot be
// included here). Offsets TERAMATI (DWARF + disassembly).
constexpr int kAttrCount = 7;       // VAT_MAX
constexpr int kAttrStride = 0x14;   // sizeof attribute
constexpr int kDescSize = 0x8C;     // 7 * 0x14
constexpr int kAttrNormalized = 0x01;
constexpr int kAttrCountField = 0x04;
constexpr int kAttrStrideField = 0x08;
constexpr int kAttrOffsetField = 0x0C;
constexpr int kAttrFormatField = 0x10;
static_assert(kAttrCount * kAttrStride == kDescSize,
              "description size mismatch");

template <typename T>
T Load(const char* p) {
    T v;
    std::memcpy(&v, p, sizeof(v));
    return v;
}

// Shared rqVertexBufferUpdate / rqIndexBufferUpdate body
// shape: {buf, uint32 size, pad to 8, data}. The data
// pointer is align8(p + 12) and the cursor ends at
// data + align8(size); size 0 leaves p at +12 and the
// buffer untouched. Returns the data pointer, or nullptr
// for size 0.
const char* UpdatePayload(char*& p, uint32& size) {
    size = Load<uint32>(p + 8);
    p += 12;
    if (size == 0)
        return nullptr;
    std::uintptr_t data =
        (reinterpret_cast<std::uintptr_t>(p) + 7) &
        ~std::uintptr_t(7);
    p = reinterpret_cast<char*>(
        data + ((size + 7) & ~uint32(7)));
    return reinterpret_cast<const char*>(data);
}

// RQDrawMode -> GL mode, -1 for Quads / out of range
// (both handled by the callers, as in the original jump
// tables).
int32 DrawModeToGL(int32 mode) {
    switch (mode) {
    case 0: return kGLTriangles;     // RDM_Tris
    case 1: return kGLTriangleStrip; // RDM_TriStrip
    case 2: return kGLTriangleFan;   // RDM_TriFan
    case 4: return kGLLines;         // RDM_Lines
    case 5: return kGLLineStrip;     // RDM_LineStrip
    default: return -1;
    }
}
} // namespace

// Globals of this TU (plain symbols in the target, hence
// the asm labels). activeDesc's storage is defined as
// bytes because its type is incomplete here (see header);
// the size/alignment match RQVertexBufferDescription.
bool invalidateActiveAttribs asm("invalidateActiveAttribs");
alignas(4) char g_activeDesc[kDescSize] asm("activeDesc");

// ES2IndexBuffer statics (RQES2Buffer.cpp:160..164),
// defined here, their original TU.
const void* ES2IndexBuffer::curCPUBuffer; // 0x896088
uint32 ES2IndexBuffer::curCPUSize;        // 0x896090
void* ES2IndexBuffer::safeCPUBuffer;      // 0x896098
uint32 ES2IndexBuffer::safeCPUSize;       // 0x8960A0

GLenum RQVertexAttrFormatToGL(
    RQVertexAttributeFormat format) {
    switch (static_cast<int32>(format)) {
    case 0: return 0x1406; // VAF_Float  -> GL_FLOAT
    case 1: return 0x1400; // VAF_Byte   -> GL_BYTE
    case 2: return 0x1401; // VAF_UByte  -> GL_UNSIGNED_BYTE
    case 3: return 0x1402; // VAF_Short  -> GL_SHORT
    case 4: return 0x1403; // VAF_UShort -> GL_UNSIGNED_SHORT
    default: return 0;     // VAF_CMP and anything else
    }
}

void RQ_Command_rqVertexBufferCreate(char*& p) {
    ES2VertexBuffer* buf = Load<ES2VertexBuffer*>(p);
    p += 8;
    glGenBuffers(1, &buf->bufferId);
    glBindBuffer(kGLArrayBuffer, buf->bufferId);
}

void RQ_Command_rqVertexBufferUpdate(char*& p) {
    ES2VertexBuffer* buf = Load<ES2VertexBuffer*>(p);
    uint32 size;
    const char* data = UpdatePayload(p, size);
    if (!data)
        return;
    buf->size = size;
    glBufferData(kGLArrayBuffer, size, data,
                 kGLDynamicDraw);
}

void RQ_Command_rqVertexBufferDelete(char*& p) {
    ES2VertexBuffer* buf = Load<ES2VertexBuffer*>(p);
    p += 8;
    glDeleteBuffers(1, &buf->bufferId);
    buf->bufferId = 0;
    delete buf;
}

void RQ_Command_rqIndexBufferCreate(char*& p) {
    ES2IndexBuffer* buf = Load<ES2IndexBuffer*>(p);
    p += 8;
    glGenBuffers(1, &buf->bufferId);
    glBindBuffer(kGLElementArrayBuffer, buf->bufferId);
}

void RQ_Command_rqIndexBufferSelect(char*& p) {
    ES2IndexBuffer* buf = Load<ES2IndexBuffer*>(p);
    p += 8;
    glBindBuffer(kGLElementArrayBuffer,
                 buf ? buf->bufferId : 0);
    ES2IndexBuffer::curCPUBuffer = nullptr;
}

void RQ_Command_rqIndexBufferUpdate(char*& p) {
    ES2IndexBuffer* buf = Load<ES2IndexBuffer*>(p);
    uint32 size;
    const char* data = UpdatePayload(p, size);
    if (!data)
        return;
    buf->size = size;
    glBufferData(kGLElementArrayBuffer, size, data,
                 kGLDynamicDraw);
}

void RQ_Command_rqIndexBufferDelete(char*& p) {
    ES2IndexBuffer* buf = Load<ES2IndexBuffer*>(p);
    p += 8;
    glDeleteBuffers(1, &buf->bufferId);
    buf->bufferId = 0;
    delete buf;
}

void RQ_Command_rqVertexStateDelete(char*& p) {
    ES2VertexState* state = Load<ES2VertexState*>(p);
    p += 8;
    delete state;
}

void RQ_Command_rqSetVertexDescription(char*& p) {
    int32 head = Load<int32>(p);
    const char* desc = p + 4;
    p += 0x90;
    // Read once, before the loop (TERAMATI); the enable /
    // disable checks below re-read the flag each attribute.
    int32 negInvalidate = -static_cast<int32>(
        invalidateActiveAttribs);
    for (int i = 0; i < kAttrCount; i++) {
        const char* attr = desc + i * kAttrStride;
        char* active = g_activeDesc + i * kAttrStride;
        if (Load<uint8>(attr) != 0) { // enabled
            if (Load<uint8>(active) == 0 ||
                invalidateActiveAttribs)
                glEnableVertexAttribArray(i);
            // memcmp runs unconditionally (TERAMATI).
            int cmp = std::memcmp(active, attr, kAttrStride);
            const void* cpu =
                ES2VertexBuffer::curCPUBuffer;
            if (head != negInvalidate || cmp != 0 || cpu) {
                glVertexAttribPointer(
                    i, Load<uint32>(attr + kAttrCountField),
                    RQVertexAttrFormatToGL(
                        static_cast<RQVertexAttributeFormat>(
                            Load<int32>(
                                attr + kAttrFormatField))),
                    Load<uint8>(attr + kAttrNormalized),
                    Load<uint32>(attr + kAttrStrideField),
                    reinterpret_cast<const void*>(
                        reinterpret_cast<std::uintptr_t>(cpu) +
                        Load<uint32>(
                            attr + kAttrOffsetField)));
            }
        } else if (Load<uint8>(active) != 0 ||
                   invalidateActiveAttribs) {
            glDisableVertexAttribArray(i);
        }
    }
    std::memcpy(g_activeDesc, desc, kDescSize);
    invalidateActiveAttribs = false;
}

void RQ_Command_rqDrawIndexed(char*& p) {
    int32 mode = Load<int32>(p);
    int32 count = Load<int32>(p + 4);
    int64 offset = Load<int64>(p + 8);
    p += 0x10;
    const void* indices = reinterpret_cast<const void*>(
        reinterpret_cast<std::uintptr_t>(
            ES2IndexBuffer::curCPUBuffer) +
        static_cast<std::uintptr_t>(offset));
    ES2BindActiveTextures();
    if (mode == 1 && ES2IndexBuffer::curCPUBuffer &&
        ES2VertexBuffer::curCPUBuffer && RQCaps[13]) {
        // TriStrip fixup: point every disabled attribute
        // at the CPU vertex buffer, then disable it again.
        uint32 stride =
            Load<uint32>(g_activeDesc + kAttrStrideField);
        for (int i = 0; i < kAttrCount; i++) {
            if (Load<uint8>(g_activeDesc +
                            i * kAttrStride) == 0) {
                glVertexAttribPointer(
                    i, 3, kGLFloat, 0, stride,
                    ES2VertexBuffer::curCPUBuffer);
                glDisableVertexAttribArray(i);
            }
        }
        glDrawElements(kGLTriangleStrip, count,
                       kGLUnsignedShort, indices);
        return;
    }
    if (mode == 3) { // RDM_Quads
        // Same fan redrawn from indices + count, the
        // pointer never advances (quirk kept).
        const void* quad =
            reinterpret_cast<const void*>(
                reinterpret_cast<std::uintptr_t>(indices) +
                static_cast<uint32>(count));
        for (uint32 i = 0; i < static_cast<uint32>(count);
             i += 4)
            glDrawElements(kGLTriangleFan, 4,
                           kGLUnsignedShort, quad);
        return;
    }
    int32 glMode = DrawModeToGL(mode);
    if (glMode >= 0)
        glDrawElements(glMode, count, kGLUnsignedShort,
                       indices);
}

void RQ_Command_rqDrawNonIndexed(char*& p) {
    int32 mode = Load<int32>(p);
    int32 first = Load<int32>(p + 4);
    int32 count = Load<int32>(p + 8);
    p += 0x0C;
    ES2BindActiveTextures();
    if (mode == 3) { // RDM_Quads
        for (uint32 i = 0; i < static_cast<uint32>(count);
             i += 4)
            glDrawArrays(kGLTriangleFan,
                         first + static_cast<int32>(i), 4);
        return;
    }
    int32 glMode = DrawModeToGL(mode);
    if (glMode >= 0)
        glDrawArrays(glMode, first, count);
}
