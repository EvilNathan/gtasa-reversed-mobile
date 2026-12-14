// Host tests for CTaskComplexUsePairedAttractor
// (source/game/Task/TaskComplexUsePairedAttractor.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front of
// the definition), the rest are strong and live only here.
// No libc/libm/std::/global new/delete or vtable stubs
// (the inline-constructed subtask vtables are weak externs
// in the .cpp and stay null here, so those vtable pointers
// read as 0x10); the base class typeinfo is provided like
// the other task tests.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskComplexUsePairedAttractor.h"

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

using Self = CTaskComplexUsePairedAttractor;

Raw g_ped, g_partnerPed, g_partnerIntel, g_attractor, g_effect,
    g_sub, g_manager;
void* g_subVtable[16];
int g_subType = 249;
int g_abortCalls = 0;
void* g_abortPed = nullptr;
int32 g_abortPriority = -1;
const void* g_abortEvent = reinterpret_cast<const void*>(1);
int32 FakeSubType(const void*) { return g_subType; }
bool FakeSubAbort(const void*, void* ped, int32 priority,
                  const void* event) {
    ++g_abortCalls;
    g_abortPed = ped;
    g_abortPriority = priority;
    g_abortEvent = event;
    return true;
}

CScriptedEffectPairs g_pairs;
CScriptedEffectPair g_pair;
std::vector<std::size_t> g_allocSizes;
int g_registerCalls = 0, g_cleanupCalls = 0, g_findCalls = 0;
int g_broadcastCalls = 0, g_getPairsCalls = 0, g_getIndexCalls = 0;
int g_usingCalls = 0, g_complexCtorCalls = 0, g_complexDtorCalls = 0;
int g_taskDeleteCalls = 0;
void* g_registerEntity[4] = {};
void** g_registerRef[4] = {};
void* g_findManager = nullptr;
std::vector<int32> g_findTypes;
void* g_findReturn[2000] = {};
void* g_usingReturn = nullptr;
std::vector<int64> g_usingEffectIndex;
void* g_broadcastPed = nullptr;
void* g_broadcastAttractor = nullptr;
const void* g_pairsEffect = nullptr;
int32 g_index = 0;

CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CPed* Partner() { return reinterpret_cast<CPed*>(g_partnerPed.b); }
CPedAttractor* Attractor() {
    return reinterpret_cast<CPedAttractor*>(g_attractor.b);
}

void Reset() {
    g_allocSizes.clear();
    g_findTypes.clear();
    g_usingEffectIndex.clear();
    g_registerCalls = g_cleanupCalls = g_findCalls = 0;
    g_broadcastCalls = g_getPairsCalls = g_getIndexCalls = 0;
    g_usingCalls = g_complexCtorCalls = g_complexDtorCalls = 0;
    g_taskDeleteCalls = g_abortCalls = 0;
    g_usingReturn = nullptr;
    g_index = 0;
    std::memset(g_findReturn, 0, sizeof(g_findReturn));
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    std::memset(g_partnerPed.b, 0, sizeof(g_partnerPed.b));
    std::memset(g_partnerIntel.b, 0, sizeof(g_partnerIntel.b));
    std::memset(g_attractor.b, 0, sizeof(g_attractor.b));
    std::memset(&g_pairs, 0, sizeof(g_pairs));
    std::memset(&g_pair, 0, sizeof(g_pair));
    Put<void*>(g_partnerPed.b, 0x538, g_partnerIntel.b);
    Put<void*>(g_attractor.b, 0x8, g_effect.b);
    std::memset(g_subVtable, 0, sizeof(g_subVtable));
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    g_subVtable[7] = reinterpret_cast<void*>(&FakeSubAbort);
    Put<void*>(g_sub.b, 0, g_subVtable);
}
} // namespace

// --- globals ---------------------------------------------------
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
char msEffects[64 * 0x40] asm("_ZN18CScripted2dEffects10ms_effectsE");
bool msUseAgainFlags[64]
    asm("_ZN18CScripted2dEffects16ms_useAgainFlagsE");

