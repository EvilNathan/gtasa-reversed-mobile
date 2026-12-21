#include "RQTexture.h"

#include <cstdlib>
#include <cstring>

// RQTexture, reversed from libGTASA.so arm64 (locked SHA-256
// 12527bfd...). Status: reversed, NOT verified on device.
// Quirks of the original are kept and noted inline.
//
// RenderQueue command opcodes TERAMATI: 19 = create texture,
// 20 = mip mode, 21 = wrap, 23 = aniso, 25 = delete texture.
// Every setter enqueues {opcode, this, args...} through the
// inlined RenderQueue push (same shape as CWidget::SetScissor):
// write at the cursor (+0x420), then under the optional mutex
// (+0x3E9 flag, +0x3F0 mutex) atomically advance the committed
// pointer (+0x418) by the bytes written, Process unless the
// +0x3E8 flag is set, Flush when committed + 0x400 passes the
// end pointer (+0x400). Field names BELUM TERBUKTI.

namespace rqtextureext { // external symbols, original mangled names
extern void* renderQueue asm("renderQueue"); // 0x89A238
extern uint8 RQCaps[] asm("RQCaps");         // 0x896130
void OS_MutexObtain(void* mutex) asm("_Z14OS_MutexObtainPv");
void OS_MutexRelease(void* mutex) asm("_Z15OS_MutexReleasePv");
void RenderQueue_Process(void* queue)
    asm("_ZN11RenderQueue7ProcessEv"); // 0x2677D4
void RenderQueue_Flush(void* queue)
    asm("_ZN11RenderQueue5FlushEv"); // 0x267878
uint8* ConvertDXTToRaw8888(const void* src, RQTextureFormat format,
                           uint32 width, uint32 height)
    asm("_Z19ConvertDXTToRaw8888PKv15RQTextureFormatjj"); // 0x2455E4
uint8* ConvertDXTToRaw16(const void* src, RQTextureFormat format,
                         uint32 width, uint32 height)
    asm("_Z17ConvertDXTToRaw16PKv15RQTextureFormatjj"); // 0x24562C
} // namespace rqtextureext

namespace {
template <typename T> T& Field(void* p, int off) {
    return *reinterpret_cast<T*>(static_cast<char*>(p) + off);
}

// Inlined RenderQueue push shared by Create/Delete/setters.
// The original reloads renderQueue for every field written;
// the observable stream is identical.
void Enqueue(uint32 opcode, RQTexture* tex, const uint32* args,
             uint32 argCount) {
    void* queue = rqtextureext::renderQueue;
    Field<uint32>(queue, 0x428) = opcode;
    char*& cursor = Field<char*>(queue, 0x420);
    *reinterpret_cast<uint32*>(cursor) = opcode;
    cursor += 4;
    *reinterpret_cast<RQTexture**>(cursor) = tex;
    cursor += 8;
    for (uint32 i = 0; i < argCount; i++) {
        *reinterpret_cast<uint32*>(cursor) = args[i];
        cursor += 4;
    }
    if (Field<uint8>(queue, 0x3E9))
        rqtextureext::OS_MutexObtain(Field<void*>(queue, 0x3F0));
    int64 delta = (int64)Field<char*>(queue, 0x420) -
                  (int64)Field<char*>(queue, 0x418);
    __atomic_fetch_add(&Field<int64>(queue, 0x418), delta,
                       __ATOMIC_ACQ_REL);
    if (Field<uint8>(queue, 0x3E9))
        rqtextureext::OS_MutexRelease(Field<void*>(queue, 0x3F0));
    if (!Field<uint8>(queue, 0x3E8))
        rqtextureext::RenderQueue_Process(queue);
    if (Field<char*>(queue, 0x418) + 0x400 >
        Field<char*>(queue, 0x400))
        rqtextureext::RenderQueue_Flush(queue);
}

uint32 MaxU(uint32 a, uint32 b) { return a > b ? a : b; }
// The PVR branches compare signed (cmp/csel gt), so widths
// above INT32_MAX clamp to the minimum (quirk kept).
uint32 MaxS(uint32 a, int32 b) {
    return (int32)a > b ? a : (uint32)b;
}
} // namespace

