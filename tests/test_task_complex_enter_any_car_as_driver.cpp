// Host tests for CTaskComplexEnterAnyCarAsDriver
// (source/game/Task/TaskComplexEnterAnyCarAsDriver.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front of
// the out-of-line definition), the not-yet-reversed base
// symbols are strong (tests/collision_stubs.cpp carries
// weak inert versions of them). No libc/libm/std:: stubs
// and no vtable/typeinfo stubs for the class under test;
// the base-class typeinfo data is provided like the other
// task tests. Reversed != verified: these tests pin the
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
#include <vector>

#include "game/Task/TaskComplexEnterAnyCarAsDriver.h"

namespace {
struct Raw {
    alignas(8) char b[0x800];
    Raw() { std::memset(b, 0, sizeof(b)); }
};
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

Raw g_ped, g_intel, g_intel2, g_pedMatrix, g_event;
Raw g_vehicles[20];
Raw g_matrices[20];
std::vector<std::size_t> g_allocSizes;
int g_complexCtorCalls = 0, g_complexDtorCalls = 0;
int g_simpleCtorCalls = 0, g_deleteCalls = 0;
int g_registerCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
int g_closestCalls = 0;
const void* g_closestScanner = nullptr;
void* g_closestResult = nullptr;
// When set, the closest-vehicle fake swaps the ped's
// intelligence pointer, proving the fallback scan reloads
// it from the ped (quirk).
void* g_intelSwap = nullptr;
struct StealableRule {
    void* vehicle;
    uint8 result;
};
std::vector<StealableRule> g_stealable;
std::vector<void*> g_stealableAsked;
int g_stopTimerCalls = 0, g_abortCalls = 0;
bool g_abortResult = true;
std::vector<uint8> g_save;
int g_fenceCalls = 0, g_serializeErrors = 0;
int32 g_errorExpected = -1, g_errorActual = -1;

void Reset() {
    for (Raw* r : {&g_ped, &g_intel, &g_intel2, &g_pedMatrix,
                   &g_event})
        std::memset(r->b, 0, sizeof(r->b));
    for (auto& v : g_vehicles)
        std::memset(v.b, 0, sizeof(v.b));
    for (auto& m : g_matrices)
        std::memset(m.b, 0, sizeof(m.b));
    Put<void*>(g_ped.b, 0x538, g_intel.b);
    g_allocSizes.clear();
    g_complexCtorCalls = g_complexDtorCalls = 0;
    g_simpleCtorCalls = g_deleteCalls = 0;
    g_registerCalls = 0;
    g_registerEntity = nullptr;
    g_registerRef = nullptr;
    g_closestCalls = 0;
    g_closestScanner = nullptr;
    g_closestResult = nullptr;
    g_intelSwap = nullptr;
    g_stealable.clear();
    g_stealableAsked.clear();
    g_stopTimerCalls = g_abortCalls = 0;
    g_abortResult = true;
    g_save.clear();
    g_fenceCalls = g_serializeErrors = 0;
    g_errorExpected = g_errorActual = -1;
}

using Task = CTaskComplexEnterAnyCarAsDriver;
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
void* Vehicle(int i) { return g_vehicles[i].b; }

// Position via the fallback entity+0x8 (no matrix).
void SetPosFallback(int i, float x, float y, float z) {
    Put<void*>(g_vehicles[i].b, 0x18, nullptr);
    Put<float>(g_vehicles[i].b, 0x8, x);
    Put<float>(g_vehicles[i].b, 0xC, y);
    Put<float>(g_vehicles[i].b, 0x10, z);
}
// Position via matrix+0x30.
void SetPosMatrix(int i, float x, float y, float z) {
    Put<void*>(g_vehicles[i].b, 0x18, g_matrices[i].b);
    Put<float>(g_matrices[i].b, 0x30, x);
    Put<float>(g_matrices[i].b, 0x34, y);
    Put<float>(g_matrices[i].b, 0x38, z);
    // Decoy fallback position that must be ignored.
    Put<float>(g_vehicles[i].b, 0x8, 9999.0f);
    Put<float>(g_vehicles[i].b, 0xC, 9999.0f);
    Put<float>(g_vehicles[i].b, 0x10, 9999.0f);
}
void SetPedPosFallback(float x, float y, float z) {
    Put<void*>(g_ped.b, 0x18, nullptr);
    Put<float>(g_ped.b, 0x8, x);
    Put<float>(g_ped.b, 0xC, y);
    Put<float>(g_ped.b, 0x10, z);
}
void SetPedPosMatrix(float x, float y, float z) {
    Put<void*>(g_ped.b, 0x18, g_pedMatrix.b);
    Put<float>(g_pedMatrix.b, 0x30, x);
    Put<float>(g_pedMatrix.b, 0x34, y);
    Put<float>(g_pedMatrix.b, 0x38, z);
    Put<float>(g_ped.b, 0x8, 9999.0f);
    Put<float>(g_ped.b, 0xC, 9999.0f);
    Put<float>(g_ped.b, 0x10, 9999.0f);
}
void SetEntry(int i, void* vehicle, Raw* intel = &g_intel) {
    Put<void*>(intel->b, 0x190 + i * 8, vehicle);
}
void SetStealable(void* vehicle, uint8 result) {
    g_stealable.push_back({vehicle, result});
}

// The inline-constructed CTaskComplexEnterCarAsDriver
// (0x70): every written field, and the bytes the original
// leaves untouched (0xAB from the allocation fake).
void CheckEnterCarSubTask(CTask* sub, void* vehicle) {
    assert(sub != nullptr);
    assert(g_allocSizes.back() == 0x70);
    assert(Get<void*>(sub, 0x18) == vehicle);
    // Flag byte: top nibble kept, bit 0 set, rest clear.
    assert(Get<uint8>(sub, 0x20) == 0xA1);
    for (int off = 0x21; off <= 0x23; ++off)
        assert(Get<uint8>(sub, off) == 0xAB);
    for (int off = 0x24; off <= 0x33; ++off)
        assert(Get<uint8>(sub, off) == 0);
    assert(Get<int32>(sub, 0x34) == 6);
    assert(Get<uint16>(sub, 0x38) == 0);
    for (int off = 0x3A; off <= 0x47; ++off)
        assert(Get<uint8>(sub, off) == 0xAB);
    assert(Get<void*>(sub, 0x48) == nullptr);
    assert(Get<uint8>(sub, 0x50) == 0);
    for (int off = 0x51; off <= 0x57; ++off)
        assert(Get<uint8>(sub, off) == 0xAB);
    assert(Get<void*>(sub, 0x58) == nullptr);
    assert(Get<uint8>(sub, 0x60) == 0);
    for (int off = 0x61; off <= 0x63; ++off)
        assert(Get<uint8>(sub, off) == 0xAB);
    assert(Get<float>(sub, 0x64) == -1.0f);
    for (int off = 0x68; off <= 0x6F; ++off)
        assert(Get<uint8>(sub, off) == 0xAB);
    assert(g_registerCalls == 1);
    assert(g_registerEntity == vehicle);
    assert(g_registerRef ==
           reinterpret_cast<void**>(
               static_cast<char*>(static_cast<void*>(sub)) +
               0x18));
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
uint8 useDataFence asm("UseDataFence") = 0;
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubRegister(void* entity,
                                        void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void* entity,
                                        void** ref) {
    ++g_registerCalls;
    g_registerEntity = entity;
    g_registerRef = ref;
}
__attribute__((weak)) uint8 StubStealable(const void* vehicle,
                                          const void* ped)
    asm("_ZN13CCarEnterExit18IsVehicleStealableERK8CVehicle"
        "RK4CPed");
__attribute__((weak)) uint8 StubStealable(const void* vehicle,
                                          const void* ped) {
    assert(ped == g_ped.b);
    g_stealableAsked.push_back(const_cast<void*>(vehicle));
    for (const auto& rule : g_stealable)
        if (rule.vehicle == vehicle)
            return rule.result;
    return 0;
}
__attribute__((weak)) void* StubTaskNew(std::size_t size)
    asm("_ZN5CTasknwEm");
__attribute__((weak)) void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // expose uninitialised fields
    return p;
}
__attribute__((weak)) void StubTaskDelete(void* p)
    asm("_ZN5CTaskdlEPv");
__attribute__((weak)) void StubTaskDelete(void* p) {
    ++g_deleteCalls;
    std::free(p);
}
__attribute__((weak)) void StubStopTimer(void*,
                                         const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
__attribute__((weak)) void StubStopTimer(void*,
                                         const void*) {
    ++g_stopTimerCalls;
}
__attribute__((weak)) void StubSave(void*, int32)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSave(void* data, int32 size) {
    const uint8* p = static_cast<const uint8*>(data);
    g_save.insert(g_save.end(), p, p + size);
}
} // extern "C"

// --- strong stubs (not reversed yet) ----------------------------
extern "C" {
void StubComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubComplexCtor(void* self) {
    ++g_complexCtorCalls;
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
}
void StubComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubComplexDtor(void*) { ++g_complexDtorCalls; }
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
bool StubComplexAbort(void*, void*, int32, const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
bool StubComplexAbort(void*, void*, int32, const void*) {
    ++g_abortCalls;
    return g_abortResult;
}
void StubSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubSimpleCtor(void* self) {
    ++g_simpleCtorCalls;
    Put<void*>(self, 0x8, nullptr);
}
void* StubClosest(const void* scanner)
    asm("_ZNK15CVehicleScanner24GetClosestVehicleInRangeEv");
void* StubClosest(const void* scanner) {
    ++g_closestCalls;
    g_closestScanner = scanner;
    if (g_intelSwap)
        Put<void*>(g_ped.b, 0x538, g_intelSwap);
    return g_closestResult;
}
void StubAddFence() asm("_Z12AddDataFencev");
void StubAddFence() {
    ++g_fenceCalls;
    g_save.push_back(0x34);
    g_save.push_back(0x12);
}
void StubSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32 expected, int32 actual) {
    ++g_serializeErrors;
    g_errorExpected = expected;
    g_errorActual = actual;
}
} // extern "C"

namespace {
// Serialize dispatches GetTaskType virtually (vtable slot
// 5): a subclass returning another type is saved as-is and
// then reported to ClassSerializeError (quirk).
struct CountingTask : Task {
    mutable int typeCalls = 0;
    int32 type = 717;
    int32 GetTaskType() const override {
        ++typeCalls;
        return type;
    }
};
} // namespace

int main() {
    // Ctor / type / inherited slots / dtor.
    Reset();
    Task* task = new Task();
    assert(g_allocSizes.back() == 0x18);
    assert(g_complexCtorCalls == 1);
    assert(task->m_pParent == nullptr);
    assert(task->m_pSubTask == nullptr);
    assert(task->GetTaskType() == 717);
    assert(task->GetSubTask() == nullptr);
    assert(!task->IsSimpleTask());
    CTask* sentinel = reinterpret_cast<CTask*>(g_event.b);
    task->SetSubTask(sentinel);
    assert(task->m_pSubTask == sentinel);
    assert(task->GetSubTask() == sentinel);
    // No MakeAbortable override: the CTaskComplex slot runs.
    assert(task->MakeAbortable(
        Ped(), 1, reinterpret_cast<const CEvent*>(g_event.b)));
    assert(g_abortCalls == 1);
    task->StopTimer(
        reinterpret_cast<const CEvent*>(g_event.b));
    assert(g_stopTimerCalls == 1);
    delete task;
    assert(g_complexDtorCalls == 1);
    assert(g_deleteCalls == 1);

    // Deleting through the base pointer runs D0.
    Reset();
    CTask* base = new Task();
    delete base;
    assert(g_complexDtorCalls == 1);
    assert(g_deleteCalls == 1);

    // Clone: fresh 0x18 task; parent/subtask not copied.
    Reset();
    task = new Task();
    task->m_pParent = sentinel;
    task->m_pSubTask = sentinel;
    g_allocSizes.clear();
    CTask* clone = task->Clone();
    assert(clone != static_cast<CTask*>(task));
    assert(g_allocSizes.back() == 0x18);
    assert(clone->GetTaskType() == 717);
    assert(clone->m_pParent == nullptr);
    assert(Get<void*>(clone, 0x10) == nullptr);
    delete clone;
    delete task;

    // CreateNextSubTask always nullptr; ControlSubTask
    // returns the current subtask unchanged. Both ignore
    // the ped (nullptr is fine).
    Reset();
    task = new Task();
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    assert(task->CreateNextSubTask(nullptr) == nullptr);
    assert(task->ControlSubTask(Ped()) == nullptr);
    assert(task->ControlSubTask(nullptr) == nullptr);
    task->m_pSubTask = sentinel;
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    assert(task->ControlSubTask(nullptr) == sentinel);
    delete task;

    // Closest vehicle stealable (bit 0 set, other bits
    // ignored): no fallback scan, EnterCarAsDriver subtask.
    Reset();
    task = new Task();
    SetPedPosFallback(0, 0, 0);
    g_closestResult = Vehicle(0);
    SetStealable(Vehicle(0), 0x03);
    // A nearer stealable in the array must not be consulted.
    SetEntry(0, Vehicle(1));
    SetPosFallback(1, 1, 0, 0);
    SetStealable(Vehicle(1), 1);
    CTask* sub = task->CreateFirstSubTask(Ped());
    assert(g_closestCalls == 1);
    assert(g_closestScanner ==
           static_cast<const void*>(g_intel.b + 0x180));
    assert(g_stealableAsked.size() == 1);
    assert(g_stealableAsked[0] == Vehicle(0));
    CheckEnterCarSubTask(sub, Vehicle(0));
    std::free(sub);
    delete task;

    // Closest vehicle not stealable (0xFE: bit 0 clear):
    // fallback scan picks the nearest stealable by squared
    // 3D distance; nearer non-stealable and a later tie are
    // passed over, null entries skipped. Ped position via
    // matrix, vehicles mixed matrix/fallback.
    Reset();
    task = new Task();
    SetPedPosMatrix(0, 0, 0);
    g_closestResult = Vehicle(0);
    SetStealable(Vehicle(0), 0xFE);
    SetEntry(0, Vehicle(1)); // dist 100, stealable
    SetPosMatrix(1, 10, 0, 0);
    SetStealable(Vehicle(1), 1);
    SetEntry(1, nullptr);
    SetEntry(2, Vehicle(2)); // dist 9, not stealable
    SetPosFallback(2, 0, 3, 0);
    SetStealable(Vehicle(2), 0);
    SetEntry(3, Vehicle(3)); // dist 25 (3-4-0), stealable
    SetPosFallback(3, 3, 4, 0);
    SetStealable(Vehicle(3), 0xFF);
    SetEntry(4, Vehicle(4)); // dist 25 tie, stealable, later
    SetPosMatrix(4, 0, 0, 5);
    SetStealable(Vehicle(4), 1);
    SetEntry(5, Vehicle(5)); // dist 26, stealable
    SetPosFallback(5, 1, 3, 4);
    SetStealable(Vehicle(5), 1);
    sub = task->CreateFirstSubTask(Ped());
    CheckEnterCarSubTask(sub, Vehicle(3));
    // The non-stealable nearer vehicle was asked; the tie
    // and farther ones were not (not strictly closer).
    assert(g_stealableAsked.size() == 4);
    assert(g_stealableAsked[0] == Vehicle(0));
    assert(g_stealableAsked[1] == Vehicle(1));
    assert(g_stealableAsked[2] == Vehicle(2));
    assert(g_stealableAsked[3] == Vehicle(3));
    std::free(sub);
    delete task;

    // No closest vehicle and nothing stealable in the 16
    // entries: CTaskSimpleNone (0x10). A stealable 17th
    // entry (past the array) is ignored.
    Reset();
    task = new Task();
    SetPedPosFallback(0, 0, 0);
    g_closestResult = nullptr;
    SetEntry(0, Vehicle(1));
    SetPosFallback(1, 1, 0, 0);
    SetStealable(Vehicle(1), 0);
    SetEntry(16, Vehicle(2));
    SetPosFallback(2, 1, 0, 0);
    SetStealable(Vehicle(2), 1);
    sub = task->CreateFirstSubTask(Ped());
    assert(sub != nullptr);
    assert(g_allocSizes.back() == 0x10);
    assert(g_simpleCtorCalls == 1);
    assert(sub->m_pParent == nullptr);
    assert(g_registerCalls == 0);
    assert(g_stealableAsked.size() == 1);
    std::free(sub);
    delete task;

    // The fallback scan reloads the intelligence pointer
    // from the ped: swapping it during the closest-vehicle
    // call redirects the scan to the new scanner array.
    Reset();
    task = new Task();
    SetPedPosFallback(0, 0, 0);
    g_closestResult = nullptr;
    SetEntry(0, Vehicle(1)); // in the first intelligence
    SetPosFallback(1, 1, 0, 0);
    SetStealable(Vehicle(1), 1);
    SetEntry(0, Vehicle(2), &g_intel2);
    SetPosFallback(2, 2, 0, 0);
    SetStealable(Vehicle(2), 1);
    g_intelSwap = g_intel2.b;
    sub = task->CreateFirstSubTask(Ped());
    CheckEnterCarSubTask(sub, Vehicle(2));
    std::free(sub);
    delete task;

    // NaN distance quirk: b.ge does not skip a NaN, so a
    // stealable NaN-distance vehicle wins and poisons the
    // best distance; a later finite stealable then also
    // wins (dist >= NaN is false).
    const float nan =
        std::numeric_limits<float>::quiet_NaN();
    Reset();
    task = new Task();
    SetPedPosFallback(0, 0, 0);
    SetEntry(0, Vehicle(1)); // finite, dist 4
    SetPosFallback(1, 2, 0, 0);
    SetStealable(Vehicle(1), 1);
    SetEntry(1, Vehicle(2)); // NaN distance
    SetPosFallback(2, nan, 0, 0);
    SetStealable(Vehicle(2), 1);
    sub = task->CreateFirstSubTask(Ped());
    CheckEnterCarSubTask(sub, Vehicle(2));
    std::free(sub);
    delete task;

    Reset();
    task = new Task();
    SetPedPosFallback(0, 0, 0);
    SetEntry(0, Vehicle(2)); // NaN first, poisons best
    SetPosFallback(2, nan, 0, 0);
    SetStealable(Vehicle(2), 1);
    SetEntry(1, Vehicle(1)); // finite but farther than 4
    SetPosFallback(1, 10, 0, 0);
    SetStealable(Vehicle(1), 1);
    sub = task->CreateFirstSubTask(Ped());
    CheckEnterCarSubTask(sub, Vehicle(1));
    std::free(sub);
    delete task;

    // A non-stealable NaN candidate does not poison best.
    Reset();
    task = new Task();
    SetPedPosFallback(0, 0, 0);
    SetEntry(0, Vehicle(2));
    SetPosFallback(2, nan, 0, 0);
    SetStealable(Vehicle(2), 0);
    SetEntry(1, Vehicle(1));
    SetPosFallback(1, 10, 0, 0);
    SetStealable(Vehicle(1), 1);
    sub = task->CreateFirstSubTask(Ped());
    CheckEnterCarSubTask(sub, Vehicle(1));
    std::free(sub);
    delete task;

    // Serialize: only the task type, fence first when
    // UseDataFence is any nonzero byte.
    Reset();
    task = new Task();
    useDataFence = 0;
    task->Serialize();
    assert(g_fenceCalls == 0);
    assert(g_serializeErrors == 0);
    assert(g_save.size() == 4);
    assert(Get<int32>(g_save.data(), 0) == 717);
    g_save.clear();
    useDataFence = 0x80;
    task->Serialize();
    assert(g_fenceCalls == 1);
    assert(g_save.size() == 6);
    assert(g_save[0] == 0x34 && g_save[1] == 0x12);
    assert(Get<int32>(g_save.data(), 2) == 717);
    useDataFence = 0;
    delete task;

    // Serialize GetTaskType call count: twice when it
    // matches 717, three times (error argument) when not.
    Reset();
    CountingTask* counting = new CountingTask();
    counting->Serialize();
    assert(counting->typeCalls == 2);
    assert(g_serializeErrors == 0);
    assert(Get<int32>(g_save.data(), 0) == 717);
    g_save.clear();
    counting->type = 999;
    counting->typeCalls = 0;
    counting->Serialize();
    assert(counting->typeCalls == 3);
    assert(Get<int32>(g_save.data(), 0) == 999);
    assert(g_serializeErrors == 1);
    assert(g_errorExpected == 717);
    assert(g_errorActual == 999);
    delete counting;

    std::printf("test_task_complex_enter_any_car_as_driver: "
                "OK\n");
    return 0;
}