// --- weak stubs (already reversed) ------------------------------
__attribute__((weak)) void StubRegister(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void* entity, void** ref) {
    if (g_registerCalls < 4) {
        g_registerEntity[g_registerCalls] = entity;
        g_registerRef[g_registerCalls] = ref;
    }
    ++g_registerCalls;
}
__attribute__((weak)) void StubCleanup(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanup(void*, void**) {
    ++g_cleanupCalls;
}
__attribute__((weak)) void* StubFind(const void* manager, int32 type)
    asm("_ZNK12CTaskManager20FindActiveTaskByTypeEi");
__attribute__((weak)) void* StubFind(const void* manager,
                                     int32 type) {
    ++g_findCalls;
    g_findManager = const_cast<void*>(manager);
    g_findTypes.push_back(type);
    return (type >= 0 && type < 2000) ? g_findReturn[type] : nullptr;
}
__attribute__((weak)) void* StubManager()
    asm("_Z22GetPedAttractorManagerv");
__attribute__((weak)) void* StubManager() { return g_manager.b; }
__attribute__((weak)) void* StubUsing(void*, const void* effect,
                                       const void*)
    asm("_ZN20CPedAttractorManager17GetPedUsingEffectEPK9C2dEffectPK7CEntity");
__attribute__((weak)) void* StubUsing(void*, const void* effect,
                                       const void*) {
    ++g_usingCalls;
    g_usingEffectIndex.push_back(
        (static_cast<const char*>(effect) - msEffects) / 0x40);
    return g_usingReturn;
}
__attribute__((weak)) bool StubBroadcast(void*, void* ped,
                                         void* attractor)
    asm("_ZN20CPedAttractorManager18BroadcastDepartureEP4CPedP13CPedAttractor");
__attribute__((weak)) bool StubBroadcast(void*, void* ped,
                                         void* attractor) {
    ++g_broadcastCalls;
    g_broadcastPed = ped;
    g_broadcastAttractor = attractor;
    return true;
}

// --- strong stubs (not reversed yet) ----------------------------
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xCC, size);
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) {
    ++g_taskDeleteCalls;
    std::free(p);
}
void StubComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubComplexCtor(void* self) {
    ++g_complexCtorCalls;
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
}
void StubComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubComplexDtor(void*) { ++g_complexDtorCalls; }
const CScriptedEffectPairs* StubGetPairs(const void* effect)
    asm("_ZN18CScripted2dEffects14GetEffectPairsEPK9C2dEffect");
const CScriptedEffectPairs* StubGetPairs(const void* effect) {
    ++g_getPairsCalls;
    g_pairsEffect = effect;
    return &g_pairs;
}
int32 StubGetIndex(const void*)
    asm("_ZN18CScripted2dEffects8GetIndexEPK9C2dEffect");
