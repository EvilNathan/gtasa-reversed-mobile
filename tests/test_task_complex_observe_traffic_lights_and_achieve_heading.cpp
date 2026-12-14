// Host tests for
// CTaskComplexObserveTrafficLightsAndAchieveHeading
// (source/game/Task/
// TaskComplexObserveTrafficLightsAndAchieveHeading.cpp).
// Recording fakes for every external; stubs for already-
// reversed symbols are weak (attribute in front), the rest
// are strong and live only here. No libc/libm/std:: stubs;
// the ObserveTrafficLights vtable is a weak extern in the
// .cpp and stays null here, so that vtable pointer reads as
// 0x10. The base-class typeinfo is provided like the other
// task tests. Reversed != verified: these tests pin the
// behaviour read from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskComplexObserveTrafficLightsAndAchieveHeading.h"

namespace {
template <typename T>
void Put(void* p, int offset, T value) {
    std::memcpy(static_cast<char*>(p) + offset, &value, sizeof(T));
}
template <typename T>
T Get(const void* p, int offset) {
    T value;
    std::memcpy(&value, static_cast<const char*>(p) + offset,
                sizeof(T));
    return value;
}
bool Near(float a, float b) { return std::fabs(a - b) < 1e-4f; }

std::vector<std::size_t> g_allocSizes;
int g_complexCtorCalls = 0, g_complexDtorCalls = 0;
int g_achieveCalls = 0;
float g_achieveArgs[3] = {};
int g_fenceCalls = 0;
int g_serializeErrors = 0;
int32 g_serializeErrorArgs[2] = {};
std::vector<uint8> g_save, g_load;
std::size_t g_loadPos = 0;

// Fake subtask with a hand-built vtable (slot 5 GetTaskType,
// slot 7 MakeAbortable).
alignas(8) char g_sub[0x40];
void* g_subVtable[16] = {};
int32 g_subType = 902;
int g_subAbortCalls = 0;
int32 g_subAbortPriority = -99;
bool g_subAbortResult = true;
int32 FakeGetTaskType(const void*) { return g_subType; }
bool FakeMakeAbortable(void*, void*, int32 priority, const void*) {
    ++g_subAbortCalls;
    g_subAbortPriority = priority;
    return g_subAbortResult;
}

void ResetFakes() {
    g_allocSizes.clear();
    g_complexCtorCalls = g_complexDtorCalls = 0;
    g_achieveCalls = 0;
    g_fenceCalls = 0;
    g_serializeErrors = 0;
    g_save.clear();
    g_load.clear();
    g_loadPos = 0;
    g_subType = 902;
    g_subAbortCalls = 0;
    g_subAbortPriority = -99;
    g_subAbortResult = true;
    std::memset(g_sub, 0, sizeof(g_sub));
    std::memset(g_subVtable, 0, sizeof(g_subVtable));
    g_subVtable[5] = reinterpret_cast<void*>(&FakeGetTaskType);
    g_subVtable[7] = reinterpret_cast<void*>(&FakeMakeAbortable);
    Put<void*>(g_sub, 0, g_subVtable);
}
using Task = CTaskComplexObserveTrafficLightsAndAchieveHeading;
template <typename T>
void PushLoad(T value) {
    const uint8* p = reinterpret_cast<const uint8*>(&value);
    g_load.insert(g_load.end(), p, p + sizeof(T));
}
template <typename T>
T ReadSave(std::size_t& pos) {
    T value;
    std::memcpy(&value, g_save.data() + pos, sizeof(T));
    pos += sizeof(T);
    return value;
}
void CheckObserve(void* sub) {
    // Inline CTaskComplexObserveTrafficLights: poisoned
    // allocation, only base/+0x18/+0x20 written.
    assert(Get<void*>(sub, 0) ==
           reinterpret_cast<void*>(std::size_t(0x10)));
    assert(Get<void*>(sub, 0x8) == nullptr);
    assert(Get<void*>(sub, 0x10) == nullptr);
    assert(Get<void*>(sub, 0x18) == nullptr);
    assert(Get<int16>(sub, 0x20) == 0);
    assert(Get<uint8>(sub, 0x22) == 0xAB);
    assert(Get<uint8>(sub, 0x27) == 0xAB);
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
uint8 useDataFence asm("UseDataFence") = 0;
float headingChangeRateFrac
    asm("_ZN25CTaskSimpleAchieveHeading"
        "25ms_fHeadingChangeRateFracE") = 0.25f;
float headingTolerance
    asm("_ZN25CTaskSimpleAchieveHeading20ms_fHeadingToleranceE") =
        0.5f;
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSave(void* data, int32 size) {
    const uint8* p = static_cast<const uint8*>(data);
    g_save.insert(g_save.end(), p, p + size);
}
__attribute__((weak)) void StubLoad(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
__attribute__((weak)) void StubLoad(void* data, int32 size) {
    assert(g_loadPos + static_cast<std::size_t>(size) <=
           g_load.size());
    std::memcpy(data, g_load.data() + g_loadPos, size);
    g_loadPos += size;
}
} // extern "C"

// --- strong stubs (not yet reversed) ----------------------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // poison: untouched bytes stay visible
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) { std::free(p); }
void StubTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubTaskComplexCtor(void* self) {
    ++g_complexCtorCalls;
    Put<void*>(self, 0, nullptr);
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
}
void StubTaskComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubTaskComplexDtor(void*) { ++g_complexDtorCalls; }
void* StubGetSubTask(const void* self)
    asm("_ZNK12CTaskComplex10GetSubTaskEv");
void* StubGetSubTask(const void* self) {
    return Get<void*>(self, 0x10);
}
bool StubIsSimple(const void*) asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return false; }
void StubSetSubTask(void* self, void* sub)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
void StubSetSubTask(void* self, void* sub) {
    Put<void*>(self, 0x10, sub);
}
void StubStopTimer(void*, const void*) asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubAchieveCtor(void* self, float heading, float rate,
                     float tolerance)
    asm("_ZN25CTaskSimpleAchieveHeadingC1Efff");
