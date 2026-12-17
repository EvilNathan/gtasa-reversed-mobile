// Host tests for ChrPrint (chrprint.cpp). Reversed !=
// verified: these pin the disassembly behaviour, not device
// behaviour. Stub standard: already-reversed externals
// (RwRenderStateGet/Set, RwIm2DRenderIndexedPrimitive,
// RwIm2DGetNearScreenZ, _rtCharsetAtariFontGet, _rwerror,
// RwErrorSet, RwEngineInstance) are weak recording stubs.
// No libc/libm/std::/global new/delete or vtable stubs.
#undef NDEBUG
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "../source/game/Renderer/ChrPrint.h"
#include "../source/game/Renderer/RwImmediate.h"

// RtCharse.h declares the flush void; DWARF says RwBool.
RwBool Flush() asm("_Z20RtCharsetBufferFlushv");

namespace {
int g_failures = 0;
void Check(bool ok, const char* expr, int line) {
    if (!ok) {
        std::printf("FAIL line %d: %s\n", line, expr);
        ++g_failures;
    }
}
#define CHECK(expr) Check((expr), #expr, __LINE__)
bool Near(float a, float b) { return std::fabs(a - b) < 1e-6f; }

std::vector<std::string> g_log;
int LogCount(const std::string& s) {
    int n = 0;
    for (auto& e : g_log)
        if (e == s)
            ++n;
    return n;
}

// Fake engine globals: curCamera +0x00, stringFuncs strlen
// +0x220, malloc +0x248, free +0x250.
alignas(8) uint8 g_globals[0x300] = {};
alignas(8) uint8 g_camera[0xB0] = {};
RwRaster g_frameBuffer = {};
RwRaster g_charSet = {};
RwRaster g_charSet2 = {};
int g_engineStrlenCalls = 0;
bool g_engineStrlenZero = false;
int32 FakeEngineStrlen(const char* s) {
    ++g_engineStrlenCalls;
    return g_engineStrlenZero ? 0 : (int32)std::strlen(s);
}
uint64 g_failMallocSize = ~uint64(0);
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
template <typename T>
void PutFn(int32 offset, T fn) {
    *reinterpret_cast<T*>(g_globals + offset) = fn;
}

std::vector<RwOpenGLVertex> g_verts;
std::vector<uint16> g_indices;
void* g_renderTexture = nullptr;
} // namespace

__attribute__((weak)) void* RwEngineInstance = nullptr;
__attribute__((weak)) RwBool RwRenderStateGet(RwRenderState state,
                                               void* value) {
    g_log.push_back("get:" + std::to_string((int32)state));
    if (state == rwRENDERSTATETEXTURERASTER)
        *static_cast<void**>(value) = (void*)0x1234;
    else if (state == rwRENDERSTATECULLMODE)
        *static_cast<uint32*>(value) = 0x80000001u;
    else
        *static_cast<int32*>(value) = -7;
    return 1;
}
__attribute__((weak)) RwBool RwRenderStateSet(RwRenderState state,
                                               void* value) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "set:%d:%lld", (int32)state,
                  (long long)(int64)value);
    g_log.push_back(buf);
    if (state == rwRENDERSTATETEXTURERASTER &&
        value != (void*)0x1234)
        g_renderTexture = value; // ignore the restore
    return 1;
}
__attribute__((weak)) RwBool RwIm2DRenderIndexedPrimitive(
    RwPrimitiveType primType, RwOpenGLVertex* vertices,
    int32 numVertices, uint16* indices, int32 numIndices) {
    g_log.push_back("render:" + std::to_string((int32)primType) +
                    ":" + std::to_string(numVertices) + ":" +
                    std::to_string(numIndices));
    g_verts.assign(vertices, vertices + numVertices);
    g_indices.assign(indices, indices + numIndices);
    return 1;
}
__attribute__((weak)) float RwIm2DGetNearScreenZ() { return 0.25f; }
__attribute__((weak)) const RtGlyphRow* _rtCharsetAtariFontGet(
    RtCharsetDesc* desc, int32* rasSize) {
    *desc = {8, 14, 9, 15, 91, 14, 7};
    *rasSize = 128;
    return nullptr;
}
int32 g_errorCode = 0;
int32 g_errorArg = 0;
__attribute__((weak)) int32 _rwerror(int32 code, ...) {
    g_errorCode = code;
    // The one vararg this TU passes; read via builtin to
    // keep the stub simple and portable enough for host.
    __builtin_va_list ap;
    __builtin_va_start(ap, code);
    g_errorArg = __builtin_va_arg(ap, int32);
    __builtin_va_end(ap);
    return code;
}
RwError g_lastError = {};
__attribute__((weak)) void RwErrorSet(RwError* error) {
    g_lastError = *error;
    g_log.push_back("error");
}

