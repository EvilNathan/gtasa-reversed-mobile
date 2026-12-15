// CTask bodies — see Task.h. Addresses are the locked arm64
// build (SHA-256 12527bfd...c6af11); status reversed, not
// verified. Claims TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Quirks preserved (TERAMATI):
//  - operator new ignores its size argument, scans the task
//    pool from m_nFreeIndex wrapping once, returns nullptr on
//    a second wrap, clears the free bit and bumps the low-7-bit
//    generation of the taken slot.
//  - operator delete has no null/bounds check; the slot index
//    is computed with the exact shift/multiply sequence of the
//    locked build (see below), the free bit is set and
//    m_nFreeIndex only ever moves down to the freed index.
//  - IsTaskPtr only matches the exact start of an occupied
//    slot, scanning from the last slot down; a slot whose
//    address would be nullptr (storage + index*0xA8 == 0) is
//    skipped even for ptr == nullptr.
//  - IsGoToTask calls GetTaskType twice when the first answer
//    is not 900, and dereferences its argument unchecked.
//  - StopTimer is an empty body.
//  - Serialize writes the fence as a malloc'd 2-byte buffer
//    holding (uint16)(currentSaveFenceCount + DataFence),
//    increments currentSaveFenceCount, clears UseDataFence
//    around the write and restores the old byte afterwards;
//    then writes the 4-byte type id the same malloc way. The
//    type id is fetched before the fence is written.
//  - CreateTask reads the type id, then per type either
//    delegates to that class's static CreateTask, or reads a
//    payload and constructs inline. Payload reads are fenced:
//    when UseDataFence, a 2-byte fence is read and discarded
//    first (UseDataFence cleared around that read, restored
//    after). Entity payloads are pool refs: -1 becomes
//    nullptr, anything else goes through CPools::GetPed /
//    GetVehicle. Unknown type ids return nullptr and consume
//    nothing beyond the type id. Type 713 additionally stores
//    CPedIntelligence::ms_iDesiredMoveState into the task,
//    sets it to 6, and when loadingPed is set hands the task
//    to the mission script and returns nullptr instead.
//    Type 907 reads a second id selecting the seek-entity
//    calculator variant (0..7, else nullptr). Types 1800/1801
//    sit outside the main switch range. Several inline cases
//    construct a base/anim task and then overwrite the vptr
//    (and sometimes a field) to become a derived class that
//    has no constructor of its own in the locked build.

#include "Task.h"

#include "../Core/Pools.h" // CPools::ms_pTaskPool, CTaskPool

#include <cstdint>
#include <cstdlib>
#include <cstring>

