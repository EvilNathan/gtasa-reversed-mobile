// Host tests for CTaskSimpleCarSlowDragPedOut
// (source/game/Task/TaskSimpleCarSlowDragPedOut.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front),
// the rest are strong and live only here (base
// CTaskSimple/CTask stubs must beat the weak inert ones in
// tests/collision_stubs.cpp). No libc/libm/std:: stubs
// (rand/srand are the real libc ones, seeded to pin both
// speech orders); the base-class typeinfo is provided like
// the other task tests. Reversed != verified: these tests
// pin the behaviour read from the disassembly, not device
// behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskSimpleCarSlowDragPedOut.h"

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

Raw g_vehicle, g_ped, g_occupant, g_handling, g_anim, g_utility,
    g_clump;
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
int g_passengerIndexCalls = 0;
int32 g_passengerIndexDoor = -99;
int32 g_passengerIndexResult = 0;
std::vector<int16> g_vehicleTypeResults;
int g_vehicleTypeCalls = 0;
void* g_vehicleTypeSelf = nullptr;
int g_femaleCalls = 0;
void* g_femaleSelf = nullptr;
uint8 g_femaleResult = 0;
struct SayCall {
    void* ped;
    uint16 id;
    uint32 arg;
    float volume;
};
std::vector<SayCall> g_sayCalls;
std::vector<int16> g_sayResults;
std::vector<uint32> g_doorStatusResults;
int g_getDoorStatusCalls = 0;
void* g_doorStatusSelf = nullptr;
int32 g_doorStatusDoor = -99;
int g_setDoorStatusCalls = 0;
int32 g_setDoorStatusDoor = -99;
uint32 g_setDoorStatusValue = 0;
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
    for (Raw* r : {&g_vehicle, &g_ped, &g_occupant, &g_handling,
                   &g_anim, &g_utility, &g_clump})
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
    g_passengerIndexCalls = 0;
    g_passengerIndexDoor = -99;
    g_passengerIndexResult = 0;
    g_vehicleTypeResults.clear();
    g_vehicleTypeCalls = 0;
    g_vehicleTypeSelf = nullptr;
    g_femaleCalls = 0;
    g_femaleSelf = nullptr;
    g_femaleResult = 0;
    g_sayCalls.clear();
    g_sayResults.clear();
    g_doorStatusResults.clear();
    g_getDoorStatusCalls = 0;
    g_doorStatusSelf = nullptr;
    g_doorStatusDoor = -99;
    g_setDoorStatusCalls = 0;
    g_setDoorStatusDoor = -99;
    g_setDoorStatusValue = 0;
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
using Self = CTaskSimpleCarSlowDragPedOut;

// Seed libc rand so the next rand() in ProcessPed lands on
// the wanted side of (rand() & 0x3FF) < 0x201.
void SeedRand(bool low) {
    for (unsigned seed = 1;; ++seed) {
        std::srand(seed);
        if (((std::rand() & 0x3FF) < 0x201) == low) {
            std::srand(seed);
            return;
        }
    }
}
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
__attribute__((weak)) int32 FakeComputePassengerIndex(
    const void*, int32 door)
    asm("_ZN13CCarEnterExit32ComputePassengerIndexFromCarDoorERK8CVehiclei");
__attribute__((weak)) int32 FakeComputePassengerIndex(
    const void*, int32 door) {
    ++g_passengerIndexCalls;
    g_passengerIndexDoor = door;
    return g_passengerIndexResult;
}
__attribute__((weak)) int16 FakeGetVehicleTypeForAudio(void* self)
    asm("_ZN21CAEVehicleAudioEntity22GetVehicleTypeForAudioEv");
__attribute__((weak)) int16 FakeGetVehicleTypeForAudio(void* self) {
    g_vehicleTypeSelf = self;
    const int16 result =
        g_vehicleTypeCalls <
                static_cast<int>(g_vehicleTypeResults.size())
            ? g_vehicleTypeResults[g_vehicleTypeCalls]
            : 0;
    ++g_vehicleTypeCalls;
    return result;
}
__attribute__((weak)) uint8 FakeIsPedFemaleForAudio(void* self)
    asm("_ZN23CAEPedSpeechAudioEntity19IsPedFemaleForAudioEv");
