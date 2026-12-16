// Host tests for CTaskSimpleSetPedAsAutoDriver
// (source/game/Task/TaskSimpleSetPedAsAutoDriver.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front of
// the out-of-line definition), base / not-yet-reversed ones
// with weak inert stubs in collision_stubs.cpp are strong.
// No libc/libm/std:: stubs and no vtable/typeinfo stub for
// this class (only the CTaskSimple base typeinfo the derived
// vtable references, as in the sibling task tests): malloc/
// free are real. Reversed != verified: these tests pin the
// behaviour read from the disassembly, not device behaviour.
// The vptr is deliberately never asserted.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskSimpleSetPedAsAutoDriver.h"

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

Raw g_vehicle;
std::vector<std::size_t> g_allocSizes;
int g_deleteCalls = 0, g_baseCtorCalls = 0, g_baseDtorCalls = 0;
int g_registerCalls = 0, g_cleanupCalls = 0, g_joinCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
void* g_cleanupEntity = nullptr;
void** g_cleanupRef = nullptr;
void* g_joinVehicle = nullptr;
uint8 g_joinByte5A = 0; // vehicle +0x5A as seen by Join

void ResetFakes() {
    g_allocSizes.clear();
    g_deleteCalls = g_baseCtorCalls = g_baseDtorCalls = 0;
    g_registerCalls = g_cleanupCalls = g_joinCalls = 0;
    g_registerEntity = g_cleanupEntity = g_joinVehicle = nullptr;
    g_registerRef = g_cleanupRef = nullptr;
    g_joinByte5A = 0;
    std::memset(g_vehicle.b, 0, sizeof(g_vehicle.b));
}
CVehicle* Vehicle() {
    return reinterpret_cast<CVehicle*>(g_vehicle.b);
}
using Task = CTaskSimpleSetPedAsAutoDriver;
} // namespace

// --- base typeinfo (referenced by the derived vtable) -------
extern "C" {
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubRegister(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void* entity, void** ref) {
    ++g_registerCalls;
    g_registerEntity = entity;
    g_registerRef = ref;
}
__attribute__((weak)) void StubCleanup(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanup(void* entity, void** ref) {
    ++g_cleanupCalls;
    g_cleanupEntity = entity;
    g_cleanupRef = ref;
}
__attribute__((weak)) void StubJoin(void* vehicle)
    asm("_ZN8CCarCtrl21JoinCarWithRoadSystemEP8CVehicle");
__attribute__((weak)) void StubJoin(void* vehicle) {
    ++g_joinCalls;
    g_joinVehicle = vehicle;
    g_joinByte5A = Get<uint8>(vehicle, 0x5A);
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
    // Ctor with vehicle registers &m_pTargetVehicle; type 827;
    // MakeAbortable always false; dtor cleans up + base dtor;
    // delete goes through CTask::operator delete (D0).
    ResetFakes();
    {
        Task* task = new Task(Vehicle());
        assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x18);
        assert(g_baseCtorCalls == 1);
        assert(task->m_pTargetVehicle == Vehicle());
        assert(task->m_pParent == nullptr);
        assert(g_registerCalls == 1);
        assert(g_registerEntity == g_vehicle.b);
        assert(g_registerRef ==
               reinterpret_cast<void**>(&task->m_pTargetVehicle));
        assert(task->GetTaskType() == 827);
        assert(!task->MakeAbortable(nullptr, 0, nullptr));
        assert(!task->MakeAbortable(
            reinterpret_cast<CPed*>(g_vehicle.b), 99,
            reinterpret_cast<const CEvent*>(g_vehicle.b)));
        delete task;
        assert(g_cleanupCalls == 1);
        assert(g_cleanupEntity == g_vehicle.b);
        assert(g_baseDtorCalls == 1);
        assert(g_deleteCalls == 1);
    }

    // Ctor/dtor/Clone with null vehicle: no register/cleanup,
    // clone still allocates 0x18 and copies the null.
    ResetFakes();
    {
        Task task(nullptr);
        assert(task.m_pTargetVehicle == nullptr);
        assert(g_registerCalls == 0);
        CTask* clone = task.Clone();
        assert(clone != nullptr && clone != &task);
        assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x18);
        assert(static_cast<Task*>(clone)->m_pTargetVehicle ==
               nullptr);
        assert(g_registerCalls == 0);
        delete clone;
        assert(g_cleanupCalls == 0);
    }
    assert(g_cleanupCalls == 0); // stack task dtor too

    // Clone with vehicle registers the clone's own member.
    ResetFakes();
    {
        Task task(Vehicle());
        assert(g_registerCalls == 1);
        Task* clone = static_cast<Task*>(task.Clone());
        assert(clone->m_pTargetVehicle == Vehicle());
        assert(g_registerCalls == 2);
        assert(g_registerRef ==
               reinterpret_cast<void**>(&clone->m_pTargetVehicle));
        delete clone;
        assert(g_cleanupCalls == 1);
        assert(g_cleanupRef != nullptr);
    }
    assert(g_cleanupCalls == 2);

    // ProcessPed: ped ignored (null is fine), Join first
    // (sees the old +0x5A), then the four vehicle writes.
    // +0x5A keeps low 3 bits, sets bits 3-4, clears 5-7;
    // +0x568 bit 4 := NOT bit 41, other bits preserved.
    ResetFakes();
    {
        Put<uint8>(g_vehicle.b, 0x5A, 0xE5); // 1110 0101
        Put<uint8>(g_vehicle.b, 0x4EA, 0x77);
        Put<uint8>(g_vehicle.b, 0x500, 0x77);
        Put<uint64>(g_vehicle.b, 0x568,
                    (uint64(1) << 41) | uint64(0x10) | uint64(0x3));
        Task task(Vehicle());
        assert(task.ProcessPed(nullptr));
        assert(g_joinCalls == 1 && g_joinVehicle == g_vehicle.b);
        assert(g_joinByte5A == 0xE5); // Join ran before writes
        assert(Get<uint8>(g_vehicle.b, 0x5A) == 0x1D);
        assert(Get<uint8>(g_vehicle.b, 0x4EA) == 1);
        assert(Get<uint8>(g_vehicle.b, 0x500) == 10);
        assert(Get<uint64>(g_vehicle.b, 0x568) ==
               ((uint64(1) << 41) | uint64(0x3))); // bit4 cleared
    }

    // Bit 41 clear -> bit 4 set; +0x5A low bits all kept.
    ResetFakes();
    {
        Put<uint8>(g_vehicle.b, 0x5A, 0x07);
        Put<uint64>(g_vehicle.b, 0x568, uint64(0x3));
        Task task(Vehicle());
        assert(task.ProcessPed(
            reinterpret_cast<CPed*>(g_vehicle.b)));
        assert(Get<uint8>(g_vehicle.b, 0x5A) == 0x1F);
        assert(Get<uint64>(g_vehicle.b, 0x568) == uint64(0x13));
        // Idempotent second run.
        assert(task.ProcessPed(nullptr));
        assert(Get<uint8>(g_vehicle.b, 0x5A) == 0x1F);
        assert(Get<uint64>(g_vehicle.b, 0x568) == uint64(0x13));
        assert(g_joinCalls == 2);
    }

    std::printf("all CTaskSimpleSetPedAsAutoDriver tests passed\n");
    return 0;
}