namespace task_ext {

// External globals (original addresses TERAMATI from nm).
extern uint8 UseDataFence asm("UseDataFence");                 // 0xC88608
extern uint16 DataFence asm("DataFence");                      // 0x88BDBE
extern int32 currentSaveFenceCount asm("currentSaveFenceCount"); // 0xC88610

// Externals reached by asm label with the original mangled
// names. Integer/pointer arguments are declared int64 /
// const void* (register-identical on arm64; callees read the
// low 32 bits of int arguments), float arguments float.
extern char ExtVTable_CTaskComplexBeStill[] asm("_ZTV19CTaskComplexBeStill"); // vtable for CTaskComplexBeStill
extern char ExtVTable_CTaskComplexDiveFromAttachedEntityAndGetUp[] asm("_ZTV42CTaskComplexDiveFromAttachedEntityAndGetUp"); // vtable for CTaskComplexDiveFromAttachedEntityAndGetUp
extern char ExtVTable_CTaskComplexUseClosestFreeScriptedAttractorRun[] asm("_ZTV46CTaskComplexUseClosestFreeScriptedAttractorRun"); // vtable for CTaskComplexUseClosestFreeScriptedAttractorRun
extern char ExtVTable_CTaskComplexUseClosestFreeScriptedAttractorSprint[] asm("_ZTV49CTaskComplexUseClosestFreeScriptedAttractorSprint"); // vtable for CTaskComplexUseClosestFreeScriptedAttractorSprint
extern char ExtVTable_CTaskSimpleAbseil[] asm("_ZTV17CTaskSimpleAbseil"); // vtable for CTaskSimpleAbseil
extern char ExtVTable_CTaskSimpleChat[] asm("_ZTV15CTaskSimpleChat"); // vtable for CTaskSimpleChat
extern char ExtVTable_CTaskSimpleCower[] asm("_ZTV16CTaskSimpleCower"); // vtable for CTaskSimpleCower
extern char ExtVTable_CTaskSimpleDetonate[] asm("_ZTV19CTaskSimpleDetonate"); // vtable for CTaskSimpleDetonate
extern char ExtVTable_CTaskSimpleFinishBrain[] asm("_ZTV22CTaskSimpleFinishBrain"); // vtable for CTaskSimpleFinishBrain
extern char ExtVTable_CTaskSimpleHailTaxi[] asm("_ZTV19CTaskSimpleHailTaxi"); // vtable for CTaskSimpleHailTaxi
extern char ExtVTable_CTaskSimpleHailTaxiAndPause[] asm("_ZTV27CTaskSimpleHailTaxiAndPause"); // vtable for CTaskSimpleHailTaxiAndPause
extern char ExtVTable_CTaskSimpleHandsUp[] asm("_ZTV18CTaskSimpleHandsUp"); // vtable for CTaskSimpleHandsUp
extern char ExtVTable_CTaskSimpleHitByGunFromFront[] asm("_ZTV28CTaskSimpleHitByGunFromFront"); // vtable for CTaskSimpleHitByGunFromFront
extern char ExtVTable_CTaskSimpleHitByGunFromLeft[] asm("_ZTV27CTaskSimpleHitByGunFromLeft"); // vtable for CTaskSimpleHitByGunFromLeft
extern char ExtVTable_CTaskSimpleHitByGunFromRear[] asm("_ZTV27CTaskSimpleHitByGunFromRear"); // vtable for CTaskSimpleHitByGunFromRear
extern char ExtVTable_CTaskSimpleHitByGunFromRight[] asm("_ZTV28CTaskSimpleHitByGunFromRight"); // vtable for CTaskSimpleHitByGunFromRight
extern char ExtVTable_CTaskSimpleHitFromBack[] asm("_ZTV22CTaskSimpleHitFromBack"); // vtable for CTaskSimpleHitFromBack
extern char ExtVTable_CTaskSimpleHitFromBehind[] asm("_ZTV24CTaskSimpleHitFromBehind"); // vtable for CTaskSimpleHitFromBehind
extern char ExtVTable_CTaskSimpleHitFromFront[] asm("_ZTV23CTaskSimpleHitFromFront"); // vtable for CTaskSimpleHitFromFront
extern char ExtVTable_CTaskSimpleHitFromLeft[] asm("_ZTV22CTaskSimpleHitFromLeft"); // vtable for CTaskSimpleHitFromLeft
extern char ExtVTable_CTaskSimpleHitFromRight[] asm("_ZTV23CTaskSimpleHitFromRight"); // vtable for CTaskSimpleHitFromRight
extern char ExtVTable_CTaskSimpleHitWall[] asm("_ZTV18CTaskSimpleHitWall"); // vtable for CTaskSimpleHitWall
extern char ExtVTable_CTaskSimpleLookAbout[] asm("_ZTV20CTaskSimpleLookAbout"); // vtable for CTaskSimpleLookAbout
extern char ExtVTable_CTaskSimpleOnEscalator[] asm("_ZTV22CTaskSimpleOnEscalator"); // vtable for CTaskSimpleOnEscalator
extern char ExtVTable_CTaskSimplePause[] asm("_ZTV16CTaskSimplePause"); // vtable for CTaskSimplePause
extern char ExtVTable_CTaskSimpleScratchHead[] asm("_ZTV22CTaskSimpleScratchHead"); // vtable for CTaskSimpleScratchHead
extern char ExtVTable_CTaskSimpleSetCharDecisionMaker[] asm("_ZTV31CTaskSimpleSetCharDecisionMaker"); // vtable for CTaskSimpleSetCharDecisionMaker
extern char ExtVTable_CTaskSimpleUseAtm[] asm("_ZTV17CTaskSimpleUseAtm"); // vtable for CTaskSimpleUseAtm
extern int32 Ext_CPedIntelligence__ms_iDesiredMoveState asm("_ZN16CPedIntelligence20ms_iDesiredMoveStateE"); // CPedIntelligence::ms_iDesiredMoveState
void* Ext_CPools_GetPed(int32) asm("_ZN6CPools6GetPedEi"); // CPools::GetPed(int)
int32 Ext_CPools_GetPedRef(const void*) asm("_ZN6CPools9GetPedRefEP4CPed"); // CPools::GetPedRef(CPed*)
void* Ext_CPools_GetVehicle(int32) asm("_ZN6CPools10GetVehicleEi"); // CPools::GetVehicle(int)
void Ext_CRunningScript_GivePedScriptedTask(void*, int64, const void*, int64) asm("_ZN14CRunningScript19GivePedScriptedTaskEiP5CTaski"); // CRunningScript::GivePedScriptedTask(int, CTask*, int)
void* Ext_CTaskComplexAvoidOtherPedWhileWandering_CreateTask() asm("_ZN39CTaskComplexAvoidOtherPedWhileWandering10CreateTaskEv"); // CTaskComplexAvoidOtherPedWhileWandering::CreateTask()
void* Ext_CTaskComplexBeInGroup_CreateTask() asm("_ZN21CTaskComplexBeInGroup10CreateTaskEv"); // CTaskComplexBeInGroup::CreateTask()
void* Ext_CTaskComplexCarDriveMissionFleeScene_CreateTask() asm("_ZN36CTaskComplexCarDriveMissionFleeScene10CreateTaskEv"); // CTaskComplexCarDriveMissionFleeScene::CreateTask()
void* Ext_CTaskComplexCarDriveMissionKillPed_CreateTask() asm("_ZN34CTaskComplexCarDriveMissionKillPed10CreateTaskEv"); // CTaskComplexCarDriveMissionKillPed::CreateTask()
void* Ext_CTaskComplexCarDriveMission_CreateTask() asm("_ZN27CTaskComplexCarDriveMission10CreateTaskEv"); // CTaskComplexCarDriveMission::CreateTask()
void* Ext_CTaskComplexCarDriveWander_CreateTask() asm("_ZN26CTaskComplexCarDriveWander10CreateTaskEv"); // CTaskComplexCarDriveWander::CreateTask()
void* Ext_CTaskComplexCarDrive_CreateTask() asm("_ZN20CTaskComplexCarDrive10CreateTaskEv"); // CTaskComplexCarDrive::CreateTask()
void* Ext_CTaskComplexCrossRoadLookAndAchieveHeading_CreateTask() asm("_ZN42CTaskComplexCrossRoadLookAndAchieveHeading10CreateTaskEv"); // CTaskComplexCrossRoadLookAndAchieveHeading::CreateTask()
void* Ext_CTaskComplexDestroyCar_CreateTask() asm("_ZN22CTaskComplexDestroyCar10CreateTaskEv"); // CTaskComplexDestroyCar::CreateTask()
void* Ext_CTaskComplexDieInCar_CtorC1(void*, int64) asm("_ZN20CTaskComplexDieInCarC1E11eWeaponType"); // CTaskComplexDieInCar::CTaskComplexDieInCar(eWeaponType)
void* Ext_CTaskComplexDie_CreateTask() asm("_ZN15CTaskComplexDie10CreateTaskEv"); // CTaskComplexDie::CreateTask()
void* Ext_CTaskComplexDragPedFromCar_CreateTask() asm("_ZN26CTaskComplexDragPedFromCar10CreateTaskEv"); // CTaskComplexDragPedFromCar::CreateTask()
void* Ext_CTaskComplexDrivePointRoute_CreateTask() asm("_ZN27CTaskComplexDrivePointRoute10CreateTaskEv"); // CTaskComplexDrivePointRoute::CreateTask()
void* Ext_CTaskComplexDriveToPoint_CreateTask() asm("_ZN24CTaskComplexDriveToPoint10CreateTaskEv"); // CTaskComplexDriveToPoint::CreateTask()
void* Ext_CTaskComplexEnterAnyCarAsDriver_CtorC1(void*) asm("_ZN31CTaskComplexEnterAnyCarAsDriverC1Ev"); // CTaskComplexEnterAnyCarAsDriver::CTaskComplexEnterAnyCarAsDriver()
void* Ext_CTaskComplexEnterBoatAsDriver_CtorC1(void*, const void*) asm("_ZN29CTaskComplexEnterBoatAsDriverC1EP8CVehicle"); // CTaskComplexEnterBoatAsDriver::CTaskComplexEnterBoatAsDriver(CVehicle*)
void* Ext_CTaskComplexEnterCarAsDriverTimed_CtorC1(void*, const void*, int64) asm("_ZN33CTaskComplexEnterCarAsDriverTimedC1EP8CVehiclei"); // CTaskComplexEnterCarAsDriverTimed::CTaskComplexEnterCarAsDriverTimed(CVehicle*, int)
extern int32 Ext_CTaskComplexEnterCarAsDriverTimed__ms_iTime asm("_ZN33CTaskComplexEnterCarAsDriverTimed8ms_iTimeE"); // CTaskComplexEnterCarAsDriverTimed::ms_iTime
void* Ext_CTaskComplexEnterCarAsDriver_CtorC1(void*, const void*) asm("_ZN28CTaskComplexEnterCarAsDriverC1EP8CVehicle"); // CTaskComplexEnterCarAsDriver::CTaskComplexEnterCarAsDriver(CVehicle*)
void* Ext_CTaskComplexEnterCarAsPassengerTimed_CreateTask() asm("_ZN36CTaskComplexEnterCarAsPassengerTimed10CreateTaskEv"); // CTaskComplexEnterCarAsPassengerTimed::CreateTask()
void* Ext_CTaskComplexEnterCarAsPassengerWait_CreateTask() asm("_ZN35CTaskComplexEnterCarAsPassengerWait10CreateTaskEv"); // CTaskComplexEnterCarAsPassengerWait::CreateTask()
void* Ext_CTaskComplexEnterCarAsPassenger_CreateTask() asm("_ZN31CTaskComplexEnterCarAsPassenger10CreateTaskEv"); // CTaskComplexEnterCarAsPassenger::CreateTask()
void* Ext_CTaskComplexEvasiveCower_CreateTask() asm("_ZN24CTaskComplexEvasiveCower10CreateTaskEv"); // CTaskComplexEvasiveCower::CreateTask()
void* Ext_CTaskComplexEvasiveDiveAndGetUp_CreateTask() asm("_ZN31CTaskComplexEvasiveDiveAndGetUp10CreateTaskEv"); // CTaskComplexEvasiveDiveAndGetUp::CreateTask()
void* Ext_CTaskComplexEvasiveDiveAndGetUp_CtorC2(void*, const void*, int64, const void*, int64) asm("_ZN31CTaskComplexEvasiveDiveAndGetUpC2EP8CVehicleiRK7CVectorb"); // CTaskComplexEvasiveDiveAndGetUp::CTaskComplexEvasiveDiveAndGetUp(CVehicle*, int, CVector const&, bool)
void* Ext_CTaskComplexEvasiveStep_CreateTask() asm("_ZN23CTaskComplexEvasiveStep10CreateTaskEv"); // CTaskComplexEvasiveStep::CreateTask()
void* Ext_CTaskComplexExtinguishFireOnFoot_CtorC1(void*, const void*) asm("_ZN32CTaskComplexExtinguishFireOnFootC1ERK7CVector"); // CTaskComplexExtinguishFireOnFoot::CTaskComplexExtinguishFireOnFoot(CVector const&)
void* Ext_CTaskComplexExtinguishFires_CtorC1(void*) asm("_ZN27CTaskComplexExtinguishFiresC1Ev"); // CTaskComplexExtinguishFires::CTaskComplexExtinguishFires()
void* Ext_CTaskComplexFacial_CtorC1(void*) asm("_ZN18CTaskComplexFacialC1Ev"); // CTaskComplexFacial::CTaskComplexFacial()
void* Ext_CTaskComplexFallAndGetUp_CreateTask() asm("_ZN24CTaskComplexFallAndGetUp10CreateTaskEv"); // CTaskComplexFallAndGetUp::CreateTask()
void* Ext_CTaskComplexFallAndStayDown_CreateTask() asm("_ZN27CTaskComplexFallAndStayDown10CreateTaskEv"); // CTaskComplexFallAndStayDown::CreateTask()
void* Ext_CTaskComplexFallToDeath_CreateTask() asm("_ZN23CTaskComplexFallToDeath10CreateTaskEv"); // CTaskComplexFallToDeath::CreateTask()
void* Ext_CTaskComplexFleeAnyMeans_CreateTask() asm("_ZN24CTaskComplexFleeAnyMeans10CreateTaskEv"); // CTaskComplexFleeAnyMeans::CreateTask()
void* Ext_CTaskComplexFollowNodeRoute_CreateTask() asm("_ZN27CTaskComplexFollowNodeRoute10CreateTaskEv"); // CTaskComplexFollowNodeRoute::CreateTask()
void* Ext_CTaskComplexFollowPatrolRoute_CreateTask() asm("_ZN29CTaskComplexFollowPatrolRoute10CreateTaskEv"); // CTaskComplexFollowPatrolRoute::CreateTask()
void* Ext_CTaskComplexFollowPointRoute_CreateTask() asm("_ZN28CTaskComplexFollowPointRoute10CreateTaskEv"); // CTaskComplexFollowPointRoute::CreateTask()
void* Ext_CTaskComplexGangJoinRespond_CtorC1(void*, int64) asm("_ZN27CTaskComplexGangJoinRespondC1Eh"); // CTaskComplexGangJoinRespond::CTaskComplexGangJoinRespond(unsigned char)
void* Ext_CTaskComplexGetUpAndStandStill_CtorC1(void*) asm("_ZN30CTaskComplexGetUpAndStandStillC1Ev"); // CTaskComplexGetUpAndStandStill::CTaskComplexGetUpAndStandStill()
void* Ext_CTaskComplexGoPickUpEntity_CreateTask() asm("_ZN26CTaskComplexGoPickUpEntity10CreateTaskEv"); // CTaskComplexGoPickUpEntity::CreateTask()
void* Ext_CTaskComplexGoToCarDoorAndStandStill_CreateTask() asm("_ZN36CTaskComplexGoToCarDoorAndStandStill10CreateTaskEv"); // CTaskComplexGoToCarDoorAndStandStill::CreateTask()
void* Ext_CTaskComplexGoToPointAiming_CreateTask() asm("_ZN27CTaskComplexGoToPointAiming10CreateTaskEv"); // CTaskComplexGoToPointAiming::CreateTask()
void* Ext_CTaskComplexGoToPointAndStandStillAndAchieveHeading_CreateTask() asm("_ZN51CTaskComplexGoToPointAndStandStillAndAchieveHeading10CreateTaskEv"); // CTaskComplexGoToPointAndStandStillAndAchieveHeading::CreateTask()
void* Ext_CTaskComplexGoToPointAndStandStill_CreateTask() asm("_ZN34CTaskComplexGoToPointAndStandStill10CreateTaskEv"); // CTaskComplexGoToPointAndStandStill::CreateTask()
void* Ext_CTaskComplexGoToPointAnyMeans_CreateTask() asm("_ZN29CTaskComplexGoToPointAnyMeans10CreateTaskEv"); // CTaskComplexGoToPointAnyMeans::CreateTask()
void* Ext_CTaskComplexGoToPointShooting_CreateTask() asm("_ZN29CTaskComplexGoToPointShooting10CreateTaskEv"); // CTaskComplexGoToPointShooting::CreateTask()
void* Ext_CTaskComplexHitByGunResponse_CtorC1(void*, int64) asm("_ZN28CTaskComplexHitByGunResponseC1Ei"); // CTaskComplexHitByGunResponse::CTaskComplexHitByGunResponse(int)
void* Ext_CTaskComplexHitPedWithCar_CreateTask() asm("_ZN25CTaskComplexHitPedWithCar10CreateTaskEv"); // CTaskComplexHitPedWithCar::CreateTask()
void* Ext_CTaskComplexHitResponse_CtorC1(void*, int64) asm("_ZN23CTaskComplexHitResponseC1Ei"); // CTaskComplexHitResponse::CTaskComplexHitResponse(int)
void* Ext_CTaskComplexInAirAndLand_CreateTask() asm("_ZN24CTaskComplexInAirAndLand10CreateTaskEv"); // CTaskComplexInAirAndLand::CreateTask()
void* Ext_CTaskComplexInWater_CtorC1(void*) asm("_ZN19CTaskComplexInWaterC1Ev"); // CTaskComplexInWater::CTaskComplexInWater()
void* Ext_CTaskComplexInvestigateDeadPed_CtorC1(void*, const void*) asm("_ZN30CTaskComplexInvestigateDeadPedC1EP4CPed"); // CTaskComplexInvestigateDeadPed::CTaskComplexInvestigateDeadPed(CPed*)
void* Ext_CTaskComplexJump_CtorC1(void*, int64) asm("_ZN16CTaskComplexJumpC1Ei"); // CTaskComplexJump::CTaskComplexJump(int)
void* Ext_CTaskComplexKillPedOnFoot_CreateTask() asm("_ZN25CTaskComplexKillPedOnFoot10CreateTaskEv"); // CTaskComplexKillPedOnFoot::CreateTask()
void* Ext_CTaskComplexLeaveAnyCar_CreateTask() asm("_ZN23CTaskComplexLeaveAnyCar10CreateTaskEv"); // CTaskComplexLeaveAnyCar::CreateTask()
void* Ext_CTaskComplexLeaveBoat_CreateTask() asm("_ZN21CTaskComplexLeaveBoat10CreateTaskEv"); // CTaskComplexLeaveBoat::CreateTask()
void* Ext_CTaskComplexLeaveCarAndDie_CreateTask() asm("_ZN26CTaskComplexLeaveCarAndDie10CreateTaskEv"); // CTaskComplexLeaveCarAndDie::CreateTask()
void* Ext_CTaskComplexLeaveCarAndFlee_CreateTask() asm("_ZN27CTaskComplexLeaveCarAndFlee10CreateTaskEv"); // CTaskComplexLeaveCarAndFlee::CreateTask()
void* Ext_CTaskComplexLeaveCarAndWander_CreateTask() asm("_ZN29CTaskComplexLeaveCarAndWander10CreateTaskEv"); // CTaskComplexLeaveCarAndWander::CreateTask()
void* Ext_CTaskComplexLeaveCarAsPassengerWait_CtorC1(void*, const void*) asm("_ZN35CTaskComplexLeaveCarAsPassengerWaitC1EP8CVehicle"); // CTaskComplexLeaveCarAsPassengerWait::CTaskComplexLeaveCarAsPassengerWait(CVehicle*)
void* Ext_CTaskComplexLeaveCar_CreateTask() asm("_ZN20CTaskComplexLeaveCar10CreateTaskEv"); // CTaskComplexLeaveCar::CreateTask()
void* Ext_CTaskComplexMedicTreatInjuredPed_CreateTask() asm("_ZN32CTaskComplexMedicTreatInjuredPed10CreateTaskEv"); // CTaskComplexMedicTreatInjuredPed::CreateTask()
void* Ext_CTaskComplexMoveBackAndJump_CtorC1(void*) asm("_ZN27CTaskComplexMoveBackAndJumpC1Ev"); // CTaskComplexMoveBackAndJump::CTaskComplexMoveBackAndJump()
void* Ext_CTaskComplexObserveTrafficLightsAndAchieveHeading_CreateTask() asm("_ZN49CTaskComplexObserveTrafficLightsAndAchieveHeading10CreateTaskEv"); // CTaskComplexObserveTrafficLightsAndAchieveHeading::CreateTask()
void* Ext_CTaskComplexObserveTrafficLights_CtorC1(void*) asm("_ZN32CTaskComplexObserveTrafficLightsC1Ev"); // CTaskComplexObserveTrafficLights::CTaskComplexObserveTrafficLights()
void* Ext_CTaskComplexOnFire_CtorC1(void*) asm("_ZN18CTaskComplexOnFireC1Ev"); // CTaskComplexOnFire::CTaskComplexOnFire()
void* Ext_CTaskComplexOpenDriverDoor_CtorC1(void*, const void*) asm("_ZN26CTaskComplexOpenDriverDoorC1EP8CVehicle"); // CTaskComplexOpenDriverDoor::CTaskComplexOpenDriverDoor(CVehicle*)
void* Ext_CTaskComplexOpenPassengerDoor_CreateTask() asm("_ZN29CTaskComplexOpenPassengerDoor10CreateTaskEv"); // CTaskComplexOpenPassengerDoor::CreateTask()
void* Ext_CTaskComplexPartnerChat_CreateTask() asm("_ZN23CTaskComplexPartnerChat10CreateTaskEv"); // CTaskComplexPartnerChat::CreateTask()
void* Ext_CTaskComplexPlayHandSignalAnim_CreateTask() asm("_ZN30CTaskComplexPlayHandSignalAnim10CreateTaskEv"); // CTaskComplexPlayHandSignalAnim::CreateTask()
void* Ext_CTaskComplexProstituteSolicit_CtorC1(void*, const void*) asm("_ZN29CTaskComplexProstituteSolicitC1EP4CPed"); // CTaskComplexProstituteSolicit::CTaskComplexProstituteSolicit(CPed*)
void* Ext_CTaskComplexReactToGunAimedAt_CtorC1(void*, const void*) asm("_ZN29CTaskComplexReactToGunAimedAtC1EP4CPed"); // CTaskComplexReactToGunAimedAt::CTaskComplexReactToGunAimedAt(CPed*)
void* Ext_CTaskComplexScreamInCarThenLeave_CreateTask() asm("_ZN32CTaskComplexScreamInCarThenLeave10CreateTaskEv"); // CTaskComplexScreamInCarThenLeave::CreateTask()
void* Ext_CTaskComplexSeekEntityAiming_CreateTask() asm("_ZN28CTaskComplexSeekEntityAiming10CreateTaskEv"); // CTaskComplexSeekEntityAiming::CreateTask()
void* Ext_CTaskComplexSeekEntity_Calculator_CreateTask() asm("_ZN22CTaskComplexSeekEntityI24CEntitySeekPosCalculatorE10CreateTaskEv"); // CTaskComplexSeekEntity<CEntitySeekPosCalculator>::CreateTask()
void* Ext_CTaskComplexSeekEntity_Driving_CreateTask() asm("_ZN22CTaskComplexSeekEntityI31CEntitySeekPosCalculatorDrivingE10CreateTaskEv"); // CTaskComplexSeekEntity<CEntitySeekPosCalculatorDriving>::CreateTask()
void* Ext_CTaskComplexSeekEntity_EntitySurface_CreateTask() asm("_ZN22CTaskComplexSeekEntityI37CEntitySeekPosCalculatorEntitySurfaceE10CreateTaskEv"); // CTaskComplexSeekEntity<CEntitySeekPosCalculatorEntitySurface>::CreateTask()
void* Ext_CTaskComplexSeekEntity_FixedPos_CreateTask() asm("_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorFixedPosE10CreateTaskEv"); // CTaskComplexSeekEntity<CEntitySeekPosCalculatorFixedPos>::CreateTask()
void* Ext_CTaskComplexSeekEntity_RadiusAngleOffset_CreateTask() asm("_ZN22CTaskComplexSeekEntityI41CEntitySeekPosCalculatorRadiusAngleOffsetE10CreateTaskEv"); // CTaskComplexSeekEntity<CEntitySeekPosCalculatorRadiusAngleOffset>::CreateTask()
void* Ext_CTaskComplexSeekEntity_Standard_CreateTask() asm("_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorStandardE10CreateTaskEv"); // CTaskComplexSeekEntity<CEntitySeekPosCalculatorStandard>::CreateTask()
void* Ext_CTaskComplexSeekEntity_VehicleId_CreateTask() asm("_ZN22CTaskComplexSeekEntityI33CEntitySeekPosCalculatorVehicleIdE10CreateTaskEv"); // CTaskComplexSeekEntity<CEntitySeekPosCalculatorVehicleId>::CreateTask()
void* Ext_CTaskComplexSeekEntity_XYOffset_CreateTask() asm("_ZN22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorXYOffsetE10CreateTaskEv"); // CTaskComplexSeekEntity<CEntitySeekPosCalculatorXYOffset>::CreateTask()
void* Ext_CTaskComplexShuffleSeats_CtorC1(void*, const void*) asm("_ZN24CTaskComplexShuffleSeatsC1EP8CVehicle"); // CTaskComplexShuffleSeats::CTaskComplexShuffleSeats(CVehicle*)
void* Ext_CTaskComplexSitDownThenIdleThenStandUp_CreateTask() asm("_ZN38CTaskComplexSitDownThenIdleThenStandUp10CreateTaskEv"); // CTaskComplexSitDownThenIdleThenStandUp::CreateTask()
void* Ext_CTaskComplexSmartFleeEntity_CreateTask() asm("_ZN27CTaskComplexSmartFleeEntity10CreateTaskEv"); // CTaskComplexSmartFleeEntity::CreateTask()
void* Ext_CTaskComplexStealCar_CtorC1(void*, const void*) asm("_ZN20CTaskComplexStealCarC1EP8CVehicle"); // CTaskComplexStealCar::CTaskComplexStealCar(CVehicle*)
void* Ext_CTaskComplexStuckInAir_CtorC1(void*) asm("_ZN22CTaskComplexStuckInAirC1Ev"); // CTaskComplexStuckInAir::CTaskComplexStuckInAir()
void* Ext_CTaskComplexTreatAccident_CreateTask() asm("_ZN25CTaskComplexTreatAccident10CreateTaskEv"); // CTaskComplexTreatAccident::CreateTask()
void* Ext_CTaskComplexTurnToFaceEntityOrCoord_CreateTask() asm("_ZN35CTaskComplexTurnToFaceEntityOrCoord10CreateTaskEv"); // CTaskComplexTurnToFaceEntityOrCoord::CreateTask()
void* Ext_CTaskComplexUseClosestFreeScriptedAttractor_CtorC1(void*, int64) asm("_ZN43CTaskComplexUseClosestFreeScriptedAttractorC1Eb"); // CTaskComplexUseClosestFreeScriptedAttractor::CTaskComplexUseClosestFreeScriptedAttractor(bool)
void* Ext_CTaskComplexUseClosestFreeScriptedAttractor_CtorC2(void*, int64) asm("_ZN43CTaskComplexUseClosestFreeScriptedAttractorC2Eb"); // CTaskComplexUseClosestFreeScriptedAttractor::CTaskComplexUseClosestFreeScriptedAttractor(bool)
void* Ext_CTaskComplexUseGoggles_CtorC1(void*) asm("_ZN22CTaskComplexUseGogglesC1Ev"); // CTaskComplexUseGoggles::CTaskComplexUseGoggles()
void* Ext_CTaskComplexUseMobilePhone_CtorC1(void*, int64) asm("_ZN26CTaskComplexUseMobilePhoneC1Ei"); // CTaskComplexUseMobilePhone::CTaskComplexUseMobilePhone(int)
void* Ext_CTaskComplexUseScriptedBrain_CtorC1(void*, const void*) asm("_ZN28CTaskComplexUseScriptedBrainC1EPKc"); // CTaskComplexUseScriptedBrain::CTaskComplexUseScriptedBrain(char const*)
void* Ext_CTaskComplexUseSequence_CreateTask() asm("_ZN23CTaskComplexUseSequence10CreateTaskEv"); // CTaskComplexUseSequence::CreateTask()
void* Ext_CTaskComplexWaitForBackup_CreateTask() asm("_ZN25CTaskComplexWaitForBackup10CreateTaskEv"); // CTaskComplexWaitForBackup::CreateTask()
void* Ext_CTaskComplexWaitForBus_CtorC1(void*) asm("_ZN22CTaskComplexWaitForBusC1Ev"); // CTaskComplexWaitForBus::CTaskComplexWaitForBus()
void* Ext_CTaskComplexWaitForDryWeather_CtorC1(void*) asm("_ZN29CTaskComplexWaitForDryWeatherC1Ev"); // CTaskComplexWaitForDryWeather::CTaskComplexWaitForDryWeather()
void* Ext_CTaskComplexWalkRoundBuildingAttempt_CreateTask() asm("_ZN36CTaskComplexWalkRoundBuildingAttempt10CreateTaskEv"); // CTaskComplexWalkRoundBuildingAttempt::CreateTask()
void* Ext_CTaskComplexWalkRoundCar_CreateTask() asm("_ZN24CTaskComplexWalkRoundCar10CreateTaskEv"); // CTaskComplexWalkRoundCar::CreateTask()
void* Ext_CTaskComplexWalkRoundFire_CreateTask() asm("_ZN25CTaskComplexWalkRoundFire10CreateTaskEv"); // CTaskComplexWalkRoundFire::CreateTask()
void* Ext_CTaskComplexWalkRoundObject_CreateTask() asm("_ZN27CTaskComplexWalkRoundObject10CreateTaskEv"); // CTaskComplexWalkRoundObject::CreateTask()
void* Ext_CTaskComplex_CtorC2(void*) asm("_ZN12CTaskComplexC2Ev"); // CTaskComplex::CTaskComplex()
void* Ext_CTaskSimpleAchieveHeading_CreateTask() asm("_ZN25CTaskSimpleAchieveHeading10CreateTaskEv"); // CTaskSimpleAchieveHeading::CreateTask()
void* Ext_CTaskSimpleCarDriveTimed_CreateTask() asm("_ZN24CTaskSimpleCarDriveTimed10CreateTaskEv"); // CTaskSimpleCarDriveTimed::CreateTask()
void* Ext_CTaskSimpleCarDrive_CtorC1(void*, const void*, const void*, int64) asm("_ZN19CTaskSimpleCarDriveC1EP8CVehicleP28CTaskUtilityLineUpPedWithCarb"); // CTaskSimpleCarDrive::CTaskSimpleCarDrive(CVehicle*, CTaskUtilityLineUpPedWithCar*, bool)
void* Ext_CTaskSimpleCarSetTempAction_CreateTask() asm("_ZN27CTaskSimpleCarSetTempAction10CreateTaskEv"); // CTaskSimpleCarSetTempAction::CreateTask()
void* Ext_CTaskSimpleChoking_CreateTask() asm("_ZN18CTaskSimpleChoking10CreateTaskEv"); // CTaskSimpleChoking::CreateTask()
void* Ext_CTaskSimpleClearLookAt_CtorC1(void*) asm("_ZN22CTaskSimpleClearLookAtC1Ev"); // CTaskSimpleClearLookAt::CTaskSimpleClearLookAt()
void* Ext_CTaskSimpleClimb_CreateTask() asm("_ZN16CTaskSimpleClimb10CreateTaskEv"); // CTaskSimpleClimb::CreateTask()
void* Ext_CTaskSimpleDead_CreateTask() asm("_ZN15CTaskSimpleDead10CreateTaskEv"); // CTaskSimpleDead::CreateTask()
void* Ext_CTaskSimpleDieInCar_CreateTask() asm("_ZN19CTaskSimpleDieInCar10CreateTaskEv"); // CTaskSimpleDieInCar::CreateTask()
void* Ext_CTaskSimpleDrownInCar_CtorC1(void*) asm("_ZN21CTaskSimpleDrownInCarC1Ev"); // CTaskSimpleDrownInCar::CTaskSimpleDrownInCar()
void* Ext_CTaskSimpleDrown_CtorC1(void*) asm("_ZN16CTaskSimpleDrownC1Ev"); // CTaskSimpleDrown::CTaskSimpleDrown()
void* Ext_CTaskSimpleDuckToggle_CtorC1(void*, int64) asm("_ZN21CTaskSimpleDuckToggleC1Ei"); // CTaskSimpleDuckToggle::CTaskSimpleDuckToggle(int)
void* Ext_CTaskSimpleDuckWhileShotsWhizzing_CtorC1(void*, int64) asm("_ZN33CTaskSimpleDuckWhileShotsWhizzingC1Et"); // CTaskSimpleDuckWhileShotsWhizzing::CTaskSimpleDuckWhileShotsWhizzing(unsigned short)
void* Ext_CTaskSimpleDuck_CreateTask() asm("_ZN15CTaskSimpleDuck10CreateTaskEv"); // CTaskSimpleDuck::CreateTask()
void* Ext_CTaskSimpleEvasiveDive_CtorC1(void*, const void*) asm("_ZN22CTaskSimpleEvasiveDiveC1EP8CVehicle"); // CTaskSimpleEvasiveDive::CTaskSimpleEvasiveDive(CVehicle*)
void* Ext_CTaskSimpleEvasiveStep_CreateTask() asm("_ZN22CTaskSimpleEvasiveStep10CreateTaskEv"); // CTaskSimpleEvasiveStep::CreateTask()
void* Ext_CTaskSimpleFacial_CreateTask() asm("_ZN17CTaskSimpleFacial10CreateTaskEv"); // CTaskSimpleFacial::CreateTask()
void* Ext_CTaskSimpleGangDriveBy_CreateTask() asm("_ZN22CTaskSimpleGangDriveBy10CreateTaskEv"); // CTaskSimpleGangDriveBy::CreateTask()
void* Ext_CTaskSimpleGetUp_CtorC1(void*) asm("_ZN16CTaskSimpleGetUpC1Ev"); // CTaskSimpleGetUp::CTaskSimpleGetUp()
void* Ext_CTaskSimpleGiveCPR_CreateTask() asm("_ZN18CTaskSimpleGiveCPR10CreateTaskEv"); // CTaskSimpleGiveCPR::CreateTask()
void* Ext_CTaskSimpleGunControl_CreateTask() asm("_ZN21CTaskSimpleGunControl10CreateTaskEv"); // CTaskSimpleGunControl::CreateTask()
void* Ext_CTaskSimpleHitHead_CtorC1(void*) asm("_ZN18CTaskSimpleHitHeadC1Ev"); // CTaskSimpleHitHead::CTaskSimpleHitHead()
void* Ext_CTaskSimpleHurtPedWithCar_CreateTask() asm("_ZN25CTaskSimpleHurtPedWithCar10CreateTaskEv"); // CTaskSimpleHurtPedWithCar::CreateTask()
void* Ext_CTaskSimpleInAir_CreateTask() asm("_ZN16CTaskSimpleInAir10CreateTaskEv"); // CTaskSimpleInAir::CreateTask()
void* Ext_CTaskSimpleJetPack_CreateTask() asm("_ZN18CTaskSimpleJetPack10CreateTaskEv"); // CTaskSimpleJetPack::CreateTask()
void* Ext_CTaskSimpleJump_CtorC1(void*, int64) asm("_ZN15CTaskSimpleJumpC1Eb"); // CTaskSimpleJump::CTaskSimpleJump(bool)
void* Ext_CTaskSimpleKillPedWithCar_CreateTask() asm("_ZN25CTaskSimpleKillPedWithCar10CreateTaskEv"); // CTaskSimpleKillPedWithCar::CreateTask()
void* Ext_CTaskSimpleLand_CtorC1(void*, int64) asm("_ZN15CTaskSimpleLandC1E11AnimationId"); // CTaskSimpleLand::CTaskSimpleLand(AnimationId)
void* Ext_CTaskSimplePlayHandSignalAnim_CreateTask() asm("_ZN29CTaskSimplePlayHandSignalAnim10CreateTaskEv"); // CTaskSimplePlayHandSignalAnim::CreateTask()
void* Ext_CTaskSimplePlayerOnFire_CtorC1(void*) asm("_ZN23CTaskSimplePlayerOnFireC1Ev"); // CTaskSimplePlayerOnFire::CTaskSimplePlayerOnFire()
void* Ext_CTaskSimpleRunAnim_CtorC2(void*, int64, int64, int64, const char*, int64, float) asm("_ZN18CTaskSimpleRunAnimC2E12AssocGroupId11AnimationIdfiPKcb"); // CTaskSimpleRunAnim::CTaskSimpleRunAnim(AssocGroupId, AnimationId, float, int, char const*, bool)
void* Ext_CTaskSimpleRunNamedAnim_CreateTask() asm("_ZN23CTaskSimpleRunNamedAnim10CreateTaskEv"); // CTaskSimpleRunNamedAnim::CreateTask()
void* Ext_CTaskSimpleRunTimedAnim_CtorC2(void*, int64, int64, int64, int64, const char*, int64, float, float) asm("_ZN23CTaskSimpleRunTimedAnimC2E12AssocGroupId11AnimationIdffiiPKcb"); // CTaskSimpleRunTimedAnim::CTaskSimpleRunTimedAnim(AssocGroupId, AnimationId, float, float, int, int, char const*, bool)
void* Ext_CTaskSimpleSay_CreateTask() asm("_ZN14CTaskSimpleSay10CreateTaskEv"); // CTaskSimpleSay::CreateTask()
void* Ext_CTaskSimpleSetKindaStayInSamePlace_CtorC1(void*, int64) asm("_ZN34CTaskSimpleSetKindaStayInSamePlaceC1Eb"); // CTaskSimpleSetKindaStayInSamePlace::CTaskSimpleSetKindaStayInSamePlace(bool)
void* Ext_CTaskSimpleSetStayInSamePlace_CtorC1(void*, int64) asm("_ZN29CTaskSimpleSetStayInSamePlaceC1Eb"); // CTaskSimpleSetStayInSamePlace::CTaskSimpleSetStayInSamePlace(bool)
void* Ext_CTaskSimpleShakeFist_CtorC1(void*) asm("_ZN20CTaskSimpleShakeFistC1Ev"); // CTaskSimpleShakeFist::CTaskSimpleShakeFist()
void* Ext_CTaskSimpleSitDown_CtorC1(void*, int64) asm("_ZN18CTaskSimpleSitDownC1Eh"); // CTaskSimpleSitDown::CTaskSimpleSitDown(unsigned char)
void* Ext_CTaskSimpleSitIdle_CreateTask() asm("_ZN18CTaskSimpleSitIdle10CreateTaskEv"); // CTaskSimpleSitIdle::CreateTask()
void* Ext_CTaskSimpleStandStill_CtorC1(void*, int64, int64, int64, float) asm("_ZN21CTaskSimpleStandStillC1Eibbf"); // CTaskSimpleStandStill::CTaskSimpleStandStill(int, bool, bool, float)
void* Ext_CTaskSimpleStandStill_CtorC2(void*, int64, int64, int64, float) asm("_ZN21CTaskSimpleStandStillC2Eibbf"); // CTaskSimpleStandStill::CTaskSimpleStandStill(int, bool, bool, float)
extern int32 Ext_CTaskSimpleStandStill__ms_iStandStillTime asm("_ZN21CTaskSimpleStandStill18ms_iStandStillTimeE"); // CTaskSimpleStandStill::ms_iStandStillTime
void* Ext_CTaskSimpleStandUp_CtorC1(void*, int64) asm("_ZN18CTaskSimpleStandUpC1Eh"); // CTaskSimpleStandUp::CTaskSimpleStandUp(unsigned char)
void* Ext_CTaskSimpleSwim_CreateTask() asm("_ZN15CTaskSimpleSwim10CreateTaskEv"); // CTaskSimpleSwim::CreateTask()
void* Ext_CTaskSimpleTired_CtorC1(void*, int64) asm("_ZN16CTaskSimpleTiredC1Ei"); // CTaskSimpleTired::CTaskSimpleTired(int)
void* Ext_CTaskSimpleTogglePedThreatScanner_CreateTask() asm("_ZN33CTaskSimpleTogglePedThreatScanner10CreateTaskEv"); // CTaskSimpleTogglePedThreatScanner::CreateTask()
void* Ext_CTaskSimpleTriggerLookAt_CreateTask() asm("_ZN24CTaskSimpleTriggerLookAt10CreateTaskEv"); // CTaskSimpleTriggerLookAt::CreateTask()
void* Ext_CTaskSimpleTurn180_CtorC1(void*) asm("_ZN18CTaskSimpleTurn180C1Ev"); // CTaskSimpleTurn180::CTaskSimpleTurn180()
void* Ext_CTaskSimpleUseGun_CreateTask() asm("_ZN17CTaskSimpleUseGun10CreateTaskEv"); // CTaskSimpleUseGun::CreateTask()
void* Ext_CTaskSimpleWaitForBus_CtorC1(void*) asm("_ZN21CTaskSimpleWaitForBusC1Ev"); // CTaskSimpleWaitForBus::CTaskSimpleWaitForBus()
void* Ext_CTaskSimpleWaitForPizza_CtorC1(void*) asm("_ZN23CTaskSimpleWaitForPizzaC1Ev"); // CTaskSimpleWaitForPizza::CTaskSimpleWaitForPizza()
void* Ext_CTaskSimpleWaitUntilAreaCodesMatch_CtorC1(void*, const void*) asm("_ZN34CTaskSimpleWaitUntilAreaCodesMatchC1EP4CPed"); // CTaskSimpleWaitUntilAreaCodesMatch::CTaskSimpleWaitUntilAreaCodesMatch(CPed*)
void* Ext_CTaskSimpleWaitUntilLeaderAreaCodesMatch_CreateTask() asm("_ZN40CTaskSimpleWaitUntilLeaderAreaCodesMatch10CreateTaskEv"); // CTaskSimpleWaitUntilLeaderAreaCodesMatch::CreateTask()
void* Ext_CTaskSimple_CtorC2(void*) asm("_ZN11CTaskSimpleC2Ev"); // CTaskSimple::CTaskSimple()
void Ext_LoadData(void*, int64) asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi"); // CGenericGameStorage::_LoadDataFromWorkBuffer(void*, int)
void Ext_SaveData(void*, int64) asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi"); // CGenericGameStorage::_SaveDataToWorkBuffer(void*, int)
extern void* loadingPed asm("loadingPed"); // loadingPed
extern void* missionScript asm("missionScript"); // missionScript

} // namespace task_ext
using namespace task_ext;

