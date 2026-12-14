// Host tests for CTaskSimpleCarCloseDoorFromOutside
// (source/game/Task/TaskSimpleCarCloseDoorFromOutside.cpp).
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
#include <vector>

#include "game/Task/TaskSimpleCarCloseDoorFromOutside.h"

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

Raw g_vehicle, g_ped, g_matrix, g_handling, g_anim, g_utility,
    g_clump, g_pad;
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
int g_addAnimCalls = 0;
void* g_addClump = nullptr;
int32 g_addGroup = -99, g_addAnimId = -99;
void* g_addResult = nullptr;
int g_utilityCalls = 0;
void* g_utilitySelf = nullptr;
void* g_utilityPed = nullptr;
void* g_utilityVehicle = nullptr;
void* g_utilityAnim = nullptr;
int g_processOpenCalls = 0;
void* g_processOpenVehicle = nullptr;
void* g_processOpenPed = nullptr;
int32 g_processOpenDoor = -99, g_processOpenGroup = -99;
int32 g_processOpenAnimId = -99;
float g_processOpenTime = -1.0f;
int g_findZCalls = 0;
float g_findZInput[3] = {0, 0, 0};
float g_groundZ = 10.0f;
int g_isPlayerCalls = 0;
int32 g_isPlayerResult = 0;
int g_getPadCalls = 0;
int32 g_getPadArg = -99;
int g_getTargetCalls = 0;
void* g_getTargetPad = nullptr;
bool g_getTargetArg = true;
int32 g_getTargetResult = 0;
int g_engineCalls = 0;
const void* g_engineDamage = nullptr;
uint32 g_engineResult = 0;
int g_doorStatusCalls = 0;
const void* g_doorDamage = nullptr;
int32 g_doorStatusDoor = -99;
uint32 g_doorStatusSeq[4] = {0, 0, 0, 0};
int g_setDoorCalls = 0;
int32 g_setDoorDoor = -99;
uint32 g_setDoorStatus = 999;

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

