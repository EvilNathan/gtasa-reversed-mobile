// Host tests for RenderQueue (reversed, not
// device-verified). Unreversed externals (the 50
// RQ_Command_* handlers, OS wrapper, IsLowSpecDevice,
// GraphicsThread and the TU globals) are stubbed strong
// here. No libc/libm/std::/new/delete or RenderQueue
// vtable/typeinfo stubs (the class has no vtable).

#include "../source/game/Renderer/RenderQueue.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>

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
RenderQueue* renderQueue;
void* GraphicsThreadHandle;
void* GraphicsFlushSemaphore;
void* GraphicsFinishSemaphore;
bool KillGraphicsThread;

static int g_cmdCalls[50];
static int g_cmdAdvance[50];
void StubCmd0(char*& p)
    asm("_Z31RQ_Command_rqVertexBufferSelectRPc");
void StubCmd0(char*& p) { g_cmdCalls[0]++; p += g_cmdAdvance[0]; }
void StubCmd1(char*& p)
    asm("_Z31RQ_Command_rqVertexBufferCreateRPc");
void StubCmd1(char*& p) { g_cmdCalls[1]++; p += g_cmdAdvance[1]; }
void StubCmd2(char*& p)
    asm("_Z31RQ_Command_rqVertexBufferUpdateRPc");
void StubCmd2(char*& p) { g_cmdCalls[2]++; p += g_cmdAdvance[2]; }
void StubCmd3(char*& p)
    asm("_Z28RQ_Command_rqVertexBufferCPURPc");
void StubCmd3(char*& p) { g_cmdCalls[3]++; p += g_cmdAdvance[3]; }
void StubCmd4(char*& p)
    asm("_Z31RQ_Command_rqVertexBufferDeleteRPc");
void StubCmd4(char*& p) { g_cmdCalls[4]++; p += g_cmdAdvance[4]; }
void StubCmd5(char*& p)
    asm("_Z30RQ_Command_rqIndexBufferSelectRPc");
void StubCmd5(char*& p) { g_cmdCalls[5]++; p += g_cmdAdvance[5]; }
void StubCmd6(char*& p)
    asm("_Z30RQ_Command_rqIndexBufferCreateRPc");
void StubCmd6(char*& p) { g_cmdCalls[6]++; p += g_cmdAdvance[6]; }
void StubCmd7(char*& p)
    asm("_Z30RQ_Command_rqIndexBufferUpdateRPc");
void StubCmd7(char*& p) { g_cmdCalls[7]++; p += g_cmdAdvance[7]; }
void StubCmd8(char*& p)
    asm("_Z27RQ_Command_rqIndexBufferCPURPc");
void StubCmd8(char*& p) { g_cmdCalls[8]++; p += g_cmdAdvance[8]; }
void StubCmd9(char*& p)
    asm("_Z30RQ_Command_rqIndexBufferDeleteRPc");
void StubCmd9(char*& p) { g_cmdCalls[9]++; p += g_cmdAdvance[9]; }
void StubCmd10(char*& p)
    asm("_Z30RQ_Command_rqVertexStateCreateRPc");
void StubCmd10(char*& p) { g_cmdCalls[10]++; p += g_cmdAdvance[10]; }
void StubCmd11(char*& p)
    asm("_Z29RQ_Command_rqVertexStateApplyRPc");
void StubCmd11(char*& p) { g_cmdCalls[11]++; p += g_cmdAdvance[11]; }
void StubCmd12(char*& p)
    asm("_Z30RQ_Command_rqVertexStateDeleteRPc");
void StubCmd12(char*& p) { g_cmdCalls[12]++; p += g_cmdAdvance[12]; }
void StubCmd13(char*& p)
    asm("_Z33RQ_Command_rqSetVertexDescriptionRPc");
void StubCmd13(char*& p) { g_cmdCalls[13]++; p += g_cmdAdvance[13]; }
void StubCmd14(char*& p)
    asm("_Z24RQ_Command_rqDrawIndexedRPc");
void StubCmd14(char*& p) { g_cmdCalls[14]++; p += g_cmdAdvance[14]; }
void StubCmd15(char*& p)
    asm("_Z27RQ_Command_rqDrawNonIndexedRPc");
