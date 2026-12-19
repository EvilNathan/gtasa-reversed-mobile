// Host tests for RQIndexBuffer (reversed, not
// device-verified). Already-reversed RenderQueue symbols
// are stubbed weak so the real out-of-line definitions win
// when linked; unreversed externals (OS mutex, RQVertex-
// State, ES2IndexBuffer statics) and renderQueue (weak
// inert stub in collision_stubs.cpp) are strong here. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs, and
// no vptr assertions.

#include "../source/game/Renderer/RQIndexBuffer.h"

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

// ---- globals (strong) ---------------------------------------------
RenderQueue* renderQueue;
const void* ES2IndexBuffer::curCPUBuffer;
uint32 ES2IndexBuffer::curCPUSize;
void* ES2IndexBuffer::safeCPUBuffer;
uint32 ES2IndexBuffer::safeCPUSize;
void* g_curState asm("_ZN13RQVertexState8curStateE");

// ---- reversed RenderQueue symbols (weak stubs) --------------------
static int g_process, g_flush;
static int g_flushAtBytes;
__attribute__((weak)) bool RenderQueue::Process() {
    g_process++;
    return true;
}
__attribute__((weak)) void RenderQueue::Flush() {
    if (++g_flush == 1)
        g_flushAtBytes = (int)(mainWorkPointer - queueStart);
}

// ---- unreversed externals (strong recording stubs) ----------------
static int g_mutexObtain, g_mutexRelease, g_apply;
static void* g_applyArg;
void StubMutexObtain(void*) asm("_Z14OS_MutexObtainPv");
void StubMutexObtain(void*) { g_mutexObtain++; }
void StubMutexRelease(void*) asm("_Z15OS_MutexReleasePv");
void StubMutexRelease(void*) { g_mutexRelease++; }
void StubApply(void*) asm("_ZN13RQVertexState5ApplyEPS_");
void StubApply(void* s) { g_apply++; g_applyArg = s; }

// ---- fake RenderQueue ----------------------------------------------
alignas(16) static char g_queue[sizeof(RenderQueue)];
alignas(16) static char g_queueData[0x1000];

static RenderQueue* Queue() {
    return reinterpret_cast<RenderQueue*>(g_queue);
}

// Reaches the protected format/curBuffer without vptr checks.
struct Probe : RQIndexBuffer {
    Probe() : RQIndexBuffer(IBF_16bit) {}
    RQIndexBufferFormat Format() const { return format; }
    static void SetCur(RQIndexBuffer* b) { curBuffer = b; }
};

