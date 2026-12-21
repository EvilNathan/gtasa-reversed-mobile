#pragma once

#include "../../core/Types.h"
#include "../Collision/ColModel.h" // CColModel, CColPoint
#include "../Core/Entity.h"        // CEntity, CPlaceable, CMatrix
#include "../ModelInfo/VehicleModelInfo.h" // CVehicleModelInfo, Rw*
#include "CarCtrl.h" // CNodeAddress, CLinkAddress, CCarCtrl

// CVehicle — original in Vehicles/Vehicle.cpp (DWARF decl
// Vehicle.h:236, size 0x758). Ledger CVehicle symbols are
// reimplemented in Vehicle.cpp from the arm64 disassembly +
// DWARF of the locked target build (libGTASA.so SHA-256
// 12527bfd...); gta-reversed PC was used as logic/name reference
// only. Status: reversed, NOT yet verified on device. Claims
// are TERAMATI (DWARF/disassembly of the locked build) unless
// marked INFERENSI / BELUM TERBUKTI in Vehicle.cpp.
//
// Vtable _ZTV8CVehicle @ 0x83D270, address point +0x10, 67
// slots TERAMATI from relocations: slots 0..23 are the
// CPhysical/CEntity slots (dtor, Add, Remove, SetModelIndex,
// DeleteRwObject, SpecialEntity*, PreRender, Render,
// SetupLighting, RemoveLighting, FlagToDestroyWhenNextProcessed
// overridden here), slot 23 ProcessEntityCollision (CPhysical),
// then new virtuals in this order: 24 ProcessControlCollisionCheck,
// 25 ProcessControlInputs, 26 GetComponentWorldPosition,
// 27 IsComponentPresent, 28 OpenDoor, 29 ProcessOpenDoor,
// 30..34 door queries (eDoors), 35..39 door queries (uint32),
// 40 IsOpenTopCar, 41 RemoveRefsToVehicle, 42 BlowUpCar,
// 43 BlowUpCarCutSceneNoExtras, 44 SetUpWheelColModel,
// 45 BurstTyre, 46 IsRoomForPedToLeaveCar, 47 ProcessDrivingAnims,
// 48 GetRideAnimData, 49 SetupSuspensionLines,
// 50 AddMovingCollisionSpeed, 51 Fix, 52 SetupDamageAfterLoad,
// 53 DoBurstAndSoftGroundRatios, 54 GetHeightAboveRoad,
// 55 PlayCarHorn, 56 GetNumContactWheels, 57 VehicleDamage,
// 58 CanPedStepOutCar, 59 CanPedJumpOutCar, 60 GetTowHitchPos,
// 61 GetTowBarPos, 62 SetTowLink, 63 BreakTowLink,
// 64 FindWheelWidth, 65 Save, 66 Load. The declaration order of
// the new virtuals below reproduces that slot order.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Core/Physical.h defines placeholder CVehicle (only
//   m_fAirResistanceMult) and CBike/CPed/CObject at its tail,
//   plus a placeholder CCarCtrl. Including Physical.h next to
//   this header is therefore a redefinition. CPhysical below is
//   a layout/vtable-exact stand-in copied from Physical.h
//   (size 0x198, same members, same virtual order); dedupe =
//   delete the placeholders in Physical.h, delete the stand-in
//   here, include Physical.h. Vehicle.cpp should not need
//   changes beyond the include.
// - Collision/Collision.h defines stub CVehicle : CEntity;
//   Core/Entity.cpp, Core/World.cpp, Core/Cheat.cpp and
//   Vehicles/CarCtrl.cpp carry their own minimal CVehicle
//   declarations (CarCtrl.cpp: pad layout + a few methods;
//   SetUpDriver there now matches (int32, bool, bool) =
//   _ZN8CVehicle11SetUpDriverEibb).
// - CAutoPilot / tHandlingData / tFlyingHandlingData /
//   tBoatHandlingData / tHydraulicData / CStoredCollPoly /
//   CRideAnimData below are DWARF-layout definitions for types
//   whose owning headers are not reversed yet; move/dedupe
//   when those land. CAEVehicleAudioEntity is an opaque
//   0x310-byte member (ctor/dtor external) until audio is
//   reversed.
// - DWARF Bool8/bool8 return types are spelled bool here
//   (same ABI, return type is not mangled).

class CPed;
class CFire;
class CWeapon;
class CPtrList;
struct FxSystem_c; // RenderWare FX, incomplete here

enum eWeaponType : int32; // values 0..58, names BELUM TERBUKTI

// eDoors (Vehicles/DamageMgr.h:112, DWARF values TERAMATI).
enum eDoors : int32 {
    BONNET = 0,
    BOOT = 1,
    FRONT_LEFT_DOOR = 2,
    FRONT_RIGHT_DOOR = 3,
    REAR_LEFT_DOOR = 4,
    REAR_RIGHT_DOOR = 5,
    MAX_DOORS = 6,
};

// tWheelState (Vehicles/handlingMgr.h:324, DWARF).
enum tWheelState : int32 {
    WS_ROLLING = 0,
    WS_SPINNING = 1,
    WS_SKIDDING = 2,
    WS_LOCKED = 3,
};

// eFlightModel / eOrdnanceType / eBikeWheelSpecial /
// eCarLockState / eVehicleAppearance (DWARF values TERAMATI).
enum eFlightModel : int32 {
    FLIGHTMODEL_DODO = 0,
    FLIGHTMODEL_RCPLANE = 1,
    FLIGHTMODEL_RCHELI = 2,
    FLIGHTMODEL_PLANE = 3,
    FLIGHTMODEL_PLANE_LOWPOWER = 4,
    FLIGHTMODEL_PLANE_GLIDER = 5,
    FLIGHTMODEL_HELI = 6,
    FLIGHTMODEL_HELI2 = 7,
    FLIGHTMODEL_AUTOGYRO = 8,
};

enum eOrdnanceType : int32 {
    ORDNANCE_TYPE_NONE = 0,
    ORDNANCE_TYPE_PRIMARY = 1,
    ORDNANCE_TYPE_SECONDARY = 2,
};

enum eBikeWheelSpecial : int32 {
    BIKE_WHEEL_F_STD = 0,
    BIKE_WHEEL_R_STD = 1,
    BIKE_WHEEL_F_SLIP = 2,
    BIKE_WHEEL_R_SLIP = 3,
    BIKE_WHEEL_R_HBRAKE = 4,
    BIKE_WHEEL_R_SLIPBRAKE = 5,
};

enum eCarLockState : int32 {
    CARLOCK_NONE = 0,
    CARLOCK_UNLOCKED = 1,
    CARLOCK_LOCKED = 2,
    CARLOCK_LOCKOUT_PLAYER_ONLY = 3,
    CARLOCK_LOCKED_PLAYER_INSIDE = 4,
    CARLOCK_LOCKED_INITIALLY = 5,
    CARLOCK_FORCE_SHUT_DOORS = 6,
    CARLOCK_LOCKED_BUT_CAN_BE_DAMAGED = 7,
};

enum eVehicleAppearance : int32 {
    APR_UNKNOWN = 0,
    APR_CAR = 1,
    APR_BIKE = 2,
    APR_HELI = 3,
    APR_BOAT = 4,
    APR_PLANE = 5,
};

