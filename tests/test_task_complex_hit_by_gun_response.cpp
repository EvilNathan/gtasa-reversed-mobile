// Host tests for CTaskComplexHitByGunResponse
// (source/game/Task/TaskComplexHitByGunResponse.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front of
// the out-of-line definition), the rest are strong and live
// only here. No libc/libm/std:: stubs (malloc/free are the
// real ones); the inline subtask vtables are weak externs in
// the .cpp and stay null here, so those vtable pointers read
// as 0x10. The base-class typeinfo is provided like the
// other task tests (noted per instructions).
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "game/Task/TaskComplexHitByGunResponse.h"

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

Raw g_sub;
void* g_subVtable[16];
bool g_subAbortResult = true;
int g_subAbortCalls = 0;
void* g_subAbortArgs[4] = {};

bool FakeSubAbort(void* self, void* ped, int32 priority,
                  const void* event) {
    ++g_subAbortCalls;
    g_subAbortArgs[0] = self;
    g_subAbortArgs[1] = ped;
    g_subAbortArgs[2] =
        reinterpret_cast<void*>(static_cast<std::size_t>(priority));
    g_subAbortArgs[3] = const_cast<void*>(event);
    return g_subAbortResult;
}

std::vector<std::size_t> g_allocSizes;
int g_runAnimCtorCalls = 0;
int32 g_runAnimGroup = -1, g_runAnimId = -1, g_runAnimType = -1;
float g_runAnimBlend = 0;
std::string g_runAnimName;
bool g_runAnimFlag = true;
int g_fenceCalls = 0, g_serializeErrors = 0;
int32 g_serializeErrorArgs[2] = {};
std::vector<char> g_save;

