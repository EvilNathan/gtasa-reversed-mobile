// Host tests for CTaskComplexOnFire
// (source/game/Task/TaskComplexOnFire.cpp). Recording fakes
// for every external; stubs for already-reversed symbols are
// weak (attribute in front), the rest are strong and live
// only here. No libc/libm/std:: stubs (malloc/free are the
// real ones); the inline die subtask vtable is a weak extern
// in the .cpp and stays null here, so its vtable pointer
// reads as 0x10. The base-class typeinfo is provided like
// the other task tests. Reversed != verified: these tests
// pin the behaviour read from the disassembly, not device
// behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskComplexOnFire.h"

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

Raw g_ped, g_sub, g_fire, g_player;
void* g_subVtable[16];
int g_subType = 911;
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
int g_taskComplexCtorCalls = 0, g_taskComplexDtorCalls = 0;
int g_findPlayerCalls = 0, g_findPlayerArg = 0;
int g_fleeCtorCalls = 0;
void* g_fleeEntity = nullptr;
bool g_fleeScream = true;
float g_fleeSafeDistance = 0, g_fleeThreshold = 0;
int32 g_fleeTime = 0, g_fleeCheckPeriod = 0;
int g_extinguishCalls = 0;
void* g_extinguishThis = nullptr;
bool g_pedsOnFire = false;
int g_sayCalls = 0;
uint16 g_saySample = 0;
float g_sayVolume = 0;
int g_calcCtorCalls = 0, g_calcDtorCalls = 0, g_computeCalls = 0;
const void* g_calcInflictor = nullptr;
float g_calcDamage = 0;
int32 g_calcWeapon = 0, g_calcPiece = 0;
bool g_calcArg = true, g_computeArg = true;
void* g_computePed = nullptr;
uint8 g_responseAtCompute[0x0C] = {};
bool g_killed = false;
int g_registerKillCalls = 0;
const void* g_killPed = nullptr;
const void* g_killInflictor = nullptr;
int32 g_killWeapon = 0;
bool g_killArg = true;
int g_fenceCalls = 0, g_serializeErrors = 0;
std::vector<char> g_save;