// tHandlingData (Vehicles/handlingMgr.h, size 0xE0, DWARF).
// cTransmission (0x2C..0x94) is opaque here; Vehicle.cpp reads
// its fields by offset (noted there).
struct tHandlingData {
    int32 nVehicleID;          // 0x00 (tVehicleType)
    float fMass;               // 0x04
    float fOneOverMass;        // 0x08
    float fTurnMass;           // 0x0C
    float fDragCoeff;          // 0x10
    CVector CentreOfMass;      // 0x14
    uint8 nPercentSubmerged;   // 0x20
    // 0x21..0x23 padding
    float fBuoyancyConstant;   // 0x24
    float fTractionMultiplier; // 0x28
    uint8 Transmission[0x68];  // 0x2C cTransmission, opaque
    float fBrakeDeceleration;  // 0x94
    float fBrakeBias;          // 0x98
    bool bABS;                 // 0x9C
    // 0x9D..0x9F padding
    float fSteeringLock;       // 0xA0
    float fTractionLoss;       // 0xA4
    float fTractionBias;       // 0xA8
    float fSuspensionForce;    // 0xAC
    float fSuspensionDamping;  // 0xB0
    float fSuspensionHighSpdComDamp; // 0xB4
    float fSuspensionUpperLimit;     // 0xB8
    float fSuspensionLowerLimit;     // 0xBC
    float fSuspensionBias;           // 0xC0
    float fSuspensionAntiDive;       // 0xC4
    float fCollisionDamageMultiplier; // 0xC8
    uint32 mFlags;             // 0xCC
    uint32 hFlags;             // 0xD0
    float fSeatOffsetDist;     // 0xD4
    uint32 nMonetaryValue;     // 0xD8
    uint8 HeadLightType;       // 0xDC
    uint8 RearLightType;       // 0xDD
    uint8 AnimGroup;           // 0xDE
    // 0xDF padding
};
VALIDATE_SIZE(tHandlingData, 0xE0);
VALIDATE_OFFSET(tHandlingData, CentreOfMass, 0x14);
VALIDATE_OFFSET(tHandlingData, Transmission, 0x2C);
VALIDATE_OFFSET(tHandlingData, fBrakeDeceleration, 0x94);
VALIDATE_OFFSET(tHandlingData, hFlags, 0xD0);

// tFlyingHandlingData (size 0x58, DWARF).
struct tFlyingHandlingData {
    int32 nVehicleID;       // 0x00
    float fThrust;          // 0x04
    float fThrustFallOff;   // 0x08
    float fYawMult;         // 0x0C
    float fYawStabilise;    // 0x10
    float fSideSlipMult;    // 0x14
    float fRollMult;        // 0x18
    float fRollStabilise;   // 0x1C
    float fPitchMult;       // 0x20
    float fPitchStabilise;  // 0x24
    float fFormLiftMult;    // 0x28
    float fAttackLiftMult;  // 0x2C
    float fGearUpResMult;   // 0x30
    float fGearDownLiftMult; // 0x34
    float fWindMult;        // 0x38
    float fMoveRes;         // 0x3C
    CVector vecTurnRes;     // 0x40
    CVector vecSpeedRes;    // 0x4C
};
VALIDATE_SIZE(tFlyingHandlingData, 0x58);

// tBoatHandlingData (Vehicles/handlingMgr.h:607, size 0x3C).
struct tBoatHandlingData {
    int32 nVehicleID;        // 0x00
    float fThrustOffsetY;    // 0x04
    float fThrustOffsetZ;    // 0x08
    float fThrustAppOffsetZ; // 0x0C
    float fAquaplaneForce;   // 0x10
    float fAquaplaneLimit;   // 0x14
    float fAquaplaneOffsetY; // 0x18
    float fWaveAudioMult;    // 0x1C
    float Look_L_R_CamHeight; // 0x20
    CVector vecMoveResistance; // 0x24
    CVector vecTurnResistance; // 0x30
};
VALIDATE_SIZE(tBoatHandlingData, 0x3C);

// tHydraulicData (Vehicle.h:233, size 0x28, DWARF).
struct tHydraulicData {
    float fStdUpper;     // 0x00
    float fStdLower;     // 0x04
    float fJackedUpper;  // 0x08
    float fJackedLower;  // 0x0C
    float fStoppedUpper; // 0x10
    float fStoppedLower; // 0x14
    float aScriptControl[4]; // 0x18 (element type INFERENSI)
};
VALIDATE_SIZE(tHydraulicData, 0x28);

// CStoredCollPoly (size 0x2C, DWARF).
struct CStoredCollPoly {
    CVector V1;           // 0x00
    CVector V2;           // 0x0C
    CVector V3;           // 0x18
    bool bValidPolyStored; // 0x24
    // 0x25..0x27 padding
    uint32 lighting;      // 0x28
};
VALIDATE_SIZE(CStoredCollPoly, 0x2C);

// CRideAnimData (size 0x1C, DWARF).
class CRideAnimData {
public:
    int32 m_animGroup;        // 0x00 AssocGroupId
    float m_fBarSteerAngle;   // 0x04
    float m_fLeanAngle;       // 0x08
    float m_fDesiredLeanAngle; // 0x0C
    float m_fLeanFwd;         // 0x10
    float m_fAnimLeanLeft;    // 0x14
    float m_fAnimLeanFwd;     // 0x18
};
VALIDATE_SIZE(CRideAnimData, 0x1C);

// CAEVehicleAudioEntity (size 0x310, DWARF): opaque member
// until the audio classes are reversed. Ctor 0x221440 PLT
// target, dtor external; methods used by Vehicle.cpp are
// declared in Vehicle.cpp with their original mangled names.
class CAEVehicleAudioEntity {
public:
    uint8 m_pad[0x310];
    CAEVehicleAudioEntity();
    ~CAEVehicleAudioEntity();
};
VALIDATE_SIZE(CAEVehicleAudioEntity, 0x310);

// CAutoPilot (size 0xA8, DWARF layout TERAMATI). The ctor is
// inlined into CVehicle::CVehicle in the original (node
// addresses set empty, mission/temp-action cleared there).
class CAutoPilot {
public:
    CAutoPilot() {} // union TargetCoors below deletes implicit default
    CNodeAddress OldNode;     // 0x00
    CNodeAddress NewNode;     // 0x04
    CNodeAddress VeryOldNode; // 0x08
    int32 TimeToLeaveLink;    // 0x0C
    int32 TimeToGetToNextLink; // 0x10
    CLinkAddress OldLink;     // 0x14
    CLinkAddress NewLink;     // 0x16
    CLinkAddress VeryOldLink; // 0x18
    // 0x1A..0x1B padding
    uint32 LastTimeNotStuck;  // 0x1C
    uint32 LastTimeMoving;    // 0x20
    int8 InvertDirVeryOldLink; // 0x24
    int8 InvertDirOldLink;    // 0x25
    int8 InvertDirNewLink;    // 0x26
    int8 OldLane;             // 0x27
    int8 NewLane;             // 0x28
    int8 DrivingMode;         // 0x29
    int8 Mission;             // 0x2A
    int8 TempAction;          // 0x2B
    uint32 TempActionFinish;  // 0x2C
    uint32 LastTimeWeStartedTempActReverse; // 0x30
    uint8 WhatToTryForReverse; // 0x34
    uint8 NumTimesWantingToChangeNodes; // 0x35
    // 0x36..0x37 padding
    float ActualSpeed;        // 0x38
    float MaxSpeedBuffer;     // 0x3C
    uint8 CruiseSpeed;        // 0x40
    int8 SpeedFromNodes;      // 0x41
    // 0x42..0x43 padding
    float SpeedMultiplier;    // 0x44
    uint8 HooverDistFromTarget; // 0x48
    int8 SpeedCheat;          // 0x49
    int8 AimAheadOfTarget;    // 0x4A
    struct {
        uint8 SlowingDownForCar : 1;    // 0x4B bit 0
        uint8 SlowingDownForPed : 1;    // bit 1
        uint8 AvoidLevelTransitions : 1; // bit 2
        uint8 bAlwaysInFastLane : 1;    // bit 3
        uint8 bAlwaysInSlowLane : 1;    // bit 4
        uint8 bWarnTargetEntity : 1;    // bit 5
        uint8 bDontGoAgainstTraffic : 1; // bit 6
        uint8 bLeaveAfterAWhile : 1;    // bit 7
    }; // 0x4B
    struct {
        uint8 bWaitForValidNodes : 1;    // 0x4C bit 0
        uint8 bCarHasToReverseFirst : 1; // bit 1
        uint8 bIgnorePathfinding : 1;    // bit 2 (name INFERENSI)
        uint8 bStayInFastLane : 1;       // bit 3 (name INFERENSI)
        uint8 bStayInSlowLane : 1;       // bit 4 (name INFERENSI)
        uint8 bForceReverse : 1;         // bit 5 (name INFERENSI)
        uint8 bCarCreatedAsPolice : 1;   // bit 6 (name INFERENSI)
        uint8 bIgnoreWeave : 1;          // bit 7 (name INFERENSI)
    }; // 0x4C, bits 2..7 names BELUM TERBUKTI
    uint8 AISwitchToStraightLineDistance; // 0x4D
    uint8 FollowCarDistance;  // 0x4E
    uint8 TargetReachedDist;  // 0x4F
    int8 LaneChangeCounter;   // 0x50
    int8 FramesFloating;      // 0x51
    int16 ConstrainAreaMinX;  // 0x52
    int16 ConstrainAreaMaxX;  // 0x54
    int16 ConstrainAreaMinY;  // 0x56
    int16 ConstrainAreaMaxY;  // 0x58
    // 0x5A..0x5B padding
    union { CVector TargetCoors; }; // 0x5C, not default-init:
    // orig ctor leaves it untouched (batch51); CVector NSDMI
    // zeroing was the ctor diff @0x522.
    CNodeAddress aPathNodeList[8]; // 0x68
    int16 NumPathNodes;       // 0x88
    // 0x8A..0x8F padding
    CEntity* pTargetEntity;   // 0x90
    CEntity* pObstructingEntity; // 0x98
    int8 RecordingNumber;     // 0xA0
    int8 Diversion;           // 0xA1
    // 0xA2..0xA7 tail padding

