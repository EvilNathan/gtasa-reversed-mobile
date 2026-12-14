// Host tests for CTaskSimpleDie
// (source/game/Task/TaskSimpleDie.cpp). Recording fakes for
// every external; stubs for already-reversed symbols are weak
// (attribute in front), the rest are strong and live only
// here. No libc/libm/std::/global new/delete stubs; the base
// class typeinfo is provided like the other task tests.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#undef NDEBUG // asserts carry side effects; suite builds Release
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <string>

#include "game/Task/TaskSimpleDie.h"

namespace {
std::string g_log;
int g_blendGroupCalls = 0;
int g_blendHierCalls = 0;
int32 g_lastBlendGroup = -1;
int32 g_lastBlendId = -1;
int32 g_lastBlendFlags = -1;
float g_lastBlendDelta = 0.0f;
void* g_lastBlendHier = nullptr;
void* g_lastClump = nullptr;
int g_finishCb = 0;
void* g_lastFinishAnim = nullptr;
void* g_lastFinishFn = nullptr;
void* g_lastFinishData = nullptr;
const char* g_lastBlockName = nullptr;
const char* g_lastAnimName = nullptr;
void* g_blockResult = nullptr;
void* g_hierResult = nullptr;
int32 g_lastPedState = -1;
int32 g_lastMoveState = -1;
bool g_isPlayer = false;
int g_isPlayerCalls = 0;
int g_eventDeathCtor = 0;
bool g_lastDeathFlag = false;
int g_eventDeathDtor = 0;
int g_eventAdd = 0;
void* g_lastEventGroup = nullptr;
bool g_lastEventAddFlag = true;
int g_pedSlot24 = 0;
int32 g_eventType = 0;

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

Raw g_anims[64];
int g_animCount = 0;
void* NewAnim() {
    Raw& anim = g_anims[g_animCount++ % 64];
    std::memset(anim.b, 0, sizeof(anim.b));
    Put<float>(anim.b, 0x34, 0.0f);   // blend delta
    Put<float>(anim.b, 0x3C, 9.0f);   // speed
    Put<uint16>(anim.b, 0x46, 0xFFFF); // flags
    return anim.b;
}
Raw g_intelligence;
Raw g_clump;
Raw g_block;
Raw g_hier;
void* g_pedVtable[32] = {};
void PedSlot24(void*) {
    ++g_pedSlot24;
    g_log += 'V';
}
void MakePed(Raw& ped) {
    std::memset(ped.b, 0, sizeof(ped.b));
    g_pedVtable[24] = reinterpret_cast<void*>(&PedSlot24);
    Put<void*>(ped.b, 0, g_pedVtable);
    Put<void*>(ped.b, 0x20, g_clump.b);
    Put<void*>(ped.b, 0x538, g_intelligence.b);
    Put<float>(ped.b, 0x6AC, 100.0f); // health
}
void* g_eventVtable[8] = {};
int32 EventType(const void*) { return g_eventType; }
Raw g_event;
const CEvent* MakeEvent(int32 type) {
    std::memset(g_event.b, 0, sizeof(g_event.b));
    g_eventVtable[2] = reinterpret_cast<void*>(&EventType);
    Put<void*>(g_event.b, 0, g_eventVtable);
    g_eventType = type;
    return reinterpret_cast<const CEvent*>(g_event.b);
}
void ResetCounts() {
    g_log.clear();
    g_blendGroupCalls = g_blendHierCalls = g_finishCb = 0;
    g_isPlayerCalls = g_eventDeathCtor = g_eventDeathDtor = 0;
    g_eventAdd = g_pedSlot24 = 0;
    g_lastPedState = g_lastMoveState = -1;
    g_isPlayer = false;
}
uint8 FlagsByte(const CTaskSimpleDie& task) {
    return Get<uint8>(&task, 0x2C);
}
void SetFlagsByte(CTaskSimpleDie& task, uint8 value) {
    Put<uint8>(&task, 0x2C, value);
}
constexpr uint64 kPending = uint64(1) << 37;
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
uint32 timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 1234;
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");
} // extern "C"

// --- strong stubs (not reversed yet) ----------------------------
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
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubSerialize(void*) asm("_ZN5CTask9SerializeEv");
void StubSerialize(void*) {}
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) { return std::malloc(size); }
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) { std::free(p); }
void StubDefaultCb(void*, void*)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
void StubDefaultCb(void*, void*) { g_log += 'D'; }
void StubEventDeathCtor(void*, bool flag)
    asm("_ZN11CEventDeathC1Eb");
