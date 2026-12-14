// Host tests for CTaskSimpleCarSlowBeDraggedOut
// (source/game/Task/TaskSimpleCarSlowBeDraggedOut.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front),
// the rest are strong and live only here (base
// CTaskSimple/CTask stubs must beat the weak inert ones in
// tests/collision_stubs.cpp). No libc/libm/std:: stubs; the
// base-class typeinfo stand-in follows the other task tests
// (foreign base, not this class). Reversed != verified:
// these tests pin the behaviour read from the disassembly,
// not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskSimpleCarSlowBeDraggedOut.h"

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
std::vector<uint32> g_assocCalls;
void* g_assoc39 = nullptr;
void* g_assoc36 = nullptr;
void* g_assocDoor = nullptr;
int g_removeSitCalls = 0;
const void* g_removeSitPed = nullptr;
int g_setInCarCalls = 0;
void* g_setInCarPed = nullptr;
int g_utilityCalls = 0;
void* g_utilitySelf = nullptr;
void* g_utilityPed = nullptr;
void* g_utilityVehicle = nullptr;
void* g_utilityAnim = nullptr;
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
                   &g_utility, &g_clump})
        std::memset(r->b, 0, sizeof(r->b));
    std::memset(vehicleAnimGroupsStorage, 0, 0x94 * 256);
    std::memset(g_vtable, 0, sizeof(g_vtable));
    g_vtable[29] = reinterpret_cast<void*>(&FakeOpenDoor);
    Put<void*>(g_vehicle.b, 0, g_vtable);
    Put<void*>(g_vehicle.b, 0x4A8, g_handling.b);
    Put<uint8>(g_handling.b, 0xDE, 3);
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
    g_assocCalls.clear();
    g_assoc39 = g_assoc36 = g_assocDoor = nullptr;
    g_removeSitCalls = 0;
    g_removeSitPed = nullptr;
    g_setInCarCalls = 0;
    g_setInCarPed = nullptr;
    g_utilityCalls = 0;
    g_utilitySelf = g_utilityPed = g_utilityVehicle = nullptr;
    g_utilityAnim = nullptr;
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
using Self = CTaskSimpleCarSlowBeDraggedOut;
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
__attribute__((weak)) void* FakeGetAssociation(void*,
                                               uint32 animId)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
__attribute__((weak)) void* FakeGetAssociation(void*,
                                               uint32 animId) {
    g_assocCalls.push_back(animId);
    if (animId == 39)
        return g_assoc39;
    if (animId == 36)
        return g_assoc36;
    return g_assocDoor;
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
    ++g_setInCarCalls;
    g_setInCarPed = ped;
}
} // extern "C"

// Base typeinfo stand-in, like the other task tests.
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");

