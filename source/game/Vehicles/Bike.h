#pragma once

#include "../../core/Types.h"
#include "../Animation/AnimBlendAssociation.h" // CAnimBlendAssociation
#include "../Animation/AnimManager.h"          // CAnimManager, AssocGroupId
#include "../Collision/ColModel.h"             // CColModel, CColPoint
#include "../Core/Cheat.h"                     // CCheat::m_aCheatsActive
#include "../Core/Entity.h"                    // CEntity
#include "../Core/General.h"                   // CGeneral
#include "../Core/Pad.h"                       // CPad
#include "../Core/Stats.h"                     // CStats
#include "../Core/SurfaceInfos.h"              // SurfaceInfos_c, g_surfaceInfos
#include "../Core/Timer.h"                     // CTimer
#include "../Maths/Maths.h"                    // CrossProduct, Multiply3x3
#include "../Maths/Quaternion.h"               // CQuaternion, RwMatrixTag
#include "../ModelInfo/ClumpModelInfo.h"       // CClumpModelInfo, RwFrame
#include "../ModelInfo/VehicleModelInfo.h"     // CVehicleModelInfo
#include "CarCtrl.h"                           // CCarCtrl
#include "Vehicle.h"                           // CVehicle, CPhysical stand-in

// CBike — original in Vehicles/Bike.cpp (DWARF decl Bike.h:26,
// size 0xA18). All 58 ledger CBike rows (55 unique addresses;
// C1/C2 ctor and D1/D2 dtor share bodies) are reimplemented in
// Bike.cpp from the arm64 disassembly + DWARF of the locked
// target build (libGTASA.so SHA-256 12527bfd...); gta-reversed
// PC was used as logic/name reference only, every function
// cross-checked against its mobile call list, constants and
// member offsets. Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (DWARF/disassembly of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI in Bike.cpp.
//
// Vtable _ZTV5CBike @ 0x83BE30, address point +0x10, 68 slots
// TERAMATI from relocations: slots 0..66 are the CVehicle
// slots (see Vehicle.h; SetModelIndex, ProcessControl,
// Teleport, PreRender, Render, ProcessEntityCollision and the
// vehicle virtuals overridden here), then one new virtual
// 67 ProcessAI. ResetSuspension is NOT virtual here (unlike
// CAutomobile slot 68). DamageKnockOffRider and
// ProcessRiderAnims are static (DWARF: no this parameter).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Automobile.h carries a placeholder CBike (non-static void
//   DamageKnockOffRider — wrong, the real one is static bool)
//   plus its own CPed/CPlayerPed/CWorld/Fx stand-ins; this
//   header carries the same-named stand-ins below, so the two
//   headers cannot be included together yet.
// - Vehicle.h carries the CPhysical stand-in (see its header
//   note); Core/Physical.h and Peds/Ped.h define their own
//   CPhysical/CPed and cannot be included next to this header.
//   CPed/CPlayerPed below are layout-sized stand-ins (fields
//   reached by offset in Bike.cpp, noted there).
// - tBikeHandlingData / eBikeNodes below are DWARF-layout
//   definitions for types whose owning headers (handlingMgr.h
//   / Bike.h enums) are not reversed yet; move/dedupe when
//   those land. eBikeNodes values are INFERENSI from
//   gta-reversed PC + node use sites in the disassembly.
// - The minimal external declarations below (CWorld, Fx_c,
//   events, ...) carry the original mangled names so the real
//   classes dedupe against them.
// - DWARF Bool8/bool8 return/parameter types are spelled
//   bool/uint8 here (same ABI, return type is not mangled;
//   uint8 matches the mangled 'h').
// - CRideAnimData (Vehicle.h) has no ctor/dtor declared; the
//   originals (0x6A5088/0x6A5098, in Vehicle.cpp) are called
//   through asm-label helpers in Bike.cpp.

class CEvent;
class CTask;
struct RwRGBA;

// eBikeNodes (Bike.h, values INFERENSI, see note above).
enum eBikeNodes : int32 {
    BIKE_NODE_NONE = 0,
    BIKE_CHASSIS = 1,
    BIKE_FORKS_FRONT = 2,
    BIKE_FORKS_REAR = 3,
    BIKE_WHEEL_FRONT = 4,
    BIKE_WHEEL_REAR = 5,
    BIKE_MUDGUARD = 6,
    BIKE_HANDLEBARS = 7,
    BIKE_MISC_A = 8,
    BIKE_MISC_B = 9,
    BIKE_NUM_NODES = 10,
};

