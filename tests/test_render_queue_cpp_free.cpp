// Host tests for RenderQueueCppFree (reversed, not
// device-verified). Externals reversed in other TUs
// (RenderQueue::Process/Reset, RQIndexBuffer::SetSafe,
// RQVertexBuffer::SetSafe) are stubbed weak ahead of
// their out-of-line definitions; unreversed externals
// (OS wrapper, TU globals, IsAndroidPaused) are stubbed
// strong. No libc/libm/std::/new/delete or
// vtable/typeinfo stubs.

#include "../source/game/Renderer/RenderQueueCppFree.h"
#include "../source/game/Renderer/RQIndexBuffer.h"
#include "../source/game/Renderer/RQVertexBuffer.h"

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

// ---- event log ---------------------------------------------------
static char g_log[256];
static int g_logLen;
static void Log(char c) {
    g_log[g_logLen++] = c;
    g_log[g_logLen] = '\0';
}
static int g_sleeps[16];
static int g_sleepCount;
static void* g_setValue;
static void* g_posted[4];
static int g_postCount;

// Scripted Process() results, consumed in order; the
// last entry repeats. g_killOnProcess (1-based, 0=never)
// sets KillGraphicsThread inside that Process() call.
static bool g_processResults[8];
static int g_processCount;
static int g_killOnProcess;
static bool g_unpauseOnUnmake;
static bool g_unpauseOnSleep;

// ---- weak stubs for reversed externals ---------------------------
__attribute__((weak)) bool RenderQueue::Process() {
    Log('P');
    int i = g_processCount++;
    if (g_killOnProcess == g_processCount)
        KillGraphicsThread = true;
    return g_processResults[i < 8 ? i : 7];
}
__attribute__((weak)) void RenderQueue::Reset() { Log('R'); }
__attribute__((weak)) void RQIndexBuffer::SetSafe() {
    Log('I');
}
__attribute__((weak)) void RQVertexBuffer::SetSafe() {
    Log('X');
}

// ---- strong stubs for unreversed externals -----------------------
RenderQueue* renderQueue;
void* GraphicsFlushSemaphore;
void* GraphicsFinishSemaphore;
bool KillGraphicsThread;
int32 IsAndroidPaused;

void StubMakeCurrent() asm("_Z20OS_ThreadMakeCurrentv");
void StubMakeCurrent() { Log('M'); }
void StubUnmakeCurrent() asm("_Z22OS_ThreadUnmakeCurrentv");
void StubUnmakeCurrent() {
    Log('U');
    if (g_unpauseOnUnmake)
        IsAndroidPaused = 0;
}
void StubSetValue(void* v) asm("_Z17OS_ThreadSetValuePv");
void StubSetValue(void* v) {
    Log('V');
    g_setValue = v;
}
void StubSleep(int32 v) asm("_Z14OS_ThreadSleepi");
void StubSleep(int32 v) {
    Log('S');
    g_sleeps[g_sleepCount++] = v;
    if (g_unpauseOnSleep)
        IsAndroidPaused = 0;
}
void StubPost(void* sem) asm("_Z16OS_SemaphorePostPv");
void StubPost(void* sem) {
    Log(sem == GraphicsFlushSemaphore ? 'F' : 'N');
    g_posted[g_postCount++] = sem;
}

// ---- fixture ------------------------------------------------------
alignas(RenderQueue) static unsigned char
    g_queueStorage[sizeof(RenderQueue)];

static void ResetFixture() {
    std::memset(g_queueStorage, 0, sizeof(g_queueStorage));
    renderQueue =
        reinterpret_cast<RenderQueue*>(g_queueStorage);
    GraphicsFlushSemaphore = reinterpret_cast<void*>(0x1111);
    GraphicsFinishSemaphore =
        reinterpret_cast<void*>(0x2222);
    KillGraphicsThread = false;
    IsAndroidPaused = 0;
    g_logLen = 0;
    g_log[0] = '\0';
    g_sleepCount = 0;
    g_setValue = nullptr;
    g_postCount = 0;
    std::memset(g_processResults, 0,
                sizeof(g_processResults));
    g_processCount = 0;
    g_killOnProcess = 1;
    g_unpauseOnUnmake = false;
    g_unpauseOnSleep = false;
}

