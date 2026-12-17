// RwImage resampling — RWMBR/SDK/src/baresamp.cpp, 3 functions.
// Reversed from the arm64 disassembly of the locked target;
// status reversed, NOT verified on device. See RwResample.h.
#include "RwResample.h"

#include <cmath>

namespace {

// TERAMATI constants: 0x71354C = 2^-16, 0x70BD90 = 1/255,
// 0x70BE58 = 255.
constexpr float kFixedScale = 1.52587890625e-05f; // 2^-16
constexpr float kInv255 = 1.0f / 255.0f;

RwRGBAReal PixelReal(const uint8* pixel) {
    return {pixel[0] * kInv255, pixel[1] * kInv255,
            pixel[2] * kInv255, pixel[3] * kInv255};
}

RwRGBAReal Scale(const RwRGBAReal& c, float s) {
    return {c.red * s, c.green * s, c.blue * s, c.alpha * s};
}

} // namespace

// 0x273528 ImageResampleGetSpan — area-average of one source row
// over the fixed-point span [xStart, xEnd] on row y>>16. Edge
// pixels are weighted by their covered fraction, whole pixels in
// between count fully, and the sum is divided by the span width
// (xEnd-xStart)*2^-16. Quirks preserved (TERAMATI): the pixel at
// xEnd>>16 is always read even when its weight is 0, and a zero
// span yields 0 * inf = NaN channels.
static __attribute__((used, noinline)) void
ImageResampleGetSpan(const RwImage* image, long xStart,
                                 long xEnd, long y,
                                 RwRGBAReal* colour) {
    const uint8* row = image->cpPixels + (y >> 16) * image->stride;
    const float span = static_cast<float>(xEnd - xStart) * kFixedScale;
    const long xFirst = xStart >> 16;
    const long xLast = xEnd >> 16;

    RwRGBAReal acc;
    if (xFirst == xLast) {
        acc = Scale(PixelReal(row + xFirst * 4), span);
    } else {
        const float wFirst =
            static_cast<float>(((xFirst + 1) << 16) - xStart) *
            kFixedScale;
        acc = Scale(PixelReal(row + xFirst * 4), wFirst);
        for (long x = xFirst + 1; x < xLast; ++x) {
            const RwRGBAReal p = PixelReal(row + x * 4);
            acc.red += p.red;
            acc.green += p.green;
            acc.blue += p.blue;
            acc.alpha += p.alpha;
        }
        const float wLast =
            static_cast<float>(xEnd - (xLast << 16)) * kFixedScale;
        const RwRGBAReal p = PixelReal(row + xLast * 4);
        acc.red = std::fmaf(wLast, p.red, acc.red);
        acc.green = std::fmaf(wLast, p.green, acc.green);
        acc.blue = std::fmaf(wLast, p.blue, acc.blue);
        acc.alpha = std::fmaf(wLast, p.alpha, acc.alpha);
    }
    *colour = Scale(acc, 1.0f / span);
}

// 0x273110 RwImageResample
RwImage* RwImageResample(RwImage* dst, const RwImage* src) {
    dst->flags |= src->flags & 2;
    if (dst->height < 1)
        return dst;

    // Fixed-point steps: trunc(ratio * 65536) (fcvtzs #16).
    const long xStep = static_cast<int32>(
        static_cast<float>(src->width) /
        static_cast<float>(dst->width) * 65536.0f);
    const long yStep = static_cast<int32>(
        static_cast<float>(src->height) /
        static_cast<float>(dst->height) * 65536.0f);
    const float ySpan =
        static_cast<float>(yStep - 1) * kFixedScale;
    const float invYSpan = 1.0f / ySpan;

    long yFixed = 0;
    for (int32 y = 0; y < dst->height; ++y, yFixed += yStep) {
        if (dst->width < 1)
            continue;
        uint8* dstRow = dst->cpPixels + dst->stride * y;
        const long yEndFixed = yFixed + (yStep - 1);
        const long yFirst = yFixed >> 16;
        const long yLast = yEndFixed >> 16;
        const long nextRowFixed = (yFixed & ~0xFFFFL) + 0x10000;
        const float wFirstRow =
            static_cast<float>(nextRowFixed - yFixed) * kFixedScale;

        long xFixed = 0;
        for (int32 x = 0; x < dst->width; ++x, xFixed += xStep) {
            const long xEndFixed = xFixed + xStep - 1;
            RwRGBAReal colour;
            if (yFirst == yLast) {
                ImageResampleGetSpan(src, xFixed, xEndFixed, yFixed,
                                     &colour);
                colour = Scale(colour, ySpan);
            } else {
                ImageResampleGetSpan(src, xFixed, xEndFixed, yFixed,
                                     &colour);
                colour = Scale(colour, wFirstRow);
                long rowFixed = nextRowFixed;
                RwRGBAReal span;
                ImageResampleGetSpan(src, xFixed, xEndFixed,
                                     rowFixed, &span);
                while ((rowFixed >> 16) != yLast) {
                    colour.red += span.red;
                    colour.green += span.green;
                    colour.blue += span.blue;
                    colour.alpha += span.alpha;
                    rowFixed += 0x10000;
                    ImageResampleGetSpan(src, xFixed, xEndFixed,
                                         rowFixed, &span);
                }
                // Last row always sampled, even at weight 0.
                const float wLastRow =
                    static_cast<float>(yEndFixed - rowFixed) *
                    kFixedScale;
                colour.red = std::fmaf(wLastRow, span.red, colour.red);
                colour.green =
                    std::fmaf(wLastRow, span.green, colour.green);
                colour.blue =
                    std::fmaf(wLastRow, span.blue, colour.blue);
                colour.alpha =
                    std::fmaf(wLastRow, span.alpha, colour.alpha);
            }
            // trunc(colour * invYSpan * 255 + 0.5), stored as a
            // byte with no clamping (TERAMATI).
            const float ch[4] = {colour.red, colour.green, colour.blue,
                                 colour.alpha};
            for (int c = 0; c < 4; ++c)
                dstRow[x * 4 + c] = static_cast<uint8>(
                    static_cast<int32>(std::fmaf(ch[c] * invYSpan,
                                                 255.0f, 0.5f)));
        }
    }
    return dst;
}

// 0x27343C RwImageCreateResample
RwImage* RwImageCreateResample(const RwImage* image, int32 width,
                               int32 height) {
    RwImage* dst = RwImageCreate(width, height, 32);
    if (!dst)
        return nullptr;
    if (!RwImageAllocatePixels(dst)) {
        RwImageDestroy(dst);
        return nullptr;
    }
    if (image->depth == 32) {
        RwImageResample(dst, image);
        return dst;
    }
    RwImage* tmp = RwImageCreate(image->width, image->height, 32);
    if (!tmp) {
        RwImageFreePixels(dst);
        RwImageDestroy(dst);
        return nullptr;
    }
    if (!RwImageAllocatePixels(tmp)) {
        RwImageDestroy(tmp);
        RwImageFreePixels(dst);
        RwImageDestroy(dst);
        return nullptr;
    }
    RwImageCopy(tmp, image);
    RwImageResample(dst, tmp);
    RwImageFreePixels(tmp);
    RwImageDestroy(tmp);
    return dst;
}
