#pragma once

#include "../../core/Types.h"
#include "../Collision/ColModel.h" // CColModel, CCollisionData, CColPoint
#include "../Maths/Maths.h"        // CrossProduct, Multiply3x3, Invert
#include "Entity.h"
#include "SurfaceInfos.h" // SurfaceInfos_c, g_surfaceInfos
#include "Timer.h"

// CPhysical — original in Core/Physical.cpp (DWARF decl
// Physical.h:37, size 0x198). All 62 ledger CPhysical symbols
// (0x4E044C..0x4EB2E0) are reimplemented in Physical.cpp from
// the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT yet
// verified on device. Claims are TERAMATI (DWARF/disassembly of
// the locked build) unless marked INFERENSI / BELUM TERBUKTI.
//
// Vtable _ZTV9CPhysical @ 0x82FFB8, 24 slots (address point
// +0x10) TERAMATI from relocations: the 23 CEntity slots with
// ~dtor/Add/Remove/GetBoundRect/ProcessControl/ProcessCollision/
// ProcessShift/TestCollision overridden, plus slot 23
// ProcessEntityCollision (new virtual, not in CEntity). The
// declaration order below reproduces that slot order.
//
// Two further virtual slots are called through derived-class
// vtables but are NOT declared here (names BELUM TERBUKTI):
// slot 50 (vtable+0x190) CVector f(CVector*) on vehicles with
// bUsingSpecialColModel, slot 54 (vtable+0x1B0) float f() in
// the ghost-car path. Physical.cpp calls them through
// function-pointer casts, as the original does.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Collision/Collision.h defines stub CEntity/CVehicle/CPed/
//   CWorld/CModelInfo/SurfaceInfos_c; do not include it here.
//   The minimal declarations below (CWorld, CVehicle, CPed,
//   CObject, CBike, CAudioEngine, Fx_c, ...) carry the original
//   mangled names so the real classes dedupe against them.
// - ModelInfo/ModelInfo.h pulls VehicleModelInfo.h, whose void
//   RwMatrixDestroy conflicts with Maths/Matrix.h (int32).
//   Physical.cpp therefore redeclares CModelInfo minimally
//   (ms_modelInfoPtrs only), like Entity.cpp does.
// - RtQuat below duplicates Animation/RpAnimBlend.h's struct
//   (same layout, w at +0xC); dedupe when that header is safe
//   to include here.
// - tests/collision_stubs.cpp weak-stubs several externals used
//   here (CWorld sectors/scan code, FindPlayerPed/Vehicle,
//   g_surfaceInfos, CrossProduct, CEntity methods); strong
//   definitions in the real TUs / tests win at link time.
//
// Fields of derived classes (CVehicle/CPed/CObject) are reached
// by raw offset in Physical.cpp with the offset noted; their
// names are BELUM TERBUKTI from this binary.

class CPhysical;
class CVehicle;
class CPed;
class CObject;
class CBike;
class CPedIntelligence;
class CRealTimeShadow;
struct RwFrame; // RenderWare

enum eWeaponType : int32; // values 0..58, names BELUM TERBUKTI

// RtQuat (RenderWare, size 0x10): imaginary part then real.
struct RtQuat {
    CVector imag; // 0x00
    float real;   // 0x0C
};
VALIDATE_SIZE(RtQuat, 0x10);

// CPtrNode / CPtrNodeDoubleLink (Core/PtrNode.h in the
// original; layout TERAMATI from use: item/next/previous).
// operator new @ 0x4F28AC, operator delete @ 0x4F2930.
class CPtrNode {
public:
    void* item;      // 0x00
    CPtrNode* next;  // 0x08
};
VALIDATE_SIZE(CPtrNode, 0x10);

class CPtrNodeDoubleLink : public CPtrNode {
public:
    CPtrNodeDoubleLink* m_pPrevious; // 0x10
    static void* operator new(std::size_t size);   // 0x4F28AC
    static void operator delete(void* ptr);         // 0x4F2930
};
VALIDATE_SIZE(CPtrNodeDoubleLink, 0x18);