// tBikeHandlingData (Vehicles/handlingMgr.h:533, size 0x40,
// DWARF layout TERAMATI).
struct tBikeHandlingData {
    int32 nVehicleID;        // 0x00 (tVehicleType)
    float fLeanFwdCOMMult;   // 0x04
    float fLeanFwdForceMult; // 0x08
    float fLeanBakCOMMult;   // 0x0C
    float fLeanBakForceMult; // 0x10
    float fMaxBankAngle;     // 0x14
    float fFullAnimAngle;    // 0x18
    float fDesLeanReturnFrac; // 0x1C
    float fSpeedSteerFrac;   // 0x20
    float fSlippySpeedSteerMult; // 0x24
    float fNoRiderCOMz;      // 0x28
    float fWheelieBalancePoint;  // 0x2C
    float fStoppieBalancePoint;  // 0x30
    float fWheelieSteerMult; // 0x34
    float fRearBalanceMult;  // 0x38
    float fFrontBalanceMult; // 0x3C
};
VALIDATE_SIZE(tBikeHandlingData, 0x40);
VALIDATE_OFFSET(tBikeHandlingData, fLeanFwdCOMMult, 0x4);
VALIDATE_OFFSET(tBikeHandlingData, fMaxBankAngle, 0x14);
VALIDATE_OFFSET(tBikeHandlingData, fNoRiderCOMz, 0x28);
VALIDATE_OFFSET(tBikeHandlingData, fFrontBalanceMult, 0x3C);

// --- Minimal external declarations (original mangled names) ---

// CPed stand-in: layout-sized (DWARF size 0x988) until
// Peds/Ped.h dedupes; fields Bike.cpp touches are read by
// offset there. Only methods called here are declared.
class CPed : public CPhysical {
public:
    uint8 m_padPed[0x988 - 0x198];

    bool IsPlayer() const;
    void Say(uint16 phrase, uint32 a, float volume, uint8 b,
             uint8 c, uint8 d);
    float GetBikeRidingSkill();
    int8 GetLocalDirection(const CVector2D& dir);
};
VALIDATE_SIZE(CPed, 0x988);

class CPlayerPed : public CPed {
public:
    void HandlePlayerBreath(bool a, float b);
    void ResetPlayerBreath();
    void SetWantedLevelNoDrop(int32 level);
    void KeepAreaAroundPlayerClear();
};

class CWorld {
public:
    static uint8 PlayerInFocus;
    static uint8 bForceProcessControl;
    static CColPoint m_aTempColPts[32];
    static CEntity* pIgnoreEntity;

    static void Add(CEntity* entity);
    static void Remove(CEntity* entity);
    static bool ProcessVerticalLine(const CVector& start, float endZ,
        CColPoint& colPoint, CEntity*& entity, bool buildings,
        bool vehicles, bool peds, bool objects, bool dummies,
        bool doCameraIgnoreCheck, CStoredCollPoly* poly);
    static bool ProcessLineOfSight(const CVector& start,
        const CVector& end, CColPoint& colPoint, CEntity*& entity,
        bool buildings, bool vehicles, bool peds, bool objects,
        bool dummies, bool seeThrough, bool cameraIgnore,
        bool shootThrough);
};

CPed* FindPlayerPed(int32 player);
CVehicle* FindPlayerVehicle(int32 player, bool a);

class CModelInfo {
public:
    static CBaseModelInfo* ms_modelInfoPtrs[20000];
};

class CCollision {
public:
    static int32 ProcessColModels(const CMatrix& matrixA,
        CColModel& colModelA, const CMatrix& matrixB,
        CColModel& colModelB, CColPoint* colPoints,
        CColPoint* colPoints2, float* depths, bool flip);
};

class CEventGroup {
public:
    bool Add(CEvent& event, bool a);
};
CEventGroup* GetEventGlobalGroup();

class CTaskManager {
public:
    CTask* GetActiveTask() const;
};

