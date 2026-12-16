// Host tests for the RQES2Texture free functions (reversed,
// not device-verified). Link with RQES2Texture.cpp +
// ES2Texture.cpp + RQTexture.cpp + ES2ResourceContainer.cpp
// + ES2TextureContainer.cpp (the reversed pool/texture TUs
// provide the real vtables, statics and GetResource/Cleanup).
// Reversed externals whose TUs are not linked
// (RenderQueue::Process/Flush, ConvertDXTToRaw*,
// wrapped_glCompressedTexImage2D) are stubbed weak ahead of
// their out-of-line definitions, so the real ones win when
// the full library is linked; unreversed externals (GL,
// IsLowSpecDevice, ATC conversion, OS screen/mutex,
// renderQueue, RQCaps) are stubbed strong with call
// recording. No libc/libm/std::/new/delete or
// vtable/typeinfo stubs.

#undef NDEBUG

#include "../source/game/Renderer/RQES2Texture.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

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
__attribute__((weak)) bool StubProcess(void*)
    asm("_ZN11RenderQueue7ProcessEv");
bool StubProcess(void*) { return true; }
__attribute__((weak)) void StubFlush(void*)
    asm("_ZN11RenderQueue5FlushEv");
void StubFlush(void*) {}
__attribute__((weak)) uint8* StubDXT8888(const void*,
                                         RQTextureFormat, uint32,
                                         uint32)
    asm("_Z19ConvertDXTToRaw8888PKv15RQTextureFormatjj");
uint8* StubDXT8888(const void*, RQTextureFormat, uint32, uint32) {
    return nullptr;
}
__attribute__((weak)) uint8* StubDXT16(const void*,
                                       RQTextureFormat, uint32,
                                       uint32)
    asm("_Z17ConvertDXTToRaw16PKv15RQTextureFormatjj");
uint8* StubDXT16(const void*, RQTextureFormat, uint32, uint32) {
    return nullptr;
}

// ---- call recording ---------------------------------------------
struct Call {
    const char* name;
    int64 a[8];
    float f[4];
    const void* ptr;
};
static std::vector<Call> g_calls;
static void Record(const char* name, int64 a0 = 0, int64 a1 = 0,
                   int64 a2 = 0, int64 a3 = 0, int64 a4 = 0,
                   int64 a5 = 0, int64 a6 = 0, int64 a7 = 0,
                   const void* ptr = nullptr) {
    Call call{};
    call.name = name;
    call.a[0] = a0; call.a[1] = a1; call.a[2] = a2; call.a[3] = a3;
    call.a[4] = a4; call.a[5] = a5; call.a[6] = a6; call.a[7] = a7;
    call.ptr = ptr;
    g_calls.push_back(call);
}
static int Count(const char* name) {
    int n = 0;
    for (const Call& call : g_calls)
        if (std::strcmp(call.name, name) == 0)
            n++;
    return n;
}
static const Call* Nth(const char* name, int index) {
    for (const Call& call : g_calls)
        if (std::strcmp(call.name, name) == 0 && index-- == 0)
            return &call;
    return nullptr;
}

__attribute__((weak)) void StubWrapped(uint32, int32, uint32, int32,
                                       int32, int32, const void*)
    asm("_Z30wrapped_glCompressedTexImage2DjijiiiPKv");
void StubWrapped(uint32 target, int32 level, uint32 internal,
                 int32 width, int32 height, int32 size,
                 const void* data) {
    Record("wrapped", target, level, internal, width, height, size,
           0, 0, data);
}

// ---- strong stubs for unreversed externals ----------------------
bool RQCaps[16];
RenderQueue* renderQueue;

static bool g_lowSpec;
bool StubIsLowSpec() asm("_Z15IsLowSpecDevicev");
bool StubIsLowSpec() { return g_lowSpec; }
static int32 g_screenWidth = 800, g_screenHeight = 600;
int32 StubScreenWidth() asm("_Z17OS_ScreenGetWidthv");
int32 StubScreenWidth() { return g_screenWidth; }
int32 StubScreenHeight() asm("_Z18OS_ScreenGetHeightv");
int32 StubScreenHeight() { return g_screenHeight; }
void StubMutexObtain(void*) asm("_Z14OS_MutexObtainPv");
void StubMutexObtain(void*) {}
void StubMutexRelease(void*) asm("_Z15OS_MutexReleasePv");
void StubMutexRelease(void*) {}

