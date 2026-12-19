// Host tests for RtPng (rtpng.cpp). No device, no game
// process. Externals get strong recording fakes with the
// original mangled/C names: RwEngineInstance block with
// memoryFuncs slots, RwStream*, RwImage*, _rwerror/RwErrorSet
// and the libpng entry points.
#include <csetjmp>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "../source/game/Renderer/RtPng.h"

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
static int g_streamOpenType = -1, g_streamOpenAccess = -1;
static bool g_streamOpenFail = false;
static RwStream g_stream;
static int g_streamCloseCount = 0;
static std::vector<uint8> g_streamWritten;
static uint8 g_streamReadData[4] = {9, 8, 7, 6};
static int32 g_errPlugin = -99, g_errCode = 0, g_errCount = 0;

RwStream* RwStreamOpen(RwStreamType type,
                       RwStreamAccessType accessType,
                       const void* /*pData*/) {
    Log("streamOpen");
    g_streamOpenType = type;
    g_streamOpenAccess = accessType;
    return g_streamOpenFail ? nullptr : &g_stream;
}
RwBool RwStreamClose(RwStream* stream, void* pData) {
    Log("streamClose");
    CHECK(stream == &g_stream && pData == nullptr);
    ++g_streamCloseCount;
    return 1;
}
uint32 RwStreamRead(RwStream* stream, void* buffer, uint32 length) {
    Log("streamRead");
    CHECK(stream == &g_stream);
    std::memcpy(buffer, g_streamReadData, length);
    return length;
}
RwStream* RwStreamWrite(RwStream* stream, const void* buffer,
                        uint32 length) {
    Log("streamWrite");
    CHECK(stream == &g_stream);
    const uint8* p = static_cast<const uint8*>(buffer);
    g_streamWritten.assign(p, p + length);
    return stream;
}
int32 _rwerror(int32 code, ...) { return code; }
void RwErrorSet(RwError* error) {
    g_errPlugin = error->pluginID;
    g_errCode = error->errorCode;
    ++g_errCount;
}