    void SetCarMission(int32 mission, uint32 time); // external
    void ModifySpeed(float speed);                  // external
};
VALIDATE_SIZE(CAutoPilot, 0xA8);
VALIDATE_OFFSET(CAutoPilot, Mission, 0x2A);
VALIDATE_OFFSET(CAutoPilot, CruiseSpeed, 0x40);
VALIDATE_OFFSET(CAutoPilot, TargetCoors, 0x5C);
VALIDATE_OFFSET(CAutoPilot, pTargetEntity, 0x90);

// --- CPhysical stand-in (see header note) ---
// Layout/virtual order identical to Core/Physical.h.
class CRealTimeShadow;
// RtQuat (size 0x10) comes from Animation/RpAnimBlend.h via
// VehicleModelInfo.h; Physical.h carries its own copy (imag/
// real spelling) — dedupe note in the header comment applies.

struct CEntryInfoListStandIn {
    void* m_pHead;
};
VALIDATE_SIZE(CEntryInfoListStandIn, 0x8);

class CPhysical : public CEntity {
public:
    struct CPhysicalFlags {
        uint32 bExtraHeavy : 1;                  // bit 0
        uint32 bDoGravity : 1;                   // bit 1
        uint32 bInfiniteMass : 1;                // bit 2
        uint32 bInfiniteMassFixed : 1;           // bit 3
        uint32 bPedPhysics : 1;                  // bit 4
        uint32 bDoorPhysics : 1;                 // bit 5
        uint32 bHangingPhysics : 1;              // bit 6
        uint32 bPoolBallPhysics : 1;             // bit 7
        uint32 bIsInWater : 1;                   // bit 8
        uint32 bCollidedThisFrame : 1;           // bit 9
        uint32 bUnFreezable : 1;                 // bit 10
        uint32 bTrainForceCol : 1;               // bit 11
        uint32 bSkipLineCol : 1;                 // bit 12
        uint32 bCoorsFrozenByScript : 1;         // bit 13
        uint32 bDontLoadCollision : 1;           // bit 14
        uint32 bHalfSpeedCollision : 1;          // bit 15
        uint32 bForceHitReturnFalse : 1;         // bit 16
        uint32 bDontProcessCollisionOurSelves : 1; // bit 17
        uint32 bNotDamagedByBullets : 1;         // bit 18
        uint32 bNotDamagedByFlames : 1;          // bit 19
        uint32 bNotDamagedByCollisions : 1;      // bit 20
        uint32 bNotDamagedByMelee : 1;           // bit 21
        uint32 bOnlyDamagedByPlayer : 1;         // bit 22
        uint32 bIgnoresExplosions : 1;           // bit 23
        uint32 bFlyer : 1;                       // bit 24
        uint32 bNeverGoStatic : 1;               // bit 25
        uint32 bUsingSpecialColModel : 1;        // bit 26
        uint32 bForceFullWaterCheck : 1;         // bit 27
        uint32 bUsesCollisionRecords : 1;        // bit 28
        uint32 bRenderScorched : 1;              // bit 29
        uint32 bDoorHitEndStop : 1;              // bit 30
        uint32 bCarriedByRope : 1;               // bit 31
    };

    float m_fPrevDistFromCam;              // 0x5C
    uint32 m_LastCollisionTime;            // 0x60
    CPhysicalFlags m_nPhysicalFlags;       // 0x64
    CVector m_vecMoveSpeed;                // 0x68
    CVector m_vecTurnSpeed;                // 0x74
    CVector m_vecMoveFriction;             // 0x80
    CVector m_vecTurnFriction;             // 0x8C
    CVector m_vecAverageMoveSpeed;         // 0x98
    CVector m_vecAverageTurnSpeed;         // 0xA4
    float m_fMass;                         // 0xB0
    float m_fTurnMass;                     // 0xB4
    float m_fMassMultiplier;               // 0xB8
    float m_fAirResistance;                // 0xBC
    float m_fElasticity;                   // 0xC0
    float m_fBuoyancyConstant;             // 0xC4
    CVector m_vecCOM;                      // 0xC8
    CEntryInfoListStandIn m_listEntryInfo; // 0xD8
    void* m_pMovingListNode;               // 0xE0 CPtrNodeDoubleLink*
    uint8 m_nNoOfStaticFrames;             // 0xE8
    uint8 m_nNoOfCollisionRecords;         // 0xE9
    uint8 m_LastMaterialToHaveBeenStandingOn; // 0xEA
    CEntity* m_aCollisionRecordPtrs[6];    // 0xF0
    float m_fTrueDistanceTravelled;        // 0x120
    float m_fDamageImpulseMagnitude;       // 0x124
    CEntity* m_pDamageEntity;              // 0x128
    CVector m_vecDamageNormal;             // 0x130
    CVector m_vecDamagePos;                // 0x13C
    uint16 m_nDamagedPieceType;            // 0x148
    CEntity* m_pAttachToEntity;            // 0x150
    CVector m_vecAttachPosnOffset;         // 0x158
    CVector m_vecAttachTiltOffset;         // 0x164
    RtQuat m_AttachQuat;                   // 0x170
    CEntity* m_pNOCollisionVehicle;        // 0x180
    float m_lightingFromCollision;         // 0x188
    float m_lightingFromPointLights;       // 0x18C
    CRealTimeShadow* m_pRealTimeShadow;    // 0x190

    CPhysical();           // 0x4E044C
    ~CPhysical() override; // 0x4E051C

