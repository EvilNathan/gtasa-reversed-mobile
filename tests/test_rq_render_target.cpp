// Host tests for RQRenderTarget (reversed, not
// device-verified). External symbols not yet reversed are
// stubbed weak here, ahead of any out-of-line definition.
// No libc/libm/std::/new/delete stubs; the ES2Texture vtable
// stub follows tests/test_rq_texture.cpp (its key function
// ~ES2Texture is unreversed, Create only stores the address).

#undef NDEBUG
#include "../source/game/Renderer/RQRenderTarget.h"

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

// ---- weak stubs for unreversed externals -------------------------
__attribute__((weak)) RenderQueue* renderQueue;
__attribute__((weak)) alignas(16) char stub_es2_vtable[0x80]
    asm("_ZTV10ES2Texture");

static int g_mutexObtain, g_mutexRelease, g_process, g_flush;
__attribute__((weak)) void StubMutexObtain(void*)
    asm("_Z14OS_MutexObtainPv");
void StubMutexObtain(void*) { g_mutexObtain++; }
__attribute__((weak)) void StubMutexRelease(void*)
    asm("_Z15OS_MutexReleasePv");
void StubMutexRelease(void*) { g_mutexRelease++; }
__attribute__((weak)) bool StubProcess(void*)
    asm("_ZN11RenderQueue7ProcessEv");
bool StubProcess(void*) {
    g_process++;
    return true;
}
__attribute__((weak)) void StubFlush(void*)
    asm("_ZN11RenderQueue5FlushEv");
void StubFlush(void*) { g_flush++; }

// ES2Texture out-of-line members (unreversed): empty stubs via
// asm labels so no ES2Texture vtable is emitted here.
extern "C" __attribute__((weak)) void stub_es2_dtor() {
}
asm(".weak _ZN10ES2TextureD2Ev\n.set _ZN10ES2TextureD2Ev, stub_es2_dtor\n"
    ".weak _ZN10ES2TextureD1Ev\n.set _ZN10ES2TextureD1Ev, stub_es2_dtor\n"
    ".weak _ZN10ES2TextureD0Ev\n.set _ZN10ES2TextureD0Ev, stub_es2_dtor\n"
    ".weak _ZN10ES2Texture9UploadMipEjPKv\n"
    ".set _ZN10ES2Texture9UploadMipEjPKv, stub_es2_dtor\n"
    ".weak _ZN10ES2Texture6SelectEj\n"
    ".set _ZN10ES2Texture6SelectEj, stub_es2_dtor\n");

// ---- fake RenderQueue --------------------------------------------
alignas(16) static char g_queue[0x1000];
alignas(16) static char g_queueData[0x1000];

template <typename T> static T& QField(int off) {
    return *reinterpret_cast<T*>(g_queue + off);
}

static void ResetQueue() {
    std::memset(g_queue, 0, sizeof(g_queue));
    std::memset(g_queueData, 0, sizeof(g_queueData));
    renderQueue = reinterpret_cast<RenderQueue*>(g_queue);
    QField<char*>(0x400) = g_queueData + sizeof(g_queueData);
    QField<char*>(0x418) = g_queueData;
    QField<char*>(0x420) = g_queueData;
    g_mutexObtain = g_mutexRelease = g_process = g_flush = 0;
}

static uint32 QueueU32(int off) {
    uint32 v;
    std::memcpy(&v, g_queueData + off, 4);
    return v;
}
static float QueueF32(int off) {
    float v;
    std::memcpy(&v, g_queueData + off, 4);
    return v;
}
static void* QueuePtr(int off) {
    void* v;
    std::memcpy(&v, g_queueData + off, sizeof(v));
    return v;
}
static int QueueBytes() {
    return (int)(QField<char*>(0x418) - g_queueData);
}
static void FreeTarget(RQRenderTarget* target) {
    // Delete() does not destroy (queue handler owns it); free
    // directly since the ES2Texture dtor is a stub.
    std::free(target->GetTexture());
    std::free(target);
}

