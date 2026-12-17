// Host tests for RwImRaster (baimras.cpp). No device, no game
// process. Already-reversed externals (RwEngineInstance,
// RwRasterCreate/SubRaster/Destroy, RwImageCreate/Destroy/Read/
// ReadMaskedImage) get weak recording fakes so this TU links
// standalone and the strong definitions win at integration;
// RwImageCreateResample (baresamp.cpp, not yet reversed) gets a
// strong fake. The engine function table behind
// RwEngineInstance (+0xB0/+0xB8/+0xC8) is faked in a buffer.
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "../source/game/Renderer/RwImRaster.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- weak stub: already reversed ----------------------------------
__attribute__((weak)) void* RwEngineInstance = nullptr;

// ---- recording state ----------------------------------------------
static std::vector<std::string> g_log;
static void Log(const std::string& s) { g_log.push_back(s); }
static bool Logged(const std::string& s) {
    for (auto& e : g_log)
        if (e == s)
            return true;
    return false;
}
static int LogCount(const std::string& prefix) {
    int n = 0;
    for (auto& e : g_log)
        if (e.rfind(prefix, 0) == 0)
            n++;
    return n;
}
static std::string Ptr(const void* p) {
    return p ? "ptr" : "null";
}

// ---- fake objects ---------------------------------------------------
static RwRaster g_raster{};
static RwRaster g_subRaster{};
static RwImage g_image{};
static RwImage g_resampled{};
static RwRaster* g_createResult = &g_raster;
static RwRaster* g_subResult = &g_subRaster;
static RwImage* g_imageCreateResult = &g_image;
static RwImage* g_readResult = &g_image;
static RwImage* g_resampleResult = &g_resampled;
static RwRect g_lastRect{};
static int32 g_createArgs[4]{};
static uint8 g_sentinelPixels[4]{};

// ---- weak fakes: already reversed -----------------------------------
__attribute__((weak)) RwRaster* RwRasterCreate(int32 width,
                                               int32 height,
                                               int32 depth,
                                               int32 flags) {
    g_createArgs[0] = width;
    g_createArgs[1] = height;
    g_createArgs[2] = depth;
    g_createArgs[3] = flags;
    Log("rasterCreate:" + std::to_string(width) + ":" +
        std::to_string(height) + ":" + std::to_string(depth) + ":" +
        std::to_string(flags));
    return g_createResult;
}
__attribute__((weak)) RwRaster* RwRasterSubRaster(RwRaster* raster,
                                                  RwRaster* parent,
                                                  RwRect* rect) {
    g_lastRect = *rect;
    Log("subRaster:" + Ptr(raster) + ":" + Ptr(parent) + ":" +
        std::to_string(rect->x) + "," + std::to_string(rect->y) +
        "," + std::to_string(rect->w) + "," +
        std::to_string(rect->h));
    return g_subResult;
}
__attribute__((weak)) RwBool RwRasterDestroy(RwRaster* raster) {
    Log(std::string("rasterDestroy:") +
        (raster == &g_subRaster ? "sub" : Ptr(raster)));
    return 1;
}
__attribute__((weak)) RwImage* RwImageCreate(int32 width, int32 height,
                                             int32 depth) {
    Log("imageCreate:" + std::to_string(width) + ":" +
        std::to_string(height) + ":" + std::to_string(depth));
    if (g_imageCreateResult)
        g_imageCreateResult->cpPixels = g_sentinelPixels;
    return g_imageCreateResult;
}
__attribute__((weak)) RwBool RwImageDestroy(RwImage* image) {
    Log(std::string("imageDestroy:") +
        (image == &g_resampled ? "resampled" : Ptr(image)));
    return 1;
}
__attribute__((weak)) RwImage* RwImageRead(const char* name) {
    Log(std::string("imageRead:") + name);
    return g_readResult;
}
__attribute__((weak)) RwImage* RwImageReadMaskedImage(
    const char* name, const char* maskName) {
    Log(std::string("imageReadMasked:") + name + ":" + maskName);
    return g_readResult;
}

// ---- strong fake: not yet reversed ----------------------------------
RwImage* RwImageCreateResample(const RwImage* image, int32 width,
                               int32 height) {
    Log("resample:" + Ptr(image) + ":" + std::to_string(width) +
        ":" + std::to_string(height));
    return g_resampleResult;
}

// ---- fake engine ------------------------------------------------------
alignas(16) static uint8 g_engine[0x1000];
template <typename Fn>
static void SetEngineFn(int32 offset, Fn fn) {
    *reinterpret_cast<Fn*>(g_engine + offset) = fn;
}

static RwBool g_b0Result = 1;
static RwBool g_b8Result = 1;
static RwBool g_c8Result = 1;
static int32 g_c8Type = -1;
static RwImage* g_b0Image = nullptr;
static RwRaster* g_b0Raster = nullptr;
static RwRaster* g_b8Raster = nullptr;
static RwImage* g_b8Image = nullptr;
// Format the fake +0xC8 writes into the stack raster.
static int32 g_fmtWidth = 64, g_fmtHeight = 32, g_fmtDepth = 16;
static uint8 g_fmtCType = 0x04, g_fmtCFlags = 0xEE,
             g_fmtCFormat = 0x21;