    void Add() override;                    // 0x4E0608
    void Remove() override;                 // 0x4E07EC
    CRect GetBoundRect() const override;    // 0x4E05BC
    void ProcessControl() override;         // 0x4E2494
    void ProcessCollision() override;       // 0x4E2668
    void ProcessShift() override;           // 0x4E4A34
    bool TestCollision(bool applySpeed) override; // 0x4E532C
    virtual int32 ProcessEntityCollision(CEntity* entity,
                                         CColPoint* colPoints); // 0x4E9A48

    void ApplyMoveForce(CVector force);     // 0x4E0DE0
    void ApplyTurnForce(CVector force, CVector point); // 0x4E0E28
    void ApplyForce(CVector force, CVector point, bool applyTurn); // 0x4E0F00
    CVector GetSpeed(CVector point);        // 0x4E1038
    bool ApplyFriction(float adhesiveLimit, CColPoint& colPoint); // 0x4E1A50
    bool ApplyFriction(CPhysical* physical, float adhesiveLimit,
                       CColPoint& colPoint); // 0x4E9248
    bool ApplySpringCollision(float strength, CVector& direction,
                              CVector& point, float ratio,
                              float bias, float& impulse); // 0x4E8DF4
    bool ApplySpringCollisionAlt(float strength, CVector& direction,
                                 CVector& point, float ratio,
                                 float bias, CVector& speed,
                                 float& impulse); // 0x4E8E7C
    bool ApplySpringDampening(float dampening, float cap,
                              CVector& direction, CVector& point,
                              CVector& speed); // 0x4E8F4C
    void AddCollisionRecord(CEntity* entity); // 0x4E5438
    bool GetHasCollidedWith(CEntity* entity); // 0x4E54FC
    void RemoveRefsToEntity(CEntity* entity); // 0x4E9C78
    float GetLightingFromCol(bool inside) const; // 0x4EB144
    float GetLightingTotal() const;         // 0x4EB1EC
    uint8 CanPhysicalBeDamaged(eWeaponType weapon, uint8* out); // 0x4EB2E0
};
VALIDATE_SIZE(CPhysical, 0x198);
VALIDATE_OFFSET(CPhysical, m_nPhysicalFlags, 0x64);
VALIDATE_OFFSET(CPhysical, m_vecMoveSpeed, 0x68);
VALIDATE_OFFSET(CPhysical, m_fMass, 0xB0);
VALIDATE_OFFSET(CPhysical, m_pRealTimeShadow, 0x190);

class CVehicle : public CPhysical {
public:
    // CVehicleFlags (size 0x08, DWARF): 59 bool bitfields in
    // 8 bytes; bit order TERAMATI (first flag = bit 0 of byte 0).
    struct CVehicleFlags {
        uint8 bIsLawEnforcer : 1;            // 0x00 bit 0
        uint8 bIsAmbulanceOnDuty : 1;        // bit 1
        uint8 bIsFireTruckOnDuty : 1;        // bit 2
        uint8 bIsLocked : 1;                 // bit 3
        uint8 bEngineOn : 1;                 // bit 4
        uint8 bIsHandbrakeOn : 1;            // bit 5
        uint8 bLightsOn : 1;                 // bit 6
        uint8 bFreebies : 1;                 // bit 7
        uint8 bIsVan : 1;                    // 0x01 bit 0
        uint8 bIsBus : 1;                    // bit 1
        uint8 bIsBig : 1;                    // bit 2
        uint8 bLowVehicle : 1;               // bit 3
        uint8 bComedyControls : 1;           // bit 4
        uint8 bWarnedPeds : 1;               // bit 5
        uint8 bCraneMessageDone : 1;         // bit 6
        uint8 bTakeLessDamage : 1;           // bit 7
        uint8 bIsDamaged : 1;                // 0x02 bit 0
        uint8 bHasBeenOwnedByPlayer : 1;     // bit 1
        uint8 bFadeOut : 1;                  // bit 2
        uint8 bIsBeingCarJacked : 1;         // bit 3
        uint8 bCreateRoadBlockPeds : 1;      // bit 4
        uint8 bCanBeDamaged : 1;             // bit 5
        uint8 bOccupantsHaveBeenGenerated : 1; // bit 6
        uint8 bGunSwitchedOff : 1;           // bit 7
        uint8 bVehicleColProcessed : 1;      // 0x03 bit 0
        uint8 bIsCarParkVehicle : 1;         // bit 1
        uint8 bHasAlreadyBeenRecorded : 1;   // bit 2
        uint8 bPartOfConvoy : 1;             // bit 3
        uint8 bHeliMinimumTilt : 1;          // bit 4
        uint8 bAudioChangingGear : 1;        // bit 5
        uint8 bIsDrowning : 1;               // bit 6
        uint8 bTyresDontBurst : 1;           // bit 7
        uint8 bCreatedAsPoliceVehicle : 1;   // 0x04 bit 0
        uint8 bRestingOnPhysical : 1;        // bit 1
        uint8 bParking : 1;                  // bit 2
        uint8 bCanPark : 1;                  // bit 3
        uint8 bFireGun : 1;                  // bit 4
        uint8 bDriverLastFrame : 1;          // bit 5
        uint8 bNeverUseSmallerRemovalRange : 1; // bit 6
        uint8 bIsRCVehicle : 1;              // bit 7
        uint8 bAlwaysSkidMarks : 1;          // 0x05 bit 0
        uint8 bEngineBroken : 1;             // bit 1
        uint8 bVehicleCanBeTargetted : 1;    // bit 2
        uint8 bPartOfAttackWave : 1;         // bit 3
        uint8 bWinchCanPickMeUp : 1;         // bit 4
        uint8 bImpounded : 1;                // bit 5
        uint8 bVehicleCanBeTargettedByHS : 1; // bit 6
        uint8 bSirenOrAlarm : 1;             // bit 7
        uint8 bHasGangLeaningOn : 1;         // 0x06 bit 0
        uint8 bGangMembersForRoadBlock : 1;  // bit 1
        uint8 bDoesProvideCover : 1;         // bit 2
        uint8 bMadDriver : 1;                // bit 3
        uint8 bUpgradedStereo : 1;           // bit 4
        uint8 bConsideredByPlayer : 1;       // bit 5
        uint8 bPetrolTankIsWeakPoint : 1;    // bit 6
        uint8 bDisableParticles : 1;         // bit 7
        uint8 bHasBeenResprayed : 1;         // 0x07 bit 0
        uint8 bUseCarCheats : 1;             // bit 1
        uint8 bDontSetColourWhenRemapping : 1; // bit 2
        uint8 bUsedForReplay : 1;            // bit 3 (name INFERENSI)
        uint8 b4_7_4 : 1;                    // bit 4, name BELUM TERBUKTI
        uint8 b4_7_5 : 1;                    // bit 5
        uint8 b4_7_6 : 1;                    // bit 6
        uint8 b4_7_7 : 1;                    // bit 7
    };