int main() {
    // ---- Create (depth type) -------------------------------------
    ResetQueue();
    RQRenderTarget* target = RQRenderTarget::Create(
        64, 32, TCT_RGB_565, TDT_HighAcc);
    CHECK(target != nullptr);
    CHECK(target->GetWidth() == 64 && target->GetHeight() == 32);
    CHECK(target->GetTextureFormat() == TF_RGB_565);
    CHECK(target->GetColorType() == TCT_RGB_565);
    CHECK(target->GetDepthType() == TDT_HighAcc);
    CHECK(target->HasDepth());
    CHECK(target->GetSharedDepth() == nullptr);
    CHECK(target->GetTexture() != nullptr);
    CHECK(!target->GetTexture()->HasMips());
    // Texture back-pointer at +0x28 (TERAMATI offset).
    CHECK(*reinterpret_cast<RQRenderTarget**>(
              reinterpret_cast<char*>(target->GetTexture()) + 0x28) ==
          target);
    ES2RenderTarget* es2 = static_cast<ES2RenderTarget*>(target);
    CHECK(es2->colorBuffer == 0 && es2->depthBuffer == 0 &&
          es2->frameBuffer == 0);
    CHECK(QueueU32(0) == 26 && QueuePtr(4) == target);
    CHECK(QueueBytes() == 12);
    CHECK(QField<uint32>(0x428) == 26);
    CHECK(g_process == 1 && g_flush == 0);
    CHECK(g_mutexObtain == 0 && g_mutexRelease == 0);

    // RGBA + no depth; unknown colorType also maps to RGBA8888
    // (quirk: only TCT_RGB_565 is special).
    ResetQueue();
    RQRenderTarget* square = RQRenderTarget::Create(
        128, 128, TCT_RGBA_8888, TDT_None);
    CHECK(square->GetTextureFormat() == TF_RGBA_8888);
    CHECK(!square->HasDepth());
    RQRenderTarget* odd = RQRenderTarget::Create(
        16, 16, (RQTargetColorType)7, TDT_LowAcc);
    CHECK(odd->GetTextureFormat() == TF_RGBA_8888);
    CHECK(odd->GetColorType() == (RQTargetColorType)7);
    CHECK(odd->HasDepth());

    // ---- Create (shared depth) -----------------------------------
    ResetQueue();
    RQRenderTarget* shared = RQRenderTarget::Create(
        32, 32, TCT_RGBA_8888, target);
    CHECK(shared->GetDepthType() == TDT_HighAcc); // copied
    CHECK(shared->GetSharedDepth() == target);
    CHECK(shared->HasDepth());
    CHECK(QueueU32(0) == 26 && QueuePtr(4) == shared);
    CHECK(QueueBytes() == 12 && g_process == 1);

    // ---- Select ----------------------------------------------------
    ResetQueue();
    RQRenderTarget::Select(square, false); // square: disableCull 1
    CHECK(RQRenderTarget::GetSelectedTarget() == square);
    CHECK(QueueU32(0) == 27 && QueuePtr(4) == square);
    CHECK(QueueU32(12) == 38 && QueueU32(16) == 1);
    CHECK(QueueBytes() == 20 && g_process == 2);
    ResetQueue();
    RQRenderTarget::Select(square, false); // already selected
    CHECK(QueueBytes() == 0 && g_process == 0);
    RQRenderTarget::Select(square, true); // forced re-select
    CHECK(QueueU32(0) == 27 && QueueU32(12) == 38);
    CHECK(QueueBytes() == 20);
    ResetQueue();
    RQRenderTarget::Select(target, false); // 64x32: disableCull 0
    CHECK(RQRenderTarget::GetSelectedTarget() == target);
    CHECK(QueueU32(0) == 27 && QueuePtr(4) == target);
    CHECK(QueueU32(12) == 38 && QueueU32(16) == 0);
    ResetQueue();
    RQRenderTarget::Select(nullptr, false);
    CHECK(RQRenderTarget::GetSelectedTarget() == nullptr);
    CHECK(QueueU32(0) == 27 && QueuePtr(4) == nullptr);
    CHECK(QueueU32(12) == 38 && QueueU32(16) == 0);
    ResetQueue();
    RQRenderTarget::Select(nullptr, false); // already null
    CHECK(QueueBytes() == 0 && g_process == 0);

    // ---- Viewport / Clear ------------------------------------------
    ResetQueue();
    RQRenderTarget::Viewport(-4, 8, 320, 240);
    CHECK(QueueU32(0) == 29);
    CHECK((int32)QueueU32(4) == -4 && (int32)QueueU32(8) == 8);
    CHECK(QueueU32(12) == 320 && QueueU32(16) == 240);
    CHECK(QueueBytes() == 20 && g_process == 1);
    ResetQueue();
    float color[4] = {0.25f, 0.5f, 0.75f, 1.0f};
    RQRenderTarget::Clear(7, color, 0.125f, -3);
    CHECK(QueueU32(0) == 30 && QueueU32(4) == 7);
    CHECK(QueueF32(8) == 0.25f && QueueF32(12) == 0.5f &&
          QueueF32(16) == 0.75f && QueueF32(20) == 1.0f);
    CHECK(QueueF32(24) == 0.125f && (int32)QueueU32(28) == -3);
    CHECK(QueueBytes() == 32 && g_process == 1);

    // ---- mutex / process-skip / flush flags ------------------------
    ResetQueue();
    QField<uint8>(0x3E9) = 1;
    QField<void*>(0x3F0) = (void*)0x1234;
    QField<uint8>(0x3E8) = 1; // skip Process
    QField<char*>(0x400) = g_queueData + 0x100; // committed+0x400 > end
    RQRenderTarget::Viewport(0, 0, 1, 1);
    CHECK(g_mutexObtain == 1 && g_mutexRelease == 1);
    CHECK(g_process == 0 && g_flush == 1);

    // ---- Delete ------------------------------------------------------
    RQRenderTarget::Select(target, false);
    ResetQueue();
    RQRenderTarget::Delete(target); // selected: deselect first
    CHECK(RQRenderTarget::GetSelectedTarget() == nullptr);
    CHECK(QueueU32(0) == 27 && QueuePtr(4) == nullptr);
    CHECK(QueueU32(12) == 28 && QueuePtr(16) == target);
    CHECK(QueueBytes() == 24 && g_process == 2);
    ResetQueue();
    RQRenderTarget::Delete(square); // not selected: delete only
    CHECK(QueueU32(0) == 28 && QueuePtr(4) == square);
    CHECK(QueueBytes() == 12 && g_process == 1);
    ResetQueue();
    RQRenderTarget::Delete(nullptr); // quirk: both commands
    CHECK(QueueU32(0) == 27 && QueuePtr(4) == nullptr);
    CHECK(QueueU32(12) == 28 && QueuePtr(16) == nullptr);
    CHECK(QueueBytes() == 24);

    FreeTarget(target);
    FreeTarget(square);
    FreeTarget(odd);
    FreeTarget(shared);

    if (failures == 0)
        std::printf("test_rq_render_target: all checks passed\n");
    return failures ? 1 : 0;
}
