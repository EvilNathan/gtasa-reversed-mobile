// Host tests for ImplShader (reversed, not
// device-verified).
// Build: g++ -std=c++17 -O2 tests/test_impl_shader.cpp
//            source/game/Renderer/ImplShader.cpp
// EmuShader ctor/dtor/Select + ShaderCloset,
// InitShaderCache, RQShader::BuildSource, the emu_gl*
// entry points and RenderQueue::Process/Flush are already
// reversed externals, so their recording fakes here are
// weak: the real definitions win when linked (and the
// recorded-call checks then need the real TUs' own tests).
// emu_InternalBlendEnabled / renderQueue / OS_Mutex* are
// unreversed, so they get strong definitions. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs.
#undef NDEBUG
#include "../source/game/Renderer/ImplShader.h"
#include "../source/game/Renderer/EmuImmRendering.h"
#include "../source/game/Renderer/RQShader.h" // BuildSource asm label

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

// ---- strong definitions of unreversed externals ------------
bool emu_InternalBlendEnabled asm("emu_InternalBlendEnabled");
void* renderQueue asm("renderQueue");
static int g_mutexObtain, g_mutexRelease;
static void* g_mutexArg;
void StubMutexObtain(void* m) asm("_Z14OS_MutexObtainPv");
void StubMutexObtain(void* m) {
    g_mutexObtain++;
    g_mutexArg = m;
}
void StubMutexRelease(void* m) asm("_Z15OS_MutexReleasePv");
void StubMutexRelease(void* m) {
    g_mutexRelease++;
    g_mutexArg = m;
}

// ---- weak recording fakes for reversed externals -----------
static std::vector<uint32> g_ctorFlags, g_deletedFlags;
static std::vector<void*> g_deletedShaders;
static std::vector<std::pair<uint32, bool>> g_selects;
__attribute__((weak)) EmuShader::EmuShader(uint32 flags)
    : shader(reinterpret_cast<RQShader*>(
          static_cast<uintptr_t>(flags))),
      ownsShader(false), programFlags(flags), pCodeHash(0),
      vCodeHash(0), nextShader(nullptr) {
    g_ctorFlags.push_back(flags);
}
__attribute__((weak)) void RQDeleteShader(RQShader* shader) {
    g_deletedShaders.push_back(shader);
}
__attribute__((weak)) EmuShader::~EmuShader() {
    g_deletedFlags.push_back(programFlags);
}
__attribute__((weak)) void EmuShader::Select(bool force) {
    g_selects.push_back({programFlags, force});
}
__attribute__((weak)) EmuShader* EmuShader::ShaderCloset[256];

static int g_initCache;
__attribute__((weak)) void InitShaderCache() { g_initCache++; }

static uint32 g_buildFlags;
static int g_buildCalls;
__attribute__((weak)) bool
RQShaderBuildSource(uint32 flags, const char** pixel,
                    const char** vertex) {
    g_buildFlags = flags;
    g_buildCalls++;
    *pixel = "PIXEL_SRC";
    *vertex = "VERTEX_SRC";
    return true;
}

struct GlCall {
    std::string name;
    float a, b, c;
};
static std::vector<GlCall> g_gl;
__attribute__((weak)) void emu_glBegin(GLenum mode) {
    g_gl.push_back({"begin", (float)mode, 0, 0});
}
__attribute__((weak)) void emu_glVertex3f(float x, float y,
                                          float z) {
    g_gl.push_back({"vertex", x, y, z});
}
__attribute__((weak)) void emu_glTexCoord2f(float s, float t) {
    g_gl.push_back({"tex", s, t, 0});
}
__attribute__((weak)) void emu_glEndInternal() {
    g_gl.push_back({"end", 0, 0, 0});
}

static int g_process, g_flush;
__attribute__((weak)) void RenderQueue::Process() {
    g_process++;
}
__attribute__((weak)) void RenderQueue::Flush() { g_flush++; }

// ---- fake render queue (offsets TERAMATI) -------------------
alignas(16) static char g_queueMem[0x430];
static char g_queueBuf[0x1000];
template <typename T> static T& QField(int off) {
    return *reinterpret_cast<T*>(g_queueMem + off);
}
static std::vector<int32> QueuedWords() {
    std::vector<int32> out;
    char* end = QField<char*>(0x420);
    for (char* p = g_queueBuf; p < end; p += 4)
        out.push_back(*reinterpret_cast<int32*>(p));
    return out;
}

static void Reset() {
    std::memset(EmuShader::ShaderCloset, 0,
                sizeof(EmuShader::ShaderCloset));
    curAssignedShader = nullptr;
    ShaderClosetInitialized = false;
    emu_InternalBlendEnabled = false;
    g_ctorFlags.clear();
    g_deletedFlags.clear();
    g_deletedShaders.clear();
    g_selects.clear();
    g_gl.clear();
    g_initCache = g_buildCalls = 0;
    g_process = g_flush = g_mutexObtain = g_mutexRelease = 0;
    std::memset(g_queueMem, 0, sizeof(g_queueMem));
    std::memset(g_queueBuf, 0, sizeof(g_queueBuf));
    QField<char*>(0x400) = g_queueBuf + sizeof(g_queueBuf);
    QField<char*>(0x418) = g_queueBuf;
    QField<char*>(0x420) = g_queueBuf;
    renderQueue = g_queueMem;
}