int main() {
    // Ctor / GetTaskType / Clone / dtor.
    ResetFakes();
    {
        Self task(Vehicle(), 11, Utility(), true);
        assert(g_baseCtorCalls == 1);
        assert(!task.m_bIsFinished);
        assert(task.m_pAnim == nullptr);
        assert(task.m_pTargetVehicle == Vehicle());
        assert(task.m_iTargetDoor == 11);
        assert(task.m_bDraggedBySelf);
        assert(!task.m_bFrontAnim);
        assert(task.m_pUtility == Utility());
        assert(g_registerCalls == 1);
        assert(g_registerVehicle == g_vehicle.b);
        assert(g_registerRef ==
               reinterpret_cast<void**>(&task.m_pTargetVehicle));
        assert(task.GetTaskType() == 821);

        task.m_bIsFinished = true;
        task.m_bFrontAnim = true;
        task.m_pAnim = Anim();
        CTask* cloneBase = task.Clone();
        Self* clone = static_cast<Self*>(cloneBase);
        assert(g_allocSizes.size() == 1);
        assert(g_allocSizes[0] == 0x38);
        assert(clone->m_pTargetVehicle == Vehicle());
        assert(clone->m_iTargetDoor == 11);
        assert(clone->m_pUtility == Utility());
        // Quirk: dragged-by-self / front-anim not copied.
        assert(!clone->m_bDraggedBySelf);
        assert(!clone->m_bFrontAnim);
        assert(!clone->m_bIsFinished);
        assert(clone->m_pAnim == nullptr);
        assert(g_registerCalls == 2);
        delete cloneBase; // D0 -> CTask::operator delete
        assert(g_deleteCalls == 1);
        assert(g_cleanupCalls == 1); // clone's vehicle ref
    }
    // Stack dtor: cleanup + DefaultAnimCB reset.
    assert(g_cleanupCalls == 2);
    assert(g_setFinishCalls == 1);
    assert(g_finishAnim == g_anim.b);
    assert(g_finishData == nullptr);
    assert(g_baseDtorCalls == 2);

    // Null vehicle: no register, no cleanup.
    ResetFakes();
    {
        Self task(nullptr, 8, Utility(), false);
        assert(g_registerCalls == 0);
        assert(task.ProcessPed(Ped())); // vehicle first
        assert(task.SetPedPosition(Ped()));
        assert(g_utilityCalls == 0 && g_setInCarCalls == 0);
        assert(!task.MakeAbortable(Ped(), 1, nullptr));
        assert(task.MakeAbortable(Ped(), 2, nullptr));
        assert(g_openDoorCalls == 0);
    }
    assert(g_cleanupCalls == 0);
    assert(g_setFinishCalls == 0);

    // ComputeAnimID table + untouched quirk.
    ResetFakes();
    {
        const int32 doors[] = {8, 9, 10, 11, 12};
        const int32 expect[] = {379, 379, 378, 378, 0};
        for (int i = 0; i < 5; ++i) {
            Self task(Vehicle(), doors[i], Utility(), false);
            int32 group = -1, animId = 555;
            task.ComputeAnimID(group, animId);
            assert(animId == expect[i]);
            assert(group == 77);
            assert(g_groupAnimId == expect[i]);
            assert(g_groupPtr ==
                   vehicleAnimGroupsStorage + 3 * 0x94);
        }
        for (int32 door : {7, 13, 18, -1}) {
            Self task(Vehicle(), door, Utility(), false);
            int32 group = -1, animId = 555;
            task.ComputeAnimID(group, animId);
            assert(animId == 555); // untouched
            assert(g_groupAnimId == 555); // fed to GetGroup
            assert(group == 77);
        }
    }

    // MakeAbortable priority 2 only.
    ResetFakes();
    {
        Self task(Vehicle(), 11, Utility(), false);
        task.m_pAnim = Anim();
        Put<float>(g_anim.b, 0x34, 5.0f);
        assert(!task.MakeAbortable(Ped(), 1, nullptr));
        assert(!task.MakeAbortable(Ped(), 3, nullptr));
        assert(Get<float>(g_anim.b, 0x34) == 5.0f);
        assert(g_openDoorCalls == 0);
        assert(task.MakeAbortable(Ped(), 2, nullptr));
        assert(Get<float>(g_anim.b, 0x34) == -1000.0f);
        assert(g_openDoorCalls == 1);
        assert(g_openDoorPed == g_ped.b);
        assert(g_openDoorDoor == 11);
        assert(g_openDoorGroup == 77);
        assert(g_openDoorAnimId == 378);
        assert(g_openDoorTime == 1.0f);
        // Other door -> 379.
        Self task2(Vehicle(), 18, Utility(), false);
        assert(task2.MakeAbortable(Ped(), 2, nullptr));
        assert(g_openDoorAnimId == 379);
    }

    // StartAnim + front-anim flag bit 11.
    ResetFakes();
    {
        Put<uint16>(g_anim.b, 0x46, static_cast<uint16>(1 << 11));
        Self task(Vehicle(), 10, Utility(), false);
        task.StartAnim(Ped());
        assert(g_removeSitCalls == 1);
        assert(g_removeSitPed == g_ped.b);
        assert(g_blendCalls == 1);
        assert(g_blendClump == g_clump.b);
        assert(g_blendGroup == 77);
        assert(g_blendAnimId == 378);
        assert(g_blendDelta == 1000.0f);
        assert(task.m_pAnim == Anim());
        assert(g_setFinishCalls == 1);
        assert(g_finishAnim == g_anim.b);
        assert(g_finishCallback ==
               reinterpret_cast<void*>(
                   &Self::FinishAnimCarSlowBeDraggedOutCB));
        assert(g_finishData == &task);
        assert(task.m_bFrontAnim);

        Put<uint16>(g_anim.b, 0x46, 0);
        Self task2(Vehicle(), 9, Utility(), false);
        task2.StartAnim(Ped());
        assert(g_blendAnimId == 379);
        assert(!task2.m_bFrontAnim);
    }

    // ProcessPed: finished branch.
    ResetFakes();
    {
        Self task(Vehicle(), 10, Utility(), false);
        task.m_bIsFinished = true;
        g_assoc39 = g_anim.b;
        assert(task.ProcessPed(Ped()));
        assert(g_assocCalls.size() == 1 && g_assocCalls[0] == 39);
        assert(g_blendCalls == 0);

        g_assoc39 = nullptr;
        g_assoc36 = g_anim.b;
        assert(task.ProcessPed(Ped()));
        assert(g_blendCalls == 0);

        g_assoc36 = nullptr;
        task.m_bFrontAnim = true;
        assert(!task.ProcessPed(Ped()));
        assert(g_blendCalls == 1);
        assert(g_blendGroup == 0);
        assert(g_blendAnimId == 39);
        assert(g_blendDelta == 1000.0f);
        assert(task.m_pAnim == nullptr); // result discarded

        task.m_bFrontAnim = false;
        assert(!task.ProcessPed(Ped()));
        assert(g_blendAnimId == 36);
    }

    // ProcessPed: no anim starts one inline.
    ResetFakes();
    {
        Put<uint16>(g_anim.b, 0x46, static_cast<uint16>(1 << 11));
        Self task(Vehicle(), 10, Utility(), false);
        assert(!task.ProcessPed(Ped()));
        assert(g_removeSitCalls == 1);
        assert(task.m_pAnim == Anim());
        assert(task.m_bFrontAnim);
    }

    // ProcessPed: anim running, ped flag / time / dragged.
    ResetFakes();
    {
        Self task(Vehicle(), 10, Utility(), false);
        task.m_pAnim = Anim();
        Put<float>(g_anim.b, 0x38, 2.5f);
        // Flag bit clear -> true, nothing else.
        assert(task.ProcessPed(Ped()));
        assert(Get<int32>(g_utility.b, 0x14) == 0);
        assert(g_openDoorCalls == 0);

        Put<uint8>(g_ped.b, 0x585, 1);
        Put<float>(g_anim.b, 0x38, 1.7f); // not > 1.7
        assert(!task.ProcessPed(Ped()));
        assert(Get<int32>(g_utility.b, 0x14) == 0);
        assert(g_openDoorCalls == 0); // not dragged by self

        Put<float>(g_anim.b, 0x38, 2.5f);
        assert(!task.ProcessPed(Ped()));
        assert(Get<int32>(g_utility.b, 0x14) == 2);
        assert(g_openDoorCalls == 0);

        task.m_bDraggedBySelf = true;
        assert(!task.ProcessPed(Ped()));
        assert(g_openDoorCalls == 1);
        assert(g_openDoorDoor == 10);
        assert(g_openDoorAnimId == 378);
        assert(g_openDoorTime == 2.5f);
    }

    // SetPedPosition branches.
    ResetFakes();
    {
        Self task(Vehicle(), 10, Utility(), false);
        // Not finished, no anim -> SetPedPositionInCar.
        assert(task.SetPedPosition(Ped()));
        assert(g_setInCarCalls == 1);
        assert(g_setInCarPed == g_ped.b);
        assert(g_utilityCalls == 0);

        // Not finished, anim float +0x30 == 0 -> in car.
        task.m_pAnim = Anim();
        assert(task.SetPedPosition(Ped()));
        assert(g_setInCarCalls == 2);
        // != 0 -> utility.
        Put<float>(g_anim.b, 0x30, 0.5f);
        assert(task.SetPedPosition(Ped()));
        assert(g_utilityCalls == 1);
        assert(g_utilitySelf == g_utility.b);
        assert(g_utilityPed == g_ped.b);
        assert(g_utilityVehicle == g_vehicle.b);
        assert(g_utilityAnim == g_anim.b);

        // Finished with anim -> utility regardless of +0x30.
        Put<float>(g_anim.b, 0x30, 0.0f);
        task.m_bIsFinished = true;
        assert(task.SetPedPosition(Ped()));
        assert(g_utilityCalls == 2);

        // Finished without anim: lookup found -> utility,
        // m_pAnim cleared after.
        task.m_pAnim = nullptr;
        g_assocDoor = g_anim.b;
        const int groupCallsBefore = g_getGroupCalls;
        assert(task.SetPedPosition(Ped()));
        assert(g_getGroupCalls == groupCallsBefore + 1);
        assert(g_groupAnimId == 378);
        assert(g_assocCalls.back() == 378);
        assert(g_utilityCalls == 3);
        assert(task.m_pAnim == nullptr);

        // Lookup not found -> no utility, still cleared/true.
        g_assocDoor = nullptr;
        assert(task.SetPedPosition(Ped()));
        assert(g_utilityCalls == 3);
        assert(task.m_pAnim == nullptr);
    }

    // Finish callback.
    ResetFakes();
    {
        Self task(Vehicle(), 10, Utility(), false);
        task.m_pAnim = Anim();
        Self::FinishAnimCarSlowBeDraggedOutCB(Anim(), &task);
        assert(task.m_bIsFinished);
        assert(task.m_pAnim == nullptr);
    }

    std::printf("all CTaskSimpleCarSlowBeDraggedOut tests "
                "passed\n");
    return 0;
}
