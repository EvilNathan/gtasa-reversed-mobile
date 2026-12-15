// Host tests for CTaskComplexObserveTrafficLights
// (source/game/Task/TaskComplexObserveTrafficLights.cpp).
// Recording fakes for every external; stubs for already-
// reversed symbols are weak (attribute in front,
// out-of-line), the rest are strong and live only here
// (they have weak-inert entries in collision_stubs.cpp).
// No libc/libm/std:: stubs: rand/malloc/free are the real
// ones, and the CTaskSimpleStandStill vtable is a weak
// extern in the .cpp that stays null here, so that vtable
// pointer reads as 0x10. The base-class typeinfo is
// provided like the other task tests. Reversed !=
// verified: these tests pin the behaviour read from the
// disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskComplexObserveTrafficLights.h"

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
int g_simpleCtorCalls = 0;
int g_runAnimCalls = 0;
int32 g_runAnimGroup = -1, g_runAnimAnim = -1;
float g_runAnimBlend = 0.0f;
bool g_runAnimLoop = true;
int32 g_light = 0;
int g_fenceCalls = 0;
int g_serializeErrors = 0;
int32 g_serializeErrorArgs[2] = {};
std::vector<uint8> g_save;

// Fake subtask with a hand-built vtable (slot 5
// GetTaskType, slot 7 MakeAbortable).
alignas(8) char g_sub[0x40];
void* g_subVtable[16] = {};
int32 g_subType = 203;
int g_subTypeCalls = 0;
int g_subAbortCalls = 0;
void* g_subAbortPed = nullptr;
int32 g_subAbortPriority = -99;
const void* g_subAbortEvent = nullptr;
bool g_subAbortResult = true;
int32 FakeGetTaskType(const void*) {
    ++g_subTypeCalls;
    return g_subType;
}
bool FakeMakeAbortable(void*, void* ped, int32 priority,
                       const void* event) {
    ++g_subAbortCalls;
    g_subAbortPed = ped;
    g_subAbortPriority = priority;
    g_subAbortEvent = event;
    return g_subAbortResult;
}

// Fake ped: only the anim group at +0x630 is read.
alignas(8) char g_ped[0x640];

void ResetFakes() {
    g_allocSizes.clear();
    g_complexCtorCalls = g_complexDtorCalls = 0;
    g_simpleCtorCalls = 0;
    g_runAnimCalls = 0;
    g_runAnimGroup = g_runAnimAnim = -1;
    g_runAnimBlend = 0.0f;
    g_runAnimLoop = true;
    g_light = 0;
    g_fenceCalls = 0;
    g_serializeErrors = 0;
    g_save.clear();
    g_subType = 203;
    g_subTypeCalls = 0;
    g_subAbortCalls = 0;
    g_subAbortPed = nullptr;
    g_subAbortPriority = -99;
    g_subAbortEvent = nullptr;
    g_subAbortResult = true;
    std::memset(g_sub, 0, sizeof(g_sub));
    std::memset(g_subVtable, 0, sizeof(g_subVtable));
    g_subVtable[5] = reinterpret_cast<void*>(&FakeGetTaskType);
    g_subVtable[7] = reinterpret_cast<void*>(&FakeMakeAbortable);
    Put<void*>(g_sub, 0, g_subVtable);
    std::memset(g_ped, 0, sizeof(g_ped));
    Put<int32>(g_ped, 0x630, 77);
}
using Task = CTaskComplexObserveTrafficLights;
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped); }
CTask* Sub() { return reinterpret_cast<CTask*>(g_sub); }
template <typename T>
T ReadSave(std::size_t& pos) {
    T value;
    std::memcpy(&value, g_save.data() + pos, sizeof(T));
    pos += sizeof(T);
    return value;
}
void CheckRunAnim(CTask* sub) {
    assert(sub != nullptr);
    assert(g_allocSizes.back() == 0x30);
    assert(g_runAnimCalls == 1);
    assert(g_runAnimGroup == 77);
    assert(g_runAnimAnim == 4);
    assert(Near(g_runAnimBlend, 4.0f));
    assert(!g_runAnimLoop);
}

