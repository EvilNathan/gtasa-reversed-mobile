// Host tests for CTaskSimplePause
// (source/game/Task/TaskSimplePause.cpp). Recording fakes for
// every external; stubs for already-reversed symbols are weak
// (attribute in front of the out-of-line definition), base /
// not-yet-reversed ones with weak inert stubs in
// collision_stubs.cpp are strong. No libc/libm/std:: or
// global new/delete stubs (malloc/free are the real ones)
// and no stub for this class's own vtable/typeinfo (only the
// base CTaskSimple typeinfo storage, like the other task
// tests). The vptr is never asserted. Reversed != verified:
// these tests pin the behaviour read from the disassembly,
// not device behaviour.
#undef NDEBUG
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "game/Task/TaskSimplePause.h"

#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::fprintf(stderr, "CHECK failed %s:%d: %s\n", __FILE__,  \
                         __LINE__, #cond);                              \
            std::abort();                                               \
        }                                                               \
    } while (0)

namespace {
template <typename T>
void Put(void* p, int offset, T value) {
    std::memcpy(static_cast<char*>(p) + offset, &value,
                sizeof(T));
}
template <typename T>
T Get(const void* p, int offset) {
    T value;
    std::memcpy(&value, static_cast<const char*>(p) + offset,
                sizeof(T));
    return value;
}

using Task = CTaskSimplePause;

std::vector<std::size_t> g_allocSizes;
int g_deleteCalls = 0, g_baseCtorCalls = 0, g_baseDtorCalls = 0;
int g_fenceCalls = 0, g_serializeErrors = 0;
int32 g_errorExpected = 0, g_errorActual = 0;
std::vector<std::string> g_events; // "F" fence, "S<val>" save
std::vector<char> g_save;

extern "C" {
extern uint8 useDataFence asm("UseDataFence");
extern uint32 timeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
} // extern "C"

void ResetFakes() {
    g_allocSizes.clear();
    g_deleteCalls = g_baseCtorCalls = g_baseDtorCalls = 0;
    g_fenceCalls = g_serializeErrors = 0;
    g_errorExpected = g_errorActual = 0;
    g_events.clear();
    g_save.clear();
    useDataFence = 0;
    timeInMilliseconds = 0;
}
int32 SavedInt32(std::size_t index) {
    return Get<int32>(g_save.data(),
                      static_cast<int>(index * 4));
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
uint8 useDataFenceStorage asm("UseDataFence") = 0;
uint32 timeStorage asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 0;
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSave(void* data, int32 size) {
    const char* p = static_cast<const char*>(data);
    g_save.insert(g_save.end(), p, p + size);
    g_events.push_back("S" +
                       std::to_string(Get<int32>(data, 0)));
}
__attribute__((weak)) void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
__attribute__((weak)) void StubStopTimer(void*, const void*) {}
__attribute__((weak)) void* StubTaskNew(std::size_t size)
    asm("_ZN5CTasknwEm");
__attribute__((weak)) void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // poison: untouched bytes visible
    return p;
}
__attribute__((weak)) void StubTaskDelete(void* p)
    asm("_ZN5CTaskdlEPv");
__attribute__((weak)) void StubTaskDelete(void* p) {
    ++g_deleteCalls;
    std::free(p);
}
} // extern "C"

// --- strong stubs (base / not yet reversed) ---------------------
extern "C" {
void StubTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void* self) {
    ++g_baseCtorCalls;
    Put<void*>(self, 0x8, nullptr);
}
void StubTaskSimpleDtor(void*) asm("_ZN11CTaskSimpleD2Ev");
void StubTaskSimpleDtor(void*) { ++g_baseDtorCalls; }
void* StubGetSubTask(const void*)
    asm("_ZNK11CTaskSimple10GetSubTaskEv");
void* StubGetSubTask(const void*) { return nullptr; }
bool StubIsSimpleTask(const void*)
    asm("_ZNK11CTaskSimple12IsSimpleTaskEv");
bool StubIsSimpleTask(const void*) { return true; }
bool StubSetPedPosition(void*, void*)
    asm("_ZN11CTaskSimple14SetPedPositionEP4CPed");