class cBuoyancy {
public:
    bool ProcessBuoyancy(CPhysical* physical, float a,
                         CVector* pos, CVector* force);
};
extern cBuoyancy mod_Buoyancy; // 0xCA6760

class cHandlingDataMgr {
public:
    // Padded to the canonical size (HandlingDataMgr.h
    // VALIDATE_SIZE 0xC624, TERAMATI): Bike.cpp overlays
    // m_aHandlingData at +0x14 + id * 0xE0. Extern-only here;
    // no definition TU in source/.
    char m_pad0[0xC624];
    tFlyingHandlingData* GetFlyingPointer(uint8 id);
};
VALIDATE_SIZE(cHandlingDataMgr, 0xC624);
extern cHandlingDataMgr mod_HandlingManager; // 0xCA6844

class CGameLogic {
public:
    static int32 SkipState;
};

class CTimeCycle {
public:
    static uint8 m_CurrentColours[];
};

// CCamera + TheCamera come from ModelInfo/BaseModelInfo.h
// (partial stand-in, LODDistMultiplier only); CamShake is
// declared with an asm label in Bike.cpp, other fields are
// accessed by offset.

enum eExplosionType : int32;
class CExplosion {
public:
    static void AddExplosion(CEntity* creator, CEntity* victim,
        eExplosionType type, CVector pos, uint32 time, uint8 a,
        float b, uint8 c);
};

class CCoronas {
public:
    static void RegisterCorona(unsigned long long id, // 0x6C7174 (y)
        CEntity* entity, uint8 r,
        uint8 g, uint8 b, uint8 a, const CVector& pos, float radius,
        float range, uint8 c, uint8 d, uint8 e, uint8 f, uint8 g2,
        float h, bool i, float j, bool k, float l, bool m, bool n);
};

class CPointLights {
public:
    static void AddLight(uint8 type, CVector pos, CVector dir,
                         float radius, float r, float g, float b,
                         uint8 a, bool b2, CEntity* entity);
};

enum VEH_SHD_TYPE : int32;
class CShadows {
public:
    static void StoreShadowForVehicle(CVehicle* vehicle,
                                      VEH_SHD_TYPE type); // 0x6DDE2C
};

class CDarkel {
public:
    static void RegisterCarBlownUpByPlayer(CVehicle* vehicle,
                                           int32 a);
};

class CCullZones {
public:
    static bool CamStairsForPlayer();
    static bool FindZoneWithStairsAttributeForPlayer();
    static bool DoExtraAirResistanceForPlayer();
};

class CCarAI {
public:
    static void UpdateCarAI(CVehicle* vehicle);
};

class CVehicleRecording {
public:
    static uint8 bUseCarAI;
};

// FxSystem_c / FxManager_c: only the methods Bike.cpp calls.
// FxSystem_c is forward-declared in Vehicle.h; defining it
// here (methods only, no layout) dedupes with Automobile.h.
struct FxSystem_c {
    void Kill();
    void Play();
};
class FxManager_c {
public:
    FxSystem_c* CreateFxSystem(char* name, RwV3d* pos,
                               RwMatrixTag* matrix, uint8 a);
};
extern FxManager_c g_fxMan; // 0xA06380

// CPedIK axis globals (FixHandsToBars): CVector .data values.
class CPedIK {
public:
    static CVector XaxisIK; // 0x88C22C
    static CVector YaxisIK; // 0x88C238
};

// Model-index / tuning globals (.data, values TERAMATI where
// read; see Bike.cpp notes).
extern int16 MI_BASKETBALL;            // 0x886312
extern float fBikeBurstForceMult;      // 0x88CF50
extern float fBikeBurstFallSpeed;      // 0x88CF54
extern float fBikeBurstFallSpeedPlayer; // 0x88CF58
extern CVector vecTestResistance;      // 0xCA20F0
extern CVector vecBmxHandleBarPos;     // 0xCA2698
extern CVector vecMtbHandleBarPos;     // 0xCA26A4
extern CVector vecChopperHandleBarPos; // 0xCA26B0
extern CVector vecTweakHandleBarPos2;  // 0xCA26C8

