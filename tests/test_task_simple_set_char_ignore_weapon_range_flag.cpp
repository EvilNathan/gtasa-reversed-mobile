// Host tests for CTaskSimpleSetCharIgnoreWeaponRangeFlag
// (source/game/Task/TaskSimpleSetCharIgnoreWeaponRangeFlag.cpp).
// Recording fakes for every external; stubs for already-reversed
// symbols are weak (attribute in front of the out-of-line
// definition). No libc/libm/std:: or vtable/typeinfo stubs:
// malloc/free are real, and the standalone build uses
// -fno-rtti (collision_stubs.cpp provides the weak
// _ZTI11CTaskSimple when linked through CMake).
// Reversed != verified: these tests pin the behaviour read from
// the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>

#include "game/Task/TaskSimpleSetCharIgnoreWeaponRangeFlag.h"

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
std::size_t g_allocSizes[8];
int g_allocCount = 0;
int g_deleteCalls = 0, g_baseCtorCalls = 0, g_baseDtorCalls = 0;
int g_stopTimerCalls = 0, g_serializeCalls = 0;

void ResetFakes() {
    g_allocCount = 0;
    g_deleteCalls = g_baseCtorCalls = g_baseDtorCalls = 0;
    g_stopTimerCalls = g_serializeCalls = 0;
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
using Task = CTaskSimpleSetCharIgnoreWeaponRangeFlag;
constexpr uint64 kBit41 = uint64(1) << 41;
} // namespace

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void* StubTaskNew(std::size_t size)
    asm("_ZN5CTasknwEm");
__attribute__((weak)) void* StubTaskNew(std::size_t size) {
    if (g_allocCount < 8)
        g_allocSizes[g_allocCount] = size;
    ++g_allocCount;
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
__attribute__((weak)) void StubTaskSimpleCtor(void* self)
    asm("_ZN11CTaskSimpleC2Ev");
__attribute__((weak)) void StubTaskSimpleCtor(void* self) {
    ++g_baseCtorCalls;
    Put<void*>(self, 0x8, nullptr); // m_pParent, as CTask ctor
}
__attribute__((weak)) void StubTaskSimpleDtor(void*)
    asm("_ZN11CTaskSimpleD2Ev");
__attribute__((weak)) void StubTaskSimpleDtor(void*) {
    ++g_baseDtorCalls;
}
__attribute__((weak)) void* StubGetSubTask(const void*)
    asm("_ZNK11CTaskSimple10GetSubTaskEv");
__attribute__((weak)) void* StubGetSubTask(const void*) {
    return nullptr;
}
__attribute__((weak)) bool StubIsSimpleTask(const void*)
    asm("_ZNK11CTaskSimple12IsSimpleTaskEv");
__attribute__((weak)) bool StubIsSimpleTask(const void*) {
    return true;
}
__attribute__((weak)) bool StubSetPedPosition(void*, void*)
    asm("_ZN11CTaskSimple14SetPedPositionEP4CPed");
__attribute__((weak)) bool StubSetPedPosition(void*, void*) {
    return false;
}
__attribute__((weak)) void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
__attribute__((weak)) void StubStopTimer(void*, const void*) {
    ++g_stopTimerCalls;
}
__attribute__((weak)) void StubSerialize(void*)
    asm("_ZN5CTask9SerializeEv");
__attribute__((weak)) void StubSerialize(void*) {
    ++g_serializeCalls;
}
} // extern "C"

