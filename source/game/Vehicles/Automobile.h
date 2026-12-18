#pragma once

#include "../../core/Types.h"
#include "../Collision/ColModel.h" // CColModel, CColPoint
#include "../Core/Cheat.h"         // CCheat::m_aCheatsActive
#include "../Core/Entity.h"        // CEntity
#include "../Core/General.h"       // CGeneral
#include "../Core/Pad.h"           // CPad
#include "../Core/Stats.h"         // CStats
#include "../Core/SurfaceInfos.h"  // SurfaceInfos_c, g_surfaceInfos, eSkidmarkType
#include "../Core/Timer.h"         // CTimer
#include "../Maths/Maths.h"        // CrossProduct, Multiply3x3, Invert
#include "../ModelInfo/VehicleModelInfo.h" // CVehicleModelInfo
#include "CarCtrl.h"               // CCarCtrl, CNodeAddress
#include "Vehicle.h"               // CVehicle, CPhysical stand-in, eDoors

// CAutomobile — original in Vehicles/Automobile.cpp (DWARF decl
// Automobile.h:64, size 0xBC8). All 117 ledger CAutomobile rows
// (115 unique addresses; C1/C2 ctor and D1/D2 dtor share bodies)
// are reimplemented in Automobile.cpp from the arm64
// disassembly + DWARF of the locked target build
// (libGTASA.so SHA-256 12527bfd...); gta-reversed PC was used as
// logic/name reference only, every function cross-checked
// against its mobile call list, constants and member offsets.
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (DWARF/disassembly of the locked build) unless
// marked INFERENSI / BELUM TERBUKTI in Automobile.cpp.
//
// Vtable _ZTV11CAutomobile @ 0x83BB40, address point +0x10, 72
// slots TERAMATI from relocations: slots 0..66 are the CVehicle
// slots (see Vehicle.h; SetModelIndex, ProcessControl,
// Teleport, PreRender, Render, ProcessEntityCollision and the
// vehicle virtuals overridden here), then new virtuals
// 67 ProcessAI, 68 ResetSuspension, 69 ProcessFlyingCarStuff,
// 70 DoHoverSuspensionRatios, 71 ProcessSuspension. The
// declaration order of the new virtuals below reproduces that.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Vehicle.h carries the CPhysical stand-in (see its header
//   note); Core/Physical.h and Peds/Ped.h define their own
//   CPhysical/CPed and cannot be included next to this header.
//   CPed/CObject/CPlayerPed below are layout-sized stand-ins
//   (fields reached by offset in Automobile.cpp, noted there);
//   dedupe against Peds/Ped.h / Objects/Object.h when the
//   CPhysical stand-ins are merged.
// - CDamageManager/CDoor/CBouncingPanel/cTransmission and the
//   ePanels/eWheels/eLights/tComponent enums below are
//   DWARF-layout definitions for types whose owning headers
//   are not reversed yet; move/dedupe when those land.
// - The minimal external declarations below (CWorld, CPools,
//   Fx_c, events, ...) carry the original mangled names so the
//   real classes dedupe against them.
// - DWARF Bool8/bool8 return types are spelled bool/uint8 here
//   (same ABI, return type is not mangled); GetJackedCounter
//   returns const TweakInt32 in DWARF, spelled int32 (the
//   original body is a bare `mov w0, #0x258; ret`).

class CAutomobile;
class CObject;
class CPlayerPed;
class CEvent;
class CTask;
class CWeapon;
struct RwV3d;
struct RwRGBA;

// ePanels / eWheels / eLights / tComponent (Vehicles/DamageMgr.h,
// DWARF values TERAMATI).
enum ePanels : int32 {
    FRONT_LEFT_PANEL = 0,
    FRONT_RIGHT_PANEL = 1,
    REAR_LEFT_PANEL = 2,
    REAR_RIGHT_PANEL = 3,
    WINDSCREEN_PANEL = 4,
    FRONT_BUMPER = 5,
    REAR_BUMPER = 6,
    MAX_PANELS = 7,
};

enum eWheels : int32 {
    FRONT_LEFT_WHEEL = 0,
    REAR_LEFT_WHEEL = 1,
    FRONT_RIGHT_WHEEL = 2,
    REAR_RIGHT_WHEEL = 3,
    MAX_WHEELS = 4,
};

enum eLights : int32 {
    LEFT_HEADLIGHT = 0,
    RIGHT_HEADLIGHT = 1,
    LEFT_TAIL_LIGHT = 2,
    RIGHT_TAIL_LIGHT = 3,
    MAX_LIGHTS = 4,
};

enum tComponent : int32 {
    CT_ENGINE = 0,
    CT_WHEEL_FRONT_LEFT = 1,
    CT_WHEEL_FRONT_RIGHT = 2,
    CT_WHEEL_REAR_LEFT = 3,
    CT_WHEEL_REAR_RIGHT = 4,
    CT_DOOR_BONNET = 5,
    CT_DOOR_BOOT = 6,
    CT_DOOR_FRONT_LEFT = 7,
    CT_DOOR_FRONT_RIGHT = 8,
    CT_DOOR_REAR_LEFT = 9,
    CT_DOOR_REAR_RIGHT = 10,
    CT_PANEL_FRONT_LEFT = 11,
    CT_PANEL_FRONT_RIGHT = 12,
    CT_PANEL_REAR_LEFT = 13,
    CT_PANEL_REAR_RIGHT = 14,
    CT_PANEL_WINDSCREEN = 15,
    CT_PANEL_FRONT_BUMPER = 16,
    CT_PANEL_REAR_BUMPER = 17,
    CT_MAX = 18,
};

