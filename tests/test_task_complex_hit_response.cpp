// Host tests for CTaskComplexHitResponse
// (source/game/Task/TaskComplexHitResponse.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front of
// the out-of-line definition), the rest are strong and live
// only here. No libc/libm/std::/new/delete/vtable/typeinfo
// stubs (malloc/free are the real ones; compile with
// -fno-rtti); the inline subtask vtables are weak externs in
// the .cpp and stay null here.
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

#include "game/Task/TaskComplexHitResponse.h"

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
    g_save.clear();
}
using Task = CTaskComplexHitResponse;
int32 SavedInt(std::size_t off) {
    int32 v;
    std::memcpy(&v, g_save.data() + off, 4);
    return v;
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
uint8 useDataFence asm("UseDataFence") = 0;
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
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
__attribute__((weak)) void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
__attribute__((weak)) void StubStopTimer(void*, const void*) {}
__attribute__((weak)) void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSave(void* data, int32 size) {
    const char* p = static_cast<const char*>(data);
    g_save.insert(g_save.end(), p, p + size);
}
} // extern "C"

// --- strong stubs (base/not yet reversed) -----------------------
extern "C" {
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
        assert(task->GetTaskType() == 230);
        assert(task->m_iHitSide == 2);
        assert(task->m_pSubTask == nullptr &&
               task->m_pParent == nullptr);
        assert(Get<uint8>(task, 0x1C) == 0xAB);
        assert(Get<uint8>(task, 0x1F) == 0xAB);
        assert(g_allocSizes.size() == 1 &&
               g_allocSizes[0] == 0x20);

        Task* clone = static_cast<Task*>(task->Clone());
        assert(clone->m_iHitSide == 2);
        assert(clone->GetTaskType() == 230);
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
    } sides[] = {{0, 32, 404, "HitFromFront"},
                 {1, 33, 405, "HitFromLeft"},
                 {2, 34, 403, "HitFromBack"},
                 {3, 35, 406, "HitFromRight"}};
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
        assert(Get<void*>(sub, 0) != nullptr);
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
        alignas(8) char sub[0x30] = {};
        task.m_pSubTask = reinterpret_cast<CTask*>(sub);
        assert(task.CreateNextSubTask(nullptr) == nullptr);
        assert(task.ControlSubTask(nullptr) ==
               reinterpret_cast<CTask*>(sub));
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
        assert(SavedInt(0) == 230 && SavedInt(4) == -7);
        assert(g_serializeErrors == 0);
    }

    // Serialize: type mismatch saves the type, then errors.
    ResetFakes();
    {
        WrongTypeTask task;
        task.Serialize();
        assert(g_save.size() == 4 && SavedInt(0) == 999);
        assert(g_serializeErrors == 1);
        assert(g_serializeErrorArgs[0] == 230 &&
               g_serializeErrorArgs[1] == 999);
    }

    std::printf("all tests passed\n");
    return 0;
}
