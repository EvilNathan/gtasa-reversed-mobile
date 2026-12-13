// Host test for CEventHandler/CEventHandlerHistory (reversed, not verified).
#include "../source/game/Events/EventHandler.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>

// Strong stubs only in this test for external game symbols.
extern "C" void* eh_alloc(unsigned long n) { return std::calloc(1, n ? n : 1); }
__asm__(".globl TheCamera\n.bss\n.align 8\nTheCamera: .zero 8192\n.text");
__asm__(".globl _Unwind_Resume\n_Unwind_Resume: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _Z13FindPlayerPedi\n_Z13FindPlayerPedi: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _Z17FindPlayerVehicleib\n_Z17FindPlayerVehicleib: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _Z22GetPedAttractorManagerv\n_Z22GetPedAttractorManagerv: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN10CPedGroups12GetPedsGroupEPK4CPed\n_ZN10CPedGroups12GetPedsGroupEPK4CPed: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN10CPedGroups16IsInPlayersGroupEPK4CPed\n_ZN10CPedGroups16IsInPlayersGroupEPK4CPed: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN10CPlayerPed14AnnoyPlayerPedEb\n_ZN10CPlayerPed14AnnoyPlayerPedEb: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN11CEventGroup10ReorganiseEv\n_ZN11CEventGroup10ReorganiseEv: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN11CEventGroup10TickEventsEv\n_ZN11CEventGroup10TickEventsEv: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN11CEventGroup19RemoveInvalidEventsEb\n_ZN11CEventGroup19RemoveInvalidEventsEb: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN11CEventGroup3AddER6CEventb\n_ZN11CEventGroup3AddER6CEventb: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN11CEventGroup6RemoveEP6CEvent\n_ZN11CEventGroup6RemoveEP6CEvent: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN11CTaskSimpleC2Ev\n_ZN11CTaskSimpleC2Ev: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN11CTheScripts18IsPlayerOnAMissionEv\n_ZN11CTheScripts18IsPlayerOnAMissionEv: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN12CEventDamage16ComputeDeathAnimEP4CPedb\n_ZN12CEventDamage16ComputeDeathAnimEP4CPedb: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN12CEventDamage16IsSameEventForAIEPS_\n_ZN12CEventDamage16IsSameEventForAIEPS_: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN12CEventDamage17ComputeDamageAnimEP4CPedb\n_ZN12CEventDamage17ComputeDamageAnimEP4CPedb: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN12CEventDamageC1EP7CEntityj11eWeaponType14ePedPieceTypeshbb\n_ZN12CEventDamageC1EP7CEntityj11eWeaponType14ePedPieceTypeshbb: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN12CEventDamageD1Ev\n_ZN12CEventDamageD1Ev: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN12CTaskComplexC2Ev\n_ZN12CTaskComplexC2Ev: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN12CTaskManager10StopTimersEPK6CEvent\n_ZN12CTaskManager10StopTimersEPK6CEvent: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN12CTaskManager16SetTaskSecondaryEP5CTaski\n_ZN12CTaskManager16SetTaskSecondaryEP5CTaski: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN12CTaskManager22ClearTaskEventResponseEv\n_ZN12CTaskManager22ClearTaskEventResponseEv: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN12CTaskManager7SetTaskEP5CTaskib\n_ZN12CTaskManager7SetTaskEP5CTaskib: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN15CTaskComplexDieC1E11eWeaponType12AssocGroupId11AnimationIdffbbib\n_ZN15CTaskComplexDieC1E11eWeaponType12AssocGroupId11AnimationIdffbbib: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN15CTaskSimpleDeadC1Eib\n_ZN15CTaskSimpleDeadC1Eib: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN15CTaskSimpleDuck11RestartTaskEP4CPed\n_ZN15CTaskSimpleDuck11RestartTaskEP4CPed: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN15CTaskSimpleDuckC1Ehts\n_ZN15CTaskSimpleDuckC1Ehts: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN16CEventGroupEventC1EP4CPedP6CEvent\n_ZN16CEventGroupEventC1EP4CPedP6CEvent: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN16CEventGroupEventD1Ev\n_ZN16CEventGroupEventD1Ev: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN16CPedIntelligence19AddTaskPhysResponseEP5CTaskb\n_ZN16CPedIntelligence19AddTaskPhysResponseEP5CTaskb: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN16CPedIntelligence20IsPedGoingForCarDoorEv\n_ZN16CPedIntelligence20IsPedGoingForCarDoorEv: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN16CPedIntelligence24AddTaskEventResponseTempEP5CTaskb\n_ZN16CPedIntelligence24AddTaskEventResponseTempEP5CTaskb: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN16CPedIntelligence27AddTaskEventResponseNonTempEP5CTaskb\n_ZN16CPedIntelligence27AddTaskEventResponseNonTempEP5CTaskb: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN16CTaskComplexJumpC1Ei\n_ZN16CTaskComplexJumpC1Ei: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN16CTaskSimpleBeHitC1EP4CPed14ePedPieceTypesii\n_ZN16CTaskSimpleBeHitC1EP4CPed14ePedPieceTypesii: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN16CTaskSimpleClimb12TestForClimbEP4CPedR7CVectorRfRhb\n_ZN16CTaskSimpleClimb12TestForClimbEP4CPedR7CVectorRfRhb: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN16CTaskSimpleClimb21ms_fMinForStretchGrabE\n.bss\n.align 8\n_ZN16CTaskSimpleClimb21ms_fMinForStretchGrabE: .zero 8192\n.text");
__asm__(".globl _ZN16CTaskSimpleClimbC1EP7CEntityRK7CVectorfhab\n_ZN16CTaskSimpleClimbC1EP7CEntityRK7CVectorfhab: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3dhfiih\n_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3dhfiih: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN16IKChainManager_c9IsLookingEP4CPed\n_ZN16IKChainManager_c9IsLookingEP4CPed: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN18CEventKnockOffBike12SetPedOutCarEP4CPed\n_ZN18CEventKnockOffBike12SetPedOutCarEP4CPed: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN18CEventKnockOffBike18CalcForcesAndAnimsEP4CPed\n_ZN18CEventKnockOffBike18CalcForcesAndAnimsEP4CPed: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN18CEventKnockOffBike18SetPedSafePositionEP4CPed\n_ZN18CEventKnockOffBike18SetPedSafePositionEP4CPed: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN18CEventKnockOffBikeC1EP8CVehicleRK7CVectorS4_ff11eWeaponTypeaiP4CPedbb\n_ZN18CEventKnockOffBikeC1EP8CVehicleRK7CVectorS4_ff11eWeaponTypeaiP4CPedbb: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN18CEventKnockOffBikeC1Ev\n_ZN18CEventKnockOffBikeC1Ev: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN18CEventKnockOffBikeD1Ev\n_ZN18CEventKnockOffBikeD1Ev: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN18CInterestingEvents3AddENS_5ETypeEP7CEntity\n_ZN18CInterestingEvents3AddENS_5ETypeEP7CEntity: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN18CTaskComplexFacial10SetRequestEiiii\n_ZN18CTaskComplexFacial10SetRequestEiiii: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN18CTaskComplexOnFireC1Ev\n_ZN18CTaskComplexOnFireC1Ev: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN18CTaskComplexWander22GetWanderTaskByPedTypeERK4CPed\n_ZN18CTaskComplexWander22GetWanderTaskByPedTypeERK4CPed: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN18CTaskGangHasslePedC1EP4CPediii\n_ZN18CTaskGangHasslePedC1EP4CPediii: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN18CTaskSimpleChoking11UpdateChokeEP4CPedS1_h\n_ZN18CTaskSimpleChoking11UpdateChokeEP4CPedS1_h: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN18CTaskSimpleChokingC1EP4CPedh\n_ZN18CTaskSimpleChokingC1EP4CPedh: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN18CTaskSimpleHitHeadC1Ev\n_ZN18CTaskSimpleHitHeadC1Ev: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN18CTaskSimpleRunAnimC2E12AssocGroupId11AnimationIdfiPKcb\n_ZN18CTaskSimpleRunAnimC2E12AssocGroupId11AnimationIdfiPKcb: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN19CEventDraggedOutCarC1EPK8CVehiclePK4CPedb\n_ZN19CEventDraggedOutCarC1EPK8CVehiclePK4CPedb: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN19CEventDraggedOutCarD1Ev\n_ZN19CEventDraggedOutCarD1Ev: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN19CTaskComplexInWaterC1Ev\n_ZN19CTaskComplexInWaterC1Ev: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN20CPedGeometryAnalyser15CanPedTargetPedER4CPedS1_b\n_ZN20CPedGeometryAnalyser15CanPedTargetPedER4CPedS1_b: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN20CPedGeometryAnalyser17ComputePedHitSideERK4CPedRK7CVector\n_ZN20CPedGeometryAnalyser17ComputePedHitSideERK4CPedRK7CVector: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN20CPedGeometryAnalyser18CanPedJumpObstacleERK4CPedRK7CEntity\n_ZN20CPedGeometryAnalyser18CanPedJumpObstacleERK4CPedRK7CEntity: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN20CPedGeometryAnalyser18CanPedJumpObstacleERK4CPedRK7CEntityRK7CVectorS8_\n_ZN20CPedGeometryAnalyser18CanPedJumpObstacleERK4CPedRK7CEntityRK7CVectorS8_: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN20CPedGeometryAnalyser20ComputeEntityHitSideERK4CPedR7CEntity\n_ZN20CPedGeometryAnalyser20ComputeEntityHitSideERK4CPedR7CEntity: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN20CPedGeometryAnalyser27ComputeMoveDirToAvoidEntityERK4CPedR7CEntityR7CVector\n_ZN20CPedGeometryAnalyser27ComputeMoveDirToAvoidEntityERK4CPedR7CEntityR7CVector: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN20CPedGeometryAnalyser30ComputeEntityBoundingBoxPlanesEfR7CEntityP7CVectorPf\n_ZN20CPedGeometryAnalyser30ComputeEntityBoundingBoxPlanesEfR7CEntityP7CVectorPf: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN20CPedGeometryAnalyser31ComputeEntityBoundingBoxCornersEfR7CEntityP7CVector\n_ZN20CPedGeometryAnalyser31ComputeEntityBoundingBoxCornersEfR7CEntityP7CVector: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN20CPedGeometryAnalyser34ComputeRouteRoundEntityBoundingBoxERK4CPedR7CEntityRK7CVectorR11CPointRoutei\n_ZN20CPedGeometryAnalyser34ComputeRouteRoundEntityBoundingBoxERK4CPedR7CEntityRK7CVectorR11CPointRoutei: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN20CTaskComplexLeaveCarC1EP8CVehicleiibb\n_ZN20CTaskComplexLeaveCarC1EP8CVehicleiibb: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN20CTaskComplexRoadRageC1EP4CPed\n_ZN20CTaskComplexRoadRageC1EP4CPed: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN20CTaskComplexSequence7AddTaskEP5CTask\n_ZN20CTaskComplexSequence7AddTaskEP5CTask: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN20CTaskComplexSequenceC1Ev\n_ZN20CTaskComplexSequenceC1Ev: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN20CTaskComplexStealCarC1EP8CVehicle\n_ZN20CTaskComplexStealCarC1EP8CVehicle: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN20CTaskInteriorUseInfoC1EP14InteriorInfo_tP10Interior_cih\n_ZN20CTaskInteriorUseInfoC1EP14InteriorInfo_tP10Interior_cih: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN20CTaskSimpleShakeFistC1Ev\n_ZN20CTaskSimpleShakeFistC1Ev: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN21CPedGroupIntelligence8AddEventER6CEvent\n_ZN21CPedGroupIntelligence8AddEventER6CEvent: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN21CTaskComplexArrestPedC1EP4CPed\n_ZN21CTaskComplexArrestPedC1EP4CPed: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN21CTaskComplexFleePoint12ms_iFleeTimeE\n.bss\n.align 8\n_ZN21CTaskComplexFleePoint12ms_iFleeTimeE: .zero 8192\n.text");
__asm__(".globl _ZN21CTaskComplexFleePoint16ms_fSafeDistanceE\n.bss\n.align 8\n_ZN21CTaskComplexFleePoint16ms_fSafeDistanceE: .zero 8192\n.text");
__asm__(".globl _ZN21CTaskComplexFleePointC1ERK7CVectorbfi\n_ZN21CTaskComplexFleePointC1ERK7CVectorbfi: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN21CTaskComplexUseEffectC1EP9C2dEffectP7CEntity\n_ZN21CTaskComplexUseEffectC1EP9C2dEffectP7CEntity: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN21CTaskSimpleGunControlC1EP7CEntityPK7CVectorS4_asi\n_ZN21CTaskSimpleGunControlC1EP7CEntityPK7CVectorS4_asi: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN21CTaskSimpleStandStillC1Eibbf\n_ZN21CTaskSimpleStandStillC1Eibbf: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN21CTaskSimpleStandStillC2Eibbf\n_ZN21CTaskSimpleStandStillC2Eibbf: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN22CEventEditableResponseC2Ev\n_ZN22CEventEditableResponseC2Ev: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN22CEventVehicleCollision20ms_fMaxPlayerImpulseE\n.bss\n.align 8\n_ZN22CEventVehicleCollision20ms_fMaxPlayerImpulseE: .zero 8192\n.text");
__asm__(".globl _ZN22CPedScriptedTaskRecord28GetRecordAssociatedWithEventEP19CEventScriptCommand\n_ZN22CPedScriptedTaskRecord28GetRecordAssociatedWithEventEP19CEventScriptCommand: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN22CTaskComplexDestroyCarC1EP8CVehiclejjj\n_ZN22CTaskComplexDestroyCarC1EP8CVehiclejjj: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN22CTaskComplexFleeEntity12ms_iFleeTimeE\n.bss\n.align 8\n_ZN22CTaskComplexFleeEntity12ms_iFleeTimeE: .zero 8192\n.text");
__asm__(".globl _ZN22CTaskComplexFleeEntity16ms_fSafeDistanceE\n.bss\n.align 8\n_ZN22CTaskComplexFleeEntity16ms_fSafeDistanceE: .zero 8192\n.text");
__asm__(".globl _ZN22CTaskComplexFleeEntity24ms_iEntityPosCheckPeriodE\n.bss\n.align 8\n_ZN22CTaskComplexFleeEntity24ms_iEntityPosCheckPeriodE: .zero 8192\n.text");
__asm__(".globl _ZN22CTaskComplexFleeEntity28ms_fEntityPosChangeThresholdE\n.bss\n.align 8\n_ZN22CTaskComplexFleeEntity28ms_fEntityPosChangeThresholdE: .zero 8192\n.text");
__asm__(".globl _ZN22CTaskComplexFleeEntityC1EP7CEntitybfiif\n_ZN22CTaskComplexFleeEntityC1EP7CEntitybfiif: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN22CTaskComplexPassObjectC1EP4CPedh\n_ZN22CTaskComplexPassObjectC1EP4CPedh: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN22CTaskComplexStuckInAirC1Ev\n_ZN22CTaskComplexStuckInAirC1Ev: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN22CTaskSimpleGangDriveByC1EP7CEntityPK7CVectorfaab\n_ZN22CTaskSimpleGangDriveByC1EP7CEntityPK7CVectorfaab: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN23CEventBuildingCollision24CanTreatBuildingAsObjectERK9CBuilding\n_ZN23CEventBuildingCollision24CanTreatBuildingAsObjectERK9CBuilding: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN23CTaskComplexEvasiveStepC1EP7CEntityRK7CVector\n_ZN23CTaskComplexEvasiveStepC1EP7CEntityRK7CVector: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN23CTaskComplexHitResponseC1Ei\n_ZN23CTaskComplexHitResponseC1Ei: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN23CTaskComplexPartnerChatC1EPcP4CPedhfihh7CVector\n_ZN23CTaskComplexPartnerChatC1EPcP4CPedhfihh7CVector: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN23CTaskComplexPartnerDealC1EPcP4CPedhf7CVector\n_ZN23CTaskComplexPartnerDealC1EPcP4CPedhf7CVector: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN23CTaskComplexSignalAtPedC1EP4CPedih\n_ZN23CTaskComplexSignalAtPedC1EP4CPedih: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN23CTaskComplexUseSequenceC1Ei\n_ZN23CTaskComplexUseSequenceC1Ei: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN23CTaskSimplePlayerOnFireC1Ev\n_ZN23CTaskSimplePlayerOnFireC1Ev: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN23CTaskSimpleRunTimedAnimC2E12AssocGroupId11AnimationIdffiiPKcb\n_ZN23CTaskSimpleRunTimedAnimC2E12AssocGroupId11AnimationIdffiiPKcb: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN24CTaskComplexFallAndGetUpC1E11AnimationId12AssocGroupIdi\n_ZN24CTaskComplexFallAndGetUpC1E11AnimationId12AssocGroupIdi: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN24CTaskComplexFallAndGetUpC1Eii\n_ZN24CTaskComplexFallAndGetUpC1Eii: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN24CTaskComplexFleeAnyMeans13ms_iShootTimeE\n.bss\n.align 8\n_ZN24CTaskComplexFleeAnyMeans13ms_iShootTimeE: .zero 8192\n.text");
__asm__(".globl _ZN24CTaskComplexFleeAnyMeans16ms_fStealCarDistE\n.bss\n.align 8\n_ZN24CTaskComplexFleeAnyMeans16ms_fStealCarDistE: .zero 8192\n.text");
__asm__(".globl _ZN24CTaskComplexFleeAnyMeans20ms_iShootRecoverTimeE\n.bss\n.align 8\n_ZN24CTaskComplexFleeAnyMeans20ms_iShootRecoverTimeE: .zero 8192\n.text");
__asm__(".globl _ZN24CTaskComplexFleeAnyMeansC1EP7CEntitybfiiifif\n_ZN24CTaskComplexFleeAnyMeansC1EP7CEntitybfiiifif: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN24CTaskComplexGangFollower15ms_nUseClimbingE\n.bss\n.align 8\n_ZN24CTaskComplexGangFollower15ms_nUseClimbingE: .zero 8192\n.text");
__asm__(".globl _ZN24CTaskComplexInAirAndLandC1Ebb\n_ZN24CTaskComplexInAirAndLandC1Ebb: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN24CTaskComplexKillCriminalC1EP4CPedb\n_ZN24CTaskComplexKillCriminalC1EP4CPedb: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN24CTaskComplexPartnerGreetC1EPcP4CPedhfi7CVector\n_ZN24CTaskComplexPartnerGreetC1EPcP4CPedhfi7CVector: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN24CTaskComplexPartnerShoveC1EPcP4CPedhfi7CVector\n_ZN24CTaskComplexPartnerShoveC1EPcP4CPedhfi7CVector: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN24CTaskComplexWalkRoundCarC1EiRK7CVectorPK8CVehiclebi\n_ZN24CTaskComplexWalkRoundCarC1EiRK7CVectorPK8CVehiclebi: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN25CEventGotKnockedOverByCarC1EP8CVehicle\n_ZN25CEventGotKnockedOverByCarC1EP8CVehicle: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN25CEventGotKnockedOverByCarD1Ev\n_ZN25CEventGotKnockedOverByCarD1Ev: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN25CTaskComplexHitPedWithCar25ComputeEvasiveStepMoveDirERK4CPedP8CVehicle\n_ZN25CTaskComplexHitPedWithCar25ComputeEvasiveStepMoveDirERK4CPedP8CVehicle: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN25CTaskComplexHitPedWithCarC1EP8CVehiclef\n_ZN25CTaskComplexHitPedWithCarC1EP8CVehiclef: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN25CTaskComplexKillPedOnFootC1EP4CPedijjji\n_ZN25CTaskComplexKillPedOnFootC1EP4CPedijjji: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN25CTaskComplexPolicePursuitC1Ev\n_ZN25CTaskComplexPolicePursuitC1Ev: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN25CTaskComplexWalkRoundFireC1EiRK7CVectorfS2_\n_ZN25CTaskComplexWalkRoundFireC1EiRK7CVectorfS2_: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN25CTaskSimpleAchieveHeading20ms_fHeadingToleranceE\n.bss\n.align 8\n_ZN25CTaskSimpleAchieveHeading20ms_fHeadingToleranceE: .zero 8192\n.text");
__asm__(".globl _ZN25CTaskSimpleAchieveHeading25ms_fHeadingChangeRateFracE\n.bss\n.align 8\n_ZN25CTaskSimpleAchieveHeading25ms_fHeadingChangeRateFracE: .zero 8192\n.text");
__asm__(".globl _ZN25CTaskSimpleAchieveHeadingC1Efff\n_ZN25CTaskSimpleAchieveHeadingC1Efff: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN26CTaskComplexDragPedFromCarC1EP4CPedi\n_ZN26CTaskComplexDragPedFromCarC1EP4CPedi: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN26CTaskComplexSmartFleePoint12ms_iFleeTimeE\n.bss\n.align 8\n_ZN26CTaskComplexSmartFleePoint12ms_iFleeTimeE: .zero 8192\n.text");
__asm__(".globl _ZN26CTaskComplexSmartFleePoint16ms_fSafeDistanceE\n.bss\n.align 8\n_ZN26CTaskComplexSmartFleePoint16ms_fSafeDistanceE: .zero 8192\n.text");
__asm__(".globl _ZN26CTaskComplexSmartFleePointC1ERK7CVectorbfi\n_ZN26CTaskComplexSmartFleePointC1ERK7CVectorbfi: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN27CTaskComplexCarDriveMissionC2EP8CVehicleP7CEntityiif\n_ZN27CTaskComplexCarDriveMissionC2EP8CVehicleP7CEntityiif: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN27CTaskComplexExtinguishFiresC1Ev\n_ZN27CTaskComplexExtinguishFiresC1Ev: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN27CTaskComplexGangJoinRespondC1Eh\n_ZN27CTaskComplexGangJoinRespondC1Eh: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN27CTaskComplexLeaveCarAndFleeC1EP8CVehicleRK7CVectoriib\n_ZN27CTaskComplexLeaveCarAndFleeC1EP8CVehicleRK7CVectoriib: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN27CTaskComplexMoveBackAndJumpC1Ev\n_ZN27CTaskComplexMoveBackAndJumpC1Ev: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN27CTaskComplexSmartFleeEntity12ms_iFleeTimeE\n.bss\n.align 8\n_ZN27CTaskComplexSmartFleeEntity12ms_iFleeTimeE: .zero 8192\n.text");
__asm__(".globl _ZN27CTaskComplexSmartFleeEntity16ms_fSafeDistanceE\n.bss\n.align 8\n_ZN27CTaskComplexSmartFleeEntity16ms_fSafeDistanceE: .zero 8192\n.text");
__asm__(".globl _ZN27CTaskComplexSmartFleeEntity24ms_iEntityPosCheckPeriodE\n.bss\n.align 8\n_ZN27CTaskComplexSmartFleeEntity24ms_iEntityPosCheckPeriodE: .zero 8192\n.text");
__asm__(".globl _ZN27CTaskComplexSmartFleeEntity28ms_fEntityPosChangeThresholdE\n.bss\n.align 8\n_ZN27CTaskComplexSmartFleeEntity28ms_fEntityPosChangeThresholdE: .zero 8192\n.text");
__asm__(".globl _ZN27CTaskComplexSmartFleeEntityC1EP7CEntitybfiif\n_ZN27CTaskComplexSmartFleeEntityC1EP7CEntitybfiif: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN27CTaskComplexWalkRoundObjectC1EiRK7CVectorP7CEntity\n_ZN27CTaskComplexWalkRoundObjectC1EiRK7CVectorP7CEntity: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN28CPedDamageResponseCalculator21ComputeDamageResponseEP4CPedR18CPedDamageResponseb\n_ZN28CPedDamageResponseCalculator21ComputeDamageResponseEP4CPedR18CPedDamageResponseb: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN28CPedDamageResponseCalculatorC1EPK7CEntityf11eWeaponType14ePedPieceTypesb\n_ZN28CPedDamageResponseCalculatorC1EPK7CEntityf11eWeaponType14ePedPieceTypesb: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN28CPedDamageResponseCalculatorD1Ev\n_ZN28CPedDamageResponseCalculatorD1Ev: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN28CTaskComplexEnterCarAsDriverC1EP8CVehicle\n_ZN28CTaskComplexEnterCarAsDriverC1EP8CVehicle: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN28CTaskComplexFollowPointRoute16ms_fTargetRadiusE\n.bss\n.align 8\n_ZN28CTaskComplexFollowPointRoute16ms_fTargetRadiusE: .zero 8192\n.text");
__asm__(".globl _ZN28CTaskComplexFollowPointRoute20ms_fSlowDownDistanceE\n.bss\n.align 8\n_ZN28CTaskComplexFollowPointRoute20ms_fSlowDownDistanceE: .zero 8192\n.text");
__asm__(".globl _ZN28CTaskComplexFollowPointRouteC1EiRK11CPointRouteiffbbb\n_ZN28CTaskComplexFollowPointRouteC1EiRK11CPointRouteiffbbb: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN28CTaskComplexSeekEntityAimingC1EP7CEntityff\n_ZN28CTaskComplexSeekEntityAimingC1EP7CEntityff: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN29CTaskComplexLeaveCarAndWanderC1EP8CVehicleiib\n_ZN29CTaskComplexLeaveCarAndWanderC1EP8CVehicleiib: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN29CTaskComplexProstituteSolicitC1EP4CPed\n_ZN29CTaskComplexProstituteSolicitC1EP4CPed: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN29CTaskComplexReactToGunAimedAtC1EP4CPed\n_ZN29CTaskComplexReactToGunAimedAtC1EP4CPed: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN30CTaskComplexGetUpAndStandStillC1Ev\n_ZN30CTaskComplexGetUpAndStandStillC1Ev: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN30CTaskComplexInvestigateDeadPedC1EP4CPed\n_ZN30CTaskComplexInvestigateDeadPedC1EP4CPed: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN31CTaskComplexEnterCarAsPassengerC1EP8CVehicleib\n_ZN31CTaskComplexEnterCarAsPassengerC1EP8CVehicleib: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN31CTaskComplexEvasiveDiveAndGetUpC1EP8CVehicleiRK7CVectorb\n_ZN31CTaskComplexEvasiveDiveAndGetUpC1EP8CVehicleiRK7CVectorb: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN31CTaskComplexEvasiveDiveAndGetUpC2EP8CVehicleiRK7CVectorb\n_ZN31CTaskComplexEvasiveDiveAndGetUpC2EP8CVehicleiRK7CVectorb: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN32CTaskComplexKillPedOnFootStealthC1EP4CPed\n_ZN32CTaskComplexKillPedOnFootStealthC1EP4CPed: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN32CTaskComplexScreamInCarThenLeaveC1EP8CVehiclei\n_ZN32CTaskComplexScreamInCarThenLeaveC1EP8CVehiclei: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN34CBuildingPotentialCollisionScanner20ms_fNormalZThresholdE\n.bss\n.align 8\n_ZN34CBuildingPotentialCollisionScanner20ms_fNormalZThresholdE: .zero 8192\n.text");
__asm__(".globl _ZN34CTaskComplexInvestigateDisturbanceC1ERK7CVectorP7CEntity\n_ZN34CTaskComplexInvestigateDisturbanceC1ERK7CVectorP7CEntity: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN34CTaskSimpleWaitUntilAreaCodesMatchC1EP4CPed\n_ZN34CTaskSimpleWaitUntilAreaCodesMatchC1EP4CPed: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN35CTaskComplexTurnToFaceEntityOrCoordC1EP7CEntityff\n_ZN35CTaskComplexTurnToFaceEntityOrCoordC1EP7CEntityff: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN36CTaskComplexWalkRoundBuildingAttemptC1EiP7CEntityRK7CVectorS4_S4_b\n_ZN36CTaskComplexWalkRoundBuildingAttemptC1EiP7CEntityRK7CVectorS4_S4_b: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN36CTaskComplexWalkRoundBuildingAttemptC1EiRK7CVectorS2_S2_b\n_ZN36CTaskComplexWalkRoundBuildingAttemptC1EiRK7CVectorS2_S2_b: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN39CTaskComplexAvoidOtherPedWhileWanderingC1EP4CPedRK7CVectori\n_ZN39CTaskComplexAvoidOtherPedWhileWanderingC1EP4CPedRK7CVectori: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN43CTaskComplexUseClosestFreeScriptedAttractorC1Eb\n_ZN43CTaskComplexUseClosestFreeScriptedAttractorC1Eb: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN43CTaskComplexUseClosestFreeScriptedAttractorC2Eb\n_ZN43CTaskComplexUseClosestFreeScriptedAttractorC2Eb: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN4CCam22GetWeaponFirstPersonOnEv\n_ZN4CCam22GetWeaponFirstPersonOnEv: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN4CPed11SetPedStateE9ePedState\n_ZN4CPed11SetPedStateE9ePedState: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN4CPed22RestartNonPartialAnimsEv\n_ZN4CPed22RestartNonPartialAnimsEv: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN4CPed3SayEtjfhhh\n_ZN4CPed3SayEtjfhhh: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN5CTask10IsGoToTaskEPKS_\n_ZN5CTask10IsGoToTaskEPKS_: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN5CTasknwEm\n_ZN5CTasknwEm: jmp eh_alloc");
__asm__(".globl _ZN6CEventnwEm\n_ZN6CEventnwEm: jmp eh_alloc");
__asm__(".globl _ZN6CTimer12ms_fTimeStepE\n.bss\n.align 8\n_ZN6CTimer12ms_fTimeStepE: .zero 8192\n.text");
__asm__(".globl _ZN6CTimer22m_snTimeInMillisecondsE\n.bss\n.align 8\n_ZN6CTimer22m_snTimeInMillisecondsE: .zero 8192\n.text");
__asm__(".globl _ZN7CDarkel20RegisterKillByPlayerEPK4CPed11eWeaponTypebi\n_ZN7CDarkel20RegisterKillByPlayerEPK4CPed11eWeaponTypebi: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN7CEntity17RegisterReferenceEPPS_\n_ZN7CEntity17RegisterReferenceEPPS_: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN7CWanted20SetWantedLevelNoDropEi\n_ZN7CWanted20SetWantedLevelNoDropEi: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN8CGeneral16LimitRadianAngleEf\n_ZN8CGeneral16LimitRadianAngleEf: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN8CGeneral27GetRadianAngleBetweenPointsEffff\n_ZN8CGeneral27GetRadianAngleBetweenPointsEffff: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZN9CPhysical14ApplyMoveForceE7CVector\n_ZN9CPhysical14ApplyMoveForceE7CVector: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZNK11CEventGroup14GetEventOfTypeEi\n_ZNK11CEventGroup14GetEventOfTypeEi: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZNK11CEventGroup23GetHighestPriorityEventEv\n_ZNK11CEventGroup23GetHighestPriorityEventEv: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZNK12CEventDamage10AffectsPedEP4CPed\n_ZNK12CEventDamage10AffectsPedEP4CPed: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZNK12CEventDamage13ProcessDamageEP4CPed\n_ZNK12CEventDamage13ProcessDamageEP4CPed: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZNK12CEventDamage15ComputeHeadShotERb\n_ZNK12CEventDamage15ComputeHeadShotERb: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZNK12CTaskManager13GetActiveTaskEv\n_ZNK12CTaskManager13GetActiveTaskEv: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZNK12CTaskManager16GetTaskSecondaryEi\n_ZNK12CTaskManager16GetTaskSecondaryEi: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZNK12CTaskManager20FindActiveTaskByTypeEi\n_ZNK12CTaskManager20FindActiveTaskByTypeEi: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZNK12CTaskManager21GetSimplestActiveTaskEv\n_ZNK12CTaskManager21GetSimplestActiveTaskEv: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZNK16CPedIntelligence11GetTaskDuckEb\n_ZNK16CPedIntelligence11GetTaskDuckEb: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZNK16CPedIntelligence13GetTaskUseGunEv\n_ZNK16CPedIntelligence13GetTaskUseGunEv: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZNK16CPedIntelligence14FindTaskByTypeEi\n_ZNK16CPedIntelligence14FindTaskByTypeEi: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZNK16CPedIntelligence14IsFriendlyWithERK4CPed\n_ZNK16CPedIntelligence14IsFriendlyWithERK4CPed: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZNK16CPedIntelligence15GetTaskFightingEv\n_ZNK16CPedIntelligence15GetTaskFightingEv: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZNK16CPedIntelligence24GetMoveStateFromGoToTaskEv\n_ZNK16CPedIntelligence24GetMoveStateFromGoToTaskEv: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZNK19CPedGroupMembership8IsLeaderEPK4CPed\n_ZNK19CPedGroupMembership8IsLeaderEPK4CPed: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZNK19CPedGroupMembership9GetLeaderEv\n_ZNK19CPedGroupMembership9GetLeaderEv: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZNK20CPedAttractorManager12HasEmptySlotEPK9C2dEffectPK7CEntity\n_ZNK20CPedAttractorManager12HasEmptySlotEPK9C2dEffectPK7CEntity: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZNK21CEventObjectCollision17IsHeadOnCollisionERK4CPed\n_ZNK21CEventObjectCollision17IsHeadOnCollisionERK4CPed: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZNK23CEventBuildingCollision17IsHeadOnCollisionERK4CPed\n_ZNK23CEventBuildingCollision17IsHeadOnCollisionERK4CPed: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZNK4CPed8IsPlayerEv\n_ZNK4CPed8IsPlayerEv: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZNK7CWeapon11IsTypeMeleeEv\n_ZNK7CWeapon11IsTypeMeleeEv: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZNK8CVehicle8IsDriverEPK4CPed\n_ZNK8CVehicle8IsDriverEPK4CPed: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl _ZTV14CTaskSimpleSay\n.bss\n.align 8\n_ZTV14CTaskSimpleSay: .zero 8192\n.text");
__asm__(".globl _ZTV16CTaskSimpleCower\n.bss\n.align 8\n_ZTV16CTaskSimpleCower: .zero 8192\n.text");
__asm__(".globl _ZTV16CTaskSimplePause\n.bss\n.align 8\n_ZTV16CTaskSimplePause: .zero 8192\n.text");
__asm__(".globl _ZTV18CTaskSimpleHandsUp\n.bss\n.align 8\n_ZTV18CTaskSimpleHandsUp: .zero 8192\n.text");
__asm__(".globl _ZTV22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorStandardE\n.bss\n.align 8\n_ZTV22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorStandardE: .zero 8192\n.text");
__asm__(".globl _ZTV22CTaskSimpleOnEscalator\n.bss\n.align 8\n_ZTV22CTaskSimpleOnEscalator: .zero 8192\n.text");
__asm__(".globl _ZTV23CTaskComplexLeaveAnyCar\n.bss\n.align 8\n_ZTV23CTaskComplexLeaveAnyCar: .zero 8192\n.text");
__asm__(".globl _ZTV29CEventLeaderExitedCarAsDriver\n.bss\n.align 8\n_ZTV29CEventLeaderExitedCarAsDriver: .zero 8192\n.text");
__asm__(".globl _ZTV32CEntitySeekPosCalculatorStandard\n.bss\n.align 8\n_ZTV32CEntitySeekPosCalculatorStandard: .zero 8192\n.text");
__asm__(".globl _ZTV34CTaskComplexCarDriveMissionKillPed\n.bss\n.align 8\n_ZTV34CTaskComplexCarDriveMissionKillPed: .zero 8192\n.text");
__asm__(".globl _ZTV36CTaskComplexCarDriveMissionFleeScene\n.bss\n.align 8\n_ZTV36CTaskComplexCarDriveMissionFleeScene: .zero 8192\n.text");
__asm__(".globl _ZTV42CTaskComplexDiveFromAttachedEntityAndGetUp\n.bss\n.align 8\n_ZTV42CTaskComplexDiveFromAttachedEntityAndGetUp: .zero 8192\n.text");
__asm__(".globl _ZTV46CTaskComplexUseClosestFreeScriptedAttractorRun\n.bss\n.align 8\n_ZTV46CTaskComplexUseClosestFreeScriptedAttractorRun: .zero 8192\n.text");
__asm__(".globl _ZTV49CTaskComplexUseClosestFreeScriptedAttractorSprint\n.bss\n.align 8\n_ZTV49CTaskComplexUseClosestFreeScriptedAttractorSprint: .zero 8192\n.text");
__asm__(".globl __gxx_personality_v0\n__gxx_personality_v0: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl __stack_chk_fail\n__stack_chk_fail: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");
__asm__(".globl g_InterestingEvents\n.bss\n.align 8\ng_InterestingEvents: .zero 8192\n.text");
__asm__(".globl g_ikChainMan\n.bss\n.align 8\ng_ikChainMan: .zero 8192\n.text");
__asm__(".globl sincosf\nsincosf: xor %eax,%eax\n pxor %xmm0,%xmm0\n ret");