// CDamageManager (Vehicles/DamageMgr.h, size 0x18, DWARF).
// Methods are external (own ledger class, not reversed here);
// only the declarations Automobile.cpp calls are listed.
class CDamageManager {
public:
    float fWheelDamageEffect; // 0x00
    uint8 m_Engine;           // 0x04
    uint8 m_Wheel[4];         // 0x05
    uint8 m_Door[6];          // 0x09
    // 0x0F padding
    uint32 m_Lights;          // 0x10
    uint32 m_Panels;          // 0x14

    void ResetDamageStatus();
    void SetLightStatus(eLights light, uint32 status);
    uint32 GetLightStatus(eLights light) const;
    void SetPanelStatus(int32 panel, uint32 status);
    uint32 GetPanelStatus(int32 panel) const;
    void SetWheelStatus(int32 wheel, uint32 status);
    uint32 GetWheelStatus(int32 wheel) const;
    void SetDoorStatus(eDoors door, uint32 status);
    void SetDoorStatus(int32 door, uint32 status);
    uint32 GetDoorStatus(int32 door) const;
    uint32 GetDoorStatus(eDoors door) const;
    void SetEngineStatus(uint32 status);
    uint32 GetEngineStatus() const;
    bool ApplyDamage(CAutomobile* automobile, tComponent component,
                     float impulse, float a);
    void FuckCarCompletely(bool a);
    static int32 GetCarNodeIndexFromPanel(ePanels panel);
    static int32 GetCarNodeIndexFromDoor(eDoors door);
};
VALIDATE_SIZE(CDamageManager, 0x18);
VALIDATE_OFFSET(CDamageManager, m_Engine, 0x4);
VALIDATE_OFFSET(CDamageManager, m_Lights, 0x10);
VALIDATE_OFFSET(CDamageManager, m_Panels, 0x14);

// CDoor (Vehicles/Door.h, size 0x18, DWARF). Methods external.
class CDoor {
public:
    float m_fOpenAngle;   // 0x00
    float m_fClosedAngle; // 0x04
    uint16 m_nDirn;       // 0x08
    uint8 m_nAxis;        // 0x0A
    uint8 m_nDoorState;   // 0x0B
    float m_fAngle;       // 0x0C
    float m_fPrevAngle;   // 0x10
    float m_fAngVel;      // 0x14

    void Init(float openAngle, float closedAngle, uint8 dirn,
              uint8 axis, uint16 a);
    bool Process(CVehicle* vehicle, CVector& vecA, CVector& vecB,
                 CVector& vecC);
    bool ProcessImpact(CVehicle* vehicle, CVector& vecA,
                       CVector& vecB, CVector& vecC);
    void Open(float ratio);
    float RetDoorAngVel() const;
    float RetDoorAngle() const;
    float RetAngleWhenClosed() const;
    float RetAngleWhenOpen() const;
    float GetAngleOpenRatio() const;
    bool IsClosed() const;
    bool IsFullyOpen() const;
    uint8 RetAxes() const;
    uint8 RetDoorState() const;
};
VALIDATE_SIZE(CDoor, 0x18);
VALIDATE_OFFSET(CDoor, m_nDirn, 0x8);
VALIDATE_OFFSET(CDoor, m_fAngle, 0xC);

// CBouncingPanel (size 0x20, DWARF). Methods external.
class CBouncingPanel {
public:
    int16 m_nComponentIndex;  // 0x00
    int16 m_nBounceAxis;      // 0x02
    float m_fBounceApplyMult; // 0x04
    CVector m_vecBounceAngle;     // 0x08
    CVector m_vecBounceTurnSpeed; // 0x14

    void ResetPanel();
    void SetPanel(int16 component, int16 axis, float mult);
    void ProcessPanel(CVehicle* vehicle, RwFrame* frame,
                      CVector vecA, CVector vecB, float a, float b);
    int16 GetCompIndex();
};
VALIDATE_SIZE(CBouncingPanel, 0x20);
VALIDATE_OFFSET(CBouncingPanel, m_vecBounceAngle, 0x8);

// cTransmission (Vehicles/handlingMgr.h, size 0x68, DWARF).
// tHandlingData::Transmission in Vehicle.h is opaque bytes;
// Automobile.cpp reinterpret_casts it to this layout.
struct tGearRatio {
    float fMaxVelocity;   // 0x00 (names INFERENSI)
    float fChangeUpVel;   // 0x04
    float fChangeDownVel; // 0x08
};
VALIDATE_SIZE(tGearRatio, 0xC);

class cTransmission {
public:
    tGearRatio m_GearRatio[6]; // 0x00
    char m_nDriveType;         // 0x48
    char m_nEngineType;        // 0x49
    uint8 m_nNumberOfGears;    // 0x4A
    // 0x4B padding
    uint32 m_nFlags;           // 0x4C
    float m_fEngineAcceleration; // 0x50
    float m_fEngineInertia;      // 0x54
    float m_fMaxVelocity;        // 0x58
    float m_fMaxFlatVelocity;    // 0x5C
    float m_fMaxReverseVelocity; // 0x60
    float m_fVelocity;           // 0x64

