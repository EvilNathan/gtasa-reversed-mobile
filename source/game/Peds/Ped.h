#pragma once

#include "../../core/Types.h"
#include "../Animation/AnimBlendAssociation.h" // CAnimBlendAssociation, AnimBlendFrameData
#include "../Core/Entity.h"                  // CEntity, CRect, CVector2D
#include "../Maths/Quaternion.h"             // RwV3d, RwMatrixTag

// CPed — original in Peds/Ped.cpp (DWARF decl Ped.h:658, size
// 0x988). All 156 ledger CPed rows (154 unique symbols; C1/C2 ctor
// and D1/D2 dtor share bodies, D0 deleting dtor 0x5956B0 is
// compiler-generated from ~CPed + operator delete) are
// reimplemented in Ped.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256 12527bfd...). Status:
// reversed, NOT yet verified on device. Claims are TERAMATI
// (DWARF/disassembly of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Vtable _ZTV4CPed (address point +0x10): the 23 CEntity slots
// (DeleteRwObject/SetModelIndex/SetupLighting/RemoveLighting/
// ProcessControl/PreRender/Render/SpecialEntityPreCollisionStuff/
// SpecialEntityCalcCollisionSteps/Teleport/
// FlagToDestroyWhenNextProcessed overridden), slot 23
// ProcessEntityCollision (CPhysical), then CPed's own new
// virtuals slot 24 SetMoveAnim, 25 Save, 26 Load (DWARF
// vtable_elem_location TERAMATI). Declaration order below
// reproduces that: the three new virtuals are declared last, in
// slot order.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Core/Physical.h (real CPhysical) ends with a minimal stub
//   `class CPed : public CPhysical` (IsPlayer/KillPedWithCar
//   only), so this header cannot include it. The CPhysical below
//   is a layout-exact stand-in copied from Physical.h (same
//   members, flags, virtual order, method declarations); delete
//   it + the stub in Physical.h and include Physical.h instead
//   when integrating. Objects/Object.h carries a second stand-in
//   CPhysical for the same reason.
// - eWeaponType below is the full DWARF enum; Physical.h and
//   Objects/Object.h forward-declare it (compatible), but any
//   other full definition must dedupe against this one.
// - CStoredCollPoly also exists in Collision/Collision.h and is
//   forward-declared in Core/World.h; CPedFlags/CWeapon/CPedIK/
//   CAcquaintance/CPedStats/CPlayerPedData/CPedIntelligence
//   layouts here are DWARF-exact for the members CPed touches
//   (opaque tails where noted) and must dedupe when those
//   classes are reversed.
// - AssocGroupId / AnimationId are forward-declared with fixed
//   underlying type; Animation/AnimManager.h holds the full
//   enums (values TERAMATI from DWARF, not repeated here).
// - CVehicle is only forward-declared (being reversed in
//   parallel); Ped.cpp reaches its fields by raw offset with
//   the offset noted, names BELUM TERBUKTI.

class CPed;
class CVehicle;
class CColPoint;
class CPtrList;
class CTaskSimpleHoldEntity;
struct RpClump;
struct RwFrame;
struct FxSystem_c;

enum AssocGroupId : int32; // full enum in Animation/AnimManager.h
enum AnimationId : int32;  // full enum in Animation/AnimManager.h

// eWeaponType / ePedState / eMoveState / ePedStats: enumerator
// names and values TERAMATI from DWARF in the Ped.cpp CU.
enum eWeaponType : int32 {
    WEAPONTYPE_UNARMED = 0,
    WEAPONTYPE_BRASSKNUCKLE = 1,
    WEAPONTYPE_GOLFCLUB = 2,
    WEAPONTYPE_NIGHTSTICK = 3,
    WEAPONTYPE_KNIFE = 4,
    WEAPONTYPE_BASEBALLBAT = 5,
    WEAPONTYPE_SHOVEL = 6,
    WEAPONTYPE_POOL_CUE = 7,
    WEAPONTYPE_KATANA = 8,
    WEAPONTYPE_CHAINSAW = 9,
    WEAPONTYPE_DILDO1 = 10,
    WEAPONTYPE_DILDO2 = 11,
    WEAPONTYPE_VIBE1 = 12,
    WEAPONTYPE_VIBE2 = 13,
    WEAPONTYPE_FLOWERS = 14,
    WEAPONTYPE_CANE = 15,
    WEAPONTYPE_GRENADE = 16,
    WEAPONTYPE_TEARGAS = 17,
    WEAPONTYPE_MOLOTOV = 18,
    WEAPONTYPE_ROCKET = 19,
    WEAPONTYPE_ROCKET_HS = 20,
    WEAPONTYPE_FREEFALL_BOMB = 21,
    WEAPONTYPE_PISTOL = 22,
    WEAPONTYPE_PISTOL_SILENCED = 23,
    WEAPONTYPE_DESERT_EAGLE = 24,
    WEAPONTYPE_SHOTGUN = 25,
    WEAPONTYPE_SAWNOFF_SHOTGUN = 26,
    WEAPONTYPE_SPAS12_SHOTGUN = 27,
    WEAPONTYPE_MICRO_UZI = 28,
    WEAPONTYPE_MP5 = 29,
    WEAPONTYPE_AK47 = 30,
    WEAPONTYPE_M4 = 31,
    WEAPONTYPE_TEC9 = 32,
    WEAPONTYPE_COUNTRYRIFLE = 33,
    WEAPONTYPE_SNIPERRIFLE = 34,
    WEAPONTYPE_ROCKETLAUNCHER = 35,
    WEAPONTYPE_ROCKETLAUNCHER_HS = 36,
    WEAPONTYPE_FLAMETHROWER = 37,
    WEAPONTYPE_MINIGUN = 38,
    WEAPONTYPE_REMOTE_SATCHEL_CHARGE = 39,
    WEAPONTYPE_DETONATOR = 40,
    WEAPONTYPE_SPRAYCAN = 41,
    WEAPONTYPE_EXTINGUISHER = 42,
    WEAPONTYPE_CAMERA = 43,
    WEAPONTYPE_NIGHTVISION = 44,
    WEAPONTYPE_INFRARED = 45,
    WEAPONTYPE_PARACHUTE = 46,
    WEAPONTYPE_LAST_WEAPONTYPE = 47,
    WEAPONTYPE_ARMOUR = 48,
    WEAPONTYPE_RAMMEDBYCAR = 49,
    WEAPONTYPE_RUNOVERBYCAR = 50,
    WEAPONTYPE_EXPLOSION = 51,
    WEAPONTYPE_UZI_DRIVEBY = 52,
    WEAPONTYPE_DROWNING = 53,
    WEAPONTYPE_FALL = 54,
    WEAPONTYPE_UNIDENTIFIED = 55,
    WEAPONTYPE_ANYMELEE = 56,
    WEAPONTYPE_ANYWEAPON = 57,
    WEAPONTYPE_FLARE = 58,
};

