// Host tests for CTaskComplexWaitForBus
// (source/game/Task/TaskComplexWaitForBus.cpp). Fake peds
// are raw buffers with the fields the .cpp touches by
// offset (entity flags +0x28, player data +0x540, ped
// flags +0x584); fake subtasks carry a hand-built vtable
// (GetTaskType slot 5) and the bus pointer at +0x10.
// Stubs for already-reversed symbols are weak (attribute
// in front of the out-of-line definition); the
// not-yet-reversed base stubs (weak inert stubs exist in
// tests/collision_stubs.cpp) and the other unmapped
// externals are strong. No libc/libm/std::/global
// new/delete/vtable/typeinfo stubs (the base-class
// typeinfo data is provided like the other task tests);
// the CTaskSimpleWaitForBus vtable is a weak extern in
// the .cpp and stays null here (or resolves to the weak
// definition in collision_stubs.cpp), so only
// vptr != nullptr is asserted. Reversed != verified:
// these tests pin the behaviour read from the
// disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>

#include "game/Task/TaskComplexWaitForBus.h"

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

using Self = CTaskComplexWaitForBus;

alignas(8) char g_pedRaw[0x600];
alignas(8) char g_playerRaw[0x600];
alignas(8) char g_playerDataRaw[0xE0];
alignas(8) char g_busRaw[0x40];
CPed* MakePed() {
    std::memset(g_pedRaw, 0, sizeof(g_pedRaw));
    return reinterpret_cast<CPed*>(g_pedRaw);
}
CPed* MakePlayer(uint32 busFares) {
    std::memset(g_playerRaw, 0, sizeof(g_playerRaw));
    std::memset(g_playerDataRaw, 0, sizeof(g_playerDataRaw));
    Put<void*>(g_playerRaw, 0x540, g_playerDataRaw);
    Put<uint32>(g_playerDataRaw, 0x9C, busFares);
    return reinterpret_cast<CPed*>(g_playerRaw);
}
uint32 BusFares() { return Get<uint32>(g_playerDataRaw, 0x9C); }

// Fake subtask: vtable 0x00, type 0x08 (test-only), bus 0x10.
void* g_fakeVtable[16];
int32 FakeType(const void* self) {
    return Get<int32>(self, 0x08);
}
CTask* MakeSubTask(int32 type, void* bus) {
    void* p = std::malloc(0x20);
    std::memset(p, 0, 0x20);
    Put<void*>(p, 0, g_fakeVtable);
    Put<int32>(p, 0x08, type);
    Put<void*>(p, 0x10, bus);
    return static_cast<CTask*>(p);
}

// Recorded stub activity.
int g_baseCtorCalls = 0, g_baseDtorCalls = 0;
int g_simpleCtorCalls = 0;
int g_taskNewCalls = 0, g_taskDeleteCalls = 0;
std::size_t g_lastAllocSize = 0;
int g_enterCarCalls = 0;
void* g_enterCarVehicle = nullptr;
int32 g_enterCarDoor = -1;
bool g_enterCarFlag = true;
Self* g_watchTask = nullptr;
void* g_busAtAlloc = nullptr;
int g_findPlayerCalls = 0;
int32 g_findPlayerArg = 0;
CPed* g_player = nullptr;
int g_isPassengerCalls = 0, g_isDriverCalls = 0;
const void* g_isPassengerVehicle = nullptr;
const void* g_isDriverVehicle = nullptr;
bool g_isPassengerResult = false, g_isDriverResult = false;
uint8 g_saved[64];
int g_savedLen = 0, g_fenceCalls = 0, g_errorCalls = 0;
int32 g_errorExpected = -1, g_errorActual = -1;

void ResetRecords() {
    g_baseCtorCalls = g_baseDtorCalls = 0;
    g_simpleCtorCalls = 0;
    g_taskNewCalls = g_taskDeleteCalls = 0;
    g_lastAllocSize = 0;
    g_enterCarCalls = 0;
    g_enterCarVehicle = nullptr;
    g_enterCarDoor = -1;
    g_enterCarFlag = true;
    g_watchTask = nullptr;
    g_busAtAlloc = nullptr;
    g_findPlayerCalls = 0;
    g_findPlayerArg = 0;
    g_player = nullptr;
    g_isPassengerCalls = g_isDriverCalls = 0;
    g_isPassengerVehicle = g_isDriverVehicle = nullptr;
    g_isPassengerResult = g_isDriverResult = false;
    g_savedLen = g_fenceCalls = g_errorCalls = 0;
    g_errorExpected = g_errorActual = -1;
}
} // namespace

