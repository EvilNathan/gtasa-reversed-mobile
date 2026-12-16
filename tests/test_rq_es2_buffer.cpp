// Host tests for RQES2Buffer free functions (reversed,
// not device-verified). Externals reversed in other TUs
// (ES2VertexBuffer statics) and in this TU ahead of their
// out-of-line definitions (ES2IndexBuffer statics) are
// stubbed weak; unreversed externals (RQCaps,
// ES2BindActiveTextures) and GL imports are stubbed
// strong. activeDesc/invalidateActiveAttribs are the real
// definitions from RQES2Buffer.cpp. No libc/libm/std::
// new/delete/vtable/typeinfo stubs.

#include "../source/game/Renderer/RQES2Buffer.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

// ---- weak stubs for reversed externals --------------------------
__attribute__((weak)) const void*
    ES2VertexBuffer::curCPUBuffer;
__attribute__((weak)) uint32 ES2VertexBuffer::curCPUSize;
__attribute__((weak)) void* ES2VertexBuffer::safeCPUBuffer;
__attribute__((weak)) uint32 ES2VertexBuffer::safeCPUSize;
__attribute__((weak)) const void*
    ES2IndexBuffer::curCPUBuffer;
__attribute__((weak)) uint32 ES2IndexBuffer::curCPUSize;
__attribute__((weak)) void* ES2IndexBuffer::safeCPUBuffer;
__attribute__((weak)) uint32 ES2IndexBuffer::safeCPUSize;

// ---- strong stubs for unreversed externals ----------------------
bool RQCaps[16] asm("RQCaps");
static int g_bindTexturesCalls;
void ES2BindActiveTextures() { g_bindTexturesCalls++; }

// ---- recording GL stubs -----------------------------------------
struct GlCall {
    const char* name;
    uint32 a, b, c, d;
    const void* ptr;
};
static GlCall g_calls[128];
static int g_callCount;
static uint32 g_nextBufferId = 100;

static void Record(const char* name, uint32 a, uint32 b,
                   uint32 c, uint32 d, const void* ptr) {
    if (g_callCount < 128)
        g_calls[g_callCount] = {name, a, b, c, d, ptr};
    g_callCount++;
}
static int CountCalls(const char* name) {
    int n = 0;
    for (int i = 0; i < g_callCount && i < 128; i++)
        if (std::strcmp(g_calls[i].name, name) == 0)
            n++;
    return n;
}
static const GlCall* NthCall(const char* name, int nth) {
    for (int i = 0; i < g_callCount && i < 128; i++)
        if (std::strcmp(g_calls[i].name, name) == 0 &&
            nth-- == 0)
            return &g_calls[i];
    return nullptr;
}
static void ResetGl() {
    g_callCount = 0;
    g_bindTexturesCalls = 0;
}

extern "C" {
void glGenBuffers(int32 n, uint32* buffers) {
    Record("glGenBuffers", n, 0, 0, 0, buffers);
    for (int32 i = 0; i < n; i++)
        buffers[i] = g_nextBufferId++;
}
void glDeleteBuffers(int32 n, const uint32* buffers) {
    Record("glDeleteBuffers", n, buffers[0], 0, 0, buffers);
}
void glBindBuffer(uint32 target, uint32 buffer) {
    Record("glBindBuffer", target, buffer, 0, 0, nullptr);
}
void glBufferData(uint32 target, uint64 size,
                  const void* data, uint32 usage) {
    Record("glBufferData", target, (uint32)size, usage, 0,
           data);
}
void glEnableVertexAttribArray(uint32 index) {
    Record("glEnableVertexAttribArray", index, 0, 0, 0,
           nullptr);
}
void glDisableVertexAttribArray(uint32 index) {
    Record("glDisableVertexAttribArray", index, 0, 0, 0,
           nullptr);
}
void glVertexAttribPointer(uint32 index, int32 size,
                           uint32 type, uint8 normalized,
                           uint32 stride,
                           const void* pointer) {
    Record("glVertexAttribPointer", index, (uint32)size,
           type, (normalized << 16) | stride, pointer);
}
void glDrawElements(uint32 mode, int32 count, uint32 type,
                    const void* indices) {
    Record("glDrawElements", mode, (uint32)count, type, 0,
           indices);
}
void glDrawArrays(uint32 mode, int32 first, int32 count) {
    Record("glDrawArrays", mode, (uint32)first,
           (uint32)count, 0, nullptr);
}
} // extern "C"

