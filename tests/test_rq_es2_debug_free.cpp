// Host tests for RQES2Debug free functions (reversed, not
// device-verified). glGetError (PLT import) and
// OS_DebugBreak (0x31B438, unreversed) are stubbed strong.
// The error path traps after OS_DebugBreak, so it runs in
// a forked child and is checked via pipe + waitpid. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs.

#include "../source/game/Renderer/RQES2DebugFree.h"

#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <csignal>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

// ---- strong stubs for unreversed externals ----------------------
static uint32 g_glError;
static int g_glGetErrorCalls;
extern "C" uint32 glGetError() {
    g_glGetErrorCalls++;
    return g_glError;
}
static int g_debugBreaks;
static int g_pipeWrite = -1;
void StubDebugBreak() asm("_Z13OS_DebugBreakv");
void StubDebugBreak() {
    g_debugBreaks++;
    if (g_pipeWrite >= 0) {
        char byte = 'B';
        ssize_t written = ::write(g_pipeWrite, &byte, 1);
        (void)written;
    }
}

int main() {
    // ---- GetGLErrorString: every named code ---------------------
    CHECK(std::strcmp(GetGLErrorString(0), "GL_NO_ERROR") == 0);
    CHECK(std::strcmp(GetGLErrorString(0x500),
                      "GL_INVALID_ENUM") == 0);
    CHECK(std::strcmp(GetGLErrorString(0x501),
                      "GL_INVALID_VALUE") == 0);
    CHECK(std::strcmp(GetGLErrorString(0x502),
                      "GL_INVALID_OPERATION") == 0);
    CHECK(std::strcmp(GetGLErrorString(0x505),
                      "GL_OUT_OF_MEMORY") == 0);

    // ---- ...and everything else is UNKNOWN (quirk kept) ---------
    for (uint32 code : {1u, 0x4FFu, 0x503u, 0x504u, 0x506u,
                        0x507u, 0xFFFFFFFFu})
        CHECK(std::strcmp(GetGLErrorString(code), "UNKNOWN") == 0);

    // ---- RQ_CheckError: no GL error -> plain return -------------
    g_glError = 0;
    g_glGetErrorCalls = 0;
    g_debugBreaks = 0;
    RQ_CheckError("file.cpp", "func", 42);
    RQ_CheckError(nullptr, nullptr, -1); // arguments unused
    CHECK(g_glGetErrorCalls == 2);
    CHECK(g_debugBreaks == 0);

    // ---- RQ_CheckError: GL error -> DebugBreak, then trap -------
    int pipeFds[2];
    CHECK(::pipe(pipeFds) == 0);
    std::fflush(nullptr);
    pid_t child = ::fork();
    CHECK(child >= 0);
    if (child == 0) {
        ::close(pipeFds[0]);
        g_pipeWrite = pipeFds[1];
        g_glError = 0x502;
        RQ_CheckError("file.cpp", "func", 42);
        ::_exit(0); // reached only if the trap is missing
    }
    ::close(pipeFds[1]);
    char byte = 0;
    ssize_t readBytes = ::read(pipeFds[0], &byte, 1);
    ::close(pipeFds[0]);
    int status = 0;
    CHECK(::waitpid(child, &status, 0) == child);
    CHECK(readBytes == 1 && byte == 'B'); // OS_DebugBreak ran
    CHECK(WIFSIGNALED(status));           // then it trapped
    if (WIFSIGNALED(status))
        CHECK(WTERMSIG(status) == SIGTRAP ||
              WTERMSIG(status) == SIGILL); // brk #1 / ud2

    if (failures == 0)
        std::printf("test_rq_es2_debug_free: all checks passed\n");
    return failures ? 1 : 0;
}