// RenderWare helpers (original symbols).
enum RwRenderState : int32;
int32 RwRenderStateSet(RwRenderState state, void* value);
int32 RwRenderStateGet(RwRenderState state, void* value);
struct RpHAnimHierarchy;
int32 RpHAnimIDGetIndex(RpHAnimHierarchy* hierarchy, int32 id);
RwMatrixTag* RpHAnimHierarchyGetMatrixArray(
    RpHAnimHierarchy* hierarchy);
RpHAnimHierarchy* GetAnimHierarchyFromSkinClump(RpClump* clump);
void TestMatrix(RwMatrixTag* matrix);
RtQuat* RtQuatRotate(RtQuat* quat, const RwV3d* axis, float angle,
                     RwOpCombineType combine);

class CBike : public CVehicle {
public:
    // CBikeFlags (size 0x01, DWARF): 8 bool bitfields, bit
    // order TERAMATI (first flag = bit 0).
    struct CBikeFlags {
        uint8 bShouldNotChangeColour : 1; // bit 0
        uint8 bPanelsAreThougher : 1;     // bit 1
        uint8 bWaterTight : 1;            // bit 2
        uint8 bGettingPickedUp : 1;       // bit 3
        uint8 bOnSideStand : 1;           // bit 4
        uint8 bPlayerBoost : 1;           // bit 5
        uint8 bEngineOnFire : 1;          // bit 6
        uint8 bWheelieForCamera : 1;      // bit 7
    };

    RwFrame* m_aBikeNodes[10];   // 0x758
    bool m_bLeanMatrix;          // 0x7A8 (lean matrix calculated)
    // 0x7A9..0x7AF padding
    CMatrix m_LeanMatrix;        // 0x7B0
    CBikeFlags m_nBikeFlags;     // 0x800
    // 0x801..0x803 padding
    CVector m_vecAveGroundNormal;    // 0x804
    CVector m_vecGroundRight;        // 0x810
    CVector m_vecOldSpeedForPlayback; // 0x81C
    tBikeHandlingData* pBikeHandling; // 0x828
    CRideAnimData RideAnimData;       // 0x830
    uint8 m_nWheelStatus[2];          // 0x84C
    // 0x84E..0x84F padding
    CColPoint m_aWheelColPoints[4];   // 0x850
    float m_aWheelRatios[4];          // 0x900
    float m_aRatioHistory[4];         // 0x910
    float m_aWheelCounts[4];          // 0x920
    float fBrakeCount;                // 0x930
    eSkidmarkType aWheelSkidmarkType[2]; // 0x934
    bool bWheelBloody[2];             // 0x93C
    bool bMoreSkidMarks[2];           // 0x93E
    float m_aWheelPitchAngles[2];     // 0x940
    float m_aWheelAngularVelocity[2];  // 0x948
    float m_aWheelSuspensionHeights[2]; // 0x950
    float m_aWheelOrigHeights[2];     // 0x958
    float m_fSuspensionLength[4];     // 0x960
    float m_fLineLength[4];           // 0x970
    float m_fHeightAboveRoad;         // 0x980
    float m_fExtraTractionMult;       // 0x984
    float m_fSwingArmLength;          // 0x988
    float m_fForkYOffset;             // 0x98C
    float m_fForkZOffset;             // 0x990
    float m_fSteerAngleTan;           // 0x994
    uint16 nBrakesOn;                 // 0x998
    // 0x99A..0x99B padding
    float m_fTyreTemp;                // 0x99C
    float m_fBrakingSlide;            // 0x9A0
    uint8 m_nFixLeftHand;             // 0x9A4
    uint8 m_nFixRightHand;            // 0x9A5
    uint8 m_nTestPedCollision;        // 0x9A6
    // 0x9A7 padding
    float fPrevSpeed;                 // 0x9A8
    float m_BlowUpTimer;              // 0x9AC
    CPhysical* m_aGroundPhysicalPtrs[4]; // 0x9B0
    CVector m_aGroundOffsets[4];      // 0x9D0
    CEntity* pEntityThatSetUsOnFire;  // 0xA00
    uint8 nNoOfContactWheels;         // 0xA08
    uint8 m_nDriveWheelsOnGround;     // 0xA09
    uint8 m_nDriveWheelsOnGroundLastFrame; // 0xA0A
    // 0xA0B padding
    float m_fGasPedalAudioRevs;       // 0xA0C
    tWheelState m_aWheelState[2];     // 0xA10