void StubCmd15(char*& p) { g_cmdCalls[15]++; p += g_cmdAdvance[15]; }
void StubCmd16(char*& p)
    asm("_Z24RQ_Command_rqBuildShaderRPc");
void StubCmd16(char*& p) { g_cmdCalls[16]++; p += g_cmdAdvance[16]; }
void StubCmd17(char*& p)
    asm("_Z25RQ_Command_rqSelectShaderRPc");
void StubCmd17(char*& p) { g_cmdCalls[17]++; p += g_cmdAdvance[17]; }
void StubCmd18(char*& p)
    asm("_Z25RQ_Command_rqDeleteShaderRPc");
void StubCmd18(char*& p) { g_cmdCalls[18]++; p += g_cmdAdvance[18]; }
void StubCmd19(char*& p)
    asm("_Z24RQ_Command_rqInitTextureRPc");
void StubCmd19(char*& p) { g_cmdCalls[19]++; p += g_cmdAdvance[19]; }
void StubCmd20(char*& p)
    asm("_Z27RQ_Command_rqTextureMipModeRPc");
void StubCmd20(char*& p) { g_cmdCalls[20]++; p += g_cmdAdvance[20]; }
void StubCmd21(char*& p)
    asm("_Z24RQ_Command_rqTextureWrapRPc");
void StubCmd21(char*& p) { g_cmdCalls[21]++; p += g_cmdAdvance[21]; }
void StubCmd22(char*& p)
    asm("_Z23RQ_Command_rqTextureMipRPc");
void StubCmd22(char*& p) { g_cmdCalls[22]++; p += g_cmdAdvance[22]; }
void StubCmd23(char*& p)
    asm("_Z25RQ_Command_rqTextureAnisoRPc");
void StubCmd23(char*& p) { g_cmdCalls[23]++; p += g_cmdAdvance[23]; }
void StubCmd24(char*& p)
    asm("_Z26RQ_Command_rqSelectTextureRPc");
void StubCmd24(char*& p) { g_cmdCalls[24]++; p += g_cmdAdvance[24]; }
void StubCmd25(char*& p)
    asm("_Z26RQ_Command_rqDeleteTextureRPc");
void StubCmd25(char*& p) { g_cmdCalls[25]++; p += g_cmdAdvance[25]; }
void StubCmd26(char*& p)
    asm("_Z25RQ_Command_rqTargetCreateRPc");
void StubCmd26(char*& p) { g_cmdCalls[26]++; p += g_cmdAdvance[26]; }
void StubCmd27(char*& p)
    asm("_Z25RQ_Command_rqTargetSelectRPc");
void StubCmd27(char*& p) { g_cmdCalls[27]++; p += g_cmdAdvance[27]; }
void StubCmd28(char*& p)
    asm("_Z25RQ_Command_rqTargetDeleteRPc");
void StubCmd28(char*& p) { g_cmdCalls[28]++; p += g_cmdAdvance[28]; }
void StubCmd29(char*& p)
    asm("_Z27RQ_Command_rqTargetViewportRPc");
void StubCmd29(char*& p) { g_cmdCalls[29]++; p += g_cmdAdvance[29]; }
void StubCmd30(char*& p)
    asm("_Z24RQ_Command_rqTargetClearRPc");
void StubCmd30(char*& p) { g_cmdCalls[30]++; p += g_cmdAdvance[30]; }
void StubCmd31(char*& p)
    asm("_Z26RQ_Command_rqTargetScissorRPc");
void StubCmd31(char*& p) { g_cmdCalls[31]++; p += g_cmdAdvance[31]; }
void StubCmd32(char*& p)
    asm("_Z28RQ_Command_rqEnableDepthReadRPc");
void StubCmd32(char*& p) { g_cmdCalls[32]++; p += g_cmdAdvance[32]; }
void StubCmd33(char*& p)
    asm("_Z29RQ_Command_rqEnableDepthWriteRPc");
void StubCmd33(char*& p) { g_cmdCalls[33]++; p += g_cmdAdvance[33]; }
void StubCmd34(char*& p)
    asm("_Z24RQ_Command_rqEnableBlendRPc");
