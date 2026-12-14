// Host tests for CTaskComplexSunbathe
// (source/game/Task/TaskComplexSunbathe.cpp). Recording fakes
// for every external; stubs for already-reversed symbols are
// weak (attribute in front), base/unreversed ones are strong
// and live only here. No libc/libm/std:: stubs (rand/malloc
// are the real ones, seeded for determinism); the pause
// vtable is a weak extern in the .cpp and stays null here, so
// that vtable pointer reads as 0x10. Reversed != verified:
// these tests pin the behaviour read from the disassembly,
// not device behaviour.
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "game/Task/TaskComplexSunbathe.h"

#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            std::exit(1);                                               \
        }                                                               \
    } while (0)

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

Raw g_ped, g_playerPed, g_vehicle, g_towel, g_beach, g_sun;
Raw g_sub, g_event;
char g_players[0x1D8 * 2];
void* g_subVtable[16];
void* g_eventVtable[8];
int g_subType = 418, g_eventType = 0;
std::vector<int> g_subTypeSeq;
int g_subAbortCalls = 0, g_subAbortPriority = -1;
bool g_subAbort = true;
const void* g_subAbortEvent = nullptr;
int32 FakeSubType(const void*) {
    if (!g_subTypeSeq.empty()) {
        int t = g_subTypeSeq.front();
        g_subTypeSeq.erase(g_subTypeSeq.begin());
        return t;
    }
    return g_subType;
}
bool FakeSubAbort(const void*, void*, int32 priority,
                  const void* event) {
    ++g_subAbortCalls;
    g_subAbortPriority = priority;
    g_subAbortEvent = event;
    return g_subAbort;
}
int32 FakeEventType(const void*) { return g_eventType; }

std::vector<std::size_t> g_allocSizes;
std::vector<std::string> g_log;
int g_baseCtor = 0, g_baseDtor = 0, g_taskSimpleCtor = 0;
int g_deleteCalls = 0;
struct AnimCall {
    int group, anim, taskType;
    float blend, blendOut;
    int duration;
    std::string name;
    bool flag, timed;
};
std::vector<AnimCall> g_animCalls;
std::vector<int> g_addRef, g_removeRef, g_requestModel,
    g_requestFlags;
int g_isSunbatherModel = -1;
bool g_isSunbather = false;
int g_interestingType = -1;
void* g_interestingEntity = nullptr;

void ResetFakes() {
    g_allocSizes.clear();
    g_log.clear();
    g_animCalls.clear();
    g_addRef.clear();
    g_removeRef.clear();
    g_requestModel.clear();
    g_requestFlags.clear();
    g_baseCtor = g_baseDtor = g_taskSimpleCtor = 0;
    g_deleteCalls = 0;
    g_subType = 418;
    g_subTypeSeq.clear();
    g_eventType = 0;
    g_subAbort = true;
    g_subAbortCalls = 0;
    g_subAbortPriority = -1;
    g_subAbortEvent = nullptr;
    g_isSunbather = false;
    g_isSunbatherModel = -1;
    g_interestingType = -1;
    g_interestingEntity = nullptr;
    for (Raw* r : {&g_ped, &g_playerPed, &g_vehicle, &g_towel,
                   &g_beach, &g_sun, &g_sub, &g_event})
        std::memset(r->b, 0, sizeof(r->b));
    std::memset(g_players, 0, sizeof(g_players));
    Put<void*>(g_players, 0, g_playerPed.b);
    for (void*& s : g_subVtable)
        s = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    g_subVtable[7] = reinterpret_cast<void*>(&FakeSubAbort);
    Put<void*>(g_sub.b, 0, g_subVtable);
    for (void*& s : g_eventVtable)
        s = nullptr;
    g_eventVtable[2] = reinterpret_cast<void*>(&FakeEventType);
    Put<void*>(g_event.b, 0, g_eventVtable);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
using Task = CTaskComplexSunbathe;
void SetSub(Task* t) {
    t->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
}
void SetLoaded(Raw& block, bool loaded) {
    Put<uint8>(block.b, 0x10, loaded ? 1 : 0);
}
// Mirror of the .cpp random fraction for expected values.
float NextFraction() {
    return static_cast<float>(std::rand() & 0xFFFF) *
           1.52587890625e-05f;
}
} // namespace