namespace {
void ResetBuffer() {
    _rtgBuffer = {};
    _rtgBuffer.initialised = 1;
    _rtgBuffer.vertices =
        (RwOpenGLVertex*)std::calloc(0x400 * 4, sizeof(RwOpenGLVertex));
    _rtgBuffer.indices = (uint16*)std::calloc(0x400 * 6, 2);
}
void FreeBuffer() {
    std::free(_rtgBuffer.vertices);
    std::free(_rtgBuffer.indices);
    _rtgBuffer = {};
}
} // namespace

int main() {
    RwEngineInstance = g_globals;
    *reinterpret_cast<void**>(g_globals) = g_camera;
    *reinterpret_cast<RwRaster**>(g_camera + 0x80) = &g_frameBuffer;
    *reinterpret_cast<float*>(g_camera + 0xA8) = 2.0f; // nearPlane
    PutFn(0x220, &FakeEngineStrlen);
    PutFn(0x248, &FakeMalloc);
    PutFn(0x250, &FakeFree);
    g_frameBuffer.width = 100;
    g_frameBuffer.height = 50;
    g_charSet.width = g_charSet.height = 128;
    g_charSet2.width = g_charSet2.height = 128;

    // Flush with nothing buffered: returns 1, clears, no render.
    ResetBuffer();
    _rtgBuffer.charSet = &g_charSet;
    g_log.clear();
    CHECK(Flush() == 1);
    CHECK(_rtgBuffer.numChars == 0 && _rtgBuffer.charSet == nullptr);
    CHECK(g_log.empty());

    // Buffered hideSpace=1 first (space static still 0):
    // "A A" draws 2 glyphs, space skipped but x advances.
    CHECK(RtCharsetPrintBuffered(&g_charSet, "A A", 10, 20, 1) ==
          &g_charSet);
    CHECK(_rtgBuffer.numChars == 2);
    CHECK(_rtgBuffer.charSet == &g_charSet);
    const RwOpenGLVertex* v = _rtgBuffer.vertices;
    CHECK(Near(v[0].x, 10.5f) && Near(v[0].y, 20.5f));
    CHECK(Near(v[1].x, 10.5f) && Near(v[1].y, 34.5f));
    CHECK(Near(v[2].x, 18.5f) && Near(v[2].y, 34.5f));
    CHECK(Near(v[3].x, 18.5f) && Near(v[3].y, 20.5f));
    CHECK(Near(v[0].z, 0.25f) && Near(v[0].rhw, 0.5f));
    CHECK(v[0].r == 0xFF && v[0].g == 0xFF && v[0].b == 0xFF &&
          v[0].a == 0xFF);
    // 'A': glyph 33, row 2, col 5, tile (45,30) in 128px raster.
    CHECK(Near(v[0].s, 45.5f / 128) && Near(v[0].t, 30.5f / 128));
    CHECK(Near(v[2].s, 53.5f / 128) && Near(v[2].t, 44.5f / 128));
    CHECK(Near(v[4].x, 26.5f)); // third char at x=10+2*8
    const uint16 wantIdx[12] = {0, 1, 2, 0, 2, 3, 4, 5, 6, 4, 6, 7};
    CHECK(std::memcmp(_rtgBuffer.indices, wantIdx, sizeof(wantIdx)) ==
          0);

    // Flush renders with the exact state sequence.
    g_log.clear();
    CHECK(Flush() == 1);
    CHECK(g_renderTexture == &g_charSet);
    std::vector<std::string> want = {
        "get:6",  "get:8",  "get:10", "get:11", "get:1",
        "get:9",  "get:20", "set:6:0", "set:8:0", "set:9:1",
    };
    CHECK(std::vector<std::string>(g_log.begin(),
                                   g_log.begin() + 10) == want);
    CHECK(LogCount("render:3:8:12") == 1);
    // Restores: sign-extended -7, texture pointer, cull
    // zero-extended 0x80000001.
    CHECK(LogCount("set:6:-7") == 1 && LogCount("set:9:-7") == 1);
    CHECK(LogCount("set:1:4660") == 1);
    char buf[64];
    std::snprintf(buf, sizeof(buf), "set:20:%lld",
                  (long long)0x80000001LL);
    CHECK(LogCount(buf) == 1);
    CHECK(_rtgBuffer.numChars == 0 && _rtgBuffer.charSet == nullptr);

    // Empty buffered string: nullptr, buffer untouched,
    // engine strlen consulted.
    _rtgBuffer.charSet = &g_charSet;
    _rtgBuffer.numChars = 3;
    const int calls = g_engineStrlenCalls;
    CHECK(RtCharsetPrintBuffered(&g_charSet2, "", 0, 0, 1) ==
          nullptr);
    CHECK(g_engineStrlenCalls == calls + 1);
    CHECK(_rtgBuffer.charSet == &g_charSet &&
          _rtgBuffer.numChars == 3);
    // Engine strlen returning 0 for a real string: same.
    g_engineStrlenZero = true;
    CHECK(RtCharsetPrintBuffered(&g_charSet, "A", 0, 0, 1) ==
          nullptr);
    g_engineStrlenZero = false;
    _rtgBuffer.numChars = 0;
    _rtgBuffer.charSet = nullptr;

    // Charset change flushes the old buffer first.
    CHECK(RtCharsetPrintBuffered(&g_charSet, "AB", 0, 0, 1) ==
          &g_charSet);
    g_log.clear();
    CHECK(RtCharsetPrintBuffered(&g_charSet2, "C", 0, 0, 1) ==
          &g_charSet2);
    CHECK(LogCount("render:3:8:12") == 1);
    CHECK(g_renderTexture == &g_charSet);
    CHECK(_rtgBuffer.numChars == 1 &&
          _rtgBuffer.charSet == &g_charSet2);
    Flush();

    // Clipping: negative origin shrinks quad + UV together.
    CHECK(RtCharsetPrintBuffered(&g_charSet, "A", -4, -7, 1) ==
          &g_charSet);
    v = _rtgBuffer.vertices;
    CHECK(_rtgBuffer.numChars == 1);
    CHECK(Near(v[0].x, 0.5f) && Near(v[0].y, 0.5f));
    CHECK(Near(v[2].x, 4.5f) && Near(v[2].y, 7.5f));
    CHECK(Near(v[0].s, 49.5f / 128) && Near(v[0].t, 37.5f / 128));
    CHECK(Near(v[2].s, 53.5f / 128) && Near(v[2].t, 44.5f / 128));
    Flush();
    // Right/bottom edges cap at camW-1 / camH-1.
    CHECK(RtCharsetPrintBuffered(&g_charSet, "A", 96, 44, 1) ==
          &g_charSet);
    v = _rtgBuffer.vertices;
    CHECK(Near(v[2].x, 99.5f) && Near(v[2].y, 49.5f));
    CHECK(Near(v[2].s, 48.5f / 128) && Near(v[2].t, 35.5f / 128));
    Flush();
    // Fully offscreen: nothing drawn, charSet cleared,
    // charset still returned.
    CHECK(RtCharsetPrintBuffered(&g_charSet, "A", 100, 0, 1) ==
          &g_charSet);
    CHECK(_rtgBuffer.numChars == 0 && _rtgBuffer.charSet == nullptr);
    CHECK(RtCharsetPrintBuffered(&g_charSet, "A", -8, 0, 1) ==
          &g_charSet);
    CHECK(_rtgBuffer.numChars == 0);
    CHECK(RtCharsetPrintBuffered(&g_charSet, "A", 0, 50, 1) ==
          &g_charSet);
    CHECK(_rtgBuffer.numChars == 0);
    CHECK(RtCharsetPrintBuffered(&g_charSet, "A", 0, -14, 1) ==
          &g_charSet);
    CHECK(_rtgBuffer.numChars == 0);

    // Overflow: 1025 chars flush at 0x400, remainder clipped
    // (x advanced past the frameBuffer).
    {
        std::string big(1025, 'A');
        g_frameBuffer.width = 100000;
        g_log.clear();
        CHECK(RtCharsetPrintBuffered(&g_charSet, big.c_str(), 0, 0,
                                     1) == &g_charSet);
        CHECK(LogCount("render:3:4096:6144") == 1);
        CHECK(_rtgBuffer.numChars == 1);
        Flush();
        g_frameBuffer.width = 100;
    }
    FreeBuffer();

    // Immediate print: allocates, renders, frees indices
    // then vertices. hideSpace=0 sets the space static.
    g_log.clear();
    CHECK(RtCharsetPrint(&g_charSet, "AB", 0, 0) == &g_charSet);
    CHECK(LogCount("malloc:224") == 1); // 2*4 verts * 0x1C
    CHECK(LogCount("malloc:24") == 1);  // 2*6 indices * 2
    CHECK(LogCount("render:3:8:12") == 1);
    CHECK(LogCount("free:ptr") == 2);
    CHECK(g_verts.size() == 8 && g_indices.size() == 12);
    // Empty string returns the charset, no allocation.
    g_log.clear();
    CHECK(RtCharsetPrint(&g_charSet, "", 0, 0) == &g_charSet);
    CHECK(g_log.empty());
    // Nothing drawn: nullptr, no error, still frees.
    g_log.clear();
    CHECK(RtCharsetPrint(&g_charSet, "A", 1000, 0) == nullptr);
    CHECK(LogCount("error") == 0);
    CHECK(LogCount("free:ptr") == 2);
    // Allocation failure: error 0x80000013 with total bytes,
    // the successful half freed.
    g_failMallocSize = 24; // indices fail
    g_log.clear();
    CHECK(RtCharsetPrint(&g_charSet, "AB", 0, 0) == nullptr);
    CHECK(g_errorCode == (int32)0x80000013);
    CHECK(g_errorArg == 224 + 24);
    CHECK(g_lastError.pluginID == 0 &&
          g_lastError.errorCode == (int32)0x80000013);
    CHECK(LogCount("free:ptr") == 1);
    g_failMallocSize = 224; // vertices fail
    g_log.clear();
    CHECK(RtCharsetPrint(&g_charSet, "AB", 0, 0) == nullptr);
    CHECK(LogCount("free:ptr") == 1);
    g_failMallocSize = ~uint64(0);

    // Space quirk: after RtCharsetPrint (hideSpace=0), a
    // hideSpace=1 buffered print draws the space glyph.
    ResetBuffer();
    CHECK(RtCharsetPrintBuffered(&g_charSet, "A A", 0, 0, 1) ==
          &g_charSet);
    CHECK(_rtgBuffer.numChars == 3);
    Flush();
    FreeBuffer();

    if (g_failures == 0)
        std::printf("test_chr_print: all checks passed\n");
    return g_failures ? 1 : 0;
}
