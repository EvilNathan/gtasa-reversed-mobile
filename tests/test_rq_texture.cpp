// Host tests for RQTexture (reversed, not device-verified).
// External symbols not yet reversed are stubbed weak here,
// ahead of any out-of-line definition. No libc/libm/std::
// new/delete or RQTexture vtable/typeinfo stubs.

#include "../source/game/Renderer/RQTexture.h"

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
__attribute__((weak)) void* renderQueue asm("renderQueue");
__attribute__((weak)) uint8 RQCaps[16] asm("RQCaps");
// ES2Texture vtable (key function ~ES2Texture is unreversed);
// Create only stores its address + 16 into the object.
__attribute__((weak)) alignas(16) char stub_es2_vtable[0x80]
    asm("_ZTV10ES2Texture");

static int g_mutexObtain, g_mutexRelease, g_process, g_flush;
__attribute__((weak)) void StubMutexObtain(void*)
    asm("_Z14OS_MutexObtainPv");
void StubMutexObtain(void*) { g_mutexObtain++; }
__attribute__((weak)) void StubMutexRelease(void*)
    asm("_Z15OS_MutexReleasePv");
void StubMutexRelease(void*) { g_mutexRelease++; }
__attribute__((weak)) void StubProcess(void*)
    asm("_ZN11RenderQueue7ProcessEv");
void StubProcess(void*) { g_process++; }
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

static int g_dxtCalls;
static RQTextureFormat g_dxtFormat;
static uint32 g_dxtW, g_dxtH;
__attribute__((weak)) uint8* StubDXT8888(const void*, RQTextureFormat,
                                         uint32, uint32)
    asm("_Z19ConvertDXTToRaw8888PKv15RQTextureFormatjj");
uint8* StubDXT8888(const void*, RQTextureFormat f, uint32 w, uint32 h) {
    g_dxtCalls++;
    g_dxtFormat = f;
    g_dxtW = w;
    g_dxtH = h;
    uint8* p = (uint8*)std::malloc(w * h * 4);
    std::memset(p, 0x5A, w * h * 4);
    return p;
}
__attribute__((weak)) uint8* StubDXT16(const void*, RQTextureFormat,
                                       uint32, uint32)
    asm("_Z17ConvertDXTToRaw16PKv15RQTextureFormatjj");
uint8* StubDXT16(const void*, RQTextureFormat f, uint32 w, uint32 h) {
    g_dxtCalls++;
    g_dxtFormat = f;
    g_dxtW = w;
    g_dxtH = h;
    uint8* p = (uint8*)std::malloc(w * h * 2);
    std::memset(p, 0xA5, w * h * 2);
    return p;
}

// ---- fake RenderQueue --------------------------------------------
alignas(16) static char g_queue[0x1000];
alignas(16) static char g_queueData[0x1000];

template <typename T> static T& QField(int off) {
    return *reinterpret_cast<T*>(g_queue + off);
}

