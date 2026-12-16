// Host tests for RtCharse (rtcharse.cpp). Reversed !=
// verified: these pin the disassembly behaviour, not device
// behaviour. Stub standard: already-reversed externals
// (RwImageCreate/Destroy/AllocatePixels, RwEngineInstance)
// are weak; not-yet-reversed ones (RwRasterCreate/Destroy,
// RwRasterSetFromImage, _rwerror, RwErrorSet,
// RtCharsetBufferFlush and the _rtgBuffer definition from
// chrprint.cpp) are strong recording fakes. No libc/libm/
// std::/global new/delete or vtable/typeinfo stubs.
#undef NDEBUG
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "../source/game/Renderer/RtCharse.h"

namespace {
int g_failures = 0;
void Check(bool ok, const char* expr, int line) {
    if (!ok) {
        std::printf("FAIL line %d: %s\n", line, expr);
        ++g_failures;
    }
}
#define CHECK(expr) Check((expr), #expr, __LINE__)

std::vector<std::string> g_log;
int LogCount(const std::string& s) {
    int n = 0;
    for (auto& e : g_log)
        if (e == s)
            ++n;
    return n;
}
int LogIndex(const std::string& s) {
    for (size_t i = 0; i < g_log.size(); ++i)
        if (g_log[i] == s)
            return static_cast<int>(i);
    return -1;
}

// Fake engine globals: malloc/free at +0x248/+0x250.
alignas(8) uint8 g_globals[0x300] = {};
uint64 g_failMallocSize = 0;
void* FakeMalloc(uint64 size) {
    g_log.push_back("malloc:" + std::to_string(size));
    if (size == g_failMallocSize)
        return nullptr;
    return std::malloc(size ? size : 1);
}
void FakeFree(void* ptr) {
    g_log.push_back(ptr ? "free:ptr" : "free:null");
    std::free(ptr);
}

RwRaster g_raster = {};
RwImage g_image = {};
std::vector<uint8> g_pixels;
RwRGBA g_palette[4] = {};
bool g_imageCreateFails = false;
bool g_allocFails = false;
bool g_rasterCreateFails = false;
int32 g_stride = 128;
int32 g_lastErrorCode = 0;
int32 g_errorPlugin = -1;
int32 g_errorCode = 0;
std::vector<uint8> g_uploaded;
RwRGBA g_uploadedPalette[2] = {};

void Reset() {
    g_log.clear();
    g_failMallocSize = 0;
    g_imageCreateFails = g_allocFails = g_rasterCreateFails =
        false;
    g_stride = 128;
    g_lastErrorCode = 0;
    g_errorPlugin = -1;
    g_errorCode = 0;
    _rtgBuffer = {};
    g_pixels.assign(200 * 128, 0xAA);
    std::memset(g_palette, 0xAA, sizeof(g_palette));
    g_image = {};
    g_image.stride = 128;
    g_image.cpPixels = g_pixels.data();
    g_image.palette = g_palette;
}
bool ErrorIsNullArg() {
    return g_lastErrorCode == static_cast<int32>(0x80000016) &&
           g_errorPlugin == 0 &&
           g_errorCode == (g_lastErrorCode ^ 0x1234);
}
} // namespace

// ---- weak stubs: already reversed ------------------------------
__attribute__((weak)) void* RwEngineInstance = g_globals;
__attribute__((weak)) RwImage* RwImageCreate(int32 w, int32 h,
                                             int32 depth) {
    g_log.push_back("imageCreate:" + std::to_string(w) + ":" +
                    std::to_string(h) + ":" +
                    std::to_string(depth));
    if (g_imageCreateFails)
        return nullptr;
    g_image.width = w;
    g_image.height = h;
    g_image.depth = depth;
    g_image.stride = g_stride;
    return &g_image;
}
__attribute__((weak)) RwImage* RwImageAllocatePixels(
    RwImage* image) {
    g_log.push_back("allocPixels");
    return g_allocFails ? nullptr : image;
}
__attribute__((weak)) RwBool RwImageDestroy(RwImage*) {
    g_log.push_back("imageDestroy");
    return 1;
}

