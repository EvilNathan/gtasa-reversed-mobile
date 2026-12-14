// Host tests for CTaskSimpleCarGetOut
// (source/game/Task/TaskSimpleCarGetOut.cpp). Recording fakes
// for every external; stubs for already-reversed symbols are
// weak (attribute in front), the rest are strong and live
// only here (base CTaskSimple/CTask stubs must beat the weak
// inert ones in tests/collision_stubs.cpp). No
// libc/libm/std:: stubs; the base-class typeinfo is provided
// like the other task tests. Reversed != verified: these
// tests pin the behaviour read from the disassembly, not
// device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskSimpleCarGetOut.h"

extern "C" {
// Strong: not defined by any reversed TU yet.
char vehicleAnimGroupsStorage[0x94 * 256]
    asm("_ZN21CVehicleAnimGroupData19m_vehicleAnimGroupsE");
// Weak: already reversed (CCheat data).
__attribute__((weak)) uint8 cheatsStorage[256]
    asm("_ZN6CCheat15m_aCheatsActiveE");
}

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

Raw g_vehicle, g_ped, g_handling, g_anim, g_utility, g_clump,
    g_matrix;
void* g_vtable[40];
std::vector<std::size_t> g_allocSizes;
int g_deleteCalls = 0;
int g_baseCtorCalls = 0, g_baseDtorCalls = 0;
int g_registerCalls = 0, g_cleanupCalls = 0;
void* g_registerVehicle = nullptr;
void** g_registerRef = nullptr;
int g_setFinishCalls = 0;
void* g_finishAnim = nullptr;
void* g_finishCallback = nullptr;
void* g_finishData = nullptr;
int g_getGroupCalls = 0;
const void* g_groupPtr = nullptr;
int32 g_groupAnimId = -99;
int32 g_groupResult = 77;
int g_blendCalls = 0;
void* g_blendClump = nullptr;
int32 g_blendGroup = -99, g_blendAnimId = -99;
float g_blendDelta = 0.0f;
void* g_blendResult = nullptr;
int g_utilityCalls = 0;
void* g_utilitySelf = nullptr;
void* g_utilityPed = nullptr;
void* g_utilityVehicle = nullptr;
void* g_utilityAnim = nullptr;
int g_isPlayerCalls = 0;
bool g_isPlayerResult = false;
int g_replaceWeaponCalls = 0;
int g_setPedPosCalls = 0;
int g_hasDoorCalls = 0;
int32 g_hasDoorArg = -99;
bool g_hasDoorResult = false;
int g_removeSitCalls = 0;
int g_upsideCalls = 0;
bool g_upsideResult = false;
int g_openDoorCalls = 0;
void* g_openDoorPed = nullptr;
int32 g_openDoorDoor = -99, g_openDoorGroup = -99,
      g_openDoorAnimId = -99;
float g_openDoorTime = 0.0f;

void FakeOpenDoor(void*, void* ped, int32 door, int32 group,
                  int32 animId, float time) {
    ++g_openDoorCalls;
    g_openDoorPed = ped;
    g_openDoorDoor = door;
    g_openDoorGroup = group;
    g_openDoorAnimId = animId;
    g_openDoorTime = time;
}

