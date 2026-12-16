// Host tests for CTaskSimpleFightingControl
// (source/game/Task/TaskSimpleFightingControl.cpp). Recording
// fakes for every external; stubs for already-reversed
// symbols are weak (attribute in front of the definition),
// the rest are strong and live only here. No libc/libm/std::
// stubs (malloc/free/rand/atan2f are the real ones), and no
// stub for this class's own vtable/typeinfo. Reversed !=
// verified: these tests pin the behaviour read from the
// disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>

#include "game/Task/TaskSimpleFightingControl.h"

namespace {
struct Raw {
    alignas(8) char b[0x1000];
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

using Task = CTaskSimpleFightingControl;

Raw g_ped, g_intel, g_target, g_stats, g_event, g_fight;
void* g_secondary = nullptr;
void* g_fighting = nullptr;
int g_registerCalls = 0, g_cleanupCalls = 0;
int g_giveWeaponCalls = 0;
int g_getSecondaryCalls = 0, g_setSecondaryCalls = 0;
int g_fightCtorCalls = 0;
void* g_fightCtorTarget = nullptr;
int32 g_fightCtorCommand = -99;
uint32 g_fightCtorIdle = 0;
int32 g_eventType = 0, g_eventPriority = 0;
int g_eventTypeCalls = 0, g_eventPriorityCalls = 0;
int g_secondaryAbortCalls = 0;
int32 g_secondaryAbortPriority = -99;
const void* g_secondaryAbortEvent = nullptr;
bool g_secondaryAbortResult = true;
int32 g_secondaryType = 1016;
int32 g_hitSide = 1;
float g_plane = 0.0f;
void* g_secondaryVTable[16] = {};
void* g_eventVTable[8] = {};

int32 FakeSecondaryType(const void*) { return g_secondaryType; }
bool FakeSecondaryAbort(void*, void*, int32 priority,
                        const void* event) {
    ++g_secondaryAbortCalls;
    g_secondaryAbortPriority = priority;
    g_secondaryAbortEvent = event;
    return g_secondaryAbortResult;
}
int32 FakeEventType(const void*) {
    ++g_eventTypeCalls;
    return g_eventType;
}
int32 FakeEventPriority(const void*) {
    ++g_eventPriorityCalls;
    return g_eventPriority;
}

void ResetWorld() {
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    std::memset(g_intel.b, 0, sizeof(g_intel.b));
    std::memset(g_target.b, 0, sizeof(g_target.b));
    std::memset(g_stats.b, 0, sizeof(g_stats.b));
    std::memset(g_event.b, 0, sizeof(g_event.b));
    std::memset(g_fight.b, 0, sizeof(g_fight.b));
    Put<void*>(g_ped.b, 0x538, g_intel.b);
    Put<uint8>(g_ped.b, 0x548, 2);   // CharCreatedBy
    Put<uint8>(g_ped.b, 0x8DD, 20);  // accuracy / skill scale
    Put<void*>(g_ped.b, 0x728, g_stats.b);
    Put<uint8>(g_target.b, 0x5A, 3); // ped type
    Put<CVector>(g_target.b, 0x8, CVector(0.0f, 10.0f, 0.0f));
    for (auto& slot : g_secondaryVTable) slot = nullptr;
    g_secondaryVTable[5] =
        reinterpret_cast<void*>(&FakeSecondaryType);
    g_secondaryVTable[7] =
        reinterpret_cast<void*>(&FakeSecondaryAbort);
    Put<void*>(g_fight.b, 0, g_secondaryVTable);
    Put<int8>(g_fight.b, 0x38, 5); // combo set
    for (auto& slot : g_eventVTable) slot = nullptr;
    g_eventVTable[2] = reinterpret_cast<void*>(&FakeEventType);
    g_eventVTable[3] =
        reinterpret_cast<void*>(&FakeEventPriority);
    Put<void*>(g_event.b, 0, g_eventVTable);
    g_secondary = nullptr;
    g_fighting = nullptr;
    g_registerCalls = g_cleanupCalls = g_giveWeaponCalls = 0;
    g_getSecondaryCalls = g_setSecondaryCalls = 0;
    g_fightCtorCalls = 0;
    g_eventTypeCalls = g_eventPriorityCalls = 0;
    g_secondaryAbortCalls = 0;
    g_secondaryAbortResult = true;
    g_secondaryType = 1016;
    g_hitSide = 1;
    g_plane = 0.0f;
}

CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CEntity* Target() {
    return reinterpret_cast<CEntity*>(g_target.b);
}
const CEvent* Event() {
    return reinterpret_cast<const CEvent*>(g_event.b);
}

// First seed whose first rand() satisfies pred; leaves the
// generator reseeded so the next rand() is that same value.
template <typename Pred>
int SeedFor(Pred pred) {
    for (int seed = 1;; ++seed) {
        std::srand(static_cast<unsigned>(seed));
        if (pred(std::rand())) {
            std::srand(static_cast<unsigned>(seed));
            return seed;
        }
    }
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
__attribute__((weak)) uint32 timerMs
    asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 10000;
__attribute__((weak)) float timerTimeStep
    asm("_ZN6CTimer12ms_fTimeStepE") = 1.0f;
float fightTimeToIdle asm("FIGHT_CONTROL_TIME_TO_IDLE") =
    60000.0f;
float fightBlockChance asm("FIGHT_CONTROL_BLOCK_CHANCE") = 2.0f;
int32 fightBlockMin asm("FIGHT_CONTROL_BLOCK_MINTIME") = 500;
int32 fightBlockMax asm("FIGHT_CONTROL_BLOCK_MAXTIME") = 2000;
float fightingMaxHeading asm("FIGHTING_MAX_HEADING_DIFF") =
    0.2617994f;
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");
} // extern "C"
__attribute__((weak)) tMeleeComboSet
    CTaskSimpleFight::m_aComboData[13];

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubRegister(void*, void**)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void*, void**) {
    ++g_registerCalls;
}
__attribute__((weak)) void StubCleanup(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanup(void*, void**) {
    ++g_cleanupCalls;
}
__attribute__((weak)) void StubGiveWeapon(void*)
    asm("_ZN4CPed24GiveWeaponAtStartOfFightEv");
__attribute__((weak)) void StubGiveWeapon(void*) {
    ++g_giveWeaponCalls;
}
__attribute__((weak)) void* StubGetTaskFighting(const void*)
    asm("_ZNK16CPedIntelligence15GetTaskFightingEv");
__attribute__((weak)) void* StubGetTaskFighting(const void*) {
    return g_fighting;
}
__attribute__((weak)) void* StubGetSecondary(const void*,
                                              int32)
    asm("_ZNK12CTaskManager16GetTaskSecondaryEi");
__attribute__((weak)) void* StubGetSecondary(const void*,
                                              int32) {
    ++g_getSecondaryCalls;
    return g_secondary;
}
__attribute__((weak)) void StubSetSecondary(void*, void* task,
                                             int32)
    asm("_ZN12CTaskManager16SetTaskSecondaryEP5CTaski");
__attribute__((weak)) void StubSetSecondary(void*, void* task,
                                             int32) {
    ++g_setSecondaryCalls;
    g_secondary = task;
}
__attribute__((weak)) void StubPlanes(float, void*,
                                       CVector* dirs,
                                       float* planes)
    asm("_ZN20CPedGeometryAnalyser30ComputeEntityBoundingBox"
        "PlanesEfR7CEntityP7CVectorPf");
__attribute__((weak)) void StubPlanes(float, void*,
                                       CVector* dirs,
                                       float* planes) {
    for (int i = 0; i < 4; ++i) {
        dirs[i] = CVector(0.0f, 0.0f, 0.0f);
        planes[i] = 0.0f;
    }
    dirs[g_hitSide] = CVector(1.0f, 0.0f, 0.0f);
    planes[g_hitSide] = g_plane;
}
__attribute__((weak)) int32 StubHitSide(const CVector&, void*)
    asm("_ZN20CPedGeometryAnalyser20ComputeEntityHitSideERK7"
        "CVectorR7CEntity");
__attribute__((weak)) int32 StubHitSide(const CVector&, void*) {
    return g_hitSide;
}
__attribute__((weak)) void StubNormalise(void* self)
    asm("_ZN7CVector9NormaliseEv");
__attribute__((weak)) void StubNormalise(void* self) {
    auto* v = static_cast<CVector*>(self);
    const float magSq = v->y * v->y + v->x * v->x + v->z * v->z;
    if (magSq <= 0.0f) {
        v->x = 1.0f;
        return;
    }
    const float inv = 1.0f / std::sqrt(magSq);
    v->x *= inv;
    v->y *= inv;
    v->z *= inv;
}
__attribute__((weak)) void StubFightCtor(void* self,
                                          void* target,
                                          int32 command,
                                          uint32 idle)
    asm("_ZN16CTaskSimpleFightC1EP7CEntityij");
__attribute__((weak)) void StubFightCtor(void* self,
                                          void* target,
                                          int32 command,
                                          uint32 idle) {
    ++g_fightCtorCalls;
    g_fightCtorTarget = target;
    g_fightCtorCommand = command;
    g_fightCtorIdle = idle;
    std::memset(self, 0, 0x40);
    Put<void*>(self, 0, g_secondaryVTable);
    Put<uint8>(self, 0x11, 1);  // m_bIsInControl
    Put<void*>(self, 0x20, target);
    Put<int8>(self, 0x38, -1);  // combo set
    Put<int8>(self, 0x39, -1);  // current move
    Put<int8>(self, 0x3A, static_cast<int8>(command));
    if (target)
        ++g_registerCalls;
}
__attribute__((weak)) void* StubTaskNew(std::size_t size)
    asm("_ZN5CTasknwEm");
__attribute__((weak)) void* StubTaskNew(std::size_t size) {
    return std::malloc(size);
}
__attribute__((weak)) void StubTaskDelete(void* p)
    asm("_ZN5CTaskdlEPv");
__attribute__((weak)) void StubTaskDelete(void* p) {
    std::free(p);
}
__attribute__((weak)) void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
__attribute__((weak)) void StubStopTimer(void*, const void*) {}
__attribute__((weak)) void StubSerialize(void*)
    asm("_ZN5CTask9SerializeEv");
__attribute__((weak)) void StubSerialize(void*) {}
} // extern "C"

// --- strong stubs (base not reversed yet) -----------------------
extern "C" {
void StubTaskSimpleCtor(void*) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void*) {}
void StubTaskSimpleDtor(void*) asm("_ZN11CTaskSimpleD2Ev");
void StubTaskSimpleDtor(void*) {}
void* StubGetSubTask(const void*)
    asm("_ZNK11CTaskSimple10GetSubTaskEv");
void* StubGetSubTask(const void*) { return nullptr; }
bool StubIsSimpleTask(const void*)
    asm("_ZNK11CTaskSimple12IsSimpleTaskEv");
bool StubIsSimpleTask(const void*) { return true; }
bool StubSetPedPosition(void*, void*)
    asm("_ZN11CTaskSimple14SetPedPositionEP4CPed");
bool StubSetPedPosition(void*, void*) { return false; }
} // extern "C"

