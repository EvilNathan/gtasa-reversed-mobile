#pragma once

#include "../../core/Types.h"
#include "Range.h"  // CVector2D (Maths/Vector2D.h:15, size 0x8)
#include "Vector.h" // CVector

// CPlayerInfo + CPlayerPedData + CPlayerCrossHair — originals in
// Core/player.cpp / Core/player.h (DWARF decl player.h:201/48/188).
// All 29 ledger CPlayerInfo symbols (0x4ED54C..0x4F0CB8 plus
// Save/Load at 0x580504/0x580650; ctor C1/C2 share one body) are
// reimplemented in PlayerInfo.cpp from the arm64 disassembly of
// the locked target build (libGTASA.so SHA-256 12527bfd...c6af11,
// verified before starting). Status: reversed, NOT yet verified
// on device. Claims are TERAMATI (DWARF/disassembly of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI. Bool8/UInt8
// etc. in DWARF are uint8 here (same ABI/mangling as original).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating — this header is canonical):
// - Core/World.h carries a partial CPlayerInfo (pPed, opaque
//   PlayerPedData bytes, pRemoteVehicle, Process decl) and
//   CWorld::Players[2] of that type; Cheat.cpp, CarCtrl.cpp and
//   Vehicle.cpp include it. This header therefore does NOT
//   include World.h; PlayerInfo.cpp reaches CWorld::Players /
//   PlayerInFocus / ms_aRepeatSectors / ms_nCurrentScanCode
//   through asm-labelled aliases with the original mangled names.
// - Peds/Ped.h carries a partial CPlayerPedData (named head,
//   opaque tail from 0x50) and forward-declares it for CPed;
//   Peds/PlayerPed.h forward-declares CPlayerInfo. The full
//   DWARF layout below supersedes the Ped.h partial.
// - Local placeholder `class CPlayerInfo` definitions live in
//   Core/GameLogic.cpp, Scripts/RunningScript.cpp and
//   HUD/Radar.cpp (method decls only, same mangling), and
//   Animation/CutsceneMgr.cpp / Objects/Garage.cpp /
//   Vehicles/Vehicle.cpp reach MakePlayerSafe /
//   CancelPlayerEnteringCars / AddHealth through asm-labelled
//   aliases. All superseded by this header.
// - CPtrList below duplicates the World.h definition (same
//   DWARF layout, PtrList.h:71); dedupe to one definition when
//   World.h drops its partial CPlayerInfo.

class CPlayerPed;
class CPed;
class CVehicle;
class CEntity;
class CObject;
class CWanted;
class CPedClothesDesc;
class CCopPed;
class CAutomobile;
class CPad;
struct RpAtomic;
struct RwTexture;
enum AssocGroupId : int32; // Animation/AnimManagerData.h:28

// CPtrNode/CPtrList (PtrList.h:18/71, sizes 0x10/0x08, DWARF).
// Only the head-pointer walk is needed here; CountElements /
// IsMemberOfList / Flush are external (PtrList.cpp).
class CPtrNode {
public:
    void* m_pVoid;     // 0x00
    CPtrNode* m_pNext; // 0x08
};
VALIDATE_SIZE(CPtrNode, 0x10);
VALIDATE_OFFSET(CPtrNode, m_pVoid, 0x0);
VALIDATE_OFFSET(CPtrNode, m_pNext, 0x8);

class CPtrList {
public:
    CPtrNode* m_pHead = nullptr; // 0x00
};
VALIDATE_SIZE(CPtrList, 0x8);
VALIDATE_OFFSET(CPtrList, m_pHead, 0x0);