    float CalculateDriveAcceleration(const float& gasPedal,
        uint8& currentGear, float& gearChangeCount,
        const float& speed, float* a, float* b,
        uint8 handling, uint8 a2);
    void CalculateGearForSimpleCar(float speed, uint8& gear);
    float GetGearMaxVel(uint8 gear);
    float GetGearChangeUpVel(uint8 gear);
    float GetGearChangeDownVel(uint8 gear);
};
VALIDATE_SIZE(cTransmission, 0x68);
VALIDATE_OFFSET(cTransmission, m_nDriveType, 0x48);
VALIDATE_OFFSET(cTransmission, m_fMaxVelocity, 0x58);

// --- Minimal external declarations (original mangled names) ---

// CPed stand-in: layout-sized (DWARF size 0x988) until
// Peds/Ped.h dedupes; fields Automobile.cpp touches are read
// by offset there. Only methods called here are declared.
class CPed : public CPhysical {
public:
    uint8 m_padPed[0x988 - 0x198];

    bool IsPlayer() const;
    void Say(uint16 phrase, uint32 a, float volume, uint8 b,
             uint8 c, uint8 d);
};
VALIDATE_SIZE(CPed, 0x988);

class CPlayerPed : public CPed {
public:
    CPad* GetPadFromPlayer();
    void HandlePlayerBreath(bool a, float b);
    void ResetPlayerBreath();
    void SetWantedLevelNoDrop(int32 level);
    void KeepAreaAroundPlayerClear();
};

// CObject stand-in (size from operator new call sites,
// TERAMATI in Automobile.cpp; layout BELUM TERBUKTI).
class CObject : public CPhysical {
public:
    uint8 m_padObject[0x1C8 - 0x198];
    static int32 nNoTempObjects; // 0xCB2F48-ish, nm in .cpp note

    CObject();
    CObject(int32 modelIndex, bool a);
    static void* operator new(std::size_t size);
    void ObjectDamage(float impulse, CVector* pos, CVector* normal,
                      CEntity* attacker, eWeaponType weapon);
    void RefModelInfo(int32 modelIndex);
    void SetRemapTexture(RwTexture* texture, const char* name);
};
VALIDATE_SIZE(CObject, 0x1C8);

class CBike : public CVehicle {
public:
    void DamageKnockOffRider(CVehicle* vehicle, float impulse,
                             uint16 piece, CEntity* entity,
                             CVector& pos, CVector& normal);
};

class CPtrList {
public:
    void* m_pHead; // layout INFERENSI (head pointer only)
};

class CWorld {
public:
    static uint8 PlayerInFocus;
    static uint8 bForceProcessControl;
    static uint16 ms_nCurrentScanCode;
    static CColPoint m_aTempColPts[32];
    static uint8 Players[]; // stride 0x1D8 TERAMATI (Physical.h)
    static CEntity* pIgnoreEntity;
    static uint8 ms_aRepeatSectors[]; // sector heads, stride 0x18

    static void Add(CEntity* entity);
    static void Remove(CEntity* entity);
    static void ClearScanCodes();
    static bool ProcessVerticalLine(const CVector& start, float endZ,
        CColPoint& colPoint, CEntity*& entity, bool buildings,
        bool vehicles, bool peds, bool objects, bool dummies,
        bool doCameraIgnoreCheck, CStoredCollPoly* poly);
    static bool ProcessLineOfSight(const CVector& start,
        const CVector& end, CColPoint& colPoint, CEntity*& entity,
        bool buildings, bool vehicles, bool peds, bool objects,
        bool dummies, bool seeThrough, bool cameraIgnore,
        bool shootThrough);
    static void FindObjectsInRange(const CVector& pos, float range,
        bool a, int16* count, int16 max, CEntity** entities,
        bool b, bool c, bool d, bool e, bool f);
    static int32 FindPlayerSlotWithRemoteVehiclePointer(void* vehicle);
};

CPed* FindPlayerPed(int32 player);
CVehicle* FindPlayerVehicle(int32 player, bool a);
CVector FindPlayerCoors(int32 player);
CVector FindPlayerSpeed(int32 player);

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
    static bool TestSphereBox(const CSphere& sphere, const CBox& box);
};

class CAudioEngine {
public:
    void ReportWeaponEvent(int32 event, eWeaponType weapon,
                           CPhysical* physical);
};
extern CAudioEngine AudioEngine; // 0xBB65F8

// The audio entity member is the opaque CAEVehicleAudioEntity
// in Vehicle.h (ctor/dtor only); Automobile.cpp declares its
// Initialise/Terminate/Service/AddAudioEvent/
// GetVehicleTypeForAudio with asm labels (original mangled
// names) instead of a second class definition.

struct FxPrtMult_c {
    uint8 m_pad[0x20]; // size INFERENSI from stack frame
    FxPrtMult_c();
    FxPrtMult_c(float a, float b, float c, float d, float e,
                float f, float g);
    void SetUp(float a, float b, float c, float d, float e,
               float f, float g);
};

struct FxSystem_c {
    void Kill();
    void Play();
    void Stop();
    int32 GetPlayStatus();
    void EnablePrim(int32 prim, uint8 enable);
    void SetLocalParticles(uint8 local);
    void SetConstTime(uint8 a, float time);
    void SetVelAdd(RwV3d* vel);
    void SetOffsetPos(RwV3d* pos);
    void AddParticle(RwV3d* pos, RwV3d* vel, float a,
                     FxPrtMult_c* mult, float b, float c, float d,
                     uint8 e);
};

