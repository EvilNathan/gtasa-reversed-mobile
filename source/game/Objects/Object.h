#pragma once

#include "../../core/Types.h"
#include "../Core/Entity.h"
#include "../ModelInfo/BaseModelInfo.h" // CBaseModelInfo, CColModel

// CObject — original in Objects/Object.cpp (DWARF decl
// Objects/Object.h:93, size 0x1F8). All 53 unique ledger CObject
// symbols (58 rows incl. C1/C2, D1/D2 aliases) are reimplemented in
// Object.cpp from the arm64 disassembly of the locked target build
// (garage door 0x3DA994, lighting 0x4F59D4/0x4F5ADC, main body
// 0x53B828..0x53F478, save/load 0x5771E4/0x577274). Status:
// reversed, NOT yet verified on device.
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from here; dedupe
// when integrating):
// - CPhysical below is a MINIMAL layout-exact stand-in: the real
//   Entities/Physical.h is being written by another worker and did
//   not exist yet. Delete this definition and include that header
//   when it lands; member offsets/vtable slots are DWARF-exact so
//   Object.cpp should not need changes beyond the include.
// - CDummyObject / CPtrNodeDoubleLink / CObjectInfo / CFire are
//   likewise minimal stand-ins for classes not yet reversed.
// - Externals whose class names collide with placeholders in other
//   repo headers (CWorld, CPools, CGarages, CRopes, ...) are reached
//   from Object.cpp through asm-label free functions/variables
//   carrying the original mangled names.

using Bool8 = uint8; // DWARF Bool8; same ABI/mangling as uint8

// eWeaponType (Weapons/WeaponType.h in the original). Only the
// numeric values matter here; enumerator names are BELUM TERBUKTI
// from this batch, so no names are invented.
enum eWeaponType : int32;

class CObject;
class CDummyObject;
class CFire; // Objects/Fire.h, not yet reversed
struct RwTexture; // RenderWare, incomplete here
struct RtQuat { float x, y, z, w; }; // size 0x10, DWARF

VALIDATE_SIZE(RtQuat, 0x10);

// CPtrNodeDoubleLink (Core/PtrNode.h in the original, size 0x18):
// intrusive doubly-linked node; item is a CEntity* in the original
// template instantiation used by the control-code list.
class CPtrNodeDoubleLink {
public:
    void* m_pItem;                  // 0x00
    CPtrNodeDoubleLink* m_pNext;    // 0x08
    CPtrNodeDoubleLink* m_pPrev;    // 0x10

    static void* operator new(std::size_t size) throw();   // 0x4F28AC, external
    static void operator delete(void* ptr);        // 0x4F2930, external
};

VALIDATE_SIZE(CPtrNodeDoubleLink, 0x18);
VALIDATE_OFFSET(CPtrNodeDoubleLink, m_pItem, 0x0);
VALIDATE_OFFSET(CPtrNodeDoubleLink, m_pNext, 0x8);
VALIDATE_OFFSET(CPtrNodeDoubleLink, m_pPrev, 0x10);

// CEntryInfoList (size 0x08, DWARF): layout internal BELUM
// TERBUKTI; only its size matters for CPhysical.
struct CEntryInfoList {
    void* m_pHead;
};

VALIDATE_SIZE(CEntryInfoList, 0x8);

// CRealTimeShadow: opaque pointer only.
class CRealTimeShadow;

// CPhysicalFlags (Physical.h, size 0x04): 32 bool bitfields, bit
// order TERAMATI from DWARF bit_offset (bit = 31 - bit_offset).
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

VALIDATE_SIZE(CPhysicalFlags, 0x4);

// CPhysical — MINIMAL stand-in (see header note), size 0x198,
// DWARF decl Core/Physical.h. First member sits in CEntity's tail
// padding at 0x5C (TERAMATI).
class CPhysical : public CEntity {
public:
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
    // 0x128 is 8-aligned already via the float pair above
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

