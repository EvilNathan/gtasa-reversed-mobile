// Host tests for CTaskSimpleClearLookAt
// (source/game/Task/TaskSimpleClearLookAt.cpp). Recording
// fakes for every external; stubs for already-reversed
// symbols are weak (attribute in front of the out-of-line
// definition), the rest are strong and live only here. The
// CTaskSimple base and CTask::operator new/delete are strong
// (collision_stubs.cpp only carries weak inert versions).
// No libc/libm/std::/global new/delete/vtable stubs; the
// base class typeinfo is provided like the other task tests.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#undef NDEBUG // asserts carry side effects; suite builds Release
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "game/Task/TaskSimpleClearLookAt.h"

namespace {
struct Raw {
    alignas(8) char b[0x100];
    Raw() { std::memset(b, 0, sizeof(b)); }
};
Raw g_ped;

uint8 g_isLooking = 0;
int g_isLookingCalls = 0;
void* g_isLookingManager = nullptr;
void* g_isLookingPed = nullptr;
int g_abortCalls = 0;
void* g_abortManager = nullptr;
void* g_abortPed = nullptr;
int32 g_abortBlend = -1;

int g_fenceCalls = 0;
int g_serializeErrorCalls = 0;
int32 g_serializeErrorExpected = 0;
int32 g_serializeErrorActual = 0;
uint8 g_saveBuf[64];
std::size_t g_saveLen = 0;
int g_saveCalls = 0;
int32 g_saveSize = 0;

int g_newCalls = 0;
std::size_t g_newSize = 0;
int g_deleteCalls = 0;

void ResetCounts() {
    g_isLookingCalls = g_abortCalls = 0;
    g_isLookingManager = g_isLookingPed = nullptr;
    g_abortManager = g_abortPed = nullptr;
    g_abortBlend = -1;
    g_fenceCalls = g_serializeErrorCalls = 0;
    g_saveLen = 0;
    g_saveCalls = 0;
    g_saveSize = 0;
    g_newCalls = g_deleteCalls = 0;
    g_newSize = 0;
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
uint8 useDataFence asm("UseDataFence") = 0;
alignas(16) char ikChainMan[0x100] asm("g_ikChainMan");
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");
} // extern "C"

// --- strong stubs (base / not reversed yet) ---------------------
extern "C" {
void StubTaskSimpleCtor(void*) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void*) {}
void StubTaskSimpleDtor(void*) asm("_ZN11CTaskSimpleD2Ev");
void StubTaskSimpleDtor(void*) {}
void* StubGetSubTask(const void*)
    asm("_ZNK11CTaskSimple10GetSubTaskEv");
void* StubGetSubTask(const void*) { return nullptr; }
bool StubIsSimpleTask(const void*)
    asm("_ZNK11CTaskSimple12IsSimpleTaskEv");
bool StubIsSimpleTask(const void*) { return true; }
bool StubSetPedPosition(void*, void*)
    asm("_ZN11CTaskSimple14SetPedPositionEP4CPed");
bool StubSetPedPosition(void*, void*) { return false; }
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    ++g_newCalls;
    g_newSize = size;
    return std::malloc(size);
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) {
    ++g_deleteCalls;
    std::free(p);
}
void StubAddDataFence() asm("_Z12AddDataFencev");
void StubAddDataFence() { ++g_fenceCalls; }
void StubClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubClassSerializeError(int32 expected, int32 actual) {
    ++g_serializeErrorCalls;
    g_serializeErrorExpected = expected;
    g_serializeErrorActual = actual;
}
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
__attribute__((weak)) void StubStopTimer(void*, const void*) {}
__attribute__((weak)) uint8 StubIsLooking(void* manager,
                                          void* ped)
    asm("_ZN16IKChainManager_c9IsLookingEP4CPed");
__attribute__((weak)) uint8 StubIsLooking(void* manager,
                                          void* ped) {
    ++g_isLookingCalls;
    g_isLookingManager = manager;
    g_isLookingPed = ped;
    return g_isLooking;
}
__attribute__((weak)) void StubAbortLookAt(void* manager,
                                           void* ped,
                                           int32 blendTime)
    asm("_ZN16IKChainManager_c11AbortLookAtEP4CPedi");