void ResetFakes() {
    g_allocSizes.clear();
    g_runAnimCtorCalls = 0;
    g_fenceCalls = g_serializeErrors = 0;
    g_subAbortCalls = 0;
    g_subAbortResult = true;
    g_save.clear();
    std::memset(g_sub.b, 0, sizeof(g_sub.b));
    for (void*& slot : g_subVtable)
        slot = nullptr;
    g_subVtable[7] = reinterpret_cast<void*>(&FakeSubAbort);
    Put<void*>(g_sub.b, 0, g_subVtable);
}
using Task = CTaskComplexHitByGunResponse;
int32 SavedInt(std::size_t off) {
    int32 v;
    std::memcpy(&v, g_save.data() + off, 4);
    return v;
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
uint8 useDataFence asm("UseDataFence") = 0;
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSave(void* data, int32 size) {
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
    return false;
}
void* StubComplexCreateNext(void*, void*)
    asm("_ZN12CTaskComplex17CreateNextSubTaskEP4CPed");
void* StubComplexCreateNext(void*, void*) { return nullptr; }
void* StubComplexCreateFirst(void*, void*)
    asm("_ZN12CTaskComplex18CreateFirstSubTaskEP4CPed");
void* StubComplexCreateFirst(void*, void*) { return nullptr; }
void* StubComplexControl(void*, void*)
    asm("_ZN12CTaskComplex14ControlSubTaskEP4CPed");
void* StubComplexControl(void*, void*) { return nullptr; }
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubRunAnimCtor(void* self, int32 group, int32 anim,
                     float blend, int32 type, const char* name,
                     bool flag)
    asm("_ZN18CTaskSimpleRunAnimC2E12AssocGroupId11AnimationId"
        "fiPKcb");
void StubRunAnimCtor(void* self, int32 group, int32 anim,
                     float blend, int32 type, const char* name,
                     bool flag) {
    ++g_runAnimCtorCalls;
    g_runAnimGroup = group;
    g_runAnimId = anim;
    g_runAnimBlend = blend;
    g_runAnimType = type;
    g_runAnimName = name;
    g_runAnimFlag = flag;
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

namespace {
// Forces the Serialize type-mismatch path.
struct WrongTypeTask : Task {
    WrongTypeTask() : Task(0) {}
    int32 GetTaskType() const override { return 999; }
};
} // namespace

int main() {
    // Ctor / Clone / GetTaskType; pad word untouched (quirk).
    ResetFakes();
    {
        Task* task = new Task(2);
        assert(task->GetTaskType() == 231);
        assert(task->m_iHitSide == 2);
        assert(task->m_pSubTask == nullptr &&
               task->m_pParent == nullptr);
        assert(Get<uint8>(task, 0x1C) == 0xAB);
        assert(Get<uint8>(task, 0x1F) == 0xAB);
        assert(g_allocSizes.size() == 1 &&
               g_allocSizes[0] == 0x20);

        Task* clone = static_cast<Task*>(task->Clone());
        assert(clone->m_iHitSide == 2);
        assert(g_allocSizes.back() == 0x20);
        delete clone;
        delete task;
    }

    // CreateFirstSubTask: one inline subtask per side.
    const struct {
        int32 side;
        int32 anim;
        int32 type;
        const char* name;
    } sides[] = {{0, 28, 408, "HitByGunFromFront"},
                 {1, 29, 409, "HitByGunFromLeft"},
                 {2, 30, 407, "HitByGunFromRear"},
                 {3, 31, 410, "HitByGunFromRight"}};
    for (const auto& s : sides) {
        ResetFakes();
        Task task(s.side);
        CTask* sub = task.CreateFirstSubTask(nullptr);
        assert(sub != nullptr && g_allocSizes.back() == 0x30);
        assert(g_runAnimCtorCalls == 1);
        assert(g_runAnimGroup == 0 && g_runAnimId == s.anim);
        assert(g_runAnimBlend == 4.0f &&
               g_runAnimType == s.type);
        assert(g_runAnimName == s.name && !g_runAnimFlag);
        // Weak vtable is null here: pointer reads as +0x10.
        assert(Get<void*>(sub, 0) ==
               reinterpret_cast<void*>(std::size_t(0x10)));
        std::free(sub);
    }
    // Out-of-range sides (incl. negative) create nothing.
    for (int32 side : {-1, 4, 100}) {
        ResetFakes();
        Task task(side);
        assert(task.CreateFirstSubTask(nullptr) == nullptr);
        assert(g_runAnimCtorCalls == 0);
    }

    // CreateNextSubTask always nullptr; ControlSubTask passes
    // the subtask through.
    ResetFakes();
    {
        Task task(0);
        assert(task.CreateNextSubTask(nullptr) == nullptr);
        assert(task.ControlSubTask(nullptr) == nullptr);
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        assert(task.CreateNextSubTask(nullptr) == nullptr);
        assert(task.ControlSubTask(nullptr) ==
               reinterpret_cast<CTask*>(g_sub.b));
    }

    // MakeAbortable forwards only priorities 1 and 2.
    ResetFakes();
    {
        Task task(1);
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        Raw ped, event;
        for (int32 priority : {1, 2}) {
            g_subAbortResult = priority == 1;
            assert(task.MakeAbortable(
                       reinterpret_cast<CPed*>(ped.b), priority,
                       reinterpret_cast<const CEvent*>(event.b)) ==
                   g_subAbortResult);
            assert(g_subAbortArgs[0] ==
                   static_cast<void*>(g_sub.b));
            assert(g_subAbortArgs[1] ==
                   static_cast<void*>(ped.b));
            assert(g_subAbortArgs[2] ==
                   reinterpret_cast<void*>(
                       static_cast<std::size_t>(priority)));
            assert(g_subAbortArgs[3] ==
                   static_cast<void*>(event.b));
        }
        assert(g_subAbortCalls == 2);
        for (int32 priority : {0, 3, -1, 100}) {
            assert(!task.MakeAbortable(nullptr, priority,
                                        nullptr));
        }
        assert(g_subAbortCalls == 2); // never forwarded
    }

    // Serialize: type then m_iHitSide, with data fences.
    ResetFakes();
    {
        Task task(-7);
        useDataFence = 1;
        task.Serialize();
        useDataFence = 0;
        assert(g_fenceCalls == 2);
        assert(g_save.size() == 8);
        assert(SavedInt(0) == 231 && SavedInt(4) == -7);
        assert(g_serializeErrors == 0);
    }

    // Serialize: type mismatch saves the type, then errors.
    ResetFakes();
    {
        WrongTypeTask task;
        task.Serialize();
        assert(g_save.size() == 4 && SavedInt(0) == 999);
        assert(g_serializeErrors == 1);
        assert(g_serializeErrorArgs[0] == 231 &&
               g_serializeErrorArgs[1] == 999);
    }

    std::printf("all tests passed\n");
    return 0;
}