enum ePedState : int32 {
    PED_NONE = 0,
    PED_IDLE = 1,
    PED_LOOK_ENTITY = 2,
    PED_LOOK_HEADING = 3,
    PED_WANDER_RANGE = 4,
    PED_WANDER_PATH = 5,
    PED_SEEK_POSITION = 6,
    PED_SEEK_ENTITY = 7,
    PED_FLEE_POSITION = 8,
    PED_FLEE_ENTITY = 9,
    PED_PURSUE = 10,
    PED_FOLLOW_PATH = 11,
    PED_SNIPER_MODE = 12,
    PED_ROCKETLAUNCHER_MODE = 13,
    PED_DUMMY = 14,
    PED_PAUSE = 15,
    PED_ATTACK = 16,
    PED_FIGHT = 17,
    PED_FACE_PHONE = 18,
    PED_MAKE_PHONECALL = 19,
    PED_CHAT = 20,
    PED_MUG = 21,
    PED_AIMGUN = 22,
    PED_AI_CONTROL = 23,
    PED_SEEK_CAR = 24,
    PED_SEEK_BOAT_POSITION = 25,
    PED_FOLLOW_ROUTE = 26,
    PED_CPR = 27,
    PED_SOLICIT = 28,
    PED_BUY_ICE_CREAM = 29,
    PED_INVESTIGATE_EVENT = 30,
    PED_EVADE_STEP = 31,
    PED_ON_FIRE = 32,
    PED_SUNBATHE = 33,
    PED_FLASH = 34,
    PED_JOG = 35,
    PED_ANSWER_MOBILE = 36,
    PED_HANG_OUT = 37,
    PED_STATES_NO_AI = 38,
    PED_ABSEIL_FROM_HELI = 39,
    PED_SIT = 40,
    PED_JUMP = 41,
    PED_FALL = 42,
    PED_GETUP = 43,
    PED_STAGGER = 44,
    PED_EVADE_DIVE = 45,
    PED_STATES_CAN_SHOOT = 46,
    PED_ENTER_TRAIN = 47,
    PED_EXIT_TRAIN = 48,
    PED_ARREST_PLAYER = 49,
    PED_DRIVING = 50,
    PED_PASSENGER = 51,
    PED_TAXI_PASSENGER = 52,
    PED_OPEN_DOOR = 53,
    PED_DIE = 54,
    PED_DEAD = 55,
    PED_DIE_BY_STEALTH = 56,
    PED_CARJACK = 57,
    PED_DRAGGED_FROM_CAR = 58,
    PED_ENTER_CAR = 59,
    PED_STEAL_CAR = 60,
    PED_EXIT_CAR = 61,
    PED_HANDS_UP = 62,
    PED_ARRESTED = 63,
    PED_DEPLOY_STINGER = 64,
    PED_NUM_STATES = 65,
};

enum eMoveState : int32 {
    PEDMOVE_NONE = 0,
    PEDMOVE_STILL = 1,
    PEDMOVE_TURN_L = 2,
    PEDMOVE_TURN_R = 3,
    PEDMOVE_WALK = 4,
    PEDMOVE_JOG = 5,
    PEDMOVE_RUN = 6,
    PEDMOVE_SPRINT = 7,
};

enum ePedStats : int32 {
    PEDSTAT_PLAYER = 0,
    PEDSTAT_COP = 1,
    PEDSTAT_MEDIC = 2,
    PEDSTAT_FIRE = 3,
    PEDSTAT_GANG1 = 4,
    PEDSTAT_GANG2 = 5,
    PEDSTAT_GANG3 = 6,
    PEDSTAT_GANG4 = 7,
    PEDSTAT_GANG5 = 8,
    PEDSTAT_GANG6 = 9,
    PEDSTAT_GANG7 = 10,
    PEDSTAT_GANG8 = 11,
    PEDSTAT_GANG9 = 12,
    PEDSTAT_GANG10 = 13,
    PEDSTAT_STREET_GUY = 14,
    PEDSTAT_SUIT_GUY = 15,
    PEDSTAT_SENSIBLE_GUY = 16,
    PEDSTAT_GEEK_GUY = 17,
    PEDSTAT_OLD_GUY = 18,
    PEDSTAT_TOUGH_GUY = 19,
    PEDSTAT_STREET_GIRL = 20,
    PEDSTAT_SUIT_GIRL = 21,
    PEDSTAT_SENSIBLE_GIRL = 22,
    PEDSTAT_GEEK_GIRL = 23,
    PEDSTAT_OLD_GIRL = 24,
    PEDSTAT_TOUGH_GIRL = 25,
    PEDSTAT_TRAMP_MALE = 26,
    PEDSTAT_TRAMP_FEMALE = 27,
    PEDSTAT_TOURIST = 28,
    PEDSTAT_PROSTITUTE = 29,
    PEDSTAT_CRIMINAL = 30,
    PEDSTAT_BUSKER = 31,
    PEDSTAT_TAXIDRIVER = 32,
    PEDSTAT_PSYCHO = 33,
    PEDSTAT_STEWARD = 34,
    PEDSTAT_SPORTSFAN = 35,
    PEDSTAT_SHOPPER = 36,
    PEDSTAT_OLDSHOPPER = 37,
    PEDSTAT_BEACH_GUY = 38,
    PEDSTAT_BEACH_GIRL = 39,
    PEDSTAT_SKATER = 40,
    PEDSTAT_STD_MISSION = 41,
    PEDSTAT_COWARD = 42,
    PEDSTAT_NUM = 43,
};

enum eWeaponState : int32 {
    WEAPONSTATE_READY = 0,
    WEAPONSTATE_FIRING = 1,
    WEAPONSTATE_RELOADING = 2,
    WEAPONSTATE_OUT_OF_AMMO = 3,
    WEAPONSTATE_MELEE_MADECONTACT = 4,
};

// ---- CPhysical stand-in (see header note) ----
// Layout/virtuals/method declarations copied from
// Core/Physical.h; definitions live in Core/Physical.cpp.

struct RtQuat {
    CVector imag; // 0x00
    float real;   // 0x0C
};
VALIDATE_SIZE(RtQuat, 0x10);

class CPtrNode {
public:
    void* item;     // 0x00
    CPtrNode* next; // 0x08
};
VALIDATE_SIZE(CPtrNode, 0x10);

class CPtrNodeDoubleLink : public CPtrNode {
public:
    CPtrNodeDoubleLink* m_pPrevious; // 0x10
    static void* operator new(std::size_t size); // 0x4F28AC
    static void operator delete(void* ptr);      // 0x4F2930
};
VALIDATE_SIZE(CPtrNodeDoubleLink, 0x18);

class CEntryInfoList {
public:
    void* m_pHead; // 0x00
    void Flush();  // 0x4CFFD8
};
VALIDATE_SIZE(CEntryInfoList, 0x8);

class CRealTimeShadow;
class CRepeatSector;

class CPhysical : public CEntity {
public:
    // CPhysicalFlags (size 0x04, DWARF): 32 bool bitfields,
    // bit order TERAMATI against every flag test.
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
    // 0xD4..0xD7 padding
    CEntryInfoList m_listEntryInfo;        // 0xD8
    CPtrNodeDoubleLink* m_pMovingListNode; // 0xE0
    uint8 m_nNoOfStaticFrames;             // 0xE8
    uint8 m_nNoOfCollisionRecords;         // 0xE9
    uint8 m_LastMaterialToHaveBeenStandingOn; // 0xEA
    // 0xEB..0xEF padding
    CEntity* m_aCollisionRecordPtrs[6];    // 0xF0
    float m_fTrueDistanceTravelled;        // 0x120
    float m_fDamageImpulseMagnitude;       // 0x124
    CEntity* m_pDamageEntity;              // 0x128
    CVector m_vecDamageNormal;             // 0x130
    CVector m_vecDamagePos;                // 0x13C
    uint16 m_nDamagedPieceType;            // 0x148
    // 0x14A..0x14F padding
    CEntity* m_pAttachToEntity;            // 0x150
    CVector m_vecAttachPosnOffset;         // 0x158
    CVector m_vecAttachTiltOffset;         // 0x164
    RtQuat m_AttachQuat;                   // 0x170
    CEntity* m_pNOCollisionVehicle;        // 0x180
    float m_lightingFromCollision;         // 0x188
    float m_lightingFromPointLights;       // 0x18C
    CRealTimeShadow* m_pRealTimeShadow;    // 0x190

