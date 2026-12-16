// Host tests for CTaskSimpleUninterruptable
// (source/game/Task/TaskSimpleUninterruptable.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front
// of the out-of-line definition), base / not-yet-reversed
// ones are strong. No libc/libm/std:: or global
// new/delete stubs and no stub for this class's own
// vtable/typeinfo (only the base CTaskSimple typeinfo
// storage, like the other task tests). The vptr is never
// asserted. Reversed != verified: these tests pin the
// behaviour read from the disassembly, not device
// behaviour.
#undef NDEBUG
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskSimpleUninterruptable.h"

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

using Task = CTaskSimpleUninterruptable;

std::vector<std::size_t> g_allocSizes;
int g_deleteCalls = 0, g_baseCtorCalls = 0,
    g_baseDtorCalls = 0;

void ResetFakes() {
    g_allocSizes.clear();
    g_deleteCalls = g_baseCtorCalls = g_baseDtorCalls = 0;
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");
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
    ++g_deleteCalls;
    std::free(p);
}
__attribute__((weak)) void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
__attribute__((weak)) void StubStopTimer(void*, const void*) {}
__attribute__((weak)) void StubSerialize(void*)
    asm("_ZN5CTask9SerializeEv");
__attribute__((weak)) void StubSerialize(void*) {}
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
} // extern "C"

int main() {
    CHECK(sizeof(Task) == 0x10);

    // Ctor / Clone / GetTaskType. Clone is a fresh
    // construction: m_pParent is reset, not copied
    // (quirk, TERAMATI).
    ResetFakes();
    {
        Task* task = new Task();
        CHECK(task->GetTaskType() == 201);
        CHECK(task->m_pParent == nullptr);
        CHECK(g_allocSizes.size() == 1 &&
              g_allocSizes[0] == 0x10);
        CHECK(g_baseCtorCalls == 1);
        task->m_pParent = task; // sentinel parent
        Task* clone = static_cast<Task*>(task->Clone());
        CHECK(clone != task);
        CHECK(clone->GetTaskType() == 201);
        CHECK(clone->m_pParent == nullptr);
        CHECK(g_allocSizes.size() == 2 &&
              g_allocSizes[1] == 0x10);
        CHECK(g_baseCtorCalls == 2);
        delete clone;
        delete task;
        CHECK(g_deleteCalls == 2 && g_baseDtorCalls == 2);
    }

    // MakeAbortable: true only at priority exactly 2;
    // ped/event never dereferenced (nullptr is safe).
    ResetFakes();
    {
        Task task;
        for (int32 priority : {-2, -1, 0, 1, 3, 4, 100}) {
            CHECK(!task.MakeAbortable(nullptr, priority,
                                      nullptr));
        }
        CHECK(task.MakeAbortable(nullptr, 2, nullptr));
        // Repeated calls have no state to change.
        CHECK(task.MakeAbortable(nullptr, 2, nullptr));
        CHECK(!task.MakeAbortable(nullptr, 1, nullptr));
    }

    // ProcessPed: always false, ped never dereferenced,
    // no state change across calls.
    ResetFakes();
    {
        Task task;
        for (int i = 0; i < 3; ++i)
            CHECK(!task.ProcessPed(nullptr));
        CHECK(task.m_pParent == nullptr);
    }

    std::printf("all tests passed\n");
    return 0;
}