int main() {
    // Ctor / GetTaskType / MakeAbortable / base slots. The ctor
    // argument is uint8 stored raw (no &1 mask, quirk).
    ResetFakes();
    {
        Task* task = new Task(uint8(0xAB));
        assert(task->GetTaskType() == 1033);
        assert(task->m_bIgnoreRange == 0xAB); // raw, unmasked
        assert(task->m_pParent == nullptr);
        assert(g_baseCtorCalls == 1);
        assert(g_allocCount == 1 && g_allocSizes[0] == 0x18);
        for (int i = 0x11; i < 0x18; ++i)
            assert(Get<uint8>(task, i) == 0xAB); // untouched pad
        // Never abortable, whatever the arguments (quirk).
        for (int32 priority : {-1, 0, 1, 2, 99})
            assert(!task->MakeAbortable(nullptr, priority, nullptr));
        assert(!task->MakeAbortable(Ped(), 0, nullptr));
        // Inherited base slots.
        assert(task->IsSimpleTask());
        assert(task->GetSubTask() == nullptr);
        assert(!task->SetPedPosition(Ped()));
        task->StopTimer(nullptr);
        assert(g_stopTimerCalls == 1);
        task->Serialize(); // inherited CTask::Serialize
        assert(g_serializeCalls == 1);
        delete task; // D0: base dtor + CTask::operator delete
        assert(g_deleteCalls == 1 && g_baseDtorCalls == 1);
    }
    ResetFakes();
    {
        Task task(uint8(0));
        assert(task.m_bIgnoreRange == 0);
        assert(g_baseCtorCalls == 1);
    }
    assert(g_baseDtorCalls == 1); // stack dtor = base only

    // ProcessPed: inserts (byte & 1) at bit 41 of ped+0x58C,
    // preserves every other bit of both flag qwords, always
    // returns true; ped+0x584 keeps its value (write-back).
    ResetFakes();
    {
        Task on(uint8(1)), off(uint8(0));
        Put<uint64>(g_ped.b, 0x584, 0x0123456789ABCDEFull);
        Put<uint64>(g_ped.b, 0x58C, ~uint64(0));
        assert(off.ProcessPed(Ped()));
        assert(Get<uint64>(g_ped.b, 0x58C) == (~uint64(0) & ~kBit41));
        assert(Get<uint64>(g_ped.b, 0x584) == 0x0123456789ABCDEFull);
        assert(on.ProcessPed(Ped()));
        assert(Get<uint64>(g_ped.b, 0x58C) == ~uint64(0));
        assert(Get<uint64>(g_ped.b, 0x584) == 0x0123456789ABCDEFull);
        // From zero: only bit 41 appears.
        Put<uint64>(g_ped.b, 0x58C, 0);
        assert(on.ProcessPed(Ped()));
        assert(Get<uint64>(g_ped.b, 0x58C) == kBit41);
        // Neighbouring bits are preserved, not cleared.
        Put<uint64>(g_ped.b, 0x58C,
                    (uint64(1) << 40) | (uint64(1) << 42));
        assert(on.ProcessPed(Ped()));
        assert(Get<uint64>(g_ped.b, 0x58C) ==
               ((uint64(1) << 40) | kBit41 | (uint64(1) << 42)));
        assert(off.ProcessPed(Ped()));
        assert(Get<uint64>(g_ped.b, 0x58C) ==
               ((uint64(1) << 40) | (uint64(1) << 42)));
    }
    // Byte >1: masked with &1 in ProcessPed (unlike the ctor
    // and Clone), so 0xFE clears and 0xFF sets, nothing else.
    ResetFakes();
    {
        Task even(uint8(0xFE)), odd(uint8(0xFF));
        Put<uint64>(g_ped.b, 0x584, ~uint64(0));
        Put<uint64>(g_ped.b, 0x58C, ~uint64(0));
        assert(even.ProcessPed(Ped()));
        assert(Get<uint64>(g_ped.b, 0x58C) == (~uint64(0) & ~kBit41));
        assert(Get<uint64>(g_ped.b, 0x584) == ~uint64(0));
        Put<uint64>(g_ped.b, 0x58C, 0);
        assert(odd.ProcessPed(Ped()));
        assert(Get<uint64>(g_ped.b, 0x58C) == kBit41);
    }

    // Clone: same raw byte, fresh allocation of 0x18, pad
    // poison untouched; a byte >1 is copied raw (quirk).
    ResetFakes();
    {
        Task* task = new Task(uint8(1));
        Task* clone = static_cast<Task*>(task->Clone());
        assert(clone != task && clone->m_bIgnoreRange == 1);
        assert(clone->GetTaskType() == 1033);
        assert(clone->m_pParent == nullptr);
        assert(g_allocCount == 2 && g_allocSizes[1] == 0x18);
        for (int i = 0x11; i < 0x18; ++i)
            assert(Get<uint8>(clone, i) == 0xAB);
        Put<uint8>(task, 0x10, uint8(0xAB));
        Task* rawClone = static_cast<Task*>(task->Clone());
        assert(rawClone->m_bIgnoreRange == 0xAB); // not masked
        // Virtual dispatch through the base interface.
        CTask* base = rawClone;
        assert(base->GetTaskType() == 1033);
        assert(!base->MakeAbortable(Ped(), 0, nullptr));
        delete rawClone;
        delete clone;
        delete task;
        assert(g_deleteCalls == 3 && g_baseDtorCalls == 3);
        assert(g_baseCtorCalls == 3);
    }

    std::printf("test_task_simple_set_char_ignore_weapon_range_"
                "flag: OK\n");
    return 0;
}
