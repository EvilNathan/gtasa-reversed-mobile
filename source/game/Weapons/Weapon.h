#pragma once

#include "../../core/Types.h"
#include "../Collision/ColModel.h"      // CColModel (ms_PelletTestCol)
#include "../Collision/ColPrimitives.h" // CColPoint
#include "../Core/Range.h"              // CVector2D
#include "../Core/Vector.h"             // CVector

// CWeapon — original in Weapons/Weapon.cpp (DWARF decl Weapon.h:59,
// size 0x20). All 42 ledger CWeapon rows (41 unique symbols; C1/C2
// ctor share one body at 0x7009C0) are reimplemented in Weapon.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT yet
// verified on device (verified only after Farhan's real-device
// test). Claims are TERAMATI (DWARF/disassembly of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Peds/Ped.h carries its own full eWeaponType / eWeaponState
//   enums and a layout-only CWeapon stand-in (m_WeaponSlots[13]
//   at CPed+0x730). This header is the real CWeapon; Ped.h must
//   drop its stand-in + enum copies and include this header.
//   Weapon.cpp therefore cannot include Ped.h and reaches CPed
//   fields by raw offset (offsets copied from Ped.h, TERAMATI).
// - Core/Physical.h, Vehicles/Vehicle.h, Objects/Object.h and
//   others forward-declare `enum eWeaponType : int32;` —
//   compatible with the full definition below.
// - Core/Cam.cpp, Core/World.cpp, Renderer/PostEffects.cpp reach
//   CWeapon methods/statics through asm aliases / minimal local
//   declarations; the real declarations below supersede them.
// - CWeaponInfo (Weapons/WeaponInfo.cpp, not yet reversed) is
//   only forward-declared here; Weapon.cpp uses a DWARF-exact
//   layout stand-in locally. Dedupe when CWeaponInfo lands.
// - Return types (bool/float/CEntity*) are INFERENSI from the
//   disassembly + gta-reversed PC reference; mangled names do
//   not encode them.

class CPed;
class CVehicle;
class CEntity;
class CMatrix;
struct FxSystem_c;

enum ePedPieceTypes : int32; // full enum not yet reversed

// eWeaponType (Weapons/WeaponType.h in the original). Names and
// values TERAMATI from DWARF (same table as Peds/Ped.h).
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

// eWeaponState, TERAMATI from DWARF.
enum eWeaponState : int32 {
    WEAPONSTATE_READY = 0,
    WEAPONSTATE_FIRING = 1,
    WEAPONSTATE_RELOADING = 2,
    WEAPONSTATE_OUT_OF_AMMO = 3,
    WEAPONSTATE_MELEE_MADECONTACT = 4,
};

class CWeapon {
public:
    eWeaponType m_eWeaponType;             // 0x00
    eWeaponState m_eState;                 // 0x04
    int32 m_nAmmoInClip;                   // 0x08
    int32 m_nAmmoTotal;                    // 0x0C
    uint32 m_nTimer;                       // 0x10
    bool m_bFirstPersonWeaponModeSelected; // 0x14
    bool m_bDontPlaceInHand;               // 0x15
    // 0x16..0x17 padding
    FxSystem_c* m_pWeaponFxSys;            // 0x18

    static bool ms_bPhotographHasBeenTaken; // 0xD2B028
    static bool ms_bTakePhoto;              // 0xD2B029
    static int32 m_nTakePhotoFrames;        // 0xD2B02C
    static CColModel ms_PelletTestCol;      // 0xD2B030, size 0x38
    // .data initial value -0.34906587f TERAMATI (0x88F690).
    static float ms_fExtinguisherAimAngle;

    CWeapon(eWeaponType type, int32 ammo); // C1/C2 0x7009C0
    // No default-ctor / dtor symbol exists in the original
    // (TERAMATI: CPed zeroes its slots itself); the implicit
    // default ctor here is trivial on purpose. Members are
    // deliberately left uninitialised like the original slots.