    CPhysical();            // 0x4E044C, external (Physical batch)
    ~CPhysical() override;  // D1/D2 0x4E051C, external

    // Virtual overrides keeping CObject's vtable slots exact
    // (DWARF vtable_elem_location); definitions external.
    void Add() override;                       // slot 2
    void Remove() override;                    // slot 4
    CRect GetBoundRect() const override;       // slot 10
    void ProcessControl() override;            // slot 11, 0x4E2494
    void ProcessCollision() override;          // slot 12
    void ProcessShift() override;              // slot 13
    bool TestCollision(bool applySpeed) override; // slot 14

    // Non-virtual externals used by CObject (Physical batch).
    void ApplyMoveForce(CVector force);                 // 0x4E0DE0
    void ApplyTurnForce(CVector force, CVector point);  // 0x4E0E28
    CVector GetSpeed(CVector point);                    // 0x4E1038
    float GetLightingFromCol(bool) const;               // 0x4EB144
    bool CanPhysicalBeDamaged(eWeaponType weapon, uint8*); // 0x4EB2E0
    void AddToMovingList();                             // 0x4E0BBC
    void RemoveFromMovingList();                        // 0x4E0C18
    void AttachEntityToEntity(CEntity* entity, CVector* pos,
                              RtQuat* quat);            // 0x4EAB18
};

VALIDATE_SIZE(CPhysical, 0x198);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CPhysical, m_fPrevDistFromCam, 0x5C);
VALIDATE_OFFSET(CPhysical, m_nPhysicalFlags, 0x64);
VALIDATE_OFFSET(CPhysical, m_vecMoveSpeed, 0x68);
VALIDATE_OFFSET(CPhysical, m_vecCOM, 0xC8);
VALIDATE_OFFSET(CPhysical, m_listEntryInfo, 0xD8);
VALIDATE_OFFSET(CPhysical, m_nNoOfStaticFrames, 0xE8);
VALIDATE_OFFSET(CPhysical, m_aCollisionRecordPtrs, 0xF0);
VALIDATE_OFFSET(CPhysical, m_pDamageEntity, 0x128);
VALIDATE_OFFSET(CPhysical, m_pAttachToEntity, 0x150);
VALIDATE_OFFSET(CPhysical, m_AttachQuat, 0x170);
VALIDATE_OFFSET(CPhysical, m_pNOCollisionVehicle, 0x180);
VALIDATE_OFFSET(CPhysical, m_lightingFromCollision, 0x188);
VALIDATE_OFFSET(CPhysical, m_pRealTimeShadow, 0x190);
#pragma GCC diagnostic pop

// CDummyObject — MINIMAL stand-in: layout beyond CEntity is BELUM
// TERBUKTI; CObject only touches the CEntity part (model index,
// RwObject, matrix, flags, ipl/area codes — TERAMATI).
class CDummyObject : public CEntity {
public:
    CDummyObject();           // external (Dummy batch)
    ~CDummyObject() override; // external
};

// CObjectFlags (Object.h, size 0x04): bit order TERAMATI from
// DWARF; bits 26..31 unnamed there.
struct CObjectFlags {
    uint32 bIsPickUp : 1;                    // bit 0
    uint32 bNoPickUpEffects : 1;             // bit 1
    uint32 bPickUpCostsMoney : 1;            // bit 2
    uint32 bPickUpOutOfStock : 1;            // bit 3
    uint32 bGlassShattered : 1;              // bit 4
    uint32 bGlassBrokenAltogether : 1;       // bit 5
    uint32 bHasExploded : 1;                 // bit 6
    uint32 bParentIsACar : 1;                // bit 7
    uint32 bLampPostCollision : 1;           // bit 8
    uint32 bCanBeTargettedByPlayer : 1;      // bit 9
    uint32 bHasBeenShattered : 1;            // bit 10
    uint32 bTrainNearby : 1;                 // bit 11
    uint32 bHasBeenPhotographed : 1;         // bit 12
    uint32 bIsStealable : 1;                 // bit 13
    uint32 bWasDoorLocked : 1;               // bit 14
    uint32 bDoorOpenedEnough : 1;            // bit 15
    uint32 bReferencedCollision : 1;          // bit 16
    uint32 bScaled : 1;                      // bit 17
    uint32 bWinchCanPickMeUp : 1;            // bit 18
    uint32 bLandedOnMovingCol : 1;           // bit 19
    uint32 ScriptBrainStatus : 2;            // bits 20..21
    uint32 bFadeOut : 1;                     // bit 22
    uint32 bCalculateLighting : 1;           // bit 23
    uint32 bEnableDisabledAttractors : 1;    // bit 24
    uint32 bDoPreRenderButDontRender : 1;    // bit 25
    uint32 unnamed : 6;                      // bits 26..31
};