    CPhysical();           // C1/C2 0x4E044C
    ~CPhysical() override; // D1/D2 0x4E051C, D0 0x4E0568

    // Virtual overrides + slot 23, in vtable order.
    void Add() override;                    // 0x4E0608
    void Remove() override;                 // 0x4E07EC
    CRect GetBoundRect() const override;    // 0x4E05BC
    void ProcessControl() override;         // 0x4E2494
    void ProcessCollision() override;       // 0x4E2668
    void ProcessShift() override;           // 0x4E4A34
    bool TestCollision(bool applySpeed) override; // 0x4E532C
    virtual int32 ProcessEntityCollision(CEntity* entity,
                                         CColPoint* colPoints); // 0x4E9A48

    void RemoveAndAdd();                    // 0x4E08D0
    void AddToMovingList();                 // 0x4E0BBC
    void RemoveFromMovingList();            // 0x4E0C18
    void SetDamagedPieceRecord(float impulse, CEntity* entity,
                               CColPoint& colPoint,
                               float scale); // 0x4E0C94
    void ApplyMoveForce(CVector force);     // 0x4E0DE0
    void ApplyTurnForce(CVector force, CVector point); // 0x4E0E28
    void ApplyForce(CVector force, CVector point,
                    bool applyTurn);        // 0x4E0F00
    CVector GetSpeed(CVector point);        // 0x4E1038
    void ApplyMoveSpeed();                  // 0x4E1104
    void ApplyTurnSpeed();                  // 0x4E116C
    void ApplySpeed();                      // 0x4E1300
    bool ApplyFriction(float adhesiveLimit,
                       CColPoint& colPoint); // 0x4E1A50
    void UnsetIsInSafePosition();           // 0x4E1E10
    void ApplyGravity();                    // 0x4E1E74
    void ApplyFriction();                   // 0x4E1F34
    void ApplyAirResistance();              // 0x4E2104
    void ApplyFrictionMoveForce(CVector force); // 0x4E2218
    void ApplyFrictionTurnForce(CVector force,
                                CVector point); // 0x4E2260
    void ApplyFrictionForce(CVector force,
                            CVector point); // 0x4E2358
    void SkipPhysics();                     // 0x4E25E0
    bool CheckCollision_SimpleCar();        // 0x4E2DB0
    bool CheckCollision();                  // 0x4E2E30
    bool ProcessCollisionSectorList(int32 x, int32 y); // 0x4E2FD0
    bool ProcessCollisionSectorList_SimpleCar(
        CRepeatSector* sector);             // 0x4E44C0
    bool ProcessShiftSectorList(int32 x, int32 y); // 0x4E4D90
    void AddCollisionRecord(CEntity* entity); // 0x4E5438
    bool GetHasCollidedWith(CEntity* entity); // 0x4E54FC
    bool GetHasCollidedWithAnyObject();     // 0x4E554C
    bool ApplyCollision(CEntity* entity, CColPoint& colPoint,
                        float& impulse);    // 0x4E5598
    bool ApplyCollision(CPhysical* physical, CColPoint& colPoint,
                        float& impulseA, float& impulseB); // 0x4E583C
    bool ApplyCollisionAlt(CEntity* entity, CColPoint& colPoint,
                           float& impulse, CVector& moveSpeed,
                           CVector& turnSpeed); // 0x4E7108
    bool ApplySoftCollision(CEntity* entity, CColPoint& colPoint,
                            float& impulse); // 0x4E76FC
    bool ApplySoftCollision(CPhysical* physical,
                            CColPoint& colPoint, float& impulseA,
                            float& impulseB); // 0x4E7A5C
    bool ApplySpringCollision(float strength, CVector& direction,
                              CVector& point, float ratio,
                              float bias, float& impulse); // 0x4E8DF4
    bool ApplySpringCollisionAlt(float strength,
                                 CVector& direction,
                                 CVector& point, float ratio,
                                 float bias, CVector& speed,
                                 float& impulse); // 0x4E8E7C
    bool ApplySpringDampening(float dampening, float cap,
                              CVector& direction, CVector& point,
                              CVector& speed); // 0x4E8F4C
    bool ApplySpringDampeningOld(float dampening, float unused,
                                 CVector& direction,
                                 CVector& point,
                                 CVector& speed); // 0x4E9120
    bool ApplyFriction(CPhysical* physical, float adhesiveLimit,
                       CColPoint& colPoint); // 0x4E9248
    void RemoveRefsToEntity(CEntity* entity); // 0x4E9C78
    static void PlacePhysicalRelativeToOtherPhysical(
        CPhysical* source, CPhysical* placed,
        CVector offset);                    // 0x4E9D08
    float ApplyScriptCollision(CVector direction, float elasticity,
                               float friction,
                               CVector* position); // 0x4E9E10
    CEntity* AttachEntityToEntity(CEntity* entity,
                                  CVector posnOffset,
                                  CVector tiltOffset); // 0x4E9F00
    void PositionAttachedEntity();          // 0x4EA028
    CEntity* AttachEntityToEntity(CEntity* entity,
                                  CVector* posnOffset,
                                  RtQuat* quat); // 0x4EAB18
    void DettachEntityFromEntity(float x, float y, float z,
                                 bool turn); // 0x4EAD74
    void DettachAutoAttachedEntity();       // 0x4EB070
    float GetLightingFromCol(bool inside) const; // 0x4EB144
    float GetLightingTotal() const;         // 0x4EB1EC
    // Return type Bool8 in DWARF; uint8 has the same ABI and
    // mangling (h).
    uint8 CanPhysicalBeDamaged(eWeaponType weapon,
                               uint8* out); // 0x4EB2E0
};


VALIDATE_SIZE(CPhysical::CPhysicalFlags, 0x4);
VALIDATE_SIZE(CPhysical, 0x198);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CPhysical, m_fPrevDistFromCam, 0x5C);
VALIDATE_OFFSET(CPhysical, m_nPhysicalFlags, 0x64);
VALIDATE_OFFSET(CPhysical, m_vecMoveSpeed, 0x68);
VALIDATE_OFFSET(CPhysical, m_fMass, 0xB0);
VALIDATE_OFFSET(CPhysical, m_pAttachToEntity, 0x150);
VALIDATE_OFFSET(CPhysical, m_pRealTimeShadow, 0x190);
#pragma GCC diagnostic pop

// ---- CPed subobject / member types (DWARF layouts) ----

// Audio entities embedded in CPed. Their full layouts are not
// reversed yet; sizes TERAMATI from CPed member spans
// (0x198..0x340, 0x340..0x470, 0x470..0x538). The first word is
// the vptr (TERAMATI in ctor); Ped.cpp writes the original
// vtable address points and the fields the inlined ctors zero,
// and calls the out-of-line ctor/Initialise/Terminate symbols.
// Everything else in the byte tail is BELUM TERBUKTI.
class CAEPedAudioEntity {
public:
    void* vptr;              // 0x00, _ZTV17CAEPedAudioEntity+0x10
    uint8 bytes[0x1A8 - 0x8];
};
VALIDATE_SIZE(CAEPedAudioEntity, 0x1A8);

