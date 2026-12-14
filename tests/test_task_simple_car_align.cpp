// Host tests for CTaskSimpleCarAlign
// (source/game/Task/TaskSimpleCarAlign.cpp). Recording fakes
// for every external; stubs for already-reversed symbols are
// weak (attribute in front), the rest are strong and live only
// here (base CTaskSimple/CTask stubs must beat the weak inert
// ones in tests/collision_stubs.cpp). No libc/libm/std:: stubs;
// the base-class typeinfo is provided like the other task
// tests. Reversed != verified: these tests pin the behaviour
// read from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskSimpleCarAlign.h"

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

Raw g_vehicle, g_ped, g_handling, g_vehMatrix, g_pedMatrix, g_anim,
    g_utility, g_clump;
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
int g_getPosCalls = 0;
const void* g_getPosVehicle = nullptr;
int32 g_getPosDoor = -99;
CVector g_doorPos;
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
int g_radianCalls = 0;
float g_radianArgs[4] = {};
float g_radianResult = 1.25f;
int g_limitCalls = 0;
float g_limitArg = 0.0f;

void ResetFakes() {
    for (Raw* r : {&g_vehicle, &g_ped, &g_handling, &g_vehMatrix,
                   &g_pedMatrix, &g_anim, &g_utility, &g_clump})
        std::memset(r->b, 0, sizeof(r->b));
    Put<void*>(g_vehicle.b, 0x18, g_vehMatrix.b);
    Put<void*>(g_vehicle.b, 0x4A8, g_handling.b);
    Put<void*>(g_ped.b, 0x18, g_pedMatrix.b);
    Put<void*>(g_ped.b, 0x20, g_clump.b);
    g_allocSizes.clear();
    g_deleteCalls = 0;
    g_baseCtorCalls = g_baseDtorCalls = 0;
    g_registerCalls = g_cleanupCalls = 0;
    g_registerVehicle = g_cleanupVehicle = nullptr;
    g_registerRef = g_cleanupRef = nullptr;
    g_setFinishCalls = 0;
    g_finishAnim = g_finishCallback = g_finishData = nullptr;
    g_getPosCalls = 0;
    g_getPosVehicle = nullptr;
    g_getPosDoor = -99;
    g_doorPos = CVector(0.0f, 0.0f, 0.0f);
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
    g_radianCalls = 0;
    g_radianArgs[0] = g_radianArgs[1] = g_radianArgs[2] =
        g_radianArgs[3] = 0.0f;
    g_radianResult = 1.25f;
    g_limitCalls = 0;
    g_limitArg = 0.0f;
}
CVehicle* Vehicle() {
    return reinterpret_cast<CVehicle*>(g_vehicle.b);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CTaskUtilityLineUpPedWithCar* Utility() {
    return reinterpret_cast<CTaskUtilityLineUpPedWithCar*>(
        g_utility.b);
}
void SetVehRight(float x, float y, float z) {
    Put<float>(g_vehMatrix.b, 0x00, x);
    Put<float>(g_vehMatrix.b, 0x04, y);
    Put<float>(g_vehMatrix.b, 0x08, z);
}
void SetPedForward(float x, float y, float z) {
    Put<float>(g_pedMatrix.b, 0x10, x);
    Put<float>(g_pedMatrix.b, 0x14, y);
    Put<float>(g_pedMatrix.b, 0x18, z);
}
using Self = CTaskSimpleCarAlign;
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
char vehicleAnimGroupsStorage[0x94 * 256]
    asm("_ZN21CVehicleAnimGroupData19m_vehicleAnimGroupsE");
float msMinHeightForJumpStorage
    asm("_ZN19CTaskSimpleCarAlign20ms_fMinHeightForJumpE") = 4.4f;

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
__attribute__((weak)) float FakeLimitRadianAngle(float angle)
    asm("_ZN8CGeneral16LimitRadianAngleEf");
__attribute__((weak)) float FakeLimitRadianAngle(float angle) {
    ++g_limitCalls;
    g_limitArg = angle;
    return angle;
}
__attribute__((weak)) float FakeGetRadianAngleBetweenPoints(
    float x1, float y1, float x2, float y2)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
__attribute__((weak)) float FakeGetRadianAngleBetweenPoints(
    float x1, float y1, float x2, float y2) {
    ++g_radianCalls;
    g_radianArgs[0] = x1;
    g_radianArgs[1] = y1;
    g_radianArgs[2] = x2;
    g_radianArgs[3] = y2;
    return g_radianResult;
}
} // extern "C"

// Weak, already reversed; outside extern "C" (CVector return).
__attribute__((weak)) CVector FakeGetPositionToOpenCarDoor(
    const CVehicle& vehicle, int32 door)
    asm("_ZN13CCarEnterExit24GetPositionToOpenCarDoorERK8CVehiclei");