// ---- payload helpers --------------------------------------------
alignas(16) static char g_buf[1024];
static char* g_p;
static void ResetPayload() {
    std::memset(g_buf, 0, sizeof(g_buf));
    g_p = g_buf;
}
template <typename T>
static void Put(int offset, T v) {
    std::memcpy(g_buf + offset, &v, sizeof(v));
}
static char* ActiveDescBytes() {
    return reinterpret_cast<char*>(&activeDesc);
}
static void SetAttr(char* desc, int i, bool enabled,
                    bool normalized, uint32 count,
                    uint32 stride, uint32 offset,
                    int32 format) {
    char* a = desc + i * 0x14;
    std::memset(a, 0, 0x14);
    a[0] = enabled ? 1 : 0;
    a[1] = normalized ? 1 : 0;
    std::memcpy(a + 4, &count, 4);
    std::memcpy(a + 8, &stride, 4);
    std::memcpy(a + 0xC, &offset, 4);
    std::memcpy(a + 0x10, &format, 4);
}

// Fake ES2 objects: the handlers only touch fields by
// offset and virtual-delete through vtable slot 1, so a
// raw block with a two-slot fake vtable exercises them
// without stubbing the base destructors/vtables/typeinfo
// (reversed in the class TUs).
static int g_deleted;
static void FakeDelete(void* p) {
    g_deleted++;
    std::free(p);
}
static void* g_fakeVtable[2] = {
    nullptr, reinterpret_cast<void*>(&FakeDelete)};
static char* MakeFake() {
    char* p = static_cast<char*>(std::calloc(1, 32));
    void* vptr = g_fakeVtable;
    std::memcpy(p, &vptr, sizeof(vptr));
    return p;
}
static uint32& Field(char* p, int offset) {
    return *reinterpret_cast<uint32*>(p + offset);
}

