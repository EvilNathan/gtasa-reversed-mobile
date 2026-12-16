// Host tests for RQShader::BuildSource (reversed, NOT
// verified on device). The two externals it calls are stubbed
// weak here so the real definitions win when linked:
// BuildPixelSource (0x263618) and BuildVertexSource
// (0x263DBC). No libc/libm/std::/new/delete/vtable/typeinfo
// stubs, and no vptr is asserted.

#undef NDEBUG
#include "../source/game/Renderer/RQShader.h"

#include <cstdio>
#include <cstring>

// ---- weak stubs for the externals -------------------------------
// They record call order/flags and, once the test has captured
// the handed-out buffers, what Reset left behind in them.

static int g_order[8];
static uint32 g_flags[8];
static int g_calls;
static const char* g_pixelBuf;
static const char* g_vertexBuf;
static char g_pixelAtBuild[4];
static char g_vertexAtBuild[4];
static const char** g_outPixel;
static const char** g_outVertex;
static const char* g_outPixelAtBuild;
static const char* g_outVertexAtBuild;

__attribute__((weak)) void BuildPixelSource(uint32 flags) {
    g_order[g_calls] = 1;
    g_flags[g_calls] = flags;
    g_calls++;
    if (g_pixelBuf)
        std::memcpy(g_pixelAtBuild, g_pixelBuf, 4);
    if (g_outPixel)
        g_outPixelAtBuild = *g_outPixel;
}

__attribute__((weak)) void BuildVertexSource(uint32 flags) {
    g_order[g_calls] = 2;
    g_flags[g_calls] = flags;
    g_calls++;
    if (g_vertexBuf)
        std::memcpy(g_vertexAtBuild, g_vertexBuf, 4);
    if (g_outVertex)
        g_outVertexAtBuild = *g_outVertex;
}

// ---- helpers ------------------------------------------------------

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

int main() {
    // First call: pixel built before vertex, flags passed
    // unchanged to both, distinct buffers handed out, always
    // true. Buffers start empty (Reset on zeroed .bss).
    const char* pixel = nullptr;
    const char* vertex = nullptr;
    CHECK(RQShaderBuildSource(0x12345678u, &pixel, &vertex));
    CHECK(g_calls == 2);
    CHECK(g_order[0] == 1 && g_order[1] == 2);
    CHECK(g_flags[0] == 0x12345678u && g_flags[1] == 0x12345678u);
    CHECK(pixel != nullptr && vertex != nullptr);
    CHECK(pixel != vertex);
    CHECK(pixel[0] == '\0' && vertex[0] == '\0');
    g_pixelBuf = pixel;
    g_vertexBuf = vertex;

    // Poison both buffers, including the last byte of the
    // 8193-byte shaderSrc, then call again with sentinel out
    // pointers: Reset clears only byte 0 (stale bytes remain,
    // quirk), and the out pointers are still untouched while
    // the builders run (written afterwards, quirk).
    std::memcpy(const_cast<char*>(pixel), "XYZW", 5);
    std::memcpy(const_cast<char*>(vertex), "1234", 5);
    const_cast<char*>(pixel)[8192] = 'P';
    const_cast<char*>(vertex)[8192] = 'V';
    const char* pixel2 = "sentinel-pixel";
    const char* vertex2 = "sentinel-vertex";
    g_outPixel = &pixel2;
    g_outVertex = &vertex2;
    g_calls = 0;
    CHECK(RQShaderBuildSource(0u, &pixel2, &vertex2));
    CHECK(g_calls == 2);
    CHECK(g_flags[0] == 0u && g_flags[1] == 0u);
    CHECK(g_pixelAtBuild[0] == '\0' && g_pixelAtBuild[1] == 'Y' &&
          g_pixelAtBuild[2] == 'Z' && g_pixelAtBuild[3] == 'W');
    CHECK(g_vertexAtBuild[0] == '\0' && g_vertexAtBuild[1] == '2' &&
          g_vertexAtBuild[2] == '3' && g_vertexAtBuild[3] == '4');
    CHECK(std::strcmp(g_outPixelAtBuild, "sentinel-pixel") == 0);
    CHECK(std::strcmp(g_outVertexAtBuild, "sentinel-vertex") == 0);
    // Same static buffers every call; stale tail untouched.
    CHECK(pixel2 == pixel && vertex2 == vertex);
    CHECK(pixel2[8192] == 'P' && vertex2[8192] == 'V');

    // Same out pointer twice: the vertex store wins (quirk).
    const char* both = nullptr;
    g_outPixel = g_outVertex = nullptr;
    CHECK(RQShaderBuildSource(0xFFFFFFFFu, &both, &both));
    CHECK(both == vertex);
    CHECK(g_flags[g_calls - 2] == 0xFFFFFFFFu &&
          g_flags[g_calls - 1] == 0xFFFFFFFFu);

    if (failures == 0)
        std::printf("test_rq_shader: all checks passed\n");
    return failures != 0;
}
