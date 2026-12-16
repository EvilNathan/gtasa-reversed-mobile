// Host tests for CTaskAllocatorAttack
// (source/game/Task/TaskAllocatorAttack.cpp). Recording fakes
// for every external; stubs for already-reversed symbols are
// weak (attribute in front, out-of-line), the not-yet-reversed
// base/KillOnFoot symbols are strong inert fakes living only
// here. No libc/libm/std::/new/delete or vtable/typeinfo stubs
// (the KillOnFoot vtable is a weak extern in the .cpp and stays
// null here; built -fno-rtti like the locked target).
// Reversed != verified: these tests pin the behaviour read from
// the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <new>

#include "game/Task/TaskAllocatorAttack.h"

namespace {
struct Raw {
    alignas(8) char b[0x1000];
    Raw() { std::memset(b, 0, sizeof(b)); }
};
template <typename T>
void Put(void* p, int offset, T value) {
    std::memcpy(static_cast<char*>(p) + offset, &value, sizeof(T));
}

Raw g_target, g_originator, g_intel, g_members[8];
CPed* Target() { return reinterpret_cast<CPed*>(g_target.b); }
CPed* Originator() {
    return reinterpret_cast<CPed*>(g_originator.b);
}
CPedGroupIntelligence* Intel() {
    return reinterpret_cast<CPedGroupIntelligence*>(g_intel.b);
}
void SetWeaponSlot(Raw& ped, int8 slot) {
    Put<int8>(ped.b, 0x8DC, slot);
}
const void* WeaponOf(Raw& ped, int8 slot) {
    return ped.b + 0x730 + slot * 0x20;
}

int g_registerCalls = 0, g_cleanupCalls = 0;
void* g_registerLog[8];
void** g_registerRefLog[8];
void* g_cleanupLog[8];
void* g_memberLog[8] = {};
int g_getMemberCalls = 0;
int g_getMemberIndexLog[16];
const void* g_meleeWeapons[8] = {};
int g_meleeCalls = 0;
int g_killCalls = 0;
void* g_killTarget = nullptr;
int32 g_killGroup = -99;
void* g_killIntel = nullptr;
int g_baseDtorCalls = 0, g_isFinishedCalls = 0, g_abortCalls = 0;
int g_operatorDeleteCalls = 0;
void* g_operatorDeletePtr = nullptr;

void Reset() {
    g_registerCalls = g_cleanupCalls = 0;
    g_getMemberCalls = g_meleeCalls = g_killCalls = 0;
    for (auto& m : g_memberLog) m = nullptr;
    for (auto& w : g_meleeWeapons) w = nullptr;
}
using Self = CTaskAllocatorAttack;
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
alignas(8) unsigned char pedGroups[8 * 0x4A0]
    asm("_ZN10CPedGroups9ms_groupsE");
uint32 timeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 10000;
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubRegister(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void* entity, void** ref) {
    g_registerLog[g_registerCalls] = entity;
    g_registerRefLog[g_registerCalls] = ref;
    ++g_registerCalls;
}
__attribute__((weak)) void StubCleanup(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanup(void* entity, void** ref) {
    (void)ref;
    g_cleanupLog[g_cleanupCalls++] = entity;
}
__attribute__((weak)) void* StubGetMember(const void* membership,
                                           int32 index)
    asm("_ZNK19CPedGroupMembership9GetMemberEi");
__attribute__((weak)) void* StubGetMember(const void* membership,
                                           int32 index) {
    // membership must be &ms_groups[2] + 0x10 in these tests
    assert(membership == pedGroups + 2 * 0x4A0 + 0x10);
    g_getMemberIndexLog[g_getMemberCalls++] = index;
    return g_memberLog[index];
}
__attribute__((weak)) bool StubIsTypeMelee(const void* weapon)
    asm("_ZNK7CWeapon11IsTypeMeleeEv");
__attribute__((weak)) bool StubIsTypeMelee(const void* weapon) {
    ++g_meleeCalls;
    for (const void* w : g_meleeWeapons)
        if (w == weapon)
            return true;
    return false;
}
} // extern "C"

// --- strong inert fakes (not yet reversed) ----------------------
extern "C" {
void FakeKillAllocate(void* self, void* intel)
    asm("_ZN24CTaskAllocatorKillOnFoot13AllocateTasks"
        "EP21CPedGroupIntelligence");
void FakeKillAllocate(void* self, void* intel) {
    ++g_killCalls;
    std::memcpy(&g_killTarget, static_cast<char*>(self) + 0x8, 8);
    std::memcpy(&g_killGroup, static_cast<char*>(self) + 0x10, 4);
    g_killIntel = intel;
}
void FakeBaseDtor(void* self) asm("_ZN14CTaskAllocatorD2Ev");
void FakeBaseDtor(void*) { ++g_baseDtorCalls; }
bool FakeIsFinished(void* self, void* intel)
    asm("_ZN14CTaskAllocator10IsFinishedEP21CPedGroupIntelligence");
bool FakeIsFinished(void*, void*) {
    ++g_isFinishedCalls;
    return false;
}
void FakeAbort(void* self) asm("_ZN14CTaskAllocator5AbortEv");
void FakeAbort(void*) { ++g_abortCalls; }
void FakeOperatorDelete(void* ptr) asm("_ZN14CTaskAllocatordlEPv");
void FakeOperatorDelete(void* ptr) {
    ++g_operatorDeleteCalls;
    g_operatorDeletePtr = ptr;
}
} // extern "C"

int main() {
    // ctor: fields, timer zeroed, padding untouched, register
    // order target then originator with member addresses.
    Reset();
    alignas(8) unsigned char buf[sizeof(Self)];
    std::memset(buf, 0xAB, sizeof(buf));
    Self* a = new (buf) Self(Target(), 2, Originator());
    assert(a->m_pTarget == Target());
    assert(a->m_GroupTargetID == 2);
    assert(a->m_pOriginator == Originator());
    assert(a->GetTarget() == Target());
    assert(a->m_NextUpdateTimer.m_iStartTime == 0);
    assert(a->m_NextUpdateTimer.m_iDuration == 0);
    assert(a->m_NextUpdateTimer.m_bIsActive == 0);
    assert(a->m_NextUpdateTimer.m_bIsStopped == 0);
    assert(buf[0x14] == 0xAB && buf[0x2A] == 0xAB); // padding quirk
    assert(g_registerCalls == 2);
    assert(g_registerLog[0] == g_target.b);
    assert(g_registerRefLog[0] ==
           reinterpret_cast<void**>(&a->m_pTarget));
    assert(g_registerLog[1] == g_originator.b);
    assert(g_registerRefLog[1] ==
           reinterpret_cast<void**>(&a->m_pOriginator));
    assert(a->GetType() == 1);

    // TargetIsArmed, group: empty slots skipped, melee member
    // scanned (GetMember twice), first non-melee returns 1 early.
    Reset();
    SetWeaponSlot(g_members[1], 1);
    SetWeaponSlot(g_members[3], 0);
    g_memberLog[1] = g_members[1].b;
    g_memberLog[3] = g_members[3].b;
    g_meleeWeapons[0] = WeaponOf(g_members[1], 1);
    assert(a->TargetIsArmed() == 1);
    assert(g_getMemberCalls == 6); // 0, 1,1, 2, 3,3 (early exit)
    assert(g_meleeCalls == 2);
    // all melee/empty -> 0, full 8-slot scan
    Reset();
    g_memberLog[1] = g_members[1].b;
    g_meleeWeapons[0] = WeaponOf(g_members[1], 1);
    assert(a->TargetIsArmed() == 0);
    assert(g_getMemberCalls == 9); // 8 slots + double call on 1

    // ProcessGroup inactive: allocates, timer = now+3000 active,
    // stopped flag left as-is (quirk), stack KillOnFoot fields,
    // register+cleanup around it, returns this.
    Reset();
    a->m_NextUpdateTimer.m_bIsStopped = 1;
    timeInMilliseconds = 10000;
    assert(a->ProcessGroup(Intel()) == a);
    assert(g_killCalls == 1 && g_killTarget == g_target.b);
    assert(g_killGroup == 2 && g_killIntel == g_intel.b);
    assert(g_registerCalls == 1 && g_cleanupCalls == 1);
    assert(a->m_NextUpdateTimer.m_iStartTime == 10000);
    assert(a->m_NextUpdateTimer.m_iDuration == 3000);
    assert(a->m_NextUpdateTimer.m_bIsActive == 1);
    assert(a->m_NextUpdateTimer.m_bIsStopped == 1); // quirk

    // active, not expired: no allocation. (stopped cleared here
    // to isolate; stopped case below)
    Reset();
    a->m_NextUpdateTimer.m_bIsStopped = 0;
    timeInMilliseconds = 12999;
    assert(a->ProcessGroup(Intel()) == a);
    assert(g_killCalls == 0);
    // expiry boundary: start+duration == now allocates
    timeInMilliseconds = 13000;
    assert(a->ProcessGroup(Intel()) == a);
    assert(g_killCalls == 1);
    assert(a->m_NextUpdateTimer.m_iStartTime == 13000);

    // active + stopped: clears stopped, restarts start at now,
    // does not allocate while duration positive (quirk)
    Reset();
    a->m_NextUpdateTimer.m_bIsStopped = 1;
    timeInMilliseconds = 20000;
    assert(a->ProcessGroup(Intel()) == a);
    assert(g_killCalls == 0);
    assert(a->m_NextUpdateTimer.m_bIsStopped == 0);
    assert(a->m_NextUpdateTimer.m_iStartTime == 20000);
    // ...but with duration 0 the restarted timer is expired
    a->m_NextUpdateTimer.m_bIsStopped = 1;
    a->m_NextUpdateTimer.m_iDuration = 0;
    assert(a->ProcessGroup(Intel()) == a);
    assert(g_killCalls == 1);
    assert(a->m_NextUpdateTimer.m_iDuration == 3000);

    // AllocateTasks: unconditional even when timer unexpired
    Reset();
    timeInMilliseconds = 21000;
    a->AllocateTasks(Intel());
    assert(g_killCalls == 1);
    assert(a->m_NextUpdateTimer.m_iStartTime == 21000);

    // dtor: cleanup target then originator, base dtor runs
    Reset();
    const int baseBefore = g_baseDtorCalls;
    a->~Self();
    assert(g_cleanupCalls == 2);
    assert(g_cleanupLog[0] == g_target.b);
    assert(g_cleanupLog[1] == g_originator.b);
    assert(g_baseDtorCalls == baseBefore + 1);

    // null peds: no register/cleanup; single-target armed check
    Reset();
    Self* b = new (buf) Self(nullptr, -1, nullptr);
    assert(g_registerCalls == 0);
    b->m_pTarget = Target();
    SetWeaponSlot(g_target, 2);
    assert(b->TargetIsArmed() == 1); // non-melee
    g_meleeWeapons[0] = WeaponOf(g_target, 2);
    assert(b->TargetIsArmed() == 0); // melee
    b->m_pTarget = nullptr;
    b->~Self();
    assert(g_cleanupCalls == 0);

    // delete: D0 = dtor + CTaskAllocator::operator delete
    Reset();
    Self* c = new (buf) Self(Target(), 0, nullptr);
    const int delBefore = g_operatorDeleteCalls;
    delete c;
    assert(g_cleanupCalls == 1);
    assert(g_operatorDeleteCalls == delBefore + 1);
    assert(g_operatorDeletePtr == buf);

    std::printf("test_task_allocator_attack OK\n");
    return 0;
}
