// Host tests for CTaskSimpleBeHit
// (source/game/Task/TaskSimpleBeHit.cpp). Recording fakes for
// every external; stubs for already-reversed symbols are weak
// (attribute in front of the out-of-line definition), the
// not-yet-reversed base (weak inert stubs in
// tests/collision_stubs.cpp) and CDefaultAnimCallback are
// strong and live only here. No libc/libm/std:: stubs and no
// stub for this class's own vtable/typeinfo; the base class
// typeinfo storage is provided like the other task tests.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#undef NDEBUG // asserts carry side effects; suite builds Release
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "game/Task/TaskSimpleBeHit.h"

using Task = CTaskSimpleBeHit;

namespace {
struct Raw {
    alignas(8) char b[0x800];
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
bool Near(float a, float b) { return std::fabs(a - b) < 1e-6f; }

Raw g_ped, g_attacker, g_anim, g_fight, g_intelligence, g_clump;
Raw g_pedMatrix, g_attackerMatrix, g_event;
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CPed* Attacker() {
    return reinterpret_cast<CPed*>(g_attacker.b);
}
CAnimBlendAssociation* Anim() {
    return reinterpret_cast<CAnimBlendAssociation*>(g_anim.b);
}

std::vector<std::size_t> g_allocSizes;
std::vector<std::string> g_calls;
int g_registerCalls = 0, g_cleanupCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
void* g_cleanupEntity = nullptr;
void** g_cleanupRef = nullptr;
int g_finishCbCalls = 0;
void* g_finishCbAnim = nullptr;
void* g_finishCbFn = nullptr;
void* g_finishCbData = nullptr;
int g_setTimeCalls = 0;
void* g_setTimeAnim = nullptr;
float g_setTimeValue = -1;
int g_blendCalls = 0;
void* g_blendClump = nullptr;
int32 g_blendGroup = -1, g_blendAnim = -1;
float g_blendDelta = -1;
void* g_blendResult = nullptr;
int g_assocCalls = 0;
void* g_assocClump = nullptr;
uint32 g_assocAnim = 0;
void* g_assocResult = nullptr;
int g_fightCalls = 0;
const void* g_fightIntelligence = nullptr;
void* g_fightResult = nullptr;
bool g_pedIsPlayer = false, g_attackerIsPlayer = false;
std::vector<const void*> g_isPlayerArgs;
int g_disableCalls = 0;
int16 g_disableArg = 0;
int g_enableCalls = 0;
struct SayCall {
    void* ped;
    uint16 id;
    uint32 a;
    float b;
    uint8 c, d, e;
};
std::vector<SayCall> g_sayCalls;
int32 g_say16Result = 0;
int32 g_eventPriority = 0;

int32 FakeEventPriority(const void*) { return g_eventPriority; }
void* g_eventVtable[8] = {};

void ResetFakes() {
    for (Raw* raw : {&g_ped, &g_attacker, &g_anim, &g_fight,
                     &g_intelligence, &g_clump, &g_pedMatrix,
                     &g_attackerMatrix, &g_event}) {
        std::memset(raw->b, 0, sizeof(raw->b));
    }
    Put<void*>(g_ped.b, 0x20, g_clump.b);        // clump
    Put<void*>(g_attacker.b, 0x538, g_intelligence.b);
    std::memset(g_eventVtable, 0, sizeof(g_eventVtable));
    g_eventVtable[3] = reinterpret_cast<void*>(&FakeEventPriority);
    Put<void*>(g_event.b, 0, g_eventVtable);
    g_allocSizes.clear();
    g_calls.clear();
    g_registerCalls = g_cleanupCalls = 0;
    g_registerEntity = g_cleanupEntity = nullptr;
    g_registerRef = g_cleanupRef = nullptr;
    g_finishCbCalls = 0;
    g_finishCbAnim = g_finishCbFn = g_finishCbData = nullptr;
    g_setTimeCalls = 0;
    g_setTimeAnim = nullptr;
    g_setTimeValue = -1;
    g_blendCalls = 0;
    g_blendClump = nullptr;
    g_blendGroup = g_blendAnim = -1;
    g_blendDelta = -1;
    g_blendResult = g_anim.b;
    g_assocCalls = 0;
    g_assocClump = nullptr;
    g_assocAnim = 0;
    g_assocResult = g_anim.b;
    g_fightCalls = 0;
    g_fightIntelligence = nullptr;
    g_fightResult = nullptr;
    g_pedIsPlayer = g_attackerIsPlayer = false;
    g_isPlayerArgs.clear();
    g_disableCalls = 0;
    g_disableArg = 0;
    g_enableCalls = 0;
    g_sayCalls.clear();
    g_say16Result = 0;
    g_eventPriority = 0;
    for (auto& combo : CTaskSimpleFight::m_aComboData) {
        combo.nAnimGroup = 0;
    }
}
ePedPieceTypes Zone(int32 z) {
    return static_cast<ePedPieceTypes>(z);
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");
} // extern "C"

// Weak: defined strongly by TaskAttack.cpp in the full suite;
// this copy serves standalone runs. Tests write nAnimGroup
// through the symbol either way.
__attribute__((weak)) tMeleeComboSet
    CTaskSimpleFight::m_aComboData[13];

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubRegister(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void* entity, void** ref) {
    ++g_registerCalls;
    g_registerEntity = entity;
    g_registerRef = ref;
}
__attribute__((weak)) void StubCleanup(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanup(void* entity, void** ref) {
    ++g_cleanupCalls;
    g_cleanupEntity = entity;
    g_cleanupRef = ref;
}
__attribute__((weak)) void StubSetFinishCallback(void* anim,
                                                 void* cb,
                                                 void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_Pv"
        "ES1_");
__attribute__((weak)) void StubSetFinishCallback(void* anim,
                                                 void* cb,
                                                 void* data) {
    ++g_finishCbCalls;
    g_finishCbAnim = anim;
    g_finishCbFn = cb;
    g_finishCbData = data;
    g_calls.push_back("finishcb");
}
__attribute__((weak)) void StubSetCurrentTime(void* anim, float t)
    asm("_ZN21CAnimBlendAssociation14SetCurrentTimeEf");
__attribute__((weak)) void StubSetCurrentTime(void* anim, float t) {
    ++g_setTimeCalls;
    g_setTimeAnim = anim;
    g_setTimeValue = t;
    g_calls.push_back("settime");
}
__attribute__((weak)) void* StubBlendAnimation(void* clump,
                                               int32 group,
                                               int32 anim,
                                               float delta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId"
        "11AnimationIdf");
__attribute__((weak)) void* StubBlendAnimation(void* clump,
                                               int32 group,
                                               int32 anim,
                                               float delta) {
    ++g_blendCalls;
    g_blendClump = clump;
    g_blendGroup = group;
    g_blendAnim = anim;
    g_blendDelta = delta;
    g_calls.push_back("blend");
    return g_blendResult;
}
__attribute__((weak)) void* StubGetAssociation(void* clump,
                                               uint32 animId)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
__attribute__((weak)) void* StubGetAssociation(void* clump,
                                               uint32 animId) {
    ++g_assocCalls;
    g_assocClump = clump;
    g_assocAnim = animId;
    g_calls.push_back("assoc");
    return g_assocResult;
}
__attribute__((weak)) void* StubGetTaskFighting(const void* intel)
    asm("_ZNK16CPedIntelligence15GetTaskFightingEv");
__attribute__((weak)) void* StubGetTaskFighting(const void* intel) {
    ++g_fightCalls;
    g_fightIntelligence = intel;
    return g_fightResult;
}
__attribute__((weak)) bool StubIsPlayer(const void* ped)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) bool StubIsPlayer(const void* ped) {
    g_isPlayerArgs.push_back(ped);
    return ped == g_ped.b ? g_pedIsPlayer : g_attackerIsPlayer;
}
__attribute__((weak)) void StubDisableSpeech(void*, int16 time)
    asm("_ZN4CPed16DisablePedSpeechEs");
__attribute__((weak)) void StubDisableSpeech(void*, int16 time) {
    ++g_disableCalls;
    g_disableArg = time;
    g_calls.push_back("disable");
}
__attribute__((weak)) void StubEnableSpeech(void*)
    asm("_ZN4CPed15EnablePedSpeechEv");
__attribute__((weak)) void StubEnableSpeech(void*) {
    ++g_enableCalls;
    g_calls.push_back("enable");
}
__attribute__((weak)) int32 StubSay(void* ped, uint16 id, uint32 a,
                                    float b, uint8 c, uint8 d,
                                    uint8 e)
    asm("_ZN4CPed3SayEtjfhhh");
__attribute__((weak)) int32 StubSay(void* ped, uint16 id, uint32 a,
                                    float b, uint8 c, uint8 d,
                                    uint8 e) {
    g_sayCalls.push_back({ped, id, a, b, c, d, e});
    g_calls.push_back("say" + std::to_string(id));
    return id == 16 ? g_say16Result : 0;
}
__attribute__((weak)) void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
__attribute__((weak)) void StubStopTimer(void*, const void*) {}
__attribute__((weak)) void StubSerialize(void*)
    asm("_ZN5CTask9SerializeEv");
__attribute__((weak)) void StubSerialize(void*) {}
} // extern "C"

// --- strong stubs (base / not yet reversed) ---------------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // poison: untouched bytes visible
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) { std::free(p); }
void StubTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void* self) {
    Put<void*>(self, 0x8, nullptr);
}
void StubTaskSimpleDtor(void*) asm("_ZN11CTaskSimpleD2Ev");
void StubTaskSimpleDtor(void*) {}
void* StubGetSubTask(const void*)
    asm("_ZNK11CTaskSimple10GetSubTaskEv");
