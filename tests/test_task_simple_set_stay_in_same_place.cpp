// Host tests for CTaskSimpleSetStayInSamePlace
// (source/game/Task/TaskSimpleSetStayInSamePlace.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front of the
// out-of-line definition), base / not-yet-reversed ones with
// weak inert stubs in collision_stubs.cpp are strong. No
// libc/libm/std:: or vtable/typeinfo stubs for this class:
// malloc/free are real. Reversed != verified: these tests pin
// the behaviour read from the disassembly, not device
// behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <vector>

#include "game/Task/TaskSimpleSetStayInSamePlace.h"

namespace {
struct Raw {
    alignas(8) char b[0x600];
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

Raw g_ped;
std::vector<std::size_t> g_allocSizes;
int g_deleteCalls = 0, g_baseCtorCalls = 0, g_baseDtorCalls = 0;
int g_fenceCalls = 0, g_serializeErrors = 0;
int32 g_errorExpected = 0, g_errorActual = 0;
std::vector<char> g_save;

void ResetFakes() {
    g_allocSizes.clear();
    g_deleteCalls = g_baseCtorCalls = g_baseDtorCalls = 0;
    g_fenceCalls = g_serializeErrors = 0;
    g_errorExpected = g_errorActual = 0;
    g_save.clear();
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
using Task = CTaskSimpleSetStayInSamePlace;
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
uint8 useDataFence asm("UseDataFence") = 0;
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSave(void* data, int32 size) {
    const char* p = static_cast<const char*>(data);
    g_save.insert(g_save.end(), p, p + size);
}
__attribute__((weak)) void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
__attribute__((weak)) void StubStopTimer(void*, const void*) {}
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
void StubAddFence() asm("_Z12AddDataFencev");
void StubAddFence() { ++g_fenceCalls; }
void StubSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32 expected, int32 actual) {
    ++g_serializeErrors;
    g_errorExpected = expected;
    g_errorActual = actual;
}
} // extern "C"

namespace {
// Serialize must dispatch GetTaskType virtually (3 calls) and
// take the ClassSerializeError path for a foreign type.
struct WrongType : Task {
    mutable int typeCalls = 0;
    WrongType() : Task(true) {}
    int32 GetTaskType() const override {
        ++typeCalls;
        return 999;
    }
};
} // namespace

int main() {
    // Ctor / Clone / GetTaskType / dtor.
    ResetFakes();
    {
        Task* task = new Task(true);
        assert(task->GetTaskType() == 204);
        assert(task->m_bStayInSamePlace);
        assert(task->m_pParent == nullptr);
        assert(g_baseCtorCalls == 1);
        for (int i = 0x11; i < 0x18; ++i)
            assert(Get<uint8>(task, i) == 0xAB); // untouched pad
        assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x18);
        Task* clone = static_cast<Task*>(task->Clone());
        assert(clone != task && clone->m_bStayInSamePlace);
        assert(clone->m_pParent == nullptr);
        for (int i = 0x11; i < 0x18; ++i)
            assert(Get<uint8>(clone, i) == 0xAB);
        assert(g_allocSizes.size() == 2 && g_allocSizes[1] == 0x18);
        delete clone;
        assert(g_deleteCalls == 1 && g_baseDtorCalls == 1);
        delete task;
        assert(g_deleteCalls == 2 && g_baseDtorCalls == 2);
    }
    ResetFakes();
    {
        Task task(false);
        assert(!task.m_bStayInSamePlace);
        Task* clone = static_cast<Task*>(task.Clone());
        assert(!clone->m_bStayInSamePlace);
        delete clone;
    }
    // Clone copies the raw byte unmasked (quirk): a corrupted
    // 0x03 byte survives, where the ctor would mask to 0x01.
    ResetFakes();
    {
        Task task(true);
        Put<uint8>(&task, 0x10, 0x03);
        Task* clone = static_cast<Task*>(task.Clone());
        assert(Get<uint8>(clone, 0x10) == 0x03);
        delete clone;
    }

    // ProcessPed: sets/clears flag bit 21 only, other flag bits
    // and the +0x58C qword preserved, always true.
    for (bool stay : {false, true}) {
        ResetFakes();
        Task task(stay);
        Put<uint64>(g_ped.b, 0x584,
                    ~uint64(0) & ~(uint64(1) << 21));
        Put<uint64>(g_ped.b, 0x58C, uint64(0x0123456789ABCDEF));
        assert(task.ProcessPed(Ped()));
        const uint64 expected =
            (~uint64(0) & ~(uint64(1) << 21)) |
            (stay ? (uint64(1) << 21) : uint64(0));
        assert(Get<uint64>(g_ped.b, 0x584) == expected);
        assert(Get<uint64>(g_ped.b, 0x58C) ==
               uint64(0x0123456789ABCDEF));
    }
    // Clearing: bit 21 was set, stay=false clears it.
    ResetFakes();
    {
        Task task(false);
        Put<uint64>(g_ped.b, 0x584, uint64(1) << 21);
        assert(task.ProcessPed(Ped()));
        assert(Get<uint64>(g_ped.b, 0x584) == 0);
    }
    // Raw byte >1 spills into higher bits (quirk, unmasked
    // shift): 0x03 << 21 sets bits 21 and 22.
    ResetFakes();
    {
        Task task(false);
        Put<uint8>(&task, 0x10, 0x03);
        assert(task.ProcessPed(Ped()));
        assert(Get<uint64>(g_ped.b, 0x584) ==
               (uint64(0x03) << 21));
    }

    // MakeAbortable: always true, any priority.
    ResetFakes();
    {
        Task task(true);
        for (int32 priority : {-1, 0, 1, 2, 100})
            assert(task.MakeAbortable(Ped(), priority, nullptr));
        assert(task.MakeAbortable(nullptr, 0, nullptr));
    }

    // Serialize, with and without fence: type int + stay byte.
    for (uint8 fence : {uint8(0), uint8(1)}) {
        for (bool stay : {false, true}) {
            ResetFakes();
            Task task(stay);
            useDataFence = fence;
            task.Serialize();
            assert(g_fenceCalls == (fence ? 2 : 0));
            assert(g_save.size() == 5);
            int32 savedType;
            std::memcpy(&savedType, g_save.data(), 4);
            assert(savedType == 204);
            assert(static_cast<uint8>(g_save[4]) ==
                   (stay ? 1 : 0));
            assert(g_serializeErrors == 0);
            useDataFence = 0;
        }
    }
    // Foreign task type: saved, then error, no stay byte.
    ResetFakes();
    {
        WrongType task;
        useDataFence = 1;
        task.Serialize();
        assert(task.typeCalls == 3); // virtual at every site
        assert(g_save.size() == 4 && g_fenceCalls == 1);
        int32 savedType;
        std::memcpy(&savedType, g_save.data(), 4);
        assert(savedType == 999);
        assert(g_serializeErrors == 1 && g_errorExpected == 204 &&
               g_errorActual == 999);
        useDataFence = 0;
    }

    std::printf("all tests passed\n");
    return 0;
}
