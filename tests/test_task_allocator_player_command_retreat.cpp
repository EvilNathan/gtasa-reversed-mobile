// Host tests for CTaskAllocatorPlayerCommandRetreat
// (source/game/Task/TaskAllocatorPlayerCommandRetreat.cpp).
// The only externals are the inherited CTaskAllocator bodies
// and its pool operator delete, already reversed in
// TaskAllocator.cpp, so their recording stubs here are weak
// (attribute in front, out-of-line) and yield to the real
// definitions when linked into gtarev. No
// libc/libm/std::/global new/delete/vtable/typeinfo stubs,
// and no vptr asserts (built -fno-rtti like the locked
// target). Reversed != verified: these tests pin the
// behaviour read from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <new>

#include "game/Task/TaskAllocatorPlayerCommandRetreat.h"

#define CHECK(x) assert(x)

namespace {
int g_baseDtorCalls = 0;
int g_processGroupCalls = 0;
void* g_processGroupIntel = nullptr;
int g_isFinishedCalls = 0;
bool g_isFinishedResult = false;
int g_abortCalls = 0;
int g_operatorDeleteCalls = 0;
void* g_operatorDeletePtr = nullptr;

void Reset() {
    g_baseDtorCalls = 0;
    g_processGroupCalls = 0;
    g_processGroupIntel = nullptr;
    g_isFinishedCalls = 0;
    g_isFinishedResult = false;
    g_abortCalls = 0;
    g_operatorDeleteCalls = 0;
    g_operatorDeletePtr = nullptr;
}
using Self = CTaskAllocatorPlayerCommandRetreat;
} // namespace

// --- weak stubs (already reversed in TaskAllocator.cpp) -----
// They mirror the base bodies' observable results (ProcessGroup
// returns nullptr, Abort does nothing) so dispatch through the
// inherited slots can be pinned without the pool fixture.
extern "C" {
__attribute__((weak)) void StubBaseDtor(void* self)
    asm("_ZN14CTaskAllocatorD2Ev");
__attribute__((weak)) void StubBaseDtor(void*) {
    ++g_baseDtorCalls;
}
__attribute__((weak)) void* StubProcessGroup(void* self, void* intel)
    asm("_ZN14CTaskAllocator12ProcessGroupEP21CPedGroupIntelligence");
__attribute__((weak)) void* StubProcessGroup(void*, void* intel) {
    ++g_processGroupCalls;
    g_processGroupIntel = intel;
    return nullptr; // base body returns nullptr, not this
}
__attribute__((weak)) bool StubIsFinished(void* self, void* intel)
    asm("_ZN14CTaskAllocator10IsFinishedEP21CPedGroupIntelligence");
__attribute__((weak)) bool StubIsFinished(void*, void*) {
    ++g_isFinishedCalls;
    return g_isFinishedResult;
}
__attribute__((weak)) void StubAbort(void* self)
    asm("_ZN14CTaskAllocator5AbortEv");
__attribute__((weak)) void StubAbort(void*) { ++g_abortCalls; }
__attribute__((weak)) void StubOperatorDelete(void* ptr)
    asm("_ZN14CTaskAllocatordlEPv");
__attribute__((weak)) void StubOperatorDelete(void* ptr) {
    ++g_operatorDeleteCalls;
    g_operatorDeletePtr = ptr;
}
} // extern "C"

int main() {
    CHECK(sizeof(Self) == 0x8); // vptr only, no own members

    alignas(8) unsigned char buf[sizeof(Self)];
    alignas(8) unsigned char intelBuf[0x100];
    std::memset(intelBuf, 0x5A, sizeof(intelBuf));
    auto* intel =
        reinterpret_cast<CPedGroupIntelligence*>(intelBuf);

    Reset();
    Self* a = new (buf) Self();
    CTaskAllocatorRetreat* retreat = a;
    CTaskAllocator* base = a;

    // GetType: 7 (not the Retreat base's 2), direct and
    // through both base slots.
    CHECK(a->GetType() == 7);
    CHECK(retreat->GetType() == 7);
    CHECK(base->GetType() == 7);

    // AllocateTasks: bare ret — nullptr and real intel alike,
    // intel untouched, no external called.
    a->AllocateTasks(nullptr);
    a->AllocateTasks(intel);
    base->AllocateTasks(intel);
    for (unsigned char byte : intelBuf)
        CHECK(byte == 0x5A);
    CHECK(g_baseDtorCalls == 0 && g_processGroupCalls == 0 &&
          g_isFinishedCalls == 0 && g_abortCalls == 0 &&
          g_operatorDeleteCalls == 0);

    // Inherited slots dispatch to the CTaskAllocator bodies
    // (not overridden): ProcessGroup returns nullptr,
    // IsFinished and Abort forward as-is.
    CHECK(base->ProcessGroup(intel) == nullptr);
    CHECK(g_processGroupCalls == 1);
    CHECK(g_processGroupIntel == intelBuf);
    g_isFinishedResult = true;
    CHECK(base->IsFinished(intel));
    g_isFinishedResult = false;
    CHECK(!base->IsFinished(intel));
    CHECK(g_isFinishedCalls == 2);
    base->Abort();
    CHECK(g_abortCalls == 1);

    // Explicit dtor: empty own/Retreat bodies, base dtor runs
    // once, no pool free (that is D0's job only).
    Reset();
    a->~Self();
    CHECK(g_baseDtorCalls == 1);
    CHECK(g_operatorDeleteCalls == 0);

    // delete: D0 = dtor + CTaskAllocator::operator delete on
    // the object pointer (pool free inlined in the original).
    Reset();
    Self* b = new (buf) Self();
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wfree-nonheap-object"
    delete b; // placement buffer; stub records the pool free
#pragma GCC diagnostic pop
    CHECK(g_baseDtorCalls == 1);
    CHECK(g_operatorDeleteCalls == 1);
    CHECK(g_operatorDeletePtr == buf);

    std::printf("test_task_allocator_player_command_retreat OK\n");
    return 0;
}
