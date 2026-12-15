// Host tests for CTask (source/game/Task/Task.cpp).
// Recording fakes for every external; stubs for already-reversed
// symbols are weak (attribute in front of the out-of-line
// definition), not-yet-reversed ones (including those with weak
// inert stubs in collision_stubs.cpp) are strong. No
// libc/libm/std:: or CTask vtable/typeinfo stubs. Reversed !=
// verified: these tests pin the behaviour read from the
// disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <string>
#include <vector>

#include "game/Core/Pools.h"
#include "game/Task/Task.h"

namespace {
struct Call {
    std::string name;
    void* self;
    std::vector<int64> args;
    std::vector<float> fargs;
};
std::vector<Call> g_calls;
alignas(16) char g_sentinel[256];
alignas(16) char g_entity[256];
std::vector<uint8> g_stream;
std::size_t g_cursor = 0;
std::vector<int> g_loadSizes;
std::vector<std::vector<uint8>> g_saved;
std::vector<int> g_savedFence; // UseDataFence seen by Save

void Record(const char* name, void* self,
            std::initializer_list<int64> args,
            std::initializer_list<float> fargs) {
    g_calls.push_back({name, self, args, fargs});
}
const Call* FindCall(const char* name) {
    for (const Call& call : g_calls)
        if (call.name == name)
            return &call;
    return nullptr;
}
int CountCalls(const char* name) {
    int count = 0;
    for (const Call& call : g_calls)
        if (call.name == name)
            ++count;
    return count;
}
template <typename T>
T Get(const void* p, int offset) {
    T value;
    std::memcpy(&value, static_cast<const char*>(p) + offset,
                sizeof(T));
    return value;
}
} // namespace

// --- globals ----------------------------------------------------
// Strong: not defined by any reversed TU yet (weak inert stubs
// exist in collision_stubs.cpp for the fence globals).
uint8 g_useDataFence asm("UseDataFence");
uint16 g_dataFence asm("DataFence");
int32 g_currentSaveFenceCount asm("currentSaveFenceCount");
// Weak: already defined by reversed Core/Pools.cpp.
__attribute__((weak)) CTaskPool* CPools::ms_pTaskPool = nullptr;

