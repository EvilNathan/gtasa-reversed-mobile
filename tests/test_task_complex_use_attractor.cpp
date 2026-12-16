// Host tests for CTaskComplexUseAttractor
// (source/game/Task/TaskComplexUseAttractor.cpp). Recording
// fakes for every external; stubs for already-reversed
// symbols are weak (attribute in front of the out-of-line
// definition), the rest are strong and live only here
// (base-class stubs are strong because
// tests/collision_stubs.cpp carries weak inert ones). No
// libc/libm/std:: or subtask vtable stubs (the inline-
// constructed subtask vtables are weak externs in the .cpp
// and stay null here); the base-class typeinfo is provided
// like the other task tests. rand() is the real libc one,
// driven through srand() and replicated in the test.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "game/Task/TaskComplexUseAttractor.h"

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

using Self = CTaskComplexUseAttractor;

Raw g_ped, g_attractor, g_entity, g_sub, g_manager, g_entryTask;
void* g_attractorVtable[4];
void* g_subVtable[16];
void* g_entryTaskVtable[4];
int32 g_attractorType = 1;
int g_getTypeCalls = 0;
int g_abortCalls = 0;
void* g_abortPed = nullptr;
int32 g_abortPriority = -1;
const void* g_abortEvent = nullptr;
int g_entryDeleteCalls = 0;

int32 FakeGetType(const void*) {
    ++g_getTypeCalls;
    return g_attractorType;
}
bool FakeSubAbort(const void*, void* ped, int32 priority,
                  const void* event) {
    ++g_abortCalls;
    g_abortPed = ped;
    g_abortPriority = priority;
    g_abortEvent = event;
    return true;
}
void FakeEntryDelete(void*) { ++g_entryDeleteCalls; }

std::vector<std::size_t> g_allocSizes;
int g_complexCtorCalls = 0, g_complexDtorCalls = 0;
int g_simpleCtorCalls = 0, g_taskDeleteCalls = 0;
int g_managerCalls = 0, g_broadcastCalls = 0;
int g_interestingCalls = 0, g_runAnimCalls = 0;
int g_hasBrainCalls = 0, g_startBrainCalls = 0;
int g_animBlockCalls = 0, g_animIndexCalls = 0;
int g_cleanupCalls = 0;
void* g_broadcastManager = nullptr;
void* g_broadcastPed = nullptr;
void* g_broadcastAttractor = nullptr;
void* g_interestingSelf = nullptr;
int32 g_interestingType = -1;
void* g_interestingEntity = nullptr;
int32 g_runAnimGroup = -1, g_runAnimAnim = -1, g_runAnimTime = -1;
float g_runAnimBlend = 0.0f;
std::string g_runAnimName;
bool g_runAnimHold = true;
bool g_hasBrain = true;
std::string g_hasBrainName, g_startBrainName;
void* g_startBrainEntity = nullptr;
int g_startBrainInstantly = -1;
std::vector<std::string> g_animBlockNames, g_animIndexNames;
void* g_cleanupEntity = nullptr;
void** g_cleanupRef = nullptr;

CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CPedAttractor* Attractor() {
    return reinterpret_cast<CPedAttractor*>(g_attractor.b);
}

// Replicates the .cpp rand scaling for the next rand() roll.
int32 ExpectedRandScaled(float scale) {
    const float frac =
        static_cast<float>(std::rand() & 0xFFFF) *
        1.52587890625e-05f;
    return static_cast<int32>(frac * scale);
}