VALIDATE_SIZE(CObjectFlags, 0x4);

// Script-brain status values: name order TERAMATI from DWARF enum,
// numeric values INFERENSI (declaration order 0..3).
enum eObjectScriptBrainStatus : uint32 {
    OBJECT_DOESNT_USE_SCRIPT_BRAIN = 0,
    OBJECT_SCRIPT_BRAIN_NOT_LOADED = 1,
    OBJECT_WAITING_FOR_SCRIPT_BRAIN_TO_LOAD = 2,
    OBJECT_RUNNING_SCRIPT_BRAIN = 3,
};

// CObjectInfo — PARTIAL layout, offsets TERAMATI from ObjectDamage/
// ProcessControl/Explode, field names INFERENSI. Total size BELUM
// TERBUKTI (not claimed); the default instance is
// CObjectData::ms_aObjectInfo @ 0xC32F18.
struct FxSystemBP_c; // Fx/FxSystemBP.h, opaque here
struct CObjectInfo {
    uint8 pad00[0x14];          // 0x00
    float field14;              // 0x14, >0 gate in SpecialEntityPreCollisionStuff
    float fDamageMultiplier;    // 0x18
    uint8 field1C;              // 0x1C
    uint8 field1D;              // 0x1D, collision-steps class (1/2/4/5)
    uint8 pad1E;                // 0x1E
    uint8 bExplodes;            // 0x1F
    uint8 nFxType;              // 0x20, 0 none, 1/2/3 gated in ObjectDamage
    uint8 pad21[3];             // 0x21
    CVector vecFxOffset;        // 0x24, x < -500 = sentinel (damage-point FX)
    FxSystemBP_c* pFxSystemBP;  // 0x30
    float fBreakThreshold;      // 0x38
    CVector vecBreak;           // 0x3C, RwV3d arg to BreakManager_c::Add
    float fBreakArg;            // 0x48
};

VALIDATE_OFFSET(CObjectInfo, field14, 0x14);
VALIDATE_OFFSET(CObjectInfo, fDamageMultiplier, 0x18);
VALIDATE_OFFSET(CObjectInfo, field1D, 0x1D);
VALIDATE_OFFSET(CObjectInfo, bExplodes, 0x1F);
VALIDATE_OFFSET(CObjectInfo, nFxType, 0x20);
VALIDATE_OFFSET(CObjectInfo, vecFxOffset, 0x24);
VALIDATE_OFFSET(CObjectInfo, pFxSystemBP, 0x30);
VALIDATE_OFFSET(CObjectInfo, fBreakThreshold, 0x38);
VALIDATE_OFFSET(CObjectInfo, vecBreak, 0x3C);
VALIDATE_OFFSET(CObjectInfo, fBreakArg, 0x48);

