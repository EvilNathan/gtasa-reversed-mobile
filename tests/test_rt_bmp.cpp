// Host tests for RtBmp (rtbmp.cpp). No device, no game
// process. Externals get strong recording fakes with the
// original mangled names: RwEngineInstance block with
// memoryFuncs slots, an in-memory RwStream, RwImage*,
// RwMemNative32 and _rwerror/RwErrorSet. BMPImageSetSpan is
// file-local, so it is exercised through RtBMPImageRead.
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "../source/game/Renderer/RtBmp.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

struct RwStream { int dummy; }; // completes the fwd decl locally

// ---- fake engine block -------------------------------------------
static uint8 g_engine[0x288];
void* RwEngineInstance = g_engine;
template <typename T>
static T& Slot(std::size_t offset) {
    return *reinterpret_cast<T*>(g_engine + offset);
}
using MallocFn = void* (*)(uint64);
using FreeFn = void (*)(void*);
static std::vector<std::size_t> g_mallocSizes;
static int g_freeCount = 0;
static std::size_t g_mallocFailSize = 0; // 0 = never
static void* FakeMalloc(uint64 size) {
    g_mallocSizes.push_back(size);
    if (size == g_mallocFailSize)
        return nullptr;
    return std::malloc(size ? size : 1);
}
static void FakeFree(void* p) {
    ++g_freeCount;
    std::free(p);
}

// ---- recording state ---------------------------------------------
static std::string g_log;
static void Log(const char* s) { g_log += s; g_log += ';'; }
static int g_openType = -1, g_openAccess = -1;
static bool g_openFail = false, g_skipFail = false;
static RwStream g_stream;
static int g_closeCount = 0;
static std::vector<uint8> g_readData;
static std::size_t g_readPos = 0;
static std::vector<uint8> g_written;
static std::vector<uint32> g_readLengths, g_writeLengths;
static std::vector<uint32> g_skipLengths;
static int g_memNativeCount = 0;
static int32 g_errPlugin = -99, g_errCode = 0, g_errCount = 0;
static int32 g_rwErrorArg = 0;
static bool g_rwErrorHasArg = false;

RwStream* RwStreamOpen(RwStreamType type,
                       RwStreamAccessType accessType,
                       const void* /*pData*/) {
    Log("open");
    g_openType = type;
    g_openAccess = accessType;
    return g_openFail ? nullptr : &g_stream;
}
RwBool RwStreamClose(RwStream* stream, void* pData) {
    Log("close");
    CHECK(stream == &g_stream && pData == nullptr);
    ++g_closeCount;
    return 1;
}
uint32 RwStreamRead(RwStream* stream, void* buffer, uint32 length) {
    CHECK(stream == &g_stream);
    g_readLengths.push_back(length);
    std::size_t avail = g_readData.size() - g_readPos;
    std::size_t n = length < avail ? length : avail;
    std::memcpy(buffer, g_readData.data() + g_readPos, n);
    g_readPos += n;
    return static_cast<uint32>(n);
}
RwStream* RwStreamWrite(RwStream* stream, const void* buffer,
                        uint32 length) {
    CHECK(stream == &g_stream);
    g_writeLengths.push_back(length);
    const uint8* p = static_cast<const uint8*>(buffer);
    g_written.insert(g_written.end(), p, p + length);
    return stream;
}
RwStream* RwStreamSkip(RwStream* stream, uint32 offset) {
    CHECK(stream == &g_stream);
    g_skipLengths.push_back(offset);
    if (g_skipFail || offset > g_readData.size() - g_readPos)
        return nullptr;
    g_readPos += offset;
    return stream;
}
void* RwMemNative32(void* mem, uint32 size) {
    ++g_memNativeCount;
    CHECK(size == 4);
    return mem;
}
RwStream* RwStreamWriteInt32(RwStream* stream, const int32* ints,
                             uint32 length) {
    CHECK(stream == &g_stream);
    g_writeLengths.push_back(length);
    const uint8* p = reinterpret_cast<const uint8*>(ints);
    g_written.insert(g_written.end(), p, p + length);
    return stream;
}
int32 _rwerror(int32 code, ...) {
    // The alloc-failure call passes the size as first vararg;
    // recover it for the check (other calls pass nothing, so
    // only read it for that code).
    if (code == static_cast<int32>(0x80000013u)) {
        va_list ap;
        va_start(ap, code);
        g_rwErrorArg = va_arg(ap, int32);
        va_end(ap);
        g_rwErrorHasArg = true;
    }
    return code;
}
void RwErrorSet(RwError* error) {
    g_errPlugin = error->pluginID;
    g_errCode = error->errorCode;
    ++g_errCount;
}

