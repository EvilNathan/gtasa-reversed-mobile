// Host tests for CTaskSimplePlayerOnFire
// (source/game/Task/TaskSimplePlayerOnFire.cpp). Recording
// fakes for every external; stubs for already-reversed symbols
// are weak (attribute in front, out-of-line), base/not-yet-
// reversed ones with weak inert stubs in collision_stubs.cpp
// are strong. No libc/libm/std:: or global new/delete stubs:
// malloc/free are real. The base class typeinfo storage is
// provided like the other task tests (CTaskSimple has no
// reversed key function yet); this class's own vtable/typeinfo
// come from the compiler. Reversed != verified: these tests
// pin the behaviour read from the disassembly, not device
// behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "game/Task/TaskSimplePlayerOnFire.h"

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

Raw g_ped, g_fire, g_intelligence, g_starter, g_otherPed;
std::vector<std::string> g_calls;
std::vector<std::size_t> g_allocSizes;
int g_deleteCalls = 0, g_baseCtorCalls = 0, g_baseDtorCalls = 0;
void* g_swimResult = nullptr;
bool g_swimClearsFire = false;
void* g_extinguishArg = nullptr;
void* g_calcSelf = nullptr;
const void* g_calcInflictor = nullptr;
float g_calcDamage = -1;
int32 g_calcWeapon = -1, g_calcPiece = -1;
bool g_calcJumped = true;
void* g_computeSelf = nullptr;
void* g_computePed = nullptr;
bool g_computeSpeak = true;
bool g_responseKilled = false;
uint8 g_pedsOnFire = 1;
void* g_sayPed = nullptr;
uint16 g_sayEvent = 0;
uint32 g_sayArg = 99;
float g_sayVolume = -1;
int g_fenceCalls = 0;
std::vector<char> g_save;
int g_serializeErrorExpected = -1, g_serializeErrorActual = -1;
// Captured CEventDamage construction / Add.
void* g_eventSelf = nullptr;
void* g_eventInflictor = reinterpret_cast<void*>(1);
uint32 g_eventTime = 0;
int32 g_eventWeapon = -1, g_eventPiece = -1;
uint8 g_eventHitDir = 99;
bool g_eventJumped = true, g_eventWitnessed = false;
void* g_addGroup = nullptr;
bool g_addPersistent = true;
char g_addedEvent[0x50];

void ResetFakes() {
    for (Raw* r : {&g_ped, &g_fire, &g_intelligence, &g_starter,
                   &g_otherPed})
        std::memset(r->b, 0, sizeof(r->b));
    Put<void*>(g_ped.b, 0x538, g_intelligence.b);
    Put<void*>(g_ped.b, 0x900, g_fire.b);
    Put<float>(g_ped.b, 0x908, 2.0f); // FireDamageMultiplier
    Put<void*>(g_fire.b, 0x18, g_starter.b);
    g_calls.clear();
    g_allocSizes.clear();
    g_deleteCalls = g_baseCtorCalls = g_baseDtorCalls = 0;
    g_swimResult = nullptr;
    g_swimClearsFire = false;
    g_extinguishArg = nullptr;
    g_calcSelf = nullptr;
    g_calcInflictor = nullptr;
    g_calcDamage = -1;
    g_calcWeapon = g_calcPiece = -1;
    g_calcJumped = true;
    g_computeSelf = g_computePed = nullptr;
    g_computeSpeak = true;
    g_responseKilled = false;
    g_pedsOnFire = 1;
    g_sayPed = nullptr;
    g_sayEvent = 0;
    g_sayArg = 99;
    g_sayVolume = -1;
    g_fenceCalls = 0;
    g_save.clear();
    g_serializeErrorExpected = g_serializeErrorActual = -1;
    g_eventSelf = nullptr;
    g_eventInflictor = reinterpret_cast<void*>(1);
    g_eventTime = 0;
    g_eventWeapon = g_eventPiece = -1;
    g_eventHitDir = 99;
    g_eventJumped = true;
    g_eventWitnessed = false;
    g_addGroup = nullptr;
    g_addPersistent = true;
    std::memset(g_addedEvent, 0, sizeof(g_addedEvent));
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
using Task = CTaskSimplePlayerOnFire;
int CountCall(const char* name) {
    int n = 0;
    for (const auto& c : g_calls)
        if (c == name)
            ++n;
    return n;
}

// Derived probe: pin the virtual dispatch in Serialize
// (GetTaskType).
struct TypeProbe : Task {
    mutable int calls = 0;
    int32 type = 255;
    int32 GetTaskType() const override {
        ++calls;
        return type;
    }
};
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
uint32 timerMsGlobal asm("_ZN6CTimer22m_snTimeInMillisecondsE") =
    100000;
float timerStepGlobal asm("_ZN6CTimer12ms_fTimeStepE") = 1.0f;
alignas(8) char playersGlobal[0x400] asm("_ZN6CWorld7PlayersE");
uint8 useDataFence asm("UseDataFence") = 0;
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");
} // extern "C"