class CObject : public CPhysical {
public:
    CPtrNodeDoubleLink* m_pControlListNode; // 0x198
    uint8 ObjectCreatedBy;                  // 0x1A0
    uint8 ObjectMessage;                    // 0x1A1
    uint16 ObjectMessageAmount;             // 0x1A2
    CObjectFlags m_nObjectFlags;            // 0x1A4
    uint8 m_nCollisionDamageEffect;         // 0x1A8
    uint8 m_nStoredCollisionDamageEffect;   // 0x1A9
    uint8 KeepieUppyCounter;                // 0x1AA
    int8 m_Garage;                          // 0x1AB
    int8 LastDamagedWeaponType;             // 0x1AC
    uint8 m_storedCollisionLighting;        // 0x1AD
    int16 m_nParentModelIndex;              // 0x1AE
    uint8 m_colour1;                        // 0x1B0
    uint8 m_colour2;                        // 0x1B1
    uint8 m_colour3;                        // 0x1B2
    uint8 m_colour4;                        // 0x1B3
    uint32 m_nEndOfLifeTime;                // 0x1B4
    float m_fHealth;                        // 0x1B8
    float m_fOriginalAngle;                 // 0x1BC
    float m_fScale;                         // 0x1C0
    // Quirk TERAMATI: both pointers are only 4-byte aligned in the
    // original layout; packed keeps the exact offsets. Access the
    // members directly, never take their address.
    CObjectInfo* m_pObjectInfo __attribute__((packed)); // 0x1C4
    CFire* m_pFire __attribute__((packed));             // 0x1CC
    int16 StreamedScriptBrainToLoad;        // 0x1D4
    // 0x1D6..0x1D7 padding
    const char* m_remapTxdName;             // 0x1D8
    RwTexture* m_pRemapTexture;             // 0x1E0
    CDummyObject* m_pRelatedDummy;          // 0x1E8
    int32 m_burnTimer;                      // 0x1F0
    float m_burnMult;                       // 0x1F4

    static uint16 nNoTempObjects;           // 0xC32714
    static int16 nBodyCastHealth;           // address BELUM TERBUKTI here
    static float fDistToNearestTree;        // address BELUM TERBUKTI here
    static bool bArea51SamSiteDisabled;     // 0xC32716
    static bool bAircraftCarrierSamSiteDisabled; // 0x889E54

    CObject();                              // C1/C2 0x53B828
    CObject(int32 modelIndex, bool createRwObject); // C1/C2 0x53BC64
    CObject(CDummyObject* dummy);           // C1/C2 0x53BCC4
    ~CObject() override;                    // D1/D2 0x53BDA0, D0 0x53C014

    // Pool allocation: stride is 0x220, NOT sizeof(CObject)
    // (quirk TERAMATI). Size argument is ignored.
    static void* operator new(std::size_t size) throw();            // 0x53C0C0
    static void* operator new(std::size_t size, int32 handle) throw(); // 0x53C144
    static void operator delete(void* ptr);                 // 0x53C078

    void Init();                            // 0x53B868

    static CObject* Create(int32 modelIndex, bool createRwObject); // 0x53C19C
    static CObject* Create(CDummyObject* dummy);                   // 0x53C4E4
    static int32 TryToFreeUpTempObjects(int32 count);              // 0x53C3F8
    static void DeleteAllTempObjects();                            // 0x53EF7C
    static void DeleteAllMissionObjects();                         // 0x53F014
    static void DeleteAllTempObjectsInArea(CVector pos, float radius); // 0x53F0B0

    void AddToControlCodeList();            // 0x53C700
    void RemoveFromControlCodeList();       // 0x53BF98
    void ProcessControlLogic();             // 0x53D434
    void ProcessGarageDoorBehaviour();      // 0x3DA994
    void ProcessSamSiteBehaviour();         // 0x53D640
    void ProcessTrainCrossingBehaviour();   // 0x53D998
    void SetMatrixForTrainCrossing(CMatrix* matrix, float angle); // 0x53E91C