static void ResetQueue() {
    std::memset(g_queue, 0, sizeof(g_queue));
    std::memset(g_queueData, 0, sizeof(g_queueData));
    renderQueue = g_queue;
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
static void* QueuePtr(int off) {
    void* v;
    std::memcpy(&v, g_queueData + off, sizeof(v));
    return v;
}
static int QueueBytes() {
    return (int)(QField<char*>(0x418) - g_queueData);
}

// Concrete subclass to reach the protected ctor / selected[].
struct TestTexture : RQTexture {
    TestTexture(RQTextureFormat f, uint32 w, uint32 h, bool mips)
        : RQTexture(f, w, h, mips) {}
    void UploadMip(uint32, const void*) override {}
    void Select(uint32) override {}
    static void SetSelected(int i, RQTexture* t) { selected[i] = t; }
};

int main() {
    // ---- Create / Delete / selected ------------------------------
    ResetQueue();
    RQTexture* tex = RQTexture::Create(TF_DXT1, 64, 32, true);
    CHECK(tex != nullptr);
    CHECK(tex->GetWidth() == 64 && tex->GetHeight() == 32);
    CHECK(tex->HasMips() && tex->GetFormat() == TF_DXT1);
    CHECK(tex->GetWrapX() == WM_Clamp && tex->GetWrapY() == WM_Clamp);
    CHECK(tex->GetMipMode() == MM_None);
    CHECK(QueueU32(0) == 19 && QueuePtr(4) == tex);
    CHECK(QueueBytes() == 12);
    CHECK(QField<uint32>(0x428) == 19);
    CHECK(g_process == 1 && g_flush == 0);
    CHECK(g_mutexObtain == 0 && g_mutexRelease == 0);

    TestTexture::SetSelected(0, tex);
    TestTexture::SetSelected(2, tex);
    CHECK(tex->IsSelected());
    CHECK(RQTexture::GetSelected(2) == tex);
    ResetQueue();
    RQTexture::Delete(tex);
    CHECK(RQTexture::GetSelected(0) == nullptr);
    CHECK(RQTexture::GetSelected(2) == nullptr);
    CHECK(!tex->IsSelected());
    CHECK(QueueU32(0) == 25 && QueuePtr(4) == tex);
    CHECK(QueueBytes() == 12 && g_process == 1);
    // Object was not deleted by Delete (queue handler owns it);
    // free it directly since the ES2Texture dtor is a stub.
    std::free(tex);

    // ---- SetWrap ---------------------------------------------------
    TestTexture t(TF_RGBA_8888, 16, 16, false);
    ResetQueue();
    t.SetWrap(WM_Clamp, WM_Clamp); // unchanged: no command
    CHECK(QueueBytes() == 0 && g_process == 0);
    t.SetWrap(WM_Repeat, WM_Clamp);
    CHECK(QueueU32(0) == 21 && QueuePtr(4) == &t);
    CHECK(QueueU32(12) == WM_Repeat && QueueU32(16) == WM_Clamp);
    CHECK(QueueBytes() == 20);

    // ---- SetAniso + RQCaps[7] gate ---------------------------------
    std::memset(RQCaps, 0, sizeof(RQCaps));
    ResetQueue();
    t.SetAniso(AM_High); // member updates, nothing enqueued
    CHECK(QueueBytes() == 0);
    RQCaps[7] = 1;
    t.SetAniso(AM_High); // already High: still nothing
    CHECK(QueueBytes() == 0);
    t.SetAniso(AM_Normal);
    CHECK(QueueU32(0) == 23 && QueueU32(12) == AM_Normal);
    CHECK(QueueBytes() == 16);

    // ---- SetMipMode quirk ------------------------------------------
    TestTexture mipTex(TF_RGBA_8888, 16, 16, true);
    ResetQueue();
    mipTex.SetMipMode(MM_None); // forced LinearLinear with mips
    CHECK(mipTex.GetMipMode() == MM_LinearLinear);
    CHECK(QueueU32(0) == 20 && QueueU32(12) == MM_LinearLinear);
    ResetQueue();
    mipTex.SetMipMode(MM_NearestLinear); // still forced, unchanged
    CHECK(QueueBytes() == 0);
    ResetQueue();
    t.SetMipMode(MM_NearestLinear); // no mips: as requested
    CHECK(t.GetMipMode() == MM_NearestLinear);
    CHECK(QueueU32(0) == 20 && QueueU32(12) == MM_NearestLinear);

    // ---- mutex / process-skip / flush flags ------------------------
    ResetQueue();
    QField<uint8>(0x3E9) = 1;
    QField<void*>(0x3F0) = (void*)0x1234;
    QField<uint8>(0x3E8) = 1; // skip Process
    QField<char*>(0x400) = g_queueData + 0x100; // committed+0x400 > end
    t.SetWrap(WM_Clamp, WM_Repeat);
    CHECK(g_mutexObtain == 1 && g_mutexRelease == 1);
    CHECK(g_process == 0 && g_flush == 1);

    // ---- GetMipDimensions ------------------------------------------
    int32 mw, mh;
    TestTexture dxt(TF_DXT5, 64, 32, true);
    dxt.GetMipDimensions(0, mw, mh);
    CHECK(mw == 64 && mh == 32);
    dxt.GetMipDimensions(4, mw, mh); // 4x2 -> clamped 4x4
    CHECK(mw == 4 && mh == 4);
    dxt.GetMipDimensions(10, mw, mh);
    CHECK(mw == 4 && mh == 4);
    TestTexture pvr2(TF_PVR_2BPP_RGBA, 64, 64, true);
    pvr2.GetMipDimensions(3, mw, mh); // 8x8 -> 16x8
    CHECK(mw == 16 && mh == 8);
    TestTexture pvr4(TF_PVR_4BPP_RGB, 64, 64, true);
    pvr4.GetMipDimensions(4, mw, mh); // 4x4 -> 8x8
    CHECK(mw == 8 && mh == 8);
    TestTexture etc(TF_ETC1, 2, 2, false);
    etc.GetMipDimensions(0, mw, mh);
    CHECK(mw == 4 && mh == 4);
    t.GetMipDimensions(10, mw, mh); // RGBA: 1x1 floor
    CHECK(mw == 1 && mh == 1);

    // ---- GetTextureSize --------------------------------------------
    CHECK(RQTexture::GetTextureSize(4, 4, TF_RGBA_8888) == 64);
    CHECK(RQTexture::GetTextureSize(4, 4, TF_RGB_888) == 48);
    CHECK(RQTexture::GetTextureSize(4, 4, TF_RGB_565) == 32);
    CHECK(RQTexture::GetTextureSize(4, 4, TF_LA_88) == 32);
    CHECK(RQTexture::GetTextureSize(4, 4, TF_L_8) == 16);
    CHECK(RQTexture::GetTextureSize(2, 2, TF_DXT1) == 8);
    CHECK(RQTexture::GetTextureSize(2, 2, TF_DXT5) == 16);
    CHECK(RQTexture::GetTextureSize(8, 8, TF_PVR_2BPP_RGB) == 16);
    CHECK(RQTexture::GetTextureSize(8, 8, TF_PVR_4BPP_RGB) == 32);
    // Signed clamp quirk: huge width reads as negative.
    CHECK(RQTexture::GetTextureSize(0x80000000u, 8, TF_PVR_4BPP_RGB) ==
          32);
    CHECK(RQTexture::GetTextureSize(4, 4, (RQTextureFormat)19) == 0);

    // ---- GetMipOffset ----------------------------------------------
    CHECK(RQTexture::GetMipOffset(64, 64, TF_RGBA_8888, 0) == 0);
    CHECK(RQTexture::GetMipOffset(64, 64, TF_RGBA_8888, 1) == 16384);
    CHECK(RQTexture::GetMipOffset(64, 64, TF_RGBA_8888, 2) ==
          16384 + 4096);
    CHECK(RQTexture::GetMipOffset(1, 1, TF_RGBA_8888, 4) == 0);
    // Stops after the 1x1 level: 16+4+1 pixels * 4.
    CHECK(RQTexture::GetMipOffset(4, 4, TF_RGBA_8888, 99) == 84);
    CHECK(RQTexture::GetMipOffset(4, 4, TF_DXT1, 3) == 24);

    // ---- GetMipSize / GetNumComponents -----------------------------
    CHECK(dxt.GetMipSize(0) == 64 * 32);
    CHECK(pvr2.GetMipSize(3) == 32); // clamped 16x8
    CHECK(etc.GetMipSize(0) == 8);   // ETC1 via GetTextureSize clamp
    static const uint8 kComp[19] = {4, 3, 3, 4, 4, 1, 2, 3, 4, 4,
                                    4, 3, 4, 4, 3, 4, 3, 4, 3};
    for (int f = 0; f < 19; f++) {
        TestTexture ft((RQTextureFormat)f, 4, 4, false);
        CHECK(ft.GetNumComponents() == kComp[f]);
    }
    TestTexture bad((RQTextureFormat)19, 4, 4, false);
    CHECK(bad.GetNumComponents() == 0);

    // ---- ConvertToRaw32 --------------------------------------------
    uint8 dst[64];
    {
        uint8 src[8] = {1, 2, 3, 4, 5, 6, 7, 8};
        RQTexture::ConvertToRaw32(dst, src, 2, 1, TF_RGBA_8888);
        CHECK(std::memcmp(dst, src, 8) == 0);
    }
    {
        uint8 src[6] = {10, 20, 30, 40, 50, 60};
        RQTexture::ConvertToRaw32(dst, src, 2, 1, TF_RGB_888);
        CHECK(dst[0] == 10 && dst[1] == 20 && dst[2] == 30 &&
              dst[3] == 0xFF && dst[4] == 40 && dst[7] == 0xFF);
    }
    {
        uint8 src[4] = {0xF8, 0x00, 0xFF, 0xFF}; // R31, then white
        RQTexture::ConvertToRaw32(dst, src, 2, 1, TF_RGB_565);
        CHECK(dst[0] == 255 && dst[1] == 0 && dst[2] == 0 &&
              dst[3] == 0xFF);
        CHECK(dst[4] == 255 && dst[5] == 255 && dst[6] == 255);
    }
    {
        // Alpha quirk: from the next pixel's low byte bit 0.
        uint8 src[5] = {0xF8, 0x00, 0x01, 0x00, 0x00};
        RQTexture::ConvertToRaw32(dst, src, 2, 1, TF_RGBA_5551);
        CHECK(dst[0] == 255 && dst[3] == 0xFF); // next lo = 0x01
        CHECK(dst[7] == 0x00);                   // trailing byte 0
    }
    {
        uint8 src[5] = {0xAB, 0xCD, 0xE1, 0x00, 0x00};
        RQTexture::ConvertToRaw32(dst, src, 2, 1, TF_RGBA_4444);
        CHECK(dst[0] == 0xA0 && dst[1] == 0xB0 && dst[2] == 0xC0);
        CHECK(dst[3] == 0x10); // (0xE1 << 4) & 0xFF, quirk
    }
    {
        std::memset(dst, 0x77, sizeof(dst));
        uint8 src[4] = {1, 2, 3, 4};
        RQTexture::ConvertToRaw32(dst, src, 2, 2, TF_L_8);
        RQTexture::ConvertToRaw32(dst, src, 2, 2, TF_ATC_NoAlpha);
        CHECK(dst[0] == 0x77 && dst[15] == 0x77);
    }
    {
        g_dxtCalls = 0;
        uint8 src[8] = {};
        RQTexture::ConvertToRaw32(dst, src, 4, 2, TF_DXT3);
        CHECK(g_dxtCalls == 1 && g_dxtFormat == TF_DXT3 &&
              g_dxtW == 4 && g_dxtH == 2);
        CHECK(dst[0] == 0x5A && dst[31] == 0x5A);
    }

    // ---- ConvertToRaw16 --------------------------------------------
    {
        uint8 src[4] = {0xAB, 0xCD, 0xEF, 0x12};
        RQTexture::ConvertToRaw16(dst, src, 1, 1, TF_RGBA_8888);
        uint16 out;
        std::memcpy(&out, dst, 2);
        CHECK(out == 0xACE1);
    }
    {
        uint8 src[3] = {0xFF, 0xFF, 0xFF};
        RQTexture::ConvertToRaw16(dst, src, 1, 1, TF_RGB_888);
        uint16 out;
        std::memcpy(&out, dst, 2);
        CHECK(out == 0xFFFF);
        uint8 src2[3] = {0xF8, 0x00, 0x00};
        RQTexture::ConvertToRaw16(dst, src2, 1, 1, TF_RGB_888);
        std::memcpy(&out, dst, 2);
        CHECK(out == 0xF800);
    }
    {
        uint8 src[4] = {1, 2, 3, 4};
        RQTexture::ConvertToRaw16(dst, src, 2, 1, TF_RGB_565);
        CHECK(std::memcmp(dst, src, 4) == 0);
        std::memset(dst, 0x77, sizeof(dst));
        RQTexture::ConvertToRaw16(dst, src, 2, 2, TF_LA_88);
        CHECK(dst[0] == 0x77);
    }
    {
        g_dxtCalls = 0;
        uint8 src[8] = {};
        RQTexture::ConvertToRaw16(dst, src, 4, 2, TF_DXT1);
        CHECK(g_dxtCalls == 1 && g_dxtFormat == TF_DXT1);
        CHECK(dst[0] == 0xA5 && dst[15] == 0xA5);
    }

    if (failures == 0)
        std::printf("test_rq_texture: all checks passed\n");
    return failures ? 1 : 0;
}
