// Host tests for CTaskSimpleSetKindaStayInSamePlace
// (source/game/Task/TaskSimpleSetKindaStayInSamePlace.cpp).
// Recording fakes for every external; stubs for already-
// reversed symbols are weak (attribute in front of the out-
// of-line definition), base / not-yet-reversed ones with weak
// inert stubs in collision_stubs.cpp are strong. No libc/
// libm/std:: or vtable/typeinfo stubs for this class:
// malloc/free are real. Reversed != verified: these tests
// pin the behaviour read from the disassembly, not device
// behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <vector>

#include "game/Task/TaskSimpleSetKindaStayInSamePlace.h"

namespace {
struct Raw {
    alignas(8) char b[0x800];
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
using Task = CTaskSimpleSetKindaStayInSamePlace;
constexpr uint64 kBit22 = uint64(1) << 22;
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
    // Ctor / GetTaskType / MakeAbortable / base slots.
    ResetFakes();
    {
        Task* task = new Task(true);
        assert(task->GetTaskType() == 276);
        assert(task->m_bKindaStayInSamePlace);
        assert(task->m_pParent == nullptr);
        assert(g_baseCtorCalls == 1);
        assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x18);
        for (int i = 0x11; i < 0x18; ++i)
            assert(Get<uint8>(task, i) == 0xAB); // untouched pad
        // Always abortable, whatever the arguments.
        for (int32 priority : {-1, 0, 1, 2, 99})
            assert(task->MakeAbortable(nullptr, priority, nullptr));
        assert(task->MakeAbortable(Ped(), 0, nullptr));
        // Inherited base slots.
        assert(task->IsSimpleTask());
        assert(task->GetSubTask() == nullptr);
        assert(!task->SetPedPosition(Ped()));
        task->StopTimer(nullptr);
        delete task;
        assert(g_deleteCalls == 1 && g_baseDtorCalls == 1);
    }
    ResetFakes();
    {
        Task task(false);
        assert(!task.m_bKindaStayInSamePlace);
        assert(g_baseCtorCalls == 1);
    }
    assert(g_baseDtorCalls == 1);

    // ProcessPed: sets/clears CPedFlags bit 22 at ped+0x584,
    // preserves every other bit, always returns true; the
    // qword at ped+0x58C keeps its value (write-back quirk).
    ResetFakes();
    {
        Task on(true), off(false);
        Put<uint64>(g_ped.b, 0x584, ~uint64(0));
        Put<uint64>(g_ped.b, 0x58C, 0x0123456789ABCDEFull);
        assert(off.ProcessPed(Ped()));
        assert(Get<uint64>(g_ped.b, 0x584) == (~uint64(0) & ~kBit22));
        assert(Get<uint64>(g_ped.b, 0x58C) == 0x0123456789ABCDEFull);
        assert(on.ProcessPed(Ped()));
        assert(Get<uint64>(g_ped.b, 0x584) == ~uint64(0));
        assert(Get<uint64>(g_ped.b, 0x58C) == 0x0123456789ABCDEFull);
        // From zero: only bit 22 appears.
        Put<uint64>(g_ped.b, 0x584, 0);
        assert(on.ProcessPed(Ped()));
        assert(Get<uint64>(g_ped.b, 0x584) == kBit22);
        // Neighbouring bits are preserved, not cleared.
        Put<uint64>(g_ped.b, 0x584, (uint64(1) << 21) |
                                        (uint64(1) << 23));
        assert(on.ProcessPed(Ped()));
        assert(Get<uint64>(g_ped.b, 0x584) ==
               ((uint64(1) << 21) | kBit22 | (uint64(1) << 23)));
        assert(off.ProcessPed(Ped()));
        assert(Get<uint64>(g_ped.b, 0x584) ==
               ((uint64(1) << 21) | (uint64(1) << 23)));
    }
    // Corrupted raw byte: shifted in unmasked (quirk), so
    // 0xFF sets bits 22..29; only bit 22 was cleared first.
    ResetFakes();
    {
        Task task(false);
        Put<uint8>(&task, 0x10, uint8(0xFF));
        Put<uint64>(g_ped.b, 0x584, uint64(1) << 30);
        assert(task.ProcessPed(Ped()));
        assert(Get<uint64>(g_ped.b, 0x584) ==
               ((uint64(0xFF) << 22) | (uint64(1) << 30)));
    }

    // Clone: same flag, fresh allocation of 0x18, pad poison
    // untouched; a corrupted byte is copied raw (quirk).
    ResetFakes();
    {
        Task* task = new Task(true);
        Task* clone = static_cast<Task*>(task->Clone());
        assert(clone != task && clone->m_bKindaStayInSamePlace);
        assert(clone->GetTaskType() == 276);
        assert(g_allocSizes.size() == 2 && g_allocSizes[1] == 0x18);
        for (int i = 0x11; i < 0x18; ++i)
            assert(Get<uint8>(clone, i) == 0xAB);
        Put<uint8>(task, 0x10, uint8(0xAB));
        Task* rawClone = static_cast<Task*>(task->Clone());
        assert(Get<uint8>(rawClone, 0x10) == 0xAB); // not masked
        delete rawClone;
        delete clone;
        Put<uint8>(task, 0x10, uint8(1));
        delete task;
        assert(g_deleteCalls == 3 && g_baseDtorCalls == 3);
    }

    // Serialize, with and without fence: type int + flag byte
    // saved straight from the object.
    for (uint8 fence : {uint8(0), uint8(1)}) {
        ResetFakes();
        Task task(true);
        useDataFence = fence;
        task.Serialize();
        assert(g_fenceCalls == (fence ? 2 : 0));
        assert(g_save.size() == 5);
        int32 savedType;
        std::memcpy(&savedType, g_save.data(), 4);
        assert(savedType == 276);
        assert(static_cast<uint8>(g_save[4]) == 1);
        assert(g_serializeErrors == 0);
        useDataFence = 0;
    }
    ResetFakes();
    {
        Task task(false);
        task.Serialize();
        assert(g_save.size() == 5 &&
               static_cast<uint8>(g_save[4]) == 0);
    }
    // Foreign task type: saved, then error, no flag byte.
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
        assert(g_serializeErrors == 1 && g_errorExpected == 276 &&
               g_errorActual == 999);
        useDataFence = 0;
    }

    std::printf("all tests passed\n");
    return 0;
}
