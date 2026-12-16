#include "RQES2Texture.h"

#include <cstdint>
#include <cstdlib>
#include <cstring>

// RQES2Texture free functions, reversed from libGTASA.so
// arm64 (locked SHA-256 12527bfd...). Status: reversed, NOT
// verified on device. Quirks of the original are kept and
// noted inline. GL constants are the immediates in the
// disassembly (TERAMATI); their GL names are the standard
// enum meanings (INFERENSI).
//
// Every texture handler binds its texture on unit 5 first
// (curActiveTexture/boundTextures[5] tracked, TERAMATI);
// that scratch-unit bind is shared below. Payload reads use
// memcpy so the unaligned queue cursor is never dereferenced
// directly; the cursor advances exactly as in the original.

namespace rqes2ext { // external symbols, original mangled names
bool IsLowSpecDevice() asm("_Z15IsLowSpecDevicev"); // 0x285130
int32 OS_ScreenGetWidth() asm("_Z17OS_ScreenGetWidthv");
int32 OS_ScreenGetHeight() asm("_Z18OS_ScreenGetHeightv");
// ATC conversion (RQES2ATCConversion.cpp, unreversed).
// DXT1A returns a fresh buffer; the others convert in place
// and their return value (if any) is ignored (TERAMATI).
void ATCConvertFromDXT1(int32 width, int32 height, void* data)
    asm("_Z18ATCConvertFromDXT1iiPv");
void* ATCConvertFromDXT1A(int32 width, int32 height, void* data)
    asm("_Z19ATCConvertFromDXT1AiiPv");
void ATCConvertFromDXT3(int32 width, int32 height, void* data)
    asm("_Z18ATCConvertFromDXT3iiPv");
void ATCConvertFromDXT5(int32 width, int32 height, void* data)
    asm("_Z18ATCConvertFromDXT5iiPv");
void wrapped_glCompressedTexImage2D(uint32 target, int32 level,
                                    uint32 internalformat,
                                    int32 width, int32 height,
                                    int32 imageSize,
                                    const void* data)
    asm("_Z30wrapped_glCompressedTexImage2DjijiiiPKv");
} // namespace rqes2ext

extern "C" {
void glActiveTexture(uint32 texture);
void glBindTexture(uint32 target, uint32 texture);
void glGenTextures(int32 n, uint32* textures);
void glTexParameteri(uint32 target, uint32 pname, int32 param);
void glTexParameterf(uint32 target, uint32 pname, float param);
void glTexImage2D(uint32 target, int32 level, int32 internalformat,
                  int32 width, int32 height, int32 border,
                  uint32 format, uint32 type, const void* pixels);
void glCompressedTexImage2D(uint32 target, int32 level,
                            uint32 internalformat, int32 width,
                            int32 height, int32 border,
                            int32 imageSize, const void* data);
void glGetIntegerv(uint32 pname, int32* params);
void glGenRenderbuffers(int32 n, uint32* renderbuffers);
void glBindRenderbuffer(uint32 target, uint32 renderbuffer);
void glRenderbufferStorage(uint32 target, uint32 internalformat,
                           int32 width, int32 height);
void glGenFramebuffers(int32 n, uint32* framebuffers);
void glBindFramebuffer(uint32 target, uint32 framebuffer);
void glFramebufferRenderbuffer(uint32 target, uint32 attachment,
                               uint32 renderbuffertarget,
                               uint32 renderbuffer);
void glFramebufferTexture2D(uint32 target, uint32 attachment,
                            uint32 textarget, uint32 texture,
                            int32 level);
uint32 glCheckFramebufferStatus(uint32 target);
void glDeleteFramebuffers(int32 n, const uint32* framebuffers);
void glDeleteRenderbuffers(int32 n, const uint32* renderbuffers);
void glViewport(int32 x, int32 y, int32 width, int32 height);
void glScissor(int32 x, int32 y, int32 width, int32 height);
void glEnable(uint32 cap);
void glDisable(uint32 cap);
void glClear(uint32 mask);
void glClearColor(float red, float green, float blue, float alpha);
void glClearDepthf(float depth);
void glClearStencil(int32 stencil);
} // extern "C"