namespace {

// Raw buffer/object field access (offsets TERAMATI).
int32 Buf32(const char* buf, int offset) {
    int32 value;
    std::memcpy(&value, buf + offset, sizeof(value));
    return value;
}
int32 Buf16(const char* buf, int offset) {
    uint16 value;
    std::memcpy(&value, buf + offset, sizeof(value));
    return value;
}
int32 Buf8(const char* buf, int offset) {
    return static_cast<uint8>(buf[offset]);
}
void Store64(void* obj, int offset, uint64 value) {
    std::memcpy(static_cast<char*>(obj) + offset, &value,
                sizeof(value));
}
void Store32(void* obj, int offset, int32 value) {
    std::memcpy(static_cast<char*>(obj) + offset, &value,
                sizeof(value));
}
void Store16(void* obj, int offset, uint16 value) {
    std::memcpy(static_cast<char*>(obj) + offset, &value,
                sizeof(value));
}
void SetVTable(void* obj, const char* vtable) {
    const void* addressPoint = vtable + 0x10;
    std::memcpy(obj, &addressPoint, sizeof(addressPoint));
}

// Fenced payload read: discard a 2-byte fence first when
// UseDataFence is set, then read size bytes into dst. The
// fence read always targets fenceBuf (the payload buffer in
// every case except type 513, TERAMATI).
void LoadFenced(char* fenceBuf, char* dst, int32 size) {
    const uint8 fence = UseDataFence;
    if (fence) {
        UseDataFence = 0;
        Ext_LoadData(fenceBuf, 2);
        UseDataFence = fence;
    }
    Ext_LoadData(dst, size);
}

} // namespace

