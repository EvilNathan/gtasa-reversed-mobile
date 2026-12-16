// Host tests for CPedList (source/game/Task/PedList.cpp).
// Weak recording fakes for the already-reversed externals
// (attribute in front of the definition). No
// libc/libm/std:: stubs. Reversed != verified.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <unordered_map>

#include "game/Core/Pools.h"
#include "game/Task/PedList.h"

CPedPool* CPools::ms_pPedPool;

namespace {

struct Raw {
    alignas(16) char b[0x900];
    Raw() { std::memset(b, 0, sizeof(b)); }
};
template <typename T>
void Put(void* p, int offset, T value) {
    std::memcpy(static_cast<char*>(p) + offset, &value,
                sizeof(T));
}
CPed* AsPed(Raw& r) { return reinterpret_cast<CPed*>(r.b); }

CPed* g_members[7];
int g_getMemberCalls;
std::unordered_map<void*, void*> g_inCar;   // intel -> vehicle
std::unordered_map<void*, void*> g_task;    // intel -> task
std::unordered_map<const void*, bool> g_melee;
int g_findTaskType;

void ResetFakes() {
    std::memset(g_members, 0, sizeof(g_members));
    g_getMemberCalls = 0;
    g_inCar.clear();
    g_task.clear();
    g_melee.clear();
    g_findTaskType = -1;
}

} // namespace

// Weak fakes for reversed externals (strong definitions in
// the real TUs win when linked together).
__attribute__((weak)) void* FakeGetMember(const void*, int32 i)
    asm("_ZNK19CPedGroupMembership9GetMemberEi");
__attribute__((weak)) void* FakeGetMember(const void*, int32 i) {
    ++g_getMemberCalls;
    return g_members[i];
}
__attribute__((weak)) void* FakeIsInCar(void* intel)
    asm("_ZN16CPedIntelligence21IsInACarOrEnteringOneEv");
__attribute__((weak)) void* FakeIsInCar(void* intel) {
    auto it = g_inCar.find(intel);
    return it == g_inCar.end() ? nullptr : it->second;
}
__attribute__((weak)) void* FakeFindTask(const void* intel,
                                         int32 type)
    asm("_ZNK16CPedIntelligence14FindTaskByTypeEi");
__attribute__((weak)) void* FakeFindTask(const void* intel,
                                         int32 type) {
    g_findTaskType = type;
    auto it = g_task.find(const_cast<void*>(intel));
    return it == g_task.end() ? nullptr : it->second;
}
__attribute__((weak)) bool FakeIsMelee(const void* weapon)
    asm("_ZNK7CWeapon11IsTypeMeleeEv");
__attribute__((weak)) bool FakeIsMelee(const void* weapon) {
    auto it = g_melee.find(weapon);
    return it != g_melee.end() && it->second;
}