class CAEPedSpeechAudioEntity {
public:
    void* vptr;              // 0x00
    uint8 bytes[0x130 - 0x8];
};
VALIDATE_SIZE(CAEPedSpeechAudioEntity, 0x130);

class CAEPedWeaponAudioEntity {
public:
    void* vptr;              // 0x00, _ZTV23CAEPedWeaponAudioEntity+0x10
    uint8 bytes[0xB8 - 0x8];
    uint8 m_bInitialised;    // 0xB8 (Bool8, DWARF)
    // 0xB9..0xBF padding
    CPed* m_pParentPed;      // 0xC0
};
VALIDATE_SIZE(CAEPedWeaponAudioEntity, 0xC8);
VALIDATE_OFFSET(CAEPedWeaponAudioEntity, m_bInitialised, 0xB8);
VALIDATE_OFFSET(CAEPedWeaponAudioEntity, m_pParentPed, 0xC0);

// CStoredCollPoly (size 0x2C, DWARF).
class CStoredCollPoly {
public:
    CVector V1;            // 0x00
    CVector V2;            // 0x0C
    CVector V3;            // 0x18
    bool bValidPolyStored; // 0x24
    // 0x25..0x27 padding
    uint32 lighting;       // 0x28
};
VALIDATE_SIZE(CStoredCollPoly, 0x2C);
VALIDATE_OFFSET(CStoredCollPoly, bValidPolyStored, 0x24);
VALIDATE_OFFSET(CStoredCollPoly, lighting, 0x28);

// CPedFlags (size 0x10, DWARF): four uint32 bitfield words, bit
// order TERAMATI from DWARF bit_offset (first declared = bit 0).
// Note the CPed ctor only assigns some flags and masks the rest
// of the (uninitialised) words; Ped.cpp reproduces the exact
// mask operations instead of zeroing.
class CPedFlags {
public:
    // word +0x0
    uint32 bIsStanding : 1;
    uint32 bWasStanding : 1;
    uint32 bIsLooking : 1;
    uint32 bIsRestoringLook : 1;
    uint32 bIsAimingGun : 1;
    uint32 bIsRestoringGun : 1;
    uint32 bCanPointGunAtTarget : 1;
    uint32 bIsTalking : 1;
    uint32 bInVehicle : 1;
    uint32 bIsInTheAir : 1;
    uint32 bIsLanding : 1;
    uint32 bHitSomethingLastFrame : 1;
    uint32 bIsNearCar : 1;
    uint32 bRenderPedInCar : 1;
    uint32 bUpdateAnimHeading : 1;
    uint32 bRemoveHead : 1;
    uint32 bFiringWeapon : 1;
    uint32 bHasACamera : 1;
    uint32 bPedIsBleeding : 1;
    uint32 bStopAndShoot : 1;
    uint32 bIsPedDieAnimPlaying : 1;
    uint32 bStayInSamePlace : 1;
    uint32 bKindaStayInSamePlace : 1;
    uint32 bBeingChasedByPolice : 1;
    uint32 bNotAllowedToDuck : 1;
    uint32 bCrouchWhenShooting : 1;
    uint32 bIsDucking : 1;
    uint32 bGetUpAnimStarted : 1;
    uint32 bDoBloodyFootprints : 1;
    uint32 bDontDragMeOutCar : 1;
    uint32 bStillOnValidPoly : 1;
    uint32 bAllowMedicsToReviveMe : 1;
    // word +0x4
    uint32 bResetWalkAnims : 1;
    uint32 bOnBoat : 1;
    uint32 bBusJacked : 1;
    uint32 bFadeOut : 1;
    uint32 bKnockedUpIntoAir : 1;
    uint32 bHitSteepSlope : 1;
    uint32 bCullExtraFarAway : 1;
    uint32 bTryingToReachDryLand : 1;
    uint32 bCollidedWithMyVehicle : 1;
    uint32 bRichFromMugging : 1;
    uint32 bChrisCriminal : 1;
    uint32 bShakeFist : 1;
    uint32 bNoCriticalHits : 1;
    uint32 bHasAlreadyBeenRecorded : 1;
    uint32 bUpdateMatricesRequired : 1;
    uint32 bFleeWhenStanding : 1;
    uint32 bMiamiViceCop : 1;
    uint32 bMoneyHasBeenGivenByScript : 1;
    uint32 bHasBeenPhotographed : 1;
    uint32 bIsDrowning : 1;
    uint32 bDrownsInWater : 1;
    uint32 bHeadStuckInCollision : 1;
    uint32 bDeadPedInFrontOfCar : 1;
    uint32 bStayInCarOnJack : 1;
    uint32 bDontFight : 1;
    uint32 bDoomAim : 1;
    uint32 bCanBeShotInVehicle : 1;
    uint32 bPushedAlongByCar : 1;
    uint32 bNeverEverTargetThisPed : 1;
    uint32 bThisPedIsATargetPriority : 1;
    uint32 bCrouchWhenScared : 1;
    uint32 bKnockedOffBike : 1;
    // word +0x8
    uint32 bDonePositionOutOfCollision : 1;
    uint32 bDontRender : 1;
    uint32 bHasBeenAddedToPopulation : 1;
    uint32 bHasJustLeftCar : 1;
    uint32 bIsInDisguise : 1;
    uint32 bDoesntListenToPlayerGroupCommands : 1;
    uint32 bIsBeingArrested : 1;
    uint32 bHasJustSoughtCover : 1;
    uint32 bKilledByStealth : 1;
    uint32 bDoesntDropWeaponsWhenDead : 1;
    uint32 bCalledPreRender : 1;
    uint32 bBloodPuddleCreated : 1;
    uint32 bPartOfAttackWave : 1;
    uint32 bClearRadarBlipOnDeath : 1;
    uint32 bNeverLeavesGroup : 1;
    uint32 bTestForBlockedPositions : 1;
    uint32 bRightArmBlocked : 1;
    uint32 bLeftArmBlocked : 1;
    uint32 bDuckRightArmBlocked : 1;
    uint32 bMidriffBlockedForJump : 1;
    uint32 bFallenDown : 1;
    uint32 bUseAttractorInstantly : 1;
    uint32 bDontAcceptIKLookAts : 1;
    uint32 bHasAScriptBrain : 1;
    uint32 bWaitingForScriptBrainToLoad : 1;
    uint32 bHasGroupDriveTask : 1;
    uint32 bCanExitCar : 1;
    uint32 CantBeKnockedOffBike : 2;
    uint32 bHasBeenRendered : 1;
    uint32 bIsCached : 1;
    uint32 bPushOtherPeds : 1;
    // word +0xc
    uint32 bHasBulletProofVest : 1;
    uint32 bUsingMobilePhone : 1;
    uint32 bUpperBodyDamageAnimsOnly : 1;
    uint32 bStuckUnderCar : 1;
    uint32 bKeepTasksAfterCleanUp : 1;
    uint32 bIsDyingStuck : 1;
    uint32 bIgnoreHeightCheckOnGotoPointTask : 1;
    uint32 bForceDieInCar : 1;
    uint32 bCheckColAboveHead : 1;
    uint32 bIgnoreWeaponRange : 1;
    uint32 bDruggedUp : 1;
    uint32 bWantedByPolice : 1;
    uint32 bSignalAfterKill : 1;
    uint32 bCanClimbOntoBoat : 1;
    uint32 bPedHitWallLastFrame : 1;
    uint32 bIgnoreHeightDifferenceFollowingNodes : 1;
    uint32 bMoveAnimSpeedHasBeenSetByTask : 1;
    uint32 bGetOutUpsideDownCar : 1;
    uint32 bJustGotOffTrain : 1;
    uint32 bDeathPickupsPersist : 1;
    uint32 bTestForShotInVehicle : 1;
};
VALIDATE_SIZE(CPedFlags, 0x10);