    void Reload(CPed* ped);                        // 0x700A2C
    static void InitialiseWeapons();               // 0x700A8C
    static void ShutdownWeapons();                 // 0x700AC8
    static void UpdateWeapons();                   // 0x700AF4
    void Initialise(eWeaponType type, int32 ammo, CPed* ped); // 0x700B10
    void Shutdown();                               // 0x700BF0
    bool Fire(CEntity* owner, CVector* origin, CVector* muzzle,
              CEntity* target, CVector* targetPos,
              CVector* altPos);                    // 0x700C64
    bool FireInstantHit(CEntity* owner, CVector* origin,
                        CVector* muzzle, CEntity* target,
                        CVector* targetPos, CVector* altPos,
                        bool arg7, bool arg8);     // 0x701494
    bool FireSniper(CPed* owner, CEntity* target,
                    CVector* targetPos);           // 0x702B20
    bool FireM16_1stPerson(CPed* owner);           // 0x702E54
    bool FireProjectile(CEntity* owner, CVector* origin,
                        CEntity* target, CVector* targetPos,
                        float force);              // 0x703274
    bool FireAreaEffect(CEntity* owner, CVector* origin,
                        CEntity* target,
                        CVector* targetPos);       // 0x703A2C
    bool TakePhotograph(CEntity* owner,
                        CVector* origin);          // 0x703D80
    bool FireFromCar(CVehicle* vehicle, bool left,
                     bool right);                  // 0x7042D4
    bool FireInstantHitFromCar(CVehicle* vehicle, bool left,
                               bool right);        // 0x704418
    // weaponType / ignoreEntity / seeThrough are ignored by
    // this build (TERAMATI 0x704988 wave162: shootThrough&1
    // is forwarded into the outgoing shootThrough slot,
    // seeThrough's incoming slot is never loaded, and
    // hard-coded false/true fill seeThrough/extra).
    static bool ProcessLineOfSight(const CVector& start,
                                   const CVector& end,
                                   CColPoint& colPoint,
                                   CEntity*& entity,
                                   eWeaponType weaponType,
                                   CEntity* ignoreEntity,
                                   bool buildings, bool vehicles,
                                   bool peds, bool objects,
                                   bool dummies, bool seeThrough,
                                   bool shootThrough); // 0x704988
    static float TargetWeaponRangeMultiplier(CEntity* target,
                                             CEntity* owner); // 0x704A34
    static void CheckForShootingVehicleOccupant(
        CEntity** entity, CColPoint* colPoint,
        eWeaponType weaponType, const CVector& start,
        const CVector& end);                       // 0x704B18
    static void DoDriveByAutoAiming(CEntity* shooter,
                                    CVehicle* vehicle,
                                    CVector* start, CVector* end,
                                    bool arg5);    // 0x704EEC
    static void DoDoomAiming(CEntity* owner, CVector* start,
                             CVector* end);        // 0x705290
    void AddGunshell(CEntity* owner, const CVector& pos,
                     const CVector2D& dir, float size); // 0x70572C
    void SetUpPelletCol(int32 numPellets, CEntity* owner,
                        CEntity* hit, CVector& start,
                        CColPoint& colPoint,
                        CMatrix& matrix);          // 0x7058D4
    void DoBulletImpact(CEntity* owner, CEntity* hit,
                        CVector* start, CVector* end,
                        CColPoint* colPoint,
                        int32 pelletCount);        // 0x705C7C
    static bool GenerateDamageEvent(CPed* victim,
                                    CEntity* attacker,
                                    eWeaponType weaponType,
                                    int32 damage,
                                    ePedPieceTypes piece,
                                    int32 localDir); // 0x706888
    static CEntity* PickTargetForHeatSeekingMissile(
        CVector pos, CVector dir, float range, CEntity* owner,
        bool arg5, CEntity* ignore);               // 0x706C08
    void DoWeaponEffect(CVector pos, CVector dir); // 0x706D5C
    bool LaserScopeDot(CVector* pos, float* size); // 0x706EBC
    void FireInstantHitFromCar2(CVector start, CVector end,
                                CVehicle* vehicle,
                                CEntity* owner);   // 0x707098
    static void DoTankDoomAiming(CEntity* owner,
                                 CEntity* ignore,
                                 CVector* start,
                                 CVector* end);    // 0x707284
    void Update(CPed* ped);                        // 0x707730
    void StopWeaponEffect();                       // 0x707C18
    static void StaticUpdate();                    // 0x707C50
    bool IsTypeMelee() const;                      // 0x707F34
    bool IsType2Handed();                          // 0x707F5C
    bool IsTypeProjectile();                       // 0x707F88
    bool CanBeUsedFor2Player();                    // 0x707FB8
    static bool CanBeUsedFor2Player(eWeaponType type); // 0x707FEC
    bool HasWeaponAmmoToBeUsed();                  // 0x70869C
    static CEntity* FindNearestTargetEntityWithScreenCoors(
        float x, float y, float range, CVector pos, float* outX,
        float* outY);                              // 0x7086D0
    static float EvaluateTargetForHeatSeekingMissile(
        CEntity* target, CVector& pos, CVector& dir, float range,
        bool arg5, CEntity* ignore);               // 0x708AA8
};

VALIDATE_SIZE(CWeapon, 0x20);
VALIDATE_OFFSET(CWeapon, m_eWeaponType, 0x0);
VALIDATE_OFFSET(CWeapon, m_eState, 0x4);
VALIDATE_OFFSET(CWeapon, m_nAmmoInClip, 0x8);
VALIDATE_OFFSET(CWeapon, m_nAmmoTotal, 0xC);
VALIDATE_OFFSET(CWeapon, m_nTimer, 0x10);
VALIDATE_OFFSET(CWeapon, m_bFirstPersonWeaponModeSelected, 0x14);
VALIDATE_OFFSET(CWeapon, m_bDontPlaceInHand, 0x15);
VALIDATE_OFFSET(CWeapon, m_pWeaponFxSys, 0x18);