// C2 0x5D7334: vptr = _ZTV5CTask + 0x10, m_pParent = nullptr.
// No C1 symbol exists in the locked build (TERAMATI, nm);
// clang emits only C2 for this abstract base, matching it.
CTask::CTask() : m_pParent(nullptr) {}

// D1/D2 0x5D7348 (empty); D0 0x5D734C is the pure-virtual
// deleting-destructor trap the compiler emits for this.
CTask::~CTask() = default;

// 0x5D7414 — inlined CPool::New on ms_pTaskPool (stride 0xA8).
void* CTask::operator new(std::size_t /*size*/) noexcept {
    CTaskPool* pool = CPools::ms_pTaskPool;
    bool wrapped = false;
    for (;;) {
        int32 index = pool->m_nFreeIndex + 1;
        pool->m_nFreeIndex = index;
        if (index == pool->m_nSize) {
            pool->m_nFreeIndex = 0;
            if (wrapped)
                return nullptr;
            index = 0;
            wrapped = true;
        }
        const int8 flag = static_cast<int8>(pool->m_aFlags[index]);
        if (flag < 0) { // bit 7 set: free slot
            pool->m_aFlags[index] = static_cast<uint8>(flag & 0x7F);
            const int32 freeIndex = pool->m_nFreeIndex;
            const uint8 taken = pool->m_aFlags[freeIndex];
            pool->m_aFlags[freeIndex] = static_cast<uint8>(
                (taken & 0x80) | ((taken + 1) & 0x7F));
            return reinterpret_cast<char*>(pool->m_aStorage) +
                   freeIndex * 0xA8;
        }
    }
}