// --- data globals (strong, test-only) ---------------------------
uint8 g_clockHours asm("_ZN6CClock18ms_nGameClockHoursE") = 12;
uint16 g_weather asm("_ZN8CWeather14NewWeatherTypeE") = 0;
int32 g_timeMs asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 0;
char g_playersSym[0x1D8 * 2] asm("_ZN6CWorld7PlayersE");
uint8 g_playerInFocus asm("_ZN6CWorld13PlayerInFocusE") = 0;
char g_interestingEvents[64] asm("g_InterestingEvents");
char g_taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");

// --- weak stubs (already reversed) ------------------------------
__attribute__((weak)) void StubRegister(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void* entity, void** ref) {
    g_log.push_back("register");
    CHECK(entity == g_towel.b);
    CHECK(*ref == g_towel.b);
}
__attribute__((weak)) void StubCleanUp(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanUp(void* entity, void** ref) {
    g_log.push_back("cleanup");
    CHECK(entity == g_towel.b);
    CHECK(*ref == g_towel.b);
}
__attribute__((weak)) void* StubGetBlock(const char* name)
    asm("_ZN12CAnimManager17GetAnimationBlockEPKc");
__attribute__((weak)) void* StubGetBlock(const char* name) {
    g_log.push_back(std::string("block:") + name);
    return std::strcmp(name, "beach") == 0
               ? static_cast<void*>(g_beach.b)
               : static_cast<void*>(g_sun.b);
}
__attribute__((weak)) int32 StubGetBlockIndex(const char* name)
    asm("_ZN12CAnimManager22GetAnimationBlockIndexEPKc");
__attribute__((weak)) int32 StubGetBlockIndex(const char* name) {
    g_log.push_back(std::string("index:") + name);
    return std::strcmp(name, "beach") == 0 ? 11 : 22;
}
__attribute__((weak)) void StubAddRef(int32 index)
    asm("_ZN12CAnimManager15AddAnimBlockRefEi");
__attribute__((weak)) void StubAddRef(int32 index) {
    g_addRef.push_back(index);
}
__attribute__((weak)) void StubRemoveRef(int32 index)
    asm("_ZN12CAnimManager18RemoveAnimBlockRefEi");
__attribute__((weak)) void StubRemoveRef(int32 index) {
    g_removeRef.push_back(index);
}
__attribute__((weak)) void StubRequestModel(int32 model,
                                            int32 flags)
    asm("_ZN10CStreaming12RequestModelEii");
__attribute__((weak)) void StubRequestModel(int32 model,
                                            int32 flags) {
    g_requestModel.push_back(model);
    g_requestFlags.push_back(flags);
}
__attribute__((weak)) bool StubIsSunbather(int32 model)
    asm("_ZN11CPopulation11IsSunbatherEi");
__attribute__((weak)) bool StubIsSunbather(int32 model) {
    g_isSunbatherModel = model;
    return g_isSunbather;
}

// --- strong stubs (base / not yet reversed) ---------------------
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAA, size);
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) {
    ++g_deleteCalls;
    std::free(p);
}
void StubTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubTaskComplexCtor(void* self) {
    ++g_baseCtor;
    Put<void*>(self, 0x08, nullptr);
    Put<void*>(self, 0x10, nullptr);
}
void StubTaskComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubTaskComplexDtor(void*) { ++g_baseDtor; }
const void* StubGetSubTask(const void*)
    asm("_ZNK12CTaskComplex10GetSubTaskEv");
const void* StubGetSubTask(const void*) { return nullptr; }
bool StubIsSimple(const void*)
    asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return false; }
void StubSetSubTask(void*, void*)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
void StubSetSubTask(void*, void*) {}
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubSerialize(void*) asm("_ZN5CTask9SerializeEv");
void StubSerialize(void*) {}
void StubTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void* self) {
    ++g_taskSimpleCtor;
    Put<void*>(self, 0x08, nullptr);
}
void StubRunAnim(void* self, int32 group, int32 anim, float blend,
                 int32 taskType, const char* name, bool flag)
    asm("_ZN18CTaskSimpleRunAnimC1E12AssocGroupId11AnimationId"
        "fiPKcb");
