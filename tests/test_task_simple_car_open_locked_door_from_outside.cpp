// Host tests for CTaskSimpleCarOpenLockedDoorFromOutside
// (source/game/Task/TaskSimpleCarOpenLockedDoorFromOutside.cpp).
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
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskSimpleCarOpenLockedDoorFromOutside.h"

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

Raw g_vehicle, g_ped, g_handling, g_anim, g_utility, g_clump;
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
int g_utilityCalls = 0;
void* g_utilitySelf = nullptr;
void* g_utilityPed = nullptr;
void* g_utilityVehicle = nullptr;
void* g_utilityAnim = nullptr;

void ResetFakes() {
    for (Raw* r : {&g_vehicle, &g_ped, &g_handling, &g_anim,
                   &g_utility, &g_clump})
        std::memset(r->b, 0, sizeof(r->b));
    std::memset(vehicleAnimGroupsStorage, 0, 0x94 * 256);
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
    g_utilityCalls = 0;
    g_utilitySelf = g_utilityPed = g_utilityVehicle = nullptr;
    g_utilityAnim = nullptr;
}
CVehicle* Vehicle() {
    return reinterpret_cast<CVehicle*>(g_vehicle.b);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CTaskUtilityLineUpPedWithCar* Utility() {
    return reinterpret_cast<CTaskUtilityLineUpPedWithCar*>(
        g_utility.b);
}
using Self = CTaskSimpleCarOpenLockedDoorFromOutside;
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
} // extern "C"

// Base typeinfo, like the other task tests.
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");

