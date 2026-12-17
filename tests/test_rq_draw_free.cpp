// Host tests for RQDrawFree (reversed, not
// device-verified). Already-reversed RenderQueue symbols
// are stubbed weak up front so the real out-of-line
// definitions win when linked; unreversed externals (OS
// mutex) and renderQueue are strong here. No libc/libm/
// std::/new/delete/vtable/typeinfo stubs. RQShader is
// incomplete in RQDrawFree.h, so the fake shader carries a
// hand-built vtable whose slot 6 is Select (TERAMATI);
// every other slot records a wrong-slot call.

#undef NDEBUG
#include "../source/game/Renderer/RQDrawFree.h"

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

// ---- reversed RenderQueue symbols (weak stubs, up front) ----------
static int g_process, g_flush;
__attribute__((weak)) bool RenderQueue::Process() {
    g_process++;
    return true;
}
__attribute__((weak)) void RenderQueue::Flush() { g_flush++; }

// ---- globals (strong) ---------------------------------------------
RenderQueue* renderQueue;

// ---- unreversed externals (strong recording stubs) ----------------
static int g_mutexObtain, g_mutexRelease;
static void* g_mutexArg;
void StubMutexObtain(void*) asm("_Z14OS_MutexObtainPv");
void StubMutexObtain(void* m) {
    g_mutexObtain++;
    g_mutexArg = m;
}
void StubMutexRelease(void*) asm("_Z15OS_MutexReleasePv");
void StubMutexRelease(void*) { g_mutexRelease++; }

// ---- fake RenderQueue ---------------------------------------------
alignas(16) static char g_queue[sizeof(RenderQueue)];
alignas(16) static char g_queueData[0x1000];

static RenderQueue* Queue() {
    return reinterpret_cast<RenderQueue*>(g_queue);
}

// ---- fake RQShader (hand-built vtable, Select = slot 6) -----------
static int g_select, g_wrongSlot;
static void* g_selectThis;
static int g_selectQueueBytes;
static int32 g_selectCurCommand;
static void FakeSelect(RQShader* self) {
    g_select++;
    g_selectThis = self;
    g_selectQueueBytes =
        (int)(Queue()->mainWorkPointer - g_queueData);
    g_selectCurCommand = Queue()->curQueueingCommand;
}
static void FakeWrongSlot(RQShader*) { g_wrongSlot++; }
static void* g_vtable[7] = {
    (void*)&FakeWrongSlot, (void*)&FakeWrongSlot,
    (void*)&FakeWrongSlot, (void*)&FakeWrongSlot,
    (void*)&FakeWrongSlot, (void*)&FakeWrongSlot,
    (void*)&FakeSelect,
};
struct FakeShader {
    void** vptr;
};
static FakeShader g_fake{g_vtable};
static RQShader* Shader() {
    return reinterpret_cast<RQShader*>(&g_fake);
}

static void ResetQueue() {
    std::memset(g_queue, 0, sizeof(g_queue));
    std::memset(g_queueData, 0x5A, sizeof(g_queueData));
    renderQueue = Queue();
    Queue()->queueStart = g_queueData;
    Queue()->queueEnd = g_queueData + sizeof(g_queueData);
    Queue()->mainPointer = g_queueData;
    Queue()->mainWorkPointer = g_queueData;
    Queue()->curQueueingCommand = (RQCommand)99;
    g_mutexObtain = g_mutexRelease = 0;
    g_mutexArg = nullptr;
    g_process = g_flush = 0;
    g_select = g_wrongSlot = 0;
    g_selectThis = nullptr;
    g_selectQueueBytes = -1;
    g_selectCurCommand = -1;
}

static uint32 QueueU32(int off) {
    uint32 v;
    std::memcpy(&v, g_queueData + off, 4);
    return v;
}
static void* QueuePtr(int off) {
    void* v;
    std::memcpy(&v, g_queueData + off, sizeof(v));
    return v;
}
static int QueueBytes() {
    return (int)(Queue()->mainPointer - g_queueData);
}