RQTexture* RQTexture::selected[4];

// 0x26B2C0. Empty. The original deleting destructor (D0,
// 0x26B2C4) is a bare brk #1 trap. Batch5 correction
// (TERAMATI, NDK clang -O2 TU compile): because the class
// is abstract (UploadMip/Select pure), the compiler-
// generated D0 here is likewise a bare brk #1, not an
// operator-delete tail as an earlier comment claimed; the
// trap equivalence is A/B-tested on device
// (test_batch5_renderware.cpp).
RQTexture::~RQTexture() {}

// 0x265438. Allocates an ES2Texture and enqueues command 19;
// the GL texture itself is created by the queue handler
// (INFERENSI from texID starting at 0).
RQTexture* RQTexture::Create(RQTextureFormat format, uint32 width,
                             uint32 height, bool hasMips) {
    RQTexture* tex = new ES2Texture(format, width, height, hasMips);
    Enqueue(19, tex, nullptr, 0);
    return tex;
}

// 0x265564. Clears any selected[] slot pointing at tex, then
// enqueues command 25. No null check and no direct delete:
// the queue handler owns destruction (INFERENSI).
void RQTexture::Delete(RQTexture* tex) {
    for (RQTexture*& slot : selected)
        if (slot == tex)
            slot = nullptr;
    Enqueue(25, tex, nullptr, 0);
}

// 0x268FDC. Member always updates; the command is only
// enqueued when RQCaps[7] is set (aniso support flag,
// INFERENSI name) and the mode actually changed.
void RQTexture::SetAniso(RQAnisoMode mode) {
    if (anisoMode == mode)
        return;
    anisoMode = mode;
    if (!rqtextureext::RQCaps[7])
        return;
    uint32 arg = (uint32)mode;
    Enqueue(23, this, &arg, 1);
}

// 0x2690E4
void RQTexture::SetWrap(RQWrapMode x, RQWrapMode y) {
    if (xWrap == x && yWrap == y)
        return;
    xWrap = x;
    yWrap = y;
    uint32 args[2] = {(uint32)xWrap, (uint32)yWrap};
    Enqueue(21, this, args, 2);
}

// 0x269208. Quirk TERAMATI: with mips the requested mode is
// discarded and MM_LinearLinear is forced; without mips the
// requested mode is used as-is.
void RQTexture::SetMipMode(RQMipMode mode) {
    RQMipMode effective = hasMips ? MM_LinearLinear : mode;
    if (effective == mipMode)
        return;
    mipMode = effective;
    uint32 arg = (uint32)effective;
    Enqueue(20, this, &arg, 1);
}

// 0x269310. Mip dimensions clamped to a format-dependent
// minimum block size (TERAMATI masks): DXT/ATC/ETC1 4x4,
// PVR 2bpp 16x8, PVR 4bpp 8x8, everything else 1x1.
void RQTexture::GetMipDimensions(uint32 mip, int32& outWidth,
                                 int32& outHeight) const {
    // TERAMATI 0x269318: lsr w (shift masked to 5 bits), then
    // cmp #1 / csinc gt = signed clamp max((int32)raw, 1), so
    // a width >= 0x80000000 clamps to 1, not to itself.
    uint32 w = MaxS(width >> (mip & 31), 1);
    uint32 h = MaxS(height >> (mip & 31), 1);
    uint32 minW = 1, minH = 1;
    if ((uint32)format <= TF_ETC1) {
        uint32 bit = 1u << (uint32)format;
        if (bit & 0x43F80u) { // TF_DXT1..TF_ATC_ExplicitAlpha, TF_ETC1
            minW = minH = 4;
        } else if (bit & 0xC000u) { // PVR 2bpp
            minW = 16;
            minH = 8;
        } else if (bit & 0x30000u) { // PVR 4bpp
            minW = minH = 8;
        }
    }
    outWidth = (int32)MaxU(w, minW);
    outHeight = (int32)MaxU(h, minH);
}

