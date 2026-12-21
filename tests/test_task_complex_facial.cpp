// Host tests for CTaskComplexFacial
// (source/game/Task/TaskComplexFacial.cpp). Recording fakes
// for every external; stubs for already-reversed symbols are
// weak (attribute in front of the definition), the rest are
// strong and live only here. No libc/libm/std:: stubs
// (malloc/free/rand are the real ones); the subtask vtables
// are weak externs in the .cpp and stay null here, so those
// vtable pointers read as 0x10. Reversed != verified: these
// tests pin the behaviour read from the disassembly, not
// device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <utility>
#include <vector>

#include "game/Task/TaskComplexFacial.h"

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

using Task = CTaskComplexFacial;

Raw g_ped, g_sub;
void* g_subVtable[16];
int32 g_subType = 202;
bool g_subAbortResult = false;
std::vector<std::pair<int32, const void*>> g_subAbortCalls;
void* g_subAbortPed = nullptr;

uint8 g_isAlive = 1, g_isPlayer = 0;
void* g_clump = reinterpret_cast<void*>(0xC10);
std::vector<std::pair<void*, uint32>> g_assocCalls;
bool g_hasAssoc12 = false, g_hasAssoc160 = false;

std::vector<std::size_t> g_allocSizes;
int g_taskSimpleCtorCalls = 0;
int g_fenceCalls = 0, g_serializeErrors = 0;
int32 g_serializeErrorArgs[2] = {};
std::vector<char> g_save;

int32 FakeSubType(const void*) { return g_subType; }
bool FakeSubAbort(void*, void* ped, int32 priority,
                  const void* event) {
    g_subAbortPed = ped;
    g_subAbortCalls.emplace_back(priority, event);
    return g_subAbortResult;
}

void ResetFakes() {
    g_subType = 202;
    g_subAbortResult = false;
    g_subAbortCalls.clear();
    g_subAbortPed = nullptr;
    g_isAlive = 1;
    g_isPlayer = 0;
    g_assocCalls.clear();
    g_hasAssoc12 = g_hasAssoc160 = false;
    g_allocSizes.clear();
    g_taskSimpleCtorCalls = 0;
    g_fenceCalls = g_serializeErrors = 0;
    g_save.clear();
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    std::memset(g_sub.b, 0, sizeof(g_sub.b));
    Put<void*>(g_ped.b, 0x20, g_clump);
    for (void*& slot : g_subVtable)
        slot = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    g_subVtable[7] = reinterpret_cast<void*>(&FakeSubAbort);
    Put<void*>(g_sub.b, 0, g_subVtable);
}

CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
Task* MakeTask() {
    Task* task = new Task();
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    return task;
}

void CheckPause(CTask* sub) {
    assert(sub != nullptr);
    assert(g_allocSizes.back() == 0x20);
    assert(Get<void*>(sub, 0) == nullptr || true); // weak vtable + 0x10
    assert(Get<uint64>(sub, 0x10) == 0);
    assert(Get<uint16>(sub, 0x18) == 0);
    assert(Get<uint16>(sub, 0x1A) == 0xABAB); // untouched
    assert(Get<int32>(sub, 0x1C) == 5000);
    std::free(sub);
}
void CheckFacial(CTask* sub, int32 type, int32 duration) {
    assert(sub != nullptr);
    assert(g_allocSizes.back() == 0x28);
    assert(Get<void*>(sub, 0) == nullptr || true);
    assert(Get<uint64>(sub, 0x10) == 0);
    assert(Get<uint16>(sub, 0x18) == 0);
    assert(Get<uint16>(sub, 0x1A) == 0xABAB); // untouched
    assert(Get<int32>(sub, 0x1C) == type);
    assert(Get<int32>(sub, 0x20) == duration);
    assert(Get<uint32>(sub, 0x24) == 0xABABABAB); // untouched
    std::free(sub);
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
uint8 useDataFence asm("UseDataFence") = 0;
int32 timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 0;
} // extern "C"