    CAEVehicleAudioEntity m_VehicleAudioEntity; // 0x198
    tHandlingData* pHandling;                   // 0x4A8
    tFlyingHandlingData* pFlyingHandling;       // 0x4B0
    uint32 hFlagsLocal;                         // 0x4B8
    // 0x4BC..0x4BF padding
    CAutoPilot AutoPilot;                       // 0x4C0
    CVehicleFlags m_nVehicleFlags;              // 0x568
    uint32 m_TimeOfCreation;                    // 0x570
    uint8 m_colour1;                            // 0x574
    uint8 m_colour2;                            // 0x575
    uint8 m_colour3;                            // 0x576
    uint8 m_colour4;                            // 0x577
    int8 m_comp1;                               // 0x578
    int8 m_comp2;                               // 0x579
    int16 m_upgrades[15];                       // 0x57A
    float m_wheelScale;                         // 0x598
    uint16 CarAlarmState;                       // 0x59C
    uint16 ForcedRandomSeed;                    // 0x59E
    CPed* pDriver;                              // 0x5A0
    CPed* pPassengers[8];                       // 0x5A8
    uint8 m_nNumPassengers;                     // 0x5E8
    uint8 m_nNumGettingIn;                      // 0x5E9
    uint8 m_nGettingInFlags;                    // 0x5EA
    uint8 m_nGettingOutFlags;                   // 0x5EB
    uint8 m_nMaxPassengers;                     // 0x5EC
    uint8 m_windowsOpenFlags;                   // 0x5ED
    int8 m_nNitroBoosts;                        // 0x5EE
    int8 m_nSpecialColModel;                    // 0x5EF
    CEntity* pEntityWeAreOnForVisibilityCheck;  // 0x5F0
    CFire* m_pFire;                             // 0x5F8
    float m_fSteerAngle;                        // 0x600
    float m_f2ndSteerAngle;                     // 0x604
    float m_fGasPedal;                          // 0x608
    float m_fBrakePedal;                        // 0x60C
    uint8 VehicleCreatedBy;                     // 0x610
    // 0x611..0x613 padding
    float cachedTotalSteer;                     // 0x614
    int16 ExtendedRemovalRange;                 // 0x618
    struct {
        uint8 BombOnBoard : 3;    // 0x61A bits 0..2
        uint8 OverrideLights : 2; // bits 3..4
        uint8 WinchType : 2;      // bits 5..6
        uint8 b61A_7 : 1;         // bit 7, name BELUM TERBUKTI
    };
    struct {
        uint8 m_GunsCycleIndex : 2;     // 0x61B bits 0..1
        uint8 m_OrdnanceCycleIndex : 2; // bits 2..3
        uint8 b61B_4 : 4;               // bits 4..7
    };
    uint8 nUsedForCover;         // 0x61C
    uint8 AmmoInClip;            // 0x61D
    uint8 PacMansCollected;      // 0x61E
    uint8 PedsPositionForRoadBlock; // 0x61F
    uint8 NumPedsForRoadBlock;   // 0x620
    // 0x621..0x623 padding
    float nBodyDirtLevel;        // 0x624
    uint8 m_nCurrentGear;        // 0x628
    // 0x629..0x62B padding
    float m_fGearChangeCount;    // 0x62C
    float m_fWheelSpinForAudio;  // 0x630
    float m_nHealth;             // 0x634
    CVehicle* m_pTowingVehicle;      // 0x638
    CVehicle* m_pVehicleBeingTowed;  // 0x640
    bool m_bFireAutoFlare;           // 0x648
    // 0x649..0x64F padding
    CEntity* pBombOwner;             // 0x650
    uint32 DontUseSmallerRemovalRange; // 0x658
    uint32 TimeOfLastShotFired;      // 0x65C
    uint32 m_nTimeOfDeath;           // 0x660
    uint16 GetOutOfCarTimer;         // 0x664
    uint16 DelayedExplosion;         // 0x666
    CEntity* pDelayedExplosionInflictor; // 0x668
    float LastFrontHeight;           // 0x670
    float LastRearHeight;            // 0x674
    uint8 NumOilSpillsToDo;          // 0x678
    // 0x679..0x67B padding
    float OilSpillLastX;             // 0x67C
    float OilSpillLastY;             // 0x680
    eCarLockState m_eDoorLockState;  // 0x684
    uint32 m_LastTimePrimaryFired;   // 0x688
    uint32 m_LastTimeSecondaryFired; // 0x68C
    uint32 m_LastTimeGunFired;       // 0x690
    int8 LastDamagedWeaponType;      // 0x694
    // 0x695..0x697 padding
    CEntity* pLastDamageEntity;      // 0x698
    uint8 m_nRadioStation;           // 0x6A0
    uint8 m_nRainHitCount;           // 0x6A1
    uint8 m_nSoundIndex;             // 0x6A2
    uint8 m_SelectedWeapon;          // 0x6A3
    uint32 m_cHorn;                  // 0x6A4
    uint8 m_nHornPattern;            // 0x6A8
    uint8 m_NoHornCount;             // 0x6A9
    uint8 ComedyControlsState;       // 0x6AA
    uint8 m_hassleStatus;            // 0x6AB
    CStoredCollPoly StoredCollPolys[2]; // 0x6AC
    uint8 m_storedCollisionLighting[4]; // 0x704
    FxSystem_c* m_fxSysEngOverheat;  // 0x708
    FxSystem_c* m_fxSysEngFire;      // 0x710
    FxSystem_c* m_fxSysHeliDust;     // 0x718
    struct {
        uint8 m_bLightOnFR : 1; // 0x720 bit 0
        uint8 m_bLightOnFL : 1; // bit 1
        uint8 m_bLightOnRR : 1; // bit 2
        uint8 m_bLightOnRL : 1; // bit 3
        uint8 b720_4 : 4;       // bits 4..7
    };
    // 0x721..0x727 padding
    RwTexture* pCustomPlateTexture;  // 0x728
    float fSteer;                    // 0x730
    int32 m_baseVehicleType;         // 0x734
    int32 m_vehicleType;             // 0x738
    // 0x73C..0x73F padding
    const char* m_remapTxdName;      // 0x740
    const char* m_newRemapTxdName;   // 0x748
    RwTexture* m_pRemapTexture;      // 0x750

    // Statics (addresses TERAMATI from nm; .data init values in
    // Vehicle.cpp).
    static float WHEELSPIN_TARGET_RATE;        // 0x88DCD8
    static float WHEELSPIN_INAIR_TARGET_RATE;  // 0x88DCDC
    static float WHEELSPIN_RISE_RATE;          // 0x88DCE0
    static float WHEELSPIN_FALL_RATE;          // 0x88DCE4
    static float m_fAirResistanceMult;         // 0x88DCE8
    static float ms_fRailTrackResistance;      // 0x88DCEC
    static float ms_fRailTrackResistanceDefault; // 0x88DCF0
    static bool bDisableRemoteDetonation;      // 0xCB3090
    static bool bDisableRemoteDetonationOnContact; // 0xCB3091
    static bool m_bEnableMouseSteering;        // 0xCB3092
    static bool m_bEnableMouseFlying;          // 0xCB3093
    static int32 m_nLastControlInput;          // 0xCB3094
    static CColModel m_aSpecialColModel[4];    // 0xCB3098
    static CVehicle* m_aSpecialColVehicle[4];  // 0xCB3178
    static tHydraulicData m_aSpecialHydraulicData[4]; // 0xCB3198
    static uint8 ms_forceVehicleLightsOff;     // 0xCB3238 (bool8)
    static bool s_bPlaneGunsEjectShellCasings; // 0xCB3239
    static CEntity* m_pTappedGasTankVehicle;   // 0xCB33E0

    explicit CVehicle(uint8 createdBy); // C1/C2 0x6A509C
    ~CVehicle() override;              // D1/D2 0x6A5420, D0 0x6A5730

    static void* operator new(std::size_t size) noexcept;          // 0x6A5858
    static void* operator new(std::size_t size, int32 poolRef) noexcept; // 0x6A58DC
    static void operator delete(void* ptr);               // 0x6A579C
    static void operator delete(void* ptr, int32 poolRef); // 0x6A5934

    static void Shutdown(); // 0x6A57EC

    // Virtual overrides (CEntity/CPhysical slots).
    void SetModelIndex(uint32 index) override;   // 0x6A6630
    void DeleteRwObject() override;              // 0x6A569C
    void SpecialEntityPreCollisionStuff(CPhysical* physical,
        bool applySpeed, bool& collided, bool& state1,
        bool& state2, bool& state3) override;    // 0x6A60B0
    uint8 SpecialEntityCalcCollisionSteps(bool& isInWater,
        bool& isInWater2) override;              // 0x6A6444
    void PreRender() override;                   // 0x6A5BEC
    void Render() override;                      // 0x6A5F88
    bool SetupLighting() override;               // 0x4F5C0C
    void RemoveLighting(bool reset) override;    // 0x4F5CE4
    void FlagToDestroyWhenNextProcessed() override; // 0x68114C, empty