// --- Load/Save fakes (reversed: weak) ---------------------------
__attribute__((weak)) void stub_LoadData(void* dst, int64 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
__attribute__((weak)) void stub_LoadData(void* dst, int64 size) {
    g_loadSizes.push_back(static_cast<int>(size));
    assert(g_cursor + static_cast<std::size_t>(size) <=
           g_stream.size());
    std::memcpy(dst, g_stream.data() + g_cursor,
                static_cast<std::size_t>(size));
    g_cursor += static_cast<std::size_t>(size);
}
__attribute__((weak)) void stub_SaveData(void* src, int64 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void stub_SaveData(void* src, int64 size) {
    const uint8* bytes = static_cast<const uint8*>(src);
    g_saved.emplace_back(bytes, bytes + size);
    g_savedFence.push_back(g_useDataFence);
}

// --- external stubs ---------------------------------------------
alignas(16) char stub_ExtVTable_CTaskComplexBeStill[64] asm("_ZTV19CTaskComplexBeStill"); // vtable for CTaskComplexBeStill
alignas(16) char stub_ExtVTable_CTaskComplexDiveFromAttachedEntityAndGetUp[64] asm("_ZTV42CTaskComplexDiveFromAttachedEntityAndGetUp"); // vtable for CTaskComplexDiveFromAttachedEntityAndGetUp
alignas(16) char stub_ExtVTable_CTaskComplexUseClosestFreeScriptedAttractorRun[64] asm("_ZTV46CTaskComplexUseClosestFreeScriptedAttractorRun"); // vtable for CTaskComplexUseClosestFreeScriptedAttractorRun
alignas(16) char stub_ExtVTable_CTaskComplexUseClosestFreeScriptedAttractorSprint[64] asm("_ZTV49CTaskComplexUseClosestFreeScriptedAttractorSprint"); // vtable for CTaskComplexUseClosestFreeScriptedAttractorSprint
alignas(16) char stub_ExtVTable_CTaskSimpleAbseil[64] asm("_ZTV17CTaskSimpleAbseil"); // vtable for CTaskSimpleAbseil
alignas(16) char stub_ExtVTable_CTaskSimpleChat[64] asm("_ZTV15CTaskSimpleChat"); // vtable for CTaskSimpleChat
alignas(16) char stub_ExtVTable_CTaskSimpleCower[64] asm("_ZTV16CTaskSimpleCower"); // vtable for CTaskSimpleCower
alignas(16) char stub_ExtVTable_CTaskSimpleDetonate[64] asm("_ZTV19CTaskSimpleDetonate"); // vtable for CTaskSimpleDetonate
alignas(16) char stub_ExtVTable_CTaskSimpleFinishBrain[64] asm("_ZTV22CTaskSimpleFinishBrain"); // vtable for CTaskSimpleFinishBrain
alignas(16) char stub_ExtVTable_CTaskSimpleHailTaxi[64] asm("_ZTV19CTaskSimpleHailTaxi"); // vtable for CTaskSimpleHailTaxi
alignas(16) char stub_ExtVTable_CTaskSimpleHailTaxiAndPause[64] asm("_ZTV27CTaskSimpleHailTaxiAndPause"); // vtable for CTaskSimpleHailTaxiAndPause
alignas(16) char stub_ExtVTable_CTaskSimpleHandsUp[64] asm("_ZTV18CTaskSimpleHandsUp"); // vtable for CTaskSimpleHandsUp
alignas(16) char stub_ExtVTable_CTaskSimpleHitByGunFromFront[64] asm("_ZTV28CTaskSimpleHitByGunFromFront"); // vtable for CTaskSimpleHitByGunFromFront
alignas(16) char stub_ExtVTable_CTaskSimpleHitByGunFromLeft[64] asm("_ZTV27CTaskSimpleHitByGunFromLeft"); // vtable for CTaskSimpleHitByGunFromLeft
alignas(16) char stub_ExtVTable_CTaskSimpleHitByGunFromRear[64] asm("_ZTV27CTaskSimpleHitByGunFromRear"); // vtable for CTaskSimpleHitByGunFromRear
alignas(16) char stub_ExtVTable_CTaskSimpleHitByGunFromRight[64] asm("_ZTV28CTaskSimpleHitByGunFromRight"); // vtable for CTaskSimpleHitByGunFromRight
alignas(16) char stub_ExtVTable_CTaskSimpleHitFromBack[64] asm("_ZTV22CTaskSimpleHitFromBack"); // vtable for CTaskSimpleHitFromBack
alignas(16) char stub_ExtVTable_CTaskSimpleHitFromBehind[64] asm("_ZTV24CTaskSimpleHitFromBehind"); // vtable for CTaskSimpleHitFromBehind
alignas(16) char stub_ExtVTable_CTaskSimpleHitFromFront[64] asm("_ZTV23CTaskSimpleHitFromFront"); // vtable for CTaskSimpleHitFromFront
alignas(16) char stub_ExtVTable_CTaskSimpleHitFromLeft[64] asm("_ZTV22CTaskSimpleHitFromLeft"); // vtable for CTaskSimpleHitFromLeft
alignas(16) char stub_ExtVTable_CTaskSimpleHitFromRight[64] asm("_ZTV23CTaskSimpleHitFromRight"); // vtable for CTaskSimpleHitFromRight
alignas(16) char stub_ExtVTable_CTaskSimpleHitWall[64] asm("_ZTV18CTaskSimpleHitWall"); // vtable for CTaskSimpleHitWall
alignas(16) char stub_ExtVTable_CTaskSimpleLookAbout[64] asm("_ZTV20CTaskSimpleLookAbout"); // vtable for CTaskSimpleLookAbout
alignas(16) char stub_ExtVTable_CTaskSimpleOnEscalator[64] asm("_ZTV22CTaskSimpleOnEscalator"); // vtable for CTaskSimpleOnEscalator
alignas(16) char stub_ExtVTable_CTaskSimplePause[64] asm("_ZTV16CTaskSimplePause"); // vtable for CTaskSimplePause
alignas(16) char stub_ExtVTable_CTaskSimpleScratchHead[64] asm("_ZTV22CTaskSimpleScratchHead"); // vtable for CTaskSimpleScratchHead
alignas(16) char stub_ExtVTable_CTaskSimpleSetCharDecisionMaker[64] asm("_ZTV31CTaskSimpleSetCharDecisionMaker"); // vtable for CTaskSimpleSetCharDecisionMaker
alignas(16) char stub_ExtVTable_CTaskSimpleUseAtm[64] asm("_ZTV17CTaskSimpleUseAtm"); // vtable for CTaskSimpleUseAtm
__attribute__((weak)) int32 stub_Ext_CPedIntelligence__ms_iDesiredMoveState asm("_ZN16CPedIntelligence20ms_iDesiredMoveStateE"); // CPedIntelligence::ms_iDesiredMoveState
__attribute__((weak)) void* stub_Ext_CPools_GetPed(int32 a0) asm("_ZN6CPools6GetPedEi");
__attribute__((weak)) void* stub_Ext_CPools_GetPed(int32 a0) { Record("Ext_CPools_GetPed", nullptr, {a0}, {}); return &g_entity; } // CPools::GetPed(int)
__attribute__((weak)) int32 stub_Ext_CPools_GetPedRef(const void* a0) asm("_ZN6CPools9GetPedRefEP4CPed");
__attribute__((weak)) int32 stub_Ext_CPools_GetPedRef(const void* a0) { Record("Ext_CPools_GetPedRef", const_cast<void*>(a0), {}, {}); return 4242; } // CPools::GetPedRef(CPed*)
__attribute__((weak)) void* stub_Ext_CPools_GetVehicle(int32 a0) asm("_ZN6CPools10GetVehicleEi");
__attribute__((weak)) void* stub_Ext_CPools_GetVehicle(int32 a0) { Record("Ext_CPools_GetVehicle", nullptr, {a0}, {}); return &g_entity; } // CPools::GetVehicle(int)
__attribute__((weak)) void stub_Ext_CRunningScript_GivePedScriptedTask(void* self, int64 a0, const void* a1, int64 a2) asm("_ZN14CRunningScript19GivePedScriptedTaskEiP5CTaski");
__attribute__((weak)) void stub_Ext_CRunningScript_GivePedScriptedTask(void* self, int64 a0, const void* a1, int64 a2) { Record("Ext_CRunningScript_GivePedScriptedTask", self, {a0, (int64)(uintptr_t)a1, a2}, {});  } // CRunningScript::GivePedScriptedTask(int, CTask*, int)
__attribute__((weak)) void* stub_Ext_CTaskComplexAvoidOtherPedWhileWandering_CreateTask() asm("_ZN39CTaskComplexAvoidOtherPedWhileWandering10CreateTaskEv");
__attribute__((weak)) void* stub_Ext_CTaskComplexAvoidOtherPedWhileWandering_CreateTask() { Record("Ext_CTaskComplexAvoidOtherPedWhileWandering_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexAvoidOtherPedWhileWandering::CreateTask()
__attribute__((weak)) void* stub_Ext_CTaskComplexBeInGroup_CreateTask() asm("_ZN21CTaskComplexBeInGroup10CreateTaskEv");
__attribute__((weak)) void* stub_Ext_CTaskComplexBeInGroup_CreateTask() { Record("Ext_CTaskComplexBeInGroup_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexBeInGroup::CreateTask()
void* stub_Ext_CTaskComplexCarDriveMissionFleeScene_CreateTask() asm("_ZN36CTaskComplexCarDriveMissionFleeScene10CreateTaskEv");
void* stub_Ext_CTaskComplexCarDriveMissionFleeScene_CreateTask() { Record("Ext_CTaskComplexCarDriveMissionFleeScene_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexCarDriveMissionFleeScene::CreateTask()
void* stub_Ext_CTaskComplexCarDriveMissionKillPed_CreateTask() asm("_ZN34CTaskComplexCarDriveMissionKillPed10CreateTaskEv");
void* stub_Ext_CTaskComplexCarDriveMissionKillPed_CreateTask() { Record("Ext_CTaskComplexCarDriveMissionKillPed_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexCarDriveMissionKillPed::CreateTask()
void* stub_Ext_CTaskComplexCarDriveMission_CreateTask() asm("_ZN27CTaskComplexCarDriveMission10CreateTaskEv");
void* stub_Ext_CTaskComplexCarDriveMission_CreateTask() { Record("Ext_CTaskComplexCarDriveMission_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexCarDriveMission::CreateTask()
void* stub_Ext_CTaskComplexCarDriveWander_CreateTask() asm("_ZN26CTaskComplexCarDriveWander10CreateTaskEv");
void* stub_Ext_CTaskComplexCarDriveWander_CreateTask() { Record("Ext_CTaskComplexCarDriveWander_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexCarDriveWander::CreateTask()
__attribute__((weak)) void* stub_Ext_CTaskComplexCarDrive_CreateTask() asm("_ZN20CTaskComplexCarDrive10CreateTaskEv");
__attribute__((weak)) void* stub_Ext_CTaskComplexCarDrive_CreateTask() { Record("Ext_CTaskComplexCarDrive_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexCarDrive::CreateTask()
__attribute__((weak)) void* stub_Ext_CTaskComplexCrossRoadLookAndAchieveHeading_CreateTask() asm("_ZN42CTaskComplexCrossRoadLookAndAchieveHeading10CreateTaskEv");
__attribute__((weak)) void* stub_Ext_CTaskComplexCrossRoadLookAndAchieveHeading_CreateTask() { Record("Ext_CTaskComplexCrossRoadLookAndAchieveHeading_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexCrossRoadLookAndAchieveHeading::CreateTask()
__attribute__((weak)) void* stub_Ext_CTaskComplexDestroyCar_CreateTask() asm("_ZN22CTaskComplexDestroyCar10CreateTaskEv");
__attribute__((weak)) void* stub_Ext_CTaskComplexDestroyCar_CreateTask() { Record("Ext_CTaskComplexDestroyCar_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexDestroyCar::CreateTask()
__attribute__((weak)) void* stub_Ext_CTaskComplexDieInCar_CtorC1(void* self, int64 a0) asm("_ZN20CTaskComplexDieInCarC1E11eWeaponType");
__attribute__((weak)) void* stub_Ext_CTaskComplexDieInCar_CtorC1(void* self, int64 a0) { Record("Ext_CTaskComplexDieInCar_CtorC1", self, {a0}, {}); return self; } // CTaskComplexDieInCar::CTaskComplexDieInCar(eWeaponType)
__attribute__((weak)) void* stub_Ext_CTaskComplexDie_CreateTask() asm("_ZN15CTaskComplexDie10CreateTaskEv");
__attribute__((weak)) void* stub_Ext_CTaskComplexDie_CreateTask() { Record("Ext_CTaskComplexDie_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexDie::CreateTask()
void* stub_Ext_CTaskComplexDragPedFromCar_CreateTask() asm("_ZN26CTaskComplexDragPedFromCar10CreateTaskEv");
void* stub_Ext_CTaskComplexDragPedFromCar_CreateTask() { Record("Ext_CTaskComplexDragPedFromCar_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexDragPedFromCar::CreateTask()
void* stub_Ext_CTaskComplexDrivePointRoute_CreateTask() asm("_ZN27CTaskComplexDrivePointRoute10CreateTaskEv");
void* stub_Ext_CTaskComplexDrivePointRoute_CreateTask() { Record("Ext_CTaskComplexDrivePointRoute_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexDrivePointRoute::CreateTask()
__attribute__((weak)) void* stub_Ext_CTaskComplexDriveToPoint_CreateTask() asm("_ZN24CTaskComplexDriveToPoint10CreateTaskEv");
__attribute__((weak)) void* stub_Ext_CTaskComplexDriveToPoint_CreateTask() { Record("Ext_CTaskComplexDriveToPoint_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexDriveToPoint::CreateTask()
void* stub_Ext_CTaskComplexEnterAnyCarAsDriver_CtorC1(void* self) asm("_ZN31CTaskComplexEnterAnyCarAsDriverC1Ev");
void* stub_Ext_CTaskComplexEnterAnyCarAsDriver_CtorC1(void* self) { Record("Ext_CTaskComplexEnterAnyCarAsDriver_CtorC1", self, {}, {}); return self; } // CTaskComplexEnterAnyCarAsDriver::CTaskComplexEnterAnyCarAsDriver()
void* stub_Ext_CTaskComplexEnterBoatAsDriver_CtorC1(void* self, const void* a0) asm("_ZN29CTaskComplexEnterBoatAsDriverC1EP8CVehicle");
void* stub_Ext_CTaskComplexEnterBoatAsDriver_CtorC1(void* self, const void* a0) { Record("Ext_CTaskComplexEnterBoatAsDriver_CtorC1", self, {(int64)(uintptr_t)a0}, {}); return self; } // CTaskComplexEnterBoatAsDriver::CTaskComplexEnterBoatAsDriver(CVehicle*)
__attribute__((weak)) void* stub_Ext_CTaskComplexEnterCarAsDriverTimed_CtorC1(void* self, const void* a0, int64 a1) asm("_ZN33CTaskComplexEnterCarAsDriverTimedC1EP8CVehiclei");
__attribute__((weak)) void* stub_Ext_CTaskComplexEnterCarAsDriverTimed_CtorC1(void* self, const void* a0, int64 a1) { Record("Ext_CTaskComplexEnterCarAsDriverTimed_CtorC1", self, {(int64)(uintptr_t)a0, a1}, {}); return self; } // CTaskComplexEnterCarAsDriverTimed::CTaskComplexEnterCarAsDriverTimed(CVehicle*, int)
__attribute__((weak)) int32 stub_Ext_CTaskComplexEnterCarAsDriverTimed__ms_iTime asm("_ZN33CTaskComplexEnterCarAsDriverTimed8ms_iTimeE"); // CTaskComplexEnterCarAsDriverTimed::ms_iTime
void* stub_Ext_CTaskComplexEnterCarAsDriver_CtorC1(void* self, const void* a0) asm("_ZN28CTaskComplexEnterCarAsDriverC1EP8CVehicle");
void* stub_Ext_CTaskComplexEnterCarAsDriver_CtorC1(void* self, const void* a0) { Record("Ext_CTaskComplexEnterCarAsDriver_CtorC1", self, {(int64)(uintptr_t)a0}, {}); return self; } // CTaskComplexEnterCarAsDriver::CTaskComplexEnterCarAsDriver(CVehicle*)
__attribute__((weak)) void* stub_Ext_CTaskComplexEnterCarAsPassengerTimed_CreateTask() asm("_ZN36CTaskComplexEnterCarAsPassengerTimed10CreateTaskEv");
__attribute__((weak)) void* stub_Ext_CTaskComplexEnterCarAsPassengerTimed_CreateTask() { Record("Ext_CTaskComplexEnterCarAsPassengerTimed_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexEnterCarAsPassengerTimed::CreateTask()
__attribute__((weak)) void* stub_Ext_CTaskComplexEnterCarAsPassengerWait_CreateTask() asm("_ZN35CTaskComplexEnterCarAsPassengerWait10CreateTaskEv");
__attribute__((weak)) void* stub_Ext_CTaskComplexEnterCarAsPassengerWait_CreateTask() { Record("Ext_CTaskComplexEnterCarAsPassengerWait_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexEnterCarAsPassengerWait::CreateTask()
void* stub_Ext_CTaskComplexEnterCarAsPassenger_CreateTask() asm("_ZN31CTaskComplexEnterCarAsPassenger10CreateTaskEv");
void* stub_Ext_CTaskComplexEnterCarAsPassenger_CreateTask() { Record("Ext_CTaskComplexEnterCarAsPassenger_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexEnterCarAsPassenger::CreateTask()
__attribute__((weak)) void* stub_Ext_CTaskComplexEvasiveCower_CreateTask() asm("_ZN24CTaskComplexEvasiveCower10CreateTaskEv");
__attribute__((weak)) void* stub_Ext_CTaskComplexEvasiveCower_CreateTask() { Record("Ext_CTaskComplexEvasiveCower_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexEvasiveCower::CreateTask()
__attribute__((weak)) void* stub_Ext_CTaskComplexEvasiveDiveAndGetUp_CreateTask() asm("_ZN31CTaskComplexEvasiveDiveAndGetUp10CreateTaskEv");
__attribute__((weak)) void* stub_Ext_CTaskComplexEvasiveDiveAndGetUp_CreateTask() { Record("Ext_CTaskComplexEvasiveDiveAndGetUp_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexEvasiveDiveAndGetUp::CreateTask()
__attribute__((weak)) void* stub_Ext_CTaskComplexEvasiveDiveAndGetUp_CtorC2(void* self, const void* a0, int64 a1, const void* a2, int64 a3) asm("_ZN31CTaskComplexEvasiveDiveAndGetUpC2EP8CVehicleiRK7CVectorb");
__attribute__((weak)) void* stub_Ext_CTaskComplexEvasiveDiveAndGetUp_CtorC2(void* self, const void* a0, int64 a1, const void* a2, int64 a3) { Record("Ext_CTaskComplexEvasiveDiveAndGetUp_CtorC2", self, {(int64)(uintptr_t)a0, a1, (int64)(uintptr_t)a2, a3}, {}); return self; } // CTaskComplexEvasiveDiveAndGetUp::CTaskComplexEvasiveDiveAndGetUp(CVehicle*, int, CVector const&, bool)
__attribute__((weak)) void* stub_Ext_CTaskComplexEvasiveStep_CreateTask() asm("_ZN23CTaskComplexEvasiveStep10CreateTaskEv");
__attribute__((weak)) void* stub_Ext_CTaskComplexEvasiveStep_CreateTask() { Record("Ext_CTaskComplexEvasiveStep_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexEvasiveStep::CreateTask()
void* stub_Ext_CTaskComplexExtinguishFireOnFoot_CtorC1(void* self, const void* a0) asm("_ZN32CTaskComplexExtinguishFireOnFootC1ERK7CVector");
void* stub_Ext_CTaskComplexExtinguishFireOnFoot_CtorC1(void* self, const void* a0) { Record("Ext_CTaskComplexExtinguishFireOnFoot_CtorC1", self, {(int64)(uintptr_t)a0}, {}); return self; } // CTaskComplexExtinguishFireOnFoot::CTaskComplexExtinguishFireOnFoot(CVector const&)
void* stub_Ext_CTaskComplexExtinguishFires_CtorC1(void* self) asm("_ZN27CTaskComplexExtinguishFiresC1Ev");
void* stub_Ext_CTaskComplexExtinguishFires_CtorC1(void* self) { Record("Ext_CTaskComplexExtinguishFires_CtorC1", self, {}, {}); return self; } // CTaskComplexExtinguishFires::CTaskComplexExtinguishFires()
__attribute__((weak)) void* stub_Ext_CTaskComplexFacial_CtorC1(void* self) asm("_ZN18CTaskComplexFacialC1Ev");
__attribute__((weak)) void* stub_Ext_CTaskComplexFacial_CtorC1(void* self) { Record("Ext_CTaskComplexFacial_CtorC1", self, {}, {}); return self; } // CTaskComplexFacial::CTaskComplexFacial()
__attribute__((weak)) void* stub_Ext_CTaskComplexFallAndGetUp_CreateTask() asm("_ZN24CTaskComplexFallAndGetUp10CreateTaskEv");
__attribute__((weak)) void* stub_Ext_CTaskComplexFallAndGetUp_CreateTask() { Record("Ext_CTaskComplexFallAndGetUp_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexFallAndGetUp::CreateTask()
__attribute__((weak)) void* stub_Ext_CTaskComplexFallAndStayDown_CreateTask() asm("_ZN27CTaskComplexFallAndStayDown10CreateTaskEv");
__attribute__((weak)) void* stub_Ext_CTaskComplexFallAndStayDown_CreateTask() { Record("Ext_CTaskComplexFallAndStayDown_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexFallAndStayDown::CreateTask()
__attribute__((weak)) void* stub_Ext_CTaskComplexFallToDeath_CreateTask() asm("_ZN23CTaskComplexFallToDeath10CreateTaskEv");
__attribute__((weak)) void* stub_Ext_CTaskComplexFallToDeath_CreateTask() { Record("Ext_CTaskComplexFallToDeath_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexFallToDeath::CreateTask()
__attribute__((weak)) void* stub_Ext_CTaskComplexFleeAnyMeans_CreateTask() asm("_ZN24CTaskComplexFleeAnyMeans10CreateTaskEv");
__attribute__((weak)) void* stub_Ext_CTaskComplexFleeAnyMeans_CreateTask() { Record("Ext_CTaskComplexFleeAnyMeans_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexFleeAnyMeans::CreateTask()
__attribute__((weak)) void* stub_Ext_CTaskComplexFollowNodeRoute_CreateTask() asm("_ZN27CTaskComplexFollowNodeRoute10CreateTaskEv");
__attribute__((weak)) void* stub_Ext_CTaskComplexFollowNodeRoute_CreateTask() { Record("Ext_CTaskComplexFollowNodeRoute_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexFollowNodeRoute::CreateTask()
__attribute__((weak)) void* stub_Ext_CTaskComplexFollowPatrolRoute_CreateTask() asm("_ZN29CTaskComplexFollowPatrolRoute10CreateTaskEv");
__attribute__((weak)) void* stub_Ext_CTaskComplexFollowPatrolRoute_CreateTask() { Record("Ext_CTaskComplexFollowPatrolRoute_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexFollowPatrolRoute::CreateTask()
__attribute__((weak)) void* stub_Ext_CTaskComplexFollowPointRoute_CreateTask() asm("_ZN28CTaskComplexFollowPointRoute10CreateTaskEv");
__attribute__((weak)) void* stub_Ext_CTaskComplexFollowPointRoute_CreateTask() { Record("Ext_CTaskComplexFollowPointRoute_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexFollowPointRoute::CreateTask()
void* stub_Ext_CTaskComplexGangJoinRespond_CtorC1(void* self, int64 a0) asm("_ZN27CTaskComplexGangJoinRespondC1Eh");
void* stub_Ext_CTaskComplexGangJoinRespond_CtorC1(void* self, int64 a0) { Record("Ext_CTaskComplexGangJoinRespond_CtorC1", self, {a0}, {}); return self; } // CTaskComplexGangJoinRespond::CTaskComplexGangJoinRespond(unsigned char)
void* stub_Ext_CTaskComplexGetUpAndStandStill_CtorC1(void* self) asm("_ZN30CTaskComplexGetUpAndStandStillC1Ev");
void* stub_Ext_CTaskComplexGetUpAndStandStill_CtorC1(void* self) { Record("Ext_CTaskComplexGetUpAndStandStill_CtorC1", self, {}, {}); return self; } // CTaskComplexGetUpAndStandStill::CTaskComplexGetUpAndStandStill()
void* stub_Ext_CTaskComplexGoPickUpEntity_CreateTask() asm("_ZN26CTaskComplexGoPickUpEntity10CreateTaskEv");
void* stub_Ext_CTaskComplexGoPickUpEntity_CreateTask() { Record("Ext_CTaskComplexGoPickUpEntity_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexGoPickUpEntity::CreateTask()
__attribute__((weak)) void* stub_Ext_CTaskComplexGoToCarDoorAndStandStill_CreateTask() asm("_ZN36CTaskComplexGoToCarDoorAndStandStill10CreateTaskEv");
__attribute__((weak)) void* stub_Ext_CTaskComplexGoToCarDoorAndStandStill_CreateTask() { Record("Ext_CTaskComplexGoToCarDoorAndStandStill_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexGoToCarDoorAndStandStill::CreateTask()
__attribute__((weak)) void* stub_Ext_CTaskComplexGoToPointAiming_CreateTask() asm("_ZN27CTaskComplexGoToPointAiming10CreateTaskEv");
__attribute__((weak)) void* stub_Ext_CTaskComplexGoToPointAiming_CreateTask() { Record("Ext_CTaskComplexGoToPointAiming_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexGoToPointAiming::CreateTask()
__attribute__((weak)) void* stub_Ext_CTaskComplexGoToPointAndStandStillAndAchieveHeading_CreateTask() asm("_ZN51CTaskComplexGoToPointAndStandStillAndAchieveHeading10CreateTaskEv");
__attribute__((weak)) void* stub_Ext_CTaskComplexGoToPointAndStandStillAndAchieveHeading_CreateTask() { Record("Ext_CTaskComplexGoToPointAndStandStillAndAchieveHeading_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexGoToPointAndStandStillAndAchieveHeading::CreateTask()
__attribute__((weak)) void* stub_Ext_CTaskComplexGoToPointAndStandStill_CreateTask() asm("_ZN34CTaskComplexGoToPointAndStandStill10CreateTaskEv");
__attribute__((weak)) void* stub_Ext_CTaskComplexGoToPointAndStandStill_CreateTask() { Record("Ext_CTaskComplexGoToPointAndStandStill_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexGoToPointAndStandStill::CreateTask()
__attribute__((weak)) void* stub_Ext_CTaskComplexGoToPointAnyMeans_CreateTask() asm("_ZN29CTaskComplexGoToPointAnyMeans10CreateTaskEv");
__attribute__((weak)) void* stub_Ext_CTaskComplexGoToPointAnyMeans_CreateTask() { Record("Ext_CTaskComplexGoToPointAnyMeans_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexGoToPointAnyMeans::CreateTask()
void* stub_Ext_CTaskComplexGoToPointShooting_CreateTask() asm("_ZN29CTaskComplexGoToPointShooting10CreateTaskEv");
void* stub_Ext_CTaskComplexGoToPointShooting_CreateTask() { Record("Ext_CTaskComplexGoToPointShooting_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexGoToPointShooting::CreateTask()
void* stub_Ext_CTaskComplexHitByGunResponse_CtorC1(void* self, int64 a0) asm("_ZN28CTaskComplexHitByGunResponseC1Ei");
void* stub_Ext_CTaskComplexHitByGunResponse_CtorC1(void* self, int64 a0) { Record("Ext_CTaskComplexHitByGunResponse_CtorC1", self, {a0}, {}); return self; } // CTaskComplexHitByGunResponse::CTaskComplexHitByGunResponse(int)
__attribute__((weak)) void* stub_Ext_CTaskComplexHitPedWithCar_CreateTask() asm("_ZN25CTaskComplexHitPedWithCar10CreateTaskEv");
__attribute__((weak)) void* stub_Ext_CTaskComplexHitPedWithCar_CreateTask() { Record("Ext_CTaskComplexHitPedWithCar_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexHitPedWithCar::CreateTask()
void* stub_Ext_CTaskComplexHitResponse_CtorC1(void* self, int64 a0) asm("_ZN23CTaskComplexHitResponseC1Ei");
void* stub_Ext_CTaskComplexHitResponse_CtorC1(void* self, int64 a0) { Record("Ext_CTaskComplexHitResponse_CtorC1", self, {a0}, {}); return self; } // CTaskComplexHitResponse::CTaskComplexHitResponse(int)
void* stub_Ext_CTaskComplexInAirAndLand_CreateTask() asm("_ZN24CTaskComplexInAirAndLand10CreateTaskEv");
void* stub_Ext_CTaskComplexInAirAndLand_CreateTask() { Record("Ext_CTaskComplexInAirAndLand_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexInAirAndLand::CreateTask()
void* stub_Ext_CTaskComplexInWater_CtorC1(void* self) asm("_ZN19CTaskComplexInWaterC1Ev");
void* stub_Ext_CTaskComplexInWater_CtorC1(void* self) { Record("Ext_CTaskComplexInWater_CtorC1", self, {}, {}); return self; } // CTaskComplexInWater::CTaskComplexInWater()
__attribute__((weak)) void* stub_Ext_CTaskComplexInvestigateDeadPed_CtorC1(void* self, const void* a0) asm("_ZN30CTaskComplexInvestigateDeadPedC1EP4CPed");
__attribute__((weak)) void* stub_Ext_CTaskComplexInvestigateDeadPed_CtorC1(void* self, const void* a0) { Record("Ext_CTaskComplexInvestigateDeadPed_CtorC1", self, {(int64)(uintptr_t)a0}, {}); return self; } // CTaskComplexInvestigateDeadPed::CTaskComplexInvestigateDeadPed(CPed*)
__attribute__((weak)) void* stub_Ext_CTaskComplexJump_CtorC1(void* self, int64 a0) asm("_ZN16CTaskComplexJumpC1Ei");
__attribute__((weak)) void* stub_Ext_CTaskComplexJump_CtorC1(void* self, int64 a0) { Record("Ext_CTaskComplexJump_CtorC1", self, {a0}, {}); return self; } // CTaskComplexJump::CTaskComplexJump(int)
__attribute__((weak)) void* stub_Ext_CTaskComplexKillPedOnFoot_CreateTask() asm("_ZN25CTaskComplexKillPedOnFoot10CreateTaskEv");
__attribute__((weak)) void* stub_Ext_CTaskComplexKillPedOnFoot_CreateTask() { Record("Ext_CTaskComplexKillPedOnFoot_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexKillPedOnFoot::CreateTask()
void* stub_Ext_CTaskComplexLeaveAnyCar_CreateTask() asm("_ZN23CTaskComplexLeaveAnyCar10CreateTaskEv");
void* stub_Ext_CTaskComplexLeaveAnyCar_CreateTask() { Record("Ext_CTaskComplexLeaveAnyCar_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexLeaveAnyCar::CreateTask()
__attribute__((weak)) void* stub_Ext_CTaskComplexLeaveBoat_CreateTask() asm("_ZN21CTaskComplexLeaveBoat10CreateTaskEv");
__attribute__((weak)) void* stub_Ext_CTaskComplexLeaveBoat_CreateTask() { Record("Ext_CTaskComplexLeaveBoat_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexLeaveBoat::CreateTask()
void* stub_Ext_CTaskComplexLeaveCarAndDie_CreateTask() asm("_ZN26CTaskComplexLeaveCarAndDie10CreateTaskEv");
void* stub_Ext_CTaskComplexLeaveCarAndDie_CreateTask() { Record("Ext_CTaskComplexLeaveCarAndDie_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexLeaveCarAndDie::CreateTask()
__attribute__((weak)) void* stub_Ext_CTaskComplexLeaveCarAndFlee_CreateTask() asm("_ZN27CTaskComplexLeaveCarAndFlee10CreateTaskEv");
__attribute__((weak)) void* stub_Ext_CTaskComplexLeaveCarAndFlee_CreateTask() { Record("Ext_CTaskComplexLeaveCarAndFlee_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexLeaveCarAndFlee::CreateTask()
__attribute__((weak)) void* stub_Ext_CTaskComplexLeaveCarAndWander_CreateTask() asm("_ZN29CTaskComplexLeaveCarAndWander10CreateTaskEv");
__attribute__((weak)) void* stub_Ext_CTaskComplexLeaveCarAndWander_CreateTask() { Record("Ext_CTaskComplexLeaveCarAndWander_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexLeaveCarAndWander::CreateTask()
__attribute__((weak)) void* stub_Ext_CTaskComplexLeaveCarAsPassengerWait_CtorC1(void* self, const void* a0) asm("_ZN35CTaskComplexLeaveCarAsPassengerWaitC1EP8CVehicle");
__attribute__((weak)) void* stub_Ext_CTaskComplexLeaveCarAsPassengerWait_CtorC1(void* self, const void* a0) { Record("Ext_CTaskComplexLeaveCarAsPassengerWait_CtorC1", self, {(int64)(uintptr_t)a0}, {}); return self; } // CTaskComplexLeaveCarAsPassengerWait::CTaskComplexLeaveCarAsPassengerWait(CVehicle*)
__attribute__((weak)) void* stub_Ext_CTaskComplexLeaveCar_CreateTask() asm("_ZN20CTaskComplexLeaveCar10CreateTaskEv");
__attribute__((weak)) void* stub_Ext_CTaskComplexLeaveCar_CreateTask() { Record("Ext_CTaskComplexLeaveCar_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexLeaveCar::CreateTask()
__attribute__((weak)) void* stub_Ext_CTaskComplexMedicTreatInjuredPed_CreateTask() asm("_ZN32CTaskComplexMedicTreatInjuredPed10CreateTaskEv");
__attribute__((weak)) void* stub_Ext_CTaskComplexMedicTreatInjuredPed_CreateTask() { Record("Ext_CTaskComplexMedicTreatInjuredPed_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexMedicTreatInjuredPed::CreateTask()
void* stub_Ext_CTaskComplexMoveBackAndJump_CtorC1(void* self) asm("_ZN27CTaskComplexMoveBackAndJumpC1Ev");
void* stub_Ext_CTaskComplexMoveBackAndJump_CtorC1(void* self) { Record("Ext_CTaskComplexMoveBackAndJump_CtorC1", self, {}, {}); return self; } // CTaskComplexMoveBackAndJump::CTaskComplexMoveBackAndJump()
__attribute__((weak)) void* stub_Ext_CTaskComplexObserveTrafficLightsAndAchieveHeading_CreateTask() asm("_ZN49CTaskComplexObserveTrafficLightsAndAchieveHeading10CreateTaskEv");
__attribute__((weak)) void* stub_Ext_CTaskComplexObserveTrafficLightsAndAchieveHeading_CreateTask() { Record("Ext_CTaskComplexObserveTrafficLightsAndAchieveHeading_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexObserveTrafficLightsAndAchieveHeading::CreateTask()
void* stub_Ext_CTaskComplexObserveTrafficLights_CtorC1(void* self) asm("_ZN32CTaskComplexObserveTrafficLightsC1Ev");
void* stub_Ext_CTaskComplexObserveTrafficLights_CtorC1(void* self) { Record("Ext_CTaskComplexObserveTrafficLights_CtorC1", self, {}, {}); return self; } // CTaskComplexObserveTrafficLights::CTaskComplexObserveTrafficLights()
__attribute__((weak)) void* stub_Ext_CTaskComplexOnFire_CtorC1(void* self) asm("_ZN18CTaskComplexOnFireC1Ev");
__attribute__((weak)) void* stub_Ext_CTaskComplexOnFire_CtorC1(void* self) { Record("Ext_CTaskComplexOnFire_CtorC1", self, {}, {}); return self; } // CTaskComplexOnFire::CTaskComplexOnFire()
void* stub_Ext_CTaskComplexOpenDriverDoor_CtorC1(void* self, const void* a0) asm("_ZN26CTaskComplexOpenDriverDoorC1EP8CVehicle");
void* stub_Ext_CTaskComplexOpenDriverDoor_CtorC1(void* self, const void* a0) { Record("Ext_CTaskComplexOpenDriverDoor_CtorC1", self, {(int64)(uintptr_t)a0}, {}); return self; } // CTaskComplexOpenDriverDoor::CTaskComplexOpenDriverDoor(CVehicle*)
void* stub_Ext_CTaskComplexOpenPassengerDoor_CreateTask() asm("_ZN29CTaskComplexOpenPassengerDoor10CreateTaskEv");
void* stub_Ext_CTaskComplexOpenPassengerDoor_CreateTask() { Record("Ext_CTaskComplexOpenPassengerDoor_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexOpenPassengerDoor::CreateTask()
void* stub_Ext_CTaskComplexPartnerChat_CreateTask() asm("_ZN23CTaskComplexPartnerChat10CreateTaskEv");
void* stub_Ext_CTaskComplexPartnerChat_CreateTask() { Record("Ext_CTaskComplexPartnerChat_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexPartnerChat::CreateTask()
__attribute__((weak)) void* stub_Ext_CTaskComplexPlayHandSignalAnim_CreateTask() asm("_ZN30CTaskComplexPlayHandSignalAnim10CreateTaskEv");
__attribute__((weak)) void* stub_Ext_CTaskComplexPlayHandSignalAnim_CreateTask() { Record("Ext_CTaskComplexPlayHandSignalAnim_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexPlayHandSignalAnim::CreateTask()
__attribute__((weak)) void* stub_Ext_CTaskComplexProstituteSolicit_CtorC1(void* self, const void* a0) asm("_ZN29CTaskComplexProstituteSolicitC1EP4CPed");
__attribute__((weak)) void* stub_Ext_CTaskComplexProstituteSolicit_CtorC1(void* self, const void* a0) { Record("Ext_CTaskComplexProstituteSolicit_CtorC1", self, {(int64)(uintptr_t)a0}, {}); return self; } // CTaskComplexProstituteSolicit::CTaskComplexProstituteSolicit(CPed*)
void* stub_Ext_CTaskComplexReactToGunAimedAt_CtorC1(void* self, const void* a0) asm("_ZN29CTaskComplexReactToGunAimedAtC1EP4CPed");
void* stub_Ext_CTaskComplexReactToGunAimedAt_CtorC1(void* self, const void* a0) { Record("Ext_CTaskComplexReactToGunAimedAt_CtorC1", self, {(int64)(uintptr_t)a0}, {}); return self; } // CTaskComplexReactToGunAimedAt::CTaskComplexReactToGunAimedAt(CPed*)
__attribute__((weak)) void* stub_Ext_CTaskComplexScreamInCarThenLeave_CreateTask() asm("_ZN32CTaskComplexScreamInCarThenLeave10CreateTaskEv");
__attribute__((weak)) void* stub_Ext_CTaskComplexScreamInCarThenLeave_CreateTask() { Record("Ext_CTaskComplexScreamInCarThenLeave_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexScreamInCarThenLeave::CreateTask()
void* stub_Ext_CTaskComplexSeekEntityAiming_CreateTask() asm("_ZN28CTaskComplexSeekEntityAiming10CreateTaskEv");
void* stub_Ext_CTaskComplexSeekEntityAiming_CreateTask() { Record("Ext_CTaskComplexSeekEntityAiming_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexSeekEntityAiming::CreateTask()
void* stub_Ext_CTaskComplexSeekEntity_Calculator_CreateTask() asm("_ZN22CTaskComplexSeekEntityI24CEntitySeekPosCalculatorE10CreateTaskEv");
void* stub_Ext_CTaskComplexSeekEntity_Calculator_CreateTask() { Record("Ext_CTaskComplexSeekEntity_Calculator_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexSeekEntity<CEntitySeekPosCalculator>::CreateTask()
void* stub_Ext_CTaskComplexSeekEntity_Driving_CreateTask() asm("_ZN22CTaskComplexSeekEntityI31CEntitySeekPosCalculatorDrivingE10CreateTaskEv");
void* stub_Ext_CTaskComplexSeekEntity_Driving_CreateTask() { Record("Ext_CTaskComplexSeekEntity_Driving_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexSeekEntity<CEntitySeekPosCalculatorDriving>::CreateTask()
void* stub_Ext_CTaskComplexSeekEntity_EntitySurface_CreateTask() asm("_ZN22CTaskComplexSeekEntityI37CEntitySeekPosCalculatorEntitySurfaceE10CreateTaskEv");
void* stub_Ext_CTaskComplexSeekEntity_EntitySurface_CreateTask() { Record("Ext_CTaskComplexSeekEntity_EntitySurface_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexSeekEntity<CEntitySeekPosCalculatorEntitySurface>::CreateTask()
void* stub_Ext_CTaskComplexSeekEntity_FixedPos_CreateTask() asm("_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorFixedPosE10CreateTaskEv");
void* stub_Ext_CTaskComplexSeekEntity_FixedPos_CreateTask() { Record("Ext_CTaskComplexSeekEntity_FixedPos_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexSeekEntity<CEntitySeekPosCalculatorFixedPos>::CreateTask()
void* stub_Ext_CTaskComplexSeekEntity_RadiusAngleOffset_CreateTask() asm("_ZN22CTaskComplexSeekEntityI41CEntitySeekPosCalculatorRadiusAngleOffsetE10CreateTaskEv");
void* stub_Ext_CTaskComplexSeekEntity_RadiusAngleOffset_CreateTask() { Record("Ext_CTaskComplexSeekEntity_RadiusAngleOffset_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexSeekEntity<CEntitySeekPosCalculatorRadiusAngleOffset>::CreateTask()
void* stub_Ext_CTaskComplexSeekEntity_Standard_CreateTask() asm("_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorStandardE10CreateTaskEv");
void* stub_Ext_CTaskComplexSeekEntity_Standard_CreateTask() { Record("Ext_CTaskComplexSeekEntity_Standard_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexSeekEntity<CEntitySeekPosCalculatorStandard>::CreateTask()
void* stub_Ext_CTaskComplexSeekEntity_VehicleId_CreateTask() asm("_ZN22CTaskComplexSeekEntityI33CEntitySeekPosCalculatorVehicleIdE10CreateTaskEv");
void* stub_Ext_CTaskComplexSeekEntity_VehicleId_CreateTask() { Record("Ext_CTaskComplexSeekEntity_VehicleId_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexSeekEntity<CEntitySeekPosCalculatorVehicleId>::CreateTask()
void* stub_Ext_CTaskComplexSeekEntity_XYOffset_CreateTask() asm("_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorXYOffsetE10CreateTaskEv");
void* stub_Ext_CTaskComplexSeekEntity_XYOffset_CreateTask() { Record("Ext_CTaskComplexSeekEntity_XYOffset_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexSeekEntity<CEntitySeekPosCalculatorXYOffset>::CreateTask()
__attribute__((weak)) void* stub_Ext_CTaskComplexShuffleSeats_CtorC1(void* self, const void* a0) asm("_ZN24CTaskComplexShuffleSeatsC1EP8CVehicle");
__attribute__((weak)) void* stub_Ext_CTaskComplexShuffleSeats_CtorC1(void* self, const void* a0) { Record("Ext_CTaskComplexShuffleSeats_CtorC1", self, {(int64)(uintptr_t)a0}, {}); return self; } // CTaskComplexShuffleSeats::CTaskComplexShuffleSeats(CVehicle*)
__attribute__((weak)) void* stub_Ext_CTaskComplexSitDownThenIdleThenStandUp_CreateTask() asm("_ZN38CTaskComplexSitDownThenIdleThenStandUp10CreateTaskEv");
__attribute__((weak)) void* stub_Ext_CTaskComplexSitDownThenIdleThenStandUp_CreateTask() { Record("Ext_CTaskComplexSitDownThenIdleThenStandUp_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexSitDownThenIdleThenStandUp::CreateTask()
__attribute__((weak)) void* stub_Ext_CTaskComplexSmartFleeEntity_CreateTask() asm("_ZN27CTaskComplexSmartFleeEntity10CreateTaskEv");
__attribute__((weak)) void* stub_Ext_CTaskComplexSmartFleeEntity_CreateTask() { Record("Ext_CTaskComplexSmartFleeEntity_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexSmartFleeEntity::CreateTask()
void* stub_Ext_CTaskComplexStealCar_CtorC1(void* self, const void* a0) asm("_ZN20CTaskComplexStealCarC1EP8CVehicle");
void* stub_Ext_CTaskComplexStealCar_CtorC1(void* self, const void* a0) { Record("Ext_CTaskComplexStealCar_CtorC1", self, {(int64)(uintptr_t)a0}, {}); return self; } // CTaskComplexStealCar::CTaskComplexStealCar(CVehicle*)
void* stub_Ext_CTaskComplexStuckInAir_CtorC1(void* self) asm("_ZN22CTaskComplexStuckInAirC1Ev");
void* stub_Ext_CTaskComplexStuckInAir_CtorC1(void* self) { Record("Ext_CTaskComplexStuckInAir_CtorC1", self, {}, {}); return self; } // CTaskComplexStuckInAir::CTaskComplexStuckInAir()
__attribute__((weak)) void* stub_Ext_CTaskComplexTreatAccident_CreateTask() asm("_ZN25CTaskComplexTreatAccident10CreateTaskEv");
__attribute__((weak)) void* stub_Ext_CTaskComplexTreatAccident_CreateTask() { Record("Ext_CTaskComplexTreatAccident_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexTreatAccident::CreateTask()
__attribute__((weak)) void* stub_Ext_CTaskComplexTurnToFaceEntityOrCoord_CreateTask() asm("_ZN35CTaskComplexTurnToFaceEntityOrCoord10CreateTaskEv");
__attribute__((weak)) void* stub_Ext_CTaskComplexTurnToFaceEntityOrCoord_CreateTask() { Record("Ext_CTaskComplexTurnToFaceEntityOrCoord_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexTurnToFaceEntityOrCoord::CreateTask()
void* stub_Ext_CTaskComplexUseClosestFreeScriptedAttractor_CtorC1(void* self, int64 a0) asm("_ZN43CTaskComplexUseClosestFreeScriptedAttractorC1Eb");
void* stub_Ext_CTaskComplexUseClosestFreeScriptedAttractor_CtorC1(void* self, int64 a0) { Record("Ext_CTaskComplexUseClosestFreeScriptedAttractor_CtorC1", self, {a0}, {}); return self; } // CTaskComplexUseClosestFreeScriptedAttractor::CTaskComplexUseClosestFreeScriptedAttractor(bool)
void* stub_Ext_CTaskComplexUseClosestFreeScriptedAttractor_CtorC2(void* self, int64 a0) asm("_ZN43CTaskComplexUseClosestFreeScriptedAttractorC2Eb");
void* stub_Ext_CTaskComplexUseClosestFreeScriptedAttractor_CtorC2(void* self, int64 a0) { Record("Ext_CTaskComplexUseClosestFreeScriptedAttractor_CtorC2", self, {a0}, {}); return self; } // CTaskComplexUseClosestFreeScriptedAttractor::CTaskComplexUseClosestFreeScriptedAttractor(bool)
void* stub_Ext_CTaskComplexUseGoggles_CtorC1(void* self) asm("_ZN22CTaskComplexUseGogglesC1Ev");
void* stub_Ext_CTaskComplexUseGoggles_CtorC1(void* self) { Record("Ext_CTaskComplexUseGoggles_CtorC1", self, {}, {}); return self; } // CTaskComplexUseGoggles::CTaskComplexUseGoggles()
__attribute__((weak)) void* stub_Ext_CTaskComplexUseMobilePhone_CtorC1(void* self, int64 a0) asm("_ZN26CTaskComplexUseMobilePhoneC1Ei");
__attribute__((weak)) void* stub_Ext_CTaskComplexUseMobilePhone_CtorC1(void* self, int64 a0) { Record("Ext_CTaskComplexUseMobilePhone_CtorC1", self, {a0}, {}); return self; } // CTaskComplexUseMobilePhone::CTaskComplexUseMobilePhone(int)
void* stub_Ext_CTaskComplexUseScriptedBrain_CtorC1(void* self, const void* a0) asm("_ZN28CTaskComplexUseScriptedBrainC1EPKc");
void* stub_Ext_CTaskComplexUseScriptedBrain_CtorC1(void* self, const void* a0) { Record("Ext_CTaskComplexUseScriptedBrain_CtorC1", self, {(int64)(uintptr_t)a0}, {}); return self; } // CTaskComplexUseScriptedBrain::CTaskComplexUseScriptedBrain(char const*)
__attribute__((weak)) void* stub_Ext_CTaskComplexUseSequence_CreateTask() asm("_ZN23CTaskComplexUseSequence10CreateTaskEv");
__attribute__((weak)) void* stub_Ext_CTaskComplexUseSequence_CreateTask() { Record("Ext_CTaskComplexUseSequence_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexUseSequence::CreateTask()
__attribute__((weak)) void* stub_Ext_CTaskComplexWaitForBackup_CreateTask() asm("_ZN25CTaskComplexWaitForBackup10CreateTaskEv");
__attribute__((weak)) void* stub_Ext_CTaskComplexWaitForBackup_CreateTask() { Record("Ext_CTaskComplexWaitForBackup_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexWaitForBackup::CreateTask()
void* stub_Ext_CTaskComplexWaitForBus_CtorC1(void* self) asm("_ZN22CTaskComplexWaitForBusC1Ev");
void* stub_Ext_CTaskComplexWaitForBus_CtorC1(void* self) { Record("Ext_CTaskComplexWaitForBus_CtorC1", self, {}, {}); return self; } // CTaskComplexWaitForBus::CTaskComplexWaitForBus()
void* stub_Ext_CTaskComplexWaitForDryWeather_CtorC1(void* self) asm("_ZN29CTaskComplexWaitForDryWeatherC1Ev");
void* stub_Ext_CTaskComplexWaitForDryWeather_CtorC1(void* self) { Record("Ext_CTaskComplexWaitForDryWeather_CtorC1", self, {}, {}); return self; } // CTaskComplexWaitForDryWeather::CTaskComplexWaitForDryWeather()
__attribute__((weak)) void* stub_Ext_CTaskComplexWalkRoundBuildingAttempt_CreateTask() asm("_ZN36CTaskComplexWalkRoundBuildingAttempt10CreateTaskEv");
__attribute__((weak)) void* stub_Ext_CTaskComplexWalkRoundBuildingAttempt_CreateTask() { Record("Ext_CTaskComplexWalkRoundBuildingAttempt_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexWalkRoundBuildingAttempt::CreateTask()
__attribute__((weak)) void* stub_Ext_CTaskComplexWalkRoundCar_CreateTask() asm("_ZN24CTaskComplexWalkRoundCar10CreateTaskEv");
__attribute__((weak)) void* stub_Ext_CTaskComplexWalkRoundCar_CreateTask() { Record("Ext_CTaskComplexWalkRoundCar_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexWalkRoundCar::CreateTask()
__attribute__((weak)) void* stub_Ext_CTaskComplexWalkRoundFire_CreateTask() asm("_ZN25CTaskComplexWalkRoundFire10CreateTaskEv");
__attribute__((weak)) void* stub_Ext_CTaskComplexWalkRoundFire_CreateTask() { Record("Ext_CTaskComplexWalkRoundFire_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexWalkRoundFire::CreateTask()
__attribute__((weak)) void* stub_Ext_CTaskComplexWalkRoundObject_CreateTask() asm("_ZN27CTaskComplexWalkRoundObject10CreateTaskEv");
__attribute__((weak)) void* stub_Ext_CTaskComplexWalkRoundObject_CreateTask() { Record("Ext_CTaskComplexWalkRoundObject_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskComplexWalkRoundObject::CreateTask()
void* stub_Ext_CTaskComplex_CtorC2(void* self) asm("_ZN12CTaskComplexC2Ev");
void* stub_Ext_CTaskComplex_CtorC2(void* self) { Record("Ext_CTaskComplex_CtorC2", self, {}, {}); return self; } // CTaskComplex::CTaskComplex()
__attribute__((weak)) void* stub_Ext_CTaskSimpleAchieveHeading_CreateTask() asm("_ZN25CTaskSimpleAchieveHeading10CreateTaskEv");
__attribute__((weak)) void* stub_Ext_CTaskSimpleAchieveHeading_CreateTask() { Record("Ext_CTaskSimpleAchieveHeading_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskSimpleAchieveHeading::CreateTask()
void* stub_Ext_CTaskSimpleCarDriveTimed_CreateTask() asm("_ZN24CTaskSimpleCarDriveTimed10CreateTaskEv");
void* stub_Ext_CTaskSimpleCarDriveTimed_CreateTask() { Record("Ext_CTaskSimpleCarDriveTimed_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskSimpleCarDriveTimed::CreateTask()
__attribute__((weak)) void* stub_Ext_CTaskSimpleCarDrive_CtorC1(void* self, const void* a0, const void* a1, int64 a2) asm("_ZN19CTaskSimpleCarDriveC1EP8CVehicleP28CTaskUtilityLineUpPedWithCarb");
__attribute__((weak)) void* stub_Ext_CTaskSimpleCarDrive_CtorC1(void* self, const void* a0, const void* a1, int64 a2) { Record("Ext_CTaskSimpleCarDrive_CtorC1", self, {(int64)(uintptr_t)a0, (int64)(uintptr_t)a1, a2}, {}); return self; } // CTaskSimpleCarDrive::CTaskSimpleCarDrive(CVehicle*, CTaskUtilityLineUpPedWithCar*, bool)
void* stub_Ext_CTaskSimpleCarSetTempAction_CreateTask() asm("_ZN27CTaskSimpleCarSetTempAction10CreateTaskEv");
void* stub_Ext_CTaskSimpleCarSetTempAction_CreateTask() { Record("Ext_CTaskSimpleCarSetTempAction_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskSimpleCarSetTempAction::CreateTask()
__attribute__((weak)) void* stub_Ext_CTaskSimpleChoking_CreateTask() asm("_ZN18CTaskSimpleChoking10CreateTaskEv");
__attribute__((weak)) void* stub_Ext_CTaskSimpleChoking_CreateTask() { Record("Ext_CTaskSimpleChoking_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskSimpleChoking::CreateTask()
void* stub_Ext_CTaskSimpleClearLookAt_CtorC1(void* self) asm("_ZN22CTaskSimpleClearLookAtC1Ev");
void* stub_Ext_CTaskSimpleClearLookAt_CtorC1(void* self) { Record("Ext_CTaskSimpleClearLookAt_CtorC1", self, {}, {}); return self; } // CTaskSimpleClearLookAt::CTaskSimpleClearLookAt()
__attribute__((weak)) void* stub_Ext_CTaskSimpleClimb_CreateTask() asm("_ZN16CTaskSimpleClimb10CreateTaskEv");
__attribute__((weak)) void* stub_Ext_CTaskSimpleClimb_CreateTask() { Record("Ext_CTaskSimpleClimb_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskSimpleClimb::CreateTask()
void* stub_Ext_CTaskSimpleDead_CreateTask() asm("_ZN15CTaskSimpleDead10CreateTaskEv");
void* stub_Ext_CTaskSimpleDead_CreateTask() { Record("Ext_CTaskSimpleDead_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskSimpleDead::CreateTask()
void* stub_Ext_CTaskSimpleDieInCar_CreateTask() asm("_ZN19CTaskSimpleDieInCar10CreateTaskEv");
void* stub_Ext_CTaskSimpleDieInCar_CreateTask() { Record("Ext_CTaskSimpleDieInCar_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskSimpleDieInCar::CreateTask()
void* stub_Ext_CTaskSimpleDrownInCar_CtorC1(void* self) asm("_ZN21CTaskSimpleDrownInCarC1Ev");
void* stub_Ext_CTaskSimpleDrownInCar_CtorC1(void* self) { Record("Ext_CTaskSimpleDrownInCar_CtorC1", self, {}, {}); return self; } // CTaskSimpleDrownInCar::CTaskSimpleDrownInCar()
void* stub_Ext_CTaskSimpleDrown_CtorC1(void* self) asm("_ZN16CTaskSimpleDrownC1Ev");
void* stub_Ext_CTaskSimpleDrown_CtorC1(void* self) { Record("Ext_CTaskSimpleDrown_CtorC1", self, {}, {}); return self; } // CTaskSimpleDrown::CTaskSimpleDrown()
void* stub_Ext_CTaskSimpleDuckToggle_CtorC1(void* self, int64 a0) asm("_ZN21CTaskSimpleDuckToggleC1Ei");
void* stub_Ext_CTaskSimpleDuckToggle_CtorC1(void* self, int64 a0) { Record("Ext_CTaskSimpleDuckToggle_CtorC1", self, {a0}, {}); return self; } // CTaskSimpleDuckToggle::CTaskSimpleDuckToggle(int)
void* stub_Ext_CTaskSimpleDuckWhileShotsWhizzing_CtorC1(void* self, int64 a0) asm("_ZN33CTaskSimpleDuckWhileShotsWhizzingC1Et");
void* stub_Ext_CTaskSimpleDuckWhileShotsWhizzing_CtorC1(void* self, int64 a0) { Record("Ext_CTaskSimpleDuckWhileShotsWhizzing_CtorC1", self, {a0}, {}); return self; } // CTaskSimpleDuckWhileShotsWhizzing::CTaskSimpleDuckWhileShotsWhizzing(unsigned short)
__attribute__((weak)) void* stub_Ext_CTaskSimpleDuck_CreateTask() asm("_ZN15CTaskSimpleDuck10CreateTaskEv");
__attribute__((weak)) void* stub_Ext_CTaskSimpleDuck_CreateTask() { Record("Ext_CTaskSimpleDuck_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskSimpleDuck::CreateTask()
void* stub_Ext_CTaskSimpleEvasiveDive_CtorC1(void* self, const void* a0) asm("_ZN22CTaskSimpleEvasiveDiveC1EP8CVehicle");
void* stub_Ext_CTaskSimpleEvasiveDive_CtorC1(void* self, const void* a0) { Record("Ext_CTaskSimpleEvasiveDive_CtorC1", self, {(int64)(uintptr_t)a0}, {}); return self; } // CTaskSimpleEvasiveDive::CTaskSimpleEvasiveDive(CVehicle*)
__attribute__((weak)) void* stub_Ext_CTaskSimpleEvasiveStep_CreateTask() asm("_ZN22CTaskSimpleEvasiveStep10CreateTaskEv");
__attribute__((weak)) void* stub_Ext_CTaskSimpleEvasiveStep_CreateTask() { Record("Ext_CTaskSimpleEvasiveStep_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskSimpleEvasiveStep::CreateTask()
void* stub_Ext_CTaskSimpleFacial_CreateTask() asm("_ZN17CTaskSimpleFacial10CreateTaskEv");
void* stub_Ext_CTaskSimpleFacial_CreateTask() { Record("Ext_CTaskSimpleFacial_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskSimpleFacial::CreateTask()
__attribute__((weak)) void* stub_Ext_CTaskSimpleGangDriveBy_CreateTask() asm("_ZN22CTaskSimpleGangDriveBy10CreateTaskEv");
__attribute__((weak)) void* stub_Ext_CTaskSimpleGangDriveBy_CreateTask() { Record("Ext_CTaskSimpleGangDriveBy_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskSimpleGangDriveBy::CreateTask()
void* stub_Ext_CTaskSimpleGetUp_CtorC1(void* self) asm("_ZN16CTaskSimpleGetUpC1Ev");
void* stub_Ext_CTaskSimpleGetUp_CtorC1(void* self) { Record("Ext_CTaskSimpleGetUp_CtorC1", self, {}, {}); return self; } // CTaskSimpleGetUp::CTaskSimpleGetUp()
__attribute__((weak)) void* stub_Ext_CTaskSimpleGiveCPR_CreateTask() asm("_ZN18CTaskSimpleGiveCPR10CreateTaskEv");
__attribute__((weak)) void* stub_Ext_CTaskSimpleGiveCPR_CreateTask() { Record("Ext_CTaskSimpleGiveCPR_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskSimpleGiveCPR::CreateTask()
void* stub_Ext_CTaskSimpleGunControl_CreateTask() asm("_ZN21CTaskSimpleGunControl10CreateTaskEv");
void* stub_Ext_CTaskSimpleGunControl_CreateTask() { Record("Ext_CTaskSimpleGunControl_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskSimpleGunControl::CreateTask()
void* stub_Ext_CTaskSimpleHitHead_CtorC1(void* self) asm("_ZN18CTaskSimpleHitHeadC1Ev");
void* stub_Ext_CTaskSimpleHitHead_CtorC1(void* self) { Record("Ext_CTaskSimpleHitHead_CtorC1", self, {}, {}); return self; } // CTaskSimpleHitHead::CTaskSimpleHitHead()
void* stub_Ext_CTaskSimpleHurtPedWithCar_CreateTask() asm("_ZN25CTaskSimpleHurtPedWithCar10CreateTaskEv");
void* stub_Ext_CTaskSimpleHurtPedWithCar_CreateTask() { Record("Ext_CTaskSimpleHurtPedWithCar_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskSimpleHurtPedWithCar::CreateTask()
__attribute__((weak)) void* stub_Ext_CTaskSimpleInAir_CreateTask() asm("_ZN16CTaskSimpleInAir10CreateTaskEv");
__attribute__((weak)) void* stub_Ext_CTaskSimpleInAir_CreateTask() { Record("Ext_CTaskSimpleInAir_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskSimpleInAir::CreateTask()
__attribute__((weak)) void* stub_Ext_CTaskSimpleJetPack_CreateTask() asm("_ZN18CTaskSimpleJetPack10CreateTaskEv");
__attribute__((weak)) void* stub_Ext_CTaskSimpleJetPack_CreateTask() { Record("Ext_CTaskSimpleJetPack_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskSimpleJetPack::CreateTask()
__attribute__((weak)) void* stub_Ext_CTaskSimpleJump_CtorC1(void* self, int64 a0) asm("_ZN15CTaskSimpleJumpC1Eb");
__attribute__((weak)) void* stub_Ext_CTaskSimpleJump_CtorC1(void* self, int64 a0) { Record("Ext_CTaskSimpleJump_CtorC1", self, {a0}, {}); return self; } // CTaskSimpleJump::CTaskSimpleJump(bool)
__attribute__((weak)) void* stub_Ext_CTaskSimpleKillPedWithCar_CreateTask() asm("_ZN25CTaskSimpleKillPedWithCar10CreateTaskEv");
__attribute__((weak)) void* stub_Ext_CTaskSimpleKillPedWithCar_CreateTask() { Record("Ext_CTaskSimpleKillPedWithCar_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskSimpleKillPedWithCar::CreateTask()
__attribute__((weak)) void* stub_Ext_CTaskSimpleLand_CtorC1(void* self, int64 a0) asm("_ZN15CTaskSimpleLandC1E11AnimationId");
__attribute__((weak)) void* stub_Ext_CTaskSimpleLand_CtorC1(void* self, int64 a0) { Record("Ext_CTaskSimpleLand_CtorC1", self, {a0}, {}); return self; } // CTaskSimpleLand::CTaskSimpleLand(AnimationId)
void* stub_Ext_CTaskSimplePlayHandSignalAnim_CreateTask() asm("_ZN29CTaskSimplePlayHandSignalAnim10CreateTaskEv");
void* stub_Ext_CTaskSimplePlayHandSignalAnim_CreateTask() { Record("Ext_CTaskSimplePlayHandSignalAnim_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskSimplePlayHandSignalAnim::CreateTask()
void* stub_Ext_CTaskSimplePlayerOnFire_CtorC1(void* self) asm("_ZN23CTaskSimplePlayerOnFireC1Ev");
void* stub_Ext_CTaskSimplePlayerOnFire_CtorC1(void* self) { Record("Ext_CTaskSimplePlayerOnFire_CtorC1", self, {}, {}); return self; } // CTaskSimplePlayerOnFire::CTaskSimplePlayerOnFire()
void* stub_Ext_CTaskSimpleRunAnim_CtorC2(void* self, int64 a0, int64 a1, int64 a2, const char* a3, int64 a4, float f0) asm("_ZN18CTaskSimpleRunAnimC2E12AssocGroupId11AnimationIdfiPKcb");
void* stub_Ext_CTaskSimpleRunAnim_CtorC2(void* self, int64 a0, int64 a1, int64 a2, const char* a3, int64 a4, float f0) { Record("Ext_CTaskSimpleRunAnim_CtorC2", self, {a0, a1, a2, (int64)(uintptr_t)a3, a4}, {f0}); return self; } // CTaskSimpleRunAnim::CTaskSimpleRunAnim(AssocGroupId, AnimationId, float, int, char const*, bool)
void* stub_Ext_CTaskSimpleRunNamedAnim_CreateTask() asm("_ZN23CTaskSimpleRunNamedAnim10CreateTaskEv");
void* stub_Ext_CTaskSimpleRunNamedAnim_CreateTask() { Record("Ext_CTaskSimpleRunNamedAnim_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskSimpleRunNamedAnim::CreateTask()
void* stub_Ext_CTaskSimpleRunTimedAnim_CtorC2(void* self, int64 a0, int64 a1, int64 a2, int64 a3, const char* a4, int64 a5, float f0, float f1) asm("_ZN23CTaskSimpleRunTimedAnimC2E12AssocGroupId11AnimationIdffiiPKcb");
void* stub_Ext_CTaskSimpleRunTimedAnim_CtorC2(void* self, int64 a0, int64 a1, int64 a2, int64 a3, const char* a4, int64 a5, float f0, float f1) { Record("Ext_CTaskSimpleRunTimedAnim_CtorC2", self, {a0, a1, a2, a3, (int64)(uintptr_t)a4, a5}, {f0, f1}); return self; } // CTaskSimpleRunTimedAnim::CTaskSimpleRunTimedAnim(AssocGroupId, AnimationId, float, float, int, int, char const*, bool)
void* stub_Ext_CTaskSimpleSay_CreateTask() asm("_ZN14CTaskSimpleSay10CreateTaskEv");
void* stub_Ext_CTaskSimpleSay_CreateTask() { Record("Ext_CTaskSimpleSay_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskSimpleSay::CreateTask()
void* stub_Ext_CTaskSimpleSetKindaStayInSamePlace_CtorC1(void* self, int64 a0) asm("_ZN34CTaskSimpleSetKindaStayInSamePlaceC1Eb");
void* stub_Ext_CTaskSimpleSetKindaStayInSamePlace_CtorC1(void* self, int64 a0) { Record("Ext_CTaskSimpleSetKindaStayInSamePlace_CtorC1", self, {a0}, {}); return self; } // CTaskSimpleSetKindaStayInSamePlace::CTaskSimpleSetKindaStayInSamePlace(bool)
void* stub_Ext_CTaskSimpleSetStayInSamePlace_CtorC1(void* self, int64 a0) asm("_ZN29CTaskSimpleSetStayInSamePlaceC1Eb");
void* stub_Ext_CTaskSimpleSetStayInSamePlace_CtorC1(void* self, int64 a0) { Record("Ext_CTaskSimpleSetStayInSamePlace_CtorC1", self, {a0}, {}); return self; } // CTaskSimpleSetStayInSamePlace::CTaskSimpleSetStayInSamePlace(bool)
void* stub_Ext_CTaskSimpleShakeFist_CtorC1(void* self) asm("_ZN20CTaskSimpleShakeFistC1Ev");
void* stub_Ext_CTaskSimpleShakeFist_CtorC1(void* self) { Record("Ext_CTaskSimpleShakeFist_CtorC1", self, {}, {}); return self; } // CTaskSimpleShakeFist::CTaskSimpleShakeFist()
void* stub_Ext_CTaskSimpleSitDown_CtorC1(void* self, int64 a0) asm("_ZN18CTaskSimpleSitDownC1Eh");
void* stub_Ext_CTaskSimpleSitDown_CtorC1(void* self, int64 a0) { Record("Ext_CTaskSimpleSitDown_CtorC1", self, {a0}, {}); return self; } // CTaskSimpleSitDown::CTaskSimpleSitDown(unsigned char)
__attribute__((weak)) void* stub_Ext_CTaskSimpleSitIdle_CreateTask() asm("_ZN18CTaskSimpleSitIdle10CreateTaskEv");
__attribute__((weak)) void* stub_Ext_CTaskSimpleSitIdle_CreateTask() { Record("Ext_CTaskSimpleSitIdle_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskSimpleSitIdle::CreateTask()
void* stub_Ext_CTaskSimpleStandStill_CtorC1(void* self, int64 a0, int64 a1, int64 a2, float f0) asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void* stub_Ext_CTaskSimpleStandStill_CtorC1(void* self, int64 a0, int64 a1, int64 a2, float f0) { Record("Ext_CTaskSimpleStandStill_CtorC1", self, {a0, a1, a2}, {f0}); return self; } // CTaskSimpleStandStill::CTaskSimpleStandStill(int, bool, bool, float)
void* stub_Ext_CTaskSimpleStandStill_CtorC2(void* self, int64 a0, int64 a1, int64 a2, float f0) asm("_ZN21CTaskSimpleStandStillC2Eibbf");
void* stub_Ext_CTaskSimpleStandStill_CtorC2(void* self, int64 a0, int64 a1, int64 a2, float f0) { Record("Ext_CTaskSimpleStandStill_CtorC2", self, {a0, a1, a2}, {f0}); return self; } // CTaskSimpleStandStill::CTaskSimpleStandStill(int, bool, bool, float)
int32 stub_Ext_CTaskSimpleStandStill__ms_iStandStillTime asm("_ZN21CTaskSimpleStandStill18ms_iStandStillTimeE"); // CTaskSimpleStandStill::ms_iStandStillTime
void* stub_Ext_CTaskSimpleStandUp_CtorC1(void* self, int64 a0) asm("_ZN18CTaskSimpleStandUpC1Eh");
void* stub_Ext_CTaskSimpleStandUp_CtorC1(void* self, int64 a0) { Record("Ext_CTaskSimpleStandUp_CtorC1", self, {a0}, {}); return self; } // CTaskSimpleStandUp::CTaskSimpleStandUp(unsigned char)
__attribute__((weak)) void* stub_Ext_CTaskSimpleSwim_CreateTask() asm("_ZN15CTaskSimpleSwim10CreateTaskEv");
__attribute__((weak)) void* stub_Ext_CTaskSimpleSwim_CreateTask() { Record("Ext_CTaskSimpleSwim_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskSimpleSwim::CreateTask()
void* stub_Ext_CTaskSimpleTired_CtorC1(void* self, int64 a0) asm("_ZN16CTaskSimpleTiredC1Ei");
void* stub_Ext_CTaskSimpleTired_CtorC1(void* self, int64 a0) { Record("Ext_CTaskSimpleTired_CtorC1", self, {a0}, {}); return self; } // CTaskSimpleTired::CTaskSimpleTired(int)
void* stub_Ext_CTaskSimpleTogglePedThreatScanner_CreateTask() asm("_ZN33CTaskSimpleTogglePedThreatScanner10CreateTaskEv");
void* stub_Ext_CTaskSimpleTogglePedThreatScanner_CreateTask() { Record("Ext_CTaskSimpleTogglePedThreatScanner_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskSimpleTogglePedThreatScanner::CreateTask()
void* stub_Ext_CTaskSimpleTriggerLookAt_CreateTask() asm("_ZN24CTaskSimpleTriggerLookAt10CreateTaskEv");
void* stub_Ext_CTaskSimpleTriggerLookAt_CreateTask() { Record("Ext_CTaskSimpleTriggerLookAt_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskSimpleTriggerLookAt::CreateTask()
void* stub_Ext_CTaskSimpleTurn180_CtorC1(void* self) asm("_ZN18CTaskSimpleTurn180C1Ev");
void* stub_Ext_CTaskSimpleTurn180_CtorC1(void* self) { Record("Ext_CTaskSimpleTurn180_CtorC1", self, {}, {}); return self; } // CTaskSimpleTurn180::CTaskSimpleTurn180()
__attribute__((weak)) void* stub_Ext_CTaskSimpleUseGun_CreateTask() asm("_ZN17CTaskSimpleUseGun10CreateTaskEv");
__attribute__((weak)) void* stub_Ext_CTaskSimpleUseGun_CreateTask() { Record("Ext_CTaskSimpleUseGun_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskSimpleUseGun::CreateTask()
void* stub_Ext_CTaskSimpleWaitForBus_CtorC1(void* self) asm("_ZN21CTaskSimpleWaitForBusC1Ev");
void* stub_Ext_CTaskSimpleWaitForBus_CtorC1(void* self) { Record("Ext_CTaskSimpleWaitForBus_CtorC1", self, {}, {}); return self; } // CTaskSimpleWaitForBus::CTaskSimpleWaitForBus()
void* stub_Ext_CTaskSimpleWaitForPizza_CtorC1(void* self) asm("_ZN23CTaskSimpleWaitForPizzaC1Ev");
void* stub_Ext_CTaskSimpleWaitForPizza_CtorC1(void* self) { Record("Ext_CTaskSimpleWaitForPizza_CtorC1", self, {}, {}); return self; } // CTaskSimpleWaitForPizza::CTaskSimpleWaitForPizza()
void* stub_Ext_CTaskSimpleWaitUntilAreaCodesMatch_CtorC1(void* self, const void* a0) asm("_ZN34CTaskSimpleWaitUntilAreaCodesMatchC1EP4CPed");
void* stub_Ext_CTaskSimpleWaitUntilAreaCodesMatch_CtorC1(void* self, const void* a0) { Record("Ext_CTaskSimpleWaitUntilAreaCodesMatch_CtorC1", self, {(int64)(uintptr_t)a0}, {}); return self; } // CTaskSimpleWaitUntilAreaCodesMatch::CTaskSimpleWaitUntilAreaCodesMatch(CPed*)
void* stub_Ext_CTaskSimpleWaitUntilLeaderAreaCodesMatch_CreateTask() asm("_ZN40CTaskSimpleWaitUntilLeaderAreaCodesMatch10CreateTaskEv");
void* stub_Ext_CTaskSimpleWaitUntilLeaderAreaCodesMatch_CreateTask() { Record("Ext_CTaskSimpleWaitUntilLeaderAreaCodesMatch_CreateTask", nullptr, {}, {}); return &g_sentinel; } // CTaskSimpleWaitUntilLeaderAreaCodesMatch::CreateTask()
void* stub_Ext_CTaskSimple_CtorC2(void* self) asm("_ZN11CTaskSimpleC2Ev");
void* stub_Ext_CTaskSimple_CtorC2(void* self) { Record("Ext_CTaskSimple_CtorC2", self, {}, {}); return self; } // CTaskSimple::CTaskSimple()
void* stub_loadingPed asm("loadingPed"); // loadingPed
void* stub_missionScript asm("missionScript"); // missionScript

namespace {
// Task pool fixture: 8 slots of 0xA8.
alignas(16) char g_storage[0xA8 * 8];
uint8 g_flags[8];
CTaskPool g_pool;

void ResetPool(int32 size = 8, int32 freeIndex = 0) {
    std::memset(g_storage, 0, sizeof(g_storage));
    for (uint8& flag : g_flags)
        flag = 0x80;
    g_pool.m_aStorage =
        reinterpret_cast<char (*)[168]>(g_storage);
    g_pool.m_aFlags = g_flags;
    g_pool.m_nSize = size;
    g_pool.m_nFreeIndex = freeIndex;
    g_pool.m_bOwnsArrays = false;
    g_pool.m_bDealWithNoMemory = false;
    CPools::ms_pTaskPool = &g_pool;
}
char* Slot(int index) { return g_storage + index * 0xA8; }

void ResetStream(std::initializer_list<uint8> bytes) {
    g_stream = bytes;
    g_cursor = 0;
    g_loadSizes.clear();
    g_calls.clear();
}
void StreamType(int32 type) {
    uint8 bytes[4];
    std::memcpy(bytes, &type, 4);
    ResetStream({bytes[0], bytes[1], bytes[2], bytes[3]});
}
void StreamTypePayload(int32 type, const void* payload,
                       std::size_t size) {
    StreamType(type);
    const uint8* bytes = static_cast<const uint8*>(payload);
    g_stream.insert(g_stream.end(), bytes, bytes + size);
}

class TestTask : public CTask {
public:
    int32 type;
    mutable int typeCalls = 0;
    explicit TestTask(int32 taskType) : type(taskType) {}
    CTask* Clone() const override { return nullptr; }
    CTask* GetSubTask() const override { return nullptr; }
    bool IsSimpleTask() const override { return true; }
    int32 GetTaskType() const override {
        ++typeCalls;
        return type;
    }
    bool MakeAbortable(CPed*, int32, const CEvent*) override {
        return false;
    }
};
} // namespace

int main() {
    // --- pool operator new/delete + IsTaskPtr -------------------
    ResetPool(4, 0);
    g_flags[0] = 0x80;
    g_flags[1] = 0x00; // occupied
    g_flags[2] = 0x81; // free, generation 1
    g_flags[3] = 0x80;
    void* slot = CTask::operator new(999); // size ignored
    assert(slot == Slot(2));
    assert(g_flags[2] == 2); // free bit cleared, generation 1->2
    assert(g_pool.m_nFreeIndex == 2);
    assert(CTask::IsTaskPtr(Slot(2)));
    assert(CTask::IsTaskPtr(Slot(1)));
    assert(!CTask::IsTaskPtr(Slot(0)));
    assert(!CTask::IsTaskPtr(Slot(2) + 8));
    assert(!CTask::IsTaskPtr(nullptr));
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wfree-nonheap-object"
    { void* p = Slot(2); CTask::operator delete(p); }
    assert(g_flags[2] == 0x82);
    assert(g_pool.m_nFreeIndex == 2); // only moves down
    { void* p = Slot(1); CTask::operator delete(p); }
#pragma GCC diagnostic pop
    assert(g_flags[1] == 0x80);
    assert(g_pool.m_nFreeIndex == 1);
    // Full pool: wraps once, then nullptr.
    ResetPool(2, 0);
    g_flags[0] = g_flags[1] = 0x00;
    assert(CTask::operator new(16) == nullptr);
    assert(g_pool.m_nFreeIndex == 0);
    assert(!CTask::IsTaskPtr(Slot(0)) == false);

    // --- ctor / IsGoToTask / StopTimer --------------------------
    {
        TestTask task(900);
        assert(task.m_pParent == nullptr);
        assert(Get<void*>(&task, 0) != nullptr); // vptr
        assert(CTask::IsGoToTask(&task));
        assert(task.typeCalls == 1); // no second call for 900
        task.type = 926;
        assert(CTask::IsGoToTask(&task));
        assert(task.typeCalls == 3); // two more calls
        task.type = 100;
        assert(!CTask::IsGoToTask(&task));
        assert(task.typeCalls == 5);
        task.StopTimer(nullptr); // empty body
    }

    // --- Serialize ----------------------------------------------
    g_useDataFence = 0;
    g_saved.clear();
    g_savedFence.clear();
    {
        TestTask task(1234);
        task.Serialize();
    }
    assert(g_saved.size() == 1 && g_saved[0].size() == 4);
    assert(Get<int32>(g_saved[0].data(), 0) == 1234);
    g_useDataFence = 1;
    g_dataFence = 0x1000;
    g_currentSaveFenceCount = 5;
    g_saved.clear();
    g_savedFence.clear();
    {
        TestTask task(77);
        task.Serialize();
    }
    assert(g_saved.size() == 2);
    assert(g_saved[0].size() == 2);
    assert(Get<uint16>(g_saved[0].data(), 0) == 0x1005);
    assert(Get<int32>(g_saved[1].data(), 0) == 77);
    assert(g_currentSaveFenceCount == 6);
    assert(g_useDataFence == 1);       // restored
    assert(g_savedFence[0] == 0);      // cleared during fence
    g_useDataFence = 0;

    // --- CreateTask: unknown / delegate / fence -----------------
    ResetPool();
    StreamType(9999);
    assert(CTask::CreateTask() == nullptr);
    assert(g_loadSizes == std::vector<int>{4});
    StreamType(103); // in range, no case
    assert(CTask::CreateTask() == nullptr);
    StreamType(100);
    assert(CTask::CreateTask() ==
           reinterpret_cast<CTask*>(g_sentinel));
    assert(CountCalls(
               "Ext_CTaskComplexMedicTreatInjuredPed_CreateTask") ==
           1);
    // Fenced type read: 2 fence bytes discarded first.
    g_useDataFence = 1;
    ResetStream({0xAA, 0xBB, 100, 0, 0, 0});
    assert(CTask::CreateTask() ==
           reinterpret_cast<CTask*>(g_sentinel));
    assert(g_loadSizes == (std::vector<int>{2, 4}));
    assert(g_useDataFence == 1);
    g_useDataFence = 0;

    // --- CreateTask: inline ctor + payload ----------------------
    ResetPool();
    StreamType(205);
    CTask* created = CTask::CreateTask();
    assert(created == reinterpret_cast<CTask*>(Slot(1)));
    const Call* call = FindCall("Ext_CTaskSimpleGetUp_CtorC1");
    assert(call && call->self == created);

    ResetPool();
    {
        uint8 payload = 1;
        StreamTypePayload(210, &payload, 1);
    }
    created = CTask::CreateTask();
    call = FindCall("Ext_CTaskSimpleJump_CtorC1");
    assert(call && call->self == created && call->args[0] == 1);

    // Entity payload -1 -> nullptr, GetVehicle not called.
    ResetPool();
    {
        int32 payload = -1;
        StreamTypePayload(701, &payload, 4);
    }
    created = CTask::CreateTask();
    assert(CountCalls("Ext_CPools_GetVehicle") == 0);
    call = FindCall("Ext_CTaskComplexEnterCarAsDriver_CtorC1");
    assert(call && call->args[0] == 0);
    // Entity payload 7 -> GetVehicle(7).
    ResetPool();
    {
        int32 payload = 7;
        StreamTypePayload(701, &payload, 4);
    }
    created = CTask::CreateTask();
    call = FindCall("Ext_CPools_GetVehicle");
    assert(call && call->args[0] == 7);
    call = FindCall("Ext_CTaskComplexEnterCarAsDriver_CtorC1");
    assert(call && call->args[0] ==
                       reinterpret_cast<int64>(g_entity));

    // --- CreateTask: vptr-overwrite inline cases ----------------
    ResetPool();
    {
        int32 payload = 555;
        StreamTypePayload(202, &payload, 4);
    }
    created = CTask::CreateTask();
    assert(Get<const char*>(created, 0) ==
           stub_ExtVTable_CTaskSimplePause + 0x10);
    assert(Get<uint64>(created, 0x10) == 0);
    assert(Get<uint16>(created, 0x18) == 0);
    assert(Get<int32>(created, 0x1C) == 555);

    ResetPool();
    StreamType(229);
    created = CTask::CreateTask();
    call = FindCall("Ext_CTaskSimpleRunAnim_CtorC2");
    assert(call && call->args[0] == 0 && call->args[1] == 13 &&
           call->args[2] == 229 && call->args[4] == 0);
    assert(std::strcmp(reinterpret_cast<const char*>(
                           static_cast<uintptr_t>(call->args[3])),
                       "HailTaxi") == 0);
    assert(call->fargs[0] == 4.0f);
    assert(Get<const char*>(created, 0) ==
           stub_ExtVTable_CTaskSimpleHailTaxi + 0x10);

    ResetPool();
    StreamType(261);
    created = CTask::CreateTask();
    assert(Get<const char*>(created, 0) ==
           stub_ExtVTable_CTaskComplexUseClosestFreeScriptedAttractorRun +
               0x10);
    assert(Get<int32>(created, 0x18) == 6);

    ResetPool();
    StreamType(1308);
    created = CTask::CreateTask();
    call = FindCall("Ext_CTaskSimpleStandStill_CtorC2");
    assert(call && call->args[0] == 0 && call->args[1] == 1 &&
           call->args[2] == 0 && call->fargs[0] == 8.0f);
    assert(Get<const char*>(created, 0) ==
           stub_ExtVTable_CTaskSimpleOnEscalator + 0x10);

    ResetPool();
    StreamType(1801);
    created = CTask::CreateTask();
    assert(CountCalls("Ext_CTaskSimple_CtorC2") == 1);
    assert(Get<const char*>(created, 0) ==
           stub_ExtVTable_CTaskSimpleFinishBrain + 0x10);

    // --- CreateTask: type 713 scripted-task handoff -------------
    stub_loadingPed = nullptr;
    stub_Ext_CTaskComplexEnterCarAsDriverTimed__ms_iTime = 20000;
    stub_Ext_CPedIntelligence__ms_iDesiredMoveState = 9;
    ResetPool();
    {
        int32 payload = 3;
        StreamTypePayload(713, &payload, 4);
    }
    created = CTask::CreateTask();
    assert(created != nullptr);
    assert(Get<int32>(created, 0x24) == 9);
    assert(stub_Ext_CPedIntelligence__ms_iDesiredMoveState == 6);
    assert(CountCalls("Ext_CRunningScript_GivePedScriptedTask") ==
           0);
    stub_loadingPed = g_entity;
    stub_missionScript = g_sentinel;
    stub_Ext_CPedIntelligence__ms_iDesiredMoveState = 9;
    ResetPool();
    {
        int32 payload = 3;
        StreamTypePayload(713, &payload, 4);
    }
    assert(CTask::CreateTask() == nullptr); // handed to script
    call = FindCall("Ext_CRunningScript_GivePedScriptedTask");
    assert(call && call->self == g_sentinel &&
           call->args[0] == 4242 &&
           call->args[1] == reinterpret_cast<int64>(Slot(1)) &&
           call->args[2] == 1483);
    stub_loadingPed = nullptr;

    // --- CreateTask: type 907 seek-entity selector --------------
    ResetPool();
    {
        int32 payload = 3;
        StreamTypePayload(907, &payload, 4);
    }
    assert(CTask::CreateTask() ==
           reinterpret_cast<CTask*>(g_sentinel));
    assert(CountCalls(
               "Ext_CTaskComplexSeekEntity_XYOffset_CreateTask") ==
           1);
    ResetPool();
    {
        int32 payload = 99;
        StreamTypePayload(907, &payload, 4);
    }
    assert(CTask::CreateTask() == nullptr);

    // --- CreateTask: every known type id constructs -------------
    static const int32 kTypes[] = {
        100, 101, 102, 110, 202, 203, 204, 205,
        207, 208, 209, 210, 211, 213, 214, 215,
        216, 217, 218, 219, 220, 221, 222, 223,
        224, 225, 227, 228, 229, 230, 231, 236,
        237, 238, 239, 240, 241, 242, 243, 250,
        254, 255, 258, 261, 262, 263, 268, 269,
        270, 271, 274, 275, 276, 277, 278, 279,
        301, 302, 303, 305, 310, 311, 401, 403,
        404, 405, 406, 407, 408, 409, 410, 411,
        412, 413, 414, 415, 416, 419, 420, 421,
        422, 423, 425, 426, 500, 501, 502, 503,
        504, 505, 506, 507, 508, 509, 510, 511,
        512, 513, 514, 515, 600, 601, 602, 604,
        700, 701, 702, 703, 704, 705, 706, 707,
        708, 709, 710, 711, 712, 713, 714, 715,
        716, 717, 718, 719, 720, 721, 722, 723,
        724, 725, 726, 728, 729, 730, 800, 901,
        902, 903, 904, 905, 906, 907, 911, 917,
        918, 920, 924, 927, 931, 933, 1000, 1003,
        1017, 1020, 1022, 1204, 1219, 1301, 1303, 1304,
        1306, 1307, 1308, 1309, 1600, 1604, 1800, 1801,
    };
    for (int32 type : kTypes) {
        ResetPool();
        uint8 payload[16] = {};
        StreamTypePayload(type, payload, sizeof(payload));
        CTask* task = CTask::CreateTask();
        assert(task != nullptr);
        assert(!g_calls.empty());
    }

    std::printf("test_task: all checks passed\n");
    return 0;
}
