// CWeapon reimplementation from the arm64 disassembly of the
// locked target build. Status: reversed, NOT verified on device.
// Claims TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
// Externals not yet reversed are asm-label free functions /
// variables carrying the original mangled name (PLT address in
// the trailing comment), so placeholder classes in other repo
// headers cannot collide with them. CPed/CVehicle fields are
// reached by raw offset (Ped.h cannot be included: it carries
// its own CWeapon stand-in; offsets copied from Ped.h /
// Vehicle.h, TERAMATI there).

#include "Weapon.h"

#include <cmath>
#include <cstdlib>
#include <cstring>

#include "../Core/Entity.h"  // CEntity, CPlaceable, CMatrix
#include "../Core/General.h" // CGeneral::GetAngleBetweenPoints
#include "../Core/Timer.h"   // CTimer statics
#include "../Core/World.h"   // CWorld statics + line tests
#include "../Maths/Maths.h"  // CrossProduct, operator*

// ---- external functions (mangled name = asm label) ----
#define EXT(ret, name, mangled, args) \
    extern ret name args __asm__(mangled)

struct RwClump;
struct RwMatrixTag;
struct FxSystemBP_c;
struct FxPrtMult_c { float v[7]; }; // layout BELUM TERBUKTI

// CWeaponInfo layout stand-in (DWARF WeaponInfo.h:220, size
// 0x70, TERAMATI). Dedupe when CWeaponInfo is reversed; only
// the fields CWeapon touches are named, the rest is padding.
struct CWeaponInfoLayout {
    int32 m_eFireType;        // 0x00
    float m_fTargetRange;     // 0x04
    float m_fWeaponRange;     // 0x08
    int32 m_modelId;          // 0x0C
    int32 m_modelId2;         // 0x10
    int32 m_nWeaponSlot;      // 0x14
    int32 m_nFlags;           // 0x18
    int32 m_animGroup;        // 0x1C
    int16 m_nAmmo;            // 0x20
    int16 m_nDamage;          // 0x22
    CVector m_vecFireOffset;  // 0x24
    int32 m_SkillLevel;       // 0x30
    int32 m_nReqStatLevel;    // 0x34
    float m_fAccuracy;        // 0x38
    float m_fMoveSpeed;       // 0x3C
    float m_animLoopStart;    // 0x40
    float m_animLoopEnd;      // 0x44
    float m_animFireTime;     // 0x48
    float m_anim2LoopStart;   // 0x4C
    float m_anim2LoopEnd;     // 0x50
    float m_anim2FireTime;    // 0x54
    float m_animBreakoutTime; // 0x58
    float m_fSpeed;           // 0x5C
    float m_fRadius;          // 0x60
    float m_fLifeSpan;        // 0x64
    float m_fSpread;          // 0x68
    int16 m_nAimOffsetIndex;  // 0x6C
    int8 m_defaultCombo;      // 0x6E
    int8 m_nCombosAvailable;  // 0x6F
};
VALIDATE_SIZE(CWeaponInfoLayout, 0x70);
VALIDATE_OFFSET(CWeaponInfoLayout, m_nAmmo, 0x20);
VALIDATE_OFFSET(CWeaponInfoLayout, m_vecFireOffset, 0x24);
VALIDATE_OFFSET(CWeaponInfoLayout, m_fAccuracy, 0x38);
VALIDATE_OFFSET(CWeaponInfoLayout, m_nAimOffsetIndex, 0x6C);

// tAnimAimOffsets (DWARF WeaponInfo.h:217, size 0x18).
struct tAnimAimOffsets {
    float fAimFromX;            // 0x00
    float fAimFromZ;            // 0x04
    float fDuckAimX;            // 0x08
    float fDuckAimZ;            // 0x0C
    uint16 nReloadSampleA;      // 0x10
    uint16 nReloadSampleB;      // 0x12
    uint16 nReloadSampleCrouchedA; // 0x14
    uint16 nReloadSampleCrouchedB; // 0x16
};
VALIDATE_SIZE(tAnimAimOffsets, 0x18);

EXT(CWeaponInfoLayout*, ext_GetWeaponInfo,
    "_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea",
    (eWeaponType, int8)); // 0x21EA40
EXT(int32, ext_GetWeaponReloadTime,
    "_ZN11CWeaponInfo19GetWeaponReloadTimeEv",
    (CWeaponInfoLayout*)); // 0x21B360
EXT(void, ext_WeaponInfoInitialise, "_ZN11CWeaponInfo10InitialiseEv", ()); // 0x229A60
EXT(void, ext_WeaponInfoShutdown, "_ZN11CWeaponInfo8ShutdownEv", ());     // 0x21E390
EXT(void, ext_ShotInfoInitialise, "_ZN9CShotInfo10InitialiseEv", ());     // 0x21BEE0
EXT(void, ext_ShotInfoShutdown, "_ZN9CShotInfo8ShutdownEv", ());          // 0x230240
EXT(void, ext_ShotInfoUpdate, "_ZN9CShotInfo6UpdateEv", ());              // 0x22F4A0
EXT(void, ext_ExplosionInitialise, "_ZN10CExplosion10InitialiseEv", ());  // 0x224170
EXT(void, ext_ExplosionShutdown, "_ZN10CExplosion8ShutdownEv", ());       // 0x2276E0
EXT(void, ext_ExplosionUpdate, "_ZN10CExplosion6UpdateEv", ());           // 0x21DAF0
EXT(void, ext_ProjectileInfoInitialise,
    "_ZN15CProjectileInfo10InitialiseEv", ()); // 0x222940
EXT(void, ext_ProjectileInfoShutdown,
    "_ZN15CProjectileInfo8ShutdownEv", ()); // 0x230DB0
EXT(void, ext_ProjectileInfoUpdate, "_ZN15CProjectileInfo6UpdateEv", ()); // 0x2311D0
EXT(void, ext_BulletInfoInitialise, "_ZN11CBulletInfo10InitialiseEv", ()); // 0x2283D0
EXT(void, ext_BulletInfoShutdown, "_ZN11CBulletInfo8ShutdownEv", ());      // 0x2275F0
EXT(void, ext_BulletInfoUpdate, "_ZN11CBulletInfo6UpdateEv", ());          // 0x22AAA0
EXT(void, ext_ColModelRemoveCollisionVolumes,
    "_ZN9CColModel22RemoveCollisionVolumesEv", (CColModel*)); // 0x2249B0
EXT(void, ext_ColModelAllocateData, "_ZN9CColModel12AllocateDataEiiiiib",
    (CColModel*, int32, int32, int32, int32, int32, bool)); // 0x223C00

EXT(int8, ext_PedGetWeaponSkill, "_ZN4CPed14GetWeaponSkillE11eWeaponType",
    (CPed*, eWeaponType)); // 0x219A30
EXT(int8, ext_PedGetWeaponSkill2, "_ZN4CPed14GetWeaponSkillEv",
    (CPed*)); // 0x22D720
EXT(bool, ext_PedIsPlayer, "_ZNK4CPed8IsPlayerEv", (const CPed*)); // 0x228750
EXT(bool, ext_PedIsAlive, "_ZNK4CPed7IsAliveEv", (const CPed*));   // 0x226350
EXT(int32, ext_PedGetWeaponSlot, "_ZN4CPed13GetWeaponSlotE11eWeaponType",
    (CPed*, eWeaponType)); // 0x21B020
EXT(void, ext_PedGiveWeapon, "_ZN4CPed10GiveWeaponE11eWeaponTypejb",
    (CPed*, eWeaponType, uint32, bool)); // 0x224800
EXT(void, ext_PedSetCurrentWeapon, "_ZN4CPed16SetCurrentWeaponE11eWeaponType",
    (CPed*, eWeaponType)); // 0x220D90
EXT(void, ext_PedSay, "_ZN4CPed3SayEtjfhhh",
    (CPed*, uint16, uint32, float, uint8, uint8, uint8)); // 0x225D10
EXT(void, ext_PedGetBonePosition, "_ZN4CPed15GetBonePositionER5RwV3djb",
    (CPed*, CVector&, uint32, bool)); // 0x21C100
EXT(void, ext_PedGetTransformedBonePosition,
    "_ZN4CPed26GetTransformedBonePositionER5RwV3djb",
    (CPed*, CVector&, uint32, bool)); // 0x228AD0
EXT(uint8, ext_PedGetLocalDirection, "_ZN4CPed17GetLocalDirectionERK9CVector2D",
    (CPed*, const CVector2D&)); // 0x21D810
EXT(bool, ext_PedCanSeeEntity, "_ZN4CPed12CanSeeEntityEP7CEntityf",
    (CPed*, CEntity*, float)); // 0x21DC60
EXT(CPed*, ext_FindPlayerPed, "_Z13FindPlayerPedi", (int32)); // 0x227FC0
EXT(CVehicle*, ext_FindPlayerVehicle, "_Z17FindPlayerVehicleib",
    (int32, bool)); // 0x223B80

EXT(void, ext_BaseModelInfoAddRef, "_ZN14CBaseModelInfo6AddRefEv",
    (void*)); // 0x2314B0
EXT(void, ext_BaseModelInfoRemoveRef, "_ZN14CBaseModelInfo9RemoveRefEv",
    (void*)); // 0x21E630
EXT(CColModel*, ext_EntityGetColModel, "_ZN7CEntity11GetColModelEv",
    (CEntity*)); // 0x224040
EXT(bool, ext_EntityGetIsOnScreen, "_ZN7CEntity13GetIsOnScreenEv",
    (CEntity*)); // 0x224F50
EXT(void, ext_PlaceableAllocateMatrix, "_ZN10CPlaceable14AllocateMatrixEv",
    (CEntity*)); // 0x225610
EXT(void, ext_SimpleTransformUpdateMatrix,
    "_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix",
    (const void*, CMatrix*)); // 0x21A790

EXT(void, ext_AddAudioEvent, "_ZN23CAEPedWeaponAudioEntity13AddAudioEventEi",
    (void*, int32)); // 0x2244C0
EXT(void, ext_ReportCrime, "_ZN6CCrime11ReportCrimeE10eCrimeTypeP7CEntityP4CPed",
    (int32, CEntity*, CPed*)); // 0x21ED10
EXT(void, ext_IncrementStat, "_ZN6CStats13IncrementStatEtf",
    (uint16, float)); // 0x224570
EXT(float, ext_GetStatValue, "_ZN6CStats12GetStatValueEt", (uint16)); // 0x22A930
EXT(float, ext_GetPercentageProgress,
    "_ZN6CStats21GetPercentageProgressEv", ()); // 0x22A2C0
EXT(void, ext_UpdateStatsWhenWeaponHit,
    "_ZN6CStats24UpdateStatsWhenWeaponHitEi", (int32)); // 0x21F010
EXT(void*, ext_GetPad, "_ZN4CPad6GetPadEi", (int32));          // 0x22FA20
EXT(void, ext_PadClear, "_ZN4CPad5ClearEbb", (void*, bool, bool)); // 0x229680
EXT(void, ext_PadStartShake, "_ZN4CPad10StartShakeEshj",
    (void*, int16, uint8, uint32)); // 0x21E6B0
EXT(void, ext_PadStartShakeDistance, "_ZN4CPad19StartShake_DistanceEshfff",
    (void*, int16, uint8, float, float, float)); // 0x22D880
EXT(void, ext_CamShakeNoPos, "_Z13CamShakeNoPosP7CCameraf",
    (void*, float)); // 0x2290C0
EXT(bool, ext_Using3rdPersonMouseCam, "_ZN4CCam22Using3rdPersonMouseCamEv",
    (void*)); // 0x22E860
EXT(void, ext_GetTwoPlayerAimVector, "_ZN4CCam23Get_TwoPlayer_AimVectorER7CVector",
    (void*, CVector&)); // 0x2214D0
EXT(void, ext_Find3rdPersonCamTargetVector,
    "_ZN7CCamera28Find3rdPersonCamTargetVectorEf7CVectorRS0_S1_",
    (void*, float, CVector, CVector&, CVector&)); // 0x230000
EXT(bool, ext_CameraIsSphereVisible, "_ZN7CCamera15IsSphereVisibleERK7CVectorf",
    (void*, const CVector&, float)); // 0x226280

EXT(void, ext_HandleGunShot, "_ZN6CBirds13HandleGunShotEPK7CVectorS2_",
    (const CVector*, const CVector*)); // 0x21E290
EXT(void, ext_GunShotSetsOilOnFire,
    "_ZN8CShadows20GunShotSetsOilOnFireEPK7CVectorS2_",
    (const CVector*, const CVector*)); // 0x21FE90
EXT(void, ext_EventGunShotCtor, "_ZN13CEventGunShotC1EP7CEntity7CVectorS2_b",
    (void*, CEntity*, CVector, CVector, bool)); // 0x225CC0
EXT(void, ext_EventGunShotDtor, "_ZN13CEventGunShotD1Ev", (void*)); // 0x228470
EXT(void, ext_EventGunShotWhizzedByCtor,
    "_ZN22CEventGunShotWhizzedByC1EP7CEntityRK7CVectorS4_b",
    (void*, CEntity*, const CVector&, const CVector&, bool)); // 0x227390
EXT(void, ext_EventGunShotWhizzedByDtor,
    "_ZN22CEventGunShotWhizzedByD1Ev", (void*)); // 0x2311E0
EXT(void*, ext_GetEventGlobalGroup, "_Z19GetEventGlobalGroupv", ()); // 0x225430
EXT(void, ext_EventGroupAdd, "_ZN11CEventGroup3AddER6CEventb",
    (void*, void*, bool)); // 0x2196E0
EXT(void, ext_InterestingEventsAdd, "_ZN18CInterestingEvents3AddENS_5ETypeEP7CEntity",
    (void*, int32, CEntity*)); // 0x229860
EXT(void*, ext_GetTaskUseGun, "_ZNK16CPedIntelligence13GetTaskUseGunEv",
    (const void*)); // 0x222720
EXT(void*, ext_GetActiveTask, "_ZNK12CTaskManager13GetActiveTaskEv",
    (const void*)); // 0x22CB00
EXT(void*, ext_GetSimplestActiveTask,
    "_ZNK12CTaskManager21GetSimplestActiveTaskEv", (const void*)); // 0x21AC20

EXT(void, ext_AddBullet, "_ZN11CBulletInfo9AddBulletEP7CEntity11eWeaponType7CVectorS3_",
    (CEntity*, eWeaponType, CVector, CVector)); // 0x21A160
EXT(void, ext_AddShot, "_ZN9CShotInfo7AddShotEP7CEntity11eWeaponType7CVectorS3_",
    (CEntity*, eWeaponType, CVector, CVector)); // 0x22A560
EXT(void, ext_AddProjectile,
    "_ZN15CProjectileInfo13AddProjectileEP7CEntity11eWeaponType7CVectorfPS3_S1_",
    (CEntity*, eWeaponType, CVector, float, CVector*, CEntity*)); // 0x223F80
EXT(void, ext_RemoveNotAdd,
    "_ZN15CProjectileInfo12RemoveNotAddEP7CEntity11eWeaponType7CVector",
    (CEntity*, eWeaponType, CVector)); // 0x2278B0
EXT(bool, ext_IsLockedOn, "_ZN14CWeaponEffects10IsLockedOnEi", (int32)); // 0x22C680
EXT(bool, ext_TryToStartFireAtCoors,
    "_ZN13CCreepingFire21TryToStartFireAtCoorsE7CVectorabbf",
    (CVector, int8, bool, bool, float)); // 0x22D2C0
EXT(void, ext_PictureTaken, "_ZN8CPickups12PictureTakenEv", ()); // 0x22BCD0
EXT(bool, ext_CalcScreenCoors, "_ZN7CSprite15CalcScreenCoorsERK5RwV3dPS0_PfS4_bb",
    (const CVector&, CVector*, float*, float*, bool, bool)); // 0x22DB40
EXT(bool, ext_TestLineAgainstWater,
    "_ZN11CWaterLevel20TestLineAgainstWaterE7CVectorS0_PS0_",
    (CVector, CVector, CVector*)); // 0x224690
EXT(void, ext_AddLight, "_ZN12CPointLights8AddLightEh7CVectorS0_ffffhbP7CEntity",
    (uint8, CVector, CVector, float, float, float, float, uint8, bool,
     CEntity*)); // 0x223A80
EXT(void, ext_RegisterCorona,
    "_ZN8CCoronas14RegisterCoronaEyP7CEntityhhhhRK7CVectorffhhhhhfbfbfbb",
    (uint64, CEntity*, uint8, uint8, uint8, uint8, const CVector&,
     float, float, uint8, uint8, uint8, uint8, uint8, float, bool,
     float, bool, float, bool, bool)); // 0x22BA80

EXT(void*, ext_GetAnimHierarchyFromSkinClump,
    "_Z29GetAnimHierarchyFromSkinClumpP7RpClump", (RwClump*)); // 0x229320
EXT(int32, ext_RpHAnimIDGetIndex, "_Z17RpHAnimIDGetIndexP16RpHAnimHierarchyi",
    (void*, int32)); // 0x221740
EXT(void*, ext_RpHAnimHierarchyGetMatrixArray,
    "_Z30RpHAnimHierarchyGetMatrixArrayP16RpHAnimHierarchy",
    (void*)); // 0x21FAC0
EXT(void, ext_RwV3dTransformPoints, "_Z20RwV3dTransformPointsP5RwV3dPKS_iPK11RwMatrixTag",
    (CVector*, const CVector*, int32, const void*)); // 0x231990
EXT(void*, ext_AnimatePedColModelSkinned,
    "_ZN13CPedModelInfo25AnimatePedColModelSkinnedEP7RpClump",
    (void*, RwClump*)); // 0x22E310
EXT(int32, ext_ProcessColModels,
    "_ZN10CCollision16ProcessColModelsERK7CMatrixR9CColModelS2_S4_P9CColPointS6_Pfb",
    (const CMatrix&, CColModel&, const CMatrix&, CColModel&,
     CColPoint*, CColPoint*, float*, bool)); // 0x22F9D0
EXT(float, ext_DistToLine, "_ZN10CCollision10DistToLineEPK7CVectorS2_S2_",
    (const CVector*, const CVector*, const CVector*)); // 0x219CD0
EXT(bool, ext_ProcessLineSphere,
    "_ZN10CCollision17ProcessLineSphereERK8CColLineRK10CColSphereR9CColPointRf",
    (const CColLine&, const CColSphere&, CColPoint&, float&)); // 0x21A070
EXT(void, ext_CalculateTrianglePlanes,
    "_ZN10CCollision23CalculateTrianglePlanesEP9CColModel",
    (CColModel*)); // 0x219D70
EXT(bool, ext_TestLineTriangle,
    "_ZN10CCollision16TestLineTriangleERK8CColLinePK7CVectorRK12CColTriangleRK17CColTrianglePlane",
    (const CColLine&, const CVector*, const void*, const void*)); // 0x21DFF0
EXT(bool, ext_SurfaceInfosIsGlass, "_ZN14SurfaceInfos_c7IsGlassEj",
    (void*, uint32)); // 0x21E0A0
EXT(bool, ext_ProgressPanelDamage,
    "_ZN14CDamageManager19ProgressPanelDamageEh", (void*, uint8)); // 0x21ECF0
EXT(int32, ext_GetPanelStatus, "_ZNK14CDamageManager14GetPanelStatusEi",
    (const void*, int32)); // 0x22D100
EXT(void, ext_SetPanelDamage, "_ZN11CAutomobile14SetPanelDamageE7ePanelsb",
    (CEntity*, int32, bool)); // 0x2288F0
EXT(CMatrix&, ext_InvertMatrix, "_Z6InvertRK7CMatrixRS_",
    (const CMatrix&, CMatrix&)); // 0x228DC0
EXT(void, ext_MatrixCopyCtor, "_ZN7CMatrixC1ERKS_",
    (CMatrix*, const CMatrix&)); // 0x220CC0
