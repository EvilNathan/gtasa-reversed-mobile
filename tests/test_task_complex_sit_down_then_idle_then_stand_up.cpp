// Host tests for CTaskComplexSitDownThenIdleThenStandUp
// (source/game/Task/TaskComplexSitDownThenIdleThenStandUp.cpp).
// Recording fakes for every external; stubs for already-reversed
// symbols are weak (attribute in front), the rest are strong and
// live only here. No libc/libm/std:: stubs (malloc/free are the
// real ones); the subtask vtables are weak externs in the .cpp
// and stay null here, so those vtable pointers read as 0x10 and
// SitDown vs StandUp (identical stores) cannot be told apart in
// this test — the GOT relocations in the binary pin which is
// which. The base-class typeinfo is provided like the other
// task tests. Reversed != verified: these tests pin the
// behaviour read from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "game/Task/TaskComplexSitDownThenIdleThenStandUp.h"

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

Raw g_ped, g_sub;
void* g_subVtable[16];
int g_subType = 203;
int g_subTypeCalls = 0;
bool g_subAbort = true;
int g_subAbortCalls = 0, g_subAbortPriority = -1;
void* g_subAbortPed = nullptr;
const void* g_subAbortEvent = nullptr;
const int32* g_durationWatch = nullptr;
int32 g_durationAtAbort = -1;
int32 FakeSubType(const void*) {
    ++g_subTypeCalls;
    return g_subType;
}
bool FakeSubAbort(const void*, void* ped, int32 priority,
                  const void* event) {
    ++g_subAbortCalls;
    g_subAbortPed = ped;
    g_subAbortPriority = priority;
    g_subAbortEvent = event;
    if (g_durationWatch)
        g_durationAtAbort = *g_durationWatch;
    return g_subAbort;
}

std::vector<std::size_t> g_allocSizes;
int g_taskSimpleCtorCalls = 0;
int g_fenceCalls = 0, g_serializeErrors = 0;
int32 g_serializeErrorArgs[2] = {};
std::vector<char> g_save, g_load;
std::size_t g_loadPos = 0;
int32 g_animIndex = 7;
std::vector<std::string> g_animIndexNames;
std::vector<int32> g_addRef, g_removeRef;
std::vector<int32> g_requestModel, g_requestFlags;