// Subclass to pin virtual dispatch: CreateFirstSubTask
// must reach the overridden CreateNextSubTask, and
// Serialize must call GetTaskType three times on the
// error path.
int32 g_typeSeq[3] = {224, 224, 224};
int g_typeSeqPos = 0;
CTask* g_nextSentinel = nullptr;
struct Derived : Task {
    int32 GetTaskType() const override {
        return g_typeSeq[g_typeSeqPos < 2 ? g_typeSeqPos++ : 2];
    }
    CTask* CreateNextSubTask(CPed*) override {
        return g_nextSentinel;
    }
};
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
uint8 useDataFence asm("UseDataFence") = 0;
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
// int32 return so the & 0xFF mask quirk is testable.
__attribute__((weak)) int32 StubLightForPeds()
    asm("_ZN14CTrafficLights12LightForPedsEv");
__attribute__((weak)) int32 StubLightForPeds() { return g_light; }
__attribute__((weak)) void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSave(void* data, int32 size) {
    const uint8* p = static_cast<const uint8*>(data);
    g_save.insert(g_save.end(), p, p + size);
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
void StubTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void* self) {
    ++g_simpleCtorCalls;
    Put<void*>(self, 0, nullptr);
    Put<void*>(self, 0x8, nullptr);
}
void StubRunAnimCtor(void* self, int32 group, int32 anim,
                     float blend, bool loop)
    asm("_ZN18CTaskSimpleRunAnimC1E12AssocGroupId11AnimationIdfb");