// CAcquaintance (size 0x14, DWARF).
class CAcquaintance {
public:
    uint32 m_nAcquaintances[5]; // 0x00
};
VALIDATE_SIZE(CAcquaintance, 0x14);

// LimbOrientation (size 0x8; member names BELUM TERBUKTI, only
// the two floats are TERAMATI from CPedIK layout/use).
struct LimbOrientation {
    float yaw;   // 0x00 (name INFERENSI)
    float pitch; // 0x04 (name INFERENSI)
};
VALIDATE_SIZE(LimbOrientation, 0x8);

// CPedIK (size 0x28, DWARF). Ctor CPedIK(CPed*) @ 0x5B4324 is
// external (not yet reversed); Ped.cpp calls it via asm label.
class CPedIK {
public:
    CPed* m_pPed;                  // 0x00
    LimbOrientation m_torsoOrien;  // 0x08
    float m_fSlopePitch;           // 0x10
    float m_fSlopePitchLimitMult;  // 0x14
    float m_fSlopeRoll;            // 0x18
    float m_fBodyRoll;             // 0x1C
    uint32 m_flags;                // 0x20
    // 0x24..0x27 tail padding
};
VALIDATE_SIZE(CPedIK, 0x28);
VALIDATE_OFFSET(CPedIK, m_torsoOrien, 0x8);
VALIDATE_OFFSET(CPedIK, m_flags, 0x20);

// CWeapon (size 0x20, DWARF). No default-ctor symbol exists;
// the CPed ctor zeroes the slots itself (TERAMATI), so the
// implicit default ctor here is trivial on purpose. Methods
// are external (Weapons/Weapon.cpp, not yet reversed) and are
// reached from Ped.cpp via asm labels.
class CWeapon {
public:
    eWeaponType m_eWeaponType;          // 0x00
    eWeaponState m_eState;              // 0x04
    int32 m_nAmmoInClip;                // 0x08
    int32 m_nAmmoTotal;                 // 0x0C
    uint32 m_nTimer;                    // 0x10
    bool m_bFirstPersonWeaponModeSelected; // 0x14
    bool m_bDontPlaceInHand;            // 0x15
    // 0x16..0x17 padding
    FxSystem_c* m_pWeaponFxSys;         // 0x18
};
VALIDATE_SIZE(CWeapon, 0x20);
VALIDATE_OFFSET(CWeapon, m_nAmmoTotal, 0xC);
VALIDATE_OFFSET(CWeapon, m_pWeaponFxSys, 0x18);

// CPedStats (size 0x34, DWARF); only pointed to by CPed.
class CPedStats {
public:
    ePedStats m_ePedStatType;   // 0x00
    char m_sPedStatName[0x18];  // 0x04
    float m_fFleeDistance;      // 0x1C
    float m_fMaxHeadingChange;  // 0x20
    int8 m_nFear;               // 0x24
    int8 m_nTemper;             // 0x25
    int8 m_nLawfulness;         // 0x26
    int8 m_nSexiness;           // 0x27
    float m_fAttackMult;        // 0x28
    float m_fDefendMult;        // 0x2C
    uint16 m_nStatFlags;        // 0x30
    int8 m_iDefaultDecisionMaker; // 0x32
    // 0x33 tail padding
};
VALIDATE_SIZE(CPedStats, 0x34);
VALIDATE_OFFSET(CPedStats, m_fMaxHeadingChange, 0x20);
VALIDATE_OFFSET(CPedStats, m_nStatFlags, 0x30);

// CPlayerPedData (size 0xD8, DWARF); only pointed to by CPed.
// Members CPed itself touches are named; the rest is an opaque
// tail (full layout in the DWARF of the Ped.cpp CU).
class CWanted;
class CPedClothesDesc;
class CCopPed;
class CAutomobile;
class CPlayerPedData {
public:
    CWanted* m_Wanted;          // 0x00
    CPedClothesDesc* m_pClothes; // 0x08
    CCopPed* m_ArrestingOfficer; // 0x10
    CVector2D m_vecFightMovement; // 0x18
    float m_moveBlendRatio;     // 0x20
    float m_fSprintEnergy;      // 0x24
    float m_fSprintControlCounter; // 0x28
    int8 m_nChosenWeapon;       // 0x2C
    uint8 m_nCarDangerCounter;  // 0x2D
    // 0x2E..0x2F padding
    int32 m_nStandStillTimer;   // 0x30
    uint32 m_nHitAnimDelayTimer; // 0x34
    float m_fAttackButtonCounter; // 0x38
    // 0x3C..0x3F padding
    CAutomobile* m_pDangerCar;  // 0x40
    uint32 m_flags;             // 0x48, bitfields (DWARF names in
                                // Ped.cpp notes where used)
    int32 m_PlayerGroup;        // 0x4C
    uint8 bytes[0xD8 - 0x50];   // 0x50..0xD7 opaque tail
};
VALIDATE_SIZE(CPlayerPedData, 0xD8);
VALIDATE_OFFSET(CPlayerPedData, m_Wanted, 0x0);
VALIDATE_OFFSET(CPlayerPedData, m_pDangerCar, 0x40);
VALIDATE_OFFSET(CPlayerPedData, m_PlayerGroup, 0x4C);

// CPedIntelligence (size 0x440, DWARF); only pointed to by
// CPed. Sub-objects are opaque byte blocks at their DWARF
// offsets; Ped.cpp reaches them via asm-label externals.
class CPedIntelligence {
public:
    CPed* m_pPed;                    // 0x00
    uint8 m_taskManager[0x60];       // 0x08 CTaskManager
    uint8 m_eventHandler[0x60];      // 0x68 CEventHandler
    uint8 m_eventGroup[0x98];        // 0xC8 CEventGroup
    int32 m_iDecisionMakerType;      // 0x160
    int32 m_iDecisionMakerTypeInGroup; // 0x164
    uint8 bytes[0x440 - 0x168];      // 0x168..0x43F opaque tail
};
VALIDATE_SIZE(CPedIntelligence, 0x440);
VALIDATE_OFFSET(CPedIntelligence, m_taskManager, 0x8);
VALIDATE_OFFSET(CPedIntelligence, m_eventGroup, 0xC8);
VALIDATE_OFFSET(CPedIntelligence, m_iDecisionMakerType, 0x160);

class CAccident;
class CCoverPoint;
class CEntryExit;
class CFire;