// ---- fake RwImage -------------------------------------------------
static bool g_createFail = false, g_allocFail = false;
static RwImage* g_lastImage = nullptr;
static int g_destroyCount = 0;
static int32 g_createArgs[3];
RwImage* RwImageCreate(int32 width, int32 height, int32 depth) {
    Log("create");
    g_createArgs[0] = width;
    g_createArgs[1] = height;
    g_createArgs[2] = depth;
    if (g_createFail)
        return nullptr;
    RwImage* image =
        static_cast<RwImage*>(std::calloc(1, sizeof(RwImage)));
    image->width = width;
    image->height = height;
    image->depth = depth;
    g_lastImage = image;
    return image;
}
RwBool RwImageDestroy(RwImage* image) {
    Log("destroy");
    ++g_destroyCount;
    std::free(image->cpPixels);
    std::free(image);
    return 1;
}
RwImage* RwImageAllocatePixels(RwImage* image) {
    Log("allocPixels");
    if (g_allocFail)
        return nullptr;
    image->stride = (((image->depth + 7) >> 3) * image->width + 3) & ~3;
    int32 pal = image->depth == 8 ? 0x400 : image->depth == 4 ? 0x40 : 0;
    image->cpPixels = static_cast<uint8*>(
        std::calloc(1, image->stride * image->height + pal));
    image->palette = pal ? reinterpret_cast<RwRGBA*>(
                               image->cpPixels +
                               image->stride * image->height)
                         : nullptr;
    return image;
}

static void Reset() {
    g_log.clear();
    g_openType = g_openAccess = -1;
    g_openFail = g_skipFail = false;
    g_closeCount = 0;
    g_readData.clear();
    g_readPos = 0;
    g_written.clear();
    g_readLengths.clear();
    g_writeLengths.clear();
    g_skipLengths.clear();
    g_memNativeCount = 0;
    g_errPlugin = -99;
    g_errCode = 0;
    g_errCount = 0;
    g_rwErrorArg = 0;
    g_rwErrorHasArg = false;
    g_mallocSizes.clear();
    g_freeCount = 0;
    g_mallocFailSize = 0;
    g_createFail = g_allocFail = false;
    g_lastImage = nullptr;
    g_destroyCount = 0;
    Slot<MallocFn>(0x248) = FakeMalloc;
    Slot<FreeFn>(0x250) = FakeFree;
}

