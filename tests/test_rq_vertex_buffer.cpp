// Host tests for RQVertexBuffer (reversed, not
// device-verified). External symbols are stubbed weak here,
// ahead of any out-of-line definition: RenderQueue::Process/
// Flush are reversed in RenderQueue.cpp, OS_Mutex*,
// RQVertexState::Apply/curState and bufferChanged are not
// yet reversed. No libc/libm/std:: new/delete or
// RQVertexBuffer/ES2VertexBuffer vtable/typeinfo stubs.

#include "../source/game/Renderer/RQVertexBuffer.h"
#include "../source/game/Renderer/RenderQueue.h"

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

// ---- weak stubs for externals ------------------------------------
__attribute__((weak)) RenderQueue* renderQueue;
__attribute__((weak)) bool bufferChanged asm("bufferChanged");
__attribute__((weak)) void* g_curState
    asm("_ZN13RQVertexState8curStateE");

static int g_mutexObtain, g_mutexRelease, g_process, g_flush;
static int g_apply;
static void* g_applyArg;
static bool g_bufferChangedAtProcess;
__attribute__((weak)) void StubMutexObtain(void*)
    asm("_Z14OS_MutexObtainPv");
void StubMutexObtain(void*) { g_mutexObtain++; }
__attribute__((weak)) void StubMutexRelease(void*)
    asm("_Z15OS_MutexReleasePv");
void StubMutexRelease(void*) { g_mutexRelease++; }
__attribute__((weak)) void StubProcess(void*)
    asm("_ZN11RenderQueue7ProcessEv");
void StubProcess(void*) {
    g_process++;
    g_bufferChangedAtProcess = bufferChanged;
}
__attribute__((weak)) void StubFlush(void*)
    asm("_ZN11RenderQueue5FlushEv");
void StubFlush(void*) { g_flush++; }
__attribute__((weak)) void StubApply(void*)
    asm("_ZN13RQVertexState5ApplyEPS_");
void StubApply(void* state) {
    g_apply++;
    g_applyArg = state;
}

// ---- fake RenderQueue --------------------------------------------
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
    Queue()->renderPointer = g_queueData;
    Queue()->mainPointer = g_queueData;
    Queue()->mainWorkPointer = g_queueData;
    g_mutexObtain = g_mutexRelease = g_process = g_flush = 0;
    g_apply = 0;
    g_applyArg = (void*)1;
    g_curState = nullptr;
    bufferChanged = false;
    g_bufferChangedAtProcess = false;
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

// Reaches the protected curBuffer for setup/checks.
struct TestBuffer : RQVertexBuffer {
    using RQVertexBuffer::curBuffer;
};

static int g_callback;
static int g_callbackQueueBytes;
static void Callback() {
    g_callback++;
    g_callbackQueueBytes =
        (int)(Queue()->mainWorkPointer - g_queueData);
}