    // New virtuals, in vtable slot order 24..66 (see note).
    virtual void ProcessControlCollisionCheck(bool a); // 0x68F1C4, empty
    virtual void ProcessControlInputs(uint8 a);        // 0x6A4B98, empty
    virtual void GetComponentWorldPosition(int32 component,
                                           CVector& pos); // 0x6A4B9C, empty
    virtual bool IsComponentPresent(int32 component) const; // 0x6A4BA0, false
    virtual void OpenDoor(CPed* ped, int32 component, eDoors door,
                          float ratio, bool a);        // 0x68A744, empty
    virtual void ProcessOpenDoor(CPed* ped, uint32 component,
                                 uint32 animGroup, uint32 animId,
                                 float time);          // 0x6B5940
    virtual float GetDooorAngleOpenRatio(eDoors door) const; // 0x6B5938, 0
    virtual bool IsDoorReady(eDoors door) const;       // 0x68F1CC, false (TERAMATI disasm: mov w0,wzr)
    virtual bool IsDoorFullyOpen(eDoors door) const;   // 0x68F1D4, false
    virtual bool IsDoorClosed(eDoors door) const;      // 0x68F1DC, false
    virtual bool IsDoorMissing(eDoors door) const;     // 0x68F1E4, false
    virtual float GetDooorAngleOpenRatio(uint32 door) const; // 0x68A76C, 0
    virtual bool IsDoorReady(uint32 door) const;       // 0x68F1EC, false
    virtual bool IsDoorFullyOpen(uint32 door) const;   // 0x68F1F4, false
    virtual bool IsDoorClosed(uint32 door) const;      // 0x68F1FC, false
    virtual bool IsDoorMissing(uint32 door) const;     // 0x68F204, false
    virtual bool IsOpenTopCar() const;                 // 0x68A794, false
    virtual void RemoveRefsToVehicle(CEntity* entity); // 0x68F20C, empty
    virtual void BlowUpCar(CEntity* entity, uint8 a);  // 0x6A4BA8, empty
    virtual void BlowUpCarCutSceneNoExtras(bool a, bool b,
                                           bool c, bool d); // 0x68A79C, empty
    virtual bool SetUpWheelColModel(CColModel* colModel); // 0x68F210, false
    virtual bool BurstTyre(uint8 tyre, bool a);        // 0x68F218, false
    virtual bool IsRoomForPedToLeaveCar(uint32 door,
                                        CVector* pos); // 0x68F220, false
    virtual void ProcessDrivingAnims(CPed* ped, uint8 a); // 0x6AFACC
    virtual CRideAnimData* GetRideAnimData();          // 0x681368, nullptr
    virtual void SetupSuspensionLines();               // 0x68F228, empty
    virtual CVector AddMovingCollisionSpeed(CVector& speed); // 0x68A7A8
    virtual void Fix();                                // 0x68F22C, empty
    virtual void SetupDamageAfterLoad();               // 0x68F230, empty
    virtual void DoBurstAndSoftGroundRatios();         // 0x68F234, empty
    virtual float GetHeightAboveRoad() const;          // 0x68F238
    virtual void PlayCarHorn();                        // 0x68F258, empty
    virtual int32 GetNumContactWheels();               // 0x68F25C, 4
    virtual void VehicleDamage(float impulse, uint16 piece,
        CEntity* entity, CVector* pos, CVector* normal,
        eWeaponType weapon);                           // 0x68F264, empty
    virtual bool CanPedStepOutCar(bool a) const;       // 0x6A8D78
    virtual bool CanPedJumpOutCar(CPed* ped) const;    // 0x6A8EA4
    virtual bool GetTowHitchPos(CVector& pos, bool checkModel,
                                CVehicle* vehicle);    // 0x6B1544
    virtual bool GetTowBarPos(CVector& pos, bool checkModel,
                              CVehicle* vehicle);      // 0x6B15B0
    virtual bool SetTowLink(CVehicle* vehicle, bool a); // 0x68A7C8, false
    virtual bool BreakTowLink();                       // 0x68A7D0, false
    virtual float FindWheelWidth(bool rear);           // 0x6B1C78, 0
    virtual bool Save();                               // 0x5791F0
    virtual bool Load();                               // 0x5792FC