int main() {
    // Ctor / GetTaskType / Clone / dtor.
    ResetFakes();
    {
        Self task(Vehicle(), 11, Utility());
        assert(g_baseCtorCalls == 1);
        assert(!task.m_bIsFinished);
        assert(task.m_pAnim == nullptr);
        assert(task.m_pTargetVehicle == Vehicle());
        assert(task.m_iTargetDoor == 11);
        assert(task.m_pUtility == Utility());
        assert(g_registerCalls == 1);
        assert(g_registerVehicle == g_vehicle.b);
        assert(g_registerRef ==
               reinterpret_cast<void**>(&task.m_pTargetVehicle));
        assert(task.GetTaskType() == 803);

        task.m_bIsFinished = true;
        task.m_pAnim =
            reinterpret_cast<CAnimBlendAssociation*>(g_anim.b);
        CTask* clone = task.Clone();
        assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x38);
        Self* c = static_cast<Self*>(clone);
        assert(!c->m_bIsFinished); // not copied (quirk)
        assert(c->m_pAnim == nullptr);
        assert(c->m_pTargetVehicle == Vehicle());
        assert(c->m_iTargetDoor == 11);
        assert(c->m_pUtility == Utility());
        assert(g_registerCalls == 2);
        delete clone;
        assert(g_deleteCalls == 1);
        assert(g_cleanupCalls == 1); // clone had no anim
        assert(g_setFinishCalls == 0);
    }
    // Dtor with anim: default callback armed, reference cleaned.
    assert(g_cleanupCalls == 2);
    assert(g_cleanupVehicle == g_vehicle.b);
    assert(g_setFinishCalls == 1);
    assert(g_finishAnim == g_anim.b);
    assert(g_finishCallback ==
           reinterpret_cast<void*>(&FakeDefaultAnimCB));
    assert(g_finishData == nullptr);
    assert(g_baseDtorCalls >= 1);

    // Null vehicle: no register/cleanup, ProcessPed returns
    // true without setting m_bIsFinished.
    ResetFakes();
    {
        Self task(nullptr, 8, nullptr);
        assert(g_registerCalls == 0);
        assert(task.ProcessPed(Ped()));
        assert(!task.m_bIsFinished); // quirk
        assert(g_blendCalls == 0);
        // MakeAbortable with no anim still honours priority 2.
        assert(!task.MakeAbortable(Ped(), 1, nullptr));
        assert(task.MakeAbortable(Ped(), 2, nullptr));
        assert(!task.MakeAbortable(nullptr, 3, nullptr));
    }
    assert(g_cleanupCalls == 0);
    assert(g_setFinishCalls == 0);

    // MakeAbortable priority 2 writes -1000.0f at anim+0x34;
    // other priorities touch nothing.
    ResetFakes();
    {
        Self task(Vehicle(), 10, Utility());
        task.m_pAnim =
            reinterpret_cast<CAnimBlendAssociation*>(g_anim.b);
        Put<float>(g_anim.b, 0x34, 0.5f);
        assert(!task.MakeAbortable(Ped(), 0, nullptr));
        assert(!task.MakeAbortable(Ped(), 3, nullptr));
        assert(Get<float>(g_anim.b, 0x34) == 0.5f);
        assert(task.MakeAbortable(Ped(), 2, nullptr));
        assert(Get<float>(g_anim.b, 0x34) == -1000.0f);
        assert(Get<uint32>(g_anim.b, 0x34) == 0xC47A0000u);
        task.m_pAnim = nullptr;
    }

    // ProcessPed start path: anim started, callback armed,
    // returns false; second call with anim running is a
    // no-op false; finished returns true.
    ResetFakes();
    {
        Put<uint8>(g_handling.b, 0xDE, 3);
        Self task(Vehicle(), 10, Utility());
        assert(!task.ProcessPed(Ped()));
        assert(g_getGroupCalls == 1);
        assert(g_groupPtr == vehicleAnimGroupsStorage + 3 * 0x94);
        assert(g_groupAnimId == 389); // door 10
        assert(g_blendCalls == 1);
        assert(g_blendClump == g_clump.b);
        assert(g_blendGroup == 77 && g_blendAnimId == 389);
        assert(g_blendDelta == 4.0f);
        assert(task.m_pAnim ==
               reinterpret_cast<CAnimBlendAssociation*>(g_anim.b));
        assert(g_setFinishCalls == 1);
        assert(g_finishAnim == g_anim.b);
        assert(g_finishCallback == reinterpret_cast<void*>(
            &Self::FinishAnimCarOpenLockedDoorFromOutsideCB));
        assert(g_finishData == &task);
        assert(!task.m_bIsFinished);

        assert(!task.ProcessPed(Ped())); // anim running
        assert(g_blendCalls == 1 && g_getGroupCalls == 1);

        // Finish callback: clears anim, marks finished,
        // nothing else (no vehicle/door call exists here).
        Self::FinishAnimCarOpenLockedDoorFromOutsideCB(task.m_pAnim,
                                                       &task);
        assert(task.m_pAnim == nullptr);
        assert(task.m_bIsFinished);
        assert(task.ProcessPed(Ped())); // finished
        assert(g_blendCalls == 1);
    }

    // StartAnim anim-id selection: (door & ~1) == 10 -> 389,
    // every other door -> 390.
    ResetFakes();
    {
        const struct {
            int32 door;
            int32 animId;
        } cases[] = {{10, 389}, {11, 389}, {8, 390},  {9, 390},
                     {12, 390}, {0, 390},  {-1, 390}, {-2, 390}};
        for (const auto& c : cases) {
            Self task(Vehicle(), c.door, Utility());
            task.StartAnim(Ped());
            assert(g_blendAnimId == c.animId);
            assert(g_groupAnimId == c.animId);
            assert(g_blendDelta == 4.0f);
            task.m_pAnim = nullptr;
        }
    }

    // BlendAnimation returning null: callback still armed on
    // the null result (quirk), m_pAnim stays null so the
    // next ProcessPed retries StartAnim.
    ResetFakes();
    {
        g_blendResult = nullptr;
        Self task(Vehicle(), 8, Utility());
        assert(!task.ProcessPed(Ped()));
        assert(task.m_pAnim == nullptr);
        assert(g_setFinishCalls == 1);
        assert(g_finishAnim == nullptr);
        assert(g_finishData == &task);
        assert(!task.ProcessPed(Ped()));
        assert(g_blendCalls == 2);
    }

    // SetPedPosition: utility runs unchecked, always true.
    ResetFakes();
    {
        Self task(Vehicle(), 11, Utility());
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
        "test_task_simple_car_open_locked_door_from_outside: OK\n");
    return 0;
}