// 0x5D7498 — inlined CPool::Delete. The index sequence is the
// locked build's exactly: ((ptr - storage) >> 3) multiplied
// by 0xCF3CF3CF3CF3CF3D (the modular inverse of 21 = 0xA8/8),
// low 32 bits taken as the index. For a valid slot start this
// is the slot index; anything else wraps through the same
// arithmetic (quirk TERAMATI, no checks).
void CTask::operator delete(void* ptr) {
    CTaskPool* pool = CPools::ms_pTaskPool;
    const int64 diff = reinterpret_cast<char*>(ptr) -
                       reinterpret_cast<char*>(pool->m_aStorage);
    const uint64 scaled =
        static_cast<uint64>(diff >> 3) * 0xCF3CF3CF3CF3CF3DULL;
    const int32 index = static_cast<int32>(scaled);
    pool->m_aFlags[index] |= 0x80;
    if (pool->m_nFreeIndex > index)
        pool->m_nFreeIndex = index;
}

// 0x5D7350
bool CTask::IsTaskPtr(void* ptr) {
    CTaskPool* pool = CPools::ms_pTaskPool;
    const char* storage =
        reinterpret_cast<const char*>(pool->m_aStorage);
    for (int32 index = pool->m_nSize - 1; index >= 0; --index) {
        if (static_cast<int8>(pool->m_aFlags[index]) < 0)
            continue; // free slot
        const int64 offset = static_cast<int64>(index) * 0xA8;
        if (-reinterpret_cast<int64>(storage) == offset)
            continue; // slot address would be nullptr (quirk)
        if (static_cast<const char*>(ptr) - storage == offset)
            return true;
    }
    return false;
}

// 0x5D73C4 — 900 / 926 are the go-to task type ids; the second
// GetTaskType call only happens when the first is not 900.
bool CTask::IsGoToTask(const CTask* task) {
    if (task->GetTaskType() == 900)
        return true;
    return task->GetTaskType() == 926;
}

// 0x3CCF34 — empty (weak symbol in the locked build).
__attribute__((weak)) void CTask::StopTimer(const CEvent* /*event*/) {}

// 0x582960
void CTask::Serialize() {
    const int32 type = GetTaskType();
    const uint8 fence = UseDataFence;
    if (fence) {
        const int32 count = currentSaveFenceCount;
        const uint16 value =
            static_cast<uint16>(count + DataFence);
        UseDataFence = 0;
        currentSaveFenceCount = count + 1;
        void* buffer = std::malloc(2);
        std::memcpy(buffer, &value, sizeof(value));
        Ext_SaveData(buffer, 2);
        std::free(buffer);
        UseDataFence = fence;
    }
    void* buffer = std::malloc(4);
    std::memcpy(buffer, &type, sizeof(type));
    Ext_SaveData(buffer, 4);
    std::free(buffer);
}