int main() {
    // ---- Indexed: Select first, then {14, mode, count, offset} --
    ResetQueue();
    RQDrawIndexed(Shader(), (RQDrawMode)2, 0x1234, (void*)0x40);
    CHECK(g_select == 1 && g_wrongSlot == 0);
    CHECK(g_selectThis == (void*)Shader());
    CHECK(g_selectQueueBytes == 0);     // Select before enqueue
    CHECK(g_selectCurCommand == 99);    // curQueueing untouched yet
    CHECK(QueueU32(0) == 14 && QueueU32(4) == 2);
    CHECK(QueueU32(8) == 0x1234);
    CHECK(QueuePtr(12) == (void*)0x40);
    CHECK(QueueBytes() == 20);
    CHECK(Queue()->mainWorkPointer == g_queueData + 20);
    CHECK(Queue()->curQueueingCommand == rqDrawIndexed);
    CHECK(g_process == 1 && g_flush == 0);
    CHECK(g_mutexObtain == 0 && g_mutexRelease == 0);

    // Values queued as-is: negative mode, zero count, null offset.
    ResetQueue();
    RQDrawIndexed(Shader(), (RQDrawMode)-3, 0, nullptr);
    CHECK(QueueU32(0) == 14 && (int32)QueueU32(4) == -3);
    CHECK(QueueU32(8) == 0 && QueuePtr(12) == nullptr);
    CHECK(QueueBytes() == 20 && g_process == 1);

    // ---- NonIndexed: {15, mode, first, count}, appends ----------
    ResetQueue();
    RQDrawNonIndexed(Shader(), (RQDrawMode)5, 7, 9);
    CHECK(g_select == 1 && g_wrongSlot == 0);
    CHECK(QueueU32(0) == 15 && QueueU32(4) == 5);
    CHECK(QueueU32(8) == 7 && QueueU32(12) == 9);
    CHECK(QueueBytes() == 16);
    CHECK(Queue()->curQueueingCommand == rqDrawNonIndexed);
    CHECK(g_process == 1 && g_flush == 0);
    RQDrawNonIndexed(Shader(), (RQDrawMode)0, 0, 0);
    CHECK(g_select == 2 && QueueU32(16) == 15);
    CHECK(QueueBytes() == 32 && g_process == 2);

    // ---- Mutex + multiThread: obtain/release, no Process --------
    ResetQueue();
    static int mutexSentinel;
    Queue()->useMutex = true;
    Queue()->commandMutex = &mutexSentinel;
    Queue()->multiThread = true;
    RQDrawIndexed(Shader(), (RQDrawMode)1, 3, (void*)0x10);
    CHECK(g_mutexObtain == 1 && g_mutexRelease == 1);
    CHECK(g_mutexArg == (void*)&mutexSentinel);
    CHECK(g_process == 0 && g_flush == 0);
    CHECK(QueueBytes() == 20);

    // ---- Flush threshold: mainPointer + 0x400 > queueEnd ---------
    ResetQueue();
    Queue()->queueEnd = g_queueData + 20 + 0x400; // exactly: no flush
    RQDrawIndexed(Shader(), (RQDrawMode)0, 3, nullptr);
    CHECK(g_process == 1 && g_flush == 0);
    ResetQueue();
    Queue()->queueEnd = g_queueData + 20 + 0x400 - 1; // past: flush
    RQDrawIndexed(Shader(), (RQDrawMode)0, 3, nullptr);
    CHECK(g_process == 1 && g_flush == 1);
    CHECK(QueueBytes() == 20); // payload still written (quirk)

    // ---- Pre-existing uncommitted bytes join the delta ----------
    ResetQueue();
    Queue()->mainWorkPointer = g_queueData + 8;
    RQDrawNonIndexed(Shader(), (RQDrawMode)4, 1, 2);
    CHECK(QueueU32(8) == 15 && QueueU32(20) == 2);
    CHECK(QueueBytes() == 24);
    CHECK(Queue()->mainWorkPointer == g_queueData + 24);

    if (failures == 0)
        std::printf("test_rq_draw_free: all checks passed\n");
    return failures ? 1 : 0;
}