void* StubGetSubTask(const void*) { return nullptr; }
bool StubIsSimple(const void*)
    asm("_ZNK11CTaskSimple12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return true; }
bool StubSetPedPosition(void*, void*)
    asm("_ZN11CTaskSimple14SetPedPositionEP4CPed");
bool StubSetPedPosition(void*, void*) { return false; }
void StubDefaultAnimCB(void*, void*)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21"
        "CAnimBlendAssociationPv");
void StubDefaultAnimCB(void*, void*) {}
} // extern "C"

namespace {
// One StartAnim on a fresh task; returns the blended anim id.
int32 StartAnimChoice(int32 zone, int32 dir, int32 power,
                      CPed* attacker) {
    Task task(attacker, Zone(zone), dir, power);
    task.StartAnim(Ped());
    assert(g_blendCalls == 1);
    assert(g_blendClump == g_clump.b);
    assert(g_blendDelta == 8.0f);
    assert(g_setTimeCalls == 1 && g_setTimeAnim == g_anim.b);
    assert(g_setTimeValue == 0.0f);
    assert(task.m_bAnimAdded && task.m_pAnim == Anim());
    assert(!task.m_bIsFinished);
    assert(g_finishCbCalls == 1 && g_finishCbAnim == g_anim.b);
    assert(g_finishCbFn ==
           reinterpret_cast<void*>(&Task::FinishAnimBeHitCB));
    assert(g_finishCbData == &task);
    return g_blendAnim;
}
} // namespace