void Reset() {
    g_allocSizes.clear();
    g_animBlockNames.clear();
    g_animIndexNames.clear();
    g_getTypeCalls = g_abortCalls = g_entryDeleteCalls = 0;
    g_complexCtorCalls = g_complexDtorCalls = 0;
    g_simpleCtorCalls = g_taskDeleteCalls = 0;
    g_managerCalls = g_broadcastCalls = 0;
    g_interestingCalls = g_runAnimCalls = 0;
    g_hasBrainCalls = g_startBrainCalls = 0;
    g_animBlockCalls = g_animIndexCalls = g_cleanupCalls = 0;
    g_attractorType = 1;
    g_hasBrain = true;
    g_startBrainInstantly = -1;
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    std::memset(g_attractor.b, 0, sizeof(g_attractor.b));
    std::memset(g_entity.b, 0, sizeof(g_entity.b));
    std::memset(g_sub.b, 0, sizeof(g_sub.b));
    std::memset(g_entryTask.b, 0, sizeof(g_entryTask.b));
    std::memset(g_attractorVtable, 0, sizeof(g_attractorVtable));
    std::memset(g_subVtable, 0, sizeof(g_subVtable));
    std::memset(g_entryTaskVtable, 0, sizeof(g_entryTaskVtable));
    g_attractorVtable[0] = reinterpret_cast<void*>(&FakeGetType);
    Put<void*>(g_attractor.b, 0, g_attractorVtable);
    Put<void*>(g_attractor.b, 0x10, g_entity.b);
    std::strcpy(g_attractor.b + 0x90, "brain");
    g_subVtable[7] = reinterpret_cast<void*>(&FakeSubAbort);
    Put<void*>(g_sub.b, 0, g_subVtable);
    g_entryTaskVtable[1] =
        reinterpret_cast<void*>(&FakeEntryDelete);
    Put<void*>(g_entryTask.b, 0, g_entryTaskVtable);
}
} // namespace

// --- globals ---------------------------------------------------
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
char interestingEvents[64] asm("g_InterestingEvents");
char scriptsForBrains[64]
    asm("_ZN11CTheScripts16ScriptsForBrainsE");
char brainTaskEntries[48 * 0x18]
    asm("_ZN23CScriptedBrainTaskStore10ms_entriesE");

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
    ++g_taskDeleteCalls;
    std::free(p);
}
__attribute__((weak)) bool StubBroadcast(void* manager, void* ped,
                                         void* attractor)
    asm("_ZN20CPedAttractorManager18BroadcastDepartureEP4CPed"
        "P13CPedAttractor");
__attribute__((weak)) bool StubBroadcast(void* manager, void* ped,
                                         void* attractor) {
    ++g_broadcastCalls;
    g_broadcastManager = manager;
    g_broadcastPed = ped;
    g_broadcastAttractor = attractor;
    return true;
}
__attribute__((weak)) bool StubHasBrain(void*, const char* name)
    asm("_ZN17CScriptsForBrains"
        "41HasAttractorScriptBrainWithThisNameLoadedEPKc");
__attribute__((weak)) bool StubHasBrain(void*, const char* name) {
    ++g_hasBrainCalls;
    g_hasBrainName = name;
    return g_hasBrain;
}
__attribute__((weak)) void StubStartBrain(void*, const char* name,
                                          void* entity,
                                          uint8 instantly)
    asm("_ZN17CScriptsForBrains"
        "37StartAttractorScriptBrainWithThisNameEPKcP7CEntityh");
__attribute__((weak)) void StubStartBrain(void*, const char* name,
                                          void* entity,
                                          uint8 instantly) {
    ++g_startBrainCalls;
    g_startBrainName = name;
    g_startBrainEntity = entity;
    g_startBrainInstantly = instantly;
}
__attribute__((weak)) void* StubAnimBlock(const char* name)
    asm("_ZN12CAnimManager17GetAnimationBlockEPKc");
__attribute__((weak)) void* StubAnimBlock(const char* name) {
    ++g_animBlockCalls;
    g_animBlockNames.push_back(name);
    return g_manager.b + g_animBlockCalls;
}
__attribute__((weak)) int32 StubAnimIndex(const char* name)
    asm("_ZN12CAnimManager22GetAnimationBlockIndexEPKc");
