// Host tests for CTaskComplexBeStill
// (source/game/Task/TaskComplexBeStill.cpp). Recording fakes
// for every external; stubs for already-reversed symbols are
// weak (attribute in front of the definition). No
// libc/libm/std::/global new/delete or vtable/typeinfo
// stubs: the inline StandStill vtable is a weak extern in
// the .cpp and stays null here (its vptr reads as 0x10 and
// is not asserted), and the test is compiled with -fno-rtti
// so no base typeinfo is needed standalone (at integration
// the real base TUs provide it). Reversed != verified:
// these tests pin the behaviour read from the disassembly,
// not the device.
#undef NDEBUG
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <vector>

#include "game/Task/TaskComplexBeStill.h"

namespace {
int g_failures = 0;
void Check(bool ok, const char* expr, int line) {
    if (!ok) {
        std::printf("FAIL line %d: %s\n", line, expr);
        ++g_failures;
    }
}
#define CHECK(expr) Check((expr), #expr, __LINE__)

struct Raw {
    alignas(8) char b[0x1000];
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

Raw g_ped, g_vehicle, g_sub;
std::vector<std::size_t> g_allocSizes;
int g_deleteCalls = 0;
int g_simpleCtorCalls = 0;
int g_carDriveCalls = 0;
void* g_carDriveSelf = nullptr;
void* g_carDriveVehicle = nullptr;
void* g_carDriveUtility = nullptr;
bool g_carDriveBool = true;
int g_fenceCalls = 0;
int g_saveCalls = 0;
int32 g_savedValue = 0;
int32 g_savedSize = 0;
int g_errorCalls = 0;
int32 g_errorExpected = 0;
int32 g_errorActual = 0;
int g_subType = 203;
int g_subTypeCalls = 0;

int32 FakeSubGetTaskType(const void*) {
    ++g_subTypeCalls;
    return g_subType;
}
void* g_subVtable[16];

void Reset() {
    g_allocSizes.clear();
    g_deleteCalls = 0;
    g_simpleCtorCalls = 0;
    g_carDriveCalls = 0;
    g_carDriveSelf = g_carDriveVehicle = g_carDriveUtility =
        nullptr;
    g_carDriveBool = true;
    g_fenceCalls = 0;
    g_saveCalls = 0;
    g_savedValue = 0;
    g_savedSize = 0;
    g_errorCalls = 0;
    g_errorExpected = g_errorActual = 0;
    g_subTypeCalls = 0;
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    std::memset(g_sub.b, 0xCC, sizeof(g_sub.b));
    for (auto& slot : g_subVtable)
        slot = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubGetTaskType);
    Put<void*>(g_sub.b, 0, g_subVtable);
}

// Subclass probing the virtual dispatch CreateNextSubTask
// (slot 11) and Serialize (GetTaskType) rely on.
struct Probe : CTaskComplexBeStill {
    int firstCalls = 0;
    int typeCalls = 0;
    int32 type = 274;
    CTask* sentinel = nullptr;
    CPed* firstPed = nullptr;
    CTask* CreateFirstSubTask(CPed* ped) override {
        ++firstCalls;
        firstPed = ped;
        return sentinel;
    }
    int32 GetTaskType() const override {
        ++const_cast<Probe*>(this)->typeCalls;
        return type;
    }
};

} // namespace

// --- weak stubs (already reversed) ------------------------------
__attribute__((weak)) void* StubTaskNew(std::size_t size)
    asm("_ZN5CTasknwEm");
__attribute__((weak)) void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xCC, size);
    return p;
}
__attribute__((weak)) void StubTaskDelete(void* p)
    asm("_ZN5CTaskdlEPv");
__attribute__((weak)) void StubTaskDelete(void* p) {
    ++g_deleteCalls;
    std::free(p);
}
__attribute__((weak)) void StubComplexCtor(void* self)
    asm("_ZN12CTaskComplexC2Ev");
__attribute__((weak)) void StubComplexCtor(void* self) {
    Put<void*>(self, 0x8, nullptr);  // m_pParent
    Put<void*>(self, 0x10, nullptr); // m_pSubTask
}
__attribute__((weak)) void StubComplexDtor(void*)
    asm("_ZN12CTaskComplexD2Ev");
