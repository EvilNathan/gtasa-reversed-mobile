// Host tests for CTaskComplexDie
// (source/game/Task/TaskComplexDie.cpp). Recording fakes for
// every external; stubs for already-reversed symbols are weak
// (attribute in front), the rest are strong and live only
// here. No libc/libm/std:: stubs (malloc/free are the real
// ones); inline subtask vtables are weak externs in the .cpp
// and stay null here, so those vtable pointers read as 0x10.
// The base-class typeinfo is provided like the other task
// tests. Reversed != verified: these tests pin the behaviour
// read from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <vector>

#include "game/Task/TaskComplexDie.h"

namespace {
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

Raw g_ped, g_sub, g_vehicle, g_matrix, g_intelligence;
void* g_subVtable[16];
int g_subType = 212;
int g_subTypeCalls = 0;
bool g_subAbort = true;
int g_subAbortCalls = 0, g_subAbortPriority = -1;
void* g_subAbortPed = nullptr;
const void* g_subAbortEvent = nullptr;
int32 FakeSubType(const void*) {
    ++g_subTypeCalls;
    return g_subType;
}
bool FakeSubAbort(const void*, void* ped, int32 priority,
                  const void* event) {
    ++g_subAbortCalls;
    g_subAbortPed = ped;
    g_subAbortPriority = priority;
    g_subAbortEvent = event;
    return g_subAbort;
}

std::vector<std::size_t> g_allocSizes;
int g_taskSimpleCtorCalls = 0, g_taskComplexCtorCalls = 0;
int g_fenceCalls = 0, g_serializeErrors = 0;
int32 g_serializeErrorArgs[2] = {};
std::vector<char> g_save, g_load;
std::size_t g_loadPos = 0;
std::vector<uint16> g_saySamples;
bool g_blood = false;
int g_bloodCalls = 0, g_audioCalls = 0;
void* g_audioThis = nullptr;
int32 g_audioEvent = -1;
float g_audioA = -1.0f, g_audioB = -1.0f;
void* g_audioPhysical = nullptr;
int g_pedStateCalls = 0;
int32 g_pedState = -1;
int g_clearTasksCalls = 0;
void* g_clearTasksThis = nullptr;
bool g_clearA = true, g_clearB = false;
int g_leaveCarCalls = 0;
void* g_leaveCarVehicle = nullptr;
int32 g_leaveCarArgs[2] = {};
bool g_leaveCarBools[2] = {};
int g_fallCalls = 0;
int32 g_fallDir = -99;
float g_fallVec[3] = {};
bool g_fallBools[2] = {};

void ResetFakes() {
    g_subType = 212;
    g_subTypeCalls = 0;
    g_subAbort = true;
    g_subAbortCalls = 0;
    g_subAbortPriority = -1;
    g_subAbortPed = nullptr;
    g_subAbortEvent = nullptr;
    g_allocSizes.clear();
    g_taskSimpleCtorCalls = g_taskComplexCtorCalls = 0;
    g_fenceCalls = g_serializeErrors = 0;
    g_save.clear();
    g_load.clear();
    g_loadPos = 0;
    g_saySamples.clear();
    g_blood = false;
    g_bloodCalls = g_audioCalls = 0;
    g_audioThis = g_audioPhysical = nullptr;
    g_audioEvent = -1;
    g_pedStateCalls = 0;
    g_pedState = -1;
    g_clearTasksCalls = 0;
    g_clearTasksThis = nullptr;
    g_leaveCarCalls = 0;
    g_leaveCarVehicle = nullptr;
    g_fallCalls = 0;
    g_fallDir = -99;
    for (Raw* raw : {&g_ped, &g_sub, &g_vehicle, &g_matrix,
                     &g_intelligence})
        std::memset(raw->b, 0, sizeof(raw->b));
    for (void*& slot : g_subVtable)
        slot = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    g_subVtable[7] = reinterpret_cast<void*>(&FakeSubAbort);
    Put<void*>(g_sub.b, 0, g_subVtable);
    Put<void*>(g_ped.b, 0x18, g_matrix.b);
    Put<void*>(g_ped.b, 0x538, g_intelligence.b);
    // Matrix rows: +0x00 = (1,2,3), +0x10 = (4,5,6).
    const float row0[3] = {1.0f, 2.0f, 3.0f};
    const float row1[3] = {4.0f, 5.0f, 6.0f};
    std::memcpy(g_matrix.b, row0, sizeof(row0));
    std::memcpy(g_matrix.b + 0x10, row1, sizeof(row1));
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
using Task = CTaskComplexDie;
Task* MakeTask(int32 weapon, bool stealth = false,
               bool falling = false, int32 dir = 0,
               bool railing = false) {
    return new Task(static_cast<eWeaponType>(weapon),
                    static_cast<AssocGroupId>(7),
                    static_cast<AnimationId>(30), 1.5f, 2.5f,
                    stealth, falling, dir, railing);
}
void SetSub(Task* task) {
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
}
template <typename T>
void PushLoad(T value) {
    const char* p = reinterpret_cast<const char*>(&value);
    g_load.insert(g_load.end(), p, p + sizeof(T));
}
bool WeakVtable(const void* task) {
    return Get<void*>(task, 0) ==
           reinterpret_cast<void*>(std::size_t(0x10));
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
uint8 useDataFence asm("UseDataFence") = 0;
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSave(void* data, int32 size) {
    const char* p = static_cast<const char*>(data);
    g_save.insert(g_save.end(), p, p + size);
}
__attribute__((weak)) void StubLoad(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
__attribute__((weak)) void StubLoad(void* data, int32 size) {
    std::memcpy(data, g_load.data() + g_loadPos, size);
    g_loadPos += size;
}
__attribute__((weak)) void StubSay(void*, uint16 sample, uint32,
                                   float volume, uint8, uint8,
                                   uint8)
    asm("_ZN4CPed3SayEtjfhhh");
__attribute__((weak)) void StubSay(void* ped, uint16 sample,
                                   uint32 arg, float volume,
                                   uint8 a, uint8 b, uint8 c) {
    assert(ped == g_ped.b && arg == 0 && volume == 1.0f);
    assert(a == 0 && b == 0 && c == 0);
    g_saySamples.push_back(sample);
}
__attribute__((weak)) bool StubBlood()
    asm("_ZN13CLocalisation5BloodEv");
__attribute__((weak)) bool StubBlood() {
    ++g_bloodCalls;
    return g_blood;
}
__attribute__((weak)) void StubAddAudio(void* self, int32 event,
                                        float a, float b,
                                        void* physical, uint8,
                                        int32, uint32)
    asm("_ZN17CAEPedAudioEntity13AddAudioEventEiffP9CPhysicalhij");
__attribute__((weak)) void StubAddAudio(void* self, int32 event,
                                        float a, float b,
                                        void* physical, uint8 c,
                                        int32 d, uint32 e) {
    ++g_audioCalls;
    g_audioThis = self;
    g_audioEvent = event;
    g_audioA = a;
    g_audioB = b;
    g_audioPhysical = physical;
    assert(c == 0 && d == 0 && e == 0);
}
__attribute__((weak)) void StubSetPedState(void*, int32)
    asm("_ZN4CPed11SetPedStateE9ePedState");
__attribute__((weak)) void StubSetPedState(void* ped, int32 state) {
    assert(ped == g_ped.b);
    ++g_pedStateCalls;
    g_pedState = state;
}
__attribute__((weak)) void StubClearTasks(void*, bool, bool)
    asm("_ZN16CPedIntelligence10ClearTasksEbb");
__attribute__((weak)) void StubClearTasks(void* self, bool a,
                                          bool b) {
    ++g_clearTasksCalls;
    g_clearTasksThis = self;
    g_clearA = a;
    g_clearB = b;
}
__attribute__((weak)) void StubLeaveCar(void*, void*, int32,
                                        int32, bool, bool)
    asm("_ZN20CTaskComplexLeaveCarC1EP8CVehicleiibb");
__attribute__((weak)) void StubLeaveCar(void*, void* vehicle,
                                        int32 door, int32 delay,
                                        bool sensible, bool force) {
    ++g_leaveCarCalls;
    g_leaveCarVehicle = vehicle;
    g_leaveCarArgs[0] = door;
    g_leaveCarArgs[1] = delay;
    g_leaveCarBools[0] = sensible;
    g_leaveCarBools[1] = force;
}
} // extern "C"

// --- strong stubs (not yet reversed) ----------------------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // poison: untouched bytes stay visible
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) { std::free(p); }
void StubTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubTaskComplexCtor(void* self) {
    ++g_taskComplexCtorCalls;
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
}
void StubTaskComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubTaskComplexDtor(void*) {}
void* StubGetSubTask(const void* self)
    asm("_ZNK12CTaskComplex10GetSubTaskEv");
void* StubGetSubTask(const void* self) {
    return Get<void*>(self, 0x10);
}
bool StubIsSimple(const void*) asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return false; }
void StubSetSubTask(void* self, void* sub)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
void StubSetSubTask(void* self, void* sub) {
    Put<void*>(self, 0x10, sub);
}
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void* self) {
    ++g_taskSimpleCtorCalls;
    Put<void*>(self, 0x8, nullptr);
}
void StubFallToDeath(void*, int32, const void*, bool, bool)
    asm("_ZN23CTaskComplexFallToDeathC1EiRK7CVectorbb");