__attribute__((weak)) int32 StubAnimIndex(const char* name) {
    ++g_animIndexCalls;
    g_animIndexNames.push_back(name);
    return 40 + g_animIndexCalls;
}
__attribute__((weak)) void StubCleanup(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanup(void* entity, void** ref) {
    ++g_cleanupCalls;
    g_cleanupEntity = entity;
    g_cleanupRef = ref;
}
__attribute__((weak)) void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
__attribute__((weak)) void StubStopTimer(void*, const void*) {}
__attribute__((weak)) void StubSerialize(void*)
    asm("_ZN5CTask9SerializeEv");
__attribute__((weak)) void StubSerialize(void*) {}

// --- strong stubs (not reversed yet) ----------------------------
void StubComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubComplexCtor(void* self) {
    ++g_complexCtorCalls;
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
}
void StubComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubComplexDtor(void*) { ++g_complexDtorCalls; }
void StubSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubSimpleCtor(void* self) {
    ++g_simpleCtorCalls;
    Put<void*>(self, 0x8, nullptr);
}
void StubRunAnimCtor(void*, int32 group, int32 anim, float blend,
                     int32 time, const char* name, bool hold)
    asm("_ZN18CTaskSimpleRunAnimC2E12AssocGroupId"
        "11AnimationIdfiPKcb");
void StubRunAnimCtor(void*, int32 group, int32 anim, float blend,
                     int32 time, const char* name, bool hold) {
    ++g_runAnimCalls;
    g_runAnimGroup = group;
    g_runAnimAnim = anim;
    g_runAnimBlend = blend;
    g_runAnimTime = time;
    g_runAnimName = name;
    g_runAnimHold = hold;
}
void* StubManager() asm("_Z22GetPedAttractorManagerv");
void* StubManager() {
    ++g_managerCalls;
    return g_manager.b;
}
void StubInterestingAdd(void* self, int32 type, void* entity)
    asm("_ZN18CInterestingEvents3AddENS_5ETypeEP7CEntity");
void StubInterestingAdd(void* self, int32 type, void* entity) {
    ++g_interestingCalls;
    g_interestingSelf = self;
    g_interestingType = type;
    g_interestingEntity = entity;
}
// Inherited vtable slots (bodies not reversed yet).
void* StubGetSubTask(const void*)
    asm("_ZNK12CTaskComplex10GetSubTaskEv");
void* StubGetSubTask(const void* self) {
    return Get<void*>(self, 0x10);
}
bool StubIsSimple(const void*) asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return false; }
void StubSetSubTask(void*, void*)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
void StubSetSubTask(void*, void*) {}
bool StubMakeAbortable(void*, void*, int32, const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
bool StubMakeAbortable(void*, void*, int32, const void*) {
    return false;
}

namespace {
void SetInstantly() {
    Put<uint64>(g_ped.b, 0x58C, uint64(1) << 21);
}
bool InstantlyCleared() {
    return (Get<uint64>(g_ped.b, 0x58C) >> 21 & 1) == 0;
}
void CheckInteresting() {
    CHECK(g_interestingCalls == 1);
    CHECK(g_interestingSelf == interestingEvents);
    CHECK(g_interestingType == 3);
    CHECK(g_interestingEntity == g_ped.b);
}
} // namespace

int main() {
    // Ctor / type / clone / delete.
    Reset();
    {
        Self task(Attractor());
        CHECK(g_complexCtorCalls == 1);
        CHECK(task.m_pPedAttractor == Attractor());
        CHECK(task.m_pSubTask == nullptr);
        CHECK(task.GetTaskType() == 235);
        CTask* clone = task.Clone();
        CHECK(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x20);
        CHECK(static_cast<Self*>(clone)->m_pPedAttractor ==
              Attractor());
        delete clone;
        CHECK(g_complexDtorCalls == 1);
        CHECK(g_taskDeleteCalls == 1);
    }
    CHECK(g_complexDtorCalls == 2);

    // CreateNext type 0: money gain, broadcast, flag kept.
    Reset();
    {
        Self task(Attractor());
        g_attractorType = 0;
        Put<uint16>(g_ped.b, 0x932, 100);
        SetInstantly();
        std::srand(12345);
        const int32 gain = ExpectedRandScaled(50.0f) * 20 + 20;
        std::srand(12345);
        CHECK(task.CreateNextSubTask(Ped()) == nullptr);
        CHECK(Get<uint16>(g_ped.b, 0x932) == 100 + gain);
        CHECK(g_broadcastCalls == 1);
        CHECK(g_broadcastManager == g_manager.b);
        CHECK(g_broadcastPed == g_ped.b);
        CHECK(g_broadcastAttractor == g_attractor.b);
        CHECK(!InstantlyCleared());
    }
    // CreateNext type 3: money -10, floored at 0.
    Reset();
    {
        Self task(Attractor());
        g_attractorType = 3;
        Put<uint16>(g_ped.b, 0x932, 25);
        CHECK(task.CreateNextSubTask(Ped()) == nullptr);
        CHECK(Get<uint16>(g_ped.b, 0x932) == 15);
        Put<uint16>(g_ped.b, 0x932, 10);
        CHECK(task.CreateNextSubTask(Ped()) == nullptr);
        CHECK(Get<uint16>(g_ped.b, 0x932) == 0);
        CHECK(g_broadcastCalls == 2);
    }
    // CreateNext other type: money untouched.
    Reset();
    {
        Self task(Attractor());
        g_attractorType = 5;
        Put<uint16>(g_ped.b, 0x932, 77);
        CHECK(task.CreateNextSubTask(Ped()) == nullptr);
        CHECK(Get<uint16>(g_ped.b, 0x932) == 77);
        CHECK(g_broadcastCalls == 1);
    }

    // CreateFirst type 0: UseAtm over RunAnim base.
    Reset();
    {
        Self task(Attractor());
        g_attractorType = 0;
        SetInstantly();
        CTask* sub = task.CreateFirstSubTask(Ped());
        CheckInteresting();
        CHECK(sub != nullptr);
        CHECK(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x30);
        CHECK(g_runAnimCalls == 1);
        CHECK(g_runAnimGroup == 0 && g_runAnimAnim == 151);
        CHECK(g_runAnimBlend == 4.0f && g_runAnimTime == 420);
        CHECK(g_runAnimName == "UseAtm" && !g_runAnimHold);
        CHECK(g_broadcastCalls == 0);
        CHECK(InstantlyCleared());
        std::free(sub);
    }

    // CreateFirst types 1/9: sit duration branches. Find
    // seeds for both first-roll outcomes deterministically.
    int seedLong = -1, seedShort = -1;
    for (int seed = 1; seed < 10000 && (seedLong < 0 || seedShort < 0);
         ++seed) {
        std::srand(seed);
        if (ExpectedRandScaled(100.0f) > 40) {
            if (seedLong < 0)
                seedLong = seed;
        } else if (seedShort < 0) {
            seedShort = seed;
        }
    }
    CHECK(seedLong > 0 && seedShort > 0);
    Reset();
    {
        Self task(Attractor());
        g_attractorType = 9;
        SetInstantly();
        std::srand(seedLong);
        CTask* sub = task.CreateFirstSubTask(Ped());
        CHECK(sub != nullptr);
        CHECK(g_allocSizes[0] == 0x20);
        CHECK(Get<int32>(sub, 0x18) == 9999999);
        CHECK(Get<uint8>(sub, 0x1C) == 1); // sitOnStep, type 9
        CHECK(Get<uint8>(sub, 0x1D) == 1); // doInstantly
        CHECK(Get<uint8>(sub, 0x1E) == 0);
        CHECK(Get<uint8>(sub, 0x1F) == 0xCC); // pad untouched
        CHECK(g_getTypeCalls == 2);           // quirk re-call
        CHECK(InstantlyCleared());
        std::free(sub);
    }
    Reset();
    {
        Self task(Attractor());
        g_attractorType = 1;
        std::srand(seedShort);
        CHECK(ExpectedRandScaled(100.0f) <= 40);
        const int32 expected = ExpectedRandScaled(45000.0f) + 15000;
        std::srand(seedShort);
        CTask* sub = task.CreateFirstSubTask(Ped());
        CHECK(sub != nullptr);
        CHECK(Get<int32>(sub, 0x18) == expected);
        CHECK(Get<uint8>(sub, 0x1C) == 0);
        CHECK(Get<uint8>(sub, 0x1D) == 0);
        std::free(sub);
    }

    // CreateFirst type 2: WaitForBus.
    Reset();
    {
        Self task(Attractor());
        g_attractorType = 2;
        CTask* sub = task.CreateFirstSubTask(Ped());
        CHECK(sub != nullptr && g_allocSizes[0] == 0x20);
        CHECK(Get<void*>(sub, 0x18) == nullptr);
        std::free(sub);
    }
    // CreateFirst type 4: WaitForDryWeather.
    Reset();
    {
        Self task(Attractor());
        g_attractorType = 4;
        CTask* sub = task.CreateFirstSubTask(Ped());
        CHECK(sub != nullptr && g_allocSizes[0] == 0x18);
        std::free(sub);
    }
    // CreateFirst types 3/6: StandStill durations and fields.
    for (int type = 3; type <= 6; type += 3) {
        Reset();
        Self task(Attractor());
        g_attractorType = type;
        const float scale = type == 3 ? 6000.0f : 3000.0f;
        std::srand(777);
        const int32 expected =
            ExpectedRandScaled(scale) + static_cast<int32>(scale);
        std::srand(777);
        CTask* sub = task.CreateFirstSubTask(Ped());
        CHECK(sub != nullptr && g_allocSizes[0] == 0x28);
        CHECK(g_simpleCtorCalls == 1);
        CHECK(Get<int32>(sub, 0x10) == expected);
        CHECK(Get<uint64>(sub, 0x14) == 0);
        CHECK(Get<uint16>(sub, 0x1C) == 0);
        CHECK(Get<uint8>(sub, 0x1E) == 0xCC);
        CHECK(Get<uint16>(sub, 0x20) == 0);
        CHECK(Get<float>(sub, 0x24) == 8.0f);
        std::free(sub);
    }
    // CreateFirst type 7: UseScriptedAttractor.
    Reset();
    {
        Self task(Attractor());
        g_attractorType = 7;
        CTask* sub = task.CreateFirstSubTask(Ped());
        CHECK(sub != nullptr && g_allocSizes[0] == 0x20);
        CHECK(Get<void*>(sub, 0x18) == g_attractor.b);
        std::free(sub);
    }
    // CreateFirst type 8: Sunbathe inline fields and anims.
    Reset();
    {
        Self task(Attractor());
        g_attractorType = 8;
        CTask* sub = task.CreateFirstSubTask(Ped());
        CHECK(sub != nullptr && g_allocSizes[0] == 0x50);
        CHECK(Get<uint8>(sub, 0x18) == 1);
        CHECK(Get<uint32>(sub, 0x19) == 0);
        CHECK(Get<uint8>(sub, 0x1D) == 0xCC);
        CHECK(Get<uint64>(sub, 0x20) == 0);
        CHECK(Get<uint16>(sub, 0x28) == 0);
        CHECK(Get<uint8>(sub, 0x2A) == 0xCC); // timer pad
        CHECK(Get<uint8>(sub, 0x2C) == 0xCC); // sunbather type
        CHECK(Get<void*>(sub, 0x30) == g_manager.b + 1);
        CHECK(Get<void*>(sub, 0x38) == g_manager.b + 2);
        CHECK(Get<int32>(sub, 0x40) == 41);
        CHECK(Get<int32>(sub, 0x44) == 42);
        CHECK(Get<void*>(sub, 0x48) == nullptr);
        CHECK(g_animBlockNames.size() == 2);
        CHECK(g_animBlockNames[0] == "beach");
        CHECK(g_animBlockNames[1] == "sunbathe");
        CHECK(g_animIndexNames == g_animBlockNames);
        std::free(sub);
    }
    // CreateFirst default (10 and -1): broadcast, nullptr,
    // instantly flag still cleared.
    for (int type : {10, -1}) {
        Reset();
        Self task(Attractor());
        g_attractorType = type;
        SetInstantly();
        CHECK(task.CreateFirstSubTask(Ped()) == nullptr);
        CheckInteresting();
        CHECK(g_broadcastCalls == 1);
        CHECK(InstantlyCleared());
    }

    // CreateFirst type 5: waiting-for-brain flag short-circuits
    // before the loaded check.
    Reset();
    {
        Self task(Attractor());
        g_attractorType = 5;
        Put<uint64>(g_ped.b, 0x58C,
                    (uint64(1) << 23) | (uint64(1) << 21));
        CHECK(task.CreateFirstSubTask(Ped()) == nullptr);
        CHECK(g_hasBrainCalls == 0);
        CHECK(g_broadcastCalls == 1);
        CHECK(InstantlyCleared());
        CHECK((Get<uint64>(g_ped.b, 0x58C) >> 23 & 1) == 1);
    }
    // Type 5: brain not loaded / no entity.
    Reset();
    {
        Self task(Attractor());
        g_attractorType = 5;
        g_hasBrain = false;
        CHECK(task.CreateFirstSubTask(Ped()) == nullptr);
        CHECK(g_hasBrainCalls == 1 && g_hasBrainName == "brain");
        CHECK(g_broadcastCalls == 1);
    }
    Reset();
    {
        Self task(Attractor());
        g_attractorType = 5;
        Put<void*>(g_attractor.b, 0x10, nullptr);
        CHECK(task.CreateFirstSubTask(Ped()) == nullptr);
        CHECK(g_hasBrainCalls == 1);
        CHECK(g_broadcastCalls == 1);
    }
    // Type 5: non-object entity starts the brain, clears the
    // store entry (task deleted, reference cleaned), and
    // builds UseScriptedBrain with the strcpy'd name.
    Reset();
    {
        std::memset(brainTaskEntries, 0, sizeof(brainTaskEntries));
        Put<void*>(brainTaskEntries, 47 * 0x18, g_ped.b);
        Put<void*>(brainTaskEntries, 47 * 0x18 + 0x10,
                   g_entryTask.b);
        Self task(Attractor());
        g_attractorType = 5;
        SetInstantly();
        CTask* sub = task.CreateFirstSubTask(Ped());
        CHECK(sub != nullptr && g_allocSizes[0] == 0x30);
        CHECK(g_startBrainCalls == 1);
        CHECK(g_startBrainName == "brain");
        CHECK(g_startBrainEntity == g_ped.b);
        CHECK(g_startBrainInstantly == 1);
        CHECK(g_entryDeleteCalls == 1);
        CHECK(g_cleanupCalls == 1);
        CHECK(g_cleanupEntity == g_ped.b);
        CHECK(g_cleanupRef ==
              reinterpret_cast<void**>(brainTaskEntries + 47 * 0x18));
        CHECK(Get<void*>(brainTaskEntries, 47 * 0x18) == nullptr);
        CHECK(Get<void*>(brainTaskEntries, 47 * 0x18 + 0x10) ==
              nullptr);
        CHECK(Get<uint8>(sub, 0x18) == 0);
        CHECK(std::strcmp(static_cast<char*>(static_cast<void*>(sub)) +
                              0x19,
                          "brain") == 0);
        CHECK(Get<void*>(sub, 0x28) == nullptr);
        CHECK(g_broadcastCalls == 0);
        CHECK(InstantlyCleared());
        std::free(sub);
    }
    // Type 5: object with disabled attractors enabled skips
    // Start; entry without a task still cleans the reference.
    Reset();
    {
        std::memset(brainTaskEntries, 0, sizeof(brainTaskEntries));
        Put<void*>(brainTaskEntries, 0, g_ped.b);
        Put<uint8>(g_entity.b, 0x5A, 4);
        Put<uint8>(g_entity.b, 0x1A7, 1);
        Self task(Attractor());
        g_attractorType = 5;
        CTask* sub = task.CreateFirstSubTask(Ped());
        CHECK(sub != nullptr);
        CHECK(g_startBrainCalls == 0);
        CHECK(g_entryDeleteCalls == 0);
        CHECK(g_cleanupCalls == 1);
        CHECK(Get<void*>(brainTaskEntries, 0) == nullptr);
        std::free(sub);
    }

    // ControlSubTask: abort only for a shattered object.
    Reset();
    {
        Self task(Attractor());
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        CHECK(task.ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        CHECK(g_abortCalls == 0); // entity type 0
        Put<uint8>(g_entity.b, 0x5A, 4);
        CHECK(task.ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        CHECK(g_abortCalls == 0); // shattered bit clear
        Put<uint8>(g_entity.b, 0x1A5, 4);
        CHECK(task.ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        CHECK(g_abortCalls == 1);
        CHECK(g_abortPed == g_ped.b);
        CHECK(g_abortPriority == 0);
        CHECK(g_abortEvent == nullptr);
        Put<void*>(g_attractor.b, 0x10, nullptr);
        CHECK(task.ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        CHECK(g_abortCalls == 1);
        Self noAttractor(nullptr);
        noAttractor.m_pSubTask =
            reinterpret_cast<CTask*>(g_sub.b);
        CHECK(noAttractor.ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        CHECK(g_abortCalls == 1);
    }

    if (g_failures == 0)
        std::printf("all checks passed\n");
    return g_failures ? 1 : 0;
}