__attribute__((weak)) void StubComplexDtor(void*) {}
__attribute__((weak)) void* StubGetSubTask(const void* self)
    asm("_ZNK12CTaskComplex10GetSubTaskEv");
__attribute__((weak)) void* StubGetSubTask(const void* self) {
    return Get<void*>(self, 0x10);
}
__attribute__((weak)) bool StubIsSimple(const void*)
    asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
__attribute__((weak)) bool StubIsSimple(const void*) {
    return false;
}
__attribute__((weak)) void StubSetSubTask(void*, void*)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
__attribute__((weak)) void StubSetSubTask(void*, void*) {}
__attribute__((weak)) bool StubComplexAbort(void*, void*, int32,
                                           const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
__attribute__((weak)) bool StubComplexAbort(void*, void*, int32,
                                           const void*) {
    return false;
}
__attribute__((weak)) void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
__attribute__((weak)) void StubStopTimer(void*, const void*) {}
__attribute__((weak)) void StubSimpleCtor(void* self)
    asm("_ZN11CTaskSimpleC2Ev");
__attribute__((weak)) void StubSimpleCtor(void* self) {
    ++g_simpleCtorCalls;
    Put<void*>(self, 0x8, nullptr);
}
__attribute__((weak)) void StubCarDriveCtor(void* self,
                                           void* vehicle,
                                           void* utility,
                                           bool driveAnyCar)
    asm("_ZN19CTaskSimpleCarDriveC1EP8CVehicleP28CTaskUtilityLineUpPedWithCarb");
__attribute__((weak)) void StubCarDriveCtor(void* self,
                                           void* vehicle,
                                           void* utility,
                                           bool driveAnyCar) {
    ++g_carDriveCalls;
    g_carDriveSelf = self;
    g_carDriveVehicle = vehicle;
    g_carDriveUtility = utility;
    g_carDriveBool = driveAnyCar;
}
__attribute__((weak)) void StubAddDataFence()
    asm("_Z12AddDataFencev");
__attribute__((weak)) void StubAddDataFence() { ++g_fenceCalls; }
__attribute__((weak)) void StubSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSaveData(void* data, int32 size) {
    ++g_saveCalls;
    g_savedSize = size;
    std::memcpy(&g_savedValue, data, sizeof(g_savedValue));
}
__attribute__((weak)) void StubClassSerializeError(int32 expected,
                                                  int32 actual)
    asm("_Z19ClassSerializeErrorii");
__attribute__((weak)) void StubClassSerializeError(int32 expected,
                                                  int32 actual) {
    ++g_errorCalls;
    g_errorExpected = expected;
    g_errorActual = actual;
}
__attribute__((weak)) uint8 useDataFence asm("UseDataFence") = 0;

int main() {
    CPed* ped = reinterpret_cast<CPed*>(g_ped.b);
    CTask* sub = reinterpret_cast<CTask*>(g_sub.b);

    // --- ctor / GetTaskType / ControlSubTask -----------------
    Reset();
    {
        CTaskComplexBeStill task;
        CHECK(task.m_pSubTask == nullptr);
        CHECK(task.m_pParent == nullptr);
        CHECK(task.GetTaskType() == 274);
        CHECK(task.ControlSubTask(ped) == nullptr);
        task.m_pSubTask = sub;
        CHECK(task.ControlSubTask(ped) == sub);
        CHECK(task.ControlSubTask(nullptr) == sub);
        task.m_pSubTask = nullptr; // dtor stub does not delete
    }

    // --- Clone: fresh 0x18 task, subtask not copied ----------
    Reset();
    {
        CTaskComplexBeStill task;
        task.m_pSubTask = sub;
        CTask* clone = task.Clone();
        CHECK(clone != nullptr);
        CHECK(g_allocSizes.size() == 1);
        CHECK(g_allocSizes[0] == 0x18);
        CHECK(clone->GetTaskType() == 274);
        CHECK(clone->GetSubTask() == nullptr);
        delete clone; // D0: base D2 + operator delete
        CHECK(g_deleteCalls == 1);
        task.m_pSubTask = nullptr;
    }

    // --- CreateFirstSubTask on foot: inline StandStill -------
    Reset();
    {
        CTaskComplexBeStill task;
        Put<uint8>(g_ped.b, 0x585, 0xFE); // bit0 clear
        CTask* first = task.CreateFirstSubTask(ped);
        CHECK(first != nullptr);
        CHECK(g_allocSizes.size() == 1);
        CHECK(g_allocSizes[0] == 0x28);
        CHECK(g_simpleCtorCalls == 1);
        CHECK(g_carDriveCalls == 0);
        CHECK(Get<int32>(first, 0x10) == 0);  // m_iDuration
        CHECK(Get<int32>(first, 0x14) == 0);  // timer start
        CHECK(Get<int32>(first, 0x18) == 0);  // timer duration
        CHECK(Get<uint8>(first, 0x1C) == 0);  // timer active
        CHECK(Get<uint8>(first, 0x1D) == 0);  // timer stopped
        // Pad bytes 0x1E..0x1F / 0x22..0x23 untouched (0xCC
        // fill from the allocator stub).
        CHECK(Get<uint8>(first, 0x1E) == 0xCC);
        CHECK(Get<uint8>(first, 0x1F) == 0xCC);
        CHECK(Get<uint8>(first, 0x20) == 1); // m_bForever
        CHECK(Get<uint8>(first, 0x21) == 0); // m_bTillStopped
        CHECK(Get<uint8>(first, 0x22) == 0xCC);
        CHECK(Get<uint8>(first, 0x23) == 0xCC);
        CHECK(Get<float>(first, 0x24) == 8.0f);
        std::free(first);
    }

    // --- CreateFirstSubTask in vehicle: CarDrive -------------
    Reset();
    {
        CTaskComplexBeStill task;
        Put<uint8>(g_ped.b, 0x585, 0x01);
        Put<void*>(g_ped.b, 0x708, g_vehicle.b);
        CTask* first = task.CreateFirstSubTask(ped);
        CHECK(first != nullptr);
        CHECK(g_allocSizes.size() == 1);
        CHECK(g_allocSizes[0] == 0x78);
        CHECK(g_carDriveCalls == 1);
        CHECK(g_carDriveSelf == first);
        CHECK(g_carDriveVehicle == g_vehicle.b);
        CHECK(g_carDriveUtility == nullptr);
        CHECK(g_carDriveBool == false);
        CHECK(g_simpleCtorCalls == 0);
        std::free(first);
    }

    // --- CreateNextSubTask: 203/709 recreate, else end -------
    for (int32 type : {203, 709}) {
        Reset();
        Probe probe;
        probe.m_pSubTask = sub;
        probe.sentinel = sub;
        g_subType = type;
        CHECK(probe.CreateNextSubTask(ped) == sub);
        CHECK(probe.firstCalls == 1); // virtual slot 11
        CHECK(probe.firstPed == ped);
        CHECK(g_subTypeCalls == 1);
        probe.m_pSubTask = nullptr;
    }
    for (int32 type : {0, 202, 274, 708, 710, -1}) {
        Reset();
        Probe probe;
        probe.m_pSubTask = sub;
        probe.sentinel = sub;
        g_subType = type;
        CHECK(probe.CreateNextSubTask(ped) == nullptr);
        CHECK(probe.firstCalls == 0);
        probe.m_pSubTask = nullptr;
    }

    // --- Serialize: type only, fence, mismatch error ---------
    Reset();
    useDataFence = 0;
    {
        Probe probe;
        probe.Serialize();
        CHECK(g_fenceCalls == 0);
        CHECK(g_saveCalls == 1);
        CHECK(g_savedSize == 4);
        CHECK(g_savedValue == 274);
        CHECK(g_errorCalls == 0);
        CHECK(probe.typeCalls == 2); // save + re-check
    }
    Reset();
    useDataFence = 1;
    {
        Probe probe;
        probe.type = 999;
        probe.Serialize();
        CHECK(g_fenceCalls == 1);
        CHECK(g_saveCalls == 1);
        CHECK(g_savedValue == 999);
        CHECK(g_errorCalls == 1);
        CHECK(g_errorExpected == 274);
        CHECK(g_errorActual == 999);
        CHECK(probe.typeCalls == 3); // + error argument
    }
    useDataFence = 0;

    if (g_failures == 0)
        std::printf("test_task_complex_be_still: all checks "
                    "passed\n");
    return g_failures == 0 ? 0 : 1;
}