// ---- strong fakes: not yet reversed ----------------------------
RtCharsetBuffer _rtgBuffer = {};
void RtCharsetBufferFlush() { g_log.push_back("flush"); }
RwRaster* RwRasterCreate(int32 w, int32 h, int32 depth,
                         int32 flags) {
    g_log.push_back("rasterCreate:" + std::to_string(w) + ":" +
                    std::to_string(h) + ":" +
                    std::to_string(depth) + ":" +
                    std::to_string(flags));
    return g_rasterCreateFails ? nullptr : &g_raster;
}
RwBool RwRasterDestroy(RwRaster* raster) {
    g_log.push_back(raster == &g_raster ? "rasterDestroy"
                                        : "rasterDestroy:?");
    return 0; // failure must be ignored by callers
}
RwRaster* RwRasterSetFromImage(RwRaster* raster,
                               RwImage* image) {
    g_log.push_back("setFromImage");
    g_uploaded.assign(image->cpPixels,
                      image->cpPixels + 128 * image->stride);
    g_uploadedPalette[0] = image->palette[0];
    g_uploadedPalette[1] = image->palette[1];
    CHECK(raster == &g_raster);
    return nullptr; // result ignored (quirk)
}
int32 _rwerror(int32 code, ...) {
    g_lastErrorCode = code;
    g_log.push_back("rwerror");
    return code ^ 0x1234;
}
void RwErrorSet(RwError* error) {
    g_errorPlugin = error->pluginID;
    g_errorCode = error->errorCode;
    g_log.push_back("errorSet");
}