EXT(void, ext_MatrixDtor, "_ZN7CMatrixD1Ev", (CMatrix*)); // 0x220820
EXT(void, ext_ColPointAssign, "_ZN9CColPointaSERKS_",
    (CColPoint*, const CColPoint&)); // 0x229990
EXT(void, ext_ColLineCtor, "_ZN8CColLineC1ERK7CVectorS2_",
    (CColLine*, const CVector&, const CVector&)); // 0x2281A0
EXT(void, ext_ColSphereSet, "_ZN10CColSphere3SetEfRK7CVectorhhh",
    (CColSphere*, float, const CVector&, uint8, uint8, uint8)); // 0x22B450

EXT(void, ext_FxKill, "_ZN10FxSystem_c4KillEv", (FxSystem_c*)); // 0x21C9C0
EXT(void, ext_FxPlay, "_ZN10FxSystem_c4PlayEv", (FxSystem_c*)); // 0x21B460
EXT(void, ext_FxPlayAndKill, "_ZN10FxSystem_c11PlayAndKillEv",
    (FxSystem_c*)); // 0x2263D0
EXT(void, ext_FxCopyParentMatrix, "_ZN10FxSystem_c16CopyParentMatrixEv",
    (FxSystem_c*)); // 0x22ADE0
EXT(void, ext_FxSetMatrix, "_ZN10FxSystem_c9SetMatrixEP11RwMatrixTag",
    (FxSystem_c*, RwMatrixTag*)); // 0x21B450
EXT(void, ext_FxSetMustCreatePrts, "_ZN10FxSystem_c17SetMustCreatePrtsEh",
    (FxSystem_c*, uint8)); // 0x21A020
EXT(void, ext_FxSetConstTime, "_ZN10FxSystem_c12SetConstTimeEhf",
    (FxSystem_c*, uint8, float)); // 0x22B990
EXT(void, ext_FxAddParticle,
    "_ZN10FxSystem_c11AddParticleEP5RwV3dS1_fP11FxPrtMult_cfffh",
    (FxSystem_c*, CVector*, CVector*, float, FxPrtMult_c*, float,
     float, float, uint8)); // 0x229450
EXT(void, ext_FxPrtMultCtor, "_ZN11FxPrtMult_cC1Efffffff",
    (FxPrtMult_c*, float, float, float, float, float, float,
     float)); // 0x2304E0
EXT(FxSystem_c*, ext_CreateFxSystem,
    "_ZN11FxManager_c14CreateFxSystemEPcP5RwV3dP11RwMatrixTagh",
    (void*, const char*, CVector*, RwMatrixTag*, uint8)); // 0x22FDB0
EXT(void, ext_CreateMatFromVec, "_ZN4Fx_c16CreateMatFromVecEP11RwMatrixTagP7CVectorS3_",
    (void*, RwMatrixTag*, CVector*, CVector*)); // 0x22D9A0
EXT(void, ext_TriggerGunshot, "_ZN4Fx_c14TriggerGunshotEP7CEntityR7CVectorS3_b",
    (void*, CEntity*, CVector&, CVector&, bool)); // 0x22A8D0
EXT(void, ext_TriggerBulletSplash, "_ZN4Fx_c19TriggerBulletSplashER7CVector",
    (void*, CVector&)); // 0x22AD80
EXT(void, ext_AddBlood, "_ZN4Fx_c8AddBloodER7CVectorS1_if",
    (void*, CVector&, CVector&, int32, float)); // 0x219970
EXT(void, ext_AddBulletImpact, "_ZN4Fx_c15AddBulletImpactER7CVectorS1_iif",
    (void*, CVector&, CVector&, int32, int32, float)); // 0x219B10
EXT(void, ext_AddTyreBurst, "_ZN4Fx_c12AddTyreBurstER7CVectorS1_",
    (void*, CVector&, CVector&)); // 0x224700
EXT(RwMatrixTag*, ext_RwMatrixCreate, "_Z14RwMatrixCreatev", ()); // 0x22F880
EXT(int32, ext_RwMatrixDestroy, "_Z15RwMatrixDestroyP11RwMatrixTag",
    (RwMatrixTag*)); // 0x21E4C0
EXT(void, ext_ReportBulletHit,
    "_ZN12CAudioEngine15ReportBulletHitEP7CEntityhR7CVectorf",
    (void*, CEntity*, uint8, CVector&, float)); // 0x22F610
EXT(void, ext_AddTrace, "_ZN13CBulletTraces8AddTraceEP7CVectorS1_iP7CEntity",
    (CVector*, CVector*, int32, CEntity*)); // 0x22BA00
EXT(void, ext_WasGlassHitByBullet, "_ZN6CGlass19WasGlassHitByBulletEP7CEntity7CVector",
    (CEntity*, CVector)); // 0x224190
EXT(void, ext_ObjectDamage,
    "_ZN7CObject12ObjectDamageEfP7CVectorS1_P7CEntity11eWeaponType",
    (CEntity*, float, CVector*, CVector*, CEntity*,
     eWeaponType)); // 0x22FD70
EXT(void, ext_VehicleInflictDamage,
    "_ZN8CVehicle13InflictDamageEP7CEntity11eWeaponTypef7CVector",
    (CVehicle*, CEntity*, eWeaponType, float, CVector)); // 0x222D80
EXT(CVector, ext_GetGasTankPosition, "_ZN8CVehicle18GetGasTankPositionEv",
    (CVehicle*)); // 0x22E290
EXT(float, ext_GetPlaneGunsAutoAimAngle,
    "_ZN8CVehicle24GetPlaneGunsAutoAimAngleEv", (CVehicle*)); // 0x21F090
EXT(void, ext_ApplyForce, "_ZN9CPhysical10ApplyForceE7CVectorS0_b",
    (CEntity*, CVector, CVector, bool)); // 0x22C2F0
EXT(void, ext_AddToMovingList, "_ZN9CPhysical15AddToMovingListEv",
    (CEntity*)); // 0x21B310
EXT(bool, ext_AreInSameGroup, "_ZN10CPedGroups14AreInSameGroupEPK4CPedS2_",
    (const CPed*, const CPed*)); // 0x229000
EXT(bool, ext_Blood, "_ZN13CLocalisation5BloodEv", ()); // 0x21B1F0
EXT(bool, ext_KickingWhenDown, "_ZN13CLocalisation15KickingWhenDownEv",
    ()); // 0x221840
EXT(void, ext_EventVehicleDamageCtor,
    "_ZN19CEventVehicleDamageC2EP8CVehicleP7CEntity11eWeaponType",
    (void*, CVehicle*, CEntity*, eWeaponType)); // 0x227600
EXT(void, ext_EventVehicleDamageDtor, "_ZN19CEventVehicleDamageD2Ev",
    (void*)); // 0x2297A0
EXT(void, ext_PedDamageResponseCalculatorCtor,
    "_ZN28CPedDamageResponseCalculatorC1EPK7CEntityf11eWeaponType14ePedPieceTypesb",
    (void*, const CEntity*, float, eWeaponType, ePedPieceTypes,
     bool)); // 0x230C00
EXT(void, ext_PedDamageResponseCalculatorDtor,
    "_ZN28CPedDamageResponseCalculatorD1Ev", (void*)); // 0x2299B0
EXT(void, ext_ComputeDamageResponse,
    "_ZN28CPedDamageResponseCalculator21ComputeDamageResponseEP4CPedR18CPedDamageResponseb",
    (void*, CPed*, void*, bool)); // 0x21B5F0
EXT(void, ext_EventDamageCtor,
    "_ZN12CEventDamageC1EP7CEntityj11eWeaponType14ePedPieceTypeshbb",
    (void*, CEntity*, uint32, eWeaponType, ePedPieceTypes, uint8,
     bool, bool)); // 0x228480
EXT(void, ext_EventDamageDtor, "_ZN12CEventDamageD1Ev", (void*)); // 0x226790
EXT(bool, ext_EventDamageAffectsPed, "_ZNK12CEventDamage10AffectsPedEP4CPed",
    (const void*, CPed*)); // 0x22B660
EXT(void, ext_ComputeDeathAnim, "_ZN12CEventDamage16ComputeDeathAnimEP4CPedb",
    (void*, CPed*, bool)); // 0x220EF0
EXT(void, ext_ComputeDamageAnim, "_ZN12CEventDamage17ComputeDamageAnimEP4CPedb",
    (void*, CPed*, bool)); // 0x22D900
EXT(void*, ext_BlendAnimation,
    "_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf",
    (RwClump*, int32, int32, float)); // 0x227A90
EXT(void*, ext_AddAnimation,
    "_ZN12CAnimManager12AddAnimationEP7RpClump12AssocGroupId11AnimationId",
    (RwClump*, int32, int32)); // 0x219800
EXT(void*, ext_RpAnimBlendClumpGetAssociation,
    "_Z30RpAnimBlendClumpGetAssociationP7RpClumpj",
    (RwClump*, uint32)); // 0x22FCA0
EXT(void*, ext_RpAnimBlendClumpGetFirstAssociation,
    "_Z35RpAnimBlendClumpGetFirstAssociationP7RpClumpj",
    (RwClump*, uint32)); // 0x21FF70
EXT(void, ext_AnimBlendAssociationSetCurrentTime,
    "_ZN21CAnimBlendAssociation14SetCurrentTimeEf",
    (void*, float)); // 0x221230
EXT(bool, ext_ThisPedShouldBeKilledForFrenzy,
    "_ZN7CDarkel30ThisPedShouldBeKilledForFrenzyEPK4CPed",
    (const CPed*)); // 0x22B550
EXT(bool, ext_ThisVehicleShouldBeKilledForFrenzy,
    "_ZN7CDarkel34ThisVehicleShouldBeKilledForFrenzyEPK8CVehicle",
    (const CVehicle*)); // 0x222B80
EXT(const char*, ext_CurrentMissionName,
    "_ZN11CTheScripts18CurrentMissionNameEv", ()); // 0x22CAC0

// ---- external variables ----
extern void* ext_ms_modelInfoPtrs[]
    __asm__("_ZN10CModelInfo16ms_modelInfoPtrsE"); // 0xBC3Bxx
extern tAnimAimOffsets ext_ms_aWeaponAimOffsets[]
    __asm__("_ZN11CWeaponInfo20ms_aWeaponAimOffsetsE");
extern uint8 ext_m_aCheatsActive[] __asm__("_ZN6CCheat15m_aCheatsActiveE");
extern void* ext_ms_pPedPool __asm__("_ZN6CPools11ms_pPedPoolE");
extern void* ext_ms_pVehiclePool __asm__("_ZN6CPools15ms_pVehiclePoolE");
extern void* ext_ms_pObjectPool __asm__("_ZN6CPools14ms_pObjectPoolE");
extern int32 ext_MoonSize __asm__("_ZN8CCoronas8MoonSizeE");
extern CVehicle* ext_m_pTappedGasTankVehicle
    __asm__("_ZN8CVehicle23m_pTappedGasTankVehicleE");
extern float ext_m_fDNBalanceParam
    __asm__("_ZN25CCustomBuildingDNPipeline17m_fDNBalanceParamE");
extern void* ext_EventVehicleDamageWeaponVtable
    __asm__("_ZTV25CEventVehicleDamageWeapon");

extern char ext_TheCamera[] __asm__("TheCamera");       // 0xBBA8D0
extern char ext_AudioEngine[] __asm__("AudioEngine");   // 0xBB65F8
extern char ext_g_fx[] __asm__("g_fx");                 // 0xA062A8
extern char ext_g_fxMan[] __asm__("g_fxMan");           // 0xA06380
extern char ext_g_InterestingEvents[] __asm__("g_InterestingEvents");
extern char ext_g_surfaceInfos[] __asm__("g_surfaceInfos");
extern char ext_g_LoadMonitor[] __asm__("g_LoadMonitor");
extern char ext_RsGlobal[] __asm__("RsGlobal");         // 0xC9B320
extern char ext_gCrossHair[] __asm__("gCrossHair");     // 0xD2B070
// .data initial values TERAMATI (see header/report).
extern float ext_SHOTGUN_SPREAD_RATE __asm__("SHOTGUN_SPREAD_RATE"); // 0.05f
extern int32 ext_SHOTGUN_NUM_PELLETS __asm__("SHOTGUN_NUM_PELLETS"); // 15
extern int32 ext_SPAS_NUM_PELLETS __asm__("SPAS_NUM_PELLETS");       // 8
extern float ext_PELLET_COL_SCALE_RATIO_MULT
    __asm__("PELLET_COL_SCALE_RATIO_MULT"); // 1.3f
// Definisi storage TU ini (audit adapter dua-sisi):
// sebelumnya hanya extern di semua TU, sehingga referensi
// rev mengikat objek libGTASA.so asli dan rev_<nama>
// adapter tidak ada. Ukuran/alamat/init symtab+.data asli
// persis (TERAMATI); .bss nol.
float PELLET_COL_SCALE_RATIO_MULTStorage
    __asm__("PELLET_COL_SCALE_RATIO_MULT") = 1.3f; // 0x88F6AC .data
extern float ext_fPlayerAimScale __asm__("fPlayerAimScale");         // 0.75f
extern float ext_fPlayerAimScaleDist __asm__("fPlayerAimScaleDist"); // 5.0f
extern float ext_fPlayerAimRotRate __asm__("fPlayerAimRotRate");