namespace {

void SetIntel(Raw& ped, Raw& intel) {
    Put<void*>(ped.b, 0x538, intel.b);
}
void SetWeapon(Raw& ped, int8 slot, bool melee) {
    Put<int8>(ped.b, 0x8DC, slot);
    g_melee[ped.b + 0x730 + slot * 0x20] = melee;
}

void TestEmptyAddFill() {
    Raw a, b, c;
    CPedList list;
    list.m_nMembers = 3;
    list.m_aMembers[0] = AsPed(a);
    list.m_aMembers[2] = AsPed(c);
    list.FillUpHoles();
    // Quirk: count NOT updated by FillUpHoles.
    assert(list.m_nMembers == 3);
    assert(list.m_aMembers[0] == AsPed(a));
    assert(list.m_aMembers[1] == AsPed(c));
    assert(list.m_aMembers[2] == nullptr);
    list.Empty();
    assert(list.m_nMembers == 0);
    for (CPed* p : list.m_aMembers) assert(p == nullptr);
    // AddMember cap: 30 fit, 31st dropped.
    for (int i = 0; i < 31; ++i) list.AddMember(AsPed(b));
    assert(list.m_nMembers == 30);
    assert(list.m_aMembers[29] == AsPed(b));
}

void TestBuildFromGroup() {
    ResetFakes();
    Raw p0, p1, p2, i0, i1, i2, car;
    g_members[0] = AsPed(p0);
    g_members[2] = AsPed(p1);
    g_members[6] = AsPed(p2);
    CPedList list;
    list.m_aMembers[5] = AsPed(p0); // stale, must be zeroed
    list.BuildListFromGroup_NoLeader(nullptr);
    assert(list.m_nMembers == 3);
    assert(list.m_aMembers[0] == AsPed(p0));
    assert(list.m_aMembers[1] == AsPed(p1));
    assert(list.m_aMembers[2] == AsPed(p2));
    assert(list.m_aMembers[3] == nullptr);
    assert(list.m_aMembers[5] == nullptr);
    // Double GetMember per present slot: 7 checks + 3 fetches.
    assert(g_getMemberCalls == 10);

    ResetFakes();
    SetIntel(p0, i0);
    SetIntel(p1, i1);
    SetIntel(p2, i2);
    g_members[0] = AsPed(p0);
    g_members[1] = AsPed(p1); // in car: excluded
    g_members[2] = AsPed(p2);
    g_inCar[i1.b] = car.b;
    list.BuildListFromGroup_NotInCar_NoLeader(nullptr);
    assert(list.m_nMembers == 2);
    assert(list.m_aMembers[0] == AsPed(p0));
    assert(list.m_aMembers[1] == AsPed(p2));
    assert(list.m_aMembers[2] == nullptr);
}

void TestBuildOfPedType() {
    ResetFakes();
    alignas(16) static char storage[4 * 0x9C8];
    std::memset(storage, 0, sizeof(storage));
    uint8 flags[4] = {0, 0x80, 0, 0}; // slot1 free
    const int types[4] = {5, 5, 7, 5};
    for (int i = 0; i < 4; ++i)
        Put<int32>(storage + i * 0x9C8, 0x720, types[i]);
    CPedPool pool{};
    pool.m_aStorage =
        reinterpret_cast<CCopPed*>(storage);
    pool.m_aFlags = flags;
    pool.m_nSize = 4;
    CPools::ms_pPedPool = &pool;
    CPedList list;
    list.BuildListOfPedsOfPedType(5);
    // Reverse scan: slot3 then slot0 (slot1 free, slot2 type7).
    assert(list.m_nMembers == 2);
    assert(list.m_aMembers[0] ==
           reinterpret_cast<CPed*>(storage + 3 * 0x9C8));
    assert(list.m_aMembers[1] ==
           reinterpret_cast<CPed*>(storage));
    assert(list.m_aMembers[2] == nullptr);
    pool.m_nSize = 0;
    list.BuildListOfPedsOfPedType(5);
    assert(list.m_nMembers == 0);
    assert(list.m_aMembers[0] == nullptr);
}

void TestRemoveDontListen() {
    Raw a, b, c;
    Put<uint8>(b.b, 0x58C, 0x20); // doesnt-listen bit
    Put<uint8>(c.b, 0x58C, 0xDF); // other bits only
    CPedList list;
    list.AddMember(AsPed(a));
    list.AddMember(AsPed(b));
    list.AddMember(AsPed(c));
    list.RemovePedsThatDontListenToPlayer();
    assert(list.m_nMembers == 2);
    assert(list.m_aMembers[0] == AsPed(a));
    assert(list.m_aMembers[1] == AsPed(c));
    assert(list.m_aMembers[2] == nullptr);
}

void TestRemoveAttacking() {
    ResetFakes();
    Raw atk, other, idle, ia, io, ii, taskA, taskO, tgt5, tgt9;
    SetIntel(atk, ia);
    SetIntel(other, io);
    SetIntel(idle, ii);
    Put<int32>(tgt5.b, 0x720, 5);
    Put<int32>(tgt9.b, 0x720, 9);
    Put<void*>(taskA.b, 0x20, tgt5.b);
    Put<void*>(taskO.b, 0x20, tgt9.b);
    g_task[ia.b] = taskA.b;
    g_task[io.b] = taskO.b; // idle: no task
    CPedList list;
    list.AddMember(AsPed(atk));
    list.AddMember(AsPed(other));
    list.AddMember(AsPed(idle));
    list.RemovePedsAttackingPedType(5);
    assert(g_findTaskType == 1000);
    // Quirk: only the ped attacking type 5 is KEPT.
    assert(list.m_nMembers == 1);
    assert(list.m_aMembers[0] == AsPed(atk));
    assert(list.m_aMembers[1] == nullptr);
}

void TestExtractGuns() {
    ResetFakes();
    Raw melee, gun1, gun2, gun3;
    SetWeapon(melee, 1, true);
    SetWeapon(gun1, 2, false);
    SetWeapon(gun2, 0, false);
    SetWeapon(gun3, 3, false);
    CPedList source, dest;
    source.AddMember(AsPed(melee));
    source.AddMember(AsPed(gun1));
    source.AddMember(AsPed(gun2));
    dest.ExtractPedsWithGuns(source);
    // Shrinking bound: after gun1 is removed n=2 and i=2
    // stops the scan, so gun2 is never examined.
    assert(dest.m_nMembers == 1);
    assert(dest.m_aMembers[0] == AsPed(gun1));
    assert(source.m_nMembers == 2);
    assert(source.m_aMembers[0] == AsPed(melee));
    assert(source.m_aMembers[1] == AsPed(gun2));

    // Quirk: shrinking loop bound stops early — 3 gun peds,
    // only 2 extracted, third stays in source.
    CPedList src2, dst2;
    src2.AddMember(AsPed(gun1));
    src2.AddMember(AsPed(gun2));
    src2.AddMember(AsPed(gun3));
    dst2.ExtractPedsWithGuns(src2);
    assert(dst2.m_nMembers == 2);
    assert(src2.m_nMembers == 1);
    assert(src2.m_aMembers[0] == AsPed(gun3));
    assert(src2.m_aMembers[1] == nullptr);
}

} // namespace

int main() {
    TestEmptyAddFill();
    TestBuildFromGroup();
    TestBuildOfPedType();
    TestRemoveDontListen();
    TestRemoveAttacking();
    TestExtractGuns();
    std::printf("test_ped_list OK\n");
    return 0;
}