void StubATC1(int32 w, int32 h, void* data)
    asm("_Z18ATCConvertFromDXT1iiPv");
void StubATC1(int32 w, int32 h, void* data) {
    Record("atc1", w, h, 0, 0, 0, 0, 0, 0, data);
}
void* StubATC1A(int32 w, int32 h, void* data)
    asm("_Z19ATCConvertFromDXT1AiiPv");
void* StubATC1A(int32 w, int32 h, void* data) {
    Record("atc1a", w, h, 0, 0, 0, 0, 0, 0, data);
    return std::malloc(64); // handler frees it
}
void StubATC3(int32 w, int32 h, void* data)
    asm("_Z18ATCConvertFromDXT3iiPv");
void StubATC3(int32 w, int32 h, void* data) {
    Record("atc3", w, h, 0, 0, 0, 0, 0, 0, data);
}
void StubATC5(int32 w, int32 h, void* data)
    asm("_Z18ATCConvertFromDXT5iiPv");
void StubATC5(int32 w, int32 h, void* data) {
    Record("atc5", w, h, 0, 0, 0, 0, 0, 0, data);
}

static uint32 g_nextTexture, g_nextRenderbuffer, g_nextFramebuffer;
static int32 g_framebufferBinding;
extern "C" {
void glActiveTexture(uint32 texture) {
    Record("glActiveTexture", texture);
}
void glBindTexture(uint32 target, uint32 texture) {
    Record("glBindTexture", target, texture);
}
void glGenTextures(int32 n, uint32* textures) {
    Record("glGenTextures", n);
    textures[0] = g_nextTexture++;
}
void glDeleteTextures(int32 n, const uint32* textures) {
    Record("glDeleteTextures", n, textures[0]);
}
void glTexParameteri(uint32 target, uint32 pname, int32 param) {
    Record("glTexParameteri", target, pname, param);
}
void glTexParameterf(uint32 target, uint32 pname, float param) {
    Record("glTexParameterf", target, pname);
    g_calls.back().f[0] = param;
}
void glTexImage2D(uint32 target, int32 level, int32 internal,
                  int32 width, int32 height, int32 border,
                  uint32 format, uint32 type, const void* pixels) {
    Record("glTexImage2D", target, level, internal, width, height,
           border, format, type, pixels);
}
void glCompressedTexImage2D(uint32 target, int32 level,
                            uint32 internal, int32 width,
                            int32 height, int32 border,
                            int32 size, const void* data) {
    Record("glCompressedTexImage2D", target, level, internal, width,
           height, border, size, 0, data);
}
void glGetIntegerv(uint32 pname, int32* params) {
    Record("glGetIntegerv", pname);
    *params = g_framebufferBinding;
}
void glGenRenderbuffers(int32 n, uint32* buffers) {
    Record("glGenRenderbuffers", n);
    buffers[0] = g_nextRenderbuffer++;
}
void glBindRenderbuffer(uint32 target, uint32 buffer) {
    Record("glBindRenderbuffer", target, buffer);
}
void glRenderbufferStorage(uint32 target, uint32 internal,
                           int32 width, int32 height) {
    Record("glRenderbufferStorage", target, internal, width,
           height);
}
void glGenFramebuffers(int32 n, uint32* buffers) {
    Record("glGenFramebuffers", n);
    buffers[0] = g_nextFramebuffer++;
}
void glBindFramebuffer(uint32 target, uint32 buffer) {
    Record("glBindFramebuffer", target, buffer);
}
void glFramebufferRenderbuffer(uint32 target, uint32 attachment,
                               uint32 rbTarget, uint32 buffer) {
    Record("glFramebufferRenderbuffer", target, attachment, rbTarget,
           buffer);
}
void glFramebufferTexture2D(uint32 target, uint32 attachment,
                            uint32 texTarget, uint32 texture,
                            int32 level) {
    Record("glFramebufferTexture2D", target, attachment, texTarget,
           texture, level);
}
uint32 glCheckFramebufferStatus(uint32 target) {
    Record("glCheckFramebufferStatus", target);
    return 0x8CD5;
}
void glDeleteFramebuffers(int32 n, const uint32* buffers) {
    Record("glDeleteFramebuffers", n, buffers[0]);
}
void glDeleteRenderbuffers(int32 n, const uint32* buffers) {
    Record("glDeleteRenderbuffers", n, buffers[0]);
}
void glViewport(int32 x, int32 y, int32 width, int32 height) {
    Record("glViewport", x, y, width, height);
}
void glScissor(int32 x, int32 y, int32 width, int32 height) {
    Record("glScissor", x, y, width, height);
}
void glEnable(uint32 cap) { Record("glEnable", cap); }
void glDisable(uint32 cap) { Record("glDisable", cap); }
void glClear(uint32 mask) { Record("glClear", mask); }
void glClearColor(float r, float g, float b, float a) {
    Record("glClearColor");
    g_calls.back().f[0] = r;
    g_calls.back().f[1] = g;
    g_calls.back().f[2] = b;
    g_calls.back().f[3] = a;
}
void glClearDepthf(float depth) {
    Record("glClearDepthf");
    g_calls.back().f[0] = depth;
}
void glClearStencil(int32 stencil) {
    Record("glClearStencil", stencil);
}
} // extern "C"