class FxManager_c {
public:
    FxSystem_c* CreateFxSystem(char* name, RwV3d* pos,
                               RwMatrixTag* matrix, uint8 a);
};
extern FxManager_c g_fxMan; // 0xA06380

class Fx_c {
public:
    // Padded to the canonical size (Fx/Fx.h VALIDATE_SIZE
    // 0xA8, TERAMATI): Automobile.cpp overlays m_fxSysBubble
    // at +0x10. Extern-only here, defined in Fx.cpp.
    char m_pad0[0xA8];
    void AddSparks(CVector& pos, CVector& dir, float power,
                   int32 count, CVector velocity, uint8 a,
                   float b, float c);
    void AddDebris(CVector& pos, RwRGBA& colour, float a, int32 b);
    void TriggerTankFire(CVector& pos, CVector& dir);
};
VALIDATE_SIZE(Fx_c, 0xA8);
extern Fx_c g_fx; // 0xA062A8

class CEventGroup {
public:
    bool Add(CEvent& event, bool a);
};
CEventGroup* GetEventGlobalGroup();

class CTaskManager {
public:
    CTask* FindActiveTaskByType(int32 type) const;
    CTask* GetSimplestActiveTask() const;
};

class CWaterLevel {
public:
    static bool GetWaterLevel(float x, float y, float z,
                              float* level, bool a, CVector* normal);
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
    // VALIDATE_SIZE 0xC624, TERAMATI): callers overlay
    // m_aHandlingData at +0x14 + id * 0xE0. Extern-only here;
    // no definition TU in source/.
    char m_pad0[0xC624];
    tFlyingHandlingData* GetFlyingPointer(uint8 id);
    tBoatHandlingData* GetBoatPointer(uint8 id);
};
VALIDATE_SIZE(cHandlingDataMgr, 0xC624);
extern cHandlingDataMgr mod_HandlingManager; // 0xCA6844

class CGame {
public:
    static int32 currArea;
};

class CGameLogic {
public:
    static int32 GameState;
    static int32 SkipState;
    static bool IsPlayerAllowedToGoInThisDirection(CPlayerPed* ped,
                                                   CVector pos,
                                                   float a);
};

class CWeather {
public:
    static float Rain;
    static float WetRoads;
    static float Earthquake;
};

class CTimeCycle {
public:
    static uint8 m_CurrentColours[];
    static float GetAmbientRed_Obj();
    static float GetAmbientGreen_Obj();
    static float GetAmbientBlue_Obj();
};

// CCamera + TheCamera come from ModelInfo/BaseModelInfo.h
// (partial stand-in, LODDistMultiplier only); CamShake /
// GetLookingForwardFirstPerson are declared with asm labels
// in Automobile.cpp, other fields accessed by offset.
// CPools comes from Collision/ColModel.h (ms_pColModelPool
// only); ms_pPedPool/ms_pObjectPool via asm-label externs in
// Automobile.cpp.

enum eExplosionType : int32;
class CExplosion {
public:
    static void AddExplosion(CEntity* creator, CEntity* victim,
        eExplosionType type, CVector pos, uint32 time, uint8 a,
        float b, uint8 c);
};

class CFireManager {
public:
    CFire* StartFire(CEntity* target, CEntity* creator, float a,
                     uint8 b, uint32 time, int8 c);
};
extern CFireManager gFireManager; // 0xBC12D8

class CWaterCannons {
public:
    static void UpdateOne(uint32 index, CVector* pos, CVector* dir);
};

class CCoronas {
public:
    static void RegisterCorona(uint64 id, CEntity* entity, uint8 r,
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
                                      VEH_SHD_TYPE type);
};

// CVisibilityPlugins comes from ModelInfo/ClumpModelInfo.h;
// SetClumpForAllAtomicsFlag via asm label in Automobile.cpp.

class CGlass {
public:
    static void CarWindscreenShatters(CVehicle* vehicle, bool a);
};

class CDarkel {
public:
    static void RegisterCarBlownUpByPlayer(CVehicle* vehicle,
                                           int32 a);
};

class CInterestingEvents {
public:
    // Padded to the canonical size (Peds/InterestingEvents.h
    // VALIDATE_SIZE 0x178, TERAMATI): Heli.cpp overlays the
    // m_bIsActive byte at +0x14C. Extern-only here, defined
    // in InterestingEvents.cpp.
    char m_pad0[0x178];
    enum EType : int32;
    void Add(EType type, CEntity* entity);
};
VALIDATE_SIZE(CInterestingEvents, 0x178);
extern CInterestingEvents g_InterestingEvents; // 0xC8C180

enum eCrimeType : int32;
class CCrime {
public:
    static void ReportCrime(eCrimeType type, CEntity* entity,
                            CPed* ped);
};

class CCullZones {
public:
    static bool CamNoRain();
    static bool PlayerNoRain();
};

class CLocalisation {
public:
    static bool Blood();
    static bool ShootLimbs();
};

class CGarages {
public:
    static void TriggerMessage(char* text, int16 a, uint16 b,
                               int16 c);
};

class CRemote {
public:
    static void TakeRemoteControlledCarFromPlayer(bool a);
};

class CCarAI {
public:
    static void UpdateCarAI(CVehicle* vehicle);
    static void MakeWayForCarWithSiren(CVehicle* vehicle);
    static void GetCarToParkAtCoors(CVehicle* vehicle, CVector* pos);
};

class CVehicleRecording {
public:
    static uint8 bUseCarAI;
};