static void CheckDraw(int at) {
    // One triangle-strip draw: begin(5), 3 vertex/tex pairs,
    // end. Vertices (-1,0,0) (1,0,0) (-1,0,0); texcoords
    // (0,1) (1,1) (0,0).
    CHECK(g_gl[at].name == "begin" && g_gl[at].a == 5.0f);
    CHECK(g_gl[at + 1].name == "vertex" && g_gl[at + 1].a == -1.0f &&
          g_gl[at + 1].b == 0.0f && g_gl[at + 1].c == 0.0f);
    CHECK(g_gl[at + 2].name == "tex" && g_gl[at + 2].a == 0.0f &&
          g_gl[at + 2].b == 1.0f);
    CHECK(g_gl[at + 3].name == "vertex" && g_gl[at + 3].a == 1.0f);
    CHECK(g_gl[at + 4].name == "tex" && g_gl[at + 4].a == 1.0f &&
          g_gl[at + 4].b == 1.0f);
    CHECK(g_gl[at + 5].name == "vertex" && g_gl[at + 5].a == -1.0f);
    CHECK(g_gl[at + 6].name == "tex" && g_gl[at + 6].a == 0.0f &&
          g_gl[at + 6].b == 0.0f);
    CHECK(g_gl[at + 7].name == "end");
}

