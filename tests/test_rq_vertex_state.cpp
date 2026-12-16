// Host tests for RQVertexState (reversed, not
// device-verified). Already-reversed RenderQueue symbols
// are stubbed weak up front so the real out-of-line
// definitions win when linked; unreversed externals (OS
// mutex, cachedDescription, the sibling curBuffer statics)
// and renderQueue (weak inert stub in collision_stubs.cpp)
// are strong here. No libc/libm/std::/new/delete/vtable/
// typeinfo stubs, and no vptr assertions.

#undef NDEBUG
#include "../source/game/Renderer/RQVertexState.h"

#include <cstdio>
#include <cstdlib>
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
alignas(8) char g_cachedDescription[0x8C]
    asm("cachedDescription");
void* g_vertexCurBuffer asm("_ZN14RQVertexBuffer9curBufferE");
void* g_indexCurBuffer asm("_ZN13RQIndexBuffer9curBufferE");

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

// ---- fake RenderQueue ----------------------------------------------
alignas(16) static char g_queue[sizeof(RenderQueue)];
alignas(16) static char g_queueData[0x1000];

static RenderQueue* Queue() {
    return reinterpret_cast<RenderQueue*>(g_queue);
}

static void ResetQueue() {
    std::memset(g_queue, 0, sizeof(g_queue));
    std::memset(g_queueData, 0, sizeof(g_queueData));
    renderQueue = Queue();
    Queue()->queueStart = g_queueData;
    Queue()->queueEnd = g_queueData + sizeof(g_queueData);
    Queue()->mainPointer = g_queueData;
    Queue()->mainWorkPointer = g_queueData;
    RQVertexState::curState = nullptr;
    std::memset(g_cachedDescription, 0x5A,
                sizeof(g_cachedDescription));
    g_vertexCurBuffer = (void*)0x1111;
    g_indexCurBuffer = (void*)0x2222;
    g_mutexObtain = g_mutexRelease = 0;
    g_mutexArg = nullptr;
    g_process = g_flush = 0;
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
static uint32 CachedU32(int off) {
    uint32 v;
    std::memcpy(&v, g_cachedDescription + off, 4);
    return v;
}

int main() {
    // ---- Create: payload, desc copy, curState untouched -------
    ResetQueue();
    alignas(8) static char descBytes[0x8C];
    for (int i = 0; i < 0x8C; i++)
        descBytes[i] = (char)(i * 7 + 1);
    RQVertexState* state = RQVertexState::Create(
        (RQVertexBuffer*)0xAAAA, (RQIndexBuffer*)0xBBBB,
        (RQVertexBufferDescription*)descBytes);
    CHECK(state != nullptr);
    CHECK(static_cast<ES2VertexState*>(state)->vaoId == 0);
    CHECK(RQVertexState::curState == nullptr); // quirk
    CHECK(QueueU32(0) == 10 && QueuePtr(4) == state);
    CHECK(QueuePtr(12) == (void*)0xAAAA);
    CHECK(QueuePtr(20) == (void*)0xBBBB);
    // Description copied unaligned at offset 28, exact 0x8C.
    CHECK(std::memcmp(g_queueData + 28, descBytes, 0x8C) == 0);
    CHECK(QueueBytes() == 168);
    CHECK(Queue()->curQueueingCommand == rqVertexStateCreate);
    CHECK(g_process == 1 && g_flush == 0);
    CHECK(g_mutexObtain == 0 && g_mutexRelease == 0);
    CHECK(CachedU32(4) == 0x5A5A5A5A); // caches untouched

    // Null buffers pass through as-is.
    ResetQueue();
    RQVertexState* state2 = RQVertexState::Create(
        nullptr, nullptr,
        (RQVertexBufferDescription*)descBytes);
    CHECK(QueuePtr(4) == state2);
    CHECK(QueuePtr(12) == nullptr && QueuePtr(20) == nullptr);
    CHECK(QueueBytes() == 168);

    // ---- Apply: same state (incl. both null) is a no-op -------
    ResetQueue();
    RQVertexState::Apply(nullptr);
    CHECK(QueueBytes() == 0 && g_process == 0);
    RQVertexState::curState = state;
    RQVertexState::Apply(state);
    CHECK(QueueBytes() == 0 && g_process == 0);
    CHECK(CachedU32(4) == 0x5A5A5A5A);

    // ---- Apply non-null: queue, curState, cache invalidation --
    ResetQueue();
    RQVertexState::Apply(state);
    CHECK(QueueU32(0) == 11 && QueuePtr(4) == state);
    CHECK(QueueBytes() == 12);
    CHECK(Queue()->curQueueingCommand == rqVertexStateApply);
    CHECK(RQVertexState::curState == state);
    CHECK(CachedU32(4) == 0xFFFF);
    CHECK(CachedU32(0) == 0x5A5A5A5A); // only +4 written
    CHECK(CachedU32(8) == 0x5A5A5A5A);
    CHECK(g_vertexCurBuffer == (void*)-1);
    CHECK(g_indexCurBuffer == (void*)-1);
    CHECK(g_process == 1 && g_flush == 0);

    // ---- Apply nullptr: queued, caches NOT invalidated --------
    g_vertexCurBuffer = (void*)0x3333;
    g_indexCurBuffer = (void*)0x4444;
    RQVertexState::Apply(nullptr);
    CHECK(QueueU32(12) == 11 && QueuePtr(16) == nullptr);
    CHECK(QueueBytes() == 24);
    CHECK(RQVertexState::curState == nullptr);
    CHECK(g_vertexCurBuffer == (void*)0x3333); // quirk
    CHECK(g_indexCurBuffer == (void*)0x4444);  // quirk
    CHECK(CachedU32(4) == 0xFFFF);             // left as-is

    // ---- Delete current: Apply(nullptr) then delete -----------
    ResetQueue();
    RQVertexState::curState = state;
    RQVertexState::Delete(state);
    CHECK(QueueU32(0) == 11 && QueuePtr(4) == nullptr);
    CHECK(QueueU32(12) == 12 && QueuePtr(16) == state);
    CHECK(QueueBytes() == 24);
    CHECK(RQVertexState::curState == nullptr);
    CHECK(Queue()->curQueueingCommand == rqVertexStateDelete);
    CHECK(g_process == 2);

    // ---- Delete non-current: only the delete command ----------
    ResetQueue();
    RQVertexState::curState = state;
    RQVertexState::Delete(state2);
    CHECK(QueueU32(0) == 12 && QueuePtr(4) == state2);
    CHECK(QueueBytes() == 12);
    CHECK(RQVertexState::curState == state);

    // ---- Delete nullptr quirks ---------------------------------
    ResetQueue(); // nothing current: delete still queued
    RQVertexState::Delete(nullptr);
    CHECK(QueueU32(0) == 12 && QueuePtr(4) == nullptr);
    CHECK(QueueBytes() == 12 && g_process == 1);
    ResetQueue(); // state current: curState untouched
    RQVertexState::curState = state;
    RQVertexState::Delete(nullptr);
    CHECK(QueueU32(0) == 12 && QueuePtr(4) == nullptr);
    CHECK(RQVertexState::curState == state);

    // ---- Mutex + multiThread commit path -----------------------
    ResetQueue();
    Queue()->useMutex = true;
    Queue()->multiThread = true;
    Queue()->commandMutex = (void*)0x7777;
    RQVertexState::Apply(state);
    CHECK(g_mutexObtain == 1 && g_mutexRelease == 1);
    CHECK(g_mutexArg == (void*)0x7777);
    CHECK(g_process == 0); // multiThread: no Process
    CHECK(QueueBytes() == 12);
    CHECK(RQVertexState::curState == state);

    // ---- Flush when mainPointer + 0x400 passes queueEnd -------
    ResetQueue();
    Queue()->queueEnd = g_queueData + 0x400;
    RQVertexState::Apply(state); // 12 + 0x400 > 0x400
    CHECK(g_flush == 1 && g_process == 1);

    if (failures == 0)
        std::printf("all RQVertexState tests passed\n");
    return failures ? 1 : 0;
}