void ResetFakes() {
    for (Raw* r : {&g_vehicle, &g_ped, &g_handling, &g_anim,
                   &g_utility, &g_clump, &g_matrix})
        std::memset(r->b, 0, sizeof(r->b));
    std::memset(vehicleAnimGroupsStorage, 0, 0x94 * 256);
    std::memset(cheatsStorage, 0, sizeof(cheatsStorage));
    std::memset(g_vtable, 0, sizeof(g_vtable));
    g_vtable[29] = reinterpret_cast<void*>(&FakeOpenDoor);
    Put<void*>(g_vehicle.b, 0, g_vtable);
    Put<void*>(g_vehicle.b, 0x18, g_matrix.b);
    Put<void*>(g_vehicle.b, 0x4A8, g_handling.b);
    Put<void*>(g_ped.b, 0x20, g_clump.b);
    g_allocSizes.clear();
    g_deleteCalls = 0;
    g_baseCtorCalls = g_baseDtorCalls = 0;
    g_registerCalls = g_cleanupCalls = 0;
    g_registerVehicle = nullptr;
    g_registerRef = nullptr;
    g_setFinishCalls = 0;
    g_finishAnim = g_finishCallback = g_finishData = nullptr;
    g_getGroupCalls = 0;
    g_groupPtr = nullptr;
    g_groupAnimId = -99;
    g_groupResult = 77;
    g_blendCalls = 0;
    g_blendClump = nullptr;
    g_blendGroup = g_blendAnimId = -99;
    g_blendDelta = 0.0f;
    g_blendResult = g_anim.b;
    g_utilityCalls = 0;
    g_utilitySelf = g_utilityPed = g_utilityVehicle = nullptr;
    g_utilityAnim = nullptr;
    g_isPlayerCalls = 0;
    g_isPlayerResult = false;
    g_replaceWeaponCalls = 0;
    g_setPedPosCalls = 0;
    g_hasDoorCalls = 0;
    g_hasDoorArg = -99;
    g_hasDoorResult = false;
    g_removeSitCalls = 0;
    g_upsideCalls = 0;
    g_upsideResult = false;
    g_openDoorCalls = 0;
    g_openDoorPed = nullptr;
    g_openDoorDoor = g_openDoorGroup = g_openDoorAnimId = -99;
    g_openDoorTime = 0.0f;
}
CVehicle* Vehicle() {
    return reinterpret_cast<CVehicle*>(g_vehicle.b);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CTaskUtilityLineUpPedWithCar* Utility() {
    return reinterpret_cast<CTaskUtilityLineUpPedWithCar*>(
        g_utility.b);
}
CAnimBlendAssociation* Anim() {
    return reinterpret_cast<CAnimBlendAssociation*>(g_anim.b);
}
using Self = CTaskSimpleCarGetOut;
} // namespace

extern "C" {
// Strong: base not reversed yet, weak inert stubs exist in
// tests/collision_stubs.cpp.
void FakeBaseCtor(void*) asm("_ZN11CTaskSimpleC2Ev");
void FakeBaseCtor(void* self) {
    ++g_baseCtorCalls;
    Put<void*>(self, 8, nullptr); // m_pParent
}
void FakeBaseDtor(void*) asm("_ZN11CTaskSimpleD2Ev");
void FakeBaseDtor(void*) { ++g_baseDtorCalls; }
void* FakeTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* FakeTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    return std::malloc(size);
}
void FakeTaskDelete(void* ptr) asm("_ZN5CTaskdlEPv");
void FakeTaskDelete(void* ptr) {
    ++g_deleteCalls;
    std::free(ptr);
}
// Inherited vtable slots (base not reversed yet).
void* StubGetSubTask(const void*)
    asm("_ZNK11CTaskSimple10GetSubTaskEv");
void* StubGetSubTask(const void*) { return nullptr; }
bool StubIsSimpleTask(const void*)
    asm("_ZNK11CTaskSimple12IsSimpleTaskEv");
bool StubIsSimpleTask(const void*) { return true; }
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubSerialize(void*) asm("_ZN5CTask9SerializeEv");
void StubSerialize(void*) {}
// Strong: not reversed yet.
void FakeDefaultAnimCB(void*, void*)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
void FakeDefaultAnimCB(void*, void*) {}
int32 FakeGetGroup(const void* group, int32 animId)
    asm("_ZN17CVehicleAnimGroup8GetGroupEi");
int32 FakeGetGroup(const void* group, int32 animId) {
    ++g_getGroupCalls;
    g_groupPtr = group;
    g_groupAnimId = animId;
    return g_groupResult;
}
void FakeUtilityProcessPed(void* self, void* ped, void* vehicle,
                           void* anim)
    asm("_ZN28CTaskUtilityLineUpPedWithCar10ProcessPedEP4CPed"
        "P8CVehicleP21CAnimBlendAssociation");
void FakeUtilityProcessPed(void* self, void* ped, void* vehicle,
                           void* anim) {
    ++g_utilityCalls;
    g_utilitySelf = self;
    g_utilityPed = ped;
    g_utilityVehicle = vehicle;
    g_utilityAnim = anim;
}
bool FakeIsCarUpsideDown(void*, const void*)
    asm("_ZN19CUpsideDownCarCheck15IsCarUpsideDownEPK8CVehicle");
bool FakeIsCarUpsideDown(void*, const void*) {
    ++g_upsideCalls;
    return g_upsideResult;
}