class CPed : public CPhysical {
public:
    CAEPedAudioEntity m_PedAudioEntity;             // 0x198
    CAEPedSpeechAudioEntity m_PedSpeechAudioEntity; // 0x340
    CAEPedWeaponAudioEntity m_PedWeaponAudioEntity; // 0x470
    CPedIntelligence* m_pPedIntelligence;           // 0x538
    CPlayerPedData* m_pPlayerData;                  // 0x540
    uint8 CharCreatedBy;                            // 0x548
    // 0x549..0x54B padding
    ePedState m_nPedState;                          // 0x54C
    eMoveState m_eMoveState;                        // 0x550
    CStoredCollPoly m_storedCollPoly;               // 0x554
    float m_distTravelledSinceLastHeightCheck;      // 0x580
    CPedFlags m_nPedFlags;                          // 0x584
    // 0x594..0x597 padding
    AnimBlendFrameData* m_aPedFrames[19];           // 0x598
    AssocGroupId m_motionAnimGroup;                 // 0x630
    CVector2D m_extractedVelocity;                  // 0x634
    CAcquaintance m_acquaintances;                  // 0x63C
    RpClump* m_pWeaponClump;                        // 0x650
    RwFrame* m_pWeaponFlashFrame;                   // 0x658
    RpClump* m_pGogglesClump;                       // 0x660
    bool* m_pbGogglesEffect;                        // 0x668
    int16 m_nGunFlashBlendAmount;                   // 0x670
    int16 m_nGunFlashBlendOutRate;                  // 0x672
    int16 m_nGunFlashBlendAmount2;                  // 0x674
    int16 m_nGunFlashBlendOutRate2;                 // 0x676
    static uint16 m_sGunFlashBlendStart;            // 0x88BDF8, =10000
    static uint16 m_sGunFlashBlendOutRate;          // 0x88BDFA, =10
    CPedIK m_ik;                                    // 0x678
    uint32 m_nAntiSpazTimer;                        // 0x6A0
    eMoveState m_eMoveStateAnim;                    // 0x6A4
    eMoveState m_eStoredMoveState;                  // 0x6A8
    float m_nHealth;                                // 0x6AC
    float m_nMaxHealth;                             // 0x6B0
    float m_nArmour;                                // 0x6B4
    uint32 DontUseSmallerRemovalRange;              // 0x6B8
    CVector2D m_vecCurrentVelocity;                 // 0x6BC
    float m_fCurrentHeading;                        // 0x6C4
    float m_fDesiredHeading;                        // 0x6C8
    float m_fHeadingChangeRate;                     // 0x6CC
    float m_fHeadingChangeRateAccel;                // 0x6D0
    // 0x6D4..0x6D7 padding
    CPhysical* m_pGroundPhysical;                   // 0x6D8
    CVector m_vecGroundOffset;                      // 0x6E0
    CVector m_vecGroundNormal;                      // 0x6EC
    CEntity* m_pEntityStandingOn;                   // 0x6F8
    float m_fHitHeadHeight;                         // 0x700
    // 0x704..0x707 padding
    CVehicle* m_pMyVehicle;                         // 0x708
    CVehicle* m_pMyAccidentVehicle;                 // 0x710
    CAccident* m_pAccident;                         // 0x718
    int32 m_nPedType;                               // 0x720
    // 0x724..0x727 padding
    CPedStats* m_pPedStats;                         // 0x728
    CWeapon m_WeaponSlots[13];                      // 0x730
    eWeaponType m_eStoredWeapon;                    // 0x8D0
    eWeaponType m_eDelayedWeapon;                   // 0x8D4
    uint32 m_delayedAmmo;                           // 0x8D8
    int8 m_nCurrentWeapon;                          // 0x8DC
    uint8 m_nShootRate;                             // 0x8DD
    uint8 m_nShootingAccuracy;                      // 0x8DE
    // 0x8DF padding
    CEntity* m_pEntLockOnTarget;                    // 0x8E0
    CEntity* m_pEntMagnetizeTarget;                 // 0x8E8
    CVector m_vecWeaponPrevPos;                     // 0x8F0
    uint8 m_nWeaponSkill;                           // 0x8FC
    uint8 m_nExtraMeleeCombo;                       // 0x8FD
    uint8 m_nExtraMeleeComboFlags;                  // 0x8FE
    uint8 BleedingFrames;                           // 0x8FF
    CFire* m_pFire;                                 // 0x900
    float FireDamageMultiplier;                     // 0x908
    // 0x90C..0x90F padding
    CEntity* m_pEntLookEntity;                      // 0x910
    float m_fLookHeading;                           // 0x918
    int32 WeaponModelInHand;                        // 0x91C
    uint32 m_nUnconsciousTimer;                     // 0x920
    uint32 m_nLookTimer;                            // 0x924
    uint32 m_nAttackTimer;                          // 0x928
    uint32 m_nTimeOfDeath;                          // 0x92C
    int8 m_nLimbRemoveIndex;                        // 0x930
    // 0x931 padding
    uint16 m_MoneyCarried;                          // 0x932
    float m_wobble;                                 // 0x934
    float m_wobbleSpeed;                            // 0x938
    static int32 nCloseBlockedLosWaitTime;          // 0x88BDF0, =1500
    static int32 nFarBlockedLosWaitTime;            // 0x88BDF4, =3000
    int8 LastDamagedWeaponType;                     // 0x93C
    // 0x93D..0x93F padding
    CEntity* pLastDamageEntity;                     // 0x940
    uint32 LastDamagedTime;                         // 0x948
    // 0x94C: m_vecAttachOffset starts here (DWARF)
    CVector m_vecAttachOffset;                      // 0x94C
    uint16 m_nAttachLookDirn;                       // 0x958
    // 0x95A..0x95B padding
    float m_fAttachHeadingLimit;                    // 0x95C
    float m_fAttachVerticalLimit;                   // 0x960
    int32 m_nOriginalWeaponAmmo;                    // 0x964
    CCoverPoint* m_pCoverPoint;                     // 0x968
    CEntryExit* m_pLastEntryExit;                   // 0x970
    float fRemoveRangeMultiplier;                   // 0x978
    int16 StreamedScriptBrainToLoad;                // 0x97C
    // 0x97E..0x97F padding
    uint32 LastTalkSfx;                             // 0x980
    // 0x984..0x987 tail padding