void StubRunAnimCtor(void* self, int32 group, int32 anim,
                     float blend, bool loop) {
    ++g_runAnimCalls;
    g_runAnimGroup = group;
    g_runAnimAnim = anim;
    g_runAnimBlend = blend;
    g_runAnimLoop = loop;
    Put<void*>(self, 0x8, nullptr);
}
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
    // Ctor / Clone / GetTaskType / dtor. Timer zeroed,
    // pad bytes keep the poison; Clone resets the timer
    // instead of copying it (quirk).
    ResetFakes();
    {
        Task* task = new Task();
        assert(task->GetTaskType() == 224);
        assert(task->m_pSubTask == nullptr);
        assert(task->m_timer.m_iStartTime == 0);
        assert(task->m_timer.m_iDuration == 0);
        assert(task->m_timer.m_bIsActive == 0);
        assert(task->m_timer.m_bIsStopped == 0);
        assert(Get<uint8>(task, 0x22) == 0xAB);
        assert(Get<uint8>(task, 0x27) == 0xAB);
        assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x28);
        task->m_timer.m_iStartTime = 111;
        task->m_timer.m_iDuration = 222;
        task->m_timer.m_bIsActive = 1;
        Task* clone = static_cast<Task*>(task->Clone());
        assert(clone->m_timer.m_iStartTime == 0);
        assert(clone->m_timer.m_iDuration == 0);
        assert(clone->m_timer.m_bIsActive == 0);
        assert(g_allocSizes.size() == 2 && g_allocSizes[1] == 0x28);
        delete clone;
        delete task;
        assert(g_complexDtorCalls == 2);
    }

    // MakeAbortable always true, subtask never touched.
    ResetFakes();
    {
        Task task;
        for (int32 p : {0, 1, 2, 3, -1, 100})
            assert(task.MakeAbortable(nullptr, p, nullptr));
        task.m_pSubTask = Sub();
        assert(task.MakeAbortable(Ped(), 0, nullptr));
        assert(g_subAbortCalls == 0);
    }

    // CreateFirstSubTask with no subtask: RunAnim with
    // the ped anim group, anim 4, blend 4.0, no loop.
    ResetFakes();
    {
        Task task;
        CTask* sub = task.CreateFirstSubTask(Ped());
        CheckRunAnim(sub);
        assert(g_subTypeCalls == 0);
        std::free(sub);
    }
    // CreateFirstSubTask dispatches virtually to
    // CreateNextSubTask (slot 10 tail jump).
    ResetFakes();
    {
        Derived derived;
        g_nextSentinel = Sub();
        assert(derived.CreateFirstSubTask(Ped()) == Sub());
        g_nextSentinel = nullptr;
    }

    // CreateNextSubTask after type 203: RunAnim again,
    // GetTaskType called once.
    ResetFakes();
    {
        Task task;
        task.m_pSubTask = Sub();
        g_subType = 203;
        CTask* sub = task.CreateNextSubTask(Ped());
        CheckRunAnim(sub);
        assert(g_subTypeCalls == 1);
        std::free(sub);
    }

    // CreateNextSubTask after type 400: inline
    // StandStill, random duration 3000..4999 from the
    // real rand() (seeded twice for a known value),
    // GetTaskType called twice.
    ResetFakes();
    {
        Task task;
        task.m_pSubTask = Sub();
        g_subType = 400;
        std::srand(12345);
        float scaled = static_cast<float>(std::rand() & 0xFFFF);
        scaled = scaled * 1.52587890625e-05f;
        scaled = scaled * 2000.0f;
        const int32 expected = static_cast<int32>(scaled) + 3000;
        std::srand(12345);
        CTask* sub = task.CreateNextSubTask(Ped());
        assert(sub != nullptr);
        assert(g_allocSizes.back() == 0x28);
        assert(g_simpleCtorCalls == 1);
        assert(g_subTypeCalls == 2);
        assert(Get<void*>(sub, 0) ==
               reinterpret_cast<void*>(std::size_t(0x10)));
        assert(Get<void*>(sub, 0x8) == nullptr);
        assert(Get<int32>(sub, 0x10) == expected);
        assert(expected >= 3000 && expected <= 4999);
        assert(Get<uint64>(sub, 0x14) == 0);
        assert(Get<int16>(sub, 0x1C) == 0);
        assert(Get<uint8>(sub, 0x1E) == 0xAB);
        assert(Get<uint8>(sub, 0x1F) == 0xAB);
        assert(Get<int16>(sub, 0x20) == 0);
        assert(Get<uint8>(sub, 0x22) == 0xAB);
        assert(Get<uint8>(sub, 0x23) == 0xAB);
        assert(Near(Get<float>(sub, 0x24), 8.0f));
        std::free(sub);
    }

    // Any other subtask type finishes.
    ResetFakes();
    {
        Task task;
        task.m_pSubTask = Sub();
        for (int32 type : {224, 902, 0, -1}) {
            g_subType = type;
            g_subTypeCalls = 0;
            assert(task.CreateNextSubTask(Ped()) == nullptr);
            assert(g_subTypeCalls == 2);
        }
        assert(g_runAnimCalls == 0);
    }

    // ControlSubTask: red/amber (nonzero & 0xFF) keeps
    // the subtask without asking it to abort.
    ResetFakes();
    {
        Task task;
        task.m_pSubTask = Sub();
        for (int32 light : {1, 2, 0x102, -1}) {
            g_light = light;
            assert(task.ControlSubTask(Ped()) == Sub());
        }
        assert(g_subAbortCalls == 0);
        // Green (0, also 0x100 after the mask): abort
        // with priority 0; agreed -> nullptr.
        g_subAbortResult = true;
        for (int32 light : {0, 0x100}) {
            g_light = light;
            assert(task.ControlSubTask(Ped()) == nullptr);
        }
        assert(g_subAbortCalls == 2);
        assert(g_subAbortPed == g_ped);
        assert(g_subAbortPriority == 0);
        assert(g_subAbortEvent == nullptr);
        // Refused -> keep the subtask.
        g_light = 0;
        g_subAbortResult = false;
        assert(task.ControlSubTask(Ped()) == Sub());
        assert(g_subAbortCalls == 3);
    }

    // Serialize without fence: only the type, no timer.
    ResetFakes();
    {
        useDataFence = 0;
        Task task;
        task.m_timer.m_iDuration = 999;
        task.Serialize();
        assert(g_fenceCalls == 0);
        assert(g_serializeErrors == 0);
        std::size_t pos = 0;
        assert(ReadSave<int32>(pos) == 224);
        assert(pos == g_save.size());
    }
    // Serialize with fence: one fence before the type.
    ResetFakes();
    {
        useDataFence = 1;
        Task task;
        task.Serialize();
        useDataFence = 0;
        assert(g_fenceCalls == 1);
        std::size_t pos = 0;
        assert(ReadSave<uint16>(pos) == 0x1234);
        assert(ReadSave<int32>(pos) == 224);
        assert(pos == g_save.size());
    }
    // Serialize error path: GetTaskType called three
    // times (saved value, check, error argument).
    ResetFakes();
    {
        useDataFence = 0;
        Derived derived;
        g_typeSeq[0] = 111;
        g_typeSeq[1] = 222;
        g_typeSeq[2] = 333;
        g_typeSeqPos = 0;
        derived.Serialize();
        std::size_t pos = 0;
        assert(ReadSave<int32>(pos) == 111);
        assert(pos == g_save.size());
        assert(g_serializeErrors == 1);
        assert(g_serializeErrorArgs[0] == 224);
        assert(g_serializeErrorArgs[1] == 333);
        g_typeSeq[0] = g_typeSeq[1] = g_typeSeq[2] = 224;
        g_typeSeqPos = 0;
    }

    std::printf("all tests passed\n");
    return 0;
}