// CPlayerPedData (player.h:48, size 0xD8, DWARF). Embedded in
// CPlayerInfo at +0x08 and pointed to by CPed+0x540 (TERAMATI).
// Bitfield order TERAMATI from DWARF bit offsets (LSB first).
class CPlayerPedData {
public:
    CWanted* m_Wanted;                    // 0x00
    CPedClothesDesc* m_pClothes;          // 0x08
    CCopPed* m_ArrestingOfficer;          // 0x10
    CVector2D m_vecFightMovement;         // 0x18
    float m_moveBlendRatio;               // 0x20
    float m_fSprintEnergy;                // 0x24
    float m_fSprintControlCounter;        // 0x28
    int8 m_nChosenWeapon;                 // 0x2C
    uint8 m_nCarDangerCounter;            // 0x2D
    // 0x2E..0x2F padding
    int32 m_nStandStillTimer;             // 0x30
    uint32 m_nHitAnimDelayTimer;          // 0x34
    float m_fAttackButtonCounter;         // 0x38
    // 0x3C..0x3F padding
    CAutomobile* m_pDangerCar;            // 0x40
    uint32 m_bStoppedMoving : 1;          // 0x48 bit 0
    uint32 m_bAdrenaline : 1;             // 0x48 bit 1
    uint32 m_bHaveTargetSelected : 1;     // 0x48 bit 2
    uint32 m_bFreeAiming : 1;             // 0x48 bit 3
    uint32 bCanBeDamaged : 1;             // 0x48 bit 4
    uint32 bAllMeleeAttackPtsBlocked : 1; // 0x48 bit 5
    uint32 m_JustBeenSnacking : 1;        // 0x48 bit 6
    uint32 m_bRequireHandleBreath : 1;    // 0x48 bit 7
    uint32 m_GroupStuffDisabled : 1;      // 0x48 bit 8
    uint32 m_GroupAlwaysFollow : 1;       // 0x48 bit 9
    uint32 m_GroupNeverFollow : 1;        // 0x48 bit 10
    uint32 m_bInVehicleDontAllowWeaponChange : 1; // 0x48 bit 11
    uint32 m_bRenderWeapon : 1;           // 0x48 bit 12
    uint32 : 19;
    int32 m_PlayerGroup;                  // 0x4C
    uint32 m_AdrenalineEndTime;           // 0x50
    uint8 m_nDrunkenness;                 // 0x54
    uint8 m_bFadeDrunkenness;             // 0x55 (Bool8)
    uint8 m_nDrugLevel;                   // 0x56
    uint8 m_nScriptLimitToGangSize;       // 0x57
    float m_fBreath;                     // 0x58
    // 0x5C..0x5F: AssocGroupId in DWARF; int32 storage so the
    // header needs no enumerator list (values BELUM TERBUKTI).
    int32 m_MeleeWeaponAnimReferenced;      // 0x5C
    int32 m_MeleeWeaponAnimReferencedExtra; // 0x60
    float m_fFPSMoveHeading;              // 0x64
    float m_fLookPitch;                   // 0x68
    float m_fSkateBoardSpeed;             // 0x6C
    float m_fSkateBoardLean;              // 0x70
    // 0x74..0x77 padding
    RpAtomic* m_pSpecialAtomic;           // 0x78
    float m_fGunSpinSpeed;                // 0x80
    float m_fGunSpinAngle;                // 0x84
    uint32 m_LastTimeFiring;              // 0x88
    uint32 m_nTargetBone;                 // 0x8C
    CVector m_vecTargetBoneOffset;        // 0x90
    uint32 m_busFaresCollected;           // 0x9C
    bool m_bPlayerSprintDisabled;         // 0xA0
    bool m_bDontAllowWeaponChange;        // 0xA1
    bool m_bForceInteriorLighting;        // 0xA2
    // 0xA3 padding
    uint16 m_DPadDownPressedInMilliseconds; // 0xA4
    uint16 m_DPadUpPressedInMilliseconds;   // 0xA6
    int8 m_wetness;                       // 0xA8
    uint8 m_playersGangActive;            // 0xA9 (bool8)
    uint8 m_waterCoverPerc;               // 0xAA
    // 0xAB padding
    float m_waterHeight;                  // 0xAC
    uint32 m_FireHSMissilePressedTime;    // 0xB0
    // 0xB4..0xB7 padding
    CEntity* m_LastHSMissileTarget;       // 0xB8
    int32 m_nModelIndexOfLastBuildingShot; // 0xC0
    uint32 m_LastHSMissileLOSTime : 31;   // 0xC4 bits 0..30
    uint32 m_bLastHSMissileLOS : 1;       // 0xC4 bit 31
    CPed* m_pCurrentProstitutePed;        // 0xC8
    CPed* m_pLastProstituteShagged;       // 0xD0
};
VALIDATE_SIZE(CPlayerPedData, 0xD8);
VALIDATE_OFFSET(CPlayerPedData, m_Wanted, 0x0);
VALIDATE_OFFSET(CPlayerPedData, m_fSprintEnergy, 0x24);
VALIDATE_OFFSET(CPlayerPedData, m_pDangerCar, 0x40);
VALIDATE_OFFSET(CPlayerPedData, m_PlayerGroup, 0x4C);
VALIDATE_OFFSET(CPlayerPedData, m_fBreath, 0x58);
VALIDATE_OFFSET(CPlayerPedData, m_vecTargetBoneOffset, 0x90);
VALIDATE_OFFSET(CPlayerPedData, m_LastHSMissileTarget, 0xB8);
VALIDATE_OFFSET(CPlayerPedData, m_pLastProstituteShagged, 0xD0);