int main() {
    // InitializeShaderCloset: memset, clear assigned, set
    // flag, InitShaderCache. Existing nodes leak (not
    // deleted): quirk.
    Reset();
    EmuShader* stray = new EmuShader(0x11);
    EmuShader::ShaderCloset[0x11] = stray;
    curAssignedShader = stray;
    g_ctorFlags.clear();
    InitializeShaderCloset();
    CHECK(EmuShader::ShaderCloset[0x11] == nullptr);
    CHECK(curAssignedShader == nullptr);
    CHECK(ShaderClosetInitialized);
    CHECK(g_initCache == 1);
    CHECK(g_deletedFlags.empty());
    delete stray;

    // GetCurSource with nothing assigned: "N/A" both, no
    // BuildSource call.
    Reset();
    char p[64] = "x", v[64] = "y";
    emu_ShaderGetCurSource(p, v);
    CHECK(std::strcmp(p, "N/A") == 0);
    CHECK(std::strcmp(v, "N/A") == 0);
    CHECK(g_buildCalls == 0);

    // GetCurSource assigned: BuildSource(flags), pixel to
    // pSource, vertex to vSource.
    EmuShader assigned(0x1234);
    curAssignedShader = &assigned;
    emu_ShaderGetCurSource(p, v);
    CHECK(g_buildCalls == 1 && g_buildFlags == 0x1234);
    CHECK(std::strcmp(p, "PIXEL_SRC") == 0);
    CHECK(std::strcmp(v, "VERTEX_SRC") == 0);
    curAssignedShader = nullptr;

    // GetList empty: count 0, malloc(0) result freed.
    Reset();
    uint32 count = 999;
    uint32* list = emu_ShaderListGetList(&count);
    CHECK(count == 0);
    std::free(list);

    // GetList: bucket order, head-first within a bucket.
    EmuShader a(0x102), b(0x202), c(0x101);
    a.nextShader = &b;
    EmuShader::ShaderCloset[2] = &a;
    EmuShader::ShaderCloset[1] = &c;
    list = emu_ShaderListGetList(&count);
    CHECK(count == 3);
    CHECK(list[0] == 0x101 && list[1] == 0x102 &&
          list[2] == 0x202);
    std::free(list);
    a.nextShader = nullptr;

    // ListCompile one new flag, blend initially off, closet
    // uninitialised: init runs, ctor+insert+Select(true),
    // j=0 no queue (blend already off), j=1 enable +
    // blend-func(4,5), j=2 blend-func(1,1), 3 draws, tail
    // disable. Blend ends off.
    Reset();
    uint32 buf1[] = {0x2A};
    emu_ShaderListCompile(buf1, 1);
    CHECK(ShaderClosetInitialized && g_initCache == 1);
    CHECK(g_ctorFlags.size() == 1 && g_ctorFlags[0] == 0x2A);
    CHECK(EmuShader::ShaderCloset[0x2A] != nullptr);
    CHECK(EmuShader::ShaderCloset[0x2A]->programFlags == 0x2A);
    CHECK(g_selects.size() == 1 && g_selects[0].first == 0x2A &&
          g_selects[0].second);
    CHECK(g_gl.size() == 24);
    CheckDraw(0);
    CheckDraw(8);
    CheckDraw(16);
    CHECK(QueuedWords() ==
          std::vector<int32>({34, 1, 35, 4, 5, 35, 1, 1, 34, 0}));
    CHECK(QField<int32>(0x428) == 34); // last opcode mirror
    CHECK(g_process == 4 && g_flush == 0);
    CHECK(!emu_InternalBlendEnabled);

    // Same flag again (now present), blend initially on:
    // skipped entirely, but the tail still queues
    // blend-func(4,5). No ctor/Select/draw.
    g_ctorFlags.clear();
    g_selects.clear();
    g_gl.clear();
    QField<char*>(0x418) = QField<char*>(0x420) = g_queueBuf;
    g_process = 0;
    emu_InternalBlendEnabled = true;
    emu_ShaderListCompile(buf1, 1);
    CHECK(g_ctorFlags.empty() && g_selects.empty());
    CHECK(g_gl.empty());
    CHECK(QueuedWords() == std::vector<int32>({35, 4, 5}));
    CHECK(g_process == 1);
    CHECK(emu_InternalBlendEnabled);
    CHECK(g_initCache == 1); // already initialised

    // count == 0, blend off: nothing queued. Blend on:
    // only the tail blend-func(4,5).
    Reset();
    ShaderClosetInitialized = true;
    emu_ShaderListCompile(buf1, 0);
    CHECK(QueuedWords().empty() && g_gl.empty());
    emu_InternalBlendEnabled = true;
    emu_ShaderListCompile(buf1, 0);
    CHECK(QueuedWords() == std::vector<int32>({35, 4, 5}));
    CHECK(emu_InternalBlendEnabled);

    // Two new flags sharing a bucket: second becomes head,
    // both drawn; blend initially on: j=0 disables, j=1
    // re-enables + blend-func(4,5), j=2 blend-func(1,1)
    // per shader, tail blend-func(4,5) only.
    Reset();
    ShaderClosetInitialized = true;
    emu_InternalBlendEnabled = true;
    uint32 buf2[] = {0x105, 0x205};
    emu_ShaderListCompile(buf2, 2);
    CHECK(g_ctorFlags.size() == 2);
    CHECK(EmuShader::ShaderCloset[5]->programFlags == 0x205);
    CHECK(EmuShader::ShaderCloset[5]->nextShader->programFlags ==
          0x105);
    CHECK(g_gl.size() == 48);
    CHECK(QueuedWords() ==
          std::vector<int32>({34, 0, 34, 1, 35, 4, 5, 35, 1, 1,
                              34, 0, 34, 1, 35, 4, 5, 35, 1, 1,
                              35, 4, 5}));
    CHECK(emu_InternalBlendEnabled);

    // Mutex + multiThread + flush path of the queue push:
    // useMutex on, multiThread on (no Process), end pointer
    // close (Flush). One tail blend-func command.
    Reset();
    ShaderClosetInitialized = true;
    emu_InternalBlendEnabled = true;
    QField<uint8>(0x3E8) = 1;
    QField<uint8>(0x3E9) = 1;
    QField<void*>(0x3F0) = (void*)0x1234;
    QField<char*>(0x400) = g_queueBuf + 0x100;
    emu_ShaderListCompile(buf1, 0);
    CHECK(g_mutexObtain == 1 && g_mutexRelease == 1);
    CHECK(g_mutexArg == (void*)0x1234);
    CHECK(g_process == 0 && g_flush == 1);
    CHECK(QField<char*>(0x418) == g_queueBuf + 12);

    // Shutdown: deletes every node, nulls buckets, leaves
    // curAssignedShader / ShaderClosetInitialized alone
    // (quirk).
    Reset();
    ShaderClosetInitialized = true;
    uint32 buf3[] = {0x301, 0x101, 0x102};
    emu_ShaderListCompile(buf3, 3);
    EmuShader* head = EmuShader::ShaderCloset[1];
    curAssignedShader = head;
    g_deletedFlags.clear();
    g_deletedShaders.clear();
    emu_ShutdownShaders();
    CHECK(EmuShader::ShaderCloset[1] == nullptr);
    CHECK(EmuShader::ShaderCloset[2] == nullptr);
    // Original inlines the destructor: RQDeleteShader
    // for each node, then operator delete. The
    // out-of-line EmuShader destructor is not called.
    CHECK(g_deletedFlags.empty());
    CHECK(g_deletedShaders.size() == 3);
    // Bucket 1 head-first (0x101 then 0x301), then bucket 2.
    CHECK(g_deletedShaders[0] ==
              reinterpret_cast<void*>(static_cast<uintptr_t>(0x101)) &&
          g_deletedShaders[1] ==
              reinterpret_cast<void*>(static_cast<uintptr_t>(0x301)) &&
          g_deletedShaders[2] ==
              reinterpret_cast<void*>(static_cast<uintptr_t>(0x102)));
    CHECK(curAssignedShader == head); // dangling: quirk
    CHECK(ShaderClosetInitialized);

    // Shutdown on an empty closet is a no-op.
    Reset();
    emu_ShutdownShaders();
    CHECK(g_deletedFlags.empty());
    CHECK(g_deletedShaders.empty());

    if (failures == 0)
        std::printf("test_impl_shader: all OK\n");
    return failures ? 1 : 0;
}