// 0x2693CC
uint32 RQTexture::GetTextureSize(uint32 width, uint32 height,
                                 RQTextureFormat format) {
    switch (format) {
    case TF_RGBA_8888:
        return width * height * 4;
    case TF_RGB_888:
        return width * height * 3;
    case TF_RGB_565:
    case TF_RGBA_5551:
    case TF_RGBA_4444:
    case TF_LA_88:
        return width * height * 2;
    case TF_L_8:
        return width * height;
    case TF_DXT1:
    case TF_DXT1A:
    case TF_ATC_NoAlpha:
    case TF_ETC1:
        return MaxU(width, 4) * MaxU(height, 4) / 2;
    case TF_DXT3:
    case TF_DXT5:
    case TF_ATC_InterpAlpha:
    case TF_ATC_ExplicitAlpha:
        return MaxU(width, 4) * MaxU(height, 4);
    case TF_PVR_2BPP_RGB:
    case TF_PVR_2BPP_RGBA:
        return (MaxS(width, 8) * MaxS(height, 8) * 2 + 7) >> 3;
    case TF_PVR_4BPP_RGB:
    case TF_PVR_4BPP_RGBA:
        return (MaxS(width, 8) * MaxS(height, 8) * 4 + 7) >> 3;
    default:
        return 0;
    }
}

// 0x2694A4. Sum of the sizes of mip levels [0, mip), stopping
// after the 1x1 level. Returns 0 for mip == 0 or when the
// signed width*height is below 2 (quirk TERAMATI).
uint32 RQTexture::GetMipOffset(uint32 width, uint32 height,
                               RQTextureFormat format, uint32 mip) {
    if (mip == 0 || (int32)(width * height) < 2)
        return 0;
    uint32 offset = 0;
    for (uint32 level = 0;; level++) {
        uint32 w = MaxU(width >> level, 1);
        uint32 h = MaxU(height >> level, 1);
        offset += GetTextureSize(w, h, format);
        if (level + 1 >= mip || w * h <= 1)
            return offset;
    }
}

// 0x2695D4. Like GetMipDimensions' clamping but the minimum
// tables (0x713420/0x713450) only cover TF_DXT1..TF_PVR_4BPP_RGBA;
// TF_ETC1 relies on GetTextureSize's own 4x4 clamp.
uint32 RQTexture::GetMipSize(uint32 mip) const {
    static const uint8 kMinW[] = {4, 4, 4, 4, 4, 4, 4, 16, 16, 8, 8};
    static const uint8 kMinH[] = {4, 4, 4, 4, 4, 4, 4, 8, 8, 8, 8};
    // Same signed csinc clamp + masked shift as
    // GetMipDimensions (TERAMATI 0x2695DC).
    uint32 w = MaxS(width >> (mip & 31), 1);
    uint32 h = MaxS(height >> (mip & 31), 1);
    if ((uint32)(format - TF_DXT1) <= TF_PVR_4BPP_RGBA - TF_DXT1) {
        w = MaxU(w, kMinW[format - TF_DXT1]);
        h = MaxU(h, kMinH[format - TF_DXT1]);
    }
    return GetTextureSize(w, h, format);
}

// 0x269704. Table at 0x713480 TERAMATI.
uint32 RQTexture::GetNumComponents() const {
    static const uint8 kComponents[] = {4, 3, 3, 4, 4, 1, 2, 3, 4, 4,
                                        4, 3, 4, 4, 3, 4, 3, 4, 3};
    if ((uint32)format > TF_ETC1)
        return 0;
    return kComponents[format];
}

