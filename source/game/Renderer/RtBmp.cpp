#include "RtBmp.h"

#include <cstring>
#include <vector>

// rtbmp.cpp reimplementation; see RtBmp.h for status/labels.

// ---- externals (other TUs, mangling TERAMATI) --------------------
// bastream.cpp (signatures from RwStreamFree.h).
RwStream* RwStreamOpen(RwStreamType type,
                       RwStreamAccessType accessType,
                       const void* pData); // 0x280E44
RwBool RwStreamClose(RwStream* stream, void* pData); // 0x280D24
uint32 RwStreamRead(RwStream* stream, void* buffer,
                    uint32 length); // 0x28091C
RwStream* RwStreamWrite(RwStream* stream, const void* buffer,
                        uint32 length); // 0x280A84
RwStream* RwStreamSkip(RwStream* stream, uint32 offset); // 0x280C40
// babinary.cpp (signatures from RwBinary.h).
void* RwMemNative32(void* mem, uint32 size); // 0x27C9A8
RwStream* RwStreamWriteInt32(RwStream* stream, const int32* ints,
                             uint32 length); // 0x27CBE4
// baerr.cpp.
int32 _rwerror(int32 code, ...); // 0x27D308
void RwErrorSet(RwError* error); // 0x27D274
// RwImageCreate/RwImageDestroy/RwImageAllocatePixels are
// declared in RwImage.h. memset/memcpy are libc PLT calls.

// Engine memoryFuncs slots (TERAMATI offsets, same pattern as
// RwImage.cpp / RtPng.cpp).
template <typename Fn>
static Fn EngineFn(int32 offset) {
    return *reinterpret_cast<Fn*>(
        static_cast<char*>(RwEngineInstance) + offset);
}
using MallocFn = void* (*)(uint64 size);
using FreeFn = void (*)(void* ptr);
static void* EngineMalloc(uint64 size) {
    return EngineFn<MallocFn>(0x248)(size);
}
static void EngineFree(void* ptr) {
    EngineFn<FreeFn>(0x250)(ptr);
}

// RWERROR macro shape (TERAMATI): RwError{0, _rwerror(code)}.
static void SetError(int32 code) {
    RwError error{0, _rwerror(code)};
    RwErrorSet(&error);
}

