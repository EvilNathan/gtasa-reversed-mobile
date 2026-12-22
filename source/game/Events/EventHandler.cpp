#include "EventHandler.h"

#include <cmath>
#include <cstdlib>
#include <cstring>

// CEventHandler/CEventHandlerHistory reversed from the locked arm64
// libGTASA.so (SHA-256 12527bfd...), disassembly 0x4500D0..0x45A3AC.
// Status: reversed, NOT yet verified on device.
//
// Conventions (TERAMATI):
//  - Response tasks are owned by the handler until SetEventResponseTask
//    hands them to the task manager; ComputeEventResponseTask first
//    zeroes the five response slots WITHOUT deleting (ResetResponse
//    inlined) — ownership/leak quirk preserved.
//  - Many Compute* functions ignore their active/simplest parameters;
//    at the dispatch tail calls LTO even leaves them unset. They are
//    passed properly here, which is behaviour-identical where unused.
//  - Tasks with no out-of-line ctor symbol (CTaskSimpleSay/Pause/
//    HandsUp/Cower, CTaskComplexLeaveAnyCar, the CarDriveMission
//    FleeScene/KillPed and UseClosestFreeScriptedAttractor Run/Sprint
//    variants, DiveFromAttachedEntityAndGetUp, OnEscalator,
//    SeekEntity<Standard>) are built exactly as the original inlines
//    them: CTask::operator new + base ctor + vtable/field writes.
//  - Editable-response events carry m_iTaskType at +0xE; 200 means
//    "no response" in the functions that check it.