void StubCmd34(char*& p) { g_cmdCalls[34]++; p += g_cmdAdvance[34]; }
void StubCmd35(char*& p)
    asm("_Z22RQ_Command_rqBlendFuncRPc");
void StubCmd35(char*& p) { g_cmdCalls[35]++; p += g_cmdAdvance[35]; }
void StubCmd36(char*& p)
    asm("_Z22RQ_Command_rqDepthFuncRPc");
void StubCmd36(char*& p) { g_cmdCalls[36]++; p += g_cmdAdvance[36]; }
void StubCmd37(char*& p)
    asm("_Z20RQ_Command_rqSetCullRPc");
void StubCmd37(char*& p) { g_cmdCalls[37]++; p += g_cmdAdvance[37]; }
void StubCmd38(char*& p)
    asm("_Z24RQ_Command_rqDisableCullRPc");
void StubCmd38(char*& p) { g_cmdCalls[38]++; p += g_cmdAdvance[38]; }
void StubCmd39(char*& p)
    asm("_Z25RQ_Command_rqSetAlphaTestRPc");
void StubCmd39(char*& p) { g_cmdCalls[39]++; p += g_cmdAdvance[39]; }
void StubCmd40(char*& p)
    asm("_Z21RQ_Command_rqSetZBiasRPc");
void StubCmd40(char*& p) { g_cmdCalls[40]++; p += g_cmdAdvance[40]; }
void StubCmd41(char*& p)
    asm("_Z28RQ_Command_rqSetWindingOrderRPc");
void StubCmd41(char*& p) { g_cmdCalls[41]++; p += g_cmdAdvance[41]; }
void StubCmd42(char*& p)
    asm("_Z17RQ_Command_rqFreeRPc");
void StubCmd42(char*& p) { g_cmdCalls[42]++; p += g_cmdAdvance[42]; }
void StubCmd43(char*& p)
    asm("_Z17RQ_Command_rqCopyRPc");
void StubCmd43(char*& p) { g_cmdCalls[43]++; p += g_cmdAdvance[43]; }
void StubCmd44(char*& p)
    asm("_Z17RQ_Command_rqInitRPc");
void StubCmd44(char*& p) { g_cmdCalls[44]++; p += g_cmdAdvance[44]; }
void StubCmd45(char*& p)
    asm("_Z23RQ_Command_rqReadPixelsRPc");
void StubCmd45(char*& p) { g_cmdCalls[45]++; p += g_cmdAdvance[45]; }
void StubCmd46(char*& p)
    asm("_Z24RQ_Command_rqSwapBuffersRPc");
void StubCmd46(char*& p) { g_cmdCalls[46]++; p += g_cmdAdvance[46]; }
void StubCmd47(char*& p)
    asm("_Z24RQ_Command_rqDebugMarkerRPc");
void StubCmd47(char*& p) { g_cmdCalls[47]++; p += g_cmdAdvance[47]; }
void StubCmd48(char*& p)
    asm("_Z21RQ_Command_rqShutdownRPc");
void StubCmd48(char*& p) { g_cmdCalls[48]++; p += g_cmdAdvance[48]; }
void StubCmd49(char*& p)
    asm("_Z20RQ_Command_rqCleanupRPc");
void StubCmd49(char*& p) { g_cmdCalls[49]++; p += g_cmdAdvance[49]; }

static int g_mutexCreate, g_mutexObtain, g_mutexRelease;
static const char* g_mutexName;
static void* g_lastMutex;
void* StubMutexCreate(const char* name)
    asm("_Z14OS_MutexCreatePKc");
void* StubMutexCreate(const char* name) {
    g_mutexCreate++;
    g_mutexName = name;
    return reinterpret_cast<void*>(0x1000);
}
void StubMutexObtain(void* m) asm("_Z14OS_MutexObtainPv");
void StubMutexObtain(void* m) { g_mutexObtain++; g_lastMutex = m; }
void StubMutexRelease(void* m) asm("_Z15OS_MutexReleasePv");
void StubMutexRelease(void* m) {
    g_mutexRelease++;
    g_lastMutex = m;
}