__attribute__((weak)) CVector FakeGetPositionToOpenCarDoor(
    const CVehicle& vehicle, int32 door) {
    ++g_getPosCalls;
    g_getPosVehicle = &vehicle;
    g_getPosDoor = door;
    return g_doorPos;
}

// Base typeinfo, like the other task tests.
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");

int main() {
    // Ctor / GetTaskType / Clone / dtor.
    ResetFakes();
    {
        Self task(Vehicle(), CVector(1.0f, 2.0f, 3.0f), 8,
                  Utility());
        assert(g_baseCtorCalls == 1);
        assert(!task.m_bIsFinished);
        assert(task.m_pAnim == nullptr);
        assert(task.m_pTargetVehicle == Vehicle());
        assert(task.m_vTargetDoorPos.x == 1.0f &&
               task.m_vTargetDoorPos.y == 2.0f &&
               task.m_vTargetDoorPos.z == 3.0f);
        assert(task.m_iTargetDoor == 8);
        assert(task.m_pUtility == Utility());
        assert(g_registerCalls == 1);
        assert(g_registerVehicle == g_vehicle.b);
        assert(g_registerRef ==
               reinterpret_cast<void**>(&task.m_pTargetVehicle));
        assert(task.GetTaskType() == 801);

        task.m_bIsFinished = true;
        task.m_pAnim =
            reinterpret_cast<CAnimBlendAssociation*>(g_anim.b);
        CTask* clone = task.Clone();
        assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x40);
        Self* c = static_cast<Self*>(clone);
        assert(!c->m_bIsFinished); // not copied (quirk)
        assert(c->m_pAnim == nullptr);
        assert(c->m_pTargetVehicle == Vehicle());
        assert(c->m_vTargetDoorPos.z == 3.0f);
        assert(c->m_iTargetDoor == 8);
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

    // Ctor with null vehicle registers nothing.
    ResetFakes();
    {
        Self task(nullptr, CVector(), 10, nullptr);
        assert(g_registerCalls == 0);
        assert(task.ProcessPed(Ped())); // no vehicle: finished
        assert(g_getPosCalls == 0);
    }
    assert(g_cleanupCalls == 0);

    // MakeAbortable.
    ResetFakes();
    {
        Self task(Vehicle(), CVector(), 8, Utility());
        assert(!task.MakeAbortable(Ped(), 1, nullptr));
        assert(task.MakeAbortable(Ped(), 2, nullptr)); // no anim
        task.m_pAnim =
            reinterpret_cast<CAnimBlendAssociation*>(g_anim.b);
        Put<float>(g_anim.b, 0x34, 0.5f);
        assert(!task.MakeAbortable(Ped(), 3, nullptr));
        assert(Get<float>(g_anim.b, 0x34) == 0.5f);
        assert(task.MakeAbortable(Ped(), 2, nullptr));
        assert(Get<float>(g_anim.b, 0x34) == -1000.0f);
        task.m_pAnim = nullptr;
    }

    // ProcessPed full path: FixHeading reflects, StartAnim arms
    // the callback; anim id 354 (door 8, height above 4.4).
    ResetFakes();
    {
        Self task(Vehicle(), CVector(), 8, Utility());
        SetVehRight(1.0f, 0.0f, 0.0f);
        SetPedForward(0.05f, 1.0f, 0.0f); // dot 0.05 in (0, 0.1)
        Put<float>(g_pedMatrix.b, 0x38, 1.0f); // ped z
        g_doorPos = CVector(0.0f, 0.0f, 10.0f);
        Put<uint8>(g_handling.b, 0xDE, 3);
        assert(!task.ProcessPed(Ped()));
        assert(g_radianCalls == 1);
        assert(Near(g_radianArgs[0], -0.05f));
        assert(Near(g_radianArgs[1], 1.0f));
        assert(g_radianArgs[2] == 0.0f && g_radianArgs[3] == 0.0f);
        assert(g_limitCalls == 1 && g_limitArg == 1.25f);
        assert(Get<float>(g_ped.b, 0x6C4) == 1.25f);
        assert(Get<float>(g_ped.b, 0x6C8) == 1.25f);
        assert(g_getPosCalls == 1);
        assert(g_getPosVehicle == g_vehicle.b && g_getPosDoor == 8);
        assert(g_getGroupCalls == 1);
        assert(g_groupPtr == vehicleAnimGroupsStorage + 3 * 0x94);
        assert(g_groupAnimId == 354);
        assert(g_blendCalls == 1);
        assert(g_blendClump == g_clump.b);
        assert(g_blendGroup == 77 && g_blendAnimId == 354);
        assert(g_blendDelta == 4.0f);
        assert(task.m_pAnim ==
               reinterpret_cast<CAnimBlendAssociation*>(g_anim.b));
        assert(g_setFinishCalls == 1);
        assert(g_finishAnim == g_anim.b);
        assert(g_finishCallback == reinterpret_cast<void*>(
                                       &Self::FinishAnimCarAlignCB));
        assert(g_finishData == &task);

        // Anim running: still not finished, nothing re-run.
        assert(!task.ProcessPed(Ped()));
        assert(g_blendCalls == 1 && g_getPosCalls == 1);

        // Finish callback: clears anim, marks finished.
        Self::FinishAnimCarAlignCB(task.m_pAnim, &task);
        assert(task.m_pAnim == nullptr);
        assert(task.m_bIsFinished);
        assert(task.ProcessPed(Ped()));
        assert(g_blendCalls == 1);
    }

    // StartAnim anim-id selection: door 10/11 vs other, height
    // strictly above ms_fMinHeightForJump, negative clamped.
    ResetFakes();
    {
        Put<float>(g_pedMatrix.b, 0x38, 0.0f); // ped z
        struct Case {
            int32 door;
            float doorZ;
            int32 animId;
        };
        const Case cases[] = {
            {10, 0.0f, 351},  {11, 10.0f, 353}, {9, 0.0f, 352},
            {8, 4.4f, 352},   // equal is not above (quirk)
            {10, -5.0f, 351}, // clamped to 0
        };
        for (const Case& c : cases) {
            Self task(Vehicle(), CVector(), c.door, Utility());
            g_doorPos = CVector(0.0f, 0.0f, c.doorZ);
            task.StartAnim(Ped());
            assert(g_blendAnimId == c.animId);
            assert(g_groupAnimId == c.animId);
            task.m_pAnim = nullptr;
        }
        // No ped matrix: placement z at ped+0x10.
        Put<void*>(g_ped.b, 0x18, nullptr);
        Put<float>(g_ped.b, 0x10, 20.0f);
        Self task(Vehicle(), CVector(), 8, Utility());
        g_doorPos = CVector(0.0f, 0.0f, 10.0f);
        task.StartAnim(Ped());
        assert(g_blendAnimId == 352); // height clamped to 0
        task.m_pAnim = nullptr;
    }

    // FixHeading no-ops and door-10 negation / no-matrix path.
    ResetFakes();
    {
        Self task(Vehicle(), CVector(), 8, Utility());
        SetVehRight(1.0f, 0.0f, 0.0f);
        SetPedForward(-1.0f, 0.0f, 0.0f); // dot -1
        task.FixHeading(Ped());
        assert(g_radianCalls == 0);
        SetPedForward(0.5f, 1.0f, 0.0f); // dot 0.5 >= 0.1
        task.FixHeading(Ped());
        assert(g_radianCalls == 0);
        Put<int32>(g_vehicle.b, 0x734, 9); // not a car (INFERENSI)
        SetPedForward(0.05f, 1.0f, 0.0f);
        task.FixHeading(Ped());
        assert(g_radianCalls == 0);
        Put<int32>(g_vehicle.b, 0x734, 0);
    }
    ResetFakes();
    {
        // Door 10 negates the right vector.
        Self task(Vehicle(), CVector(), 10, Utility());
        SetVehRight(1.0f, 0.0f, 0.0f);
        SetPedForward(-0.05f, 1.0f, 0.0f);
        task.FixHeading(Ped());
        assert(g_radianCalls == 1);
        assert(Near(g_radianArgs[0], 0.05f));
        assert(Near(g_radianArgs[1], 1.0f));
    }
    ResetFakes();
    {
        // No ped matrix: forward from heading angle 0 = (0,1,0).
        Self task(Vehicle(), CVector(), 8, Utility());
        Put<void*>(g_ped.b, 0x18, nullptr);
        Put<float>(g_ped.b, 0x14, 0.0f);
        SetVehRight(1.0f, 0.05f, 0.0f); // dot 0.05
        task.FixHeading(Ped());
        assert(g_radianCalls == 1);
        assert(Near(g_radianArgs[0], -0.1f));
        assert(Near(g_radianArgs[1], 0.995f));
    }
    ResetFakes();
    {
        Self task(nullptr, CVector(), 8, Utility());
        task.FixHeading(Ped()); // no vehicle: no-op
        assert(g_radianCalls == 0);
    }

    // SetPedPosition: door position computed and discarded
    // (quirk), utility runs, always true.
    ResetFakes();
    {
        Self task(Vehicle(), CVector(), 11, Utility());
        task.m_pAnim =
            reinterpret_cast<CAnimBlendAssociation*>(g_anim.b);
        g_doorPos = CVector(9.0f, 9.0f, 9.0f);
        assert(task.SetPedPosition(Ped()));
        assert(g_getPosCalls == 1 && g_getPosDoor == 11);
        assert(g_utilityCalls == 1);
        assert(g_utilitySelf == g_utility.b);
        assert(g_utilityPed == g_ped.b);
        assert(g_utilityVehicle == g_vehicle.b);
        assert(g_utilityAnim == g_anim.b);
        task.m_pAnim = nullptr;
    }

    std::printf("test_task_simple_car_align: OK\n");
    return 0;
}