// CPlayerCrossHair (player.h:188, size 0x0C, DWARF). Member
// names/types BELUM TERBUKTI (only Clear() zeroing its first
// byte and Process() calling Update() were observed); opaque
// storage until that class is reversed.
class CPlayerCrossHair {
public:
    uint8 m_bytes[0xC]; // 0x00

    void Update(int32 playerIndex, CPad* pad); // 0x4EFF18, external
};
VALIDATE_SIZE(CPlayerCrossHair, 0xC);

// CPlayerInfo (player.h:201, size 0x1D8, DWARF). No default
// member initialisers: the original ctor leaves most fields
// (pPed, Score, ...) untouched — quirk kept, see PlayerInfo.cpp.
class CPlayerInfo {
public:
    CPlayerPed* pPed;                 // 0x00
    CPlayerPedData PlayerPedData;     // 0x08
    CVehicle* pRemoteVehicle;         // 0xE0
    CVehicle* pSpecCar;               // 0xE8
    int32 Score;                      // 0xF0
    int32 DisplayScore;               // 0xF4
    int32 CollectablesPickedUp;       // 0xF8
    int32 TotalNumCollectables;       // 0xFC
    uint32 nLastBumpPlayerCarTimer;   // 0x100
    uint32 TaxiTimer;                 // 0x104
    uint32 vehicle_time_counter;      // 0x108
    uint8 bTaxiTimerScore;            // 0x10C (Bool8)
    uint8 m_bTryingToExitCar;         // 0x10D (Bool8)
    // 0x10E..0x10F padding
    CVehicle* pLastTargetVehicle;     // 0x110
    uint8 PlayerState;                // 0x118 (UInt8)
    bool bAfterRemoteVehicleExplosion;  // 0x119
    bool bCreateRemoteVehicleExplosion; // 0x11A
    bool bFadeAfterRemoteVehicleExplosion; // 0x11B
    uint32 TimeOfRemoteVehicleExplosion;   // 0x11C
    uint32 LastTimeEnergyLost;        // 0x120
    uint32 LastTimeArmourLost;        // 0x124
    uint32 LastTimeBigGunFired;       // 0x128
    uint32 TimesUpsideDownInARow;     // 0x12C
    uint32 TimesStuckInARow;          // 0x130
    uint32 nCarTwoWheelCounter;       // 0x134
    float fCarTwoWheelDist;           // 0x138
    uint32 nCarLess3WheelCounter;     // 0x13C
    uint32 nBikeRearWheelCounter;     // 0x140
    float fBikeRearWheelDist;         // 0x144
    uint32 nBikeFrontWheelCounter;    // 0x148
    float fBikeFrontWheelDist;        // 0x14C
    uint32 nTempBufferCounter;        // 0x150
    uint32 nBestCarTwoWheelsTimeMs;   // 0x154
    float fBestCarTwoWheelsDistM;     // 0x158
    uint32 nBestBikeWheelieTimeMs;    // 0x15C
    float fBestBikeWheelieDistM;      // 0x160
    uint32 nBestBikeStoppieTimeMs;    // 0x164
    float fBestBikeStoppieDistM;      // 0x168
    uint16 CarDensityForCurrentZone;  // 0x16C (UInt16)
    // 0x16E..0x16F padding
    float RoadDensityAroundPlayer;    // 0x170
    uint32 TimeOfLastCarExplosionCaused; // 0x174
    int32 ExplosionMultiplier;        // 0x178
    int32 HavocCaused;                // 0x17C
    int16 TimeLastEaten;              // 0x180 (Int16)
    // 0x182..0x183 padding
    float CurrentChaseValue;          // 0x184
    bool DoesNotGetTired;             // 0x188
    bool FastReload;                  // 0x189
    bool FireProof;                   // 0x18A
    uint8 MaxHealth;                  // 0x18B (UInt8)
    uint8 MaxArmour;                  // 0x18C (UInt8)
    bool bGetOutOfJailFree;           // 0x18D
    bool bFreeHealthCare;             // 0x18E
    bool bCanDoDriveBy;               // 0x18F
    uint8 m_nBustedAudioStatus;       // 0x190 (UInt8)
    // 0x191 padding
    uint16 m_nLastBustMessageNumber;  // 0x192 (UInt16)
    CPlayerCrossHair CrossHair;       // 0x194
    bool bGetOject;                   // 0x1A0 (sic, DWARF spelling)
    char m_skinName[32];              // 0x1A1
    // 0x1C1..0x1C7 padding
    RwTexture* m_pSkinTexture;        // 0x1C8
    bool m_bParachuteReferenced;      // 0x1D0
    // 0x1D1..0x1D3 padding
    uint32 m_nRequireParachuteTimer;  // 0x1D4