// Weak: already reversed.
__attribute__((weak)) void FakeRegisterReference(void* vehicle,
                                                 void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void FakeRegisterReference(void* vehicle,
                                                 void** ref) {
    ++g_registerCalls;
    g_registerVehicle = vehicle;
    g_registerRef = ref;
}
__attribute__((weak)) void FakeCleanUpOldReference(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void FakeCleanUpOldReference(void*, void**) {
    ++g_cleanupCalls;
}
__attribute__((weak)) void FakeSetFinishCallback(void* anim,
                                                 void* callback,
                                                 void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_PvES1_");
__attribute__((weak)) void FakeSetFinishCallback(void* anim,
                                                 void* callback,
                                                 void* data) {
    ++g_setFinishCalls;
    g_finishAnim = anim;
    g_finishCallback = callback;
    g_finishData = data;
}
__attribute__((weak)) void* FakeBlendAnimation(void* clump,
                                               int32 group,
                                               int32 animId,
                                               float blendDelta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId"
        "11AnimationIdf");
__attribute__((weak)) void* FakeBlendAnimation(void* clump,
                                               int32 group,
                                               int32 animId,
                                               float blendDelta) {
    ++g_blendCalls;
    g_blendClump = clump;
    g_blendGroup = group;
    g_blendAnimId = animId;
    g_blendDelta = blendDelta;
    return g_blendResult;
}
__attribute__((weak)) bool FakeIsPlayer(const void*)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) bool FakeIsPlayer(const void*) {
    ++g_isPlayerCalls;
    return g_isPlayerResult;
}
__attribute__((weak)) void FakeReplaceWeapon(void*)
    asm("_ZN4CPed31ReplaceWeaponWhenExitingVehicleEv");
__attribute__((weak)) void FakeReplaceWeapon(void*) {
    ++g_replaceWeaponCalls;
}
__attribute__((weak)) void FakeSetPedPositionInCar(void*)
    asm("_ZN4CPed19SetPedPositionInCarEv");
__attribute__((weak)) void FakeSetPedPositionInCar(void*) {
    ++g_setPedPosCalls;
}
__attribute__((weak)) bool FakeCarHasDoorToOpen(const void*,
                                                int32 door)
    asm("_ZN13CCarEnterExit16CarHasDoorToOpenERK8CVehiclei");
__attribute__((weak)) bool FakeCarHasDoorToOpen(const void*,
                                                int32 door) {
    ++g_hasDoorCalls;
    g_hasDoorArg = door;
    return g_hasDoorResult;
}
__attribute__((weak)) void FakeRemoveCarSitAnim(const void*)
    asm("_ZN13CCarEnterExit16RemoveCarSitAnimERK4CPed");
__attribute__((weak)) void FakeRemoveCarSitAnim(const void*) {
    ++g_removeSitCalls;
}
} // extern "C"

// Base typeinfo, like the other task tests.
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");

int main() {
    // Ctor / GetTaskType / Clone / dtor.
    ResetFakes();
    {
        Self task(Vehicle(), 9, Utility());
        assert(g_baseCtorCalls == 1);
        assert(!task.m_bIsFinished);
        assert(!task.m_bHasDoorToOpen);
        assert(task.m_pAnim == nullptr);
        assert(!task.m_bIsUpsideDown);
        assert(task.m_pTargetVehicle == Vehicle());
        assert(task.m_iTargetDoor == 9);
        assert(task.m_pUtility == Utility());
        assert(g_registerCalls == 1);
        assert(g_registerVehicle == g_vehicle.b);
        assert(g_registerRef ==
               reinterpret_cast<void**>(&task.m_pTargetVehicle));
        assert(task.GetTaskType() == 813);

        task.m_bIsFinished = true;
        task.m_bHasDoorToOpen = true;
        task.m_bIsUpsideDown = true;
        task.m_pAnim = Anim();
        CTask* clone = task.Clone();
        assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x40);
        Self* c = static_cast<Self*>(clone);
        assert(!c->m_bIsFinished); // not copied (quirk)
        assert(!c->m_bHasDoorToOpen);
        assert(!c->m_bIsUpsideDown);
        assert(c->m_pAnim == nullptr);
        assert(c->m_pTargetVehicle == Vehicle());
        assert(c->m_iTargetDoor == 9);
        assert(c->m_pUtility == Utility());
        assert(g_registerCalls == 2);
        delete clone;
        assert(g_deleteCalls == 1);
        assert(g_cleanupCalls == 1); // clone had no anim
        assert(g_setFinishCalls == 0);
        task.m_pAnim = nullptr;
    }
    assert(g_cleanupCalls == 2);
    assert(g_baseDtorCalls >= 1);

    // Dtor with anim: default callback armed.
    ResetFakes();
    {
        Self task(Vehicle(), 8, Utility());
        task.m_pAnim = Anim();
    }
    assert(g_cleanupCalls == 1);
    assert(g_setFinishCalls == 1);
    assert(g_finishAnim == g_anim.b);
    assert(g_finishCallback ==
           reinterpret_cast<void*>(&FakeDefaultAnimCB));
    assert(g_finishData == nullptr);

    // Null vehicle: no register/cleanup, ProcessPed true
    // without finishing; MakeAbortable true only at
    // priority 2, killing the anim.
    ResetFakes();
    {
        Self task(nullptr, 8, nullptr);
        assert(g_registerCalls == 0);
        assert(task.ProcessPed(Ped()));
        assert(!task.m_bIsFinished);
        assert(task.MakeAbortable(Ped(), 2, nullptr));
        task.m_pAnim = Anim();
        Put<float>(g_anim.b, 0x34, 0.5f);
        assert(!task.MakeAbortable(Ped(), 1, nullptr));
        assert(!task.MakeAbortable(Ped(), 3, nullptr));
        assert(Get<float>(g_anim.b, 0x34) == 0.5f);
        assert(task.MakeAbortable(Ped(), 2, nullptr));
        assert(Get<float>(g_anim.b, 0x34) == -1000.0f);
        task.m_pAnim = nullptr;
    }
    assert(g_cleanupCalls == 0);

    // StartAnim normal door table (vehicle+0x734 nonzero:
    // cached upside-down false trusted, no recompute), group
    // pointer from the handling byte, blend delta 1000.0f.
    ResetFakes();
    Put<uint8>(g_handling.b, 0xDE, 3);
    Put<int32>(g_vehicle.b, 0x734, 1);
    {
        const struct {
            int32 door, animId;
        } cases[] = {{8, 374}, {9, 376}, {10, 373}, {11, 375},
                     {12, 375}, {0, 375}, {-1, 375}};
        for (auto c : cases) {
            Self task(Vehicle(), c.door, Utility());
            task.StartAnim(Ped());
            assert(g_removeSitCalls >= 1);
            assert(g_groupAnimId == c.animId);
            assert(g_groupPtr ==
                   vehicleAnimGroupsStorage + 3 * 0x94);
            assert(g_blendClump == g_clump.b);
            assert(g_blendGroup == 77);
            assert(g_blendAnimId == c.animId);
            assert(g_blendDelta == 1000.0f);
            assert(task.m_pAnim == Anim());
            assert(g_finishAnim == g_anim.b);
            assert(g_finishCallback == reinterpret_cast<void*>(
                                           &Self::FinishAnimCarGetOutCB));
            assert(g_finishData == &task);
            task.m_pAnim = nullptr;
        }
        assert(g_upsideCalls == 0);
    }

    // StartAnim upside down: recomputed when vehicle+0x734
    // is 0; anim 108 for doors 10/11, 109 otherwise, group 0,
    // GetGroup not called. Validation failure clears the flag
    // and falls back to the normal anim.
    ResetFakes();
    g_upsideResult = true;
    {
        Self task(Vehicle(), 10, Utility());
        Put<float>(g_matrix.b, 0x08, 0.0f); // >= -0.5: valid
        task.StartAnim(Ped());
        assert(g_upsideCalls == 1);
        assert(task.m_bIsUpsideDown);
        assert(g_blendAnimId == 108);
        assert(g_blendGroup == 0);
        assert(g_getGroupCalls == 0);
        task.m_pAnim = nullptr;

        task.m_iTargetDoor = 8;
        Put<float>(g_matrix.b, 0x08, 0.5f); // <= 0.5: valid
        task.StartAnim(Ped());
        assert(g_blendAnimId == 109);
        assert(g_blendGroup == 0);
        task.m_pAnim = nullptr;

        Put<float>(g_matrix.b, 0x08, 0.75f); // invalid now
        task.StartAnim(Ped());
        assert(!task.m_bIsUpsideDown); // cleared (quirk)
        assert(g_blendAnimId == 374);
        assert(g_blendGroup == 77);
        task.m_pAnim = nullptr;

        // Door 11 with up < -0.5: invalid, normal 375.
        task.m_iTargetDoor = 11;
        Put<float>(g_matrix.b, 0x08, -0.75f);
        task.StartAnim(Ped());
        assert(!task.m_bIsUpsideDown);
        assert(g_blendAnimId == 375);
        task.m_pAnim = nullptr;
    }

    // ComputeAnimID: normal table incl. door 11 -> 375;
    // out-of-range door leaves animId untouched and feeds it
    // to GetGroup; upside-down table; upside-down
    // out-of-range writes only assocGroup 0 (quirk).
    ResetFakes();
    Put<int32>(g_vehicle.b, 0x734, 1); // trust cached flag
    {
        const struct {
            int32 door, animId;
        } cases[] = {{8, 374}, {9, 376}, {10, 373}, {11, 375}};
        for (auto c : cases) {
            Self task(Vehicle(), c.door, Utility());
            int32 group = -1, animId = -1;
            task.ComputeAnimID(group, animId);
            assert(animId == c.animId);
            assert(group == 77);
            assert(g_groupAnimId == c.animId);
        }
        Self task(Vehicle(), 18, Utility());
        int32 group = -1, animId = 555;
        task.ComputeAnimID(group, animId);
        assert(animId == 555); // untouched (quirk)
        assert(g_groupAnimId == 555);
        assert(group == 77);

        task.m_bIsUpsideDown = true;
        Put<float>(g_matrix.b, 0x08, 0.0f);
        const struct {
            int32 door, animId;
        } up[] = {{8, 109}, {9, 109}, {10, 108}, {11, 108}};
        for (auto c : up) {
            task.m_iTargetDoor = c.door;
            group = -1;
            animId = -1;
            const int calls = g_getGroupCalls;
            task.ComputeAnimID(group, animId);
            assert(animId == c.animId);
            assert(group == 0);
            assert(g_getGroupCalls == calls);
        }
        task.m_iTargetDoor = 18;
        group = -1;
        animId = 555;
        task.ComputeAnimID(group, animId);
        assert(group == 0);
        assert(animId == 555); // untouched (quirk)
    }

    // Finished ProcessPed: flags cleared/set only with cheat
    // byte + player (inverse of the get-in sibling).
    ResetFakes();
    {
        Self task(Vehicle(), 8, Utility());
        task.m_bIsFinished = true;
        Put<uint32>(g_vehicle.b, 0x64, 0x1 | 0x800000 | 0x40000);
        Put<uint64>(g_vehicle.b, 0x568, 0x4);
        assert(task.ProcessPed(Ped()));
        assert(g_isPlayerCalls == 0); // cheat off: short-circuit
        assert(Get<uint32>(g_vehicle.b, 0x64) ==
               (0x1 | 0x800000 | 0x40000));

        cheatsStorage[0x3C] = 1;
        g_isPlayerResult = false;
        assert(task.ProcessPed(Ped()));
        assert(g_isPlayerCalls == 1);
        assert(Get<uint32>(g_vehicle.b, 0x64) ==
               (0x1 | 0x800000 | 0x40000));
        assert(Get<uint64>(g_vehicle.b, 0x568) == 0x4);

        g_isPlayerResult = true;
        assert(task.ProcessPed(Ped()));
        assert(Get<uint32>(g_vehicle.b, 0x64) == 0x1);
        assert(Get<uint64>(g_vehicle.b, 0x568) == (0x4 | 0x200000));
    }

    // Unfinished, no anim: StartAnim + weapon/position calls,
    // m_bHasDoorToOpen cached, false.
    ResetFakes();
    Put<int32>(g_vehicle.b, 0x734, 1);
    g_hasDoorResult = true;
    {
        Self task(Vehicle(), 9, Utility());
        assert(!task.ProcessPed(Ped()));
        assert(g_blendCalls == 1);
        assert(g_blendAnimId == 376);
        assert(g_replaceWeaponCalls == 1);
        assert(g_setPedPosCalls == 1);
        assert(g_hasDoorCalls == 1);
        assert(g_hasDoorArg == 9);
        assert(task.m_bHasDoorToOpen);
        assert(g_openDoorCalls == 0);
        task.m_pAnim = nullptr;
    }

    // Unfinished with anim: ped flag at anim+0x30 == 1.0f;
    // slot 29 only when m_bHasDoorToOpen and not cached
    // upside down; assoc group 0 when recomputed upside down.
    ResetFakes();
    {
        Self task(Vehicle(), 8, Utility());
        task.m_pAnim = Anim();
        Put<float>(g_anim.b, 0x30, 1.0f);
        Put<int16>(g_anim.b, 0x44, 374);
        Put<float>(g_anim.b, 0x38, 0.25f);

        assert(!task.ProcessPed(Ped())); // no door to open
        assert(Get<uint64>(g_ped.b, 0x584) == 0x2000);
        assert(g_openDoorCalls == 0);

        task.m_bHasDoorToOpen = true;
        task.m_bIsUpsideDown = true; // cached: early false
        assert(!task.ProcessPed(Ped()));
        assert(g_openDoorCalls == 0);
        assert(g_upsideCalls == 0); // checked before recompute

        task.m_bIsUpsideDown = false;
        Put<int32>(g_vehicle.b, 0x734, 1); // normal group path
        assert(!task.ProcessPed(Ped()));
        assert(g_openDoorCalls == 1);
        assert(g_openDoorPed == g_ped.b);
        assert(g_openDoorDoor == 8);
        assert(g_openDoorGroup == 77);
        assert(g_openDoorAnimId == 374);
        assert(g_openDoorTime == 0.25f);

        Put<int32>(g_vehicle.b, 0x734, 0); // recompute upside
        g_upsideResult = true;
        Put<float>(g_matrix.b, 0x08, 0.0f);
        assert(!task.ProcessPed(Ped()));
        assert(g_upsideCalls == 1);
        assert(task.m_bIsUpsideDown);
        assert(g_openDoorCalls == 2);
        assert(g_openDoorGroup == 0);

        // anim+0x30 != 1.0f: ped flag untouched.
        Put<uint64>(g_ped.b, 0x584, 0);
        Put<float>(g_anim.b, 0x30, 0.5f);
        task.m_bIsUpsideDown = false;
        Put<int32>(g_vehicle.b, 0x734, 1);
        assert(!task.ProcessPed(Ped()));
        assert(Get<uint64>(g_ped.b, 0x584) == 0);
        task.m_pAnim = nullptr;
    }

    // SetPedPosition: no anim or anim+0x30 == 0 -> ped call;
    // otherwise utility; always true.
    ResetFakes();
    {
        Self task(Vehicle(), 8, Utility());
        assert(task.SetPedPosition(Ped()));
        assert(g_setPedPosCalls == 1);
        assert(g_utilityCalls == 0);

        task.m_pAnim = Anim();
        Put<float>(g_anim.b, 0x30, 0.0f);
        assert(task.SetPedPosition(Ped()));
        assert(g_setPedPosCalls == 2);
        assert(g_utilityCalls == 0);

        Put<float>(g_anim.b, 0x30, 0.5f);
        assert(task.SetPedPosition(Ped()));
        assert(g_setPedPosCalls == 2);
        assert(g_utilityCalls == 1);
        assert(g_utilitySelf == g_utility.b);
        assert(g_utilityPed == g_ped.b);
        assert(g_utilityVehicle == g_vehicle.b);
        assert(g_utilityAnim == g_anim.b);
        task.m_pAnim = nullptr;
    }

    // FinishAnimCarGetOutCB: finished + anim cleared, blend
    // NOT killed (quirk vs get-in sibling).
    ResetFakes();
    {
        Self task(Vehicle(), 8, Utility());
        task.m_pAnim = Anim();
        Put<float>(g_anim.b, 0x34, 0.5f);
        Self::FinishAnimCarGetOutCB(nullptr, &task);
        assert(task.m_bIsFinished);
        assert(task.m_pAnim == nullptr);
        assert(Get<float>(g_anim.b, 0x34) == 0.5f);
        Self::FinishAnimCarGetOutCB(Anim(), &task);
        assert(task.m_bIsFinished);
        assert(task.m_pAnim == nullptr);
    }

    std::printf("test_task_simple_car_get_out: OK\n");
    return 0;
}