__attribute__((weak)) uint8 FakeIsPedFemaleForAudio(void* self) {
    ++g_femaleCalls;
    g_femaleSelf = self;
    return g_femaleResult;
}
__attribute__((weak)) int16 FakeSay(void* ped, uint16 id,
                                    uint32 arg, float volume,
                                    uint8, uint8, uint8)
    asm("_ZN4CPed3SayEtjfhhh");
__attribute__((weak)) int16 FakeSay(void* ped, uint16 id,
                                    uint32 arg, float volume,
                                    uint8, uint8, uint8) {
    const std::size_t index = g_sayCalls.size();
    g_sayCalls.push_back({ped, id, arg, volume});
    return index < g_sayResults.size() ? g_sayResults[index] : 0;
}
__attribute__((weak)) uint32 FakeGetDoorStatus(const void* self,
                                               int32 door)
    asm("_ZNK14CDamageManager13GetDoorStatusEi");
__attribute__((weak)) uint32 FakeGetDoorStatus(const void* self,
                                               int32 door) {
    g_doorStatusSelf = const_cast<void*>(self);
    g_doorStatusDoor = door;
    const uint32 result =
        g_getDoorStatusCalls <
                static_cast<int>(g_doorStatusResults.size())
            ? g_doorStatusResults[g_getDoorStatusCalls]
            : 0;
    ++g_getDoorStatusCalls;
    return result;
}
__attribute__((weak)) void FakeSetDoorStatus(void*, int32 door,
                                             uint32 status)
    asm("_ZN14CDamageManager13SetDoorStatusEij");