int main() {
    for (int i = 0; i < 13; ++i)
        CTaskSimpleFight::m_aComboData[i].fGroupRange =
            1.0f + static_cast<float>(i);

    // Ctor / dtor / clone / type.
    ResetWorld();
    {
        alignas(8) char buf[0x38];
        std::memset(buf, 0xAA, sizeof(buf));
        auto* task = ::new (buf) Task(Target(), 0.5f, 2.5f);
        assert(!task->m_bIsFinished);
        assert(task->m_nComboSet == 0);
        assert(task->m_pTargetEntity == Target());
        assert(task->m_fAttackAngle == 0.5f);
        assert(task->m_fAttackRange == 2.5f);
        assert(task->m_fAttackFreq == 1.0f);
        assert(task->m_nNextAttackTime == 0);
        assert(task->m_nBlockCounter == 0);
        assert(static_cast<uint8>(buf[0x11]) == 0xAA);
        assert(static_cast<uint8>(buf[0x34]) == 0xAA);
        assert(g_registerCalls == 1);
        assert(task->GetTaskType() == 1019);
        task->m_bIsFinished = true;
        task->m_nBlockCounter = 77;
        CTask* clone = task->Clone();
        auto* cloned = static_cast<Task*>(clone);
        assert(!cloned->m_bIsFinished);
        assert(cloned->m_nBlockCounter == 0);
        assert(cloned->m_fAttackAngle == 0.5f);
        assert(cloned->m_fAttackRange == 2.5f);
        assert(g_registerCalls == 2);
        delete clone;
        assert(g_cleanupCalls == 1);
        task->~Task();
        assert(g_cleanupCalls == 2);
    }
    {
        Task task(nullptr, 0.0f, 0.0f);
        assert(g_registerCalls == 2); // null target: no register
    }

    // MakeAbortable.
    ResetWorld();
    {
        Task task(Target(), 0.0f, 1.0f);
        assert(!task.MakeAbortable(Ped(), 0, nullptr));
        assert(task.MakeAbortable(Ped(), 2, nullptr));
        g_eventPriority = 21;
        g_eventType = 1;
        assert(!task.MakeAbortable(Ped(), 1, Event()));
        assert(g_eventPriorityCalls == 1);
        assert(g_eventTypeCalls == 0);
        g_eventPriority = 22;
        g_eventType = 2;
        assert(!task.MakeAbortable(Ped(), 1, Event()));
        assert(g_eventTypeCalls == 1);
        // Type 1, target in front of the event direction.
        g_eventType = 1;
        Put<CVector>(g_event.b, 0x20, CVector(0.0f, 1.0f, 0.0f));
        assert(!task.MakeAbortable(Ped(), 1, Event()));
        // Behind: delegates; no fight task accepts.
        Put<CVector>(g_event.b, 0x20,
                     CVector(0.0f, -1.0f, 0.0f));
        assert(task.MakeAbortable(Ped(), 1, Event()));
        assert(g_secondaryAbortCalls == 0);
        // With a fight task the secondary decides.
        g_fighting = g_fight.b;
        g_secondary = g_fight.b;
        g_secondaryAbortResult = false;
        assert(!task.MakeAbortable(Ped(), 1, Event()));
        assert(g_secondaryAbortCalls == 1);
        assert(g_secondaryAbortPriority == 1);
        assert(g_secondaryAbortEvent == g_event.b);
        // Other priorities delegate straight away.
        g_secondaryAbortResult = true;
        assert(task.MakeAbortable(Ped(), 3, nullptr));
        assert(g_secondaryAbortPriority == 3);
        // Unknown event type: six type reads, then delegate.
        g_eventTypeCalls = 0;
        g_eventType = 7;
        assert(task.MakeAbortable(Ped(), 1, Event()));
        assert(g_eventTypeCalls == 6);
    }
    {
        Task task(nullptr, 0.0f, 1.0f);
        g_eventPriority = 30;
        g_eventType = 6;
        assert(task.MakeAbortable(Ped(), 1, Event()));
    }

    // CalcMoveCommand.
    ResetWorld();
    {
        Task task(nullptr, 0.0f, 1.0f);
        assert(task.CalcMoveCommand(Ped()) == -1);
    }
    {
        Task task(Target(), 0.0f, 1.0f);
        Put<float>(g_ped.b, 0x6C4, 1.0f); // heading error
        task.m_nNextAttackTime = 5000;
        assert(task.CalcMoveCommand(Ped()) == 0);
        assert(task.m_nNextAttackTime == 5020); // step 1.0
        Put<float>(g_ped.b, 0x6C4, 0.0f);
        // Ped target far beyond range.
        assert(task.CalcMoveCommand(Ped()) == 3);
        // Dead band: random 7 only on roll & 0xF == 0.
        Put<CVector>(g_target.b, 0x8,
                     CVector(0.0f, 1.0f, 0.0f));
        SeedFor([](int r) { return (r & 0xF) == 0; });
        assert(task.CalcMoveCommand(Ped()) == 7);
        SeedFor([](int r) { return (r & 0xF) != 0; });
        assert(task.CalcMoveCommand(Ped()) == -1);
        // Closer than 0.8 and below the band: random 9.
        Put<CVector>(g_target.b, 0x8,
                     CVector(0.0f, 0.5f, 0.0f));
        SeedFor([](int r) { return (r & 0xF) == 0; });
        assert(task.CalcMoveCommand(Ped()) == 9);
        // Below the band but not close: random 8 / 10 / -1.
        task.m_fAttackRange = 3.0f;
        Put<CVector>(g_target.b, 0x8,
                     CVector(0.0f, 1.0f, 0.0f));
        // The first rand is the dead-band roll; the 8/10
        // rolls are the second and third.
        for (int seed = 1;; ++seed) {
            std::srand(static_cast<unsigned>(seed));
            std::rand();
            if ((std::rand() & 0x3F) == 0) {
                std::srand(static_cast<unsigned>(seed));
                break;
            }
        }
        assert(task.CalcMoveCommand(Ped()) == 8);
        // Other entity type: plain +0.3 margin, no rand.
        Put<uint8>(g_target.b, 0x5A, 1);
        task.m_fAttackRange = 1.0f;
        Put<CVector>(g_target.b, 0x8,
                     CVector(0.0f, 1.2f, 0.0f));
        assert(task.CalcMoveCommand(Ped()) == -1);
        Put<CVector>(g_target.b, 0x8,
                     CVector(0.0f, 1.4f, 0.0f));
        assert(task.CalcMoveCommand(Ped()) == 3);
        // Vehicle: bounding-box plane on the ped's side.
        Put<uint8>(g_target.b, 0x5A, 2);
        Put<CVector>(g_ped.b, 0x8, CVector(1.0f, 0.0f, 0.0f));
        Put<CVector>(g_target.b, 0x8,
                     CVector(1.0f, 10.0f, 0.0f));
        g_plane = 0.0f;
        assert(task.CalcMoveCommand(Ped()) == 3);
        g_plane = -1.0f;
        assert(task.CalcMoveCommand(Ped()) == -1);
    }

    // ProcessPed: finished / targetless.
    ResetWorld();
    {
        Task task(Target(), 0.0f, 1.0f);
        task.m_bIsFinished = true;
        assert(task.ProcessPed(Ped()));
        Task noTarget(nullptr, 0.0f, 1.0f);
        assert(noTarget.ProcessPed(Ped()));
        assert(g_giveWeaponCalls == 0);
    }

    // ProcessPed: creates the fight task, schedules attack.
    ResetWorld();
    Put<uint8>(g_target.b, 0x5A, 2); // vehicle: no rand in move
    g_plane = -1.0f;
    {
        Task task(Target(), 0.0f, 9.0f);
        const int seed = SeedFor([](int) { return true; });
        std::srand(static_cast<unsigned>(seed));
        const int roll = std::rand();
        std::srand(static_cast<unsigned>(seed));
        assert(!task.ProcessPed(Ped()));
        assert(g_giveWeaponCalls == 1);
        assert(g_fightCtorCalls == 1);
        assert(g_fightCtorTarget == g_target.b);
        assert(g_fightCtorCommand == 0);
        assert(g_fightCtorIdle == 60000);
        assert(g_setSecondaryCalls == 1);
        // Combo -1 clamps to combo data index 0.
        assert(task.m_fAttackRange == 1.0f);
        const float expectedRoll =
            std::fma(static_cast<float>(roll), 4.6566129e-10f,
                     0.25f);
        const float divisor =
            std::fma(20.0f * 1.0f / 40.0f, 0.7f, 0.3f);
        const uint32 expected =
            timerMs + static_cast<uint32>(expectedRoll /
                                          divisor * 2000.0f);
        assert(task.m_nNextAttackTime == expected);
        assert(Get<int8>(g_secondary, 0x3A) == 0);
        assert(Get<uint8>(g_secondary, 0x11) == 1);
    }

    // ProcessPed: non-fight secondary is aborted.
    ResetWorld();
    g_secondary = g_fight.b;
    g_secondaryType = 999;
    {
        Task task(Target(), 0.0f, 1.0f);
        assert(!task.ProcessPed(Ped()));
        assert(g_secondaryAbortCalls == 1);
        assert(g_secondaryAbortPriority == 1);
        assert(g_secondaryAbortEvent == nullptr);
        assert(g_getSecondaryCalls == 3);
    }

    // ProcessPed: attack command 12 (weapon word 0).
    ResetWorld();
    g_secondary = g_fight.b;
    {
        Task task(Target(), 0.0f, 1.0f);
        task.m_nNextAttackTime = timerMs; // due
        assert(!task.ProcessPed(Ped()));
        assert(Get<int8>(g_fight.b, 0x3A) == 12);
        assert(task.m_fAttackRange == 2.0f); // combo 5 -> idx 1
        assert(task.m_nNextAttackTime > timerMs);
    }
    // Attack command 11 when the weapon word is non-zero.
    ResetWorld();
    g_secondary = g_fight.b;
    Put<int32>(g_ped.b, 0x730, 5);
    {
        Task task(Target(), 0.0f, 1.0f);
        task.m_nNextAttackTime = timerMs - 1;
        assert(!task.ProcessPed(Ped()));
        assert(Get<int8>(g_fight.b, 0x3A) == 11);
    }

    // ProcessPed: block roll and decay.
    ResetWorld();
    g_secondary = g_fight.b;
    Put<uint8>(g_ped.b, 0x8DD, 40); // threshold 2.0
    {
        Task task(Target(), 0.0f, 1.0f);
        task.m_nNextAttackTime = timerMs + 5000;
        SeedFor([](int r) {
            return static_cast<float>(r) * 4.6566129e-10f *
                       100.0f <
                   2.0f;
        });
        assert(!task.ProcessPed(Ped()));
        assert(Get<int8>(g_fight.b, 0x3A) == 2);
        assert(task.m_nBlockCounter >= 500);
        assert(task.m_nBlockCounter < 2000);
        // Decay by one time step (20 ms at step 1.0).
        const uint32 before = task.m_nBlockCounter;
        Put<int8>(g_fight.b, 0x3A, 0);
        assert(!task.ProcessPed(Ped()));
        assert(Get<int8>(g_fight.b, 0x3A) == 2);
        assert(task.m_nBlockCounter == before - 20);
    }

    // ProcessPed: idle when the target is not a ped.
    ResetWorld();
    g_secondary = g_fight.b;
    Put<uint8>(g_target.b, 0x5A, 2);
    {
        Task task(Target(), 0.0f, 1.0f);
        task.m_nNextAttackTime = timerMs + 5000;
        assert(!task.ProcessPed(Ped()));
        assert(Get<int8>(g_fight.b, 0x3A) == 0);
        assert(task.m_nNextAttackTime == timerMs + 5000);
    }

    std::printf("test_task_simple_fighting_control OK\n");
    return 0;
}