// ---- BMPImageSetSpan (0x289664, rtbmp.cpp:626) -------------------
// Converts one source row (cpSpan, `depth` bpp) into image row
// y. switchKey = image->depth | (depth << 8) (TERAMATI); the
// supported pairs are 1/4/8 -> 4/8 (unpacked indices),
// 1/4/8 -> 32 (through the palette), 15/16/24/32 -> 32.
// bRGB only matters at 24bpp: set means the source bytes are
// already R,G,B (RLE path), clear means B,G,R (file rows).
// Anything else reports RwError{0, _rwerror(0x80000008)}.
static RwBool BMPImageSetSpan(RwImage* image, int32 y,
                              uint8* cpSpan, int32 depth,
                              RwBool bRGB) {
    const int32 width = image->width;
    RwRGBA* rpPal = image->palette;
    uint8* cpDestin =
        image->cpPixels + static_cast<int64>(image->stride) * y;
    RwRGBA* rpDestin = reinterpret_cast<RwRGBA*>(cpDestin);
    const uint32 switchKey = static_cast<uint32>(image->depth) |
                             (static_cast<uint32>(depth) << 8);
    switch (switchKey) {
    case 0x104: // 1 -> 4
    case 0x108: // 1 -> 8
        for (int32 i = 0; i < width; ++i)
            cpDestin[i] = (cpSpan[i >> 3] >> (7 - (i & 7))) & 1;
        break;
    case 0x120: // 1 -> 32
        for (int32 i = 0; i < width; ++i)
            rpDestin[i] =
                rpPal[(cpSpan[i >> 3] >> (7 - (i & 7))) & 1];
        break;
    case 0x404: // 4 -> 4
    case 0x408: // 4 -> 8
        for (int32 i = 0; i < width; ++i)
            cpDestin[i] = (i & 1) ? (cpSpan[i >> 1] & 0xF)
                                  : (cpSpan[i >> 1] >> 4);
        break;
    case 0x420: // 4 -> 32
        for (int32 i = 0; i < width; ++i)
            rpDestin[i] = rpPal[(i & 1) ? (cpSpan[i >> 1] & 0xF)
                                        : (cpSpan[i >> 1] >> 4)];
        break;
    case 0x808: // 8 -> 8 (memcpy tail call in the original)
        std::memcpy(cpDestin, cpSpan,
                    static_cast<uint32>(width));
        break;
    case 0x820: // 8 -> 32
        for (int32 i = 0; i < width; ++i)
            rpDestin[i] = rpPal[cpSpan[i]];
        break;
    case 0xF20: // 15 -> 32 (555)
        for (int32 i = 0; i < width; ++i) {
            uint16 v;
            std::memcpy(&v, cpSpan + 2 * i, 2);
            rpDestin[i].r = static_cast<uint8>((v >> 7) & 0xF8);
            rpDestin[i].g = static_cast<uint8>((v >> 2) & 0xF8);
            rpDestin[i].b = static_cast<uint8>(v << 3);
            rpDestin[i].a = 0xFF;
        }
        break;
    case 0x1020: // 16 -> 32 (565)
        for (int32 i = 0; i < width; ++i) {
            uint16 v;
            std::memcpy(&v, cpSpan + 2 * i, 2);
            rpDestin[i].r = static_cast<uint8>((v >> 8) & 0xF8);
            rpDestin[i].g = static_cast<uint8>((v >> 3) & 0xFC);
            rpDestin[i].b = static_cast<uint8>(v << 3);
            rpDestin[i].a = 0xFF;
        }
        break;
    case 0x1820: // 24 -> 32
        for (int32 i = 0; i < width; ++i) {
            const uint8* src = cpSpan + 3 * i;
            rpDestin[i].r = bRGB ? src[0] : src[2];
            rpDestin[i].g = src[1];
            rpDestin[i].b = bRGB ? src[2] : src[0];
            rpDestin[i].a = 0xFF;
        }
        break;
    case 0x2020: // 32 -> 32 (source alpha ignored)
        for (int32 i = 0; i < width; ++i) {
            const uint8* src = cpSpan + 4 * i;
            rpDestin[i].r = src[0];
            rpDestin[i].g = src[1];
            rpDestin[i].b = src[2];
            rpDestin[i].a = 0xFF;
        }
        break;
    default:
        SetError(static_cast<int32>(0x80000008u));
        return 0;
    }
    // The original materialises no return value (see RtBmp.h).
    return 1;
}