// --- data globals the .cpp reaches by asm label (strong) --
extern "C" {
uint8 g_useDataFence asm("UseDataFence") = 0;
char g_taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
} // extern "C"

// --- weak stubs: already reversed in the ledger -----------
extern "C" __attribute__((weak)) void*
StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
extern "C" __attribute__((weak)) void*
StubTaskNew(std::size_t size) {
    ++g_taskNewCalls;
    g_lastAllocSize = size;
    if (g_watchTask)
        g_busAtAlloc = g_watchTask->m_pBus;
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // expose uninitialised fields
    return p;
}
extern "C" __attribute__((weak)) void StubTaskDelete(void* p)
    asm("_ZN5CTaskdlEPv");
extern "C" __attribute__((weak)) void StubTaskDelete(void* p) {
    ++g_taskDeleteCalls;
    std::free(p);
}
extern "C" __attribute__((weak)) bool
StubIsPassenger(const void* vehicle, const void*)
    asm("_ZNK8CVehicle11IsPassengerEPK4CPed");
extern "C" __attribute__((weak)) bool
StubIsPassenger(const void* vehicle, const void*) {
    ++g_isPassengerCalls;
    g_isPassengerVehicle = vehicle;
    return g_isPassengerResult;
}
extern "C" __attribute__((weak)) bool
StubIsDriver(const void* vehicle, const void*)
    asm("_ZNK8CVehicle8IsDriverEPK4CPed");