namespace {

// Raw-offset field access for CPed/CVehicle/CCamera etc.
template <typename T>
T& At(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
template <typename T>
const T& At(const void* base, std::size_t offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

// CEntityInfo byte at +0x5A: nType low 3 bits, nStatus high 5
// (Entity.h, TERAMATI). Type 2 = vehicle, 3 = ped (INFERENSI
// there, confirmed by every use below).
uint8 EntType(const CEntity* e) { return At<uint8>(e, 0x5A) & 7; }
uint8 EntStatus(const CEntity* e) { return At<uint8>(e, 0x5A) >> 3; }
bool IsPed(const CEntity* e) { return e && EntType(e) == 3; }

// GetPosition(): m_pMat->t when allocated, else m_transform
// (inlined everywhere in the original, TERAMATI).
CVector& Pos(CEntity* e) {
    CMatrix* mat = At<CMatrix*>(e, 0x18);
    if (mat)
        return *reinterpret_cast<CVector*>(&mat->tx);
    return At<CVector>(e, 0x8);
}

// GetMatrix(): allocate + update from simple transform when
// missing (inlined pattern, TERAMATI).
CMatrix* EnsureMatrix(CEntity* e) {
    CMatrix* mat = At<CMatrix*>(e, 0x18);
    if (!mat) {
        ext_PlaceableAllocateMatrix(e);
        ext_SimpleTransformUpdateMatrix(
            static_cast<char*>(static_cast<void*>(e)) + 8,
            At<CMatrix*>(e, 0x18));
        mat = At<CMatrix*>(e, 0x18);
    }
    return mat;
}

// Heading: simple-transform heading, else atan2(-xy, yy)
// (inlined pattern, TERAMATI).
float Heading(CEntity* e) {
    CMatrix* mat = At<CMatrix*>(e, 0x18);
    if (!mat)
        return At<float>(e, 0x14);
    return std::atan2(-mat->xy, mat->yy);
}

float Dist(const CVector& a, const CVector& b) {
    float dx = a.x - b.x, dy = a.y - b.y, dz = a.z - b.z;
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}

// CCamera fields by offset (Camera.h not includable here
// without its own stand-ins; offsets TERAMATI from use):
// +0x5F active cam index (uint8), cams stride 0x228 from
// +0x178; per-cam: mode int16 +0x186-0x178=0x0E... the code
// below uses the absolute offsets the disassembly uses:
// mode at TheCamera + idx*0x228 + 0x186, front vector at
// +0x2E0, source at +0x2EC (both relative to TheCamera with
// the same idx*0x228 term). Field names BELUM TERBUKTI.
char* CamBase() {
    return ext_TheCamera +
           static_cast<std::size_t>(At<uint8>(ext_TheCamera, 0x5F)) *
               0x228;
}
int16 CamMode() { return At<int16>(CamBase(), 0x186); }
CVector& CamFront() { return At<CVector>(CamBase(), 0x2E0); }
CVector& CamSource() { return At<CVector>(CamBase(), 0x2EC); }


CWeaponInfoLayout* Info(eWeaponType type, int8 skill) {
    return ext_GetWeaponInfo(type, skill);
}

// Reload clip from total: min(total, info ammo) with unsigned
// compare (TERAMATI quirk: negative clip size wins).
int32 ClipFromTotal(int32 total, const CWeaponInfoLayout* info) {
    if (static_cast<uint32>(info->m_nAmmo) <=
        static_cast<uint32>(total))
        return info->m_nAmmo;
    return total;
}

void ReportCrimeFor(CEntity* owner, int32 crimeVehicle,
                    int32 crimePed) {
    // Pattern in FireSniper/FireProjectile: vehicle -> driver,
    // ped -> itself. Crime ids differ per caller (TERAMATI).
    uint8 type = EntType(owner);
    if (type == 2) {
        CPed* driver = At<CPed*>(owner, 0x5A0); // CVehicle::pDriver
        if (driver)
            ext_ReportCrime(crimeVehicle, owner, driver);
    } else if (type == 3) {
        ext_ReportCrime(crimePed, owner,
                        reinterpret_cast<CPed*>(owner));
    }
}

} // namespace

// ---- statics ----
bool CWeapon::ms_bPhotographHasBeenTaken = false;
bool CWeapon::ms_bTakePhoto = false;
int32 CWeapon::m_nTakePhotoFrames = 0;
CColModel CWeapon::ms_PelletTestCol;
float CWeapon::ms_fExtinguisherAimAngle = -0.34906587f;

// 0x7009C0
CWeapon::CWeapon(eWeaponType type, int32 ammo) {
    if (ammo > 99999)
        ammo = 99999;
    m_eWeaponType = type;
    m_eState = WEAPONSTATE_READY;
    m_nAmmoInClip = 0;
    m_nAmmoTotal = ammo;
    if (ammo != 0)
        m_nAmmoInClip = ClipFromTotal(ammo, Info(type, 1));
    m_nTimer = 0;
    m_bFirstPersonWeaponModeSelected = false;
    m_bDontPlaceInHand = false;
    m_pWeaponFxSys = nullptr;
}

// 0x700A2C
void CWeapon::Reload(CPed* ped) {
    if (m_nAmmoTotal != 0) {
        int8 skill = ped ? ext_PedGetWeaponSkill(ped, m_eWeaponType)
                         : int8(1);
        m_nAmmoInClip =
            ClipFromTotal(m_nAmmoTotal, Info(m_eWeaponType, skill));
    }
}

// 0x700A8C
void CWeapon::InitialiseWeapons() {
    ext_WeaponInfoInitialise();
    ext_ShotInfoInitialise();
    ext_ExplosionInitialise();
    ext_ProjectileInfoInitialise();
    ext_BulletInfoInitialise();
    ms_bPhotographHasBeenTaken = false;
    ms_bTakePhoto = false;
}

// 0x700AC8. Tail-calls CColModel::RemoveCollisionVolumes on
// ms_PelletTestCol (TERAMATI; not the dtor).
void CWeapon::ShutdownWeapons() {
    ext_WeaponInfoShutdown();
    ext_ShotInfoShutdown();
    ext_ExplosionShutdown();
    ext_ProjectileInfoShutdown();
    ext_BulletInfoShutdown();
    ext_ColModelRemoveCollisionVolumes(&ms_PelletTestCol);
}

// 0x700AF4
void CWeapon::UpdateWeapons() {
    ext_ShotInfoUpdate();
    ext_ExplosionUpdate();
    ext_ProjectileInfoUpdate();
    ext_BulletInfoUpdate();
}

// 0x700B10. Quirk: m_bFirstPersonWeaponModeSelected is NOT
// cleared here (only m_bDontPlaceInHand), TERAMATI.
void CWeapon::Initialise(eWeaponType type, int32 ammo, CPed* ped) {
    if (ammo > 99999)
        ammo = 99999;
    m_eWeaponType = type;
    m_eState = WEAPONSTATE_READY;
    m_nAmmoInClip = 0;
    m_nAmmoTotal = ammo;
    if (ammo != 0) {
        int8 skill = ped ? ext_PedGetWeaponSkill(ped, type) : int8(1);
        m_nAmmoInClip = ClipFromTotal(ammo, Info(type, skill));
    }
    m_nTimer = 0;
    int32 modelId = Info(m_eWeaponType, 1)->m_modelId;
    int32 modelId2 = Info(m_eWeaponType, 1)->m_modelId2;
    if (modelId != -1)
        ext_BaseModelInfoAddRef(ext_ms_modelInfoPtrs[modelId]);
    if (modelId2 != -1)
        ext_BaseModelInfoAddRef(ext_ms_modelInfoPtrs[modelId2]);
    m_pWeaponFxSys = nullptr;
    m_bDontPlaceInHand = false;
}

// 0x700BF0
void CWeapon::Shutdown() {
    int32 modelId = Info(m_eWeaponType, 1)->m_modelId;
    if (modelId != -1)
        ext_BaseModelInfoRemoveRef(ext_ms_modelInfoPtrs[modelId]);
    int32 modelId2 = Info(m_eWeaponType, 1)->m_modelId2;
    if (modelId2 != -1)
        ext_BaseModelInfoRemoveRef(ext_ms_modelInfoPtrs[modelId2]);
    m_nTimer = 0;
    m_eWeaponType = WEAPONTYPE_UNARMED;
    m_eState = WEAPONSTATE_READY;
    m_nAmmoInClip = 0;
    m_nAmmoTotal = 0;
}

// 0x707C18. Quirk (TERAMATI disasm cmp #0x12): type 18's effect
// is never killed here. 18 is WEAPONTYPE_MOLOTOV in the enum
// (teargas is 17); the literal is kept to match the original.
void CWeapon::StopWeaponEffect() {
    if (m_pWeaponFxSys && m_eWeaponType != 18) {
        ext_FxKill(m_pWeaponFxSys);
        m_pWeaponFxSys = nullptr;
    }
}

// 0x707C50. Quirk: frame counter decremented via float.
void CWeapon::StaticUpdate() {
    if (ms_bTakePhoto || m_nTakePhotoFrames > 0) {
        float frames = static_cast<float>(m_nTakePhotoFrames - 1);
        if (frames <= 0.0f)
            frames = 0.0f;
        m_nTakePhotoFrames = static_cast<int32>(frames);
        if (m_nTakePhotoFrames == 0)
            ms_bTakePhoto = false;
    }
}

// 0x707F34
bool CWeapon::IsTypeMelee() const {
    return Info(m_eWeaponType, 1)->m_eFireType == 0;
}

// 0x707F5C. Mask TERAMATI: types 25,27,30,31,33,34,37.
bool CWeapon::IsType2Handed() {
    uint32 t = static_cast<uint32>(m_eWeaponType) - 25;
    if (t < 13)
        return (0x1365u >> t) & 1;
    return false;
}

// 0x707F88. Mask TERAMATI: types 16,17,18,21,39.
bool CWeapon::IsTypeProjectile() {
    uint32 t = static_cast<uint32>(m_eWeaponType) - 16;
    if (t < 24)
        return (0x800027u >> t) & 1;
    return false;
}

// 0x707FEC / 0x707FB8. Quirk: types outside 9..46 return true.
bool CWeapon::CanBeUsedFor2Player(eWeaponType type) {
    uint32 t = static_cast<uint32>(type) - 9;
    if (t < 38)
        return (0x1FF0FFF3FEull >> t) & 1;
    return true;
}
bool CWeapon::CanBeUsedFor2Player() {
    return CanBeUsedFor2Player(m_eWeaponType);
}

// 0x70869C. Mask TERAMATI: melee/parachute-ish types need no ammo.
bool CWeapon::HasWeaponAmmoToBeUsed() {
    uint32 t = static_cast<uint32>(m_eWeaponType);
    if (t < 47 && ((0x400000007F3Full >> t) & 1))
        return true;
    return m_nAmmoTotal != 0;
}

// 0x700C64
bool CWeapon::Fire(CEntity* owner, CVector* origin, CVector* muzzle,
                   CEntity* target, CVector* targetPos,
                   CVector* altPos) {
    CPed* pedOwner = IsPed(owner) ? reinterpret_cast<CPed*>(owner)
                                  : nullptr;
    // TERAMATI batch40 A/B: orig Fire memanggil
    // GetWeaponInfo(type, 1) tanpa GetWeaponSkill PLT
    // (log @1 Info(22,1), rev lama Skill dulu).
    CWeaponInfoLayout* info = Info(m_eWeaponType, int8(1));
    CVector localOrigin;
    if (!origin) {
        // Quirk: origin and muzzle both become matrix*(0,0,0.6).
        localOrigin = CVector(0.0f, 0.0f, 0.6f);
        localOrigin = *EnsureMatrix(owner) * localOrigin;
        origin = &localOrigin;
        muzzle = &localOrigin;
    }
    if (m_bFirstPersonWeaponModeSelected) {
        // Heading rad -> deg -> rad with truncated constants
        // (TERAMATI quirk), then offset origin sideways 0.15.
        float angle = Heading(owner) * 180.0f / 3.1415927f *
                      0.017453216f;
        origin->x -= 0.15f * std::sin(angle);
        origin->y += 0.15f * std::cos(angle);
    }
    if (m_eState > WEAPONSTATE_FIRING)
        return false;
    if (m_nAmmoInClip < 1) {
        if (m_nAmmoTotal < 1)
            return false;
        m_nAmmoInClip =
            ClipFromTotal(m_nAmmoTotal, Info(m_eWeaponType, 1));
    }
    bool setTimerFromAnim = true; // bVar3
    bool fired = true;
    switch (m_eWeaponType) {
    case WEAPONTYPE_GRENADE:
    case WEAPONTYPE_TEARGAS:
    case WEAPONTYPE_MOLOTOV:
    case WEAPONTYPE_REMOTE_SATCHEL_CHARGE: {
        float force;
        if (!targetPos) {
            force = (ext_FindPlayerPed(-1) == pedOwner && pedOwner)
                        ? At<float>(At<void*>(owner, 0x540), 0x38) /
                              26.666666f
                        : 0.3f;
            fired = FireProjectile(owner, muzzle, target, nullptr,
                                   force);
        } else {
            force = (Dist(*targetPos, Pos(owner)) - 10.0f) * 0.1f;
            if (force <= 0.2f)
                force = 0.2f;
            if (force > 1.0f)
                force = 1.0f;
            fired = FireProjectile(owner, muzzle, target, targetPos,
                                   force);
        }
        if (!fired)
            return m_eWeaponType == WEAPONTYPE_UNARMED ||
                   m_eWeaponType == WEAPONTYPE_SHOVEL;
        break;
    }
    case WEAPONTYPE_PISTOL:
    case WEAPONTYPE_PISTOL_SILENCED:
    case WEAPONTYPE_DESERT_EAGLE:
    case WEAPONTYPE_MICRO_UZI:
    case WEAPONTYPE_MP5:
    case WEAPONTYPE_AK47:
    case WEAPONTYPE_M4:
    case WEAPONTYPE_TEC9:
    case WEAPONTYPE_COUNTRYRIFLE:
    case WEAPONTYPE_MINIGUN:
        if (!pedOwner) {
            FireInstantHit(owner, origin, muzzle, target, targetPos,
                           altPos, false, true);
            break;
        }
        if (At<int32>(owner, 0x720) == 0 &&
            (CamMode() == 0x2D || CamMode() == 0x22)) {
            if (!FireM16_1stPerson(pedOwner))
                return false;
            break;
        }
        FireInstantHit(owner, origin, muzzle, target, targetPos,
                       altPos, false, true);
        if (!(At<uint8>(owner, 0x585) & 1)) {
            setTimerFromAnim = false;
            break;
        }
        {
            void* task = ext_GetActiveTask(
                static_cast<char*>(At<void*>(owner, 0x538)) + 8);
            if (task) {
                using GetTypeFn = int32 (*)(void*);
                auto getType = reinterpret_cast<GetTypeFn>(
                    At<void*>(At<void*>(task, 0), 0x28));
                if (getType(task) == 0x3FE)
                    setTimerFromAnim = false;
            }
        }
        break;
    case WEAPONTYPE_SHOTGUN:
    case WEAPONTYPE_SAWNOFF_SHOTGUN:
    case WEAPONTYPE_SPAS12_SHOTGUN:
        FireInstantHit(owner, origin, muzzle, target, targetPos,
                       altPos, false, true);
        break;
    case WEAPONTYPE_SNIPERRIFLE:
        if (!pedOwner || At<int32>(owner, 0x720) != 0 ||
            CamMode() != 7) {
            FireInstantHit(owner, origin, muzzle, target, targetPos,
                           nullptr, false, true);
            break;
        }
        if (!FireSniper(pedOwner, target, targetPos))
            return false;
        break;
    case WEAPONTYPE_ROCKETLAUNCHER:
    case WEAPONTYPE_ROCKETLAUNCHER_HS: {
        if (!pedOwner || (!target && !targetPos)) {
            fired = FireProjectile(owner, muzzle, target, targetPos,
                                   0.0f);
        } else {
            CVector point = target ? Pos(target) : *targetPos;
            if (Dist(point, Pos(owner)) > 8.0f ||
                ext_PedIsPlayer(pedOwner)) {
                fired = FireProjectile(owner, muzzle, target,
                                       targetPos, 0.0f);
            } else {
                return false;
            }
        }
        if (!fired)
            return false;
        break;
    }
    case WEAPONTYPE_FLAMETHROWER:
    case WEAPONTYPE_SPRAYCAN:
    case WEAPONTYPE_EXTINGUISHER:
        FireAreaEffect(owner, muzzle, target, targetPos);
        setTimerFromAnim = false;
        break;
    case WEAPONTYPE_DETONATOR:
        CWorld::UseDetonator(owner);
        m_nAmmoInClip = 1;
        m_nAmmoTotal = 1;
        break;
    case WEAPONTYPE_CAMERA:
        if (!TakePhotograph(owner, muzzle))
            return false;
        break;
    default:
        break;
    }

    bool isPlayer = false;
    bool countAmmoStat = false; // bVar4
    bool skipSatchel = false;
    if (pedOwner) {
        if (m_eWeaponType != WEAPONTYPE_CAMERA) {
            At<uint64>(owner, 0x584) |= 0x10000;
            isPlayer = ext_PedIsPlayer(pedOwner);
        }
        ext_AddAudioEvent(static_cast<char*>(static_cast<void*>(owner)) +
                              0x470,
                          0x91);
        if (target && isPlayer) {
            if (!IsPed(target)) {
                isPlayer = true;
            } else if (m_eWeaponType != WEAPONTYPE_PISTOL_SILENCED) {
                ext_PedSay(pedOwner, 0xB6, 200, 1.0f, 0, 0, 0);
                isPlayer = true;
            } else {
                ext_IncrementStat(0x7E, 1.0f);
                countAmmoStat = true;
                skipSatchel = true;
            }
        }
    }
    if (!skipSatchel) {
        bool statCheck = true;
        if (m_eWeaponType == WEAPONTYPE_REMOTE_SATCHEL_CHARGE) {
            ext_PedGiveWeapon(pedOwner, WEAPONTYPE_DETONATOR, 1, true);
            int32 slot = ext_PedGetWeaponSlot(
                pedOwner, WEAPONTYPE_REMOTE_SATCHEL_CHARGE);
            // Weapon slots array at CPed+0x730, stride 0x20.
            CWeapon* slots = reinterpret_cast<CWeapon*>(
                static_cast<char*>(static_cast<void*>(owner)) + 0x730);
            if (slots[slot].m_nAmmoTotal <= 1) {
                int32 detSlot = ext_PedGetWeaponSlot(
                    pedOwner, WEAPONTYPE_DETONATOR);
                slots[detSlot].m_eState = WEAPONSTATE_READY;
                ext_PedSetCurrentWeapon(pedOwner,
                                        WEAPONTYPE_DETONATOR);
                countAmmoStat = false;
                statCheck = isPlayer;
            }
        }
        if (statCheck) {
            if (!isPlayer) {
                countAmmoStat = false;
            } else {
                countAmmoStat = true;
                uint32 t = static_cast<uint32>(m_eWeaponType);
                if (t < 41) {
                    if ((0x47FFC00000ull >> t) & 1)
                        ext_IncrementStat(0x7E, 1.0f);
                    else if ((0x198000D0000ull >> t) & 1)
                        ext_IncrementStat(0x7F, 1.0f);
                }
            }
        }
    }

    if (!ext_m_aCheatsActive[0x50]) {
        if (m_nAmmoInClip > 0)
            m_nAmmoInClip--;
        if (m_nAmmoTotal > 0 &&
            (countAmmoStat || m_nAmmoTotal < 25000) &&
            (!countAmmoStat ||
             ext_GetPercentageProgress() < 100.0f ||
             m_eWeaponType == WEAPONTYPE_DETONATOR))
            m_nAmmoTotal--;
    }
    m_eState = WEAPONSTATE_FIRING;
    if (m_nAmmoInClip == 0) {
        if (m_nAmmoTotal == 0) {
            if (CamMode() == 0x2E) {
                ext_PadClear(ext_GetPad(0), false, true);
                return true;
            }
        } else {
            m_eState = WEAPONSTATE_RELOADING;
            m_nTimer = CTimer::m_snTimeInMilliseconds +
                       ext_GetWeaponReloadTime(info);
            if (ext_FindPlayerPed(-1) == pedOwner && pedOwner &&
                At<uint8>(&CWorld::Players[CWorld::PlayerInFocus],
                          0x189)) {
                int32 reload = ext_GetWeaponReloadTime(info);
                int32 quarter = reload + 3;
                if (reload > -1)
                    quarter = reload;
                m_nTimer = CTimer::m_snTimeInMilliseconds +
                           (quarter >> 2);
            }
        }
        return true;
    }
    if (setTimerFromAnim) {
        int32 delay = m_eWeaponType == WEAPONTYPE_CAMERA
                          ? 0x44C
                          : static_cast<int32>(
                                (info->m_animLoopEnd -
                                 info->m_animLoopStart) *
                                900.0f);
        m_nTimer = CTimer::m_snTimeInMilliseconds + delay;
    } else {
        m_nTimer = CTimer::m_snTimeInMilliseconds;
    }
    return true;
}

// 0x702B20. target/targetPos unused in this build (TERAMATI).
bool CWeapon::FireSniper(CPed* owner, CEntity* /*target*/,
                         CVector* /*targetPos*/) {
    if (ext_FindPlayerPed(-1) == owner) {
        uint16 mode = static_cast<uint16>(CamMode());
        if (mode > 0x34)
            return false;
        if (!((0x18458400000180ull >> mode) & 1))
            return false;
    }
    Info(m_eWeaponType, 1); // result discarded in original
    CVector dir = CamFront();
    CVector source = CamSource();
    if (0.997f < dir.y * -0.9894f + dir.x * 0.0f + 0.145f * dir.z)
        ext_MoonSize = (ext_MoonSize + 1) & 7;
    dir.Normalise();
    dir.x *= 16.0f;
    dir.y *= 16.0f;
    dir.z *= 16.0f;
    ext_AddBullet(reinterpret_cast<CEntity*>(owner), m_eWeaponType,
                  source, dir);
    if (static_cast<uint32>(At<int32>(owner, 0x720)) < 2) {
        void* pad = ext_GetPad(At<int32>(owner, 0x720));
        CVector playerPos = Pos(reinterpret_cast<CEntity*>(ext_FindPlayerPed(-1)));
        ext_PadStartShakeDistance(pad, 0xF0, 0x80, playerPos.x,
                                  playerPos.y, playerPos.z);
        ext_CamShakeNoPos(ext_TheCamera, 0.2f);
    }
    ReportCrimeFor(reinterpret_cast<CEntity*>(owner), 1, 1);
    alignas(8) char gunShot[0x80];
    // dir is front normalised * 16; event end is source +
    // 40 * front (TERAMATI).
    CVector end(source.x + 40.0f * (dir.x / 16.0f),
                source.y + 40.0f * (dir.y / 16.0f),
                source.z + 40.0f * (dir.z / 16.0f));
    ext_EventGunShotCtor(
        gunShot, reinterpret_cast<CEntity*>(owner), source, end,
        m_eWeaponType == WEAPONTYPE_PISTOL_SILENCED ||
            m_eWeaponType == WEAPONTYPE_TEARGAS);
    ext_EventGroupAdd(ext_GetEventGlobalGroup(), gunShot, false);
    dir.Normalise();
    CVector whizzEnd(source.x + 40.0f * dir.x,
                     source.y + 40.0f * dir.y,
                     source.z + 40.0f * dir.z);
    alignas(8) char whizzed[0x80];
    ext_EventGunShotWhizzedByCtor(
        whizzed, reinterpret_cast<CEntity*>(owner), source,
        whizzEnd,
        m_eWeaponType == WEAPONTYPE_PISTOL_SILENCED ||
            m_eWeaponType == WEAPONTYPE_TEARGAS);
    ext_EventGroupAdd(ext_GetEventGlobalGroup(), whizzed, false);
    ext_InterestingEventsAdd(ext_g_InterestingEvents, 0x16,
                             reinterpret_cast<CEntity*>(owner));
    ext_EventGunShotWhizzedByDtor(whizzed);
    ext_EventGunShotDtor(gunShot);
    return true;
}

// 0x702E54
bool CWeapon::FireM16_1stPerson(CPed* owner) {
    uint16 mode = static_cast<uint16>(CamMode());
    if (mode > 0x34)
        return false;
    if (!((0x18658400000180ull >> mode) & 1))
        return false;
    CWeaponInfoLayout* info = Info(m_eWeaponType, 1);
    CVector start = CamSource();
    CVector front = CamFront();
    float range = info->m_fWeaponRange;
    CVector end(start.x + range * front.x * 3.0f,
                start.y + range * front.y * 3.0f,
                start.z + range * front.z * 3.0f);
    CWorld::bIncludeDeadPeds = 1;
    CWorld::bIncludeCarTyres = 1;
    CWorld::bIncludeBikers = 1;
    CWorld::pIgnoreEntity = reinterpret_cast<CEntity*>(owner);
    ext_HandleGunShot(&start, &end);
    ext_GunShotSetsOilOnFire(&start, &end);
    CColPoint colPoint;
    CEntity* hit = nullptr;
    if (CWorld::ProcessLineOfSight(start, end, colPoint, hit, true,
                                   true, true, true, true, false,
                                   false, true))
        CheckForShootingVehicleOccupant(&hit, &colPoint,
                                        m_eWeaponType, start, end);
    CWorld::bIncludeDeadPeds = 0;
    CWorld::bIncludeCarTyres = 0;
    CWorld::bIncludeBikers = 0;
    CWorld::pIgnoreEntity = nullptr;
    if (hit) {
        float dx = colPoint.m_vecPosition.x - start.x;
        float dy = colPoint.m_vecPosition.y - start.y;
        float mult = TargetWeaponRangeMultiplier(
            hit, reinterpret_cast<CEntity*>(owner));
        if (std::sqrt(dx * dx + dy * dy) > mult * range)
            hit = nullptr;
    }
    DoBulletImpact(reinterpret_cast<CEntity*>(owner), hit, &start,
                   &end, &colPoint, 0);
    if (static_cast<uint32>(At<int32>(owner, 0x720)) < 2) {
        float shake = 0.00015f;
        if (m_eWeaponType != WEAPONTYPE_AK47)
            shake = m_eWeaponType == WEAPONTYPE_M4 ? 0.0003f
                                                   : 0.0002f;
        CPed* player = ext_FindPlayerPed(-1);
        if ((At<uint8>(player, 0x587) & 4) ||
            At<void*>(ext_FindPlayerPed(-1), 0x150))
            shake *= 0.3f;
        // Cam fields +0x20C/+0x1FC relative to cam base
        // (names BELUM TERBUKTI).
        At<float>(CamBase(), 0x20C) +=
            static_cast<float>(
                static_cast<int32>(std::rand() & 0x7F) - 0x40) *
            shake;
        At<float>(CamBase(), 0x1FC) +=
            static_cast<float>(
                static_cast<int32>(std::rand() & 0x7F) - 0x40) *
            shake;
        double t = (20.0 - static_cast<int32>(
                               (info->m_animLoopEnd -
                                info->m_animLoopStart) *
                               900.0f)) /
                   80.0;
        uint32 shakeTime;
        if (t < 0.0)
            shakeTime = 130;
        else if (t > 1.0)
            shakeTime = 210;
        else
            shakeTime = static_cast<uint32>(130.0 + 80.0 * t);
        float amount = CTimer::ms_fTimeStep * 20000.0f;
        ext_PadStartShake(ext_GetPad(At<int32>(owner, 0x720)),
                          static_cast<int16>(
                              amount /
                              static_cast<float>(shakeTime)),
                          static_cast<uint8>(shakeTime), 0);
    }
    return true;
}

// 0x703274
bool CWeapon::FireProjectile(CEntity* owner, CVector* origin,
                             CEntity* target, CVector* targetPos,
                             float force) {
    eWeaponType type = m_eWeaponType;
    CVector start = *origin;
    CVector dir = start;
    if (type == WEAPONTYPE_ROCKETLAUNCHER ||
        type == WEAPONTYPE_ROCKETLAUNCHER_HS) {
        type = type == WEAPONTYPE_ROCKETLAUNCHER_HS
                   ? WEAPONTYPE_ROCKET_HS
                   : WEAPONTYPE_ROCKET;
        CVector forward;
        if (IsPed(owner) &&
            ext_PedIsPlayer(reinterpret_cast<CPed*>(owner))) {
            uint16 mode = static_cast<uint16>(CamMode());
            if (mode > 0x34)
                return false;
            if (!((0x18058400000180ull >> mode) & 1))
                return false;
            forward = CamFront();
        } else {
            CMatrix* mat = EnsureMatrix(owner);
            forward = CVector(mat->xy, mat->yy, mat->zy);
        }
        origin->x += forward.x;
        origin->y += forward.y;
        origin->z += forward.z;
        if (IsPed(owner)) {
            CPed* ped = reinterpret_cast<CPed*>(owner);
            if (!ext_PedIsPlayer(ped)) {
                if (target || targetPos) {
                    CVector point =
                        target ? Pos(target) : *targetPos;
                    CVector to(point.x - start.x, point.y - start.y,
                               point.z - start.z);
                    to.Normalise();
                    CVector end(start.x + to.x * 8.0f,
                                start.y + to.y * 8.0f,
                                start.z + to.z * 8.0f);
                    CWorld::pIgnoreEntity = owner;
                    bool clear = CWorld::GetIsLineOfSightClear(
                        start, end, true, false, false, false, false,
                        false, false);
                    CWorld::pIgnoreEntity = nullptr;
                    if (!clear)
                        return false;
                }
            } else {
                target = nullptr;
                type = WEAPONTYPE_ROCKET;
                if (m_eWeaponType == WEAPONTYPE_ROCKETLAUNCHER_HS) {
                    void* playerData = At<void*>(owner, 0x540);
                    if (ext_IsLockedOn(0) &&
                        At<int32>(playerData, 0xB0) != 0) {
                        CVector pos = Pos(owner);
                        CMatrix* mat = EnsureMatrix(owner);
                        CVector fwd(mat->xy, mat->yy, mat->zy);
                        CEntity* picked =
                            PickTargetForHeatSeekingMissile(
                                pos, fwd, 1.2f, owner, false,
                                At<CEntity*>(playerData, 0xB8));
                        if (picked) {
                            if (picked ==
                                    At<CEntity*>(playerData, 0xB8) &&
                                static_cast<uint32>(
                                    CTimer::m_snTimeInMilliseconds -
                                    At<int32>(playerData, 0xB0)) >
                                    0x5DC) {
                                At<uint16>(ext_gCrossHair, 0x14) =
                                    0xFF;
                                At<uint8>(ext_gCrossHair, 0x16) = 0;
                                At<float>(ext_gCrossHair, 0x24) =
                                    1.0f;
                                At<uint32>(ext_gCrossHair, 0x4) = 0;
                                target = picked;
                                type = WEAPONTYPE_ROCKET_HS;
                            }
                        }
                    }
                }
            }
        }
        start = *origin;
    } else {
        CVector ownerPos = Pos(owner);
        CMatrix* mat = EnsureMatrix(owner);
        CVector forward(mat->xy, mat->yy, mat->zy);
        float along = (origin->y - ownerPos.y) * forward.y +
                      forward.x * (origin->x - ownerPos.x) +
                      (origin->z - ownerPos.z) * forward.z;
        if (along < 0.3f) {
            float push = 0.3f - along;
            origin->x += forward.x * push;
            origin->y += forward.y * push;
            origin->z += forward.z * push;
        }
        start = *origin;
        if (origin->z - Pos(owner).z > 0.0f) {
            start.x += 0.6f * forward.x;
            start.y += 0.6f * forward.y;
            start.z += 0.6f * forward.z;
        }
        // dir = origin - forward * dot(origin-ownerPos, forward)
        // (TERAMATI: not owner-relative in the final store).
        float dot = (origin->y - ownerPos.y) * forward.y +
                    forward.x * (origin->x - ownerPos.x) +
                    forward.z * (origin->z - ownerPos.z);
        dir = CVector(origin->x - forward.x * dot,
                      origin->y - forward.y * dot,
                      origin->z - forward.z * dot);
    }
    CWorld::pIgnoreEntity = owner;
    bool clear = CWorld::GetIsLineOfSightClear(
        dir, start, true, true, false, true, false, false, false);
    if (!clear) {
        if ((type == WEAPONTYPE_GRENADE ||
             type == WEAPONTYPE_REMOTE_SATCHEL_CHARGE) &&
            IsPed(owner)) {
            CVector ownerPos = Pos(owner);
            CMatrix* mat = EnsureMatrix(owner);
            CVector spherePos(ownerPos.x - mat->xy,
                              ownerPos.y - mat->yy,
                              ownerPos.z - mat->zy - 0.4f);
            CEntity* hit = CWorld::TestSphereAgainstWorld(
                spherePos, 0.0f, nullptr, true, false, false, false,
                false, false);
            if (!hit) {
                force = 0.0f;
                ext_AddProjectile(owner, type, spherePos, force,
                                  nullptr, target);
                goto crime;
            }
        }
        ext_RemoveNotAdd(owner, type, *origin);
    } else {
        CVector* dirPtr = nullptr;
        if (type == WEAPONTYPE_ROCKET && (targetPos || target)) {
            CVector point = target ? Pos(target) : *targetPos;
            dir = CVector(point.x - dir.x, point.y - dir.y,
                          point.z - dir.z);
            dir.Normalise();
            dirPtr = &dir;
        }
        ext_AddProjectile(owner, type, *origin, force, dirPtr,
                          target);
    }
crime:
    CWorld::pIgnoreEntity = nullptr;
    {
        uint8 ownerType = EntType(owner);
        if (ownerType == 2) {
            CPed* driver = At<CPed*>(owner, 0x5A0);
            if (driver) {
                ext_ReportCrime(1, owner, driver);
                ext_InterestingEventsAdd(
                    ext_g_InterestingEvents, 0x16,
                    reinterpret_cast<CEntity*>(driver));
            }
        } else if (ownerType == 3) {
            ext_ReportCrime(0x11, owner,
                            reinterpret_cast<CPed*>(owner));
            ext_InterestingEventsAdd(ext_g_InterestingEvents, 0x16,
                                     owner);
        }
    }
    {
        CVector end;
        if (target)
            end = Pos(target);
        else if (targetPos)
            end = *targetPos;
        else
            end = *origin;
        alignas(8) char gunShot[0x80];
        ext_EventGunShotCtor(
            gunShot, owner, *origin, end,
            m_eWeaponType == WEAPONTYPE_PISTOL_SILENCED ||
                m_eWeaponType == WEAPONTYPE_TEARGAS);
        ext_EventGroupAdd(ext_GetEventGlobalGroup(), gunShot, false);
        ext_EventGunShotDtor(gunShot);
    }
    return true;
}

// 0x703A2C
bool CWeapon::FireAreaEffect(CEntity* owner, CVector* origin,
                             CEntity* target, CVector* targetPos) {
    CWeaponInfoLayout* info = Info(m_eWeaponType, 1);
    CVector end;
    CVector dir;
    if (!target && !targetPos) {
        float heading = Heading(owner);
        if (ext_FindPlayerPed(-1) ==
                reinterpret_cast<CPed*>(owner) &&
            ext_Using3rdPersonMouseCam(ext_TheCamera + 0x178)) {
            CVector camStart;
            ext_Find3rdPersonCamTargetVector(
                ext_TheCamera, info->m_fWeaponRange, *origin,
                camStart, end);
            float inv = 1.0f / info->m_fWeaponRange;
            dir = CVector(inv * (end.x - camStart.x),
                          inv * (end.y - camStart.y),
                          (end.z - camStart.z) * inv);
        } else {
            float angle = heading * 180.0f / 3.1415927f *
                          0.017453216f;
            dir = CVector(-std::sin(angle), std::cos(angle), 0.0f);
            if (IsPed(owner)) {
                void* playerData = At<void*>(owner, 0x540);
                if (playerData) {
                    dir.z = -std::tan(At<float>(playerData, 0x68));
                    dir.Normalise();
                }
            }
            end = CVector(origin->x + dir.x, origin->y + dir.y,
                          origin->z + dir.z);
        }
    } else {
        CVector targetPoint = target ? Pos(target) : *targetPos;
        // Result discarded in original (TERAMATI).
        CGeneral::GetAngleBetweenPoints(targetPoint.x, targetPoint.y,
                                        origin->x, origin->y);
        if (!targetPos) {
            if (IsPed(target))
                ext_PedGetBonePosition(
                    reinterpret_cast<CPed*>(target), end, 3, false);
            else
                end = Pos(target);
        } else {
            end = *targetPos;
        }
        dir = CVector(end.x - origin->x, end.y - origin->y,
                      end.z - origin->z);
        dir.Normalise();
    }
    ext_AddShot(owner, m_eWeaponType, *origin, end);
    DoWeaponEffect(*origin, dir);
    if (m_eWeaponType == WEAPONTYPE_FLAMETHROWER &&
        (std::rand() & 3) == 2) {
        float dist = static_cast<float>(std::rand()) *
                         4.6566129e-10f * 2.5f +
                     3.5f;
        CVector firePos(origin->x + dist * dir.x,
                        origin->y + dist * dir.y,
                        origin->z + dist * dir.z + 0.5f);
        if (ext_TryToStartFireAtCoors(firePos, 0, true, false,
                                      2.3f))
            ext_IncrementStat(0xD8, 1.0f);
    }
    ext_ReportCrime(1, nullptr, reinterpret_cast<CPed*>(owner));
    return true;
}

// 0x703D80. owner unused in this build (TERAMATI).
bool CWeapon::TakePhotograph(CEntity* /*owner*/,
                             CVector* origin) {
    if (origin) {
        FxSystem_c* fx = ext_CreateFxSystem(ext_g_fxMan, "camflash",
                                            origin, nullptr, 0);
        if (fx)
            ext_FxPlayAndKill(fx);
    }
    if (CamMode() != 0x2E)
        return false;
    ext_PictureTaken();
    ms_bPhotographHasBeenTaken = true;
    ms_bTakePhoto = true;
    m_nTakePhotoFrames = 2;
    ext_IncrementStat(0xA6, 1.0f);
    // Ped pool stride 0x9C8, object pool stride 0x220 (TERAMATI;
    // pool layout objects/byteMap/size, names INFERENSI).
    struct Pool {
        char* objects;
        int8* byteMap;
        int32 size;
    };
    for (int pass = 0; pass < 2; pass++) {
        Pool* pool = static_cast<Pool*>(
            pass == 0 ? ext_ms_pPedPool : ext_ms_pObjectPool);
        std::size_t stride = pass == 0 ? 0x9C8 : 0x220;
        for (int32 i = pool->size - 1; i >= 0; i--) {
            if (pool->byteMap[i] < 0)
                continue;
            CEntity* entity = reinterpret_cast<CEntity*>(
                pool->objects + static_cast<std::size_t>(i) * stride);
            if (!entity)
                continue;
            CVector pos;
            if (pass == 0) {
                if (Dist(Pos(entity), Pos(reinterpret_cast<CEntity*>(
                                             ext_TheCamera))) >=
                    125.0f)
                    continue;
                ext_PedGetBonePosition(
                    reinterpret_cast<CPed*>(entity), pos, 5, false);
            } else {
                pos = Pos(entity);
                if (Dist(pos, Pos(reinterpret_cast<CEntity*>(
                                  ext_TheCamera))) >= 125.0f)
                    continue;
            }
            CVector screen;
            float w, h;
            if (!ext_CalcScreenCoors(pos, &screen, &w, &h, false,
                                     true))
                continue;
            float width = static_cast<float>(
                At<int32>(ext_RsGlobal, 8));
            float height = static_cast<float>(
                At<int32>(ext_RsGlobal, 0xC));
            if (!(width * 0.1f < screen.x &&
                  screen.x < width * 0.9f &&
                  height * 0.1f < screen.y &&
                  screen.y < height * 0.9f))
                continue;
            CVector camPos =
                Pos(reinterpret_cast<CEntity*>(ext_TheCamera));
            CVector end = pos;
            if (pass == 0) {
                CVector toCam(camPos.x - pos.x, camPos.y - pos.y,
                              camPos.z - pos.z);
                toCam.Normalise();
                end = CVector(pos.x + toCam.x * 1.5f,
                              pos.y + toCam.y * 1.5f,
                              pos.z + toCam.z * 1.5f);
            }
            CVector start(
                camPos.x + At<float>(ext_TheCamera, 0x980) * 2.0f,
                camPos.y + At<float>(ext_TheCamera, 0x984) * 2.0f,
                camPos.z + At<float>(ext_TheCamera, 0x988) * 2.0f);
            CColPoint colPoint;
            CEntity* hit = nullptr;
            bool blocked = CWorld::ProcessLineOfSight(
                start, end, colPoint, hit, true, true, true, true,
                true, true, false, false);
            if (!blocked || hit == entity) {
                if (pass == 0)
                    At<uint64>(entity, 0x584) |=
                        0x4000000000000ull;
                else
                    At<uint32>(entity, 0x1A4) |= 0x1000;
            }
        }
    }
    return true;
}

// 0x7042D4
bool CWeapon::FireFromCar(CVehicle* vehicle, bool left, bool right) {
    if (m_eState > WEAPONSTATE_FIRING || m_nAmmoInClip < 1)
        return false;
    FireInstantHitFromCar(vehicle, left, right);
    CPed* driver = At<CPed*>(vehicle, 0x5A0);
    if (driver)
        ext_AddAudioEvent(static_cast<char*>(static_cast<void*>(driver)) +
                              0x470,
                          0x91);
    ext_FindPlayerVehicle(-1, false); // result discarded (TERAMATI)
    if (!ext_m_aCheatsActive[0x50]) {
        if (m_nAmmoInClip > 0)
            m_nAmmoInClip--;
        // Quirk: total decrement window is 1..24999, and the
        // percentage check only applies when the vehicle info
        // byte at +0x5A is < 8 (raw byte, not just nStatus).
        if (static_cast<uint32>(m_nAmmoTotal - 1) < 24999) {
            if (At<uint8>(vehicle, 0x5A) >= 8 ||
                ext_GetPercentageProgress() < 100.0f)
                m_nAmmoTotal--;
        }
    }
    m_eState = WEAPONSTATE_FIRING;
    if (m_nAmmoInClip == 0) {
        if (m_nAmmoTotal != 0) {
            m_eState = WEAPONSTATE_RELOADING;
            m_nTimer = CTimer::m_snTimeInMilliseconds +
                       ext_GetWeaponReloadTime(
                           Info(m_eWeaponType, 1));
        }
    } else {
        m_nTimer = CTimer::m_snTimeInMilliseconds + 1000;
    }
    return true;
}

// 0x704418. left/right: param_3/param_4 in the decompile.
// Boat (baseVehicleType 9) without a driver fires from dummy
// positions in the model info (offsets TERAMATI, names
// BELUM TERBUKTI); otherwise from the driver bone transform.
bool CWeapon::FireInstantHitFromCar(CVehicle* vehicle, bool left,
                                    bool right) {
    CWeaponInfoLayout* info = Info(m_eWeaponType, 1);
    float range = info->m_fWeaponRange; // info+0x08
    CVector origin;
    CVector end;
    CPed* driver = At<CPed*>(vehicle, 0x5A0);
    if (At<int32>(vehicle, 0x734) == 9 && !driver) {
        CMatrix* mat = At<CMatrix*>(vehicle, 0x18);
        void* modelInfo =
            ext_ms_modelInfoPtrs[At<int16>(vehicle, 0x32)];
        std::size_t dummyOff =
            At<int32>(modelInfo, 0x6C) == 5 ? 0 : 0x30;
        const CVector& dummy = At<CVector>(
            At<char*>(modelInfo, 0x90), dummyOff);
        CColModel* col = ext_EntityGetColModel(
            reinterpret_cast<CEntity*>(vehicle));
        CVector local;
        CVector dirLocal;
        if (!left && !right) {
            local = CVector(-0.4f + 0.001f * static_cast<uint8>(
                                                 std::rand()),
                            dummy.y + col->m_boxBound.m_vecMax.y + 0.2f,
                            dummy.z + 0.55f);
            dirLocal = CVector(0.0f, range, dummy.z + 0.5f);
        } else if (!left && right) {
            local = CVector(col->m_boxBound.m_vecMax.x + 0.25f,
                            dummy.y - 0.18f +
                                0.001f * static_cast<uint8>(
                                             std::rand()),
                            dummy.z + 0.52f);
            dirLocal = CVector(range, dummy.y, dummy.z + 0.5f);
        } else {
            local = CVector(-0.25f - col->m_boxBound.m_vecMax.x,
                            dummy.y - 0.05f +
                                0.001f * static_cast<uint8>(
                                             std::rand()),
                            dummy.z + 0.63f);
            dirLocal = CVector(-range, dummy.y, dummy.z + 0.6f);
        }
        origin = *mat * local;
        origin.x += At<float>(vehicle, 0x68) * CTimer::ms_fTimeStep;
        origin.y += At<float>(vehicle, 0x6C) * CTimer::ms_fTimeStep;
        origin.z += At<float>(vehicle, 0x70) * CTimer::ms_fTimeStep;
        end = *mat * dirLocal;
    } else {
        origin = info->m_vecFireOffset;
        if (At<int32>(vehicle, 0x734) != 9 && right) {
            origin.x *= 1.8f;
            origin.y *= 1.8f;
            origin.z = -0.1f + 1.8f * origin.z;
        }
        void* hierarchy = ext_GetAnimHierarchyFromSkinClump(
            At<RwClump*>(driver, 0x20));
        int32 boneId = At<int32>(At<void*>(driver, 0x5C8), 0x18);
        int32 index = ext_RpHAnimIDGetIndex(hierarchy, boneId);
        char* matrices = static_cast<char*>(
            ext_RpHAnimHierarchyGetMatrixArray(hierarchy));
        ext_RwV3dTransformPoints(&origin, &origin, 1,
                                 matrices + index * 0x40);
        origin.x += At<float>(vehicle, 0x68) * CTimer::ms_fTimeStep;
        origin.y += At<float>(vehicle, 0x6C) * CTimer::ms_fTimeStep;
        origin.z += At<float>(vehicle, 0x70) * CTimer::ms_fTimeStep;
        // Vehicle matrix basis: right +0x00, up +0x10 (TERAMATI).
        CMatrix* mat = At<CMatrix*>(vehicle, 0x18);
        CVector axis;
        if (!left && !right)
            axis = CVector(mat->xy, mat->yy, mat->zy);
        else if (!left)
            axis = CVector(mat->xx, mat->yx, mat->zx);
        else
            axis = CVector(-mat->xx, -mat->yx, -mat->zx);
        end = CVector(origin.x + axis.x * range,
                      origin.y + axis.y * range,
                      origin.z + axis.z * range);
    }
    end.x += -1.28f + 0.01f * static_cast<uint8>(std::rand());
    end.y += -1.28f + 0.01f * static_cast<uint8>(std::rand());
    end.z += -1.28f + 0.01f * static_cast<uint8>(std::rand());
    DoDriveByAutoAiming(
        reinterpret_cast<CEntity*>(ext_FindPlayerPed(-1)), vehicle,
        &origin, &end, false);
    FireInstantHitFromCar2(origin, end, vehicle,
                           reinterpret_cast<CEntity*>(driver));
    return true;
}

// 0x704988. weaponType/ignoreEntity/seeThrough ignored
// (TERAMATI disasm ab39a4ce wave162: incoming stack bools
// peds/objects/dummies/shootThrough are loaded before the
// first sink, seeThrough's slot is never loaded, and
// shootThrough&1 is stored into the outgoing shootThrough
// slot; every forwarded bool is masked with and #1, with
// hard-coded false/true for seeThrough/extra; the masking
// is unobservable for in-domain bool 0/1).
bool CWeapon::ProcessLineOfSight(const CVector& start,
                                 const CVector& end,
                                 CColPoint& colPoint,
                                 CEntity*& entity,
                                 eWeaponType /*weaponType*/,
                                 CEntity* /*ignoreEntity*/,
                                 bool buildings, bool vehicles,
                                 bool peds, bool objects,
                                 bool dummies, bool /*seeThrough*/,
                                 bool shootThrough) {
    ext_HandleGunShot(&start, &end);
    ext_GunShotSetsOilOnFire(&start, &end);
    return CWorld::ProcessLineOfSight(start, end, colPoint, entity,
                                      buildings, vehicles, peds,
                                      objects, dummies, false,
                                      shootThrough, true);
}

// 0x704A34
float CWeapon::TargetWeaponRangeMultiplier(CEntity* target,
                                           CEntity* owner) {
    if (!target || !owner)
        return 1.0f;
    uint8 type = EntType(target);
    if (type == 3) {
        CEntity* vehicle = At<CEntity*>(target, 0x708);
        if (vehicle && At<int32>(vehicle, 0x734) != 9)
            return 3.0f;
        CEntity* attached = At<CEntity*>(target, 0x150);
        if (attached && EntType(attached) == 2 &&
            At<int32>(attached, 0x734) != 9)
            return 3.0f;
    } else if (type == 2) {
        if (At<int32>(target, 0x734) != 9)
            return 3.0f;
    }
    if (EntType(owner) == 3 &&
        ext_PedIsPlayer(reinterpret_cast<CPed*>(owner))) {
        if (CamMode() == 0x31)
            return 2.0f;
        if (CamMode() == 0x2D)
            return 3.0f;
    }
    return 1.0f;
}

// 0x704B18. weaponType unused (TERAMATI).
void CWeapon::CheckForShootingVehicleOccupant(
    CEntity** entity, CColPoint* colPoint,
    eWeaponType /*weaponType*/, const CVector& start,
    const CVector& end) {
    CEntity* vehicle = *entity;
    if (EntType(vehicle) != 2)
        return;
    CColPoint saved;
    ext_ColPointAssign(&saved, *colPoint);
    alignas(8) char lineBuf[0x20];
    CColLine& line = *reinterpret_cast<CColLine*>(lineBuf);
    ext_ColLineCtor(&line, start, end);
    float dist = 1.0f;
    bool hitOccupant = false;
    // Driver at +0x5A0, passengers +0x5A8..+0x5E0 (TERAMATI).
    for (std::size_t off = 0x5A0; off < 0x5E8; off += 8) {
        CPed* occupant = At<CPed*>(vehicle, off);
        if (!occupant || !(At<uint8>(occupant, 0x58B) & 4))
            continue;
        CVector centre(0.0f, 0.0f, 0.0f);
        void* hierarchy = ext_GetAnimHierarchyFromSkinClump(
            At<RwClump*>(occupant, 0x20));
        int32 boneId = At<int32>(At<void*>(occupant, 0x5A8), 0x18);
        int32 index = ext_RpHAnimIDGetIndex(hierarchy, boneId);
        char* matrices = static_cast<char*>(
            ext_RpHAnimHierarchyGetMatrixArray(hierarchy));
        ext_RwV3dTransformPoints(&centre, &centre, 1,
                                 matrices + index * 0x40);
        centre.z += 0.1f;
        alignas(8) char sphereBuf[0x20];
        CColSphere& sphere =
            *reinterpret_cast<CColSphere*>(sphereBuf);
        ext_ColSphereSet(&sphere, 0.2f, centre, 0, 9, 0xFF);
        if (ext_ProcessLineSphere(line, sphere, *colPoint, dist)) {
            hitOccupant = true;
            *entity = reinterpret_cast<CEntity*>(occupant);
        }
    }
    if (At<int32>(vehicle, 0x734) == 0) {
        CMatrix* mat = At<CMatrix*>(vehicle, 0x18);
        float dx = end.x - start.x;
        float dy = end.y - start.y;
        float dz = end.z - start.z;
        // Shot travelling against vehicle up (+0x10) and not
        // clearly along forward (+0x20), or flag byte +0x569
        // bit2: test windscreen glass triangles (TERAMATI).
        if (dy * mat->yy + mat->xy * dx + dz * mat->zy < 0.0f &&
            (dy * mat->yz + mat->xz * dx + dz * mat->zz <= 0.0f ||
             (At<uint8>(vehicle, 0x569) & 4))) {
            CColModel* col = ext_EntityGetColModel(vehicle);
            char* colData = At<char*>(col, 0x30);
            int16 numTriangles = At<int16>(colData, 4);
            if (numTriangles > 0) {
                alignas(8) char invBuf[0x50];
                CMatrix& inv = *reinterpret_cast<CMatrix*>(invBuf);
                ext_MatrixCopyCtor(&inv,
                                   ext_InvertMatrix(*mat, inv));
                alignas(8) char localLineBuf[0x20];
                CColLine& localLine =
                    *reinterpret_cast<CColLine*>(localLineBuf);
                CVector localStart = inv * start;
                CVector localEnd = inv * end;
                ext_ColLineCtor(&localLine, localStart, localEnd);
                ext_CalculateTrianglePlanes(col);
                const CVector* vertices =
                    At<const CVector*>(colData, 0x20);
                char* triangles = At<char*>(colData, 0x28);
                char* planes = At<char*>(colData, 0x30);
                for (int16 i = 0; i < numTriangles; i++) {
                    uint8 surface =
                        At<uint8>(triangles + i * 0x10, 0xC);
                    if (!ext_SurfaceInfosIsGlass(ext_g_surfaceInfos,
                                                 surface))
                        continue;
                    if (!ext_TestLineTriangle(
                            localLine, vertices,
                            triangles + i * 0x10,
                            planes + i * 0x14))
                        continue;
                    void* damage =
                        static_cast<char*>(static_cast<void*>(vehicle)) +
                        0x758;
                    if (ext_ProgressPanelDamage(damage, 4)) {
                        if (ext_GetPanelStatus(damage, 4) == 2)
                            ext_ProgressPanelDamage(damage, 4);
                        ext_SetPanelDamage(vehicle, 4, true);
                    }
                    break;
                }
                ext_MatrixDtor(&inv);
            }
        }
    }
    if (!hitOccupant) {
        *entity = vehicle;
        ext_ColPointAssign(colPoint, saved);
    }
}

// 0x704EEC
void CWeapon::DoDriveByAutoAiming(CEntity* shooter,
                                  CVehicle* vehicle, CVector* start,
                                  CVector* end, bool arg5) {
    if (!shooter)
        return;
    CEntity* found[32];
    int16 numFound = 0;
    int16 numFound2 = 0;
    float radius = Dist(*end, *start);
    CWorld::FindObjectsInRange(*start, radius, true, &numFound, 16,
                               found, false, false, true, false,
                               false);
    if (arg5)
        CWorld::FindObjectsInRange(*start, radius, true, &numFound2,
                                   16, found + numFound, false, true,
                                   false, false, false);
    int16 total = static_cast<int16>(numFound + numFound2);
    float bestScore = 10000.0f;
    // Quirk: the bool argument slot is reused as best index in
    // the original; initial value is the arg itself (TERAMATI).
    int32 best = arg5 ? 1 : 0;
    for (int16 i = 0; i < total; i++) {
        CEntity* entity = found[i];
        if (entity == shooter)
            continue;
        if (EntType(entity) == 3 &&
            (At<uint32>(entity, 0x54C) & 0xFFFFFFFE) == 0x36)
            continue;
        if (EntType(entity) == 3 &&
            At<CEntity*>(entity, 0x150) ==
                reinterpret_cast<CEntity*>(vehicle))
            continue;
        CVector pos = Pos(entity);
        float score = ext_DistToLine(start, end, &pos);
        if (static_cast<uint32>(At<int32>(vehicle, 0x738) - 3) < 2) {
            float dist = Dist(pos, Pos(reinterpret_cast<CEntity*>(
                                        vehicle)));
            score = score / (dist >= 5.0f ? dist : 5.0f);
        } else {
            score += 0.15f * Dist(pos, Pos(shooter));
        }
        float dot = (end->y - start->y) * (pos.y - start->y) +
                    (pos.x - start->x) * (end->x - start->x) +
                    (pos.z - start->z) * (end->z - start->z);
        if (score < bestScore && dot > 0.0f) {
            bestScore = score;
            best = i;
        }
    }
    float angle = ext_GetPlaneGunsAutoAimAngle(vehicle);
    if (angle <= 0.5f) {
        if (bestScore >= 2.5f)
            return;
    } else {
        if (std::tan(angle * 3.1415927f / 180.0f) <= bestScore)
            return;
    }
    CVector target = Pos(found[best]);
    float scale = Dist(*start, *end) / Dist(*start, target);
    end->x = start->x + scale * (target.x - start->x);
    end->y = start->y + scale * (target.y - start->y);
    end->z = start->z + scale * (target.z - start->z);
}

// 0x705290
void CWeapon::DoDoomAiming(CEntity* owner, CVector* start,
                           CVector* end) {
    CEntity* found[16];
    int16 numFound = 0;
    CWorld::FindObjectsInRange(*start, Dist(*end, *start), true,
                               &numFound, 15, found, false, true,
                               true, false, false);
    float bestDist = 10000.0f;
    int32 best = 0;
    for (int16 i = 0; i < numFound; i++) {
        CEntity* entity = found[i];
        if (entity == owner)
            continue;
        if (!ext_PedCanSeeEntity(reinterpret_cast<CPed*>(owner),
                                 entity, 0.3926991f))
            continue;
        uint8 status = EntStatus(entity);
        if (status >= 5 && status <= 7)
            continue;
        CVector ownerPos = Pos(EnsureMatrix(owner)
                                   ? owner
                                   : owner);
        CVector pos = Pos(entity);
        EnsureMatrix(entity);
        pos = Pos(entity);
        float dx = ownerPos.x - pos.x;
        float dy = ownerPos.y - pos.y;
        float dist2D = std::sqrt(dx * dx + dy * dy);
        float dz = ownerPos.z - pos.z;
        if (dz < 0.0f)
            dz = -dz;
        if (dz * 1.5f >= dist2D)
            continue;
        float dist = std::sqrt(dz * dz + dist2D * dist2D);
        if (dist < bestDist) {
            bestDist = dist;
            best = i;
        }
    }
    if (bestDist >= 9000.0f)
        return;
    CEntity* target = found[best];
    CVector targetPos = Pos(target);
    CColPoint colPoint;
    CEntity* hit = nullptr;
    if (CWorld::ProcessLineOfSight(*start, targetPos, colPoint, hit,
                                   true, false, false, false, false,
                                   false, false, true))
        return;
    float targetZ = targetPos.z + 0.3f;
    if (EntType(target) == 3 && (At<uint8>(target, 0x587) & 4))
        targetZ -= 0.8f;
    float endDist2D = std::sqrt((end->y - start->y) *
                                    (end->y - start->y) +
                                (end->x - start->x) *
                                    (end->x - start->x));
    float targetDist2D =
        std::sqrt((targetPos.y - start->y) *
                      (targetPos.y - start->y) +
                  (targetPos.x - start->x) *
                      (targetPos.x - start->x));
    end->z = start->z +
             (targetZ - start->z) * (endDist2D / targetDist2D);
}

// 0x707284
void CWeapon::DoTankDoomAiming(CEntity* owner, CEntity* ignore,
                               CVector* start, CVector* end) {
    CVector startFlat(start->x, start->y, 0.0f);
    CVector endFlat(end->x, end->y, 0.0f);
    float range = Dist(*end, *start);
    CEntity* found[16];
    int16 numFound = 0;
    CWorld::FindObjectsInRange(*start, range, true, &numFound, 15,
                               found, false, true, false, false,
                               false);
    float bestDist = 10000.0f;
    int32 best = 0;
    for (int16 i = 0; i < numFound; i++) {
        CEntity* entity = found[i];
        if (entity == owner || entity == ignore)
            continue;
        if ((At<uint8>(entity, 0x5A) & 0xF0) == 0x30)
            continue;
        if (EntType(entity) == 2 &&
            (At<uint8>(entity, 0x67) >> 5 & 1))
            continue;
        EnsureMatrix(owner);
        EnsureMatrix(entity);
        CVector ownerPos = Pos(owner);
        CVector pos = Pos(entity);
        float dx = ownerPos.x - pos.x;
        float dy = ownerPos.y - pos.y;
        float dist2D = std::sqrt(dx * dx + dy * dy);
        float slope = ((end->z - start->z) / range) * dist2D;
        float dz = ownerPos.z - (slope + pos.z);
        if (dz < 0.0f)
            dz = -dz;
        if (dz * 3.0f >= dist2D)
            continue;
        CVector posFlat(pos.x, pos.y, 0.0f);
        float lineDist =
            ext_DistToLine(&startFlat, &endFlat, &posFlat);
        void* modelInfo =
            ext_ms_modelInfoPtrs[At<int16>(entity, 0x32)];
        float colRadius = At<float>(At<char*>(modelInfo, 0x30),
                                    0x24);
        if (lineDist >= colRadius * 3.0f)
            continue;
        float dist = std::sqrt(dz * dz + dist2D * dist2D);
        if (dist < bestDist) {
            bestDist = dist;
            best = i;
        }
    }
    if (bestDist >= 9000.0f)
        return;
    CVector targetPos = Pos(found[best]);
    float endDist2D = std::sqrt((end->y - start->y) *
                                    (end->y - start->y) +
                                (end->x - start->x) *
                                    (end->x - start->x));
    float targetDist2D =
        std::sqrt((targetPos.y - start->y) *
                      (targetPos.y - start->y) +
                  (targetPos.x - start->x) *
                      (targetPos.x - start->x));
    end->z = start->z +
             (endDist2D / targetDist2D) *
                 ((targetPos.z + 0.3f) - start->z);
}

// 0x70572C
void CWeapon::AddGunshell(CEntity* owner, const CVector& pos,
                          const CVector2D& dir, float size) {
    if (!owner || !ext_EntityGetIsOnScreen(owner))
        return;
    CVector camPos = Pos(reinterpret_cast<CEntity*>(ext_TheCamera));
    CVector ownerPos = Pos(owner);
    float dx = camPos.x - ownerPos.x;
    float dy = camPos.y - ownerPos.y;
    float dz = camPos.z - ownerPos.z;
    if (dx * dx + dy * dy + dz * dz > 100.0f)
        return;
    CVector velocity(dir.x * 20.0f * 0.05f, dir.y * 20.0f * 0.05f,
                     (0.02f + 0.06f * static_cast<float>(std::rand()) *
                                  4.656612873077393e-10f) *
                         20.0f);
    std::rand(); // discarded in original (TERAMATI)
    alignas(8) char multBuf[0x20];
    FxPrtMult_c& mult = *reinterpret_cast<FxPrtMult_c*>(multBuf);
    ext_FxPrtMultCtor(&mult, 0.5f, 0.5f, 0.5f, 1.0f, size, 1.0f,
                      1.0f);
    if ((static_cast<uint32>(m_eWeaponType) | 2) == 27) {
        // Shotgun shells: mult fields overwritten (TERAMATI
        // bit patterns 0.6/0.1/0.1).
        float* fields = reinterpret_cast<float*>(multBuf);
        fields[0] = 0.6f;
        fields[1] = 0.1f;
        fields[2] = 0.1f;
    }
    CVector shellPos = pos;
    ext_FxAddParticle(At<FxSystem_c*>(ext_g_fx, 0x28), &shellPos,
                      &velocity, 0.0f, &mult, -1.0f, 1.2f, 0.6f, 0);
}

// 0x7058D4. this is unused except for the static col model
// (TERAMATI). Matrix basis construction follows the original
// branch structure; CrossProduct operand order INFERENSI from
// the decompile (Ghidra drops vector components).
void CWeapon::SetUpPelletCol(int32 numPellets, CEntity* owner,
                             CEntity* hit, CVector& start,
                             CColPoint& colPoint, CMatrix& matrix) {
    char* colData = At<char*>(&ms_PelletTestCol, 0x30);
    if (!colData) {
        ext_ColModelAllocateData(&ms_PelletTestCol, 0, 0, 15, 0, 0,
                                 false);
        At<uint8>(&ms_PelletTestCol, 0x28) = 0;
        At<CVector>(&ms_PelletTestCol, 0x18) =
            CVector(0.0f, 0.0f, 0.0f);
        At<float>(&ms_PelletTestCol, 0x24) = 0.0f;
        colData = At<char*>(&ms_PelletTestCol, 0x30);
    }
    CVector toHit(colPoint.m_vecPosition.x - start.x,
                  colPoint.m_vecPosition.y - start.y,
                  colPoint.m_vecPosition.z - start.z);
    float scale = ext_PELLET_COL_SCALE_RATIO_MULT *
                  CWorld::fWeaponSpreadRate * Dist(toHit, CVector(0, 0, 0));
    char* lines = At<char*>(colData, 0x18);
    // First line: (0,-scale,0) -> (0,scale,0), stride 0x20.
    At<CVector>(lines, 0) = CVector(0.0f, -scale, 0.0f);
    At<CVector>(lines, 0x10) = CVector(0.0f, scale, 0.0f);
    for (int32 i = 1; i < numPellets; i++) {
        float angle = -3.1415927f +
                      6.2831855f * static_cast<float>(std::rand()) *
                          4.656612873077393e-10f;
        float radius = scale * 0.2f +
                       static_cast<float>(std::rand()) *
                           4.656612873077393e-10f *
                           (scale - scale * 0.2f);
        float x = std::cos(angle) * radius;
        float z = std::sin(angle) * radius;
        char* line = lines + static_cast<std::size_t>(i) * 0x20;
        At<CVector>(line, 0) = CVector(x, -2.0f * scale, z);
        At<CVector>(line, 0x10) =
            CVector(x, scale + scale, z);
    }
    At<int8>(colData, 6) = static_cast<int8>(numPellets);
    ms_PelletTestCol.m_boxBound.m_vecMin =
        CVector(-scale, -2.0f * scale, -scale);
    ms_PelletTestCol.m_boxBound.m_vecMax =
        CVector(scale, scale + scale, scale);
    At<float>(&ms_PelletTestCol, 0x24) = scale * 2.5f;

    CVector forward;
    CVector helper;
    bool building = EntType(hit) == 1;
    if (building) {
        forward = CVector(-colPoint.m_vecNormal.x,
                          -colPoint.m_vecNormal.y,
                          -colPoint.m_vecNormal.z);
        helper = std::fabs(colPoint.m_vecNormal.x) >= 0.9f
                     ? CVector(0.0f, 0.0f, 1.0f)
                     : CVector(1.0f, 0.0f, 0.0f);
    } else {
        forward = toHit;
        forward.Normalise();
        if (std::fabs(forward.z) <= 0.9f) {
            helper = CVector(0.0f, 0.0f, 1.0f);
        } else if (EntType(owner) == 3) {
            CMatrix* ownerMat = EnsureMatrix(owner);
            helper = CVector(ownerMat->xy, ownerMat->yy,
                             ownerMat->zy);
            // Original crosses owner-forward with shot dir here
            // (TERAMATI branch, operand order INFERENSI).
            CVector right = CrossProduct(helper, forward);
            right.Normalise();
            CVector up = CrossProduct(right, forward);
            matrix.xx = right.x; matrix.yx = right.y;
            matrix.zx = right.z;
            matrix.xy = forward.x; matrix.yy = forward.y;
            matrix.zy = forward.z;
            matrix.xz = up.x; matrix.yz = up.y; matrix.zz = up.z;
            matrix.tx = colPoint.m_vecPosition.x;
            matrix.ty = colPoint.m_vecPosition.y;
            matrix.tz = colPoint.m_vecPosition.z;
            float dot = forward.y * colPoint.m_vecNormal.y +
                        colPoint.m_vecNormal.x * forward.x +
                        colPoint.m_vecNormal.z * forward.z;
            matrix.tx += dot * forward.x * -scale;
            matrix.ty += dot * forward.y * -scale;
            matrix.tz += dot * forward.z * -scale;
            return;
        } else {
            helper = CVector(1.0f, 0.0f, 0.0f);
        }
    }
    CVector right = CrossProduct(forward, helper);
    right.Normalise();
    CVector up = CrossProduct(right, forward);
    matrix.xx = right.x; matrix.yx = right.y; matrix.zx = right.z;
    matrix.xy = forward.x; matrix.yy = forward.y;
    matrix.zy = forward.z;
    matrix.xz = up.x; matrix.yz = up.y; matrix.zz = up.z;
    matrix.tx = colPoint.m_vecPosition.x;
    matrix.ty = colPoint.m_vecPosition.y;
    matrix.tz = colPoint.m_vecPosition.z;
    if (!building) {
        float dot = forward.y * colPoint.m_vecNormal.y +
                    colPoint.m_vecNormal.x * forward.x +
                    colPoint.m_vecNormal.z * forward.z;
        matrix.tx += dot * forward.x * -scale;
        matrix.ty += dot * forward.y * -scale;
        matrix.tz += dot * forward.z * -scale;
    }
}

// 0x705C7C
void CWeapon::DoBulletImpact(CEntity* owner, CEntity* hit,
                             CVector* start, CVector* end,
                             CColPoint* colPoint,
                             int32 pelletCount) {
    CWeaponInfoLayout* info = Info(m_eWeaponType, 1);
    CPed* playerOwner = nullptr;
    if (owner && IsPed(owner)) {
        info = Info(m_eWeaponType,
                    ext_PedGetWeaponSkill2(
                        reinterpret_cast<CPed*>(owner)));
        if (ext_PedIsPlayer(reinterpret_cast<CPed*>(owner))) {
            ext_ReportCrime(1, hit,
                            reinterpret_cast<CPed*>(owner));
            playerOwner = reinterpret_cast<CPed*>(owner);
        }
    }
    if (!hit) {
        ext_AddTrace(start, end, m_eWeaponType, owner);
    } else {
        CVector traceStart = *start;
        if (pelletCount != 0) {
            traceStart.x +=
                0.4f * (colPoint->m_vecPosition.x - start->x);
            traceStart.y +=
                0.4f * (colPoint->m_vecPosition.y - start->y);
            traceStart.z +=
                0.4f * (colPoint->m_vecPosition.z - start->z);
        }
        ext_AddTrace(&traceStart, &colPoint->m_vecPosition,
                     m_eWeaponType, owner);
        if ((hit != owner && playerOwner) ||
            At<uint8>(owner, 0x5A) < 8) {
            uint8 hitType = EntType(hit);
            if (hitType >= 2 && hitType <= 4) {
                if (ext_GetStatValue(0x80) <=
                    ext_GetStatValue(0x7E))
                    ext_IncrementStat(0x80, 1.0f);
            }
            if (static_cast<uint32>(m_eWeaponType) - 0x16 < 0xB &&
                IsPed(owner)) {
                CEntity* target = hit;
                CEntity* lockOn = At<CEntity*>(owner, 0x8E0);
                if (lockOn)
                    target = lockOn;
                bool alive = false;
                uint8 targetType = EntType(target);
                if (targetType == 2) {
                    alive = (At<uint8>(target, 0x56A) >> 5 & 1) &&
                            !(At<uint8>(target, 0x66) & 4) &&
                            At<float>(target, 0x634) > 0.0f &&
                            (At<uint8>(target, 0x5A) & 0xF8) != 0x28;
                    uint8 piece = At<uint8>(colPoint, 0x24);
                    if (static_cast<uint8>(piece - 13) < 4) {
                        using TyreFn = bool (*)(CEntity*, uint8,
                                                bool);
                        auto tyreFn = reinterpret_cast<TyreFn>(
                            At<void*>(At<void*>(target, 0), 0x168));
                        if (!tyreFn(target, piece, true))
                            alive = false;
                    }
                } else if (targetType == 4) {
                    alive = At<float>(target, 0x1DC) > 0.0f &&
                            At<int8>(target, 0x1A8) != 0 &&
                            At<float>(At<char*>(target, 0x1C4),
                                      0x18) >= 0.5f;
                } else if (targetType == 3) {
                    alive = At<float>(target, 0x6AC) > 0.0f;
                }
                if (alive &&
                    !(targetType == 3 &&
                      ext_AreInSameGroup(
                          reinterpret_cast<CPed*>(target),
                          reinterpret_cast<CPed*>(owner))))
                    ext_UpdateStatsWhenWeaponHit(m_eWeaponType);
            }
        }
        if (EntType(hit) == 3) {
            CPed* victim = reinterpret_cast<CPed*>(hit);
            CPed* attacker =
                IsPed(owner) ? reinterpret_cast<CPed*>(owner)
                             : nullptr;
            bool sameGang =
                attacker &&
                At<uint32>(attacker, 0x720) ==
                    At<uint32>(victim, 0x720) &&
                (At<uint32>(attacker, 0x720) & 0xFFFFFFFE) != 4;
            if (attacker == victim)
                goto shake;
            if (sameGang && !ext_PedIsPlayer(attacker))
                goto shake;
            {
                bool damaged = true;
                if (pelletCount < 1) {
                    CVector dir(end->x - start->x,
                                end->y - start->y,
                                end->z - start->z);
                    dir.Normalise();
                    float dot = dir.y * colPoint->m_vecNormal.y +
                                colPoint->m_vecNormal.x * dir.x +
                                dir.z * colPoint->m_vecNormal.z;
                    if (dot < 0.0f)
                        ext_ReportBulletHit(
                            ext_AudioEngine, hit,
                            At<uint8>(colPoint, 0x23),
                            colPoint->m_vecPosition,
                            std::asin(-dot) * 180.0f /
                                3.1415927f);
                    CVector2D localDir(
                        start->x - Pos(hit).x,
                        start->y - Pos(hit).y);
                    uint8 local = ext_PedGetLocalDirection(
                        victim, localDir);
                    int32 pellets =
                        pelletCount < 0 ? -pelletCount : 1;
                    int32 damage = pellets * info->m_nDamage;
                    if (IsPed(owner) &&
                        ext_PedIsPlayer(
                            reinterpret_cast<CPed*>(owner)) &&
                        Dist(Pos(hit), *start) < 1.0f &&
                        !(At<uint8>(hit, 0x589) & 0x10)) {
                        damage = 150;
                        if (m_eWeaponType == WEAPONTYPE_SHOTGUN ||
                            m_eWeaponType ==
                                WEAPONTYPE_SPAS12_SHOTGUN)
                            damage = pellets * info->m_nDamage;
                    }
                    damaged = GenerateDamageEvent(
                        victim, owner, m_eWeaponType, damage,
                        static_cast<ePedPieceTypes>(
                            At<uint8>(colPoint, 0x24)),
                        local);
                }
                if (IsPed(owner) &&
                    ext_PedIsPlayer(
                        reinterpret_cast<CPed*>(owner)))
                    ext_ReportCrime(4, hit,
                                    reinterpret_cast<CPed*>(
                                        owner));
                if (damaged && ext_Blood()) {
                    int32 count = pelletCount == 0 ? 8 : 4;
                    if (At<int8>(colPoint, 0x24) == 9)
                        count = At<float>(hit, 0x6AC) >= 0.0f
                                    ? 16
                                    : 32;
                    ext_AddBlood(ext_g_fx, colPoint->m_vecPosition,
                                 colPoint->m_vecNormal, count,
                                 At<float>(hit, 0x188));
                }
            }
            goto shake;
        }
        ext_WasGlassHitByBullet(hit, colPoint->m_vecPosition);
        {
            uint8 hitType = EntType(hit);
            int32 impactCount = pelletCount == 0 ? 8 : 2;
            auto addImpact = [&]() {
                if (!ext_CameraIsSphereVisible(
                        ext_TheCamera, colPoint->m_vecPosition,
                        1.0f))
                    return;
                uint8 lighting = At<uint8>(colPoint, 0x25);
                float day = (lighting & 0xF) * 0.5f / 15.0f;
                float night =
                    (lighting >> 4) * 0.5f / 15.0f;
                float blend = day - day * ext_m_fDNBalanceParam +
                              night * ext_m_fDNBalanceParam;
                ext_AddBulletImpact(ext_g_fx,
                                    colPoint->m_vecPosition,
                                    colPoint->m_vecNormal,
                                    At<uint8>(colPoint, 0x23),
                                    impactCount, blend);
            };
            if (hitType == 1) {
                addImpact();
                if (playerOwner) {
                    void* playerData =
                        At<void*>(playerOwner, 0x540);
                    if (playerData)
                        At<int32>(playerData, 0xC0) =
                            At<int16>(hit, 0x32);
                }
            } else if (hitType == 4) {
                addImpact();
                float damage = 50.0f;
                if (At<uint8>(hit, 0x1A8) < 200) {
                    if (!(At<uint8>(hit, 0x64) & 4) &&
                        At<float>(At<char*>(hit, 0x1C4), 0x18) <
                            99.9f) {
                        uint32 flags = At<uint32>(hit, 0x64);
                        if ((flags & 0x40004) &&
                            At<float>(At<char*>(hit, 0x1C4),
                                      0x14) <= 0.0f) {
                            using SetStaticFn = void (*)(CEntity*,
                                                         bool);
                            auto setStatic =
                                reinterpret_cast<SetStaticFn>(
                                    At<void*>(At<void*>(hit, 0),
                                              0x28));
                            setStatic(hit, false);
                            ext_AddToMovingList(hit);
                            flags = At<uint32>(hit, 0x64);
                        }
                        if (!(flags & 0x40004)) {
                            float force =
                                (At<uint32>(hit, 0x64) & 0xA0)
                                    ? -0.2f
                                    : -2.0f;
                            if (pelletCount != 0)
                                force *= 0.2f;
                            CVector applied(
                                colPoint->m_vecNormal.x * force,
                                colPoint->m_vecNormal.y * force,
                                colPoint->m_vecNormal.z * force);
                            CVector offset(
                                colPoint->m_vecPosition.x -
                                    Pos(hit).x,
                                colPoint->m_vecPosition.y -
                                    Pos(hit).y,
                                colPoint->m_vecPosition.z -
                                    Pos(hit).z);
                            ext_ApplyForce(hit, applied, offset,
                                           true);
                        }
                    }
                } else {
                    int32 kind =
                        At<int32>(At<char*>(hit, 0x1C4), 0x4C);
                    if (kind == 2)
                        damage = At<float>(At<char*>(hit, 0x1C4),
                                           0x38) *
                                 151.0f;
                    else if (kind == 1)
                        damage = 151.0f;
                }
                ext_ObjectDamage(hit, damage,
                                 &colPoint->m_vecPosition,
                                 &colPoint->m_vecNormal, owner,
                                 m_eWeaponType);
            } else if (hitType == 2) {
                uint8 piece = At<uint8>(colPoint, 0x24);
                if (static_cast<uint8>(piece - 13) < 4) {
                    using TyreFn = bool (*)(CEntity*, uint8, bool);
                    auto tyreFn = reinterpret_cast<TyreFn>(
                        At<void*>(At<void*>(hit, 0), 0x168));
                    tyreFn(hit, piece, true);
                    ext_AddTyreBurst(ext_g_fx,
                                     colPoint->m_vecPosition,
                                     colPoint->m_vecNormal);
                    if (owner && IsPed(owner)) {
                        auto addVehicleEvent = [&](CPed* occupant) {
                            if (!occupant)
                                return;
                            alignas(8) char event[0x80];
                            ext_EventVehicleDamageCtor(
                                event,
                                reinterpret_cast<CVehicle*>(hit),
                                owner, m_eWeaponType);
                            At<void*>(event, 0) =
                                static_cast<char*>(
                                    ext_EventVehicleDamageWeaponVtable) +
                                0x10;
                            ext_EventGroupAdd(
                                static_cast<char*>(
                                    At<void*>(occupant, 0x538)) +
                                    200,
                                event, false);
                            ext_EventVehicleDamageDtor(event);
                        };
                        addVehicleEvent(At<CPed*>(hit, 0x5A0));
                        uint8 numPassengers =
                            At<uint8>(hit, 0x5EC);
                        for (uint8 i = 0; i < numPassengers; i++)
                            addVehicleEvent(
                                At<CPed*>(hit, 0x5A8 + i * 8));
                    }
                } else {
                    float damage = info->m_nDamage;
                    if (playerOwner && CamMode() != 0x31)
                        damage = info->m_nDamage * 2.0f;
                    ext_VehicleInflictDamage(
                        reinterpret_cast<CVehicle*>(hit), owner,
                        m_eWeaponType, damage,
                        colPoint->m_vecPosition);
                    addImpact();
                    float force = -10.0f;
                    if (m_eWeaponType == WEAPONTYPE_DESERT_EAGLE ||
                        m_eWeaponType == WEAPONTYPE_MINIGUN)
                        force = -20.0f;
                    else if (m_eWeaponType == WEAPONTYPE_SHOTGUN ||
                             m_eWeaponType ==
                                 WEAPONTYPE_SPAS12_SHOTGUN)
                        force = -4.0f;
                    if (At<int32>(ext_g_LoadMonitor, 0x14) < 2) {
                        float massScale =
                            At<float>(hit, 0xB0) / 1000.0f;
                        if (massScale > 1.0f)
                            massScale = 1.0f;
                        force *= massScale;
                        CVector applied(
                            colPoint->m_vecNormal.x * force,
                            colPoint->m_vecNormal.y * force,
                            colPoint->m_vecNormal.z * force);
                        CVector offset(
                            colPoint->m_vecPosition.x - Pos(hit).x,
                            colPoint->m_vecPosition.y - Pos(hit).y,
                            colPoint->m_vecPosition.z - Pos(hit).z);
                        ext_ApplyForce(hit, applied, offset, true);
                    }
                }
            }
        }
        if (pelletCount < 1) {
            CVector dir(end->x - start->x, end->y - start->y,
                        end->z - start->z);
            dir.Normalise();
            float dot = dir.y * colPoint->m_vecNormal.y +
                        colPoint->m_vecNormal.x * dir.x +
                        dir.z * colPoint->m_vecNormal.z;
            if (dot < 0.0f)
                ext_ReportBulletHit(
                    ext_AudioEngine, hit,
                    At<uint8>(colPoint, 0x23),
                    colPoint->m_vecPosition,
                    std::asin(-dot) * 180.0f / 3.1415927f);
        }
    }
shake:
    if (owner && IsPed(owner) &&
        static_cast<uint32>(At<int32>(owner, 0x720)) < 2) {
        CVector playerPos = Pos(reinterpret_cast<CEntity*>(ext_FindPlayerPed(-1)));
        ext_PadStartShakeDistance(
            ext_GetPad(At<int32>(owner, 0x720)), 0xF0, 0x80,
            playerPos.x, playerPos.y, playerPos.z);
    }
}

// 0x706888
bool CWeapon::GenerateDamageEvent(CPed* victim, CEntity* attacker,
                                  eWeaponType weaponType,
                                  int32 damage,
                                  ePedPieceTypes piece,
                                  int32 localDir) {
    alignas(8) char calculator[0x40];
    alignas(8) char response[0x20];
    alignas(8) char event[0x80];
    ext_PedDamageResponseCalculatorCtor(
        calculator, attacker, static_cast<float>(damage),
        weaponType, piece, false);
    ext_EventDamageCtor(
        event, attacker, CTimer::m_snTimeInMilliseconds,
        weaponType, piece, static_cast<uint8>(localDir), false,
        (At<uint64>(victim, 0x584) >> 8) & 1);
    bool result = true;
    bool kickingPath =
        At<float>(victim, 0x6AC) <= 0.0f && ext_Blood() &&
        ext_KickingWhenDown();
    void* simplest = nullptr;
    if (kickingPath) {
        simplest = ext_GetSimplestActiveTask(
            static_cast<char*>(At<void*>(victim, 0x538)) + 8);
        if (!simplest)
            kickingPath = false;
    }
    if (kickingPath) {
        using GetTypeFn = int32 (*)(void*);
        auto getType = reinterpret_cast<GetTypeFn>(
            At<void*>(At<void*>(simplest, 0), 0x28));
        if (getType(simplest) == 0xDA) {
            void* assoc = ext_RpAnimBlendClumpGetFirstAssociation(
                At<RwClump*>(victim, 0x20), 0x800);
            int32 animId = assoc ? 0x27 : 0x24;
            void* blended = ext_BlendAnimation(
                At<RwClump*>(victim, 0x20), 0, animId, 8.0f);
            if (blended) {
                ext_AnimBlendAssociationSetCurrentTime(blended,
                                                       0.0f);
                At<uint16>(blended, 0x46) =
                    (At<uint16>(blended, 0x46) & 0xFFF6) | 1;
                result = true;
                goto done;
            }
            result = true;
            goto done;
        }
    }
    if (!ext_PedIsAlive(victim)) {
        result = true;
        goto done;
    }
    if (!ext_EventDamageAffectsPed(event, victim)) {
        result = false;
        goto done;
    }
    if (ext_FindPlayerPed(-1) ==
        reinterpret_cast<CPed*>(attacker))
        ext_ReportCrime(2, reinterpret_cast<CEntity*>(victim),
                        reinterpret_cast<CPed*>(attacker));
    ext_ComputeDamageResponse(calculator, victim, response, true);
    {
        CWeaponInfoLayout* info = Info(weaponType, 1);
        bool meleeAnim = info->m_eFireType == 0;
        if (!meleeAnim && attacker &&
            weaponType == WEAPONTYPE_ANYMELEE &&
            EntType(attacker) == 4)
            meleeAnim = true;
        if (meleeAnim && !(At<uint8>(victim, 0x585) & 1)) {
            if (At<float>(victim, 0x6AC) <= 0.0f)
                ext_ComputeDeathAnim(event, victim, true);
            else
                ext_ComputeDamageAnim(event, victim, true);
            // Event fields TERAMATI: group +0x30, animId +0x34,
            // blend +0x38, field +0x3C, flags byte +0x2D.
            int32 animId = At<int32>(event, 0x34);
            if (animId < 0x1C ||
                (animId >= 0x20 &&
                 static_cast<uint32>(animId - 0xBF) > 1)) {
                void* assoc = ext_BlendAnimation(
                    At<RwClump*>(victim, 0x20),
                    At<int32>(event, 0x30), animId,
                    At<float>(event, 0x38));
                At<uint32>(assoc, 0x3C) = At<uint32>(event, 0x3C);
                At<uint8>(event, 0x2D) |= 4;
            } else if (animId < 0x20) {
                void* assoc = ext_RpAnimBlendClumpGetAssociation(
                    At<RwClump*>(victim, 0x20), animId);
                if (!assoc)
                    assoc = ext_AddAnimation(
                        At<RwClump*>(victim, 0x20),
                        At<int32>(event, 0x30), animId);
                At<uint32>(assoc, 0x30) = 0;
                At<float>(assoc, 0x34) = At<float>(event, 0x38);
                At<uint32>(assoc, 0x3C) = At<uint32>(event, 0x3C);
                ext_AnimBlendAssociationSetCurrentTime(assoc, 0.0f);
                At<uint8>(event, 0x2D) |= 4;
            } else {
                result = animId != 0xC0;
            }
        }
        uint8 flagBit = 0;
        if (attacker && EntType(attacker) == 3) {
            void* task = ext_GetActiveTask(
                static_cast<char*>(At<void*>(attacker, 0x538)) + 8);
            bool task403 = false;
            if (task) {
                using GetTypeFn = int32 (*)(void*);
                auto getType = reinterpret_cast<GetTypeFn>(
                    At<void*>(At<void*>(task, 0), 0x28));
                task403 = getType(task) == 0x403;
            }
            flagBit = task403
                          ? 0x10
                          : (weaponType ==
                                     WEAPONTYPE_PISTOL_SILENCED
                                 ? 0x10
                                 : 0);
        }
        At<uint8>(event, 0x2D) =
            (At<uint8>(event, 0x2D) & 0xEF) | flagBit;
        if ((At<uint8>(victim, 0x585) & 1) &&
            At<float>(victim, 0x6AC) > 0.0f) {
            void* task = ext_GetActiveTask(
                static_cast<char*>(At<void*>(victim, 0x538)) + 8);
            if (task) {
                using GetTypeFn = int32 (*)(void*);
                auto getType = reinterpret_cast<GetTypeFn>(
                    At<void*>(At<void*>(task, 0), 0x28));
                if (getType(task) == 0x3FE)
                    goto done;
            }
        }
        ext_EventGroupAdd(
            static_cast<char*>(At<void*>(victim, 0x538)) + 200,
            event, false);
    }
done:
    ext_EventDamageDtor(event);
    ext_PedDamageResponseCalculatorDtor(calculator);
    return result;
}

// 0x706C08
CEntity* CWeapon::PickTargetForHeatSeekingMissile(
    CVector pos, CVector dir, float range, CEntity* owner,
    bool arg5, CEntity* ignore) {
    CVector start(pos.x + dir.x * 5.0f, pos.y + dir.y * 5.0f,
                  pos.z + dir.z * 5.0f);
    struct Pool {
        char* objects;
        int8* byteMap;
        int32 size;
    };
    Pool* pool = static_cast<Pool*>(ext_ms_pVehiclePool);
    CEntity* best = nullptr;
    float bestScore = 99999.9f;
    for (int32 i = pool->size - 1; i >= 0; i--) {
        if (pool->byteMap[i] < 0)
            continue;
        CEntity* vehicle = reinterpret_cast<CEntity*>(
            pool->objects + static_cast<std::size_t>(i) * 0xC68);
        if (!vehicle || vehicle == owner)
            continue;
        if (!(At<uint8>(vehicle, 0x56D) & 0x40))
            continue;
        if (At<float>(vehicle, 0x634) <= 0.0f)
            continue;
        float score = EvaluateTargetForHeatSeekingMissile(
            vehicle, start, dir, range, arg5, ignore);
        if (score >= 0.0f && score < bestScore) {
            bestScore = score;
            best = vehicle;
        }
    }
    return best;
}

// 0x708AA8
float CWeapon::EvaluateTargetForHeatSeekingMissile(
    CEntity* target, CVector& pos, CVector& dir, float range,
    bool arg5, CEntity* ignore) {
    CVector targetPos = Pos(target);
    CVector farPoint(pos.x + 250.0f * dir.x,
                     pos.y + 250.0f * dir.y,
                     pos.z + 250.0f * dir.z);
    float dist = Dist(targetPos, pos);
    float lineDist = ext_DistToLine(&pos, &farPoint, &targetPos);
    if (dist <= lineDist * range)
        return -1.0f;
    float score = lineDist / dist + 0.1f * std::sqrt(dist);
    if (arg5 && EntType(target) == 2 &&
        static_cast<uint32>(At<int32>(target, 0x738) - 3) < 2)
        score *= 0.25f;
    if (ignore && ignore == target)
        score *= 0.25f;
    return score;
}

// 0x706D5C
void CWeapon::DoWeaponEffect(CVector pos, CVector dir) {
    const char* name = nullptr;
    if (m_eWeaponType == WEAPONTYPE_EXTINGUISHER)
        name = "extinguisher";
    else if (m_eWeaponType == WEAPONTYPE_SPRAYCAN)
        name = "spraycan";
    else if (m_eWeaponType == WEAPONTYPE_FLAMETHROWER)
        name = "flamethrower";
    if (!name) {
        // Orig cmp #0x12 (disasm 0x706E9C): molotov yang
        // diam, bukan teargas (batch36).
        if (m_eWeaponType != WEAPONTYPE_MOLOTOV && m_pWeaponFxSys) {
            ext_FxKill(m_pWeaponFxSys);
            m_pWeaponFxSys = nullptr;
        }
        return;
    }
    RwMatrixTag* matrix = ext_RwMatrixCreate();
    ext_CreateMatFromVec(ext_g_fx, matrix, &pos, &dir);
    if (!m_pWeaponFxSys) {
        CVector zero(0.0f, 0.0f, 0.0f);
        m_pWeaponFxSys =
            ext_CreateFxSystem(ext_g_fxMan, name, &zero, matrix, 0);
        if (m_pWeaponFxSys) {
            ext_FxCopyParentMatrix(m_pWeaponFxSys);
            ext_FxPlay(m_pWeaponFxSys);
            ext_FxSetMustCreatePrts(m_pWeaponFxSys, 1);
            ext_FxSetConstTime(m_pWeaponFxSys, 1, 1.0f);
        }
    } else {
        ext_FxSetMatrix(m_pWeaponFxSys, matrix);
        ext_FxSetConstTime(m_pWeaponFxSys, 1, 1.0f);
    }
    ext_RwMatrixDestroy(matrix);
}

// 0x706EBC
bool CWeapon::LaserScopeDot(CVector* pos, float* size) {
    CWeaponInfoLayout* info = Info(m_eWeaponType, 1);
    float range = info->m_fWeaponRange;
    CVector front = CamFront();
    CVector source = CamSource();
    CVector start(source.x + front.x * 0.5f,
                  source.y + front.y * 0.5f,
                  source.z + front.z * 0.5f);
    front.Normalise();
    CVector end(start.x + front.x * range,
                start.y + front.y * range,
                start.z + front.z * range);
    CColPoint colPoint;
    CEntity* hit = nullptr;
    if (!CWorld::ProcessLineOfSight(start, end, colPoint, hit, true,
                                    true, true, true, false, false,
                                    false, false))
        return false;
    CVector screen;
    float depth = 0.0f;
    float height = 0.0f;
    if (!ext_CalcScreenCoors(colPoint.m_vecPosition, &screen,
                             &depth, &height, true, true))
        return false;
    *pos = screen;
    *size = depth / 20.0f;
    // Trailing RegisterCorona args TERAMATI disasm ab39a4ce
    // 0x706EBC: float regs s2=0, s3=1.5, s4=15 (batch audit).
    ext_RegisterCorona(
        reinterpret_cast<uint64>(this) + 7, nullptr, 0x80, 0, 0,
        0xFF, colPoint.m_vecPosition, 1.2f, 50.0f, 0, 0, 1, 0, 1,
        0.0f, false, 1.5f, false, 15.0f, false, false);
    return true;
}

// 0x707098
void CWeapon::FireInstantHitFromCar2(CVector start, CVector end,
                                     CVehicle* vehicle,
                                     CEntity* owner) {
    Info(m_eWeaponType, 1); // result discarded (TERAMATI)
    CPed* player = ext_FindPlayerPed(-1);
    ext_ReportCrime(1, reinterpret_cast<CEntity*>(player), player);
    CEntity* eventOwner =
        owner ? owner : reinterpret_cast<CEntity*>(vehicle);
    alignas(8) char gunShot[0x80];
    ext_EventGunShotCtor(
        gunShot, eventOwner, start, end,
        m_eWeaponType == WEAPONTYPE_PISTOL_SILENCED ||
            m_eWeaponType == WEAPONTYPE_TEARGAS);
    ext_EventGroupAdd(ext_GetEventGlobalGroup(), gunShot, false);
    ext_InterestingEventsAdd(ext_g_InterestingEvents, 0x16, owner);
    CVector zero(0.0f, 0.0f, 0.0f);
    ext_AddLight(0, start, zero, 3.0f, 0.25f, 0.22f, 0.0f, 0,
                 false, nullptr);
    CWorld::bIncludeBikers = 1;
    CWorld::pIgnoreEntity = reinterpret_cast<CEntity*>(vehicle);
    ext_HandleGunShot(&start, &end);
    ext_GunShotSetsOilOnFire(&start, &end);
    CColPoint colPoint;
    CEntity* hit = nullptr;
    CWorld::ProcessLineOfSight(start, end, colPoint, hit, true,
                               true, true, true, true, false, false,
                               true);
    CWorld::ResetLineTestOptions();
    DoBulletImpact(owner, hit, &start, &end, &colPoint, 0);
    ext_EventGunShotDtor(gunShot);
}

// 0x707730
void CWeapon::Update(CPed* ped) {
    int8 skill = ped ? ext_PedGetWeaponSkill(ped, m_eWeaponType)
                     : int8(1);
    CWeaponInfoLayout* info = Info(m_eWeaponType, skill);
    auto reloadSample = [&](uint16 sample, uint32 baseTime,
                            int32 eventId) {
        if (!sample)
            return;
        uint32 when = baseTime + sample;
        if (CTimer::m_snPreviousTimeInMilliseconds < when &&
            when <= CTimer::m_snTimeInMilliseconds)
            ext_AddAudioEvent(
                static_cast<char*>(static_cast<void*>(ped)) + 0x470,
                eventId);
    };
    auto aimOffsets = [&]() -> const tAnimAimOffsets& {
        return ext_ms_aWeaponAimOffsets[info->m_nAimOffsetIndex];
    };
    switch (m_eState) {
    case WEAPONSTATE_FIRING:
        if (ped && (static_cast<uint32>(m_eWeaponType) | 2) == 27) {
            bool crouched = At<uint64>(ped, 0x584) & 0x4000000;
            const tAnimAimOffsets& offsets = aimOffsets();
            reloadSample(crouched ? offsets.nReloadSampleCrouchedA
                                  : offsets.nReloadSampleA,
                         m_nTimer, 0x92);
            reloadSample(crouched ? offsets.nReloadSampleCrouchedB
                                  : offsets.nReloadSampleB,
                         m_nTimer, 0x93);
        }
        if (CTimer::m_snTimeInMilliseconds > m_nTimer) {
            m_eState = (info->m_eFireType != 0 && m_nAmmoTotal == 0)
                           ? WEAPONSTATE_OUT_OF_AMMO
                           : WEAPONSTATE_READY;
        }
        return;
    case WEAPONSTATE_RELOADING: {
        bool animPath = false;
        if (ped && static_cast<int32>(m_eWeaponType) < 0x2F) {
            uint32 flags = info->m_nFlags;
            if (flags & 0x1000) {
                bool fastReload =
                    At<uint8>(&CWorld::Players[CWorld::PlayerInFocus],
                              0x189) &&
                    ext_PedIsPlayer(ped);
                if (!fastReload)
                    animPath = true;
            }
            if (animPath) {
                uint32 assocId = (flags & 0x1000) ? 0xE2 : 0;
                void* assoc = ext_RpAnimBlendClumpGetAssociation(
                    At<RwClump*>(ped, 0x20), assocId);
                if (!assoc) {
                    assocId = (flags & 0x2000)
                                  ? ((flags & 0x1000) ? 0xE3 : 0)
                                  : 0;
                    assoc = ext_RpAnimBlendClumpGetAssociation(
                        At<RwClump*>(ped, 0x20), assocId);
                }
                void* taskUseGun = ext_GetTaskUseGun(
                    At<void*>(ped, 0x538));
                if (!assoc) {
                    if (taskUseGun &&
                        m_nTimer < CTimer::m_snTimeInMilliseconds)
                        m_nTimer = CTimer::m_snTimeInMilliseconds;
                } else {
                    bool crouched =
                        At<uint64>(ped, 0x584) & 0x4000000;
                    const tAnimAimOffsets& offsets = aimOffsets();
                    float animTime = At<float>(assoc, 0x38);
                    float prevTime = At<float>(assoc, 0x40);
                    uint16 sampleA =
                        crouched ? offsets.nReloadSampleCrouchedA
                                 : offsets.nReloadSampleA;
                    uint16 sampleB =
                        crouched ? offsets.nReloadSampleCrouchedB
                                 : offsets.nReloadSampleB;
                    if (sampleA * 0.001f <= animTime &&
                        animTime - prevTime < sampleA * 0.001f)
                        ext_AddAudioEvent(
                            static_cast<char*>(
                                static_cast<void*>(ped)) +
                                0x470,
                            0x92);
                    if (sampleB * 0.001f <= animTime &&
                        animTime - prevTime < sampleB * 0.001f)
                        ext_AddAudioEvent(
                            static_cast<char*>(
                                static_cast<void*>(ped)) +
                                0x470,
                            0x93);
                    if (m_nTimer <
                            CTimer::m_snTimeInMilliseconds &&
                        animTime /
                                At<float>(At<char*>(assoc, 0x28),
                                          0x18) <
                            0.9f)
                        m_nTimer = CTimer::m_snTimeInMilliseconds;
                }
            } else {
                uint32 base = m_nTimer -
                              ext_GetWeaponReloadTime(info);
                bool crouched = At<uint64>(ped, 0x584) & 0x4000000;
                const tAnimAimOffsets& offsets = aimOffsets();
                reloadSample(crouched
                                 ? offsets.nReloadSampleCrouchedA
                                 : offsets.nReloadSampleA,
                             base, 0x92);
                reloadSample(crouched
                                 ? offsets.nReloadSampleCrouchedB
                                 : offsets.nReloadSampleB,
                             base, 0x93);
            }
        }
        if (m_nTimer < CTimer::m_snTimeInMilliseconds) {
            if (m_nAmmoTotal != 0) {
                CWeaponInfoLayout* reloadInfo =
                    Info(m_eWeaponType, skill);
                m_nAmmoInClip =
                    ClipFromTotal(m_nAmmoTotal, reloadInfo);
            }
            m_eState = WEAPONSTATE_READY;
        }
        break;
    }
    case WEAPONSTATE_MELEE_MADECONTACT:
        m_eState = WEAPONSTATE_READY;
        if (!m_pWeaponFxSys)
            return;
        break;
    default:
        break;
    }
    if (m_pWeaponFxSys && m_eWeaponType != WEAPONTYPE_TEARGAS) {
        ext_FxKill(m_pWeaponFxSys);
        m_pWeaponFxSys = nullptr;
    }
}

// 0x7086D0. outY is dereferenced whenever outX is non-null
// (TERAMATI quirk).
CEntity* CWeapon::FindNearestTargetEntityWithScreenCoors(
    float x, float y, float range, CVector pos, float* outX,
    float* outY) {
    int32 width = At<int32>(ext_RsGlobal, 8);
    int32 height = At<int32>(ext_RsGlobal, 0xC);
    const char* mission = ext_CurrentMissionName();
    bool rampage = std::strcmp(mission, "run_co") == 0 ||
                   std::strcmp(mission, "run_de") == 0 ||
                   std::strcmp(mission, "run_ls") == 0 ||
                   std::strcmp(mission, "run_lv") == 0 ||
                   std::strcmp(mission, "run_sf") == 0;
    float bestScreenDist = width / 15.0f;
    float centreX = (x * 0.5f + 0.5f) * width;
    float centreY = (y * 0.5f + 0.5f) * height;
    CEntity* best = nullptr;
    struct Pool {
        char* objects;
        int8* byteMap;
        int32 size;
    };
    for (int pass = 0; pass < 2; pass++) {
        Pool* pool = static_cast<Pool*>(
            pass == 0 ? ext_ms_pPedPool : ext_ms_pVehiclePool);
        std::size_t stride = pass == 0 ? 0x9C8 : 0xC68;
        for (int32 i = pool->size - 1; i >= 0; i--) {
            if (pool->byteMap[i] < 0)
                continue;
            CEntity* entity = reinterpret_cast<CEntity*>(
                pool->objects + static_cast<std::size_t>(i) * stride);
            if (!entity)
                continue;
            if (pass == 0) {
                if (At<int32>(entity, 0x54C) == 0x37)
                    continue;
                if (At<uint8>(entity, 0x585) & 1)
                    continue;
                if (!rampage &&
                    !ext_ThisPedShouldBeKilledForFrenzy(
                        reinterpret_cast<CPed*>(entity)))
                    continue;
            } else {
                if (entity == reinterpret_cast<CEntity*>(
                                  ext_FindPlayerVehicle(-1, false)))
                    continue;
                if (!rampage &&
                    !ext_ThisVehicleShouldBeKilledForFrenzy(
                        reinterpret_cast<CVehicle*>(entity)))
                    continue;
            }
            CVector screen;
            float w = 0.0f, h = 0.0f;
            if (!ext_CalcScreenCoors(Pos(entity), &screen, &w, &h,
                                     true, true))
                continue;
            float dx = screen.x - centreX;
            float dy = screen.y - centreY;
            float screenDist = std::sqrt(dx * dx + dy * dy);
            if (screenDist >= bestScreenDist)
                continue;
            CVector entityPos = Pos(entity);
            float ddx = entityPos.x - pos.x;
            float ddy = entityPos.y - pos.y;
            float ddz = entityPos.z - pos.z;
            if (ddx * ddx + ddy * ddy + ddz * ddz >= range * range)
                continue;
            best = entity;
            bestScreenDist = screenDist;
            if (outX) {
                *outX = screen.x / (width * 0.5f) - 1.0f;
                *outY = screen.y / (height * 0.5f) - 1.0f;
            }
        }
    }
    return best;
}

// 0x701494. arg7: force target aiming; arg8: muzzle fx /
// gunshell enabled (names INFERENSI from use).
bool CWeapon::FireInstantHit(CEntity* owner, CVector* origin,
                             CVector* muzzle, CEntity* target,
                             CVector* targetPos, CVector* altPos,
                             bool arg7, bool arg8) {
    CPed* pedOwner = IsPed(owner) ? reinterpret_cast<CPed*>(owner)
                                  : nullptr;
    CWeaponInfoLayout* info =
        Info(m_eWeaponType,
             pedOwner ? ext_PedGetWeaponSkill(pedOwner,
                                              m_eWeaponType)
                      : int8(1));
    CVector start = altPos ? *altPos : *origin;
    CVector muzzlePos = *muzzle;
    CVector end(0.0f, 0.0f, 0.0f);
    CVector dir(0.0f, 0.0f, 0.0f);
    CColPoint colPoint;
    CEntity* hit = nullptr;
    float spread = 0.0f;
    void* taskUseGun = nullptr;
    if (pedOwner) {
        spread = (100.0f - At<uint8>(owner, 0x8DE)) /
                 info->m_fAccuracy;
        if (At<void*>(owner, 0x540) &&
            (At<uint8>(owner, 0x587) & 4))
            spread *= 0.5f;
        taskUseGun = ext_GetTaskUseGun(At<void*>(owner, 0x538));
    }
    if (static_cast<uint32>(m_eWeaponType) - 25 < 3) {
        spread = 0.0f;
        CWorld::fWeaponSpreadRate =
            ext_SHOTGUN_SPREAD_RATE / info->m_fAccuracy;
    }
    auto randomSpread = [&](CVector& vec, float factor) {
        vec.x += (-0.2f + 0.4f * std::rand() *
                              4.656612873077393e-10f) *
                 factor;
        vec.y += (-0.2f + 0.4f * std::rand() *
                              4.656612873077393e-10f) *
                 factor;
        vec.z += (-0.1f + 0.2f * std::rand() *
                              4.656612873077393e-10f) *
                 factor;
    };
    auto playerWobble = [&](float scaleDist, bool twoPlayer) {
        // Player aim wobble (TERAMATI): perpendicular basis from
        // camera front/up fields or from the shot direction,
        // sin/cos over time, accumulator grows by damage/25.
        void* playerData = At<void*>(owner, 0x540);
        float factor = spread;
        float distScale = scaleDist / info->m_fWeaponRange;
        if (distScale > 1.0f)
            distScale = 1.0f;
        factor = factor * distScale * ext_fPlayerAimScale *
                 At<float>(playerData, 0x38);
        float radius = factor;
        if (!twoPlayer) {
            float half = factor * 0.5f;
            if (half > 0.2f)
                half = 0.2f;
            radius = half + (factor - half) * std::rand() *
                                4.656612873077393e-10f;
        }
        CVector basisA, basisB;
        int16 mode = At<int16>(ext_TheCamera, 0x186);
        if (twoPlayer && mode == 0x31)
            ext_GetTwoPlayerAimVector(ext_TheCamera + 0x178,
                                      basisA);
        if (mode == 0x35 || mode == 0x37 ||
            (twoPlayer && mode == 0x31)) {
            CVector camUp = At<CVector>(ext_TheCamera, 0x304);
            basisA = CrossProduct(At<CVector>(ext_TheCamera, 0x2E0),
                                  camUp);
            basisB = camUp;
        } else {
            CVector up(0.0f, 0.0f, 1.0f);
            basisA = CrossProduct(end, up);
            basisA.Normalise();
            basisB = CrossProduct(basisA, end);
        }
        basisB.Normalise();
        float angle = ext_fPlayerAimRotRate *
                      static_cast<float>(
                          CTimer::m_snTimeInMilliseconds);
        float s = std::sin(angle);
        float c = std::cos(angle);
        end.x += s * radius * basisA.x + c * radius * basisB.x;
        end.y += s * radius * basisA.y + c * radius * basisB.y;
        end.z += s * radius * basisA.z + c * radius * basisB.z;
        At<float>(playerData, 0x38) += info->m_nDamage / 25.0f;
    };
    auto ignoreVehicleOf = [&](bool checkFlag) {
        if (!pedOwner)
            return;
        CEntity* vehicle = nullptr;
        if ((At<uint8>(owner, 0x585) & 1) &&
            At<CEntity*>(owner, 0x708))
            vehicle = At<CEntity*>(owner, 0x708);
        else if (At<CEntity*>(owner, 0x150) &&
                 EntType(At<CEntity*>(owner, 0x150)) == 2)
            vehicle = At<CEntity*>(owner, 0x150);
        if (vehicle &&
            (!checkFlag || !(At<uint8>(vehicle, 0x56D) & 4)))
            CWorld::pIgnoreEntity = vehicle;
    };
    bool lineTestDone = false;
    if (!taskUseGun || !At<int8>(taskUseGun, 0x16)) {
        bool targetAiming =
            pedOwner && (target || targetPos) &&
            ((At<uint32>(owner, 0x698) & 1) || arg7);
        uint16 mode = static_cast<uint16>(CamMode());
        bool thirdPerson =
            pedOwner && ext_PedIsPlayer(pedOwner) && mode >= 0x31 &&
            mode - 0x31 <= 16 &&
            ((0x10D >> ((mode - 0x31) >> 1)) & 1);
        if (targetAiming) {
            CVector point;
            if (targetPos) {
                point = *targetPos;
            } else if (EntType(target) == 2 &&
                       ext_m_pTappedGasTankVehicle ==
                           reinterpret_cast<CVehicle*>(target)) {
                point = ext_GetGasTankPosition(
                    reinterpret_cast<CVehicle*>(target));
            } else if (EntType(target) == 3) {
                void* playerData = At<void*>(owner, 0x540);
                if (!playerData) {
                    ext_PedGetBonePosition(
                        reinterpret_cast<CPed*>(target), point, 3,
                        false);
                } else {
                    point = At<CVector>(playerData, 0x90);
                    point.z = At<float>(playerData, 0x98);
                    ext_PedGetTransformedBonePosition(
                        reinterpret_cast<CPed*>(target), point,
                        At<uint32>(playerData, 0x8C), false);
                }
            } else {
                point = Pos(target);
            }
            dir = CVector(point.x - start.x, point.y - start.y,
                          point.z - start.z);
            dir.Normalise();
            float range = info->m_fWeaponRange *
                          TargetWeaponRangeMultiplier(target, owner);
            end = CVector(start.x + dir.x * range,
                          start.y + dir.y * range,
                          start.z + dir.z * range);
            if (spread == 0.0f || !At<void*>(owner, 0x540)) {
                if (spread > 0.0f) {
                    if (target && EntType(target) == 3 &&
                        ext_PedIsPlayer(
                            reinterpret_cast<CPed*>(target))) {
                        float speed = std::sqrt(
                            At<float>(target, 0x68) *
                                At<float>(target, 0x68) +
                            At<float>(target, 0x6C) *
                                At<float>(target, 0x6C) +
                            At<float>(target, 0x70) *
                                At<float>(target, 0x70));
                        if (speed > 0.33f)
                            speed = 0.33f;
                        spread *= speed * 0.3f / 0.33f + 0.8f;
                    }
                    randomSpread(end, spread);
                }
            } else {
                playerWobble(ext_fPlayerAimScaleDist, false);
            }
            ignoreVehicleOf(true);
            if (ext_PedIsPlayer(pedOwner))
                CWorld::bIncludeDeadPeds = 1;
            CWorld::bIncludeBikers = 1;
            ext_HandleGunShot(&start, &end);
            ext_GunShotSetsOilOnFire(&start, &end);
            CWorld::ProcessLineOfSight(start, end, colPoint, hit,
                                       true, true, true, true, true,
                                       false, false, true);
            lineTestDone = true;
        } else if (thirdPerson) {
            CVector camStart = start;
            if (targetPos) {
                end = *targetPos;
            } else {
                ext_Find3rdPersonCamTargetVector(
                    ext_TheCamera, info->m_fWeaponRange * 3.0f,
                    start, camStart, end);
            }
            dir = CVector(end.x - start.x, end.y - start.y,
                          end.z - start.z);
            dir.Normalise();
            if (spread != 0.0f)
                playerWobble(ext_fPlayerAimScaleDist * 3.0f, true);
            ignoreVehicleOf(true);
            if (!CWorld::pIgnoreEntity)
                CWorld::pIgnoreEntity = owner;
            CWorld::bIncludeDeadPeds = 1;
            CWorld::bIncludeCarTyres = 1;
            CWorld::bIncludeBikers = 1;
            ext_HandleGunShot(&camStart, &end);
            ext_GunShotSetsOilOnFire(&camStart, &end);
            CWorld::ProcessLineOfSight(camStart, end, colPoint, hit,
                                       true, true, true, true, true,
                                       false, false, true);
            if (hit) {
                float dx = colPoint.m_vecPosition.x - camStart.x;
                float dy = colPoint.m_vecPosition.y - camStart.y;
                float mult =
                    TargetWeaponRangeMultiplier(hit, owner);
                if (std::sqrt(dx * dx + dy * dy) <=
                    mult * info->m_fWeaponRange)
                    CheckForShootingVehicleOccupant(
                        &hit, &colPoint, m_eWeaponType, camStart,
                        end);
                else
                    hit = nullptr;
            }
            lineTestDone = true;
        } else if (EntType(owner) == 2) {
            CMatrix* mat = EnsureMatrix(owner);
            dir = CVector(mat->xy, mat->yy, mat->zy);
            float factor;
            if (EntStatus(owner) == 0) {
                end = CVector(start.x + dir.x * info->m_fWeaponRange,
                              start.y + dir.y * info->m_fWeaponRange,
                              start.z + dir.z * info->m_fWeaponRange);
                CEntity* shooter =
                    (At<uint8>(owner, 0x5A) & 0xF8) == 0x40
                        ? reinterpret_cast<CEntity*>(
                              ext_FindPlayerPed(-1))
                        : At<CEntity*>(owner, 0x5A0);
                DoDriveByAutoAiming(
                    shooter, reinterpret_cast<CVehicle*>(owner),
                    &start, &end,
                    static_cast<uint32>(At<int32>(owner, 0x738) - 3) <
                        2);
                dir = CVector(end.x - start.x, end.y - start.y,
                              end.z - start.z);
                dir.Normalise();
                int16 model = At<int16>(owner, 0x32);
                factor = (model == 0x1BF || model == 0x1D5)
                             ? 0.1f
                             : (model == 0x234 ? 0.1f : 0.3f);
            } else {
                factor = 0.6f;
            }
            randomSpread(dir, factor);
            dir.Normalise();
            end = CVector(start.x + dir.x * info->m_fWeaponRange,
                          start.y + dir.y * info->m_fWeaponRange,
                          start.z + dir.z * info->m_fWeaponRange);
            CWorld::pIgnoreEntity = owner;
            ext_HandleGunShot(&start, &end);
            ext_GunShotSetsOilOnFire(&start, &end);
            CWorld::ProcessLineOfSight(start, end, colPoint, hit,
                                       true, true, true, true, true,
                                       false, false, true);
            lineTestDone = true;
        } else {
            CMatrix* mat = EnsureMatrix(owner);
            dir = CVector(mat->xy, mat->yy, mat->zy);
            end = CVector(muzzlePos.x + dir.x * info->m_fWeaponRange,
                          muzzlePos.y + dir.y * info->m_fWeaponRange,
                          muzzlePos.z + dir.z * info->m_fWeaponRange);
            if (pedOwner && (At<uint8>(owner, 0x58B) & 2) &&
                (!ext_PedIsPlayer(pedOwner) ||
                 !(info->m_nFlags & 1)))
                DoDoomAiming(owner, &start, &end);
            CEntity* ignore = owner;
            if (pedOwner) {
                if ((At<uint8>(owner, 0x585) & 1) &&
                    At<CEntity*>(owner, 0x708))
                    ignore = At<CEntity*>(owner, 0x708);
                else if (At<CEntity*>(owner, 0x150) &&
                         EntType(At<CEntity*>(owner, 0x150)) == 2)
                    ignore = At<CEntity*>(owner, 0x150);
            }
            CWorld::pIgnoreEntity = ignore;
            CWorld::bIncludeBikers = 1;
            ext_HandleGunShot(&start, &end);
            ext_GunShotSetsOilOnFire(&start, &end);
            CWorld::ProcessLineOfSight(start, end, colPoint, hit,
                                       true, true, true, true, true,
                                       false, false, true);
            lineTestDone = true;
        }
    } else {
        end = CVector(info->m_fWeaponRange, 0.0f, 0.0f);
        void* hierarchy = ext_GetAnimHierarchyFromSkinClump(
            At<RwClump*>(owner, 0x20));
        int32 index = ext_RpHAnimIDGetIndex(
            hierarchy, At<int32>(At<void*>(owner, 0x5C8), 0x18));
        char* matrices = static_cast<char*>(
            ext_RpHAnimHierarchyGetMatrixArray(hierarchy));
        ext_RwV3dTransformPoints(&end, &end, 1,
                                 matrices + index * 0x40);
        dir = CVector(end.x - start.x, end.y - start.y,
                      end.z - start.z);
        dir.Normalise();
        ignoreVehicleOf(false);
        if (pedOwner && ext_PedIsPlayer(pedOwner))
            CWorld::bIncludeDeadPeds = 1;
        CWorld::bIncludeBikers = 1;
        ext_HandleGunShot(&start, &end);
        ext_GunShotSetsOilOnFire(&start, &end);
        CWorld::ProcessLineOfSight(start, end, colPoint, hit, true,
                                   true, true, true, true, false,
                                   false, true);
        lineTestDone = true;
    }
    (void)lineTestDone;

    alignas(8) char gunShot[0x80];
    ext_EventGunShotCtor(
        gunShot, owner, start, end,
        m_eWeaponType == WEAPONTYPE_PISTOL_SILENCED ||
            m_eWeaponType == WEAPONTYPE_TEARGAS);
    ext_EventGroupAdd(ext_GetEventGlobalGroup(), gunShot, false);
    alignas(8) char whizzed[0x80];
    ext_EventGunShotWhizzedByCtor(
        whizzed, owner, start, end,
        m_eWeaponType == WEAPONTYPE_PISTOL_SILENCED);
    ext_EventGroupAdd(ext_GetEventGlobalGroup(), whizzed, false);
    ext_InterestingEventsAdd(ext_g_InterestingEvents, 0x16, owner);

    if (arg8) {
        float shellOffset = 0.2f;
        float shellSize = 0.3f;
        bool doFx = true;
        switch (m_eWeaponType) {
        case WEAPONTYPE_PISTOL:
        case WEAPONTYPE_PISTOL_SILENCED:
        case WEAPONTYPE_DESERT_EAGLE:
        case WEAPONTYPE_COUNTRYRIFLE:
            shellSize = 0.25f;
            break;
        case WEAPONTYPE_SHOTGUN:
        case WEAPONTYPE_SAWNOFF_SHOTGUN:
        case WEAPONTYPE_SPAS12_SHOTGUN:
            shellOffset = 0.3f;
            shellSize = 0.45f;
            break;
        case WEAPONTYPE_MICRO_UZI:
        case WEAPONTYPE_MP5:
        case WEAPONTYPE_TEC9:
            break;
        case WEAPONTYPE_AK47:
        case WEAPONTYPE_M4:
        case WEAPONTYPE_MINIGUN: {
            shellSize = 0.25f;
            shellOffset = 0.65f;
            if (static_cast<int32>((info->m_animLoopEnd -
                                    info->m_animLoopStart) *
                                   900.0f) < 0x32) {
                static uint8 counter = 0; // 0xD2B068
                counter++;
                if (counter & 1)
                    doFx = false;
            }
            break;
        }
        default:
            doFx = false;
            break;
        }
        if (doFx) {
            CVector zero(0.0f, 0.0f, 0.0f);
            ext_AddLight(0, muzzlePos, zero, 3.0f, 0.25f, 0.22f,
                         0.0f, 0, false, nullptr);
            bool noFlashFrame =
                !pedOwner || !At<void*>(owner, 0x658);
            ext_TriggerGunshot(ext_g_fx, owner, muzzlePos, dir,
                               noFlashFrame);
            CVector shellPos(muzzlePos.x - dir.x * shellOffset,
                             muzzlePos.y - dir.y * shellOffset,
                             muzzlePos.z - dir.z * shellOffset);
            CMatrix* mat = EnsureMatrix(owner);
            CVector2D shellDir(mat->xx, mat->yx);
            AddGunshell(owner, shellPos, shellDir, shellSize);
        }
    }

    // Water splash (TERAMATI branch structure).
    bool splashCheck = false;
    if (!target) {
        bool playerDown =
            pedOwner && ext_PedIsPlayer(pedOwner) &&
            start.z > end.z;
        bool statusDown = EntStatus(owner) == 0 && start.z > end.z;
        splashCheck = playerDown || statusDown;
    } else {
        splashCheck = EntType(target) >= 2 && EntType(target) <= 4 &&
                      (At<uint8>(target, 0x65) & 1);
    }
    if (splashCheck) {
        CVector splashPos;
        bool inWater = false;
        if (hit)
            inWater = ext_TestLineAgainstWater(
                start, colPoint.m_vecPosition, &splashPos);
        if (!inWater && !hit)
            inWater =
                ext_TestLineAgainstWater(start, end, &splashPos);
        if (inWater) {
            ext_TriggerBulletSplash(ext_g_fx, splashPos);
            ext_ReportBulletHit(ext_AudioEngine, nullptr, 0x27,
                                splashPos, 0.0f);
        }
    }

    if (CWorld::fWeaponSpreadRate <= 0.0f || !hit ||
        (EntType(hit) == 2 &&
         static_cast<uint8>(At<uint8>(&colPoint, 0x24) - 13) < 4)) {
        DoBulletImpact(owner, hit, &muzzlePos, &end, &colPoint, 0);
    } else {
        int32 iteration = 0;
        while (hit) {
            int32 numPellets = m_eWeaponType == WEAPONTYPE_SPAS12_SHOTGUN
                                   ? ext_SPAS_NUM_PELLETS
                                   : ext_SHOTGUN_NUM_PELLETS;
            alignas(8) char matrixBuf[0x50];
            CMatrix& pelletMatrix =
                *reinterpret_cast<CMatrix*>(matrixBuf);
            SetUpPelletCol(numPellets, owner, hit, start, colPoint,
                           pelletMatrix);
            float pelletDists[32];
            for (int i = 0; i < 32; i++)
                pelletDists[i] = 1.0f;
            CColModel* hitCol;
            if (EntType(hit) == 3)
                hitCol = static_cast<CColModel*>(
                    ext_AnimatePedColModelSkinned(
                        ext_ms_modelInfoPtrs[At<int16>(hit, 0x32)],
                        At<RwClump*>(hit, 0x20)));
            else
                hitCol = ext_EntityGetColModel(hit);
            CMatrix* hitMatrix = EnsureMatrix(hit);
            ext_ProcessColModels(pelletMatrix, ms_PelletTestCol,
                                 *hitMatrix, *hitCol,
                                 CWorld::m_aTempColPts,
                                 CWorld::m_aTempColPts, pelletDists,
                                 false);
            int32 numHit = 0;
            int32 lastHit = -1;
            for (int32 i = 0; i < numPellets && i < 32; i++) {
                if (pelletDists[i] < 1.0f) {
                    numHit++;
                    lastHit = i;
                }
            }
            for (int32 i = 0; i < numPellets && i < 32; i++) {
                if (pelletDists[i] >= 1.0f)
                    continue;
                int32 pelletCount = i == lastHit ? -numHit : 1;
                DoBulletImpact(owner, hit, &muzzlePos,
                               &CWorld::m_aTempColPts[i]
                                    .m_vecPosition,
                               &CWorld::m_aTempColPts[i],
                               pelletCount);
            }
            CEntity* previousHit = hit;
            bool vehicleHit = (At<uint8>(hit, 0x5A) & 6) == 2;
            if (!vehicleHit) {
                DoBulletImpact(owner, hit, &muzzlePos, &end,
                               &colPoint, 0);
                hit = nullptr;
            } else if (pelletDists[0] == 1.0f) {
                if (iteration < 1) {
                    start = colPoint.m_vecPosition;
                    hit = nullptr;
                    CWorld::pIgnoreEntity = previousHit;
                    ext_HandleGunShot(&start, &end);
                    ext_GunShotSetsOilOnFire(&start, &end);
                    CWorld::ProcessLineOfSight(
                        start, end, colPoint, hit, true, true, true,
                        true, true, false, false, true);
                } else {
                    hit = nullptr;
                }
            } else if (iteration > 0 ||
                       static_cast<float>(numHit) /
                               static_cast<float>(numPellets) >=
                           0.5f) {
                hit = nullptr;
            } else {
                start = colPoint.m_vecPosition;
                hit = nullptr;
                CWorld::pIgnoreEntity = previousHit;
                ext_HandleGunShot(&start, &end);
                ext_GunShotSetsOilOnFire(&start, &end);
                CWorld::ProcessLineOfSight(start, end, colPoint, hit,
                                           true, true, true, true,
                                           true, false, false, true);
            }
            ext_MatrixDtor(&pelletMatrix);
            iteration++;
        }
    }
    CWorld::ResetLineTestOptions();
    ext_EventGunShotWhizzedByDtor(whizzed);
    ext_EventGunShotDtor(gunShot);
    return true;
}