// 0x577A3C — type ids and per-type construction TERAMATI from
// the jump table at 0x75B108 (ids 100..1604) plus the 1800 /
// 1801 comparisons before it. The payload buffer is the stack
// slot at sp+8 in the locked build; type 513 reads its int at
// buf-4 and zeroes the 12-byte vector at buf before the ctor.
CTask* CTask::CreateTask() {
    alignas(8) char storage[24];
    char* buf = storage + 8;
    int32 type;
    {
        const uint8 fence = UseDataFence;
        if (fence) {
            UseDataFence = 0;
            Ext_LoadData(buf, 2);
            UseDataFence = fence;
        }
        Ext_LoadData(&type, 4);
    }
    CTask* result = nullptr;
    void* entity = nullptr;
    int32 pedRef = 0;
    switch (type) {
    case 100: {
        result = static_cast<CTask*>(Ext_CTaskComplexMedicTreatInjuredPed_CreateTask());
        return result;
    }
    case 101: {
        result = static_cast<CTask*>(Ext_CTaskComplexTreatAccident_CreateTask());
        return result;
    }
    case 102: {
        result = static_cast<CTask*>(Ext_CTaskSimpleGiveCPR_CreateTask());
        return result;
    }
    case 110: {
        LoadFenced(buf,buf,12);
        result = static_cast<CTask*>(CTask::operator new(40));
        Ext_CTaskComplexExtinguishFireOnFoot_CtorC1(result, buf);
        return result;
    }
    case 202: {
        LoadFenced(buf,buf,4);
        result = static_cast<CTask*>(CTask::operator new(32));
        Ext_CTaskSimple_CtorC2(result);
        Store16(result,0x18,0);
        Store64(result,0x10,0);
        Store32(result,0x1c,Buf32(buf,0));
        SetVTable(result,ExtVTable_CTaskSimplePause);
        return result;
    }
    case 203: {
        result = static_cast<CTask*>(CTask::operator new(40));
        Ext_CTaskSimpleStandStill_CtorC1(result, Ext_CTaskSimpleStandStill__ms_iStandStillTime, 0, 0, 8.00000000f);
        return result;
    }
    case 204: {
        LoadFenced(buf,buf,1);
        result = static_cast<CTask*>(CTask::operator new(24));
        Ext_CTaskSimpleSetStayInSamePlace_CtorC1(result, Buf8(buf,0));
        return result;
    }
    case 205: {
        result = static_cast<CTask*>(CTask::operator new(32));
        Ext_CTaskSimpleGetUp_CtorC1(result);
        return result;
    }
    case 207: {
        result = static_cast<CTask*>(CTask::operator new(24));
        Ext_CTaskComplexGetUpAndStandStill_CtorC1(result);
        return result;
    }
    case 208: {
        result = static_cast<CTask*>(Ext_CTaskComplexFallAndGetUp_CreateTask());
        return result;
    }
    case 209: {
        result = static_cast<CTask*>(Ext_CTaskComplexFallAndStayDown_CreateTask());
        return result;
    }
    case 210: {
        LoadFenced(buf,buf,1);
        result = static_cast<CTask*>(CTask::operator new(64));
        Ext_CTaskSimpleJump_CtorC1(result, Buf8(buf,0));
        return result;
    }
    case 211: {
        LoadFenced(buf,buf,4);
        result = static_cast<CTask*>(CTask::operator new(32));
        Ext_CTaskComplexJump_CtorC1(result, Buf32(buf,0));
        return result;
    }
    case 213: {
        result = static_cast<CTask*>(CTask::operator new(64));
        Ext_CTaskSimpleDrown_CtorC1(result);
        return result;
    }
    case 214: {
        result = static_cast<CTask*>(Ext_CTaskSimpleDieInCar_CreateTask());
        return result;
    }
    case 215: {
        LoadFenced(buf,buf,4);
        result = static_cast<CTask*>(CTask::operator new(40));
        Ext_CTaskComplexDieInCar_CtorC1(result, Buf32(buf,0));
        return result;
    }
    case 216: {
        result = static_cast<CTask*>(CTask::operator new(16));
        Ext_CTaskSimpleDrownInCar_CtorC1(result);
        return result;
    }
    case 217: {
        result = static_cast<CTask*>(Ext_CTaskComplexDie_CreateTask());
        return result;
    }
    case 218: {
        result = static_cast<CTask*>(Ext_CTaskSimpleDead_CreateTask());
        return result;
    }
    case 219: {
        LoadFenced(buf,buf,4);
        result = static_cast<CTask*>(CTask::operator new(40));
        Ext_CTaskSimpleTired_CtorC1(result, Buf32(buf,0));
        return result;
    }
    case 220: {
        LoadFenced(buf,buf,1);
        result = static_cast<CTask*>(CTask::operator new(32));
        Ext_CTaskSimpleSitDown_CtorC1(result, Buf8(buf,0));
        return result;
    }
    case 221: {
        result = static_cast<CTask*>(Ext_CTaskSimpleSitIdle_CreateTask());
        return result;
    }
    case 222: {
        LoadFenced(buf,buf,1);
        result = static_cast<CTask*>(CTask::operator new(32));
        Ext_CTaskSimpleStandUp_CtorC1(result, Buf8(buf,0));
        return result;
    }
    case 223: {
        result = static_cast<CTask*>(Ext_CTaskComplexSitDownThenIdleThenStandUp_CreateTask());
        return result;
    }
    case 224: {
        result = static_cast<CTask*>(CTask::operator new(40));
        Ext_CTaskComplexObserveTrafficLights_CtorC1(result);
        return result;
    }
    case 225: {
        result = static_cast<CTask*>(Ext_CTaskComplexObserveTrafficLightsAndAchieveHeading_CreateTask());
        return result;
    }
    case 227: {
        result = static_cast<CTask*>(Ext_CTaskComplexCrossRoadLookAndAchieveHeading_CreateTask());
        return result;
    }
    case 228: {
        result = static_cast<CTask*>(CTask::operator new(32));
        Ext_CTaskSimpleTurn180_CtorC1(result);
        return result;
    }
    case 229: {
        result = static_cast<CTask*>(CTask::operator new(48));
        Ext_CTaskSimpleRunAnim_CtorC2(result, 0, 13, 229, "HailTaxi", 0, 4.00000000f);
        SetVTable(result,ExtVTable_CTaskSimpleHailTaxi);
        return result;
    }
    case 230: {
        LoadFenced(buf,buf,4);
        result = static_cast<CTask*>(CTask::operator new(32));
        Ext_CTaskComplexHitResponse_CtorC1(result, Buf32(buf,0));
        return result;
    }
    case 231: {
        LoadFenced(buf,buf,4);
        result = static_cast<CTask*>(CTask::operator new(32));
        Ext_CTaskComplexHitByGunResponse_CtorC1(result, Buf32(buf,0));
        return result;
    }
    case 236: {
        result = static_cast<CTask*>(CTask::operator new(24));
        Ext_CTaskComplexWaitForDryWeather_CtorC1(result);
        return result;
    }
    case 237: {
        result = static_cast<CTask*>(CTask::operator new(32));
        Ext_CTaskComplexWaitForBus_CtorC1(result);
        return result;
    }
    case 238: {
        result = static_cast<CTask*>(CTask::operator new(24));
        Ext_CTaskSimpleWaitForBus_CtorC1(result);
        return result;
    }
    case 239: {
        result = static_cast<CTask*>(CTask::operator new(32));
        Ext_CTaskSimpleWaitForPizza_CtorC1(result);
        return result;
    }
    case 240: {
        result = static_cast<CTask*>(Ext_CTaskComplexInAirAndLand_CreateTask());
        return result;
    }
    case 241: {
        result = static_cast<CTask*>(Ext_CTaskSimpleInAir_CreateTask());
        return result;
    }
    case 242: {
        LoadFenced(buf,buf,4);
        result = static_cast<CTask*>(CTask::operator new(32));
        Ext_CTaskSimpleLand_CtorC1(result, Buf32(buf,0));
        return result;
    }
    case 243: {
        result = static_cast<CTask*>(Ext_CTaskComplexBeInGroup_CreateTask());
        return result;
    }
    case 250: {
        result = static_cast<CTask*>(CTask::operator new(24));
        Ext_CTaskComplexOnFire_CtorC1(result);
        return result;
    }
    case 254: {
        result = static_cast<CTask*>(Ext_CTaskSimpleClimb_CreateTask());
        return result;
    }
    case 255: {
        result = static_cast<CTask*>(CTask::operator new(32));
        Ext_CTaskSimplePlayerOnFire_CtorC1(result);
        return result;
    }
    case 258: {
        result = static_cast<CTask*>(CTask::operator new(32));
        Ext_CTaskComplexUseClosestFreeScriptedAttractor_CtorC1(result, 0);
        return result;
    }
    case 261: {
        result = static_cast<CTask*>(CTask::operator new(32));
        Ext_CTaskComplexUseClosestFreeScriptedAttractor_CtorC2(result, 0);
        SetVTable(result,ExtVTable_CTaskComplexUseClosestFreeScriptedAttractorRun);
        Store32(result,0x18,6);
        return result;
    }
    case 262: {
        result = static_cast<CTask*>(CTask::operator new(32));
        Ext_CTaskComplexUseClosestFreeScriptedAttractor_CtorC2(result, 0);
        SetVTable(result,ExtVTable_CTaskComplexUseClosestFreeScriptedAttractorSprint);
        Store32(result,0x18,7);
        return result;
    }
    case 263: {
        result = static_cast<CTask*>(Ext_CTaskSimpleChoking_CreateTask());
        return result;
    }
    case 268: {
        result = static_cast<CTask*>(CTask::operator new(24));
        Ext_CTaskComplexInWater_CtorC1(result);
        return result;
    }
    case 269: {
        result = static_cast<CTask*>(Ext_CTaskSimpleTriggerLookAt_CreateTask());
        return result;
    }
    case 270: {
        result = static_cast<CTask*>(CTask::operator new(16));
        Ext_CTaskSimpleClearLookAt_CtorC1(result);
        return result;
    }
    case 271: {
        LoadFenced(buf,buf,4);
        result = static_cast<CTask*>(CTask::operator new(24));
        Ext_CTaskSimple_CtorC2(result);
        Store32(result,0x10,Buf32(buf,0));
        SetVTable(result,ExtVTable_CTaskSimpleSetCharDecisionMaker);
        return result;
    }
    case 274: {
        result = static_cast<CTask*>(CTask::operator new(24));
        Ext_CTaskComplex_CtorC2(result);
        SetVTable(result,ExtVTable_CTaskComplexBeStill);
        return result;
    }
    case 275: {
        result = static_cast<CTask*>(Ext_CTaskComplexUseSequence_CreateTask());
        return result;
    }
    case 276: {
        LoadFenced(buf,buf,1);
        result = static_cast<CTask*>(CTask::operator new(24));
        Ext_CTaskSimpleSetKindaStayInSamePlace_CtorC1(result, Buf8(buf,0));
        return result;
    }
    case 277: {
        result = static_cast<CTask*>(Ext_CTaskComplexFallToDeath_CreateTask());
        return result;
    }
    case 278: {
        result = static_cast<CTask*>(Ext_CTaskSimpleWaitUntilLeaderAreaCodesMatch_CreateTask());
        return result;
    }
    case 279: {
        LoadFenced(buf,buf,4);
        result = static_cast<CTask*>(CTask::operator new(64));
        Ext_CTaskSimpleRunTimedAnim_CtorC2(result, 0, 13, Buf32(buf,0), 279, "HailTaxiAndPause", 0, 4.00000000f, -4.00000000f);
        SetVTable(result,ExtVTable_CTaskSimpleHailTaxiAndPause);
        return result;
    }
    case 301: {
        result = static_cast<CTask*>(Ext_CTaskSimpleSay_CreateTask());
        return result;
    }
    case 302: {
        result = static_cast<CTask*>(CTask::operator new(32));
        Ext_CTaskSimpleShakeFist_CtorC1(result);
        return result;
    }
    case 303: {
        result = static_cast<CTask*>(Ext_CTaskSimpleFacial_CreateTask());
        return result;
    }
    case 305: {
        result = static_cast<CTask*>(CTask::operator new(48));
        Ext_CTaskComplexFacial_CtorC1(result);
        return result;
    }
    case 310: {
        result = static_cast<CTask*>(Ext_CTaskComplexGoPickUpEntity_CreateTask());
        return result;
    }
    case 311: {
        LoadFenced(buf,buf,2);
        result = static_cast<CTask*>(CTask::operator new(56));
        Ext_CTaskSimpleDuckWhileShotsWhizzing_CtorC1(result, Buf16(buf,0));
        return result;
    }
    case 401: {
        result = static_cast<CTask*>(Ext_CTaskSimpleRunNamedAnim_CreateTask());
        return result;
    }
    case 403: {
        result = static_cast<CTask*>(CTask::operator new(48));
        Ext_CTaskSimpleRunAnim_CtorC2(result, 0, 34, 403, "HitFromBack", 0, 4.00000000f);
        SetVTable(result,ExtVTable_CTaskSimpleHitFromBack);
        return result;
    }
    case 404: {
        result = static_cast<CTask*>(CTask::operator new(48));
        Ext_CTaskSimpleRunAnim_CtorC2(result, 0, 32, 404, "HitFromFront", 0, 4.00000000f);
        SetVTable(result,ExtVTable_CTaskSimpleHitFromFront);
        return result;
    }
    case 405: {
        result = static_cast<CTask*>(CTask::operator new(48));
        Ext_CTaskSimpleRunAnim_CtorC2(result, 0, 33, 405, "HitFromLeft", 0, 4.00000000f);
        SetVTable(result,ExtVTable_CTaskSimpleHitFromLeft);
        return result;
    }
    case 406: {
        result = static_cast<CTask*>(CTask::operator new(48));
        Ext_CTaskSimpleRunAnim_CtorC2(result, 0, 35, 406, "HitFromRight", 0, 4.00000000f);
        SetVTable(result,ExtVTable_CTaskSimpleHitFromRight);
        return result;
    }
    case 407: {
        result = static_cast<CTask*>(CTask::operator new(48));
        Ext_CTaskSimpleRunAnim_CtorC2(result, 0, 30, 407, "HitByGunFromRear", 0, 4.00000000f);
        SetVTable(result,ExtVTable_CTaskSimpleHitByGunFromRear);
        return result;
    }
    case 408: {
        result = static_cast<CTask*>(CTask::operator new(48));
        Ext_CTaskSimpleRunAnim_CtorC2(result, 0, 28, 408, "HitByGunFromFront", 0, 4.00000000f);
        SetVTable(result,ExtVTable_CTaskSimpleHitByGunFromFront);
        return result;
    }
    case 409: {
        result = static_cast<CTask*>(CTask::operator new(48));
        Ext_CTaskSimpleRunAnim_CtorC2(result, 0, 29, 409, "HitByGunFromLeft", 0, 4.00000000f);
        SetVTable(result,ExtVTable_CTaskSimpleHitByGunFromLeft);
        return result;
    }
    case 410: {
        result = static_cast<CTask*>(CTask::operator new(48));
        Ext_CTaskSimpleRunAnim_CtorC2(result, 0, 31, 410, "HitByGunFromRight", 0, 4.00000000f);
        SetVTable(result,ExtVTable_CTaskSimpleHitByGunFromRight);
        return result;
    }
    case 411: {
        result = static_cast<CTask*>(CTask::operator new(48));
        Ext_CTaskSimpleRunAnim_CtorC2(result, 0, 38, 411, "HitWall", 0, 4.00000000f);
        SetVTable(result,ExtVTable_CTaskSimpleHitWall);
        return result;
    }
    case 412: {
        result = static_cast<CTask*>(CTask::operator new(48));
        Ext_CTaskSimpleRunAnim_CtorC2(result, 0, 143, 412, "Cower", 0, 4.00000000f);
        SetVTable(result,ExtVTable_CTaskSimpleCower);
        return result;
    }
    case 413: {
        LoadFenced(buf,buf,4);
        result = static_cast<CTask*>(CTask::operator new(64));
        Ext_CTaskSimpleRunTimedAnim_CtorC2(result, 0, 142, Buf32(buf,0), 413, "HandsUp", 0, 4.00000000f, -4.00000000f);
        SetVTable(result,ExtVTable_CTaskSimpleHandsUp);
        return result;
    }
    case 414: {
        result = static_cast<CTask*>(CTask::operator new(48));
        Ext_CTaskSimpleRunAnim_CtorC2(result, 0, 40, 414, "HitFromBehind", 0, 4.00000000f);
        SetVTable(result,ExtVTable_CTaskSimpleHitFromBehind);
        return result;
    }
    case 415: {
        result = static_cast<CTask*>(Ext_CTaskSimpleDuck_CreateTask());
        return result;
    }
    case 416: {
        LoadFenced(buf,buf,4);
        result = static_cast<CTask*>(CTask::operator new(64));
        Ext_CTaskSimpleRunTimedAnim_CtorC2(result, 0, 12, Buf32(buf,0), 416, "Chat", 0, 4.00000000f, -4.00000000f);
        SetVTable(result,ExtVTable_CTaskSimpleChat);
        return result;
    }
    case 419: {
        LoadFenced(buf,buf,4);
        result = static_cast<CTask*>(CTask::operator new(64));
        Ext_CTaskSimpleRunTimedAnim_CtorC2(result, 0, 48, Buf32(buf,0), 419, "Detonate", 0, 4.00000000f, -4.00000000f);
        SetVTable(result,ExtVTable_CTaskSimpleDetonate);
        return result;
    }
    case 420: {
        result = static_cast<CTask*>(CTask::operator new(48));
        Ext_CTaskSimpleRunAnim_CtorC2(result, 0, 151, 420, "UseAtm", 0, 4.00000000f);
        SetVTable(result,ExtVTable_CTaskSimpleUseAtm);
        return result;
    }
    case 421: {
        result = static_cast<CTask*>(CTask::operator new(48));
        Ext_CTaskSimpleRunAnim_CtorC2(result, 0, 135, 421, "ScratchHead", 0, 4.00000000f);
        SetVTable(result,ExtVTable_CTaskSimpleScratchHead);
        return result;
    }
    case 422: {
        LoadFenced(buf,buf,4);
        result = static_cast<CTask*>(CTask::operator new(64));
        Ext_CTaskSimpleRunTimedAnim_CtorC2(result, 0, 9, Buf32(buf,0), 422, "LookAbout", 0, 4.00000000f, -4.00000000f);
        SetVTable(result,ExtVTable_CTaskSimpleLookAbout);
        return result;
    }
    case 423: {
        result = static_cast<CTask*>(CTask::operator new(48));
        Ext_CTaskSimpleRunAnim_CtorC2(result, 0, 152, 423, "Abseil", 0, 4.00000000f);
        SetVTable(result,ExtVTable_CTaskSimpleAbseil);
        return result;
    }
    case 425: {
        result = static_cast<CTask*>(Ext_CTaskSimplePlayHandSignalAnim_CreateTask());
        return result;
    }
    case 426: {
        result = static_cast<CTask*>(Ext_CTaskComplexPlayHandSignalAnim_CreateTask());
        return result;
    }
    case 500: {
        result = static_cast<CTask*>(CTask::operator new(32));
        Ext_CTaskSimpleHitHead_CtorC1(result);
        return result;
    }
    case 501: {
        result = static_cast<CTask*>(Ext_CTaskSimpleEvasiveStep_CreateTask());
        return result;
    }
    case 502: {
        result = static_cast<CTask*>(Ext_CTaskComplexEvasiveStep_CreateTask());
        return result;
    }
    case 503: {
        LoadFenced(buf,buf,4);
        entity = (Buf32(buf,0) == -1) ? nullptr : Ext_CPools_GetVehicle(Buf32(buf,0));
        result = static_cast<CTask*>(CTask::operator new(40));
        Ext_CTaskSimpleEvasiveDive_CtorC1(result, entity);
        return result;
    }
    case 504: {
        result = static_cast<CTask*>(Ext_CTaskComplexEvasiveDiveAndGetUp_CreateTask());
        return result;
    }
    case 505: {
        result = static_cast<CTask*>(Ext_CTaskComplexHitPedWithCar_CreateTask());
        return result;
    }
    case 506: {
        result = static_cast<CTask*>(Ext_CTaskSimpleKillPedWithCar_CreateTask());
        return result;
    }
    case 507: {
        result = static_cast<CTask*>(Ext_CTaskSimpleHurtPedWithCar_CreateTask());
        return result;
    }
    case 508: {
        result = static_cast<CTask*>(Ext_CTaskComplexWalkRoundCar_CreateTask());
        return result;
    }
    case 509: {
        result = static_cast<CTask*>(Ext_CTaskComplexWalkRoundBuildingAttempt_CreateTask());
        return result;
    }
    case 510: {
        result = static_cast<CTask*>(Ext_CTaskComplexWalkRoundObject_CreateTask());
        return result;
    }
    case 511: {
        result = static_cast<CTask*>(CTask::operator new(24));
        Ext_CTaskComplexMoveBackAndJump_CtorC1(result);
        return result;
    }
    case 512: {
        result = static_cast<CTask*>(Ext_CTaskComplexEvasiveCower_CreateTask());
        return result;
    }
    case 513: {
        LoadFenced(buf,(buf-4),4);
        result = static_cast<CTask*>(CTask::operator new(56));
        Store64(buf,0,0);
        Store32(buf,8,0);
        Ext_CTaskComplexEvasiveDiveAndGetUp_CtorC2(result, nullptr, Buf32(buf,-4), buf, 1);
        SetVTable(result,ExtVTable_CTaskComplexDiveFromAttachedEntityAndGetUp);
        return result;
    }
    case 514: {
        result = static_cast<CTask*>(Ext_CTaskComplexWalkRoundFire_CreateTask());
        return result;
    }
    case 515: {
        result = static_cast<CTask*>(CTask::operator new(24));
        Ext_CTaskComplexStuckInAir_CtorC1(result);
        return result;
    }
    case 600: {
        LoadFenced(buf,buf,4);
        entity = (Buf32(buf,0) == -1) ? nullptr : Ext_CPools_GetPed(Buf32(buf,0));
        result = static_cast<CTask*>(CTask::operator new(80));
        Ext_CTaskComplexInvestigateDeadPed_CtorC1(result, entity);
        return result;
    }
    case 601: {
        LoadFenced(buf,buf,4);
        entity = (Buf32(buf,0) == -1) ? nullptr : Ext_CPools_GetPed(Buf32(buf,0));
        result = static_cast<CTask*>(CTask::operator new(48));
        Ext_CTaskComplexReactToGunAimedAt_CtorC1(result, entity);
        return result;
    }
    case 602: {
        result = static_cast<CTask*>(Ext_CTaskComplexWaitForBackup_CreateTask());
        return result;
    }
    case 604: {
        result = static_cast<CTask*>(CTask::operator new(32));
        Ext_CTaskComplexExtinguishFires_CtorC1(result);
        return result;
    }
    case 700: {
        result = static_cast<CTask*>(Ext_CTaskComplexEnterCarAsPassenger_CreateTask());
        return result;
    }
    case 701: {
        LoadFenced(buf,buf,4);
        entity = (Buf32(buf,0) == -1) ? nullptr : Ext_CPools_GetVehicle(Buf32(buf,0));
        result = static_cast<CTask*>(CTask::operator new(112));
        Ext_CTaskComplexEnterCarAsDriver_CtorC1(result, entity);
        return result;
    }
    case 702: {
        LoadFenced(buf,buf,4);
        entity = (Buf32(buf,0) == -1) ? nullptr : Ext_CPools_GetVehicle(Buf32(buf,0));
        result = static_cast<CTask*>(CTask::operator new(56));
        Ext_CTaskComplexStealCar_CtorC1(result, entity);
        return result;
    }
    case 703: {
        result = static_cast<CTask*>(Ext_CTaskComplexDragPedFromCar_CreateTask());
        return result;
    }
    case 704: {
        result = static_cast<CTask*>(Ext_CTaskComplexLeaveCar_CreateTask());
        return result;
    }
    case 705: {
        result = static_cast<CTask*>(Ext_CTaskComplexLeaveCarAndDie_CreateTask());
        return result;
    }
    case 706: {
        result = static_cast<CTask*>(Ext_CTaskComplexLeaveCarAndFlee_CreateTask());
        return result;
    }
    case 707: {
        result = static_cast<CTask*>(Ext_CTaskComplexLeaveCarAndWander_CreateTask());
        return result;
    }
    case 708: {
        result = static_cast<CTask*>(Ext_CTaskComplexScreamInCarThenLeave_CreateTask());
        return result;
    }
    case 709: {
        LoadFenced(buf,buf,4);
        entity = (Buf32(buf,0) == -1) ? nullptr : Ext_CPools_GetVehicle(Buf32(buf,0));
        result = static_cast<CTask*>(CTask::operator new(120));
        Ext_CTaskSimpleCarDrive_CtorC1(result, entity, nullptr, 0);
        return result;
    }
    case 710: {
        result = static_cast<CTask*>(Ext_CTaskComplexDriveToPoint_CreateTask());
        return result;
    }
    case 711: {
        result = static_cast<CTask*>(Ext_CTaskComplexCarDriveWander_CreateTask());
        return result;
    }
    case 712: {
        result = static_cast<CTask*>(Ext_CTaskComplexEnterCarAsPassengerTimed_CreateTask());
        return result;
    }
    case 713: {
        LoadFenced(buf,buf,4);
        entity = (Buf32(buf,0) == -1) ? nullptr : Ext_CPools_GetVehicle(Buf32(buf,0));
        result = static_cast<CTask*>(CTask::operator new(56));
        Ext_CTaskComplexEnterCarAsDriverTimed_CtorC1(result, entity, Ext_CTaskComplexEnterCarAsDriverTimed__ms_iTime);
        Store32(result,0x24,Ext_CPedIntelligence__ms_iDesiredMoveState);
        Ext_CPedIntelligence__ms_iDesiredMoveState = 6;
        if (!loadingPed) return result;
        pedRef = Ext_CPools_GetPedRef(loadingPed);
        Ext_CRunningScript_GivePedScriptedTask(missionScript, pedRef, result, 1483);
        return nullptr;
    }
    case 714: {
        result = static_cast<CTask*>(Ext_CTaskComplexLeaveAnyCar_CreateTask());
        return result;
    }
    case 715: {
        LoadFenced(buf,buf,4);
        entity = (Buf32(buf,0) == -1) ? nullptr : Ext_CPools_GetVehicle(Buf32(buf,0));
        result = static_cast<CTask*>(CTask::operator new(32));
        Ext_CTaskComplexEnterBoatAsDriver_CtorC1(result, entity);
        return result;
    }
    case 716: {
        result = static_cast<CTask*>(Ext_CTaskComplexLeaveBoat_CreateTask());
        return result;
    }
    case 717: {
        result = static_cast<CTask*>(CTask::operator new(24));
        Ext_CTaskComplexEnterAnyCarAsDriver_CtorC1(result);
        return result;
    }
    case 718: {
        result = static_cast<CTask*>(Ext_CTaskComplexEnterCarAsPassengerWait_CreateTask());
        return result;
    }
    case 719: {
        result = static_cast<CTask*>(Ext_CTaskSimpleCarDriveTimed_CreateTask());
        return result;
    }
    case 720: {
        LoadFenced(buf,buf,4);
        entity = (Buf32(buf,0) == -1) ? nullptr : Ext_CPools_GetVehicle(Buf32(buf,0));
        result = static_cast<CTask*>(CTask::operator new(72));
        Ext_CTaskComplexShuffleSeats_CtorC1(result, entity);
        return result;
    }
    case 721: {
        result = static_cast<CTask*>(Ext_CTaskComplexDrivePointRoute_CreateTask());
        return result;
    }
    case 722: {
        LoadFenced(buf,buf,4);
        entity = (Buf32(buf,0) == -1) ? nullptr : Ext_CPools_GetVehicle(Buf32(buf,0));
        result = static_cast<CTask*>(CTask::operator new(112));
        Ext_CTaskComplexOpenDriverDoor_CtorC1(result, entity);
        return result;
    }
    case 723: {
        result = static_cast<CTask*>(Ext_CTaskSimpleCarSetTempAction_CreateTask());
        return result;
    }
    case 724: {
        result = static_cast<CTask*>(Ext_CTaskComplexCarDriveMission_CreateTask());
        return result;
    }
    case 725: {
        result = static_cast<CTask*>(Ext_CTaskComplexCarDrive_CreateTask());
        return result;
    }
    case 726: {
        result = static_cast<CTask*>(Ext_CTaskComplexCarDriveMissionFleeScene_CreateTask());
        return result;
    }
    case 728: {
        result = static_cast<CTask*>(Ext_CTaskComplexOpenPassengerDoor_CreateTask());
        return result;
    }
    case 729: {
        result = static_cast<CTask*>(Ext_CTaskComplexCarDriveMissionKillPed_CreateTask());
        return result;
    }
    case 730: {
        LoadFenced(buf,buf,4);
        entity = (Buf32(buf,0) == -1) ? nullptr : Ext_CPools_GetVehicle(Buf32(buf,0));
        result = static_cast<CTask*>(CTask::operator new(32));
        Ext_CTaskComplexLeaveCarAsPassengerWait_CtorC1(result, entity);
        return result;
    }
    case 800: {
        result = static_cast<CTask*>(Ext_CTaskComplexGoToCarDoorAndStandStill_CreateTask());
        return result;
    }
    case 901: {
        result = static_cast<CTask*>(Ext_CTaskComplexGoToPointShooting_CreateTask());
        return result;
    }
    case 902: {
        result = static_cast<CTask*>(Ext_CTaskSimpleAchieveHeading_CreateTask());
        return result;
    }
    case 903: {
        result = static_cast<CTask*>(Ext_CTaskComplexGoToPointAndStandStill_CreateTask());
        return result;
    }
    case 904: {
        result = static_cast<CTask*>(Ext_CTaskComplexGoToPointAndStandStillAndAchieveHeading_CreateTask());
        return result;
    }
    case 905: {
        result = static_cast<CTask*>(Ext_CTaskComplexFollowPointRoute_CreateTask());
        return result;
    }
    case 906: {
        result = static_cast<CTask*>(Ext_CTaskComplexFollowNodeRoute_CreateTask());
        return result;
    }
    case 907: {
        LoadFenced(buf, buf, 4);
        switch (Buf32(buf, 0)) {
        case 0: return static_cast<CTask*>(Ext_CTaskComplexSeekEntity_Calculator_CreateTask());
        case 1: return static_cast<CTask*>(Ext_CTaskComplexSeekEntity_Standard_CreateTask());
        case 2: return static_cast<CTask*>(Ext_CTaskComplexSeekEntity_RadiusAngleOffset_CreateTask());
        case 3: return static_cast<CTask*>(Ext_CTaskComplexSeekEntity_XYOffset_CreateTask());
        case 4: return static_cast<CTask*>(Ext_CTaskComplexSeekEntity_EntitySurface_CreateTask());
        case 5: return static_cast<CTask*>(Ext_CTaskComplexSeekEntity_VehicleId_CreateTask());
        case 6: return static_cast<CTask*>(Ext_CTaskComplexSeekEntity_Driving_CreateTask());
        case 7: return static_cast<CTask*>(Ext_CTaskComplexSeekEntity_FixedPos_CreateTask());
        default: return nullptr;
        }
    }
    case 911: {
        result = static_cast<CTask*>(Ext_CTaskComplexSmartFleeEntity_CreateTask());
        return result;
    }
    case 917: {
        result = static_cast<CTask*>(Ext_CTaskComplexAvoidOtherPedWhileWandering_CreateTask());
        return result;
    }
    case 918: {
        result = static_cast<CTask*>(Ext_CTaskComplexGoToPointAnyMeans_CreateTask());
        return result;
    }
    case 920: {
        result = static_cast<CTask*>(Ext_CTaskComplexTurnToFaceEntityOrCoord_CreateTask());
        return result;
    }
    case 924: {
        result = static_cast<CTask*>(Ext_CTaskComplexGoToPointAiming_CreateTask());
        return result;
    }
    case 927: {
        result = static_cast<CTask*>(Ext_CTaskComplexFleeAnyMeans_CreateTask());
        return result;
    }
    case 931: {
        result = static_cast<CTask*>(Ext_CTaskComplexFollowPatrolRoute_CreateTask());
        return result;
    }
    case 933: {
        result = static_cast<CTask*>(Ext_CTaskComplexSeekEntityAiming_CreateTask());
        return result;
    }
    case 1000: {
        result = static_cast<CTask*>(Ext_CTaskComplexKillPedOnFoot_CreateTask());
        return result;
    }
    case 1003: {
        result = static_cast<CTask*>(Ext_CTaskComplexDestroyCar_CreateTask());
        return result;
    }
    case 1017: {
        result = static_cast<CTask*>(Ext_CTaskSimpleUseGun_CreateTask());
        return result;
    }
    case 1020: {
        result = static_cast<CTask*>(Ext_CTaskSimpleGunControl_CreateTask());
        return result;
    }
    case 1022: {
        result = static_cast<CTask*>(Ext_CTaskSimpleGangDriveBy_CreateTask());
        return result;
    }
    case 1204: {
        result = static_cast<CTask*>(Ext_CTaskComplexPartnerChat_CreateTask());
        return result;
    }
    case 1219: {
        LoadFenced(buf,buf,1);
        result = static_cast<CTask*>(CTask::operator new(32));
        Ext_CTaskComplexGangJoinRespond_CtorC1(result, Buf8(buf,0));
        return result;
    }
    case 1301: {
        result = static_cast<CTask*>(Ext_CTaskSimpleTogglePedThreatScanner_CreateTask());
        return result;
    }
    case 1303: {
        result = static_cast<CTask*>(Ext_CTaskSimpleJetPack_CreateTask());
        return result;
    }
    case 1304: {
        result = static_cast<CTask*>(Ext_CTaskSimpleSwim_CreateTask());
        return result;
    }
    case 1306: {
        LoadFenced(buf,buf,4);
        result = static_cast<CTask*>(CTask::operator new(24));
        Ext_CTaskSimpleDuckToggle_CtorC1(result, Buf32(buf,0));
        return result;
    }
    case 1307: {
        LoadFenced(buf,buf,4);
        entity = (Buf32(buf,0) == -1) ? nullptr : Ext_CPools_GetPed(Buf32(buf,0));
        result = static_cast<CTask*>(CTask::operator new(48));
        Ext_CTaskSimpleWaitUntilAreaCodesMatch_CtorC1(result, entity);
        return result;
    }
    case 1308: {
        result = static_cast<CTask*>(CTask::operator new(40));
        Ext_CTaskSimpleStandStill_CtorC2(result, 0, 1, 0, 8.00000000f);
        SetVTable(result,ExtVTable_CTaskSimpleOnEscalator);
        return result;
    }
    case 1309: {
        LoadFenced(buf,buf,4);
        entity = (Buf32(buf,0) == -1) ? nullptr : Ext_CPools_GetPed(Buf32(buf,0));
        result = static_cast<CTask*>(CTask::operator new(64));
        Ext_CTaskComplexProstituteSolicit_CtorC1(result, entity);
        return result;
    }
    case 1600: {
        LoadFenced(buf,buf,4);
        result = static_cast<CTask*>(CTask::operator new(48));
        Ext_CTaskComplexUseMobilePhone_CtorC1(result, Buf32(buf,0));
        return result;
    }
    case 1604: {
        result = static_cast<CTask*>(CTask::operator new(24));
        Ext_CTaskComplexUseGoggles_CtorC1(result);
        return result;
    }
    case 1800: {
        LoadFenced(buf, buf, 8);
        result = static_cast<CTask*>(CTask::operator new(48));
        Ext_CTaskComplexUseScriptedBrain_CtorC1(result, buf);
        return result;
    }
    case 1801: {
        result = static_cast<CTask*>(CTask::operator new(16));
        Ext_CTaskSimple_CtorC2(result);
        SetVTable(result, ExtVTable_CTaskSimpleFinishBrain);
        return result;
    }
    default:
        return nullptr;
    }
}