    // Non-virtual methods (ledger addresses).
    void SetCollisionLighting(uint8 lighting);   // 0x6A540C
    void CustomCarPlate_TextureDestroy();        // 0x6A5704
    bool CustomCarPlate_TextureCreate(CVehicleModelInfo* modelInfo); // 0x6A6778
    void SetRemapTexDictionary(const char* name); // 0x6A5984
    void RemoveAllUpgrades();                    // 0x6A59A4
    int32 GetRemapIndex();                       // 0x6A59F4
    void SetRemap(int32 index);                  // 0x6A5A80
    void UpdateLightingFromStoredPolys();        // 0x6A5AE0
    void CalculateLightingFromCollision();       // 0x6A5AFC
    void PreRenderDriverAndPassengers();         // 0x6A5D54
    void SetupRender();                          // 0x6A5E50
    void ResetAfterRender();                     // 0x6A5F30
    eVehicleAppearance GetVehicleAppearance() const; // 0x6A65DC
    bool CanBeDeleted() const;                   // 0x6A67F8
    float ProcessWheelRotation(tWheelState state,
        const CVector& forward, const CVector& right,
        float radius);                           // 0x6A6994
    void ProcessWheel(CVector& forward, CVector& right,
        CVector& speed, CVector& offset, int32 contactWheels,
        float driveAccel, float driveDecel, float adhesiveLimit,
        char wheelNum, float* pitchIncrement,
        tWheelState* wheelState, uint16 wheelDamage); // 0x6A69DC
    void ProcessBikeWheel(CVector& forward, CVector& right,
        CVector& speed, CVector& offset, int32 contactWheels,
        float driveAccel, float driveDecel, float adhesiveLimit,
        float leanAngle, char wheelNum, float* pitchIncrement,
        tWheelState* wheelState, eBikeWheelSpecial special,
        uint16 wheelDamage);                     // 0x6A6FA4
    uint32 FindTyreNearestPoint(float x, float y); // 0x6A75B4
    void ReduceVehicleDamage(float& damage);     // 0x6A7644
    bool CanUseCameraHeightSetting();            // 0x6A76CC
    bool CanVehicleBeDamaged(CEntity* entity, eWeaponType weapon,
                             uint8* out);        // 0x6A7754
    void InflictDamage(CEntity* entity, eWeaponType weapon,
                       float damage, CVector pos); // 0x6A7848
    void ProcessDelayedExplosion();              // 0x6A7ED8
    bool AddPassenger(CPed* ped);                // 0x6A7F28
    bool AddPassenger(CPed* ped, uint8 seat);    // 0x6A8020
    void RemovePassenger(CPed* ped);             // 0x6A813C
    void SetDriver(CPed* ped);                   // 0x6A8250
    void RemoveDriver(bool a);                   // 0x6A842C
    CPed* SetUpDriver(int32 rating, bool a, bool b); // 0x6A8578
    CPed* SetupPassenger(int32 seat, int32 rating,
                         bool a, bool b);        // 0x6A85D4
    bool IsPassenger(const CPed* ped) const;     // 0x6A8740
    bool IsPassenger(int32 model) const;         // 0x6A87B8
    bool IsDriver(const CPed* ped) const;        // 0x6A8868
    bool IsDriver(int32 model) const;            // 0x6A8884
    void KillPedsInVehicle();                    // 0x6A88A8
    void KillPedsGettingInVehicle();             // 0x6A8990
    bool UsesSiren() const;                      // 0x6A8B3C
    bool IsLawEnforcementVehicle() const;        // 0x6A8BB4
    bool IsUpsideDown() const;                   // 0x6A8C1C
    bool IsOnItsSide() const;                    // 0x6A8C38
    bool CanPedOpenLocks(const CPed* ped) const; // 0x6A8C68
    bool CanDoorsBeDamaged() const;              // 0x6A8CC8
    bool CanPedEnterCar() const;                 // 0x6A8CF0
    void ProcessCarAlarm();                      // 0x6A90C0
    bool IsSphereTouchingVehicle(float x, float y,
                                 float z, float radius); // 0x6A911C
    bool IsVehicleNormal() const;                // 0x6A93C8
    void ChangeLawEnforcerState(uint8 state);    // 0x6A9410
    bool ShufflePassengersToMakeSpace();         // 0x6A9460, false
    void ExtinguishCarFire();                    // 0x6A9468
    void ActivateBomb();                         // 0x6A94F8
    void ActivateBombWhenEntered();              // 0x6A9598
    bool CarHasRoof() const;                     // 0x6A9604
    float HeightAboveCeiling(float ceiling,
                             eFlightModel model); // 0x6A9630
    void FlyingControl(eFlightModel model, float a, float b,
                       float c, float d);        // 0x6A96C4
    bool DoBladeCollision(CVector pos, CMatrix& matrix,
                          int16 rotorType, float radius,
                          float damageMult);     // 0x6AB5DC
    bool BladeColSectorList(CPtrList& list, CColModel& colModel,
                            CMatrix& matrix, int16 rotorType,
                            float radius);       // 0x6AB998
    void SetComponentVisibility(RwFrame* frame, uint32 flags); // 0x6AC2A0
    void SetComponentRotation(RwFrame* frame, int32 axis,
                              float angle, bool a); // 0x6AC308
    void SetTransmissionRotation(RwFrame* frame, float a,
                                 float b, CVector pos,
                                 bool c);        // 0x6AC42C
    void ProcessBoatControl(tBoatHandlingData* handling,
                            float& thrust, bool a, bool b); // 0x6AC53C
    void ApplyBoatWaterResistance(tBoatHandlingData* handling,
                                  float a);      // 0x6AD450
    void DoBoatSplashes(float speed);            // 0x6AD608
    // Orig 0x6ADB28 is static: x0=atomic, w1=alpha (no this).
    static void SetComponentAtomicAlpha(RpAtomic* atomic, int32 alpha);
    void UpdateClumpAlpha();                     // 0x6ADB48
    void DoSunGlare();                           // 0x6ADBA4
    void UpdatePassengerList();                  // 0x6AE0AC
    CPed* PickRandomPassenger();                 // 0x6AE0FC
    void AddDamagedVehicleParticles();           // 0x6AE24C
    void MakeDirty(CColPoint& colPoint);         // 0x6AE39C
    bool AddWheelDirtAndWater(CColPoint& colPoint, uint32 wheel,
                              uint8 a, uint8 b); // 0x6AE4E4
    void AddWaterSplashParticles();              // 0x6AE78C
    void AddExhaustParticles();                  // 0x6AEA5C
    bool GetHasDualExhausts();                   // 0x6AEF7C
    uint32 AddSingleWheelParticles(tWheelState state, uint32 wheel,
        float a, float b, CColPoint* colPoint, CVector* pos,
        float c, int32 d, uint32 e, bool* f, uint32 g); // 0x6AEF8C
    bool GetSpecialColModel();                   // 0x6AF9A4
    void SetGettingInFlags(uint8 flags);         // 0x6AFEA4
    void SetGettingOutFlags(uint8 flags);        // 0x6AFEB4
    void ClearGettingInFlags(uint8 flags);       // 0x6AFEC4
    void ClearGettingOutFlags(uint8 flags);      // 0x6AFED4
    void SetWindowOpenFlag(uint8 window);        // 0x6AFEE4
    void ClearWindowOpenFlag(uint8 window);      // 0x6AFF18
    int32 AddVehicleUpgrade(int32 upgrade);      // 0x6AFF4C
    bool SetVehicleUpgradeFlags(int32 upgrade, int32 a,
                                int32& b);       // 0x6B01E8
    int32 GetReplacementUpgrade(int32 upgrade);  // 0x6B0338
    void AddReplacementUpgrade(int32 upgrade, int32 a); // 0x6B0390
    int32 GetUpgrade(int32 upgrade);             // 0x6B04F4
    void AddUpgrade(int32 upgrade, int32 a);     // 0x6B05A4
    void RemoveVehicleUpgrade(int32 upgrade);    // 0x6B0718
    bool ClearVehicleUpgradeFlags(int32 upgrade, int32 a); // 0x6B0B08
    void RemoveReplacementUpgrade(int32 upgrade); // 0x6B0C20
    void RemoveUpgrade(int32 upgrade);           // 0x6B0CB4
    RpAtomic* CreateUpgradeAtomic(CBaseModelInfo* modelInfo,
        const struct UpgradePosnDesc* desc,
        RwFrame* frame, bool a);                 // 0x6B0F7C
    RpAtomic* CreateReplacementAtomic(CBaseModelInfo* modelInfo,
        RwFrame* frame, int32 a, bool b, bool c); // 0x6B10D8
    void SetupUpgradesAfterLoad();               // 0x6B1250
    int32 GetSpareHasslePosId();                 // 0x6B12A0
    void SetHasslePosId(int32 id, bool a);       // 0x6B12F8
    void InitWinch(int32 type);                  // 0x6B131C
    void UpdateWinch();                          // 0x6B132C
    void RemoveWinch();                          // 0x6B1404
    void ReleasePickedUpEntityWithWinch();       // 0x6B1454
    void PickUpEntityWithWinch(CEntity* entity); // 0x6B147C
    CPhysical* QueryPickedUpEntityWithWinch();   // 0x6B14B4
    float GetRopeHeightForHeli();                // 0x6B14E0
    void SetRopeHeightForHeli(float height);     // 0x6B150C
    void RenderDriverAndPassengers();            // 0x6B1C80
    void UpdateTrailerLink(bool a, bool b);      // 0x6B161C
    void UpdateTractorLink(bool a, bool b);      // 0x6B1978
    void ProcessWeapons();                       // 0x6B1DD8
    CEntity* GetPlaneWeaponFiringStatus(bool& firing,
                                        eOrdnanceType& type); // 0x6B2148
    void SelectPlaneWeapon(bool a, eOrdnanceType type); // 0x6B2488
    void FirePlaneGuns();                        // 0x6B2550
    void PossiblyDropFreeFallBombForPlayer(eOrdnanceType type,
                                           bool a); // 0x6B292C
    void FireHeatSeakingMissile(CEntity* target,
                                eOrdnanceType type, bool a); // 0x6B2BF8
    void FireUnguidedMissile(eOrdnanceType type, bool a); // 0x6B2F28
    int32 GetPlaneNumGuns();                     // 0x6B33CC
    float GetPlaneGunsAutoAimAngle();            // 0x6B3440
    void SetFiringRateMultiplier(float mult);    // 0x6B34E4
    float GetFiringRateMultiplier();             // 0x6B3534
    uint32 GetPlaneGunsRateOfFire();             // 0x6B3574
    CVector GetPlaneGunsPosition(int32 gun);     // 0x6B3634
    uint32 GetPlaneOrdnanceRateOfFire(eOrdnanceType type); // 0x6B3774
    CVector GetPlaneOrdnancePosition(eOrdnanceType type); // 0x6B3820
    CEntity* ScanAndMarkTargetForHeatSeekingMissile(
        CEntity* entity);                        // 0x6B3928
    void DoPlaneGunFireFX(CWeapon* weapon, CVector& pos,
                          CVector& dir, int32 a); // 0x6B3B10
    bool CanBeDriven() const;                    // 0x6B3EF8
    void ReactToVehicleDamage(CPed* ped);        // 0x6B3F7C
    void ProcessSirenAndHorn(bool a);            // 0x6B4104
    bool GetVehicleLightsStatus();               // 0x6B4234
    bool DoHeadLightEffect(int32 light, CMatrix& matrix,
                           uint8 a, uint8 b);    // 0x6B4368
    void DoHeadLightBeam(int32 light, CMatrix& matrix,
                         uint8 a);               // 0x6B4744
    void DoHeadLightReflectionSingle(CMatrix& matrix, uint8 a); // 0x6B4B28
    void DoHeadLightReflectionTwin(CMatrix& matrix); // 0x6B4C74
    void DoHeadLightReflection(CMatrix& matrix, uint32 flags,
                               uint8 a, uint8 b); // 0x6B4D68
    bool DoTailLightEffect(int32 light, CMatrix& matrix,
                           uint8 a, uint8 b, uint32 flags,
                           uint8 c);             // 0x6B4DB8
    void DoReverseLightEffect(int32 light, CMatrix& matrix,
                              uint8 a, uint8 b, uint32 flags,
                              uint8 c);          // 0x6B50A0, empty
    void DoVehicleLights(CMatrix& matrix, uint32 flags); // 0x6B50A4
    void FillVehicleWithPeds(bool a);            // 0x6B57C4
    bool CanPedLeanOut(CPed* ped) const;         // 0x6B5D58
    void SetVehicleCreatedBy(int32 createdBy, bool a); // 0x6B5DD4
    float GetNewSteeringAmt();                   // 0x6B5E30, returns fSteer
    CVector GetGasTankPosition();                // 0x6B5E38
    void SetTappedGasTankVehicle(CEntity* entity); // 0x6B5EC8
    void DoDriveByShootings();                   // 0x70801C
    void DoFixedMachineGuns();                   // 0x708394
    void FireFixedMachineGuns();                 // 0x708448