// ---- helpers ------------------------------------------------------
alignas(16) static char g_buf[512];
static void PutPtr(int off, const void* value) {
    std::memcpy(g_buf + off, &value, sizeof(value));
}
static void PutI32(int off, int32 value) {
    std::memcpy(g_buf + off, &value, 4);
}
static void PutU32(int off, uint32 value) {
    std::memcpy(g_buf + off, &value, 4);
}
static void PutF32(int off, float value) {
    std::memcpy(g_buf + off, &value, 4);
}
static uint32& TexID(ES2Texture* tex) {
    return *reinterpret_cast<uint32*>(reinterpret_cast<char*>(tex) +
                                      0x30);
}

static void Reset() {
    std::memset(RQCaps, 0, sizeof(RQCaps));
    std::memset(g_buf, 0, sizeof(g_buf));
    char* p = g_buf;
    RQ_Command_rqCleanup(p); // empty the pool
    CHECK(p == g_buf);       // quirk: p untouched
    g_lowSpec = false;
    ES2InitTextures();
    g_calls.clear();
    es2texture::curActiveTexture = 255;
    for (uint32& bound : es2texture::boundTextures)
        bound = 0xFFFFFFFFu;
    for (uint32& active : es2texture::activeTextures)
        active = 0;
    ES2RenderTarget::backBuffer = 0xFFFFFFFFu;
    g_framebufferBinding = 42;
    g_screenWidth = 800;
    g_screenHeight = 600;
    g_nextTexture = 1000;
    g_nextRenderbuffer = 2000;
    g_nextFramebuffer = 3000;
}