static void ResetQueue() {
    std::memset(g_queue, 0, sizeof(g_queue));
    std::memset(g_queueData, 0, sizeof(g_queueData));
    renderQueue = Queue();
    Queue()->queueStart = g_queueData;
    Queue()->queueEnd = g_queueData + sizeof(g_queueData);
    Queue()->mainPointer = g_queueData;
    Queue()->mainWorkPointer = g_queueData;
    Probe::SetCur(nullptr);
    g_curState = nullptr;
    g_mutexObtain = g_mutexRelease = g_apply = 0;
    g_process = g_flush = 0;
    g_flushAtBytes = -1;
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
    // ---- Create (+ unconditional Update) -------------------------
    ResetQueue();
    uint8 indices[8] = {1, 2, 3, 4, 5, 6, 0xEE, 0xEE};
    RQIndexBuffer* buf =
        RQIndexBuffer::Create(IBF_8bit, indices, 6);
    CHECK(buf != nullptr);
    CHECK(RQIndexBuffer::GetCurrent() == buf);
    CHECK(reinterpret_cast<Probe*>(buf)->Format() == IBF_8bit);
    ES2IndexBuffer* es2 = static_cast<ES2IndexBuffer*>(buf);
    CHECK(es2->size == 0 && es2->bufferId == 0);
    // {6, buf} then {7, buf, 8, data[8]} (6 rounded to 8,
    // pad bytes copied too: quirk), data block 8-aligned.
    CHECK(QueueU32(0) == 6 && QueuePtr(4) == buf);
    CHECK(QueueU32(12) == 7 && QueuePtr(16) == buf);
    CHECK(QueueU32(24) == 8);
    CHECK(std::memcmp(g_queueData + 32, indices, 8) == 0);
    CHECK(QueueBytes() == 40);
    CHECK(Queue()->curQueueingCommand == rqIndexBufferUpdate);
    CHECK(g_process == 2 && g_flush == 0 && g_apply == 0);

    // ---- Set: same buffer still un-applies vertex state ----------
    ResetQueue();
    Probe::SetCur(buf);
    g_curState = (void*)0x1234;
    RQIndexBuffer::Set(buf);
    CHECK(g_apply == 1 && g_applyArg == nullptr);
    CHECK(QueueBytes() == 0 && g_process == 0);
    // Changed buffer: select command, curBuffer updated.
    RQIndexBuffer::Set(nullptr);
    CHECK(RQIndexBuffer::GetCurrent() == nullptr);
    CHECK(QueueU32(0) == 5 && QueuePtr(4) == nullptr);
    CHECK(QueueBytes() == 12 && g_apply == 2);

    // ---- Update on a non-current buffer selects it first ---------
    ResetQueue();
    uint8 data5[8] = {9, 8, 7, 6, 5, 0xDD, 0xDD, 0xDD};
    buf->Update(data5, 5);
    CHECK(RQIndexBuffer::GetCurrent() == buf);
    CHECK(QueueU32(0) == 5 && QueuePtr(4) == buf);
    CHECK(QueueU32(12) == 7 && QueuePtr(16) == buf);
    CHECK(QueueU32(24) == 8); // 5 rounded up to 8... via 4-align
    CHECK(std::memcmp(g_queueData + 32, data5, 8) == 0);
    CHECK(QueueBytes() == 40);
    // Size 0: header only, no data block.
    ResetQueue();
    Probe::SetCur(buf);
    buf->Update(nullptr, 0);
    CHECK(QueueU32(0) == 7 && QueuePtr(4) == buf);
    CHECK(QueueU32(12) == 0 && QueueBytes() == 16);

    // ---- SetCPU ----------------------------------------------------
    ResetQueue();
    Probe::SetCur(buf);
    g_curState = (void*)0x1234;
    uint8 cpu[5] = {10, 11, 12, 13, 14};
    RQIndexBuffer::Set(cpu, 5);
    CHECK(g_apply == 1);
    CHECK(RQIndexBuffer::GetCurrent() == nullptr);
    // {5, null} then {8, 8, cpu[5]}: size field 4-aligned,
    // only 5 bytes copied, cursor advances 8-aligned.
    CHECK(QueueU32(0) == 5 && QueuePtr(4) == nullptr);
    CHECK(QueueU32(12) == 8 && QueueU32(16) == 8);
    CHECK(std::memcmp(g_queueData + 24, cpu, 5) == 0);
    CHECK(QueueBytes() == 32);
    // No current buffer: no deselect command.
    ResetQueue();
    RQIndexBuffer::Set(cpu, 4);
    CHECK(QueueU32(0) == 8 && QueueU32(4) == 4);
    CHECK(std::memcmp(g_queueData + 8, cpu, 4) == 0);
    CHECK(QueueBytes() == 16);

    // ---- Delete ------------------------------------------------------
    ResetQueue();
    Probe::SetCur(buf);
    RQIndexBuffer::Delete(buf);
    CHECK(RQIndexBuffer::GetCurrent() == nullptr);
    CHECK(QueueU32(0) == 5 && QueuePtr(4) == nullptr);
    CHECK(QueueU32(12) == 9 && QueuePtr(16) == buf);
    CHECK(QueueBytes() == 24);
    // Non-current: delete command only.
    ResetQueue();
    RQIndexBuffer::Delete(buf);
    CHECK(QueueU32(0) == 9 && QueuePtr(4) == buf);
    CHECK(QueueBytes() == 12);
    // Null == null quirk: deselect + delete, both null.
    ResetQueue();
    RQIndexBuffer::Delete(nullptr);
    CHECK(QueueU32(0) == 5 && QueuePtr(4) == nullptr);
    CHECK(QueueU32(12) == 9 && QueuePtr(16) == nullptr);
    CHECK(QueueBytes() == 24);
    // Object was not deleted by Delete (queue handler owns
    // it); free it directly.
    delete es2;

    // ---- SetSafe -----------------------------------------------------
    ES2IndexBuffer::curCPUBuffer = nullptr;
    ES2IndexBuffer::curCPUSize = 10;
    ES2IndexBuffer::safeCPUBuffer = nullptr;
    ES2IndexBuffer::safeCPUSize = 0;
    RQIndexBuffer::SetSafe(); // no current CPU buffer: no-op
    CHECK(ES2IndexBuffer::safeCPUBuffer == nullptr);
    // 31 bytes: curCPUSize is raised to 31 below, and
    // SetSafe memcpy's exactly curCPUSize bytes from
    // curCPUBuffer, so the seed buffer must really hold
    // that many (batch27 asan-rest.md section 9).
    uint8 cpuData[31];
    for (int i = 0; i < 31; i++)
        cpuData[i] = (uint8)(i + 1);
    ES2IndexBuffer::curCPUBuffer = cpuData;
    ES2IndexBuffer::curCPUSize = 30;
    RQIndexBuffer::SetSafe(); // grows safe to 30*4/3 = 40
    CHECK(ES2IndexBuffer::safeCPUSize == 40);
    CHECK(ES2IndexBuffer::safeCPUBuffer != nullptr);
    CHECK(ES2IndexBuffer::curCPUBuffer ==
          ES2IndexBuffer::safeCPUBuffer);
    CHECK(std::memcmp(ES2IndexBuffer::safeCPUBuffer, cpuData,
                      30) == 0);
    // Big enough: same allocation reused, size unchanged.
    void* safe = ES2IndexBuffer::safeCPUBuffer;
    ES2IndexBuffer::curCPUBuffer = cpuData;
    ES2IndexBuffer::curCPUSize = 31;
    RQIndexBuffer::SetSafe();
    CHECK(ES2IndexBuffer::safeCPUBuffer == safe);
    CHECK(ES2IndexBuffer::safeCPUSize == 40);
    // Too small again: regrown to 31*4/3 = 41 (floor).
    ES2IndexBuffer::curCPUBuffer = cpuData;
    ES2IndexBuffer::safeCPUSize = 30;
    RQIndexBuffer::SetSafe();
    CHECK(ES2IndexBuffer::safeCPUSize == 41);
    CHECK(std::memcmp(ES2IndexBuffer::safeCPUBuffer, cpuData,
                      31) == 0);
    std::free(ES2IndexBuffer::safeCPUBuffer);
    ES2IndexBuffer::safeCPUBuffer = nullptr;
    ES2IndexBuffer::curCPUBuffer = nullptr;

    // ---- mutex / multiThread / flush paths -------------------------
    ResetQueue();
    Queue()->useMutex = true;
    Queue()->commandMutex = (void*)0x5678;
    Queue()->multiThread = true; // skip Process
    Queue()->queueEnd = g_queueData + 0x100; // commit flushes
    Probe p;
    RQIndexBuffer::Set(&p);
    CHECK(g_mutexObtain == 1 && g_mutexRelease == 1);
    CHECK(g_process == 0 && g_flush == 1);
    // PrepareFor: flush before writing when reserve passes
    // queueEnd (Update reserve = aligned + 0x40).
    ResetQueue();
    Probe::SetCur(&p);
    Queue()->queueEnd = g_queueData + 0x44 + 7; // exactly fits
    p.Update(cpu, 4);
    CHECK(g_flush == 1); // commit flush only (+0x400 check)
    ResetQueue();
    Probe::SetCur(&p);
    Queue()->queueEnd = g_queueData + 0x44 + 6; // one short
    p.Update(cpu, 4);
    CHECK(g_flush == 2 && g_flushAtBytes == 0);

    if (failures == 0)
        std::printf("test_rq_index_buffer: all checks passed\n");
    return failures != 0;
}