namespace ext {

struct Vec3 {
    float x, y, z;
};

// ---- External globals (original addresses in comments) ----
extern uint32 g_TimerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE"); // 0xBDC558
extern float g_TimerStep asm("_ZN6CTimer12ms_fTimeStepE");          // 0xBDC580
extern char g_ikChainMan[] asm("g_ikChainMan");                     // 0xC98340
extern char g_InterestingEvents[] asm("g_InterestingEvents");       // 0xC8C180
extern char g_fx[] asm("g_fx");
extern char g_TheCamera[] asm("TheCamera");
extern uint8 g_PlayerInFocus asm("_ZN6CWorld13PlayerInFocusE");
extern char g_Players[] asm("_ZN6CWorld7PlayersE");                 // stride 0x1D8
extern char g_PedGroups[] asm("_ZN10CPedGroups9ms_groupsE");
extern void* g_ModelInfoPtrs[] asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
extern char g_MobileSettings[] asm("_ZN14MobileSettings8settingsE");
extern char g_TaskSequences[] asm("_ZN14CTaskSequences15ms_taskSequenceE");

extern float g_SmartFleeSafeDist asm("_ZN27CTaskComplexSmartFleeEntity16ms_fSafeDistanceE");
extern int32 g_SmartFleeTime asm("_ZN27CTaskComplexSmartFleeEntity12ms_iFleeTimeE");
extern int32 g_SmartFleeCheckPeriod asm("_ZN27CTaskComplexSmartFleeEntity24ms_iEntityPosCheckPeriodE");
extern float g_SmartFleeThreshold asm("_ZN27CTaskComplexSmartFleeEntity28ms_fEntityPosChangeThresholdE");
extern float g_FleeSafeDist asm("_ZN22CTaskComplexFleeEntity16ms_fSafeDistanceE");
extern int32 g_FleeTime asm("_ZN22CTaskComplexFleeEntity12ms_iFleeTimeE");
extern int32 g_FleeCheckPeriod asm("_ZN22CTaskComplexFleeEntity24ms_iEntityPosCheckPeriodE");
extern float g_FleeThreshold asm("_ZN22CTaskComplexFleeEntity28ms_fEntityPosChangeThresholdE");
extern float g_SmartFleePointSafeDist asm("_ZN26CTaskComplexSmartFleePoint16ms_fSafeDistanceE");
extern int32 g_SmartFleePointTime asm("_ZN26CTaskComplexSmartFleePoint12ms_iFleeTimeE");
extern float g_FleePointSafeDist asm("_ZN21CTaskComplexFleePoint16ms_fSafeDistanceE");
extern int32 g_FleePointTime asm("_ZN21CTaskComplexFleePoint12ms_iFleeTimeE");
extern int32 g_FleeAnyShootTime asm("_ZN24CTaskComplexFleeAnyMeans13ms_iShootTimeE");
extern int32 g_FleeAnyShootRecover asm("_ZN24CTaskComplexFleeAnyMeans20ms_iShootRecoverTimeE");
extern float g_FleeAnyStealCarDist asm("_ZN24CTaskComplexFleeAnyMeans16ms_fStealCarDistE");
extern float g_HeadingTolerance asm("_ZN25CTaskSimpleAchieveHeading20ms_fHeadingToleranceE");
extern float g_HeadingChangeRateFrac asm("_ZN25CTaskSimpleAchieveHeading25ms_fHeadingChangeRateFracE");
extern float g_FollowTargetRadius asm("_ZN28CTaskComplexFollowPointRoute16ms_fTargetRadiusE");
extern float g_FollowSlowDownDist asm("_ZN28CTaskComplexFollowPointRoute20ms_fSlowDownDistanceE");
extern float g_PedBrushKnockdown asm("_ZN25CEventPedCollisionWithPed21ms_fPedBrushKnockdownE");
extern float g_GangFollowerStopDist asm("_ZN24CTaskComplexGangFollower25ms_fDistFromLeaderCanStopE");
extern uint8 g_GangFollowerUseClimbing asm("_ZN24CTaskComplexGangFollower15ms_nUseClimbingE");
extern float g_VehCollDamageSpeed asm("_ZN22CEventVehicleCollision24ms_fDamageThresholdSpeedE");
extern float g_VehCollMaxPlayerImpulse asm("_ZN22CEventVehicleCollision20ms_fMaxPlayerImpulseE");
extern float g_BuildingNormalZ asm("_ZN34CBuildingPotentialCollisionScanner20ms_fNormalZThresholdE");
extern float g_ClimbMinStretch asm("_ZN16CTaskSimpleClimb21ms_fMinForStretchGrabE");
extern float g_VehThreatMultiplier asm("_ZN33CVehiclePotentialCollisionScanner27ms_fVehicleThreatMultiplierE");
extern float g_VehMinAvoidScaredSpeed asm("_ZN33CVehiclePotentialCollisionScanner23ms_fMinAvoidScaredSpeedE");
extern float g_VehMinAvoidSpeed asm("_ZN33CVehiclePotentialCollisionScanner17ms_fMinAvoidSpeedE");

extern char g_VtblSay[] asm("_ZTV14CTaskSimpleSay");
extern char g_VtblPause[] asm("_ZTV16CTaskSimplePause");
extern char g_VtblHandsUp[] asm("_ZTV18CTaskSimpleHandsUp");
extern char g_VtblCower[] asm("_ZTV16CTaskSimpleCower");
extern char g_VtblLeaveAnyCar[] asm("_ZTV23CTaskComplexLeaveAnyCar");
extern char g_VtblFleeScene[] asm("_ZTV36CTaskComplexCarDriveMissionFleeScene");
extern char g_VtblKillPedMission[] asm("_ZTV34CTaskComplexCarDriveMissionKillPed");
extern char g_VtblAttractorRun[] asm("_ZTV46CTaskComplexUseClosestFreeScriptedAttractorRun");
extern char g_VtblAttractorSprint[] asm("_ZTV49CTaskComplexUseClosestFreeScriptedAttractorSprint");
extern char g_VtblDiveAttached[] asm("_ZTV42CTaskComplexDiveFromAttachedEntityAndGetUp");
extern char g_VtblOnEscalator[] asm("_ZTV22CTaskSimpleOnEscalator");
extern char g_VtblSeekEntity[] asm("_ZTV22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorStandardE");
extern char g_VtblSeekCalc[] asm("_ZTV32CEntitySeekPosCalculatorStandard");
extern char g_VtblLeaderExited[] asm("_ZTV29CEventLeaderExitedCarAsDriver");
extern char g_VtblFxInfoForce[] asm("_ZTV13FxInfoForce_c");

// ---- External functions (asm-labelled, original mangled names) ----
void* CTask__operator_new(uint64) asm("_ZN5CTasknwEm"); // CTask::operator new(unsigned long)
void* CPed__IsPlayer(void*) asm("_ZNK4CPed8IsPlayerEv"); // CPed::IsPlayer() const
void* CWeapon__IsTypeMelee(void*) asm("_ZNK7CWeapon11IsTypeMeleeEv"); // CWeapon::IsTypeMelee() const
void* CTaskComplexSmartFleeEntity__CTaskComplexSmartFleeEntity(void*, void*, bool, float, int32, int32, float) asm("_ZN27CTaskComplexSmartFleeEntityC1EP7CEntitybfiif"); // CTaskComplexSmartFleeEntity::CTaskComplexSmartFleeEntity(CEntity*, bool, float, int, int, float)
void* IKChainManager_c__LookAt(void*, char*, void*, void*, int32, int32, void*, uint8, float, int32, int32, uint8) asm("_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3dhfiih"); // IKChainManager_c::LookAt(char*, CPed*, CEntity*, int, int, RwV3d*, unsigned char, float, int, int, unsigned char)
void* CTaskComplexSequence__AddTask(void*, void*) asm("_ZN20CTaskComplexSequence7AddTaskEP5CTask"); // CTaskComplexSequence::AddTask(CTask*)
void* CTaskSimple__CTaskSimple(void*) asm("_ZN11CTaskSimpleC2Ev"); // CTaskSimple::CTaskSimple()
void* CTaskComplexKillPedOnFoot__CTaskComplexKillPedOnFoot(void*, void*, int32, uint32, uint32, uint32, int32) asm("_ZN25CTaskComplexKillPedOnFootC1EP4CPedijjji"); // CTaskComplexKillPedOnFoot::CTaskComplexKillPedOnFoot(CPed*, int, unsigned int, unsigned int, unsigned int, int)
void* CTask__IsGoToTask(void*) asm("_ZN5CTask10IsGoToTaskEPKS_"); // CTask::IsGoToTask(CTask const*)
void* CPedIntelligence__FindTaskByType(void*, int32) asm("_ZNK16CPedIntelligence14FindTaskByTypeEi"); // CPedIntelligence::FindTaskByType(int) const
void* CTaskComplexCarDriveMission__CTaskComplexCarDriveMission(void*, void*, void*, int32, int32, float) asm("_ZN27CTaskComplexCarDriveMissionC2EP8CVehicleP7CEntityiif"); // CTaskComplexCarDriveMission::CTaskComplexCarDriveMission(CVehicle*, CEntity*, int, int, float)
void* CVehicle__IsDriver(void*, void*) asm("_ZNK8CVehicle8IsDriverEPK4CPed"); // CVehicle::IsDriver(CPed const*) const
void* CTaskComplexUseClosestFreeScriptedAttractor__CTaskComplexUseClosestFreeScriptedAttractor(void*, bool) asm("_ZN43CTaskComplexUseClosestFreeScriptedAttractorC2Eb"); // CTaskComplexUseClosestFreeScriptedAttractor::CTaskComplexUseClosestFreeScriptedAttractor(bool)
void* FindPlayerPed(int32) asm("_Z13FindPlayerPedi"); // FindPlayerPed(int)
void* CTaskManager__GetActiveTask(void*) asm("_ZNK12CTaskManager13GetActiveTaskEv"); // CTaskManager::GetActiveTask() const
void* CTaskComplexSequence__CTaskComplexSequence(void*) asm("_ZN20CTaskComplexSequenceC1Ev"); // CTaskComplexSequence::CTaskComplexSequence()
void* CTaskComplexKillCriminal__CTaskComplexKillCriminal(void*, void*, bool) asm("_ZN24CTaskComplexKillCriminalC1EP4CPedb"); // CTaskComplexKillCriminal::CTaskComplexKillCriminal(CPed*, bool)
void* CTaskSimpleDuck__CTaskSimpleDuck(void*, uint8, uint16, int16) asm("_ZN15CTaskSimpleDuckC1Ehts"); // CTaskSimpleDuck::CTaskSimpleDuck(unsigned char, unsigned short, short)
void* CTaskComplexLeaveCar__CTaskComplexLeaveCar(void*, void*, int32, int32, bool, bool) asm("_ZN20CTaskComplexLeaveCarC1EP8CVehicleiibb"); // CTaskComplexLeaveCar::CTaskComplexLeaveCar(CVehicle*, int, int, bool, bool)
void* CTaskManager__GetTaskSecondary(void*, int32) asm("_ZNK12CTaskManager16GetTaskSecondaryEi"); // CTaskManager::GetTaskSecondary(int) const
void* CTaskSimpleShakeFist__CTaskSimpleShakeFist(void*) asm("_ZN20CTaskSimpleShakeFistC1Ev"); // CTaskSimpleShakeFist::CTaskSimpleShakeFist()
void* CTaskManager__FindActiveTaskByType(void*, int32) asm("_ZNK12CTaskManager20FindActiveTaskByTypeEi"); // CTaskManager::FindActiveTaskByType(int) const
float CGeneral__GetRadianAngleBetweenPoints(float, float, float, float) asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff"); // CGeneral::GetRadianAngleBetweenPoints(float, float, float, float)
float CGeneral__LimitRadianAngle(float) asm("_ZN8CGeneral16LimitRadianAngleEf"); // CGeneral::LimitRadianAngle(float)
void* CPedIntelligence__GetTaskDuck(void*, bool) asm("_ZNK16CPedIntelligence11GetTaskDuckEb"); // CPedIntelligence::GetTaskDuck(bool) const
void* CInterestingEvents__Add(void*, int32, void*) asm("_ZN18CInterestingEvents3AddENS_5ETypeEP7CEntity"); // CInterestingEvents::Add(CInterestingEvents::EType, CEntity*)
void* CPed__Say(void*, uint16, uint32, float, uint8, uint8, uint8) asm("_ZN4CPed3SayEtjfhhh"); // CPed::Say(unsigned short, unsigned int, float, unsigned char, unsigned char, unsigned char)
void* CTaskComplexFleeEntity__CTaskComplexFleeEntity(void*, void*, bool, float, int32, int32, float) asm("_ZN22CTaskComplexFleeEntityC1EP7CEntitybfiif"); // CTaskComplexFleeEntity::CTaskComplexFleeEntity(CEntity*, bool, float, int, int, float)
void* CTaskComplexWalkRoundObject__CTaskComplexWalkRoundObject(void*, int32, const Vec3*, void*) asm("_ZN27CTaskComplexWalkRoundObjectC1EiRK7CVectorP7CEntity"); // CTaskComplexWalkRoundObject::CTaskComplexWalkRoundObject(int, CVector const&, CEntity*)
void* CTaskComplex__CTaskComplex(void*) asm("_ZN12CTaskComplexC2Ev"); // CTaskComplex::CTaskComplex()
void* CTaskComplexStealCar__CTaskComplexStealCar(void*, void*) asm("_ZN20CTaskComplexStealCarC1EP8CVehicle"); // CTaskComplexStealCar::CTaskComplexStealCar(CVehicle*)
void* CPedGroups__GetPedsGroup(void*) asm("_ZN10CPedGroups12GetPedsGroupEPK4CPed"); // CPedGroups::GetPedsGroup(CPed const*)
void* CPedGeometryAnalyser__ComputeEntityHitSide(void*, void*) asm("_ZN20CPedGeometryAnalyser20ComputeEntityHitSideERK4CPedR7CEntity"); // CPedGeometryAnalyser::ComputeEntityHitSide(CPed const&, CEntity&)
void* CTaskSimpleAchieveHeading__CTaskSimpleAchieveHeading(void*, float, float, float) asm("_ZN25CTaskSimpleAchieveHeadingC1Efff"); // CTaskSimpleAchieveHeading::CTaskSimpleAchieveHeading(float, float, float)
void* CTaskComplexDie__CTaskComplexDie(void*, int32, int32, int32, float, float, bool, bool, int32, bool) asm("_ZN15CTaskComplexDieC1E11eWeaponType12AssocGroupId11AnimationIdffbbib"); // CTaskComplexDie::CTaskComplexDie(eWeaponType, AssocGroupId, AnimationId, float, float, bool, bool, int, bool)
void* CTaskComplexUseClosestFreeScriptedAttractor__CTaskComplexUseClosestFreeScriptedAttractor_2(void*, bool) asm("_ZN43CTaskComplexUseClosestFreeScriptedAttractorC1Eb"); // CTaskComplexUseClosestFreeScriptedAttractor::CTaskComplexUseClosestFreeScriptedAttractor(bool)
void* CTaskComplexEvasiveDiveAndGetUp__CTaskComplexEvasiveDiveAndGetUp(void*, void*, int32, const Vec3*, bool) asm("_ZN31CTaskComplexEvasiveDiveAndGetUpC2EP8CVehicleiRK7CVectorb"); // CTaskComplexEvasiveDiveAndGetUp::CTaskComplexEvasiveDiveAndGetUp(CVehicle*, int, CVector const&, bool)
void* CTaskComplexInvestigateDisturbance__CTaskComplexInvestigateDisturbance(void*, const Vec3*, void*) asm("_ZN34CTaskComplexInvestigateDisturbanceC1ERK7CVectorP7CEntity"); // CTaskComplexInvestigateDisturbance::CTaskComplexInvestigateDisturbance(CVector const&, CEntity*)
void* CTaskComplexEvasiveStep__CTaskComplexEvasiveStep(void*, void*, const Vec3*) asm("_ZN23CTaskComplexEvasiveStepC1EP7CEntityRK7CVector"); // CTaskComplexEvasiveStep::CTaskComplexEvasiveStep(CEntity*, CVector const&)
void* CPlayerPed__AnnoyPlayerPed(void*, bool) asm("_ZN10CPlayerPed14AnnoyPlayerPedEb"); // CPlayerPed::AnnoyPlayerPed(bool)
void* CTaskComplexEnterCarAsPassenger__CTaskComplexEnterCarAsPassenger(void*, void*, int32, bool) asm("_ZN31CTaskComplexEnterCarAsPassengerC1EP8CVehicleib"); // CTaskComplexEnterCarAsPassenger::CTaskComplexEnterCarAsPassenger(CVehicle*, int, bool)
void* CTaskComplexKillPedOnFootStealth__CTaskComplexKillPedOnFootStealth(void*, void*) asm("_ZN32CTaskComplexKillPedOnFootStealthC1EP4CPed"); // CTaskComplexKillPedOnFootStealth::CTaskComplexKillPedOnFootStealth(CPed*)
void* CTaskComplexFleeAnyMeans__CTaskComplexFleeAnyMeans(void*, void*, bool, float, int32, int32, int32, float, int32, float) asm("_ZN24CTaskComplexFleeAnyMeansC1EP7CEntitybfiiifif"); // CTaskComplexFleeAnyMeans::CTaskComplexFleeAnyMeans(CEntity*, bool, float, int, int, int, float, int, float)
void* CTaskManager__SetTaskSecondary(void*, void*, int32) asm("_ZN12CTaskManager16SetTaskSecondaryEP5CTaski"); // CTaskManager::SetTaskSecondary(CTask*, int)
void* CPed__GetWeaponSlot(void*, int32) asm("_ZN4CPed13GetWeaponSlotE11eWeaponType"); // CPed::GetWeaponSlot(eWeaponType)
void* CPedGroupMembership__GetLeader(void*) asm("_ZNK19CPedGroupMembership9GetLeaderEv"); // CPedGroupMembership::GetLeader() const
void* CPedGeometryAnalyser__ComputeRouteRoundEntityBoundingBox(void*, void*, const Vec3*, void*, int32) asm("_ZN20CPedGeometryAnalyser34ComputeRouteRoundEntityBoundingBoxERK4CPedR7CEntityRK7CVectorR11CPointRoutei"); // CPedGeometryAnalyser::ComputeRouteRoundEntityBoundingBox(CPed const&, CEntity&, CVector const&, CPointRoute&, int)
void* CTaskComplexFollowPointRoute__CTaskComplexFollowPointRoute(void*, int32, void*, int32, float, float, bool, bool, bool) asm("_ZN28CTaskComplexFollowPointRouteC1EiRK11CPointRouteiffbbb"); // CTaskComplexFollowPointRoute::CTaskComplexFollowPointRoute(int, CPointRoute const&, int, float, float, bool, bool, bool)
void* CTaskComplexHitResponse__CTaskComplexHitResponse(void*, int32) asm("_ZN23CTaskComplexHitResponseC1Ei"); // CTaskComplexHitResponse::CTaskComplexHitResponse(int)
void* CTaskComplexFallAndGetUp__CTaskComplexFallAndGetUp(void*, int32, int32) asm("_ZN24CTaskComplexFallAndGetUpC1Eii"); // CTaskComplexFallAndGetUp::CTaskComplexFallAndGetUp(int, int)
void* IKChainManager_c__IsLooking(void*, void*) asm("_ZN16IKChainManager_c9IsLookingEP4CPed"); // IKChainManager_c::IsLooking(CPed*)
void* CTaskComplexFallAndGetUp__CTaskComplexFallAndGetUp_2(void*, int32, int32, int32) asm("_ZN24CTaskComplexFallAndGetUpC1E11AnimationId12AssocGroupIdi"); // CTaskComplexFallAndGetUp::CTaskComplexFallAndGetUp(AnimationId, AssocGroupId, int)
void* CEventGroup__Add(void*, void*, bool) asm("_ZN11CEventGroup3AddER6CEventb"); // CEventGroup::Add(CEvent&, bool)
void* CTaskSimpleRunTimedAnim__CTaskSimpleRunTimedAnim(void*, int32, int32, float, float, int32, int32, const char*, bool) asm("_ZN23CTaskSimpleRunTimedAnimC2E12AssocGroupId11AnimationIdffiiPKcb"); // CTaskSimpleRunTimedAnim::CTaskSimpleRunTimedAnim(AssocGroupId, AnimationId, float, float, int, int, char const*, bool)
void* CTaskComplexLeaveCarAndFlee__CTaskComplexLeaveCarAndFlee(void*, void*, const Vec3*, int32, int32, bool) asm("_ZN27CTaskComplexLeaveCarAndFleeC1EP8CVehicleRK7CVectoriib"); // CTaskComplexLeaveCarAndFlee::CTaskComplexLeaveCarAndFlee(CVehicle*, CVector const&, int, int, bool)
void* CPedIntelligence__AddTaskPhysResponse(void*, void*, bool) asm("_ZN16CPedIntelligence19AddTaskPhysResponseEP5CTaskb"); // CPedIntelligence::AddTaskPhysResponse(CTask*, bool)
void* CPedIntelligence__AddTaskEventResponseTemp(void*, void*, bool) asm("_ZN16CPedIntelligence24AddTaskEventResponseTempEP5CTaskb"); // CPedIntelligence::AddTaskEventResponseTemp(CTask*, bool)
void* CEventGroup__Remove(void*, void*) asm("_ZN11CEventGroup6RemoveEP6CEvent"); // CEventGroup::Remove(CEvent*)
void* CEventGroup__RemoveInvalidEvents(void*, bool) asm("_ZN11CEventGroup19RemoveInvalidEventsEb"); // CEventGroup::RemoveInvalidEvents(bool)
void* CTaskManager__GetSimplestActiveTask(void*) asm("_ZNK12CTaskManager21GetSimplestActiveTaskEv"); // CTaskManager::GetSimplestActiveTask() const
void* GetPedAttractorManager() asm("_Z22GetPedAttractorManagerv"); // GetPedAttractorManager()
void* CPedAttractorManager__HasEmptySlot(void*, void*, void*) asm("_ZNK20CPedAttractorManager12HasEmptySlotEPK9C2dEffectPK7CEntity"); // CPedAttractorManager::HasEmptySlot(C2dEffect const*, CEntity const*) const
void* CTaskComplexUseEffect__CTaskComplexUseEffect(void*, void*, void*) asm("_ZN21CTaskComplexUseEffectC1EP9C2dEffectP7CEntity"); // CTaskComplexUseEffect::CTaskComplexUseEffect(C2dEffect*, CEntity*)
void* CEventObjectCollision__IsHeadOnCollision(void*, void*) asm("_ZNK21CEventObjectCollision17IsHeadOnCollisionERK4CPed"); // CEventObjectCollision::IsHeadOnCollision(CPed const&) const
void* CTaskSimpleDead__CTaskSimpleDead(void*, int32, bool) asm("_ZN15CTaskSimpleDeadC1Eib"); // CTaskSimpleDead::CTaskSimpleDead(int, bool)
void* CTaskGangHasslePed__CTaskGangHasslePed(void*, void*, int32, int32, int32) asm("_ZN18CTaskGangHasslePedC1EP4CPediii"); // CTaskGangHasslePed::CTaskGangHasslePed(CPed*, int, int, int)
void* CTaskSimpleStandStill__CTaskSimpleStandStill(void*, int32, bool, bool, float) asm("_ZN21CTaskSimpleStandStillC1Eibbf"); // CTaskSimpleStandStill::CTaskSimpleStandStill(int, bool, bool, float)
void* CEntity__RegisterReference(void*, void*) asm("_ZN7CEntity17RegisterReferenceEPPS_"); // CEntity::RegisterReference(CEntity**)
void* CTaskComplexInAirAndLand__CTaskComplexInAirAndLand(void*, bool, bool) asm("_ZN24CTaskComplexInAirAndLandC1Ebb"); // CTaskComplexInAirAndLand::CTaskComplexInAirAndLand(bool, bool)
void* CTaskSimplePlayerOnFire__CTaskSimplePlayerOnFire(void*) asm("_ZN23CTaskSimplePlayerOnFireC1Ev"); // CTaskSimplePlayerOnFire::CTaskSimplePlayerOnFire()
void* CTaskComplexExtinguishFires__CTaskComplexExtinguishFires(void*) asm("_ZN27CTaskComplexExtinguishFiresC1Ev"); // CTaskComplexExtinguishFires::CTaskComplexExtinguishFires()
void* CTaskComplexInWater__CTaskComplexInWater(void*) asm("_ZN19CTaskComplexInWaterC1Ev"); // CTaskComplexInWater::CTaskComplexInWater()
void* CTaskSimpleWaitUntilAreaCodesMatch__CTaskSimpleWaitUntilAreaCodesMatch(void*, void*) asm("_ZN34CTaskSimpleWaitUntilAreaCodesMatchC1EP4CPed"); // CTaskSimpleWaitUntilAreaCodesMatch::CTaskSimpleWaitUntilAreaCodesMatch(CPed*)
void* CTaskComplexPolicePursuit__CTaskComplexPolicePursuit(void*) asm("_ZN25CTaskComplexPolicePursuitC1Ev"); // CTaskComplexPolicePursuit::CTaskComplexPolicePursuit()
void* CTaskSimpleStandStill__CTaskSimpleStandStill_2(void*, int32, bool, bool, float) asm("_ZN21CTaskSimpleStandStillC2Eibbf"); // CTaskSimpleStandStill::CTaskSimpleStandStill(int, bool, bool, float)
void* CTaskInteriorUseInfo__CTaskInteriorUseInfo(void*, void*, void*, int32, uint8) asm("_ZN20CTaskInteriorUseInfoC1EP14InteriorInfo_tP10Interior_cih"); // CTaskInteriorUseInfo::CTaskInteriorUseInfo(InteriorInfo_t*, Interior_c*, int, unsigned char)
void* CTaskComplexSignalAtPed__CTaskComplexSignalAtPed(void*, void*, int32, uint8) asm("_ZN23CTaskComplexSignalAtPedC1EP4CPedih"); // CTaskComplexSignalAtPed::CTaskComplexSignalAtPed(CPed*, int, unsigned char)
void* CTaskComplexPassObject__CTaskComplexPassObject(void*, void*, uint8) asm("_ZN22CTaskComplexPassObjectC1EP4CPedh"); // CTaskComplexPassObject::CTaskComplexPassObject(CPed*, unsigned char)
void* CTaskComplexGangJoinRespond__CTaskComplexGangJoinRespond(void*, uint8) asm("_ZN27CTaskComplexGangJoinRespondC1Eh"); // CTaskComplexGangJoinRespond::CTaskComplexGangJoinRespond(unsigned char)
void* CTaskComplexOnFire__CTaskComplexOnFire(void*) asm("_ZN18CTaskComplexOnFireC1Ev"); // CTaskComplexOnFire::CTaskComplexOnFire()
void* CTaskComplexPartnerChat__CTaskComplexPartnerChat(void*, char*, void*, uint8, float, int32, uint8, uint8, Vec3) asm("_ZN23CTaskComplexPartnerChatC1EPcP4CPedhfihh7CVector"); // CTaskComplexPartnerChat::CTaskComplexPartnerChat(char*, CPed*, unsigned char, float, int, unsigned char, unsigned char, CVector)
void* CPedIntelligence__IsPedGoingForCarDoor(void*) asm("_ZN16CPedIntelligence20IsPedGoingForCarDoorEv"); // CPedIntelligence::IsPedGoingForCarDoor()
void* CTaskComplexWalkRoundCar__CTaskComplexWalkRoundCar(void*, int32, const Vec3*, void*, bool, int32) asm("_ZN24CTaskComplexWalkRoundCarC1EiRK7CVectorPK8CVehiclebi"); // CTaskComplexWalkRoundCar::CTaskComplexWalkRoundCar(int, CVector const&, CVehicle const*, bool, int)
void* CTaskComplexHitPedWithCar__CTaskComplexHitPedWithCar(void*, void*, float) asm("_ZN25CTaskComplexHitPedWithCarC1EP8CVehiclef"); // CTaskComplexHitPedWithCar::CTaskComplexHitPedWithCar(CVehicle*, float)
void* CTaskComplexJump__CTaskComplexJump(void*, int32) asm("_ZN16CTaskComplexJumpC1Ei"); // CTaskComplexJump::CTaskComplexJump(int)
void* CPedIntelligence__GetMoveStateFromGoToTask(void*) asm("_ZNK16CPedIntelligence24GetMoveStateFromGoToTaskEv"); // CPedIntelligence::GetMoveStateFromGoToTask() const
void* CVector__Normalise(void*) asm("_ZN7CVector9NormaliseEv"); // CVector::Normalise()
void* CPedGeometryAnalyser__CanPedJumpObstacle(void*, void*, const Vec3*, const Vec3*) asm("_ZN20CPedGeometryAnalyser18CanPedJumpObstacleERK4CPedRK7CEntityRK7CVectorS8_"); // CPedGeometryAnalyser::CanPedJumpObstacle(CPed const&, CEntity const&, CVector const&, CVector const&)
void* CTaskComplexEnterCarAsDriver__CTaskComplexEnterCarAsDriver(void*, void*) asm("_ZN28CTaskComplexEnterCarAsDriverC1EP8CVehicle"); // CTaskComplexEnterCarAsDriver::CTaskComplexEnterCarAsDriver(CVehicle*)
void* CTaskComplexDestroyCar__CTaskComplexDestroyCar(void*, void*, uint32, uint32, uint32) asm("_ZN22CTaskComplexDestroyCarC1EP8CVehiclejjj"); // CTaskComplexDestroyCar::CTaskComplexDestroyCar(CVehicle*, unsigned int, unsigned int, unsigned int)
void* CTaskComplexDragPedFromCar__CTaskComplexDragPedFromCar(void*, void*, int32) asm("_ZN26CTaskComplexDragPedFromCarC1EP4CPedi"); // CTaskComplexDragPedFromCar::CTaskComplexDragPedFromCar(CPed*, int)
void* CEventDamage__IsSameEventForAI(void*, void*) asm("_ZN12CEventDamage16IsSameEventForAIEPS_"); // CEventDamage::IsSameEventForAI(CEventDamage*)
void* CPed__SetPedState(void*, int32) asm("_ZN4CPed11SetPedStateE9ePedState"); // CPed::SetPedState(ePedState)
void* CPedIntelligence__GetTaskUseGun(void*) asm("_ZNK16CPedIntelligence13GetTaskUseGunEv"); // CPedIntelligence::GetTaskUseGun() const
void* CTaskComplexLeaveCarAndWander__CTaskComplexLeaveCarAndWander(void*, void*, int32, int32, bool) asm("_ZN29CTaskComplexLeaveCarAndWanderC1EP8CVehicleiib"); // CTaskComplexLeaveCarAndWander::CTaskComplexLeaveCarAndWander(CVehicle*, int, int, bool)
void* CTheScripts__IsPlayerOnAMission() asm("_ZN11CTheScripts18IsPlayerOnAMissionEv"); // CTheScripts::IsPlayerOnAMission()
void CEventKnockOffBike___CEventKnockOffBike(void*) asm("_ZN18CEventKnockOffBikeD1Ev"); // CEventKnockOffBike::~CEventKnockOffBike()
void* CPedGroupMembership__IsLeader(void*, void*) asm("_ZNK19CPedGroupMembership8IsLeaderEPK4CPed"); // CPedGroupMembership::IsLeader(CPed const*) const
void* CTaskSimpleRunAnim__CTaskSimpleRunAnim(void*, int32, int32, float, int32, const char*, bool) asm("_ZN18CTaskSimpleRunAnimC2E12AssocGroupId11AnimationIdfiPKcb"); // CTaskSimpleRunAnim::CTaskSimpleRunAnim(AssocGroupId, AnimationId, float, int, char const*, bool)
void* CTaskManager__ClearTaskEventResponse(void*) asm("_ZN12CTaskManager22ClearTaskEventResponseEv"); // CTaskManager::ClearTaskEventResponse()
void* CPedScriptedTaskRecord__GetRecordAssociatedWithEvent(void*) asm("_ZN22CPedScriptedTaskRecord28GetRecordAssociatedWithEventEP19CEventScriptCommand"); // CPedScriptedTaskRecord::GetRecordAssociatedWithEvent(CEventScriptCommand*)
void* CTaskComplexUseSequence__CTaskComplexUseSequence(void*, int32) asm("_ZN23CTaskComplexUseSequenceC1Ei"); // CTaskComplexUseSequence::CTaskComplexUseSequence(int)
void* CWeaponInfo__GetWeaponInfo(int32, int8) asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea"); // CWeaponInfo::GetWeaponInfo(eWeaponType, signed char)
void* CTaskComplexRoadRage__CTaskComplexRoadRage(void*, void*) asm("_ZN20CTaskComplexRoadRageC1EP4CPed"); // CTaskComplexRoadRage::CTaskComplexRoadRage(CPed*)
void* CTaskComplexSmartFleePoint__CTaskComplexSmartFleePoint(void*, const Vec3*, bool, float, int32) asm("_ZN26CTaskComplexSmartFleePointC1ERK7CVectorbfi"); // CTaskComplexSmartFleePoint::CTaskComplexSmartFleePoint(CVector const&, bool, float, int)
void* CPedIntelligence__AddTaskEventResponseNonTemp(void*, void*, bool) asm("_ZN16CPedIntelligence27AddTaskEventResponseNonTempEP5CTaskb"); // CPedIntelligence::AddTaskEventResponseNonTemp(CTask*, bool)
void* CEventGroup__GetHighestPriorityEvent(void*) asm("_ZNK11CEventGroup23GetHighestPriorityEventEv"); // CEventGroup::GetHighestPriorityEvent() const
void* CEventGroup__TickEvents(void*) asm("_ZN11CEventGroup10TickEventsEv"); // CEventGroup::TickEvents()
void* CEventGroup__Reorganise(void*) asm("_ZN11CEventGroup10ReorganiseEv"); // CEventGroup::Reorganise()
void* CTaskManager__StopTimers(void*, void*) asm("_ZN12CTaskManager10StopTimersEPK6CEvent"); // CTaskManager::StopTimers(CEvent const*)
void* CTaskComplexStuckInAir__CTaskComplexStuckInAir(void*) asm("_ZN22CTaskComplexStuckInAirC1Ev"); // CTaskComplexStuckInAir::CTaskComplexStuckInAir()
void* CTaskComplexHitPedWithCar__ComputeEvasiveStepMoveDir(void*, void*) asm("_ZN25CTaskComplexHitPedWithCar25ComputeEvasiveStepMoveDirERK4CPedP8CVehicle"); // CTaskComplexHitPedWithCar::ComputeEvasiveStepMoveDir(CPed const&, CVehicle*)
void* CPedGeometryAnalyser__CanPedJumpObstacle_2(void*, void*) asm("_ZN20CPedGeometryAnalyser18CanPedJumpObstacleERK4CPedRK7CEntity"); // CPedGeometryAnalyser::CanPedJumpObstacle(CPed const&, CEntity const&)
void* CPedGroupMembership__CountMembers(void*) asm("_ZNK19CPedGroupMembership12CountMembersEv"); // CPedGroupMembership::CountMembers() const
void* CEventBuildingCollision__IsHeadOnCollision(void*, void*) asm("_ZNK23CEventBuildingCollision17IsHeadOnCollisionERK4CPed"); // CEventBuildingCollision::IsHeadOnCollision(CPed const&) const
void* CTaskCategories__ComputeTaskCategory(void*) asm("_ZN15CTaskCategories19ComputeTaskCategoryEPK5CTask"); // CTaskCategories::ComputeTaskCategory(CTask const*)
void* CEventBuildingCollision__CanTreatBuildingAsObject(void*) asm("_ZN23CEventBuildingCollision24CanTreatBuildingAsObjectERK9CBuilding"); // CEventBuildingCollision::CanTreatBuildingAsObject(CBuilding const&)
void* CTaskComplexWalkRoundBuildingAttempt__CTaskComplexWalkRoundBuildingAttempt(void*, int32, void*, const Vec3*, const Vec3*, const Vec3*, bool) asm("_ZN36CTaskComplexWalkRoundBuildingAttemptC1EiP7CEntityRK7CVectorS4_S4_b"); // CTaskComplexWalkRoundBuildingAttempt::CTaskComplexWalkRoundBuildingAttempt(int, CEntity*, CVector const&, CVector const&, CVector const&, bool)
void* CTaskSimpleHitHead__CTaskSimpleHitHead(void*) asm("_ZN18CTaskSimpleHitHeadC1Ev"); // CTaskSimpleHitHead::CTaskSimpleHitHead()
void* CTaskComplexMoveBackAndJump__CTaskComplexMoveBackAndJump(void*) asm("_ZN27CTaskComplexMoveBackAndJumpC1Ev"); // CTaskComplexMoveBackAndJump::CTaskComplexMoveBackAndJump()
void* CPedGeometryAnalyser__CanPedTargetPed(void*, void*, bool) asm("_ZN20CPedGeometryAnalyser15CanPedTargetPedER4CPedS1_b"); // CPedGeometryAnalyser::CanPedTargetPed(CPed&, CPed&, bool)
void* CTaskComplexWalkRoundBuildingAttempt__CTaskComplexWalkRoundBuildingAttempt_2(void*, int32, const Vec3*, const Vec3*, const Vec3*, bool) asm("_ZN36CTaskComplexWalkRoundBuildingAttemptC1EiRK7CVectorS2_S2_b"); // CTaskComplexWalkRoundBuildingAttempt::CTaskComplexWalkRoundBuildingAttempt(int, CVector const&, CVector const&, CVector const&, bool)
void* CPedGroups__IsInPlayersGroup(void*) asm("_ZN10CPedGroups16IsInPlayersGroupEPK4CPed"); // CPedGroups::IsInPlayersGroup(CPed const*)
void* CTaskSimpleClimb__TestForClimb(void*, Vec3*, float*, uint8*, bool) asm("_ZN16CTaskSimpleClimb12TestForClimbEP4CPedR7CVectorRfRhb"); // CTaskSimpleClimb::TestForClimb(CPed*, CVector&, float&, unsigned char&, bool)
void* CTaskSimpleClimb__CTaskSimpleClimb(void*, void*, const Vec3*, float, uint8, int8, bool) asm("_ZN16CTaskSimpleClimbC1EP7CEntityRK7CVectorfhab"); // CTaskSimpleClimb::CTaskSimpleClimb(CEntity*, CVector const&, float, unsigned char, signed char, bool)
void* CPed__IsAlive(void*) asm("_ZNK4CPed7IsAliveEv"); // CPed::IsAlive() const
void* CEventDamage__ProcessDamage(void*, void*) asm("_ZNK12CEventDamage13ProcessDamageEP4CPed"); // CEventDamage::ProcessDamage(CPed*) const
void* Fx_c__AddBlood(void*, Vec3*, Vec3*, int32, float) asm("_ZN4Fx_c8AddBloodER7CVectorS1_if"); // Fx_c::AddBlood(CVector&, CVector&, int, float)
void* CTaskSimpleStealthKill__CTaskSimpleStealthKill(void*, bool, void*, int32) asm("_ZN22CTaskSimpleStealthKillC1EbP4CPed12AssocGroupId"); // CTaskSimpleStealthKill::CTaskSimpleStealthKill(bool, CPed*, AssocGroupId)
void* CEventDamage__ComputeHeadShot(void*, bool*) asm("_ZNK12CEventDamage15ComputeHeadShotERb"); // CEventDamage::ComputeHeadShot(bool&) const
void* RpAnimBlendClumpGetFirstAssociation(void*, uint32) asm("_Z35RpAnimBlendClumpGetFirstAssociationP7RpClumpj"); // RpAnimBlendClumpGetFirstAssociation(RpClump*, unsigned int)
void* CEventDamage__ComputeDamageAnim(void*, void*, bool) asm("_ZN12CEventDamage17ComputeDamageAnimEP4CPedb"); // CEventDamage::ComputeDamageAnim(CPed*, bool)
void* CAnimManager__GetAnimAssociation(int32, int32) asm("_ZN12CAnimManager18GetAnimAssociationE12AssocGroupId11AnimationId"); // CAnimManager::GetAnimAssociation(AssocGroupId, AnimationId)
void* CTaskSimpleBeHit__CTaskSimpleBeHit(void*, void*, int32, int32, int32) asm("_ZN16CTaskSimpleBeHitC1EP4CPed14ePedPieceTypesii"); // CTaskSimpleBeHit::CTaskSimpleBeHit(CPed*, ePedPieceTypes, int, int)
void* CEventDamage__ComputeDeathAnim(void*, void*, bool) asm("_ZN12CEventDamage16ComputeDeathAnimEP4CPedb"); // CEventDamage::ComputeDeathAnim(CPed*, bool)
void* CTaskComplexFallToDeath__CalcFall(void*, int32*, bool*) asm("_ZN23CTaskComplexFallToDeath8CalcFallEP4CPedRiRb"); // CTaskComplexFallToDeath::CalcFall(CPed*, int&, bool&)
void* CTaskSimpleChoking__UpdateChoke(void*, void*, void*, uint8) asm("_ZN18CTaskSimpleChoking11UpdateChokeEP4CPedS1_h"); // CTaskSimpleChoking::UpdateChoke(CPed*, CPed*, unsigned char)
void* CTaskSimpleChoking__CTaskSimpleChoking(void*, void*, uint8) asm("_ZN18CTaskSimpleChokingC1EP4CPedh"); // CTaskSimpleChoking::CTaskSimpleChoking(CPed*, unsigned char)
void* CEventGotKnockedOverByCar__CEventGotKnockedOverByCar(void*, void*) asm("_ZN25CEventGotKnockedOverByCarC1EP8CVehicle"); // CEventGotKnockedOverByCar::CEventGotKnockedOverByCar(CVehicle*)
void CEventGotKnockedOverByCar___CEventGotKnockedOverByCar(void*) asm("_ZN25CEventGotKnockedOverByCarD1Ev"); // CEventGotKnockedOverByCar::~CEventGotKnockedOverByCar()
void* RpAnimBlendClumpGetAssociation(void*, uint32) asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj"); // RpAnimBlendClumpGetAssociation(RpClump*, unsigned int)
void* CAnimManager__AddAnimation(void*, int32, int32) asm("_ZN12CAnimManager12AddAnimationEP7RpClump12AssocGroupId11AnimationId"); // CAnimManager::AddAnimation(RpClump*, AssocGroupId, AnimationId)
void* CAnimManager__BlendAnimation(void*, int32, int32, float) asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf"); // CAnimManager::BlendAnimation(RpClump*, AssocGroupId, AnimationId, float)
void* CAnimBlendAssociation__SetCurrentTime(void*, float) asm("_ZN21CAnimBlendAssociation14SetCurrentTimeEf"); // CAnimBlendAssociation::SetCurrentTime(float)
void* CPedIntelligence__GetTaskFighting(void*) asm("_ZNK16CPedIntelligence15GetTaskFightingEv"); // CPedIntelligence::GetTaskFighting() const
void* CCam__GetWeaponFirstPersonOn(void*) asm("_ZN4CCam22GetWeaponFirstPersonOnEv"); // CCam::GetWeaponFirstPersonOn()
void* CTaskComplexInvestigateDeadPed__CTaskComplexInvestigateDeadPed(void*, void*) asm("_ZN30CTaskComplexInvestigateDeadPedC1EP4CPed"); // CTaskComplexInvestigateDeadPed::CTaskComplexInvestigateDeadPed(CPed*)
void* CPedGeometryAnalyser__ComputeEntityBoundingBoxCorners(float, void*, Vec3*) asm("_ZN20CPedGeometryAnalyser31ComputeEntityBoundingBoxCornersEfR7CEntityP7CVector"); // CPedGeometryAnalyser::ComputeEntityBoundingBoxCorners(float, CEntity&, CVector*)
void* CPedGeometryAnalyser__ComputeEntityBoundingBoxPlanes(float, void*, Vec3*, void*) asm("_ZN20CPedGeometryAnalyser30ComputeEntityBoundingBoxPlanesEfR7CEntityP7CVectorPf"); // CPedGeometryAnalyser::ComputeEntityBoundingBoxPlanes(float, CEntity&, CVector*, float*)
void* CPedGeometryAnalyser__ComputeMoveDirToAvoidEntity(void*, void*, Vec3*) asm("_ZN20CPedGeometryAnalyser27ComputeMoveDirToAvoidEntityERK4CPedR7CEntityR7CVector"); // CPedGeometryAnalyser::ComputeMoveDirToAvoidEntity(CPed const&, CEntity&, CVector&)
void* CMatrix__SetRotateZOnly(void*, float) asm("_ZN7CMatrix14SetRotateZOnlyEf"); // CMatrix::SetRotateZOnly(float)
void* CTaskComplexEvasiveDiveAndGetUp__CTaskComplexEvasiveDiveAndGetUp_2(void*, void*, int32, const Vec3*, bool) asm("_ZN31CTaskComplexEvasiveDiveAndGetUpC1EP8CVehicleiRK7CVectorb"); // CTaskComplexEvasiveDiveAndGetUp::CTaskComplexEvasiveDiveAndGetUp(CVehicle*, int, CVector const&, bool)
void* CTaskComplexTurnToFaceEntityOrCoord__CTaskComplexTurnToFaceEntityOrCoord(void*, void*, float, float) asm("_ZN35CTaskComplexTurnToFaceEntityOrCoordC1EP7CEntityff"); // CTaskComplexTurnToFaceEntityOrCoord::CTaskComplexTurnToFaceEntityOrCoord(CEntity*, float, float)
void* CPed__RestartNonPartialAnims(void*) asm("_ZN4CPed22RestartNonPartialAnimsEv"); // CPed::RestartNonPartialAnims()
void* CTaskComplexGetUpAndStandStill__CTaskComplexGetUpAndStandStill(void*) asm("_ZN30CTaskComplexGetUpAndStandStillC1Ev"); // CTaskComplexGetUpAndStandStill::CTaskComplexGetUpAndStandStill()
void* CTaskComplexWander__GetWanderTaskByPedType(void*) asm("_ZN18CTaskComplexWander22GetWanderTaskByPedTypeERK4CPed"); // CTaskComplexWander::GetWanderTaskByPedType(CPed const&)
void* CTaskComplexPartnerShove__CTaskComplexPartnerShove(void*, char*, void*, uint8, float, int32, Vec3) asm("_ZN24CTaskComplexPartnerShoveC1EPcP4CPedhfi7CVector"); // CTaskComplexPartnerShove::CTaskComplexPartnerShove(char*, CPed*, unsigned char, float, int, CVector)
void* CTaskComplexAvoidOtherPedWhileWandering__CTaskComplexAvoidOtherPedWhileWandering(void*, void*, const Vec3*, int32) asm("_ZN39CTaskComplexAvoidOtherPedWhileWanderingC1EP4CPedRK7CVectori"); // CTaskComplexAvoidOtherPedWhileWandering::CTaskComplexAvoidOtherPedWhileWandering(CPed*, CVector const&, int)
void* CTaskComplexScreamInCarThenLeave__CTaskComplexScreamInCarThenLeave(void*, void*, int32) asm("_ZN32CTaskComplexScreamInCarThenLeaveC1EP8CVehiclei"); // CTaskComplexScreamInCarThenLeave::CTaskComplexScreamInCarThenLeave(CVehicle*, int)
void* CEventKnockOffBike__CEventKnockOffBike(void*) asm("_ZN18CEventKnockOffBikeC1Ev"); // CEventKnockOffBike::CEventKnockOffBike()
void* CEventDamage__CEventDamage(void*, void*, uint32, int32, int32, uint8, bool, bool) asm("_ZN12CEventDamageC1EP7CEntityj11eWeaponType14ePedPieceTypeshbb"); // CEventDamage::CEventDamage(CEntity*, unsigned int, eWeaponType, ePedPieceTypes, unsigned char, bool, bool)
void* CEventDamage__AffectsPed(void*, void*) asm("_ZNK12CEventDamage10AffectsPedEP4CPed"); // CEventDamage::AffectsPed(CPed*) const
void* CPedDamageResponseCalculator__CPedDamageResponseCalculator(void*, void*, float, int32, int32, bool) asm("_ZN28CPedDamageResponseCalculatorC1EPK7CEntityf11eWeaponType14ePedPieceTypesb"); // CPedDamageResponseCalculator::CPedDamageResponseCalculator(CEntity const*, float, eWeaponType, ePedPieceTypes, bool)
void* CPedDamageResponseCalculator__ComputeDamageResponse(void*, void*, void*, bool) asm("_ZN28CPedDamageResponseCalculator21ComputeDamageResponseEP4CPedR18CPedDamageResponseb"); // CPedDamageResponseCalculator::ComputeDamageResponse(CPed*, CPedDamageResponse&, bool)
void CPedDamageResponseCalculator___CPedDamageResponseCalculator(void*) asm("_ZN28CPedDamageResponseCalculatorD1Ev"); // CPedDamageResponseCalculator::~CPedDamageResponseCalculator()
void CEventDamage___CEventDamage(void*) asm("_ZN12CEventDamageD1Ev"); // CEventDamage::~CEventDamage()
void* CEventKnockOffBike__CEventKnockOffBike_2(void*, void*, const Vec3*, const Vec3*, float, float, int32, int8, int32, void*, bool, bool) asm("_ZN18CEventKnockOffBikeC1EP8CVehicleRK7CVectorS4_ff11eWeaponTypeaiP4CPedbb"); // CEventKnockOffBike::CEventKnockOffBike(CVehicle*, CVector const&, CVector const&, float, float, eWeaponType, signed char, int, CPed*, bool, bool)
void* CEventKnockOffBike__operator_(void*, void*) asm("_ZN18CEventKnockOffBikeaSERKS_"); // CEventKnockOffBike::operator=(CEventKnockOffBike const&)
void* CEventKnockOffBike__SetPedSafePosition(void*, void*) asm("_ZN18CEventKnockOffBike18SetPedSafePositionEP4CPed"); // CEventKnockOffBike::SetPedSafePosition(CPed*)
void* CEventKnockOffBike__SetPedOutCar(void*, void*) asm("_ZN18CEventKnockOffBike12SetPedOutCarEP4CPed"); // CEventKnockOffBike::SetPedOutCar(CPed*)
void* CEventKnockOffBike__CalcForcesAndAnims(void*, void*) asm("_ZN18CEventKnockOffBike18CalcForcesAndAnimsEP4CPed"); // CEventKnockOffBike::CalcForcesAndAnims(CPed*)
void* CEventGroup__GetEventOfType(void*, int32) asm("_ZNK11CEventGroup14GetEventOfTypeEi"); // CEventGroup::GetEventOfType(int) const
void* CEventDraggedOutCar__CEventDraggedOutCar(void*, void*, void*, bool) asm("_ZN19CEventDraggedOutCarC1EPK8CVehiclePK4CPedb"); // CEventDraggedOutCar::CEventDraggedOutCar(CVehicle const*, CPed const*, bool)
void CEventDraggedOutCar___CEventDraggedOutCar(void*) asm("_ZN19CEventDraggedOutCarD1Ev"); // CEventDraggedOutCar::~CEventDraggedOutCar()
void* CEvent__operator_new(uint64) asm("_ZN6CEventnwEm"); // CEvent::operator new(unsigned long)
void* CEventEditableResponse__CEventEditableResponse(void*) asm("_ZN22CEventEditableResponseC2Ev"); // CEventEditableResponse::CEventEditableResponse()
void* CEventGroupEvent__CEventGroupEvent(void*, void*, void*) asm("_ZN16CEventGroupEventC1EP4CPedP6CEvent"); // CEventGroupEvent::CEventGroupEvent(CPed*, CEvent*)
void* CPedGroupIntelligence__AddEvent(void*, void*) asm("_ZN21CPedGroupIntelligence8AddEventER6CEvent"); // CPedGroupIntelligence::AddEvent(CEvent&)
void CEventGroupEvent___CEventGroupEvent(void*) asm("_ZN16CEventGroupEventD1Ev"); // CEventGroupEvent::~CEventGroupEvent()
void* CPedIntelligence__IsFriendlyWith(void*, void*) asm("_ZNK16CPedIntelligence14IsFriendlyWithERK4CPed"); // CPedIntelligence::IsFriendlyWith(CPed const&) const
void* CTaskComplexReactToGunAimedAt__CTaskComplexReactToGunAimedAt(void*, void*) asm("_ZN29CTaskComplexReactToGunAimedAtC1EP4CPed"); // CTaskComplexReactToGunAimedAt::CTaskComplexReactToGunAimedAt(CPed*)
void* CTaskManager__SetTask(void*, void*, int32, bool) asm("_ZN12CTaskManager7SetTaskEP5CTaskib"); // CTaskManager::SetTask(CTask*, int, bool)
void* CTaskComplexProstituteSolicit__CTaskComplexProstituteSolicit(void*, void*) asm("_ZN29CTaskComplexProstituteSolicitC1EP4CPed"); // CTaskComplexProstituteSolicit::CTaskComplexProstituteSolicit(CPed*)
void* CTaskComplexSeekEntityAiming__CTaskComplexSeekEntityAiming(void*, void*, float, float) asm("_ZN28CTaskComplexSeekEntityAimingC1EP7CEntityff"); // CTaskComplexSeekEntityAiming::CTaskComplexSeekEntityAiming(CEntity*, float, float)
void* CTaskSimpleGunControl__CTaskSimpleGunControl(void*, void*, const Vec3*, const Vec3*, int8, int16, int32) asm("_ZN21CTaskSimpleGunControlC1EP7CEntityPK7CVectorS4_asi"); // CTaskSimpleGunControl::CTaskSimpleGunControl(CEntity*, CVector const*, CVector const*, signed char, short, int)
void* CTaskSimpleGangDriveBy__CTaskSimpleGangDriveBy(void*, void*, const Vec3*, float, int8, int8, bool) asm("_ZN22CTaskSimpleGangDriveByC1EP7CEntityPK7CVectorfaab"); // CTaskSimpleGangDriveBy::CTaskSimpleGangDriveBy(CEntity*, CVector const*, float, signed char, signed char, bool)
void* CTaskComplexCarDriveWander__CTaskComplexCarDriveWander(void*, void*, int32, float) asm("_ZN26CTaskComplexCarDriveWanderC1EP8CVehicleif"); // CTaskComplexCarDriveWander::CTaskComplexCarDriveWander(CVehicle*, int, float)
void* CPedGeometryAnalyser__ComputePedHitSide(void*, const Vec3*) asm("_ZN20CPedGeometryAnalyser17ComputePedHitSideERK4CPedRK7CVector"); // CPedGeometryAnalyser::ComputePedHitSide(CPed const&, CVector const&)
void* CPhysical__ApplyMoveForce(void*, Vec3) asm("_ZN9CPhysical14ApplyMoveForceE7CVector"); // CPhysical::ApplyMoveForce(CVector)
void* CTaskComplexPartnerGreet__CTaskComplexPartnerGreet(void*, char*, void*, uint8, float, int32, Vec3) asm("_ZN24CTaskComplexPartnerGreetC1EPcP4CPedhfi7CVector"); // CTaskComplexPartnerGreet::CTaskComplexPartnerGreet(char*, CPed*, unsigned char, float, int, CVector)
void* CTaskComplexPartnerDeal__CTaskComplexPartnerDeal(void*, char*, void*, uint8, float, Vec3) asm("_ZN23CTaskComplexPartnerDealC1EPcP4CPedhf7CVector"); // CTaskComplexPartnerDeal::CTaskComplexPartnerDeal(char*, CPed*, unsigned char, float, CVector)
void* CTaskComplexArrestPed__CTaskComplexArrestPed(void*, void*) asm("_ZN21CTaskComplexArrestPedC1EP4CPed"); // CTaskComplexArrestPed::CTaskComplexArrestPed(CPed*)
void* CTaskComplexWalkRoundFire__CTaskComplexWalkRoundFire(void*, int32, const Vec3*, float, const Vec3*) asm("_ZN25CTaskComplexWalkRoundFireC1EiRK7CVectorfS2_"); // CTaskComplexWalkRoundFire::CTaskComplexWalkRoundFire(int, CVector const&, float, CVector const&)
void* CTaskComplexFleePoint__CTaskComplexFleePoint(void*, const Vec3*, bool, float, int32) asm("_ZN21CTaskComplexFleePointC1ERK7CVectorbfi"); // CTaskComplexFleePoint::CTaskComplexFleePoint(CVector const&, bool, float, int)
void* CTaskSimpleDuck__RestartTask(void*, void*) asm("_ZN15CTaskSimpleDuck11RestartTaskEP4CPed"); // CTaskSimpleDuck::RestartTask(CPed*)
void* CDarkel__RegisterKillByPlayer(void*, int32, bool, int32) asm("_ZN7CDarkel20RegisterKillByPlayerEPK4CPed11eWeaponTypebi"); // CDarkel::RegisterKillByPlayer(CPed const*, eWeaponType, bool, int)
void* CDarkel__RegisterKillNotByPlayer(void*, int32) asm("_ZN7CDarkel23RegisterKillNotByPlayerEPK4CPed11eWeaponType"); // CDarkel::RegisterKillNotByPlayer(CPed const*, eWeaponType)
void* CPedGroups__RegisterKillByPlayer() asm("_ZN10CPedGroups20RegisterKillByPlayerEv"); // CPedGroups::RegisterKillByPlayer()
void* CStats__IncrementStat(uint16, float) asm("_ZN6CStats13IncrementStatEtf"); // CStats::IncrementStat(unsigned short, float)
void* FindPlayerVehicle(int32, bool) asm("_Z17FindPlayerVehicleib"); // FindPlayerVehicle(int, bool)
void* CTaskComplexFacial__SetRequest(void*, int32, int32, int32, int32) asm("_ZN18CTaskComplexFacial10SetRequestEiiii"); // CTaskComplexFacial::SetRequest(int, int, int, int)
void* CWanted__SetWantedLevelNoDrop(void*, int32) asm("_ZN7CWanted20SetWantedLevelNoDropEi"); // CWanted::SetWantedLevelNoDrop(int)

} // namespace ext
using namespace ext;