namespace {
const RwRGBA kFg = {1, 2, 3, 4};
const RwRGBA kBg = {5, 6, 7, 8};

void CheckDesc(const RtCharsetDesc& d) {
    CHECK(d.width == 8 && d.height == 14 &&
          d.width_internal == 9 && d.height_internal == 15 &&
          d.count == 91 && d.tilewidth == 14 &&
          d.tileheight == 7);
}

void TestFontAndDesc() {
    Reset();
    RtCharsetDesc desc = {};
    int32 rasSize = 0;
    const RtGlyphRow* bits =
        _rtCharsetAtariFontGet(&desc, &rasSize);
    CheckDesc(desc);
    CHECK(rasSize == 128);
    CHECK(bits != nullptr);
    CHECK(bits[0] == 0 && bits[14] == 0);       // space glyph
    CHECK(bits[15 + 2] == 0x18);                 // '!'
    CHECK(bits[33 * 15 + 2] == 0x08);            // 'A' row 2
    CHECK(bits[33 * 15 + 5] == 0x63);            // 'A' row 5
    CHECK(bits[90 * 15 + 5] == 0x7F);            // last glyph

    Reset();
    desc = {};
    CHECK(RtCharsetGetDesc(&g_raster, &desc) == &g_raster);
    CheckDesc(desc);
    CHECK(g_log.empty());

    Reset();
    desc.width = 99;
    CHECK(RtCharsetGetDesc(nullptr, &desc) == nullptr);
    CHECK(ErrorIsNullArg());
    CHECK(desc.width == 99); // untouched on error
    Reset();
    CHECK(RtCharsetGetDesc(&g_raster, nullptr) == nullptr);
    CHECK(ErrorIsNullArg());
}

void TestSetColors() {
    // Null arguments: error, no flush, no image.
    for (int i = 0; i < 3; ++i) {
        Reset();
        _rtgBuffer.initialised = 1;
        _rtgBuffer.charSet = &g_raster;
        CHECK(RtCharsetSetColors(i == 0 ? nullptr : &g_raster,
                                 i == 1 ? nullptr : &kFg,
                                 i == 2 ? nullptr : &kBg) ==
              nullptr);
        CHECK(ErrorIsNullArg());
        CHECK(LogCount("flush") == 0);
        CHECK(LogIndex("imageCreate:128:128:8") == -1);
    }

    // Flush only when initialised for this charset, and
    // before the image is created.
    Reset();
    _rtgBuffer.initialised = 1;
    _rtgBuffer.charSet = &g_raster;
    CHECK(RtCharsetSetColors(&g_raster, &kFg, &kBg) ==
          &g_raster);
    CHECK(LogIndex("flush") == 0);
    CHECK(LogIndex("flush") <
          LogIndex("imageCreate:128:128:8"));
    CHECK(LogIndex("setFromImage") <
          LogIndex("imageDestroy"));
    // Palette order: [0]=background, [1]=foreground.
    CHECK(g_uploadedPalette[0].r == 5 &&
          g_uploadedPalette[0].a == 8);
    CHECK(g_uploadedPalette[1].r == 1 &&
          g_uploadedPalette[1].a == 4);
    const uint8* px = g_uploaded.data();
    // Glyph 0 (space) tile pre-zeroed over the 0xAA fill.
    CHECK(px[0] == 0 && px[8] == 0 && px[14 * 128 + 8] == 0);
    // Glyph 1 at x=9, row 2 byte 0x18 expands LSB-first.
    CHECK(px[2 * 128 + 9 + 2] == 0);
    CHECK(px[2 * 128 + 9 + 3] == 1);
    CHECK(px[2 * 128 + 9 + 4] == 1);
    CHECK(px[2 * 128 + 9 + 8] == 0);
    // Glyph 13 at x=117, row 6 byte 0x7F; 9th byte zeroed,
    // columns 126..127 never touched.
    CHECK(px[6 * 128 + 117] == 1 && px[6 * 128 + 123] == 1);
    CHECK(px[6 * 128 + 124] == 0 && px[6 * 128 + 125] == 0);
    CHECK(px[6 * 128 + 126] == 0xAA);
    // Glyph 14 wraps to tile row 1 (y=15), row 9 byte 0x18.
    CHECK(px[(15 + 9) * 128 + 3] == 1);
    CHECK(px[(15 + 9) * 128 + 4] == 1);
    // Last glyph 90 at tile (6,6): x=54, y=90, row 5 = 0x7F.
    CHECK(px[(90 + 5) * 128 + 54] == 1);
    CHECK(px[(90 + 5) * 128 + 60] == 1);
    CHECK(px[(90 + 5) * 128 + 61] == 0);
    CHECK(px[105 * 128] == 0xAA); // below the last tile row

    Reset();
    _rtgBuffer.initialised = 1;
    _rtgBuffer.charSet = reinterpret_cast<RtCharset*>(0x10);
    CHECK(RtCharsetSetColors(&g_raster, &kFg, &kBg) ==
          &g_raster);
    CHECK(LogCount("flush") == 0);
    Reset();
    _rtgBuffer.charSet = &g_raster; // not initialised
    CHECK(RtCharsetSetColors(&g_raster, &kFg, &kBg) ==
          &g_raster);
    CHECK(LogCount("flush") == 0);

    // Image create failure: flush already happened (quirk),
    // no destroy, no extra error.
    Reset();
    _rtgBuffer.initialised = 1;
    _rtgBuffer.charSet = &g_raster;
    g_imageCreateFails = true;
    CHECK(RtCharsetSetColors(&g_raster, &kFg, &kBg) ==
          nullptr);
    CHECK(LogCount("flush") == 1);
    CHECK(LogCount("imageDestroy") == 0);
    CHECK(LogCount("rwerror") == 0);

    // Alloc failure: image destroyed, nothing uploaded.
    Reset();
    g_allocFails = true;
    CHECK(RtCharsetSetColors(&g_raster, &kFg, &kBg) ==
          nullptr);
    CHECK(LogCount("setFromImage") == 0);
    CHECK(LogCount("imageDestroy") == 1);
    CHECK(g_palette[0].r == 0xAA); // palette untouched

    // Non-128 stride is honoured for tile/row offsets.
    Reset();
    g_stride = 200;
    CHECK(RtCharsetSetColors(&g_raster, &kFg, &kBg) ==
          &g_raster);
    CHECK(g_uploaded[2 * 200 + 9 + 3] == 1);
    CHECK(g_uploaded[(15 + 9) * 200 + 3] == 1);
}

void TestDestroyCreate() {
    Reset();
    RtCharsetDestroy(nullptr);
    CHECK(ErrorIsNullArg());
    CHECK(LogCount("rasterDestroy") == 0);

    Reset();
    _rtgBuffer.initialised = 1;
    _rtgBuffer.charSet = &g_raster;
    RtCharsetDestroy(&g_raster); // destroy returns 0, ignored
    CHECK(LogIndex("flush") == 0);
    CHECK(LogIndex("flush") < LogIndex("rasterDestroy"));

    Reset();
    CHECK(RtCharsetCreate(nullptr, &kBg) == nullptr);
    CHECK(ErrorIsNullArg());
    CHECK(LogIndex("rasterCreate:128:128:0:4") == -1);
    Reset();
    CHECK(RtCharsetCreate(&kFg, nullptr) == nullptr);
    CHECK(ErrorIsNullArg());

    Reset();
    g_rasterCreateFails = true;
    CHECK(RtCharsetCreate(&kFg, &kBg) == nullptr);
    CHECK(LogCount("rasterDestroy") == 0);

    Reset();
    CHECK(RtCharsetCreate(&kFg, &kBg) == &g_raster);
    CHECK(LogIndex("rasterCreate:128:128:0:4") == 0);
    CHECK(LogCount("rasterDestroy") == 0);

    // SetColors failure destroys the fresh raster; the
    // buffer targeting it is flushed twice (once inside
    // SetColors, once on Create's failure path, quirk).
    Reset();
    _rtgBuffer.initialised = 1;
    _rtgBuffer.charSet = &g_raster;
    g_imageCreateFails = true;
    CHECK(RtCharsetCreate(&kFg, &kBg) == nullptr);
    CHECK(LogCount("flush") == 2);
    CHECK(LogCount("rasterDestroy") == 1);
}

void TestOpenClose() {
    Reset();
    _rtgBuffer.numChars = 77;
    _rtgBuffer.charSet = &g_raster;
    CHECK(RtCharsetOpen() == 1);
    CHECK(LogCount("malloc:114688") == 1); // 0x1C000
    CHECK(LogCount("malloc:12288") == 1);  // 0x3000
    CHECK(_rtgBuffer.vertices != nullptr);
    CHECK(_rtgBuffer.indices != nullptr);
    CHECK(_rtgBuffer.numChars == 0);
    CHECK(_rtgBuffer.charSet == nullptr);
    CHECK(_rtgBuffer.initialised == 1);
    void* vertices = _rtgBuffer.vertices;

    // Close frees vertices then indices, leaves the rest stale.
    _rtgBuffer.numChars = 55;
    _rtgBuffer.charSet = &g_raster;
    g_log.clear();
    RtCharsetClose();
    CHECK(g_log.size() == 2 && g_log[0] == "free:ptr" &&
          g_log[1] == "free:ptr");
    CHECK(_rtgBuffer.vertices == nullptr);
    CHECK(_rtgBuffer.indices == nullptr);
    CHECK(_rtgBuffer.initialised == 0);
    CHECK(_rtgBuffer.numChars == 55);        // stale (quirk)
    CHECK(_rtgBuffer.charSet == &g_raster);  // stale (quirk)
    (void)vertices;

    // Close on an empty buffer still frees both nulls.
    Reset();
    RtCharsetClose();
    CHECK(g_log.size() == 2 && g_log[0] == "free:null" &&
          g_log[1] == "free:null");

    // First malloc failure: buffer completely untouched.
    Reset();
    _rtgBuffer.initialised = 7;
    _rtgBuffer.numChars = 33;
    _rtgBuffer.charSet = &g_raster;
    g_failMallocSize = 0x1C000;
    CHECK(RtCharsetOpen() == 0);
    CHECK(_rtgBuffer.vertices == nullptr);
    CHECK(_rtgBuffer.initialised == 7);
    CHECK(_rtgBuffer.numChars == 33);
    CHECK(_rtgBuffer.charSet == &g_raster);
    CHECK(LogCount("malloc:12288") == 0);

    // Second malloc failure: vertices freed+null, the rest
    // (including initialised) untouched.
    Reset();
    _rtgBuffer.initialised = 7;
    _rtgBuffer.numChars = 33;
    _rtgBuffer.charSet = &g_raster;
    g_failMallocSize = 0x3000;
    CHECK(RtCharsetOpen() == 0);
    CHECK(_rtgBuffer.vertices == nullptr);
    CHECK(_rtgBuffer.indices == nullptr);
    CHECK(_rtgBuffer.initialised == 7);
    CHECK(_rtgBuffer.numChars == 33);
    CHECK(_rtgBuffer.charSet == &g_raster);
    CHECK(LogCount("free:ptr") == 1);

    // Second Open leaks the first pair (quirk): pointers are
    // simply overwritten, no free in between.
    Reset();
    CHECK(RtCharsetOpen() == 1);
    void* firstVertices = _rtgBuffer.vertices;
    void* firstIndices = _rtgBuffer.indices;
    g_log.clear();
    CHECK(RtCharsetOpen() == 1);
    CHECK(LogCount("free:ptr") == 0);
    CHECK(_rtgBuffer.vertices != firstVertices);
    RtCharsetClose();
    std::free(firstVertices);
    std::free(firstIndices);
}
} // namespace

int main() {
    *reinterpret_cast<void**>(g_globals + 0x248) =
        reinterpret_cast<void*>(&FakeMalloc);
    *reinterpret_cast<void**>(g_globals + 0x250) =
        reinterpret_cast<void*>(&FakeFree);
    TestFontAndDesc();
    TestSetColors();
    TestDestroyCreate();
    TestOpenClose();
    if (g_failures == 0)
        std::printf("test_rt_charse: all checks passed\n");
    return g_failures ? 1 : 0;
}