class CWanted {
public:
    static uint8 bUseNewsHeliInAdditionToPolice;
};

class CStreaming {
public:
    static uint8 m_bStreamHarvesterModelsThisFrame;
};

class CGenericGameStorage {
public:
    static void _SaveDataToWorkBuffer(void* data, int32 size);
    static void _LoadDataFromWorkBuffer(void* data, int32 size);
};

// CMemoryMgr from Core/MemoryMgr.h (via ColModel.h).

class CHID {
public:
    static int32 GetInputType();
};

struct CRGBA {
    uint8 r, g, b, a;
    CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_);
};
VALIDATE_SIZE(CRGBA, 0x4);

// Model-index globals (int16, filled at runtime).
extern int16 MI_HYDRAULICS;         // 0x88630E
extern int16 MI_HARVESTERBODYPART1; // 0x8862C8
extern int16 MI_HARVESTERBODYPART2;
extern int16 MI_HARVESTERBODYPART3;
extern int16 MI_HARVESTERBODYPART4;
extern int16 MI_GRASSHOUSE;         // 0x8862D0
extern int16 MI_GRASSPLANT;         // 0x8862D4

// Tuning globals (.data values TERAMATI, read in Automobile.cpp
// notes where used).
extern float CAR_BALANCE_MULT;              // 0x88CF04
extern float DEFAULT_COLLISION_EXTENDLIMIT; // 0x88CF0C
extern float FRONT_DAMAGE_MAG_MIN_BONNET;   // 0x88CF18
extern float FRONT_DAMAGE_MAG_MIN_WSCREEN;  // 0x88CF1C
extern float FRONT_DAMAGE_MAG_MIN_WING;     // 0x88CF20
extern float fBurstForceMult;               // 0x88CF30
extern float TIGER_GUNFIRE_RATE;            // 0x88CF34
extern float ROLL_ONTO_WHEELS_FORCE;        // 0x88CF38
extern float TOWTRUCK_ROT_ANGLE;            // 0x88CF10
extern float TOWTRUCK_WIRE_LENGTH;          // 0x88CF14
extern uint16 TOWTRUCK_HOIST_DOWN_LIMIT;    // 0x88CF08
extern uint16 TOWTRUCK_HOIST_UP_LIMIT;      // 0x88CF0A
extern CVector PACKER_COL_PIVOT;            // 0xCA1E1C
extern CVector TIGER_GUN_POS;               // 0xCA20D4
extern CColPoint aAutomobileColPoints[];    // 0xCA1E48

// RenderWare helpers (original symbols).
struct RwObject;
RwFrame* RwFrameForAllObjects(RwFrame* frame,
    RwObject* (*callback)(RwObject*, void*), void* data);
RpClump* RpClumpForAllAtomics(RpClump* clump,
    RpAtomic* (*callback)(RpAtomic*, void*), void* data);
int32 RwRenderStateSet(int32 state, void* value)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");
int32 RwRenderStateGet(int32 state, void* value)
    asm("_Z16RwRenderStateGet13RwRenderStatePv");
RwMatrixTag* RwMatrixTranslate(RwMatrixTag* matrix,
                               const RwV3d* translation, int32 combine)
    asm("_Z17RwMatrixTranslateP11RwMatrixTagPK5RwV3d15RwOpCombineType");
RpMaterial* RpMaterialSetTexture(RpMaterial* material,
                                 RwTexture* texture);
RwObject* GetCurrentAtomicObjectCB(RwObject* object, void* data);

class CAutomobile : public CVehicle {
public:
    // CAutomobileFlags (size 0x01, DWARF): 8 bool bitfields.
    struct CAutomobileFlags {
        uint8 bTaxiLight : 1;                  // bit 0
        uint8 bShouldNotChangeColour : 1;      // bit 1
        uint8 bWaterTight : 1;                 // bit 2
        uint8 bDoesNotGetDamagedUpsideDown : 1; // bit 3
        uint8 bCanBeVisiblyDamaged : 1;        // bit 4
        uint8 bTankExplodesCars : 1;           // bit 5
        uint8 bIsBoggedDownInSand : 1;         // bit 6
        uint8 bIsMonsterTruck : 1;             // bit 7
    };