// CEntryInfoNode / CEntryInfoList (layout TERAMATI from use).
// operator new @ 0x4CFF0C, operator delete @ 0x4CFF90,
// CEntryInfoList::Flush @ 0x4CFFD8.
class CRepeatSector;
class CEntryInfoNode {
public:
    CPtrNodeDoubleLink** m_ppListHead; // 0x00
    CPtrNodeDoubleLink* m_pPtrNode;    // 0x08
    CRepeatSector* m_pSector;          // 0x10
    CEntryInfoNode* m_pPrevious;       // 0x18
    CEntryInfoNode* m_pNext;           // 0x20
    static void* operator new(std::size_t size); // 0x4CFF0C
    static void operator delete(void* ptr);       // 0x4CFF90
};
VALIDATE_SIZE(CEntryInfoNode, 0x28);

class CEntryInfoList {
public:
    CEntryInfoNode* m_pHead; // 0x00
    void Flush();            // 0x4CFFD8
};
VALIDATE_SIZE(CEntryInfoList, 0x8);

// Sector list heads (layout TERAMATI from use).
class CRepeatSector {
public:
    CPtrNodeDoubleLink* m_vehicles; // 0x00
    CPtrNodeDoubleLink* m_peds;     // 0x08
    CPtrNodeDoubleLink* m_objects;  // 0x10
};
VALIDATE_SIZE(CRepeatSector, 0x18);

class CSector {
public:
    CPtrNodeDoubleLink* m_buildings; // 0x00
    CPtrNodeDoubleLink* m_dummies;   // 0x08 (name INFERENSI)
};
VALIDATE_SIZE(CSector, 0x10);

// --- Minimal external declarations (original mangled names) ---

class CCollision {
public:
    static int32 ProcessColModels(const CMatrix& matrixA,
                                  CColModel& colModelA,
                                  const CMatrix& matrixB,
                                  CColModel& colModelB,
                                  CColPoint* colPoints,
                                  CColPoint* colPoints2,
                                  float* depths, bool flip); // 0x39F854
};

class CWorld {
public:
    static CSector ms_aSectors[120 * 120];          // 0xBDCB20
    static CRepeatSector ms_aRepeatSectors[16 * 16]; // 0xC14F20
    static CPtrNodeDoubleLink* ms_listMovingEntityPtrs; // 0xC18340
    static uint16 ms_nCurrentScanCode;              // 0xC18350
    static CColPoint m_aTempColPts[32];             // 0xC18354 (size INFERENSI)
    static uint8 PlayerInFocus;                     // 0xBDCAE8
    static uint8 bNoMoreCollisionTorque;            // 0xBDCAEA
    static uint8 bSecondShift;                      // 0xBDCAF0
    static CVector SnookerTableMin;                 // 0xBDCB14
    static CVector SnookerTableMax;                 // 0xBDCB08
    // Players[PlayerInFocus] + 0x17C is incremented by 2 on a
    // static-object break; stride 0x1D8 TERAMATI, layout not.
    static uint8 Players[];                         // 0xBDC738
    static void Add(CEntity* entity);               // dedupe
    static void Remove(CEntity* entity);            // dedupe
    static void ClearScanCodes();                   // 0x50CE20
};

class CAudioEngine {
public:
    void ReportCollision(CEntity* entityA, CEntity* entityB,
                         uint8 surfaceA, uint8 surfaceB,
                         CVector& position, CVector* normal,
                         float volume, float factor,
                         uint8 a, uint8 b);        // 0x49B358
    void ReportMissionAudioEvent(uint16 event, CObject* object); // 0x49BA8C
};
extern CAudioEngine AudioEngine; // 0xBB65F8

class Fx_c {
public:
    // Padded to the canonical size (Fx/Fx.h VALIDATE_SIZE
    // 0xA8, TERAMATI); extern-only here, defined in
    // Fx.cpp (batch18 stub consistency).
    char m_pad0[0xA8];
    void AddSparks(CVector& position, CVector& direction,
                   float power, int32 count, CVector velocity,
                   uint8 a, float b, float c);      // 0x434614
    void TriggerWaterHydrant(CVector& position);    // 0x436504
};
VALIDATE_SIZE(Fx_c, 0xA8);
extern Fx_c g_fx; // 0xA062A8

