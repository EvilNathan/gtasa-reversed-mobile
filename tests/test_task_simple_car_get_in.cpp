// Host tests for CTaskSimpleCarGetIn
// (source/game/Task/TaskSimpleCarGetIn.cpp). Recording fakes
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

#include "game/Task/TaskSimpleCarGetIn.h"

extern "C" {
// Strong: not defined by any reversed TU yet.
char vehicleAnimGroupsStorage[0x94 * 256]
    asm("_ZN21CVehicleAnimGroupData19m_vehicleAnimGroupsE");
float bmxForceMultStorage asm("BMX_PUSHOFF_FORCE_MULT");
float bmxStartFrameStorage asm("BMX_PUSHOFF_START_FRAME");
// Weak: already reversed (CCheat/CTimer data).
__attribute__((weak)) uint8 cheatsStorage[256]
    asm("_ZN6CCheat15m_aCheatsActiveE");
__attribute__((weak)) float timeStepStorage
    asm("_ZN6CTimer12ms_fTimeStepE");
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
    g_matrix, g_hierarchy;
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
int g_removeWeaponCalls = 0;
void* g_removeWeaponPed = nullptr;
int32 g_removeWeaponArg = -99;
int g_isPlayerCalls = 0;
bool g_isPlayerResult = false;
int g_applyForceCalls = 0;
void* g_applyForceVehicle = nullptr;
CVector g_applyForceVec;
int g_doorQueryCalls[40] = {};
int32 g_doorQueryArg[40] = {};
bool g_doorQueryResult[40] = {};

bool FakeDoorQuery38(void*, int32 door) {
    ++g_doorQueryCalls[38];
    g_doorQueryArg[38] = door;
    return g_doorQueryResult[38];
}
bool FakeDoorQuery39(void*, int32 door) {
    ++g_doorQueryCalls[39];
    g_doorQueryArg[39] = door;
    return g_doorQueryResult[39];
}

void ResetFakes() {
    for (Raw* r : {&g_vehicle, &g_ped, &g_handling, &g_anim,
                   &g_utility, &g_clump, &g_matrix,
                   &g_hierarchy})
        std::memset(r->b, 0, sizeof(r->b));
    std::memset(vehicleAnimGroupsStorage, 0, 0x94 * 256);
    std::memset(cheatsStorage, 0, sizeof(cheatsStorage));
    std::memset(g_vtable, 0, sizeof(g_vtable));
    g_vtable[38] = reinterpret_cast<void*>(&FakeDoorQuery38);
    g_vtable[39] = reinterpret_cast<void*>(&FakeDoorQuery39);
    Put<void*>(g_vehicle.b, 0, g_vtable);
    Put<void*>(g_vehicle.b, 0x18, g_matrix.b);
    Put<void*>(g_vehicle.b, 0x4A8, g_handling.b);
    Put<void*>(g_ped.b, 0x20, g_clump.b);
    Put<void*>(g_anim.b, 0x28, g_hierarchy.b);
    bmxForceMultStorage = 2.0f;
    bmxStartFrameStorage = 30.0f; // /30 == 1.0f threshold
    timeStepStorage = 0.5f;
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
    g_removeWeaponCalls = 0;
    g_removeWeaponPed = nullptr;
    g_removeWeaponArg = -99;
    g_isPlayerCalls = 0;
    g_isPlayerResult = false;
    g_applyForceCalls = 0;
    g_applyForceVehicle = nullptr;
    g_applyForceVec = CVector();
    std::memset(g_doorQueryCalls, 0, sizeof(g_doorQueryCalls));
    std::memset(g_doorQueryArg, 0, sizeof(g_doorQueryArg));
    std::memset(g_doorQueryResult, 0, sizeof(g_doorQueryResult));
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
using Self = CTaskSimpleCarGetIn;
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
__attribute__((weak)) void FakeRemoveWeapon(void* ped, int32 arg)
    asm("_ZN4CPed31RemoveWeaponWhenEnteringVehicleEi");
__attribute__((weak)) void FakeRemoveWeapon(void* ped, int32 arg) {
    ++g_removeWeaponCalls;
    g_removeWeaponPed = ped;
    g_removeWeaponArg = arg;
}
__attribute__((weak)) bool FakeIsPlayer(const void*)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) bool FakeIsPlayer(const void*) {
    ++g_isPlayerCalls;
    return g_isPlayerResult;
}
__attribute__((weak)) void FakeApplyMoveForce(void* vehicle,
                                              CVector force)
    asm("_ZN9CPhysical14ApplyMoveForceE7CVector");
__attribute__((weak)) void FakeApplyMoveForce(void* vehicle,
                                              CVector force) {
    ++g_applyForceCalls;
    g_applyForceVehicle = vehicle;
    g_applyForceVec = force;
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
        assert(task.m_pAnim == nullptr);
        assert(task.m_pTargetVehicle == Vehicle());
        assert(task.GetTargetVehicle() == Vehicle());
        assert(task.m_iTargetDoor == 9);
        assert(task.m_pUtility == Utility());
        assert(g_registerCalls == 1);
        assert(g_registerVehicle == g_vehicle.b);
        assert(g_registerRef ==
               reinterpret_cast<void**>(&task.m_pTargetVehicle));
        assert(task.GetTaskType() == 807);

        task.m_bIsFinished = true;
        task.m_pAnim = Anim();
        CTask* clone = task.Clone();
        assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x48);
        Self* c = static_cast<Self*>(clone);
        assert(!c->m_bIsFinished); // not copied (quirk)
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
        assert(g_removeWeaponCalls == 0);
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

    // StartAnim door table, group pointer from the handling
    // byte, blend delta 4.0f, finish callback armed.
    ResetFakes();
    Put<uint8>(g_handling.b, 0xDE, 3);
    {
        const struct {
            int32 door, animId;
        } cases[] = {{8, 360}, {9, 362},  {10, 359}, {11, 361},
                     {12, 359}, {17, 359}, {18, 363}, {0, 359},
                     {-1, 359}};
        for (auto c : cases) {
            Self task(Vehicle(), c.door, Utility());
            task.StartAnim(Ped());
            assert(g_groupAnimId == c.animId);
            assert(g_groupPtr ==
                   vehicleAnimGroupsStorage + 3 * 0x94);
            assert(g_blendClump == g_clump.b);
            assert(g_blendGroup == 77);
            assert(g_blendAnimId == c.animId);
            assert(g_blendDelta == 4.0f);
            assert(task.m_pAnim == Anim());
            assert(g_finishAnim == g_anim.b);
            assert(g_finishCallback == reinterpret_cast<void*>(
                                           &Self::FinishAnimCarGetInCB));
            assert(g_finishData == &task);
            task.m_pAnim = nullptr;
        }
        assert(g_doorQueryCalls[38] == 0);
        assert(g_doorQueryCalls[39] == 0);
    }

    // Assoc group 107 + door 10: slot 39 true -> 88 (slot 38
    // not called); slot 39 false + slot 38 false -> 88; both
    // favourable -> 107 kept. Other doors keep 107 unchecked.
    ResetFakes();
    g_groupResult = 107;
    {
        Self task(Vehicle(), 10, Utility());
        g_doorQueryResult[39] = true;
        task.StartAnim(Ped());
        assert(g_blendGroup == 88);
        assert(g_doorQueryCalls[39] == 1);
        assert(g_doorQueryArg[39] == 10);
        assert(g_doorQueryCalls[38] == 0);
        task.m_pAnim = nullptr;

        g_doorQueryResult[39] = false;
        g_doorQueryResult[38] = false;
        task.StartAnim(Ped());
        assert(g_blendGroup == 88);
        assert(g_doorQueryCalls[38] == 1);
        assert(g_doorQueryArg[38] == 10);
        task.m_pAnim = nullptr;

        g_doorQueryResult[38] = true;
        task.StartAnim(Ped());
        assert(g_blendGroup == 107);
        task.m_pAnim = nullptr;
    }
    {
        Self task(Vehicle(), 9, Utility());
        const int q38 = g_doorQueryCalls[38];
        const int q39 = g_doorQueryCalls[39];
        task.StartAnim(Ped());
        assert(g_blendGroup == 107);
        assert(g_doorQueryCalls[38] == q38);
        assert(g_doorQueryCalls[39] == q39);
        task.m_pAnim = nullptr;
    }

    // Finished ProcessPed: weapon removal always; flags only
    // with cheat byte + player.
    ResetFakes();
    {
        Self task(Vehicle(), 8, Utility());
        task.m_bIsFinished = true;
        Put<uint32>(g_vehicle.b, 0x64, 0x1);
        Put<uint64>(g_vehicle.b, 0x568, 0x200000 | 0x4);
        assert(task.ProcessPed(Ped()));
        assert(g_removeWeaponCalls == 1);
        assert(g_removeWeaponPed == g_ped.b);
        assert(g_removeWeaponArg == 0);
        assert(g_isPlayerCalls == 0); // cheat off: short-circuit
        assert(Get<uint32>(g_vehicle.b, 0x64) == 0x1);

        cheatsStorage[0x3C] = 1;
        g_isPlayerResult = false;
        assert(task.ProcessPed(Ped()));
        assert(g_isPlayerCalls == 1);
        assert(Get<uint32>(g_vehicle.b, 0x64) == 0x1);
        assert(Get<uint64>(g_vehicle.b, 0x568) == (0x200000 | 0x4));

        g_isPlayerResult = true;
        assert(task.ProcessPed(Ped()));
        assert(Get<uint32>(g_vehicle.b, 0x64) ==
               (0x1 | 0x800000 | 0x40000));
        assert(Get<uint64>(g_vehicle.b, 0x568) == 0x4);
    }

    // Unfinished ProcessPed: starts anim, non-BMX type
    // returns false with no force.
    ResetFakes();
    {
        Self task(Vehicle(), 8, Utility());
        Put<int32>(g_vehicle.b, 0x738, 0);
        assert(!task.ProcessPed(Ped()));
        assert(g_blendCalls == 1);
        assert(task.m_pAnim == Anim());
        assert(g_applyForceCalls == 0);
        // Second call: anim already running, not restarted.
        assert(!task.ProcessPed(Ped()));
        assert(g_blendCalls == 1);
        task.m_pAnim = nullptr;
    }

    // BMX push-off gates and force math:
    // scale = 2.0 * 3.0 (vehicle+0xB0) * 0.5 = 3.0.
    ResetFakes();
    {
        Self task(Vehicle(), 8, Utility());
        task.m_pAnim = Anim();
        Put<int32>(g_vehicle.b, 0x738, 10);
        Put<float>(g_vehicle.b, 0xB0, 3.0f);
        Put<float>(g_matrix.b, 0x10, 1.0f);
        Put<float>(g_matrix.b, 0x14, 2.0f);
        Put<float>(g_matrix.b, 0x18, -1.0f);
        Put<int16>(g_anim.b, 0x44, 360);
        Put<float>(g_anim.b, 0x38, 2.0f); // > 30/30

        Put<uint8>(g_anim.b, 0x46, 0); // flag bit clear
        assert(!task.ProcessPed(Ped()));
        assert(g_applyForceCalls == 0);

        Put<uint8>(g_anim.b, 0x46, 1);
        Put<int16>(g_anim.b, 0x44, 363); // outside 359..362
        assert(!task.ProcessPed(Ped()));
        assert(g_applyForceCalls == 0);
        Put<int16>(g_anim.b, 0x44, 358);
        assert(!task.ProcessPed(Ped()));
        assert(g_applyForceCalls == 0);

        Put<int16>(g_anim.b, 0x44, 362);
        Put<float>(g_anim.b, 0x38, 1.0f); // == threshold: no
        assert(!task.ProcessPed(Ped()));
        assert(g_applyForceCalls == 0);

        Put<float>(g_anim.b, 0x38, 1.5f);
        assert(!task.ProcessPed(Ped())); // still false (quirk)
        assert(g_applyForceCalls == 1);
        assert(g_applyForceVehicle == g_vehicle.b);
        assert(g_applyForceVec.x == 3.0f);
        assert(g_applyForceVec.y == 6.0f);
        assert(g_applyForceVec.z == -3.0f);
        task.m_pAnim = nullptr;
    }

    // BMX type but BlendAnimation returned null: false, no
    // dereference.
    ResetFakes();
    g_blendResult = nullptr;
    {
        Self task(Vehicle(), 8, Utility());
        Put<int32>(g_vehicle.b, 0x738, 10);
        assert(!task.ProcessPed(Ped()));
        assert(g_applyForceCalls == 0);
    }

    // SetPedPosition: utility args, always true.
    ResetFakes();
    {
        Self task(Vehicle(), 8, Utility());
        task.m_pAnim = Anim();
        assert(task.SetPedPosition(Ped()));
        assert(g_utilityCalls == 1);
        assert(g_utilitySelf == g_utility.b);
        assert(g_utilityPed == g_ped.b);
        assert(g_utilityVehicle == g_vehicle.b);
        assert(g_utilityAnim == g_anim.b);
        task.m_pAnim = nullptr;
    }

    // FinishAnimCarGetInCB + GetPositionInAnim.
    ResetFakes();
    {
        Self task(Vehicle(), 8, Utility());
        assert(task.GetPositionInAnim() == 0.0f);
        task.m_pAnim = Anim();
        Put<float>(g_anim.b, 0x38, 1.0f);
        Put<float>(g_hierarchy.b, 0x18, 4.0f);
        assert(task.GetPositionInAnim() == 0.25f);
        Put<float>(g_anim.b, 0x34, 0.5f);
        Self::FinishAnimCarGetInCB(nullptr, &task);
        assert(task.m_bIsFinished);
        assert(Get<float>(g_anim.b, 0x34) == -1000.0f);
        assert(task.m_pAnim == nullptr);
        assert(task.GetPositionInAnim() == 1.0f);
        // Again with no anim: still finished, no crash.
        Self::FinishAnimCarGetInCB(Anim(), &task);
        assert(task.m_bIsFinished);
        assert(task.m_pAnim == nullptr);
    }

    std::printf("test_task_simple_car_get_in: OK\n");
    return 0;
}