void ResetFakes() {
    g_subType = 203;
    g_subTypeCalls = 0;
    g_subAbort = true;
    g_subAbortCalls = 0;
    g_subAbortPriority = -1;
    g_subAbortPed = nullptr;
    g_subAbortEvent = nullptr;
    g_durationWatch = nullptr;
    g_durationAtAbort = -1;
    g_allocSizes.clear();
    g_taskSimpleCtorCalls = 0;
    g_fenceCalls = g_serializeErrors = 0;
    g_save.clear();
    g_load.clear();
    g_loadPos = 0;
    g_animIndex = 7;
    g_animIndexNames.clear();
    g_addRef.clear();
    g_removeRef.clear();
    g_requestModel.clear();
    g_requestFlags.clear();
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    std::memset(g_sub.b, 0, sizeof(g_sub.b));
    for (void*& slot : g_subVtable)
        slot = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    g_subVtable[7] = reinterpret_cast<void*>(&FakeSubAbort);
    Put<void*>(g_sub.b, 0, g_subVtable);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
using Task = CTaskComplexSitDownThenIdleThenStandUp;
void SetSub(Task* task) {
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
}
template <typename T>
void PushLoad(T value) {
    const char* p = reinterpret_cast<const char*>(&value);
    g_load.insert(g_load.end(), p, p + sizeof(T));
}
void CheckWeakVt(const void* sub) {
    assert(Get<void*>(sub, 0) ==
           reinterpret_cast<void*>(std::size_t(0x10)));
}
void CheckStandStill(CTask* sub) {
    assert(sub != nullptr);
    CheckWeakVt(sub);
    assert(Get<int32>(sub, 0x10) == 100);
    for (int off = 0x14; off < 0x1E; ++off)
        assert(Get<uint8>(sub, off) == 0);
    assert(Get<uint8>(sub, 0x1E) == 0xAB); // untouched (quirk)
    assert(Get<uint8>(sub, 0x1F) == 0xAB); // untouched (quirk)
    assert(Get<uint16>(sub, 0x20) == 0);
    assert(Get<uint8>(sub, 0x22) == 0xAB); // untouched (quirk)
    assert(Get<float>(sub, 0x24) == 8.0f);
    assert(g_allocSizes.back() == 0x28);
}
void CheckSitDownOrStandUp(CTask* sub, uint8 sitOnStep) {
    assert(sub != nullptr);
    CheckWeakVt(sub);
    assert(Get<uint8>(sub, 0x10) == sitOnStep);
    assert(Get<uint8>(sub, 0x11) == 0);
    assert(Get<uint8>(sub, 0x12) == 0xAB); // untouched (quirk)
    assert(Get<void*>(sub, 0x18) == nullptr);
    assert(g_allocSizes.back() == 0x20);
}
void CheckSitIdle(CTask* sub, int32 duration, uint8 sitOnStep) {
    assert(sub != nullptr);
    CheckWeakVt(sub);
    assert(Get<uint8>(sub, 0x10) == sitOnStep);
    assert(Get<uint8>(sub, 0x11) == 0xAB); // untouched (quirk)
    assert(Get<int32>(sub, 0x14) == duration);
    for (int off = 0x18; off < 0x2A; ++off)
        assert(Get<uint8>(sub, off) == 0);
    assert(Get<uint8>(sub, 0x2A) == 0xAB); // untouched (quirk)
    assert(g_allocSizes.back() == 0x30);
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
uint8 useDataFence asm("UseDataFence") = 0;
char animBlocksGlobal[180 * 0x20]
    asm("_ZN12CAnimManager14ms_aAnimBlocksE");
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSave(void* data, int32 size) {
    const char* p = static_cast<const char*>(data);
    g_save.insert(g_save.end(), p, p + size);
}
__attribute__((weak)) void StubLoad(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
__attribute__((weak)) void StubLoad(void* data, int32 size) {
    std::memcpy(data, g_load.data() + g_loadPos, size);
    g_loadPos += size;
}
__attribute__((weak)) int32 StubGetAnimIndex(const char* name)
    asm("_ZN12CAnimManager22GetAnimationBlockIndexEPKc");
__attribute__((weak)) int32 StubGetAnimIndex(const char* name) {
    g_animIndexNames.emplace_back(name);
    return g_animIndex;
}
__attribute__((weak)) void StubAddRef(int32 index)
    asm("_ZN12CAnimManager15AddAnimBlockRefEi");
__attribute__((weak)) void StubAddRef(int32 index) {
    g_addRef.push_back(index);
}
__attribute__((weak)) void StubRemoveRef(int32 index)
    asm("_ZN12CAnimManager18RemoveAnimBlockRefEi");
__attribute__((weak)) void StubRemoveRef(int32 index) {
    g_removeRef.push_back(index);
}
__attribute__((weak)) void StubRequestModel(int32 model,
                                            int32 flags)
    asm("_ZN10CStreaming12RequestModelEii");
__attribute__((weak)) void StubRequestModel(int32 model,
                                            int32 flags) {
    g_requestModel.push_back(model);
    g_requestFlags.push_back(flags);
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
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void* self) {
    ++g_taskSimpleCtorCalls;
    Put<void*>(self, 0x8, nullptr);
}
void StubFence() asm("_Z12AddDataFencev");
void StubFence() { ++g_fenceCalls; }
void StubSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32 expected, int32 actual) {
    ++g_serializeErrors;
    g_serializeErrorArgs[0] = expected;
    g_serializeErrorArgs[1] = actual;
}
} // extern "C"

int main() {
    // The .cpp reads animBlocksGlobal directly.
    auto setLoaded = [](int32 index, uint8 value) {
        animBlocksGlobal[index * 0x20 + 0x10] =
            static_cast<char>(value);
    };

    // Ctor / Clone / GetTaskType / ms_iDuration.
    ResetFakes();
    std::memset(animBlocksGlobal, 0, sizeof(animBlocksGlobal));
    {
        assert(Task::ms_iDuration == 20000);
        Task* task = new Task(5000, 1, 0);
        assert(task->GetTaskType() == 223);
        assert(task->m_iDuration == 5000);
        assert(task->m_sitOnStep == 1 && task->m_doInstantly == 0);
        assert(task->m_animsReferenced == 0);
        assert(Get<uint8>(task, 0x1F) == 0xAB); // pad untouched
        assert(task->m_pSubTask == nullptr &&
               task->m_pParent == nullptr);
        task->m_animsReferenced = 1;
        Task* clone = static_cast<Task*>(task->Clone());
        assert(clone->m_iDuration == 5000);
        assert(clone->m_sitOnStep == 1 &&
               clone->m_doInstantly == 0);
        assert(clone->m_animsReferenced == 0); // not copied
        assert(clone->m_pSubTask == nullptr);
        delete clone;
        assert(g_removeRef.empty()); // clone held no ref
        delete task;                 // original held one
        assert(g_animIndexNames.size() == 1 &&
               g_animIndexNames[0] == "attractors");
        assert(g_removeRef.size() == 1 && g_removeRef[0] == 7);
        assert(g_allocSizes.size() == 2 &&
               g_allocSizes[0] == 0x20 && g_allocSizes[1] == 0x20);
    }
    // Dtor without a held ref: no anim calls.
    ResetFakes();
    {
        Task* task = new Task(1, 0, 1);
        delete task;
        assert(g_animIndexNames.empty() && g_removeRef.empty());
    }

    // CreateFirstSubTask / CreateSubTask.
    ResetFakes();
    {
        Task* task = new Task(5000, 1, 0);
        CTask* sub = task->CreateFirstSubTask(Ped());
        CheckStandStill(sub);
        assert(g_taskSimpleCtorCalls == 1);
        std::free(sub);

        sub = task->CreateSubTask(220);
        CheckSitDownOrStandUp(sub, 1);
        std::free(sub);
        sub = task->CreateSubTask(221);
        CheckSitIdle(sub, 5000, 1);
        std::free(sub);
        sub = task->CreateSubTask(222);
        CheckSitDownOrStandUp(sub, 1);
        std::free(sub);
        for (int32 type : {203, 223, 1302, 0, -1})
            assert(task->CreateSubTask(type) == nullptr);
        delete task;
    }

    // CreateNextSubTask sequence.
    ResetFakes();
    {
        Task* task = new Task(5000, 1, 0);
        SetSub(task);
        // 203, sitOnStep but anims not referenced: wait.
        g_subType = 203;
        CTask* sub = task->CreateNextSubTask(Ped());
        CheckStandStill(sub);
        std::free(sub);
        // Referenced now: SitDown next.
        task->m_animsReferenced = 1;
        sub = task->CreateNextSubTask(Ped());
        CheckSitDownOrStandUp(sub, 1);
        std::free(sub);
        // doInstantly: straight to SitIdle.
        task->m_doInstantly = 1;
        sub = task->CreateNextSubTask(Ped());
        CheckSitIdle(sub, 5000, 1);
        std::free(sub);
        // No sitOnStep: no waiting even unreferenced.
        task->m_sitOnStep = 0;
        task->m_animsReferenced = 0;
        task->m_doInstantly = 0;
        sub = task->CreateNextSubTask(Ped());
        CheckSitDownOrStandUp(sub, 0);
        std::free(sub);

        g_subType = 220;
        sub = task->CreateNextSubTask(Ped());
        CheckSitIdle(sub, 5000, 0);
        std::free(sub);
        g_subType = 221;
        sub = task->CreateNextSubTask(Ped());
        CheckSitDownOrStandUp(sub, 0);
        std::free(sub);
        g_subType = 222;
        assert(task->CreateNextSubTask(Ped()) == nullptr);
        for (int32 type : {203 - 1, 223, 1302, 0}) {
            g_subType = type;
            assert(task->CreateNextSubTask(Ped()) == nullptr);
        }
        assert(g_subTypeCalls > 0);
        task->m_animsReferenced = 0;
        delete task;
    }

    // ControlSubTask anim-block handling.
    ResetFakes();
    std::memset(animBlocksGlobal, 0, sizeof(animBlocksGlobal));
    {
        Task* task = new Task(5000, 1, 0);
        SetSub(task);
        // Not loaded: request the model, stay unreferenced.
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        assert(g_animIndexNames.size() == 1 &&
               g_animIndexNames[0] == "attractors");
        assert(g_requestModel.size() == 1 &&
               g_requestModel[0] == 7 + 25575);
        assert(g_requestFlags[0] == 8);
        assert(g_addRef.empty() && task->m_animsReferenced == 0);
        // m_loaded == 2 is not == 1: still requests (quirk).
        setLoaded(7, 2);
        task->ControlSubTask(Ped());
        assert(g_requestModel.size() == 2 && g_addRef.empty());
        // Loaded: take the ref once.
        setLoaded(7, 1);
        task->ControlSubTask(Ped());
        assert(g_addRef.size() == 1 && g_addRef[0] == 7);
        assert(task->m_animsReferenced == 1);
        const std::size_t names = g_animIndexNames.size();
        task->ControlSubTask(Ped());
        assert(g_animIndexNames.size() == names); // no re-check
        delete task; // releases the ref
        assert(g_removeRef.size() == 1 && g_removeRef[0] == 7);
    }
    ResetFakes();
    {
        // sitOnStep clear: ControlSubTask is a plain pass-through.
        Task* task = new Task(5000, 0, 0);
        assert(task->ControlSubTask(Ped()) == nullptr);
        SetSub(task);
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        assert(g_animIndexNames.empty());
        delete task;
    }

    // MakeAbortable.
    ResetFakes();
    {
        const CEvent* event =
            reinterpret_cast<const CEvent*>(std::size_t(0x1234));
        Task* task = new Task(5000, 1, 0);
        SetSub(task);
        g_durationWatch = &task->m_iDuration;
        // Priority 2: straight through, duration kept.
        g_subAbort = true;
        assert(task->MakeAbortable(Ped(), 2, event));
        assert(g_subAbortCalls == 1 && g_subAbortPriority == 2);
        assert(g_subAbortPed == g_ped.b &&
               g_subAbortEvent == event);
        assert(task->m_iDuration == 5000);
        g_subAbort = false;
        assert(!task->MakeAbortable(Ped(), 2, event));
        // Other priorities: duration zeroed before the subtask
        // call, priority coerced to 0, result discarded.
        for (int32 priority : {0, 1, 3, -1}) {
            task->m_iDuration = 5000;
            g_subAbort = true;
            g_subAbortCalls = 0;
            assert(!task->MakeAbortable(Ped(), priority, event));
            assert(g_subAbortCalls == 1 &&
                   g_subAbortPriority == 0);
            assert(g_durationAtAbort == 0);
            assert(task->m_iDuration == 0);
        }
        delete task;
    }

    // Serialize / CreateTask round trip.
    ResetFakes();
    {
        Task* task = new Task(5000, 1, 0);
        useDataFence = 1;
        task->Serialize();
        assert(g_fenceCalls == 4);
        assert(g_save.size() == 10);
        int32 savedType, savedDuration;
        std::memcpy(&savedType, g_save.data(), 4);
        std::memcpy(&savedDuration, g_save.data() + 4, 4);
        assert(savedType == 223 && savedDuration == 5000);
        assert(static_cast<uint8>(g_save[8]) == 1);
        assert(static_cast<uint8>(g_save[9]) == 0);
        assert(g_serializeErrors == 0);
        delete task;

        const uint16 fence = 0;
        PushLoad(fence);
        PushLoad<int32>(7000);
        PushLoad(fence);
        PushLoad<uint8>(0);
        PushLoad(fence);
        PushLoad<uint8>(1);
        CTask* created = Task::CreateTask();
        Task* createdTask = static_cast<Task*>(created);
        assert(createdTask->m_iDuration == 7000);
        assert(createdTask->m_sitOnStep == 0);
        assert(createdTask->m_doInstantly == 1);
        assert(createdTask->m_animsReferenced == 0);
        assert(useDataFence == 1); // restored after each fence
        delete created;
        useDataFence = 0;
    }
    ResetFakes();
    {
        // No fence: no AddDataFence, plain loads.
        Task* task = new Task(3000, 0, 1);
        task->Serialize();
        assert(g_fenceCalls == 0);
        assert(g_save.size() == 10);
        delete task;
        PushLoad<int32>(3000);
        PushLoad<uint8>(0);
        PushLoad<uint8>(1);
        CTask* created = Task::CreateTask();
        assert(static_cast<Task*>(created)->m_iDuration == 3000);
        delete created;
    }

    std::printf("all tests passed\n");
    return 0;
}