namespace {
void ResetPlayers() {
    std::memset(playersGlobal, 0, sizeof(playersGlobal));
}
} // namespace

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void* StubGetTaskSwim(const void* intel)
    asm("_ZNK16CPedIntelligence11GetTaskSwimEv");
__attribute__((weak)) void* StubGetTaskSwim(const void* intel) {
    assert(intel == g_intelligence.b);
    g_calls.push_back("swim");
    if (g_swimClearsFire)
        Put<void*>(g_ped.b, 0x900, nullptr);
    return g_swimResult;
}
__attribute__((weak)) void StubCalcCtor(void* self,
                                        const void* inflictor,
                                        float damage,
                                        int32 weapon, int32 piece,
                                        bool jumped)
    asm("_ZN28CPedDamageResponseCalculatorC1EPK7CEntityf"
        "11eWeaponType14ePedPieceTypesb");
__attribute__((weak)) void StubCalcCtor(void* self,
                                        const void* inflictor,
                                        float damage,
                                        int32 weapon, int32 piece,
                                        bool jumped) {
    g_calls.push_back("calcctor");
    g_calcSelf = self;
    g_calcInflictor = inflictor;
    g_calcDamage = damage;
    g_calcWeapon = weapon;
    g_calcPiece = piece;
    g_calcJumped = jumped;
}
__attribute__((weak)) void StubCompute(void* self, void* ped,
                                       void* response, bool speak)
    asm("_ZN28CPedDamageResponseCalculator"
        "21ComputeDamageResponseEP4CPedR18CPedDamageResponseb");
__attribute__((weak)) void StubCompute(void* self, void* ped,
                                       void* response,
                                       bool speak) {
    g_calls.push_back("compute");
    g_computeSelf = self;
    g_computePed = ped;
    g_computeSpeak = speak;
    Put<float>(response, 0, 12.5f); // m_fHealthLost
    Put<float>(response, 4, 3.5f);  // m_fArmourLost
    Put<uint8>(response, 8, g_responseKilled ? 1 : 0);
    Put<uint8>(response, 0xA, 1); // m_bDamageCalculated
}
__attribute__((weak)) void StubCalcDtor(void* self)
    asm("_ZN28CPedDamageResponseCalculatorD1Ev");
__attribute__((weak)) void StubCalcDtor(void* self) {
    assert(self == g_calcSelf);
    g_calls.push_back("calcdtor");
}
__attribute__((weak)) uint8 StubPedsOnFire()
    asm("_ZN13CLocalisation10PedsOnFireEv");
__attribute__((weak)) uint8 StubPedsOnFire() {
    g_calls.push_back("pedsonfire");
    return g_pedsOnFire;
}
__attribute__((weak)) int16 StubSay(void* ped, uint16 event,
                                    uint32 arg, float volume,
                                    uint8 a, uint8 b, uint8 c)
    asm("_ZN4CPed3SayEtjfhhh");
