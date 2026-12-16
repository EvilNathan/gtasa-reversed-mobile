// Host tests for CTaskComplexKillPedFromBoat
// (source/game/Task/TaskComplexKillPedFromBoat.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front of
// the definition), the rest are strong and live only here.
// No libc/libm/std::/global new/delete or vtable stubs (the
// inline-built kill-on-foot vtable is a weak extern in the
// .cpp and stays null here); the base class typeinfo is
// provided like the other task tests. Reversed != verified:
// these tests pin the behaviour read from the disassembly,
// not device behaviour.
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskComplexKillPedFromBoat.h"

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

Raw g_ped, g_target, g_vehicle, g_wanted, g_sub;
void* g_subVtable[16];
int32 g_subType = 999;
bool g_subAbortable = true;
int g_subAbortCalls = 0;
void* g_subAbortPed = nullptr;
int32 g_subAbortPriority = -1;
const void* g_subAbortEvent = nullptr;
int32 FakeSubType(const void*) { return g_subType; }
bool FakeSubAbortable(void*, void* ped, int32 priority,
                      const void* event) {
    ++g_subAbortCalls;
    g_subAbortPed = ped;
    g_subAbortPriority = priority;
    g_subAbortEvent = event;
    return g_subAbortable;
}

std::vector<std::size_t> g_allocSizes;
std::vector<void*> g_allocs;
std::vector<void*> g_registered, g_cleaned, g_isPlayerPeds;
int g_isPlayerCalls = 0;
int g_standStillCalls = 0;
int32 g_standDuration = -1;
bool g_standForever = false, g_standTillStopped = true;
float g_standBlend = 0;
int g_wantedCalls = 0;
int32 g_wantedIndex = 0;
struct SayCall {
    void* engine;
    int32 event;
    int16 line;
    void* entity;
    uint32 a;
    float volume;
    uint8 b, c, d;
};
std::vector<SayCall> g_sayCalls;

void Reset() {
    g_ped = Raw(); g_target = Raw(); g_vehicle = Raw();
    g_wanted = Raw(); g_sub = Raw();
    g_allocSizes.clear(); g_registered.clear();
    g_cleaned.clear(); g_isPlayerPeds.clear();
    g_sayCalls.clear();
    g_subType = 999; g_subAbortable = true;
    g_subAbortCalls = 0; g_subAbortPed = nullptr;
    g_subAbortPriority = -1; g_subAbortEvent = nullptr;
    g_isPlayerCalls = 0; g_standStillCalls = 0;
    g_wantedCalls = 0;
    std::memset(g_subVtable, 0, sizeof(g_subVtable));
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    g_subVtable[7] =
        reinterpret_cast<void*>(&FakeSubAbortable);
    Put<void*>(g_sub.b, 0, g_subVtable);
    Put<int32>(g_ped.b, 0x720, 6); // cop
}
void FreeAllocs() {
    for (void* p : g_allocs)
        std::free(p);
    g_allocs.clear();
}
CTaskComplexKillPedFromBoat* MakeTask(void* target) {
    return new CTaskComplexKillPedFromBoat(
        reinterpret_cast<CPed*>(target));
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
__attribute__((weak)) char audioEngineData[64]
    asm("AudioEngine");
__attribute__((weak)) uint32 timerMsData
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) bool StubIsPlayer(const void* ped)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) bool StubIsPlayer(const void* ped) {
    ++g_isPlayerCalls;
    for (void* p : g_isPlayerPeds)
        if (p == ped)
            return true;
    return false;
}
__attribute__((weak)) void StubRegister(void* entity, void**)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void* entity, void**) {
    g_registered.push_back(entity);
}
__attribute__((weak)) void StubCleanUp(void* entity, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanUp(void* entity, void**) {
    g_cleaned.push_back(entity);
}
__attribute__((weak)) void StubStandStill(void*, int32 duration,
                                          bool forever,
                                          bool tillStopped,
                                          float blend)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
__attribute__((weak)) void StubStandStill(void*, int32 duration,
                                          bool forever,
                                          bool tillStopped,
                                          float blend) {
    ++g_standStillCalls;
    g_standDuration = duration;
    g_standForever = forever;
    g_standTillStopped = tillStopped;
    g_standBlend = blend;
}
__attribute__((weak)) void StubSayPedless(void* engine,
                                          int32 event,
                                          int16 line,
                                          void* entity,
                                          uint32 a, float volume,
                                          uint8 b, uint8 c,
                                          uint8 d)
    asm("_ZN12CAudioEngine10SayPedlessEisP7CEntityjfhhh");
__attribute__((weak)) void StubSayPedless(void* engine,
                                          int32 event,
                                          int16 line,
                                          void* entity,
                                          uint32 a, float volume,
                                          uint8 b, uint8 c,
                                          uint8 d) {
    g_sayCalls.push_back(
        {engine, event, line, entity, a, volume, b, c, d});
}
} // extern "C"