static RwBool FakeB0(RwImage* image, RwRaster* raster, int32 arg) {
    g_b0Image = image;
    g_b0Raster = raster;
    Log("engineB0:" + Ptr(image) + ":" + Ptr(raster) + ":" +
        std::to_string(arg));
    return g_b0Result;
}
static RwBool FakeB8(RwRaster* raster, RwImage* image, int32 arg) {
    g_b8Raster = raster;
    g_b8Image = image;
    Log("engineB8:" + Ptr(raster) + ":" + Ptr(image) + ":" +
        std::to_string(arg));
    return g_b8Result;
}
static RwBool FakeC8(RwRaster* raster, RwImage* image, int32 type) {
    g_c8Type = type;
    Log("engineC8:" + Ptr(raster) + ":" + Ptr(image) + ":" +
        std::to_string(type));
    if (!g_c8Result)
        return 0;
    raster->width = g_fmtWidth;
    raster->height = g_fmtHeight;
    raster->depth = g_fmtDepth;
    reinterpret_cast<uint8*>(raster)[0x2C] = g_fmtCType;
    reinterpret_cast<uint8*>(raster)[0x2D] = g_fmtCFlags;
    reinterpret_cast<uint8*>(raster)[0x2E] = g_fmtCFormat;
    return 1;
}

static void Reset() {
    g_log.clear();
    std::memset(&g_raster, 0, sizeof(g_raster));
    std::memset(&g_subRaster, 0, sizeof(g_subRaster));
    std::memset(&g_image, 0, sizeof(g_image));
    std::memset(&g_resampled, 0, sizeof(g_resampled));
    g_image.width = 64;
    g_image.height = 32;
    g_createResult = &g_raster;
    g_subResult = &g_subRaster;
    g_imageCreateResult = &g_image;
    g_readResult = &g_image;
    g_resampleResult = &g_resampled;
    g_b0Result = g_b8Result = g_c8Result = 1;
    g_fmtWidth = 64;
    g_fmtHeight = 32;
    g_fmtDepth = 16;
    g_fmtCType = 0x04;
    g_fmtCFlags = 0xEE;
    g_fmtCFormat = 0x21;
    g_b0Image = nullptr;
    g_b0Raster = nullptr;
    g_b8Raster = nullptr;
    g_b8Image = nullptr;
}