__attribute__((weak)) int16 StubSay(void* ped, uint16 event,
                                    uint32 arg, float volume,
                                    uint8 a, uint8 b, uint8 c) {
    assert(a == 0 && b == 0 && c == 0);
    g_calls.push_back("say");
    g_sayPed = ped;
    g_sayEvent = event;
    g_sayArg = arg;
    g_sayVolume = volume;
    return 0;
}
__attribute__((weak)) void StubEventCtor(void* self,
                                         void* inflictor,
                                         uint32 time, int32 weapon,
                                         int32 piece, uint8 hitDir,
                                         bool jumped, bool witnessed)
    asm("_ZN12CEventDamageC1EP7CEntityj11eWeaponType"
        "14ePedPieceTypeshbb");
__attribute__((weak)) void StubEventCtor(void* self,
                                         void* inflictor,
                                         uint32 time, int32 weapon,
                                         int32 piece, uint8 hitDir,
                                         bool jumped,
                                         bool witnessed) {
    g_calls.push_back("eventctor");
    std::memset(self, 0xEE, 0x50);
    g_eventSelf = self;
    g_eventInflictor = inflictor;
    g_eventTime = time;
    g_eventWeapon = weapon;
    g_eventPiece = piece;
    g_eventHitDir = hitDir;
    g_eventJumped = jumped;
    g_eventWitnessed = witnessed;
}
__attribute__((weak)) void StubEventDtor(void* self)
    asm("_ZN12CEventDamageD1Ev");
__attribute__((weak)) void StubEventDtor(void* self) {
    assert(self == g_eventSelf);
    g_calls.push_back("eventdtor");
}
__attribute__((weak)) void StubEventGroupAdd(void* group,
                                             void* event,
                                             bool persistent)
    asm("_ZN11CEventGroup3AddER6CEventb");
__attribute__((weak)) void StubEventGroupAdd(void* group,
                                             void* event,
                                             bool persistent) {
    g_calls.push_back("eventadd");
    g_addGroup = group;
    g_addPersistent = persistent;
    std::memcpy(g_addedEvent, event, sizeof(g_addedEvent));
}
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
    Put<void*>(self, 0x8, nullptr); // m_pParent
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
void StubExtinguish(void* fire) asm("_ZN5CFire10ExtinguishEv");
void StubExtinguish(void* fire) {
    g_calls.push_back("extinguish");
    g_extinguishArg = fire;
}
void StubAddFence() asm("_Z12AddDataFencev");
void StubAddFence() { ++g_fenceCalls; }
void StubSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32 expected, int32 actual) {
    g_serializeErrorExpected = expected;
    g_serializeErrorActual = actual;
}
} // extern "C"