void ResetFakes() {
    g_subType = 911;
    g_subTypeCalls = 0;
    g_subAbort = true;
    g_subAbortCalls = 0;
    g_subAbortPriority = -1;
    g_subAbortPed = nullptr;
    g_subAbortEvent = nullptr;
    g_allocSizes.clear();
    g_taskComplexCtorCalls = g_taskComplexDtorCalls = 0;
    g_findPlayerCalls = 0;
    g_findPlayerArg = 0;
    g_fleeCtorCalls = 0;
    g_fleeEntity = nullptr;
    g_fleeScream = true;
    g_fleeSafeDistance = g_fleeThreshold = 0;
    g_fleeTime = g_fleeCheckPeriod = 0;
    g_extinguishCalls = 0;
    g_extinguishThis = nullptr;
    g_pedsOnFire = false;
    g_sayCalls = 0;
    g_saySample = 0;
    g_sayVolume = 0;
    g_calcCtorCalls = g_calcDtorCalls = g_computeCalls = 0;
    g_calcInflictor = nullptr;
    g_calcDamage = 0;
    g_calcWeapon = g_calcPiece = 0;
    g_calcArg = g_computeArg = true;
    g_computePed = nullptr;
    std::memset(g_responseAtCompute, 0xEE,
                sizeof(g_responseAtCompute));
    g_killed = false;
    g_registerKillCalls = 0;
    g_killPed = g_killInflictor = nullptr;
    g_killWeapon = 0;
    g_killArg = true;
    g_fenceCalls = g_serializeErrors = 0;
    g_save.clear();
    for (Raw* raw : {&g_ped, &g_sub, &g_fire, &g_player})
        std::memset(raw->b, 0, sizeof(raw->b));
    for (void*& slot : g_subVtable)
        slot = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    g_subVtable[7] = reinterpret_cast<void*>(&FakeSubAbort);
    Put<void*>(g_sub.b, 0, g_subVtable);
    Put<void*>(g_ped.b, 0x900, g_fire.b);        // m_pFire
    Put<float>(g_ped.b, 0x908, 2.0f);           // multiplier
    Put<void*>(g_fire.b, 0x18, g_player.b);      // inflictor
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
using Task = CTaskComplexOnFire;
Task* MakeTask() {
    Task* task = new Task();
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    return task;
}
void CheckDieTask(CTask* die) {
    assert(die != nullptr);
    assert(Get<void*>(die, 0) ==
           reinterpret_cast<void*>(std::size_t(0x10)));
    assert(Get<int32>(die, 0x18) == 0);
    assert(Get<int32>(die, 0x1C) == 0);
    assert(Get<int32>(die, 0x20) == 15);
    assert(Get<float>(die, 0x24) == 4.0f);
    assert(Get<float>(die, 0x28) == 0.0f);
    // Poisoned allocation byte keeps its upper 5 bits.
    assert(Get<uint8>(die, 0x2C) == 0xA8);
    assert(Get<int32>(die, 0x30) == 0);
    assert(Get<uint8>(die, 0x34) == 0xAB); // untouched
}
void CheckFleeArgs() {
    assert(g_findPlayerCalls == 1 && g_findPlayerArg == -1);
    assert(g_fleeCtorCalls == 1);
    assert(g_fleeEntity == g_player.b);
    assert(g_fleeScream == false);
    assert(g_fleeSafeDistance == 1000.0f);
    assert(g_fleeTime == 100000);
    // Distinct stub values prove the ms_* globals are read.
    assert(g_fleeCheckPeriod == 777);
    assert(g_fleeThreshold == 2.5f);
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
uint8 useDataFence asm("UseDataFence") = 0;
__attribute__((weak)) extern const int32 smartFleeCheckPeriod
    asm("_ZN27CTaskComplexSmartFleeEntity24ms_iEntityPosCheckPeriodE") =
        777;
__attribute__((weak)) extern const float smartFleeChangeThreshold
    asm("_ZN27CTaskComplexSmartFleeEntity28ms_fEntityPosChangeThresholdE") =
        2.5f;
__attribute__((weak)) float timerTimeStep
    asm("_ZN6CTimer12ms_fTimeStepE") = 0.5f;
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubFleeCtor(void*, void* entity,
                                        bool scream,
                                        float safeDistance,
                                        int32 fleeTime,
                                        int32 checkPeriod,
                                        float threshold)
    asm("_ZN27CTaskComplexSmartFleeEntityC1EP7CEntitybfiif");
__attribute__((weak)) void StubFleeCtor(void*, void* entity,
                                        bool scream,
                                        float safeDistance,
                                        int32 fleeTime,
                                        int32 checkPeriod,
                                        float threshold) {
    ++g_fleeCtorCalls;
    g_fleeEntity = entity;
    g_fleeScream = scream;
    g_fleeSafeDistance = safeDistance;
    g_fleeTime = fleeTime;
    g_fleeCheckPeriod = checkPeriod;
    g_fleeThreshold = threshold;
}
__attribute__((weak)) bool StubPedsOnFire()
    asm("_ZN13CLocalisation10PedsOnFireEv");
__attribute__((weak)) bool StubPedsOnFire() {
    return g_pedsOnFire;
}
__attribute__((weak)) void StubSay(void*, uint16 sample, uint32,
                                   float volume, uint8, uint8,
                                   uint8)
    asm("_ZN4CPed3SayEtjfhhh");
__attribute__((weak)) void StubSay(void* ped, uint16 sample,
                                   uint32 arg, float volume,
                                   uint8 a, uint8 b, uint8 c) {
    assert(ped == g_ped.b && arg == 0);
    assert(a == 0 && b == 0 && c == 0);
    ++g_sayCalls;
    g_saySample = sample;
    g_sayVolume = volume;
}
__attribute__((weak)) void StubRegisterKill(const void* ped,
                                            const void* inflictor,
                                            int32 weapon, bool arg)
    asm("_ZN13CEventHandler12RegisterKillEPK4CPedPK7CEntity11eWeaponTypeb");
__attribute__((weak)) void StubRegisterKill(const void* ped,
                                            const void* inflictor,
                                            int32 weapon, bool arg) {
    ++g_registerKillCalls;
    g_killPed = ped;
    g_killInflictor = inflictor;
    g_killWeapon = weapon;
    g_killArg = arg;
}
__attribute__((weak)) void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSave(void* data, int32 size) {
    const char* p = static_cast<const char*>(data);
    g_save.insert(g_save.end(), p, p + size);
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
void StubTaskComplexDtor(void*) { ++g_taskComplexDtorCalls; }
void* StubGetSubTask(const void* self)
    asm("_ZNK12CTaskComplex10GetSubTaskEv");
void* StubGetSubTask(const void* self) {
    return Get<void*>(self, 0x10);
}
bool StubIsSimple(const void*) asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return false; }
bool StubMakeAbortable(void*, void*, int32, const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
bool StubMakeAbortable(void*, void*, int32, const void*) {
    return false;
}
void StubSetSubTask(void* self, void* sub)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
void StubSetSubTask(void* self, void* sub) {
    Put<void*>(self, 0x10, sub);
}
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void* StubFindPlayerPed(int32 player) asm("_Z13FindPlayerPedi");
void* StubFindPlayerPed(int32 player) {
    ++g_findPlayerCalls;
    g_findPlayerArg = player;
    return g_player.b;
}
void StubExtinguish(void* self) asm("_ZN5CFire10ExtinguishEv");
void StubExtinguish(void* self) {
    ++g_extinguishCalls;
    g_extinguishThis = self;
}
void StubCalcCtor(void*, const void* inflictor, float damage,
                  int32 weapon, int32 piece, bool arg)
    asm("_ZN28CPedDamageResponseCalculatorC1EPK7CEntityf11eWeaponType14ePedPieceTypesb");
void StubCalcCtor(void*, const void* inflictor, float damage,
                  int32 weapon, int32 piece, bool arg) {
    ++g_calcCtorCalls;
    g_calcInflictor = inflictor;
    g_calcDamage = damage;
    g_calcWeapon = weapon;
    g_calcPiece = piece;
    g_calcArg = arg;
}
void StubCompute(void*, void* ped, void* response, bool arg)
    asm("_ZN28CPedDamageResponseCalculator21ComputeDamageResponseEP4CPedR18CPedDamageResponseb");
void StubCompute(void*, void* ped, void* response, bool arg) {
    ++g_computeCalls;
    g_computePed = ped;
    g_computeArg = arg;
    std::memcpy(g_responseAtCompute, response, 0x0C);
    Put<uint8>(response, 0x08, g_killed ? 1 : 0);
}
void StubCalcDtor(void*)
    asm("_ZN28CPedDamageResponseCalculatorD1Ev");
void StubCalcDtor(void*) { ++g_calcDtorCalls; }
void StubFence() asm("_Z12AddDataFencev");
void StubFence() { ++g_fenceCalls; }
void StubSerializeError(int32, int32)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32, int32) { ++g_serializeErrors; }
} // extern "C"

int main() {
    // Ctor / Clone / GetTaskType / deleting dtor.
    ResetFakes();
    {
        Task* task = MakeTask();
        assert(task->GetTaskType() == 250);
        assert(task->m_pParent == nullptr);
        assert(g_allocSizes.size() == 1 &&
               g_allocSizes[0] == 0x18);
        CTask* clone = task->Clone();
        assert(clone != nullptr && clone != task);
        assert(clone->GetTaskType() == 250);
        assert(g_allocSizes.size() == 2 &&
               g_allocSizes[1] == 0x18);
        delete clone;
        delete task;
        assert(g_taskComplexDtorCalls == 2);
    }

    // CreateNextSubTask: type read, result discarded, nullptr.
    ResetFakes();
    {
        Task* task = MakeTask();
        g_subType = 911;
        assert(task->CreateNextSubTask(Ped()) == nullptr);
        assert(g_subTypeCalls == 1);
        delete task;
    }

    // CreateSubTask(217) inline die; (911) flee; else nullptr.
    ResetFakes();
    {
        Task* task = MakeTask();
        CTask* die = task->CreateSubTask(217);
        assert(g_allocSizes.back() == 0x38);
        CheckDieTask(die);
        std::free(die);
        CTask* flee = task->CreateSubTask(911);
        assert(flee != nullptr);
        assert(g_allocSizes.back() == 0x50);
        CheckFleeArgs();
        std::free(flee);
        const std::size_t allocs = g_allocSizes.size();
        assert(task->CreateSubTask(250) == nullptr);
        assert(task->CreateSubTask(0) == nullptr);
        assert(task->CreateSubTask(-1) == nullptr);
        assert(g_allocSizes.size() == allocs);
        delete task;
    }

    // CreateFirstSubTask: flee, ped ignored (null is fine).
    ResetFakes();
    {
        Task* task = MakeTask();
        CTask* flee = task->CreateFirstSubTask(nullptr);
        assert(flee != nullptr);
        assert(g_allocSizes.back() == 0x50);
        CheckFleeArgs();
        std::free(flee);
        delete task;
    }

    // ControlSubTask, subtask not 911: returned unchanged;
    // in water with a fire extinguishes it first.
    ResetFakes();
    {
        Task* task = MakeTask();
        g_subType = 203;
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        assert(g_extinguishCalls == 0);
        Put<uint8>(g_ped.b, 0x65, 0x01); // bIsInWater
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        assert(g_extinguishCalls == 1 &&
               g_extinguishThis == g_fire.b);
        Put<void*>(g_ped.b, 0x900, nullptr);
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        assert(g_extinguishCalls == 1); // no fire, no call
        assert(g_sayCalls == 0 && g_calcCtorCalls == 0);
        delete task;
    }

    // ControlSubTask, 911 but fire gone: abort decides.
    ResetFakes();
    {
        Task* task = MakeTask();
        Put<void*>(g_ped.b, 0x900, nullptr);
        g_subAbort = true;
        assert(task->ControlSubTask(Ped()) == nullptr);
        assert(g_subAbortCalls == 1 &&
               g_subAbortPed == g_ped.b &&
               g_subAbortPriority == 1 &&
               g_subAbortEvent == nullptr);
        g_subAbort = false;
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        assert(g_calcCtorCalls == 0 && g_sayCalls == 0);
        delete task;
    }

    // ControlSubTask, 911 + fire, damage does not kill:
    // Say gated by PedsOnFire, calculator args exact,
    // response zeroed before ComputeDamageResponse.
    ResetFakes();
    {
        Task* task = MakeTask();
        g_pedsOnFire = false;
        g_killed = false;
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        assert(g_sayCalls == 0);
        assert(g_calcCtorCalls == 1 &&
               g_calcInflictor == g_player.b);
        // 2.0 * 500 * 0.5 / 1000 = 0.5
        assert(g_calcDamage == 0.5f);
        assert(g_calcWeapon == 37 && g_calcPiece == 3 &&
               g_calcArg == false);
        assert(g_computeCalls == 1 &&
               g_computePed == g_ped.b &&
               g_computeArg == false);
        for (uint8 byte : g_responseAtCompute)
            assert(byte == 0);
        assert(g_calcDtorCalls == 1);
        assert(g_subAbortCalls == 0 &&
               g_registerKillCalls == 0);
        g_pedsOnFire = true;
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        assert(g_sayCalls == 1 && g_saySample == 346 &&
               g_sayVolume == 0.1f);
        delete task;
    }

    // bNotDamagedByFlames: Say still happens, no damage.
    ResetFakes();
    {
        Task* task = MakeTask();
        g_pedsOnFire = true;
        Put<uint8>(g_ped.b, 0x66, 0x08);
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        assert(g_sayCalls == 1);
        assert(g_calcCtorCalls == 0 && g_computeCalls == 0);
        delete task;
    }

    // Killed but subtask refuses abort: subtask returned,
    // no die task, no RegisterKill.
    ResetFakes();
    {
        Task* task = MakeTask();
        g_killed = true;
        g_subAbort = false;
        const std::size_t allocs = g_allocSizes.size();
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        assert(g_subAbortCalls == 1);
        assert(g_allocSizes.size() == allocs);
        assert(g_registerKillCalls == 0);
        delete task;
    }

    // Killed and aborted: die task + RegisterKill(18).
    ResetFakes();
    {
        Task* task = MakeTask();
        g_killed = true;
        g_subAbort = true;
        CTask* die = task->ControlSubTask(Ped());
        assert(g_allocSizes.back() == 0x38);
        CheckDieTask(die);
        assert(g_registerKillCalls == 1 &&
               g_killPed == g_ped.b &&
               g_killInflictor == g_player.b &&
               g_killWeapon == 18 && g_killArg == false);
        std::free(die);
        delete task;
    }

    // ComputeFireDamage direct: no fire -> null inflictor;
    // flameproof -> nothing; response not zeroed by callee.
    ResetFakes();
    {
        Put<void*>(g_ped.b, 0x900, nullptr);
        alignas(8) char response[0x0C];
        std::memset(response, 0x5A, sizeof(response));
        Task::ComputeFireDamage(
            Ped(),
            *reinterpret_cast<CPedDamageResponse*>(response));
        assert(g_calcCtorCalls == 1 &&
               g_calcInflictor == nullptr);
        assert(g_calcDamage == 0.5f);
        assert(g_responseAtCompute[0] == 0x5A);
        Put<uint8>(g_ped.b, 0x66, 0x08);
        Task::ComputeFireDamage(
            Ped(),
            *reinterpret_cast<CPedDamageResponse*>(response));
        assert(g_calcCtorCalls == 1); // unchanged
    }

    // Serialize: type int32 saved, fence only when enabled.
    ResetFakes();
    {
        Task* task = MakeTask();
        useDataFence = 0;
        task->Serialize();
        assert(g_fenceCalls == 0);
        assert(g_save.size() == 4);
        assert(Get<int32>(g_save.data(), 0) == 250);
        useDataFence = 1;
        task->Serialize();
        assert(g_fenceCalls == 1);
        assert(g_save.size() == 8);
        assert(Get<int32>(g_save.data(), 4) == 250);
        useDataFence = 0;
        assert(g_serializeErrors == 0);
        delete task;
    }

    std::printf("test_task_complex_on_fire: OK\n");
    return 0;
}
