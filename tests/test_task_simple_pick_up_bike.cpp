// Host tests for CTaskSimplePickUpBike
// (source/game/Task/TaskSimplePickUpBike.cpp). Recording fakes
// for every external; stubs for already-reversed symbols are
// weak (attribute in front, out-of-line definitions), the rest
// are strong and live only here (base CTaskSimple/CTask stubs
// must beat the weak inert ones in tests/collision_stubs.cpp).
// No libc/libm/std:: stubs; the base-class typeinfo is
// provided like the other task tests. Reversed != verified:
// these tests pin the behaviour read from the disassembly, not
// device behaviour.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>

#include "game/Task/TaskSimplePickUpBike.h"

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

Raw g_vehicle, g_ped, g_handling, g_anim, g_utility, g_clump,
    g_matrix;
std::size_t g_allocSize = 0;
int g_allocCalls = 0, g_deleteCalls = 0;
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

void ResetFakes() {
    for (Raw* r : {&g_vehicle, &g_ped, &g_handling, &g_anim,
                   &g_utility, &g_clump, &g_matrix})
        std::memset(r->b, 0, sizeof(r->b));
    std::memset(vehicleAnimGroupsStorage, 0, 0x94 * 256);
    Put<void*>(g_vehicle.b, 0x18, g_matrix.b);
    Put<void*>(g_vehicle.b, 0x4A8, g_handling.b);
    Put<void*>(g_ped.b, 0x20, g_clump.b);
    g_allocSize = 0;
    g_allocCalls = g_deleteCalls = 0;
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
using Self = CTaskSimplePickUpBike;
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
    ++g_allocCalls;
    g_allocSize = size;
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
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21"
        "CAnimBlendAssociationPv");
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
} // extern "C"

// Base typeinfo, like the other task tests.
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");