class CCarCtrl {
public:
    static void SwitchVehicleToRealPhysics(CVehicle* vehicle); // 0x3B2D18
    static float FindGhostRoadHeight(CVehicle* vehicle);      // 0x3B5C80
};

class CCullZones {
public:
    static bool DoExtraAirResistanceForPlayer(); // dedupe
};

class CGlass {
public:
    static void WindowRespondsToCollision(CEntity* entity,
                                          float impulse,
                                          CVector velocity,
                                          CVector position,
                                          bool a);        // 0x6D14F4
    static void WindowRespondsToSoftCollision(CEntity* entity,
                                              float impulse); // 0x6D1820
};

class CPickups {
public:
    static void CreateSomeMoney(CVector position, int32 amount); // 0x3E8AA8
};

#include "Stats.h" // CStats

class CRealTimeShadowManager {
public:
    void ReturnRealTimeShadow(CRealTimeShadow* shadow); // dedupe
};
extern CRealTimeShadowManager g_realTimeShadowMan; // 0xCEB040

class CTimeCycle {
public:
    static float GetAmbientRed_BeforeBrightness();   // dedupe
    static float GetAmbientGreen_BeforeBrightness(); // dedupe
    static float GetAmbientBlue_BeforeBrightness();  // dedupe
    static uint8 m_CurrentColours[];                 // 0xBD75C8
};

class CGame {
public:
    static int32 currArea; // 0xBC2418
};

#include "Cheat.h" // CCheat

CPed* FindPlayerPed(int32 player);       // 0x4EFAE0
CVehicle* FindPlayerVehicle(int32 player, bool a); // 0x4EFDEC

// RenderWare helpers (original symbols).
void RtQuatConvertFromMatrix(RtQuat* quat,
                             const RwMatrixTag* matrix); // 0x2B6854
RwMatrixTag* RwFrameGetLTM(RwFrame* frame);              // 0x26FE10
CMatrix operator*(const CMatrix& a, const CMatrix& b);   // 0x5382B0

// Model-index globals (int16, -1 in file, filled at runtime).
extern int16 MI_FIRE_HYDRANT;   // 0x886210
extern int16 MI_PARKINGMETER;   // 0x8861EA
extern int16 MI_PARKINGMETER2;  // 0x8861EC
extern int16 MI_BARRIER1;       // 0x886262
extern int16 MI_POOL_CUE_BALL;  // 0x886314