    // Ledger symbols, in address order except the three new
    // virtuals (SetMoveAnim/Save/Load) at the end for slot order.
    bool PedIsReadyForConversation(bool); // 0x3C5E2C size=160
    bool PedIsInvolvedInConversation(); // 0x3C7F24 size=24
    bool PedCanPickUpPickUp(); // 0x3E4A60 size=84
    void CreateDeadPedMoney(); // 0x3E8A00 size=168
    void CreateDeadPedWeaponPickups(); // 0x3E8BD8 size=584
    void CreateDeadPedPickupCoors(float*, float*, float*); // 0x3E8E20 size=44
    bool SetupLighting() override; // 0x4F5B14 size=216
    void RemoveLighting(bool) override; // 0x4F5BEC size=32
    static void FinishJumpCB(CAnimBlendAssociation*, void*); // 0x5392F4 size=4
    CPed(uint32); // 0x594D1C size=1344
    int32 GiveWeapon(eWeaponType, uint32, bool); // 0x59525C size=420
    bool IsPlayer() const; // 0x595400 size=28
    ~CPed() override; // 0x59541C size=440
    void ReleaseCoverPoint(); // 0x5955D4 size=48
    void ClearWeapons(); // 0x595604 size=168
    void UpdateStatLeavingVehicle(); // 0x5956AC size=4
    static void operator delete(void*); // 0x59571C size=80
    static void* operator new(std::size_t); // 0x59576C size=132
    static void* operator new(std::size_t, int); // 0x5957F0 size=88
    static void operator delete(void*, int); // 0x595848 size=80
    static void Initialise(); // 0x595898 size=20
    void SetCharCreatedBy(uint8); // 0x5958AC size=168
    void SetPedDefaultDecisionMaker(); // 0x595954 size=68
    void SetModelIndex(uint32) override; // 0x595998 size=464
    void SetPedStats(ePedStats); // 0x595B68 size=32
    bool CanUseTorsoWhenLooking(); // 0x595B88 size=40
    void Update(); // 0x595BB0 size=4
    void DeleteRwObject() override; // 0x595BB4 size=4
    bool CanSeeEntity(CEntity*, float); // 0x595BB8 size=236
    bool PositionPedOutOfCollision(int, CVehicle*, bool); // 0x595CA4 size=2648
    bool PositionAnyPedOutOfCollision(); // 0x5966FC size=672
    bool OurPedCanSeeThisEntity(CEntity*, bool); // 0x59699C size=352
    void SortPeds(CPed**, int, int); // 0x596AFC size=432
    void SetMoveState(eMoveState); // 0x596CAC size=8
    void SetMoveAnimSpeed(CAnimBlendAssociation*); // 0x59708C size=192
    void ClearAimFlag(); // 0x59714C size=64
    void ClearLookFlag(); // 0x59718C size=144
    void StopNonPartialAnims(); // 0x59721C size=52
    void RestartNonPartialAnims(); // 0x597250 size=52
    void SetLookFlag(float, bool, bool); // 0x597284 size=140
    void SetLookFlag(CEntity*, bool, bool); // 0x597310 size=176
    void ClearLook(); // 0x5973C0 size=4
    void SetAimFlag(float); // 0x5973C4 size=160
    int8 GetWeaponSkill(); // 0x597464 size=16
    void SetAimFlag(CEntity*); // 0x597474 size=100
    bool CanWeRunAndFireWithWeapon(); // 0x5974D8 size=64
    void CalculateNewVelocity(); // 0x597518 size=1268
    bool IsPedInControl(); // 0x597A0C size=48
    float WorkOutHeadingForMovingFirstPerson(float); // 0x597A3C size=200
    void UpdatePosition(); // 0x597B04 size=1000
    void CalculateNewOrientation(); // 0x597EEC size=164
    void ClearAll(); // 0x597F90 size=96
    void SetPedState(ePedState); // 0x597FF0 size=136
    void ProcessBuoyancy(); // 0x598078 size=1528
    void GetTransformedBonePosition(RwV3d&, uint32, bool); // 0x598670 size=192
    void ProcessControl() override; // 0x598730 size=2160
    void RequestDelayedWeapon(); // 0x598FA0 size=216
    void PlayFootSteps(); // 0x599078 size=1636
    int32 ProcessEntityCollision(CEntity*, CColPoint*) override; // 0x5996DC size=4152
    int32 GetLocalDirection(CVector2D const&); // 0x59A714 size=136
    void DoFootLanded(bool, uint8); // 0x59A79C size=1864
    void GetBonePosition(RwV3d&, uint32, bool); // 0x59AEE4 size=228
    bool IsAlive() const; // 0x59AFC8 size=20
    bool IsPedShootable(); // 0x59AFDC size=16
    bool UseGroundColModel(); // 0x59AFEC size=44
    bool CanSetPedState(); // 0x59B018 size=44
    bool CanBeArrested(); // 0x59B044 size=44
    bool CanStrafeOrMouseControl(); // 0x59B070 size=48
    uint8 CanBeDeleted(); // 0x59B0D8 size=120
    uint8 CanBeDeletedEvenInVehicle(); // 0x59B150 size=36
    void AddWeaponModel(int); // 0x59B174 size=320
    void RemoveWeaponModel(int); // 0x59B2B4 size=216
    void AddGogglesModel(int, bool*); // 0x59B38C size=116
    void RemoveGogglesModel(); // 0x59B400 size=116
    void PutOnGoggles(); // 0x59B474 size=308
    void TakeOffGoggles(); // 0x59B5A8 size=132
    void GiveDelayedWeapon(eWeaponType, uint32); // 0x59B62C size=144
    void DropEntityThatThisPedIsHolding(uint8); // 0x59B6BC size=208
    int32 GetWeaponSlot(eWeaponType); // 0x59B78C size=36
    void SetCurrentWeapon(int); // 0x59B7B0 size=188
    void SetCurrentWeapon(eWeaponType); // 0x59B86C size=52
    void GrantAmmo(eWeaponType, uint32); // 0x59B8A0 size=120
    void SetAmmo(eWeaponType, uint32); // 0x59B918 size=128
    void ClearWeapon(eWeaponType); // 0x59B998 size=160
    bool DoWeHaveWeaponAvailable(eWeaponType); // 0x59BA38 size=84
    void RemoveWeaponWhenEnteringVehicle(int); // 0x59BA8C size=312
    void ReplaceWeaponWhenExitingVehicle(); // 0x59BBC4 size=144
    void RemoveWeaponForScriptedCutscene(); // 0x59BC54 size=24
    void ReplaceWeaponForScriptedCutscene(); // 0x59BC6C size=68
    bool DoGunFlash(int, bool); // 0x59BCB0 size=168
    void SetGunFlashAlpha(bool); // 0x59BD58 size=212
    void ResetGunFlashAlpha(); // 0x59BE2C size=44
    int8 GetWeaponSkill(eWeaponType); // 0x59BE58 size=204
    void SetWeaponSkill(eWeaponType, int8); // 0x59BF24 size=20
    float GetBikeRidingSkill(); // 0x59BF38 size=76
    void ShoulderBoneRotation(RpClump*); // 0x59BF84 size=700
    void PreRender() override; // 0x59C240 size=20
    void PreRenderAfterTest(); // 0x59C254 size=4452
    void Render() override; // 0x59D3B8 size=932
    void SpecialEntityPreCollisionStuff(CPhysical*, bool, bool&, bool&, bool&, bool&) override; // 0x59D75C size=544
    uint8 SpecialEntityCalcCollisionSteps(bool&, bool&) override; // 0x59D97C size=272
    void SetIdle(); // 0x59DA8C size=60
    void SetLook(float); // 0x59DAC8 size=208
    void SetLook(CEntity*); // 0x59DB98 size=232
    void SetLookTimer(uint32); // 0x59DC80 size=36
    void Look(); // 0x59DCA4 size=4
    bool TurnBody(); // 0x59DCA8 size=232
    void Teleport(CVector, uint8) override; // 0x59DD90 size=204
    bool IsPointerValid(); // 0x59DF64 size=116
    void SetPedPositionInCar(); // 0x59DFD8 size=1024
    void RestoreHeadingRate(); // 0x59E464 size=16
    static void RestoreHeadingRateCB(CAnimBlendAssociation*, void*); // 0x59E474 size=16
    void FlagToDestroyWhenNextProcessed() override; // 0x59E484 size=320
    void SetRadioStation(); // 0x59E5C4 size=108
    CEntity* AttachPedToEntity(CEntity*, CVector, uint16, float, eWeaponType); // 0x59E630 size=532
    void PositionAttachedPed(); // 0x59E844 size=680
    CEntity* AttachPedToBike(CEntity*, CVector, uint16, float, float, eWeaponType); // 0x59EAEC size=68
    void DettachPedFromEntity(); // 0x59EB30 size=284
    void Undress(char*); // 0x59EC4C size=84
    void Dress(); // 0x59ECA0 size=92
    void UpdateStatEnteringVehicle(); // 0x59ECFC size=4
    CTaskSimpleHoldEntity* GetHoldingTask(); // 0x59ED00 size=84
    CEntity* GetEntityThatThisPedIsHolding(); // 0x59ED54 size=124
    uint8 CanThrowEntityThatThisPedIsHolding(); // 0x59EDD0 size=96
    CEntity* GiveObjectToPedToHold(int, uint8); // 0x59EE30 size=388
    void GiveWeaponAtStartOfFight(); // 0x59EFB4 size=420
    void GiveWeaponWhenJoiningGang(); // 0x59F158 size=408
    uint8 IsPlayingHandSignal(); // 0x59F2F0 size=40
    void StopPlayingHandSignal(); // 0x59F318 size=80
    float GetWalkAnimSpeed(); // 0x59F368 size=124
    bool UseFreeAimMagnetize(); // 0x59F3E4 size=8
    void SetWeaponLockOnTarget(CEntity*); // 0x59F3EC size=216
    void GetHeadAndFootPositions(CVector&, CVector&, bool); // 0x59F4C4 size=460
    const char* GetPedStateString(); // 0x59F690 size=40
    uint8 GetPedTalking(); // 0x5A5768 size=8
    void DisablePedSpeech(short); // 0x5A5770 size=8
    void EnablePedSpeech(); // 0x5A5778 size=8
    void DisablePedSpeechForScriptSpeech(short); // 0x5A5780 size=8
    void EnablePedSpeechForScriptSpeech(); // 0x5A5788 size=8
    uint8 CanPedHoldConversation(); // 0x5A5790 size=8
    void SayScript(int, uint8, uint8, uint8); // 0x5A5798 size=44
    int16 Say(uint16, uint32, float, uint8, uint8, uint8); // 0x5A57C4 size=68
    void RemoveBodyPart(int, int8); // 0x5A5FE4 size=80
    void SpawnFlyingComponent(int, int8); // 0x5A6034 size=4
    uint8 DoesLOSBulletHitPed(CColPoint&); // 0x5A6038 size=184
    uint8 IsPedHeadAbovePos(float); // 0x5A60F0 size=164
    void KillPedWithCar(CVehicle*, float, bool); // 0x5A6194 size=3304
    void RemoveWeaponAnims(int, float); // 0x5A6E7C size=156
    void DeadPedMakesTyresBloody(); // 0x67E79C size=344
    void MakeTyresMuddySectorList(CPtrList&); // 0x67E8F4 size=1492
    virtual void SetMoveAnim(); // 0x596CB4 size=984
    virtual bool Save(); // 0x5772C0 size=132
    virtual bool Load(); // 0x577344 size=76