__attribute__((weak)) void StubAbortLookAt(void* manager,
                                           void* ped,
                                           int32 blendTime) {
    ++g_abortCalls;
    g_abortManager = manager;
    g_abortPed = ped;
    g_abortBlend = blendTime;
}
__attribute__((weak)) void StubSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSaveData(void* data, int32 size) {
    std::memcpy(g_saveBuf + g_saveLen, data, size);
    g_saveLen += size;
    ++g_saveCalls;
    g_saveSize = size;
}
} // extern "C"

namespace {
struct WrongTypeTask : CTaskSimpleClearLookAt {
    int32 GetTaskType() const override { return 999; }
};
} // namespace

int main() {
    // Ctor / type / MakeAbortable ignores everything.
    {
        CTaskSimpleClearLookAt task;
        assert(task.GetTaskType() == 270);
        assert(task.MakeAbortable(nullptr, 0, nullptr));
        assert(task.MakeAbortable(Ped(), 2, nullptr));
        assert(sizeof(task) == 0x10);
    }

    // ProcessPed: looking -> AbortLookAt(ped, 500), true.
    {
        ResetCounts();
        g_isLooking = 1;
        CTaskSimpleClearLookAt task;
        assert(task.ProcessPed(Ped()));
        assert(g_isLookingCalls == 1);
        assert(g_isLookingManager == ikChainMan);
        assert(g_isLookingPed == g_ped.b);
        assert(g_abortCalls == 1);
        assert(g_abortManager == ikChainMan);
        assert(g_abortPed == g_ped.b);
        assert(g_abortBlend == 500);
    }
    // ProcessPed: not looking -> no abort, still true.
    {
        ResetCounts();
        g_isLooking = 0;
        CTaskSimpleClearLookAt task;
        assert(task.ProcessPed(Ped()));
        assert(g_isLookingCalls == 1);
        assert(g_abortCalls == 0);
    }
    // ProcessPed: null ped is forwarded as-is (no guard).
    {
        ResetCounts();
        g_isLooking = 1;
        CTaskSimpleClearLookAt task;
        assert(task.ProcessPed(nullptr));
        assert(g_isLookingPed == nullptr);
        assert(g_abortCalls == 1);
        assert(g_abortPed == nullptr);
    }

    // Clone: fresh 0x10 allocation via CTask::operator new,
    // same type, deleted through CTask::operator delete.
    {
        ResetCounts();
        CTaskSimpleClearLookAt task;
        CTask* clone = task.Clone();
        assert(clone != nullptr);
        assert(clone != static_cast<CTask*>(&task));
        assert(g_newCalls == 1);
        assert(g_newSize == 0x10);
        assert(clone->GetTaskType() == 270);
        delete clone;
        assert(g_deleteCalls == 1);
    }

    // Serialize: only the int32 type id, no fence when off.
    {
        ResetCounts();
        useDataFence = 0;
        CTaskSimpleClearLookAt task;
        task.Serialize();
        assert(g_saveCalls == 1);
        assert(g_saveSize == 4);
        assert(g_saveLen == 4);
        int32 saved = 0;
        std::memcpy(&saved, g_saveBuf, 4);
        assert(saved == 270);
        assert(g_fenceCalls == 0);
        assert(g_serializeErrorCalls == 0);
    }
    // Serialize with the data fence on.
    {
        ResetCounts();
        useDataFence = 1;
        CTaskSimpleClearLookAt task;
        task.Serialize();
        assert(g_fenceCalls == 1);
        assert(g_saveLen == 4);
        assert(g_serializeErrorCalls == 0);
        useDataFence = 0;
    }
    // Serialize error path: a subclass reporting another type
    // still saves that type, then ClassSerializeError(270, it).
    {
        ResetCounts();
        useDataFence = 0;
        WrongTypeTask task;
        task.Serialize();
        int32 saved = 0;
        std::memcpy(&saved, g_saveBuf, 4);
        assert(saved == 999);
        assert(g_serializeErrorCalls == 1);
        assert(g_serializeErrorExpected == 270);
        assert(g_serializeErrorActual == 999);
    }

    std::printf("test_task_simple_clear_look_at: OK\n");
    return 0;
}