namespace {
constexpr uint32 kGLTexture2D = 0xDE1;
constexpr uint32 kGLTexture0 = 0x84C0;
constexpr uint32 kScratchUnit = 5; // TERAMATI in every handler
constexpr uint32 kGLMagFilter = 0x2800;
constexpr uint32 kGLMinFilter = 0x2801;
constexpr uint32 kGLWrapS = 0x2802;
constexpr uint32 kGLWrapT = 0x2803;
constexpr uint32 kGLLinear = 0x2601;
constexpr uint32 kGLLinearMipmapNearest = 0x2701;
constexpr uint32 kGLLinearMipmapLinear = 0x2703;
constexpr uint32 kGLRepeat = 0x2901;
constexpr uint32 kGLClampToEdge = 0x812F;
constexpr uint32 kGLAniso = 0x84FE; // GL_TEXTURE_MAX_ANISOTROPY_EXT
constexpr uint32 kGLFramebuffer = 0x8D40;
constexpr uint32 kGLRenderbuffer = 0x8D41;
constexpr uint32 kGLColorAttachment0 = 0x8CE0;
constexpr uint32 kGLDepthAttachment = 0x8D00;
constexpr uint32 kGLFramebufferBinding = 0x8CA6;
constexpr uint32 kGLScissorTest = 0xC11;

// ES2Texture::texID (+0x30) is private in RQTexture.h.
uint32& TexID(ES2Texture* tex) {
    return *reinterpret_cast<uint32*>(reinterpret_cast<char*>(tex) +
                                      0x30);
}

template <typename T> T ReadPayload(const char* p, int off) {
    T value;
    std::memcpy(&value, p + off, sizeof(T));
    return value;
}

// Bind texID on the scratch unit 5, tracking the ES2Texture
// statics exactly as the inlined original does.
void BindScratch(uint32 texID) {
    if (es2texture::curActiveTexture != kScratchUnit) {
        glActiveTexture(kGLTexture0 + kScratchUnit);
        es2texture::curActiveTexture = kScratchUnit;
    }
    glBindTexture(kGLTexture2D, texID);
    es2texture::boundTextures[kScratchUnit] = texID;
}

// LINEAR min/mag + CLAMP wraps, shared by rqInitTexture and
// rqTargetCreate (inlined in both).
void SetDefaultTexParams() {
    glTexParameteri(kGLTexture2D, kGLMinFilter, (int32)kGLLinear);
    glTexParameteri(kGLTexture2D, kGLMagFilter, (int32)kGLLinear);
    glTexParameteri(kGLTexture2D, kGLWrapS, (int32)kGLClampToEdge);
    glTexParameteri(kGLTexture2D, kGLWrapT, (int32)kGLClampToEdge);
}

int32 LatchBackBuffer() {
    int32 back = (int32)ES2RenderTarget::backBuffer;
    if (back == -1) {
        glGetIntegerv(kGLFramebufferBinding, &back);
        ES2RenderTarget::backBuffer = (uint32)back;
    }
    return back;
}
} // namespace

// TU globals (see header). Initial values TERAMATI from
// .data/.bss of the locked build.
ES2TextureContainer es2TexPool; // 0x89A1C0, maxUnusedSize = 0
uint32 ES2RenderTarget::backBuffer = 0xFFFFFFFFu; // 0x85248C, -1