void StubAchieveCtor(void* self, float heading, float rate,
                     float tolerance) {
    ++g_achieveCalls;
    g_achieveArgs[0] = heading;
    g_achieveArgs[1] = rate;
    g_achieveArgs[2] = tolerance;
    Put<void*>(self, 0x8, nullptr);
}
void StubAddFence() asm("_Z12AddDataFencev");
void StubAddFence() {
    ++g_fenceCalls;
    g_save.push_back(0x34);
    g_save.push_back(0x12);
}
void StubSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32 expected, int32 actual) {
    ++g_serializeErrors;
    g_serializeErrorArgs[0] = expected;
    g_serializeErrorArgs[1] = actual;
}
} // extern "C"

int main() {
    // Ctor / Clone / GetTaskType / dtor.
    ResetFakes();
    {
        Task* task = new Task(12345, 1.5f);
        assert(task->GetTaskType() == 225);
        assert(task->m_iTime == 12345);
        assert(Near(task->m_fHeading, 1.5f));
        assert(task->m_pSubTask == nullptr);
        assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x20);
        Task* clone = static_cast<Task*>(task->Clone());
        assert(clone->m_iTime == 12345);
        assert(Near(clone->m_fHeading, 1.5f));
        assert(g_allocSizes.size() == 2 && g_allocSizes[1] == 0x20);
        delete clone;
        delete task;
        assert(g_complexDtorCalls == 2);
    }

    // CreateFirstSubTask / CreateSubTask(902): AchieveHeading
    // with m_fHeading + the AchieveHeading statics.
    ResetFakes();
    {
        Task task(7, -0.75f);
        CTask* sub = task.CreateFirstSubTask(nullptr);
        assert(sub != nullptr);
        assert(g_allocSizes.back() == 0x20);
        assert(g_achieveCalls == 1);
        assert(Near(g_achieveArgs[0], -0.75f));
        assert(Near(g_achieveArgs[1], 0.25f));
        assert(Near(g_achieveArgs[2], 0.5f));
        std::free(sub);
        sub = task.CreateSubTask(902);
        assert(sub != nullptr && g_achieveCalls == 2);
        std::free(sub);
        // Unknown types finish.
        assert(task.CreateSubTask(224 + 1) == nullptr);
        assert(task.CreateSubTask(0) == nullptr);
        assert(task.CreateSubTask(-1) == nullptr);
    }

    // CreateSubTask(224): inline ObserveTrafficLights.
    ResetFakes();
    {
        Task task(7, 0.5f);
        const int ctorBefore = g_complexCtorCalls;
        CTask* sub = task.CreateSubTask(224);
        assert(sub != nullptr);
        assert(g_allocSizes.back() == 0x28);
        assert(g_complexCtorCalls == ctorBefore + 1);
        CheckObserve(sub);
        std::free(sub);
    }

    // CreateNextSubTask: only after AchieveHeading (902).
    ResetFakes();
    {
        Task task(7, 0.5f);
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub);
        g_subType = 902;
        CTask* sub = task.CreateNextSubTask(nullptr);
        assert(sub != nullptr);
        assert(g_allocSizes.back() == 0x28);
        CheckObserve(sub);
        std::free(sub);
        g_subType = 224; // observing done -> finish (quirk:
        assert(task.CreateNextSubTask(nullptr) == nullptr);
        g_subType = 225; // no 224->902 leg in CreateNext)
        assert(task.CreateNextSubTask(nullptr) == nullptr);
        // ControlSubTask always keeps the subtask.
        assert(task.ControlSubTask(nullptr) ==
               reinterpret_cast<CTask*>(g_sub));
        task.m_pSubTask = nullptr;
        assert(task.ControlSubTask(nullptr) == nullptr);
    }

    // MakeAbortable: priorities 1..2 forward, others refuse
    // without touching the subtask.
    ResetFakes();
    {
        Task task(7, 0.5f);
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub);
        assert(task.MakeAbortable(nullptr, 1, nullptr));
        assert(g_subAbortCalls == 1 && g_subAbortPriority == 1);
        g_subAbortResult = false;
        assert(!task.MakeAbortable(nullptr, 2, nullptr));
        assert(g_subAbortCalls == 2 && g_subAbortPriority == 2);
        for (int32 p : {0, 3, -1, 100}) {
            assert(!task.MakeAbortable(nullptr, p, nullptr));
        }
        assert(g_subAbortCalls == 2);
    }

    // Serialize without fence: type, time, heading.
    ResetFakes();
    {
        useDataFence = 0;
        Task task(-42, 2.25f);
        task.Serialize();
        assert(g_fenceCalls == 0);
        assert(g_serializeErrors == 0);
        std::size_t pos = 0;
        assert(ReadSave<int32>(pos) == 225);
        assert(ReadSave<int32>(pos) == -42);
        assert(Near(ReadSave<float>(pos), 2.25f));
        assert(pos == g_save.size());
    }
    // Serialize with fence: one fence before each value.
    ResetFakes();
    {
        useDataFence = 1;
        Task task(9, 0.125f);
        task.Serialize();
        useDataFence = 0;
        assert(g_fenceCalls == 3);
        std::size_t pos = 0;
        for (int i = 0; i < 3; ++i) {
            assert(ReadSave<uint16>(pos) == 0x1234);
            pos += 4;
        }
        assert(pos == g_save.size());
    }

    // CreateTask: loads time then heading (fence-aware).
    ResetFakes();
    {
        useDataFence = 0;
        PushLoad<int32>(777);
        PushLoad<float>(-1.25f);
        Task* task = static_cast<Task*>(Task::CreateTask());
        assert(task->m_iTime == 777);
        assert(Near(task->m_fHeading, -1.25f));
        assert(g_loadPos == g_load.size());
        delete task;
    }
    ResetFakes();
    {
        useDataFence = 1;
        PushLoad<uint16>(0x1234);
        PushLoad<int32>(5);
        PushLoad<uint16>(0x1234);
        PushLoad<float>(3.5f);
        Task* task = static_cast<Task*>(Task::CreateTask());
        useDataFence = 0;
        assert(task->m_iTime == 5);
        assert(Near(task->m_fHeading, 3.5f));
        assert(g_loadPos == g_load.size());
        delete task;
    }

    std::printf("all tests passed\n");
    return 0;
}