// ---- RtBMPImageRead (0x289034, rtbmp.cpp:857) --------------------
RwImage* RtBMPImageRead(const char* imageName) {
    RwStream* stream = RwStreamOpen(rwSTREAMFILENAME,
                                    rwSTREAMREAD, imageName);
    if (!stream)
        return nullptr;
    // Failure exits, matching the original's three shapes:
    // close-only (image leaks if it exists yet), destroy+close,
    // and free-scanline+destroy+close. TERAMATI.
    RwImage* image = nullptr;
    uint8* scanLineBuf = nullptr;
    auto failCloseOnly = [&]() -> RwImage* {
        RwStreamClose(stream, nullptr);
        return nullptr;
    };
    auto failDestroy = [&]() -> RwImage* {
        RwImageDestroy(image);
        RwStreamClose(stream, nullptr);
        return nullptr;
    };
    auto failFreeDestroy = [&]() -> RwImage* {
        EngineFree(scanLineBuf);
        return failDestroy();
    };

    uint32 marker = 0;
    if (RwStreamRead(stream, &marker, 4) != 4)
        return failCloseOnly();
    RwMemNative32(&marker, 4);
    if ((marker & 0xFFFF) != 0x4D42) // 'BM'
        return failCloseOnly();
    // Rest of the file header + nHeadSize: fileSize high half,
    // nResv1, nResv2, nOffset, nHeadSize (14 bytes).
    uint8 fileHeader[14] = {};
    if (RwStreamRead(stream, fileHeader, 14) != 14)
        return failCloseOnly();
    RwBmpHeader bhHeader{};
    std::memcpy(&bhHeader.nOffset, fileHeader + 6, 4);
    std::memcpy(&bhHeader.nHeadSize, fileHeader + 10, 4);
    const int32 headSize = bhHeader.nHeadSize;
    // Info header body. The original reads it over the stack
    // header/clut area (fields past a short body are stack
    // garbage there, BELUM TERBUKTI); zero-fill here instead.
    const uint32 bodyLength = static_cast<uint32>(headSize - 4);
    std::vector<uint8> body(
        bodyLength <= 0x1000000 ? (bodyLength > 36 ? bodyLength : 36)
                                : 36,
        0);
    if (RwStreamRead(stream, body.data(), bodyLength) != bodyLength)
        return failCloseOnly();

    int32 width, height, depth, compress;
    uint32 size; // palette entry count
    if (headSize == 12) { // OS/2: int16 fields, no compression
        int16 w, h;
        uint16 bits;
        std::memcpy(&w, body.data(), 2);
        std::memcpy(&h, body.data() + 2, 2);
        std::memcpy(&bits, body.data() + 6, 2);
        width = w;
        height = h;
        depth = static_cast<int16>(bits);
        compress = 0;
        size = 1u << (depth & 31);
    } else {
        std::memcpy(&width, body.data(), 4);
        std::memcpy(&height, body.data() + 4, 4);
        int16 bits;
        std::memcpy(&bits, body.data() + 10, 2);
        depth = bits;
        std::memcpy(&compress, body.data() + 12, 4);
        if (compress == 2) { // BI_RLE4 unsupported
            SetError(static_cast<int32>(0x80000009u));
            return failCloseOnly();
        }
        int32 colsUsed;
        std::memcpy(&colsUsed, body.data() + 28, 4);
        size = static_cast<uint32>(colsUsed);
        if (colsUsed < 1 || size > (1u << (depth & 31)))
            size = 1u << (depth & 31);
    }
    const int32 targetDepth =
        (depth == 1 || depth == 4) ? 4 : depth == 8 ? 8 : 32;

    image = RwImageCreate(width, height, targetDepth);
    if (!image)
        return failCloseOnly();
    if (!RwImageAllocatePixels(image))
        return failDestroy();

    int32 position = headSize + 14;
    if (depth <= 8) {
        RwRGBA* rpPal = image->palette;
        uint8 caClutBuffer[1024];
        uint32 paletteBytes;
        if (headSize == 12) {
            paletteBytes = size * 3;
            if (RwStreamRead(stream, caClutBuffer, paletteBytes) !=
                paletteBytes)
                return failCloseOnly(); // image leaks (quirk)
            for (uint32 i = 0; i < size; ++i) {
                rpPal[i].r = caClutBuffer[3 * i + 2];
                rpPal[i].g = caClutBuffer[3 * i + 1];
                rpPal[i].b = caClutBuffer[3 * i];
                rpPal[i].a = 0xFF;
            }
        } else if (headSize == 40) {
            paletteBytes = size * 4;
            if (RwStreamRead(stream, caClutBuffer, paletteBytes) !=
                paletteBytes)
                return failCloseOnly(); // image leaks (quirk)
            for (uint32 i = 0; i < size; ++i) {
                rpPal[i].r = caClutBuffer[4 * i + 2];
                rpPal[i].g = caClutBuffer[4 * i + 1];
                rpPal[i].b = caClutBuffer[4 * i];
                rpPal[i].a = 0xFF;
            }
        } else {
            SetError(static_cast<int32>(0x80000009u));
            return failCloseOnly(); // image leaks (quirk)
        }
        position += static_cast<int32>(paletteBytes);
    }
    if (!RwStreamSkip(stream,
                      static_cast<uint32>(bhHeader.nOffset - position)))
        return failDestroy();

    // Scanline buffer: ((width + 7) & ~7) * 3 bytes, which a
    // 32bpp row stride can exceed (original overflow, kept).
    const int32 allocSize = ((width + 7) & ~7) * 3;
    scanLineBuf = static_cast<uint8*>(
        EngineMalloc(static_cast<uint64>(
            static_cast<int64>(allocSize))));
    if (!scanLineBuf) {
        RwError error{0, _rwerror(static_cast<int32>(0x80000013u),
                                  allocSize)};
        RwErrorSet(&error);
        return failDestroy();
    }

    if (depth == 24 || compress == 0) {
        // Uncompressed rows, bottom-up. Stride formula as
        // compiled, including the negative rounding term.
        const int32 bits = width * depth;
        const int32 rounded = bits + 7 < 0 ? bits + 14 : bits + 7;
        const int32 stride = ((rounded >> 3) + 3) & ~3;
        for (int32 i = 0; i < height; ++i) {
            if (RwStreamRead(stream, scanLineBuf,
                             static_cast<uint32>(stride)) !=
                static_cast<uint32>(stride))
                return failFreeDestroy();
            BMPImageSetSpan(image, height - 1 - i, scanLineBuf,
                            depth, 0);
        }
    } else if (compress == 1) { // BI_RLE8
        for (int32 row = 0; row < height; ++row) {
            uint8 caValues[2];
            if (RwStreamRead(stream, caValues, 2) != 2)
                return failFreeDestroy();
            int32 nX = 0;
            for (;;) {
                if (caValues[0] != 0) { // run of one index
                    std::memset(scanLineBuf + nX, caValues[1],
                                caValues[0]);
                    nX += caValues[0];
                } else if (caValues[1] >= 3) { // absolute run
                    if (RwStreamRead(stream, scanLineBuf + nX,
                                     caValues[1]) != caValues[1])
                        return failFreeDestroy();
                    nX += caValues[1];
                    if (caValues[1] & 1) { // word alignment pad
                        if (RwStreamRead(stream, caValues, 1) != 1)
                            return failFreeDestroy();
                    }
                } else if (caValues[1] == 0) { // end of line
                    BMPImageSetSpan(image, height - 1 - row,
                                    scanLineBuf, depth, 1);
                    break;
                } else if (caValues[1] == 1) { // end of bitmap
                    // Writes row 0 but does not stop: the outer
                    // row loop carries on (quirk, TERAMATI).
                    BMPImageSetSpan(image, 0, scanLineBuf, depth, 1);
                    break;
                } else { // 2 = delta: unsupported (quirk)
                    return failFreeDestroy();
                }
                if (RwStreamRead(stream, caValues, 2) != 2)
                    return failFreeDestroy();
            }
        }
    } else {
        SetError(static_cast<int32>(0x80000009u));
        return failFreeDestroy();
    }

    EngineFree(scanLineBuf);
    RwStreamClose(stream, nullptr);
    return image;
}