int main() {
    // Ctor / GetTaskType / Clone / dtor.
    ResetFakes();
    Task* task = new Task(Attacker(), Zone(3), 2, 7);
    assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x38);
    assert(task->m_pAttacker == Attacker());
    assert(!task->m_bIsFinished && !task->m_bAnimAdded);
    assert(Get<uint8>(task, 0x1A) == 0xAB); // padding untouched
    assert(Get<uint8>(task, 0x1B) == 0xAB);
    assert(static_cast<int32>(task->m_nAnimId) == 191);
    assert(static_cast<int32>(task->m_nAnimGroup) == 0);
    assert(static_cast<int32>(task->m_eHitZone) == 3);
    assert(task->m_nHitPower == 7 && task->m_nDirn == 2);
    assert(task->m_pAnim == nullptr);
    assert(g_registerCalls == 1);
    assert(g_registerEntity == g_attacker.b);
    assert(g_registerRef ==
           reinterpret_cast<void**>(&task->m_pAttacker));
    assert(task->GetTaskType() == 1008);

    task->AnimAdded(static_cast<AnimationId>(50),
                    static_cast<AssocGroupId>(9), true);
    assert(static_cast<int32>(task->m_nAnimId) == 50);
    assert(static_cast<int32>(task->m_nAnimGroup) == 9);
    assert(task->m_bAnimAdded);
    task->m_bIsFinished = true;
    task->m_pAnim = Anim();
    Task* clone = static_cast<Task*>(task->Clone());
    assert(g_allocSizes.back() == 0x38);
    assert(clone->m_pAttacker == Attacker());
    assert(static_cast<int32>(clone->m_eHitZone) == 3);
    assert(clone->m_nDirn == 2 && clone->m_nHitPower == 7);
    assert(static_cast<int32>(clone->m_nAnimId) == 50);
    assert(static_cast<int32>(clone->m_nAnimGroup) == 9);
    assert(clone->m_bAnimAdded);
    assert(!clone->m_bIsFinished); // not copied (quirk)
    assert(clone->m_pAnim == nullptr);
    assert(g_registerCalls == 2);
    delete clone;
    assert(g_cleanupCalls == 1);
    assert(g_cleanupEntity == g_attacker.b);

    // Dtor with anim: blend delta -4, default callback, cleanup;
    // m_pAnim not cleared by the dtor body itself.
    Put<float>(g_anim.b, 0x34, 1.5f);
    delete task;
    assert(Get<float>(g_anim.b, 0x34) == -4.0f);
    assert(g_finishCbCalls == 1 && g_finishCbAnim == g_anim.b);
    assert(g_finishCbFn ==
           reinterpret_cast<void*>(&StubDefaultAnimCB));
    assert(g_finishCbData == nullptr);
    assert(g_cleanupCalls == 2);

    // Null attacker: no register/cleanup.
    ResetFakes();
    Task* nullTask = new Task(nullptr, Zone(0), 0, 0);
    assert(g_registerCalls == 0);
    delete nullTask;
    assert(g_cleanupCalls == 0 && g_finishCbCalls == 0);

    // FinishAnimBeHitCB ignores the anim argument.
    ResetFakes();
    task = new Task(nullptr, Zone(0), 1, 1);
    task->m_pAnim = Anim();
    Task::FinishAnimBeHitCB(nullptr, task);
    assert(task->m_pAnim == nullptr && task->m_bIsFinished);
    delete task;

    // MakeAbortable, priority 1/2: event priority gate.
    ResetFakes();
    task = new Task(nullptr, Zone(0), 1, 1);
    task->m_pAnim = Anim();
    Put<float>(g_anim.b, 0x34, 2.0f);
    g_eventPriority = 61;
    assert(!task->MakeAbortable(
        Ped(), 1, reinterpret_cast<CEvent*>(g_event.b)));
    assert(task->m_pAnim == Anim() && !task->m_bIsFinished);
    assert(g_finishCbCalls == 0);
    g_eventPriority = 62;
    assert(task->MakeAbortable(
        Ped(), 2, reinterpret_cast<CEvent*>(g_event.b)));
    assert(task->m_pAnim == nullptr && task->m_bIsFinished);
    assert(g_finishCbCalls == 1);
    assert(g_finishCbFn ==
           reinterpret_cast<void*>(&StubDefaultAnimCB));
    assert(g_finishCbData == nullptr);
    assert(Get<float>(g_anim.b, 0x34) == 2.0f); // untouched
    delete task;

    // Priority 1, no event, no anim: still aborts.
    ResetFakes();
    task = new Task(nullptr, Zone(0), 1, 1);
    assert(task->MakeAbortable(Ped(), 1, nullptr));
    assert(task->m_bIsFinished && g_finishCbCalls == 0);
    delete task;

    // Other priorities: never abort; flag bit2 + blend -4 only
    // when anim flag bit0 is clear.
    for (int32 priority : {0, 3, -1, 100}) {
        ResetFakes();
        task = new Task(nullptr, Zone(0), 1, 1);
        task->m_pAnim = Anim();
        Put<uint16>(g_anim.b, 0x46, 0x10);
        Put<float>(g_anim.b, 0x34, 2.0f);
        assert(!task->MakeAbortable(Ped(), priority, nullptr));
        assert(Get<uint16>(g_anim.b, 0x46) == 0x14);
        assert(Get<float>(g_anim.b, 0x34) == -4.0f);
        assert(task->m_pAnim == Anim() && !task->m_bIsFinished);
        delete task;
    }
    ResetFakes();
    task = new Task(nullptr, Zone(0), 1, 1);
    task->m_pAnim = Anim();
    Put<uint16>(g_anim.b, 0x46, 0x11); // bit0 set
    Put<float>(g_anim.b, 0x34, 2.0f);
    assert(!task->MakeAbortable(Ped(), 0, nullptr));
    assert(Get<uint16>(g_anim.b, 0x46) == 0x11);
    assert(Get<float>(g_anim.b, 0x34) == 2.0f);
    task->m_pAnim = nullptr;
    assert(!task->MakeAbortable(Ped(), 0, nullptr));
    delete task;

    // StartAnim anim choice by zone/direction/power.
    ResetFakes();
    assert(StartAnimChoice(3, 1, 9, nullptr) == 32); // zone wins
    ResetFakes();
    assert(StartAnimChoice(0, 1, 0, nullptr) == 33);
    ResetFakes();
    assert(StartAnimChoice(0, 2, 0, nullptr) == 34);
    ResetFakes();
    assert(StartAnimChoice(0, 3, 0, nullptr) == 35);
    ResetFakes();
    assert(StartAnimChoice(0, 4, 6, nullptr) == 37);
    ResetFakes();
    assert(StartAnimChoice(0, 4, 5, nullptr) == 32);
    ResetFakes();
    assert(StartAnimChoice(0, 0, 6, nullptr) == 37);
    ResetFakes();
    assert(StartAnimChoice(0, -1, 0, nullptr) == 32);

    // Fighting attacker, dir 0: anim 219+move, combo group.
    ResetFakes();
    CTaskSimpleFight::m_aComboData[1].nAnimGroup = 77;
    Put<int8>(g_fight.b, 0x38, 5); // combo
    Put<int8>(g_fight.b, 0x39, 2); // move
    g_fightResult = g_fight.b;
    assert(StartAnimChoice(0, 0, 0, Attacker()) == 221);
    assert(g_blendGroup == 77);
    assert(g_fightCalls == 1);
    assert(g_fightIntelligence == g_intelligence.b);

    // Move has no lower bound (quirk): move -1 -> anim 218.
    ResetFakes();
    CTaskSimpleFight::m_aComboData[0].nAnimGroup = 55;
    Put<int8>(g_fight.b, 0x38, 4);
    Put<int8>(g_fight.b, 0x39, -1);
    g_fightResult = g_fight.b;
    assert(StartAnimChoice(3, 0, 0, Attacker()) == 218);
    assert(g_blendGroup == 55);

    // Combo < 4 / move > 2 / no fight task: fall back.
    ResetFakes();
    Put<int8>(g_fight.b, 0x38, 3);
    Put<int8>(g_fight.b, 0x39, 0);
    g_fightResult = g_fight.b;
    assert(StartAnimChoice(0, 0, 9, Attacker()) == 37);
    ResetFakes();
    Put<int8>(g_fight.b, 0x38, 5);
    Put<int8>(g_fight.b, 0x39, 3);
    g_fightResult = g_fight.b;
    assert(StartAnimChoice(0, 0, 0, Attacker()) == 32);
    ResetFakes();
    g_fightResult = nullptr;
    assert(StartAnimChoice(0, 0, 0, Attacker()) == 32);
    assert(g_fightCalls == 1);

    // Anim already picked (id != 191): no re-pick.
    ResetFakes();
    task = new Task(Attacker(), Zone(3), 3, 9);
    task->AnimAdded(static_cast<AnimationId>(50),
                    static_cast<AssocGroupId>(9), false);
    task->StartAnim(Ped());
    assert(g_blendCalls == 1 && g_blendAnim == 50);
    assert(g_blendGroup == 9 && g_fightCalls == 0);
    delete task;

    // Anim already added: clump lookup instead of blend.
    ResetFakes();
    task = new Task(nullptr, Zone(0), 1, 1);
    task->AnimAdded(static_cast<AnimationId>(33),
                    static_cast<AssocGroupId>(0), true);
    task->StartAnim(Ped());
    assert(g_assocCalls == 1 && g_assocClump == g_clump.b);
    assert(g_assocAnim == 33 && g_blendCalls == 0);
    assert(g_setTimeCalls == 0);
    assert(task->m_pAnim == Anim() && !task->m_bIsFinished);
    assert(g_finishCbCalls == 1);
    assert(g_finishCbFn ==
           reinterpret_cast<void*>(&Task::FinishAnimBeHitCB));
    assert(g_finishCbData == task);
    delete task;

    // Lookup miss finishes the task, no callback.
    ResetFakes();
    g_assocResult = nullptr;
    task = new Task(nullptr, Zone(0), 1, 1);
    task->AnimAdded(static_cast<AnimationId>(33),
                    static_cast<AssocGroupId>(0), true);
    task->StartAnim(Ped());
    assert(task->m_pAnim == nullptr && task->m_bIsFinished);
    assert(g_finishCbCalls == 0);
    delete task;

    // Blend miss: SetCurrentTime/callback still called with
    // nullptr (quirk, pinned via the fakes).
    ResetFakes();
    g_blendResult = nullptr;
    task = new Task(nullptr, Zone(0), 1, 1);
    task->StartAnim(Ped());
    assert(task->m_pAnim == nullptr && task->m_bAnimAdded);
    assert(!task->m_bIsFinished);
    assert(g_setTimeCalls == 1 && g_setTimeAnim == nullptr);
    assert(g_finishCbCalls == 1 && g_finishCbAnim == nullptr);
    delete task;

    // ProcessPed: finished -> true, nothing else.
    ResetFakes();
    task = new Task(Attacker(), Zone(0), 0, 0);
    task->m_bIsFinished = true;
    assert(task->ProcessPed(Ped()));
    assert(g_sayCalls.empty() && g_blendCalls == 0);
    assert(g_isPlayerArgs.empty());
    delete task;

    // Anim running -> false, no speech/restart. Player ped
    // skips the heading write even with dir 0.
    ResetFakes();
    g_pedIsPlayer = true;
    Put<float>(g_ped.b, 0x6C8, 1.25f);
    task = new Task(Attacker(), Zone(0), 0, 0);
    task->m_pAnim = Anim();
    assert(!task->ProcessPed(Ped()));
    assert(Get<float>(g_ped.b, 0x6C8) == 1.25f);
    assert(g_sayCalls.empty() && g_blendCalls == 0);
    assert(g_isPlayerArgs.size() == 1);
    assert(g_isPlayerArgs[0] == g_ped.b);
    delete task;

    // Dir 0, non-player ped: face attacker (simple-transform
    // positions), fallback speech, start anim.
    ResetFakes();
    Put<float>(g_attacker.b, 0x8, 10.0f);
    Put<float>(g_attacker.b, 0xC, 20.0f);
    task = new Task(Attacker(), Zone(0), 0, 0);
    assert(!task->ProcessPed(Ped()));
    assert(Near(Get<float>(g_ped.b, 0x6C8),
                std::atan2(-10.0f, 20.0f)));
    assert(g_isPlayerArgs.size() == 2);
    assert(g_isPlayerArgs[0] == g_ped.b);
    assert(g_isPlayerArgs[1] == g_attacker.b);
    assert(g_sayCalls.size() == 1 && g_sayCalls[0].id == 345);
    assert(g_sayCalls[0].ped == g_ped.b && g_sayCalls[0].a == 0);
    assert(g_sayCalls[0].b == 1.0f);
    assert(g_blendCalls == 1 && g_blendAnim == 32);
    delete task;

    // Heading via matrix positions on both sides.
    ResetFakes();
    Put<void*>(g_ped.b, 0x18, g_pedMatrix.b);
    Put<float>(g_pedMatrix.b, 0x30, 1.0f);
    Put<float>(g_pedMatrix.b, 0x34, 1.0f);
    Put<void*>(g_attacker.b, 0x18, g_attackerMatrix.b);
    Put<float>(g_attackerMatrix.b, 0x30, 1.0f);
    Put<float>(g_attackerMatrix.b, 0x34, 11.0f);
    task = new Task(Attacker(), Zone(0), 0, 0);
    task->m_pAnim = Anim();
    assert(!task->ProcessPed(Ped()));
    assert(Near(Get<float>(g_ped.b, 0x6C8), 0.0f));
    delete task;

    // Player attacker + ped type 8: speech 16 path.
    ResetFakes();
    g_attackerIsPlayer = true;
    Put<int32>(g_ped.b, 0x720, 8);
    g_say16Result = 5;
    task = new Task(Attacker(), Zone(0), 1, 0);
    assert(!task->ProcessPed(Ped()));
    assert(g_disableCalls == 1 && g_disableArg == 1);
    assert(g_enableCalls == 1);
    assert(g_sayCalls.size() == 1 && g_sayCalls[0].id == 16);
    assert(g_sayCalls[0].a == 1000 && g_sayCalls[0].b == 1.0f);
    assert(g_sayCalls[0].c == 0 && g_sayCalls[0].d == 0);
    assert(g_sayCalls[0].e == 0);
    assert(g_calls.size() >= 3 && g_calls[0] == "disable");
    assert(g_calls[1] == "enable" && g_calls[2] == "say16");
    assert(g_blendCalls == 1 && g_blendAnim == 33);
    delete task;

    // Speech 16 negative result: fallback speech 345 too.
    ResetFakes();
    g_attackerIsPlayer = true;
    Put<int32>(g_ped.b, 0x720, 8);
    g_say16Result = -1;
    task = new Task(Attacker(), Zone(0), 1, 0);
    assert(!task->ProcessPed(Ped()));
    assert(g_sayCalls.size() == 2);
    assert(g_sayCalls[0].id == 16 && g_sayCalls[1].id == 345);
    delete task;

    // Say result is truncated to int16 (quirk): 65536 -> 0
    // counts as success, 32768 -> -32768 falls back.
    ResetFakes();
    g_attackerIsPlayer = true;
    Put<int32>(g_ped.b, 0x720, 8);
    g_say16Result = 65536;
    task = new Task(Attacker(), Zone(0), 1, 0);
    assert(!task->ProcessPed(Ped()));
    assert(g_sayCalls.size() == 1);
    delete task;
    ResetFakes();
    g_attackerIsPlayer = true;
    Put<int32>(g_ped.b, 0x720, 8);
    g_say16Result = 32768;
    task = new Task(Attacker(), Zone(0), 1, 0);
    assert(!task->ProcessPed(Ped()));
    assert(g_sayCalls.size() == 2);
    delete task;

    // Ped type != 8: no disable/enable, fallback speech only.
    ResetFakes();
    g_attackerIsPlayer = true;
    Put<int32>(g_ped.b, 0x720, 7);
    task = new Task(Attacker(), Zone(0), 1, 0);
    assert(!task->ProcessPed(Ped()));
    assert(g_disableCalls == 0 && g_enableCalls == 0);
    assert(g_sayCalls.size() == 1 && g_sayCalls[0].id == 345);
    delete task;

    // No attacker: fallback speech, anim by direction.
    ResetFakes();
    task = new Task(nullptr, Zone(0), 2, 0);
    assert(!task->ProcessPed(Ped()));
    assert(g_isPlayerArgs.empty());
    assert(g_sayCalls.size() == 1 && g_sayCalls[0].id == 345);
    assert(g_blendCalls == 1 && g_blendAnim == 34);
    delete task;

    std::printf("test_task_simple_be_hit: OK\n");
    return 0;
}