int main() {
    // Ctor / GetTaskType / Clone / dtor.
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
        assert(task.GetTaskType() == 804);

        task.m_bIsFinished = true;
        task.m_pAnim = Anim();
        CTask* clone = task.Clone();
        assert(g_allocCalls == 1 && g_allocSize == 0x38);
        Self* c = static_cast<Self*>(clone);
        assert(!c->m_bIsFinished); // not copied (quirk)
        assert(c->m_pAnim == nullptr);
        assert(c->m_pTargetVehicle == Vehicle());
        assert(c->m_iTargetDoor == 10);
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

    // Dtor with anim: default callback armed, anim not nulled
    // by the dtor itself (checked via the callback record).
    ResetFakes();
    {
        Self task(Vehicle(), 11, Utility());
        task.m_pAnim = Anim();
    }
    assert(g_cleanupCalls == 1);
    assert(g_setFinishCalls == 1);
    assert(g_finishAnim == g_anim.b);
    assert(g_finishCallback ==
           reinterpret_cast<void*>(&FakeDefaultAnimCB));
    assert(g_finishData == nullptr);

    // Null vehicle: no register/cleanup; ProcessPed true
    // without finishing (MakeAbortable priority 2 would
    // dereference the null vehicle in the original, so it is
    // not exercised here).
    ResetFakes();
    {
        Self task(nullptr, 10, nullptr);
        assert(g_registerCalls == 0);
        assert(task.ProcessPed(Ped()));
        assert(!task.m_bIsFinished);
        assert(g_blendCalls == 0);
        assert(!task.MakeAbortable(Ped(), 1, nullptr));
        assert(!task.MakeAbortable(Ped(), 3, nullptr));
    }
    assert(g_cleanupCalls == 0);

    // MakeAbortable: only priority 2 acts; kills the anim,
    // clears vehicle flag bit 3 (other bits kept), leaves
    // m_pAnim and its callback alone.
    ResetFakes();
    {
        Self task(Vehicle(), 10, Utility());
        task.m_pAnim = Anim();
        Put<float>(g_anim.b, 0x34, 0.5f);
        Put<uint8>(g_vehicle.b, 0x800, 0xFF);
        assert(!task.MakeAbortable(Ped(), 0, nullptr));
        assert(!task.MakeAbortable(Ped(), 1, nullptr));
        assert(!task.MakeAbortable(Ped(), 3, nullptr));
        assert(Get<float>(g_anim.b, 0x34) == 0.5f);
        assert(Get<uint8>(g_vehicle.b, 0x800) == 0xFF);
        assert(task.MakeAbortable(Ped(), 2, nullptr));
        assert(Get<float>(g_anim.b, 0x34) == -1000.0f);
        assert(Get<uint8>(g_vehicle.b, 0x800) == 0xF7);
        assert(task.m_pAnim == Anim());
        assert(g_setFinishCalls == 0);
        // Priority 2 with no anim still clears the bit.
        task.m_pAnim = nullptr;
        Put<uint8>(g_vehicle.b, 0x800, 0x08);
        assert(task.MakeAbortable(Ped(), 2, nullptr));
        assert(Get<uint8>(g_vehicle.b, 0x800) == 0x00);
    }

    // StartAnim anim-id table: door 10/11 vs others, sign of
    // the matrix float (zero/NaN fall to 353/354), group
    // pointer from the handling byte, blend delta 8.0f,
    // finish callback armed with this as data.
    ResetFakes();
    Put<uint8>(g_handling.b, 0xDE, 3);
    {
        const float nan = std::nan("");
        const struct {
            int32 door;
            float up;
            int32 animId;
        } cases[] = {{10, 1.0f, 351},  {11, 0.5f, 351},
                     {10, -1.0f, 353}, {11, 0.0f, 353},
                     {10, nan, 353},   {8, -1.0f, 352},
                     {9, -0.5f, 352},  {8, 1.0f, 354},
                     {12, 0.0f, 354},  {0, nan, 354},
                     {-2, -1.0f, 352}, {18, 2.0f, 354}};
        for (auto c : cases) {
            Put<float>(g_matrix.b, 0x08, c.up);
            Self task(Vehicle(), c.door, Utility());
            task.StartAnim(Ped());
            assert(g_groupAnimId == c.animId);
            assert(g_groupPtr ==
                   vehicleAnimGroupsStorage + 3 * 0x94);
            assert(g_blendClump == g_clump.b);
            assert(g_blendGroup == 77);
            assert(g_blendAnimId == c.animId);
            assert(g_blendDelta == 8.0f);
            assert(task.m_pAnim == Anim());
            assert(g_finishAnim == g_anim.b);
            assert(g_finishCallback ==
                   reinterpret_cast<void*>(
                       &Self::FinishAnimPickUpBikeCB));
            assert(g_finishData == &task);
            task.m_pAnim = nullptr;
        }
        assert(g_getGroupCalls ==
               static_cast<int>(sizeof(cases) / sizeof(cases[0])));
    }

    // FinishAnimPickUpBikeCB: clears anim, sets finished;
    // association argument unused.
    ResetFakes();
    {
        Self task(Vehicle(), 10, Utility());
        task.m_pAnim = Anim();
        Self::FinishAnimPickUpBikeCB(nullptr, &task);
        assert(task.m_pAnim == nullptr);
        assert(task.m_bIsFinished);
        assert(task.ProcessPed(Ped())); // finished -> true
        assert(g_blendCalls == 0);
    }

    // ProcessPed starts the anim when none is running, then
    // returns false; with the fresh anim past the threshold
    // it also sets vehicle flag bit 3 in the same call.
    ResetFakes();
    Put<float>(g_matrix.b, 0x08, 1.0f);
    Put<int16>(g_anim.b, 0x44, 351);
    Put<float>(g_anim.b, 0x38, 0.5f);
    {
        Self task(Vehicle(), 10, Utility());
        assert(!task.ProcessPed(Ped()));
        assert(g_blendCalls == 1);
        assert(task.m_pAnim == Anim());
        assert(Get<uint8>(g_vehicle.b, 0x800) == 0x08);
        // Bit already set: no re-check, still false, no new
        // anim started.
        Put<float>(g_anim.b, 0x38, 0.0f);
        assert(!task.ProcessPed(Ped()));
        assert(g_blendCalls == 1);
        assert(Get<uint8>(g_vehicle.b, 0x800) == 0x08);
        task.m_pAnim = nullptr;
    }

    // ProcessPed threshold table with a running anim: ids
    // 351..354 set bit 3 only when time > 0.4667f; other ids
    // and NaN time never do. Always false while unfinished.
    ResetFakes();
    {
        const float nan = std::nan("");
        const struct {
            int16 id;
            float time;
            bool sets;
        } cases[] = {{350, 1.0f, false}, {351, 0.4667f, false},
                     {351, 0.47f, true},  {352, 1.0f, true},
                     {353, 0.4667f, false}, {353, 0.47f, true},
                     {354, 1.0f, true},   {355, 1.0f, false},
                     {351, nan, false},   {354, nan, false},
                     {-1, 1.0f, false}};
        for (auto c : cases) {
            Put<uint8>(g_vehicle.b, 0x800, 0xF0);
            Put<int16>(g_anim.b, 0x44, c.id);
            Put<float>(g_anim.b, 0x38, c.time);
            Self task(Vehicle(), 10, Utility());
            task.m_pAnim = Anim();
            assert(!task.ProcessPed(Ped()));
            assert(Get<uint8>(g_vehicle.b, 0x800) ==
                   (c.sets ? 0xF8 : 0xF0));
            assert(g_blendCalls == 0);
            task.m_pAnim = nullptr;
        }
    }

    // BlendAnimation returning null: SetFinishCallback still
    // called with null (quirk), ProcessPed returns false and
    // sets no flag bit.
    ResetFakes();
    g_blendResult = nullptr;
    {
        Self task(Vehicle(), 10, Utility());
        assert(!task.ProcessPed(Ped()));
        assert(g_blendCalls == 1);
        assert(task.m_pAnim == nullptr);
        assert(g_setFinishCalls == 1);
        assert(g_finishAnim == nullptr);
        assert(g_finishData == &task);
        assert(Get<uint8>(g_vehicle.b, 0x800) == 0x00);
    }

    // SetPedPosition forwards ped/vehicle/anim to the utility
    // and always returns true.
    ResetFakes();
    {
        Self task(Vehicle(), 10, Utility());
        task.m_pAnim = Anim();
        assert(task.SetPedPosition(Ped()));
        assert(g_utilityCalls == 1);
        assert(g_utilitySelf == g_utility.b);
        assert(g_utilityPed == g_ped.b);
        assert(g_utilityVehicle == g_vehicle.b);
        assert(g_utilityAnim == g_anim.b);
        task.m_pAnim = nullptr;
    }

    std::printf("test_task_simple_pick_up_bike: ok\n");
    return 0;
}