    CDamageManager Damage;              // 0x758
    CDoor Door[6];                      // 0x770
    RwFrame* m_aCarNodes[25];           // 0x800
    CBouncingPanel BouncingPanels[3];   // 0x8C8
    CDoor ChassisDoor;                  // 0x928
    CColPoint m_aWheelColPoints[4];     // 0x940
    float m_aWheelRatios[4];            // 0x9F0
    float m_aRatioHistory[4];           // 0xA00
    float m_aWheelCounts[4];            // 0xA10
    float fBrakeCount;                  // 0xA20
    float m_fEngineRevs;                // 0xA24
    float m_fEngineForce;               // 0xA28
    eSkidmarkType aWheelSkidmarkType[4]; // 0xA2C
    bool bWheelBloody[4];               // 0xA3C
    bool bMoreSkidMarks[4];             // 0xA40
    float m_aWheelPitchAngles[4];       // 0xA44
    float m_aWheelSuspensionHeights[4]; // 0xA54
    float m_aWheelAngularVelocity[4];   // 0xA64
    float m_aWheelLongitudinalSlip[4];  // 0xA74
    CAutomobileFlags m_nAutomobileFlags; // 0xA84
    // 0xA85 padding
    uint16 nBrakesOn;                   // 0xA86
    uint16 m_nSuspensionHydraulics;     // 0xA88
    uint16 m_nOldSuspensionHydraulics;  // 0xA8A
    uint32 m_nBusDoorTimer;             // 0xA8C
    uint32 m_nBusDoorStart;             // 0xA90
    float m_fSuspensionLength[4];       // 0xA94
    float m_fLineLength[4];             // 0xAA4
    float m_fHeightAboveRoad;           // 0xAB4
    float m_fRearHeightAboveRoad;       // 0xAB8
    float m_fExtraTractionMult;         // 0xABC
    float m_fTyreTemp;                  // 0xAC0
    float ZRot;                         // 0xAC4
    float ZRotSpeed;                    // 0xAC8
    float fPrevSpeed;                   // 0xACC
    CVector m_vecOldMoveSpeed;          // 0xAD0
    CVector m_vecOldTurnSpeed;          // 0xADC
    float DoorRotation[6];              // 0xAE8
    float m_BlowUpTimer;                // 0xB00
    // 0xB04..0xB07 padding
    CPhysical* m_aGroundPhysicalPtrs[4]; // 0xB08
    CVector m_aGroundOffsets[4];        // 0xB28
    CEntity* pEntityThatSetUsOnFire;    // 0xB58
    float m_fTransformPosition;         // 0xB60
    int16 m_nTransformState;            // 0xB64
    // 0xB66..0xB67 padding
    float m_fBasePositions[4];          // 0xB68
    float LeftDoorOpenForDriveBys;      // 0xB78
    float RightDoorOpenForDriveBys;     // 0xB7C
    float GunOrientation;               // 0xB80
    float GunElevation;                 // 0xB84
    float HeliRequestedOrientation;     // 0xB88
    float PropRotate;                   // 0xB8C
    float CumulativeDamage;             // 0xB90
    uint8 nNoOfContactWheels;           // 0xB94
    uint8 m_nDriveWheelsOnGround;       // 0xB95
    uint8 m_nDriveWheelsOnGroundLastFrame; // 0xB96
    // 0xB97 padding
    float m_fGasPedalAudioRevs;         // 0xB98
    tWheelState m_aWheelState[4];       // 0xB9C
    FxSystem_c* m_pFxSysNitro1;         // 0xBB0
    FxSystem_c* m_pFxSysNitro2;         // 0xBB8
    uint8 m_HarvesterTimer;             // 0xBC0
    uint8 m_statusWhenEngineBlown;      // 0xBC1
    // 0xBC2..0xBC3 padding
    float m_heliDustRatio;              // 0xBC4

    static uint8 m_sAllTaxiLights;      // 0xCA1E18 (Bool8)
    static CVector vecHunterGunPos;     // 0xCB2FB4

    CAutomobile(int32 modelIndex, uint8 createdBy,
                uint8 setupSuspensionLines); // C1/C2 0x66E500
    ~CAutomobile() override; // D1/D2 0x66ED78, D0 0x66ECD4+delete

    // Virtual overrides (CEntity/CPhysical/CVehicle slots).
    void SetModelIndex(uint32 index) override;        // 0x66EDE8
    void ProcessControl() override;                   // 0x67459C
    void Teleport(CVector pos, uint8 resetRotation) override; // 0x67984C
    void PreRender() override;                        // 0x67A600
    void Render() override;                           // 0x67C21C
    int32 ProcessEntityCollision(CEntity* entity,
                                 CColPoint* colPoints) override; // 0x67C60C
    void ProcessControlCollisionCheck(bool a) override; // 0x67974C
    void ProcessControlInputs(uint8 player) override;   // 0x67CCFC
    void GetComponentWorldPosition(int32 component,
                                   CVector& pos) override; // 0x670AC0
    bool IsComponentPresent(int32 component) const override; // 0x670AFC
    void OpenDoor(CPed* ped, int32 component, eDoors door,
                  float ratio, bool a) override;        // 0x670B10
    float GetDooorAngleOpenRatio(eDoors door) const override; // 0x670DDC
    bool IsDoorReady(eDoors door) const override;       // 0x670DEC
    bool IsDoorFullyOpen(eDoors door) const override;   // 0x670E40
    bool IsDoorClosed(eDoors door) const override;      // 0x670E94
    bool IsDoorMissing(eDoors door) const override;     // 0x670EA4
    float GetDooorAngleOpenRatio(uint32 door) const override; // 0x681150
    bool IsDoorReady(uint32 door) const override;       // 0x6811B8
    bool IsDoorFullyOpen(uint32 door) const override;   // 0x681228
    bool IsDoorClosed(uint32 door) const override;      // 0x681290
    bool IsDoorMissing(uint32 door) const override;     // 0x6812F8
    bool IsOpenTopCar() const override;                 // 0x670EC8
    void RemoveRefsToVehicle(CEntity* entity) override; // 0x67DB30
    void BlowUpCar(CEntity* entity, uint8 a) override;  // 0x67D3AC
    void BlowUpCarCutSceneNoExtras(bool a, bool b, bool c,
                                   bool d) override;    // 0x67D804
    bool SetUpWheelColModel(CColModel* colModel) override; // 0x67DB78
    bool BurstTyre(uint8 tyre, bool a) override;        // 0x67DD98
    bool IsRoomForPedToLeaveCar(uint32 door,
                                CVector* pos) override; // 0x67E570, true
    void SetupSuspensionLines() override;               // 0x66EE5C
    CVector AddMovingCollisionSpeed(CVector& speed) override; // 0x6707F4
    void Fix() override;                                // 0x67DF0C
    void SetupDamageAfterLoad() override;               // 0x67E368
    void DoBurstAndSoftGroundRatios() override;         // 0x680050
    float GetHeightAboveRoad() const override;          // 0x681370
    void PlayCarHorn() override;                        // 0x67E490
    int32 GetNumContactWheels() override;               // 0x681378
    void VehicleDamage(float impulse, uint16 piece,
        CEntity* entity, CVector* pos, CVector* normal,
        eWeaponType weapon) override;                   // 0x671888
    bool GetTowHitchPos(CVector& pos, bool checkModel,
                        CVehicle* vehicle) override;    // 0x67F230
    bool GetTowBarPos(CVector& pos, bool checkModel,
                      CVehicle* vehicle) override;      // 0x67F2A8
    bool SetTowLink(CVehicle* vehicle, bool a) override; // 0x67F474
    bool BreakTowLink() override;                       // 0x67FAD8
    float FindWheelWidth(bool rear) override;           // 0x680CE8
    bool Save() override;                               // 0x5793EC
    bool Load() override;                               // 0x579440

