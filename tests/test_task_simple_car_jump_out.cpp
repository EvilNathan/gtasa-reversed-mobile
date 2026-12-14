// Host tests for CTaskSimpleCarJumpOut
// (source/game/Task/TaskSimpleCarJumpOut.cpp). Recording fakes
// for every external; stubs for already-reversed symbols are
// weak (attribute in front), the rest are strong and live
// only here (base CTaskSimple/CTask stubs must beat the weak
// inert ones in tests/collision_stubs.cpp). No
// libc/libm/std:: stubs; the base-class typeinfo is provided
// like the other task tests. Reversed != verified: these
// tests pin the behaviour read from the disassembly, not
// device behaviour. The null-vehicle-matrix heading path is
// not exercised: the original loads matrix+0x28 before the
// null check, so it cannot run with a null matrix.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <vector>

#include "game/Task/TaskSimpleCarJumpOut.h"

extern "C" {
// Strong: not defined by any reversed TU yet.
char vehicleAnimGroupsStorage[0x94 * 256]
    asm("_ZN21CVehicleAnimGroupData19m_vehicleAnimGroupsE");
void* ignoreEntityStorage asm("_ZN6CWorld13pIgnoreEntityE");
// Weak: already defined by a reversed TU (Core/Timer.cpp).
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
bool Near(float a, float b) { return std::fabs(a - b) < 1e-5f; }

Raw g_vehicle, g_ped, g_handling, g_anim, g_utility, g_clump,
    g_matrix, g_pedMatrix, g_event;
void* g_vtable[40];
void* g_eventVtable[8];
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
int g_removeSitCalls = 0;
int g_setPedPosCalls = 0;
int g_openDoorCalls = 0;
void* g_openDoorPed = nullptr;
int32 g_openDoorDoor = -99, g_openDoorGroup = -99,
      g_openDoorAnimId = -99;
float g_openDoorTime = 0.0f;
int g_eventTypeCalls = 0;
int32 g_eventTypeResult = 0;
int g_setPedOutCtorCalls = 0;
void* g_setPedOutVehicle = nullptr;
int32 g_setPedOutDoor = -99;
bool g_setPedOutSensible = false;
int g_setPedOutProcessCalls = 0;
uint8 g_setPedOutByte20 = 0, g_setPedOutByte21 = 0;
void* g_setPedOutPed = nullptr;
int g_setPedOutDtorCalls = 0;
int g_limitCalls = 0;
float g_limitArg = 0.0f, g_limitResult = 1.25f;
int g_rotateCalls = 0;
void* g_rotateMatrix = nullptr;
float g_rotateAngle = 0.0f;
int g_getDoorCalls = 0;
const void* g_getDoorDamage = nullptr;
int32 g_getDoorDoor = -99;
uint32 g_doorStatusSeq[4] = {0, 0, 0, 0};
int g_setDoorCalls = 0;
int32 g_setDoorDoor = -99;
uint32 g_setDoorStatus = 0;
int g_findZCalls = 0;
float g_findZVec[3] = {0, 0, 0};
float g_findZResultZ = 0.0f;
void* g_findZIgnore = nullptr;

void FakeOpenDoor(void*, void* ped, int32 door, int32 group,
                  int32 animId, float time) {
    ++g_openDoorCalls;
    g_openDoorPed = ped;
    g_openDoorDoor = door;
    g_openDoorGroup = group;
    g_openDoorAnimId = animId;
    g_openDoorTime = time;
}
int32 FakeEventType(const void*) {
    ++g_eventTypeCalls;
    return g_eventTypeResult;
}

void ResetFakes() {
    for (Raw* r : {&g_vehicle, &g_ped, &g_handling, &g_anim,
                   &g_utility, &g_clump, &g_matrix, &g_pedMatrix,
                   &g_event})
        std::memset(r->b, 0, sizeof(r->b));
    std::memset(vehicleAnimGroupsStorage, 0, 0x94 * 256);
    ignoreEntityStorage = nullptr;
    timeStepStorage = 1.0f;
    std::memset(g_vtable, 0, sizeof(g_vtable));
    g_vtable[29] = reinterpret_cast<void*>(&FakeOpenDoor);
    Put<void*>(g_vehicle.b, 0, g_vtable);
    Put<void*>(g_vehicle.b, 0x18, g_matrix.b);
    Put<void*>(g_vehicle.b, 0x4A8, g_handling.b);
    Put<void*>(g_ped.b, 0x18, g_pedMatrix.b);
    Put<void*>(g_ped.b, 0x20, g_clump.b);
    std::memset(g_eventVtable, 0, sizeof(g_eventVtable));
    g_eventVtable[2] = reinterpret_cast<void*>(&FakeEventType);
    Put<void*>(g_event.b, 0, g_eventVtable);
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
    g_removeSitCalls = 0;
    g_setPedPosCalls = 0;
    g_openDoorCalls = 0;
    g_openDoorPed = nullptr;
    g_openDoorDoor = g_openDoorGroup = g_openDoorAnimId = -99;
    g_openDoorTime = 0.0f;
    g_eventTypeCalls = 0;
    g_eventTypeResult = 0;
    g_setPedOutCtorCalls = 0;
    g_setPedOutVehicle = nullptr;
    g_setPedOutDoor = -99;
    g_setPedOutSensible = false;
    g_setPedOutProcessCalls = 0;
    g_setPedOutByte20 = g_setPedOutByte21 = 0;
    g_setPedOutPed = nullptr;
    g_setPedOutDtorCalls = 0;
    g_limitCalls = 0;
    g_limitArg = 0.0f;
    g_limitResult = 1.25f;
    g_rotateCalls = 0;
    g_rotateMatrix = nullptr;
    g_rotateAngle = 0.0f;
    g_getDoorCalls = 0;
    g_getDoorDamage = nullptr;
    g_getDoorDoor = -99;
    std::memset(g_doorStatusSeq, 0, sizeof(g_doorStatusSeq));
    g_setDoorCalls = 0;
    g_setDoorDoor = -99;
    g_setDoorStatus = 0;
    g_findZCalls = 0;
    g_findZVec[0] = g_findZVec[1] = g_findZVec[2] = 0.0f;
    g_findZResultZ = 0.0f;
    g_findZIgnore = nullptr;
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
const CEvent* Event() {
    return reinterpret_cast<const CEvent*>(g_event.b);
}
using Self = CTaskSimpleCarJumpOut;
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
void FakeSetPedOutCtor(void*, void* vehicle, int32 door,
                       bool sensible)
    asm("_ZN23CTaskSimpleCarSetPedOutC1EP8CVehicleib");
void FakeSetPedOutCtor(void*, void* vehicle, int32 door,
                       bool sensible) {
    ++g_setPedOutCtorCalls;
    g_setPedOutVehicle = vehicle;
    g_setPedOutDoor = door;
    g_setPedOutSensible = sensible;
}
void FakeSetPedOutDtor(void*)
    asm("_ZN23CTaskSimpleCarSetPedOutD1Ev");
void FakeSetPedOutDtor(void*) { ++g_setPedOutDtorCalls; }
bool FakeSetPedOutProcess(void* self, void* ped)
    asm("_ZN23CTaskSimpleCarSetPedOut10ProcessPedEP4CPed");
bool FakeSetPedOutProcess(void* self, void* ped) {
    ++g_setPedOutProcessCalls;
    g_setPedOutByte20 = Get<uint8>(self, 0x20);
    g_setPedOutByte21 = Get<uint8>(self, 0x21);
    g_setPedOutPed = ped;
    return true;
}
void FakeFindZCoorForPed(float* vec)
    asm("_ZN13CPedPlacement15FindZCoorForPedEP7CVector");
void FakeFindZCoorForPed(float* vec) {
    ++g_findZCalls;
    g_findZVec[0] = vec[0];
    g_findZVec[1] = vec[1];
    g_findZVec[2] = vec[2];
    g_findZIgnore = ignoreEntityStorage;
    vec[2] = g_findZResultZ;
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
__attribute__((weak)) void FakeRemoveCarSitAnim(const void*)
    asm("_ZN13CCarEnterExit16RemoveCarSitAnimERK4CPed");
__attribute__((weak)) void FakeRemoveCarSitAnim(const void*) {
    ++g_removeSitCalls;
}
__attribute__((weak)) void FakeSetPedPositionInCar(void*)
    asm("_ZN4CPed19SetPedPositionInCarEv");
__attribute__((weak)) void FakeSetPedPositionInCar(void*) {
    ++g_setPedPosCalls;
}
__attribute__((weak)) float FakeLimitRadianAngle(float angle)
    asm("_ZN8CGeneral16LimitRadianAngleEf");
__attribute__((weak)) float FakeLimitRadianAngle(float angle) {
    ++g_limitCalls;
    g_limitArg = angle;
    return g_limitResult;
}
__attribute__((weak)) void FakeSetRotateZOnly(void* matrix,
                                              float angle)
    asm("_ZN7CMatrix14SetRotateZOnlyEf");
__attribute__((weak)) void FakeSetRotateZOnly(void* matrix,
                                              float angle) {
    ++g_rotateCalls;
    g_rotateMatrix = matrix;
    g_rotateAngle = angle;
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
    // Ctor (speed magnitude cached), GetTaskType, Clone, dtor.
    ResetFakes();
    Put<float>(g_vehicle.b, 0x68, 3.0f);
    Put<float>(g_vehicle.b, 0x6C, 4.0f);
    Put<float>(g_vehicle.b, 0x70, 0.0f);
    {
        Self task(Vehicle(), 10, Utility());
        assert(g_baseCtorCalls == 1);
        assert(!task.m_bIsFinished);
        assert(task.m_pAnim == nullptr);
        assert(task.m_pTargetVehicle == Vehicle());
        assert(Near(task.m_fStartCarSpeed, 5.0f));
        assert(task.m_iTargetDoor == 10);
        assert(task.m_nDoorFlagsToClear == 0);
        assert(task.m_nNumGettingInToClear == 0);
        assert(task.m_pUtility == Utility());
        assert(g_registerCalls == 1);
        assert(g_registerVehicle == g_vehicle.b);
        assert(g_registerRef ==
               reinterpret_cast<void**>(&task.m_pTargetVehicle));
        assert(task.GetTaskType() == 814);
        task.SetDoorFlagsToClear(0x5A);
        task.SetNumGettingInToClear(3);
        assert(task.m_nDoorFlagsToClear == 0x5A);
        assert(task.m_nNumGettingInToClear == 3);

        task.m_bIsFinished = true;
        task.m_pAnim = Anim();
        Put<float>(g_vehicle.b, 0x68, 0.0f);
        Put<float>(g_vehicle.b, 0x6C, 0.0f);
        Put<float>(g_vehicle.b, 0x70, 2.0f);
        CTask* clone = task.Clone();
        assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x40);
        Self* c = static_cast<Self*>(clone);
        assert(!c->m_bIsFinished);          // not copied (quirk)
        assert(c->m_pAnim == nullptr);      // not copied
        assert(c->m_nDoorFlagsToClear == 0); // not copied
        assert(c->m_nNumGettingInToClear == 0);
        assert(Near(c->m_fStartCarSpeed, 2.0f)); // recomputed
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

    // Dtor with anim: default callback armed. Null vehicle:
    // no register/cleanup, speed 0, ProcessPed true without
    // finishing.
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
    ResetFakes();
    {
        Self task(nullptr, 8, nullptr);
        assert(g_registerCalls == 0);
        assert(task.m_fStartCarSpeed == 0.0f);
        assert(task.ProcessPed(Ped()));
        assert(!task.m_bIsFinished);
    }
    assert(g_cleanupCalls == 0);

    // MakeAbortable.
    ResetFakes();
    {
        Self task(Vehicle(), 8, Utility());
        assert(task.MakeAbortable(Ped(), 2, nullptr)); // no anim
        task.m_pAnim = Anim();
        Put<float>(g_anim.b, 0x34, 0.5f);
        assert(task.MakeAbortable(Ped(), 2, nullptr));
        assert(Get<float>(g_anim.b, 0x34) == -1000.0f);
        assert(!task.m_bIsFinished);
        assert(!task.MakeAbortable(Ped(), 0, Event()));
        assert(!task.MakeAbortable(Ped(), 3, Event()));
        assert(g_eventTypeCalls == 0);
        assert(!task.MakeAbortable(Ped(), 1, nullptr));
        g_eventTypeResult = 7;
        Put<float>(g_anim.b, 0x34, 0.5f);
        assert(!task.MakeAbortable(Ped(), 1, Event()));
        assert(g_eventTypeCalls == 2); // called twice (quirk)
        assert(Get<float>(g_anim.b, 0x34) == 0.5f);
        g_eventTypeResult = 66;
        assert(task.MakeAbortable(Ped(), 1, Event()));
        assert(g_eventTypeCalls == 4);
        assert(Get<float>(g_anim.b, 0x34) == -2.0f);
        assert(task.m_bIsFinished);
        // Ped bit set blocks the priority-1 path.
        task.m_bIsFinished = false;
        Put<uint8>(g_ped.b, 0x585, 1);
        Put<float>(g_anim.b, 0x34, 0.5f);
        g_eventTypeResult = 33;
        assert(!task.MakeAbortable(Ped(), 1, Event()));
        assert(g_eventTypeCalls == 5); // 33: only one call
        assert(Get<float>(g_anim.b, 0x34) == 0.5f);
        assert(!task.m_bIsFinished);
        // No anim blocks it too.
        Put<uint8>(g_ped.b, 0x585, 0);
        task.m_pAnim = nullptr;
        assert(!task.MakeAbortable(Ped(), 1, Event()));
    }

    // ProcessPed: finished returns true at once.
    ResetFakes();
    {
        Self task(Vehicle(), 8, Utility());
        task.m_bIsFinished = true;
        task.m_fStartCarSpeed = 10.0f;
        assert(task.ProcessPed(Ped()));
        assert(task.m_fStartCarSpeed == 10.0f); // no decay
    }

    // Decay with no anim; ped flag bit clear returns true and
    // sets the ped flag bits for a type-0 vehicle.
    ResetFakes();
    {
        Self task(Vehicle(), 8, Utility());
        task.m_fStartCarSpeed = 10.0f;
        Put<float>(g_ped.b, 0x638, 1.0f);
        assert(task.ProcessPed(Ped())); // anim null
        assert(Near(task.m_fStartCarSpeed, 9.6f));
        assert(Near(Get<float>(g_ped.b, 0x638), 1.0f + 9.6f));
        assert(Get<uint32>(g_ped.b, 0x698) & 0x8);
        assert(Get<uint32>(g_ped.b, 0x58C) & 0x100000);
    }
    // Flag bit clear with an anim returns false; nonzero
    // vehicle type sets no flag bits.
    ResetFakes();
    Put<int32>(g_vehicle.b, 0x734, 1);
    {
        Self task(Vehicle(), 8, Utility());
        task.m_pAnim = Anim();
        Put<float>(g_anim.b, 0x38, 0.8f);
        task.m_fStartCarSpeed = 10.0f;
        assert(!task.ProcessPed(Ped()));
        assert(task.m_fStartCarSpeed == 10.0f); // no decay
        assert(!(Get<uint32>(g_ped.b, 0x698) & 0x8));
        assert(!(Get<uint32>(g_ped.b, 0x58C) & 0x100000));
        task.m_pAnim = nullptr;
    }

    // Decay condition table (anim present, flag bit clear).
    {
        const float nan = std::numeric_limits<float>::quiet_NaN();
        const struct {
            float time;
            int32 type, sub;
            bool decay;
        } cases[] = {
            {0.8f, 9, 0, false},  {0.5f, 9, 0, true},
            {0.5f, 0, 0, false},  {0.4f, 0, 0, true},
            {0.4f, 1, 0, false},  {0.4f, 1, 2, true},
            {0.73333335f, 9, 0, false},
            {0.45f, 0, 0, false}, {nan, 9, 0, true},
            {nan, 0, 0, true},    {nan, 1, 0, false},
        };
        for (auto c : cases) {
            ResetFakes();
            Put<int32>(g_vehicle.b, 0x734, c.type);
            Put<int32>(g_vehicle.b, 0x738, c.sub);
            Self task(Vehicle(), 8, Utility());
            task.m_pAnim = Anim();
            Put<float>(g_anim.b, 0x38, c.time);
            task.m_fStartCarSpeed = 10.0f;
            assert(!task.ProcessPed(Ped()));
            if (c.decay)
                assert(Near(task.m_fStartCarSpeed, 9.6f));
            else
                assert(task.m_fStartCarSpeed == 10.0f);
            task.m_pAnim = nullptr;
        }
    }

    // Flag bit set, no anim: anim started, returns false.
    ResetFakes();
    Put<uint8>(g_handling.b, 0xDE, 3);
    Put<uint64>(g_ped.b, 0x584, 0x100);
    {
        Self task(Vehicle(), 10, Utility());
        assert(!task.ProcessPed(Ped()));
        assert(g_blendCalls == 1);
        assert(g_blendAnimId == 384);
        assert(g_blendDelta == 8.0f);
        assert(task.m_pAnim == Anim());
        assert(g_finishCallback == reinterpret_cast<void*>(
                                       &Self::FinishAnimCarJumpOutCB));
        assert(g_finishData == &task);
        task.m_pAnim = nullptr;
    }

    // Threshold: door-open call for type 0 at/below the
    // threshold; other types return false untouched.
    ResetFakes();
    Put<uint64>(g_ped.b, 0x584, 0x100);
    {
        Self task(Vehicle(), 9, Utility());
        task.m_pAnim = Anim();
        Put<float>(g_anim.b, 0x38, 0.07f); // == threshold
        assert(!task.ProcessPed(Ped()));
        assert(g_openDoorCalls == 1);
        assert(g_openDoorPed == g_ped.b);
        assert(g_openDoorDoor == 9);
        assert(g_openDoorGroup == 77);
        assert(g_openDoorAnimId == 385);
        assert(g_openDoorTime == 0.07f);
        assert(g_setPedOutCtorCalls == 0);
        task.m_pAnim = nullptr;
    }
    ResetFakes();
    Put<uint64>(g_ped.b, 0x584, 0x100);
    Put<int32>(g_vehicle.b, 0x738, 4); // threshold 0.15f
    {
        Self task(Vehicle(), 9, Utility());
        task.m_pAnim = Anim();
        Put<float>(g_anim.b, 0x38, 0.08f);
        assert(!task.ProcessPed(Ped()));
        assert(g_openDoorCalls == 1);
        assert(g_setPedOutCtorCalls == 0);
        task.m_pAnim = nullptr;
    }
    ResetFakes();
    Put<uint64>(g_ped.b, 0x584, 0x100);
    Put<int32>(g_vehicle.b, 0x734, 9); // threshold 0.35f, type != 0
    {
        Self task(Vehicle(), 9, Utility());
        task.m_pAnim = Anim();
        Put<float>(g_anim.b, 0x38, 0.35f);
        assert(!task.ProcessPed(Ped()));
        assert(g_openDoorCalls == 0);
        assert(g_setPedOutCtorCalls == 0);
        task.m_pAnim = nullptr;
    }

    // Past the threshold: set-ped-out path, heading, velocity
    // copy, door-status bump (first status 0: two gets).
    ResetFakes();
    Put<uint64>(g_ped.b, 0x584, 0x100);
    Put<float>(g_matrix.b, 0x10, 0.0f);
    Put<float>(g_matrix.b, 0x14, 1.0f); // atan2(0,1) == 0
    Put<float>(g_matrix.b, 0x28, 1.0f); // >= 0: no limit call
    Put<float>(g_vehicle.b, 0x68, 1.0f);
    Put<float>(g_vehicle.b, 0x6C, 2.0f);
    Put<float>(g_vehicle.b, 0x70, 3.0f);
    g_doorStatusSeq[0] = 0;
    g_doorStatusSeq[1] = 5;
    {
        Self task(Vehicle(), 10, Utility());
        task.m_pAnim = Anim();
        Put<float>(g_anim.b, 0x38, 1.0f);
        task.SetDoorFlagsToClear(0x5A);
        task.SetNumGettingInToClear(3);
        assert(!task.ProcessPed(Ped()));
        assert(g_setPedOutCtorCalls == 1);
        assert(g_setPedOutVehicle == g_vehicle.b);
        assert(g_setPedOutDoor == 10);
        assert(g_setPedOutSensible);
        assert(g_setPedOutProcessCalls == 1);
        assert(g_setPedOutByte20 == 0x5A);
        assert(g_setPedOutByte21 == 3);
        assert(g_setPedOutPed == g_ped.b);
        assert(g_removeSitCalls == 1);
        assert(g_limitCalls == 0);
        assert(Get<float>(g_ped.b, 0x6C4) == 0.0f);
        assert(Get<float>(g_ped.b, 0x6C8) == 0.0f);
        assert(g_rotateCalls == 1);
        assert(g_rotateMatrix == g_pedMatrix.b);
        assert(g_rotateAngle == 0.0f);
        assert(Get<float>(g_ped.b, 0x68) == 1.0f);
        assert(Get<float>(g_ped.b, 0x6C) == 2.0f);
        assert(Get<float>(g_ped.b, 0x70) == 3.0f);
        assert(Get<void*>(g_ped.b, 0x180) == g_vehicle.b);
        assert(Get<uint64>(g_ped.b, 0x584) &
               uint64{0x8000000000000000});
        assert(g_getDoorCalls == 2);
        assert(g_getDoorDamage == g_vehicle.b + 0x758);
        assert(g_getDoorDoor == 10);
        assert(g_setDoorCalls == 1);
        assert(g_setDoorDoor == 10);
        assert(g_setDoorStatus == 6);
        assert(g_setPedOutDtorCalls == 1);
        task.m_pAnim = nullptr;
    }
    // Door status: second result 2 bumps with a third get;
    // otherwise no set. Matrix+0x28 < 0 limits heading + pi;
    // null ped matrix stores heading at ped+0x14.
    ResetFakes();
    Put<uint64>(g_ped.b, 0x584, 0x100);
    Put<void*>(g_ped.b, 0x18, nullptr);
    Put<float>(g_matrix.b, 0x10, -1.0f); // atan2(1, 0) == pi/2
    Put<float>(g_matrix.b, 0x14, 0.0f);
    Put<float>(g_matrix.b, 0x28, -1.0f);
    g_doorStatusSeq[0] = 3;
    g_doorStatusSeq[1] = 2;
    g_doorStatusSeq[2] = 7;
    {
        Self task(Vehicle(), 8, Utility());
        task.m_pAnim = Anim();
        Put<float>(g_anim.b, 0x38, 1.0f);
        assert(!task.ProcessPed(Ped()));
        assert(g_limitCalls == 1);
        assert(Near(g_limitArg, 1.5707964f + 3.14159274f));
        assert(Get<float>(g_ped.b, 0x6C4) == g_limitResult);
        assert(Get<float>(g_ped.b, 0x14) == g_limitResult);
        assert(g_rotateCalls == 0);
        assert(g_getDoorCalls == 3);
        assert(g_setDoorCalls == 1);
        assert(g_setDoorStatus == 8);
        task.m_pAnim = nullptr;
    }
    ResetFakes();
    Put<uint64>(g_ped.b, 0x584, 0x100);
    Put<float>(g_matrix.b, 0x14, 1.0f);
    Put<float>(g_matrix.b, 0x28, 1.0f);
    g_doorStatusSeq[0] = 3;
    g_doorStatusSeq[1] = 4;
    {
        Self task(Vehicle(), 8, Utility());
        task.m_pAnim = Anim();
        Put<float>(g_anim.b, 0x38, 1.0f);
        assert(!task.ProcessPed(Ped()));
        assert(g_getDoorCalls == 2);
        assert(g_setDoorCalls == 0);
        task.m_pAnim = nullptr;
    }
    // Past threshold with nonzero vehicle type: no door
    // status access at all.
    ResetFakes();
    Put<uint64>(g_ped.b, 0x584, 0x100);
    Put<int32>(g_vehicle.b, 0x734, 9);
    Put<float>(g_matrix.b, 0x14, 1.0f);
    Put<float>(g_matrix.b, 0x28, 1.0f);
    {
        Self task(Vehicle(), 8, Utility());
        task.m_pAnim = Anim();
        Put<float>(g_anim.b, 0x38, 0.4f); // > 0.35f threshold
        assert(!task.ProcessPed(Ped()));
        assert(g_setPedOutCtorCalls == 1);
        assert(g_getDoorCalls == 0);
        assert(g_setDoorCalls == 0);
        task.m_pAnim = nullptr;
    }

    // StartAnim door table; no RemoveCarSitAnim.
    ResetFakes();
    Put<uint8>(g_handling.b, 0xDE, 3);
    {
        const struct {
            int32 door, animId;
        } cases[] = {{8, 385}, {9, 385}, {10, 384}, {11, 384},
                     {12, 385}, {0, 385}, {-1, 385}};
        for (auto c : cases) {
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
            assert(g_finishData == &task);
            task.m_pAnim = nullptr;
        }
        assert(g_removeSitCalls == 0);
    }

    // ComputeAnimID door table and the untouched-animId quirk.
    ResetFakes();
    {
        const struct {
            int32 door, animId;
        } cases[] = {{8, 385}, {9, 385}, {10, 384}, {11, 384}};
        for (auto c : cases) {
            Self task(Vehicle(), c.door, Utility());
            int32 group = -1, animId = -1;
            task.ComputeAnimID(group, animId);
            assert(animId == c.animId);
            assert(group == 77);
            assert(g_groupAnimId == c.animId);
        }
        Self task(Vehicle(), 12, Utility());
        int32 group = -1, animId = 999;
        task.ComputeAnimID(group, animId);
        assert(animId == 999); // untouched (quirk)
        assert(g_groupAnimId == 999);
        assert(group == 77);
    }

    // SetPedPosition.
    ResetFakes();
    {
        Self task(Vehicle(), 8, Utility());
        assert(!task.SetPedPosition(Ped())); // ped bit clear
        assert(g_setPedPosCalls == 0);
        Put<uint8>(g_ped.b, 0x585, 1);
        assert(task.SetPedPosition(Ped())); // no anim
        assert(g_setPedPosCalls == 1);
        assert(g_findZCalls == 0);
    }
    // Z lerp: found z above current, anim id 385, divisor
    // 0.27f (vehicle type 9), anim time 0.135f.
    ResetFakes();
    Put<uint8>(g_ped.b, 0x585, 1);
    Put<int32>(g_vehicle.b, 0x734, 9);
    Put<float>(g_pedMatrix.b, 0x30, 1.0f);
    Put<float>(g_pedMatrix.b, 0x34, 2.0f);
    Put<float>(g_pedMatrix.b, 0x38, 12.0f); // current z + base
    g_findZResultZ = 20.0f;
    {
        Self task(Vehicle(), 8, Utility());
        task.m_pAnim = Anim();
        Put<int16>(g_anim.b, 0x44, 385);
        Put<float>(g_anim.b, 0x38, 0.135f);
        assert(task.SetPedPosition(Ped()));
        assert(g_setPedPosCalls == 1);
        assert(g_findZCalls == 1);
        assert(g_findZVec[0] == 1.0f && g_findZVec[1] == 2.0f);
        assert(g_findZVec[2] == 12.0f);
        assert(g_findZIgnore == g_vehicle.b);
        assert(ignoreEntityStorage == nullptr);
        // 12 + (20 - 12) * (0.135 / 0.27) == 16
        assert(Near(Get<float>(g_pedMatrix.b, 0x38), 16.0f));
        task.m_pAnim = nullptr;
    }
    // Found z not above current: no write. Wrong anim id: no
    // write either (FindZ still runs).
    ResetFakes();
    Put<uint8>(g_ped.b, 0x585, 1);
    Put<float>(g_pedMatrix.b, 0x38, 12.0f);
    g_findZResultZ = 12.0f;
    {
        Self task(Vehicle(), 8, Utility());
        task.m_pAnim = Anim();
        Put<int16>(g_anim.b, 0x44, 384);
        Put<float>(g_anim.b, 0x38, 0.07f);
        assert(task.SetPedPosition(Ped()));
        assert(g_findZCalls == 1);
        assert(Get<float>(g_pedMatrix.b, 0x38) == 12.0f);
        Put<int16>(g_anim.b, 0x44, 386);
        g_findZResultZ = 20.0f;
        assert(task.SetPedPosition(Ped()));
        assert(g_findZCalls == 2);
        assert(Get<float>(g_pedMatrix.b, 0x38) == 12.0f);
        task.m_pAnim = nullptr;
    }
    // No ped matrix: position read from ped+0x08.
    ResetFakes();
    Put<uint8>(g_ped.b, 0x585, 1);
    Put<void*>(g_ped.b, 0x18, nullptr);
    Put<float>(g_ped.b, 0x08, 4.0f);
    Put<float>(g_ped.b, 0x0C, 5.0f);
    Put<float>(g_ped.b, 0x10, 6.0f);
    g_findZResultZ = 6.0f; // not above current: no matrix deref
    {
        Self task(Vehicle(), 8, Utility());
        task.m_pAnim = Anim();
        Put<int16>(g_anim.b, 0x44, 384);
        assert(task.SetPedPosition(Ped()));
        assert(g_findZVec[0] == 4.0f && g_findZVec[1] == 5.0f);
        assert(g_findZVec[2] == 6.0f);
        task.m_pAnim = nullptr;
    }

    // Finish callback.
    ResetFakes();
    {
        Self task(Vehicle(), 8, Utility());
        task.m_pAnim = Anim();
        Self::FinishAnimCarJumpOutCB(Anim(), &task);
        assert(task.m_pAnim == nullptr);
        assert(task.m_bIsFinished);
    }

    std::printf("test_task_simple_car_jump_out: OK\n");
    return 0;
}