int32 StubGetIndex(const void*) {
    ++g_getIndexCalls;
    return g_index;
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
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubSerialize(void*) asm("_ZN5CTask9SerializeEv");
void StubSerialize(void*) {}

namespace {
void CheckPartnerTask(CTask* task, bool leader,
                      const CScriptedEffectPair* pair) {
    CHECK(task != nullptr);
    CHECK(Get<void*>(task, 0) ==
          reinterpret_cast<void*>(static_cast<std::size_t>(0x10)));
    CHECK(Get<void*>(task, 0x8) == nullptr);
    CHECK(Get<void*>(task, 0x10) == nullptr);
    CHECK(Get<bool>(task, 0x18) == leader);
    CHECK(Get<const CScriptedEffectPair*>(task, 0x20) == pair);
    std::free(task);
}
void CheckScriptedTask(CTask* task) {
    CHECK(task != nullptr);
    CHECK(Get<void*>(task, 0) ==
          reinterpret_cast<void*>(static_cast<std::size_t>(0x10)));
    CHECK(Get<CPedAttractor*>(task, 0x18) == Attractor());
    std::free(task);
}
} // namespace

int main() {
    // Ctor / type / static / clone resets partnership.
    Reset();
    {
        Self task(Attractor());
        CHECK(task.m_pPedAttractor == Attractor());
        CHECK(task.m_pPartnerPed == nullptr);
        CHECK(!task.m_bIsLeader);
        CHECK(task.m_pCurrentEffectPair == nullptr);
        CHECK(task.m_iPartnerProgress == 0);
        CHECK(task.m_iSoloProgress == 0);
        CHECK(task.GetTaskType() == 246);
        CHECK(Self::ms_iUseAttractorAloneTime == 10000);
        task.m_pPartnerPed = Partner();
        task.m_bIsLeader = true;
        task.m_pCurrentEffectPair = &g_pair;
        task.m_iPartnerProgress = 3;
        task.m_iSoloProgress = 7;
        CTask* clone = task.Clone();
        CHECK(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x40);
        auto* c = static_cast<Self*>(clone);
        CHECK(c->m_pPedAttractor == Attractor());
        CHECK(c->m_pPartnerPed == nullptr && !c->m_bIsLeader);
        CHECK(c->m_pCurrentEffectPair == nullptr);
        CHECK(c->m_iPartnerProgress == 0 && c->m_iSoloProgress == 0);
        delete clone;
        CHECK(g_taskDeleteCalls == 1);
    }

    // Set/Clear partnership.
    Reset();
    {
        Self task(Attractor());
        task.m_iPartnerProgress = 2;
        task.SetPartnership(Partner(), true, &g_pair);
        CHECK(task.m_pPartnerPed == Partner() && task.m_bIsLeader);
        CHECK(task.m_pCurrentEffectPair == &g_pair);
        CHECK(g_registerCalls == 1);
        CHECK(g_registerEntity[0] == Partner());
        CHECK(g_registerRef[0] ==
              reinterpret_cast<void**>(&task.m_pPartnerPed));
        task.ClearPartnership();
        CHECK(g_cleanupCalls == 1);
        CHECK(task.m_pPartnerPed == nullptr && !task.m_bIsLeader);
        CHECK(task.m_pCurrentEffectPair == nullptr);
        CHECK(task.m_iPartnerProgress == 2); // untouched
        task.ClearPartnership(); // no partner: no cleanup call
        CHECK(g_cleanupCalls == 1);
    }

    // Seek: no pairs -> nothing.
    Reset();
    {
        Self task(Attractor());
        g_pairs.m_iNoOfPairs = 0;
        task.SeekPartnership(Ped());
        CHECK(g_getPairsCalls == 1 && g_pairsEffect == g_effect.b);
        CHECK(g_usingCalls == 0 && task.m_pPartnerPed == nullptr);
    }

    // Seek: match, no break (all 4 slots probed).
    Reset();
    {
        Self task(Attractor());
        Self other(Attractor());
        task.m_iPartnerProgress = 1;
        g_pairs.m_iNoOfPairs = 1; // bound not checked per slot
        for (int i = 0; i < 4; ++i) {
            g_pairs.m_pairs[i].m_iEffect1 = 10 + i;
            g_pairs.m_pairs[i].m_iEffect2 = 20 + i;
        }
        g_usingReturn = Partner();
        g_findReturn[246] = &other;
        task.SeekPartnership(Ped());
        // First probed slot is (1+4)%4 == 1.
        CHECK(task.m_iPartnerProgress == 1);
        CHECK(task.m_pPartnerPed == Partner() && task.m_bIsLeader);
        CHECK(task.m_pCurrentEffectPair == &g_pairs.m_pairs[1]);
        CHECK(other.m_pPartnerPed == Ped() && !other.m_bIsLeader);
        CHECK(other.m_pCurrentEffectPair == &g_pairs.m_pairs[1]);
        CHECK(g_registerCalls == 2);
        CHECK(g_registerEntity[0] == Partner());
        CHECK(g_registerEntity[1] == Ped());
        CHECK(g_usingCalls == 4); // quirk: no break
        CHECK(g_usingEffectIndex[0] == 21);
        CHECK(g_findManager == g_partnerIntel.b + 8);
    }

    // Seek: -1 effects, null user, busy other all skip.
    Reset();
    {
        Self task(Attractor());
        Self other(Attractor());
        other.m_pPartnerPed = Ped();
        g_pairs.m_iNoOfPairs = 4;
        for (int i = 0; i < 4; ++i) {
            g_pairs.m_pairs[i].m_iEffect1 = i;
            g_pairs.m_pairs[i].m_iEffect2 = i;
        }
        g_pairs.m_pairs[0].m_iEffect1 = -1;
        g_pairs.m_pairs[1].m_iEffect2 = -1;
        g_usingReturn = Partner();
        g_findReturn[246] = &other; // busy
        task.SeekPartnership(Ped());
        CHECK(g_usingCalls == 2);
        CHECK(task.m_pPartnerPed == nullptr && g_registerCalls == 0);
    }

    // CreateSubTask 247 (leader: no find) / 248 (find first).
    Reset();
    {
        Self task(Attractor());
        task.SetPartnership(Partner(), true, &g_pair);
        g_registerCalls = 0;
        CheckPartnerTask(task.CreateSubTask(247, Ped()), true,
                         &g_pair);
        CHECK(g_allocSizes.back() == 0x28 && g_findCalls == 0);
        task.m_bIsLeader = false;
        CheckPartnerTask(task.CreateSubTask(248, Ped()), false,
                         &g_pair);
        CHECK(g_findCalls == 1 && g_findTypes[0] == 246);
    }

    // CreateSubTask 249 clears; 1302 broadcasts, keeps
    // partnership; default is null.
    Reset();
    {
        Self task(Attractor());
        task.SetPartnership(Partner(), true, &g_pair);
        CHECK(task.CreateSubTask(1302, Ped()) == nullptr);
        CHECK(g_broadcastCalls == 1 && g_broadcastPed == Ped());
        CHECK(g_broadcastAttractor == Attractor());
        CHECK(task.m_pPartnerPed == Partner());
        CheckScriptedTask(task.CreateSubTask(249, Ped()));
        CHECK(g_allocSizes.back() == 0x20);
        CHECK(task.m_pPartnerPed == nullptr && !task.m_bIsLeader);
        CHECK(task.CreateSubTask(999, Ped()) == nullptr);
    }

    // CreateFirstSubTask clears and makes the 249 task.
    Reset();
    {
        Self task(Attractor());
        task.SetPartnership(Partner(), false, &g_pair);
        CheckScriptedTask(task.CreateFirstSubTask(Ped()));
        CHECK(task.m_pPartnerPed == nullptr);
        CHECK(g_cleanupCalls == 1);
    }

    // CreateNext 247 leader: progress wraps, useMode2==1
    // -> 249 task, partnership cleared.
    Reset();
    {
        Self task(Attractor());
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        g_subType = 247;
        g_pair.m_iPartnerUseMode1 = 0;
        g_pair.m_iPartnerUseMode2 = 1;
        task.SetPartnership(Partner(), true, &g_pair);
        task.m_iPartnerProgress = 3;
        CheckScriptedTask(task.CreateNextSubTask(Ped()));
        CHECK(task.m_iPartnerProgress == 0);
        CHECK(task.m_pPartnerPed == nullptr);
        CHECK(g_broadcastCalls == 0);
    }

    // CreateNext 247 non-leader: useMode1==0 -> broadcast,
    // progress untouched; useMode 2 -> plain null.
    Reset();
    {
        Self task(Attractor());
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        g_subType = 247;
        g_pair.m_iPartnerUseMode1 = 0;
        g_pair.m_iPartnerUseMode2 = 1;
        task.SetPartnership(Partner(), false, &g_pair);
        task.m_iPartnerProgress = 2;
        CHECK(task.CreateNextSubTask(Ped()) == nullptr);
        CHECK(g_broadcastCalls == 1);
        CHECK(task.m_iPartnerProgress == 2);
        CHECK(task.m_pPartnerPed == nullptr);
        g_pair.m_iPartnerUseMode1 = 2;
        task.SetPartnership(Partner(), false, &g_pair);
        CHECK(task.CreateNextSubTask(Ped()) == nullptr);
        CHECK(g_broadcastCalls == 1);
        CHECK(task.m_pPartnerPed == nullptr);
    }

    // CreateNext 248: partner -> Wait; none -> scripted.
    Reset();
    {
        Self task(Attractor());
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        g_subType = 248;
        task.SetPartnership(Partner(), false, &g_pair);
        CheckPartnerTask(task.CreateNextSubTask(Ped()), false,
                         &g_pair);
        CHECK(g_findCalls == 1);
        task.ClearPartnership();
        CheckScriptedTask(task.CreateNextSubTask(Ped()));
    }

    // CreateNext 249: solo progress always increments.
    Reset();
    {
        Self task(Attractor());
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        g_subType = 249;
        task.SetPartnership(Partner(), true, &g_pair);
        CheckPartnerTask(task.CreateNextSubTask(Ped()), true,
                         &g_pair);
        CHECK(task.m_iSoloProgress == 1);
        task.ClearPartnership();
        g_index = 5;
        msUseAgainFlags[5] = false;
        CHECK(task.CreateNextSubTask(Ped()) == nullptr);
        CHECK(task.m_iSoloProgress == 2);
        CHECK(g_broadcastCalls == 1 && g_getIndexCalls == 1);
        msUseAgainFlags[5] = true;
        CheckScriptedTask(task.CreateNextSubTask(Ped()));
        CHECK(task.m_iSoloProgress == 3);
        g_subType = 999;
        CHECK(task.CreateNextSubTask(Ped()) == nullptr);
    }

    // Control: unknown type returns subtask untouched.
    Reset();
    {
        Self task(Attractor());
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        g_subType = 999;
        CHECK(task.ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        CHECK(g_abortCalls == 0);
    }

    // Control 249: immediate flag decides abort; no
    // partner and failed seek returns subtask.
    Reset();
    {
        Self task(Attractor());
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        g_subType = 249;
        g_pairs.m_iNoOfPairs = 0;
        CHECK(task.ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        CHECK(g_abortCalls == 0 && g_getPairsCalls == 1);
        g_pair.m_bUsePartnerImmediately = false;
        task.SetPartnership(Partner(), true, &g_pair);
        task.ControlSubTask(Ped());
        CHECK(g_abortCalls == 0);
        g_pair.m_bUsePartnerImmediately = true;
        task.ControlSubTask(Ped());
        CHECK(g_abortCalls == 1 && g_abortPed == Ped());
        CHECK(g_abortPriority == 0 && g_abortEvent == nullptr);
    }

    // Control 247: needs partner 246 plus 247 or 248.
    Reset();
    {
        Self task(Attractor());
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        g_subType = 247;
        task.ControlSubTask(Ped()); // no partner
        CHECK(g_abortCalls == 1);
        task.SetPartnership(Partner(), true, &g_pair);
        task.ControlSubTask(Ped()); // no 246 on partner
        CHECK(g_abortCalls == 2);
        g_findReturn[246] = g_sub.b;
        task.ControlSubTask(Ped()); // neither 247 nor 248
        CHECK(g_abortCalls == 3);
        CHECK(g_findTypes.size() == 4);
        g_findReturn[248] = g_sub.b;
        task.ControlSubTask(Ped());
        CHECK(g_abortCalls == 3);
        g_findReturn[248] = nullptr;
        g_findReturn[247] = g_sub.b;
        task.ControlSubTask(Ped());
        CHECK(g_abortCalls == 3);
    }

    // Control 248: leader waits for partner 248, follower
    // for partner 247; missing 246 clears + aborts; no
    // partner clears + aborts.
    Reset();
    {
        Self task(Attractor());
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        g_subType = 248;
        task.ControlSubTask(Ped());
        CHECK(g_abortCalls == 1);
        task.SetPartnership(Partner(), true, &g_pair);
        task.ControlSubTask(Ped()); // no 246
        CHECK(g_abortCalls == 2 && task.m_pPartnerPed == nullptr);
        CHECK(g_cleanupCalls == 1);
        task.SetPartnership(Partner(), true, &g_pair);
        g_findReturn[246] = g_sub.b;
        task.ControlSubTask(Ped()); // partner not yet 248
        CHECK(g_abortCalls == 2);
        g_findReturn[248] = g_sub.b;
        task.ControlSubTask(Ped()); // partner caught up
        CHECK(g_abortCalls == 3);
        CHECK(task.m_pPartnerPed == Partner()); // not cleared
        task.m_bIsLeader = false;
        g_findReturn[248] = nullptr;
        g_findReturn[247] = g_sub.b;
        task.ControlSubTask(Ped());
        CHECK(g_abortCalls == 4);
    }

    if (g_failures == 0)
        std::printf("all tests passed\n");
    return g_failures ? 1 : 0;
}
