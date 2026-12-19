// Host tests for RenderQueueFree (reversed, not
// device-verified). Externals reversed in other TUs are
// stubbed weak ahead of their out-of-line definitions;
// unreversed externals and GL imports are stubbed strong.
// No libc/libm/std::/new/delete/vtable/typeinfo stubs
// (rqFree/rqCopy use the real free/memcpy).

#include "../source/game/Renderer/RenderQueueFree.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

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
namespace es2texture {
__attribute__((weak)) uint32 activeTextures[3]
    asm("_ZN10ES2Texture14activeTexturesE");
}

// ---- strong stubs for unreversed externals ----------------------
const void* ES2IndexBuffer::curCPUBuffer;
uint32 ES2IndexBuffer::curCPUSize;
bool RQCaps[16];
int32 NativeFormat;
RQCullMode curMode;
bool cullDisabled;

static int g_setCullCalls;
static int32 g_setCullArg;
void es2SetCull(RQCullMode mode) {
    g_setCullCalls++;
    g_setCullArg = static_cast<int32>(mode);
}

static uint32 g_bindTarget, g_bindBuffer;
static int g_bindCalls;
static uint32 g_frontFace;
static uint32 g_enableCap, g_disableCap;
static int g_enableCalls, g_disableCalls;
static int g_depthMask;
static uint32 g_depthFunc;
static int32 g_read[4];
static uint32 g_readFormat, g_readType;
static void* g_readPixels;
static int32 g_viewport[4];

extern "C" {
void glBindBuffer(uint32 target, uint32 buffer) {
    g_bindCalls++;
    g_bindTarget = target;
    g_bindBuffer = buffer;
}
void glFrontFace(uint32 mode) { g_frontFace = mode; }
void glEnable(uint32 cap) {
    g_enableCalls++;
    g_enableCap = cap;
}
void glDisable(uint32 cap) {
    g_disableCalls++;
    g_disableCap = cap;
}
void glDepthMask(uint8 flag) { g_depthMask = flag; }
void glDepthFunc(uint32 func) { g_depthFunc = func; }
void glReadPixels(int32 x, int32 y, int32 w, int32 h,
                  uint32 format, uint32 type, void* pixels) {
    g_read[0] = x; g_read[1] = y; g_read[2] = w; g_read[3] = h;
    g_readFormat = format;
    g_readType = type;
    g_readPixels = pixels;
}
void glViewport(int32 x, int32 y, int32 w, int32 h) {
    g_viewport[0] = x; g_viewport[1] = y;
    g_viewport[2] = w; g_viewport[3] = h;
}
} // extern "C"

alignas(16) static char g_buf[512];

static void PutI32(int off, int32 v) {
    std::memcpy(g_buf + off, &v, 4);
}
static void PutPtr(int off, const void* v) {
    std::memcpy(g_buf + off, &v, sizeof(v));
}