bool StubSetPedPosition(void*, void*) { return false; }
void StubAddFence() asm("_Z12AddDataFencev");
void StubAddFence() {
    ++g_fenceCalls;
    g_events.push_back("F");
}
void StubSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32 expected, int32 actual) {
    ++g_serializeErrors;
    g_errorExpected = expected;
    g_errorActual = actual;
}
} // extern "C"

namespace {
// Serialize must dispatch GetTaskType virtually (3 calls) and
// take the ClassSerializeError path for a foreign type.
struct WrongType : Task {
    mutable int typeCalls = 0;
    WrongType() : Task(1234) {}
    int32 GetTaskType() const override {
        ++typeCalls;
        return 999;
    }
};
} // namespace

int main() {
    // Ctor / Clone / GetTaskType.
    ResetFakes();
    {
        Task* task = new Task(1000);
        CHECK(task->GetTaskType() == 202);
        CHECK(task->m_iPauseTime == 1000);
        CHECK(task->m_timer.m_iStartTime == 0 &&
              task->m_timer.m_iDuration == 0 &&
              task->m_timer.m_bIsActive == 0 &&
              task->m_timer.m_bIsStopped == 0);
        CHECK(task->m_pParent == nullptr);
        // Pad bytes at 0x1A..0x1B untouched by the ctor.
        CHECK(Get<uint8>(task, 0x1A) == 0xAB &&
              Get<uint8>(task, 0x1B) == 0xAB);
        CHECK(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x20);
        // Clone copies only the pause time; timer reset.
        task->m_timer.m_iStartTime = 42;
        task->m_timer.m_iDuration = 43;
        task->m_timer.m_bIsActive = 1;
        task->m_timer.m_bIsStopped = 1;
        Task* clone = static_cast<Task*>(task->Clone());
        CHECK(clone->m_iPauseTime == 1000);
        CHECK(clone->m_timer.m_iStartTime == 0 &&
              clone->m_timer.m_iDuration == 0 &&
              clone->m_timer.m_bIsActive == 0 &&
              clone->m_timer.m_bIsStopped == 0);
        CHECK(Get<uint8>(clone, 0x1A) == 0xAB);
        CHECK(g_allocSizes.size() == 2 && g_allocSizes[1] == 0x20);
        delete clone;
        delete task;
        CHECK(g_deleteCalls == 2 && g_baseDtorCalls == 2);
    }

    // MakeAbortable: priority/ped/event ignored, always true,
    // timer re-armed to (now, -1, active), stopped preserved;
    // next ProcessPed finishes immediately.
    ResetFakes();
    {
        Task task(100000);
        task.m_timer.m_bIsStopped = 1;
        timeInMilliseconds = 777;
        for (int32 priority : {0, 1, 2, -1}) {
            task.m_timer.m_bIsActive = 0;
            task.m_timer.m_iDuration = 5;
            CHECK(task.MakeAbortable(nullptr, priority, nullptr));
            CHECK(task.m_timer.m_bIsActive == 1 &&
                  task.m_timer.m_iStartTime == 777 &&
                  task.m_timer.m_iDuration == -1 &&
                  task.m_timer.m_bIsStopped == 1);
        }
        CHECK(task.ProcessPed(nullptr));
        CHECK(task.m_timer.m_bIsStopped == 0 &&
              task.m_timer.m_iStartTime == 777);
        // Without the stopped flag it also finishes at once
        // (start-1 <= now, unsigned).
        Task task2(100000);
        CHECK(task2.MakeAbortable(nullptr, 3, nullptr));
        CHECK(task2.ProcessPed(nullptr));
    }

    // ProcessPed: first run arms, expiry at start+duration.
    ResetFakes();
    {
        Task task(1000);
        timeInMilliseconds = 5000;
        CHECK(!task.ProcessPed(nullptr));
        CHECK(task.m_timer.m_bIsActive == 1 &&
              task.m_timer.m_iStartTime == 5000 &&
              task.m_timer.m_iDuration == 1000);
        timeInMilliseconds = 5999;
        CHECK(!task.ProcessPed(nullptr));
        timeInMilliseconds = 6000; // start+duration <= now
        CHECK(task.ProcessPed(nullptr));
    }

    // Zero / negative pause time finishes on the first run.
    ResetFakes();
    {
        Task zero(0);
        timeInMilliseconds = 5000;
        CHECK(zero.ProcessPed(nullptr));
        Task negative(-1);
        CHECK(negative.ProcessPed(nullptr));
        CHECK(negative.m_timer.m_iDuration == -1);
    }

    // Stopped-but-inactive: armed, then start restarted, so
    // the full pause must elapse from the first ProcessPed.
    ResetFakes();
    {
        Task task(1000);
        task.m_timer.m_bIsStopped = 1;
        timeInMilliseconds = 5000;
        CHECK(!task.ProcessPed(nullptr));
        CHECK(task.m_timer.m_bIsActive == 1 &&
              task.m_timer.m_bIsStopped == 0 &&
              task.m_timer.m_iStartTime == 5000 &&
              task.m_timer.m_iDuration == 1000);
        timeInMilliseconds = 5999;
        CHECK(!task.ProcessPed(nullptr));
        timeInMilliseconds = 6000;
        CHECK(task.ProcessPed(nullptr));
    }

    // Stopped while active: start re-armed once.
    ResetFakes();
    {
        Task task(100);
        task.m_timer.m_bIsActive = 1;
        task.m_timer.m_bIsStopped = 1;
        task.m_timer.m_iStartTime = 0;
        task.m_timer.m_iDuration = 100;
        timeInMilliseconds = 10000;
        CHECK(!task.ProcessPed(nullptr));
        CHECK(task.m_timer.m_bIsStopped == 0 &&
              task.m_timer.m_iStartTime == 10000);
        timeInMilliseconds = 10100;
        CHECK(task.ProcessPed(nullptr));
    }

    // Out-of-range flag bytes count as set (cbz semantics).
    ResetFakes();
    {
        Task task(100);
        task.m_timer.m_bIsActive = 2;
        task.m_timer.m_bIsStopped = 3;
        task.m_timer.m_iStartTime = 0;
        task.m_timer.m_iDuration = 100;
        timeInMilliseconds = 10000;
        CHECK(!task.ProcessPed(nullptr));
        CHECK(task.m_timer.m_bIsStopped == 0 &&
              task.m_timer.m_iStartTime == 10000);
    }

    // Unsigned wraparound: start+duration wraps past 2^32
    // and counts as elapsed.
    ResetFakes();
    {
        Task task(1000);
        task.m_timer.m_bIsActive = 1;
        task.m_timer.m_iStartTime = -500; // 0xFFFFFE0C
        task.m_timer.m_iDuration = 1000;
        timeInMilliseconds = 0xFFFFFF00u;
        CHECK(task.ProcessPed(nullptr));
    }

    // Serialize: type then pause time, with/without fence.
    for (uint8 fence : {uint8(0), uint8(1)}) {
        ResetFakes();
        Task task(1234);
        useDataFence = fence;
        task.Serialize();
        CHECK(g_fenceCalls == (fence ? 1 : 0) * 2);
        CHECK(g_save.size() == 8);
        CHECK(SavedInt32(0) == 202 && SavedInt32(1) == 1234);
        CHECK(g_serializeErrors == 0);
        if (fence) {
            CHECK(g_events.size() == 4 && g_events[0] == "F" &&
                  g_events[1] == "S202" && g_events[2] == "F" &&
                  g_events[3] == "S1234");
        }
        useDataFence = 0;
    }
    // Foreign task type: type saved, error, pause not saved.
    ResetFakes();
    {
        WrongType task;
        useDataFence = 1;
        task.Serialize();
        CHECK(task.typeCalls == 3); // virtual at every site
        CHECK(g_save.size() == 4 && SavedInt32(0) == 999);
        CHECK(g_fenceCalls == 1);
        CHECK(g_serializeErrors == 1 && g_errorExpected == 202 &&
              g_errorActual == 999);
        useDataFence = 0;
    }

    std::printf("all tests passed\n");
    return 0;
}
