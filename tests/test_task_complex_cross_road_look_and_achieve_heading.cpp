// Host tests for CTaskComplexCrossRoadLookAndAchieveHeading
// (source/game/Task/TaskComplexCrossRoadLookAndAchieveHeading.cpp).
// Recording fakes for every external; stubs for already-
// reversed symbols are weak (attribute in front), the rest
// are strong and live only here. No libc/libm/std:: stubs;
// the base-class typeinfo is provided like the other task
// tests. Reversed != verified: these tests pin the behaviour
// read from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskComplexCrossRoadLookAndAchieveHeading.h"

namespace {
struct Raw {
    alignas(8) char b[0x1000];
    Raw() { std::memset(b, 0, sizeof(b)); }
};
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
bool Near(float a, float b) { return std::fabs(a - b) < 1e-6f; }

Raw g_ped, g_sub;
std::vector<std::size_t> g_allocSizes;
int g_deleteCalls = 0;
int g_achieveCalls = 0;
float g_achieveArgs[3] = {};
int g_runAnimCalls = 0;
int32 g_runAnimGroup = -99, g_runAnimAnim = -99;
float g_runAnimBlend = 0;
bool g_runAnimLooped = true;
int32 g_subType = 902;
int g_subAbortCalls = 0;
int32 g_subAbortPriority = -99;
bool g_subAbortResult = true;
int g_fenceCalls = 0;
int g_serializeErrors = 0;
int32 g_serializeErrorArgs[2] = {};
std::vector<uint8> g_save, g_load;
std::size_t g_loadPos = 0;

int32 FakeGetTaskType(const void*) { return g_subType; }
bool FakeMakeAbortable(void*, void*, int32 priority,
                       const void*) {
    ++g_subAbortCalls;
    g_subAbortPriority = priority;
    return g_subAbortResult;
}
// CTask vtable slots: GetTaskType 5, MakeAbortable 7.
void* g_fakeVtable[13] = {};
void ResetFakes() {
    g_allocSizes.clear();
    g_deleteCalls = 0;
    g_achieveCalls = 0;
    g_runAnimCalls = 0;
    g_runAnimGroup = g_runAnimAnim = -99;
    g_runAnimBlend = 0;
    g_runAnimLooped = true;
    g_subType = 902;
    g_subAbortCalls = 0;
    g_subAbortPriority = -99;
    g_subAbortResult = true;
    g_fenceCalls = 0;
    g_serializeErrors = 0;
    g_save.clear();
    g_load.clear();
    g_loadPos = 0;
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    std::memset(g_sub.b, 0, sizeof(g_sub.b));
    Put<int32>(g_ped.b, 0x630, 77); // motion anim group
    std::memset(g_fakeVtable, 0, sizeof(g_fakeVtable));
    g_fakeVtable[5] =
        reinterpret_cast<void*>(&FakeGetTaskType);
    g_fakeVtable[7] =
        reinterpret_cast<void*>(&FakeMakeAbortable);
    Put<void*>(g_sub.b, 0, g_fakeVtable);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
using Task = CTaskComplexCrossRoadLookAndAchieveHeading;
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
struct WrongType : Task {
    WrongType() : Task(1, 2.0f) {}
    int32 GetTaskType() const override { return 999; }
};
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
void StubTaskDelete(void* p) {
    ++g_deleteCalls;
    std::free(p);
}
void StubTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubTaskComplexCtor(void* self) {
    Put<void*>(self, 0, nullptr);
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
}
void StubTaskComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubTaskComplexDtor(void*) {}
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
bool StubComplexMakeAbortable(void*, void*, int32, const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
bool StubComplexMakeAbortable(void*, void*, int32, const void*) {
    return true;
}
void StubStopTimer(void*, const void*) asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubAchieveCtor(void*, float heading, float rate,
                     float tolerance)
    asm("_ZN25CTaskSimpleAchieveHeadingC1Efff");
void StubAchieveCtor(void*, float heading, float rate,
                     float tolerance) {
    ++g_achieveCalls;
    g_achieveArgs[0] = heading;
    g_achieveArgs[1] = rate;
    g_achieveArgs[2] = tolerance;
}
void StubRunAnimCtor(void*, int32 group, int32 anim, float blend,
                     bool looped)
    asm("_ZN18CTaskSimpleRunAnimC1E12AssocGroupId11AnimationIdfb");
void StubRunAnimCtor(void*, int32 group, int32 anim, float blend,
                     bool looped) {
    ++g_runAnimCalls;
    g_runAnimGroup = group;
    g_runAnimAnim = anim;
    g_runAnimBlend = blend;
    g_runAnimLooped = looped;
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
    // Ctor / Clone / GetTaskType / dtor+delete.
    ResetFakes();
    {
        Task* task = new Task(-3, 1.5f);
        assert(g_allocSizes.size() == 1 &&
               g_allocSizes[0] == 0x20);
        assert(task->GetTaskType() == 227);
        assert(task->m_iLookDirection == -3);
        assert(Near(task->m_fHeading, 1.5f));
        assert(task->m_pSubTask == nullptr);
        Task* clone = static_cast<Task*>(task->Clone());
        assert(clone->m_iLookDirection == -3);
        assert(Near(clone->m_fHeading, 1.5f));
        assert(g_allocSizes.size() == 2 &&
               g_allocSizes[1] == 0x20);
        delete clone;
        delete task;
        assert(g_deleteCalls == 2);
    }

    // CreateSubTask: 902 AchieveHeading, 400 RunAnim, else null.
    // m_iLookDirection is never consulted (quirk).
    ResetFakes();
    {
        Task task(12345, -0.75f);
        CTask* sub = task.CreateSubTask(902, Ped());
        assert(sub != nullptr);
        assert(g_allocSizes.back() == 0x20);
        assert(g_achieveCalls == 1);
        assert(Near(g_achieveArgs[0], -0.75f));
        assert(Near(g_achieveArgs[1], 0.25f)); // ms rate static
        assert(Near(g_achieveArgs[2], 0.5f));  // ms tolerance
        std::free(sub);
        sub = task.CreateSubTask(400, Ped());
        assert(sub != nullptr);
        assert(g_allocSizes.back() == 0x30);
        assert(g_runAnimCalls == 1);
        assert(g_runAnimGroup == 77); // ped+0x630
        assert(g_runAnimAnim == 4);
        assert(Near(g_runAnimBlend, 4.0f));
        assert(!g_runAnimLooped);
        std::free(sub);
        assert(task.CreateSubTask(0, Ped()) == nullptr);
        assert(task.CreateSubTask(227, Ped()) == nullptr);
        assert(task.CreateSubTask(-1, Ped()) == nullptr);
        assert(g_achieveCalls == 1 && g_runAnimCalls == 1);
    }

    // CreateFirstSubTask always AchieveHeading.
    ResetFakes();
    {
        Task task(0, 2.25f);
        CTask* sub = task.CreateFirstSubTask(Ped());
        assert(sub != nullptr && g_achieveCalls == 1);
        assert(Near(g_achieveArgs[0], 2.25f));
        std::free(sub);
    }

    // CreateNextSubTask: 902 -> RunAnim look, else finish.
    ResetFakes();
    {
        Task task(0, 0.0f);
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        g_subType = 902;
        CTask* sub = task.CreateNextSubTask(Ped());
        assert(sub != nullptr && g_runAnimCalls == 1);
        assert(g_runAnimGroup == 77 && g_runAnimAnim == 4);
        std::free(sub);
        for (int32 type : {400, 227, 0, -1}) {
            g_subType = type;
            assert(task.CreateNextSubTask(Ped()) == nullptr);
        }
        assert(g_runAnimCalls == 1);
        // ControlSubTask keeps the subtask untouched.
        assert(task.ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        assert(task.ControlSubTask(nullptr) ==
               reinterpret_cast<CTask*>(g_sub.b));
    }

    // MakeAbortable: only priorities 1 and 2 forward.
    ResetFakes();
    {
        Task task(0, 0.0f);
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        for (int32 priority : {-1, 0, 3, 100}) {
            assert(!task.MakeAbortable(Ped(), priority, nullptr));
        }
        assert(g_subAbortCalls == 0);
        g_subAbortResult = false;
        assert(!task.MakeAbortable(Ped(), 1, nullptr));
        assert(g_subAbortCalls == 1 && g_subAbortPriority == 1);
        g_subAbortResult = true;
        assert(task.MakeAbortable(Ped(), 2, nullptr));
        assert(g_subAbortCalls == 2 && g_subAbortPriority == 2);
    }

    // Serialize without fence: type, direction, heading.
    ResetFakes();
    {
        useDataFence = 0;
        Task task(9, 3.5f);
        task.Serialize();
        std::size_t pos = 0;
        assert(ReadSave<int32>(pos) == 227);
        assert(ReadSave<int32>(pos) == 9);
        assert(Near(ReadSave<float>(pos), 3.5f));
        assert(pos == g_save.size());
        assert(g_fenceCalls == 0 && g_serializeErrors == 0);
    }
    // Serialize with fence: fence before each value.
    ResetFakes();
    {
        useDataFence = 1;
        Task task(9, 3.5f);
        task.Serialize();
        assert(g_fenceCalls == 3);
        std::size_t pos = 0;
        for (int i = 0; i < 3; ++i) {
            assert(ReadSave<uint16>(pos) == 0x1234);
            pos += 4; // value, checked in the no-fence case
        }
        assert(pos == g_save.size());
        useDataFence = 0;
    }
    // Serialize wrong type: type still saved, then error, stop.
    ResetFakes();
    {
        useDataFence = 0;
        WrongType task;
        task.Serialize();
        std::size_t pos = 0;
        assert(ReadSave<int32>(pos) == 999);
        assert(pos == g_save.size());
        assert(g_serializeErrors == 1);
        assert(g_serializeErrorArgs[0] == 227);
        assert(g_serializeErrorArgs[1] == 999);
    }

    // CreateTask without fence: direction then heading.
    ResetFakes();
    {
        useDataFence = 0;
        PushLoad<int32>(-7);
        PushLoad<float>(-1.25f);
        Task* task = static_cast<Task*>(Task::CreateTask());
        assert(task->m_iLookDirection == -7);
        assert(Near(task->m_fHeading, -1.25f));
        assert(g_loadPos == g_load.size());
        delete task;
    }
    // CreateTask with fence: 2 fence bytes skipped per value,
    // UseDataFence restored after each load.
    ResetFakes();
    {
        useDataFence = 1;
        PushLoad<uint16>(0x1234);
        PushLoad<int32>(5);
        PushLoad<uint16>(0x1234);
        PushLoad<float>(0.5f);
        Task* task = static_cast<Task*>(Task::CreateTask());
        assert(task->m_iLookDirection == 5);
        assert(Near(task->m_fHeading, 0.5f));
        assert(g_loadPos == g_load.size());
        assert(useDataFence == 1);
        useDataFence = 0;
        delete task;
    }

    std::printf("all tests passed\n");
    return 0;
}
