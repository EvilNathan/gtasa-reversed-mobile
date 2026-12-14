// Host tests for CTaskSimpleCarFallOut
// (source/game/Task/TaskSimpleCarFallOut.cpp). Recording fakes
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
#include <limits>
#include <vector>

#include "game/Task/TaskSimpleCarFallOut.h"

extern "C" {
// Strong: not defined by any reversed TU yet.
char vehicleAnimGroupsStorage[0x94 * 256]
    asm("_ZN21CVehicleAnimGroupData19m_vehicleAnimGroupsE");
} // extern "C"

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

Raw g_vehicle, g_ped, g_handling, g_anim, g_utility, g_clump;
void* g_vtable[40];
std::vector<std::size_t> g_allocSizes;
int g_deleteCalls = 0;
int g_baseCtorCalls = 0, g_baseDtorCalls = 0;
int g_registerCalls = 0, g_cleanupCalls = 0;
void* g_registerVehicle = nullptr;
void** g_registerRef = nullptr;
void* g_cleanupVehicle = nullptr;
void** g_cleanupRef = nullptr;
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
int g_removeSitCalls = 0;
const void* g_removeSitPed = nullptr;
int g_setPedPosCalls = 0;
void* g_setPedPosPed = nullptr;
int g_openDoorCalls = 0;
void* g_openDoorVehicle = nullptr;
void* g_openDoorPed = nullptr;
int32 g_openDoorDoor = -99, g_openDoorGroup = -99,
      g_openDoorAnimId = -99;
float g_openDoorTime = 0.0f;
int g_utilityCalls = 0;
void* g_utilitySelf = nullptr;
void* g_utilityPed = nullptr;
void* g_utilityVehicle = nullptr;
void* g_utilityAnim = nullptr;
int g_getDoorCalls = 0;
const void* g_getDoorDamage = nullptr;
int32 g_getDoorDoor = -99;
uint32 g_doorStatusSeq[4] = {0, 0, 0, 0};
int g_setDoorCalls = 0;
void* g_setDoorDamage = nullptr;
int32 g_setDoorDoor = -99;
uint32 g_setDoorStatus = 0;

void FakeOpenDoor(void* vehicle, void* ped, int32 door,
                  int32 group, int32 animId, float time) {
    ++g_openDoorCalls;
    g_openDoorVehicle = vehicle;
    g_openDoorPed = ped;
    g_openDoorDoor = door;
    g_openDoorGroup = group;
    g_openDoorAnimId = animId;
    g_openDoorTime = time;
}

