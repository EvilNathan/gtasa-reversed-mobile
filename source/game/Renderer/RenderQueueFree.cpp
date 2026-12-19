#include "RenderQueueFree.h"

#include <cstdint>
#include <cstdlib>
#include <cstring>

// RenderQueueFree, reversed from libGTASA.so arm64 (locked
// SHA-256 12527bfd...). Status: reversed, NOT verified on
// device. Quirks of the original are kept and noted in
// the header. GL entry points are the target's PLT imports
// (TERAMATI via .rela.plt); constants are the immediates
// in the disassembly.

extern "C" {
void glBindBuffer(uint32 target, uint32 buffer);
void glFrontFace(uint32 mode);
void glEnable(uint32 cap);
void glDisable(uint32 cap);
void glDepthMask(uint8 flag);
void glDepthFunc(uint32 func);
void glReadPixels(int32 x, int32 y, int32 width,
                  int32 height, uint32 format, uint32 type,
                  void* pixels);
void glViewport(int32 x, int32 y, int32 width, int32 height);
}

namespace {
constexpr uint32 kGLArrayBuffer = 0x8892;
constexpr uint32 kGLCW = 0x900;
constexpr uint32 kGLCCW = 0x901;
constexpr uint32 kGLDepthTest = 0xB71;
constexpr uint32 kGLBlend = 0xBE2;
constexpr uint32 kGLRGBA = 0x1908;
constexpr uint32 kGLUnsignedByte = 0x1401;
constexpr uint32 kGLNever = 0x200;
constexpr uint32 kGLAlways = 0x207;
constexpr uint32 kGLPolygonOffsetFill = 0x8037;

template <typename T>
T Load(const char* p) {
    T v;
    std::memcpy(&v, p, sizeof(v));
    return v;
}

int32 LoadI32Advance(char*& p) {
    int32 v = Load<int32>(p);
    p += 4;
    return v;
}

void EnableCap(char*& p, uint32 cap) {
    if (LoadI32Advance(p) != 0)
        glEnable(cap);
    else
        glDisable(cap);
}

// Shared rqVertexBufferCPU / rqIndexBufferCPU body shape:
// size at +0, data at align8(p + 4) computed by the
// original as (p + 11) & ~7 (TERAMATI), cursor ends at
// data + align8(size).
char* CpuPayload(char*& p, uint32& size) {
    size = Load<uint32>(p);
    std::uintptr_t data =
        (reinterpret_cast<std::uintptr_t>(p) + 11) &
        ~std::uintptr_t(7);
    p = reinterpret_cast<char*>(
        data + ((size + 7) & ~uint32(7)));
    return reinterpret_cast<char*>(data);
}
} // namespace

void dxtSwizzler_GetNativeFormat() {
    if (RQCaps[3])
        NativeFormat = 0;
    else
        NativeFormat = RQCaps[4] ? 1 : 3; // STF_UNC (0x243B10)
}

void RQ_Command_rqVertexBufferSelect(char*& p) {
    ES2VertexBuffer* buf = Load<ES2VertexBuffer*>(p);
    p += 8;
    if (buf) {
        glBindBuffer(kGLArrayBuffer, buf->bufferId);
        ES2VertexBuffer::curCPUBuffer = nullptr;
    } else {
        glBindBuffer(kGLArrayBuffer, 0);
    }
}

void RQ_Command_rqVertexBufferCPU(char*& p) {
    uint32 size;
    char* data = CpuPayload(p, size);
    ES2VertexBuffer::curCPUBuffer = data;
    ES2VertexBuffer::curCPUSize = size;
}

void RQ_Command_rqIndexBufferCPU(char*& p) {
    uint32 size;
    char* data = CpuPayload(p, size);
    ES2IndexBuffer::curCPUBuffer = data;
    ES2IndexBuffer::curCPUSize = size;
}

void RQ_Command_rqVertexStateCreate(char*& p) { p += 0xA4; }

void RQ_Command_rqVertexStateApply(char*& p) { p += 8; }

void RQ_Command_rqReadPixels(char*& p) {
    int32 x = Load<int32>(p);
    int32 y = Load<int32>(p + 4);
    int32 w = Load<int32>(p + 8);
    int32 h = Load<int32>(p + 12);
    void* pixels = Load<void*>(p + 16);
    p += 0x18;
    glReadPixels(x, y, w, h, kGLRGBA, kGLUnsignedByte,
                 pixels);
}

void RQ_Command_rqSetWindingOrder(char*& p) {
    int32 v = LoadI32Advance(p);
    glFrontFace(v == 1 ? kGLCW : kGLCCW);
}

void RQ_Command_rqEnableBlend(char*& p) {
    EnableCap(p, kGLBlend);
}

void RQ_Command_rqEnableDepthRead(char*& p) {
    EnableCap(p, kGLDepthTest);
}

void RQ_Command_rqEnableDepthWrite(char*& p) {
    glDepthMask(LoadI32Advance(p) != 0 ? 1 : 0);
}

void RQ_Command_rqSetZBias(char*& p) {
    EnableCap(p, kGLPolygonOffsetFill);
}

void RQ_Command_rqDepthFunc(char*& p) {
    uint32 v = Load<uint32>(p);
    p += 4;
    glDepthFunc(v < 8 ? kGLNever + v : kGLAlways);
}

void RQ_Command_rqSetCull(char*& p) {
    es2SetCull(static_cast<RQCullMode>(LoadI32Advance(p)));
}

void RQ_Command_rqDisableCull(char*& p) {
    bool want = LoadI32Advance(p) != 0;
    if (cullDisabled != want) {
        cullDisabled = want;
        if (curMode != static_cast<RQCullMode>(0))
            es2SetCull(curMode);
    }
}

void RQ_Command_rqSelectTexture(char*& p) {
    ES2Texture* tex = Load<ES2Texture*>(p);
    int32 stage = Load<int32>(p + 8);
    p += 12;
    // texID at +0x30 (private in RQTexture.h, see header).
    es2texture::activeTextures[stage] =
        Load<uint32>(reinterpret_cast<const char*>(tex) +
                     0x30);
}

void RQ_Command_rqTargetViewport(char*& p) {
    int32 x = Load<int32>(p);
    int32 y = Load<int32>(p + 4);
    int32 w = Load<int32>(p + 8);
    int32 h = Load<int32>(p + 12);
    p += 16;
    glViewport(x, y, w, h);
}

void RQ_Command_rqFree(char*& p) {
    void* ptr = Load<void*>(p);
    p += 8;
    std::free(ptr);
}

void RQ_Command_rqCopy(char*& p) {
    void* dst = Load<void*>(p);
    const void* src = Load<const void*>(p + 8);
    uint32 size = Load<uint32>(p + 16);
    p += 20;
    std::memcpy(dst, src, size);
}