namespace {

template <typename T>
T& At(void* base, uint32 offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
template <typename T>
const T& AtC(const void* base, uint32 offset) {
    return *reinterpret_cast<const T*>(static_cast<const char*>(base) + offset);
}

// Virtual call through the object's vtable slot (byte offset).
template <typename R, typename... Args>
R VCall(void* obj, uint32 slot, Args... args) {
    using Fn = R (*)(void*, Args...);
    void** vtbl = At<void**>(obj, 0);
    return reinterpret_cast<Fn>(vtbl[slot / 8])(obj, args...);
}

// CEvent vtable slots (DWARF vtable_elem_location, TERAMATI):
// 0/1 dtor, 2 GetEventType, 3 GetEventPriority, 4 GetLifeTime,
// 5 Clone, 6 AffectsPed, 7 AffectsPedGroup, 8 IsCriminalEvent,
// 9 ReportCriminalEvent, 10 HasEditableResponse, 11 GetSourceEntity,
// 12 TakesPriorityOver, 13 GetLocalSoundLevel,
// 14 DoInformVehicleOccupants, 15 IsValid,
// 16 CanBeInterruptedBySameEvent.
int32 EventType(const CEvent& e) {
    return VCall<int32>(const_cast<CEvent*>(&e), 0x10);
}
void DeleteEvent(CEvent* e) {
    if (e)
        VCall<void>(e, 0x8); // deleting destructor
}
void DeleteTask(CTask* t) {
    if (t)
        VCall<void>(t, 0x8);
}

// CPed field offsets (DWARF, TERAMATI).
void* PedIntel(const void* ped) { return AtC<void*>(ped, 0x538); }
void* TaskMgr(const void* ped) {
    return static_cast<char*>(PedIntel(ped)) + 0x8;
}
uint32 PedFlags(const void* ped) { return AtC<uint32>(ped, 0x584); }
bool PedFlag(const void* ped, int bit) {
    return (PedFlags(ped) >> bit) & 1u;
}
// CPedFlags bits (DWARF bit_offset): 0 bIsStanding, 8 bInVehicle,
// 9 bIsInTheAir, 26 bIsDucking, second word +0x588: 24 bDontFight...

// Position: CPlaceable m_transform at +0x8 (translation x/y/z
// at +0x8/+0xC/+0x10, heading at +0x14), m_pMat at +0x18;
// matrix translation at +0x30 when present. The original
// inlines GetPosition() both ways (TERAMATI disasm
// ComputeDeadPedResponse 0x45502C: d-load at entity+0x8 /
// mat+0x30; batch65 A/B w93_ev_deadped membuktikan rev lama
// +0x14 membaca heading, bukan posisi).
Vec3 PosOf(const void* entity) {
    if (void* mat = AtC<void*>(entity, 0x18))
        return At<Vec3>(mat, 0x30);
    return AtC<Vec3>(entity, 0x8);
}

bool IsPlayer(const void* ped) {
    return ped && reinterpret_cast<uintptr_t>(
                      CPed__IsPlayer(const_cast<void*>(ped))) != 0;
}

CTask* NewTask(uint64 size) {
    return static_cast<CTask*>(CTask__operator_new(size));
}

// Inline-constructed tasks (see header note). Field writes mirror the
// disassembly at the construction sites.
CTask* MakeSay(int32 sayId, int32 duration) {
    void* t = NewTask(0x28);
    CTaskSimple__CTaskSimple(t);
    At<void*>(t, 0) = g_VtblSay + 0x10;
    At<int32>(t, 0x10) = sayId;
    At<int32>(t, 0x14) = duration;
    At<int32>(t, 0x18) = 0; // timer start
    At<int32>(t, 0x1C) = 0; // timer duration
    At<uint16>(t, 0x20) = 0; // timer active/stopped
    return static_cast<CTask*>(t);
}
CTask* MakePause(int32 pauseTime) {
    void* t = NewTask(0x20);
    CTaskSimple__CTaskSimple(t);
    At<void*>(t, 0) = g_VtblPause + 0x10;
    At<int32>(t, 0x10) = 0;
    At<int32>(t, 0x14) = 0;
    At<uint16>(t, 0x18) = 0;
    At<int32>(t, 0x1C) = pauseTime;
    return static_cast<CTask*>(t);
}

CTask* MakeSeekEntity(void* entity) {
    void* t = NewTask(0x60);
    CTaskComplex__CTaskComplex(t);
    At<void*>(t, 0) = g_VtblSeekEntity + 0x10;
    At<void*>(t, 0x18) = entity;
    At<int32>(t, 0x20) = 30000;
    At<int32>(t, 0x24) = 1000;
    At<float>(t, 0x28) = 1.0f;
    At<float>(t, 0x2C) = 2.0f;
    At<float>(t, 0x30) = 0.0f;
    At<float>(t, 0x34) = 2.0f;
    At<uint64>(t, 0x38) = 0;
    At<int16>(t, 0x40) = 0;
    At<uint64>(t, 0x44) = 0;
    At<int16>(t, 0x4C) = 0;
    At<void*>(t, 0x50) = g_VtblSeekCalc + 0x10;
    At<int32>(t, 0x58) = 6;
    At<uint8>(t, 0x5C) = (At<uint8>(t, 0x5C) & 0xF0) | 3;
    CEntity__RegisterReference(entity, static_cast<char*>(t) + 0x18);
    return static_cast<CTask*>(t);
}
CTask* MakeHandsUp(int32 duration) {
    void* t = NewTask(0x40);
    CTaskSimpleRunTimedAnim__CTaskSimpleRunTimedAnim(
        t, 0, 0x8E, 4.0f, -4.0f, duration, 0x19D, "HandsUp", false);
    At<void*>(t, 0) = g_VtblHandsUp + 0x10;
    return static_cast<CTask*>(t);
}
CTask* MakeCower() {
    void* t = NewTask(0x30);
    CTaskSimpleRunAnim__CTaskSimpleRunAnim(t, 0, 0x8F, 4.0f, 0x19C,
                                           "Cower", false);
    At<void*>(t, 0) = g_VtblCower + 0x10;
    return static_cast<CTask*>(t);
}

} // namespace

// ---- CEventHandlerHistory (0x4500D0..0x4505F8) ----

CEventHandlerHistory::~CEventHandlerHistory() { Flush(); }

void CEventHandlerHistory::Flush() {
    // Order TERAMATI: passive, active, stored. m_pAbortedTask is
    // NOT deleted or cleared (quirk).
    DeleteEvent(m_pCurrentEventPassive);
    m_pCurrentEventPassive = nullptr;
    DeleteEvent(m_pCurrentEventActive);
    m_pCurrentEventActive = nullptr;
    DeleteEvent(m_pStoredEventActive);
    m_pStoredEventActive = nullptr;
}

void CEventHandlerHistory::ClearAllEvents() {
    DeleteEvent(m_pCurrentEventPassive);
    m_pCurrentEventPassive = nullptr;
    DeleteEvent(m_pCurrentEventActive);
    m_pCurrentEventActive = nullptr;
}

bool CEventHandlerHistory::IsRespondingToEvent(int eventType) const {
    // Passive event is ignored (quirk, TERAMATI).
    if (eventType == -1)
        return m_pCurrentEventActive || m_pStoredEventActive;
    bool result = m_pCurrentEventActive &&
                  EventType(*m_pCurrentEventActive) == eventType;
    if (m_pStoredEventActive)
        result = result ||
                 (EventType(*m_pStoredEventActive) == eventType);
    return result;
}

void CEventHandlerHistory::StoreActiveEvent() {
    DeleteEvent(m_pStoredEventActive);
    m_pStoredEventActive = m_pCurrentEventActive;
    m_storeTimer.m_iStartTime = static_cast<int32>(g_TimerMs);
    m_storeTimer.m_iDuration = 2000;
    m_storeTimer.m_bIsActive = 1;
    // m_bIsStopped untouched (quirk).
}

void CEventHandlerHistory::TickStoredEvent(CPed*) {
    // Timer is not consulted and ped is unused (quirk, TERAMATI):
    // a stored event is restored as soon as no passive event exists,
    // overwriting any active event without deleting it.
    if (m_pStoredEventActive && !m_pCurrentEventPassive) {
        m_pCurrentEventActive = m_pStoredEventActive;
        m_pStoredEventActive = nullptr;
    }
}

void CEventHandlerHistory::RecordCurrentEvent(CPed*, const CEvent& event) {
    if (EventType(event) == 32) // EVENT_SCRIPT_COMMAND
        return;
    if (CEventHandler::IsTemporaryEvent(event)) {
        if (m_pCurrentEventActive) {
            StoreActiveEvent();
            m_pCurrentEventActive = nullptr;
        }
        DeleteEvent(m_pCurrentEventPassive);
        m_pCurrentEventPassive =
            static_cast<CEvent*>(VCall<void*>(const_cast<CEvent*>(&event), 0x28));
    } else {
        DeleteEvent(m_pCurrentEventActive);
        m_pCurrentEventActive =
            static_cast<CEvent*>(VCall<void*>(const_cast<CEvent*>(&event), 0x28));
        DeleteEvent(m_pStoredEventActive);
        m_pStoredEventActive = nullptr;
        DeleteEvent(m_pCurrentEventPassive);
        m_pCurrentEventPassive = nullptr;
    }
}

void CEventHandlerHistory::ClearTempEvent() {
    DeleteEvent(m_pCurrentEventPassive);
    m_pCurrentEventPassive = nullptr;
}

void CEventHandlerHistory::ClearNonTempEvent() {
    DeleteEvent(m_pCurrentEventActive);
    m_pCurrentEventActive = nullptr;
}

int32 CEventHandlerHistory::GetCurrentEventPriority() const {
    CEvent* e = GetCurrentEvent();
    if (!e)
        return -1;
    return VCall<int32>(e, 0x18);
}

CEvent* CEventHandlerHistory::GetCurrentEvent() const {
    return m_pCurrentEventPassive ? m_pCurrentEventPassive
                                   : m_pCurrentEventActive;
}

CEvent* CEventHandlerHistory::GetStoredActiveEvent() const {
    return m_pStoredEventActive;
}

bool CEventHandlerHistory::TakesPriorityOverCurrentEvent(
    const CEvent& event) {
    CEvent* e = const_cast<CEvent*>(&event);
    if (m_pCurrentEventActive)
        return VCall<bool>(e, 0x60, static_cast<void*>(m_pCurrentEventActive));
    if (!m_pCurrentEventPassive)
        return true;
    bool temp = CEventHandler::IsTemporaryEvent(event);
    bool over = VCall<bool>(e, 0x60,
                            static_cast<void*>(m_pCurrentEventPassive));
    if (temp)
        return over;
    if (!over)
        return false;
    if (!m_pStoredEventActive)
        return true;
    return VCall<bool>(e, 0x60, static_cast<void*>(m_pStoredEventActive));
}

// ---- CEventHandler core ----

CEventHandler::CEventHandler(CPed* ped)
    : m_pPed(ped), m_history{}, m_pTaskPhysResponse(nullptr),
      m_pTaskEventResponse(nullptr), m_pTaskSecondaryAim(nullptr),
      m_pTaskSecondarySay(nullptr), m_pTaskSecondaryPartialAnim(nullptr) {
    // Original leaves history bytes +0x2A..+0x2F (timer tail padding)
    // uninitialised (TERAMATI); zeroed here, no defined field differs.
}

CEventHandler::~CEventHandler() {
    // Only the history is flushed; response tasks are not deleted.
    m_history.Flush();
}

int32 CEventHandler::GetCurrentEventType() const {
    CEvent* e = m_history.GetCurrentEvent();
    return e ? EventType(*e) : -1;
}

bool CEventHandler::IsTemporaryEvent(const CEvent& event) {
    // Jump table at 0x744BE0 (TERAMATI): types 1,2,3,4,5,6,12,13,33,
    // 44,46,56,59,60,67,74,93.
    switch (EventType(event)) {
    case 1:  // EVENT_VEHICLE_COLLISION
    case 2:  // EVENT_PED_COLLISION_WITH_PED
    case 3:  // EVENT_PED_COLLISION_WITH_PLAYER
    case 4:  // EVENT_PLAYER_COLLISION_WITH_PED
    case 5:  // EVENT_OBJECT_COLLISION
    case 6:  // EVENT_BUILDING_COLLISION
    case 12: // EVENT_POTENTIAL_GET_RUN_OVER
    case 13: // EVENT_POTENTIAL_WALK_INTO_PED
    case 33: // EVENT_IN_AIR
    case 44: // EVENT_POTENTIAL_WALK_INTO_OBJECT
    case 46: // EVENT_POTENTIAL_WALK_INTO_FIRE
    case 56: // EVENT_POTENTIAL_WALK_INTO_VEHICLE
    case 59: // EVENT_FIRE_NEARBY
    case 60: // EVENT_POTENTIAL_WALK_INTO_BUILDING
    case 67: // EVENT_AREA_CODES
    case 74: // EVENT_ON_ESCALATOR
    case 93: // EVENT_STUCK_IN_AIR
        return true;
    default:
        return false;
    }
}

void CEventHandler::SetEventResponseTask(const CEvent& event) const {
    void* intel = PedIntel(m_pPed);
    void* tm = TaskMgr(m_pPed);
    if (m_pTaskPhysResponse)
        CPedIntelligence__AddTaskPhysResponse(intel, m_pTaskPhysResponse,
                                              true);
    if (m_pTaskEventResponse) {
        if (IsTemporaryEvent(event)) {
            CPedIntelligence__AddTaskEventResponseTemp(
                intel, m_pTaskEventResponse, false);
        } else {
            CPedIntelligence__AddTaskEventResponseTemp(intel, nullptr,
                                                       false);
            CPedIntelligence__AddTaskEventResponseNonTemp(
                intel, m_pTaskEventResponse, false);
        }
    }
    if (m_pTaskSecondaryAim) {
        if (void* attack = CTaskManager__GetTaskSecondary(tm, 0))
            VCall<void>(attack, 0x38, static_cast<void*>(m_pPed), 1,
                        static_cast<void*>(nullptr)); // MakeAbortable
        CTaskManager__SetTaskSecondary(tm, m_pTaskSecondaryAim, 0);
    }
    if (m_pTaskSecondarySay)
        CTaskManager__SetTaskSecondary(tm, m_pTaskSecondarySay, 2);
    if (m_pTaskSecondaryPartialAnim)
        CTaskManager__SetTaskSecondary(tm, m_pTaskSecondaryPartialAnim, 4);
    if (VCall<bool>(const_cast<CEvent*>(&event), 0x50)) {
        // HasEditableResponse: facial expression at event +0x10.
        if (void* facial = CTaskManager__GetTaskSecondary(tm, 3)) {
            int32 facialType = AtC<int16>(&event, 0x10);
            if (facialType != -1)
                CTaskComplexFacial__SetRequest(facial, facialType, 10000,
                                               -1, 0);
        }
    }
}

void CEventHandler::HandleEvents() {
    m_history.TickStoredEvent(m_pPed);
    void* intel = PedIntel(m_pPed);
    void* tm = TaskMgr(m_pPed);
    // Task manager primaries: [0]=primary, [1]=temp event response,
    // [2]=persistent event response (offsets +0/+8/+0x10 in tm).
    void* primary = At<void*>(tm, 0);
    void* tempResp = At<void*>(tm, 8);
    void* persistent = primary ? primary : At<void*>(tm, 0x10);
    void* active = primary ? primary
                           : (tempResp ? tempResp : At<void*>(tm, 0x10));
    void* group = static_cast<char*>(intel) + 0xC8;
    CEvent* highest = static_cast<CEvent*>(
        CEventGroup__GetHighestPriorityEvent(group));
    CEventGroup__TickEvents(group);
    CTask* lastAborted = m_history.m_pAbortedTask;
    if (lastAborted)
        m_history.m_pAbortedTask =
            (lastAborted == active) ? static_cast<CTask*>(active) : nullptr;
    if (!tempResp && !persistent)
        m_history.m_pAbortedTask = nullptr;
    if (!tempResp)
        m_history.ClearTempEvent();
    if (!persistent)
        m_history.ClearNonTempEvent();

    if (!highest) {
        if (!active) {
            m_history.m_pAbortedTask = nullptr;
            m_history.ClearAllEvents();
        }
        return;
    }
    if (EventType(*highest) == 9) // EVENT_DAMAGE
        VCall<void>(m_pPed, 0x28, false); // CPed::SetIsStatic
    if (CEvent* curr = m_history.GetCurrentEvent()) {
        if (!VCall<bool>(curr, 0x80) && // CanBeInterruptedBySameEvent
            EventType(*curr) == EventType(*highest)) {
            CEventGroup__Remove(group, highest);
            CEventGroup__RemoveInvalidEvents(group, false);
            CEventGroup__Reorganise(group);
            if (!active) {
                m_history.m_pAbortedTask = nullptr;
                m_history.ClearAllEvents();
            }
            return;
        }
    }
    if (m_history.TakesPriorityOverCurrentEvent(*highest)) {
        void* activeTask = CTaskManager__GetActiveTask(tm);
        bool stopped = false;
        if (!activeTask ||
            VCall<bool>(activeTask, 0x38, static_cast<void*>(m_pPed), 1,
                        static_cast<void*>(highest))) {
            CTaskManager__StopTimers(tm, highest);
            stopped = true;
        }
        if ((lastAborted || active) &&
            !(stopped == false && !(lastAborted && active))) {
            ComputeEventResponseTask(highest, lastAborted);
            m_history.m_pAbortedTask = nullptr;
            if (m_pTaskEventResponse)
                m_history.RecordCurrentEvent(m_pPed, *highest);
            SetEventResponseTask(*highest);
            CEventGroup__Remove(group, highest);
        } else if (!lastAborted && !active) {
            if (stopped) {
                ComputeEventResponseTask(highest, nullptr);
                if (m_pTaskEventResponse)
                    m_history.RecordCurrentEvent(m_pPed, *highest);
                SetEventResponseTask(*highest);
                CEventGroup__Remove(group, highest);
            } else {
                At<int32>(highest, 0x8)--; // UnTick
            }
        } else {
            // Exactly one of lastAborted/active and timers not stopped.
            At<int32>(highest, 0x8)--; // UnTick
            VCall<void>(activeTask, 0x38, static_cast<void*>(m_pPed), 0,
                        static_cast<void*>(highest)); // MakeAbortable leisure
            m_history.m_pAbortedTask = static_cast<CTask*>(active);
        }
    }
    CEventGroup__RemoveInvalidEvents(group, false);
    CEventGroup__Reorganise(group);
}

void CEventHandler::Flush() {
    DeleteTask(m_pTaskPhysResponse);
    m_pTaskPhysResponse = nullptr;
    DeleteTask(m_pTaskEventResponse);
    m_pTaskEventResponse = nullptr;
    DeleteTask(reinterpret_cast<CTask*>(m_pTaskSecondaryAim));
    m_pTaskSecondaryAim = nullptr;
    DeleteTask(reinterpret_cast<CTask*>(m_pTaskSecondarySay));
    m_pTaskSecondarySay = nullptr;
    DeleteTask(reinterpret_cast<CTask*>(m_pTaskSecondaryPartialAnim));
    m_pTaskSecondaryPartialAnim = nullptr;
    m_history.Flush();
}

void CEventHandler::FlushImmediately() { m_history.Flush(); }

void CEventHandler::RecordPassiveEvent(const CEvent&) {}
void CEventHandler::RecordActiveEvent(const CEvent&) {}
void CEventHandler::ComputeVehicleHitAndRunResponse(CEvent*, CTask*,
                                                    CTask*) {}
void CEventHandler::ComputeBuildingCollisionPassiveResponse(CEvent*,
                                                            CTask*,
                                                            CTask*) {}

// ---- Small Compute* responses ----

void CEventHandler::ComputeDeathResponse(CEvent* event, CTask*, CTask*) {
    void* t = NewTask(0x18);
    CTaskSimpleDead__CTaskSimpleDead(t, At<int32>(event, 0x10),
                                     At<uint8>(event, 0xD) != 0);
    m_pTaskEventResponse = static_cast<CTask*>(t);
}

void CEventHandler::ComputeReviveResponse(CEvent*, CTask*, CTask*) {
    At<float>(m_pPed, 0x6AC) = 100.0f; // m_nHealth
    At<uint64>(m_pPed, 0x28) |= 1;     // entity flags word
    // Mask orig and #0xffffffefffffffff: bit36 dibersihkan,
    // bukan bit48 (batch65 A/B w93_ev_revive: seed ~0 ->
    // orig 0x7fffffefffffffff, rev lama 0x7ffeffffffffffff).
    At<uint64>(m_pPed, 0x584) &= ~(1ULL << 36);
    At<uint64>(m_pPed, 0x584) &= ~0x8000000000000000ULL;
    At<uint64>(m_pPed, 0x58C) &= ~0x100ULL;
    CPed__SetPedState(m_pPed, 1);
    At<uint32>(m_pPed, 0x64) &= ~0x20000000u; // physical flags
    CPed__RestartNonPartialAnims(m_pPed);
    void* t = NewTask(0x18);
    CTaskComplexGetUpAndStandStill__CTaskComplexGetUpAndStandStill(t);
    m_pTaskEventResponse = static_cast<CTask*>(t);
    m_pTaskSecondarySay = reinterpret_cast<CTaskSimple*>(
        MakeSay(0xB3, -1)); // id say 179 (wave93 A/B: orig id=179)
    void* intel = PedIntel(m_pPed);
    if (!At<void*>(intel, 0x20) && !At<void*>(intel, 0x28)) {
        void* wander = CTaskComplexWander__GetWanderTaskByPedType(m_pPed);
        CTaskManager__SetTask(TaskMgr(m_pPed), wander, 4, false);
    }
}

void CEventHandler::ComputeChatPartnerResponse(CEvent* event, CTask*,
                                               CTask*) {
    if (!event)
        return;
    void* partner = At<void*>(event, 0x10);
    // Orig 0x456078/0x456090: partner null dan task chat yang
    // sudah ada sama-sama mengosongkan m_pTaskEventResponse
    // (STR xzr,[x19,#0x40] di 0x456094); event null tidak.
    if (!partner ||
        CPedIntelligence__FindTaskByType(PedIntel(m_pPed), 0x4B4)) {
        m_pTaskEventResponse = nullptr;
        return;
    }
    (void)std::rand(); // result discarded (quirk, TERAMATI)
    void* t = NewTask(0x90);
    Vec3 zero{0.0f, 0.0f, 0.0f};
    CTaskComplexPartnerChat__CTaskComplexPartnerChat(
        t, const_cast<char*>("EventChatPartnerResponse"), partner,
        At<uint8>(event, 0xD), 0.5f, 4, 1, 0, zero);
    m_pTaskEventResponse = static_cast<CTask*>(t);
}

void CEventHandler::ComputeSexyPedResponse(CEvent* event, CTask*, CTask*) {
    void* sexy = At<void*>(event, 0x18);
    if (!sexy)
        return;
    int32 taskType = At<int16>(event, 0xE);
    if (taskType == 200) {
        m_pTaskEventResponse = nullptr;
    } else if (taskType == 0x4BC) {
        void* t = NewTask(0x40);
        CTaskGangHasslePed__CTaskGangHasslePed(t, sexy, 0, 10000, 30000);
        m_pTaskEventResponse = static_cast<CTask*>(t);
    }
}

void CEventHandler::ComputeSexyVehicleResponse(CEvent* event, CTask*,
                                               CTask*) {
    void* vehicle = At<void*>(event, 0x10);
    if (!vehicle)
        return;
    CInterestingEvents__Add(g_InterestingEvents, 8, vehicle);
    void* t = NewTask(0x28);
    CTaskSimpleStandStill__CTaskSimpleStandStill(t, 5000, false, false,
                                                 8.0f);
    m_pTaskEventResponse = static_cast<CTask*>(t);
    IKChainManager_c__LookAt(g_ikChainMan,
                             const_cast<char*>("CompSexyVhclResp"), m_pPed,
                             vehicle, 5000, -1, nullptr, 1, 0.25f, 500, 3,
                             0);
}

void CEventHandler::ComputePedToChaseResponse(CEvent* event, CTask*,
                                              CTask*) {
    void* target = At<void*>(event, 0x10);
    if (!target)
        return;
    m_pTaskEventResponse = MakeSeekEntity(target);
}

void CEventHandler::ComputePedToFleeResponse(CEvent* event, CTask*,
                                             CTask*) {
    void* target = At<void*>(event, 0x10);
    if (!target)
        return;
    CPed__Say(m_pPed, 0x45, 0, 1.0f, 0, 0, 0);
    void* t = NewTask(0x50);
    CTaskComplexSmartFleeEntity__CTaskComplexSmartFleeEntity(
        t, target, true, 100.0f, -1, g_SmartFleeCheckPeriod,
        g_SmartFleeThreshold);
    m_pTaskEventResponse = static_cast<CTask*>(t);
}

void CEventHandler::ComputeAttractorResponse(CEvent* event, CTask*,
                                             CTask*) {
    void* entity = At<void*>(event, 0x20);
    void* effect = At<void*>(event, 0x18);
    // Orig memanggil GetEventType tanpa syarat (wave92 A/B
    // 2026-12-19: entity ada pun EventType tercatat); guard
    // entity-null sesudahnya.
    if (EventType(*event) == 27 && !entity) // EVENT_ATTRACTOR
        return;
    int32 taskType = At<int16>(event, 0xE);
    if (taskType == 200) {
        m_pTaskEventResponse = nullptr;
    } else if (taskType == 0xE9) {
        void* mgr = GetPedAttractorManager();
        if (reinterpret_cast<uintptr_t>(
                CPedAttractorManager__HasEmptySlot(mgr, effect, entity))) {
            void* t = NewTask(0x40);
            CTaskComplexUseEffect__CTaskComplexUseEffect(t, effect, entity);
            m_pTaskEventResponse = static_cast<CTask*>(t);
        } else {
            m_pTaskEventResponse = nullptr;
        }
    }
}

void CEventHandler::ComputeVehicleToStealResponse(CEvent* event, CTask*,
                                                  CTask*) {
    if (PedFlag(m_pPed, 8)) // bInVehicle
        return;
    void* vehicle = At<void*>(event, 0x10);
    if (!vehicle)
        return;
    void* t = NewTask(0x38);
    CTaskComplexStealCar__CTaskComplexStealCar(t, vehicle);
    m_pTaskEventResponse = static_cast<CTask*>(t);
}

void CEventHandler::ComputeAreaCodesResponse(CEvent* event, CTask*,
                                             CTask*) {
    void* target = At<void*>(event, 0x10);
    if (!target)
        return;
    void* t = NewTask(0x30);
    CTaskSimpleWaitUntilAreaCodesMatch__CTaskSimpleWaitUntilAreaCodesMatch(
        t, target);
    m_pTaskEventResponse = static_cast<CTask*>(t);
}

void CEventHandler::ComputeOnEscalatorResponse(CEvent*, CTask*, CTask*) {
    void* t = NewTask(0x28);
    CTaskSimpleStandStill__CTaskSimpleStandStill_2(t, 0, true, false, 8.0f);
    At<void*>(t, 0) = g_VtblOnEscalator + 0x10;
    m_pTaskEventResponse = static_cast<CTask*>(t);
}

void CEventHandler::ComputeDontJoinGroupResponse(CEvent*, CTask*, CTask*) {
    void* t = NewTask(0x20);
    CTaskComplexGangJoinRespond__CTaskComplexGangJoinRespond(t, 0);
    m_pTaskEventResponse = static_cast<CTask*>(t);
}

void CEventHandler::ComputeInWaterResponse(CEvent*, CTask*, CTask*) {
    void* t = NewTask(0x18);
    CTaskComplexInWater__CTaskComplexInWater(t);
    m_pTaskEventResponse = static_cast<CTask*>(t);
}

void CEventHandler::ComputeInteriorUseInfoResponse(CEvent* event, CTask*,
                                                   CTask*) {
    void* t = NewTask(0x30);
    CTaskInteriorUseInfo__CTaskInteriorUseInfo(
        t, At<void*>(event, 0x10), At<void*>(event, 0x18),
        At<int32>(event, 0x20), At<uint8>(event, 0x24));
    m_pTaskEventResponse = static_cast<CTask*>(t);
}

void CEventHandler::ComputeSignalAtPedResponse(CEvent* event, CTask*,
                                               CTask*) {
    void* t = NewTask(0x28);
    CTaskComplexSignalAtPed__CTaskComplexSignalAtPed(
        t, At<void*>(event, 0x10), At<int32>(event, 0x18),
        At<uint8>(event, 0x1C));
    m_pTaskEventResponse = static_cast<CTask*>(t);
}

void CEventHandler::ComputePassObjectResponse(CEvent* event, CTask*,
                                              CTask*) {
    void* t = NewTask(0x48);
    CTaskComplexPassObject__CTaskComplexPassObject(
        t, At<void*>(event, 0x10), At<uint8>(event, 0x18));
    m_pTaskEventResponse = static_cast<CTask*>(t);
}

void CEventHandler::ComputePlayerWantedLevelResponse(CEvent*, CTask*,
                                                     CTask*) {
    void* t = NewTask(0x30);
    CTaskComplexPolicePursuit__CTaskComplexPolicePursuit(t);
    m_pTaskEventResponse = static_cast<CTask*>(t);
}

namespace {
// CTaskComplexDiveFromAttachedEntityAndGetUp: EvasiveDiveAndGetUp
// base ctor (nullptr, 0, zero vector, true) + vtable swap.
CTask* MakeDiveAttached() {
    void* t = NewTask(0x38);
    Vec3 zero{0.0f, 0.0f, 0.0f};
    CTaskComplexEvasiveDiveAndGetUp__CTaskComplexEvasiveDiveAndGetUp(
        t, nullptr, 0, &zero, true);
    At<void*>(t, 0) = g_VtblDiveAttached + 0x10;
    return static_cast<CTask*>(t);
}
CTask* MakeSmartFlee(void* entity) {
    void* t = NewTask(0x50);
    CTaskComplexSmartFleeEntity__CTaskComplexSmartFleeEntity(
        t, entity, false, g_SmartFleeSafeDist, g_SmartFleeTime,
        g_SmartFleeCheckPeriod, g_SmartFleeThreshold);
    return static_cast<CTask*>(t);
}
CTask* MakeKillPedOnFoot(void* ped) {
    void* t = NewTask(0x50);
    CTaskComplexKillPedOnFoot__CTaskComplexKillPedOnFoot(t, ped, -1, 0, 0,
                                                         0, 1);
    return static_cast<CTask*>(t);
}
bool IsGoTo(CTask* t) {
    return t && reinterpret_cast<uintptr_t>(CTask__IsGoToTask(t)) != 0;
}
} // namespace

void CEventHandler::ComputeObjectCollisionResponse(CEvent* event, CTask*,
                                                   CTask* simplest) {
    if (!IsGoTo(simplest))
        return;
    int32 moveState = At<int16>(event, 0x10);
    if (moveState == 1)
        return;
    void* object = At<void*>(event, 0x18);
    // IsHeadOnCollision result is discarded (quirk, TERAMATI).
    (void)CEventObjectCollision__IsHeadOnCollision(event, m_pPed);
    if (!object)
        return;
    void* t = NewTask(0x68);
    CTaskComplexWalkRoundObject__CTaskComplexWalkRoundObject(
        t, moveState, reinterpret_cast<Vec3*>(
                          static_cast<char*>(static_cast<void*>(simplest)) +
                          0x14),
        object);
    m_pTaskEventResponse = static_cast<CTask*>(t);
}

void CEventHandler::ComputeLowHealthResponse(CEvent* event, CTask*, CTask*) {
    int32 taskType = At<int16>(event, 0xE);
    if (taskType == 200)
        m_pTaskEventResponse = nullptr;
    else if (taskType == 0x201)
        m_pTaskEventResponse = MakeDiveAttached();
}

void CEventHandler::ComputeReallyLowHealthResponse(CEvent* event, CTask*,
                                                   CTask*) {
    int32 taskType = At<int16>(event, 0xE);
    if (taskType == 200)
        m_pTaskEventResponse = nullptr;
    else if (taskType == 0x201)
        m_pTaskEventResponse = MakeDiveAttached();
}

void CEventHandler::ComputeLowAngerAtPlayerResponse(CEvent* event, CTask*,
                                                    CTask*) {
    int32 taskType = At<int16>(event, 0xE);
    if (taskType == 200) {
        m_pTaskEventResponse = nullptr;
    } else if (taskType == 0x1AB) {
        void* t = NewTask(0x38);
        CTaskSimpleDuck__CTaskSimpleDuck(t, 0, 0xFFFF, -1);
        m_pTaskEventResponse = static_cast<CTask*>(t);
    } else if (taskType == 0x3E8) {
        // Orig alokasi task dulu, baru FindPlayerPed (wave92
        // A/B 2026-12-19 @4 NewTask(80) sebelum FindPlayerPed);
        // MakeKillPedOnFoot(FindPlayerPed) membalik urutan sink.
        void* t = NewTask(0x50);
        CTaskComplexKillPedOnFoot__CTaskComplexKillPedOnFoot(
            t, FindPlayerPed(-1), -1, 0, 0, 0, 1);
        m_pTaskEventResponse = static_cast<CTask*>(t);
    } else if (taskType == 0x38F) {
        void* t = NewTask(0x50);
        CTaskComplexSmartFleeEntity__CTaskComplexSmartFleeEntity(
            t, FindPlayerPed(-1), false, g_SmartFleeSafeDist,
            g_SmartFleeTime, g_SmartFleeCheckPeriod,
            g_SmartFleeThreshold);
        m_pTaskEventResponse = static_cast<CTask*>(t);
    }
}

void CEventHandler::ComputeHighAngerAtPlayerResponse(CEvent* event, CTask*,
                                                     CTask*) {
    // Identical to LowAnger in this build (TERAMATI).
    ComputeLowAngerAtPlayerResponse(event, nullptr, nullptr);
}

void CEventHandler::ComputeOnFireResponse(CEvent*, CTask*, CTask*) {
    if (IsPlayer(m_pPed)) {
        if (CTaskManager__GetTaskSecondary(TaskMgr(m_pPed), 4))
            return;
        void* t = NewTask(0x20);
        CTaskSimplePlayerOnFire__CTaskSimplePlayerOnFire(t);
        m_pTaskSecondaryPartialAnim = reinterpret_cast<CTaskSimple*>(t);
    } else {
        void* t = NewTask(0x18);
        CTaskComplexOnFire__CTaskComplexOnFire(t);
        m_pTaskEventResponse = static_cast<CTask*>(t);
    }
}

void CEventHandler::ComputePedSoundQuietResponse(CEvent* event, CTask*,
                                                 CTask*) {
    void* source = VCall<void*>(event, 0x58); // GetSourceEntity
    if (!source)
        return;
    int32 taskType = At<int16>(event, 0xE);
    if (taskType == 200) {
        m_pTaskEventResponse = nullptr;
    } else if (taskType == 0x3A7) {
        void* t = NewTask(0x30);
        // Source entity fetched a second time (quirk).
        void* source2 = VCall<void*>(event, 0x58);
        CTaskComplexInvestigateDisturbance__CTaskComplexInvestigateDisturbance(
            t, reinterpret_cast<Vec3*>(static_cast<char*>(
                                           static_cast<void*>(event)) +
                                       0x28),
            source2);
        m_pTaskEventResponse = static_cast<CTask*>(t);
    }
}

void CEventHandler::ComputePedThreatBadlyLitResponse(CEvent* event, CTask*,
                                                     CTask*) {
    void* threat = At<void*>(event, 0x18);
    if (!threat)
        return;
    int32 taskType = At<int16>(event, 0xE);
    if (taskType == 200) {
        m_pTaskEventResponse = nullptr;
    } else if (taskType == 0x3A7) {
        void* t = NewTask(0x30);
        CTaskComplexInvestigateDisturbance__CTaskComplexInvestigateDisturbance(
            t, reinterpret_cast<Vec3*>(static_cast<char*>(
                                           static_cast<void*>(event)) +
                                       0x24),
            threat);
        m_pTaskEventResponse = static_cast<CTask*>(t);
    }
}

void CEventHandler::ComputeSeenCopResponse(CEvent* event, CTask*, CTask*) {
    void* cop = At<void*>(event, 0x18);
    if (!cop)
        return;
    int32 taskType = At<int16>(event, 0xE);
    if (taskType == 200)
        m_pTaskEventResponse = nullptr;
    else if (taskType == 0x3E8)
        m_pTaskEventResponse = MakeKillPedOnFoot(cop);
    else if (taskType == 0x38F)
        m_pTaskEventResponse = MakeSmartFlee(cop);
}

void CEventHandler::ComputeFireNearbyResponse(CEvent* event, CTask*,
                                              CTask*) {
    int32 taskType = At<int16>(event, 0xE);
    if (taskType == 200) {
        m_pTaskEventResponse = nullptr;
    } else if (taskType == 0x25C) {
        void* t = NewTask(0x20);
        CTaskComplexExtinguishFires__CTaskComplexExtinguishFires(t);
        m_pTaskEventResponse = static_cast<CTask*>(t);
    }
}

void CEventHandler::ComputeCarUpsideDownResponse(CEvent* event, CTask*,
                                                 CTask*) {
    if (!PedFlag(m_pPed, 8)) // bInVehicle
        return;
    void* vehicle = At<void*>(m_pPed, 0x708);
    if (!vehicle || vehicle != At<void*>(event, 0x10))
        return;
    void* t = NewTask(0x50);
    int32 delay = static_cast<int32>(
                      (std::rand() & 0xFFFF) * 1.52587890625e-05f * 300.0f) +
                  100;
    CTaskComplexLeaveCar__CTaskComplexLeaveCar(t, vehicle, 0, delay, true,
                                               false);
    m_pTaskEventResponse = static_cast<CTask*>(t);
}

void CEventHandler::ComputeObjectCollisionPassiveResponse(CEvent* event,
                                                          CTask*,
                                                          CTask* simplest) {
    void* object = At<void*>(event, 0x18);
    if (!object || PedFlag(m_pPed, 8) || !simplest)
        return;
    int32 moveState = At<int32>(event, 0x20);
    if (moveState == 1 || !IsGoTo(simplest))
        return;
    void* t = NewTask(0x68);
    CTaskComplexWalkRoundObject__CTaskComplexWalkRoundObject(
        t, moveState,
        reinterpret_cast<Vec3*>(static_cast<char*>(
                                    static_cast<void*>(simplest)) +
                                0x14),
        object);
    m_pTaskEventResponse = static_cast<CTask*>(t);
}

void CEventHandler::ComputeCreatePartnerTaskResponse(CEvent* event, CTask*,
                                                    CTask*) {
    void* partner = At<void*>(event, 0x18);
    if (!partner) {
        m_pTaskEventResponse = nullptr;
        return;
    }
    int32 type = At<int32>(event, 0x10);
    Vec3 zero{0.0f, 0.0f, 0.0f};
    if (type == 0) {
        void* t = NewTask(0x88);
        CTaskComplexPartnerDeal__CTaskComplexPartnerDeal(
            t, const_cast<char*>("CompPartnerTaskResp"), partner,
            At<uint8>(event, 0x20), At<float>(event, 0x24), zero);
        m_pTaskEventResponse = static_cast<CTask*>(t);
    } else if (type >= 1 && type <= 6) {
        void* t = NewTask(0x90);
        CTaskComplexPartnerGreet__CTaskComplexPartnerGreet(
            t, const_cast<char*>("CompPartnerTaskResp"), partner,
            At<uint8>(event, 0x20), At<float>(event, 0x24), type - 1, zero);
        m_pTaskEventResponse = static_cast<CTask*>(t);
    }
}

void CEventHandler::ComputeCopCarBeingStolenResponse(CEvent* event, CTask*,
                                                     CTask*) {
    void* criminal = At<void*>(event, 0x10);
    void* vehicle = At<void*>(event, 0x18);
    if (!criminal || !vehicle)
        return;
    if (At<void*>(m_pPed, 0x708) != vehicle || !PedFlag(m_pPed, 8))
        return;
    void* t = NewTask(0x50);
    CTaskComplexLeaveCar__CTaskComplexLeaveCar(t, vehicle, 0, 0, true,
                                               false);
    m_pTaskEventResponse = static_cast<CTask*>(t);
    if (IsPlayer(criminal)) {
        void* playerData = At<void*>(criminal, 0x540);
        void* wanted = playerData ? At<void*>(playerData, 0) : nullptr;
        CWanted__SetWantedLevelNoDrop(wanted, 1);
    }
}

void CEventHandler::ComputeVehicleDiedResponse(CEvent* event, CTask*,
                                               CTask*) {
    if (!At<void*>(event, 0x10))
        return;
    At<uint32>(m_pPed, 0x64) |= 0x20000000u;
    At<float>(m_pPed, 0x6AC) = 0.0f; // m_nHealth
    if (PedFlag(m_pPed, 8)) {
        if (void* vehicle = At<void*>(m_pPed, 0x708)) {
            if (At<int32>(vehicle, 0x734) == 9 ||
                At<int32>(vehicle, 0x738) == 2) {
                ComputeKnockOffBikeResponse(event, nullptr, nullptr);
                return;
            }
        }
    }
    void* t = NewTask(0x38);
    CTaskComplexDie__CTaskComplexDie(t, 0x33, 0, 15, 4.0f, 0.0f, false,
                                     false, 0, false);
    m_pTaskEventResponse = static_cast<CTask*>(t);
}

void CEventHandler::ComputeDangerResponse(CEvent* event, CTask*, CTask*) {
    void* danger = At<void*>(event, 0x18);
    if (!danger)
        return;
    int32 taskType = At<int16>(event, 0xE);
    if (taskType == 0x2D6 && PedFlag(m_pPed, 8)) {
        void* vehicle = At<void*>(m_pPed, 0x708);
        if (!reinterpret_cast<uintptr_t>(
                CVehicle__IsDriver(vehicle, m_pPed))) {
            m_pTaskEventResponse = nullptr;
            return;
        }
        void* t = NewTask(0x48);
        // Kecepatan konstanta rodata 40.0f (0x7390B4), bukan
        // field kendaraan +0xB4 (batch65 A/B b65_ev_danger:
        // orig 40.0, rev lama 12.5 dari seed vehicle+0xB4).
        CTaskComplexCarDriveMission__CTaskComplexCarDriveMission(
            t, vehicle, nullptr, 1, 2, 40.0f);
        At<void*>(t, 0) = g_VtblFleeScene + 0x10;
        m_pTaskEventResponse = static_cast<CTask*>(t);
        return;
    }
    if (taskType != 0x2D6 && taskType != 0x38F)
        return;
    void* t = NewTask(0x50);
    CTaskComplexSmartFleeEntity__CTaskComplexSmartFleeEntity(
        t, danger, true, 100000.0f, g_SmartFleeTime,
        g_SmartFleeCheckPeriod, g_SmartFleeThreshold);
    m_pTaskEventResponse = static_cast<CTask*>(t);
}

void CEventHandler::ComputeWaterCannonResponse(CEvent* event, CTask*,
                                               CTask*) {
    CPed__Say(m_pPed, 0x158, 0, 1.0f, 0, 0, 0);
    Vec3* vel = reinterpret_cast<Vec3*>(static_cast<char*>(
                                            static_cast<void*>(event)) +
                                        0x1C);
    int32 hitSide = static_cast<int32>(reinterpret_cast<uintptr_t>(
        CPedGeometryAnalyser__ComputePedHitSide(m_pPed, vel)));
    void* t = NewTask(0x28);
    CTaskComplexFallAndGetUp__CTaskComplexFallAndGetUp(t, hitSide, 0);
    m_pTaskEventResponse = static_cast<CTask*>(t);
    Vec3 force{0.0f, 0.0f, g_TimerStep + g_TimerStep};
    CPhysical__ApplyMoveForce(m_pPed, force);
    // m_vecMoveSpeed x/y at +0x68/+0x6C (TERAMATI).
    float& vx = At<float>(m_pPed, 0x68);
    float& vy = At<float>(m_pPed, 0x6C);
    vx = (vel->x * 0.6f + vx) * 0.5f;
    vy = (vel->y * 0.6f + vy) * 0.5f;
    float speed = std::sqrt(vx * vx + vy * vy);
    if (speed > 0.2f) {
        float scale = 0.2f / speed;
        vx = scale * vx;
        vy = scale * vy;
    }
}

void CEventHandler::ComputePotentialWalkIntoFireResponse(CEvent* event,
                                                         CTask*,
                                                         CTask* simplest) {
    if (!IsGoTo(simplest))
        return;
    int32 taskType = At<int16>(event, 0xE);
    Vec3* firePos = reinterpret_cast<Vec3*>(static_cast<char*>(
                                                static_cast<void*>(event)) +
                                            0x14);
    if (taskType == 200) {
        m_pTaskEventResponse = nullptr;
    } else if (taskType == 0x202) {
        void* t = NewTask(0x48);
        CTaskComplexWalkRoundFire__CTaskComplexWalkRoundFire(
            t, At<int32>(event, 0x28), firePos, At<float>(event, 0x24),
            reinterpret_cast<Vec3*>(static_cast<char*>(
                                        static_cast<void*>(simplest)) +
                                    0x14));
        m_pTaskEventResponse = static_cast<CTask*>(t);
    } else if (taskType == 0x38C) {
        void* t = NewTask(0x48);
        CTaskComplexFleePoint__CTaskComplexFleePoint(
            t, firePos, false, g_FleePointSafeDist, g_FleePointTime);
        m_pTaskEventResponse = static_cast<CTask*>(t);
    } else if (taskType == 0x38E) {
        void* t = NewTask(0x50);
        CTaskComplexSmartFleePoint__CTaskComplexSmartFleePoint(
            t, firePos, false, g_SmartFleePointSafeDist,
            g_SmartFleePointTime);
        m_pTaskEventResponse = static_cast<CTask*>(t);
    }
}

void CEventHandler::ComputeShotFiredWhizzedByResponse(CEvent* event, CTask*,
                                                      CTask* simplest) {
    if (!VCall<void*>(event, 0x58)) // GetSourceEntity
        return;
    int32 taskType = At<int16>(event, 0xE);
    if (taskType == 200) {
        m_pTaskEventResponse = nullptr;
        return;
    }
    if (taskType != 0x137)
        return;
    void* duck = nullptr;
    if (simplest && VCall<int32>(simplest, 0x28) == 0x19F &&
        At<int16>(simplest, 0x16) >= 0) {
        duck = simplest;
    } else if (CPedIntelligence__GetTaskDuck(PedIntel(m_pPed), true)) {
        // Orig memanggil GetTaskDuck tiga kali pada jalur valid
        // (cek ada, cek field +0x16, argumen RestartTask;
        // wave93 A/B 2026-12-19 @8 panggilan ketiga).
        if (At<int16>(CPedIntelligence__GetTaskDuck(PedIntel(m_pPed),
                                                    true),
                      0x16) >= 0)
            duck = CPedIntelligence__GetTaskDuck(PedIntel(m_pPed), true);
    }
    if (duck) {
        CTaskSimpleDuck__RestartTask(duck, m_pPed);
        m_pTaskEventResponse = nullptr;
        return;
    }
    void* t = NewTask(0x38);
    int32 duration = static_cast<int32>((std::rand() & 0xFFFF) *
                                        1.52587890625e-05f * 2000.0f) +
                     3000;
    CTaskSimpleDuck__CTaskSimpleDuck(t, 1, static_cast<uint16>(duration),
                                     1000);
    m_pTaskEventResponse = static_cast<CTask*>(t);
}

void CEventHandler::ComputeSeenPanickedPedResponse(CEvent* event, CTask*,
                                                   CTask*) {
    void* panicked = VCall<void*>(event, 0x58); // GetSourceEntity
    if (!panicked)
        return;
    void* intel = PedIntel(panicked);
    void* current = At<void*>(intel, 0x80); // handler passive
    if (!current)
        current = At<void*>(intel, 0x78); // handler active
    if (!current)
        return;
    void* source = VCall<void*>(current, 0x58);
    if (!source)
        return;
    int32 taskType = At<int16>(event, 0xE);
    if (taskType == 0x1AB) {
        void* t = NewTask(0x38);
        CTaskSimpleDuck__CTaskSimpleDuck(t, 0, 0xFFFF, -1);
        m_pTaskEventResponse = static_cast<CTask*>(t);
    } else if (taskType == 0x38D) {
        void* t = NewTask(0x50);
        CTaskComplexFleeEntity__CTaskComplexFleeEntity(
            t, source, true, 45.0f, g_FleeTime, g_FleeCheckPeriod,
            g_FleeThreshold);
        m_pTaskEventResponse = static_cast<CTask*>(t);
    } else if (taskType == 0x38F) {
        void* t = NewTask(0x50);
        CTaskComplexSmartFleeEntity__CTaskComplexSmartFleeEntity(
            t, source, true, 45.0f, g_SmartFleeTime,
            g_SmartFleeCheckPeriod, g_SmartFleeThreshold);
        m_pTaskEventResponse = static_cast<CTask*>(t);
    }
}

// ---- Helpers for the remaining Compute* responses ----
namespace {
int32 TaskTypeOf(CEvent* e) { return At<int16>(e, 0xE); }
bool WeaponMelee(void* ped) {
    int32 slot = At<int8>(ped, 0x8DC);
    void* w = static_cast<char*>(ped) + 0x730 + slot * 0x20;
    return reinterpret_cast<uintptr_t>(CWeapon__IsTypeMelee(w)) != 0;
}
CTask* MakeSmartFlee(void* e, bool away, float dist) {
    void* t = NewTask(0x50);
    CTaskComplexSmartFleeEntity__CTaskComplexSmartFleeEntity(
        t, e, away, dist < 0 ? g_SmartFleeSafeDist : dist, g_SmartFleeTime,
        g_SmartFleeCheckPeriod, g_SmartFleeThreshold);
    return static_cast<CTask*>(t);
}
CTask* MakeFlee(void* e, bool away = true, float dist = -1.0f) {
    void* t = NewTask(0x50);
    CTaskComplexFleeEntity__CTaskComplexFleeEntity(
        t, e, away, dist < 0 ? g_FleeSafeDist : dist, g_FleeTime,
        g_FleeCheckPeriod, g_FleeThreshold);
    return static_cast<CTask*>(t);
}
CTask* MakeFleeAny(void* e) {
    void* t = NewTask(0x70);
    CTaskComplexFleeAnyMeans__CTaskComplexFleeAnyMeans(
        t, e, true, g_SmartFleeSafeDist, g_SmartFleeTime,
        g_FleeAnyShootTime, g_FleeAnyShootRecover, g_FleeAnyStealCarDist,
        g_SmartFleeCheckPeriod, g_SmartFleeThreshold);
    return static_cast<CTask*>(t);
}
CTask* MakeKill(void* ped) {
    void* t = NewTask(0x50);
    CTaskComplexKillPedOnFoot__CTaskComplexKillPedOnFoot(t, ped, -1, 0, 0, 0,
                                                         1);
    return static_cast<CTask*>(t);
}
CTask* MakeKillCriminal(void* ped, bool b = false) {
    void* t = NewTask(0x38);
    CTaskComplexKillCriminal__CTaskComplexKillCriminal(t, ped, b);
    return static_cast<CTask*>(t);
}
CTask* MakeDuck(uint8 type = 0, uint16 dur = 0xFFFF, int16 a = -1) {
    void* t = NewTask(0x38);
    CTaskSimpleDuck__CTaskSimpleDuck(t, type, dur, a);
    return static_cast<CTask*>(t);
}
CTask* MakeAttractor(int32 taskType) {
    void* t = NewTask(0x20);
    if (taskType == 0x102) {
        CTaskComplexUseClosestFreeScriptedAttractor__CTaskComplexUseClosestFreeScriptedAttractor_2(
            t, false);
    } else {
        CTaskComplexUseClosestFreeScriptedAttractor__CTaskComplexUseClosestFreeScriptedAttractor(
            t, false);
        if (taskType == 0x105) {
            At<void*>(t, 0) = g_VtblAttractorRun + 0x10;
            At<int32>(t, 0x18) = 6;
        } else if (taskType == 0x106) {
            At<void*>(t, 0) = g_VtblAttractorSprint + 0x10;
            At<int32>(t, 0x18) = 7;
        }
    }
    return static_cast<CTask*>(t);
}
CTask* MakeLeaveCar(void* v, int32 door = 0, int32 a = 0, bool b = true,
                    bool c = false) {
    void* t = NewTask(0x50);
    CTaskComplexLeaveCar__CTaskComplexLeaveCar(t, v, door, a, b, c);
    return static_cast<CTask*>(t);
}
CTask* MakeDriveMission(void* v, void* target, int32 style, bool kill) {
    void* t = NewTask(0x48);
    CTaskComplexCarDriveMission__CTaskComplexCarDriveMission(
        t, v, target, style, 2, v ? At<float>(v, 0xB4) : 0.0f);
    At<void*>(t, 0) = (kill ? g_VtblKillPedMission : g_VtblFleeScene) + 0x10;
    return static_cast<CTask*>(t);
}
CTask* MakeSequence() {
    void* t = NewTask(0x70);
    CTaskComplexSequence__CTaskComplexSequence(t);
    return static_cast<CTask*>(t);
}
void SeqAdd(CTask* seq, CTask* t) {
    CTaskComplexSequence__AddTask(seq, t);
}
void LookAt(char* name, void* ped, void* ent, int32 dur = 500,
            int32 bone = 5) {
    IKChainManager_c__LookAt(g_ikChainMan, name, ped, ent, dur, bone,
                             nullptr, 1, 0.25f, 500, 3, 0);
}
Vec3* VecAt(void* p, uint32 off) {
    return reinterpret_cast<Vec3*>(static_cast<char*>(p) + off);
}
float Dist2D(void* a, void* b) {
    Vec3 pa = PosOf(a), pb = PosOf(b);
    float dx = pa.x - pb.x, dy = pa.y - pb.y;
    return std::sqrt(dx * dx + dy * dy);
}
} // namespace

void CEventHandler::ComputeDeadPedResponse(CEvent* event, CTask*, CTask*) {
    void* dead = At<void*>(event, 0x18);
    if (!dead)
        return;
    if (IsPlayer(m_pPed)) {
        // Urutan orig (disasm 0x455064): guard jarak dulu,
        // lalu GetTaskFighting, lalu IsLooking. Batch65
        // firstFail IsLooking@2 muncul karena PosOf lama
        // membaca +0x14 (heading seed test), bukan karena
        // urutan sink; posisi asli +0x8 membuat jarak seed
        // lama 0 sehingga orig lanjut ke fighting/looking.
        Vec3 a = PosOf(m_pPed), b = PosOf(dead);
        float dx = a.x - b.x, dy = a.y - b.y;
        if (dx * dx + dy * dy >= 0.5625f) // 0.75^2, TERAMATI constant
            return;
        if (CPedIntelligence__GetTaskFighting(PedIntel(m_pPed)))
            return;
        if (reinterpret_cast<uintptr_t>(
                IKChainManager_c__IsLooking(g_ikChainMan, m_pPed)) & 0xFF)
            return;
        // TheCamera active cam: index byte +0x5F, stride 0x228,
        // mode uint16 at cam+0x186; modes in mask are first-person.
        uint8 camIdx = At<uint8>(g_TheCamera, 0x5F);
        char* cam = g_TheCamera + camIdx * 0x228;
        uint16 mode = At<uint16>(cam, 0x186);
        if (mode <= 0x33 &&
            ((0x0008000460010180ULL >> mode) & 1ULL))
            return;
        if (reinterpret_cast<uintptr_t>(CCam__GetWeaponFirstPersonOn(
                cam + 0x178)) & 1)
            return;
        LookAt(const_cast<char*>("CompDeadPedResp"), m_pPed, dead, 500, 5);
        return;
    }
    switch (TaskTypeOf(event)) {
    case 200:
        m_pTaskEventResponse = nullptr;
        break;
    case 0x1AB:
        m_pTaskEventResponse = MakeDuck(0, 0xFFFF, -1);
        break;
    case 0x258: {
        void* t = NewTask(0x50);
        CTaskComplexInvestigateDeadPed__CTaskComplexInvestigateDeadPed(t,
                                                                        dead);
        m_pTaskEventResponse = static_cast<CTask*>(t);
        break;
    }
    case 0x38F:
        m_pTaskEventResponse = MakeSmartFlee(dead, true, g_SmartFleeSafeDist);
        break;
    default:
        break;
    }
}

void CEventHandler::ComputePedFriendResponse(CEvent* event, CTask*, CTask*) {
    int32 tt = TaskTypeOf(event);
    switch (tt) {
    case 200:
        m_pTaskEventResponse = nullptr;
        break;
    case 0x102:
    case 0x105:
    case 0x106:
        m_pTaskEventResponse = MakeAttractor(tt);
        break;
    case 0x51D: {
        if (CPedIntelligence__FindTaskByType(PedIntel(m_pPed), 0x51D))
            return;
        if (At<uint8>(m_pPed, 0x585) & 1) // bInVehicle byte (TERAMATI)
            return;
        void* t = NewTask(0x40);
        CTaskComplexProstituteSolicit__CTaskComplexProstituteSolicit(
            t, At<void*>(event, 0x18));
        m_pTaskEventResponse = static_cast<CTask*>(t);
        break;
    }
    default:
        break;
    }
}

void CEventHandler::ComputeSpecialResponse(CEvent* event, CTask*, CTask*) {
    int32 tt = TaskTypeOf(event);
    void* vehicle = At<void*>(m_pPed, 0x708);
    switch (tt) {
    case 200:
    case 0x451:
        m_pTaskEventResponse = nullptr;
        break;
    case 0x102:
    case 0x105:
    case 0x106:
        m_pTaskEventResponse = MakeAttractor(tt);
        break;
    case 0x2C0: // leave car (jump-table range 0x2C0..0x2D6, TERAMATI)
        if (vehicle)
            m_pTaskEventResponse = MakeLeaveCar(vehicle, 0, 0, true, false);
        break;
    case 0x2D1: // leave car and flee
        if (vehicle) {
            Vec3 pos = PosOf(FindPlayerPed(-1));
            void* t = NewTask(0x38);
            CTaskComplexLeaveCarAndFlee__CTaskComplexLeaveCarAndFlee(
                t, vehicle, &pos, 0, 0, false);
            m_pTaskEventResponse = static_cast<CTask*>(t);
        }
        break;
    case 0x2D2: // leave car and wander
        if (vehicle) {
            void* t = NewTask(0x30);
            CTaskComplexLeaveCarAndWander__CTaskComplexLeaveCarAndWander(
                t, vehicle, 0, 0, true);
            m_pTaskEventResponse = static_cast<CTask*>(t);
        }
        break;
    case 0x2D6: // car drive mission flee scene, no vehicle (quirk)
        m_pTaskEventResponse = MakeDriveMission(nullptr, nullptr, 1, false);
        break;
    case 0x38E: {
        Vec3 pos = PosOf(FindPlayerPed(-1));
        void* t = NewTask(0x50);
        CTaskComplexSmartFleePoint__CTaskComplexSmartFleePoint(
            t, &pos, false, 1000.0f, 100000);
        m_pTaskEventResponse = static_cast<CTask*>(t);
        break;
    }
    case 0x38F:
        m_pTaskEventResponse =
            MakeSmartFlee(FindPlayerPed(-1), false, g_SmartFleeSafeDist);
        break;
    case 0x3E8:
        m_pTaskEventResponse = MakeKill(FindPlayerPed(-1));
        break;
    case 0x44D: {
        void* t = NewTask(0x40);
        CTaskComplexArrestPed__CTaskComplexArrestPed(t, FindPlayerPed(-1));
        m_pTaskEventResponse = static_cast<CTask*>(t);
        break;
    }
    default:
        break;
    }
}

void CEventHandler::ComputeGotKnockedOverByCarResponse(CEvent* event,
                                                       CTask*, CTask*) {
    void* vehicle = At<void*>(event, 0x18);
    if (!vehicle)
        return;
    void* driver = At<void*>(vehicle, 0x5A0); // CVehicle driver (TERAMATI)
    int32 tt = TaskTypeOf(event);
    if (tt == 200) {
        m_pTaskEventResponse = nullptr;
    } else if (tt == 0x38F) {
        m_pTaskEventResponse = MakeSmartFlee(driver ? driver : vehicle, false, g_SmartFleeSafeDist);
    } else if (tt == 0x3E8) {
        if (!driver)
            return;
        // IsKillTaskAppropriate inlined (TERAMATI): created-by-mission
        // byte ped+0x548 == 2, else melee check both ways.
        bool kill = At<uint8>(m_pPed, 0x548) == 2 || !WeaponMelee(m_pPed) ||
                    WeaponMelee(driver);
        m_pTaskEventResponse = kill ? MakeKill(driver)
                                    : MakeSmartFlee(driver, false, g_SmartFleeSafeDist);
    } else if (tt == 0x451) {
        if (!driver)
            return;
        m_pTaskEventResponse = IsPlayer(driver)
                                   ? nullptr
                                   : MakeKillCriminal(driver, false);
    }
}

bool CEventHandler::IsKillTaskAppropriate(CPed* ped1, CPed* ped2,
                                          const CEvent&) {
    if (At<uint8>(ped1, 0x548) == 2) // created by mission (TERAMATI)
        return true;
    return !WeaponMelee(ped1) || WeaponMelee(ped2);
}

void CEventHandler::RegisterKill(const CPed* ped, const CEntity* inflictedBy,
                                 eWeaponType weaponUsed, bool wasHeadShot) {
    if (!ped)
        return;
    // Exact decode 0x45A298 (TERAMATI): entity type is
    // (byte +0x5A) & 7; 3 = ped, 2 = vehicle. Every path
    // that is not player-ped / player-vehicle falls through
    // to CDarkel::RegisterKillNotByPlayer (the old body
    // dropped it and called FindPlayerVehicle for ped
    // inflictors, r6 handler_5b crash).
    void* by = const_cast<CEntity*>(inflictedBy);
    if (by) {
        const int32 type = At<uint8>(by, 0x5A) & 7;
        if (type == 3 && by != ped && IsPlayer(by)) {
            char* info = g_Players + g_PlayerInFocus * 0x1D8;
            At<int32>(info, 0x17C) += 10;
            At<float>(info, 0x184) += 5.0f;
            CDarkel__RegisterKillByPlayer(
                const_cast<CPed*>(ped),
                static_cast<int32>(weaponUsed), wasHeadShot,
                At<int32>(by, 0x720));
            CPedGroups__RegisterKillByPlayer();
            return;
        }
        if (type == 2 && by == FindPlayerVehicle(-1, false)) {
            CStats__IncrementStat(0x79, 1.0f);
            return;
        }
    }
    CDarkel__RegisterKillNotByPlayer(
        const_cast<CPed*>(ped), static_cast<int32>(weaponUsed));
}

void CEventHandler::ComputeVehiclePotentialPassiveCollisionResponse(
    CEvent* event, CTask*, CTask* simplest) {
    // Badan orig (disasm 0x455A0C, batch65 A/B w92_ev_passive
    // @6): vehicle/simplest null return; bInVehicle return
    // SEBELUM IsGoToTask; moveState event ==1 return;
    // GetPedsGroup ada -> moveState dipaksa 6 (bukan 4);
    // IsPedGoingForCarDoor; NewTask 0x70 (bukan 0x48). Guard
    // simplest+0x10 lama tidak ada di orig.
    void* vehicle = At<void*>(event, 0x18);
    if (!vehicle || !simplest)
        return;
    if (PedFlag(m_pPed, 8)) // bInVehicle
        return;
    if (!IsGoTo(simplest))
        return;
    int32 moveState = At<int32>(event, 0x20);
    if (moveState == 1)
        return;
    if (CPedGroups__GetPedsGroup(m_pPed))
        moveState = 6;
    bool goingForDoor = reinterpret_cast<uintptr_t>(
                            CPedIntelligence__IsPedGoingForCarDoor(
                                PedIntel(m_pPed))) & 1;
    void* t = NewTask(0x70);
    CTaskComplexWalkRoundCar__CTaskComplexWalkRoundCar(
        t, moveState, VecAt(simplest, 0x14), vehicle, goingForDoor, 0);
    m_pTaskEventResponse = static_cast<CTask*>(t);
}

void CEventHandler::ComputePotentialPedCollideResponse(CEvent* event, CTask*,
                                                       CTask* simplest) {
    // Badan orig (disasm 0x4563DC, batch65 A/B w93_ev_collide
    // @4: tt 0x4B0/0x1F4 lama bukan cabang apa pun): IsGoToTask
    // tanpa syarat sesudah guard other (simplest null pun
    // dipanggil); moveState = goTo ? event+0x28 : 4; dispatch
    // tt 0x4B9 partner-shove (NewTask 0x88), tt 0x395 avoid
    // (NewTask 0x70), tt 200 null, selain itu diam.
    void* other = At<void*>(event, 0x20);
    if (!other)
        return;
    bool goTo = (reinterpret_cast<uintptr_t>(
                     CTask__IsGoToTask(simplest)) & 0xFF) != 0;
    int32 moveState = goTo ? At<int32>(event, 0x28) : 4;
    int32 tt = TaskTypeOf(event);
    if (tt == 0x4B9) {
        void* t = NewTask(0x88);
        Vec3 zero{0, 0, 0};
        CTaskComplexPartnerShove__CTaskComplexPartnerShove(
            t, const_cast<char*>("CompPotPedCollResp"), other, true, 0.5f, 1,
            zero);
        m_pTaskEventResponse = static_cast<CTask*>(t);
    } else if (tt == 0x395) {
        void* gang = CTaskManager__FindActiveTaskByType(TaskMgr(m_pPed),
                                                        0x4B7);
        if (moveState >= 5 && gang) {
            void* leader = At<void*>(gang, 0x20);
            if (leader) {
                // Leader player: moveState dari field +0x550;
                // selain itu GetMoveStateFromGoToTask intel
                // leader (+0x538), bukan intel ped sendiri.
                int32 leaderState =
                    At<void*>(leader, 0x540)
                        ? At<int32>(leader, 0x550)
                        : static_cast<int32>(reinterpret_cast<uintptr_t>(
                              CPedIntelligence__GetMoveStateFromGoToTask(
                                  At<void*>(leader, 0x538))));
                void* nearTask = CTaskManager__FindActiveTaskByType(
                    TaskMgr(m_pPed), 0x38B);
                if (leaderState <= 5 && nearTask) {
                    Vec3 a = PosOf(leader), b = PosOf(m_pPed);
                    float dx = a.x - b.x, dy = a.y - b.y;
                    float r = At<float>(nearTask, 0x2C);
                    // Orig: dist2 - r*r < r*r (fcmp lt).
                    if (dx * dx + dy * dy - r * r < r * r)
                        moveState = 4;
                }
            }
        }
        void* t = NewTask(0x70);
        CTaskComplexAvoidOtherPedWhileWandering__CTaskComplexAvoidOtherPedWhileWandering(
            t, other, VecAt(event, 0x14), moveState);
        m_pTaskEventResponse = static_cast<CTask*>(t);
        if (gang)
            At<uint8>(t, 0x6C) |= 4;
    } else if (tt == 200) {
        m_pTaskEventResponse = nullptr;
    }
}

void CEventHandler::ComputeScriptCommandResponse(CEvent* event, CTask*,
                                                 CTask*) {
    void* tm = TaskMgr(m_pPed);
    int32 idx = At<int32>(event, 0x10) == 0 ? 0 : 3; // primary index
    void* primary = At<void*>(tm, idx * 8);
    if (primary &&
        !VCall<bool>(primary, 0x38, static_cast<void*>(m_pPed), 1,
                     static_cast<void*>(event))) {
        VCall<void>(primary, 0x38, static_cast<void*>(m_pPed), 0,
                    static_cast<void*>(event));
        void* group = static_cast<char*>(PedIntel(m_pPed)) + 0xC8;
        void* added = CEventGroup__Add(group, event, false);
        if (void* rec =
                CPedScriptedTaskRecord__GetRecordAssociatedWithEvent(event))
            VCall<void>(rec, 0x10, added); // AssociateWithEvent (slot approx)
    } else {
        void* task = At<void*>(event, 0x18);
        CTaskManager__ClearTaskEventResponse(tm);
        CTaskManager__SetTask(tm, task, idx, true);
        if (void* rec =
                CPedScriptedTaskRecord__GetRecordAssociatedWithEvent(event))
            VCall<void>(rec, 0x18, task); // AssociateWithTask (slot approx)
    }
}

void CEventHandler::ComputeBuildingCollisionResponse(CEvent* event,
                                                     CTask* active,
                                                     CTask* simplest) {
    void* building = At<void*>(event, 0x18);
    int32 moveState = At<int16>(event, 0x10);
    if (!active || !building || moveState == 0)
        return;
    void* tm = TaskMgr(m_pPed);
    void* kill = CPedIntelligence__FindTaskByType(PedIntel(m_pPed), 0x3E8);
    void* seek = CPedIntelligence__FindTaskByType(PedIntel(m_pPed), 0x3E9);
    void* enterWait = CPedIntelligence__FindTaskByType(PedIntel(m_pPed),
                                                       0x3EA);
    (void)tm;
    bool headOn = reinterpret_cast<uintptr_t>(
                      CEventBuildingCollision__IsHeadOnCollision(event,
                                                                 m_pPed)) != 0;
    Vec3* normal = VecAt(event, 0x20);
    Vec3* pos = VecAt(event, 0x2C);
    if (reinterpret_cast<uintptr_t>(
            CEventBuildingCollision__CanTreatBuildingAsObject(building))) {
        if (IsGoTo(simplest)) {
            void* t = NewTask(0x40);
            CTaskComplexWalkRoundObject__CTaskComplexWalkRoundObject(
                t, moveState, VecAt(simplest, 0x14), building);
            m_pTaskEventResponse = static_cast<CTask*>(t);
        }
        return;
    }
    if (PedFlag(m_pPed, 0) && normal->z > g_BuildingNormalZ)
        return;
    void* killTarget = kill ? At<void*>(kill, 0x18) : nullptr;
    if (!IsGoTo(simplest) && !killTarget) {
        if (headOn &&
            !reinterpret_cast<uintptr_t>(
                CPedGeometryAnalyser__CanPedJumpObstacle(m_pPed, building,
                                                         normal, pos)) &&
            moveState > 2) {
            void* t = NewTask(0x18);
            CTaskSimpleHitHead__CTaskSimpleHitHead(t);
            m_pTaskEventResponse = static_cast<CTask*>(t);
            return;
        }
    }
    auto walkRound = [&](void* around) {
        void* t = NewTask(0x58);
        if (around) {
            Vec3 zero{0, 0, 0};
            CTaskComplexWalkRoundBuildingAttempt__CTaskComplexWalkRoundBuildingAttempt(
                t, moveState, around, &zero, pos, normal, headOn);
        } else {
            CTaskComplexWalkRoundBuildingAttempt__CTaskComplexWalkRoundBuildingAttempt_2(
                t, moveState, VecAt(simplest, 0x14), pos, normal, headOn);
        }
        m_pTaskEventResponse = static_cast<CTask*>(t);
    };
    if (!headOn) {
        if (kill)
            walkRound(killTarget);
        else if (seek)
            walkRound(At<void*>(seek, 0x18));
        return;
    }
    if (!seek && !kill && !enterWait && (std::rand() % 15) != 0) {
        walkRound(nullptr);
        return;
    }
    if (reinterpret_cast<uintptr_t>(CPedGeometryAnalyser__CanPedJumpObstacle(
            m_pPed, building, normal, pos))) {
        if (moveState > 2) {
            void* t = NewTask(0x20);
            CTaskComplexMoveBackAndJump__CTaskComplexMoveBackAndJump(t);
            m_pTaskEventResponse = static_cast<CTask*>(t);
        } else {
            void* t = NewTask(0x20);
            CTaskComplexJump__CTaskComplexJump(t, 0);
            m_pTaskEventResponse = static_cast<CTask*>(t);
        }
        return;
    }
    void* target = nullptr;
    if (kill) {
        if (!killTarget)
            return;
        if (reinterpret_cast<uintptr_t>(
                CPedGeometryAnalyser__CanPedTargetPed(m_pPed, killTarget,
                                                      true)))
            return;
        walkRound(killTarget);
        return;
    }
    if (seek) {
        target = At<void*>(seek, 0x18);
    } else if (!enterWait) {
        walkRound(nullptr);
        return;
    } else if (void* car = At<void*>(enterWait, 0x18)) {
        target = At<void*>(car, 0x5A0);
    }
    if (!target)
        return;
    if (g_GangFollowerUseClimbing &&
        reinterpret_cast<uintptr_t>(CPedGroups__IsInPlayersGroup(m_pPed))) {
        Vec3 climbPos{};
        float heading = 0;
        uint8 surface = 0;
        if (void* ent = CTaskSimpleClimb__TestForClimb(m_pPed, &climbPos,
                                                       &heading, &surface,
                                                       true)) {
            void* t = NewTask(0x38);
            int8 mode = (climbPos.z - PosOf(m_pPed).z < g_ClimbMinStretch)
                            ? 0
                            : 1;
            CTaskSimpleClimb__CTaskSimpleClimb(t, ent, &climbPos, heading,
                                               surface, mode, true);
            m_pTaskEventResponse = static_cast<CTask*>(t);
            return;
        }
    }
    if (!reinterpret_cast<uintptr_t>(
            IKChainManager_c__IsLooking(g_ikChainMan, m_pPed)))
        LookAt(const_cast<char*>("CompBldgCollResp"), m_pPed, target, 3000,
               5);
    walkRound(target);
}

void CEventHandler::ComputeVehicleCollisionResponse(CEvent* event, CTask*,
                                                    CTask* simplest) {
    void* vehicle = At<void*>(event, 0x18);
    if (!vehicle)
        return;
    // bPushedAlongByCar clear/set in ped flags word +0x588 (approx bit).
    At<uint32>(m_pPed, 0x588) &= ~0x800u;
    if (At<uint8>(event, 0x10)) { // forceReaction / evade by hit side
        Vec3 dir{};
        CTaskComplexHitPedWithCar__ComputeEvasiveStepMoveDir(m_pPed, vehicle);
        void* t = NewTask(0x30);
        CTaskComplexEvasiveStep__CTaskComplexEvasiveStep(t, vehicle, &dir);
        m_pTaskEventResponse = static_cast<CTask*>(t);
        return;
    }
    Vec3 vel = At<Vec3>(vehicle, 0x68);
    float velSq = vel.x * vel.x + vel.y * vel.y + vel.z * vel.z;
    float impulse = At<float>(event, 0x14);
    if (velSq >= 0.25f) {
        At<uint32>(m_pPed, 0x588) |= 0x800u;
        if (IsPlayer(m_pPed) && impulse > g_VehCollMaxPlayerImpulse)
            impulse = g_VehCollMaxPlayerImpulse;
        void* t = NewTask(0x38);
        CTaskComplexHitPedWithCar__CTaskComplexHitPedWithCar(t, vehicle,
                                                             impulse);
        m_pTaskEventResponse = static_cast<CTask*>(t);
        return;
    }
    if ((!IsPlayer(m_pPed) || At<void*>(TaskMgr(m_pPed), 0)) &&
        IsGoTo(simplest)) {
        if (reinterpret_cast<uintptr_t>(
                CPedGeometryAnalyser__CanPedJumpObstacle_2(m_pPed, vehicle)) &&
            At<void*>(m_pPed, 0x6F0) == vehicle) {
            void* t = NewTask(0x20);
            CTaskComplexJump__CTaskComplexJump(t, 0);
            m_pTaskEventResponse = static_cast<CTask*>(t);
            return;
        }
        int32 moveState = At<int8>(event, 0x38);
        if (CPedGroups__GetPedsGroup(m_pPed))
            moveState = 4;
        bool going = reinterpret_cast<uintptr_t>(
                         CPedIntelligence__IsPedGoingForCarDoor(
                             PedIntel(m_pPed))) != 0;
        void* t = NewTask(0x48);
        CTaskComplexWalkRoundCar__CTaskComplexWalkRoundCar(
            t, moveState, VecAt(simplest, 0x14), vehicle, going,
            At<int8>(event, 0x39));
        m_pTaskEventResponse = static_cast<CTask*>(t);
        return;
    }
    if (IsPlayer(m_pPed) && !PedFlag(m_pPed, 9)) {
        void* driver = At<void*>(vehicle, 0x5A0);
        if (!driver) {
            LookAt(const_cast<char*>("CompVehicleCollResp"), m_pPed, vehicle,
                   800, -1);
            return;
        }
        CPlayerPed__AnnoyPlayerPed(m_pPed, false);
        LookAt(const_cast<char*>("CompVehicleCollResp"), m_pPed, vehicle,
               1300, -1);
        int32 weapon = At<int32>(reinterpret_cast<char*>(m_pPed) + 0x730 +
                                     At<int8>(m_pPed, 0x8DC) * 0x20,
                                 0);
        if (weapon <= 1 || weapon == 4 || weapon == 5) {
            void* t = NewTask(0x20);
            CTaskSimpleShakeFist__CTaskSimpleShakeFist(t);
            m_pTaskSecondaryPartialAnim = reinterpret_cast<CTaskSimple*>(t);
        }
        return;
    }
    if (velSq >= 1e-6f) {
        void* t = NewTask(0x38);
        CTaskComplexHitPedWithCar__CTaskComplexHitPedWithCar(t, vehicle,
                                                             impulse);
        m_pTaskEventResponse = static_cast<CTask*>(t);
    }
}

void CEventHandler::ComputeVehicleOnFireResponse(CEvent* event, CTask* active,
                                                 CTask* simplest) {
    void* vehicle = At<void*>(event, 0x18);
    if (!vehicle)
        return;
    void* myVehicle = At<void*>(m_pPed, 0x708);
    if (At<float>(vehicle, 0x4C0) <= 0.0f && PedFlag(m_pPed, 8)) {
        if (myVehicle && (At<int32>(myVehicle, 0x734) == 9 ||
                          At<int32>(myVehicle, 0x738) == 2)) {
            ComputeKnockOffBikeResponse(event, active, simplest);
            return;
        }
        void* t = NewTask(0x38);
        CTaskComplexDie__CTaskComplexDie(t, 0x33, 0, 15, 4.0f, 0.0f, false,
                                         false, 0, false);
        m_pTaskEventResponse = static_cast<CTask*>(t);
        return;
    }
    auto leaveAny = [&](bool flee) {
        void* t = NewTask(0x30);
        CTaskComplex__CTaskComplex(t);
        At<void*>(t, 0) = g_VtblLeaveAnyCar + 0x10;
        At<int32>(t, 0x18) = 0;
        At<int32>(t, 0x1C) = 0;
        At<uint8>(t, 0x20) = flee ? 1 : 0;
        return static_cast<CTask*>(t);
    };
    switch (TaskTypeOf(event)) {
    case 0x2C0:
        m_pTaskEventResponse = leaveAny(false);
        break;
    case 0x2D1: {
        CTask* seq = MakeSequence();
        SeqAdd(seq, leaveAny(true));
        SeqAdd(seq, MakeSmartFlee(vehicle, false, 15.0f));
        m_pTaskEventResponse = seq;
        break;
    }
    case 0x2D2: {
        CTask* seq = MakeSequence();
        SeqAdd(seq, leaveAny(false));
        m_pTaskEventResponse = seq;
        break;
    }
    case 0x2D6:
        if (myVehicle && reinterpret_cast<uintptr_t>(CVehicle__IsDriver(
                             myVehicle, m_pPed)))
            m_pTaskEventResponse = MakeDriveMission(myVehicle, nullptr, 1,
                                                    false);
        else
            m_pTaskEventResponse = MakeSmartFlee(myVehicle, false, 60.0f);
        break;
    case 0x38D:
        m_pTaskEventResponse = MakeFlee(vehicle, false, 15.0f);
        break;
    case 0x38F:
        m_pTaskEventResponse = MakeSmartFlee(myVehicle, false, 15.0f);
        break;
    default:
        break;
    }
}

void CEventHandler::ComputeVehiclePotentialCollisionResponse(CEvent* event,
                                                             CTask*,
                                                             CTask*) {
    void* vehicle = At<void*>(event, 0x18);
    if (!vehicle || PedFlag(m_pPed, 8))
        return;
    Vec3 pedPos = PosOf(m_pPed);
    Vec3 corners[4]{};
    Vec3 planes[4]{};
    float dots[4]{};
    CPedGeometryAnalyser__ComputeEntityBoundingBoxCorners(pedPos.z, vehicle,
                                                          corners);
    CPedGeometryAnalyser__ComputeEntityBoundingBoxPlanes(pedPos.z, vehicle,
                                                         planes, dots);
    Vec3 dir{};
    CPedGeometryAnalyser__ComputeMoveDirToAvoidEntity(m_pPed, vehicle, &dir);
    Vec3 vel = At<Vec3>(vehicle, 0x68);
    float speedSq = vel.x * vel.x + vel.y * vel.y;
    if (IsPlayer(m_pPed)) {
        if (Dist2D(m_pPed, vehicle) < 3.0f &&
            !reinterpret_cast<uintptr_t>(
                IKChainManager_c__IsLooking(g_ikChainMan, m_pPed))) {
            CPlayerPed__AnnoyPlayerPed(m_pPed, false);
            LookAt(const_cast<char*>("CompVhclPotCollResp"), m_pPed, vehicle,
                   1500, -1);
            if (WeaponMelee(m_pPed)) {
                void* t = NewTask(0x20);
                CTaskSimpleShakeFist__CTaskSimpleShakeFist(t);
                m_pTaskSecondaryPartialAnim = reinterpret_cast<CTaskSimple*>(t);
            }
        }
        return;
    }
    if (speedSq <= 0.0025f)
        return;
    float rnd = (std::rand() & 0xFFFF) * 1.52587890625e-05f;
    float evadeChance = speedSq <= 0.09f ? 0.1f : 0.2f;
    if (rnd < evadeChance) {
        m_pTaskEventResponse = MakeHandsUp(3000);
    } else if (rnd < 0.5f) {
        void* t = NewTask(0x30);
        CTaskComplexEvasiveStep__CTaskComplexEvasiveStep(t, vehicle, &dir);
        m_pTaskEventResponse = static_cast<CTask*>(t);
    } else {
        void* t = NewTask(0x38);
        CTaskComplexEvasiveDiveAndGetUp__CTaskComplexEvasiveDiveAndGetUp_2(
            t, vehicle, 0, &dir, true);
        m_pTaskEventResponse = static_cast<CTask*>(t);
    }
    // Horn / player-driver branch (TERAMATI calls): flee or shake fist.
    if (!m_pTaskEventResponse && At<int32>(vehicle, 0x5B0) != 0) {
        int32 r = std::rand() % 1000;
        if (r < 25) {
            m_pTaskEventResponse = MakeFlee(vehicle, false, 60.0f);
        } else if (r < 100) {
            CTask* seq = MakeSequence();
            Vec3 vp = PosOf(vehicle);
            float heading = CGeneral__LimitRadianAngle(
                CGeneral__GetRadianAngleBetweenPoints(vp.x, vp.y, pedPos.x,
                                                      pedPos.y));
            void* h = NewTask(0x28);
            CTaskSimpleAchieveHeading__CTaskSimpleAchieveHeading(
                h, heading, g_HeadingTolerance, g_HeadingChangeRateFrac);
            SeqAdd(seq, static_cast<CTask*>(h));
            void* s = NewTask(0x20);
            CTaskSimpleShakeFist__CTaskSimpleShakeFist(s);
            SeqAdd(seq, static_cast<CTask*>(s));
            m_pTaskEventResponse = seq;
        } else if (r < 400) {
            LookAt(const_cast<char*>("CompVhclPotCollResp"), m_pPed, vehicle,
                   1300, -1);
        }
    }
}

namespace {
Vec3 ForwardOf(void* e) {
    if (void* mat = At<void*>(e, 0x18))
        return At<Vec3>(mat, 0x10);
    float h = At<float>(e, 0x6C4);
    return {-std::sin(h), std::cos(h), 0};
}
CTask* MakeRouteRound(void* ped, void* other, CTask* simplest) {
    char route[0x80]{};
    CPedGeometryAnalyser__ComputeRouteRoundEntityBoundingBox(
        ped, other, VecAt(simplest, 0x14), route, 0);
    void* t = NewTask(0x70);
    CTaskComplexFollowPointRoute__CTaskComplexFollowPointRoute(
        t, 2, route, 0, g_FollowTargetRadius, g_FollowSlowDownDist, false,
        true, true);
    return static_cast<CTask*>(t);
}
CTask* MakeEvasive(void* other, Vec3 dir) {
    float m = std::sqrt(dir.x * dir.x + dir.y * dir.y);
    if (m > 0) { dir.x /= m; dir.y /= m; }
    dir.z = 0;
    void* t = NewTask(0x30);
    CTaskComplexEvasiveStep__CTaskComplexEvasiveStep(t, other, &dir);
    return static_cast<CTask*>(t);
}
bool FallOver(void* ped, void* other) {
    float a = At<float>(At<void*>(ped, 0x728), 0x2C);
    float b = At<float>(At<void*>(other, 0x728), 0x2C);
    return (a > 1.5f && b > 1.5f) ? a > b : a > 1.5f;
}
} // namespace

void CEventHandler::ComputePedCollisionWithPedResponse(CEvent* event, CTask*,
                                                       CTask* simplest) {
    void* other = At<void*>(event, 0x18);
    if (!other)
        return;
    Vec3 a = PosOf(m_pPed), b = PosOf(other);
    Vec3 to{b.x - a.x, b.y - a.y, 0};
    Vec3 fwd = ForwardOf(m_pPed), ofwd = ForwardOf(other);
    bool inFront = to.x * fwd.x + to.y * fwd.y >= 0;
    bool facing = to.x * ofwd.x + to.y * ofwd.y <= 0;
    int32 move = At<int16>(event, 0x38);
    int32 otherMove = At<int16>(event, 0x3A);
    auto say = [&] {
        m_pTaskSecondarySay =
            reinterpret_cast<CTaskSimple*>(MakeSay(0xFFFF001C, -1));
    };
    auto look = [&] {
        LookAt(const_cast<char*>("CompPedCollPedResp"), m_pPed, other, 2000,
               5);
    };
    if (void* grp = CPedGroups__GetPedsGroup(m_pPed)) {
        void* leader = CPedGroupMembership__GetLeader(grp);
        void* otherGrp = CPedGroups__GetPedsGroup(other);
        void* otherLeader =
            otherGrp ? CPedGroupMembership__GetLeader(otherGrp) : nullptr;
        bool same = grp == otherGrp;
        if (same) {
            if (other == leader)
                At<uint32>(other, 0x588) |= 0x400u;
            if (m_pPed == leader)
                At<uint32>(m_pPed, 0x588) |= 0x400u;
        }
        if (IsPlayer(other)) {
            say();
            return;
        }
        if (move != 1 && otherMove != 1)
            return;
        if (otherGrp && !same) {
            if ((std::rand() & 0xFFFF) * 1.52587890625e-05f < 0.25f) {
                float r = (std::rand() & 0xFFFF) * 1.52587890625e-05f;
                if (r < 0.33f)
                    look();
                else if (r < 0.66f)
                    say();
            }
        } else if (same && other != otherLeader && leader) {
            return;
        }
        m_pTaskEventResponse = MakeEvasive(other, {fwd.x, -fwd.y, 0});
        return;
    }
    auto hitSide = [&] {
        return static_cast<int32>(reinterpret_cast<uintptr_t>(
            CPedGeometryAnalyser__ComputeEntityHitSide(other, m_pPed)));
    };
    if (move == 2) {
        if (otherMove <= 1) {
            if (!inFront) { look(); say(); return; }
            say();
            if (IsGoTo(simplest))
                m_pTaskEventResponse = MakeRouteRound(m_pPed, other, simplest);
            return;
        }
        if (otherMove == 2) {
            if (!inFront) {
                if (facing) { look(); say(); }
                return;
            }
            look(); say();
            if (IsGoTo(simplest))
                m_pTaskEventResponse = MakeRouteRound(m_pPed, other, simplest);
            return;
        }
    } else if (move >= 4 && otherMove >= 4) {
        if (inFront && facing) {
            if (FallOver(m_pPed, other)) {
                void* t = NewTask(0x28);
                CTaskComplexFallAndGetUp__CTaskComplexFallAndGetUp(t, hitSide(),
                                                                   0);
                m_pTaskEventResponse = static_cast<CTask*>(t);
                return;
            }
            say(); look();
            void* t = NewTask(0x20);
            CTaskComplexHitResponse__CTaskComplexHitResponse(t, hitSide());
            m_pTaskEventResponse = static_cast<CTask*>(t);
            return;
        }
        if (inFront || facing) { say(); look(); }
        return;
    } else if (move <= 1 && otherMove >= 2 && facing) {
        if (otherMove >= 4 && FallOver(m_pPed, other)) {
            void* t = NewTask(0x28);
            CTaskComplexFallAndGetUp__CTaskComplexFallAndGetUp(t, hitSide(), 0);
            m_pTaskEventResponse = static_cast<CTask*>(t);
            return;
        }
        say(); look();
        if (otherMove != 2) {
            void* t = NewTask(0x20);
            CTaskComplexHitResponse__CTaskComplexHitResponse(t, hitSide());
            m_pTaskEventResponse = static_cast<CTask*>(t);
        }
        return;
    }
    if (otherMove <= 1 && move >= 2 && facing) {
        say(); look();
        if (move != 2) {
            void* t = NewTask(0x20);
            CTaskComplexHitResponse__CTaskComplexHitResponse(t, hitSide());
            m_pTaskEventResponse = static_cast<CTask*>(t);
        }
    }
}

void CEventHandler::ComputePedCollisionWithPlayerResponse(CEvent* event,
                                                          CTask* active,
                                                          CTask* simplest) {
    void* other = At<void*>(event, 0x18);
    if (!other)
        return;
    Vec3 a = PosOf(m_pPed), b = PosOf(other);
    Vec3 to{b.x - a.x, b.y - a.y, 0};
    Vec3 fwd = ForwardOf(m_pPed), ofwd = ForwardOf(other);
    bool inFront = to.x * fwd.x + to.y * fwd.y >= 0;
    bool facing = to.x * ofwd.x + to.y * ofwd.y <= 0;
    CPed__Say(m_pPed, 0x1C, 0, 1.0f, 0, 0, 0);
    auto say = [&] {
        m_pTaskSecondarySay =
            reinterpret_cast<CTaskSimple*>(MakeSay(0xFFFF001C, -1));
    };
    auto look = [&] {
        LookAt(const_cast<char*>("CompPedCollPlayerResp"), m_pPed, other,
               2000, 5);
    };
    if (active && VCall<int32>(active, 0x28) == 0x3E9) {
        if (IsPlayer(other))
            say();
        else if ((std::rand() & 0xFFFF) * 1.52587890625e-05f < 0.25f) {
            float r = (std::rand() & 0xFFFF) * 1.52587890625e-05f;
            if (r < 0.33f) look();
            else if (r < 0.66f) say();
        }
        if (facing)
            m_pTaskEventResponse = MakeEvasive(other, {-ofwd.y, ofwd.x, 0});
        return;
    }
    int32 move = At<int16>(event, 0x38);
    if (inFront && move >= 2 && IsGoTo(simplest)) {
        say(); look();
        m_pTaskEventResponse = MakeRouteRound(m_pPed, other, simplest);
        return;
    }
    if (facing || inFront) {
        say(); look();
        m_pTaskEventResponse = MakeEvasive(other, {-ofwd.y, ofwd.x, 0});
    }
}

void CEventHandler::ComputePlayerCollisionWithPedResponse(CEvent* event,
                                                          CTask*,
                                                          CTask*) {
    void* other = At<void*>(event, 0x18);
    if (!other)
        return;
    Vec3 a = PosOf(m_pPed), b = PosOf(other);
    Vec3 to{b.x - a.x, b.y - a.y, 0};
    Vec3 fwd = ForwardOf(m_pPed), ofwd = ForwardOf(other);
    bool inFront = to.x * fwd.x + to.y * fwd.y >= 0;
    bool facing = to.x * ofwd.x + to.y * ofwd.y <= 0;
    int32 move = At<int16>(event, 0x38);
    int32 otherMove = At<int16>(event, 0x3A);
    auto say = [&] {
        m_pTaskSecondarySay =
            reinterpret_cast<CTaskSimple*>(MakeSay(0xFFFF001C, -1));
    };
    auto look = [&] {
        LookAt(const_cast<char*>("CompPlayerCollPedResp"), m_pPed, other,
               2000, 5);
    };
    auto hitSide = [&] {
        return static_cast<int32>(reinterpret_cast<uintptr_t>(
            CPedGeometryAnalyser__ComputeEntityHitSide(other, m_pPed)));
    };
    if (otherMove >= 4 && FallOver(m_pPed, other)) {
        void* t = NewTask(0x28);
        CTaskComplexFallAndGetUp__CTaskComplexFallAndGetUp(t, hitSide(), 0);
        m_pTaskEventResponse = static_cast<CTask*>(t);
        return;
    }
    if (inFront || facing) {
        say(); look();
        CPlayerPed__AnnoyPlayerPed(m_pPed, false);
    }
    if (move >= 4 || otherMove >= 4) {
        void* t = NewTask(0x20);
        CTaskComplexHitResponse__CTaskComplexHitResponse(t, hitSide());
        m_pTaskEventResponse = static_cast<CTask*>(t);
    }
}

namespace {
CTask* MakeStealth(void* ped) {
    void* t = NewTask(0x40);
    CTaskComplexKillPedOnFootStealth__CTaskComplexKillPedOnFootStealth(t, ped);
    return static_cast<CTask*>(t);
}
CTask* MakeDestroyCar(void* v) {
    void* t = NewTask(0x38);
    CTaskComplexDestroyCar__CTaskComplexDestroyCar(t, v, 0, 0, 0);
    return static_cast<CTask*>(t);
}
bool IsCop(void* ped) { return ped && At<int32>(ped, 0x720) == 6; }
bool WantedByPolice(void* ped) { return At<uint8>(ped, 0x589) & 0x10; }
CTask* KillOrFlee(CEventHandler* h, void* ped, CEvent* e, bool driveFlee) {
    if (h->IsKillTaskAppropriate(
            reinterpret_cast<CPed*>(At<void*>(h, 0)),
            reinterpret_cast<CPed*>(ped), *e))
        return MakeKill(ped);
    void* myPed = At<void*>(h, 0);
    if (WantedByPolice(myPed) && IsCop(ped))
        return MakeFleeAny(ped);
    void* v = At<void*>(myPed, 0x708);
    if (driveFlee && PedFlag(myPed, 8) && v &&
        reinterpret_cast<uintptr_t>(CVehicle__IsDriver(v, myPed)))
        return MakeDriveMission(v, nullptr, 1, false);
    return MakeSmartFlee(ped, false, 60.0f);
}
} // namespace

void CEventHandler::ComputeDraggedOutCarResponse(CEvent* event, CTask*,
                                                 CTask*) {
    void* jacker = At<void*>(event, 0x18);
    void* vehicle = At<void*>(event, 0x20);
    bool wasDriver = At<uint8>(event, 0x28) != 0;
    if (IsPlayer(m_pPed) || !vehicle)
        return;
    if (At<int32>(vehicle, 0x734) == 15) { // coach anim group approx
        m_pTaskEventResponse = MakeSmartFlee(jacker, false, g_SmartFleeSafeDist);
        return;
    }
    auto finalSeq = [&](CTask* response) -> CTask* {
        bool isDriver = reinterpret_cast<uintptr_t>(
                            CVehicle__IsDriver(vehicle, m_pPed)) != 0;
        CTask* leave = (isDriver || At<void*>(vehicle, 0x5A8) == m_pPed)
                           ? MakeLeaveCar(vehicle, 0, 0, false, true)
                           : nullptr;
        if (leave && response) {
            CTask* seq = MakeSequence();
            SeqAdd(seq, leave);
            SeqAdd(seq, response);
            return seq;
        }
        return leave ? leave : response;
    };
    auto stealBack = [&](bool drag, bool kill) -> CTask* {
        CTask* seq = MakeSequence();
        if (std::rand() & 1) {
            int32 pause = 500 + (std::rand() & 0xFFFF) * 1000 / 65536;
            SeqAdd(seq, MakePause(pause));
        } else {
            Vec3 a = PosOf(m_pPed), b = PosOf(jacker);
            float heading = CGeneral__LimitRadianAngle(
                CGeneral__GetRadianAngleBetweenPoints(b.x, b.y, a.x, a.y));
            void* h = NewTask(0x28);
            CTaskSimpleAchieveHeading__CTaskSimpleAchieveHeading(
                h, heading, g_HeadingTolerance, g_HeadingChangeRateFrac);
            SeqAdd(seq, static_cast<CTask*>(h));
            void* s = NewTask(0x20);
            CTaskSimpleShakeFist__CTaskSimpleShakeFist(s);
            SeqAdd(seq, static_cast<CTask*>(s));
        }
        if (kill)
            SeqAdd(seq, MakeKill(jacker));
        CPed__Say(m_pPed, 0x40, 0, 1.0f, 0, 0, 0);
        if (wasDriver) {
            void* t = NewTask(0x38);
            CTaskComplexStealCar__CTaskComplexStealCar(t, vehicle);
            SeqAdd(seq, static_cast<CTask*>(t));
        } else {
            if (drag) {
                void* t = NewTask(0x30);
                CTaskComplexDragPedFromCar__CTaskComplexDragPedFromCar(
                    t, jacker, 0);
                SeqAdd(seq, static_cast<CTask*>(t));
            }
            void* t = NewTask(0x40);
            CTaskComplexEnterCarAsPassenger__CTaskComplexEnterCarAsPassenger(
                t, vehicle, 0, false);
            SeqAdd(seq, static_cast<CTask*>(t));
        }
        return finalSeq(seq);
    };
    switch (TaskTypeOf(event)) {
    case 200:
        m_pTaskEventResponse = finalSeq(nullptr);
        break;
    case 0x19E: { // hit head / re-enter
        void* t;
        if (wasDriver) {
            t = NewTask(0x38);
            CTaskComplexEnterCarAsDriver__CTaskComplexEnterCarAsDriver(t,
                                                                       vehicle);
        } else {
            t = NewTask(0x40);
            CTaskComplexEnterCarAsPassenger__CTaskComplexEnterCarAsPassenger(
                t, vehicle, 0, false);
        }
        m_pTaskEventResponse = finalSeq(static_cast<CTask*>(t));
        break;
    }
    case 0x201:
        m_pTaskEventResponse = stealBack(false, true);
        break;
    case 0x451:
        if (!jacker || IsPlayer(jacker))
            m_pTaskEventResponse = finalSeq(nullptr);
        else
            m_pTaskEventResponse = finalSeq(MakeKillCriminal(jacker));
        break;
    case 0x2D8:
        m_pTaskEventResponse = finalSeq(MakeDestroyCar(vehicle));
        break;
    case 0x3E8:
        if (jacker && IsKillTaskAppropriate(
                          m_pPed, reinterpret_cast<CPed*>(jacker), *event))
            m_pTaskEventResponse = stealBack(true, false);
        else
            m_pTaskEventResponse =
                finalSeq(MakeSmartFlee(jacker, true, 100000.0f));
        break;
    default:
        break;
    }
}

void CEventHandler::ComputeGunAimedAtResponse(CEvent* event, CTask* active,
                                              CTask* simplest) {
    void* aggressor = At<void*>(event, 0x18);
    if (IsPlayer(m_pPed) || !aggressor)
        return;
    auto isFlee = [](CTask* t) {
        return t && (VCall<int32>(t, 0x28) == 0x38F ||
                     VCall<int32>(t, 0x28) == 0x38E);
    };
    if (isFlee(active) || isFlee(simplest)) {
        m_pTaskEventResponse = MakeSmartFlee(aggressor, false, g_SmartFleeSafeDist);
        return;
    }
    int32 tt = TaskTypeOf(event);
    if (!PedFlag(m_pPed, 8) && !WeaponMelee(m_pPed) &&
        IsPlayer(aggressor) &&
        !reinterpret_cast<uintptr_t>(CPedIntelligence__IsFriendlyWith(
            PedIntel(m_pPed), aggressor)))
        tt = 0x3E8;
    switch (tt) {
    case 200: m_pTaskEventResponse = nullptr; break;
    case 0x102: case 0x105: case 0x106:
        m_pTaskEventResponse = MakeAttractor(tt); break;
    case 0x19C: m_pTaskEventResponse = MakeCower(); break;
    case 0x19D: m_pTaskEventResponse = MakeHandsUp(5000); break;
    case 0x19F: {
        void* d = CPedIntelligence__GetTaskDuck(PedIntel(m_pPed), false);
        m_pTaskEventResponse = d ? static_cast<CTask*>(d)
                                 : MakeDuck(0, 5000, -1);
        break;
    }
    case 0x1AB: m_pTaskEventResponse = MakeDuck(0, 0x967F, -1); break;
    case 0x258: {
        void* t = NewTask(0x30);
        CTaskComplexReactToGunAimedAt__CTaskComplexReactToGunAimedAt(
            t, aggressor);
        m_pTaskEventResponse = static_cast<CTask*>(t);
        break;
    }
    case 0x403: m_pTaskEventResponse = MakeStealth(aggressor); break;
    case 0x451: m_pTaskEventResponse = MakeKillCriminal(aggressor); break;
    case 0x3E8:
        m_pTaskEventResponse = IsKillTaskAppropriate(
                                   m_pPed, reinterpret_cast<CPed*>(aggressor),
                                   *event)
                                   ? MakeKill(aggressor)
                                   : MakeFlee(aggressor, false);
        break;
    case 0x39E: m_pTaskEventResponse = MakeFleeAny(aggressor); break;
    case 0x2D6: {
        void* v = At<void*>(m_pPed, 0x708);
        if (v && reinterpret_cast<uintptr_t>(CVehicle__IsDriver(v, m_pPed)))
            m_pTaskEventResponse = MakeDriveMission(v, nullptr, 1, false);
        else if (WantedByPolice(m_pPed) && IsCop(aggressor))
            m_pTaskEventResponse = MakeFleeAny(aggressor);
        else
            m_pTaskEventResponse = MakeFlee(aggressor, false);
        break;
    }
    case 0x38D: m_pTaskEventResponse = MakeFlee(aggressor, false); break;
    case 0x38F:
        m_pTaskEventResponse = (WantedByPolice(m_pPed) && IsCop(aggressor))
                                   ? MakeFleeAny(aggressor)
                                   : MakeFlee(aggressor, false);
        break;
    default: break;
    }
}

void CEventHandler::ComputeShotFiredResponse(CEvent* event, CTask*, CTask*) {
    void* firedBy = At<void*>(event, 0x18);
    if (!firedBy)
        return;
    switch (TaskTypeOf(event)) {
    case 200: m_pTaskEventResponse = nullptr; break;
    case 0x398: {
        void* t = NewTask(0x30);
        CTaskComplexTurnToFaceEntityOrCoord__CTaskComplexTurnToFaceEntityOrCoord(
            t, firedBy, 0.5f, 0.5f);
        m_pTaskEventResponse = static_cast<CTask*>(t);
        break;
    }
    case 0x3E8:
        if (At<int32>(firedBy, 0x720) == At<int32>(m_pPed, 0x720))
            return;
        m_pTaskEventResponse = KillOrFlee(this, firedBy, event, true);
        break;
    case 0x403: m_pTaskEventResponse = MakeStealth(firedBy); break;
    case 0x451:
        if (At<int32>(firedBy, 0x720) == At<int32>(m_pPed, 0x720) ||
            IsPlayer(firedBy))
            return;
        m_pTaskEventResponse =
            IsKillTaskAppropriate(m_pPed, reinterpret_cast<CPed*>(firedBy),
                                  *event)
                ? MakeKillCriminal(firedBy)
                : MakeSmartFlee(firedBy, false, 60.0f);
        break;
    case 0x38F: m_pTaskEventResponse = MakeSmartFlee(firedBy, true, 60.0f); break;
    case 0x2D6: {
        void* v = At<void*>(m_pPed, 0x708);
        if (v && reinterpret_cast<uintptr_t>(CVehicle__IsDriver(v, m_pPed)))
            m_pTaskEventResponse = MakeDriveMission(v, nullptr, 1, false);
        else
            m_pTaskEventResponse = MakeSmartFlee(v, false, 60.0f);
        break;
    }
    case 0x1AB: m_pTaskEventResponse = MakeDuck(0, 0x967F, -1); break;
    case 0x19F:
        if (CPedIntelligence__GetTaskDuck(PedIntel(m_pPed), true))
            m_pTaskEventResponse = MakeDuck(0, 3000, -1);
        break;
    default: break;
    }
}

void CEventHandler::ComputePedEnteredVehicleResponse(CEvent* event, CTask*,
                                                     CTask*) {
    void* entered = At<void*>(event, 0x18);
    void* vehicle = At<void*>(event, 0x20);
    int32 door = At<int32>(event, 0x28);
    if (!vehicle || !entered || !PedFlag(m_pPed, 8))
        return;
    if (At<int32>(vehicle, 0x734) == 15) {
        m_pTaskEventResponse = MakeSmartFlee(entered, false, 60.0f);
        return;
    }
    CInterestingEvents__Add(g_InterestingEvents, 20, vehicle);
    auto leaveFlee = [&]() -> CTask* {
        Vec3 pos = PosOf(vehicle);
        void* t = NewTask(0x38);
        CTaskComplexLeaveCarAndFlee__CTaskComplexLeaveCarAndFlee(
            t, vehicle, &pos, door, 300 + (std::rand() % 300), false);
        return static_cast<CTask*>(t);
    };
    switch (TaskTypeOf(event)) {
    case 200: m_pTaskEventResponse = nullptr; break;
    case 0x451:
        if (!IsPlayer(entered))
            m_pTaskEventResponse = MakeKillCriminal(entered);
        break;
    case 0x2D8: m_pTaskEventResponse = MakeDestroyCar(vehicle); break;
    case 0x3E8:
        m_pTaskEventResponse = IsKillTaskAppropriate(
                                   m_pPed, reinterpret_cast<CPed*>(entered),
                                   *event)
                                   ? MakeKill(entered)
                                   : leaveFlee();
        break;
    case 0x3EB:
        if (IsPlayer(entered) &&
            reinterpret_cast<uintptr_t>(CTheScripts__IsPlayerOnAMission()))
            m_pTaskEventResponse = leaveFlee();
        else {
            void* t = NewTask(0x38);
            CTaskComplexScreamInCarThenLeave__CTaskComplexScreamInCarThenLeave(
                t, vehicle, door);
            m_pTaskEventResponse = static_cast<CTask*>(t);
        }
        break;
    case 0x2C0:
        m_pTaskEventResponse =
            MakeLeaveCar(vehicle, door, 300 + (std::rand() % 300), false,
                         true);
        break;
    case 0x2D1: m_pTaskEventResponse = leaveFlee(); break;
    case 0x2D2: {
        void* t = NewTask(0x30);
        CTaskComplexLeaveCarAndWander__CTaskComplexLeaveCarAndWander(
            t, vehicle, door, 300 + (std::rand() % 300), false);
        m_pTaskEventResponse = static_cast<CTask*>(t);
        break;
    }
    default: break;
    }
}

void CEventHandler::ComputePedThreatResponse(CEvent* event, CTask*, CTask*) {
    void* other = At<void*>(event, 0x18);
    if (!other)
        return;
    int32 tt = TaskTypeOf(event);
    switch (tt) {
    case 200: m_pTaskEventResponse = nullptr; break;
    case 0x102: case 0x105: case 0x106:
        m_pTaskEventResponse = MakeAttractor(tt); break;
    case 0x19C: m_pTaskEventResponse = MakeCower(); break;
    case 0x19D: m_pTaskEventResponse = MakeHandsUp(5000); break;
    case 0x19F: {
        void* d = CPedIntelligence__GetTaskDuck(PedIntel(m_pPed), false);
        m_pTaskEventResponse = d ? static_cast<CTask*>(d)
                                 : MakeDuck(0, 5000, -1);
        break;
    }
    case 0x1AB: m_pTaskEventResponse = MakeDuck(0, 0x967F, -1); break;
    case 0x2BF: {
        void* t = NewTask(0x38);
        CTaskComplexSeekEntityAiming__CTaskComplexSeekEntityAiming(t, other,
                                                                   10.0f,
                                                                   5.0f);
        m_pTaskEventResponse = static_cast<CTask*>(t);
        break;
    }
    case 0x3E8: case 0x404:
        m_pTaskEventResponse = KillOrFlee(this, other, event, true);
        break;
    case 0x403: m_pTaskEventResponse = MakeStealth(other); break;
    case 0x451:
        if (!IsPlayer(other))
            m_pTaskEventResponse = MakeKillCriminal(other, true);
        break;
    case 0x39E: m_pTaskEventResponse = MakeFleeAny(other); break;
    case 0x38D: m_pTaskEventResponse = MakeSmartFlee(other, false, 60.0f); break;
    case 0x38F:
        m_pTaskEventResponse = (WantedByPolice(m_pPed) && IsCop(other))
                                   ? MakeSmartFlee(other, false, 60.0f)
                                   : MakeFleeAny(other);
        break;
    case 0x2C0:
        m_pTaskEventResponse =
            MakeLeaveCar(At<void*>(m_pPed, 0x708), 0, 0, false, true);
        break;
    case 0x2D7: { // sequence
        int32 idx = At<int32>(PedIntel(m_pPed), 0x164);
        if (idx >= 0) {
            void* t = NewTask(0x28);
            CTaskComplexUseSequence__CTaskComplexUseSequence(t, idx);
            m_pTaskEventResponse = static_cast<CTask*>(t);
        }
        break;
    }
    case 0x3A7: {
        Vec3 pos = PosOf(other);
        void* t = NewTask(0x40);
        CTaskComplexInvestigateDisturbance__CTaskComplexInvestigateDisturbance(
            t, &pos, other);
        m_pTaskEventResponse = static_cast<CTask*>(t);
        break;
    }
    default:
        // Gun control / gang driveby / kill-and-reenter ranges.
        if (tt == 0x2E0) {
            void* t = NewTask(0x40);
            CTaskSimpleGunControl__CTaskSimpleGunControl(t, other, nullptr,
                                                         nullptr, 0, 1,
                                                         10000);
            m_pTaskSecondaryAim = reinterpret_cast<CTaskSimple*>(t);
        } else if (tt == 0x2E1) {
            void* t = NewTask(0x40);
            CTaskSimpleGangDriveBy__CTaskSimpleGangDriveBy(
                t, other, nullptr, 60.0f, 90, 0, false);
            m_pTaskSecondaryAim = reinterpret_cast<CTaskSimple*>(t);
        }
        break;
    }
}

void CEventHandler::ComputeVehicleDamageResponse(CEvent* event, CTask*,
                                                 CTask*) {
    void* vehicle = At<void*>(event, 0x18);
    void* attacker = At<void*>(event, 0x20);
    void* myVehicle = At<void*>(m_pPed, 0x708);
    if (!myVehicle || myVehicle != vehicle)
        return;
    void* attackerPed = attacker;
    if (attacker && At<uint8>(attacker, 0x5A) == 3) // vehicle type approx
        attackerPed = At<void*>(attacker, 0x5A0);
    switch (TaskTypeOf(event)) {
    case 0x3E8:
        if (!attacker) return;
        m_pTaskEventResponse =
            (attackerPed && IsKillTaskAppropriate(
                                m_pPed, reinterpret_cast<CPed*>(attackerPed),
                                *event))
                ? MakeKill(attackerPed)
                : (reinterpret_cast<uintptr_t>(
                       CVehicle__IsDriver(myVehicle, m_pPed))
                       ? MakeDriveMission(myVehicle, nullptr, 1, false)
                       : MakeSmartFlee(myVehicle, false, 60.0f));
        break;
    case 0x407: {
        if (!attacker) return;
        void* t = NewTask(0x38);
        CTaskComplexRoadRage__CTaskComplexRoadRage(t, attackerPed);
        m_pTaskEventResponse = static_cast<CTask*>(t);
        break;
    }
    case 0x451:
        if (attackerPed && !IsPlayer(attackerPed))
            m_pTaskEventResponse = MakeKillCriminal(attackerPed);
        break;
    case 0x2D9:
        if (!attacker) return;
        if (VCall<void*>(event, 0x58) == FindPlayerPed(-1) &&
            reinterpret_cast<uintptr_t>(CTheScripts__IsPlayerOnAMission()))
            m_pTaskEventResponse = MakeDriveMission(myVehicle, nullptr, 1,
                                                    false);
        else
            m_pTaskEventResponse = MakeDriveMission(myVehicle, attacker, 1,
                                                    true);
        break;
    case 0x2D1: {
        Vec3 pos = PosOf(m_pPed);
        void* t = NewTask(0x38);
        CTaskComplexLeaveCarAndFlee__CTaskComplexLeaveCarAndFlee(
            t, myVehicle, &pos, 0, 0, false);
        m_pTaskEventResponse = static_cast<CTask*>(t);
        break;
    }
    case 0x2D6:
        m_pTaskEventResponse =
            reinterpret_cast<uintptr_t>(CVehicle__IsDriver(myVehicle, m_pPed))
                ? MakeDriveMission(myVehicle, nullptr, 1, false)
                : MakeSmartFlee(myVehicle, false, 60.0f);
        break;
    case 0x2D7: {
        int32 idx = At<int32>(PedIntel(m_pPed), 0x164);
        if (idx >= 0) {
            void* t = NewTask(0x28);
            CTaskComplexUseSequence__CTaskComplexUseSequence(t, idx);
            m_pTaskEventResponse = static_cast<CTask*>(t);
        }
        break;
    }
    default: break;
    }
}

void CEventHandler::ComputePersonalityResponseToDamage(CEventDamage* event,
                                                       CEntity* inflictor) {
    void* src = inflictor;
    // Cleared before the null-inflictor return (r5 handler_6:
    // orig drops the response task, rev kept it).
    m_pTaskEventResponse = nullptr;
    if (!src)
        return;
    int32 tt = At<int16>(event, 0xE);
    switch (tt) {
    case 200: m_pTaskEventResponse = nullptr; break;
    case 0x102: case 0x105: case 0x106:
        m_pTaskEventResponse = MakeAttractor(tt); break;
    case 0x403: m_pTaskEventResponse = MakeStealth(src); break;
    case 0x451:
        if (IsPlayer(src)) return;
        m_pTaskEventResponse =
            IsKillTaskAppropriate(m_pPed, reinterpret_cast<CPed*>(src),
                                  *reinterpret_cast<CEvent*>(event))
                ? MakeKillCriminal(src)
                : MakeSmartFlee(src, false, 60.0f);
        break;
    case 0x3E8:
        m_pTaskEventResponse = KillOrFlee(
            this, src, reinterpret_cast<CEvent*>(event), true);
        break;
    case 0x39E: m_pTaskEventResponse = MakeFleeAny(src); break;
    case 0x38F:
        CPed__Say(m_pPed, 0x30, 0, 1.0f, 0, 0, 0);
        [[fallthrough]];
    case 0x38D:
        m_pTaskEventResponse = (WantedByPolice(m_pPed) && IsCop(src))
                                   ? MakeFleeAny(src)
                                   : MakeSmartFlee(src, false, 60.0f);
        break;
    case 0x2D9: {
        void* v = At<void*>(m_pPed, 0x708);
        m_pTaskEventResponse = PedFlag(m_pPed, 8) && v
                                   ? MakeDriveMission(v, src, 1, true)
                                   : MakeKill(src);
        break;
    }
    case 0x2D6: {
        void* v = At<void*>(m_pPed, 0x708);
        m_pTaskEventResponse = PedFlag(m_pPed, 8) && v
                                   ? MakeDriveMission(v, src, 1, true)
                                   : MakeFleeAny(src);
        break;
    }
    case 0x201: {
        void* t = NewTask(0x38);
        Vec3 zero{0, 0, 0};
        CTaskComplexEvasiveDiveAndGetUp__CTaskComplexEvasiveDiveAndGetUp(
            t, nullptr, 0, &zero, true);
        At<void*>(t, 0) = g_VtblDiveAttached + 0x10;
        m_pTaskEventResponse = static_cast<CTask*>(t);
        break;
    }
    case 0x1AB: m_pTaskEventResponse = MakeDuck(0, 0xE0FF, -1); break;
    case 0x19F: {
        void* d = CPedIntelligence__GetTaskDuck(PedIntel(m_pPed), false);
        m_pTaskEventResponse =
            d ? static_cast<CTask*>(d)
              : MakeDuck(0, static_cast<uint16>(2000 + (std::rand() % 3000)),
                         -1);
        break;
    }
    default: break;
    }
}

void CEventHandler::ComputeKnockOffBikeResponse(CEvent* event, CTask*,
                                                CTask*) {
    // Stack events mirroring original (sizes from DWARF layouts).
    alignas(8) char createdBuf[0x50]{};
    alignas(8) char damageBuf[0x50]{};
    void* knock = nullptr;
    int32 type = EventType(*event);
    void* myVehicle = At<void*>(m_pPed, 0x708);
    auto makeCreated = [&](uint8 knockType, uint8 dir) {
        CEventKnockOffBike__CEventKnockOffBike(createdBuf);
        Vec3 vel = myVehicle ? At<Vec3>(myVehicle, 0x68) : Vec3{};
        vel.x *= 0.75f; vel.y *= 0.75f; vel.z *= 0.75f;
        Vec3 fwd = ForwardOf(m_pPed);
        Vec3 normal = dir == 0 ? Vec3{-fwd.x, -fwd.y, 0}
                      : dir == 2 ? fwd
                                 : Vec3{-fwd.y, fwd.x, 0};
        CEventKnockOffBike__CEventKnockOffBike_2(
            createdBuf, myVehicle, &vel, &normal, 50.0f, 0.0f, knockType,
            static_cast<int8>(dir), 0, nullptr, false, false);
        return static_cast<void*>(createdBuf);
    };
    if (type == 8) { // EVENT_KNOCK_OFF_BIKE
        knock = event;
        void* vehicle = At<void*>(event, 0x48);
        CEventDamage__CEventDamage(damageBuf, vehicle,
                                   static_cast<uint32>(g_TimerMs), 0x36, 3,
                                   2, true, false);
        if (reinterpret_cast<uintptr_t>(
                CEventDamage__AffectsPed(damageBuf, m_pPed))) {
            alignas(8) char calcBuf[0x40]{};
            CPedDamageResponseCalculator__CPedDamageResponseCalculator(
                calcBuf, vehicle, At<float>(event, 0x28), 0x36, 3, true);
            CPedDamageResponseCalculator__ComputeDamageResponse(
                calcBuf, m_pPed, static_cast<char*>(damageBuf) + 0x40, true);
            CPedDamageResponseCalculator___CPedDamageResponseCalculator(
                calcBuf);
        }
        CEventDamage___CEventDamage(damageBuf);
    } else if (type == 9) { // EVENT_DAMAGE
        knock = makeCreated(static_cast<uint8>(At<int32>(event, 0x24)),
                            At<uint8>(event, 0x2C));
    } else { // vehicle died / on fire
        uint8 dir = static_cast<uint8>((std::rand() & 0x7FFF) * 4 / 32768);
        knock = makeCreated(0x33, dir);
    }
    void* vehicle = At<void*>(knock, 0x48);
    if (!vehicle)
        goto done;
    if (At<void*>(vehicle, 0x5A0) != m_pPed &&
        At<void*>(vehicle, 0x5A8) != m_pPed &&
        At<void*>(vehicle, 0x5B0) != m_pPed &&
        At<void*>(vehicle, 0x5B8) != m_pPed)
        goto done;
    CInterestingEvents__Add(g_InterestingEvents, 16, m_pPed);
    if (!reinterpret_cast<uintptr_t>(
            CEventKnockOffBike__SetPedSafePosition(knock, m_pPed))) {
        if (PedFlag(m_pPed, 8))
            At<uint32>(m_pPed, 0x28) &= ~1u; // uses collision off approx
        goto done;
    }
    CEventKnockOffBike__SetPedOutCar(knock, m_pPed);
    {
        int32 fallAnim = static_cast<int32>(reinterpret_cast<uintptr_t>(
            CEventKnockOffBike__CalcForcesAndAnims(knock, m_pPed)));
        uint8 knockType = At<uint8>(knock, 0x42);
        float health = At<float>(m_pPed, 0x6AC);
        if (knockType == 0x36) { // fall
            At<uint32>(m_pPed, 0x584) &= ~0x3u;
            At<uint32>(m_pPed, 0x584) |= (1u << 9);
            if (health > 0) {
                void* t = NewTask(0x20);
                CTaskComplexInAirAndLand__CTaskComplexInAirAndLand(t, false,
                                                                   false);
                m_pTaskEventResponse = static_cast<CTask*>(t);
            } else {
                void* t = NewTask(0x38);
                CTaskComplexDie__CTaskComplexDie(t, knockType, 0, fallAnim,
                                                 4.0f, 0.0f, false, false, 0,
                                                 false);
                m_pTaskEventResponse = static_cast<CTask*>(t);
            }
        } else if (health <= 0) {
            int32 anim = fallAnim;
            if (anim == 0) {
                uint8 dir = At<uint8>(knock, 0x40);
                anim = dir == 0 ? 0xC0 : (dir == 3 ? 0xC2 : 0xC1);
            }
            void* t = NewTask(0x38);
            CTaskComplexDie__CTaskComplexDie(t, knockType, 0, anim, 4.0f,
                                             0.0f, false, false, 0, false);
            m_pTaskEventResponse = static_cast<CTask*>(t);
            At<uint32>(m_pPed, 0x584) &= ~1u;
            goto done;
        } else if (knockType != 0) {
            void* t = NewTask(0x28);
            CTaskComplexFallAndGetUp__CTaskComplexFallAndGetUp_2(
                t, fallAnim, 0, At<int32>(knock, 0x30));
            m_pTaskEventResponse = static_cast<CTask*>(t);
            if (void* grp = CPedGroups__GetPedsGroup(m_pPed)) {
                bool leader = reinterpret_cast<uintptr_t>(
                                  CPedGroupMembership__IsLeader(grp, m_pPed)) != 0;
                if (!leader && !At<uint8>(knock, 0x41)) {
                    void* lead = CPedGroupMembership__GetLeader(grp);
                    if (lead && PedFlag(lead, 8) &&
                        !CEventGroup__GetEventOfType(
                            static_cast<char*>(PedIntel(lead)) + 0xC8, 8)) {
                        CTask* seq = MakeSequence();
                        SeqAdd(seq, m_pTaskEventResponse);
                        void* e = NewTask(0x40);
                        CTaskComplexEnterCarAsPassenger__CTaskComplexEnterCarAsPassenger(
                            e, vehicle, 0, true);
                        SeqAdd(seq, static_cast<CTask*>(e));
                        m_pTaskEventResponse = seq;
                    }
                } else if (leader) {
                    alignas(8) char groupEventBuf[0x28]{};
                    void* leaderEvent = CEvent__operator_new(0x18);
                    CEventEditableResponse__CEventEditableResponse(leaderEvent);
                    At<void*>(leaderEvent, 0) = g_VtblLeaderExited + 0x10;
                    CEventGroupEvent__CEventGroupEvent(groupEventBuf, m_pPed,
                                                       leaderEvent);
                    void* groupIntel = static_cast<char*>(grp) + 0x2B0;
                    CPedGroupIntelligence__AddEvent(groupIntel, groupEventBuf);
                    CEventGroupEvent___CEventGroupEvent(groupEventBuf);
                }
            }
            At<uint32>(m_pPed, 0x584) &= ~1u;
        }
        if (void* dragging = At<void*>(knock, 0x38)) {
            alignas(8) char draggedBuf[0x30]{};
            CEventDraggedOutCar__CEventDraggedOutCar(
                draggedBuf, vehicle, dragging, At<uint8>(knock, 0x41) != 0);
            CEventGroup__Add(static_cast<char*>(PedIntel(m_pPed)) + 0xC8,
                             draggedBuf, true);
            CEventDraggedOutCar___CEventDraggedOutCar(draggedBuf);
        }
    }
done:
    if (knock == createdBuf)
        CEventKnockOffBike___CEventKnockOffBike(createdBuf);
}

void CEventHandler::ComputeDamageResponse(CEvent* event, CTask* active,
                                          CTask* simplest, CTask*) {
    void* inflictor = At<void*>(event, 0x18);
    int32 weapon = At<int32>(event, 0x24);
    bool fallDown = At<uint8>(event, 0x2D) & 1;
    auto personality = [&]() {
        CEvent* curr = m_history.GetCurrentEvent();
        if (!curr || EventType(*curr) != 9 ||
            !reinterpret_cast<uintptr_t>(
                CEventDamage__IsSameEventForAI(event, curr))) {
            if (!At<void*>(TaskMgr(m_pPed), 0x18) && !IsPlayer(m_pPed) &&
                inflictor)
                ComputePersonalityResponseToDamage(
                    reinterpret_cast<CEventDamage*>(event),
                    reinterpret_cast<CEntity*>(inflictor));
        }
    };
    if (!(At<uint8>(event, 0x2D) & 2)) { // bAddToEventGroup approx
        personality();
        return;
    }
    CEventDamage__ProcessDamage(event, m_pPed);
    if (weapon == 0x31 || weapon == 0x32)
        CInterestingEvents__Add(g_InterestingEvents, 15, m_pPed);
    void* vehicle = At<void*>(m_pPed, 0x708);
    bool onBike = PedFlag(m_pPed, 8) && vehicle &&
                  (At<int32>(vehicle, 0x734) == 9 ||
                   At<int32>(vehicle, 0x738) == 2);
    float health = At<float>(m_pPed, 0x6AC);
    if (onBike) {
        if (!fallDown && health >= 1.0f)
            ComputePersonalityResponseToDamage(
                reinterpret_cast<CEventDamage*>(event),
                reinterpret_cast<CEntity*>(inflictor));
        else
            ComputeKnockOffBikeResponse(event, active, simplest);
        return;
    }
    if (health < 1.0f || (PedFlag(m_pPed, 8) && fallDown)) {
        bool stealth = active && VCall<int32>(active, 0x28) == 0x403;
        CInterestingEvents__Add(g_InterestingEvents, 28, m_pPed);
        if (At<void*>(TaskMgr(m_pPed), 0x18))
            CPedIntelligence__AddTaskPhysResponse(PedIntel(m_pPed), nullptr,
                                                  true);
        if (inflictor) {
            bool headShot = false;
            CEventDamage__ComputeHeadShot(event, &headShot);
            RegisterKill(m_pPed, reinterpret_cast<CEntity*>(inflictor),
                         static_cast<eWeaponType>(weapon), headShot);
        }
        int32 animId = At<int32>(event, 0x34);
        if (animId == 0)
            CEventDamage__ComputeDeathAnim(event, m_pPed, false);
        void* t = NewTask(0x38);
        CTaskComplexDie__CTaskComplexDie(
            t, weapon, At<int32>(event, 0x30), At<int32>(event, 0x34),
            At<float>(event, 0x38), At<float>(event, 0x3C), stealth, false, 0,
            false);
        m_pTaskEventResponse = static_cast<CTask*>(t);
        return;
    }
    if (!inflictor)
        return;
    if (weapon >= 0 && weapon <= 0x2F) { // weapon type range approx
        if (PedFlag(m_pPed, 8)) {
            personality();
            return;
        }
        if (At<int32>(event, 0x34) == 0)
            CEventDamage__ComputeDamageAnim(event, m_pPed, false);
        if (weapon == 0x29 || weapon == 0x2A || weapon == 0x2B) {
            void* gun = CPedIntelligence__GetTaskUseGun(PedIntel(inflictor));
            if (!gun) {
                void* phys = At<void*>(TaskMgr(m_pPed), 0x18);
                if (phys && VCall<int32>(phys, 0x28) == 0x1A0)
                    CTaskSimpleChoking__UpdateChoke(phys, m_pPed, inflictor,
                                                    weapon == 0x2B);
                else {
                    void* t = NewTask(0x28);
                    CTaskSimpleChoking__CTaskSimpleChoking(
                        t, inflictor, weapon == 0x2B);
                    m_pTaskPhysResponse = static_cast<CTask*>(t);
                }
                personality();
                return;
            }
        }
        if (!fallDown && At<int32>(event, 0x34) != 0) {
            void* t = NewTask(0x30);
            CTaskSimpleBeHit__CTaskSimpleBeHit(
                t, inflictor, At<int32>(event, 0x28), At<uint8>(event, 0x2C),
                static_cast<int32>(At<float>(event, 0x44)));
            m_pTaskPhysResponse = static_cast<CTask*>(t);
        } else if (fallDown) {
            void* t = NewTask(0x28);
            CTaskComplexFallAndGetUp__CTaskComplexFallAndGetUp_2(
                t, At<int32>(event, 0x34), At<int32>(event, 0x30), 1000);
            m_pTaskPhysResponse = static_cast<CTask*>(t);
        }
        personality();
        return;
    }
    if (!PedFlag(m_pPed, 8) && At<int32>(event, 0x34) != 0 &&
        (weapon == 0x31 || weapon == 0x32 || weapon == 0x36)) {
        void* t = NewTask(0x28);
        CTaskComplexFallAndGetUp__CTaskComplexFallAndGetUp_2(
            t, At<int32>(event, 0x34), At<int32>(event, 0x30),
            IsPlayer(m_pPed) ? 500 : 1000);
        m_pTaskPhysResponse = static_cast<CTask*>(t);
        void* veh = At<void*>(inflictor, 0x708);
        if (veh) {
            alignas(8) char buf[0x28]{};
            CEventGotKnockedOverByCar__CEventGotKnockedOverByCar(buf, veh);
            CEventGroup__Add(static_cast<char*>(PedIntel(m_pPed)) + 0xC8, buf,
                             false);
            CEventGotKnockedOverByCar___CEventGotKnockedOverByCar(buf);
        }
    }
    (void)simplest;
}

void CEventHandler::ComputeEventResponseTask(CEvent* event,
                                             CTask* abortedTask) {
    // ResetResponse inlined: slots zeroed without delete (quirk).
    m_pTaskPhysResponse = nullptr;
    m_pTaskEventResponse = nullptr;
    m_pTaskSecondaryAim = nullptr;
    m_pTaskSecondarySay = nullptr;
    m_pTaskSecondaryPartialAnim = nullptr;
    void* tm = TaskMgr(m_pPed);
    CTask* active = static_cast<CTask*>(CTaskManager__GetActiveTask(tm));
    CTask* simplest = active ? static_cast<CTask*>(
                                   CTaskManager__GetSimplestActiveTask(tm))
                             : nullptr;
    switch (EventType(*event)) {
    case 1: ComputeVehicleCollisionResponse(event, active, simplest); break;
    case 2: ComputePedCollisionWithPedResponse(event, active, simplest); break;
    case 3: ComputePedCollisionWithPlayerResponse(event, active, simplest); break;
    case 4: ComputePlayerCollisionWithPedResponse(event, active, simplest); break;
    case 5: ComputeObjectCollisionResponse(event, active, simplest); break;
    case 6: ComputeBuildingCollisionResponse(event, active, simplest); break;
    case 7: ComputeDraggedOutCarResponse(event, active, simplest); break;
    case 8: ComputeKnockOffBikeResponse(event, active, simplest); break;
    case 9: ComputeDamageResponse(event, active, simplest, abortedTask); break;
    case 10: ComputeDeathResponse(event, active, simplest); break;
    case 11: ComputeDeadPedResponse(event, active, simplest); break;
    case 12: ComputeVehiclePotentialCollisionResponse(event, active, simplest); break;
    case 13: ComputePotentialPedCollideResponse(event, active, simplest); break;
    case 15: ComputeShotFiredResponse(event, active, simplest); break;
    case 16: ComputeCopCarBeingStolenResponse(event, active, simplest); break;
    case 17: ComputePedEnteredVehicleResponse(event, active, simplest); break;
    case 18: ComputeReviveResponse(event, active, simplest); break;
    case 19: ComputeChatPartnerResponse(event, active, simplest); break;
    case 20: ComputeSexyPedResponse(event, active, simplest); break;
    case 21: ComputeSexyVehicleResponse(event, active, simplest); break;
    case 25: ComputePedToChaseResponse(event, active, simplest); break;
    case 26: ComputePedToFleeResponse(event, active, simplest); break;
    case 27: case 48: ComputeAttractorResponse(event, active, simplest); break;
    case 28: ComputeVehicleToStealResponse(event, active, simplest); break;
    case 31: ComputeGunAimedAtResponse(event, active, simplest); break;
    case 32: ComputeScriptCommandResponse(event, active, simplest); break;
    case 33:
        if (!PedFlag(m_pPed, 0)) {
            void* t = NewTask(0x20);
            CTaskComplexInAirAndLand__CTaskComplexInAirAndLand(t, false, false);
            m_pTaskEventResponse = static_cast<CTask*>(t);
        }
        break;
    case 35: ComputeVehicleDiedResponse(event, active, simplest); break;
    case 36: case 37: ComputePedThreatResponse(event, active, simplest); break;
    case 38: case 39: ComputePedFriendResponse(event, active, simplest); break;
    case 41: case 73: ComputeVehicleDamageResponse(event, active, simplest); break;
    case 42: ComputeSpecialResponse(event, active, simplest); break;
    case 43: ComputeGotKnockedOverByCarResponse(event, active, simplest); break;
    case 44: ComputeObjectCollisionPassiveResponse(event, active, simplest); break;
    case 45: ComputeCarUpsideDownResponse(event, active, simplest); break;
    case 46: ComputePotentialWalkIntoFireResponse(event, active, simplest); break;
    case 49: ComputeShotFiredWhizzedByResponse(event, active, simplest); break;
    case 50: ComputeLowAngerAtPlayerResponse(event, active, simplest); break;
    case 51: ComputeHighAngerAtPlayerResponse(event, active, simplest); break;
    case 52: ComputeReallyLowHealthResponse(event, active, simplest); break;
    case 53: ComputeLowHealthResponse(event, active, simplest); break;
    case 56: ComputeVehiclePotentialPassiveCollisionResponse(event, active, simplest); break;
    case 58: ComputeOnFireResponse(event, active, simplest); break;
    case 59: ComputeFireNearbyResponse(event, active, simplest); break;
    case 62: ComputePedSoundQuietResponse(event, active, simplest); break;
    case 63: ComputePedThreatBadlyLitResponse(event, active, simplest); break;
    case 64: ComputeWaterCannonResponse(event, active, simplest); break;
    case 65: ComputeSeenPanickedPedResponse(event, active, simplest); break;
    case 66: ComputeInWaterResponse(event, active, simplest); break;
    case 67: ComputeAreaCodesResponse(event, active, simplest); break;
    case 69: ComputePlayerWantedLevelResponse(event, active, simplest); break;
    case 70: ComputeCreatePartnerTaskResponse(event, active, simplest); break;
    case 72: ComputeSeenCopResponse(event, active, simplest); break;
    case 74: ComputeOnEscalatorResponse(event, active, simplest); break;
    case 75: ComputeDangerResponse(event, active, simplest); break;
    case 79: ComputeVehicleOnFireResponse(event, active, simplest); break;
    case 81: ComputeInteriorUseInfoResponse(event, active, simplest); break;
    case 88: ComputeSignalAtPedResponse(event, active, simplest); break;
    case 89: ComputePassObjectResponse(event, active, simplest); break;
    case 93: {
        void* t = NewTask(0x18);
        CTaskComplexStuckInAir__CTaskComplexStuckInAir(t);
        m_pTaskEventResponse = static_cast<CTask*>(t);
        break;
    }
    case 94: ComputeDontJoinGroupResponse(event, active, simplest); break;
    default: break;
    }
}

CTask* CEventHandler::ComputeEventResponseTask(const CPed& ped,
                                               const CEvent& event) {
    CEventHandler handler(const_cast<CPed*>(&ped));
    handler.ComputeEventResponseTask(const_cast<CEvent*>(&event), nullptr);
    CTask* task = handler.m_pTaskEventResponse;
    handler.m_pTaskEventResponse = nullptr;
    handler.Flush();
    return task;
}