int main() {
    RwEngineInstance = g_engine;
    SetEngineFn(0xB0, &FakeB0);
    SetEngineFn(0xB8, &FakeB8);
    SetEngineFn(0xC8, &FakeC8);

    // ---- RwImageSetFromRaster / RwRasterSetFromImage ----------
    Reset();
    CHECK(RwImageSetFromRaster(&g_image, &g_raster) == &g_image);
    CHECK(g_b0Image == &g_image && g_b0Raster == &g_raster);
    CHECK(Logged("engineB0:ptr:ptr:0"));
    g_b0Result = 0;
    CHECK(RwImageSetFromRaster(&g_image, &g_raster) == nullptr);

    Reset();
    CHECK(RwRasterSetFromImage(&g_raster, &g_image) == &g_raster);
    CHECK(g_b8Raster == &g_raster && g_b8Image == &g_image);
    CHECK(Logged("engineB8:ptr:ptr:0"));
    g_b8Result = 0;
    CHECK(RwRasterSetFromImage(&g_raster, &g_image) == nullptr);

    // ---- RwImageFindRasterFormat -------------------------------
    Reset();
    int32 width = -1, height = -1, depth = -1, flags = -1;
    CHECK(RwImageFindRasterFormat(&g_image, 4, &width, &height,
                                  &depth, &flags) == &g_image);
    CHECK(g_c8Type == 4);
    CHECK(width == 64 && height == 32 && depth == 16);
    // cType | cFormat<<8; cFlags (0xEE) skipped.
    CHECK(flags == (0x04 | (0x21 << 8)));
    Reset();
    g_c8Result = 0;
    width = height = depth = flags = -7;
    CHECK(RwImageFindRasterFormat(&g_image, 4, &width, &height,
                                  &depth, &flags) == nullptr);
    CHECK(width == -7 && height == -7 && depth == -7 &&
          flags == -7); // outs untouched on failure

    // ---- RwRGBAGetRasterPixel ----------------------------------
    Reset();
    g_createResult = nullptr;
    RwRGBA rgba{1, 2, 3, 4};
    CHECK(RwRGBAGetRasterPixel(&rgba, &g_raster, 5, 6) == nullptr);
    CHECK(Logged("rasterCreate:0:0:0:0"));
    CHECK(LogCount("subRaster") == 0);

    Reset();
    g_createResult = &g_subRaster;
    g_subResult = nullptr;
    CHECK(RwRGBAGetRasterPixel(&rgba, &g_raster, 5, 6) == nullptr);
    CHECK(g_lastRect.x == 5 && g_lastRect.y == 6 &&
          g_lastRect.w == 1 && g_lastRect.h == 1);
    CHECK(Logged("rasterDestroy:sub"));
    CHECK(LogCount("imageCreate") == 0);

    Reset();
    g_createResult = &g_subRaster;
    g_imageCreateResult = nullptr;
    CHECK(RwRGBAGetRasterPixel(&rgba, &g_raster, 5, 6) == nullptr);
    CHECK(Logged("imageCreate:1:1:32"));
    CHECK(Logged("rasterDestroy:sub"));
    CHECK(LogCount("engineB0") == 0);

    Reset();
    g_createResult = &g_subRaster;
    CHECK(RwRGBAGetRasterPixel(&rgba, &g_raster, 5, 6) == &rgba);
    CHECK(g_image.cpPixels ==
          reinterpret_cast<uint8*>(&rgba)); // pointed at rgba
    CHECK(g_b0Image == &g_image && g_b0Raster == &g_subRaster);
    CHECK(Logged("imageDestroy:ptr"));
    CHECK(Logged("rasterDestroy:sub"));

    Reset(); // quirk: engine failure still returns rgba
    g_createResult = &g_subRaster;
    g_b0Result = 0;
    CHECK(RwRGBAGetRasterPixel(&rgba, &g_raster, 0, 0) == &rgba);

    // ---- RwRasterRead ------------------------------------------
    Reset();
    g_readResult = nullptr;
    CHECK(RwRasterRead("a.png") == nullptr);
    CHECK(Logged("imageRead:a.png"));
    CHECK(LogCount("rasterCreate") == 0);

    Reset(); // format size == image size: no resample
    CHECK(RwRasterRead("a.png") == &g_raster);
    CHECK(g_c8Type == 0);
    CHECK(LogCount("resample") == 0);
    CHECK(Logged("rasterCreate:64:32:16:8452")); // flags 0x2104
    CHECK(g_b8Raster == &g_raster && g_b8Image == &g_image);
    CHECK(Logged("imageDestroy:ptr"));

    Reset(); // size mismatch: resample, destroy old, use new
    g_fmtWidth = 128;
    CHECK(RwRasterRead("a.png") == &g_raster);
    CHECK(Logged("resample:ptr:128:32"));
    CHECK(Logged("rasterCreate:128:32:16:8452"));
    CHECK(g_b8Image == &g_resampled);
    CHECK(Logged("imageDestroy:resampled"));

    Reset(); // quirk: null resample passed on unchecked
    g_fmtHeight = 64;
    g_resampleResult = nullptr;
    CHECK(RwRasterRead("a.png") == &g_raster);
    CHECK(g_b8Image == nullptr);
    CHECK(Logged("imageDestroy:null"));

    Reset(); // create fails: no engine call, image destroyed
    g_createResult = nullptr;
    CHECK(RwRasterRead("a.png") == nullptr);
    CHECK(LogCount("engineB8") == 0);
    CHECK(Logged("imageDestroy:ptr"));

    Reset(); // quirk: +0xB8 failure ignored
    g_b8Result = 0;
    CHECK(RwRasterRead("a.png") == &g_raster);

    Reset(); // quirk: +0xC8 failure still creates (args unwritten
             // by the original; zeroes stand in here)
    g_c8Result = 0;
    CHECK(RwRasterRead("a.png") == &g_raster);
    CHECK(Logged("rasterCreate:0:0:0:0"));
    CHECK(LogCount("resample") == 0);
    CHECK(g_b8Image == &g_image);

    // ---- RwRasterReadMaskedRaster ------------------------------
    Reset();
    g_readResult = nullptr;
    CHECK(RwRasterReadMaskedRaster("a.png", "m.png") == nullptr);
    CHECK(Logged("imageReadMasked:a.png:m.png"));
    CHECK(LogCount("rasterCreate") == 0);

    Reset();
    CHECK(RwRasterReadMaskedRaster("a.png", "m.png") == &g_raster);
    CHECK(Logged("rasterCreate:64:32:0:0")); // image size, 0/0
    CHECK(g_b8Raster == &g_raster && g_b8Image == &g_image);
    CHECK(Logged("imageDestroy:ptr"));

    Reset();
    g_createResult = nullptr;
    CHECK(RwRasterReadMaskedRaster("a.png", "m.png") == nullptr);
    CHECK(LogCount("engineB8") == 0);
    CHECK(Logged("imageDestroy:ptr"));

    Reset(); // quirk: +0xB8 failure ignored
    g_b8Result = 0;
    CHECK(RwRasterReadMaskedRaster("a.png", "m.png") == &g_raster);

    if (failures == 0)
        std::printf("test_rw_im_raster: all checks passed\n");
    return failures ? 1 : 0;
}