void StubEventDeathCtor(void*, bool flag) {
    ++g_eventDeathCtor;
    g_lastDeathFlag = flag;
    g_log += 'E';
}
void StubEventDeathDtor(void*) asm("_ZN11CEventDeathD1Ev");
void StubEventDeathDtor(void*) {
    ++g_eventDeathDtor;
    g_log += 'e';
}
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubSetFinishCb(void* anim, void* fn,
                                           void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_PvES1_");
__attribute__((weak)) void StubSetFinishCb(void* anim, void* fn,
                                           void* data) {
    ++g_finishCb;
    g_lastFinishAnim = anim;
    g_lastFinishFn = fn;
    g_lastFinishData = data;
    g_log += 'F';
}
__attribute__((weak)) void* StubBlendGroup(void* clump, int32 group,
                                           int32 id, float delta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf");
__attribute__((weak)) void* StubBlendGroup(void* clump, int32 group,
                                           int32 id, float delta) {
    ++g_blendGroupCalls;
    g_lastClump = clump;
    g_lastBlendGroup = group;
    g_lastBlendId = id;
    g_lastBlendDelta = delta;
    g_log += 'B';
    return NewAnim();
}
__attribute__((weak)) void* StubBlendHier(void* clump, void* hier,
                                          int32 flags, float delta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClumpP19CAnimBlendHierarchyif");
__attribute__((weak)) void* StubBlendHier(void* clump, void* hier,
                                          int32 flags, float delta) {
    ++g_blendHierCalls;
    g_lastClump = clump;
    g_lastBlendHier = hier;
    g_lastBlendFlags = flags;
    g_lastBlendDelta = delta;
    g_log += 'H';
    return NewAnim();
}
__attribute__((weak)) void* StubGetBlock(const char* name)
    asm("_ZN12CAnimManager17GetAnimationBlockEPKc");
__attribute__((weak)) void* StubGetBlock(const char* name) {
    g_lastBlockName = name;
    g_log += 'K';
    return g_blockResult;
}
__attribute__((weak)) void* StubGetAnim(const char* name,
                                        const void* block)
    asm("_ZN12CAnimManager12GetAnimationEPKcPK10CAnimBlock");
__attribute__((weak)) void* StubGetAnim(const char* name,
                                        const void* block) {
    g_lastAnimName = name;
    assert(block == g_blockResult);
    g_log += 'A';
    return g_hierResult;
}
__attribute__((weak)) void StubSetPedState(void*, int32 state)
    asm("_ZN4CPed11SetPedStateE9ePedState");
__attribute__((weak)) void StubSetPedState(void*, int32 state) {
    g_lastPedState = state;
    g_log += 'P';
}
__attribute__((weak)) void StubSetMoveState(void*, int32 state)
    asm("_ZN4CPed12SetMoveStateE10eMoveState");
__attribute__((weak)) void StubSetMoveState(void*, int32 state) {
    g_lastMoveState = state;
    g_log += 'M';
}
__attribute__((weak)) void StubClearAll(void*)
    asm("_ZN4CPed8ClearAllEv");
__attribute__((weak)) void StubClearAll(void*) { g_log += 'C'; }
__attribute__((weak)) void StubStopNonPartial(void*)
    asm("_ZN4CPed19StopNonPartialAnimsEv");
__attribute__((weak)) void StubStopNonPartial(void*) {
    g_log += 'S';
}
__attribute__((weak)) bool StubIsPlayer(const void*)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) bool StubIsPlayer(const void*) {
    ++g_isPlayerCalls;
    return g_isPlayer;
}
__attribute__((weak)) void StubEventGroupAdd(void* group, void*,
                                             bool flag)
    asm("_ZN11CEventGroup3AddER6CEventb");
__attribute__((weak)) void StubEventGroupAdd(void* group, void*,
                                             bool flag) {
    ++g_eventAdd;
    g_lastEventGroup = group;
    g_lastEventAddFlag = flag;
    g_log += 'G';
}
} // extern "C"

int main() {
    Raw ped;
    MakePed(ped);
    CPed* p = reinterpret_cast<CPed*>(ped.b);
    g_blockResult = g_block.b;
    g_hierResult = g_hier.b;

    // Group/id ctor.
    ResetCounts();
    CTaskSimpleDie die(static_cast<AssocGroupId>(7),
                       static_cast<AnimationId>(42), 1.5f, 2.5f);
    assert(die.m_animGroup == 7 && die.m_animID == 42);
    assert(!die.m_pAnimHierarchy && die.m_flags == 0);
    assert(die.m_fBlendDelta == 1.5f && die.m_fAnimSpeed == 2.5f);
    assert(!die.m_bIsFinished && !die.m_bSentDeathEvent);
    assert(!die.m_pAnim);
    assert(die.GetTaskType() == 212);
    assert(g_log.empty());

    // Ctor clears only bits 0-1 of the 0x2C byte (quirk).
    {
        alignas(8) char buf[sizeof(CTaskSimpleDie)];
        std::memset(buf, 0xFF, sizeof(buf));
        auto* placed = ::new (buf) CTaskSimpleDie(
            static_cast<AssocGroupId>(1),
            static_cast<AnimationId>(2), 0.0f, 0.0f);
        assert(FlagsByte(*placed) == 0xFC);
        placed->~CTaskSimpleDie();
    }

    // Name/block ctor: block looked up first, group 0 / id 15.
    ResetCounts();
    CTaskSimpleDie named("die_anim", "die_block", 0x123, 3.5f,
                         0.0f);
    assert(g_log == "KA");
    assert(std::strcmp(g_lastAnimName, "die_anim") == 0);
    assert(std::strcmp(g_lastBlockName, "die_block") == 0);
    assert(named.m_animGroup == 0 && named.m_animID == 15);
    assert(named.m_pAnimHierarchy ==
           reinterpret_cast<CAnimBlendHierarchy*>(g_hier.b));
    assert(named.m_flags == 0x123 && named.m_fBlendDelta == 3.5f);

    // Hierarchy ctor.
    auto* hier = reinterpret_cast<CAnimBlendHierarchy*>(g_hier.b);
    CTaskSimpleDie hierDie(hier, 9, 4.5f, 1.25f);
    assert(hierDie.m_animGroup == 0 && hierDie.m_animID == 15);
    assert(hierDie.m_pAnimHierarchy == hier);
    assert(hierDie.m_flags == 9 && hierDie.m_fAnimSpeed == 1.25f);

    // Clone: group form copies group/id, hierarchy form copies
    // hierarchy/flags; both copy blend delta / anim speed.
    CTask* clone = die.Clone();
    auto* cloneDie = static_cast<CTaskSimpleDie*>(clone);
    assert(cloneDie->m_animGroup == 7 && cloneDie->m_animID == 42);
    assert(!cloneDie->m_pAnimHierarchy && cloneDie->m_flags == 0);
    assert(cloneDie->m_fBlendDelta == 1.5f);
    assert(cloneDie->m_fAnimSpeed == 2.5f);
    assert(!cloneDie->m_pAnim && !cloneDie->m_bIsFinished);
    delete clone;
    clone = hierDie.Clone();
    cloneDie = static_cast<CTaskSimpleDie*>(clone);
    assert(cloneDie->m_pAnimHierarchy == hier);
    assert(cloneDie->m_flags == 9);
    assert(cloneDie->m_animGroup == 0 && cloneDie->m_animID == 15);
    delete clone;

    // StartAnim, group form, positive speed.
    MakePed(ped);
    ResetCounts();
    timerMs = 777;
    die.StartAnim(p);
    assert(g_log == "BFCS");
    assert(g_blendGroupCalls == 1 && g_blendHierCalls == 0);
    assert(g_lastClump == g_clump.b);
    assert(g_lastBlendGroup == 7 && g_lastBlendId == 42);
    assert(g_lastBlendDelta == 1.5f);
    assert(die.m_pAnim);
    assert(g_lastFinishAnim == die.m_pAnim);
    assert(g_lastFinishFn ==
           reinterpret_cast<void*>(
               &CTaskSimpleDie::FinishAnimDieCB));
    assert(g_lastFinishData == &die);
    assert(Get<uint16>(die.m_pAnim, 0x46) == 0xFFF7);
    assert(Get<float>(die.m_pAnim, 0x3C) == 2.5f);
    assert(Get<float>(ped.b, 0x6AC) == 0.0f);
    assert(Get<uint32>(ped.b, 0x92C) == 777);

    // StartAnim, hierarchy form, non-positive speed keeps 9.0.
    MakePed(ped);
    ResetCounts();
    CTaskSimpleDie slowDie(hier, 5, 0.5f, 0.0f);
    slowDie.StartAnim(p);
    assert(g_log == "HFCS");
    assert(g_blendHierCalls == 1 && g_lastBlendHier == hier);
    assert(g_lastBlendFlags == 5 && g_lastBlendDelta == 0.5f);
    assert(Get<float>(slowDie.m_pAnim, 0x3C) == 9.0f);

    // FinishAnimDieCB: nulls anim, sets finished, upper bits
    // of the 0x2C byte survive.
    SetFlagsByte(die, 0xA0);
    CTaskSimpleDie::FinishAnimDieCB(die.m_pAnim, &die);
    assert(!die.m_pAnim && die.m_bIsFinished);
    assert(FlagsByte(die) == 0xA1);

    // Dtor resets the finish callback to the default only
    // when an anim is attached.
    ResetCounts();
    {
        CTaskSimpleDie scoped(static_cast<AssocGroupId>(1),
                              static_cast<AnimationId>(2), 0.0f,
                              0.0f);
        scoped.m_pAnim =
            reinterpret_cast<CAnimBlendAssociation*>(NewAnim());
    }
    assert(g_finishCb == 1 && g_log == "F");
    assert(g_lastFinishFn == reinterpret_cast<void*>(&StubDefaultCb));
    assert(g_lastFinishData == nullptr);
    ResetCounts();
    {
        CTaskSimpleDie scoped(static_cast<AssocGroupId>(1),
                              static_cast<AnimationId>(2), 0.0f,
                              0.0f);
    }
    assert(g_finishCb == 0 && g_log.empty());

    // MakeAbortable priority 2 with anim.
    MakePed(ped);
    ResetCounts();
    CTaskSimpleDie abortDie(static_cast<AssocGroupId>(1),
                            static_cast<AnimationId>(2), 0.0f,
                            0.0f);
    abortDie.m_pAnim =
        reinterpret_cast<CAnimBlendAssociation*>(NewAnim());
    Put<uint64>(ped.b, 0x58C, kPending | 0x10);
    assert(abortDie.MakeAbortable(p, 2, nullptr));
    assert(Get<float>(abortDie.m_pAnim, 0x34) == -1000.0f);
    assert(g_lastPedState == 1 && g_lastMoveState == 1);
    assert(g_pedSlot24 == 1 && g_log == "PMV");
    assert(Get<uint64>(ped.b, 0x58C) == 0x10);
    abortDie.m_pAnim = nullptr;

    // MakeAbortable: event type 10 clears pending and aborts,
    // other types / no event do not.
    ResetCounts();
    Put<uint64>(ped.b, 0x58C, kPending);
    assert(abortDie.MakeAbortable(p, 1, MakeEvent(10)));
    assert(Get<uint64>(ped.b, 0x58C) == 0);
    Put<uint64>(ped.b, 0x58C, kPending);
    assert(!abortDie.MakeAbortable(p, 1, MakeEvent(9)));
    assert(Get<uint64>(ped.b, 0x58C) == kPending);
    assert(!abortDie.MakeAbortable(p, 0, nullptr));
    assert(Get<uint64>(ped.b, 0x58C) == kPending);
    assert(g_log.empty());

    // ProcessPed, not finished: starts anim once, ped state
    // 54, always returns false, sets 0x698 bit 3.
    MakePed(ped);
    ResetCounts();
    timerMs = 888;
    CTaskSimpleDie procDie(static_cast<AssocGroupId>(3),
                           static_cast<AnimationId>(140), 1.0f,
                           0.0f);
    assert(!procDie.ProcessPed(p));
    assert(g_log == "BFCSP");
    assert(g_lastPedState == 54);
    assert(Get<int32>(ped.b, 0x698) & 8);
    assert(procDie.m_pAnim);
    ResetCounts();
    assert(!procDie.ProcessPed(p));
    assert(g_log.empty()); // anim already running: no restart

    // Finished: death event sent (anim 140 -> bool true),
    // pending bit cleared again, sent flag set.
    CTaskSimpleDie::FinishAnimDieCB(procDie.m_pAnim, &procDie);
    ResetCounts();
    assert(!procDie.ProcessPed(p));
    assert(g_log == "EGe");
    assert(g_eventDeathCtor == 1 && g_lastDeathFlag);
    assert(g_eventAdd == 1 && !g_lastEventAddFlag);
    assert(g_lastEventGroup ==
           static_cast<char*>(g_intelligence.b) + 0xC8);
    assert(procDie.m_bSentDeathEvent);
    assert(!(Get<uint64>(ped.b, 0x58C) & kPending));

    // Already sent: no second event, pending bit left set.
    ResetCounts();
    assert(!procDie.ProcessPed(p));
    assert(g_log.empty() && g_eventDeathCtor == 0);
    assert(Get<uint64>(ped.b, 0x58C) & kPending);

    // Anim 191 takes the finished path without the callback;
    // death bool is false (id != 140).
    MakePed(ped);
    ResetCounts();
    CTaskSimpleDie idDie(static_cast<AssocGroupId>(3),
                         static_cast<AnimationId>(191), 1.0f,
                         0.0f);
    assert(!idDie.ProcessPed(p));
    assert(g_log == "EGe" && !g_lastDeathFlag);
    assert(idDie.m_bSentDeathEvent && !idDie.m_bIsFinished);

    // Gate: entity flag bit 0 set + ped flag bit 0 clear
    // blocks the event and leaves the pending bit set.
    MakePed(ped);
    ResetCounts();
    CTaskSimpleDie gateDie(static_cast<AssocGroupId>(3),
                           static_cast<AnimationId>(50), 1.0f,
                           0.0f);
    SetFlagsByte(gateDie, 0x01);
    Put<uint64>(ped.b, 0x28, 1);
    assert(!gateDie.ProcessPed(p));
    assert(g_log.empty() && !gateDie.m_bSentDeathEvent);
    assert(Get<uint64>(ped.b, 0x58C) & kPending);

    // Gate bypass via 0x64 bit 8.
    ResetCounts();
    Put<int32>(ped.b, 0x64, 0x100);
    assert(!gateDie.ProcessPed(p));
    assert(g_log == "EGe" && gateDie.m_bSentDeathEvent);
    assert(!(Get<uint64>(ped.b, 0x58C) & kPending));

    // Gate with ground physical: bit 2 of its 0x64 byte clear
    // blocks (non-player), set sends; IsPlayer sends too.
    MakePed(ped);
    ResetCounts();
    CTaskSimpleDie groundDie(static_cast<AssocGroupId>(3),
                             static_cast<AnimationId>(50), 1.0f,
                             0.0f);
    SetFlagsByte(groundDie, 0x01);
    Put<uint64>(ped.b, 0x28, 1);
    Put<uint64>(ped.b, 0x584, 1);
    Raw ground;
    Put<void*>(ped.b, 0x6D8, ground.b);
    assert(!groundDie.ProcessPed(p));
    assert(g_log.empty() && g_isPlayerCalls == 1);
    assert(Get<uint64>(ped.b, 0x58C) & kPending);
    Put<uint8>(ground.b, 0x64, 4);
    ResetCounts();
    assert(!groundDie.ProcessPed(p));
    assert(g_log == "EGe" && groundDie.m_bSentDeathEvent);

    MakePed(ped);
    ResetCounts();
    g_isPlayer = true;
    CTaskSimpleDie playerDie(static_cast<AssocGroupId>(3),
                             static_cast<AnimationId>(50), 1.0f,
                             0.0f);
    SetFlagsByte(playerDie, 0x01);
    Put<uint64>(ped.b, 0x28, 1);
    Put<uint64>(ped.b, 0x584, 1);
    Put<void*>(ped.b, 0x6D8, ground.b);
    Put<uint8>(ground.b, 0x64, 0);
    assert(!playerDie.ProcessPed(p));
    assert(g_log == "EGe" && playerDie.m_bSentDeathEvent);

    // No ground physical: sends without asking IsPlayer.
    MakePed(ped);
    ResetCounts();
    CTaskSimpleDie airDie(static_cast<AssocGroupId>(3),
                          static_cast<AnimationId>(50), 1.0f,
                          0.0f);
    SetFlagsByte(airDie, 0x01);
    Put<uint64>(ped.b, 0x28, 1);
    Put<uint64>(ped.b, 0x584, 1);
    assert(!airDie.ProcessPed(p));
    assert(g_log == "EGe" && g_isPlayerCalls == 0);

    std::printf("test_task_simple_die OK\n");
    return 0;
}