    CBike(int32 modelIndex, uint8 createdBy); // C1/C2 0x681404
    ~CBike() override; // D1/D2 0x68173C, D0 0x681784+delete

    // Virtual overrides (CEntity/CPhysical/CVehicle slots).
    void SetModelIndex(uint32 index) override;   // 0x6817D4
    void ProcessControl() override;              // 0x682BC8
    void Teleport(CVector pos, uint8 resetRotation) override; // 0x685FC8
    void PreRender() override;                   // 0x6860C8
    void Render() override;                      // 0x686D28
    int32 ProcessEntityCollision(CEntity* entity,
                                 CColPoint* colPoints) override; // 0x686DAC
    void ProcessControlCollisionCheck(bool applySpeed) override; // 0x685EC8
    void ProcessControlInputs(uint8 player) override; // 0x687214
    void GetComponentWorldPosition(int32 component,
                                   CVector& pos) override; // 0x681CF4
    bool IsComponentPresent(int32 component) const override; // 0x681D30
    void ProcessOpenDoor(CPed* ped, uint32 component,
                         uint32 animGroup, uint32 animId,
                         float time) override;   // 0x68A748, empty
    bool IsDoorReady(eDoors door) const override;      // 0x68A74C
    bool IsDoorFullyOpen(eDoors door) const override;  // 0x68A754
    bool IsDoorClosed(eDoors door) const override;     // 0x68A75C
    bool IsDoorMissing(eDoors door) const override;    // 0x68A764
    bool IsDoorReady(uint32 door) const override;      // 0x68A774
    bool IsDoorFullyOpen(uint32 door) const override;  // 0x68A77C
    bool IsDoorClosed(uint32 door) const override;     // 0x68A784
    bool IsDoorMissing(uint32 door) const override;    // 0x68A78C
    void RemoveRefsToVehicle(CEntity* entity) override; // 0x687834
    void BlowUpCar(CEntity* entity, uint8 hideExplosion) override; // 0x687708
    bool SetUpWheelColModel(CColModel* colModel) override; // 0x68787C
    bool BurstTyre(uint8 tyre, bool physicalEffect) override; // 0x687A04
    bool IsRoomForPedToLeaveCar(uint32 door,
                                CVector* pos) override; // 0x6884C8, true
    void ProcessDrivingAnims(CPed* ped, uint8 blend) override; // 0x688640
    CRideAnimData* GetRideAnimData() override;   // 0x68A7A0
    void SetupSuspensionLines() override;        // 0x681848
    void Fix() override;                         // 0x6880E8
    void SetupDamageAfterLoad() override;        // 0x68810C, empty
    void DoBurstAndSoftGroundRatios() override;  // 0x687D20
    float GetHeightAboveRoad() const override;   // 0x68A7B8
    void PlayCarHorn() override;                 // 0x688110
    int32 GetNumContactWheels() override;        // 0x68A7C0
    void VehicleDamage(float impulse, uint16 piece,
        CEntity* entity, CVector* pos, CVector* normal,
        eWeaponType weapon) override;            // 0x682288
    float FindWheelWidth(bool rear) override;    // 0x689738, 0.15f

    // New virtual, vtable slot 67 (see note).
    virtual bool ProcessAI(uint32& extraHandlingFlags); // 0x6856B4

    // Non-virtual methods (ledger addresses).
    void SetupModelNodes();                  // 0x681810
    void dmgDrawCarCollidingParticles(const CVector& pos,
                                      float impulse,
                                      eWeaponType weapon); // 0x681D44, empty
    static bool DamageKnockOffRider(CVehicle* vehicle,
        float impulse, uint16 piece, CEntity* entity,
        CVector& pos, CVector& normal);      // 0x681D48
    CPed* KnockOffRider(eWeaponType weapon, uint8 a, CPed* ped,
                        bool b);             // 0x6825F0, returns ped
    void SetRemoveAnimFlags(CPed* ped);      // 0x6825F8
    void ReduceHornCounter();                // 0x682640
    void ProcessBuoyancy();                  // 0x682654
    void DoSoftGroundResistance(uint32& extraHandlingFlags); // 0x685C64
    void PlayHornIfNecessary();              // 0x685EAC
    void ResetSuspension();                  // 0x6860AC
    void CalculateLeanMatrix();              // 0x686C20
    bool GetAllWheelsOffGround();            // 0x6876F4
    void DebugCode();                        // 0x687704, empty
    void PlaceOnRoadProperly();              // 0x6881F0
    void GetCorrectedWorldDoorPosition(CVector& out, CVector a,
                                       CVector b); // 0x6884D0
    static void ProcessRiderAnims(CPed* ped, CVehicle* vehicle,
        CRideAnimData* rideData, tBikeHandlingData* handling,
        int16 a);                            // 0x688670
    void FixHandsToBars(CPed* ped);          // 0x689154