int main() {
    // Kill already set: make, set value, unmake, return 0.
    // The arg is ignored; the value is renderQueue.
    ResetFixture();
    KillGraphicsThread = true;
    CHECK(GraphicsThread(reinterpret_cast<void*>(0x9999)) ==
          0);
    CHECK(std::strcmp(g_log, "MVU") == 0);
    CHECK(g_setValue == renderQueue);
    CHECK(g_processCount == 0);

    // Idle iteration: nothing processed, sleep 30, exit.
    ResetFixture();
    CHECK(GraphicsThread(nullptr) == 0);
    CHECK(std::strcmp(g_log, "MVPSU") == 0);
    CHECK(g_sleepCount == 1 && g_sleeps[0] == 30);

    // Busy iteration: processed, no sleep.
    ResetFixture();
    g_processResults[0] = true;
    CHECK(GraphicsThread(nullptr) == 0);
    CHECK(std::strcmp(g_log, "MVPU") == 0);
    CHECK(g_sleepCount == 0);

    // Two idle iterations before kill.
    ResetFixture();
    g_killOnProcess = 2;
    CHECK(GraphicsThread(nullptr) == 0);
    CHECK(std::strcmp(g_log, "MVPSPSU") == 0);
    CHECK(g_sleepCount == 2 && g_sleeps[0] == 30 &&
          g_sleeps[1] == 30);

    // Flush: second Process, Index then Vertex SetSafe,
    // Reset, clear flag, post flush semaphore. The flush
    // Process() result (true) does not suppress the idle
    // sleep (quirk: only the first Process() counts).
    ResetFixture();
    renderQueue->flushQueue = true;
    g_processResults[1] = true;
    g_killOnProcess = 2;
    CHECK(GraphicsThread(nullptr) == 0);
    CHECK(std::strcmp(g_log, "MVPPIXRFSU") == 0);
    CHECK(!renderQueue->flushQueue);
    CHECK(g_postCount == 1 &&
          g_posted[0] == GraphicsFlushSemaphore);
    CHECK(g_sleepCount == 1 && g_sleeps[0] == 30);

    // Finish only: second Process, clear flag, post
    // finish semaphore, no SetSafe/Reset.
    ResetFixture();
    renderQueue->finishQueue = true;
    g_processResults[0] = true;
    g_killOnProcess = 2;
    CHECK(GraphicsThread(nullptr) == 0);
    CHECK(std::strcmp(g_log, "MVPPNU") == 0);
    CHECK(!renderQueue->finishQueue);
    CHECK(g_postCount == 1 &&
          g_posted[0] == GraphicsFinishSemaphore);
    CHECK(g_sleepCount == 0);

    // Flush and finish in one iteration: three Process()
    // calls, both posts in flush-then-finish order.
    ResetFixture();
    renderQueue->flushQueue = true;
    renderQueue->finishQueue = true;
    g_processResults[0] = true;
    g_killOnProcess = 3;
    CHECK(GraphicsThread(nullptr) == 0);
    CHECK(std::strcmp(g_log, "MVPPIXRFPNU") == 0);
    CHECK(!renderQueue->flushQueue &&
          !renderQueue->finishQueue);
    CHECK(g_postCount == 2 &&
          g_posted[0] == GraphicsFlushSemaphore &&
          g_posted[1] == GraphicsFinishSemaphore);

    // Paused: unmake, sleep 10000 until unpaused, make
    // again, then process. Any nonzero value counts.
    ResetFixture();
    IsAndroidPaused = 2;
    g_unpauseOnSleep = true;
    g_processResults[0] = true;
    CHECK(GraphicsThread(nullptr) == 0);
    CHECK(std::strcmp(g_log, "MVUSMPU") == 0);
    CHECK(g_sleepCount == 1 && g_sleeps[0] == 10000);

    // Pause clears during unmake: the re-check skips the
    // sleep loop, but unmake/make still happen.
    ResetFixture();
    IsAndroidPaused = 1;
    g_unpauseOnUnmake = true;
    g_processResults[0] = true;
    CHECK(GraphicsThread(nullptr) == 0);
    CHECK(std::strcmp(g_log, "MVUMPU") == 0);
    CHECK(g_sleepCount == 0);

    // RQ_CheckThread is a no-op.
    ResetFixture();
    RQ_CheckThread();
    CHECK(g_logLen == 0);

    if (failures == 0)
        std::printf("test_render_queue_cpp_free: OK\n");
    return failures ? 1 : 0;
}
