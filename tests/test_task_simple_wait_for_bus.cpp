// Host tests for CTaskSimpleWaitForBus
// (source/game/Task/TaskSimpleWaitForBus.cpp). Fake peds
// are raw buffers: ped +0x538 intelligence pointer,
// intelligence +0x190 the 15-entry sensed-vehicle array;
// fake vehicles carry move speed +0x68, flags byte +0x569
// (bit1 bIsBus), numPassengers +0x5E8, maxPassengers
// +0x5EC. Stubs for already-reversed symbols are weak
// (attribute in front of the out-of-line definition); the
// not-yet-reversed CTaskSimple base stubs (weak inert
// stubs exist in tests/collision_stubs.cpp) and the other
// unmapped externals are strong. No libc/libm/std::/global
// new/delete/vtable/typeinfo stubs for this class (the
// base-class typeinfo data is provided like the other
// task tests). Reversed != verified: these tests pin the
// behaviour read from the disassembly, not device
// behaviour.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <new>

#include "game/Task/TaskSimpleWaitForBus.h"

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

using Self = CTaskSimpleWaitForBus;

alignas(8) char g_pedRaw[0x600];
alignas(8) char g_intelRaw[0x400];
alignas(8) char g_vehicleRaw[4][0x600];

CPed* MakePed() {
    std::memset(g_pedRaw, 0, sizeof(g_pedRaw));
    std::memset(g_intelRaw, 0, sizeof(g_intelRaw));
    Put<void*>(g_pedRaw, 0x538, g_intelRaw);
    return reinterpret_cast<CPed*>(g_pedRaw);
}
void SetSensed(int index, void* vehicle) {
    Put<void*>(g_intelRaw, 0x190 + index * 8, vehicle);
}
// A slow bus with room, unless overridden.
void* MakeVehicle(int slot, bool isBus, float vx, float vy,
                  float vz, uint8 numPassengers,
                  uint8 maxPassengers) {
    char* v = g_vehicleRaw[slot];
    std::memset(v, 0, sizeof(g_vehicleRaw[slot]));
    Put<float>(v, 0x68, vx);
    Put<float>(v, 0x6C, vy);
    Put<float>(v, 0x70, vz);
    Put<uint8>(v, 0x569, isBus ? 0x2 : 0x0);
    Put<uint8>(v, 0x5E8, numPassengers);
    Put<uint8>(v, 0x5EC, maxPassengers);
    return v;
}
void* GoodBus(int slot) {
    return MakeVehicle(slot, true, 0.0f, 0.0f, 0.0f, 0, 8);
}

int g_baseCtorCalls = 0, g_baseDtorCalls = 0;
int g_taskNewCalls = 0, g_taskDeleteCalls = 0;
std::size_t g_lastAllocSize = 0;
uint8 g_saved[64];
int g_savedLen = 0, g_fenceCalls = 0, g_errorCalls = 0;
int32 g_errorExpected = -1, g_errorActual = -1;

void ResetRecords() {
    g_baseCtorCalls = g_baseDtorCalls = 0;
    g_taskNewCalls = g_taskDeleteCalls = 0;
    g_lastAllocSize = 0;
    g_savedLen = g_fenceCalls = g_errorCalls = 0;
    g_errorExpected = g_errorActual = -1;
}
} // namespace

// --- data globals the .cpp reaches by asm label (strong) --
extern "C" {
uint8 g_useDataFence asm("UseDataFence") = 0;
char g_taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");
} // extern "C"