    // Declared in DWARF Bike.h with no symbol in the binary
    // (inlined/optimised out in the original); declared only.
    void RemoveOnBikeAnims(CPed* ped);
};

VALIDATE_SIZE(CBike::CBikeFlags, 0x1);
VALIDATE_SIZE(CBike, 0xA18);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CBike, m_aBikeNodes, 0x758);
VALIDATE_OFFSET(CBike, m_bLeanMatrix, 0x7A8);
VALIDATE_OFFSET(CBike, m_LeanMatrix, 0x7B0);
VALIDATE_OFFSET(CBike, m_nBikeFlags, 0x800);
VALIDATE_OFFSET(CBike, m_vecAveGroundNormal, 0x804);
VALIDATE_OFFSET(CBike, m_vecGroundRight, 0x810);
VALIDATE_OFFSET(CBike, m_vecOldSpeedForPlayback, 0x81C);
VALIDATE_OFFSET(CBike, pBikeHandling, 0x828);
VALIDATE_OFFSET(CBike, RideAnimData, 0x830);
VALIDATE_OFFSET(CBike, m_nWheelStatus, 0x84C);
VALIDATE_OFFSET(CBike, m_aWheelColPoints, 0x850);
VALIDATE_OFFSET(CBike, m_aWheelRatios, 0x900);
VALIDATE_OFFSET(CBike, m_aRatioHistory, 0x910);
VALIDATE_OFFSET(CBike, m_aWheelCounts, 0x920);
VALIDATE_OFFSET(CBike, fBrakeCount, 0x930);
VALIDATE_OFFSET(CBike, aWheelSkidmarkType, 0x934);
VALIDATE_OFFSET(CBike, bWheelBloody, 0x93C);
VALIDATE_OFFSET(CBike, m_aWheelPitchAngles, 0x940);
VALIDATE_OFFSET(CBike, m_aWheelAngularVelocity, 0x948);
VALIDATE_OFFSET(CBike, m_aWheelSuspensionHeights, 0x950);
VALIDATE_OFFSET(CBike, m_aWheelOrigHeights, 0x958);
VALIDATE_OFFSET(CBike, m_fSuspensionLength, 0x960);
VALIDATE_OFFSET(CBike, m_fLineLength, 0x970);
VALIDATE_OFFSET(CBike, m_fHeightAboveRoad, 0x980);
VALIDATE_OFFSET(CBike, m_fSwingArmLength, 0x988);
VALIDATE_OFFSET(CBike, m_fSteerAngleTan, 0x994);
VALIDATE_OFFSET(CBike, nBrakesOn, 0x998);
VALIDATE_OFFSET(CBike, m_fTyreTemp, 0x99C);
VALIDATE_OFFSET(CBike, m_nFixLeftHand, 0x9A4);
VALIDATE_OFFSET(CBike, fPrevSpeed, 0x9A8);
VALIDATE_OFFSET(CBike, m_BlowUpTimer, 0x9AC);
VALIDATE_OFFSET(CBike, m_aGroundPhysicalPtrs, 0x9B0);
VALIDATE_OFFSET(CBike, m_aGroundOffsets, 0x9D0);
VALIDATE_OFFSET(CBike, pEntityThatSetUsOnFire, 0xA00);
VALIDATE_OFFSET(CBike, nNoOfContactWheels, 0xA08);
VALIDATE_OFFSET(CBike, m_fGasPedalAudioRevs, 0xA0C);
VALIDATE_OFFSET(CBike, m_aWheelState, 0xA10);
#pragma GCC diagnostic pop
