#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h" // CVector

// CCarCtrl — Control/carctrl.cpp in the original (DWARF
// carctrl.h:123, byte_size 1, all-static). All 119 ledger symbols
// (0x3AAAFC..0x3C1154) reimplemented in CarCtrl.cpp from the arm64
// disassembly + DWARF of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Static storage below is owned by this repo for now; each comment
// gives the original address (libGTASA+offset) so it can later be
// bound to the real global. Types are DWARF (TERAMATI); Bool8 /
// Uint8 in DWARF is uint8 here (same ABI/mangling), Bool (the
// ChoosePoliceCarModel argument) is uint32 (mangled 'j').
//
// NOTE (integration/dedupe, coordinator): Core/Physical.h still
// carries a placeholder `class CCarCtrl` with only
// SwitchVehicleToRealPhysics/FindGhostRoadHeight; including it
// next to this header is a redefinition until the placeholder is
// removed. Pad.cpp/Streaming.cpp call CreateCarForScript /
// ChooseCarModelToLoad through asm-labelled aliases (same mangled
// names as below, so they dedupe at link time).
//
// CNodeAddress / CLinkAddress (Control/pathfind.h:105 / :145 in
// the original) are defined here because CCarCtrl passes them by
// value; move them to a PathFind header when that class is
// reversed (dedupe then). Empty node is Region/Index 0xFFFF
// (TERAMATI from SetEmpty inlines in this TU).

class CVehicle;
class CAutomobile;
class CPlane;
class CHeli;
class CEntity;
class CPhysical;
class CPtrList;

class CNodeAddress {
public:
    uint16 Region; // 0x00 (no NSDMI: orig ctor writes Region only,
    uint16 Index;  // 0x02  Index untouched, batch51 TERAMATI)

    CNodeAddress() = default;
    CNodeAddress(uint16 region, uint16 index)
        : Region(region), Index(index) {}
    uint32 GetRegion() const { return Region; }
    uint32 GetIndex() const { return Index; }
    void Set(uint32 region, uint32 index) {
        Region = static_cast<uint16>(region);
        Index = static_cast<uint16>(index);
    }
    void SetEmpty() { Region = 0xFFFF; Index = 0xFFFF; }
    bool IsEmpty() const { return Region == 0xFFFF; }
    bool operator==(const CNodeAddress& o) const {
        return Region == o.Region && Index == o.Index;
    }
    bool operator!=(const CNodeAddress& o) const {
        return !(*this == o);
    }
};
VALIDATE_SIZE(CNodeAddress, 0x4);
VALIDATE_OFFSET(CNodeAddress, Region, 0x0);
VALIDATE_OFFSET(CNodeAddress, Index, 0x2);

class CLinkAddress {
public:
    uint16 Address = 0xFFFF; // 0x00

    CLinkAddress() = default;
    explicit CLinkAddress(uint16 address) : Address(address) {}
    void SetEmpty() { Address = 0xFFFF; }
    bool IsEmpty() const { return Address == 0xFFFF; }
    bool operator==(const CLinkAddress& o) const {
        return Address == o.Address;
    }
    bool operator!=(const CLinkAddress& o) const {
        return !(*this == o);
    }
};
VALIDATE_SIZE(CLinkAddress, 0x2);
VALIDATE_OFFSET(CLinkAddress, Address, 0x0);

class CCarCtrl {
public:
    static float CarDensityMultiplier;                 // 0x85EBF4, init 1.0f
    static int32 NumRandomCars;                        // 0x976820
    static int32 NumLawEnforcerCars;                   // 0x976824
    static int32 NumMissionCars;                       // 0x976828
    static int32 NumParkedCars;                        // 0x97682C
    static int32 NumPermanentVehicles;                 // 0x976830
    static int32 NumAmbulancesOnDuty;                  // 0x976834
    static int32 NumFireTrucksOnDuty;                  // 0x976838
    static uint32 LastTimeAmbulanceCreated;            // 0x97683C
    static uint32 LastTimeFireTruckCreated;            // 0x976840
    static uint32 LastTimeLawEnforcerCreated;          // 0x976844
    static float TimeNextMadDriverChaseCreated;        // 0x976848
    static uint8 CountDownToCarsAtStart;               // 0x97684C
    static bool bCarsGeneratedAroundCamera;            // 0x97684D
    static int32 MaxNumberOfCarsInUse;                 // 0x85EBF8, init 12
    static int32 MiamiViceCycle;                       // 0x976850
    static uint32 LastTimeMiamiViceGenerated;          // 0x976854
    static bool bAllowEmergencyServicesToBeCreated;    // 0x85EBFC, init true
    static bool bCarIsBeingCreated;                    // 0x976858