// --- weak stubs: already reversed in the ledger -----------
extern "C" __attribute__((weak)) void*
StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
extern "C" __attribute__((weak)) void*
StubTaskNew(std::size_t size) {
    ++g_taskNewCalls;
    g_lastAllocSize = size;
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
extern "C" __attribute__((weak)) void
StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
extern "C" __attribute__((weak)) void
StubStopTimer(void*, const void*) {}
extern "C" __attribute__((weak)) void StubSaveData(void* data,
                                                   int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
extern "C" __attribute__((weak)) void StubSaveData(void* data,
                                                   int32 size) {
    std::memcpy(g_saved + g_savedLen, data, size);
    g_savedLen += size;
}

// --- strong stubs (unmapped / base) -----------------------
extern "C" {
void StubSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubSimpleCtor(void* self) {
    ++g_baseCtorCalls;
    Put<void*>(self, 0x8, nullptr); // m_pParent
}
void StubSimpleDtor(void*) asm("_ZN11CTaskSimpleD2Ev");
void StubSimpleDtor(void*) { ++g_baseDtorCalls; }
void* StubGetSubTask(const void*)
    asm("_ZNK11CTaskSimple10GetSubTaskEv");
void* StubGetSubTask(const void*) { return nullptr; }
bool StubIsSimple(const void*)
    asm("_ZNK11CTaskSimple12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return true; }
bool StubSetPedPosition(void*, void*)
    asm("_ZN11CTaskSimple14SetPedPositionEP4CPed");
bool StubSetPedPosition(void*, void*) { return false; }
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
    g_useDataFence = 0;
    ResetRecords();
    CPed* ped = MakePed();

    // Ctor: base ctor runs, m_pBus null, type 238,
    // threshold 0.005, MakeAbortable always true.
    alignas(8) char raw[0x18];
    std::memset(raw, 0xAB, sizeof(raw));
    Self* task = ::new (raw) Self();
    assert(g_baseCtorCalls == 1);
    assert(task->m_pBus == nullptr);
    assert(task->GetTaskType() == 238);
    assert(Self::ms_fBoardBusThresholdSpeed == 0.005f);
    assert(task->MakeAbortable(nullptr, 0, nullptr));
    assert(task->MakeAbortable(ped, -5, nullptr));

    // Empty scanner: keep waiting, stale m_pBus untouched
    // (quirk).
    void* stale = GoodBus(3);
    task->m_pBus = static_cast<CVehicle*>(stale);
    assert(!task->ProcessPed(ped));
    assert(task->m_pBus == stale);
    task->m_pBus = nullptr;

    // Non-bus, too-fast bus, and full-ish bus are all
    // skipped; the first good bus wins.
    MakePed();
    SetSensed(0, MakeVehicle(0, false, 0, 0, 0, 0, 8));
    SetSensed(1, MakeVehicle(1, true, 1.0f, 0, 0, 0, 8));
    // Exactly one free seat: max-1 > num is 7 > 7, false
    // (quirk).
    SetSensed(2, MakeVehicle(2, true, 0, 0, 0, 7, 8));
    SetSensed(3, GoodBus(3));
    assert(task->ProcessPed(ped));
    assert(task->m_pBus == reinterpret_cast<CVehicle*>(g_vehicleRaw[3]));

    // Two free seats is enough (7 > 6).
    MakePed();
    task->m_pBus = nullptr;
    SetSensed(0, MakeVehicle(0, true, 0, 0, 0, 6, 8));
    assert(task->ProcessPed(ped));
    assert(task->m_pBus == reinterpret_cast<CVehicle*>(g_vehicleRaw[0]));

    // maxPassengers 0: 0-1 > 0 is false, rejected.
    MakePed();
    task->m_pBus = nullptr;
    SetSensed(0, MakeVehicle(0, true, 0, 0, 0, 0, 0));
    assert(!task->ProcessPed(ped));
    assert(task->m_pBus == nullptr);

    // Speed boundary: exactly the threshold is too fast
    // (>=), just below boards. All three components count.
    MakePed();
    SetSensed(0, MakeVehicle(0, true, 0.005f, 0, 0, 0, 8));
    assert(!task->ProcessPed(ped));
    MakePed();
    SetSensed(0, MakeVehicle(0, true, 0, 0, 0.004f, 0, 8));
    assert(task->ProcessPed(ped));
    MakePed();
    task->m_pBus = nullptr;
    SetSensed(0, MakeVehicle(0, true, 0.003f, 0.004f, 0, 0,
                             8)); // |v| = 0.005
    assert(!task->ProcessPed(ped));

    // NaN speed passes the threshold test (quirk).
    MakePed();
    const float nan = std::numeric_limits<float>::quiet_NaN();
    SetSensed(0, MakeVehicle(0, true, nan, 0, 0, 0, 8));
    assert(task->ProcessPed(ped));
    assert(task->m_pBus == reinterpret_cast<CVehicle*>(g_vehicleRaw[0]));

    // Only 15 sensed vehicles are scanned: index 14 is
    // seen, index 15 is not.
    MakePed();
    task->m_pBus = nullptr;
    SetSensed(15, GoodBus(0));
    assert(!task->ProcessPed(ped));
    SetSensed(14, GoodBus(1));
    assert(task->ProcessPed(ped));
    assert(task->m_pBus == reinterpret_cast<CVehicle*>(g_vehicleRaw[1]));

    // Other flag bits do not matter, only bIsBus (bit1 of
    // byte +0x569).
    MakePed();
    task->m_pBus = nullptr;
    void* v = GoodBus(0);
    Put<uint8>(v, 0x569, 0xFD); // everything but bIsBus
    SetSensed(0, v);
    assert(!task->ProcessPed(ped));
    Put<uint8>(v, 0x569, 0xFF);
    assert(task->ProcessPed(ped));

    // Clone: 0x18 alloc, m_pBus reset instead of copied
    // (quirk); deleting it runs base dtor + operator
    // delete.
    ResetRecords();
    assert(task->m_pBus != nullptr);
    CTask* clone = task->Clone();
    assert(clone != nullptr && clone != task);
    assert(g_taskNewCalls == 1 && g_lastAllocSize == 0x18);
    assert(g_baseCtorCalls == 1);
    assert(static_cast<Self*>(clone)->m_pBus == nullptr);
    assert(clone->GetTaskType() == 238);
    delete clone;
    assert(g_baseDtorCalls == 1 && g_taskDeleteCalls == 1);

    // Serialize: only the type int is saved (m_pBus is
    // not, quirk), fence honoured.
    ResetRecords();
    task->Serialize();
    assert(g_fenceCalls == 0 && g_errorCalls == 0);
    assert(g_savedLen == 4);
    assert(Get<int32>(g_saved, 0) == 238);
    ResetRecords();
    g_useDataFence = 1;
    task->Serialize();
    assert(g_fenceCalls == 1 && g_savedLen == 4);
    assert(Get<int32>(g_saved, 0) == 238);
    g_useDataFence = 0;

    // Serialize with a lying GetTaskType: the wrong type
    // is saved, then ClassSerializeError(238, 999) after a
    // third GetTaskType call.
    ResetRecords();
    alignas(8) char badRaw[sizeof(BadTask)];
    BadTask* bad = ::new (badRaw) BadTask();
    bad->Serialize();
    assert(g_savedLen == 4);
    assert(Get<int32>(g_saved, 0) == 999);
    assert(g_errorCalls == 1);
    assert(g_errorExpected == 238 && g_errorActual == 999);
    assert(bad->typeCalls == 3);
    bad->~BadTask();

    // Explicit dtor runs the base dtor once.
    ResetRecords();
    task->~Self();
    assert(g_baseDtorCalls == 1);

    std::printf("test_task_simple_wait_for_bus: OK\n");
    return 0;
}