int main() {
    // dxtSwizzler_GetNativeFormat truth table.
    std::memset(RQCaps, 0, sizeof(RQCaps));
    dxtSwizzler_GetNativeFormat();
    CHECK(NativeFormat == 3); // STF_UNC, orig 0x243B10
    RQCaps[4] = true;
    dxtSwizzler_GetNativeFormat();
    CHECK(NativeFormat == 1);
    RQCaps[3] = true;
    dxtSwizzler_GetNativeFormat();
    CHECK(NativeFormat == 0);
    RQCaps[4] = false;
    dxtSwizzler_GetNativeFormat();
    CHECK(NativeFormat == 0);

    // VertexBufferSelect: non-null binds + clears CPU buf;
    // null binds 0 and leaves curCPUBuffer (quirk).
    alignas(16) static char vbMem[sizeof(ES2VertexBuffer)];
    ES2VertexBuffer* vb =
        reinterpret_cast<ES2VertexBuffer*>(vbMem);
    vb->bufferId = 77;
    ES2VertexBuffer::curCPUBuffer = g_buf;
    PutPtr(0, vb);
    char* p = g_buf;
    RQ_Command_rqVertexBufferSelect(p);
    CHECK(p == g_buf + 8);
    CHECK(g_bindTarget == 0x8892 && g_bindBuffer == 77);
    CHECK(ES2VertexBuffer::curCPUBuffer == nullptr);
    ES2VertexBuffer::curCPUBuffer = g_buf;
    PutPtr(0, nullptr);
    p = g_buf;
    RQ_Command_rqVertexBufferSelect(p);
    CHECK(g_bindBuffer == 0);
    CHECK(ES2VertexBuffer::curCPUBuffer == g_buf);

    // VertexBufferCPU / IndexBufferCPU payload + rounding.
    PutI32(0, 13);
    p = g_buf;
    RQ_Command_rqVertexBufferCPU(p);
    CHECK(ES2VertexBuffer::curCPUBuffer == g_buf + 8);
    CHECK(ES2VertexBuffer::curCPUSize == 13);
    CHECK(p == g_buf + 8 + 16);
    PutI32(0, 16);
    p = g_buf;
    RQ_Command_rqIndexBufferCPU(p);
    CHECK(ES2IndexBuffer::curCPUBuffer == g_buf + 8);
    CHECK(ES2IndexBuffer::curCPUSize == 16);
    CHECK(p == g_buf + 8 + 16);
    PutI32(0, 0);
    p = g_buf;
    RQ_Command_rqIndexBufferCPU(p);
    CHECK(p == g_buf + 8);

    // VertexState no-op skips.
    p = g_buf;
    RQ_Command_rqVertexStateCreate(p);
    CHECK(p == g_buf + 0xA4);
    p = g_buf;
    RQ_Command_rqVertexStateApply(p);
    CHECK(p == g_buf + 8);

    // ReadPixels.
    PutI32(0, 1); PutI32(4, 2); PutI32(8, 30); PutI32(12, 40);
    PutPtr(16, g_buf + 100);
    p = g_buf;
    RQ_Command_rqReadPixels(p);
    CHECK(p == g_buf + 0x18);
    CHECK(g_read[0] == 1 && g_read[1] == 2 &&
          g_read[2] == 30 && g_read[3] == 40);
    CHECK(g_readFormat == 0x1908 && g_readType == 0x1401);
    CHECK(g_readPixels == g_buf + 100);

    // Winding: only 1 is CW (0x900), everything else CCW.
    PutI32(0, 1); p = g_buf;
    RQ_Command_rqSetWindingOrder(p);
    CHECK(p == g_buf + 4 && g_frontFace == 0x900);
    PutI32(0, 0); p = g_buf;
    RQ_Command_rqSetWindingOrder(p);
    CHECK(g_frontFace == 0x901);
    PutI32(0, 7); p = g_buf;
    RQ_Command_rqSetWindingOrder(p);
    CHECK(g_frontFace == 0x901);
    PutI32(0, -1); p = g_buf;
    RQ_Command_rqSetWindingOrder(p);
    CHECK(g_frontFace == 0x901);

    // Enable/disable caps + depth mask.
    g_enableCalls = g_disableCalls = 0;
    PutI32(0, 1); p = g_buf;
    RQ_Command_rqEnableBlend(p);
    CHECK(g_enableCalls == 1 && g_enableCap == 0xBE2);
    PutI32(0, 0); p = g_buf;
    RQ_Command_rqEnableBlend(p);
    CHECK(g_disableCalls == 1 && g_disableCap == 0xBE2);
    PutI32(0, -3); p = g_buf;
    RQ_Command_rqEnableDepthRead(p);
    CHECK(g_enableCap == 0xB71);
    PutI32(0, 0); p = g_buf;
    RQ_Command_rqEnableDepthRead(p);
    CHECK(g_disableCap == 0xB71);
    PutI32(0, 5); p = g_buf;
    RQ_Command_rqEnableDepthWrite(p);
    CHECK(g_depthMask == 1);
    PutI32(0, 0); p = g_buf;
    RQ_Command_rqEnableDepthWrite(p);
    CHECK(g_depthMask == 0);
    PutI32(0, 1); p = g_buf;
    RQ_Command_rqSetZBias(p);
    CHECK(g_enableCap == 0x8037);
    PutI32(0, 0); p = g_buf;
    RQ_Command_rqSetZBias(p);
    CHECK(g_disableCap == 0x8037);

    // DepthFunc mapping + clamp.
    PutI32(0, 0); p = g_buf;
    RQ_Command_rqDepthFunc(p);
    CHECK(g_depthFunc == 0x200);
    PutI32(0, 7); p = g_buf;
    RQ_Command_rqDepthFunc(p);
    CHECK(g_depthFunc == 0x207);
    PutI32(0, 8); p = g_buf;
    RQ_Command_rqDepthFunc(p);
    CHECK(g_depthFunc == 0x207);
    PutI32(0, -1); p = g_buf;
    RQ_Command_rqDepthFunc(p);
    CHECK(g_depthFunc == 0x207);

    // SetCull forwards; DisableCull change-only + reapply.
    g_setCullCalls = 0;
    PutI32(0, 2); p = g_buf;
    RQ_Command_rqSetCull(p);
    CHECK(p == g_buf + 4 && g_setCullCalls == 1 &&
          g_setCullArg == 2);
    cullDisabled = false;
    curMode = static_cast<RQCullMode>(3);
    PutI32(0, 1); p = g_buf;
    RQ_Command_rqDisableCull(p);
    CHECK(cullDisabled && g_setCullCalls == 2 &&
          g_setCullArg == 3);
    PutI32(0, 9); p = g_buf; // still disabled: no change
    RQ_Command_rqDisableCull(p);
    CHECK(g_setCullCalls == 2);
    curMode = static_cast<RQCullMode>(0);
    PutI32(0, 0); p = g_buf; // change, but curMode 0
    RQ_Command_rqDisableCull(p);
    CHECK(!cullDisabled && g_setCullCalls == 2);

    // SelectTexture: texID at +0x30 into activeTextures.
    alignas(16) static char texMem[sizeof(ES2Texture)];
    std::memset(texMem, 0, sizeof(texMem));
    uint32 texId = 4242;
    std::memcpy(texMem + 0x30, &texId, 4);
    es2texture::activeTextures[0] =
        es2texture::activeTextures[1] =
            es2texture::activeTextures[2] = 0;
    PutPtr(0, texMem);
    PutI32(8, 1);
    p = g_buf;
    RQ_Command_rqSelectTexture(p);
    CHECK(p == g_buf + 12);
    CHECK(es2texture::activeTextures[1] == 4242);
    CHECK(es2texture::activeTextures[0] == 0);

    // TargetViewport.
    PutI32(0, 5); PutI32(4, 6); PutI32(8, 70); PutI32(12, 80);
    p = g_buf;
    RQ_Command_rqTargetViewport(p);
    CHECK(p == g_buf + 16);
    CHECK(g_viewport[0] == 5 && g_viewport[1] == 6 &&
          g_viewport[2] == 70 && g_viewport[3] == 80);

    // rqCopy then rqFree (real memcpy/free).
    char dst[8] = {};
    const char src[8] = "abcdefg";
    PutPtr(0, dst);
    PutPtr(8, src);
    PutI32(16, 8);
    p = g_buf;
    RQ_Command_rqCopy(p);
    CHECK(p == g_buf + 20);
    CHECK(std::memcmp(dst, src, 8) == 0);
    void* heap = std::malloc(32);
    CHECK(heap != nullptr);
    PutPtr(0, heap);
    p = g_buf;
    RQ_Command_rqFree(p); // frees heap; no crash = pass
    CHECK(p == g_buf + 8);

    if (failures == 0)
        std::printf("test_render_queue_free: all pass\n");
    return failures ? 1 : 0;
}