int main() {
    // Ctor / Clone / GetTaskType / MakeAbortable / dtor.
    ResetFakes();
    ResetPlayers();
    {
        assert(Task::ms_iOnFireTime == 5000);
        Task* task = new Task();
        assert(task->GetTaskType() == 255);
        assert(task->m_timer.m_iStartTime == 0 &&
               task->m_timer.m_iDuration == 0 &&
               task->m_timer.m_bIsActive == 0 &&
               task->m_timer.m_bIsStopped == 0);
        assert(!task->m_bAddedDamageEvent);
        // Padding untouched (quirk).
        assert(Get<uint8>(task, 0x1A) == 0xAB);
        assert(Get<uint8>(task, 0x1B) == 0xAB);
        assert(Get<uint8>(task, 0x1D) == 0xAB);
        assert(Get<uint8>(task, 0x1E) == 0xAB);
        assert(Get<uint8>(task, 0x1F) == 0xAB);
        assert(task->m_pParent == nullptr);
        assert(g_baseCtorCalls == 1);
        assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x20);
        // Clone copies nothing, even from a used task.
        task->m_timer.m_bIsActive = 1;
        task->m_timer.m_iStartTime = 123;
        task->m_bAddedDamageEvent = true;
        Task* clone = static_cast<Task*>(task->Clone());
        assert(clone != task && clone->GetTaskType() == 255);
        assert(clone->m_timer.m_bIsActive == 0 &&
               clone->m_timer.m_iStartTime == 0 &&
               !clone->m_bAddedDamageEvent);
        assert(Get<uint8>(clone, 0x1D) == 0xAB);
        assert(g_allocSizes.size() == 2 && g_allocSizes[1] == 0x20);
        // MakeAbortable always false, arguments ignored.
        for (int32 priority : {0, 1, 2, 3, -1}) {
            bool aborted =
                task->MakeAbortable(nullptr, priority, nullptr);
            assert(!aborted);
        }
        delete clone;
        delete task;
        assert(g_deleteCalls == 2 && g_baseDtorCalls == 2);
    }

    // No fire: first call arms the timer, then finishes.
    ResetFakes();
    ResetPlayers();
    {
        Task task;
        Put<void*>(g_ped.b, 0x900, nullptr);
        timerMsGlobal = 42000;
        bool done = task.ProcessPed(Ped());
        assert(done);
        assert(task.m_timer.m_bIsActive == 1 &&
               task.m_timer.m_iStartTime == 42000 &&
               task.m_timer.m_iDuration == 5000);
        assert(g_calls.empty());
        // Active timer, still no fire: timer left alone.
        timerMsGlobal = 99000;
        done = task.ProcessPed(Ped());
        assert(done);
        assert(task.m_timer.m_iStartTime == 42000);
        assert(g_calls.empty());
    }

    // Burning, not killed: damage path on the very first call
    // (timer armed in the same call), then scream.
    ResetFakes();
    ResetPlayers();
    {
        Task task;
        timerMsGlobal = 100000;
        timerStepGlobal = 1.0f;
        bool done = task.ProcessPed(Ped());
        assert(!done);
        assert(task.m_timer.m_bIsActive == 1 &&
               task.m_timer.m_iStartTime == 100000 &&
               task.m_timer.m_iDuration == 5000);
        assert(g_calls == std::vector<std::string>(
                              {"swim", "calcctor", "compute",
                               "calcdtor", "pedsonfire", "say"}));
        // damage = 2.0 * 500 * 1.0 / 1000 = 1.0
        assert(g_calcInflictor == g_starter.b);
        assert(g_calcDamage == 1.0f && g_calcWeapon == 37 &&
               g_calcPiece == 3 && !g_calcJumped);
        assert(g_computeSelf == g_calcSelf &&
               g_computePed == g_ped.b && !g_computeSpeak);
        assert(g_sayPed == g_ped.b && g_sayEvent == 346 &&
               g_sayArg == 0 && g_sayVolume == 0.1f);
        assert(!task.m_bAddedDamageEvent);
    }
    // Damage scales with multiplier and time step, in order.
    ResetFakes();
    ResetPlayers();
    {
        Task task;
        Put<float>(g_ped.b, 0x908, 0.5f);
        timerStepGlobal = 2.0f;
        bool done = task.ProcessPed(Ped());
        assert(!done);
        assert(g_calcDamage == 0.5f); // 0.5*500*2/1000
    }
    // Localisation off: no scream.
    ResetFakes();
    ResetPlayers();
    {
        Task task;
        g_pedsOnFire = 0;
        bool done = task.ProcessPed(Ped());
        assert(!done);
        assert(CountCall("say") == 0);
        assert(CountCall("compute") == 1);
    }
    // bNotDamagedByFlames: calculation skipped, scream stays.
    ResetFakes();
    ResetPlayers();
    {
        Task task;
        Put<uint8>(g_ped.b, 0x66, 0x8);
        bool done = task.ProcessPed(Ped());
        assert(!done);
        assert(CountCall("calcctor") == 0);
        assert(CountCall("say") == 1);
    }
    // Fire pointer cleared between the swim check and the
    // calculation: inflictor is nullptr (quirk branch).
    ResetFakes();
    ResetPlayers();
    {
        Task task;
        g_swimClearsFire = true;
        bool done = task.ProcessPed(Ped());
        assert(!done);
        assert(g_calcInflictor == nullptr);
    }

    // Fireproof player: no damage, task does not finish.
    ResetFakes();
    ResetPlayers();
    {
        Task task;
        Put<void*>(playersGlobal, 0, g_ped.b);
        Put<uint8>(playersGlobal, 0x18A, 1); // FireProof
        bool done = task.ProcessPed(Ped());
        assert(!done);
        assert(g_calls == std::vector<std::string>({"swim"}));
        // Same ped, not fireproof: damage proceeds.
        Put<uint8>(playersGlobal, 0x18A, 0);
        done = task.ProcessPed(Ped());
        assert(!done);
        assert(CountCall("compute") == 1);
    }
    // FireProof set but this ped is not Players[0]: proceeds.
    ResetFakes();
    ResetPlayers();
    {
        Task task;
        Put<void*>(playersGlobal, 0, g_otherPed.b);
        Put<uint8>(playersGlobal, 0x18A, 1);
        bool done = task.ProcessPed(Ped());
        assert(!done);
        assert(CountCall("compute") == 1);
    }

    // Expiry: start+duration <= now extinguishes and finishes;
    // the swim check is not even reached.
    ResetFakes();
    ResetPlayers();
    {
        Task task;
        task.m_timer.m_bIsActive = 1;
        task.m_timer.m_iStartTime = 100000;
        task.m_timer.m_iDuration = 5000;
        timerMsGlobal = 104999;
        bool done = task.ProcessPed(Ped());
        assert(!done);
        assert(CountCall("extinguish") == 0);
        timerMsGlobal = 105000;
        done = task.ProcessPed(Ped());
        assert(done);
        assert(CountCall("extinguish") == 1);
        assert(g_extinguishArg == g_fire.b);
        assert(CountCall("swim") == 1); // only the first call
        assert(CountCall("compute") == 1);
    }
    // Swimming extinguishes before expiry.
    ResetFakes();
    ResetPlayers();
    {
        Task task;
        task.m_timer.m_bIsActive = 1;
        task.m_timer.m_iStartTime = 100000;
        task.m_timer.m_iDuration = 5000;
        timerMsGlobal = 101000;
        g_swimResult = g_otherPed.b;
        bool done = task.ProcessPed(Ped());
        assert(done);
        assert(CountCall("extinguish") == 1);
        assert(g_extinguishArg == g_fire.b);
        assert(CountCall("compute") == 0);
    }
    // Stopped timer restarts from now, clears stopped.
    ResetFakes();
    ResetPlayers();
    {
        Task task;
        task.m_timer.m_bIsActive = 1;
        task.m_timer.m_bIsStopped = 1;
        task.m_timer.m_iStartTime = 0;
        task.m_timer.m_iDuration = 5000;
        timerMsGlobal = 200000;
        bool done = task.ProcessPed(Ped());
        assert(!done);
        assert(task.m_timer.m_bIsStopped == 0 &&
               task.m_timer.m_iStartTime == 200000);
        assert(CountCall("extinguish") == 0);
    }
    // Unsigned expiry compare: start+duration wraps to 0.
    ResetFakes();
    ResetPlayers();
    {
        Task task;
        task.m_timer.m_bIsActive = 1;
        task.m_timer.m_iStartTime = -5000;
        task.m_timer.m_iDuration = 5000;
        timerMsGlobal = 1000;
        bool done = task.ProcessPed(Ped());
        assert(done);
        assert(CountCall("extinguish") == 1);
        // 0x7FFFFFFF+5000 is huge unsigned: not expired.
        ResetFakes();
        Task task2;
        task2.m_timer.m_bIsActive = 1;
        task2.m_timer.m_iStartTime = 0x7FFFFFFF;
        task2.m_timer.m_iDuration = 5000;
        done = task2.ProcessPed(Ped());
        assert(!done);
        assert(CountCall("extinguish") == 0);
    }

    // Killed: scream, then a damage event with nullptr
    // inflictor and the computed response copied in; the task
    // still returns false. A second kill finishes silently.
    ResetFakes();
    ResetPlayers();
    {
        Task task;
        timerMsGlobal = 300000;
        g_responseKilled = true;
        Put<uint64>(g_ped.b, 0x584, uint64(1) << 8); // bInVehicle
        bool done = task.ProcessPed(Ped());
        assert(!done);
        assert(task.m_bAddedDamageEvent);
        assert(g_calls == std::vector<std::string>(
                              {"swim", "calcctor", "compute",
                               "calcdtor", "pedsonfire", "say",
                               "eventctor", "eventadd",
                               "eventdtor"}));
        assert(g_eventInflictor == nullptr);
        assert(g_eventTime == 300000 && g_eventWeapon == 37 &&
               g_eventPiece == 3 && g_eventHitDir == 0 &&
               !g_eventJumped && g_eventWitnessed);
        assert(g_addGroup ==
               static_cast<char*>(g_intelligence.b) + 0xC8);
        assert(!g_addPersistent);
        // Response at event+0x40, rest of the event untouched
        // by the copy.
        assert(Get<float>(g_addedEvent, 0x40) == 12.5f);
        assert(Get<float>(g_addedEvent, 0x44) == 3.5f);
        assert(Get<uint8>(g_addedEvent, 0x48) == 1);
        assert(Get<uint8>(g_addedEvent, 0x4A) == 1);
        assert(Get<uint8>(g_addedEvent, 0x3F) == 0xEE);
        assert(Get<uint8>(g_addedEvent, 0x4C) == 0xEE);
        // Second call, killed again: finishes, no new event,
        // no scream (quirk).
        g_calls.clear();
        done = task.ProcessPed(Ped());
        assert(done);
        assert(CountCall("eventctor") == 0);
        assert(CountCall("say") == 0);
        assert(CountCall("compute") == 1);
    }
    // Killed on foot: witnessedInVehicle false.
    ResetFakes();
    ResetPlayers();
    {
        Task task;
        g_responseKilled = true;
        bool done = task.ProcessPed(Ped());
        assert(!done);
        assert(!g_eventWitnessed);
        assert(task.m_bAddedDamageEvent);
    }

    // Serialize: only the type id, fence before it.
    for (uint8 fence : {uint8(0), uint8(1)}) {
        ResetFakes();
        ResetPlayers();
        Task task;
        useDataFence = fence;
        task.Serialize();
        assert(g_fenceCalls == (fence ? 1 : 0));
        assert(g_save.size() == 4);
        int32 savedType;
        std::memcpy(&savedType, g_save.data(), 4);
        assert(savedType == 255);
        assert(g_serializeErrorExpected == -1);
        useDataFence = 0;
    }
    // Wrong type id (via override): id saved, then
    // ClassSerializeError(255, actual); GetTaskType is called
    // three times on this path, twice on the success path.
    ResetFakes();
    ResetPlayers();
    {
        TypeProbe task;
        task.Serialize();
        assert(task.calls == 2 && g_save.size() == 4);
        ResetFakes();
        TypeProbe bad;
        bad.type = 999;
        bad.Serialize();
        assert(bad.calls == 3);
        assert(g_save.size() == 4);
        int32 savedType;
        std::memcpy(&savedType, g_save.data(), 4);
        assert(savedType == 999);
        assert(g_serializeErrorExpected == 255 &&
               g_serializeErrorActual == 999);
    }

    std::printf("all tests passed\n");
    return 0;
}