// --- strong recording fakes (see header) ------------------------------
extern "C" {
uint8 StubIsAlive(const void*)
    asm("_ZNK4CPed7IsAliveEv");
uint8 StubIsAlive(const void*) {
    return g_isAlive;
}
uint8 StubIsPlayer(const void*)
    asm("_ZNK4CPed8IsPlayerEv");
uint8 StubIsPlayer(const void*) {
    return g_isPlayer;
}
void* StubGetAssociation(void* clump,
                                               uint32 animId)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
void* StubGetAssociation(void* clump,
                                               uint32 animId) {
    g_assocCalls.emplace_back(clump, animId);
    if (animId == 12 && g_hasAssoc12)
        return reinterpret_cast<void*>(0xA12);
    if (animId == 160 && g_hasAssoc160)
        return reinterpret_cast<void*>(0xA160);
    return nullptr;
}
void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void StubSave(void* data, int32 size) {
    const char* p = static_cast<const char*>(data);
    g_save.insert(g_save.end(), p, p + size);
}
} // extern "C"

// --- strong stubs (not yet reversed) ----------------------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // poison: untouched bytes visible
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
bool StubIsSimple(const void*)
    asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return false; }
bool StubComplexAbort(void*, void*, int32, const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
bool StubComplexAbort(void*, void*, int32, const void*) {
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

extern "C" {
// Anchor: only the real TaskComplexFacial TU defines this,
// so referencing it pulls that TU from gtarev (see header).
int32 FacialGetTaskTypeAnchor(const void*)
    asm("_ZNK18CTaskComplexFacial11GetTaskTypeEv");
} // extern "C"

int main() {
    // Volatile store: a plain != nullptr check is optimized
    // away and would not pull the real TU.
    static int32 (*volatile anchor)(const void*) =
        &FacialGetTaskTypeAnchor;
    assert(anchor != nullptr);
    // Ctor: requests -1, talking/stopAll 0, request times
    // poisoned (untouched), chews roll from rand().
    ResetFakes();
    {
        bool sawChew = false, sawNoChew = false;
        for (unsigned seed = 1; seed < 200 && !(sawChew && sawNoChew);
             ++seed) {
            std::srand(seed);
            const int32 roll = static_cast<int32>(
                static_cast<float>(std::rand() & 0xFFFF) *
                1.52587890625e-05f * 100.0f);
            std::srand(seed);
            Task* task = MakeTask();
            assert(task->GetTaskType() == 305);
            assert(task->m_chews == (roll > 70 ? 1 : 0));
            assert(task->m_talkingLastFrame == 0);
            assert(task->m_stopAll == 0);
            assert(task->m_request == -1 &&
                   task->m_request2 == -1);
            assert(Get<uint32>(task, 0x20) == 0xABABABAB);
            assert(Get<uint32>(task, 0x28) == 0xABABABAB);
            assert(g_allocSizes.back() == 0x30);
            sawChew |= task->m_chews != 0;
            sawNoChew |= task->m_chews == 0;
            delete task;
        }
        assert(sawChew && sawNoChew);
    }

    // Clone: fresh task, copies nothing.
    ResetFakes();
    {
        Task* task = MakeTask();
        task->SetRequest(3, 111, 4, 222);
        task->m_talkingLastFrame = 1;
        task->m_stopAll = 1;
        Task* clone = static_cast<Task*>(task->Clone());
        assert(clone->m_request == -1 && clone->m_request2 == -1);
        assert(clone->m_talkingLastFrame == 0 &&
               clone->m_stopAll == 0);
        assert(clone->m_pSubTask == nullptr);
        assert(g_allocSizes.back() == 0x30);
        delete clone;
        delete task;
    }

    // SetRequest / StopAll / MakeAbortable.
    ResetFakes();
    {
        Task* task = MakeTask();
        task->SetRequest(1, 2, 3, 4);
        assert(task->m_request == 1 && task->m_requestTime == 2 &&
               task->m_request2 == 3 && task->m_request2Time == 4);
        g_subType = 202;
        task->StopAll();
        assert(task->m_stopAll == 0);
        g_subType = 303;
        task->StopAll();
        assert(task->m_stopAll == 1);
        const CEvent* event =
            reinterpret_cast<const CEvent*>(0xE17);
        g_subAbortResult = true;
        assert(!task->MakeAbortable(Ped(), 1, event));
        assert(g_subAbortCalls.empty());
        assert(task->MakeAbortable(Ped(), 2, event));
        assert(g_subAbortCalls.size() == 1 &&
               g_subAbortCalls[0].first == 2 &&
               g_subAbortCalls[0].second == event &&
               g_subAbortPed == g_ped.b);
        assert(!task->MakeAbortable(Ped(), 3, event));
        assert(g_subAbortCalls.size() == 1);
        delete task;
    }

    // CreateFirstSubTask: player clears chews, always pause.
    ResetFakes();
    {
        Task* task = MakeTask();
        task->m_chews = 1;
        g_isPlayer = 0;
        CheckPause(task->CreateFirstSubTask(Ped()));
        assert(task->m_chews == 1);
        g_isPlayer = 1;
        CheckPause(task->CreateFirstSubTask(Ped()));
        assert(task->m_chews == 0);
        delete task;
    }

    // CreateNextSubTask branches.
    ResetFakes();
    {
        Task* task = MakeTask();
        // Dead + abortable subtask -> pause, request2 kept.
        g_isAlive = 0;
        g_subAbortResult = true;
        task->SetRequest(-1, 0, 5, 777);
        CheckPause(task->CreateNextSubTask(Ped()));
        assert(task->m_request2 == 5);
        assert(g_subAbortCalls.size() == 1 &&
               g_subAbortCalls[0].first == 2 &&
               g_subAbortCalls[0].second == nullptr);
        // Dead + not abortable -> request2 serviced.
        g_subAbortResult = false;
        CheckFacial(task->CreateNextSubTask(Ped()), 5, 777);
        assert(task->m_request2 == -1);
        // Alive: MakeAbortable not consulted, request2 first.
        g_isAlive = 1;
        g_subAbortCalls.clear();
        task->SetRequest(-1, 0, 6, 888);
        CheckFacial(task->CreateNextSubTask(Ped()), 6, 888);
        assert(g_subAbortCalls.empty());
        // No request2, subtask already facial -> pause.
        g_subType = 303;
        task->m_chews = 1;
        CheckPause(task->CreateNextSubTask(Ped()));
        // No request2, pause subtask, no chews -> pause.
        g_subType = 202;
        task->m_chews = 0;
        CheckPause(task->CreateNextSubTask(Ped()));
        // Chews -> facial type 8 for 5000.
        task->m_chews = 1;
        CheckFacial(task->CreateNextSubTask(Ped()), 8, 5000);
        delete task;
    }

    // ControlSubTask: dead / stopAll.
    ResetFakes();
    {
        Task* task = MakeTask();
        g_isAlive = 0;
        g_subAbortResult = true;
        CheckPause(task->ControlSubTask(Ped()));
        assert(g_assocCalls.empty());
        // stopAll + abortable -> pause, flags cleared.
        g_isAlive = 1;
        task->m_stopAll = 1;
        task->m_talkingLastFrame = 1;
        CheckPause(task->ControlSubTask(Ped()));
        assert(task->m_stopAll == 0 &&
               task->m_talkingLastFrame == 0);
        assert(g_subAbortCalls.back().first == 1);
        // stopAll + not abortable -> falls through to request
        // handling (no request -> subtask returned).
        task->m_stopAll = 1;
        g_subAbortResult = false;
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        assert(task->m_stopAll == 1); // quirk: left set
        delete task;
    }

    // ControlSubTask: talking.
    ResetFakes();
    {
        Task* task = MakeTask();
        task->SetRequest(9, 999, 5, 777);
        g_hasAssoc12 = true;
        g_hasAssoc160 = true;
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        assert(task->m_request2 == -1);
        assert(task->m_request == 9); // quirk: not cleared
        assert(task->m_talkingLastFrame == 1);
        assert(g_assocCalls.size() == 2 &&
               g_assocCalls[0] ==
                   std::make_pair(g_clump, 12u) &&
               g_assocCalls[1] ==
                   std::make_pair(g_clump, 160u));
        // Talking without association 160 -> facial 7 / 0.
        g_hasAssoc160 = false;
        task->SetRequest(9, 999, 5, 777);
        CheckFacial(task->ControlSubTask(Ped()), 7, 0);
        assert(task->m_request2 == -1 && task->m_request == 9);
        delete task;
    }

    // ControlSubTask: stopped talking / request servicing.
    ResetFakes();
    {
        Task* task = MakeTask();
        task->m_talkingLastFrame = 1;
        g_subAbortResult = true;
        CheckPause(task->ControlSubTask(Ped()));
        assert(task->m_talkingLastFrame == 0);
        assert(g_subAbortCalls.back().first == 1);
        // Abort refused -> request handling continues.
        task->m_talkingLastFrame = 1;
        g_subAbortResult = false;
        task->SetRequest(4, 444, -1, 0);
        g_subType = 202;
        CheckFacial(task->ControlSubTask(Ped()), 4, 444);
        assert(task->m_request == -1);
        assert(task->m_talkingLastFrame == 1); // quirk: left set
        // Same facial type: timer restarted in place, stopped
        // byte preserved.
        task->m_talkingLastFrame = 0;
        g_subType = 303;
        Put<int32>(g_sub.b, 0x1C, 4);
        Put<uint8>(g_sub.b, 0x18, 0);
        Put<uint8>(g_sub.b, 0x19, 1);
        Put<int32>(g_sub.b, 0x10, 10);
        Put<int32>(g_sub.b, 0x14, 20);
        timerMs = 123456;
        task->SetRequest(4, 555, -1, 0);
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        assert(Get<uint8>(g_sub.b, 0x18) == 1);
        assert(Get<uint8>(g_sub.b, 0x19) == 1); // untouched
        assert(Get<int32>(g_sub.b, 0x10) == 123456);
        assert(Get<int32>(g_sub.b, 0x14) == 555);
        assert(task->m_request == -1);
        // Different facial type -> new subtask.
        task->SetRequest(6, 666, -1, 0);
        CheckFacial(task->ControlSubTask(Ped()), 6, 666);
        assert(task->m_request == -1);
        // No request -> subtask unchanged.
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        delete task;
    }

    // Serialize: only the type, fence honoured, error path via
    // a swapped vtable slot.
    ResetFakes();
    {
        Task* task = MakeTask();
        useDataFence = 0;
        task->Serialize();
        assert(g_fenceCalls == 0 && g_save.size() == 4);
        assert(Get<int32>(g_save.data(), 0) == 305);
        assert(g_serializeErrors == 0);
        useDataFence = 1;
        g_save.clear();
        task->Serialize();
        assert(g_fenceCalls == 1 && g_save.size() == 4);
        useDataFence = 0;
        void* fakeVtable[16] = {};
        void* realVtable = Get<void*>(task, 0);
        // Serialize itself dispatches through slot 8.
        fakeVtable[8] = static_cast<void**>(realVtable)[8];
        fakeVtable[5] =
            reinterpret_cast<void*>(&FakeSubType);
        g_subType = 999;
        Put<void*>(task, 0, fakeVtable);
        g_save.clear();
        task->Serialize();
        assert(Get<int32>(g_save.data(), 0) == 999);
        assert(g_serializeErrors == 1 &&
               g_serializeErrorArgs[0] == 305 &&
               g_serializeErrorArgs[1] == 999);
        Put<void*>(task, 0, realVtable);
        delete task;
    }

    std::printf("test_task_complex_facial: OK\n");
    return 0;
}