extern "C" __attribute__((weak)) bool
StubIsDriver(const void* vehicle, const void*) {
    ++g_isDriverCalls;
    g_isDriverVehicle = vehicle;
    return g_isDriverResult;
}
extern "C" __attribute__((weak)) void StubSaveData(void* data,
                                                   int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
extern "C" __attribute__((weak)) void StubSaveData(void* data,
                                                   int32 size) {
    std::memcpy(g_saved + g_savedLen, data, size);
    g_savedLen += size;
}
extern "C" __attribute__((weak)) void
StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
extern "C" __attribute__((weak)) void
StubStopTimer(void*, const void*) {}

// --- strong stubs (unmapped / bases) ----------------------
extern "C" {
void StubComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubComplexCtor(void* self) {
    ++g_baseCtorCalls;
    Put<void*>(self, 0x8, nullptr);  // m_pParent
    Put<void*>(self, 0x10, nullptr); // m_pSubTask
}
void StubComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubComplexDtor(void*) { ++g_baseDtorCalls; }
void* StubGetSubTask(const void* self)
    asm("_ZNK12CTaskComplex10GetSubTaskEv");
void* StubGetSubTask(const void* self) {
    return Get<void*>(self, 0x10);
}
bool StubIsSimple(const void*)
    asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return false; }
void StubSetSubTask(void* self, void* sub)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
void StubSetSubTask(void* self, void* sub) {
    Put<void*>(self, 0x10, sub);
}
bool StubMakeAbortable(void*, void*, int32, const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
bool StubMakeAbortable(void*, void*, int32, const void*) {
    return true;
}
void StubSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubSimpleCtor(void* self) {
    ++g_simpleCtorCalls;
    Put<void*>(self, 0x8, nullptr);
}
void StubEnterCarCtor(void* self, void* vehicle, int32 door,
                      bool flag)
    asm("_ZN31CTaskComplexEnterCarAsPassengerC1EP8CVehicleib");
void StubEnterCarCtor(void* self, void* vehicle, int32 door,
                      bool flag) {
    ++g_enterCarCalls;
    g_enterCarVehicle = vehicle;
    g_enterCarDoor = door;
    g_enterCarFlag = flag;
    Put<void*>(self, 0, g_fakeVtable);
    Put<int32>(self, 0x08, 700);
}
void* StubFindPlayerPed(int32 player) asm("_Z13FindPlayerPedi");
void* StubFindPlayerPed(int32 player) {
    ++g_findPlayerCalls;
    g_findPlayerArg = player;
    return g_player;
}
void StubAddDataFence() asm("_Z12AddDataFencev");
void StubAddDataFence() { ++g_fenceCalls; }
void StubClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubClassSerializeError(int32 expected, int32 actual) {
    ++g_errorCalls;
    g_errorExpected = expected;
    g_errorActual = actual;
}
} // extern "C"

namespace {
// Serialize error path needs a lying GetTaskType.
class BadTask : public Self {
public:
    mutable int typeCalls = 0;
    int32 GetTaskType() const override {
        ++typeCalls;
        return 999;
    }
};
} // namespace

int main() {
    for (void*& slot : g_fakeVtable)
        slot = nullptr;
    g_fakeVtable[5] = reinterpret_cast<void*>(&FakeType);
    g_useDataFence = 0;
    ResetRecords();
    CPed* ped = MakePed();
    CVehicle* bus = reinterpret_cast<CVehicle*>(g_busRaw);

    // Ctor: base ctor runs, m_pBus/m_pSubTask null, type
    // 237, ControlSubTask returns the subtask (ped unused,
    // nullptr ped is fine).
    alignas(8) char raw[0x20];
    std::memset(raw, 0xAB, sizeof(raw));
    Self* task = ::new (raw) Self();
    assert(g_baseCtorCalls == 1);
    assert(task->m_pBus == nullptr);
    assert(task->m_pSubTask == nullptr);
    assert(task->GetTaskType() == 237);
    assert(task->ControlSubTask(ped) == nullptr);
    assert(task->ControlSubTask(nullptr) == nullptr);

    // CreateFirstSubTask: inline 238 task (0x18 alloc,
    // simple base ctor, bus null), ped ignored, this
    // untouched.
    task->m_pBus = bus;
    CTask* sub = task->CreateFirstSubTask(nullptr);
    assert(sub != nullptr);
    assert(g_taskNewCalls == 1 && g_lastAllocSize == 0x18);
    assert(g_simpleCtorCalls == 1);
    assert(Get<void*>(sub, 0) != nullptr); // vptr set
    assert(Get<void*>(sub, 0x10) == nullptr);
    assert(task->m_pBus == bus);
    std::free(sub);

    // Clone: 0x20 alloc, m_pBus reset instead of copied
    // (quirk); deleting it runs base dtor + operator
    // delete.
    ResetRecords();
    CTask* clone = task->Clone();
    assert(clone != nullptr && clone != task);
    assert(g_taskNewCalls == 1 && g_lastAllocSize == 0x20);
    assert(g_baseCtorCalls == 1);
    assert(static_cast<Self*>(clone)->m_pBus == nullptr);
    assert(clone->GetTaskType() == 237);
    delete clone;
    assert(g_baseDtorCalls == 1 && g_taskDeleteCalls == 1);

    // CreateNextSubTask after 238: adopts the subtask bus
    // (stored before the allocation) and boards it via a
    // 700 task (bus, 0, false), 0x70 alloc.
    ResetRecords();
    task->m_pBus = nullptr;
    task->m_pSubTask = MakeSubTask(238, g_busRaw);
    g_watchTask = task;
    sub = task->CreateNextSubTask(ped);
    assert(sub != nullptr);
    assert(task->m_pBus == bus);
    assert(g_busAtAlloc == g_busRaw); // stored pre-alloc
    assert(g_taskNewCalls == 1 && g_lastAllocSize == 0x70);
    assert(g_enterCarCalls == 1);
    assert(g_enterCarVehicle == g_busRaw);
    assert(g_enterCarDoor == 0 && g_enterCarFlag == false);
    assert(task->ControlSubTask(ped) == task->m_pSubTask);
    std::free(sub);
    std::free(task->m_pSubTask);
    task->m_pSubTask = nullptr;

    // CreateNextSubTask with any other subtask type ends
    // the task and leaves m_pBus alone.
    ResetRecords();
    task->m_pSubTask = MakeSubTask(999, g_busRaw);
    assert(task->CreateNextSubTask(ped) == nullptr);
    assert(task->m_pBus == bus); // unchanged
    assert(g_taskNewCalls == 0 && g_enterCarCalls == 0);
    assert(g_findPlayerCalls == 0);
    std::free(task->m_pSubTask);
    task->m_pSubTask = MakeSubTask(700, nullptr);

    // 700 finished, player is a passenger: ped flags set
    // (other bits preserved, 64-bit words), IsDriver
    // short-circuited, fare counter +5, task ends.
    ResetRecords();
    MakePed();
    Put<uint64>(ped, 0x584, 0x8000000000000001ull);
    Put<uint64>(ped, 0x28, 0x4000000000000002ull);
    g_player = MakePlayer(10);
    g_isPassengerResult = true;
    assert(task->CreateNextSubTask(ped) == nullptr);
    assert(Get<uint64>(ped, 0x584) ==
           (0x8000000000000001ull | 0x20000000ull));
    assert(Get<uint64>(ped, 0x28) ==
           (0x4000000000000002ull | 0x800ull));
    assert(g_findPlayerCalls == 1 && g_findPlayerArg == -1);
    assert(g_isPassengerCalls == 1);
    assert(g_isPassengerVehicle == g_busRaw);
    assert(g_isDriverCalls == 0); // short-circuit
    assert(BusFares() == 15);

    // 700 finished, player is the driver instead: both
    // checks run, counter still +5 (and wraps as uint32).
    ResetRecords();
    g_player = MakePlayer(0xFFFFFFFEu);
    g_isPassengerResult = false;
    g_isDriverResult = true;
    assert(task->CreateNextSubTask(ped) == nullptr);
    assert(g_isPassengerCalls == 1 && g_isDriverCalls == 1);
    assert(g_isDriverVehicle == g_busRaw);
    assert(BusFares() == 3);

    // 700 finished, player neither: no fare change.
    ResetRecords();
    g_player = MakePlayer(7);
    assert(task->CreateNextSubTask(ped) == nullptr);
    assert(g_isPassengerCalls == 1 && g_isDriverCalls == 1);
    assert(BusFares() == 7);

    // 700 finished, no player ped: flags were already set
    // (quirk order), no vehicle checks, task ends.
    ResetRecords();
    MakePed();
    g_player = nullptr;
    assert(task->CreateNextSubTask(ped) == nullptr);
    assert(Get<uint64>(ped, 0x584) == 0x20000000ull);
    assert(Get<uint64>(ped, 0x28) == 0x800ull);
    assert(g_findPlayerCalls == 1);
    assert(g_isPassengerCalls == 0 && g_isDriverCalls == 0);
    std::free(task->m_pSubTask);
    task->m_pSubTask = nullptr;

    // Serialize: only the type int is saved (m_pBus is
    // not, quirk), fence honoured.
    ResetRecords();
    task->m_pBus = bus;
    task->Serialize();
    assert(g_fenceCalls == 0 && g_errorCalls == 0);
    assert(g_savedLen == 4);
    assert(Get<int32>(g_saved, 0) == 237);
    ResetRecords();
    g_useDataFence = 1;
    task->Serialize();
    assert(g_fenceCalls == 1 && g_savedLen == 4);
    assert(Get<int32>(g_saved, 0) == 237);
    g_useDataFence = 0;

    // Serialize with a lying GetTaskType: the wrong type
    // is saved, then ClassSerializeError(237, 999) after a
    // third GetTaskType call.
    ResetRecords();
    alignas(8) char badRaw[sizeof(BadTask)];
    BadTask* bad = ::new (badRaw) BadTask();
    bad->Serialize();
    assert(g_savedLen == 4);
    assert(Get<int32>(g_saved, 0) == 999);
    assert(g_errorCalls == 1);
    assert(g_errorExpected == 237 && g_errorActual == 999);
    assert(bad->typeCalls == 3);
    bad->~BadTask();

    // Explicit dtor runs the base dtor once.
    ResetRecords();
    task->~Self();
    assert(g_baseDtorCalls == 1);

    std::printf("test_task_complex_wait_for_bus: OK\n");
    return 0;
}