// ---- BMP builder --------------------------------------------------
static void Put16(std::vector<uint8>& v, uint16 x) {
    v.push_back(static_cast<uint8>(x));
    v.push_back(static_cast<uint8>(x >> 8));
}
static void Put32(std::vector<uint8>& v, uint32 x) {
    Put16(v, static_cast<uint16>(x));
    Put16(v, static_cast<uint16>(x >> 16));
}
struct BmpSpec {
    int32 width = 2, height = 2, bits = 24, compress = 0;
    int32 colsUsed = 0, headSize = 40, gap = 0;
    std::vector<uint8> palette, pixels;
};
static std::vector<uint8> BuildBmp(const BmpSpec& s) {
    std::vector<uint8> v;
    int32 offset = 14 + s.headSize +
                   static_cast<int32>(s.palette.size()) + s.gap;
    v.push_back('B');
    v.push_back('M');
    Put32(v, offset + static_cast<int32>(s.pixels.size()));
    Put32(v, 0); // reserved
    Put32(v, static_cast<uint32>(offset));
    Put32(v, static_cast<uint32>(s.headSize));
    if (s.headSize == 12) {
        Put16(v, static_cast<uint16>(s.width));
        Put16(v, static_cast<uint16>(s.height));
        Put16(v, 1);
        Put16(v, static_cast<uint16>(s.bits));
    } else {
        Put32(v, static_cast<uint32>(s.width));
        Put32(v, static_cast<uint32>(s.height));
        Put16(v, 1);
        Put16(v, static_cast<uint16>(s.bits));
        if (s.headSize >= 16)
            Put32(v, static_cast<uint32>(s.compress));
        if (s.headSize >= 40) {
            Put32(v, 0); Put32(v, 0); Put32(v, 0); // size, pix/m x/y
            Put32(v, static_cast<uint32>(s.colsUsed));
            Put32(v, 0); // important
        }
        // Pad a short/odd body to headSize - 4 bytes total.
        while (static_cast<int32>(v.size()) < 14 + s.headSize)
            v.push_back(0);
    }
    v.insert(v.end(), s.palette.begin(), s.palette.end());
    v.insert(v.end(), s.gap, 0xEE);
    v.insert(v.end(), s.pixels.begin(), s.pixels.end());
    return v;
}
static RwRGBA Px(const RwImage* img, int32 x, int32 y) {
    return reinterpret_cast<const RwRGBA*>(
        img->cpPixels + y * img->stride)[x];
}
static uint32 Le32(const std::vector<uint8>& v, std::size_t at) {
    return v[at] | (v[at + 1] << 8) | (v[at + 2] << 16) |
           (static_cast<uint32>(v[at + 3]) << 24);
}