ES2TexFormatInfo formatTable[19] = { // 0x85235C
    {TF_RGBA_8888, false, 0x1908, 0x1401},
    {TF_RGB_888, false, 0x1907, 0x1401},
    {TF_RGB_565, false, 0x1907, 0x8363},
    {TF_RGBA_5551, false, 0x1908, 0x8034},
    {TF_RGBA_4444, false, 0x1908, 0x8033},
    {TF_L_8, false, 0x1909, 0x1401},
    {TF_LA_88, false, 0x190A, 0x1401},
    {TF_DXT1, true, 0x1907, 0x83F0},
    {TF_DXT1A, true, 0x1908, 0x83F1},
    {TF_DXT3, true, 0x1908, 0x83F2},
    {TF_DXT5, true, 0x1908, 0x83F3},
    {TF_ATC_NoAlpha, true, 0x1907, 0x8C92},
    {TF_ATC_InterpAlpha, true, 0x1908, 0x87EE},
    {TF_ATC_ExplicitAlpha, true, 0x1908, 0x8C93},
    {TF_PVR_2BPP_RGB, true, 0x1907, 0x8C01},
    {TF_PVR_2BPP_RGBA, true, 0x1908, 0x8C03},
    {TF_PVR_4BPP_RGB, true, 0x1907, 0x8C00},
    {TF_PVR_4BPP_RGBA, true, 0x1908, 0x8C02},
    {TF_ETC1, true, 0x1907, 0x8D64},
};

// File-local state (DWARF lines 719, 784..786). curClearColor
// is RQVector in DWARF (arr[4], size 0x10); a float[4] has
// the identical layout and avoids the ES2Shader.h conflict.
static ES2RenderTarget* currentTarget asm("_ZL13currentTarget");
static float curClearColor[4] asm("_ZL13curClearColor");
static float curClearDepth asm("_ZL13curClearDepth") = -1.0f;
static int32 curClearStencil asm("_ZL15curClearStencil") = -1;

// 0x265384. maxUnusedSize (+0x18, protected in the canonical
// header) is written by offset.
void ES2InitTextures() {
    int32 maxUnusedSize =
        rqes2ext::IsLowSpecDevice() ? 0x100000 : 0x400000;
    *reinterpret_cast<int32*>(reinterpret_cast<char*>(&es2TexPool) +
                              0x18) = maxUnusedSize;
}

// 0x265434
void ES2BindActiveTextures() {
    es2texture::BindActiveTextures();
}

// 0x2653B4. p is neither read nor advanced (quirk).
void RQ_Command_rqCleanup(char*& p) {
    (void)p;
    es2TexPool.Cleanup(); // inlined in the original
}

// 0x26567C
void RQ_Command_rqInitTexture(char*& p) {
    ES2Texture* tex = ReadPayload<ES2Texture*>(p, 0);
    p += 8;
    uint32 size = RQTexture::GetTextureSize(
        tex->GetWidth(), tex->GetHeight(), tex->GetFormat());
    uint32& texID = TexID(tex);
    texID = es2TexPool.GetResource(size); // inlined in original
    if (texID == 0)
        glGenTextures(1, &texID);
    BindScratch(texID);
    SetDefaultTexParams();
    if (RQCaps[7])
        glTexParameterf(kGLTexture2D, kGLAniso, 2.0f);
}

// 0x26580C
void RQ_Command_rqDeleteTexture(char*& p) {
    RQTexture* tex = ReadPayload<RQTexture*>(p, 0);
    p += 8;
    if (tex != nullptr)
        delete tex; // virtual deleting destructor (slot 1)
}

// 0x265860
void RQ_Command_rqTextureMipMode(char*& p) {
    ES2Texture* tex = ReadPayload<ES2Texture*>(p, 0);
    int32 mode = ReadPayload<int32>(p, 8);
    p += 12;
    BindScratch(TexID(tex));
    int32 minFilter;
    switch (mode) {
    case MM_LinearLinear:
        minFilter = (int32)kGLLinearMipmapLinear;
        break;
    case MM_NearestLinear:
        minFilter = (int32)kGLLinearMipmapNearest;
        break;
    case MM_None:
        minFilter = (int32)kGLLinear;
        break;
    default:
        return; // quirk: bound, but no filter is set
    }
    glTexParameteri(kGLTexture2D, kGLMinFilter, minFilter);
    glTexParameteri(kGLTexture2D, kGLMagFilter, (int32)kGLLinear);
}