    // New virtuals, in vtable slot order 67..71 (see note).
    virtual bool ProcessAI(uint32& extraHandlingFlags); // 0x678274
    virtual void ResetSuspension();                     // 0x679DDC
    virtual void ProcessFlyingCarStuff();               // 0x672964
    virtual void DoHoverSuspensionRatios();             // 0x67FEB8
    virtual void ProcessSuspension();                   // 0x68036C

    // Non-virtual methods (ledger addresses).
    bool HasCarStoppedBecauseOfLight() const;   // 0x3DF6C4
    void StopNitroEffect();                     // 0x66ED3C
    void SetupModelNodes();                     // 0x66EE24
    int32 GetJackedCounter();                   // 0x66F37C, returns 500
    void HydraulicControl();                    // 0x66F384
    bool UpdateMovingCollision(float angle);    // 0x66FF88
    float GetMovingCollisionOffset();           // 0x670A1C
    void HideAllComps();                        // 0x670DD4, empty
    void ShowAllComps();                        // 0x670DD8, empty
    void dmgDrawCarCollidingParticles(const CVector& pos,
                                      float impulse,
                                      eWeaponType weapon); // 0x670F14
    void ProcessCarOnFireAndExplode(uint8 explodeImmediately); // 0x6711C0
    bool IsInAir();                             // 0x6717EC
    void TellHeliToGoToCoors(float x, float y, float z,
                             float altMin, float altMax); // 0x672838
    void SetHeliOrientation(float angle);       // 0x6728D8
    void ClearHeliOrientation();                // 0x6728E0
    void TellPlaneToGoToCoors(float x, float y, float z,
                              float altMin, float altMax); // 0x6728EC
    void SetBumperDamage(ePanels panel, bool a); // 0x6729EC
    CPhysical* SpawnFlyingComponent(int32 component,
                                    uint32 collisionType); // 0x672B74
    void SetPanelDamage(ePanels panel, bool a); // 0x6731C0
    void SetDoorDamage(eDoors door, bool a);    // 0x6733BC
    void SetRandomDamage(bool a);               // 0x6736BC
    void SetTotalDamage(bool a);                // 0x673990
    void ReduceHornCounter();                   // 0x673B94
    void ProcessBuoyancy();                    // 0x673BA8
    void SetTaxiLight(bool enable);             // 0x67637C
    void ProcessAutoBusDoors();                 // 0x67638C
    void TankControl();                         // 0x676588
    void TowTruckControl();                     // 0x676D28
    void BoostJumpControl();                    // 0x676F80
    void NitrousControl(int8 boost);            // 0x677034
    void ProcessCarWheelPair(int32 leftWheel, int32 rightWheel,
        float steerAngle, CVector* contactSpeeds,
        CVector* contactPoints, float traction, float acceleration,
        float brake, bool front);               // 0x677260
    void ProcessHarvester();                    // 0x677C58
    void ScanForCrimes();                       // 0x679188
    bool RcbanditCheckHitWheels() const;        // 0x679294
    void DoSoftGroundResistance(uint32& extraHandlingFlags); // 0x679404
    void PlayHornIfNecessary();                 // 0x679700
    void ProcessSwingingDoor(int32 component, eDoors door); // 0x679928
    CPhysical* RemoveBonnetInPedCollision();    // 0x679D18
    void UpdateWheelMatrix(int32 component, int32 flags); // 0x679E00
    void CustomCarPlate_BeforeRenderingStart(
        CVehicleModelInfo* modelInfo);          // 0x67C5A4
    void CustomCarPlate_AfterRenderingStop(
        CVehicleModelInfo* modelInfo);          // 0x67C5D4
    bool GetAllWheelsOffGround() const;         // 0x67D2C8
    void DebugCode();                           // 0x67D2D8
    void FixTyre(eWheels wheel);                // 0x67E04C
    void FixDoor(int32 component, eDoors door); // 0x67E058
    void PopDoor(int32 component, eDoors door, bool a); // 0x67E10C
    void FixPanel(int32 component, ePanels panel); // 0x67E1EC
    void PopPanel(int32 component, ePanels panel, bool a); // 0x67E2B0
    static void SetAllTaxiLights(bool enable);  // 0x67E47C
    bool RcbanditCheck1CarWheels(CPtrList& list) const; // 0x67E578
    void SetBusDoorTimer(uint32 time, uint8 a); // 0x67EEC8
    void BlowUpCarsInPath();                    // 0x67EEFC
    void DoNitroEffect(float power);            // 0x67EFE8
    void PlaceOnRoadProperly();                 // 0x67F698
    CPed* KnockPedOutCar(eWeaponType weapon, uint16 a,
                         CPed* ped);            // 0x67FB98, nullptr
    void PopBoot();                             // 0x67FBA0
    void PopBootUsingPhysics();                 // 0x67FC6C
    void CloseBoot();                           // 0x67FCCC
    void CloseAllDoors();                       // 0x67FD80
    float GetCarRoll();                         // 0x680C68
    float GetCarPitch();                        // 0x680CBC
    void DoHeliDustEffect(float a, float b);    // 0x680DB0
    void FireTruckControl(CFire* fire);         // 0x6F05A8