// --- strong stubs (not reversed yet) ----------------------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size);
    g_allocs.push_back(p);
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) {
    for (auto it = g_allocs.begin(); it != g_allocs.end();
         ++it) {
        if (*it == p) {
            g_allocs.erase(it);
            break;
        }
    }
    std::free(p);
}
void StubTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubTaskComplexCtor(void* self) {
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
bool StubIsSimple(const void*)
    asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return false; }
void StubSetSubTask(void* self, void* sub)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
void StubSetSubTask(void* self, void* sub) {
    Put<void*>(self, 0x10, sub);
}
bool StubComplexAbortable(void*, void*, int32, const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
bool StubComplexAbortable(void*, void*, int32, const void*) {
    return true;
}
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubSerialize(void*) asm("_ZN5CTask9SerializeEv");
void StubSerialize(void*) {}
void* StubFindPlayerWanted(int32 index)
    asm("_Z16FindPlayerWantedi");
void* StubFindPlayerWanted(int32 index) {
    ++g_wantedCalls;
    g_wantedIndex = index;
    return g_wanted.b;
}
} // extern "C"

int main() {
    // Ctor/dtor/Clone/GetTaskType.
    Reset();
    {
        auto* task = MakeTask(g_target.b);
        CHECK(task->m_pTargetPed ==
              reinterpret_cast<CPed*>(g_target.b));
        CHECK(g_registered.size() == 1 &&
              g_registered[0] == g_target.b);
        CHECK(task->GetTaskType() == 1032);
        CTask* clone = task->Clone();
        CHECK(g_allocSizes.size() == 2 &&
              g_allocSizes[1] == 0x20);
        CHECK(Get<void*>(clone, 0x18) == g_target.b);
        CHECK(g_registered.size() == 2);
        delete clone;
        CHECK(g_cleaned.size() == 1);
        delete task;
        CHECK(g_cleaned.size() == 2);
    }
    Reset();
    {
        auto* task = MakeTask(nullptr);
        CHECK(task->m_pTargetPed == nullptr);
        CHECK(g_registered.empty());
        delete task;
        CHECK(g_cleaned.empty());
    }
    FreeAllocs();

    // CreateNextSubTask: stand still, ped untouched.
    Reset();
    {
        auto* task = MakeTask(g_target.b);
        Put<uint64>(g_ped.b, 0x584, 0x5);
        CTask* sub = task->CreateNextSubTask(
            reinterpret_cast<CPed*>(g_ped.b));
        CHECK(sub != nullptr);
        CHECK(g_allocSizes.back() == 0x28);
        CHECK(g_standStillCalls == 1 && g_standDuration == 0 &&
              g_standForever && !g_standTillStopped &&
              g_standBlend == 8.0f);
        CHECK(Get<uint64>(g_ped.b, 0x584) == 0x5);
        delete task;
    }
    FreeAllocs();

    // CreateFirstSubTask: sets bit21, keeps other flag bits.
    Reset();
    {
        auto* task = MakeTask(g_target.b);
        Put<uint64>(g_ped.b, 0x584, 0x5);
        CTask* sub = task->CreateFirstSubTask(
            reinterpret_cast<CPed*>(g_ped.b));
        CHECK(sub != nullptr);
        CHECK(Get<uint64>(g_ped.b, 0x584) == (0x5 | 0x200000));
        CHECK(g_standStillCalls == 1);
        delete task;
    }
    FreeAllocs();

    // ControlSubTask, unrelated subtask type: kept as-is.
    Reset();
    {
        auto* task = MakeTask(g_target.b);
        task->m_pSubTask =
            reinterpret_cast<CTask*>(g_sub.b);
        g_subType = 704;
        CHECK(task->ControlSubTask(
                  reinterpret_cast<CPed*>(g_ped.b)) ==
              reinterpret_cast<CTask*>(g_sub.b));
        CHECK(g_isPlayerCalls == 0 && g_wantedCalls == 0 &&
              g_sayCalls.empty());
        delete task;
    }
    FreeAllocs();

    // Subtask 203: every gate must pass to switch to kill.
    for (int gate = 0; gate < 5; ++gate) {
        Reset();
        g_subType = 203;
        g_isPlayerPeds.push_back(g_target.b);
        Put<int32>(g_wanted.b, 0x2C, 3);
        void* target = g_target.b;
        if (gate == 0)
            Put<int32>(g_ped.b, 0x720, 4); // not a cop
        if (gate == 1)
            target = nullptr;
        if (gate == 2)
            g_isPlayerPeds.clear(); // not the player
        if (gate == 3)
            Put<int32>(g_wanted.b, 0x2C, 0); // no wanted level
        if (gate == 4)
            g_subAbortable = false;
        auto* task = MakeTask(target);
        task->m_pSubTask =
            reinterpret_cast<CTask*>(g_sub.b);
        CHECK(task->ControlSubTask(
                  reinterpret_cast<CPed*>(g_ped.b)) ==
              reinterpret_cast<CTask*>(g_sub.b));
        CHECK(g_allocSizes.size() == 1); // only the task itself
        delete task;
        FreeAllocs();
    }
    // Subtask 203 success: inline-built kill-on-foot.
    Reset();
    {
        g_subType = 203;
        g_isPlayerPeds.push_back(g_target.b);
        Put<int32>(g_wanted.b, 0x2C, 3);
        timerMsData = 424242;
        auto* task = MakeTask(g_target.b);
        task->m_pSubTask =
            reinterpret_cast<CTask*>(g_sub.b);
        CTask* sub = task->ControlSubTask(
            reinterpret_cast<CPed*>(g_ped.b));
        CHECK(sub != reinterpret_cast<CTask*>(g_sub.b));
        CHECK(g_allocSizes.back() == 0x50);
        CHECK(g_wantedIndex == -1);
        CHECK(g_subAbortCalls == 1 &&
              g_subAbortPed == g_ped.b &&
              g_subAbortPriority == 1 &&
              g_subAbortEvent == nullptr);
        CHECK(Get<void*>(sub, 0x20) == g_target.b);
        // 0xAB alloc fill: (0xAB & 0x8B) | 4, then & ~8.
        CHECK(Get<uint8>(sub, 0x18) == 0x87);
        CHECK(Get<uint32>(sub, 0x28) == 0 &&
              Get<uint32>(sub, 0x2C) == 0 &&
              Get<int32>(sub, 0x30) == 0);
        CHECK(Get<uint8>(sub, 0x34) == 1);
        CHECK(Get<uint8>(sub, 0x35) == 0xAB); // untouched
        CHECK(Get<uint32>(sub, 0x38) == 424242);
        CHECK(Get<int32>(sub, 0x3C) == -1);
        CHECK(Get<uint64>(sub, 0x40) == 0 &&
              Get<uint16>(sub, 0x48) == 0);
        CHECK(g_registered.size() == 2); // ctor + kill task
        delete task;
    }
    FreeAllocs();

    // Subtask 1000 speech lines.
    struct SpeechCase {
        bool inVehicle;
        bool hasVehicle;
        uint8 vehicleByte;
        bool inWater;
        int16 line; // 0 = silent
    };
    const SpeechCase cases[] = {
        {true, true, 3, false, 173},  // in a boat
        {true, true, 3, true, 173},   // boat wins over water
        {true, true, 1, true, 0},     // quirk: no water line
        {true, false, 0, true, 175},  // in-vehicle, no vehicle
        {true, false, 0, false, 0},
        {false, false, 0, true, 175}, // swimming
        {false, false, 0, false, 0},
    };
    for (const SpeechCase& c : cases) {
        Reset();
        g_subType = 1000;
        g_isPlayerPeds.push_back(g_target.b);
        Put<int32>(g_wanted.b, 0x2C, 3); // keep killing
        Put<uint8>(g_target.b, 0x585, c.inVehicle ? 1 : 0);
        Put<void*>(g_target.b, 0x708,
                   c.hasVehicle ? g_vehicle.b : nullptr);
        Put<uint8>(g_vehicle.b, 0x22C, c.vehicleByte);
        Put<uint8>(g_target.b, 0x65, c.inWater ? 1 : 0);
        auto* task = MakeTask(g_target.b);
        task->m_pSubTask =
            reinterpret_cast<CTask*>(g_sub.b);
        CHECK(task->ControlSubTask(
                  reinterpret_cast<CPed*>(g_ped.b)) ==
              reinterpret_cast<CTask*>(g_sub.b));
        if (c.line == 0) {
            CHECK(g_sayCalls.empty());
        } else {
            CHECK(g_sayCalls.size() == 1);
            if (g_sayCalls.size() == 1) {
                const SayCall& s = g_sayCalls[0];
                CHECK(s.engine == audioEngineData &&
                      s.event == 52 && s.line == c.line &&
                      s.entity == g_ped.b && s.a == 0 &&
                      s.volume == 1.0f && s.b == 0 &&
                      s.c == 0 && s.d == 0);
            }
        }
        // IsPlayer is re-called for the wanted check.
        CHECK(g_isPlayerCalls == 2);
        delete task;
        FreeAllocs();
    }

    // Subtask 1000, wanted level 0: back to stand still.
    Reset();
    {
        g_subType = 1000;
        g_isPlayerPeds.push_back(g_target.b);
        Put<int32>(g_wanted.b, 0x2C, 0);
        auto* task = MakeTask(g_target.b);
        task->m_pSubTask =
            reinterpret_cast<CTask*>(g_sub.b);
        CTask* sub = task->ControlSubTask(
            reinterpret_cast<CPed*>(g_ped.b));
        CHECK(sub != reinterpret_cast<CTask*>(g_sub.b));
        CHECK(g_allocSizes.back() == 0x28);
        CHECK(g_standStillCalls == 1);
        CHECK(g_subAbortCalls == 1);
        delete task;
    }
    FreeAllocs();
    // Wanted 0 but subtask refuses to abort: kept.
    Reset();
    {
        g_subType = 1000;
        g_isPlayerPeds.push_back(g_target.b);
        Put<int32>(g_wanted.b, 0x2C, 0);
        g_subAbortable = false;
        auto* task = MakeTask(g_target.b);
        task->m_pSubTask =
            reinterpret_cast<CTask*>(g_sub.b);
        CHECK(task->ControlSubTask(
                  reinterpret_cast<CPed*>(g_ped.b)) ==
              reinterpret_cast<CTask*>(g_sub.b));
        delete task;
    }
    FreeAllocs();
    // Not a cop / no target / not player: silent, kept, and
    // the wanted level is never read.
    for (int gate = 0; gate < 3; ++gate) {
        Reset();
        g_subType = 1000;
        g_isPlayerPeds.push_back(g_target.b);
        Put<uint8>(g_target.b, 0x65, 1);
        void* target = g_target.b;
        if (gate == 0)
            Put<int32>(g_ped.b, 0x720, 4);
        if (gate == 1)
            target = nullptr;
        if (gate == 2)
            g_isPlayerPeds.clear();
        auto* task = MakeTask(target);
        task->m_pSubTask =
            reinterpret_cast<CTask*>(g_sub.b);
        CHECK(task->ControlSubTask(
                  reinterpret_cast<CPed*>(g_ped.b)) ==
              reinterpret_cast<CTask*>(g_sub.b));
        CHECK(g_sayCalls.empty() && g_wantedCalls == 0);
        delete task;
        FreeAllocs();
    }

    if (g_failures == 0)
        std::printf("all checks passed\n");
    return g_failures ? 1 : 0;
}