    // Inline accessors declared in DWARF Vehicle.h with no
    // symbol in the binary (inlined in the original); bodies
    // INFERENSI from the declarations.
    bool GetIsHandbrakeOn() const { return m_nVehicleFlags.bIsHandbrakeOn; }
    void SetIsHandbrakeOn(bool on) { m_nVehicleFlags.bIsHandbrakeOn = on; }
    bool GetEngineOn() const { return m_nVehicleFlags.bEngineOn; }
    void SetEngineOn(bool on) { m_nVehicleFlags.bEngineOn = on; }
    uint8 GetCurrentGear() const { return m_nCurrentGear; }
    float GetSteerAngle() const { return m_fSteerAngle; }
    void SetSteerAngle(float angle) { m_fSteerAngle = angle; }
    float Get2ndSteerAngle() const { return m_f2ndSteerAngle; }
    void Set2ndSteerAngle(float angle) { m_f2ndSteerAngle = angle; }
    float GetGasPedal() const { return m_fGasPedal; }
    void SetGasPedal(float pedal) { m_fGasPedal = pedal; }
    float GetBrakePedal() const { return m_fBrakePedal; }
    void SetBrakePedal(float pedal) { m_fBrakePedal = pedal; }
    int32 GetVehicleType() const { return m_vehicleType; }
    int32 GetBaseVehicleType() const { return m_baseVehicleType; }
    int32 GetVehicleCreatedBy() const { return VehicleCreatedBy; }
    bool GetIsLawEnforcer() const { return m_nVehicleFlags.bIsLawEnforcer; }
    float GetBodyDirtLevel() const { return nBodyDirtLevel; }
    void SetBodyDirtLevel(float level) { nBodyDirtLevel = level; }
    CVehicle* GetVehicleTowedByThisOne() { return m_pVehicleBeingTowed; }
    CEntity* GetTappedGasTankVehicle() { return m_pTappedGasTankVehicle; }
    int16* GetVehicleUpgradeArray() { return m_upgrades; }
};

VALIDATE_SIZE(CVehicle::CVehicleFlags, 0x8);
VALIDATE_SIZE(CVehicle, 0x758);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CVehicle, m_VehicleAudioEntity, 0x198);
VALIDATE_OFFSET(CVehicle, pHandling, 0x4A8);
VALIDATE_OFFSET(CVehicle, pFlyingHandling, 0x4B0);
VALIDATE_OFFSET(CVehicle, hFlagsLocal, 0x4B8);
VALIDATE_OFFSET(CVehicle, AutoPilot, 0x4C0);
VALIDATE_OFFSET(CVehicle, m_nVehicleFlags, 0x568);
VALIDATE_OFFSET(CVehicle, m_TimeOfCreation, 0x570);
VALIDATE_OFFSET(CVehicle, m_colour1, 0x574);
VALIDATE_OFFSET(CVehicle, m_comp1, 0x578);
VALIDATE_OFFSET(CVehicle, m_upgrades, 0x57A);
VALIDATE_OFFSET(CVehicle, m_wheelScale, 0x598);
VALIDATE_OFFSET(CVehicle, CarAlarmState, 0x59C);
VALIDATE_OFFSET(CVehicle, pDriver, 0x5A0);
VALIDATE_OFFSET(CVehicle, pPassengers, 0x5A8);
VALIDATE_OFFSET(CVehicle, m_nNumPassengers, 0x5E8);
VALIDATE_OFFSET(CVehicle, m_nMaxPassengers, 0x5EC);
VALIDATE_OFFSET(CVehicle, m_nSpecialColModel, 0x5EF);
VALIDATE_OFFSET(CVehicle, m_pFire, 0x5F8);
VALIDATE_OFFSET(CVehicle, m_fSteerAngle, 0x600);
VALIDATE_OFFSET(CVehicle, VehicleCreatedBy, 0x610);
VALIDATE_OFFSET(CVehicle, ExtendedRemovalRange, 0x618);
VALIDATE_OFFSET(CVehicle, nBodyDirtLevel, 0x624);
VALIDATE_OFFSET(CVehicle, m_nCurrentGear, 0x628);
VALIDATE_OFFSET(CVehicle, m_nHealth, 0x634);
VALIDATE_OFFSET(CVehicle, m_pTowingVehicle, 0x638);
VALIDATE_OFFSET(CVehicle, m_pVehicleBeingTowed, 0x640);
VALIDATE_OFFSET(CVehicle, pBombOwner, 0x650);
VALIDATE_OFFSET(CVehicle, DelayedExplosion, 0x666);
VALIDATE_OFFSET(CVehicle, m_eDoorLockState, 0x684);
VALIDATE_OFFSET(CVehicle, m_cHorn, 0x6A4);
VALIDATE_OFFSET(CVehicle, StoredCollPolys, 0x6AC);
VALIDATE_OFFSET(CVehicle, m_storedCollisionLighting, 0x704);
VALIDATE_OFFSET(CVehicle, m_fxSysEngOverheat, 0x708);
VALIDATE_OFFSET(CVehicle, pCustomPlateTexture, 0x728);
VALIDATE_OFFSET(CVehicle, fSteer, 0x730);
VALIDATE_OFFSET(CVehicle, m_baseVehicleType, 0x734);
VALIDATE_OFFSET(CVehicle, m_vehicleType, 0x738);
VALIDATE_OFFSET(CVehicle, m_remapTxdName, 0x740);
VALIDATE_OFFSET(CVehicle, m_pRemapTexture, 0x750);
#pragma GCC diagnostic pop