int main() {
    // RQVertexAttrFormatToGL table + out of range.
    CHECK(RQVertexAttrFormatToGL(
              (RQVertexAttributeFormat)0) == 0x1406);
    CHECK(RQVertexAttrFormatToGL(
              (RQVertexAttributeFormat)1) == 0x1400);
    CHECK(RQVertexAttrFormatToGL(
              (RQVertexAttributeFormat)2) == 0x1401);
    CHECK(RQVertexAttrFormatToGL(
              (RQVertexAttributeFormat)3) == 0x1402);
    CHECK(RQVertexAttrFormatToGL(
              (RQVertexAttributeFormat)4) == 0x1403);
    CHECK(RQVertexAttrFormatToGL(
              (RQVertexAttributeFormat)5) == 0);
    CHECK(RQVertexAttrFormatToGL(
              (RQVertexAttributeFormat)-1) == 0);
    CHECK(RQVertexAttrFormatToGL(
              (RQVertexAttributeFormat)99) == 0);

    // Vertex buffer create/update/delete.
    char* vb = MakeFake(); // size +8, bufferId +12
    ResetPayload();
    ResetGl();
    Put<char*>(0, vb);
    RQ_Command_rqVertexBufferCreate(g_p);
    CHECK(g_p == g_buf + 8);
    CHECK(Field(vb, 12) == 100);
    CHECK(CountCalls("glGenBuffers") == 1);
    const GlCall* c = NthCall("glBindBuffer", 0);
    CHECK(c && c->a == 0x8892 && c->b == 100);

    // Update size 0: cursor +12 only, buffer untouched.
    ResetPayload();
    ResetGl();
    Field(vb, 8) = 77;
    Put<char*>(0, vb);
    Put<uint32>(8, 0);
    RQ_Command_rqVertexBufferUpdate(g_p);
    CHECK(g_p == g_buf + 12);
    CHECK(Field(vb, 8) == 77);
    CHECK(g_callCount == 0);

    // Update size 5: data at align8(+12)=+16, cursor
    // +16+align8(5)=+24.
    ResetPayload();
    ResetGl();
    Put<char*>(0, vb);
    Put<uint32>(8, 5);
    std::memcpy(g_buf + 16, "hello", 5);
    RQ_Command_rqVertexBufferUpdate(g_p);
    CHECK(g_p == g_buf + 24);
    CHECK(Field(vb, 8) == 5);
    c = NthCall("glBufferData", 0);
    CHECK(c && c->a == 0x8892 && c->b == 5 &&
          c->c == 0x88E4 && c->ptr == g_buf + 16);

    ResetPayload();
    ResetGl();
    Put<char*>(0, vb);
    RQ_Command_rqVertexBufferDelete(g_p); // deletes vb
    CHECK(g_p == g_buf + 8);
    c = NthCall("glDeleteBuffers", 0);
    CHECK(c && c->a == 1 && c->b == 100);

    // Index buffer create/select/update/delete.
char* ib = MakeFake(); // size +12, bufferId +16
    ResetPayload();
    ResetGl();
    Put<char*>(0, ib);
    RQ_Command_rqIndexBufferCreate(g_p);
    CHECK(Field(ib, 16) == 101);
    c = NthCall("glBindBuffer", 0);
    CHECK(c && c->a == 0x8893 && c->b == 101);

    static const char kCpu[] = "cpu";
    ES2IndexBuffer::curCPUBuffer = kCpu;
    ResetPayload();
    ResetGl();
    Put<char*>(0, ib);
    RQ_Command_rqIndexBufferSelect(g_p);
    c = NthCall("glBindBuffer", 0);
    CHECK(c && c->a == 0x8893 && c->b == 101);
    CHECK(ES2IndexBuffer::curCPUBuffer == nullptr);

    // Deselect also clears the CPU buffer (quirk).
    ES2IndexBuffer::curCPUBuffer = kCpu;
    ResetPayload();
    ResetGl();
    Put<char*>(0, nullptr);
    RQ_Command_rqIndexBufferSelect(g_p);
    c = NthCall("glBindBuffer", 0);
    CHECK(c && c->a == 0x8893 && c->b == 0);
    CHECK(ES2IndexBuffer::curCPUBuffer == nullptr);

    ResetPayload();
    ResetGl();
    Put<char*>(0, ib);
    Put<uint32>(8, 8);
    RQ_Command_rqIndexBufferUpdate(g_p);
    CHECK(g_p == g_buf + 24);
    CHECK(Field(ib, 12) == 8);
    c = NthCall("glBufferData", 0);
    CHECK(c && c->a == 0x8893 && c->b == 8 &&
          c->ptr == g_buf + 16);

    ResetPayload();
    ResetGl();
    Put<char*>(0, ib);
    RQ_Command_rqIndexBufferDelete(g_p); // deletes ib
    c = NthCall("glDeleteBuffers", 0);
    CHECK(c && c->b == 101);

    // Vertex state delete: null and non-null.
    ResetPayload();
    ResetGl();
    Put<char*>(0, nullptr);
    RQ_Command_rqVertexStateDelete(g_p);
    CHECK(g_p == g_buf + 8 && g_callCount == 0);
    ResetPayload();
    Put<char*>(0, MakeFake());
    RQ_Command_rqVertexStateDelete(g_p);
    CHECK(g_p == g_buf + 8);
    CHECK(g_deleted == 3); // vb, ib, state

    // SetVertexDescription: identical desc, head 0, no
    // invalidate, no CPU buffer -> no GL calls at all.
    std::memset(ActiveDescBytes(), 0, 0x8C);
    SetAttr(ActiveDescBytes(), 0, true, false, 3, 16, 0, 0);
    invalidateActiveAttribs = false;
    ES2VertexBuffer::curCPUBuffer = nullptr;
    ResetPayload();
    ResetGl();
    Put<int32>(0, 0);
    std::memcpy(g_buf + 4, ActiveDescBytes(), 0x8C);
    RQ_Command_rqSetVertexDescription(g_p);
    CHECK(g_p == g_buf + 0x90);
    CHECK(g_callCount == 0);
    CHECK(!invalidateActiveAttribs);

    // Changed count -> pointer only, no enable.
    ResetPayload();
    ResetGl();
    Put<int32>(0, 0);
    std::memcpy(g_buf + 4, ActiveDescBytes(), 0x8C);
    SetAttr(g_buf + 4, 0, true, true, 2, 16, 4, 4);
    RQ_Command_rqSetVertexDescription(g_p);
    CHECK(CountCalls("glEnableVertexAttribArray") == 0);
    c = NthCall("glVertexAttribPointer", 0);
    CHECK(c && c->a == 0 && c->b == 2 && c->c == 0x1403 &&
          c->d == ((1u << 16) | 16u) &&
          c->ptr == (const void*)4);
    // activeDesc now holds the new description.
    CHECK(std::memcmp(ActiveDescBytes(), g_buf + 4, 0x8C) ==
          0);

    // CPU buffer set -> pointer even when identical.
    ES2VertexBuffer::curCPUBuffer = kCpu;
    ResetPayload();
    ResetGl();
    Put<int32>(0, 0);
    std::memcpy(g_buf + 4, ActiveDescBytes(), 0x8C);
    RQ_Command_rqSetVertexDescription(g_p);
    c = NthCall("glVertexAttribPointer", 0);
    CHECK(c && c->ptr == kCpu + 4);
    ES2VertexBuffer::curCPUBuffer = nullptr;

    // Invalidate: enable the enabled, disable the rest,
    // pointer forced, flag cleared afterwards.
    invalidateActiveAttribs = true;
    ResetPayload();
    ResetGl();
    Put<int32>(0, 0);
    std::memcpy(g_buf + 4, ActiveDescBytes(), 0x8C);
    RQ_Command_rqSetVertexDescription(g_p);
    CHECK(CountCalls("glEnableVertexAttribArray") == 1);
    CHECK(CountCalls("glDisableVertexAttribArray") == 6);
    CHECK(CountCalls("glVertexAttribPointer") == 1);
    CHECK(!invalidateActiveAttribs);

    // Disable transition without invalidate.
    ResetPayload();
    ResetGl();
    Put<int32>(0, 0);
    std::memset(g_buf + 4, 0, 0x8C);
    RQ_Command_rqSetVertexDescription(g_p);
    CHECK(CountCalls("glDisableVertexAttribArray") == 1);
    c = NthCall("glDisableVertexAttribArray", 0);
    CHECK(c && c->a == 0);
    CHECK(g_callCount == 1);

    // DrawIndexed mode mapping.
    static const char kIdx[] = "0123456789abcdef";
    ES2IndexBuffer::curCPUBuffer = kIdx;
    ES2VertexBuffer::curCPUBuffer = nullptr;
    std::memset(RQCaps, 0, sizeof(RQCaps));
    const struct {
        int32 mode;
        uint32 gl;
    } kModes[] = {{0, 4}, {1, 5}, {2, 6}, {4, 1}, {5, 3}};
    for (auto m : kModes) {
        ResetPayload();
        ResetGl();
        Put<int32>(0, m.mode);
        Put<int32>(4, 9);
        Put<int64>(8, 2);
        RQ_Command_rqDrawIndexed(g_p);
        CHECK(g_p == g_buf + 0x10);
        CHECK(g_bindTexturesCalls == 1);
        c = NthCall("glDrawElements", 0);
        CHECK(c && c->a == m.gl && c->b == 9 &&
              c->c == 0x1403 && c->ptr == kIdx + 2);
        CHECK(g_callCount == 1);
    }
    // Invalid modes draw nothing but still bind textures.
    for (int32 mode : {6, -1}) {
        ResetPayload();
        ResetGl();
        Put<int32>(0, mode);
        Put<int32>(4, 9);
        Put<int64>(8, 0);
        RQ_Command_rqDrawIndexed(g_p);
        CHECK(g_bindTexturesCalls == 1);
        CHECK(g_callCount == 0);
    }
    // Quads: fan redrawn from indices+count, same pointer.
    ResetPayload();
    ResetGl();
    Put<int32>(0, 3);
    Put<int32>(4, 9);
    Put<int64>(8, 2);
    RQ_Command_rqDrawIndexed(g_p);
    CHECK(CountCalls("glDrawElements") == 3);
    for (int i = 0; i < 3; i++) {
        c = NthCall("glDrawElements", i);
        CHECK(c && c->a == 6 && c->b == 4 &&
              c->ptr == kIdx + 2 + 9);
    }
    ResetPayload();
    ResetGl();
    Put<int32>(0, 3);
    Put<int32>(4, 0);
    Put<int64>(8, 0);
    RQ_Command_rqDrawIndexed(g_p);
    CHECK(g_callCount == 0);

    // TriStrip fixup: caps[13] + both CPU buffers.
    std::memset(ActiveDescBytes(), 0, 0x8C);
    SetAttr(ActiveDescBytes(), 0, true, false, 3, 20, 0, 0);
    SetAttr(ActiveDescBytes(), 2, true, false, 2, 20, 12, 0);
    ES2VertexBuffer::curCPUBuffer = kCpu;
    RQCaps[13] = true;
    ResetPayload();
    ResetGl();
    Put<int32>(0, 1);
    Put<int32>(4, 7);
    Put<int64>(8, 0);
    RQ_Command_rqDrawIndexed(g_p);
    // Disabled attributes 1,3,4,5,6 get pointer+disable.
    CHECK(CountCalls("glVertexAttribPointer") == 5);
    CHECK(CountCalls("glDisableVertexAttribArray") == 5);
    c = NthCall("glVertexAttribPointer", 0);
    CHECK(c && c->a == 1 && c->b == 3 && c->c == 0x1406 &&
          c->d == 20 && c->ptr == kCpu);
    c = NthCall("glDrawElements", 0);
    CHECK(c && c->a == 5 && c->b == 7 && c->ptr == kIdx);
    // Without the cap: plain strip, no fixup.
    RQCaps[13] = false;
    ResetPayload();
    ResetGl();
    Put<int32>(0, 1);
    Put<int32>(4, 7);
    Put<int64>(8, 0);
    RQ_Command_rqDrawIndexed(g_p);
    CHECK(g_callCount == 1);
    ES2VertexBuffer::curCPUBuffer = nullptr;

    // DrawNonIndexed mode mapping + quads + invalid.
    for (auto m : kModes) {
        ResetPayload();
        ResetGl();
        Put<int32>(0, m.mode);
        Put<int32>(4, 3);
        Put<int32>(8, 11);
        RQ_Command_rqDrawNonIndexed(g_p);
        CHECK(g_p == g_buf + 0x0C);
        CHECK(g_bindTexturesCalls == 1);
        c = NthCall("glDrawArrays", 0);
        CHECK(c && c->a == m.gl && c->b == 3 && c->c == 11);
    }
    ResetPayload();
    ResetGl();
    Put<int32>(0, 3);
    Put<int32>(4, 10);
    Put<int32>(8, 9);
    RQ_Command_rqDrawNonIndexed(g_p);
    CHECK(CountCalls("glDrawArrays") == 3);
    for (int i = 0; i < 3; i++) {
        c = NthCall("glDrawArrays", i);
        CHECK(c && c->a == 6 && c->b == (uint32)(10 + i * 4) &&
              c->c == 4);
    }
    ResetPayload();
    ResetGl();
    Put<int32>(0, 3);
    Put<int32>(4, 0);
    Put<int32>(8, 0);
    RQ_Command_rqDrawNonIndexed(g_p);
    CHECK(g_callCount == 0);
    ResetPayload();
    ResetGl();
    Put<int32>(0, 6);
    Put<int32>(4, 0);
    Put<int32>(8, 5);
    RQ_Command_rqDrawNonIndexed(g_p);
    CHECK(g_bindTexturesCalls == 1);
    CHECK(g_callCount == 0);

    if (failures == 0)
        std::printf("test_rq_es2_buffer: all checks passed\n");
    return failures ? 1 : 0;
}