static int g_semCreate, g_semWait;
static void* g_lastSemWait;
void* StubSemCreate() asm("_Z18OS_SemaphoreCreatev");
void* StubSemCreate() {
    return reinterpret_cast<void*>(0x2000 + 0x10 * g_semCreate++);
}
void StubSemWait(void* s) asm("_Z16OS_SemaphoreWaitPv");
void StubSemWait(void* s) { g_semWait++; g_lastSemWait = s; }

static int g_unmakeCurrent, g_threadWait, g_threadClose;
static void* g_lastThread;
void StubUnmakeCurrent() asm("_Z22OS_ThreadUnmakeCurrentv");
void StubUnmakeCurrent() { g_unmakeCurrent++; }
void StubThreadWait(void* t) asm("_Z13OS_ThreadWaitPv");
void StubThreadWait(void* t) { g_threadWait++; g_lastThread = t; }
void StubThreadClose(void* t) asm("_Z14OS_ThreadClosePv");
void StubThreadClose(void* t) { g_threadClose++; g_lastThread = t; }

static int g_launch;
static uint32 (*g_launchFunc)(void*);
static void* g_launchArg;
static uint32 g_launchStack;
static const char* g_launchName;
static int32 g_launchA, g_launchPrio;
void* StubThreadLaunch(uint32 (*func)(void*), void* arg,
                       uint32 stackSize, const char* name,
                       int32 a, int32 priority)
    asm("_Z15OS_ThreadLaunchPFjPvES_jPKci16OSThreadPriority");
void* StubThreadLaunch(uint32 (*func)(void*), void* arg,
                       uint32 stackSize, const char* name,
                       int32 a, int32 priority) {
    g_launch++;
    g_launchFunc = func;
    g_launchArg = arg;
    g_launchStack = stackSize;
    g_launchName = name;
    g_launchA = a;
    g_launchPrio = priority;
    return reinterpret_cast<void*>(0x3000);
}

static int g_graphicsThread;
uint32 StubGraphicsThread(void*)
    asm("_Z14GraphicsThreadPv");
uint32 StubGraphicsThread(void*) { g_graphicsThread++; return 0; }

static bool g_lowSpec;
static int g_lowSpecCalls;
bool StubLowSpec() asm("_Z15IsLowSpecDevicev");
bool StubLowSpec() { g_lowSpecCalls++; return g_lowSpec; }

// ---- helpers ----------------------------------------------------
static const int32 kSizes[50] = {
    8, 8, -1, -1, 8, 8, 8, -1, -1, 8, 152, 8, 8, 144, 16, 12,
    28, -1, 8, 8, 12, 16, -1, 12, 12, 8, 8, 8, 8, 16, 28, 16,
    4, 4, 4, 8, 4, 4, 4, 8, 4, 4, 4, 12, 0, 20, 0, 0, 0, 0};
static RQCommandFunction const kCmds[50] = {
    StubCmd0, StubCmd1, StubCmd2, StubCmd3, StubCmd4, StubCmd5,
    StubCmd6, StubCmd7, StubCmd8, StubCmd9, StubCmd10, StubCmd11,
    StubCmd12, StubCmd13, StubCmd14, StubCmd15, StubCmd16, StubCmd17,
    StubCmd18, StubCmd19, StubCmd20, StubCmd21, StubCmd22, StubCmd23,
    StubCmd24, StubCmd25, StubCmd26, StubCmd27, StubCmd28, StubCmd29,
    StubCmd30, StubCmd31, StubCmd32, StubCmd33, StubCmd34, StubCmd35,
    StubCmd36, StubCmd37, StubCmd38, StubCmd39, StubCmd40, StubCmd41,
    StubCmd42, StubCmd43, StubCmd44, StubCmd45, StubCmd46, StubCmd47,
    StubCmd48, StubCmd49};

__attribute__((noinline)) static void DestroyQueue(
    RenderQueue* q) {
    q->~RenderQueue();
}

static void WriteOpcode(char* p, uint32 opcode) {
    std::memcpy(p, &opcode, 4);
}