// 0x26996C. dst/src are byte buffers, count = width*height
// (uint32 wrap). Formats above TF_DXT5 and TF_L_8/TF_LA_88 are
// no-ops. Quirks TERAMATI in the scalar and NEON paths alike:
// - TF_RGBA_4444 channels are nibble<<4 with no replication,
//   and alpha comes from the NEXT pixel's low byte (src[2]
//   relative to the pixel), reading one byte past the end on
//   the last pixel.
// - TF_RGBA_5551 alpha likewise comes from the next pixel's
//   low byte bit 0 (0x00/0xFF), not this pixel's alpha bit.
void RQTexture::ConvertToRaw32(uint8* dst, uint8* src, uint32 width,
                               uint32 height, RQTextureFormat format) {
    uint32 count = width * height;
    switch (format) {
    case TF_RGBA_8888:
        std::memcpy(dst, src, count * 4);
        break;
    case TF_RGB_888:
        for (uint32 i = 0; i < count; i++, src += 3, dst += 4) {
            dst[0] = src[0];
            dst[1] = src[1];
            dst[2] = src[2];
            dst[3] = 0xFF;
        }
        break;
    case TF_RGB_565:
        for (uint32 i = 0; i < count; i++, src += 2, dst += 4) {
            uint32 lo = src[0], hi = src[1];
            uint32 r5 = lo >> 3;
            uint32 g6 = ((lo & 7) << 3) | (hi >> 5);
            uint32 b5 = hi & 0x1F;
            dst[0] = (uint8)((r5 << 3) | (r5 >> 2));
            dst[1] = (uint8)((g6 << 2) | (g6 >> 4));
            dst[2] = (uint8)((b5 << 3) | (b5 >> 2));
            dst[3] = 0xFF;
        }
        break;
    case TF_RGBA_5551:
        for (uint32 i = 0; i < count; i++, src += 2, dst += 4) {
            uint32 lo = src[0], hi = src[1];
            uint32 r5 = lo >> 3;
            uint32 g5 = ((lo & 7) << 2) | (hi >> 6);
            uint32 b5 = (hi >> 1) & 0x1F;
            dst[0] = (uint8)((r5 << 3) | (r5 >> 2));
            dst[1] = (uint8)((g5 << 3) | (g5 >> 2));
            dst[2] = (uint8)((b5 << 3) | (b5 >> 2));
            dst[3] = (uint8)(-(int32)(src[2] & 1)); // quirk, see above
        }
        break;
    case TF_RGBA_4444:
        for (uint32 i = 0; i < count; i++, src += 2, dst += 4) {
            dst[0] = src[0] & 0xF0;
            dst[1] = (uint8)(src[0] << 4);
            dst[2] = src[1] & 0xF0;
            dst[3] = (uint8)(src[2] << 4); // quirk, see above
        }
        break;
    case TF_DXT1:
    case TF_DXT1A:
    case TF_DXT3:
    case TF_DXT5: {
        uint8* tmp = rqtextureext::ConvertDXTToRaw8888(src, format,
                                                       width, height);
        std::memcpy(dst, tmp, count * 4);
        std::free(tmp);
        break;
    }
    default:
        break;
    }
}

// 0x26A000. TF_RGB_565/TF_RGBA_5551/TF_RGBA_4444 copy through
// unchanged (count*2 bytes); TF_L_8/TF_LA_88 and formats above
// TF_DXT5 are no-ops.
void RQTexture::ConvertToRaw16(uint8* dst, uint8* src, uint32 width,
                               uint32 height, RQTextureFormat format) {
    uint32 count = width * height;
    switch (format) {
    case TF_RGBA_8888:
        for (uint32 i = 0; i < count; i++, src += 4, dst += 2) {
            uint32 out = ((src[0] & 0xF0) << 8) | ((src[1] & 0xF0) << 4) |
                         (src[2] & 0xF0) | (src[3] >> 4);
            std::memcpy(dst, &out, 2);
        }
        break;
    case TF_RGB_888:
        for (uint32 i = 0; i < count; i++, src += 3, dst += 2) {
            uint32 out = ((src[0] & 0xF8) << 8) | ((src[1] & 0xFC) << 3) |
                         (src[2] >> 3);
            std::memcpy(dst, &out, 2);
        }
        break;
    case TF_RGB_565:
    case TF_RGBA_5551:
    case TF_RGBA_4444:
        std::memcpy(dst, src, count * 2);
        break;
    case TF_DXT1:
    case TF_DXT1A:
    case TF_DXT3:
    case TF_DXT5: {
        uint8* tmp = rqtextureext::ConvertDXTToRaw16(src, format,
                                                     width, height);
        std::memcpy(dst, tmp, count * 2);
        std::free(tmp);
        break;
    }
    default:
        break;
    }
}
