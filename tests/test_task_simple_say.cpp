// Host tests for CTaskSimpleSay
// (source/game/Task/TaskSimpleSay.cpp). Recording fakes for
// every external; stubs for already-reversed symbols are weak
// (attribute in front of the out-of-line definition), base /
// not-yet-reversed ones with weak inert stubs in
// collision_stubs.cpp are strong. No libc/libm/std:: stubs
// (malloc/free are the real ones) and no stub for this class's
// own vtable/typeinfo (only the base CTaskSimple typeinfo
// storage, like the other task tests). Reversed != verified:
// these tests pin the behaviour read from the disassembly, not
// device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <string>
#include <vector>

#include "game/Task/TaskSimpleSay.h"

#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::fprintf(stderr, "CHECK failed %s:%d: %s\n", __FILE__,  \
                         __LINE__, #cond);                              \
            std::abort();                                               \
        }                                                               \
    } while (0)

namespace {
struct Raw {
    alignas(8) char b[0x100];
    Raw() { std::memset(b, 0, sizeof(b)); }
};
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

using Task = CTaskSimpleSay;

Raw g_ped;
struct SayCall {
    void* ped;
    uint16 sayID;
    uint32 arg;
    float volume;
    uint8 a, b, c;
};
std::vector<SayCall> g_sayCalls;
void (*g_sayHook)() = nullptr;
std::vector<std::size_t> g_allocSizes;
int g_baseCtorCalls = 0, g_baseDtorCalls = 0;
int g_fenceCalls = 0, g_serializeErrors = 0;
int32 g_errorExpected = 0, g_errorActual = 0;
std::vector<std::string> g_events; // "F" fence, "S<val>" save
std::vector<char> g_save;
std::vector<uint8> g_loadQueue;
std::size_t g_loadPos = 0;
std::vector<int32> g_loadSizes;
std::vector<uint8> g_loadFenceState;
void (*g_loadHook)() = nullptr;

extern "C" {
extern uint8 useDataFence asm("UseDataFence");
extern uint32 timeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
} // extern "C"

void ResetFakes() {
    g_sayCalls.clear();
    g_sayHook = nullptr;
    g_allocSizes.clear();
    g_baseCtorCalls = g_baseDtorCalls = 0;
    g_fenceCalls = g_serializeErrors = 0;
    g_errorExpected = g_errorActual = 0;
    g_events.clear();
    g_save.clear();
    g_loadQueue.clear();
    g_loadPos = 0;
    g_loadSizes.clear();
    g_loadFenceState.clear();
    g_loadHook = nullptr;
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    useDataFence = 0;
    timeInMilliseconds = 0;
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
void FeedInt32(int32 value) {
    const char* p = reinterpret_cast<const char*>(&value);
    g_loadQueue.insert(g_loadQueue.end(), p, p + 4);
}
void FeedFence(uint16 value) {
    const char* p = reinterpret_cast<const char*>(&value);
    g_loadQueue.insert(g_loadQueue.end(), p, p + 2);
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
__attribute__((weak)) int16 StubSay(void* ped, uint16 sayID,
                                    uint32 arg, float volume,
                                    uint8 a, uint8 b, uint8 c)
    asm("_ZN4CPed3SayEtjfhhh");
__attribute__((weak)) int16 StubSay(void* ped, uint16 sayID,
                                    uint32 arg, float volume,
                                    uint8 a, uint8 b, uint8 c) {
    g_sayCalls.push_back({ped, sayID, arg, volume, a, b, c});
    if (g_sayHook)
        g_sayHook();
    return 7; // ignored by ProcessPed
}
__attribute__((weak)) void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSave(void* data, int32 size) {
    const char* p = static_cast<const char*>(data);
    g_save.insert(g_save.end(), p, p + size);
    g_events.push_back("S" +
                       std::to_string(Get<int32>(data, 0)));
}
__attribute__((weak)) void StubLoad(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
__attribute__((weak)) void StubLoad(void* data, int32 size) {
    g_loadSizes.push_back(size);
    g_loadFenceState.push_back(useDataFence);
    std::memcpy(data, g_loadQueue.data() + g_loadPos,
                static_cast<std::size_t>(size));
    g_loadPos += static_cast<std::size_t>(size);
    if (g_loadHook)
        g_loadHook();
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
// Serialize must dispatch GetTaskType virtually and re-check it.
struct ScriptedType : Task {
    mutable int typeCalls = 0;
    int32 script[3] = {999, 999, 999};
    ScriptedType() : Task(11, 22) {}
    int32 GetTaskType() const override {
        int32 value = script[typeCalls < 3 ? typeCalls : 2];
        ++typeCalls;
        return value;
    }
};
Task* g_hookTask = nullptr;
} // namespace

int main() {
    // Ctor / GetTaskType / MakeAbortable / Clone.
    ResetFakes();
    {
        Task* task = new Task(0x12345, 500);
        CHECK(g_allocSizes.back() == 0x28);
        CHECK(g_baseCtorCalls == 1);
        CHECK(task->GetTaskType() == 301);
        CHECK(task->m_iSayID == 0x12345);
        CHECK(task->m_iSayDuration == 500);
        CHECK(task->m_timer.m_iStartTime == 0);
        CHECK(task->m_timer.m_iDuration == 0);
        CHECK(task->m_timer.m_bIsActive == 0);
        CHECK(task->m_timer.m_bIsStopped == 0);
        // Padding untouched by the ctor (quirk).
        for (int off = 0x22; off < 0x28; ++off)
            CHECK(Get<uint8>(task, off) == 0xAB);
        for (int32 priority : {-1, 0, 1, 2, 100})
            CHECK(task->MakeAbortable(Ped(), priority, nullptr));
        CHECK(g_sayCalls.empty());
        // Clone copies id/duration, resets the timer (quirk).
        task->m_timer.m_iStartTime = 777;
        task->m_timer.m_iDuration = 888;
        task->m_timer.m_bIsActive = 1;
        task->m_timer.m_bIsStopped = 1;
        Task* clone = static_cast<Task*>(task->Clone());
        CHECK(g_allocSizes.back() == 0x28);
        CHECK(clone != task);
        CHECK(clone->m_iSayID == 0x12345);
        CHECK(clone->m_iSayDuration == 500);
        CHECK(clone->m_timer.m_iStartTime == 0);
        CHECK(clone->m_timer.m_iDuration == 0);
        CHECK(clone->m_timer.m_bIsActive == 0);
        CHECK(clone->m_timer.m_bIsStopped == 0);
        CHECK(clone->GetTaskType() == 301);
        delete clone;
        delete task;
        CHECK(g_baseDtorCalls == 2);
    }

    // Dtor touches nothing itself: explicit dtor on placement
    // storage, fields survive, base dtor runs once.
    ResetFakes();
    {
        alignas(8) char buf[sizeof(Task)];
        std::memset(buf, 0xAB, sizeof(buf));
        Task* task = ::new (buf) Task(5, 6);
        task->~Task();
        CHECK(g_baseDtorCalls == 1);
        CHECK(task->m_iSayID == 5 && task->m_iSayDuration == 6);
    }

    // ProcessPed: arms on first run, Says every run with the id
    // truncated to uint16, true once duration has elapsed.
    ResetFakes();
    {
        Task task(0x12345, 500);
        timeInMilliseconds = 1000;
        CHECK(!task.ProcessPed(Ped()));
        CHECK(task.m_timer.m_bIsActive == 1);
        CHECK(task.m_timer.m_bIsStopped == 0);
        CHECK(task.m_timer.m_iStartTime == 1000);
        CHECK(task.m_timer.m_iDuration == 500);
        CHECK(g_sayCalls.size() == 1);
        CHECK(g_sayCalls[0].ped == g_ped.b);
        CHECK(g_sayCalls[0].sayID == 0x2345); // truncated
        CHECK(g_sayCalls[0].arg == 0);
        CHECK(g_sayCalls[0].volume == 1.0f);
        CHECK(g_sayCalls[0].a == 0 && g_sayCalls[0].b == 0 &&
              g_sayCalls[0].c == 0);
        timeInMilliseconds = 1499;
        CHECK(!task.ProcessPed(Ped()));
        CHECK(task.m_timer.m_iStartTime == 1000); // not re-armed
        timeInMilliseconds = 1500;
        CHECK(task.ProcessPed(Ped()));
        CHECK(g_sayCalls.size() == 3); // Say even when finishing
    }

    // Zero duration finishes on the first run, after Say.
    ResetFakes();
    {
        Task task(9, 0);
        timeInMilliseconds = 42;
        CHECK(task.ProcessPed(Ped()));
        CHECK(g_sayCalls.size() == 1);
    }

    // Stopped timer: flag cleared, clock restarted, full
    // duration must elapse again.
    ResetFakes();
    {
        Task task(9, 500);
        task.m_timer.m_bIsActive = 1;
        task.m_timer.m_bIsStopped = 1;
        task.m_timer.m_iStartTime = 0;
        task.m_timer.m_iDuration = 500;
        timeInMilliseconds = 1000;
        CHECK(!task.ProcessPed(Ped()));
        CHECK(task.m_timer.m_bIsStopped == 0);
        CHECK(task.m_timer.m_iStartTime == 1000);
        timeInMilliseconds = 1500;
        CHECK(task.ProcessPed(Ped()));
    }

    // Inactive + stopped (quirk): arming does not clear stopped,
    // so the stopped path restarts the clock right after Say.
    ResetFakes();
    {
        Task task(9, 700);
        task.m_timer.m_bIsStopped = 1;
        timeInMilliseconds = 2000;
        CHECK(!task.ProcessPed(Ped()));
        CHECK(task.m_timer.m_bIsActive == 1);
        CHECK(task.m_timer.m_bIsStopped == 0);
        CHECK(task.m_timer.m_iStartTime == 2000);
        CHECK(task.m_timer.m_iDuration == 700);
        timeInMilliseconds = 2699;
        CHECK(!task.ProcessPed(Ped()));
        timeInMilliseconds = 2700;
        CHECK(task.ProcessPed(Ped()));
    }

    // Say deactivating the timer makes ProcessPed return false
    // even though the duration has elapsed (re-read quirk).
    ResetFakes();
    {
        Task task(9, 100);
        g_hookTask = &task;
        g_sayHook = [] { g_hookTask->m_timer.m_bIsActive = 0; };
        timeInMilliseconds = 1000;
        CHECK(!task.ProcessPed(Ped())); // armed at 1000
        timeInMilliseconds = 5000;      // long past duration
        CHECK(!task.ProcessPed(Ped()));
        g_sayHook = nullptr;
        g_hookTask = nullptr;
    }

    // Unsigned comparison: wraparound counts as elapsed, and a
    // negative duration wraps to a huge unsigned value.
    ResetFakes();
    {
        Task task(9, 0);
        task.m_timer.m_bIsActive = 1;
        task.m_timer.m_iStartTime =
            static_cast<int32>(0xFFFFFF00u);
        task.m_timer.m_iDuration = 0x200; // sum wraps to 0x100
        timeInMilliseconds = 0xFF;
        CHECK(!task.ProcessPed(Ped()));
        timeInMilliseconds = 0x100;
        CHECK(task.ProcessPed(Ped()));
        task.m_timer.m_iStartTime = 1000;
        task.m_timer.m_iDuration = -1; // sum wraps to 999
        timeInMilliseconds = 1000;
        CHECK(task.ProcessPed(Ped()));
    }

    // Serialize with fence: F,type F,id F,duration in order.
    ResetFakes();
    {
        Task task(1234, 5678);
        useDataFence = 1;
        task.Serialize();
        CHECK(g_events == std::vector<std::string>(
                              {"F", "S301", "F", "S1234", "F",
                               "S5678"}));
        CHECK(g_save.size() == 12);
        CHECK(SavedInt32(0) == 301);
        CHECK(SavedInt32(1) == 1234);
        CHECK(SavedInt32(2) == 5678);
        CHECK(g_serializeErrors == 0);
    }
    // Serialize without fence.
    ResetFakes();
    {
        Task task(-3, -4);
        task.Serialize();
        CHECK(g_fenceCalls == 0);
        CHECK(g_events == std::vector<std::string>(
                              {"S301", "S-3", "S-4"}));
        CHECK(g_serializeErrors == 0);
    }
    // Foreign type: type still written, then error(301, actual),
    // GetTaskType called 3 times, id/duration not written.
    ResetFakes();
    {
        ScriptedType task;
        task.Serialize();
        CHECK(task.typeCalls == 3);
        CHECK(g_events == std::vector<std::string>({"S999"}));
        CHECK(g_serializeErrors == 1);
        CHECK(g_errorExpected == 301 && g_errorActual == 999);
    }
    // Type flips 999 -> 301: id/duration written, no error.
    ResetFakes();
    {
        ScriptedType task;
        task.script[0] = 999;
        task.script[1] = 301;
        task.Serialize();
        CHECK(task.typeCalls == 2);
        CHECK(g_events == std::vector<std::string>(
                              {"S999", "S11", "S22"}));
        CHECK(g_serializeErrors == 0);
    }
    // Type flips 301 -> 999: error path despite 301 written.
    ResetFakes();
    {
        ScriptedType task;
        task.script[0] = 301;
        task.script[1] = 999;
        task.script[2] = 555;
        task.Serialize();
        CHECK(task.typeCalls == 3);
        CHECK(g_events == std::vector<std::string>({"S301"}));
        CHECK(g_serializeErrors == 1);
        CHECK(g_errorExpected == 301 && g_errorActual == 555);
    }

    // CreateTask with fence: 2,4,2,4 loads, fence byte cleared
    // only for the 2-byte reads and restored afterwards.
    ResetFakes();
    {
        useDataFence = 1;
        FeedFence(0xBEEF);
        FeedInt32(4321);
        FeedFence(0xF00D);
        FeedInt32(8765);
        Task* task = static_cast<Task*>(Task::CreateTask());
        CHECK(g_allocSizes.back() == 0x28);
        CHECK(g_loadSizes == std::vector<int32>({2, 4, 2, 4}));
        CHECK(g_loadFenceState ==
              std::vector<uint8>({0, 1, 0, 1}));
        CHECK(useDataFence == 1);
        CHECK(task->m_iSayID == 4321);
        CHECK(task->m_iSayDuration == 8765);
        CHECK(task->m_timer.m_bIsActive == 0);
        CHECK(task->GetTaskType() == 301);
        delete task;
    }
    // CreateTask without fence: just the two int32s.
    ResetFakes();
    {
        FeedInt32(-1);
        FeedInt32(-2);
        Task* task = static_cast<Task*>(Task::CreateTask());
        CHECK(g_loadSizes == std::vector<int32>({4, 4}));
        CHECK(task->m_iSayID == -1);
        CHECK(task->m_iSayDuration == -2);
        delete task;
    }
    // UseDataFence byte > 1 is saved/restored whole (quirk).
    ResetFakes();
    {
        useDataFence = 0xAB;
        FeedFence(1);
        FeedInt32(10);
        FeedFence(2);
        FeedInt32(20);
        Task* task = static_cast<Task*>(Task::CreateTask());
        CHECK(g_loadFenceState ==
              std::vector<uint8>({0, 0xAB, 0, 0xAB}));
        CHECK(useDataFence == 0xAB);
        CHECK(task->m_iSayID == 10 && task->m_iSayDuration == 20);
        delete task;
    }
    // Fence flag re-read before the second fence: a load that
    // clears it skips the second fence read entirely.
    ResetFakes();
    {
        useDataFence = 1;
        FeedFence(1);
        FeedInt32(10);
        FeedInt32(20); // no second fence in the stream
        int loads = 0;
        static int* loadsPtr = nullptr;
        loadsPtr = &loads;
        g_loadHook = [] {
            if (++*loadsPtr == 2)
                useDataFence = 0;
        };
        Task* task = static_cast<Task*>(Task::CreateTask());
        CHECK(g_loadSizes == std::vector<int32>({2, 4, 4}));
        CHECK(task->m_iSayID == 10 && task->m_iSayDuration == 20);
        delete task;
    }

    std::printf("test_task_simple_say: OK\n");
    return 0;
}