int main() {
    // Create: current before queueing, create + update
    // commands, data aligned to 8 in the stream.
    ResetQueue();
    TestBuffer::curBuffer = nullptr;
    const char data5[5] = {1, 2, 3, 4, 5};
    RQVertexBuffer* buf = RQVertexBuffer::Create(data5, 5);
    CHECK(buf != nullptr);
    CHECK(RQVertexBuffer::GetCurrent() == buf);
    CHECK(((ES2VertexBuffer*)buf)->size == 0);
    CHECK(((ES2VertexBuffer*)buf)->bufferId == 0);
    CHECK(QueueU32(0) == rqVertexBufferCreate);
    CHECK(QueuePtr(4) == buf);
    CHECK(QueueU32(12) == rqVertexBufferUpdate);
    CHECK(QueuePtr(16) == buf);
    CHECK(QueueU32(24) == 5);
    CHECK(std::memcmp(g_queueData + 32, data5, 5) == 0);
    CHECK(QueueBytes() == 40);
    CHECK(g_process == 2);
    CHECK(g_flush == 0);
    CHECK(!bufferChanged);

    // Set(same) is a no-op but still unapplies vertex state.
    ResetQueue();
    g_curState = (void*)0x1234;
    RQVertexBuffer::Set(buf);
    CHECK(g_apply == 1 && g_applyArg == nullptr);
    CHECK(QueueBytes() == 0);
    CHECK(!bufferChanged);

    // Set(other): bufferChanged already true at Process time.
    ResetQueue();
    TestBuffer other;
    RQVertexBuffer::Set(&other);
    CHECK(RQVertexBuffer::GetCurrent() == &other);
    CHECK(QueueU32(0) == rqVertexBufferSelect);
    CHECK(QueuePtr(4) == &other);
    CHECK(QueueBytes() == 12);
    CHECK(bufferChanged && g_bufferChangedAtProcess);

    // Update with size 0 queues no data block.
    ResetQueue();
    other.Update(nullptr, 0);
    CHECK(QueueU32(0) == rqVertexBufferUpdate);
    CHECK(QueuePtr(4) == &other);
    CHECK(QueueU32(12) == 0);
    CHECK(QueueBytes() == 16);

    // PrepareFor flushes when the command would pass
    // queueEnd; ApplyQueued flushes again near the end.
    ResetQueue();
    TestBuffer::curBuffer = &other;
    Queue()->queueEnd = g_queueData + 0x100;
    Queue()->mainPointer = g_queueData + 0xF0;
    Queue()->mainWorkPointer = g_queueData + 0xF0;
    char big[0x20] = {};
    other.Update(big, sizeof(big));
    CHECK(g_flush == 2);

    // Mutex + multiThread: obtain/release, no Process.
    ResetQueue();
    TestBuffer::curBuffer = nullptr;
    Queue()->useMutex = true;
    Queue()->commandMutex = (void*)0x99;
    Queue()->multiThread = true;
    RQVertexBuffer::Set(&other);
    CHECK(g_mutexObtain == 1 && g_mutexRelease == 1);
    CHECK(g_process == 0);

    // Set(CPU) with callback: deselects, queues size only,
    // data not copied, bufferChanged set after applying.
    ResetQueue();
    TestBuffer::curBuffer = &other;
    g_callback = 0;
    RQVertexBuffer::Set(data5, 5, Callback);
    CHECK(RQVertexBuffer::GetCurrent() == nullptr);
    CHECK(QueueU32(0) == rqVertexBufferSelect);
    CHECK(QueuePtr(4) == nullptr);
    CHECK(QueueU32(12) == rqVertexBufferCPU);
    CHECK(QueueU32(16) == 5);
    CHECK(QueueBytes() == 20);
    CHECK(g_callback == 1 && g_callbackQueueBytes == 20);
    CHECK(bufferChanged && !g_bufferChangedAtProcess);

    // Set(CPU) without callback copies data aligned; size 0
    // still aligns the cursor (quirk).
    ResetQueue();
    TestBuffer::curBuffer = nullptr;
    Queue()->mainPointer = g_queueData + 4;
    Queue()->mainWorkPointer = g_queueData + 4;
    RQVertexBuffer::Set(data5, 0, nullptr);
    CHECK(QueueU32(4) == rqVertexBufferCPU);
    CHECK(QueueU32(8) == 0);
    CHECK(QueueBytes() == 16); // cursor aligned 12 -> 16

    ResetQueue();
    RQVertexBuffer::Set(data5, 5, nullptr);
    CHECK(QueueU32(0) == rqVertexBufferCPU);
    CHECK(QueueU32(4) == 5);
    CHECK(std::memcmp(g_queueData + 8, data5, 5) == 0);
    CHECK(QueueBytes() == 16);

    // Delete(current): deselect + delete queued, object not
    // destroyed here.
    ResetQueue();
    TestBuffer::curBuffer = buf;
    RQVertexBuffer::Delete(buf);
    CHECK(RQVertexBuffer::GetCurrent() == nullptr);
    CHECK(QueueU32(0) == rqVertexBufferSelect);
    CHECK(QueuePtr(4) == nullptr);
    CHECK(QueueU32(12) == rqVertexBufferDelete);
    CHECK(QueuePtr(16) == buf);
    CHECK(QueueBytes() == 24);

    // Delete(nullptr) with nothing current still queues both
    // (quirk).
    ResetQueue();
    RQVertexBuffer::Delete(nullptr);
    CHECK(QueueU32(0) == rqVertexBufferSelect);
    CHECK(QueueU32(12) == rqVertexBufferDelete);
    CHECK(QueuePtr(16) == nullptr);

    // Delete(non-current): only the delete command.
    ResetQueue();
    TestBuffer::curBuffer = &other;
    RQVertexBuffer::Delete(buf);
    CHECK(QueueU32(0) == rqVertexBufferDelete);
    CHECK(QueueBytes() == 12);
    TestBuffer::curBuffer = nullptr;
    delete (ES2VertexBuffer*)buf;

    // SetSafe: no current CPU buffer is a no-op.
    ES2VertexBuffer::curCPUBuffer = nullptr;
    ES2VertexBuffer::curCPUSize = 30;
    ES2VertexBuffer::safeCPUBuffer = nullptr;
    ES2VertexBuffer::safeCPUSize = 0;
    RQVertexBuffer::SetSafe();
    CHECK(ES2VertexBuffer::safeCPUBuffer == nullptr);

    // SetSafe grows safe buffer to curSize*4/3, copies, and
    // aliases cur to safe.
    char* cur = (char*)std::malloc(30);
    std::memset(cur, 0xAB, 30);
    ES2VertexBuffer::curCPUBuffer = cur;
    ES2VertexBuffer::safeCPUBuffer = std::malloc(10);
    ES2VertexBuffer::safeCPUSize = 10;
    RQVertexBuffer::SetSafe();
    CHECK(ES2VertexBuffer::safeCPUSize == 40);
    CHECK(ES2VertexBuffer::curCPUBuffer ==
          ES2VertexBuffer::safeCPUBuffer);
    CHECK(std::memcmp(ES2VertexBuffer::safeCPUBuffer, cur, 30) ==
          0);

    // Safe already big enough: same allocation reused.
    void* safe = ES2VertexBuffer::safeCPUBuffer;
    char cur2[20];
    std::memset(cur2, 0xCD, sizeof(cur2));
    ES2VertexBuffer::curCPUBuffer = cur2;
    ES2VertexBuffer::curCPUSize = 20;
    RQVertexBuffer::SetSafe();
    CHECK(ES2VertexBuffer::safeCPUBuffer == safe);
    CHECK(ES2VertexBuffer::safeCPUSize == 40);
    CHECK(std::memcmp(safe, cur2, 20) == 0);
    CHECK(ES2VertexBuffer::curCPUBuffer == safe);
    std::free(cur);
    std::free(safe);

    if (failures == 0)
        std::printf("test_rq_vertex_buffer: OK\n");
    return failures ? 1 : 0;
}
