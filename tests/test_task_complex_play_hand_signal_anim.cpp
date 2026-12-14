// Host tests for CTaskComplexPlayHandSignalAnim
// (source/game/Task/TaskComplexPlayHandSignalAnim.cpp).
// Recording fakes for every external; stubs for already-reversed
// symbols are weak (attribute in front of the definition), the
// rest are strong and live only here. No libc/libm/std:: stubs
// (malloc/free/rand are the real ones); the simple task's vtable
// is a weak extern in the .cpp and stays null here, so that
// vtable pointer reads as 0x10. The base-class typeinfo is
// provided like the other task tests. Reversed != verified:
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
#include <utility>
#include <vector>

#include "game/Task/TaskComplexPlayHandSignalAnim.h"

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

using Task = CTaskComplexPlayHandSignalAnim;

Raw g_ped, g_sub;
Raw g_modelInfo[4]; // models 394..397
void* g_subVtable[16];
int g_subType = 203;

std::vector<std::size_t> g_allocSizes;
std::vector<int32> g_addRef, g_removeRef, g_removeModel;
std::vector<std::pair<int32, int32>> g_requestModel;
std::vector<int32> g_addAnimBlockRef, g_removeAnimBlockRef;
std::vector<std::string> g_animBlockIndexNames;
int32 g_animBlockIndexResult = 7;
uint8 g_ikResult = 0;
int g_ikCalls = 0;
int32 g_ikArm = -1;
void* g_ikPed = nullptr;
struct StandStillCall {
    void* self;
    int32 time;
    bool a, b;
    float radius;
};
std::vector<StandStillCall> g_standStill;
std::vector<void*> g_sequenceCtors;
std::vector<std::pair<void*, void*>> g_sequenceAdds;
int g_taskSimpleCtorCalls = 0;
int g_fenceCalls = 0, g_serializeErrors = 0;
int32 g_serializeErrorArgs[2] = {};
std::vector<char> g_save, g_load;
std::size_t g_loadPos = 0;

int32 ModelIdOf(void* modelInfo) {
    for (int i = 0; i < 4; ++i)
        if (modelInfo == g_modelInfo[i].b)
            return 394 + i;
    return -1;
}
void SetModelRefCount(int32 model, uint16 refs) {
    Put<uint16>(g_modelInfo[model - 394].b, 0x22, refs);
}
uint16 ModelRefCount(int32 model) {
    return Get<uint16>(g_modelInfo[model - 394].b, 0x22);
}

extern "C" {
extern void* modelInfoPtrs[] asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
extern char animBlocks[] asm("_ZN12CAnimManager14ms_aAnimBlocksE");
extern char infoForModel[] asm("_ZN10CStreaming16ms_aInfoForModelE");
} // extern "C"

void SetStreamingStatus(int32 model, uint8 status) {
    infoForModel[model * 0x14 + 0x10] = static_cast<char>(status);
}
void SetAnimBlockRefs(int32 block, uint16 refs) {
    Put<uint16>(animBlocks + block * 0x20, 0x12, refs);
}

int32 FakeSubType(const void*) { return g_subType; }

void ResetFakes() {
    g_subType = 203;
    g_allocSizes.clear();
    g_addRef.clear();
    g_removeRef.clear();
    g_removeModel.clear();
    g_requestModel.clear();
    g_addAnimBlockRef.clear();
    g_removeAnimBlockRef.clear();
    g_animBlockIndexNames.clear();
    g_animBlockIndexResult = 7;
    g_ikResult = 0;
    g_ikCalls = 0;
    g_ikArm = -1;
    g_ikPed = nullptr;
    g_standStill.clear();
    g_sequenceCtors.clear();
    g_sequenceAdds.clear();
    g_taskSimpleCtorCalls = 0;
    g_fenceCalls = g_serializeErrors = 0;
    g_save.clear();
    g_load.clear();
    g_loadPos = 0;
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    std::memset(g_sub.b, 0, sizeof(g_sub.b));
    for (int i = 0; i < 4; ++i) {
        std::memset(g_modelInfo[i].b, 0, sizeof(g_modelInfo[i].b));
        modelInfoPtrs[394 + i] = g_modelInfo[i].b;
        SetModelRefCount(394 + i, 1);
    }
    std::memset(animBlocks, 0, 64 * 0x20);
    std::memset(infoForModel, 0, 26316 * 0x14);
    for (void*& slot : g_subVtable)
        slot = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    Put<void*>(g_sub.b, 0, g_subVtable);
    Task::ms_animBlock = -1;
}

CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
void SetPedModel(int16 model) { Put<int16>(g_ped.b, 0x32, model); }
void SetPedType(int32 type) { Put<int32>(g_ped.b, 0x720, type); }
Task* MakeTask(int32 animId = 320, float blend = 2.5f) {
    Task* task = new Task(static_cast<AnimationId>(animId), blend);
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    return task;
}
// Make the destructor a no-op for scenarios that do not test it.
void Neutralize(Task* task) {
    task->m_referencedLeft = 0;
    task->m_referencedRight = 0;
    task->m_referencedAnims = 0;
    for (int i = 0; i < 4; ++i)
        SetModelRefCount(394 + i, 1);
    Task::ms_animBlock = -1;
}
template <typename T>
void PushLoad(T value) {
    const char* p = reinterpret_cast<const char*>(&value);
    g_load.insert(g_load.end(), p, p + sizeof(T));
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
uint8 useDataFence asm("UseDataFence") = 0;
void* modelInfoPtrs[512] asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
char animBlocks[64 * 0x20] asm("_ZN12CAnimManager14ms_aAnimBlocksE");
char infoForModel[26316 * 0x14]
    asm("_ZN10CStreaming16ms_aInfoForModelE");
char ikChainMan[16] asm("g_ikChainMan");
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubSequenceCtor(void* self)
    asm("_ZN20CTaskComplexSequenceC1Ev");
__attribute__((weak)) void StubSequenceCtor(void* self) {
    g_sequenceCtors.push_back(self);
}
__attribute__((weak)) void StubSequenceAddTask(void* self,
                                               void* task)
    asm("_ZN20CTaskComplexSequence7AddTaskEP5CTask");
__attribute__((weak)) void StubSequenceAddTask(void* self,
                                               void* task) {
    g_sequenceAdds.emplace_back(self, task);
}
__attribute__((weak)) void StubModelAddRef(void* modelInfo)
    asm("_ZN14CBaseModelInfo6AddRefEv");
__attribute__((weak)) void StubModelAddRef(void* modelInfo) {
    const int32 model = ModelIdOf(modelInfo);
    g_addRef.push_back(model);
    SetModelRefCount(model, ModelRefCount(model) + 1);
}
__attribute__((weak)) void StubModelRemoveRef(void* modelInfo)
    asm("_ZN14CBaseModelInfo9RemoveRefEv");
__attribute__((weak)) void StubModelRemoveRef(void* modelInfo) {
    const int32 model = ModelIdOf(modelInfo);
    g_removeRef.push_back(model);
    SetModelRefCount(model, ModelRefCount(model) - 1);
}
__attribute__((weak)) void StubRequestModel(int32 model,
                                            int32 flags)
    asm("_ZN10CStreaming12RequestModelEii");
__attribute__((weak)) void StubRequestModel(int32 model,
                                            int32 flags) {
    g_requestModel.emplace_back(model, flags);
}
__attribute__((weak)) void StubRemoveModel(int32 model)
    asm("_ZN10CStreaming11RemoveModelEi");
__attribute__((weak)) void StubRemoveModel(int32 model) {
    g_removeModel.push_back(model);
}
__attribute__((weak)) int32 StubGetAnimBlockIndex(const char* name)
    asm("_ZN12CAnimManager22GetAnimationBlockIndexEPKc");
__attribute__((weak)) int32 StubGetAnimBlockIndex(const char* name) {
    g_animBlockIndexNames.emplace_back(name);
    return g_animBlockIndexResult;
}
__attribute__((weak)) void StubAddAnimBlockRef(int32 block)
    asm("_ZN12CAnimManager15AddAnimBlockRefEi");
__attribute__((weak)) void StubAddAnimBlockRef(int32 block) {
    g_addAnimBlockRef.push_back(block);
}
__attribute__((weak)) void StubRemoveAnimBlockRef(int32 block)
    asm("_ZN12CAnimManager18RemoveAnimBlockRefEi");
__attribute__((weak)) void StubRemoveAnimBlockRef(int32 block) {
    g_removeAnimBlockRef.push_back(block);
}
__attribute__((weak)) uint8 StubIkIsArmPointing(void*, int32 arm,
                                                void* ped)
    asm("_ZN16IKChainManager_c13IsArmPointingEiP4CPed");
__attribute__((weak)) uint8 StubIkIsArmPointing(void*, int32 arm,
                                                void* ped) {
    ++g_ikCalls;
    g_ikArm = arm;
    g_ikPed = ped;
    return g_ikResult;
}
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
bool StubMakeAbortable(void*, void*, int32, const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
bool StubMakeAbortable(void*, void*, int32, const void*) {
    return false;
}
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
void StubStandStillCtor(void* self, int32 time, bool a, bool b,
                        float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void StubStandStillCtor(void* self, int32 time, bool a, bool b,
                        float radius) {
    g_standStill.push_back({self, time, a, b, radius});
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
    assert(Task::ms_animBlock == -1); // .data init, TERAMATI

    // Ctor / Clone / GetTaskType. Poisoned allocation: only the
    // three referenced bits are cleared, fat bit + unused bits
    // survive (0xAB & 0xF8 == 0xA8).
    ResetFakes();
    {
        Task* task = MakeTask(321, 2.5f);
        assert(task->GetTaskType() == 426);
        assert(task->m_animId == 321 && task->m_fBlendDelta == 2.5f);
        assert(Get<uint8>(task, 0x20) == 0xA8);
        assert(task->m_referencedLeft == 0 &&
               task->m_referencedRight == 0 &&
               task->m_referencedAnims == 0 &&
               task->m_useFatHands == 1);
        task->m_useFatHands = 0;
        Task* clone = static_cast<Task*>(task->Clone());
        assert(clone->m_animId == 321 &&
               clone->m_fBlendDelta == 2.5f);
        assert(clone->m_pSubTask == nullptr);
        // Clone does not copy m_useFatHands: poison shows again.
        assert(Get<uint8>(clone, 0x20) == 0xA8);
        assert(g_allocSizes.size() == 2 &&
               g_allocSizes[0] == 0x28 && g_allocSizes[1] == 0x28);
        delete clone;
        delete task;
        assert(g_removeRef.empty() && g_removeModel.empty() &&
               g_removeAnimBlockRef.empty());
    }

    // GetAnimIdForPed / UseFatHands tables.
    ResetFakes();
    {
        Task* task = MakeTask();
        const struct {
            int32 type, anim;
        } cases[] = {{7, 320},  {8, 321},  {9, 322},  {10, 323},
                     {11, 324}, {12, 323}, {13, 323}, {14, -1},
                     {15, 323}, {0, 323},  {-1, 323}, {100, 323}};
        for (const auto& c : cases) {
            SetPedType(c.type);
            assert(task->GetAnimIdForPed(Ped()) == c.anim);
        }
        const struct {
            int16 model;
            uint8 fat;
        } models[] = {{102, 0}, {103, 1}, {104, 0}, {105, 1},
                      {106, 0}, {107, 1}, {108, 0}, {0, 0},
                      {-1, 0}};
        for (const auto& m : models) {
            SetPedModel(m.model);
            assert(task->UseFatHands(Ped()) == m.fat);
        }
        delete task;
    }

    // CreateFirstSubTask / CreateNextSubTask.
    ResetFakes();
    {
        Task* task = MakeTask(-1);
        g_ikResult = 1;
        SetPedType(7);
        assert(task->CreateFirstSubTask(Ped()) == nullptr);
        assert(task->m_animId == -1);
        assert(g_ikCalls == 1 && g_ikArm == 1 &&
               g_ikPed == g_ped.b);
        g_ikResult = 0;
        // Invalid ped types for the -1 path (12/13 differ from
        // GetAnimIdForPed).
        for (int32 type : {6, 10, 12, 13, 15, 0}) {
            SetPedType(type);
            assert(task->CreateFirstSubTask(Ped()) == nullptr);
            assert(task->m_animId == -1);
        }
        assert(g_standStill.empty());
        const struct {
            int32 type, anim;
        } cases[] = {{7, 320}, {8, 321}, {9, 322},
                     {11, 324}, {14, 323}};
        for (const auto& c : cases) {
            task->m_animId = static_cast<AnimationId>(-1);
            SetPedType(c.type);
            SetPedModel(105);
            CTask* sub = task->CreateFirstSubTask(Ped());
            assert(sub != nullptr);
            assert(task->m_animId == c.anim);
            assert(task->m_useFatHands == 1);
            const auto& call = g_standStill.back();
            assert(call.self == sub && call.time == 0 && call.a &&
                   !call.b && call.radius == 8.0f);
            assert(g_allocSizes.back() == 0x28);
            std::free(sub);
        }
        // Preset anim: ped type never consulted, fat recomputed.
        task->m_animId = static_cast<AnimationId>(999);
        SetPedType(12);
        SetPedModel(104);
        CTask* sub = task->CreateFirstSubTask(Ped());
        assert(sub != nullptr && task->m_animId == 999 &&
               task->m_useFatHands == 0);
        std::free(sub);
        assert(task->CreateNextSubTask(Ped()) == nullptr);
        delete task;
    }

    // CreateSubTask.
    ResetFakes();
    {
        Task* task = MakeTask(322, 1.25f);
        task->m_useFatHands = 1;
        assert(task->CreateSubTask(0) == nullptr);
        assert(task->CreateSubTask(426) == nullptr);
        assert(task->CreateSubTask(-1) == nullptr);
        CTask* sub = task->CreateSubTask(203);
        assert(sub != nullptr && g_allocSizes.back() == 0x28);
        assert(g_standStill.back().time == 0 &&
               g_standStill.back().a);
        std::free(sub);

        std::srand(42);
        const int32 expectedTime = static_cast<int32>(
            static_cast<float>(std::rand() & 0xFFFF) *
            1.52587890625e-05f * 1500.0f);
        std::srand(42);
        g_allocSizes.clear();
        CTask* sequence = task->CreateSubTask(425);
        assert(sequence != nullptr);
        assert((g_allocSizes ==
                std::vector<std::size_t>{0x70, 0x28, 0x38}));
        assert(g_sequenceCtors.size() == 1 &&
               g_sequenceCtors[0] == sequence);
        assert(g_sequenceAdds.size() == 2 &&
               g_sequenceAdds[0].first == sequence &&
               g_sequenceAdds[1].first == sequence);
        void* stand = g_sequenceAdds[0].second;
        void* simple = g_sequenceAdds[1].second;
        assert(g_standStill.back().self == stand &&
               g_standStill.back().time == expectedTime &&
               !g_standStill.back().a && !g_standStill.back().b &&
               g_standStill.back().radius == 8.0f);
        assert(g_taskSimpleCtorCalls == 1);
        assert(Get<void*>(simple, 0) ==
               reinterpret_cast<void*>(std::size_t(0x10))); // weak vt
        assert(Get<void*>(simple, 0x10) == nullptr);
        assert(Get<uint8>(simple, 0x18) == 0xA8);
        assert(Get<uint8>(simple, 0x19) == 0xAB); // untouched
        assert(Get<int32>(simple, 0x1C) == 322);
        assert(Get<float>(simple, 0x20) == 1.25f);
        assert(Get<uint8>(simple, 0x24) == 1);
        assert(Get<uint8>(simple, 0x25) == 0xAB); // untouched
        assert(Get<void*>(simple, 0x28) == nullptr);
        assert(Get<void*>(simple, 0x30) == nullptr);
        std::free(stand);
        std::free(simple);
        std::free(sequence);
        delete task;
    }

    // ControlSubTask: nothing loaded -> request both hands.
    ResetFakes();
    {
        Task* task = MakeTask();
        task->m_useFatHands = 0;
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        assert((g_requestModel ==
                std::vector<std::pair<int32, int32>>{{394, 8},
                                                     {395, 8}}));
        assert(g_addRef.empty() && g_animBlockIndexNames.empty());
        assert(task->m_referencedLeft == 0 &&
               task->m_referencedRight == 0);
        // Status 2 is not "loaded" either.
        SetStreamingStatus(394, 2);
        SetStreamingStatus(395, 2);
        task->ControlSubTask(Ped());
        assert(g_requestModel.size() == 4);
        delete task;
    }

    // ControlSubTask: hands load, then anim block, then 425.
    ResetFakes();
    {
        Task* task = MakeTask();
        task->m_useFatHands = 0;
        SetStreamingStatus(394, 1);
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        assert((g_addRef == std::vector<int32>{394}));
        assert((g_requestModel ==
                std::vector<std::pair<int32, int32>>{{395, 8}}));
        // Left already referenced: no second AddRef.
        task->ControlSubTask(Ped());
        assert(g_addRef.size() == 1 && g_requestModel.size() == 2);

        SetStreamingStatus(395, 1);
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        assert((g_addRef == std::vector<int32>{394, 395}));
        assert((g_animBlockIndexNames ==
                std::vector<std::string>{"ghands"}));
        assert(Task::ms_animBlock == 7);
        // Anim block not loaded yet: requested by streaming id.
        assert(g_requestModel.back() ==
               std::make_pair(int32(25582), int32(8)));
        assert(task->m_referencedAnims == 0);

        SetStreamingStatus(25582, 1);
        g_subType = 203;
        CTask* next = task->ControlSubTask(Ped());
        assert(next != nullptr &&
               next != reinterpret_cast<CTask*>(g_sub.b));
        assert((g_addAnimBlockRef == std::vector<int32>{7}));
        assert(task->m_referencedAnims == 1);
        assert(g_sequenceCtors.size() == 1 &&
               g_sequenceCtors[0] == next);
        for (const auto& add : g_sequenceAdds)
            std::free(add.second);
        std::free(next);
        // No second AddAnimBlockRef; non-203 subtask kept.
        g_subType = 999;
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        assert(g_addAnimBlockRef.size() == 1);
        assert(g_animBlockIndexNames.size() == 1);
        Neutralize(task);
        delete task;
    }

    // ControlSubTask: fat hands use models 396/397.
    ResetFakes();
    {
        Task* task = MakeTask();
        task->m_useFatHands = 1;
        SetStreamingStatus(396, 1);
        SetStreamingStatus(397, 1);
        Task::ms_animBlock = 3;
        SetStreamingStatus(25578, 1);
        g_subType = 999;
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        assert((g_addRef == std::vector<int32>{396, 397}));
        assert((g_addAnimBlockRef == std::vector<int32>{3}));
        assert(g_animBlockIndexNames.empty());
        Neutralize(task);
        delete task;
    }

    // ControlSubTask quirk: referencedAnims already set but hands
    // not referenced -> still jumps to CreateSubTask(425).
    ResetFakes();
    {
        Task* task = MakeTask();
        task->m_useFatHands = 0;
        task->m_referencedAnims = 1;
        g_subType = 203;
        CTask* next = task->ControlSubTask(Ped());
        assert(next != nullptr && g_sequenceCtors.size() == 1);
        assert(g_requestModel.size() == 2);
        for (const auto& add : g_sequenceAdds)
            std::free(add.second);
        std::free(next);
        Neutralize(task);
        delete task;
    }

    // Destructor: everything referenced.
    ResetFakes();
    {
        Task* task = MakeTask();
        task->m_useFatHands = 0;
        task->m_referencedLeft = 1;
        task->m_referencedRight = 1;
        task->m_referencedAnims = 1;
        Task::ms_animBlock = 7;
        delete task;
        assert((g_removeRef == std::vector<int32>{394, 395}));
        assert((g_removeAnimBlockRef == std::vector<int32>{7}));
        assert(g_removeModel.empty());
    }
    // Destructor: fat, left referenced only; its ref count drops
    // to 0 in RemoveRef, anim block unreferenced -> RemoveModel.
    ResetFakes();
    {
        Task* task = MakeTask();
        task->m_useFatHands = 1;
        task->m_referencedLeft = 1;
        SetModelRefCount(396, 1);
        SetModelRefCount(397, 5);
        Task::ms_animBlock = 7;
        SetAnimBlockRefs(7, 0);
        delete task;
        assert((g_removeRef == std::vector<int32>{396}));
        assert(g_removeAnimBlockRef.empty());
        assert((g_removeModel == std::vector<int32>{25582}));
    }
    // Destructor: nothing referenced, both hand models still
    // referenced elsewhere -> anim model kept.
    ResetFakes();
    {
        Task* task = MakeTask();
        task->m_useFatHands = 0;
        SetModelRefCount(394, 2);
        SetModelRefCount(395, 1);
        Task::ms_animBlock = 7;
        SetAnimBlockRefs(7, 0);
        delete task;
        assert(g_removeRef.empty() && g_removeModel.empty() &&
               g_removeAnimBlockRef.empty());
    }
    // Destructor: a hand ref count is 0 but ms_animBlock is -1,
    // or the block still has refs -> no RemoveModel.
    ResetFakes();
    {
        Task* task = MakeTask();
        task->m_useFatHands = 0;
        SetModelRefCount(394, 0);
        delete task;
        assert(g_removeModel.empty());

        task = MakeTask();
        task->m_useFatHands = 0;
        SetModelRefCount(395, 0);
        Task::ms_animBlock = 7;
        SetAnimBlockRefs(7, 3);
        delete task;
        assert(g_removeModel.empty());
    }
    // Destructor quirk: referencedAnims with ms_animBlock == -1
    // still calls RemoveAnimBlockRef(-1).
    ResetFakes();
    {
        Task* task = MakeTask();
        task->m_referencedAnims = 1;
        delete task;
        assert((g_removeAnimBlockRef == std::vector<int32>{-1}));
        assert(g_removeModel.empty());
    }

    // Serialize / CreateTask, with and without data fence.
    ResetFakes();
    {
        Task* task = MakeTask(324, -0.5f);
        useDataFence = 1;
        task->Serialize();
        assert(g_fenceCalls == 3);
        assert(g_save.size() == 12);
        assert(Get<int32>(g_save.data(), 0) == 426);
        assert(Get<int32>(g_save.data(), 4) == 324);
        assert(Get<float>(g_save.data(), 8) == -0.5f);
        delete task;

        PushLoad<uint16>(0xBEEF);
        PushLoad<int32>(320);
        PushLoad<uint16>(0xBEEF);
        PushLoad<float>(3.25f);
        Task* loaded = static_cast<Task*>(Task::CreateTask());
        assert(loaded->m_animId == 320 &&
               loaded->m_fBlendDelta == 3.25f);
        assert(useDataFence == 1); // restored after each fence
        assert(g_loadPos == g_load.size());
        delete loaded;

        useDataFence = 0;
        g_load.clear();
        g_loadPos = 0;
        PushLoad<int32>(-1);
        PushLoad<float>(0.0f);
        loaded = static_cast<Task*>(Task::CreateTask());
        assert(loaded->m_animId == -1 &&
               loaded->m_fBlendDelta == 0.0f);
        delete loaded;
    }
    // Serialize error path via a subclass with a wrong type.
    ResetFakes();
    {
        struct BadTask : Task {
            BadTask() : Task(static_cast<AnimationId>(320), 1.0f) {}
            int32 GetTaskType() const override { return 1; }
        };
        BadTask* task = new BadTask();
        task->Serialize();
        assert(g_save.size() == 4 &&
               Get<int32>(g_save.data(), 0) == 1);
        assert(g_serializeErrors == 1 &&
               g_serializeErrorArgs[0] == 426 &&
               g_serializeErrorArgs[1] == 1);
        Neutralize(task);
        delete task;
    }

    std::printf("test_task_complex_play_hand_signal_anim: OK\n");
    return 0;
}