int main() {
    // Ctor, normal spec: 1 MiB queue, tables, flags.
    g_lowSpec = false;
    {
        RenderQueue q;
        CHECK(q.multiThread && q.useMutex);
        CHECK(!q.flushQueue && !q.finishQueue);
        CHECK(g_mutexCreate == 1);
        CHECK(std::strcmp(g_mutexName, "RenderCommand") == 0);
        CHECK(q.commandMutex ==
              reinterpret_cast<void*>(0x1000));
        CHECK(q.queueStart != nullptr);
        CHECK(q.queueEnd - q.queueStart == 0x100000);
        CHECK(q.renderPointer == q.queueStart);
        CHECK(q.mainPointer == q.queueStart);
        CHECK(q.mainWorkPointer == q.queueStart);
        CHECK(g_lowSpecCalls == 2); // queried twice (quirk)
        for (int i = 0; i < 50; i++) {
            CHECK(q.commands[i] == kCmds[i]);
            CHECK(q.commandSizes[i] == kSizes[i]);
            CHECK(q.commandNames[i] != nullptr &&
                  q.commandNames[i][0] == 'r' &&
                  q.commandNames[i][1] == 'q');
        }
        CHECK(std::strcmp(q.commandNames[0],
                          "rqVertexBufferSelect") == 0);
        CHECK(std::strcmp(q.commandNames[17],
                          "rqSelectShader") == 0);
        CHECK(std::strcmp(q.commandNames[49],
                          "rqCleanup") == 0);
    }
    // Ctor, low spec: 512 KiB queue.
    g_lowSpec = true;
    {
        RenderQueue q;
        CHECK(q.queueEnd - q.queueStart == 0x80000);
    }
    g_lowSpec = false;

    // curQueueingCommand is left uninitialised (quirk).
    {
        alignas(16) static char buf[sizeof(RenderQueue)];
        std::memset(buf, 0xAB, sizeof(buf));
        RenderQueue* q = new (buf) RenderQueue();
        const uint8* cur =
            reinterpret_cast<const uint8*>(&q->curQueueingCommand);
        CHECK(cur[0] == 0xAB && cur[1] == 0xAB &&
              cur[2] == 0xAB && cur[3] == 0xAB);
        // Dtor frees queueStart and nulls queueStart/
        // queueEnd in the original; the null stores are
        // dead-store-eliminated at -O2 (lifetime ended),
        // so only the free is exercised here.
        DestroyQueue(q);
    }

    // ProcessCommand: uint16 opcode, +4 advance, upper
    // bytes ignored, handler advances by reference.
    {
        RenderQueue q;
        char stream[32] = {};
        WriteOpcode(stream, 17 | (0xBEEF << 16));
        g_cmdAdvance[17] = 8;
        char* next = q.ProcessCommand(stream);
        CHECK(g_cmdCalls[17] == 1);
        CHECK(next == stream + 12);
        g_cmdAdvance[17] = 0;
    }

    // Process: empty queue returns false; queued commands
    // drain in order under the mutex; returns true.
    {
        RenderQueue q;
        CHECK(q.Process() == false);
        char* p = q.queueStart;
        WriteOpcode(p, 0);
        WriteOpcode(p + 8, 49);
        g_cmdAdvance[0] = 4;
        g_cmdAdvance[49] = 0;
        q.mainPointer = p + 12;
        q.mainWorkPointer = p + 12;
        int obtain0 = g_mutexObtain, release0 = g_mutexRelease;
        CHECK(q.Process() == true);
        CHECK(g_cmdCalls[0] == 1 && g_cmdCalls[49] == 1);
        CHECK(q.renderPointer == p + 12);
        CHECK(g_mutexObtain > obtain0);
        CHECK(g_mutexObtain == g_mutexRelease);
        CHECK(g_mutexRelease > release0);
        CHECK(g_lastMutex == q.commandMutex);
        CHECK(q.Process() == false);
        g_cmdAdvance[0] = 0;

        // Reset rewinds all three pointers under the mutex.
        obtain0 = g_mutexObtain;
        q.Reset();
        CHECK(q.mainPointer == q.queueStart);
        CHECK(q.mainWorkPointer == q.queueStart);
        CHECK(q.renderPointer == q.queueStart);
        CHECK(g_mutexObtain == obtain0 + 1);
        CHECK(g_mutexObtain == g_mutexRelease);

        // Single-threaded Flush == Reset; Finish is a no-op.
        q.multiThread = false;
        q.mainPointer += 64;
        q.mainWorkPointer += 64;
        q.renderPointer += 32;
        int sem0 = g_semWait;
        q.Flush();
        CHECK(q.mainPointer == q.queueStart);
        CHECK(q.mainWorkPointer == q.queueStart);
        CHECK(q.renderPointer == q.queueStart);
        CHECK(!q.flushQueue);
        q.Finish();
        CHECK(!q.finishQueue);
        CHECK(g_semWait == sem0);

        // Multi-threaded Flush/Finish only flag + wait;
        // pointers are not rewound here.
        q.multiThread = true;
        GraphicsFlushSemaphore = reinterpret_cast<void*>(0x1111);
        GraphicsFinishSemaphore =
            reinterpret_cast<void*>(0x2222);
        q.mainPointer += 64;
        q.Flush();
        CHECK(q.flushQueue);
        CHECK(g_lastSemWait ==
              reinterpret_cast<void*>(0x1111));
        CHECK(q.mainPointer == q.queueStart + 64);
        q.Finish();
        CHECK(q.finishQueue);
        CHECK(g_lastSemWait ==
              reinterpret_cast<void*>(0x2222));
        CHECK(g_semWait == sem0 + 2);

        // useMutex off: Process/Reset take no lock.
        q.useMutex = false;
        q.renderPointer = q.queueStart;
        q.mainPointer = q.queueStart;
        obtain0 = g_mutexObtain;
        CHECK(q.Process() == false);
        q.mainPointer += 16;
        q.Reset();
        CHECK(g_mutexObtain == obtain0);
        CHECK(q.mainPointer == q.queueStart);
    }

    // Initialize (multiThread ctor): semaphores + thread.
    {
        renderQueue = nullptr;
        KillGraphicsThread = false;
        int launch0 = g_launch, sem0 = g_semCreate;
        RenderQueue::Initialize();
        CHECK(renderQueue != nullptr);
        CHECK(g_unmakeCurrent == 1);
        CHECK(g_semCreate == sem0 + 2);
        CHECK(GraphicsFlushSemaphore ==
              reinterpret_cast<void*>(0x2000 + 0x10 * sem0));
        CHECK(GraphicsFinishSemaphore ==
              reinterpret_cast<void*>(0x2000 + 0x10 * (sem0 + 1)));
        CHECK(g_launch == launch0 + 1);
        CHECK(g_launchFunc == &StubGraphicsThread);
        CHECK(g_launchArg == nullptr);
        CHECK(g_launchStack == 2);
        CHECK(std::strcmp(g_launchName, "RenderQueue") == 0);
        CHECK(g_launchA == 0);
        CHECK(g_launchPrio == 3); // OSTP_MAX
        CHECK(GraphicsThreadHandle ==
              reinterpret_cast<void*>(0x3000));
        CHECK(g_graphicsThread == 0); // stub never ran it

        // Kill: flags, waits, closes, frees + deletes
        // without nulling renderQueue (quirk).
        RenderQueue* dead = renderQueue;
        RenderQueue::Kill();
        CHECK(KillGraphicsThread);
        CHECK(g_threadWait == 1 && g_threadClose == 1);
        CHECK(g_lastThread == reinterpret_cast<void*>(0x3000));
        CHECK(GraphicsThreadHandle == nullptr);
        CHECK(renderQueue == dead); // not nulled (quirk)
        renderQueue = nullptr;      // test owns the global
    }

    // Kill, single-threaded: no thread calls.
    {
        renderQueue = new RenderQueue();
        renderQueue->multiThread = false;
        int wait0 = g_threadWait;
        RenderQueue::Kill();
        CHECK(g_threadWait == wait0);
        renderQueue = nullptr;
    }

    if (failures == 0)
        std::printf("test_render_queue: OK\n");
    return failures ? 1 : 0;
}