void ResetFakes() {
    for (Raw* r : {&g_vehicle, &g_ped, &g_matrix, &g_handling,
                   &g_anim, &g_utility, &g_clump, &g_pad})
        std::memset(r->b, 0, sizeof(r->b));
    std::memset(vehicleAnimGroupsStorage, 0, 0x94 * 256);
    std::memset(g_vtable, 0, sizeof(g_vtable));
    g_vtable[29] = reinterpret_cast<void*>(&FakeProcessOpenDoor);
    Put<void*>(g_vehicle.b, 0, g_vtable);
    Put<void*>(g_vehicle.b, 0x4A8, g_handling.b);
    Put<void*>(g_ped.b, 0x18, g_matrix.b);
    Put<float>(g_matrix.b, 0x30, 1.0f);
    Put<float>(g_matrix.b, 0x34, 2.0f);
    Put<float>(g_matrix.b, 0x38, 10.0f); // ped z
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
    g_addAnimCalls = 0;
    g_addClump = nullptr;
    g_addGroup = g_addAnimId = -99;
    g_addResult = g_anim.b;
    g_utilityCalls = 0;
    g_utilitySelf = g_utilityPed = g_utilityVehicle = nullptr;
    g_utilityAnim = nullptr;
    g_processOpenCalls = 0;
    g_processOpenVehicle = g_processOpenPed = nullptr;
    g_processOpenDoor = g_processOpenGroup = -99;
    g_processOpenAnimId = -99;
    g_processOpenTime = -1.0f;
    g_findZCalls = 0;
    g_findZInput[0] = g_findZInput[1] = g_findZInput[2] = 0;
    g_groundZ = 10.0f;
    g_isPlayerCalls = 0;
    g_isPlayerResult = 0;
    g_getPadCalls = 0;
    g_getPadArg = -99;
    g_getTargetCalls = 0;
    g_getTargetPad = nullptr;
    g_getTargetArg = true;
    g_getTargetResult = 0;
    g_engineCalls = 0;
    g_engineDamage = nullptr;
    g_engineResult = 0;
    g_doorStatusCalls = 0;
    g_doorDamage = nullptr;
    g_doorStatusDoor = -99;
    g_doorStatusSeq[0] = g_doorStatusSeq[1] = g_doorStatusSeq[2] =
        g_doorStatusSeq[3] = 0;
    g_setDoorCalls = 0;
    g_setDoorDoor = -99;
    g_setDoorStatus = 999;
}
CVehicle* Vehicle() {
    return reinterpret_cast<CVehicle*>(g_vehicle.b);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CTaskUtilityLineUpPedWithCar* Utility() {
    return reinterpret_cast<CTaskUtilityLineUpPedWithCar*>(
        g_utility.b);
}
using Self = CTaskSimpleCarCloseDoorFromOutside;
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
void FakeFindZCoorForPed(float* pos)
    asm("_ZN13CPedPlacement15FindZCoorForPedEP7CVector");
void FakeFindZCoorForPed(float* pos) {
    ++g_findZCalls;
    g_findZInput[0] = pos[0];
    g_findZInput[1] = pos[1];
    g_findZInput[2] = pos[2];
    pos[2] = g_groundZ;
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
__attribute__((weak)) void* FakeAddAnimation(void* clump,
                                             int32 group,
                                             int32 animId)
    asm("_ZN12CAnimManager12AddAnimationEP7RpClump12AssocGroupId"
        "11AnimationId");
__attribute__((weak)) void* FakeAddAnimation(void* clump,
                                             int32 group,
                                             int32 animId) {
    ++g_addAnimCalls;
    g_addClump = clump;
    g_addGroup = group;
    g_addAnimId = animId;
    return g_addResult;
}
__attribute__((weak)) int32 FakeIsPlayer(const void*)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) int32 FakeIsPlayer(const void*) {
    ++g_isPlayerCalls;
    return g_isPlayerResult;
}
__attribute__((weak)) void* FakeGetPad(int32 pad)
    asm("_ZN4CPad6GetPadEi");
__attribute__((weak)) void* FakeGetPad(int32 pad) {
    ++g_getPadCalls;
    g_getPadArg = pad;
    return g_pad.b;
}
__attribute__((weak)) int32 FakeGetTarget(void* pad, bool arg)
    asm("_ZN4CPad9GetTargetEb");
__attribute__((weak)) int32 FakeGetTarget(void* pad, bool arg) {
    ++g_getTargetCalls;
    g_getTargetPad = pad;
    g_getTargetArg = arg;
    return g_getTargetResult;
}
__attribute__((weak)) uint32 FakeGetEngineStatus(const void* damage)
    asm("_ZNK14CDamageManager15GetEngineStatusEv");
__attribute__((weak)) uint32
FakeGetEngineStatus(const void* damage) {
    ++g_engineCalls;
    g_engineDamage = damage;
    return g_engineResult;
}
__attribute__((weak)) uint32 FakeGetDoorStatus(const void* damage,
                                               int32 door)
    asm("_ZNK14CDamageManager13GetDoorStatusEi");
__attribute__((weak)) uint32 FakeGetDoorStatus(const void* damage,
                                               int32 door) {
    g_doorDamage = damage;
    g_doorStatusDoor = door;
    const int i = g_doorStatusCalls < 3 ? g_doorStatusCalls : 3;
    ++g_doorStatusCalls;
    return g_doorStatusSeq[i];
}
__attribute__((weak)) void FakeSetDoorStatus(void*, int32 door,
                                             uint32 status)
    asm("_ZN14CDamageManager13SetDoorStatusEij");
__attribute__((weak)) void FakeSetDoorStatus(void*, int32 door,
                                             uint32 status) {
    ++g_setDoorCalls;
    g_setDoorDoor = door;
    g_setDoorStatus = status;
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
        assert(task.m_iTargetDoor == 9);
        assert(task.m_pUtility == Utility());
        assert(g_registerCalls == 1);
        assert(g_registerVehicle == g_vehicle.b);
        assert(g_registerRef ==
               reinterpret_cast<void**>(&task.m_pTargetVehicle));
        assert(task.GetTaskType() == 806);

        task.m_bIsFinished = true;
        task.m_pAnim =
            reinterpret_cast<CAnimBlendAssociation*>(g_anim.b);
        CTask* clone = task.Clone();
        assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x38);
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
    }
    // Dtor with anim: default callback armed, reference cleaned.
    assert(g_cleanupCalls == 2);
    assert(g_setFinishCalls == 1);
    assert(g_finishAnim == g_anim.b);
    assert(g_finishCallback ==
           reinterpret_cast<void*>(&FakeDefaultAnimCB));
    assert(g_finishData == nullptr);
    assert(g_baseDtorCalls >= 1);

    // Null vehicle: no register/cleanup, ProcessPed finished,
    // MakeAbortable priority 2 kills the anim and returns
    // TRUE (unlike CloseFromInside).
    ResetFakes();
    {
        Self task(nullptr, 8, nullptr);
        assert(g_registerCalls == 0);
        assert(task.ProcessPed(Ped()));
        assert(!task.m_bIsFinished);
        task.m_pAnim =
            reinterpret_cast<CAnimBlendAssociation*>(g_anim.b);
        Put<float>(g_anim.b, 0x34, 0.5f);
        assert(!task.MakeAbortable(Ped(), 1, nullptr));
        assert(Get<float>(g_anim.b, 0x34) == 0.5f);
        assert(task.MakeAbortable(Ped(), 2, nullptr));
        assert(Get<float>(g_anim.b, 0x34) == -1000.0f);
        assert(g_processOpenCalls == 0);
        task.m_pAnim = nullptr;
    }
    assert(g_cleanupCalls == 0);

    // ComputeAnimID table (doors 8..12) and preserved input
    // outside it; group pointer from the handling byte.
    ResetFakes();
    {
        Put<uint8>(g_handling.b, 0xDE, 3);
        const int32 expected[5] = {381, 383, 380, 382, 109};
        for (int32 door = 8; door <= 12; ++door) {
            Self task(Vehicle(), door, Utility());
            int32 group = -1, animId = 999;
            task.ComputeAnimID(group, animId);
            assert(animId == expected[door - 8]);
            assert(group == 77);
            assert(g_groupAnimId == animId);
            assert(g_groupPtr ==
                   vehicleAnimGroupsStorage + 3 * 0x94);
        }
        for (int32 door : {7, 13, 0}) {
            Self task(Vehicle(), door, Utility());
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
        Self task(Vehicle(), 10, Utility());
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
        assert(g_processOpenAnimId == 380);
        assert(g_processOpenTime == 1.0f);
        task.m_pAnim = nullptr;
    }

    // ProcessPed group bit 0: true, NO ProcessOpenDoor, flag
    // untouched (quirk). Bit 1 alone does not take it.
    ResetFakes();
    {
        Self task(Vehicle(), 8, Utility());
        vehicleAnimGroupsStorage[0x08] = 0x01;
        assert(task.ProcessPed(Ped()));
        assert(!task.m_bIsFinished);
        assert(g_processOpenCalls == 0);
        assert(g_addAnimCalls == 0 && g_findZCalls == 0);
        vehicleAnimGroupsStorage[0x08] = 0x02;
        task.m_pAnim =
            reinterpret_cast<CAnimBlendAssociation*>(g_anim.b);
        Put<float>(g_anim.b, 0x38, 0.25f);
        assert(!task.ProcessPed(Ped()));
        assert(g_processOpenCalls == 1);
        assert(g_processOpenAnimId == 381); // table id
        assert(g_processOpenTime == 0.25f);
        task.m_pAnim = nullptr;
    }

    // ProcessPed start path (non-player): ground check,
    // static-frame byte cleared, speeds nudged +0.001,
    // AddAnimation (no blend delta), callback armed, then
    // ProcessOpenDoor in the same call.
    ResetFakes();
    {
        Self task(Vehicle(), 9, Utility());
        Put<uint8>(g_vehicle.b, 0xE8, 7);
        for (int off = 0x68; off <= 0x7C; off += 4)
            Put<float>(g_vehicle.b, off, 1.0f);
        Put<float>(g_anim.b, 0x38, 0.5f);
        assert(!task.ProcessPed(Ped()));
        assert(g_findZCalls == 1);
        assert(g_findZInput[0] == 1.0f && g_findZInput[1] == 2.0f);
        assert(g_findZInput[2] == 10.0f);
        assert(Get<uint8>(g_vehicle.b, 0xE8) == 0);
        for (int off = 0x68; off <= 0x7C; off += 4)
            assert(Get<float>(g_vehicle.b, off) == 1.0f + 0.001f);
        assert(g_isPlayerCalls == 1);
        assert(g_getPadCalls == 0);
        assert(g_addAnimCalls == 1);
        assert(g_addClump == g_clump.b);
        assert(g_addGroup == 77 && g_addAnimId == 383);
        assert(task.m_pAnim ==
               reinterpret_cast<CAnimBlendAssociation*>(g_anim.b));
        assert(g_setFinishCalls == 1);
        assert(g_finishCallback == reinterpret_cast<void*>(
            &Self::FinishAnimCarCloseDoorFromOutsideCB));
        assert(g_finishData == &task);
        assert(g_processOpenCalls == 1);
        assert(g_processOpenPed == g_ped.b);
        assert(g_processOpenDoor == 9);
        assert(g_processOpenAnimId == 383);
        assert(g_processOpenTime == 0.5f);
        assert(!task.m_bIsFinished);
        task.m_pAnim = nullptr;
    }

    // StartAnim ground too low (and NaN): finished, vehicle
    // untouched, no anim. Boundary ground == pedZ - 1 passes.
    ResetFakes();
    {
        Self task(Vehicle(), 8, Utility());
        Put<uint8>(g_vehicle.b, 0xE8, 7);
        g_groundZ = 8.5f; // ped z 10, threshold 9
        assert(task.ProcessPed(Ped())); // StartAnim left no anim
        assert(task.m_bIsFinished);
        assert(g_addAnimCalls == 0);
        assert(Get<uint8>(g_vehicle.b, 0xE8) == 7);
        assert(task.ProcessPed(Ped())); // finished early-out
        assert(g_findZCalls == 1);
    }
    ResetFakes();
    {
        Self task(Vehicle(), 8, Utility());
        g_groundZ = std::nan("");
        task.StartAnim(Ped());
        assert(task.m_bIsFinished); // NaN quirk
        assert(g_addAnimCalls == 0);
    }
    ResetFakes();
    {
        Self task(Vehicle(), 11, Utility()); // default anim id
        g_groundZ = 9.0f;
        task.StartAnim(Ped());
        assert(!task.m_bIsFinished);
        assert(g_addAnimId == 382);
        task.m_pAnim = nullptr;
    }

    // No matrix: position from placement vector at ped+0x08.
    ResetFakes();
    {
        Self task(Vehicle(), 8, Utility());
        Put<void*>(g_ped.b, 0x18, nullptr);
        Put<float>(g_ped.b, 0x08, 3.0f);
        Put<float>(g_ped.b, 0x0C, 4.0f);
        Put<float>(g_ped.b, 0x10, 20.0f);
        g_groundZ = 19.5f;
        task.StartAnim(Ped());
        assert(g_findZInput[0] == 3.0f && g_findZInput[1] == 4.0f);
        assert(g_findZInput[2] == 20.0f);
        assert(!task.m_bIsFinished);
        assert(g_addAnimCalls == 1);
        task.m_pAnim = nullptr;
    }

    // Player, engine bad, controls disabled: door-status
    // path, status 0 -> SetDoorStatus(door, 1), finished,
    // no anim. GetDoorStatus called twice (check + write).
    ResetFakes();
    {
        Self task(Vehicle(), 8, Utility());
        g_isPlayerResult = 1;
        Put<int32>(g_ped.b, 0x720, 0);
        g_engineResult = 0xE1; // > 0xE0
        Put<uint16>(g_pad.b, 0x110, 1);
        g_doorStatusSeq[0] = 0;
        g_doorStatusSeq[1] = 0;
        task.StartAnim(Ped());
        assert(g_getPadCalls == 1 && g_getPadArg == 0);
        assert(g_engineCalls == 1);
        assert(g_engineDamage == g_vehicle.b + 0x758);
        assert(g_getTargetCalls == 0);
        assert(task.m_bIsFinished);
        assert(g_addAnimCalls == 0);
        assert(g_doorStatusCalls == 2);
        assert(g_doorDamage == g_vehicle.b + 0x758);
        assert(g_doorStatusDoor == 8);
        assert(g_setDoorCalls == 1);
        assert(g_setDoorDoor == 8 && g_setDoorStatus == 1);
    }

    // Player, engine exactly 0xE0 (not bad), no fire,
    // controls disabled: anim starts.
    ResetFakes();
    {
        Self task(Vehicle(), 8, Utility());
        g_isPlayerResult = 1;
        g_engineResult = 0xE0;
        Put<uint16>(g_pad.b, 0x110, 1);
        task.StartAnim(Ped());
        assert(!task.m_bIsFinished);
        assert(g_addAnimCalls == 1);
        assert(g_doorStatusCalls == 0);
        task.m_pAnim = nullptr;
    }

    // Player, fire present + door lock state 6: door-status
    // path; status 2 -> SetDoorStatus(door, 3), three reads.
    ResetFakes();
    {
        Self task(Vehicle(), 10, Utility());
        g_isPlayerResult = 1;
        Put<int32>(g_ped.b, 0x720, 1); // pad 1
        Put<void*>(g_vehicle.b, 0x5F8, g_clump.b);
        Put<int32>(g_vehicle.b, 0x684, 6);
        g_doorStatusSeq[0] = 2;
        g_doorStatusSeq[1] = 2;
        g_doorStatusSeq[2] = 2;
        task.StartAnim(Ped());
        assert(g_getPadArg == 1);
        assert(g_getTargetCalls == 0);
        assert(task.m_bIsFinished);
        assert(g_addAnimCalls == 0);
        assert(g_doorStatusCalls == 3);
        assert(g_setDoorCalls == 1 && g_setDoorStatus == 3);
    }

    // Player, GetTarget true: straight to door-status path
    // even with good engine / no fire; status 1 (twice) ->
    // finished without writing.
    ResetFakes();
    {
        Self task(Vehicle(), 8, Utility());
        g_isPlayerResult = 1;
        g_getTargetResult = 1;
        g_doorStatusSeq[0] = 1;
        g_doorStatusSeq[1] = 1;
        task.StartAnim(Ped());
        assert(g_getTargetCalls == 1);
        assert(g_getTargetPad == g_pad.b);
        assert(g_getTargetArg == false);
        assert(task.m_bIsFinished);
        assert(g_addAnimCalls == 0);
        assert(g_doorStatusCalls == 2);
        assert(g_setDoorCalls == 0);
    }

    // Player, stick input: direct door path. All-zero input
    // with good engine: anim starts.
    ResetFakes();
    {
        Self task(Vehicle(), 8, Utility());
        g_isPlayerResult = 1;
        Put<uint16>(g_pad.b, 0x10, 5); // DPadUp
        task.StartAnim(Ped());
        assert(task.m_bIsFinished);
        assert(g_addAnimCalls == 0);
        assert(g_setDoorCalls == 1 && g_setDoorStatus == 1);
    }
    ResetFakes();
    {
        Self task(Vehicle(), 8, Utility());
        g_isPlayerResult = 1;
        task.StartAnim(Ped());
        assert(g_getTargetCalls == 1);
        assert(!task.m_bIsFinished);
        assert(g_addAnimCalls == 1);
        task.m_pAnim = nullptr;
    }

    // Player, vehicle type != 0: engine never read; direct
    // input finishes without any door-status call.
    ResetFakes();
    {
        Self task(Vehicle(), 8, Utility());
        g_isPlayerResult = 1;
        Put<int32>(g_vehicle.b, 0x734, 1);
        g_getTargetResult = 1;
        task.StartAnim(Ped());
        assert(g_engineCalls == 0);
        assert(task.m_bIsFinished);
        assert(g_addAnimCalls == 0);
        assert(g_doorStatusCalls == 0 && g_setDoorCalls == 0);
    }

    // Finish callback: only clears anim + sets finished.
    ResetFakes();
    {
        Self task(Vehicle(), 8, Utility());
        task.m_pAnim =
            reinterpret_cast<CAnimBlendAssociation*>(g_anim.b);
        Put<float>(g_anim.b, 0x34, 0.5f);
        Self::FinishAnimCarCloseDoorFromOutsideCB(task.m_pAnim,
                                                  &task);
        assert(task.m_pAnim == nullptr);
        assert(task.m_bIsFinished);
        assert(Get<float>(g_anim.b, 0x34) == 0.5f); // untouched
        assert(g_processOpenCalls == 0);
        assert(task.ProcessPed(Ped())); // finished
        assert(g_addAnimCalls == 0);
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
        "test_task_simple_car_close_door_from_outside: OK\n");
    return 0;
}