__attribute__((weak)) void FakeSetDoorStatus(void*, int32 door,
                                             uint32 status) {
    ++g_setDoorStatusCalls;
    g_setDoorStatusDoor = door;
    g_setDoorStatusValue = status;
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
        assert(task.m_pUtility == Utility());
        assert(task.m_bQuitAfterDraggingPedOut);
        assert(g_registerCalls == 1);
        assert(g_registerVehicle == g_vehicle.b);
        assert(g_registerRef ==
               reinterpret_cast<void**>(&task.m_pTargetVehicle));
        assert(task.GetTaskType() == 820);

        task.m_bIsFinished = true;
        task.m_pAnim = Anim();
        // Poked quit byte > 1 survives Clone raw (quirk).
        reinterpret_cast<uint8&>(task.m_bQuitAfterDraggingPedOut) =
            7;
        CTask* clone = task.Clone();
        assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x40);
        Self* c = static_cast<Self*>(clone);
        assert(!c->m_bIsFinished); // not copied (quirk)
        assert(c->m_pAnim == nullptr);
        assert(c->m_pTargetVehicle == Vehicle());
        assert(c->m_iTargetDoor == 9);
        assert(c->m_pUtility == Utility());
        assert(reinterpret_cast<uint8&>(
                   c->m_bQuitAfterDraggingPedOut) == 7);
        assert(g_registerCalls == 2);
        delete clone;
        assert(g_deleteCalls == 1);
        assert(g_cleanupCalls == 1); // clone had no anim
        assert(g_setFinishCalls == 0);
    }
    // Dtor with anim resets the finish callback; null vehicle
    // registers/cleans nothing.
    assert(g_cleanupCalls == 2);
    assert(g_setFinishCalls == 1);
    assert(g_finishAnim == g_anim.b);
    assert(g_finishData == nullptr);
    ResetFakes();
    {
        Self task(nullptr, 10, nullptr, false);
        assert(g_registerCalls == 0);
        assert(!task.m_bQuitAfterDraggingPedOut);
    }
    assert(g_cleanupCalls == 0);
    assert(g_setFinishCalls == 0);
    assert(g_baseDtorCalls == 1);

    // ComputeAnimID: table doors write, others leave animId
    // and feed it to GetGroup (quirk).
    ResetFakes();
    Put<uint8>(g_handling.b, 0xDE, 3);
    {
        const struct {
            int32 door, animId;
        } cases[] = {{8, 365}, {9, 365}, {10, 364},
                     {11, 364}, {18, 366}};
        for (const auto& tc : cases) {
            Self task(Vehicle(), tc.door, Utility(), false);
            int32 group = -1, animId = 4242;
            task.ComputeAnimID(group, animId);
            assert(animId == tc.animId);
            assert(group == 77);
            assert(g_groupAnimId == tc.animId);
            assert(g_groupPtr ==
                   vehicleAnimGroupsStorage + 3 * 0x94);
        }
        for (int32 door : {0, 7, 12, 17, 19, 100, -5}) {
            Self task(Vehicle(), door, Utility(), false);
            int32 group = -1, animId = 4242;
            task.ComputeAnimID(group, animId);
            assert(animId == 4242); // untouched (quirk)
            assert(group == 77);
            assert(g_groupAnimId == 4242);
        }
    }

    // MakeAbortable: only priority 2.
    ResetFakes();
    {
        Self task(Vehicle(), 18, Utility(), false);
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
        assert(g_openDoorDoor == 18);
        assert(g_openDoorGroup == 77);
        assert(g_openDoorAnimId == 366);
        assert(g_openDoorTime == 1.0f);
        // No vehicle: still true, no door call.
        Self noVehicle(nullptr, 10, Utility(), false);
        assert(noVehicle.MakeAbortable(Ped(), 2, nullptr));
        assert(g_openDoorCalls == 1);
    }

    // StartAnim: door anim ids, blend, callback, unchecked
    // result.
    ResetFakes();
    {
        Self task(Vehicle(), 11, Utility(), false);
        task.StartAnim(Ped());
        assert(g_blendCalls == 1);
        assert(g_blendClump == g_clump.b);
        assert(g_blendGroup == 77);
        assert(g_blendAnimId == 364);
        assert(g_blendDelta == 1000.0f);
        assert(task.m_pAnim == Anim());
        assert(g_setFinishCalls == 1);
        assert(g_finishAnim == g_anim.b);
        assert(g_finishCallback == reinterpret_cast<void*>(
                                       &Self::
                                           FinishAnimCarSlowDragPedOutCB));
        assert(g_finishData == &task);
        Self other(Vehicle(), 8, Utility(), false);
        other.StartAnim(Ped());
        assert(g_blendAnimId == 365);
    }

    // SetPedPosition: utility forwarded unchecked, always
    // true.
    ResetFakes();
    {
        Self task(Vehicle(), 10, Utility(), false);
        task.m_pAnim = Anim();
        assert(task.SetPedPosition(Ped()));
        assert(g_utilityCalls == 1);
        assert(g_utilitySelf == g_utility.b);
        assert(g_utilityPed == g_ped.b);
        assert(g_utilityVehicle == g_vehicle.b);
        assert(g_utilityAnim == g_anim.b);
    }

    // ProcessPed early-outs.
    ResetFakes();
    {
        Self finished(Vehicle(), 10, Utility(), false);
        finished.m_bIsFinished = true;
        assert(finished.ProcessPed(Ped()));
        Self noVehicle(nullptr, 10, Utility(), false);
        assert(noVehicle.ProcessPed(Ped()));
        assert(!noVehicle.m_bIsFinished);
        for (uint8 group : {0x0F, 0x18}) {
            Put<uint8>(g_handling.b, 0xDE, group);
            Self task(Vehicle(), 10, Utility(), false);
            assert(task.ProcessPed(Ped()));
            assert(g_blendCalls == 0);
        }
        Put<uint8>(g_handling.b, 0xDE, 0x10);
        Self door8(Vehicle(), 8, Utility(), false);
        assert(door8.ProcessPed(Ped()));
        assert(g_blendCalls == 0);
    }

    // ProcessPed with anim: ProcessOpenDoor at anim time.
    ResetFakes();
    Put<uint8>(g_handling.b, 0xDE, 0x10); // door != 8: proceeds
    Put<float>(g_anim.b, 0x38, 0.25f);
    {
        Self task(Vehicle(), 10, Utility(), false);
        task.m_pAnim = Anim();
        assert(!task.ProcessPed(Ped()));
        assert(g_blendCalls == 0);
        assert(g_openDoorCalls == 1);
        assert(g_openDoorPed == g_ped.b);
        assert(g_openDoorAnimId == 364);
        assert(g_openDoorTime == 0.25f);
    }

    // ProcessPed starts anim, no occupant: no speech, then
    // the ProcessOpenDoor tail.
    ResetFakes();
    Put<float>(g_anim.b, 0x38, 0.5f);
    {
        Self task(Vehicle(), 9, Utility(), false);
        assert(!task.ProcessPed(Ped()));
        assert(g_blendCalls == 1);
        assert(g_blendAnimId == 365);
        assert(task.m_pAnim == Anim());
        assert(g_setFinishCalls == 1);
        assert(g_passengerIndexCalls == 1);
        assert(g_passengerIndexDoor == 9);
        assert(g_sayCalls.empty());
        assert(g_openDoorCalls == 1);
        assert(g_openDoorTime == 0.5f);
    }

    // Speech, rand low: SayJacked first (occupant, type != 0
    // -> 0x77); success skips SayJacking.
    ResetFakes();
    Put<void*>(g_vehicle.b, 0x5A0, g_occupant.b); // door 10 driver
    g_vehicleTypeResults = {2};
    g_sayResults = {0};
    SeedRand(true);
    {
        Self task(Vehicle(), 10, Utility(), false);
        assert(!task.ProcessPed(Ped()));
        assert(g_passengerIndexCalls == 0); // door 10: driver slot
        assert(g_vehicleTypeCalls == 1);
        assert(g_vehicleTypeSelf == g_vehicle.b + 0x198);
        assert(g_sayCalls.size() == 1);
        assert(g_sayCalls[0].ped == g_occupant.b);
        assert(g_sayCalls[0].id == 0x77);
        assert(g_sayCalls[0].arg == 0);
        assert(g_sayCalls[0].volume == 1.0f);
        assert(g_openDoorCalls == 1);
    }
    // Speech, rand low, SayJacked fails (-1): SayJacking with
    // re-queried type 0/0 and female occupant -> 0x7A.
    ResetFakes();
    Put<void*>(g_vehicle.b, 0x5A0, g_occupant.b);
    g_vehicleTypeResults = {0, 0, 0};
    g_femaleResult = 1;
    g_sayResults = {-1, 0};
    SeedRand(true);
    {
        Self task(Vehicle(), 10, Utility(), false);
        assert(!task.ProcessPed(Ped()));
        assert(g_sayCalls.size() == 2);
        assert(g_sayCalls[0].ped == g_occupant.b);
        assert(g_sayCalls[0].id == 0x76); // type 0
        assert(g_sayCalls[1].ped == g_ped.b);
        assert(g_sayCalls[1].id == 0x7A);
        assert(g_vehicleTypeCalls == 3); // re-queried, not cached
        assert(g_femaleCalls == 1);
        assert(g_femaleSelf == g_occupant.b + 0x340);
    }
    // Speech, rand high: SayJacking first, type 1 -> 0x79;
    // failure falls through to SayJacked (re-queried type).
    ResetFakes();
    g_passengerIndexResult = 2;
    Put<void*>(g_vehicle.b, 0x5A8 + 2 * 8, g_occupant.b);
    g_vehicleTypeResults = {1, 3};
    g_sayResults = {-1, 0};
    SeedRand(false);
    {
        Self task(Vehicle(), 11, Utility(), false);
        assert(!task.ProcessPed(Ped()));
        assert(g_passengerIndexCalls == 1);
        assert(g_sayCalls.size() == 2);
        assert(g_sayCalls[0].ped == g_ped.b);
        assert(g_sayCalls[0].id == 0x79);
        assert(g_sayCalls[1].ped == g_occupant.b);
        assert(g_sayCalls[1].id == 0x77);
        assert(g_vehicleTypeCalls == 2);
    }
    // Speech, rand high, SayJacking type 2/2 -> 0x7C, success
    // skips SayJacked; male path 0x7B covered via type 0/0.
    ResetFakes();
    Put<void*>(g_vehicle.b, 0x5A0, g_occupant.b);
    g_vehicleTypeResults = {2, 2};
    g_sayResults = {5};
    SeedRand(false);
    {
        Self task(Vehicle(), 10, Utility(), false);
        assert(!task.ProcessPed(Ped()));
        assert(g_sayCalls.size() == 1);
        assert(g_sayCalls[0].id == 0x7C);
        assert(g_femaleCalls == 0);
    }
    ResetFakes();
    Put<void*>(g_vehicle.b, 0x5A0, g_occupant.b);
    g_vehicleTypeResults = {0, 0};
    g_femaleResult = 0;
    g_sayResults = {5};
    SeedRand(false);
    {
        Self task(Vehicle(), 10, Utility(), false);
        assert(!task.ProcessPed(Ped()));
        assert(g_sayCalls.size() == 1);
        assert(g_sayCalls[0].id == 0x7B);
    }

    // FinishCB: finished flag, ProcessOpenDoor(nullptr,...),
    // door-status bump with triple GetDoorStatus (quirk).
    ResetFakes();
    g_doorStatusResults = {0, 4}; // first 0 -> set third+1
    {
        Self task(Vehicle(), 10, Utility(), false);
        task.m_pAnim = Anim();
        Self::FinishAnimCarSlowDragPedOutCB(Anim(), &task);
        assert(task.m_bIsFinished);
        assert(task.m_pAnim == nullptr);
        assert(g_openDoorCalls == 1);
        assert(g_openDoorPed == nullptr);
        assert(g_openDoorTime == 1.0f);
        assert(g_getDoorStatusCalls == 2);
        assert(g_doorStatusSelf == g_vehicle.b + 0x758);
        assert(g_doorStatusDoor == 10);
        assert(g_setDoorStatusCalls == 1);
        assert(g_setDoorStatusDoor == 10);
        assert(g_setDoorStatusValue == 5);
    }
    // First nonzero, second 2 -> proceed; third feeds the set.
    ResetFakes();
    g_doorStatusResults = {1, 2, 7};
    {
        Self task(Vehicle(), 9, Utility(), false);
        Self::FinishAnimCarSlowDragPedOutCB(nullptr, &task);
        assert(g_getDoorStatusCalls == 3);
        assert(g_setDoorStatusCalls == 1);
        assert(g_setDoorStatusValue == 8);
    }
    // First nonzero, second not 2 -> no set.
    ResetFakes();
    g_doorStatusResults = {1, 3};
    {
        Self task(Vehicle(), 9, Utility(), false);
        Self::FinishAnimCarSlowDragPedOutCB(nullptr, &task);
        assert(g_getDoorStatusCalls == 2);
        assert(g_setDoorStatusCalls == 0);
    }
    // vehicle+0x734 nonzero -> no door-status work at all.
    ResetFakes();
    Put<int32>(g_vehicle.b, 0x734, 1);
    {
        Self task(Vehicle(), 9, Utility(), false);
        Self::FinishAnimCarSlowDragPedOutCB(nullptr, &task);
        assert(g_openDoorCalls == 1);
        assert(g_getDoorStatusCalls == 0);
        assert(g_setDoorStatusCalls == 0);
    }
    // No vehicle: flags only.
    ResetFakes();
    {
        Self task(nullptr, 9, Utility(), false);
        task.m_pAnim = Anim();
        Self::FinishAnimCarSlowDragPedOutCB(Anim(), &task);
        assert(task.m_bIsFinished);
        assert(task.m_pAnim == nullptr);
        assert(g_openDoorCalls == 0);
    }

    std::printf("test_task_simple_car_slow_drag_ped_out: OK\n");
    return 0;
}