void StubRunAnim(void* self, int32 group, int32 anim, float blend,
                 int32 taskType, const char* name, bool flag) {
    (void)self;
    g_animCalls.push_back({group, anim, taskType, blend, 0.0f, 0,
                           name, flag, false});
}
void StubRunTimedAnim(void* self, int32 group, int32 anim,
                      float blend, float blendOut, int32 duration,
                      int32 taskType, const char* name, bool flag)
    asm("_ZN23CTaskSimpleRunTimedAnimC1E12AssocGroupId"
        "11AnimationIdffiiPKcb");
void StubRunTimedAnim(void* self, int32 group, int32 anim,
                      float blend, float blendOut, int32 duration,
                      int32 taskType, const char* name, bool flag) {
    (void)self;
    g_animCalls.push_back({group, anim, taskType, blend, blendOut,
                           duration, name, flag, true});
}
void StubInterestingAdd(void* self, int32 type, void* entity)
    asm("_ZN18CInterestingEvents3AddENS_5ETypeEP7CEntity");
void StubInterestingAdd(void* self, int32 type, void* entity) {
    CHECK(self == g_interestingEvents);
    g_interestingType = type;
    g_interestingEntity = entity;
}

namespace {
void SyncPlayers() {
    std::memcpy(g_playersSym, g_players, sizeof(g_players));
}
Task* MakeTask(bool startStanding = false, bool towel = true) {
    return new Task(
        towel ? reinterpret_cast<CObject*>(g_towel.b) : nullptr,
        startStanding);
}
void FreeSub(CTask* t) { std::free(t); }
} // namespace