int main() {
    // ---- Write depth 32, 2x2 --------------------------------------
    Reset();
    RwImage img{};
    img.width = 2; img.height = 2; img.depth = 32; img.stride = 8;
    uint8 pixels32[16] = {10, 20, 30, 40, 50, 60, 70, 80,   // top row
                          1, 2, 3, 4, 5, 6, 7, 8};          // bottom
    img.cpPixels = pixels32;
    CHECK(RtBMPImageWrite(&img, "x.bmp") == &img);
    CHECK(g_openType == rwSTREAMFILENAME && g_openAccess == rwSTREAMWRITE);
    CHECK(g_closeCount == 1 && g_freeCount == 1);
    CHECK(g_mallocSizes.size() == 1 && g_mallocSizes[0] == 6);
    CHECK(g_written.size() == 54 + 16);
    CHECK(g_written[0] == 'B' && g_written[1] == 'M');
    CHECK(Le32(g_written, 2) == 54); // nFileSize quirk: always 54
    CHECK(Le32(g_written, 10) == 54 && Le32(g_written, 14) == 40);
    CHECK(Le32(g_written, 18) == 2 && Le32(g_written, 22) == 2);
    CHECK(g_written[26] == 1 && g_written[28] == 24);
    for (int i = 30; i < 54; ++i)
        CHECK(g_written[i] == 0);
    // Bottom row first, BGR, padded to 8 bytes.
    const uint8 expectRows[16] = {3, 2, 1, 7, 6, 5, 0, 0,
                                  30, 20, 10, 70, 60, 50, 0, 0};
    CHECK(std::memcmp(g_written.data() + 54, expectRows, 16) == 0);
    // Header write call shapes: 1,1,4,2,2, then int32/int16 mix.
    // 17 header writes, then per row: 6-byte row + 2 pad bytes.
    CHECK(g_writeLengths.size() == 17 + 6);
    CHECK(g_writeLengths[0] == 1 && g_writeLengths[1] == 1 &&
          g_writeLengths[2] == 4 && g_writeLengths[3] == 2 &&
          g_writeLengths[17] == 6 && g_writeLengths[18] == 1 &&
          g_writeLengths[19] == 1);

    // ---- Write depth 8 via palette, width 3 (pad 3) ---------------
    Reset();
    RwRGBA pal[4] = {{9, 8, 7, 6}, {19, 18, 17, 16},
                     {29, 28, 27, 26}, {39, 38, 37, 36}};
    uint8 idx[4] = {0, 1, 2, 3};
    img.width = 3; img.height = 1; img.depth = 8; img.stride = 4;
    img.cpPixels = idx;
    img.palette = pal;
    CHECK(RtBMPImageWrite(&img, "x.bmp") == &img);
    const uint8 expect8[12] = {7, 8, 9, 17, 18, 19, 27, 28, 29, 0, 0, 0};
    CHECK(g_written.size() == 54 + 12);
    CHECK(std::memcmp(g_written.data() + 54, expect8, 12) == 0);

    // ---- Write depth 4: still one index byte per pixel ------------
    Reset();
    img.depth = 4;
    CHECK(RtBMPImageWrite(&img, "x.bmp") == &img);
    CHECK(std::memcmp(g_written.data() + 54, expect8, 12) == 0);

    // ---- Write with scanline alloc failure: per-pixel writes ------
    Reset();
    img.width = 2; img.height = 2; img.depth = 32; img.stride = 8;
    img.cpPixels = pixels32;
    img.palette = nullptr;
    g_mallocFailSize = 6;
    CHECK(RtBMPImageWrite(&img, "x.bmp") == &img);
    CHECK(g_freeCount == 0 && g_closeCount == 1);
    CHECK(g_written.size() == 54 + 16);
    CHECK(std::memcmp(g_written.data() + 54, expectRows, 16) == 0);
    // 17 header writes, then 3+3+pad+pad per row.
    CHECK(g_writeLengths.size() == 17 + 8);
    CHECK(g_writeLengths[17] == 3 && g_writeLengths[19] == 1);

    // ---- Write open failure / zero height -------------------------
    Reset();
    g_openFail = true;
    CHECK(RtBMPImageWrite(&img, "x.bmp") == nullptr);
    CHECK(g_written.empty() && g_closeCount == 0);
    Reset();
    img.height = 0;
    CHECK(RtBMPImageWrite(&img, "x.bmp") == &img);
    CHECK(g_written.size() == 54 && g_freeCount == 1);
    img.height = 2;

    // ---- Read 24bpp 2x2 -------------------------------------------
    Reset();
    BmpSpec s;
    s.pixels = {3, 2, 1, 7, 6, 5, 0, 0, 30, 20, 10, 70, 60, 50, 0, 0};
    g_readData = BuildBmp(s);
    RwImage* read = RtBMPImageRead("x.bmp");
    CHECK(read != nullptr);
    CHECK(g_openType == rwSTREAMFILENAME && g_openAccess == rwSTREAMREAD);
    CHECK(g_memNativeCount == 1 && g_closeCount == 1);
    CHECK(g_createArgs[0] == 2 && g_createArgs[1] == 2 &&
          g_createArgs[2] == 32);
    CHECK(g_readLengths == std::vector<uint32>({4, 14, 36, 8, 8}));
    CHECK(g_skipLengths == std::vector<uint32>({0}));
    CHECK(g_mallocSizes.size() == 1 && g_mallocSizes[0] == 24);
    CHECK(Px(read, 0, 0).r == 10 && Px(read, 0, 0).g == 20 &&
          Px(read, 0, 0).b == 30 && Px(read, 0, 0).a == 0xFF);
    CHECK(Px(read, 1, 1).r == 5 && Px(read, 1, 1).b == 7);
    RwImageDestroy(read);

    // ---- Read 8bpp, colsUsed 2, gap before pixels -----------------
    Reset();
    s = BmpSpec{};
    s.bits = 8; s.colsUsed = 2; s.gap = 5;
    s.palette = {1, 2, 3, 99, 4, 5, 6, 99}; // B,G,R,reserved
    s.pixels = {0, 1, 0, 0, 1, 0, 0, 0};    // stride 4, bottom first
    g_readData = BuildBmp(s);
    read = RtBMPImageRead("x.bmp");
    CHECK(read != nullptr && read->depth == 8);
    CHECK(read->palette[0].r == 3 && read->palette[0].g == 2 &&
          read->palette[0].b == 1 && read->palette[0].a == 0xFF);
    CHECK(read->palette[1].r == 6 && read->palette[1].b == 4);
    CHECK(read->cpPixels[0] == 1 && read->cpPixels[1] == 0);
    CHECK(read->cpPixels[read->stride] == 0 &&
          read->cpPixels[read->stride + 1] == 1);
    CHECK(g_skipLengths == std::vector<uint32>({5}));
    RwImageDestroy(read);

    // ---- Read 4bpp -> depth 4 nibbles; 1bpp -> depth 4 bits -------
    Reset();
    s = BmpSpec{};
    s.width = 3; s.height = 1; s.bits = 4; s.colsUsed = 16;
    s.palette.assign(64, 0);
    s.pixels = {0xAB, 0xC0, 0, 0};
    g_readData = BuildBmp(s);
    read = RtBMPImageRead("x.bmp");
    CHECK(read != nullptr && read->depth == 4);
    CHECK(read->cpPixels[0] == 0xA && read->cpPixels[1] == 0xB &&
          read->cpPixels[2] == 0xC);
    RwImageDestroy(read);

    Reset();
    s = BmpSpec{};
    s.width = 10; s.height = 1; s.bits = 1; s.colsUsed = 2;
    s.palette.assign(8, 0);
    s.pixels = {0xA5, 0xC0, 0, 0}; // 10100101 11......
    g_readData = BuildBmp(s);
    read = RtBMPImageRead("x.bmp");
    CHECK(read != nullptr && read->depth == 4);
    const uint8 expectBits[10] = {1, 0, 1, 0, 0, 1, 0, 1, 1, 1};
    CHECK(std::memcmp(read->cpPixels, expectBits, 10) == 0);
    RwImageDestroy(read);

    // ---- Read OS/2 (headSize 12) 8bpp, 3-byte palette -------------
    Reset();
    s = BmpSpec{};
    s.headSize = 12; s.bits = 8; s.width = 1; s.height = 1;
    s.palette.assign(256 * 3, 0);
    s.palette[3] = 11; s.palette[4] = 22; s.palette[5] = 33;
    s.pixels = {1, 0, 0, 0};
    g_readData = BuildBmp(s);
    read = RtBMPImageRead("x.bmp");
    CHECK(read != nullptr && read->depth == 8);
    CHECK(read->palette[1].r == 33 && read->palette[1].g == 22 &&
          read->palette[1].b == 11 && read->palette[1].a == 0xFF);
    CHECK(read->cpPixels[0] == 1);
    CHECK(g_readLengths == std::vector<uint32>({4, 14, 8, 768, 4}));
    RwImageDestroy(read);

    // ---- Read 16bpp (565), 15bpp (555), 32bpp ---------------------
    Reset();
    s = BmpSpec{};
    s.width = 1; s.height = 1; s.bits = 16;
    s.pixels = {0xFF, 0xFF, 0, 0}; // 0xFFFF: r/g/b max
    g_readData = BuildBmp(s);
    read = RtBMPImageRead("x.bmp");
    CHECK(read != nullptr && read->depth == 32);
    CHECK(Px(read, 0, 0).r == 0xF8 && Px(read, 0, 0).g == 0xFC &&
          Px(read, 0, 0).b == 0xF8 && Px(read, 0, 0).a == 0xFF);
    RwImageDestroy(read);

    Reset();
    s.bits = 15;
    s.pixels = {0xFF, 0x7F, 0, 0};
    g_readData = BuildBmp(s);
    read = RtBMPImageRead("x.bmp");
    CHECK(read != nullptr);
    CHECK(Px(read, 0, 0).r == 0xF8 && Px(read, 0, 0).g == 0xF8 &&
          Px(read, 0, 0).b == 0xF8);
    RwImageDestroy(read);

    Reset();
    s.bits = 32;
    s.pixels = {9, 8, 7, 6, 0, 0, 0, 0};
    g_readData = BuildBmp(s);
    read = RtBMPImageRead("x.bmp");
    CHECK(read != nullptr);
    // Source order kept, alpha forced to 0xFF.
    CHECK(Px(read, 0, 0).r == 9 && Px(read, 0, 0).g == 8 &&
          Px(read, 0, 0).b == 7 && Px(read, 0, 0).a == 0xFF);
    RwImageDestroy(read);

    // ---- Read RLE8: run, absolute, escapes ------------------------
    Reset();
    s = BmpSpec{};
    s.width = 5; s.height = 2; s.bits = 8; s.compress = 1;
    s.colsUsed = 4;
    s.palette.assign(16, 0);
    // Bottom row: run 2x idx1, absolute 3 (idx2,3,1) + pad, EOL.
    // Top row: run 5x idx3, EOL.
    s.pixels = {2, 1, 0, 3, 2, 3, 1, 0, 0, 0, 5, 3, 0, 0};
    g_readData = BuildBmp(s);
    read = RtBMPImageRead("x.bmp");
    CHECK(read != nullptr && read->depth == 8);
    CHECK(read->cpPixels[0] == 3); // top row, decoded second
    const uint8* bottom = read->cpPixels + read->stride;
    CHECK(bottom[0] == 1 && bottom[1] == 1 && bottom[2] == 2 &&
          bottom[3] == 3 && bottom[4] == 1);
    RwImageDestroy(read);

    // Escape 1 writes row 0 and the loop carries on (quirk):
    // first row ends with escape 1, second row still decoded.
    Reset();
    s.width = 4;
    s.pixels = {4, 1, 0, 1, 4, 2, 0, 0};
    g_readData = BuildBmp(s);
    read = RtBMPImageRead("x.bmp");
    CHECK(read != nullptr);
    CHECK(read->cpPixels[0] == 2); // row 2 decoded over escape-1 row 0
    CHECK(read->cpPixels[read->stride] == 0); // bottom row never written
    RwImageDestroy(read);

    // ---- Read errors ----------------------------------------------
    Reset();
    g_openFail = true;
    CHECK(RtBMPImageRead("x.bmp") == nullptr && g_closeCount == 0);

    Reset();
    s = BmpSpec{};
    s.pixels.assign(16, 0);
    g_readData = BuildBmp(s);
    g_readData[0] = 'Z'; // bad magic
    CHECK(RtBMPImageRead("x.bmp") == nullptr);
    CHECK(g_closeCount == 1 && g_destroyCount == 0);
    CHECK(g_log.find("create") == std::string::npos);

    Reset();
    g_readData = {'B', 'M', 0, 0, 0}; // short file header
    CHECK(RtBMPImageRead("x.bmp") == nullptr && g_closeCount == 1);

    Reset();
    s = BmpSpec{};
    s.compress = 2; // BI_RLE4 rejected before create
    s.pixels.assign(16, 0);
    g_readData = BuildBmp(s);
    CHECK(RtBMPImageRead("x.bmp") == nullptr);
    CHECK(g_errCount == 1 && g_errPlugin == 0 &&
          g_errCode == static_cast<int32>(0x80000009u));
    CHECK(g_log.find("create") == std::string::npos);

    Reset();
    s = BmpSpec{};
    s.bits = 8; s.compress = 3; s.colsUsed = 2;
    s.palette.assign(8, 0);
    s.pixels.assign(8, 0);
    g_readData = BuildBmp(s);
    CHECK(RtBMPImageRead("x.bmp") == nullptr);
    CHECK(g_errCode == static_cast<int32>(0x80000009u));
    CHECK(g_destroyCount == 1 && g_freeCount == 1);

    // Short palette read: image leaks (quirk).
    Reset();
    s = BmpSpec{};
    s.bits = 8; s.colsUsed = 4;
    s.palette = {1, 2, 3}; // truncated
    g_readData = BuildBmp(s);
    CHECK(RtBMPImageRead("x.bmp") == nullptr);
    CHECK(g_destroyCount == 0 && g_closeCount == 1);
    RwImageDestroy(g_lastImage); // reclaim the leaked image

    // Paletted with headSize 16: error + leak.
    Reset();
    s = BmpSpec{};
    s.headSize = 16; s.bits = 8;
    s.pixels.assign(8, 0);
    g_readData = BuildBmp(s);
    CHECK(RtBMPImageRead("x.bmp") == nullptr);
    CHECK(g_errCode == static_cast<int32>(0x80000009u));
    CHECK(g_destroyCount == 0);
    RwImageDestroy(g_lastImage);

    // Create / allocate / skip / scanline failures destroy.
    Reset();
    s = BmpSpec{};
    s.pixels.assign(16, 0);
    g_readData = BuildBmp(s);
    g_createFail = true;
    CHECK(RtBMPImageRead("x.bmp") == nullptr);
    CHECK(g_destroyCount == 0 && g_closeCount == 1);

    Reset();
    g_readData = BuildBmp(s);
    g_allocFail = true;
    CHECK(RtBMPImageRead("x.bmp") == nullptr && g_destroyCount == 1);

    Reset();
    g_readData = BuildBmp(s);
    g_skipFail = true;
    CHECK(RtBMPImageRead("x.bmp") == nullptr && g_destroyCount == 1);
    CHECK(g_mallocSizes.empty());

    Reset();
    s.pixels.assign(8, 0); // only one of two rows
    g_readData = BuildBmp(s);
    CHECK(RtBMPImageRead("x.bmp") == nullptr);
    CHECK(g_destroyCount == 1 && g_freeCount == 1);

    // Scanline alloc failure: error carries the size.
    Reset();
    s.pixels.assign(16, 0);
    g_readData = BuildBmp(s);
    g_mallocFailSize = 24;
    CHECK(RtBMPImageRead("x.bmp") == nullptr);
    CHECK(g_errCode == static_cast<int32>(0x80000013u));
    CHECK(g_rwErrorHasArg && g_rwErrorArg == 24);
    CHECK(g_destroyCount == 1 && g_freeCount == 0);

    // RLE delta escape is an error.
    Reset();
    s = BmpSpec{};
    s.width = 4; s.height = 1; s.bits = 8; s.compress = 1;
    s.colsUsed = 4;
    s.palette.assign(16, 0);
    s.pixels = {0, 2, 1, 1};
    g_readData = BuildBmp(s);
    CHECK(RtBMPImageRead("x.bmp") == nullptr);
    CHECK(g_destroyCount == 1 && g_freeCount == 1);

    // Unsupported depth pair in SetSpan: error set, read
    // still returns the image (result ignored).
    Reset();
    s = BmpSpec{};
    s.width = 1; s.height = 1; s.bits = 64;
    s.pixels.assign(12, 0); // stride ((64 + 7) >> 3) + 3 & ~3
    g_readData = BuildBmp(s);
    read = RtBMPImageRead("x.bmp");
    CHECK(read != nullptr && read->depth == 32);
    CHECK(g_errCount == 1 &&
          g_errCode == static_cast<int32>(0x80000008u));
    RwImageDestroy(read);

    // ---- Round trip: write then read back -------------------------
    Reset();
    img.width = 2; img.height = 2; img.depth = 32; img.stride = 8;
    img.cpPixels = pixels32;
    img.palette = nullptr;
    CHECK(RtBMPImageWrite(&img, "x.bmp") == &img);
    g_readData = g_written;
    g_readPos = 0;
    read = RtBMPImageRead("x.bmp");
    CHECK(read != nullptr);
    CHECK(Px(read, 0, 0).r == 10 && Px(read, 1, 0).b == 70 &&
          Px(read, 0, 1).r == 1 && Px(read, 1, 1).g == 6);
    RwImageDestroy(read);

    if (failures == 0)
        std::printf("test_rt_bmp: all checks passed\n");
    return failures ? 1 : 0;
}