    // Header-inline in the original (DWARF decls, no symbols);
    // bodies INFERENSI from the declarations and TERAMATI use
    // in Ped.cpp functions. Only the ones this TU needs.
    CWeapon* GetWeapon() { return &m_WeaponSlots[m_nCurrentWeapon]; }
    ePedState GetPedState() const { return m_nPedState; }
    eMoveState GetMoveState() const { return m_eMoveState; }
    int32 GetPedType() const { return m_nPedType; }
    CPedIntelligence* GetPedIntelligence() const {
        return m_pPedIntelligence;
    }
    CPlayerPedData* GetPlayerData() const { return m_pPlayerData; }
    float GetHealth() const { return m_nHealth; }
    float GetArmour() const { return m_nArmour; }
    float GetCurrentHeading() const { return m_fCurrentHeading; }
    float GetDesireadHeading() const { return m_fDesiredHeading; }
    bool GetIsStanding() const { return m_nPedFlags.bIsStanding; }
    bool GetWasStanding() const { return m_nPedFlags.bWasStanding; }
    CEntity* GetWeaponLockOnTarget() const {
        return m_pEntLockOnTarget;
    }
    uint8 GetCharCreatedBy() const { return CharCreatedBy; }
};

VALIDATE_SIZE(CPed, 0x988);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CPed, m_PedAudioEntity, 0x198);
VALIDATE_OFFSET(CPed, m_PedSpeechAudioEntity, 0x340);
VALIDATE_OFFSET(CPed, m_PedWeaponAudioEntity, 0x470);
VALIDATE_OFFSET(CPed, m_pPedIntelligence, 0x538);
VALIDATE_OFFSET(CPed, m_pPlayerData, 0x540);
VALIDATE_OFFSET(CPed, CharCreatedBy, 0x548);
VALIDATE_OFFSET(CPed, m_nPedState, 0x54C);
VALIDATE_OFFSET(CPed, m_eMoveState, 0x550);
VALIDATE_OFFSET(CPed, m_storedCollPoly, 0x554);
VALIDATE_OFFSET(CPed, m_distTravelledSinceLastHeightCheck, 0x580);
VALIDATE_OFFSET(CPed, m_nPedFlags, 0x584);
VALIDATE_OFFSET(CPed, m_aPedFrames, 0x598);
VALIDATE_OFFSET(CPed, m_motionAnimGroup, 0x630);
VALIDATE_OFFSET(CPed, m_extractedVelocity, 0x634);
VALIDATE_OFFSET(CPed, m_acquaintances, 0x63C);
VALIDATE_OFFSET(CPed, m_pWeaponClump, 0x650);
VALIDATE_OFFSET(CPed, m_nGunFlashBlendAmount, 0x670);
VALIDATE_OFFSET(CPed, m_ik, 0x678);
VALIDATE_OFFSET(CPed, m_nAntiSpazTimer, 0x6A0);
VALIDATE_OFFSET(CPed, m_nHealth, 0x6AC);
VALIDATE_OFFSET(CPed, m_vecCurrentVelocity, 0x6BC);
VALIDATE_OFFSET(CPed, m_fCurrentHeading, 0x6C4);
VALIDATE_OFFSET(CPed, m_pGroundPhysical, 0x6D8);
VALIDATE_OFFSET(CPed, m_vecGroundNormal, 0x6EC);
VALIDATE_OFFSET(CPed, m_pMyVehicle, 0x708);
VALIDATE_OFFSET(CPed, m_nPedType, 0x720);
VALIDATE_OFFSET(CPed, m_pPedStats, 0x728);
VALIDATE_OFFSET(CPed, m_WeaponSlots, 0x730);
VALIDATE_OFFSET(CPed, m_eStoredWeapon, 0x8D0);
VALIDATE_OFFSET(CPed, m_nCurrentWeapon, 0x8DC);
VALIDATE_OFFSET(CPed, m_pEntLockOnTarget, 0x8E0);
VALIDATE_OFFSET(CPed, m_nWeaponSkill, 0x8FC);
VALIDATE_OFFSET(CPed, m_pFire, 0x900);
VALIDATE_OFFSET(CPed, m_pEntLookEntity, 0x910);
VALIDATE_OFFSET(CPed, WeaponModelInHand, 0x91C);
VALIDATE_OFFSET(CPed, m_nLookTimer, 0x924);
VALIDATE_OFFSET(CPed, m_nLimbRemoveIndex, 0x930);
VALIDATE_OFFSET(CPed, m_MoneyCarried, 0x932);
VALIDATE_OFFSET(CPed, LastDamagedWeaponType, 0x93C);
VALIDATE_OFFSET(CPed, pLastDamageEntity, 0x940);
VALIDATE_OFFSET(CPed, m_vecAttachOffset, 0x94C);
VALIDATE_OFFSET(CPed, m_pCoverPoint, 0x968);
VALIDATE_OFFSET(CPed, fRemoveRangeMultiplier, 0x978);
VALIDATE_OFFSET(CPed, LastTalkSfx, 0x980);
#pragma GCC diagnostic pop