// Tuning globals (.data values TERAMATI).
extern float HIGHSPEED_ELASTICITY_MULT_COPCAR;   // 0x88631C, 2.0
extern float PHYSICAL_SHIFT_SPEED_DAMP;          // 0x886320, 0.707
extern float SOFTCOL_DEPTH_MIN;                  // 0x886324, 0.5
extern float SOFTCOL_DEPTH_MULT;                 // 0x886328, 2.0
extern float SOFTCOL_SPEED_MULT;                 // 0x88632C, 0.95
extern float SOFTCOL_SPEED_MULT2;                // 0x886330, 1.05
extern float SOFTCOL_CARLINE_SPEED_MULT;         // 0x886334, 0.4
extern float DAMPING_LIMIT_IN_FRAME;             // 0x886338, 0.25
extern float DAMPING_LIMIT_OF_SPRING_FORCE;      // 0x88633C, 0.999
extern float PHYSICAL_CAR_FRICTION_MULT;         // 0x886340, 150
extern float PHYSICAL_CARCAR_FRICTION_MULT;      // 0x886344, 1.0
extern float PHYSICAL_CAR_FRICTION_SPEED_LIMSQR; // 0x886348, 0.02
extern float PHYSICAL_CAR_FRICTION_TURN_LIMSQR;  // 0x88634C, 0.01
extern float TEST_ADD_AMBIENT_LIGHT_FRAC;        // 0x886350, 0.5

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
VALIDATE_OFFSET(CPhysical, m_LastCollisionTime, 0x60);
VALIDATE_OFFSET(CPhysical, m_nPhysicalFlags, 0x64);
VALIDATE_OFFSET(CPhysical, m_vecMoveSpeed, 0x68);
VALIDATE_OFFSET(CPhysical, m_vecTurnSpeed, 0x74);
VALIDATE_OFFSET(CPhysical, m_vecMoveFriction, 0x80);
VALIDATE_OFFSET(CPhysical, m_vecTurnFriction, 0x8C);
VALIDATE_OFFSET(CPhysical, m_vecAverageMoveSpeed, 0x98);
VALIDATE_OFFSET(CPhysical, m_vecAverageTurnSpeed, 0xA4);
VALIDATE_OFFSET(CPhysical, m_fMass, 0xB0);
VALIDATE_OFFSET(CPhysical, m_fTurnMass, 0xB4);
VALIDATE_OFFSET(CPhysical, m_fMassMultiplier, 0xB8);
VALIDATE_OFFSET(CPhysical, m_fAirResistance, 0xBC);
VALIDATE_OFFSET(CPhysical, m_fElasticity, 0xC0);
VALIDATE_OFFSET(CPhysical, m_fBuoyancyConstant, 0xC4);
VALIDATE_OFFSET(CPhysical, m_vecCOM, 0xC8);
VALIDATE_OFFSET(CPhysical, m_listEntryInfo, 0xD8);
VALIDATE_OFFSET(CPhysical, m_pMovingListNode, 0xE0);
VALIDATE_OFFSET(CPhysical, m_nNoOfStaticFrames, 0xE8);
VALIDATE_OFFSET(CPhysical, m_nNoOfCollisionRecords, 0xE9);
VALIDATE_OFFSET(CPhysical, m_LastMaterialToHaveBeenStandingOn, 0xEA);
VALIDATE_OFFSET(CPhysical, m_aCollisionRecordPtrs, 0xF0);
VALIDATE_OFFSET(CPhysical, m_fTrueDistanceTravelled, 0x120);
VALIDATE_OFFSET(CPhysical, m_fDamageImpulseMagnitude, 0x124);
VALIDATE_OFFSET(CPhysical, m_pDamageEntity, 0x128);
VALIDATE_OFFSET(CPhysical, m_vecDamageNormal, 0x130);
VALIDATE_OFFSET(CPhysical, m_vecDamagePos, 0x13C);
VALIDATE_OFFSET(CPhysical, m_nDamagedPieceType, 0x148);
VALIDATE_OFFSET(CPhysical, m_pAttachToEntity, 0x150);
VALIDATE_OFFSET(CPhysical, m_vecAttachPosnOffset, 0x158);
VALIDATE_OFFSET(CPhysical, m_vecAttachTiltOffset, 0x164);
VALIDATE_OFFSET(CPhysical, m_AttachQuat, 0x170);
VALIDATE_OFFSET(CPhysical, m_pNOCollisionVehicle, 0x180);
VALIDATE_OFFSET(CPhysical, m_lightingFromCollision, 0x188);
VALIDATE_OFFSET(CPhysical, m_lightingFromPointLights, 0x18C);
VALIDATE_OFFSET(CPhysical, m_pRealTimeShadow, 0x190);
#pragma GCC diagnostic pop

// Derived-class methods reached from Physical.cpp. The classes
// themselves are not declared with layouts here.
class CPed : public CPhysical {
public:
    bool IsPlayer() const; // 0x595400
    void KillPedWithCar(CVehicle* vehicle, float impulse,
                        bool a); // 0x5A6194
};

class CObject : public CPhysical {
public:
    void ObjectDamage(float impulse, CVector* position,
                      CVector* normal, CEntity* attacker,
                      eWeaponType weapon); // 0x53CF40
};

class CVehicle : public CPhysical {
public:
    static float m_fAirResistanceMult; // 2.5 in .data
};

class CBike : public CVehicle {
public:
    void CalculateLeanMatrix(); // 0x686C20
};

class CPedIntelligence {
public:
    void* GetTaskClimb() const; // dedupe; task byte +0x16 read
};