// 0x26593C
void RQ_Command_rqTextureAniso(char*& p) {
    ES2Texture* tex = ReadPayload<ES2Texture*>(p, 0);
    int32 mode = ReadPayload<int32>(p, 8);
    p += 12;
    BindScratch(TexID(tex));
    float aniso;
    switch (mode) {
    case AM_High:
        aniso = 4.0f;
        break;
    case AM_Normal:
        aniso = 2.0f;
        break;
    default:
        return; // quirk: bound, but aniso is not set
    }
    glTexParameterf(kGLTexture2D, kGLAniso, aniso);
}

// 0x2659E8
void RQ_Command_rqTextureWrap(char*& p) {
    ES2Texture* tex = ReadPayload<ES2Texture*>(p, 0);
    int32 xWrap = ReadPayload<int32>(p, 8);
    int32 yWrap = ReadPayload<int32>(p, 12);
    p += 16;
    BindScratch(TexID(tex));
    if (xWrap == WM_Repeat || xWrap == WM_Clamp)
        glTexParameteri(kGLTexture2D, kGLWrapS,
                        xWrap == WM_Repeat ? (int32)kGLRepeat
                                           : (int32)kGLClampToEdge);
    if (yWrap == WM_Repeat || yWrap == WM_Clamp)
        glTexParameteri(kGLTexture2D, kGLWrapT,
                        yWrap == WM_Repeat ? (int32)kGLRepeat
                                           : (int32)kGLClampToEdge);
}

// 0x265AD4
void RQ_Command_rqTextureMip(char*& p) {
    char* start = p;
    ES2Texture* tex = ReadPayload<ES2Texture*>(start, 0);
    uint32 mip = ReadPayload<uint32>(start, 8);
    uint32 size = ReadPayload<uint32>(start, 12);
    uint32 marker = ReadPayload<uint32>(start, 16);
    // Data slot at (start + 0x1B) aligned down to 8, exactly
    // as the original computes it (start + 24 when the cursor
    // is 8-aligned).
    char* slot = reinterpret_cast<char*>(
        (reinterpret_cast<std::uintptr_t>(start) + 0x1B) &
        ~std::uintptr_t(7));
    const void* data;
    if (marker != 0) {
        data = slot;
        uint32 advance = (size & 7) ? (size + 7) & ~7u : size;
        p = slot + advance;
    } else {
        data = ReadPayload<const void*>(slot, 0);
        p = slot + 8;
    }
    BindScratch(TexID(tex));
    // The shift count is masked to 5 bits by the hardware
    // lsr; mip >= 32 wraps instead of clamping (quirk).
    uint32 shift = mip & 31;
    uint32 width = tex->GetWidth() >> shift;
    if (width <= 1)
        width = 1;
    uint32 height = tex->GetHeight() >> shift;
    if (height <= 1)
        height = 1;
    RQTextureFormat format = tex->GetFormat();
    const ES2TexFormatInfo& info = formatTable[format]; // unchecked
    if (!info.compressed) {
        glTexImage2D(kGLTexture2D, (int32)mip, (int32)info.glFormat,
                     (int32)width, (int32)height, 0, info.glFormat,
                     info.glType, data);
        return;
    }
    uint32 internalFormat = info.glType;
    const void* uploadData = data;
    bool isDXT = format >= TF_DXT1 && format <= TF_DXT5;
    if (RQCaps[4] && isDXT) {
        // ATC conversion; DXT1/3/5 convert in place (const
        // cast is the original's, TERAMATI), DXT1A allocates.
        void* mutableData = const_cast<void*>(data);
        switch (format) {
        case TF_DXT1:
            rqes2ext::ATCConvertFromDXT1((int32)width,
                                         (int32)height, mutableData);
            internalFormat = 0x8C92;
            break;
        case TF_DXT1A:
            uploadData = rqes2ext::ATCConvertFromDXT1A(
                (int32)width, (int32)height, mutableData);
            size *= 2;
            internalFormat = 0x8C93;
            break;
        case TF_DXT3:
            rqes2ext::ATCConvertFromDXT3((int32)width,
                                         (int32)height, mutableData);
            internalFormat = 0x8C93;
            break;
        case TF_DXT5:
            rqes2ext::ATCConvertFromDXT5((int32)width,
                                         (int32)height, mutableData);
            internalFormat = 0x87EE;
            break;
        default:
            break;
        }
    }
    if (!RQCaps[3] && !RQCaps[4] && isDXT) {
        rqes2ext::wrapped_glCompressedTexImage2D(
            kGLTexture2D, (int32)mip, internalFormat, (int32)width,
            (int32)height, (int32)size, uploadData);
    } else {
        if (internalFormat == 0x8C02) {
            // PVR 4bpp RGBA only: size recomputed from the
            // clamped dimensions, payload size ignored.
            uint32 clampedWidth =
                (int32)width > 8 ? width : 8;
            uint32 clampedHeight =
                (int32)height > 8 ? height : 8;
            size = ((clampedWidth * clampedHeight * 4) + 7) >> 3;
        }
        glCompressedTexImage2D(kGLTexture2D, (int32)mip,
                               internalFormat, (int32)width,
                               (int32)height, 0, (int32)size,
                               uploadData);
    }
    if (uploadData != data)
        std::free(const_cast<void*>(uploadData));
}