int main() {
    // formatTable initial values (TERAMATI .data).
    CHECK(formatTable[TF_RGBA_8888].glFormat == 0x1908 &&
          formatTable[TF_RGBA_8888].glType == 0x1401 &&
          !formatTable[TF_RGBA_8888].compressed);
    CHECK(formatTable[TF_DXT1].compressed &&
          formatTable[TF_DXT1].glType == 0x83F0);
    CHECK(formatTable[TF_PVR_4BPP_RGBA].glType == 0x8C02);
    CHECK(formatTable[TF_ETC1].glFormat == 0x1907 &&
          formatTable[TF_ETC1].glType == 0x8D64);

    // ES2InitTextures budget: low spec pools less.
    Reset();
    g_lowSpec = true;
    ES2InitTextures();
    es2TexPool.PutResource(501, 300000); // >= 0x100000/4: deleted
    CHECK(Count("glDeleteTextures") == 1 &&
          Nth("glDeleteTextures", 0)->a[1] == 501);
    g_calls.clear();
    g_lowSpec = false;
    ES2InitTextures();
    es2TexPool.PutResource(502, 300000); // < 0x400000/4: pooled
    CHECK(Count("glDeleteTextures") == 0);
    char* p = g_buf;
    RQ_Command_rqCleanup(p);
    CHECK(p == g_buf && Count("glDeleteTextures") == 1 &&
          Nth("glDeleteTextures", 0)->a[1] == 502);
    g_calls.clear();
    RQ_Command_rqCleanup(p); // empty: no-op
    CHECK(g_calls.empty());

    // ES2BindActiveTextures forwards to the ES2Texture static.
    Reset();
    es2texture::activeTextures[0] = 11;
    es2texture::boundTextures[0] = 0;
    ES2BindActiveTextures();
    CHECK(Count("glActiveTexture") == 1 &&
          Nth("glActiveTexture", 0)->a[0] == 0x84C0);
    CHECK(Count("glBindTexture") == 1 &&
          Nth("glBindTexture", 0)->a[1] == 11);
    g_calls.clear();
    ES2BindActiveTextures(); // already bound
    CHECK(g_calls.empty());

    // rqInitTexture, pool miss: gen + bind unit 5 + defaults.
    Reset();
    RQCaps[7] = true;
    ES2Texture* tex = new ES2Texture(TF_RGBA_8888, 64, 64, false);
    PutPtr(0, tex);
    p = g_buf;
    RQ_Command_rqInitTexture(p);
    CHECK(p == g_buf + 8);
    CHECK(TexID(tex) == 1000);
    CHECK(Count("glGenTextures") == 1);
    CHECK(Nth("glActiveTexture", 0)->a[0] == 0x84C5);
    CHECK(es2texture::curActiveTexture == 5 &&
          es2texture::boundTextures[5] == 1000);
    CHECK(Count("glTexParameteri") == 4);
    CHECK(Nth("glTexParameteri", 0)->a[1] == 0x2801 &&
          Nth("glTexParameteri", 0)->a[2] == 0x2601);
    CHECK(Nth("glTexParameteri", 2)->a[1] == 0x2802 &&
          Nth("glTexParameteri", 2)->a[2] == 0x812F);
    CHECK(Count("glTexParameterf") == 1 &&
          Nth("glTexParameterf", 0)->f[0] == 2.0f);

    // rqInitTexture, pool hit: reuse, no gen.
    es2TexPool.PutResource(777, 64 * 64 * 4);
    ES2Texture* tex2 = new ES2Texture(TF_RGBA_8888, 64, 64, false);
    PutPtr(0, tex2);
    p = g_buf;
    g_calls.clear();
    RQ_Command_rqInitTexture(p);
    CHECK(TexID(tex2) == 777 && Count("glGenTextures") == 0);
    CHECK(Count("glActiveTexture") == 0); // unit 5 already current
    delete tex;
    delete tex2;
    Reset();

    // rqDeleteTexture: null is a no-op; a plain texture is
    // unbound and pooled by its destructor.
    PutPtr(0, nullptr);
    p = g_buf;
    RQ_Command_rqDeleteTexture(p);
    CHECK(p == g_buf + 8 && g_calls.empty());
    ES2Texture* tex3 = new ES2Texture(TF_RGBA_8888, 16, 16, false);
    TexID(tex3) = 55;
    es2texture::curActiveTexture = 5;
    es2texture::boundTextures[5] = 55;
    es2texture::activeTextures[1] = 55;
    PutPtr(0, tex3);
    p = g_buf;
    RQ_Command_rqDeleteTexture(p);
    CHECK(Count("glBindTexture") == 1 &&
          Nth("glBindTexture", 0)->a[1] == 0);
    CHECK(es2texture::boundTextures[5] == 0 &&
          es2texture::activeTextures[1] == 0);
    CHECK(Count("glDeleteTextures") == 0); // pooled, not deleted
    p = g_buf;
    RQ_Command_rqCleanup(p);
    CHECK(Count("glDeleteTextures") == 1 &&
          Nth("glDeleteTextures", 0)->a[1] == 55);

    // MipMode / Aniso / Wrap, including invalid-mode quirks.
    Reset();
    ES2Texture* tex4 = new ES2Texture(TF_RGBA_8888, 64, 64, true);
    TexID(tex4) = 60;
    const int32 kMinFilters[3] = {0x2601, 0x2701, 0x2703};
    for (int32 mode = 0; mode < 3; mode++) {
        PutPtr(0, tex4);
        PutI32(8, mode);
        p = g_buf;
        g_calls.clear();
        RQ_Command_rqTextureMipMode(p);
        CHECK(p == g_buf + 12);
        CHECK(Count("glTexParameteri") == 2 &&
              Nth("glTexParameteri", 0)->a[1] == 0x2801 &&
              Nth("glTexParameteri", 0)->a[2] == kMinFilters[mode] &&
              Nth("glTexParameteri", 1)->a[1] == 0x2800);
    }
    PutPtr(0, tex4);
    PutI32(8, 3);
    p = g_buf;
    g_calls.clear();
    RQ_Command_rqTextureMipMode(p);
    CHECK(Count("glBindTexture") == 1 &&
          Count("glTexParameteri") == 0); // quirk
    for (int32 mode = 0; mode < 2; mode++) {
        PutPtr(0, tex4);
        PutI32(8, mode);
        p = g_buf;
        g_calls.clear();
        RQ_Command_rqTextureAniso(p);
        CHECK(p == g_buf + 12 &&
              Count("glTexParameterf") == 1 &&
              Nth("glTexParameterf", 0)->a[1] == 0x84FE &&
              Nth("glTexParameterf", 0)->f[0] ==
                  (mode ? 4.0f : 2.0f));
    }
    PutPtr(0, tex4);
    PutI32(8, 2);
    p = g_buf;
    g_calls.clear();
    RQ_Command_rqTextureAniso(p);
    CHECK(Count("glBindTexture") == 1 &&
          Count("glTexParameterf") == 0); // quirk
    PutPtr(0, tex4);
    PutI32(8, WM_Repeat);
    PutI32(12, WM_Clamp);
    p = g_buf;
    g_calls.clear();
    RQ_Command_rqTextureWrap(p);
    CHECK(p == g_buf + 16 && Count("glTexParameteri") == 2 &&
          Nth("glTexParameteri", 0)->a[1] == 0x2802 &&
          Nth("glTexParameteri", 0)->a[2] == 0x2901 &&
          Nth("glTexParameteri", 1)->a[1] == 0x2803 &&
          Nth("glTexParameteri", 1)->a[2] == 0x812F);
    PutPtr(0, tex4);
    PutI32(8, 2); // invalid x: skipped, y still applied
    PutI32(12, WM_Repeat);
    p = g_buf;
    g_calls.clear();
    RQ_Command_rqTextureWrap(p);
    CHECK(Count("glTexParameteri") == 1 &&
          Nth("glTexParameteri", 0)->a[1] == 0x2803);
    delete tex4;
    Reset();

    // rqTextureMip uncompressed, inline data.
    ES2Texture* tex5 = new ES2Texture(TF_RGBA_8888, 64, 32, true);
    TexID(tex5) = 70;
    PutPtr(0, tex5);
    PutU32(8, 1);   // mip
    PutU32(12, 13); // size
    PutU32(16, 16); // marker: inline
    p = g_buf;
    RQ_Command_rqTextureMip(p);
    CHECK(p == g_buf + 24 + 16); // align8(13)
    CHECK(Count("glTexImage2D") == 1);
    const Call* image = Nth("glTexImage2D", 0);
    CHECK(image->a[1] == 1 && image->a[2] == 0x1908 &&
          image->a[3] == 32 && image->a[4] == 16 &&
          image->a[6] == 0x1908 && image->a[7] == 0x1401 &&
          image->ptr == g_buf + 24);
    // Pointer form + shift-count mask quirk (mip 33 -> >> 1).
    static char externalData[64];
    PutPtr(0, tex5);
    PutU32(8, 33);
    PutU32(12, 64);
    PutU32(16, 0); // marker: pointer follows
    PutPtr(24, externalData);
    p = g_buf;
    g_calls.clear();
    RQ_Command_rqTextureMip(p);
    CHECK(p == g_buf + 32);
    image = Nth("glTexImage2D", 0);
    CHECK(image->a[1] == 33 && image->a[3] == 32 &&
          image->ptr == externalData);
    delete tex5;

    // rqTextureMip compressed paths.
    struct MipCase {
        RQTextureFormat format;
        bool cap3, cap4;
        const char* atc;
        int64 internal;
        bool wrapped;
        int64 size;
    };
    const MipCase cases[] = {
        {TF_DXT1, true, false, nullptr, 0x83F0, false, 128},
        {TF_DXT1, false, true, "atc1", 0x8C92, false, 128},
        {TF_DXT1A, false, true, "atc1a", 0x8C93, false, 256},
        {TF_DXT3, true, true, "atc3", 0x8C93, false, 128},
        {TF_DXT5, false, false, nullptr, 0x83F3, true, 128},
        {TF_ETC1, false, false, nullptr, 0x8D64, false, 128},
        {TF_PVR_4BPP_RGBA, false, false, nullptr, 0x8C02, false,
         32}, // size recomputed: 4x4 -> clamped 8x8
    };
    for (const MipCase& mipCase : cases) {
        Reset();
        RQCaps[3] = mipCase.cap3;
        RQCaps[4] = mipCase.cap4;
        ES2Texture* tex6 =
            new ES2Texture(mipCase.format, 4, 4, false);
        TexID(tex6) = 80;
        PutPtr(0, tex6);
        PutU32(8, 0);
        PutU32(12, mipCase.format == TF_PVR_4BPP_RGBA ? 999 : 128);
        PutU32(16, 128);
        p = g_buf;
        RQ_Command_rqTextureMip(p);
        // Cursor advances by the payload size field (999 for
        // PVR, even though the upload size is recomputed).
        uint32 payloadSize =
            mipCase.format == TF_PVR_4BPP_RGBA ? 999 : 128;
        CHECK(p == g_buf + 24 + ((payloadSize + 7) & ~7u));
        if (mipCase.atc)
            CHECK(Count(mipCase.atc) == 1);
        const Call* upload =
            Nth(mipCase.wrapped ? "wrapped"
                                : "glCompressedTexImage2D",
                0);
        CHECK(upload != nullptr && upload->a[2] == mipCase.internal);
        int64 uploadedSize =
            mipCase.wrapped ? upload->a[5] : upload->a[6];
        CHECK(uploadedSize == mipCase.size);
        if (mipCase.format == TF_DXT1A)
            CHECK(upload->ptr != g_buf + 24); // fresh ATC buffer
        delete tex6;
    }
    Reset();

    // rqTargetCreate: depth + colour + framebuffer + texture.
    RQCaps[2] = true;
    RQCaps[6] = true;
    ES2RenderTarget* target =
        new ES2RenderTarget(128, 64, TCT_RGBA_8888, TDT_HighAcc);
    PutPtr(0, target);
    p = g_buf;
    RQ_Command_rqTargetCreate(p);
    CHECK(p == g_buf + 8);
    CHECK(ES2RenderTarget::backBuffer == 42); // latched
    CHECK(Count("glGetIntegerv") == 2);
    CHECK(target->depthBuffer == 2000 &&
          target->colorBuffer == 2001 &&
          target->frameBuffer == 3000);
    CHECK(Count("glRenderbufferStorage") == 2 &&
          Nth("glRenderbufferStorage", 0)->a[1] == 0x8E2C &&
          Nth("glRenderbufferStorage", 0)->a[2] == 128 &&
          Nth("glRenderbufferStorage", 1)->a[1] == 0x8058);
    CHECK(Count("glFramebufferRenderbuffer") == 2 &&
          Nth("glFramebufferRenderbuffer", 0)->a[1] == 0x8CE0 &&
          Nth("glFramebufferRenderbuffer", 0)->a[3] == 2001 &&
          Nth("glFramebufferRenderbuffer", 1)->a[1] == 0x8D00 &&
          Nth("glFramebufferRenderbuffer", 1)->a[3] == 2000);
    ES2Texture* targetTex =
        static_cast<ES2Texture*>(target->GetTexture());
    CHECK(TexID(targetTex) == 1000);
    image = Nth("glTexImage2D", 0);
    CHECK(image->a[2] == 0x1908 && image->a[3] == 128 &&
          image->a[4] == 64 && image->ptr == nullptr);
    CHECK(Count("glFramebufferTexture2D") == 1 &&
          Count("glCheckFramebufferStatus") == 1);
    CHECK(Count("glClear") == 1 &&
          Nth("glClear", 0)->a[0] == 0x4000);
    const Call* lastBind =
        Nth("glBindFramebuffer", Count("glBindFramebuffer") - 1);
    CHECK(lastBind->a[1] == 42); // saved binding restored

    // rqTargetSelect + scissor against the current target.
    PutPtr(0, target);
    p = g_buf;
    g_calls.clear();
    RQ_Command_rqTargetSelect(p);
    CHECK(p == g_buf + 8 &&
          Nth("glBindFramebuffer", 0)->a[1] == 3000 &&
          Nth("glViewport", 0)->a[2] == 128 &&
          Nth("glViewport", 0)->a[3] == 64);
    PutI32(0, 1);
    PutI32(4, 2);
    PutI32(8, 10);
    PutI32(12, 20);
    p = g_buf;
    g_calls.clear();
    RQ_Command_rqTargetScissor(p);
    CHECK(p == g_buf + 16 &&
          Nth("glScissor", 0)->a[0] == 1 &&
          Nth("glScissor", 0)->a[1] == 64 - 22 &&
          Nth("glScissor", 0)->a[2] == 10 &&
          Nth("glScissor", 0)->a[3] == 20 &&
          Count("glEnable") == 1);
    PutI32(0, 0);
    PutI32(4, 0);
    PutI32(8, 0);
    PutI32(12, 0);
    p = g_buf;
    g_calls.clear();
    RQ_Command_rqTargetScissor(p);
    CHECK(Count("glDisable") == 1 &&
          Nth("glDisable", 0)->a[0] == 0xC11 &&
          Count("glScissor") == 0);

    // Select nullptr: backBuffer (already latched) + screen.
    PutPtr(0, nullptr);
    p = g_buf;
    g_calls.clear();
    g_framebufferBinding = 7;
    RQ_Command_rqTargetSelect(p);
    CHECK(Nth("glBindFramebuffer", 0)->a[1] == 42 &&
          Count("glGetIntegerv") == 0 &&
          Nth("glViewport", 0)->a[2] == 800 &&
          Nth("glViewport", 0)->a[3] == 600);
    // Scissor now flips against the screen height.
    PutI32(0, 0);
    PutI32(4, 10);
    PutI32(8, 100);
    PutI32(12, 50);
    p = g_buf;
    g_calls.clear();
    RQ_Command_rqTargetScissor(p);
    CHECK(Nth("glScissor", 0)->a[1] == 600 - 60);
    // Select nullptr with backBuffer unlatched: latch again.
    ES2RenderTarget::backBuffer = 0xFFFFFFFFu;
    PutPtr(0, nullptr);
    p = g_buf;
    g_calls.clear();
    RQ_Command_rqTargetSelect(p);
    CHECK(ES2RenderTarget::backBuffer == 7 &&
          Nth("glBindFramebuffer", 0)->a[1] == 7);

    // rqTargetDelete: texture, frame, colour, depth.
    PutPtr(0, target);
    p = g_buf;
    g_calls.clear();
    RQ_Command_rqTargetDelete(p);
    CHECK(p == g_buf + 8);
    CHECK(Count("glDeleteTextures") == 1 &&
          Nth("glDeleteTextures", 0)->a[1] == 1000);
    CHECK(Count("glDeleteFramebuffers") == 1 &&
          Nth("glDeleteFramebuffers", 0)->a[1] == 3000);
    CHECK(Count("glDeleteRenderbuffers") == 2 &&
          Nth("glDeleteRenderbuffers", 0)->a[1] == 2001 &&
          Nth("glDeleteRenderbuffers", 1)->a[1] == 2000);

    // Shared depth + RGB565: no depth gen, shared attached.
    Reset();
    RQCaps[6] = true;
    ES2RenderTarget* shared =
        new ES2RenderTarget(64, 64, TCT_RGBA_8888, TDT_LowAcc);
    shared->depthBuffer = 99;
    ES2RenderTarget* sharedTarget =
        new ES2RenderTarget(32, 32, TCT_RGB_565, shared);
    PutPtr(0, sharedTarget);
    p = g_buf;
    RQ_Command_rqTargetCreate(p);
    CHECK(Count("glGenRenderbuffers") == 1); // colour only
    CHECK(Nth("glRenderbufferStorage", 0)->a[1] == 0x8D62);
    CHECK(Count("glFramebufferRenderbuffer") == 2 &&
          Nth("glFramebufferRenderbuffer", 1)->a[1] == 0x8D00 &&
          Nth("glFramebufferRenderbuffer", 1)->a[3] == 99);
    image = Nth("glTexImage2D", 0);
    CHECK(image->a[2] == 0x1907 && image->a[6] == 0x1907);
    PutPtr(0, sharedTarget);
    p = g_buf;
    RQ_Command_rqTargetDelete(p);
    // shared itself: delete its texture + object directly.
    delete shared->GetTexture();
    delete shared;

    // Invalid depthType: gen+bind, no depth storage, attached.
    Reset();
    ES2RenderTarget* oddTarget =
        new ES2RenderTarget(16, 16, TCT_RGBA_8888, TDT_None);
    *reinterpret_cast<int32*>(reinterpret_cast<char*>(oddTarget) +
                              0x0C) = 3; // depthType
    PutPtr(0, oddTarget);
    p = g_buf;
    RQ_Command_rqTargetCreate(p);
    CHECK(Count("glGenRenderbuffers") == 2);
    CHECK(Count("glRenderbufferStorage") == 1); // colour only
    CHECK(Nth("glRenderbufferStorage", 0)->a[1] == 0x8D62);
    CHECK(Count("glFramebufferRenderbuffer") == 2);
    PutPtr(0, oddTarget);
    p = g_buf;
    RQ_Command_rqTargetDelete(p);
    Reset();

    // rqTargetClear: initial cache (0, -1, -1) suppresses the
    // setters; changes re-issue; NaN always re-issues.
    PutU32(0, 0);
    PutF32(4, 0.0f);
    PutF32(8, 0.0f);
    PutF32(12, 0.0f);
    PutF32(16, 0.0f);
    PutF32(20, -1.0f);
    PutI32(24, -1);
    p = g_buf;
    RQ_Command_rqTargetClear(p);
    CHECK(p == g_buf + 28 && g_calls.size() == 1 &&
          Count("glClear") == 1 &&
          Nth("glClear", 0)->a[0] == 0);
    PutU32(0, 7);
    PutF32(4, 0.1f);
    PutF32(8, 0.2f);
    PutF32(12, 0.3f);
    PutF32(16, 0.4f);
    PutF32(20, 0.5f);
    PutI32(24, 3);
    p = g_buf;
    g_calls.clear();
    RQ_Command_rqTargetClear(p);
    CHECK(Count("glClearColor") == 1 &&
          Nth("glClearColor", 0)->f[1] == 0.2f &&
          Count("glClearDepthf") == 1 &&
          Nth("glClearDepthf", 0)->f[0] == 0.5f &&
          Count("glClearStencil") == 1 &&
          Nth("glClear", 0)->a[0] == 0x4500);
    p = g_buf; // identical: only glClear
    g_calls.clear();
    RQ_Command_rqTargetClear(p);
    CHECK(g_calls.size() == 1 && Count("glClear") == 1);
    PutU32(0, 8); // unknown flag bit: mask 0
    PutF32(20, 0.25f);
    p = g_buf;
    g_calls.clear();
    RQ_Command_rqTargetClear(p);
    CHECK(Count("glClearDepthf") == 1 &&
          Count("glClearColor") == 0 &&
          Nth("glClear", 0)->a[0] == 0);
    PutF32(4, NAN);
    p = g_buf;
    g_calls.clear();
    RQ_Command_rqTargetClear(p);
    CHECK(Count("glClearColor") == 1);
    p = g_buf; // NaN again: still re-issued (quirk)
    g_calls.clear();
    RQ_Command_rqTargetClear(p);
    CHECK(Count("glClearColor") == 1);

    if (failures == 0)
        std::printf("test_rq_es2_texture: all checks passed\n");
    return failures ? 1 : 0;
}