int main() {
    // ctor / dtor / clone / type
    ResetFakes();
    SyncPlayers();
    {
        Task* t = MakeTask(true);
        CHECK(g_baseCtor == 1);
        CHECK(t->GetTaskType() == 417);
        CHECK(t->m_bStartStanding && !t->m_bBathing &&
              !t->m_bBeachAnimsReferenced &&
              !t->m_bSunbatheAnimsReferenced && !t->m_bAborted);
        CHECK(t->m_BathingTimer.m_iStartTime == 0 &&
              t->m_BathingTimer.m_iDuration == 0 &&
              t->m_BathingTimer.m_bIsActive == 0 &&
              t->m_BathingTimer.m_bIsStopped == 0);
        CHECK(Get<uint8>(g_towel.b, 0x1A0) == 5);
        CHECK(t->m_BeachAnimBlockIndex == 11 &&
              t->m_SunbatheAnimBlockIndex == 22);
        CHECK(g_log.size() == 5 && g_log[0] == "register" &&
              g_log[1] == "block:beach" &&
              g_log[2] == "index:beach" &&
              g_log[3] == "block:sunbathe" &&
              g_log[4] == "index:sunbathe");
        t->m_bBeachAnimsReferenced = true;
        t->m_bSunbatheAnimsReferenced = true;
        CTask* clone = t->Clone();
        CHECK(clone != t);
        CHECK(static_cast<Task*>(clone)->m_pTowel == t->m_pTowel);
        CHECK(static_cast<Task*>(clone)->m_bStartStanding);
        delete clone;
        CHECK(g_deleteCalls == 1);
        delete t;
        CHECK(g_baseDtor == 2);
        CHECK(Get<uint8>(g_towel.b, 0x1A0) == 3);
        CHECK(g_removeRef.size() == 2 && g_removeRef[0] == 11 &&
              g_removeRef[1] == 22);
    }
    // ctor without towel: no register, dtor no cleanup
    ResetFakes();
    SyncPlayers();
    {
        Task* t = MakeTask(false, false);
        CHECK(g_log.size() == 4);
        delete t;
        CHECK(g_removeRef.empty());
    }

    // CanSunbathe matrix
    for (int hour = 0; hour < 24; ++hour) {
        g_clockHours = static_cast<uint8>(hour);
        g_weather = 0;
        CHECK(Task::CanSunbathe() == (hour >= 10 && hour <= 17));
    }
    g_clockHours = 12;
    for (int w = 0; w < 25; ++w) {
        g_weather = static_cast<uint16>(w);
        bool expect = w == 0 || w == 1 || w == 2 || w == 3 ||
                      w == 5 || w == 6 || w == 10 || w == 11 ||
                      w == 13 || w == 14 || w == 17 || w == 18;
        CHECK(Task::CanSunbathe() == expect);
    }
    g_weather = 0;

    // ShouldLoadSunbatheAnims
    ResetFakes();
    SyncPlayers();
    {
        Task* t = MakeTask();
        CHECK(t->ShouldLoadSunbatheAnims());
        Put<void*>(g_playerPed.b, 0x708, g_vehicle.b);
        CHECK(t->ShouldLoadSunbatheAnims()); // flag clear
        Put<uint64>(g_playerPed.b, 0x584, 0x100);
        Put<float>(g_vehicle.b, 0x68, 0.19f); // speed^2 < 0.04
        CHECK(t->ShouldLoadSunbatheAnims());
        Put<float>(g_vehicle.b, 0x68, 0.21f);
        CHECK(!t->ShouldLoadSunbatheAnims());
        Put<void*>(g_playerPed.b, 0x708, nullptr);
        CHECK(t->ShouldLoadSunbatheAnims());
        delete t;
    }

    // MakeAbortable
    ResetFakes();
    SyncPlayers();
    {
        Task* t = MakeTask();
        SetSub(t);
        g_eventType = 2;
        CHECK(!t->MakeAbortable(
            Ped(), 1, reinterpret_cast<CEvent*>(g_event.b)));
        g_eventType = 3;
        CHECK(!t->MakeAbortable(
            Ped(), 1, reinterpret_cast<CEvent*>(g_event.b)));
        CHECK(g_subAbortCalls == 0 && !t->m_bAborted);
        g_eventType = 4;
        g_subAbort = false;
        CHECK(!t->MakeAbortable(
            Ped(), 7, reinterpret_cast<CEvent*>(g_event.b)));
        CHECK(g_subAbortCalls == 1 && g_subAbortPriority == 7 &&
              !t->m_bAborted);
        g_subAbort = true;
        CHECK(t->MakeAbortable(Ped(), 7, nullptr));
        CHECK(t->m_bAborted);
        delete t;
    }

    // CreateFirstSubTask: ped type 5 -> female type 2..4,
    // beach loaded -> timed subtask, timer started
    ResetFakes();
    SyncPlayers();
    SetLoaded(g_beach, true);
    SetLoaded(g_sun, true);
    g_timeMs = 5000;
    {
        Task* t = MakeTask();
        Put<int32>(g_ped.b, 0x720, 5);
        std::srand(42);
        (void)std::rand(); // discarded roll
        int expectType =
            2 + static_cast<int32>(NextFraction() * 3.0f);
        std::srand(42);
        CTask* sub = t->CreateFirstSubTask(Ped());
        CHECK(t->m_SunbatherType == expectType);
        CHECK(g_requestModel.empty());
        CHECK(t->m_bBathing && t->m_BathingTimer.m_bIsActive);
        CHECK(t->m_BathingTimer.m_iStartTime == 5000);
        CHECK(t->m_BathingTimer.m_iDuration >= 20000 &&
              t->m_BathingTimer.m_iDuration < 100000);
        CHECK(g_animCalls.size() == 1 && g_animCalls[0].timed &&
              g_animCalls[0].group == 47 &&
              g_animCalls[0].anim == expectType + 239 &&
              g_animCalls[0].taskType == 418 &&
              g_animCalls[0].name == "sunbathe" &&
              g_animCalls[0].blend == 4.0f &&
              g_animCalls[0].blendOut == -4.0f &&
              g_animCalls[0].flag);
        CHECK(g_allocSizes.back() == 0x40);
        FreeSub(sub);
        delete t;
    }
    // CreateFirst: sunbather model -> type 0/1; blocks not
    // loaded -> both requested; not standing -> pause 10000
    ResetFakes();
    SyncPlayers();
    {
        Task* t = MakeTask();
        Put<int16>(g_ped.b, 0x32, 123);
        g_isSunbather = true;
        std::srand(7);
        (void)std::rand();
        int expectType = std::rand() & 1;
        std::srand(7);
        CTask* sub = t->CreateFirstSubTask(Ped());
        CHECK(g_isSunbatherModel == 123);
        CHECK(t->m_SunbatherType == expectType);
        CHECK(g_requestModel.size() == 2 &&
              g_requestModel[0] == 11 + 25575 &&
              g_requestModel[1] == 22 + 25575 &&
              g_requestFlags[0] == 8 && g_requestFlags[1] == 8);
        CHECK(!t->m_bBathing);
        CHECK(Get<int32>(sub, 0x1C) == 10000);
        CHECK(Get<void*>(sub, 0) ==
              reinterpret_cast<void*>(std::size_t(0x10)));
        CHECK(Get<uint8>(sub, 0x1A) == 0xAA); // untouched
        FreeSub(sub);
        delete t;
    }
    // CreateFirst: non-sunbather -> type 1; standing + towel
    // -> pause; standing no towel + sun loaded -> start anim
    ResetFakes();
    SyncPlayers();
    SetLoaded(g_sun, true);
    SetLoaded(g_beach, true);
    {
        Task* t = MakeTask(true);
        CTask* sub = t->CreateFirstSubTask(Ped());
        CHECK(t->m_SunbatherType == 1);
        CHECK(Get<int32>(sub, 0x1C) >= 1000 &&
              Get<int32>(sub, 0x1C) < 5000); // random pause
        FreeSub(sub);
        delete t;
        t = MakeTask(true, false);
        sub = t->CreateFirstSubTask(Ped());
        CHECK(g_animCalls.size() == 1 &&
              g_animCalls[0].group == 48 &&
              g_animCalls[0].anim == 1 + 244 &&
              g_animCalls[0].taskType == 428 &&
              g_animCalls[0].name == "start sunbathing" &&
              g_animCalls[0].flag);
        FreeSub(sub);
        delete t;
    }
    // CreateFirst: player vehicle fast + beach not loaded
    // -> nullptr; beach loaded -> timed anyway
    ResetFakes();
    SyncPlayers();
    Put<void*>(g_playerPed.b, 0x708, g_vehicle.b);
    Put<uint64>(g_playerPed.b, 0x584, 0x100);
    Put<float>(g_vehicle.b, 0x68, 1.0f);
    {
        Task* t = MakeTask();
        CHECK(t->CreateFirstSubTask(Ped()) == nullptr);
        SetLoaded(g_beach, true);
        SetLoaded(g_sun, true);
        CTask* sub = t->CreateFirstSubTask(Ped());
        CHECK(sub != nullptr && t->m_bBathing);
        FreeSub(sub);
        delete t;
    }

    // CreateNext: interesting event for ped types 5/22 only
    ResetFakes();
    SyncPlayers();
    SetLoaded(g_beach, true);
    SetLoaded(g_sun, true);
    g_clockHours = 12;
    g_weather = 0;
    {
        Task* t = MakeTask();
        SetSub(t);
        t->m_SunbatherType = Task::SUNBATHER_MALE_1;
        g_subType = 999;
        Put<int32>(g_ped.b, 0x720, 22);
        CHECK(t->CreateNextSubTask(Ped()) == nullptr);
        CHECK(g_interestingType == 2 &&
              g_interestingEntity == g_ped.b);
        g_interestingType = -1;
        Put<int32>(g_ped.b, 0x720, 4);
        CHECK(t->CreateNextSubTask(Ped()) == nullptr);
        CHECK(g_interestingType == -1);
        delete t;
    }
    // CreateNext 418: timer running, type 0 -> idle anim;
    // expired -> stop anim; night -> stop; type 1 -> stop
    {
        Task* t = MakeTask();
        SetSub(t);
        g_subType = 418;
        t->m_SunbatherType = Task::SUNBATHER_MALE_1;
        t->m_BathingTimer.m_bIsActive = 1;
        t->m_BathingTimer.m_iStartTime = 1000;
        t->m_BathingTimer.m_iDuration = 50000;
        g_timeMs = 2000;
        std::srand(3);
        int expectAnim =
            254 + static_cast<int32>(NextFraction() * 3.0f);
        std::srand(3);
        CTask* sub = t->CreateNextSubTask(Ped());
        CHECK(g_animCalls.back().anim == expectAnim &&
              g_animCalls.back().taskType == 429 &&
              g_animCalls.back().name == "idle sunbathing");
        FreeSub(sub);
        g_timeMs = 100000; // expired
        sub = t->CreateNextSubTask(Ped());
        CHECK(g_animCalls.back().anim == 249 &&
              g_animCalls.back().taskType == 430 &&
              !g_animCalls.back().flag);
        FreeSub(sub);
        g_timeMs = 2000;
        g_clockHours = 20; // night
        sub = t->CreateNextSubTask(Ped());
        CHECK(g_animCalls.back().taskType == 430);
        FreeSub(sub);
        g_clockHours = 12;
        t->m_SunbatherType = Task::SUNBATHER_MALE_2;
        sub = t->CreateNextSubTask(Ped());
        CHECK(g_animCalls.back().anim == 1 + 249 &&
              g_animCalls.back().taskType == 430);
        FreeSub(sub);
        // stopped timer restarts from now, then idle
        t->m_SunbatherType = Task::SUNBATHER_FEMALE_1;
        t->m_BathingTimer.m_bIsStopped = 1;
        sub = t->CreateNextSubTask(Ped());
        CHECK(t->m_BathingTimer.m_bIsStopped == 0 &&
              t->m_BathingTimer.m_iStartTime == 2000);
        CHECK(g_animCalls.back().anim >= 257 &&
              g_animCalls.back().anim <= 259 &&
              g_animCalls.back().taskType == 429);
        FreeSub(sub);
        // sun block unloaded -> pause subtask (10000: sun
        // unloaded and player not moving fast)
        SetLoaded(g_sun, false);
        sub = t->CreateNextSubTask(Ped());
        CHECK(Get<int32>(sub, 0x1C) == 10000);
        FreeSub(sub);
        SetLoaded(g_sun, true);
        delete t;
    }
    // CreateNext 428/429/430/202 transitions
    {
        Task* t = MakeTask();
        SetSub(t);
        t->m_SunbatherType = Task::SUNBATHER_FEMALE_2;
        g_subType = 428;
        g_timeMs = 7000;
        CTask* sub = t->CreateNextSubTask(Ped());
        CHECK(t->m_bBathing && t->m_BathingTimer.m_bIsActive &&
              t->m_BathingTimer.m_iStartTime == 7000);
        CHECK(g_animCalls.back().taskType == 418);
        FreeSub(sub);
        g_subType = 429;
        sub = t->CreateNextSubTask(Ped());
        CHECK(g_animCalls.back().taskType == 418);
        FreeSub(sub);
        SetLoaded(g_beach, false);
        CHECK(t->CreateNextSubTask(Ped()) == nullptr);
        // keep-if-1302: type re-read after the switch
        g_subTypeSeq = {429, 1302};
        CHECK(t->CreateNextSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        SetLoaded(g_beach, true);
        g_subType = 430;
        t->m_bBathing = true;
        CHECK(t->CreateNextSubTask(Ped()) == nullptr);
        CHECK(!t->m_bBathing);
        // 202 not bathing -> start anim; bathing -> stop anim
        g_subType = 202;
        sub = t->CreateNextSubTask(Ped());
        CHECK(g_animCalls.back().anim == 3 + 244 &&
              g_animCalls.back().taskType == 428);
        FreeSub(sub);
        t->m_bBathing = true;
        sub = t->CreateNextSubTask(Ped());
        CHECK(g_animCalls.back().anim == 3 + 249 &&
              g_animCalls.back().taskType == 430);
        FreeSub(sub);
        delete t;
    }

    // CreateSubTask: existing type kept; unknown -> nullptr;
    // 418 duration variants
    ResetFakes();
    SyncPlayers();
    SetLoaded(g_beach, true);
    SetLoaded(g_sun, true);
    g_clockHours = 12;
    g_weather = 0;
    {
        Task* t = MakeTask();
        SetSub(t);
        g_subType = 418;
        CHECK(t->CreateSubTask(418, Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        CHECK(t->CreateSubTask(999, Ped()) == nullptr);
        t->m_pSubTask = nullptr;
        t->m_SunbatherType = Task::SUNBATHER_MALE_2;
        // sun loaded but type 1: timer inactive -> 1000
        CTask* sub = t->CreateSubTask(418, Ped());
        CHECK(g_animCalls.back().duration == 1000);
        FreeSub(sub);
        // type 1, timer active: remaining + 1000
        t->m_BathingTimer.m_bIsActive = 1;
        t->m_BathingTimer.m_iStartTime = 1000;
        t->m_BathingTimer.m_iDuration = 10000;
        g_timeMs = 3000;
        sub = t->CreateSubTask(418, Ped());
        CHECK(g_animCalls.back().duration == 9000);
        FreeSub(sub);
        // type 0, sun loaded, timer inactive: 3000 + rand*-2000
        t->m_SunbatherType = Task::SUNBATHER_MALE_1;
        t->m_BathingTimer.m_bIsActive = 0;
        std::srand(11);
        int expectDur = 3000 + static_cast<int32>(
                                   NextFraction() * -2000.0f);
        std::srand(11);
        sub = t->CreateSubTask(418, Ped());
        CHECK(g_animCalls.back().duration == expectDur);
        FreeSub(sub);
        // type 0, remaining > 11000: range 9000
        t->m_BathingTimer.m_bIsActive = 1;
        t->m_BathingTimer.m_iDuration = 50000;
        std::srand(11);
        expectDur = 3000 +
                    static_cast<int32>(NextFraction() * 9000.0f);
        std::srand(11);
        sub = t->CreateSubTask(418, Ped());
        CHECK(g_animCalls.back().duration == expectDur);
        FreeSub(sub);
        // type 0, remaining 8000: range 6000
        t->m_BathingTimer.m_iDuration = 10000;
        std::srand(11);
        expectDur = 3000 +
                    static_cast<int32>(NextFraction() * 6000.0f);
        std::srand(11);
        sub = t->CreateSubTask(418, Ped());
        CHECK(g_animCalls.back().duration == expectDur);
        FreeSub(sub);
        delete t;
    }

    // ControlSubTask: refs, bathing flags, night abort
    ResetFakes();
    SyncPlayers();
    SetLoaded(g_beach, true);
    SetLoaded(g_sun, true);
    g_clockHours = 12;
    g_weather = 0;
    {
        Task* t = MakeTask();
        SetSub(t);
        g_subType = 418;
        t->m_bBathing = true;
        CHECK(t->ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        CHECK(g_addRef.size() == 2 && g_addRef[0] == 11 &&
              g_addRef[1] == 22);
        CHECK(t->m_bBeachAnimsReferenced &&
              t->m_bSunbatheAnimsReferenced);
        CHECK((Get<int32>(g_ped.b, 0x698) & 8) != 0);
        CHECK((Get<uint64>(g_ped.b, 0x58C) & 0x100000) != 0);
        CHECK(g_subAbortCalls == 0);
        // night: timer stopped with remaining duration, 418
        // subtask aborted with priority 0 / no event
        t->m_BathingTimer.m_bIsActive = 1;
        t->m_BathingTimer.m_iStartTime = 1000;
        t->m_BathingTimer.m_iDuration = 10000;
        g_timeMs = 4000;
        g_clockHours = 23;
        CHECK(t->ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        CHECK(t->m_BathingTimer.m_bIsStopped == 1 &&
              t->m_BathingTimer.m_iDuration == 7000);
        CHECK(g_subAbortCalls == 1 && g_subAbortPriority == 0 &&
              g_subAbortEvent == nullptr);
        // aborted task: nullptr, nothing else
        t->m_bAborted = true;
        CHECK(t->ControlSubTask(Ped()) == nullptr);
        delete t;
    }
    // ControlSubTask: blocks unloaded -> requested, no refs;
    // player vehicle fast -> sun block not even requested
    ResetFakes();
    SyncPlayers();
    g_clockHours = 12;
    g_weather = 0;
    {
        Task* t = MakeTask();
        SetSub(t);
        g_subType = 202;
        t->ControlSubTask(Ped());
        CHECK(g_addRef.empty());
        CHECK(g_requestModel.size() == 2 &&
              g_requestModel[0] == 11 + 25575 &&
              g_requestModel[1] == 22 + 25575);
        g_requestModel.clear();
        Put<void*>(g_playerPed.b, 0x708, g_vehicle.b);
        Put<uint64>(g_playerPed.b, 0x584, 0x100);
        Put<float>(g_vehicle.b, 0x68, 1.0f);
        t->ControlSubTask(Ped());
        CHECK(g_requestModel.size() == 1 &&
              g_requestModel[0] == 11 + 25575);
        delete t;
    }

    std::printf("all sunbathe tests passed\n");
    return 0;
}