// ---- RtBMPImageWrite (0x289DDC, rtbmp.cpp:1224) ------------------
// Pixel source for one output pixel (inlined helper in the
// original, re-reading depth/stride/pixels/palette each time):
// depth 4/8 go through the palette with one index byte per
// pixel, depth 32 reads the pixel directly, anything else
// yields nullptr, which the caller dereferences (quirk).
static const RwRGBA* BmpWritePixel(const RwImage* image, int32 y,
                                   int32 x) {
    if (image->depth == 4 || image->depth == 8)
        return &image->palette[image->cpPixels[y * image->stride + x]];
    if (image->depth == 32)
        return reinterpret_cast<const RwRGBA*>(
            image->cpPixels + y * image->stride + 4 * x);
    return nullptr;
}

RwImage* RtBMPImageWrite(RwImage* image, const char* imageName) {
    RwStream* stream = RwStreamOpen(rwSTREAMFILENAME,
                                    rwSTREAMWRITE, imageName);
    if (!stream)
        return nullptr;
    const int32 cols = image->width;
    const int32 rows = image->height;

    auto writeRaw = [&](const void* data, uint32 length) {
        RwStreamWrite(stream, data, length);
    };
    auto writeInt32 = [&](int32 value) {
        RwStreamWriteInt32(stream, &value, 4);
    };
    auto writeInt16 = [&](int16 value) {
        RwStreamWrite(stream, &value, 2);
    };
    // Header, field by field; every result ignored (TERAMATI).
    const uint8 magicB = 'B', magicM = 'M';
    writeRaw(&magicB, 1);
    writeRaw(&magicM, 1);
    // nFileSize via the inlined row-size formula (disasm
    // 0x289E54: csel eq): pad the row bit count by
    // 32-(bits&0x18) when (bits&0x18)!=0, then rowBytes is
    // total>>3 only when (total&0x18)==0, else 0. Batch63
    // device A/B: cols=4 rows=2 orig writes 78, rev wrote
    // 54 with the condition inverted.
    uint32 rowBits = static_cast<uint32>(cols) * 24u;
    if (rowBits & 0x18)
        rowBits += 32 - (rowBits & 0x18);
    const uint32 rowBytes = (rowBits & 0x18) ? 0 : (rowBits >> 3);
    writeInt32(static_cast<int32>(rowBytes *
                                      static_cast<uint32>(rows) +
                                  0x36));
    writeInt16(0);    // nResv1
    writeInt16(0);    // nResv2
    writeInt32(0x36); // nOffset
    writeInt32(40);   // nHeadSize
    writeInt32(cols);
    writeInt32(rows);
    writeInt16(1);  // nPlanes
    writeInt16(24); // nBitsPixel
    writeInt32(0);  // nCompress
    writeInt32(0);  // nSize
    writeInt32(0);  // nPixMeterX
    writeInt32(0);  // nPixMeterY
    writeInt32(0);  // nColsUsed
    writeInt32(0);  // nImportantCols

    uint8* scanLineBuf = static_cast<uint8*>(EngineMalloc(
        static_cast<uint64>(static_cast<uint32>(cols)) * 3));
    for (int32 y = rows - 1; y >= 0; --y) {
        int32 written;
        if (scanLineBuf) {
            for (int32 x = 0; x < cols; ++x) {
                const RwRGBA* rgba = BmpWritePixel(image, y, x);
                scanLineBuf[3 * x] = rgba->b;
                scanLineBuf[3 * x + 1] = rgba->g;
                scanLineBuf[3 * x + 2] = rgba->r;
            }
            written = cols * 3;
            RwStreamWrite(stream, scanLineBuf,
                          static_cast<uint32>(written));
        } else {
            // Allocation failure: write each pixel directly.
            for (int32 x = 0; x < cols; ++x) {
                const RwRGBA* rgba = BmpWritePixel(image, y, x);
                const uint8 bgr[3] = {rgba->b, rgba->g, rgba->r};
                RwStreamWrite(stream, bgr, 3);
            }
            written = cols * 3;
        }
        while (written & 3) { // pad row to 4 bytes
            const uint8 zero = 0;
            RwStreamWrite(stream, &zero, 1);
            ++written;
        }
    }
    if (scanLineBuf)
        EngineFree(scanLineBuf);
    RwStreamClose(stream, nullptr);
    return image;
}