    static void Init(); // 0x3AAAFC
    static void ReInit(); // 0x3AAC74
    static CVehicle* GetNewVehicleDependingOnCarModel(int32 CarModel, uint8 CreatedBy); // 0x3AADA8
    static void InitSequence(int32 NumElements); // 0x3AAF28
    static int32 FindSequenceElement(int32 Element); // 0x3AAF7C
    static bool GenerateCarCreationCoors2(CVector Center, float DirectionX, float DirectionY, float RequiredDotProduct, bool bRequiredInside, float CreationDistOnScreen, float CreationDistOffScreen, CVector* pResult, CNodeAddress* pFromNode, CNodeAddress* pToNode, float* pFraction, bool bIgnoreSwitchedOff, bool bNoWater); // 0x3AAFCC
    static void GenerateRandomCars(); // 0x3ABB3C
    static void GenerateOneRandomCar(); // 0x3ABC94
    static void GenerateEmergencyServicesCar(); // 0x3ADA7C
    static int32 ChoosePoliceCarModel(uint32 bNoBikes); // 0x3ADCD8
    static int32 ChooseModel(int32* CarRating); // 0x3ADDF8
    static int32 ChooseBoatModel(); // 0x3AE148
    static void PickNextNodeRandomly(CVehicle* pVehicle); // 0x3AE158
    static float FindSpeedMultiplierWithSpeedFromNodes(int8 SpeedFromNodes); // 0x3AEF8C
    static bool CreatePoliceChase(CVehicle* pLeader, int32 CarRating, CNodeAddress FromNode); // 0x3AEFB4
    static bool CreateConvoy(CVehicle* pLeader, int32 CarRating); // 0x3AF450
    static void SetUpDriverAndPassengersForVehicle(CVehicle* pNewVehicle, int32 CarRating, int32 MinPassengers, bool bMustBeMale, bool bCriminal, int32 MaxPassengers); // 0x3AF8B8
    static CVehicle* CreateCarForScript(int32 ModelIndex, CVector vecPosition, uint8 bAddToMissionCleanup); // 0x3AFA70
    static void JoinCarWithRoadSystem(CVehicle* pVehicle); // 0x3AFDD8
    static void SetCoordsOfScriptCar(CVehicle* pVehicle, float NewX, float NewY, float NewZ, uint8 bClearCarOrientation, uint8 bAddOffset); // 0x3B0000
    static void JoinCarWithRoadAccordingToMission(CVehicle* pVehicle); // 0x3B016C
    static int32 ChooseCarModelToLoad(int32 CarGroup); // 0x3B0240
    static int32 ChooseGangCarModel(int32 gang); // 0x3B02F0
    static void RemoveDistantCars(); // 0x3B02F4
    static void PossiblyRemoveVehicle(CVehicle* pVehicle); // 0x3B0410
    static void RemoveCarsIfThePoolGetsFull(); // 0x3B0920
    static uint8 IsThisVehicleInteresting(CVehicle* pVeh); // 0x3B0B64
    static void UpdateCarOnRails(CVehicle* pVehicle); // 0x3B0B88
    static bool StopCarIfNodesAreInvalid(CVehicle* pVehicle); // 0x3B0FE8
    static void SlowCarOnRailsDownForTrafficAndLights(CVehicle* pVehicle); // 0x3B1090
    static bool PickNextNodeAccordingStrategy(CVehicle* pVehicle); // 0x3B1188
    static void DragCarToPoint(CVehicle* pVehicle, CVector* pCoors); // 0x3B12C8
    static float FindMaximumSpeedForThisCarInTraffic(CVehicle* pVehicle); // 0x3B17A8
    static void SlowCarDownForCarsSectorList(CPtrList& list, CVehicle* pVehicle, float MinX, float MinY, float MaxX, float MaxY, float* pMaxSpeed, float OriginalMaxSpeed); // 0x3B1A38
    static void SlowCarDownForPedsSectorList(CPtrList& list, CVehicle* pVehicle, float MinX, float MinY, float MaxX, float MaxY, float* pMaxSpeed, float OriginalMaxSpeed); // 0x3B1B9C
    static void SlowCarDownForObjectsSectorList(CPtrList& list, CVehicle* pVehicle, float MinX, float MinY, float MaxX, float MaxY, float* pMaxSpeed, float OriginalMaxSpeed); // 0x3B21D8
    static void ScanForPedDanger(CVehicle* pVehicle); // 0x3B237C
    static void SlowCarDownForOtherCar(CEntity* pEntity, CVehicle* pVehicle, float* pMaxSpeed, float OriginalMaxSpeed); // 0x3B256C
    static float TestCollisionBetween2MovingRects_OnlyFrontBumper(CVehicle* pHis, CVehicle* pOurs, float HisSpeedX, float HisSpeedY, CVector* pOurFront, CVector* pHisFront); // 0x3B2910
    static float TestCollisionBetween2MovingRects(CVehicle* pHis, CVehicle* pOurs, float HisSpeedX, float HisSpeedY, CVector* pOurFront, CVector* pHisFront); // 0x3B2A8C
    static void SwitchVehicleToRealPhysics(CVehicle* pVeh); // 0x3B2D18
    static void SlowCarDownForObject(CEntity* pEntity, CVehicle* pVehicle, float* pMaxSpeed, float OriginalMaxSpeed); // 0x3B2D4C
    static float FindAngleToWeaveThroughTraffic(CVehicle* pVehicle, CPhysical* pException, float Direction, float CarOrientation, float CheckDistMult); // 0x3B2E3C
    static void WeaveThroughCarsSectorList(CPtrList& list, CVehicle* pVehicle, CPhysical* pException, float MinX, float MinY, float MaxX, float MaxY, float* pLeftAngle, float* pRightAngle); // 0x3B3300
    static void WeaveThroughPedsSectorList(CPtrList& list, CVehicle* pVehicle, CPhysical* pException, float MinX, float MinY, float MaxX, float MaxY, float* pLeftAngle, float* pRightAngle); // 0x3B3444
    static void WeaveThroughObjectsSectorList(CPtrList& list, CVehicle* pVehicle, float MinX, float MinY, float MaxX, float MaxY, float* pLeftAngle, float* pRightAngle); // 0x3B3584
    static bool PickNextNodeToChaseCar(CVehicle* pVehicle, float CarX, float CarY, float CarZ, CVehicle* pCarWeChase); // 0x3B3A5C
    static bool PickNextNodeToFollowPath(CVehicle* pVehicle); // 0x3B41E0
    static bool IsThisAnAppropriateNode(CVehicle* pVehicle, CNodeAddress VeryOldNode, CNodeAddress OldNode, CNodeAddress CandidateNode, bool bGoingAgainstTraffic, bool bGoingDownOneWayStreet); // 0x3B47E0
    static bool IsAnyoneParking(); // 0x3B4D14
    static bool ThisVehicleShouldTryNotToTurn(CVehicle* pVehicle); // 0x3B4DA0
    static uint8 FindPathDirection(CNodeAddress OldNode, CNodeAddress CurrentNode, CNodeAddress NewNode, bool* pSharpTurn); // 0x3B4E00
    static void PickNextNodeForPlayer(CVehicle* pVehicle); // 0x3B4FA8
    static void SwitchBetweenPhysicsAndGhost(CVehicle* pVehicle); // 0x3B5B44
    static float FindGhostRoadHeight(CVehicle* pVehicle); // 0x3B5C80
    static bool ThisRoadObjectCouldMove(uint32 ModelIndex); // 0x3B5D80
    static float FindSpeedMultiplier(float Angle, float MinAngle, float MaxAngle, float MinSpeed); // 0x3B5D88
    static uint8 JoinCarWithRoadSystemGotoCoors(CVehicle* pVehicle, const CVector& TargetCoors, bool bUseClosestLane, bool bBoat); // 0x3B5E00
    static void SteerAICarWithPhysics(CVehicle* pVehicle); // 0x3B5F68
    static void SteerAICarWithPhysics_OnlyMission(CVehicle* pVehicle, float* pSteerAngle, float* pGasPedal, float* pBrakePedal, bool* pHandBrake); // 0x3B67D8
    static float FindMaxSteerAngle(CVehicle* pVehicle); // 0x3B7840
    static void SteerAICarWithPhysicsHeadingForTarget(CVehicle* pVehicle, CPhysical* pException, float TargetX, float TargetY, float* pSteerAngle, float* pGasPedal, float* pBrakePedal, bool* pHandBrake); // 0x3B7884
    static void SteerAICarWithPhysicsTryingToBlockTarget(CVehicle* pVehicle, CEntity* pTargetEntity, float TargetX, float TargetY, float TargetVelX, float TargetVelY, float* pSteerAngle, float* pGasPedal, float* pBrakePedal, bool* pHandBrake); // 0x3B7BB8
    static void SteerAICarWithPhysicsTryingToBlockTarget_Stop(CVehicle* pVehicle, float TargetX, float TargetY, float TargetVelX, float TargetVelY, float* pSteerAngle, float* pGasPedal, float* pBrakePedal, bool* pHandBrake); // 0x3B7C7C
    static void SteerAICarWithPhysicsFollowPath(CVehicle* pVehicle, float* pSteerAngle, float* pGasPedal, float* pBrakePedal, bool* pHandBrake); // 0x3B7E90
    static void SteerAICarWithPhysicsFollowPath_Racing(CVehicle* pVehicle, float* pSteerAngle, float* pGasPedal, float* pBrakePedal, bool* pHandBrake); // 0x3B8A24
    static void SteerAICarWithPhysicsFollowPreRecordedPath(CVehicle* pVehicle, float* pSteerAngle, float* pGasPedal, float* pBrakePedal, bool* pHandBrake); // 0x3B972C
    static void SteerAIHeliTowardsTargetCoors(CAutomobile* pVeh); // 0x3B9ACC
    static void SteerAIPlaneTowardsTargetCoors(CAutomobile* pVeh); // 0x3B9B74
    static void SteerAIBoatWithPhysicsHeadingForTarget(CVehicle* pBoat, float TargetX, float TargetY, float* pSteerAngle, float* pGas, float* pBrake); // 0x3B9BC4
    static void SteerAIBoatWithPhysicsAttackingPlayer(CVehicle* pVehicle, float* pSteerAngle, float* pGas, float* pBrake, bool* pHandBrake); // 0x3B9D48
    static void SteerAIBoatWithPhysicsCirclingPlayer(CVehicle* pVehicle, float* pSteerAngle, float* pGas, float* pBrake, bool* pHandBrake); // 0x3B9FC4
    static void SteerAICarBlockingPlayerForwardAndBack(CVehicle* pCar, float* pSteerAngle, float* pGas, float* pBrake, bool* pHandBrake); // 0x3BA1C8
    static void SteerAICarTowardsPointInEscort(CVehicle* pCar, CVehicle* pTargetCar, float OffsetX, float OffsetY, float* pSteerAngle, float* pGasPedal, float* pBrakePedal, bool* pHandBrake); // 0x3BA3F0
    static void GetAIPlaneToAttackPlayer(CAutomobile* pVeh); // 0x3BA72C
    static void GetAIPlaneToFlyInDirection(CAutomobile* pVeh); // 0x3BA830
    static void SteerAIPlaneToFollowEntity(CAutomobile* pVeh); // 0x3BA834
    static void SteerAIPlaneToCrashAndBurn(CAutomobile* pVeh); // 0x3BA8B8
    static void SteerAIHeliToCrashAndBurn(CAutomobile* pVeh); // 0x3BA8EC
    static void GetAIHeliToAttackPlayer(CAutomobile* pVeh); // 0x3BA92C
    static void GetAIHeliToFlyInDirection(CAutomobile* pVeh); // 0x3BAAE4
    static void SteerAIHeliToFollowEntity(CAutomobile* pVeh); // 0x3BAAF8
    static void SteerAIHeliAsPoliceHeli(CAutomobile* pVeh); // 0x3BADCC
    static void SteerAIHeliFlyingAwayFromPlayer(CAutomobile* pVeh); // 0x3BAEDC
    static void SteerAICarParkPerpendicular(CVehicle* pCar, float* pSteerAngle, float* pGasPedal, float* pBrakePedal, bool* pHandBrake); // 0x3BAF68
    static void SteerAICarParkParallel(CVehicle* pCar, float* pSteerAngle, float* pGasPedal, float* pBrakePedal, bool* pHandBrake); // 0x3BB268
    static void SteerAIHeliToLand(CAutomobile* pVeh); // 0x3BB534
    static void SteerAIHeliToKeepEntityInView(CAutomobile* pVeh); // 0x3BB63C
    static void GetAIPlaneToDoDogFight(CAutomobile* pVeh); // 0x3BB918
    static void GetAIPlaneToDoDogFightAgainstPlayer(CAutomobile* pVeh); // 0x3BBAC8
    static void SteerPlayerWhilstCruising(CVehicle* pVehicle, float* pSteerAngle, float* pGasPedal, float* pBrakePedal, bool* pHandBrake); // 0x3BBB14
    static bool DealWithBend_Racing(CVehicle* pVehicle, CLinkAddress Link1, CLinkAddress Link2, CLinkAddress Link3, CLinkAddress Link4, int8 InvertDirLink1, int8 InvertDirLink2, int8 InvertDirLink3, int8 InvertDirLink4, float Speed, float* pTargetOrientation, float* pSpeedMultiplierBend, float* pBendAngle, float* pDistToBend, CVector* pInPoint); // 0x3BC674
    static void ClipTargetOrientationToLink(CVehicle* pVehicle, CLinkAddress Link, int8 InvertDirLink, float* pTargetOrientation, float LinkCoorsX, float LinkCoorsY); // 0x3BCE0C
    static float FindPercDependingOnDistToLink(CVehicle* pVehicle, CLinkAddress Link); // 0x3BD0B8
    static void FindIntersection2Lines(float Center1X, float Center1Y, float Dir1X, float Dir1Y, float Center2X, float Center2Y, float Dir2X, float Dir2Y, float* pResultX, float* pResultY); // 0x3BD164
    static void FlyAIPlaneInCertainDirection(CPlane* pPlane); // 0x3BD3F8
    static void TriggerDogFightMoves(CVehicle* pPlane, CVehicle* pTargetPlane); // 0x3BDA1C
    static void TestWhetherToFirePlaneGuns(CVehicle* pPlane, CEntity* pTargetEntity); // 0x3BDC08
    static void PossiblyFireHSMissile(CVehicle* pPlane, CEntity* pTargetEntity); // 0x3BDD08
    static void FlyAIHeliInCertainDirection(CHeli* pHeli, float Orientation, float Distance, bool bSlowDownAtTarget); // 0x3BDE78
    static void FlyAIHeliToTarget_FixedOrientation(CHeli* pHeli, float Orientation, CVector Target, bool bSlowDownAtTarget); // 0x3BE71C
    static void FireHeliRocketsAtTarget(CAutomobile* pVeh, CEntity* pTarget); // 0x3BEAE8
    static void RegisterVehicleOfInterest(CVehicle* pVeh); // 0x3BEC7C
    static void RemoveFromInterestingVehicleList(CVehicle* pVeh); // 0x3BED00
    static void ClearInterestingVehicleList(); // 0x3BED30
    static void PruneVehiclesOfInterest(); // 0x3BED40
    static uint8 IsThisVehicleOnRadar(CVehicle* pVeh, int32* pColourCode); // 0x3BEDE4
    static void FindLinksToGoWithTheseNodes(CVehicle* pVehicle); // 0x3BEE0C
    static CAutomobile* GenerateOneEmergencyServicesCar(uint32 ModelIndex, CVector TargetCoors); // 0x3BF388
    static bool ScriptGenerateOneEmergencyServicesCar(uint32 ModelIndex, CVector TargetCoors); // 0x3BF808
    static void UpdateCarCount(CVehicle* pVeh, uint8 AddOrSub); // 0x3BF8A0
    static bool MapCouldMoveInThisArea(float TestX, float TestY); // 0x3BF9BC
    static bool BoatWithTallMast(uint32 MI); // 0x3BF9C4
    static void ReconsiderRoute(CVehicle* pVeh); // 0x3BF9E8
    static void FindNodesThisCarIsNearestTo(CVehicle* pVeh, CNodeAddress& BestOldNode, CNodeAddress& BestNewNode); // 0x3BFDC4
    static bool IsPoliceVehicleInPursuit(int32 Range); // 0x3C02FC
    static void WeaveForOtherCar(CEntity* pEntity, CVehicle* pVehicle, float* pLeftAngle, float* pRightAngle); // 0x3C0680
    static void WeaveForPed(CEntity* pEntity, CVehicle* pVehicle, float* pLeftAngle, float* pRightAngle); // 0x3C0BDC
    static void WeaveForObject(CEntity* pEntity, CVehicle* pVehicle, float* pLeftAngle, float* pRightAngle); // 0x3C0DD4
};

VALIDATE_SIZE(CCarCtrl, 0x1);