    // --- Ledger symbols (address in comment) ---
    CPlayerInfo();                    // 0x4ED54C (C1/C2)
    void Clear();                     // 0x4ED634
    void StreamParachuteWeapon(bool arg); // 0x4ED738
    void SetLastTargetVehicle(CVehicle* vehicle); // 0x4ED860
    void Process(int32 playerIndex);  // 0x4ED8B0
    void WorkOutEnergyFromHunger();   // 0x4EF5AC
    void GivePlayerParachute();       // 0x4EF840
    CObject* FindObjectToSteal(CPed* ped); // 0x4EF89C
    // The four float args are unused in the original body
    // (TERAMATI: s0..s3 never read; ped position is used).
    void FindClosestCarSectorList(CPtrList& list, CPed* ped,
                                  float, float, float, float,
                                  float* bestScore,
                                  CVehicle** bestVehicle); // 0x4EFB2C
    bool IsPlayerInRemoteMode();      // 0x4F01D4
    void EvaluateCarPosition(CEntity* entity, CPed* ped,
                             float distance, float* bestScore,
                             CVehicle** bestVehicle); // 0x4F01F4
    CVector GetSpeed();               // 0x4F031C
    CVector GetPos();                 // 0x4F0340
    uint8 IsRestartingAfterDeath();   // 0x4F0770 (Bool8)
    uint8 IsRestartingAfterArrest();  // 0x4F0780 (Bool8)
    uint8 IsRestartingAfterMissionFailed(); // 0x4F0790 (Bool8)
    void KillPlayer();                // 0x4F07A0
    void ArrestPlayer();              // 0x4F07F8
    void PlayerFailedCriticalMission(); // 0x4F0834
    // Empty body in the original (single ret, TERAMATI).
    void CancelPlayerEnteringCars(CVehicle* vehicle); // 0x4F0870
    void MakePlayerSafe(bool safe, float radius); // 0x4F0874
    void BlowUpRCBuggy(bool blowUp);  // 0x4F0B50
    void SetPlayerSkin(const char* name); // 0x4F0BE8
    void LoadPlayerSkin();            // 0x4F0C30
    void DeletePlayerSkin();          // 0x4F0C68
    void AddHealth(int32 amount);     // 0x4F0C94
    bool Save();                      // 0x580504
    bool Load();                      // 0x580650

    // Declared in DWARF player.h:355/360/361/365 but no symbol
    // in the ledger (inlined in the original, INFERENSI);
    // declarations only, bodies BELUM TERBUKTI.
    void AwardMoneyForExplosion(CVehicle* vehicle);
    void ResetHavocCaused();
    int32 ReturnHavocCaused();
    CVehicle* GetLastTargetVehicle() const;
};
VALIDATE_SIZE(CPlayerInfo, 0x1D8);
VALIDATE_OFFSET(CPlayerInfo, pPed, 0x0);
VALIDATE_OFFSET(CPlayerInfo, PlayerPedData, 0x8);
VALIDATE_OFFSET(CPlayerInfo, pRemoteVehicle, 0xE0);
VALIDATE_OFFSET(CPlayerInfo, Score, 0xF0);
VALIDATE_OFFSET(CPlayerInfo, pLastTargetVehicle, 0x110);
VALIDATE_OFFSET(CPlayerInfo, PlayerState, 0x118);
VALIDATE_OFFSET(CPlayerInfo, nCarTwoWheelCounter, 0x134);
VALIDATE_OFFSET(CPlayerInfo, CarDensityForCurrentZone, 0x16C);
VALIDATE_OFFSET(CPlayerInfo, TimeLastEaten, 0x180);
VALIDATE_OFFSET(CPlayerInfo, MaxHealth, 0x18B);
VALIDATE_OFFSET(CPlayerInfo, CrossHair, 0x194);
VALIDATE_OFFSET(CPlayerInfo, m_skinName, 0x1A1);
VALIDATE_OFFSET(CPlayerInfo, m_pSkinTexture, 0x1C8);
VALIDATE_OFFSET(CPlayerInfo, m_nRequireParachuteTimer, 0x1D4);
