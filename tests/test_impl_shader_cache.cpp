// Host tests for ImplShaderCache (reversed, not
// device-verified).
// Build: g++ -std=c++17 -O2 tests/test_impl_shader_cache.cpp
//            source/game/Renderer/ImplShaderCache.cpp
// CFileMgr::OpenFile/ReadLine/CloseFile are already
// reversed externals, so their scripted fakes here are
// weak: the real definitions win when linked. sscanf is
// the real libc one. No other stubs.
#undef NDEBUG
#include "../source/game/Renderer/ImplShaderCache.h"

#include "../source/game/Core/FileMgr.h"

#include <cstdio>
#include <cstring>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

// ---- weak fakes for reversed CFileMgr ----------------------
static const char* g_openName;
static const char* g_openMode;
static unsigned long long g_openResult;
static const char* g_lines[16];
static int g_numLines, g_nextLine, g_readSize, g_closes;
static unsigned long long g_closeFile;

__attribute__((weak)) unsigned long long
CFileMgr::OpenFile(const char* name, const char* mode) {
    g_openName = name;
    g_openMode = mode;
    return g_openResult;
}
__attribute__((weak)) bool
CFileMgr::ReadLine(unsigned long long, char* buf, int32 size) {
    g_readSize = size;
    if (g_nextLine >= g_numLines)
        return false;
    std::strncpy(buf, g_lines[g_nextLine++], size - 1);
    buf[size - 1] = '\0';
    return true;
}
__attribute__((weak)) int32
CFileMgr::CloseFile(unsigned long long file) {
    g_closes++;
    g_closeFile = file;
    return 0;
}

static void Reset() {
    std::memset(regShaders, 0, sizeof(regShaders));
    dirtyCache = false;
    curNumShaders = 0;
    g_openName = g_openMode = nullptr;
    g_openResult = 0;
    g_numLines = g_nextLine = g_readSize = g_closes = 0;
    g_closeFile = 0;
}

int main() {
    // Basic insert / duplicate / zero / accessors.
    Reset();
    CHECK(GetRegisteredShaders() == regShaders);
    CHECK(GetRegisteredShaderCount() == 0);
    InternalRegisterShader(0x1A);
    InternalRegisterShader(0x2B);
    CHECK(regShaders[0] == 0x1A && regShaders[1] == 0x2B);
    CHECK(curNumShaders == 2 && GetRegisteredShaderCount() == 2);
    CHECK(dirtyCache);
    dirtyCache = false;
    InternalRegisterShader(0x1A); // duplicate: no-op
    InternalRegisterShader(0);    // empty marker: never inserts
    CHECK(curNumShaders == 2 && !dirtyCache);
    CHECK(regShaders[2] == 0);

    // Quirk: duplicate behind an empty slot inserts again.
    Reset();
    regShaders[0] = 5;
    regShaders[2] = 7;
    curNumShaders = 2;
    InternalRegisterShader(7);
    CHECK(regShaders[1] == 7 && curNumShaders == 3);

    // Full registry silently drops new flags.
    Reset();
    for (uint32 i = 0; i < 1200; i++)
        InternalRegisterShader(i + 1);
    CHECK(curNumShaders == 1200);
    dirtyCache = false;
    InternalRegisterShader(0xDEAD);
    CHECK(curNumShaders == 1200 && !dirtyCache);

    // RegisterShader / UpdateShaderCache are no-ops.
    Reset();
    RegisterShader(0x1234);
    UpdateShaderCache();
    CHECK(curNumShaders == 0 && regShaders[0] == 0);
    CHECK(!dirtyCache);

    // ShaderSort: plain and wrapping subtraction.
    uint32 a = 5, b = 3, z = 0, one = 1, max = 0xFFFFFFFFu;
    CHECK(ShaderSort(&a, &b) == 2);
    CHECK(ShaderSort(&b, &a) == -2);
    CHECK(ShaderSort(&a, &a) == 0);
    CHECK(ShaderSort(&z, &one) == -1);
    CHECK(ShaderSort(&max, &z) == -1); // wraps (quirk)
    CHECK(ShaderSort(&z, &max) == 1);

    // Init: open failure leaves everything untouched.
    Reset();
    dirtyCache = true;
    g_openResult = 0;
    InitShaderCache();
    CHECK(g_openName && std::strcmp(g_openName, "scache.txt") == 0);
    CHECK(g_openMode && std::strcmp(g_openMode, "r") == 0);
    CHECK(g_closes == 0 && dirtyCache && curNumShaders == 0);

    // Init: hex lines, duplicate, bad line, zero line.
    Reset();
    g_openResult = 42;
    const char* lines[] = {"1a\n", "2B", "1a", "zz", "0", ""};
    for (auto l : lines)
        g_lines[g_numLines++] = l;
    InitShaderCache();
    CHECK(g_readSize == 256);
    CHECK(regShaders[0] == 0x1A && regShaders[1] == 0x2B);
    CHECK(regShaders[2] == 0 && curNumShaders == 2);
    CHECK(!dirtyCache); // cleared after close
    CHECK(g_closes == 1 && g_closeFile == 42);

    // Init: empty file still closes and clears dirty.
    Reset();
    g_openResult = 7;
    dirtyCache = true;
    InitShaderCache();
    CHECK(g_closes == 1 && g_closeFile == 7);
    CHECK(!dirtyCache && curNumShaders == 0);

    // Init appends: existing entries/count are kept.
    Reset();
    regShaders[0] = 9;
    curNumShaders = 1;
    g_openResult = 3;
    g_lines[g_numLines++] = "9"; // duplicate of existing
    g_lines[g_numLines++] = "a";
    InitShaderCache();
    CHECK(regShaders[0] == 9 && regShaders[1] == 0xA);
    CHECK(curNumShaders == 2 && !dirtyCache);

    if (failures == 0)
        std::printf("test_impl_shader_cache: all OK\n");
    return failures ? 1 : 0;
}