// 0x2663F8
void RQ_Command_rqTargetCreate(char*& p) {
    ES2RenderTarget* target = ReadPayload<ES2RenderTarget*>(p, 0);
    p += 8;
    ES2Texture* tex =
        static_cast<ES2Texture*>(target->GetTexture());
    int32 width = (int32)tex->GetWidth();
    int32 height = (int32)tex->GetHeight();
    LatchBackBuffer();
    int32 savedFramebuffer;
    glGetIntegerv(kGLFramebufferBinding, &savedFramebuffer);
    RQRenderTarget* sharedDepth = target->GetSharedDepth();
    if (sharedDepth == nullptr &&
        target->GetDepthType() != TDT_None) {
        glGenRenderbuffers(1, &target->depthBuffer);
        glBindRenderbuffer(kGLRenderbuffer, target->depthBuffer);
        uint32 internalFormat = 0;
        switch (target->GetDepthType()) {
        case TDT_HighAcc:
            internalFormat = RQCaps[2] ? 0x8E2C
                             : RQCaps[0] ? 0x81A6
                                         : 0x81A5;
            break;
        case TDT_LowAcc:
            internalFormat = 0x81A5;
            break;
        default:
            break; // quirk: gen+bind, but no storage
        }
        if (internalFormat != 0)
            glRenderbufferStorage(kGLRenderbuffer, internalFormat,
                                  width, height);
    }
    glGenRenderbuffers(1, &target->colorBuffer);
    glBindRenderbuffer(kGLRenderbuffer, target->colorBuffer);
    uint32 colorFormat =
        (target->GetColorType() != TCT_RGB_565 && RQCaps[6])
            ? 0x8058
            : 0x8D62;
    glRenderbufferStorage(kGLRenderbuffer, colorFormat, width,
                          height);
    glGenFramebuffers(1, &target->frameBuffer);
    glBindFramebuffer(kGLFramebuffer, target->frameBuffer);
    glFramebufferRenderbuffer(kGLFramebuffer, kGLColorAttachment0,
                              kGLRenderbuffer, target->colorBuffer);
    if (sharedDepth != nullptr) {
        glFramebufferRenderbuffer(
            kGLFramebuffer, kGLDepthAttachment, kGLRenderbuffer,
            static_cast<ES2RenderTarget*>(sharedDepth)->depthBuffer);
    } else if (target->GetDepthType() != TDT_None) {
        glFramebufferRenderbuffer(kGLFramebuffer, kGLDepthAttachment,
                                  kGLRenderbuffer,
                                  target->depthBuffer);
    }
    // Unconditional: any previous texID is overwritten (and
    // neither pooled nor deleted, quirk).
    glGenTextures(1, &TexID(tex));
    BindScratch(TexID(tex));
    SetDefaultTexParams();
    uint32 format = target->GetColorType() != TCT_RGB_565 ? 0x1908
                                                          : 0x1907;
    glTexImage2D(kGLTexture2D, 0, (int32)format, width, height, 0,
                 format, 0x1401, nullptr);
    glFramebufferTexture2D(kGLFramebuffer, kGLColorAttachment0,
                           kGLTexture2D, TexID(tex), 0);
    glCheckFramebufferStatus(kGLFramebuffer); // result ignored
    glClear(0x4000);                          // GL_COLOR_BUFFER_BIT
    glBindFramebuffer(kGLFramebuffer, (uint32)savedFramebuffer);
}