    // Inline accessors declared in DWARF Automobile.h with no
    // symbol in the binary; bodies INFERENSI.
    float GetRearHeightAboveRoad() const {
        return m_fRearHeightAboveRoad;
    }
};

VALIDATE_SIZE(CAutomobile::CAutomobileFlags, 0x1);
VALIDATE_SIZE(CAutomobile, 0xBC8);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CAutomobile, Damage, 0x758);
VALIDATE_OFFSET(CAutomobile, Door, 0x770);
VALIDATE_OFFSET(CAutomobile, m_aCarNodes, 0x800);
VALIDATE_OFFSET(CAutomobile, BouncingPanels, 0x8C8);
VALIDATE_OFFSET(CAutomobile, ChassisDoor, 0x928);
VALIDATE_OFFSET(CAutomobile, m_aWheelColPoints, 0x940);
VALIDATE_OFFSET(CAutomobile, m_aWheelRatios, 0x9F0);
VALIDATE_OFFSET(CAutomobile, m_aRatioHistory, 0xA00);
VALIDATE_OFFSET(CAutomobile, m_aWheelCounts, 0xA10);
VALIDATE_OFFSET(CAutomobile, fBrakeCount, 0xA20);
VALIDATE_OFFSET(CAutomobile, m_fEngineRevs, 0xA24);
VALIDATE_OFFSET(CAutomobile, aWheelSkidmarkType, 0xA2C);
VALIDATE_OFFSET(CAutomobile, bWheelBloody, 0xA3C);
VALIDATE_OFFSET(CAutomobile, m_aWheelPitchAngles, 0xA44);
VALIDATE_OFFSET(CAutomobile, m_aWheelAngularVelocity, 0xA64);
VALIDATE_OFFSET(CAutomobile, m_nAutomobileFlags, 0xA84);
VALIDATE_OFFSET(CAutomobile, nBrakesOn, 0xA86);
VALIDATE_OFFSET(CAutomobile, m_nSuspensionHydraulics, 0xA88);
VALIDATE_OFFSET(CAutomobile, m_nBusDoorTimer, 0xA8C);
VALIDATE_OFFSET(CAutomobile, m_fSuspensionLength, 0xA94);
VALIDATE_OFFSET(CAutomobile, m_fLineLength, 0xAA4);
VALIDATE_OFFSET(CAutomobile, m_fHeightAboveRoad, 0xAB4);
VALIDATE_OFFSET(CAutomobile, ZRot, 0xAC4);
VALIDATE_OFFSET(CAutomobile, m_vecOldMoveSpeed, 0xAD0);
VALIDATE_OFFSET(CAutomobile, DoorRotation, 0xAE8);
VALIDATE_OFFSET(CAutomobile, m_BlowUpTimer, 0xB00);
VALIDATE_OFFSET(CAutomobile, m_aGroundPhysicalPtrs, 0xB08);
VALIDATE_OFFSET(CAutomobile, m_aGroundOffsets, 0xB28);
VALIDATE_OFFSET(CAutomobile, pEntityThatSetUsOnFire, 0xB58);
VALIDATE_OFFSET(CAutomobile, m_fTransformPosition, 0xB60);
VALIDATE_OFFSET(CAutomobile, m_fBasePositions, 0xB68);
VALIDATE_OFFSET(CAutomobile, LeftDoorOpenForDriveBys, 0xB78);
VALIDATE_OFFSET(CAutomobile, GunOrientation, 0xB80);
VALIDATE_OFFSET(CAutomobile, HeliRequestedOrientation, 0xB88);
VALIDATE_OFFSET(CAutomobile, PropRotate, 0xB8C);
VALIDATE_OFFSET(CAutomobile, CumulativeDamage, 0xB90);
VALIDATE_OFFSET(CAutomobile, nNoOfContactWheels, 0xB94);
VALIDATE_OFFSET(CAutomobile, m_fGasPedalAudioRevs, 0xB98);
VALIDATE_OFFSET(CAutomobile, m_aWheelState, 0xB9C);
VALIDATE_OFFSET(CAutomobile, m_pFxSysNitro1, 0xBB0);
VALIDATE_OFFSET(CAutomobile, m_pFxSysNitro2, 0xBB8);
VALIDATE_OFFSET(CAutomobile, m_HarvesterTimer, 0xBC0);
VALIDATE_OFFSET(CAutomobile, m_statusWhenEngineBlown, 0xBC1);
VALIDATE_OFFSET(CAutomobile, m_heliDustRatio, 0xBC4);
#pragma GCC diagnostic pop