    Bool8 CanBeDeleted();                   // 0x53C750
    void SetRelatedDummy(CDummyObject* dummy); // 0x53C77C
    void ObjectDamage(float damage, CVector* pos, CVector* normal,
                      CEntity* attacker, eWeaponType weapon); // 0x53CF40
    void ObjectFireDamage(float damage, CEntity* attacker);   // 0x53EC34
    void LockDoor();                        // 0x53D418
    void ResetDoorAngle();                  // 0x53F3F0
    Bool8 TryToExplode();                   // 0x53E9DC
    void Explode();                         // 0x53EA24
    void DoBurnEffect();                    // 0x53DC2C
    void GetLightingFromCollisionBelow();   // 0x53DDD4
    void SetObjectTargettable(uint8 targettable); // 0x53EE90
    Bool8 CanBeTargetted();                 // 0x53EEA4
    void RefModelInfo(int32 modelIndex);    // 0x53EEB0
    void SetRemapTexture(RwTexture* texture, const char* txdName); // 0x53EEC4
    float GetRopeHeight();                  // 0x53F1A4
    void SetRopeHeight(float height);       // 0x53F1CC
    CPhysical* GetObjectCarriedWithRope();  // 0x53F200
    void ReleaseObjectCarriedWithRope();    // 0x53F228
    void GrabObjectToCarryWithRope(CPhysical* physical); // 0x53F24C
    Bool8 CanBeUsedToTakeCoverBehind();     // 0x53F308
    bool Save();                            // 0x5771E4
    bool Load();                            // 0x577274

    // Virtual overrides (slots TERAMATI from DWARF).
    void SetIsStatic(bool isStatic) override;        // slot 5, 0x53E8A8
    void CreateRwObject() override;                  // slot 8, 0x53C74C
    void ProcessControl() override;                 // slot 11, 0x53C790
    void Teleport(CVector pos, uint8 resetRotation) override; // slot 15, 0x53EEDC
    void SpecialEntityPreCollisionStuff(
        CPhysical* physical, bool applySpeed, bool& collided,
        bool& state1, bool& state2, bool& state3) override; // slot 16, 0x53E18C
    uint8 SpecialEntityCalcCollisionSteps(
        bool& isInWater, bool& isInWater2) override; // slot 17, 0x53E4DC
    void PreRender() override;                       // slot 18, 0x53DE48
    void Render() override;                          // slot 19, 0x53E0F0
    bool SetupLighting() override;                   // slot 20, 0x4F59D4
    void RemoveLighting(bool reset) override;        // slot 21, 0x4F5ADC
};

VALIDATE_SIZE(CObject, 0x1F8);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CObject, m_pControlListNode, 0x198);
VALIDATE_OFFSET(CObject, ObjectCreatedBy, 0x1A0);
VALIDATE_OFFSET(CObject, m_nObjectFlags, 0x1A4);
VALIDATE_OFFSET(CObject, m_nCollisionDamageEffect, 0x1A8);
VALIDATE_OFFSET(CObject, m_Garage, 0x1AB);
VALIDATE_OFFSET(CObject, m_nParentModelIndex, 0x1AE);
VALIDATE_OFFSET(CObject, m_fHealth, 0x1B8);
VALIDATE_OFFSET(CObject, m_fScale, 0x1C0);
VALIDATE_OFFSET(CObject, m_pObjectInfo, 0x1C4);
VALIDATE_OFFSET(CObject, m_pFire, 0x1CC);
VALIDATE_OFFSET(CObject, StreamedScriptBrainToLoad, 0x1D4);
VALIDATE_OFFSET(CObject, m_remapTxdName, 0x1D8);
VALIDATE_OFFSET(CObject, m_pRemapTexture, 0x1E0);
VALIDATE_OFFSET(CObject, m_pRelatedDummy, 0x1E8);
VALIDATE_OFFSET(CObject, m_burnTimer, 0x1F0);
VALIDATE_OFFSET(CObject, m_burnMult, 0x1F4);
#pragma GCC diagnostic pop