namespace {
int g_eventType = 0;
int g_deleted = 0;
void* FakeClone(void* self) { return self; }
int FakeType(void*) { return g_eventType; }
int FakePriority(void*) { return 7; }
bool FakeTrue(void*) { return true; }
bool FakeFalse(void*) { return false; }
void* FakeNull(void*) { return nullptr; }
void FakeDelete(void*) { g_deleted++; }
void* g_vtbl[20];
struct FakeEvent { void* vtbl; char pad[0x60]; };
FakeEvent MakeEvent(int type, int16_t taskType = 200) {
    FakeEvent e{}; e.vtbl = g_vtbl;
    *reinterpret_cast<int16_t*>(reinterpret_cast<char*>(&e) + 0xE) = taskType;
    g_eventType = type;
    return e;
}
} // namespace
int main() {
    for (auto& p : g_vtbl) p = reinterpret_cast<void*>(&FakeNull);
    g_vtbl[1] = reinterpret_cast<void*>(&FakeDelete);
    g_vtbl[2] = reinterpret_cast<void*>(&FakeType);
    g_vtbl[3] = reinterpret_cast<void*>(&FakePriority);
    g_vtbl[5] = reinterpret_cast<void*>(&FakeClone);
    g_vtbl[10] = reinterpret_cast<void*>(&FakeFalse);
    g_vtbl[12] = reinterpret_cast<void*>(&FakeTrue);
    g_vtbl[16] = reinterpret_cast<void*>(&FakeFalse);

    // IsTemporaryEvent table
    for (int t : {1,2,3,4,5,6,12,13,33,44,46,56,59,60,67,74,93}) {
        auto e = MakeEvent(t);
        assert(CEventHandler::IsTemporaryEvent(*reinterpret_cast<CEvent*>(&e)));
    }
    for (int t : {0,9,10,32,42,96}) {
        auto e = MakeEvent(t);
        assert(!CEventHandler::IsTemporaryEvent(*reinterpret_cast<CEvent*>(&e)));
    }
    // History: non-temp record, priority, responding, flush
    {
        CEventHandlerHistory h{};
        auto e = MakeEvent(9);
        h.RecordCurrentEvent(nullptr, *reinterpret_cast<CEvent*>(&e));
        assert(h.m_pCurrentEventActive == reinterpret_cast<CEvent*>(&e));
        assert(h.GetCurrentEventPriority() == 7);
        assert(h.IsRespondingToEvent(9));
        assert(h.IsRespondingToEvent(-1));
        h.ClearNonTempEvent();
        assert(!h.m_pCurrentEventActive);
        assert(g_deleted >= 1);
    }
    // History: temp record stores active, tick restores
    {
        CEventHandlerHistory h{};
        auto active = MakeEvent(9);
        h.RecordCurrentEvent(nullptr, *reinterpret_cast<CEvent*>(&active));
        auto temp = MakeEvent(1);
        h.RecordCurrentEvent(nullptr, *reinterpret_cast<CEvent*>(&temp));
        assert(h.m_pCurrentEventPassive == reinterpret_cast<CEvent*>(&temp));
        assert(h.m_pStoredEventActive == reinterpret_cast<CEvent*>(&active));
        h.ClearTempEvent();
        h.TickStoredEvent(nullptr);
        assert(h.m_pCurrentEventActive == reinterpret_cast<CEvent*>(&active));
        assert(!h.m_pStoredEventActive);
    }
    // Script command ignored
    {
        CEventHandlerHistory h{};
        auto e = MakeEvent(32);
        h.RecordCurrentEvent(nullptr, *reinterpret_cast<CEvent*>(&e));
        assert(!h.GetCurrentEvent());
        assert(h.GetCurrentEventPriority() == -1);
    }
    // Handler ctor / current type / flush
    {
        alignas(8) static char ped[0x1000];
        std::memset(ped, 0, sizeof(ped));
        CEventHandler handler(reinterpret_cast<CPed*>(ped));
        assert(handler.GetCurrentEventType() == -1);
        auto e = MakeEvent(10);
        *reinterpret_cast<int32_t*>(reinterpret_cast<char*>(&e) + 0x10) = 123;
        handler.ComputeDeathResponse(reinterpret_cast<CEvent*>(&e), nullptr, nullptr);
        assert(handler.m_pTaskEventResponse != nullptr);
        *reinterpret_cast<void**>(handler.m_pTaskEventResponse) = g_vtbl;
        handler.Flush();
        assert(!handler.m_pTaskEventResponse);
    }
    // Editable 200 = no response (DeadPed non-player path via stub IsPlayer=0)
    {
        alignas(8) static char ped[0x1000];
        std::memset(ped, 0, sizeof(ped));
        CEventHandler handler(reinterpret_cast<CPed*>(ped));
        auto e = MakeEvent(11, 200);
        *reinterpret_cast<void**>(reinterpret_cast<char*>(&e) + 0x18) = ped;
        handler.m_pTaskEventResponse = reinterpret_cast<CTask*>(ped);
        handler.ComputeDeadPedResponse(reinterpret_cast<CEvent*>(&e), nullptr, nullptr);
        assert(handler.m_pTaskEventResponse == nullptr);
    }
    std::printf("test_event_handler OK\n");
    return 0;
}