// ---- fake RwImage -------------------------------------------------
static bool g_createFail = false, g_allocFail = false;
static RwImage* g_lastImage = nullptr;
static int g_destroyCount = 0, g_freePixelsCount = 0;
static int32 g_createArgs[3];
RwImage* RwImageCreate(int32 width, int32 height, int32 depth) {
    Log("imageCreate");
    g_createArgs[0] = width;
    g_createArgs[1] = height;
    g_createArgs[2] = depth;
    if (g_createFail)
        return nullptr;
    RwImage* image = static_cast<RwImage*>(std::calloc(1, sizeof(RwImage)));
    image->width = width;
    image->height = height;
    image->depth = depth;
    g_lastImage = image;
    return image;
}
RwBool RwImageDestroy(RwImage* image) {
    Log("imageDestroy");
    ++g_destroyCount;
    std::free(image->cpPixels);
    std::free(image);
    return 1;
}
RwImage* RwImageFreePixels(RwImage* image) {
    Log("imageFreePixels");
    ++g_freePixelsCount;
    std::free(image->cpPixels);
    image->cpPixels = nullptr;
    image->palette = nullptr;
    return image;
}
RwImage* RwImageAllocatePixels(RwImage* image) {
    Log("imageAllocPixels");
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

// ---- fake libpng --------------------------------------------------
static jmp_buf g_jmp;
static bool g_pngCreateFail = false, g_infoCreateFail = false;
static bool g_longjmpInWriteInfo = false, g_longjmpInReadInfo = false;
static bool g_longjmpInReadImage = false;
static std::string g_version;
static void* g_ioPtr = nullptr;
using RwFn = void (*)(png_struct_def*, uint8*, std::size_t);
static RwFn g_rwFn = nullptr;
static void (*g_flushFn)(png_struct_def*) = nullptr;
static int32 g_ihdr[6]; // w,h,bitDepth,colorType,interlace,-
static uint32 g_readW = 4, g_readH = 3;
static int32 g_readBitDepth = 8, g_readColorType = 6;
static std::vector<uint8*> g_rows;
static png_color g_plte[3] = {{10, 11, 12}, {20, 21, 22}, {30, 31, 32}};
static uint8 g_trans[2] = {40, 50};
static uint32 g_validMask = 0;
static int g_destroyWriteInfoNull = -1, g_destroyReadInfoNull = -1;
static int g_setPackingCount = 0, g_strip16Count = 0;
static int g_expandGrayCount = 0, g_grayToRgbCount = 0;
static uint32 g_filler = 0;
static int32 g_fillerFlags = -1;
static std::vector<png_color> g_setPlte;
static std::vector<uint8> g_setTrans;
struct PngError {
    std::string message;
};

static png_struct_def* MakePng(const char* ver, void* mallocFn,
                               void* freeFn) {
    g_version = ver;
    if (g_pngCreateFail)
        return nullptr;
    // Exercise PNGMalloc/PNGFree forwarding to the engine.
    using MallocFn = void* (*)(png_struct_def*, std::size_t);
    using FreeFn = void (*)(png_struct_def*, void*);
    void* p = reinterpret_cast<MallocFn>(mallocFn)(nullptr, 7);
    CHECK(p != nullptr);
    reinterpret_cast<FreeFn>(freeFn)(nullptr, p);
    return static_cast<png_struct_def*>(
        std::calloc(1, sizeof(png_struct_def)));
}

extern "C" {
png_struct_def* png_create_write_struct_2(const char* ver, void*,
                                          void*, void*, void*,
                                          void* m, void* f) {
    Log("createWrite");
    return MakePng(ver, m, f);
}
png_struct_def* png_create_read_struct_2(const char* ver, void*,
                                         void*, void*, void*,
                                         void* m, void* f) {
    Log("createRead");
    return MakePng(ver, m, f);
}
png_info_def* png_create_info_struct(png_struct_def*) {
    Log("createInfo");
    return g_infoCreateFail
               ? nullptr
               : reinterpret_cast<png_info_def*>(std::malloc(8));
}
jmp_buf* png_set_longjmp_fn(png_struct_def*, void (*)(jmp_buf, int),
                            std::size_t size) {
    Log("setLongjmp");
    CHECK(size == 0x100);
    return &g_jmp;
}
void png_destroy_write_struct(png_struct_def** pp, png_info_def** ip) {
    Log("destroyWrite");
    g_destroyWriteInfoNull = ip == nullptr ? 1 : 0;
    std::free(*pp);
    *pp = nullptr;
    if (ip) {
        std::free(*ip);
        *ip = nullptr;
    }
}
void png_destroy_read_struct(png_struct_def** pp, png_info_def** ip,
                             png_info_def**) {
    Log("destroyRead");
    g_destroyReadInfoNull = ip == nullptr ? 1 : 0;
    std::free(*pp);
    *pp = nullptr;
    if (ip) {
        std::free(*ip);
        *ip = nullptr;
    }
}
void png_set_write_fn(png_struct_def* png, void* io, RwFn fn,
                      void (*flush)(png_struct_def*)) {
    Log("setWriteFn");
    png->io_ptr = io;
    g_ioPtr = io;
    g_rwFn = fn;
    g_flushFn = flush;
}
void png_set_read_fn(png_struct_def* png, void* io, RwFn fn) {
    Log("setReadFn");
    png->io_ptr = io;
    g_ioPtr = io;
    g_rwFn = fn;
}
void png_set_IHDR(png_struct_def*, png_info_def*, uint32 w, uint32 h,
                  int32 bitDepth, int32 colorType, int32 interlace,
                  int32 compression, int32 filter) {
    Log("setIHDR");
    g_ihdr[0] = w; g_ihdr[1] = h; g_ihdr[2] = bitDepth;
    g_ihdr[3] = colorType; g_ihdr[4] = interlace;
    CHECK(compression == 0 && filter == 0);
}
void png_get_IHDR(png_struct_def*, png_info_def*, uint32* w,
                  uint32* h, int32* bitDepth, int32* colorType,
                  int32* interlace, int32*, int32*) {
    Log("getIHDR");
    *w = g_readW; *h = g_readH;
    *bitDepth = g_readBitDepth; *colorType = g_readColorType;
    *interlace = 0;
}
void png_set_PLTE(png_struct_def*, png_info_def*, png_color* pal,
                  int32 num) {
    Log("setPLTE");
    g_setPlte.assign(pal, pal + num);
}
void png_get_PLTE(png_struct_def*, png_info_def*, png_color** pal,
                  int32* num) {
    Log("getPLTE");
    *pal = g_plte;
    *num = 3;
}
void png_set_tRNS(png_struct_def*, png_info_def*, uint8* trans,
                  int32 num, png_color_16* color) {
    Log("setTRNS");
    CHECK(color == nullptr);
    g_setTrans.assign(trans, trans + num);
}
void png_get_tRNS(png_struct_def*, png_info_def*, uint8** trans,
                  int32* num, png_color_16** color) {
    Log("getTRNS");
    *trans = g_trans;
    *num = 2;
    *color = nullptr;
}
uint32 png_get_valid(png_struct_def*, png_info_def*, uint32 flag) {
    Log("getValid");
    return g_validMask & flag;
}
void png_write_info(png_struct_def*, png_info_def*) {
    Log("writeInfo");
    if (g_longjmpInWriteInfo)
        longjmp(g_jmp, 1);
}
void png_set_packing(png_struct_def*) {
    Log("setPacking");
    ++g_setPackingCount;
}
void png_write_image(png_struct_def* png, uint8** rows) {
    Log("writeImage");
    g_rows.assign(rows, rows + g_ihdr[1]);
    uint8 data[3] = {1, 2, 3};
    g_rwFn(png, data, 3);   // PNGWrite -> RwStreamWrite
    g_flushFn(png);         // PNGFlush no-op
}
void png_write_end(png_struct_def*, png_info_def*) { Log("writeEnd"); }
void png_read_info(png_struct_def*, png_info_def*) {
    Log("readInfo");
    if (g_longjmpInReadInfo)
        longjmp(g_jmp, 1);
}
void png_read_image(png_struct_def* png, uint8** rows) {
    Log("readImage");
    if (g_longjmpInReadImage)
        longjmp(g_jmp, 1);
    g_rows.assign(rows, rows + g_readH);
    uint8 buf[4] = {};
    g_rwFn(png, buf, 4); // PNGRead -> RwStreamRead
    CHECK(std::memcmp(buf, g_streamReadData, 4) == 0);
}
void png_read_end(png_struct_def*, png_info_def*) { Log("readEnd"); }
void png_set_strip_16(png_struct_def*) {
    Log("strip16");
    ++g_strip16Count;
}
void png_set_expand_gray_1_2_4_to_8(png_struct_def*) {
    Log("expandGray");
    ++g_expandGrayCount;
}
void png_set_filler(png_struct_def*, uint32 filler, int32 flags) {
    Log("setFiller");
    g_filler = filler;
    g_fillerFlags = flags;
}
void png_set_gray_to_rgb(png_struct_def*) {
    Log("grayToRgb");
    ++g_grayToRgbCount;
}
[[noreturn]] void png_error(png_struct_def*, const char* msg) {
    Log("pngError");
    throw PngError{msg ? msg : ""};
}
} // extern "C"

static void Reset() {
    g_log.clear();
    g_mallocSizes.clear();
    g_freeCount = 0;
    g_mallocFailSize = 0;
    g_streamOpenFail = g_pngCreateFail = g_infoCreateFail = false;
    g_longjmpInWriteInfo = g_longjmpInReadInfo = false;
    g_longjmpInReadImage = false;
    g_createFail = g_allocFail = false;
    g_streamCloseCount = g_destroyCount = g_freePixelsCount = 0;
    g_setPackingCount = g_strip16Count = 0;
    g_expandGrayCount = g_grayToRgbCount = 0;
    g_setPlte.clear();
    g_setTrans.clear();
    g_rows.clear();
    g_streamWritten.clear();
    g_validMask = 0;
    g_errCount = 0;
}

int main() {
    Slot<void*>(0x248) = reinterpret_cast<void*>(&FakeMalloc);
    Slot<void*>(0x250) = reinterpret_cast<void*>(&FakeFree);

    // Write: null image / null name quirks.
    Reset();
    CHECK(RtPNGImageWrite(nullptr, "x.png") == nullptr);
    RwImage img{};
    img.width = 4; img.height = 3; img.depth = 32; img.stride = 16;
    uint8 pixels[48] = {};
    img.cpPixels = pixels;
    CHECK(RtPNGImageWrite(&img, nullptr) == &img);
    CHECK(g_log.empty());

    // Write depth 32 success.
    Reset();
    CHECK(RtPNGImageWrite(&img, "x.png") == &img);
    CHECK(g_streamOpenType == rwSTREAMFILENAME);
    CHECK(g_streamOpenAccess == rwSTREAMWRITE);
    CHECK(g_version == "1.6.34");
    CHECK(g_ihdr[0] == 4 && g_ihdr[1] == 3 && g_ihdr[2] == 8 &&
          g_ihdr[3] == 6 && g_ihdr[4] == 0);
    CHECK(g_setPlte.empty() && g_setTrans.empty());
    CHECK(g_rows.size() == 3 && g_rows[0] == pixels &&
          g_rows[1] == pixels + 16 && g_rows[2] == pixels + 32);
    CHECK(g_streamWritten.size() == 3 && g_streamWritten[0] == 1);
    CHECK(g_destroyWriteInfoNull == 0 && g_streamCloseCount == 1);
    CHECK(g_log.find("writeInfo;setPacking;writeImage") !=
          std::string::npos);

    // Write depth 8 palette split into PLTE + tRNS.
    Reset();
    RwRGBA pal[256] = {};
    pal[0] = {1, 2, 3, 4};
    pal[255] = {5, 6, 7, 8};
    img.depth = 8; img.stride = 4; img.palette = pal;
    CHECK(RtPNGImageWrite(&img, "x.png") == &img);
    CHECK(g_ihdr[2] == 8 && g_ihdr[3] == 3);
    CHECK(g_setPlte.size() == 256 && g_setPlte[0].red == 1 &&
          g_setPlte[255].blue == 7);
    CHECK(g_setTrans.size() == 256 && g_setTrans[0] == 4 &&
          g_setTrans[255] == 8);

    // Write depth 4 + unknown depth quirk (0/0 IHDR).
    Reset();
    img.depth = 4;
    CHECK(RtPNGImageWrite(&img, "x.png") == &img);
    CHECK(g_ihdr[2] == 4 && g_ihdr[3] == 3 && g_setPlte.size() == 16);
    Reset();
    img.depth = 16;
    CHECK(RtPNGImageWrite(&img, "x.png") == &img);
    CHECK(g_ihdr[2] == 0 && g_ihdr[3] == 0 && g_setPlte.empty());

    // Write failures: stream, png create, info create, longjmp,
    // rowPointers allocation.
    Reset(); g_streamOpenFail = true;
    CHECK(RtPNGImageWrite(&img, "x.png") == nullptr);
    Reset(); g_pngCreateFail = true;
    CHECK(RtPNGImageWrite(&img, "x.png") == nullptr);
    CHECK(g_streamCloseCount == 1);
    Reset(); g_infoCreateFail = true;
    CHECK(RtPNGImageWrite(&img, "x.png") == nullptr);
    CHECK(g_destroyWriteInfoNull == 1 && g_streamCloseCount == 1);
    Reset(); g_longjmpInWriteInfo = true;
    CHECK(RtPNGImageWrite(&img, "x.png") == nullptr);
    CHECK(g_destroyWriteInfoNull == 1 && g_streamCloseCount == 1);
    Reset(); img.depth = 32; g_mallocFailSize = 3 * 8;
    CHECK(RtPNGImageWrite(&img, "x.png") == nullptr);
    CHECK(g_destroyWriteInfoNull == 1 && g_streamCloseCount == 1);

    // Read: null name sets error 0x80000016.
    Reset();
    CHECK(RtPNGImageRead(nullptr) == nullptr);
    CHECK(g_errCount == 1 && g_errPlugin == 0 &&
          g_errCode == static_cast<int32>(0x80000016));

    // Read RGBA success.
    Reset();
    g_readColorType = 6; g_readBitDepth = 8;
    RwImage* read = RtPNGImageRead("x.png");
    CHECK(read != nullptr);
    CHECK(g_streamOpenAccess == rwSTREAMREAD);
    CHECK(g_createArgs[0] == 4 && g_createArgs[1] == 3 &&
          g_createArgs[2] == 32);
    CHECK(g_strip16Count == 1);
    CHECK(g_rows.size() == 3 && g_rows[1] == read->cpPixels + 16);
    CHECK(g_destroyReadInfoNull == 0 && g_streamCloseCount == 1);
    RwImageDestroy(read);

    // Read color types -> depth + transforms.
    struct Case { int32 color, bit, depth; };
    const Case cases[] = {{0, 4, 8}, {0, 8, 8}, {2, 8, 32},
                          {3, 4, 4}, {3, 8, 8}, {4, 8, 32},
                          {1, 8, 0}, {5, 8, 0}, {7, 8, 0}};
    for (const Case& c : cases) {
        Reset();
        g_readColorType = c.color;
        g_readBitDepth = c.bit;
        RwImage* r = RtPNGImageRead("x.png");
        CHECK(r != nullptr && g_createArgs[2] == c.depth);
        if (c.color == 0 && c.bit <= 7)
            CHECK(g_expandGrayCount == 1);
        if (c.color == 0 && c.bit > 7)
            CHECK(g_expandGrayCount == 0);
        if (c.color == 2)
            CHECK(g_filler == 0xFF && g_fillerFlags == 1);
        if (c.color == 3 && c.bit <= 7)
            CHECK(g_setPackingCount == 1);
        if (c.color == 4)
            CHECK(g_grayToRgbCount == 1);
        RwImageDestroy(r);
    }

    // Read palette: zeroed {0,0,0,255}, PLTE + tRNS applied.
    Reset();
    g_readColorType = 3; g_readBitDepth = 8; g_validMask = 0x18;
    read = RtPNGImageRead("x.png");
    CHECK(read != nullptr && read->palette != nullptr);
    CHECK(read->palette[0].r == 10 && read->palette[0].a == 40);
    CHECK(read->palette[1].g == 21 && read->palette[1].a == 50);
    CHECK(read->palette[2].b == 32 && read->palette[2].a == 0xFF);
    CHECK(read->palette[3].r == 0 && read->palette[3].a == 0xFF);
    RwImageDestroy(read);

    // Read failures.
    Reset(); g_streamOpenFail = true;
    CHECK(RtPNGImageRead("x.png") == nullptr);
    Reset(); g_pngCreateFail = true;
    CHECK(RtPNGImageRead("x.png") == nullptr);
    CHECK(g_streamCloseCount == 1);
    Reset(); g_infoCreateFail = true;
    CHECK(RtPNGImageRead("x.png") == nullptr);
    CHECK(g_destroyReadInfoNull == 1 && g_streamCloseCount == 1);
    Reset(); g_longjmpInReadInfo = true;
    CHECK(RtPNGImageRead("x.png") == nullptr);
    CHECK(g_destroyReadInfoNull == 0 && g_streamCloseCount == 1);
    // Longjmp after rowPointers: freed, image leaks (quirk).
    Reset(); g_longjmpInReadImage = true;
    CHECK(RtPNGImageRead("x.png") == nullptr);
    CHECK(g_destroyReadInfoNull == 0 && g_streamCloseCount == 1);
    CHECK(g_destroyCount == 0);
    RwImageDestroy(g_lastImage); // reclaim the leaked image
    Reset(); g_createFail = true;
    CHECK(RtPNGImageRead("x.png") == nullptr);
    CHECK(g_streamCloseCount == 1);
    Reset(); g_allocFail = true;
    CHECK(RtPNGImageRead("x.png") == nullptr);
    CHECK(g_destroyCount == 1 && g_freePixelsCount == 0);
    Reset(); g_mallocFailSize = 3 * 8;
    CHECK(RtPNGImageRead("x.png") == nullptr);
    CHECK(g_destroyCount == 1 && g_freePixelsCount == 1);

    // PNGWrite/PNGRead with null io_ptr: png_error(nullptr msg)
    // never returns (longjmp in the original; stub throws).
    Reset();
    img.depth = 32; img.stride = 16;
    CHECK(RtPNGImageWrite(&img, "x.png") == &img);
    RwFn writeFn = g_rwFn;
    Reset();
    read = RtPNGImageRead("x.png");
    CHECK(read != nullptr);
    RwFn readFn = g_rwFn;
    RwImageDestroy(read);
    png_struct_def nullIo{};
    nullIo.io_ptr = nullptr;
    uint8 byte = 0;
    for (RwFn fn : {writeFn, readFn}) {
        bool threw = false;
        try {
            fn(&nullIo, &byte, 1);
        } catch (const PngError& e) {
            threw = true;
            CHECK(e.message.empty()); // nullptr message quirk
        }
        CHECK(threw);
    }
    CHECK(g_log.find("pngError;pngError") != std::string::npos);

    if (failures == 0)
        std::printf("test_rt_png: all checks passed\n");
    return failures ? 1 : 0;
}