// 0x26669C
void RQ_Command_rqTargetSelect(char*& p) {
    ES2RenderTarget* target = ReadPayload<ES2RenderTarget*>(p, 0);
    p += 8;
    currentTarget = target;
    if (target != nullptr) {
        glBindFramebuffer(kGLFramebuffer, target->frameBuffer);
        glViewport(0, 0, (int32)target->GetWidth(),
                   (int32)target->GetHeight());
    } else {
        int32 back = LatchBackBuffer();
        glBindFramebuffer(kGLFramebuffer, (uint32)back);
        int32 width = rqes2ext::OS_ScreenGetWidth();
        int32 height = rqes2ext::OS_ScreenGetHeight();
        glViewport(0, 0, width, height);
    }
}

// 0x266744. target is dereferenced unchecked (quirk).
void RQ_Command_rqTargetDelete(char*& p) {
    ES2RenderTarget* target = ReadPayload<ES2RenderTarget*>(p, 0);
    p += 8;
    RQTexture* tex = target->GetTexture();
    if (tex != nullptr)
        delete tex;
    glDeleteFramebuffers(1, &target->frameBuffer);
    glDeleteRenderbuffers(1, &target->colorBuffer);
    glDeleteRenderbuffers(1, &target->depthBuffer);
    delete target;
}

// 0x2667F0
void RQ_Command_rqTargetScissor(char*& p) {
    int32 x = ReadPayload<int32>(p, 0);
    int32 y = ReadPayload<int32>(p, 4);
    int32 width = ReadPayload<int32>(p, 8);
    int32 height = ReadPayload<int32>(p, 12);
    p += 16;
    // cmn in the original: x + y + width + height == 0
    // (wrapping 32-bit arithmetic).
    uint32 sum = (uint32)x + (uint32)y + (uint32)width +
                 (uint32)height;
    if (sum == 0) {
        glDisable(kGLScissorTest);
        return;
    }
    int32 referenceHeight =
        currentTarget != nullptr
            ? (int32)currentTarget->GetHeight()
            : rqes2ext::OS_ScreenGetHeight();
    int32 flippedY = (int32)((uint32)referenceHeight -
                             ((uint32)height + (uint32)y));
    glScissor(x, flippedY, width, height);
    glEnable(kGLScissorTest);
}

// 0x2668A0
void RQ_Command_rqTargetClear(char*& p) {
    uint32 flags = ReadPayload<uint32>(p, 0);
    float color[4];
    std::memcpy(color, p + 4, sizeof(color));
    float depth = ReadPayload<float>(p, 20);
    int32 stencil = ReadPayload<int32>(p, 24);
    p += 28;
    // Float compares: NaN never equals the cache, so a NaN
    // component re-issues the call every time (quirk).
    if (color[0] != curClearColor[0] ||
        color[1] != curClearColor[1] ||
        color[2] != curClearColor[2] ||
        color[3] != curClearColor[3]) {
        std::memcpy(curClearColor, color, sizeof(color));
        glClearColor(color[0], color[1], color[2], color[3]);
    }
    if (depth != curClearDepth) {
        curClearDepth = depth;
        glClearDepthf(depth);
    }
    if (stencil != curClearStencil) {
        curClearStencil = stencil;
        glClearStencil(stencil);
    }
    uint32 mask = 0;
    if (flags & 1)
        mask |= 0x4000; // GL_COLOR_BUFFER_BIT
    if (flags & 2)
        mask |= 0x100; // GL_DEPTH_BUFFER_BIT
    if (flags & 4)
        mask |= 0x400; // GL_STENCIL_BUFFER_BIT
    glClear(mask);
}