void ResetFakes() {
    for (Raw* r :
         {&g_vehicle, &g_ped, &g_handling, &g_anim, &g_utility,
          &g_clump})
        std::memset(r->b, 0, sizeof(r->b));
    std::memset(vehicleAnimGroupsStorage, 0, 0x94 * 256);
    std::memset(g_vtable, 0, sizeof(g_vtable));
    g_vtable[29] = reinterpret_cast<void*>(&FakeOpenDoor);
    Put<void*>(g_vehicle.b, 0, g_vtable);
    Put<void*>(g_vehicle.b, 0x4A8, g_handling.b);
    Put<void*>(g_ped.b, 0x20, g_clump.b);
    g_allocSizes.clear();
    g_deleteCalls = 0;
    g_baseCtorCalls = g_baseDtorCalls = 0;
    g_registerCalls = g_cleanupCalls = 0;
    g_registerVehicle = nullptr;
    g_registerRef = nullptr;
    g_cleanupVehicle = nullptr;
    g_cleanupRef = nullptr;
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
    g_removeSitCalls = 0;
    g_removeSitPed = nullptr;
    g_setPedPosCalls = 0;
    g_setPedPosPed = nullptr;
    g_openDoorCalls = 0;
    g_openDoorVehicle = g_openDoorPed = nullptr;
    g_openDoorDoor = g_openDoorGroup = g_openDoorAnimId = -99;
    g_openDoorTime = 0.0f;
    g_utilityCalls = 0;
    g_utilitySelf = g_utilityPed = nullptr;
    g_utilityVehicle = g_utilityAnim = nullptr;
    g_getDoorCalls = 0;
    g_getDoorDamage = nullptr;
    g_getDoorDoor = -99;
    std::memset(g_doorStatusSeq, 0, sizeof(g_doorStatusSeq));
    g_setDoorCalls = 0;
    g_setDoorDamage = nullptr;
    g_setDoorDoor = -99;
    g_setDoorStatus = 0;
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
using Self = CTaskSimpleCarFallOut;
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
void FakeUtilityProcessPed(void* utility, void* ped,
                           void* vehicle, void* anim)
    asm("_ZN28CTaskUtilityLineUpPedWithCar10ProcessPedEP4CPed"
        "P8CVehicleP21CAnimBlendAssociation");
void FakeUtilityProcessPed(void* utility, void* ped,
                           void* vehicle, void* anim) {
    ++g_utilityCalls;
    g_utilitySelf = utility;
    g_utilityPed = ped;
    g_utilityVehicle = vehicle;
    g_utilityAnim = anim;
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
__attribute__((weak)) void FakeCleanUpOldReference(void* vehicle,
                                                   void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void FakeCleanUpOldReference(void* vehicle,
                                                   void** ref) {
    ++g_cleanupCalls;
    g_cleanupVehicle = vehicle;
    g_cleanupRef = ref;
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
__attribute__((weak)) void FakeRemoveCarSitAnim(const void* ped)
    asm("_ZN13CCarEnterExit16RemoveCarSitAnimERK4CPed");
__attribute__((weak)) void FakeRemoveCarSitAnim(const void* ped) {
    ++g_removeSitCalls;
    g_removeSitPed = ped;
}
__attribute__((weak)) void FakeSetPedPositionInCar(void* ped)
    asm("_ZN4CPed19SetPedPositionInCarEv");
__attribute__((weak)) void FakeSetPedPositionInCar(void* ped) {
    ++g_setPedPosCalls;
    g_setPedPosPed = ped;
}
__attribute__((weak)) uint32 FakeGetDoorStatus(const void* damage,
                                               int32 door)
    asm("_ZNK14CDamageManager13GetDoorStatusEi");
__attribute__((weak)) uint32 FakeGetDoorStatus(const void* damage,
                                               int32 door) {
    g_getDoorDamage = damage;
    g_getDoorDoor = door;
    return g_doorStatusSeq[g_getDoorCalls++ & 3];
}
__attribute__((weak)) void FakeSetDoorStatus(void* damage,
                                             int32 door,
                                             uint32 status)
    asm("_ZN14CDamageManager13SetDoorStatusEij");
__attribute__((weak)) void FakeSetDoorStatus(void* damage,
                                             int32 door,
                                             uint32 status) {
    ++g_setDoorCalls;
    g_setDoorDamage = damage;
    g_setDoorDoor = door;
    g_setDoorStatus = status;
}
} // extern "C"

// Base typeinfo, like the other task tests.
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");

int main() {
    // Ctor, GetTaskType, Clone, dtor.
    ResetFakes();
    {
        Self task(Vehicle(), 10, Utility());
        assert(g_baseCtorCalls == 1);
        assert(!task.m_bIsFinished);
        assert(task.m_pAnim == nullptr);
        assert(task.m_pTargetVehicle == Vehicle());
        assert(task.m_iTargetDoor == 10);
        assert(task.m_pUtility == Utility());
        assert(g_registerCalls == 1);
        assert(g_registerVehicle == g_vehicle.b);
        assert(g_registerRef ==
               reinterpret_cast<void**>(&task.m_pTargetVehicle));
        assert(task.GetTaskType() == 834);

        task.m_bIsFinished = true;
        task.m_pAnim = Anim();
        CTask* clone = task.Clone();
        assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x38);
        Self* c = static_cast<Self*>(clone);
        assert(!c->m_bIsFinished);      // not copied (quirk)
        assert(c->m_pAnim == nullptr);  // not copied
        assert(c->m_pTargetVehicle == Vehicle());
        assert(c->m_iTargetDoor == 10);
        assert(c->m_pUtility == Utility());
        assert(g_registerCalls == 2);
        delete clone;
        assert(g_deleteCalls == 1);
        assert(g_cleanupCalls == 1);
        assert(g_cleanupVehicle == g_vehicle.b);
        task.m_pAnim = nullptr;
    }
    assert(g_cleanupCalls == 2);
    assert(g_baseDtorCalls >= 1);
    assert(g_setFinishCalls == 0);

    // Dtor with anim: finish callback NOT re-armed (quirk).
    // Null vehicle: no register/cleanup.
    ResetFakes();
    {
        Self task(Vehicle(), 8, Utility());
        task.m_pAnim = Anim();
    }
    assert(g_cleanupCalls == 1);
    assert(g_setFinishCalls == 0);
    ResetFakes();
    {
        Self task(nullptr, 8, nullptr);
        assert(g_registerCalls == 0);
        assert(task.ProcessPed(Ped()));
        assert(!task.m_bIsFinished); // not set (quirk)
        assert(task.SetPedPosition(Ped()));
        assert(g_utilityCalls == 0 && g_setPedPosCalls == 0);
        assert(task.MakeAbortable(Ped(), 2, nullptr));
        assert(g_openDoorCalls == 0);
    }
    assert(g_cleanupCalls == 0);

    // ComputeAnimID: animId always overwritten, group via
    // handling byte stride 0x94.
    ResetFakes();
    Put<uint8>(g_handling.b, 0xDE, 3);
    {
        Self task(Vehicle(), 10, Utility());
        int32 group = -1, animId = -1;
        task.ComputeAnimID(group, animId);
        assert(animId == 387 && group == 77);
        assert(g_groupAnimId == 387);
        assert(g_groupPtr == vehicleAnimGroupsStorage + 3 * 0x94);
        Self task11(Vehicle(), 11, Utility());
        animId = -1;
        task11.ComputeAnimID(group, animId);
        assert(animId == 387);
        Self task8(Vehicle(), 8, Utility());
        animId = -1;
        task8.ComputeAnimID(group, animId);
        assert(animId == 388); // overwritten for any door
        Self taskNeg(Vehicle(), -5, Utility());
        animId = -1;
        taskNeg.ComputeAnimID(group, animId);
        assert(animId == 388);
    }

    // MakeAbortable: only priority 2; kills anim, opens door
    // at time 1.0f, does not set finished.
    ResetFakes();
    {
        Self task(Vehicle(), 11, Utility());
        assert(!task.MakeAbortable(Ped(), 0, nullptr));
        assert(!task.MakeAbortable(Ped(), 1, nullptr));
        assert(!task.MakeAbortable(Ped(), 3, nullptr));
        assert(g_openDoorCalls == 0);
        task.m_pAnim = Anim();
        Put<float>(g_anim.b, 0x34, 0.5f);
        assert(task.MakeAbortable(Ped(), 2, nullptr));
        assert(Get<float>(g_anim.b, 0x34) == -1000.0f);
        assert(g_setFinishCalls == 1);
        assert(g_finishAnim == g_anim.b);
        assert(g_finishCallback ==
               reinterpret_cast<void*>(&FakeDefaultAnimCB));
        assert(g_finishData == nullptr);
        assert(task.m_pAnim == nullptr);
        assert(!task.m_bIsFinished);
        assert(g_openDoorCalls == 1);
        assert(g_openDoorVehicle == g_vehicle.b);
        assert(g_openDoorPed == g_ped.b);
        assert(g_openDoorDoor == 11);
        assert(g_openDoorGroup == 77);
        assert(g_openDoorAnimId == 387);
        assert(g_openDoorTime == 1.0f);
        // No anim: still opens door, no callback work.
        assert(task.MakeAbortable(Ped(), 2, nullptr));
        assert(g_openDoorCalls == 2);
        assert(g_setFinishCalls == 1);
    }

    // ProcessPed: no anim starts it; with anim and ped flag
    // clear returns true; flag set opens door at anim time.
    ResetFakes();
    {
        Self task(Vehicle(), 8, Utility());
        assert(!task.ProcessPed(Ped()));
        assert(g_removeSitCalls == 1);
        assert(g_removeSitPed == g_ped.b);
        assert(g_blendCalls == 1);
        assert(g_blendClump == g_clump.b);
        assert(g_blendGroup == 77);
        assert(g_blendAnimId == 388);
        assert(g_blendDelta == 1000.0f);
        assert(task.m_pAnim == Anim());
        assert(g_setFinishCalls == 1);
        assert(g_finishAnim == g_anim.b);
        assert(g_finishCallback == reinterpret_cast<void*>(
                                       &Self::FinishAnimFallOutCB));
        assert(g_finishData == &task);

        Put<float>(g_anim.b, 0x38, 0.25f);
        assert(task.ProcessPed(Ped())); // ped+0x585 bit 0 clear
        assert(g_openDoorCalls == 0);
        Put<uint8>(g_ped.b, 0x585, 1);
        assert(!task.ProcessPed(Ped()));
        assert(g_openDoorCalls == 1);
        assert(g_openDoorDoor == 8);
        assert(g_openDoorAnimId == 388);
        assert(g_openDoorTime == 0.25f);
        task.m_bIsFinished = true;
        assert(task.ProcessPed(Ped()));
        assert(g_openDoorCalls == 1);
    }

    // StartAnim directly; null blend result still gets the
    // finish callback (quirk, recorded by the fake).
    ResetFakes();
    g_blendResult = nullptr;
    {
        Self task(Vehicle(), 10, Utility());
        task.StartAnim(Ped());
        assert(g_removeSitCalls == 1);
        assert(g_blendAnimId == 387);
        assert(task.m_pAnim == nullptr);
        assert(g_setFinishCalls == 1);
        assert(g_finishAnim == nullptr);
        assert(g_finishData == &task);
    }

    // SetPedPosition: always true; utility when finished or
    // anim+0x30 != 0 (incl. NaN), else SetPedPositionInCar.
    ResetFakes();
    {
        Self task(Vehicle(), 8, Utility());
        assert(task.SetPedPosition(Ped())); // no anim
        assert(g_setPedPosCalls == 1);
        assert(g_setPedPosPed == g_ped.b);
        assert(g_utilityCalls == 0);
        task.m_pAnim = Anim();
        Put<float>(g_anim.b, 0x30, 0.0f);
        assert(task.SetPedPosition(Ped()));
        assert(g_setPedPosCalls == 2);
        Put<float>(g_anim.b, 0x30, 0.5f);
        assert(task.SetPedPosition(Ped()));
        assert(g_utilityCalls == 1);
        assert(g_utilitySelf == g_utility.b);
        assert(g_utilityPed == g_ped.b);
        assert(g_utilityVehicle == g_vehicle.b);
        assert(g_utilityAnim == g_anim.b);
        Put<float>(g_anim.b, 0x30,
                   std::numeric_limits<float>::quiet_NaN());
        assert(task.SetPedPosition(Ped()));
        assert(g_utilityCalls == 2); // NaN != 0 path
        Put<float>(g_anim.b, 0x30, 0.0f);
        task.m_bIsFinished = true;
        assert(task.SetPedPosition(Ped()));
        assert(g_utilityCalls == 3); // finished wins
        task.m_pAnim = nullptr;
        assert(task.SetPedPosition(Ped()));
        assert(g_utilityCalls == 4);
        assert(g_utilityAnim == nullptr);
    }

    // FinishAnimFallOutCB: finishes, clears anim, door-status
    // bump only for vehicle type 0, triple GetDoorStatus.
    ResetFakes();
    {
        Self task(Vehicle(), 8, Utility());
        task.m_pAnim = Anim();
        Put<float>(g_anim.b, 0x34, 0.5f);
        g_doorStatusSeq[0] = 0;
        g_doorStatusSeq[1] = 5;
        Self::FinishAnimFallOutCB(Anim(), &task);
        assert(task.m_bIsFinished);
        assert(task.m_pAnim == nullptr);
        assert(Get<float>(g_anim.b, 0x34) == 0.5f); // no kill
        assert(g_getDoorCalls == 2); // first 0, then re-read
        assert(g_getDoorDamage == g_vehicle.b + 0x758);
        assert(g_getDoorDoor == 8);
        assert(g_setDoorCalls == 1);
        assert(g_setDoorDamage == g_vehicle.b + 0x758);
        assert(g_setDoorDoor == 8);
        assert(g_setDoorStatus == 6); // second read + 1

        ResetFakes();
        Self task2(Vehicle(), 8, Utility());
        g_doorStatusSeq[0] = 2;
        g_doorStatusSeq[1] = 2;
        g_doorStatusSeq[2] = 2;
        Self::FinishAnimFallOutCB(nullptr, &task2);
        assert(g_getDoorCalls == 3);
        assert(g_setDoorCalls == 1);
        assert(g_setDoorStatus == 3);

        ResetFakes();
        Self task3(Vehicle(), 8, Utility());
        g_doorStatusSeq[0] = 1;
        g_doorStatusSeq[1] = 3;
        Self::FinishAnimFallOutCB(nullptr, &task3);
        assert(g_getDoorCalls == 2);
        assert(g_setDoorCalls == 0);

        ResetFakes();
        Self task4(Vehicle(), 8, Utility());
        Put<int32>(g_vehicle.b, 0x734, 9); // not type 0
        Self::FinishAnimFallOutCB(nullptr, &task4);
        assert(task4.m_bIsFinished);
        assert(g_getDoorCalls == 0 && g_setDoorCalls == 0);

        ResetFakes();
        Self task5(nullptr, 8, nullptr);
        Self::FinishAnimFallOutCB(nullptr, &task5);
        assert(task5.m_bIsFinished);
        assert(g_getDoorCalls == 0);
    }

    std::printf("test_task_simple_car_fall_out: OK\n");
    return 0;
}
