// Host tests for CTaskSimpleCarOpenDoorFromOutside
// (source/game/Task/TaskSimpleCarOpenDoorFromOutside.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front),
// the rest are strong and live only here (base
// CTaskSimple/CTask stubs must beat the weak inert ones in
// tests/collision_stubs.cpp). No libc/libm/std:: stubs; the
// base-class typeinfo is provided like the other task
// tests. Reversed != verified: these tests pin the
// behaviour read from the disassembly, not device
// behaviour.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <vector>

#include "game/Task/TaskSimpleCarOpenDoorFromOutside.h"

extern "C" {
char vehicleAnimGroupsStorage[0x94 * 256]
    asm("_ZN21CVehicleAnimGroupData19m_vehicleAnimGroupsE");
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
bool Near(float a, float b) { return std::fabs(a - b) < 1e-6f; }

Raw g_vehicle, g_ped, g_handling, g_anim, g_utility, g_clump,
    g_driver, g_player;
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
int g_findPlayerCalls = 0;
int32 g_findPlayerArg = 99;
bool g_isPlayerResult = false;
int g_processOpenCalls = 0;
void* g_processOpenVehicle = nullptr;
void* g_processOpenPed = nullptr;
int32 g_processOpenDoor = -99, g_processOpenGroup = -99;
int32 g_processOpenAnimId = -99;
float g_processOpenTime = -1.0f;
int g_openCalls = 0;
void* g_openPed = nullptr;
int32 g_openComponent = -99, g_openDoor = -99;
float g_openRatio = -1.0f;
bool g_openFlag = true;
int g_ratioCalls = 0;
uint32 g_ratioDoor = 99;
float g_ratioResult = 0.8f;

void FakeProcessOpenDoor(void* vehicle, void* ped, int32 door,
                         int32 group, int32 animId, float time) {
    ++g_processOpenCalls;
    g_processOpenVehicle = vehicle;
    g_processOpenPed = ped;
    g_processOpenDoor = door;
    g_processOpenGroup = group;
    g_processOpenAnimId = animId;
    g_processOpenTime = time;
}
void FakeOpenDoor(void*, void* ped, int32 component, int32 door,
                  float ratio, bool flag) {
    ++g_openCalls;
    g_openPed = ped;
    g_openComponent = component;
    g_openDoor = door;
    g_openRatio = ratio;
    g_openFlag = flag;
}
float FakeGetRatio(void*, uint32 door) {
    ++g_ratioCalls;
    g_ratioDoor = door;
    return g_ratioResult;
}

void ResetFakes() {
    for (Raw* r : {&g_vehicle, &g_ped, &g_handling, &g_anim,
                   &g_utility, &g_clump, &g_driver, &g_player})
        std::memset(r->b, 0, sizeof(r->b));
    std::memset(vehicleAnimGroupsStorage, 0, 0x94 * 256);
    std::memset(g_vtable, 0, sizeof(g_vtable));
    g_vtable[28] = reinterpret_cast<void*>(&FakeOpenDoor);
    g_vtable[29] = reinterpret_cast<void*>(&FakeProcessOpenDoor);
    g_vtable[35] = reinterpret_cast<void*>(&FakeGetRatio);
    Put<void*>(g_vehicle.b, 0, g_vtable);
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
    g_findPlayerCalls = 0;
    g_findPlayerArg = 99;
    g_isPlayerResult = false;
    g_processOpenCalls = 0;
    g_processOpenVehicle = g_processOpenPed = nullptr;
    g_processOpenDoor = g_processOpenGroup = -99;
    g_processOpenAnimId = -99;
    g_processOpenTime = -1.0f;
    g_openCalls = 0;
    g_openPed = nullptr;
    g_openComponent = g_openDoor = -99;
    g_openRatio = -1.0f;
    g_openFlag = true;
    g_ratioCalls = 0;
    g_ratioDoor = 99;
    g_ratioResult = 0.8f;
}
CVehicle* Vehicle() {
    return reinterpret_cast<CVehicle*>(g_vehicle.b);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CTaskUtilityLineUpPedWithCar* Utility() {
    return reinterpret_cast<CTaskUtilityLineUpPedWithCar*>(
        g_utility.b);
}
using Self = CTaskSimpleCarOpenDoorFromOutside;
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
void* FakeFindPlayerPed(int32 player) asm("_Z13FindPlayerPedi");
void* FakeFindPlayerPed(int32 player) {
    ++g_findPlayerCalls;
    g_findPlayerArg = player;
    return g_player.b;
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
    return g_isPlayerResult;
}
} // extern "C"

// Base typeinfo, like the other task tests.
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");

int main() {
    // Ctor / GetTaskType / Clone / dtor.
    ResetFakes();
    {
        Self task(Vehicle(), 9, Utility(), true);
        assert(g_baseCtorCalls == 1);
        assert(!task.m_bIsFinished);
        assert(task.m_pAnim == nullptr);
        assert(task.m_pTargetVehicle == Vehicle());
        assert(task.m_iTargetDoor == 9);
        assert(task.m_bQuitAfterOpeningDoor);
        assert(!task.m_bHasSetCanPlayerExitCarFlag);
        assert(task.m_pUtility == Utility());
        assert(task.m_fDoorStartRatio == 0.0f);
        assert(g_registerCalls == 1);
        assert(g_registerVehicle == g_vehicle.b);
        assert(g_registerRef ==
               reinterpret_cast<void**>(&task.m_pTargetVehicle));
        assert(task.GetTaskType() == 802);

        task.m_bIsFinished = true;
        task.m_pAnim =
            reinterpret_cast<CAnimBlendAssociation*>(g_anim.b);
        task.m_bHasSetCanPlayerExitCarFlag = true;
        task.m_fDoorStartRatio = 0.5f;
        CTask* clone = task.Clone();
        assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x40);
        Self* c = static_cast<Self*>(clone);
        assert(!c->m_bIsFinished); // not copied (quirk)
        assert(c->m_pAnim == nullptr);
        assert(!c->m_bHasSetCanPlayerExitCarFlag);
        assert(c->m_fDoorStartRatio == 0.0f);
        assert(c->m_pTargetVehicle == Vehicle());
        assert(c->m_iTargetDoor == 9);
        assert(c->m_bQuitAfterOpeningDoor);
        assert(c->m_pUtility == Utility());
        assert(g_registerCalls == 2);
        delete clone;
        assert(g_deleteCalls == 1);
        assert(g_cleanupCalls == 1); // clone had no anim/flag
        assert(g_setFinishCalls == 0);
        assert(g_findPlayerCalls == 0);
        task.m_bHasSetCanPlayerExitCarFlag = false;
    }
    // Dtor with anim: default callback armed, reference cleaned.
    assert(g_cleanupCalls == 2);
    assert(g_setFinishCalls == 1);
    assert(g_finishAnim == g_anim.b);
    assert(g_finishCallback ==
           reinterpret_cast<void*>(&FakeDefaultAnimCB));
    assert(g_finishData == nullptr);
    assert(g_baseDtorCalls >= 1);

    // Null vehicle: no register, ProcessPed finished,
    // MakeAbortable still honours priority/flag restore.
    ResetFakes();
    {
        Self task(nullptr, 8, nullptr, false);
        assert(g_registerCalls == 0);
        assert(task.ProcessPed(Ped()));
        assert(!task.MakeAbortable(Ped(), 1, nullptr));
        task.m_bHasSetCanPlayerExitCarFlag = true;
        assert(task.MakeAbortable(Ped(), 2, nullptr));
        assert(!task.m_bHasSetCanPlayerExitCarFlag);
        assert(g_findPlayerCalls == 1 && g_findPlayerArg == -1);
        assert(Get<uint64>(g_player.b, 0x58C) == 0x4000000ULL);
        assert(g_processOpenCalls == 0);
    }
    assert(g_cleanupCalls == 0);

    // ComputeAnimID table (doors 8..12) and preserved input
    // outside it; group pointer from the handling byte.
    ResetFakes();
    {
        Put<uint8>(g_handling.b, 0xDE, 3);
        const int32 expected[5] = {356, 358, 355, 357, 3};
        for (int32 door = 8; door <= 12; ++door) {
            Self task(Vehicle(), door, Utility(), false);
            int32 group = -1, animId = 999;
            task.ComputeAnimID(group, animId);
            assert(animId == expected[door - 8]);
            assert(group == 77);
            assert(g_groupAnimId == animId);
            assert(g_groupPtr ==
                   vehicleAnimGroupsStorage + 3 * 0x94);
        }
        for (int32 door : {7, 13, 0}) {
            Self task(Vehicle(), door, Utility(), false);
            int32 group = -1, animId = 999;
            task.ComputeAnimID(group, animId);
            assert(animId == 999); // untouched (quirk)
            assert(group == 77);
            assert(g_groupAnimId == 999);
        }
    }

    // MakeAbortable priority 2 with anim + vehicle.
    ResetFakes();
    {
        Self task(Vehicle(), 10, Utility(), false);
        task.m_pAnim =
            reinterpret_cast<CAnimBlendAssociation*>(g_anim.b);
        Put<float>(g_anim.b, 0x34, 0.5f);
        assert(!task.MakeAbortable(Ped(), 3, nullptr));
        assert(Get<float>(g_anim.b, 0x34) == 0.5f);
        assert(g_processOpenCalls == 0);
        assert(task.MakeAbortable(Ped(), 2, nullptr));
        assert(Get<float>(g_anim.b, 0x34) == -1000.0f);
        assert(g_processOpenCalls == 1);
        assert(g_processOpenVehicle == g_vehicle.b);
        assert(g_processOpenPed == g_ped.b);
        assert(g_processOpenDoor == 10);
        assert(g_processOpenGroup == 77);
        assert(g_processOpenAnimId == 355);
        assert(g_processOpenTime == 1.0f);
        task.m_pAnim = nullptr;
    }

    // ProcessPed group bit 6: finishes, flag untouched.
    ResetFakes();
    {
        Self task(Vehicle(), 8, Utility(), false);
        vehicleAnimGroupsStorage[0x08] = 0x40;
        assert(task.ProcessPed(Ped()));
        assert(!task.m_bIsFinished); // quirk
        assert(g_processOpenCalls == 1);
        assert(g_processOpenAnimId == 356);
        assert(g_processOpenTime == 1.0f);
        assert(g_blendCalls == 0 && g_ratioCalls == 0);
    }

    // ProcessPed start path: ratio stored, anim started,
    // driver flag cleared, OpenDoor ratio driven same call.
    ResetFakes();
    {
        Self task(Vehicle(), 9, Utility(), true);
        Put<void*>(g_vehicle.b, 0x5A0, g_driver.b);
        g_isPlayerResult = true;
        Put<int32>(g_ped.b, 0x720, 6);
        Put<uint64>(g_driver.b, 0x584, 0x1234ULL);
        Put<uint64>(g_driver.b, 0x58C, 0x4000000ULL | 0x10ULL);
        Put<float>(vehicleAnimGroupsStorage, 0x20, 2.0f);
        Put<float>(g_anim.b, 0x38, 0.5f); // anim time
        assert(!task.ProcessPed(Ped()));
        assert(g_ratioCalls == 1 && g_ratioDoor == 9);
        assert(task.m_fDoorStartRatio == 0.8f);
        assert(g_blendCalls == 1);
        assert(g_blendClump == g_clump.b);
        assert(g_blendGroup == 77 && g_blendAnimId == 358);
        assert(g_blendDelta == 4.0f);
        assert(task.m_pAnim ==
               reinterpret_cast<CAnimBlendAssociation*>(g_anim.b));
        assert(g_setFinishCalls == 1);
        assert(g_finishCallback == reinterpret_cast<void*>(
            &Self::FinishAnimCarOpenDoorFromOutsideCB));
        assert(g_finishData == &task);
        assert(task.m_bHasSetCanPlayerExitCarFlag);
        assert(Get<uint64>(g_driver.b, 0x584) == 0x1234ULL);
        assert(Get<uint64>(g_driver.b, 0x58C) == 0x10ULL);
        assert(g_openCalls == 1);
        assert(g_openPed == g_ped.b);
        assert(g_openComponent == 9);
        assert(g_openDoor == 5); // eDoors table, door 9
        assert(Near(g_openRatio, 0.6f)); // 0.8 - (0.5/2)*0.8
        assert(!g_openFlag);
        assert(g_processOpenCalls == 0);
        task.m_pAnim = nullptr;
        // Dtor restores the bit on FindPlayerPed(-1), not on
        // the driver (quirk asymmetry).
    }
    assert(g_findPlayerCalls == 1 && g_findPlayerArg == -1);
    assert(Get<uint64>(g_player.b, 0x58C) == 0x4000000ULL);
    assert(Get<uint64>(g_driver.b, 0x58C) == 0x10ULL);

    // Flag-clear gates: quit false / ped type != 6 / driver
    // not player / no driver.
    for (int gate = 0; gate < 4; ++gate) {
        ResetFakes();
        Self task(Vehicle(), 8, Utility(), gate != 0);
        if (gate != 3)
            Put<void*>(g_vehicle.b, 0x5A0, g_driver.b);
        g_isPlayerResult = gate != 2;
        Put<int32>(g_ped.b, 0x720, gate == 1 ? 5 : 6);
        Put<float>(vehicleAnimGroupsStorage, 0x20, 2.0f);
        Put<float>(g_anim.b, 0x38, 3.0f); // past group time
        Put<int16>(g_anim.b, 0x44, 123);
        assert(!task.ProcessPed(Ped()));
        assert(!task.m_bHasSetCanPlayerExitCarFlag);
        // Running-anim path: ProcessOpenDoor with the anim's
        // own int16 id and float time.
        assert(g_processOpenCalls == 1);
        assert(g_processOpenAnimId == 123);
        assert(g_groupAnimId == 123);
        assert(g_processOpenTime == 3.0f);
        assert(g_openCalls == 0);
        task.m_pAnim = nullptr;
    }

    // vehicle+0x734 nonzero forces ProcessOpenDoor even
    // early; NaN anim time takes OpenDoor when it is 0.
    ResetFakes();
    {
        Self task(Vehicle(), 11, Utility(), false);
        task.m_pAnim =
            reinterpret_cast<CAnimBlendAssociation*>(g_anim.b);
        task.m_fDoorStartRatio = 0.8f;
        Put<float>(vehicleAnimGroupsStorage, 0x20, 2.0f);
        Put<float>(g_anim.b, 0x38, 0.5f);
        Put<int16>(g_anim.b, 0x44, 357);
        Put<int32>(g_vehicle.b, 0x734, 9);
        assert(!task.ProcessPed(Ped()));
        assert(g_processOpenCalls == 1 && g_openCalls == 0);
        Put<int32>(g_vehicle.b, 0x734, 0);
        Put<float>(g_anim.b, 0x38,
                   std::numeric_limits<float>::quiet_NaN());
        assert(!task.ProcessPed(Ped()));
        assert(g_openCalls == 1);
        assert(g_openDoor == 4); // eDoors table, door 11
        assert(std::isnan(g_openRatio));
        task.m_pAnim = nullptr;
    }

    // StartAnim anim-id selection.
    ResetFakes();
    {
        const struct {
            int32 door;
            int32 animId;
        } cases[] = {{8, 356}, {9, 358}, {10, 355},
                     {11, 357}, {0, 357}};
        for (const auto& c : cases) {
            Self task(Vehicle(), c.door, Utility(), false);
            task.StartAnim(Ped());
            assert(g_blendAnimId == c.animId);
            assert(g_groupAnimId == c.animId);
            assert(g_blendDelta == 4.0f);
            task.m_pAnim = nullptr;
        }
    }

    // Finish callback: clears anim, marks finished,
    // ProcessOpenDoor with null ped / time 1.0.
    ResetFakes();
    {
        Self task(Vehicle(), 8, Utility(), false);
        task.m_pAnim =
            reinterpret_cast<CAnimBlendAssociation*>(g_anim.b);
        Self::FinishAnimCarOpenDoorFromOutsideCB(task.m_pAnim,
                                                 &task);
        assert(task.m_pAnim == nullptr);
        assert(task.m_bIsFinished);
        assert(g_processOpenCalls == 1);
        assert(g_processOpenPed == nullptr);
        assert(g_processOpenDoor == 8);
        assert(g_processOpenAnimId == 356);
        assert(g_processOpenTime == 1.0f);
        assert(task.ProcessPed(Ped())); // finished
        assert(g_blendCalls == 0);
    }

    // SetPedPosition: utility runs unchecked, always true.
    ResetFakes();
    {
        Self task(Vehicle(), 11, Utility(), false);
        task.m_pAnim =
            reinterpret_cast<CAnimBlendAssociation*>(g_anim.b);
        assert(task.SetPedPosition(Ped()));
        assert(g_utilityCalls == 1);
        assert(g_utilitySelf == g_utility.b);
        assert(g_utilityPed == g_ped.b);
        assert(g_utilityVehicle == g_vehicle.b);
        assert(g_utilityAnim == g_anim.b);
        task.m_pAnim = nullptr;
    }

    std::printf(
        "test_task_simple_car_open_door_from_outside: OK\n");
    return 0;
}