void StubFallToDeath(void*, int32 dir, const void* vec,
                     bool railing, bool arg) {
    ++g_fallCalls;
    g_fallDir = dir;
    // Dir > 3 passes uninitialised stack in the original;
    // do not read it here.
    if (static_cast<uint32>(dir) <= 3)
        std::memcpy(g_fallVec, vec, sizeof(g_fallVec));
    g_fallBools[0] = railing;
    g_fallBools[1] = arg;
}
void StubFence() asm("_Z12AddDataFencev");
void StubFence() { ++g_fenceCalls; }
void StubSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32 expected, int32 actual) {
    ++g_serializeErrors;
    g_serializeErrorArgs[0] = expected;
    g_serializeErrorArgs[1] = actual;
}
} // extern "C"

int main() {
    // Ctor / Clone / GetTaskType; flags byte upper bits survive.
    ResetFakes();
    {
        Task* task = MakeTask(53, true, false, 2, true);
        assert(task->GetTaskType() == 217);
        assert(task->m_eMeansOfDeath == 53);
        assert(task->m_animGroup == 7 && task->m_animID == 30);
        assert(task->m_fBlendDelta == 1.5f);
        assert(task->m_fAnimSpeed == 2.5f);
        assert(task->m_bBeingKilledByStealth == 1);
        assert(task->m_bFallingToDeath == 0);
        assert(task->m_bFallToDeathOverRailing == 1);
        assert(Get<uint8>(task, 0x2C) == 0xAD); // 0xA8 | 0b101
        assert(Get<uint8>(task, 0x2D) == 0xAB); // untouched
        assert(task->m_iFallToDeathDir == 2);
        assert(task->m_pSubTask == nullptr);
        assert(task->m_pParent == nullptr);
        Task* clone = static_cast<Task*>(task->Clone());
        assert(clone->m_eMeansOfDeath == 53);
        assert(clone->m_animGroup == 7 && clone->m_animID == 30);
        assert(clone->m_fBlendDelta == 1.5f);
        assert(clone->m_fAnimSpeed == 2.5f);
        assert(Get<uint8>(clone, 0x2C) == 0xAD);
        assert(clone->m_iFallToDeathDir == 2);
        assert(clone->m_pSubTask == nullptr);
        delete clone;
        delete task;
        assert(g_allocSizes.size() == 2 &&
               g_allocSizes[0] == 0x38 && g_allocSizes[1] == 0x38);
    }

    // SayDeathSample jump table.
    ResetFakes();
    {
        const struct {
            int32 weapon;
            int32 sample; // -1 = silent
        } cases[] = {{48, 0x157}, {49, 0x156}, {50, 0x156},
                     {51, -1},    {52, 0x157}, {53, 0x155},
                     {54, 0x156}, {55, 0x157}, {0, 0x157},
                     {-1, 0x157}};
        for (const auto& c : cases) {
            Task* task = MakeTask(c.weapon);
            g_saySamples.clear();
            g_bloodCalls = 0;
            task->SayDeathSample(Ped());
            if (c.sample < 0) {
                assert(g_saySamples.empty());
            } else {
                assert(g_saySamples.size() == 1);
                assert(g_saySamples[0] == c.sample);
            }
            // Blood is only consulted for weapon 54.
            assert(g_bloodCalls == (c.weapon == 54 ? 1 : 0));
            assert(g_audioCalls == 0);
            delete task;
        }
        // Weapon 54 with blood on: extra audio event.
        Task* task = MakeTask(54);
        g_blood = true;
        task->SayDeathSample(Ped());
        assert(g_audioCalls == 1);
        assert(g_audioThis == g_ped.b + 0x198);
        assert(g_audioEvent == 0x77);
        assert(g_audioA == 0.0f && g_audioB == 1.0f);
        assert(g_audioPhysical == g_ped.b);
        delete task;
    }

    // MakeAbortable: priorities 1/2 delegate, others refuse.
    ResetFakes();
    {
        const CEvent* event =
            reinterpret_cast<const CEvent*>(std::size_t(0x1234));
        Task* task = MakeTask(10);
        SetSub(task);
        for (int32 priority : {1, 2}) {
            g_subAbort = true;
            assert(task->MakeAbortable(Ped(), priority, event));
            g_subAbort = false;
            assert(!task->MakeAbortable(Ped(), priority, event));
        }
        assert(g_subAbortCalls == 4);
        assert(g_subAbortPed == g_ped.b);
        assert(g_subAbortEvent == event);
        for (int32 priority : {0, 3, -1}) {
            assert(!task->MakeAbortable(Ped(), priority, event));
        }
        assert(g_subAbortCalls == 4);
        assert(g_subTypeCalls == 0);
        delete task;
    }

    // CreateFirstSubTask: plain SimpleDie.
    ResetFakes();
    {
        Task* task = MakeTask(10);
        CTask* sub = task->CreateFirstSubTask(Ped());
        assert(g_saySamples.size() == 1 &&
               g_saySamples[0] == 0x157);
        assert(g_pedStateCalls == 1 && g_pedState == 54);
        assert(g_clearTasksCalls == 1);
        assert(g_clearTasksThis == g_intelligence.b);
        assert(!g_clearA && g_clearB);
        assert(g_allocSizes.back() == 0x38);
        assert(WeakVtable(sub));
        assert(Get<int32>(sub, 0x10) == 7);
        assert(Get<int32>(sub, 0x14) == 30);
        assert(Get<void*>(sub, 0x18) == nullptr);
        assert(Get<int32>(sub, 0x20) == 0);
        assert(Get<float>(sub, 0x24) == 1.5f);
        assert(Get<float>(sub, 0x28) == 2.5f);
        assert(Get<uint8>(sub, 0x2C) == 0xA8); // poison & 0xFC
        assert(Get<void*>(sub, 0x30) == nullptr);
        std::free(sub);
        assert(task->ControlSubTask(Ped()) == nullptr);
        SetSub(task);
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        delete task;
    }

    // CreateFirstSubTask: weapon 53 drowns (flag bit8 clear).
    ResetFakes();
    {
        Task* task = MakeTask(53);
        CTask* sub = task->CreateFirstSubTask(Ped());
        assert(g_saySamples[0] == 0x155);
        assert(g_pedStateCalls == 1 && g_clearTasksCalls == 1);
        assert(g_allocSizes.back() == 0x40);
        assert(WeakVtable(sub));
        assert(Get<int32>(sub, 0x10) == 0);
        assert(Get<int32>(sub, 0x14) == 140);
        assert(Get<uint64>(sub, 0x18) == 0);
        assert(Get<float>(sub, 0x20) == 0.0f);
        assert(Get<float>(sub, 0x24) == 4.0f);
        assert(Get<int32>(sub, 0x28) == 0);
        assert(Get<uint8>(sub, 0x2C) == 0xA8);
        assert(Get<uint8>(sub, 0x2D) == 0xAB); // untouched
        assert(Get<void*>(sub, 0x30) == nullptr);
        assert(Get<uint8>(sub, 0x38) == 1);
        assert(Get<uint8>(sub, 0x39) == 0xAB); // untouched
        std::free(sub);
        delete task;
    }

    // Weapon 53 + flag bit8 set + bit39 clear: LeaveCar,
    // skipping SetPedState/ClearTasks.
    for (int32 vehicleField : {-1, 2, 5}) { // -1 = no vehicle
        ResetFakes();
        Put<int32>(g_ped.b, 0x584, 0x100);
        if (vehicleField >= 0) {
            Put<void*>(g_ped.b, 0x708, g_vehicle.b);
            Put<int32>(g_vehicle.b, 0x738, vehicleField);
        }
        Task* task = MakeTask(53);
        CTask* sub = task->CreateFirstSubTask(Ped());
        assert(g_leaveCarCalls == 1);
        assert(g_leaveCarVehicle ==
               (vehicleField >= 0 ? g_vehicle.b : nullptr));
        assert(g_leaveCarArgs[0] == 0 && g_leaveCarArgs[1] == 0);
        assert(!g_leaveCarBools[0] && g_leaveCarBools[1]);
        assert(g_allocSizes.back() == 0x50);
        assert(g_pedStateCalls == 0 && g_clearTasksCalls == 0);
        std::free(sub);
        delete task;
    }
    // Vehicle field 3/4, or bit39 set: normal path, where the
    // same flag bit (0x584 bit8 == byte 0x585 bit0) selects
    // DieInCar instead of Drown.
    for (int32 vehicleField : {3, 4}) {
        ResetFakes();
        Put<int32>(g_ped.b, 0x584, 0x100);
        Put<void*>(g_ped.b, 0x708, g_vehicle.b);
        Put<int32>(g_vehicle.b, 0x738, vehicleField);
        Task* task = MakeTask(53);
        CTask* sub = task->CreateFirstSubTask(Ped());
        assert(g_leaveCarCalls == 0);
        assert(g_pedStateCalls == 1);
        assert(g_allocSizes.back() == 0x28); // DieInCar
        std::free(sub);
        delete task;
    }
    ResetFakes();
    {
        Put<int32>(g_ped.b, 0x584, 0x100);
        Put<uint64>(g_ped.b, 0x58C, uint64(1) << 39);
        Task* task = MakeTask(53);
        CTask* sub = task->CreateFirstSubTask(Ped());
        assert(g_leaveCarCalls == 0);
        assert(g_allocSizes.back() == 0x28); // DieInCar
        std::free(sub);
        delete task;
    }

    // In-car byte: DieInCar wins over drown/fall/simple.
    ResetFakes();
    {
        Put<uint8>(g_ped.b, 0x585, 1);
        // Weapon != 53, else the LeaveCar path above wins.
        Task* task = MakeTask(10, false, true, 1, false);
        CTask* sub = task->CreateFirstSubTask(Ped());
        assert(g_pedStateCalls == 1 && g_clearTasksCalls == 1);
        assert(g_allocSizes.back() == 0x28);
        assert(WeakVtable(sub));
        assert(Get<int32>(sub, 0x18) == 10);
        assert(Get<uint64>(sub, 0x1C) == 0);
        assert(Get<uint16>(sub, 0x24) == 0);
        assert(Get<uint8>(sub, 0x26) == 0xAB); // untouched
        std::free(sub);
        delete task;
    }

    // Falling to death: direction vectors per dir.
    {
        const float expected[4][3] = {{4, 5, 6},
                                      {-1, -2, -3},
                                      {-4, -5, -6},
                                      {1, 2, 3}};
        for (int32 dir = 0; dir <= 3; ++dir) {
            ResetFakes();
            Task* task = MakeTask(10, false, true, dir, dir == 2);
            CTask* sub = task->CreateFirstSubTask(Ped());
            assert(g_fallCalls == 1 && g_fallDir == dir);
            assert(g_allocSizes.back() == 0x30);
            for (int i = 0; i < 3; ++i)
                assert(g_fallVec[i] == expected[dir][i]);
            assert(g_fallBools[0] == (dir == 2));
            assert(!g_fallBools[1]);
            std::free(sub);
            delete task;
        }
        // Dir out of range: ctor still called with the dir.
        ResetFakes();
        Task* task = MakeTask(10, false, true, 7, true);
        CTask* sub = task->CreateFirstSubTask(Ped());
        assert(g_fallCalls == 1 && g_fallDir == 7);
        assert(g_fallBools[0] && !g_fallBools[1]);
        std::free(sub);
        delete task;
    }

    // CreateNextSubTask dispatch on subtask type.
    ResetFakes();
    {
        Task* task = MakeTask(10);
        SetSub(task);
        for (int32 type : {212, 213, 215, 216}) {
            Put<uint64>(g_ped.b, 0x58C, 0);
            g_subType = type;
            assert(task->CreateNextSubTask(Ped()) == nullptr);
            assert(Get<uint64>(g_ped.b, 0x58C) == 0x100);
        }
        for (int32 type : {214, 211, 217, 0, 703, 705}) {
            Put<uint64>(g_ped.b, 0x58C, 0);
            g_subType = type;
            assert(task->CreateNextSubTask(Ped()) == nullptr);
            assert(Get<uint64>(g_ped.b, 0x58C) == 0);
        }
        // 704 + in-car byte: SimpleDrownInCar.
        Put<uint8>(g_ped.b, 0x585, 1);
        g_subType = 704;
        CTask* sub = task->CreateNextSubTask(Ped());
        assert(g_allocSizes.back() == 0x10);
        assert(WeakVtable(sub));
        std::free(sub);
        // 704 without the byte: CreateFirstSubTask again.
        Put<uint8>(g_ped.b, 0x585, 0);
        g_saySamples.clear();
        sub = task->CreateNextSubTask(Ped());
        assert(g_saySamples.size() == 1);
        assert(g_allocSizes.back() == 0x38); // SimpleDie
        assert(Get<int32>(sub, 0x10) == 7);
        std::free(sub);
        delete task;
    }

    // Serialize / CreateTask round trip (dir dropped, quirk).
    ResetFakes();
    {
        Task* task = MakeTask(53, true, true, 2, true);
        useDataFence = 1;
        task->Serialize();
        assert(g_fenceCalls == 7);
        assert(g_save.size() == 28);
        int32 saved[7];
        std::memcpy(saved, g_save.data(), sizeof(saved));
        assert(saved[0] == 217 && saved[1] == 53);
        assert(saved[2] == 7 && saved[3] == 30);
        float blend, speed;
        std::memcpy(&blend, &saved[4], 4);
        std::memcpy(&speed, &saved[5], 4);
        assert(blend == 1.5f && speed == 2.5f);
        assert(saved[6] == 2);
        assert(g_serializeErrors == 0);
        delete task;

        const uint16 fence = 0;
        PushLoad(fence);
        PushLoad<int32>(49);
        PushLoad(fence);
        PushLoad<int32>(9);
        PushLoad(fence);
        PushLoad<int32>(31);
        PushLoad(fence);
        PushLoad<float>(3.5f);
        PushLoad(fence);
        PushLoad<float>(4.5f);
        PushLoad(fence);
        PushLoad<int32>(3); // loaded then dropped
        CTask* created = Task::CreateTask();
        Task* createdTask = static_cast<Task*>(created);
        assert(createdTask->m_eMeansOfDeath == 49);
        assert(createdTask->m_animGroup == 9);
        assert(createdTask->m_animID == 31);
        assert(createdTask->m_fBlendDelta == 3.5f);
        assert(createdTask->m_fAnimSpeed == 4.5f);
        assert(createdTask->m_bBeingKilledByStealth == 0);
        assert(createdTask->m_bFallingToDeath == 0);
        assert(createdTask->m_bFallToDeathOverRailing == 0);
        assert(createdTask->m_iFallToDeathDir == 0);
        assert(g_loadPos == g_load.size());
        delete created;
        useDataFence = 0;
    }

    std::printf("test_task_complex_die: OK\n");
    return 0;
}
