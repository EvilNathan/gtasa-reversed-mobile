// Host tests for CWeapon (reversed, NOT verified on device).
// Externals stubbed here; meaningful stubs only where a test
// exercises the path. Stubs for symbols already reversed in
// other repo files are weak (attribute in front).
#include "../source/game/Weapons/Weapon.h"
#include "../source/game/Core/Entity.h"
#include "../source/game/Core/World.h"
#include "../source/game/Core/Timer.h"
#include "../source/game/Maths/Maths.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { \
    std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); failures++; } } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 1e-4f)

// ---- generic stubs ----
#define STUB(mangled) \
    extern "C" void stub_##mangled() __asm__(#mangled); \
    extern "C" void stub_##mangled() {}
STUB(_Z13CamShakeNoPosP7CCameraf)
STUB(_Z14RwMatrixCreatev)
STUB(_Z15RwMatrixDestroyP11RwMatrixTag)
STUB(_Z17FindPlayerVehicleib)
STUB(_Z17RpHAnimIDGetIndexP16RpHAnimHierarchyi)
STUB(_Z19GetEventGlobalGroupv)
STUB(_Z20RwV3dTransformPointsP5RwV3dPKS_iPK11RwMatrixTag)
STUB(_Z29GetAnimHierarchyFromSkinClumpP7RpClump)
STUB(_Z30RpAnimBlendClumpGetAssociationP7RpClumpj)
STUB(_Z30RpHAnimHierarchyGetMatrixArrayP16RpHAnimHierarchy)
STUB(_Z35RpAnimBlendClumpGetFirstAssociationP7RpClumpj)
STUB(_Z6InvertRK7CMatrixRS_)
STUB(_ZN10CColSphere3SetEfRK7CVectorhhh)
STUB(_ZN10CCollision16ProcessColModelsERK7CMatrixR9CColModelS2_S4_P9CColPointS6_Pfb)
STUB(_ZN10CCollision16TestLineTriangleERK8CColLinePK7CVectorRK12CColTriangleRK17CColTrianglePlane)
STUB(_ZN10CCollision17ProcessLineSphereERK8CColLineRK10CColSphereR9CColPointRf)
STUB(_ZN10CCollision23CalculateTrianglePlanesEP9CColModel)
STUB(_ZN10CExplosion10InitialiseEv)
STUB(_ZN10CExplosion6UpdateEv)
STUB(_ZN10CExplosion8ShutdownEv)
STUB(_ZN10CPedGroups14AreInSameGroupEPK4CPedS2_)
STUB(_ZN10CPlaceable14AllocateMatrixEv)
STUB(_ZN10FxSystem_c11AddParticleEP5RwV3dS1_fP11FxPrtMult_cfffh)
STUB(_ZN10FxSystem_c11PlayAndKillEv)
STUB(_ZN10FxSystem_c12SetConstTimeEhf)
STUB(_ZN10FxSystem_c16CopyParentMatrixEv)
STUB(_ZN10FxSystem_c17SetMustCreatePrtsEh)
STUB(_ZN10FxSystem_c4PlayEv)
STUB(_ZN10FxSystem_c9SetMatrixEP11RwMatrixTag)
STUB(_ZN11CAutomobile14SetPanelDamageE7ePanelsb)
STUB(_ZN11CBulletInfo10InitialiseEv)
STUB(_ZN11CBulletInfo6UpdateEv)
STUB(_ZN11CBulletInfo8ShutdownEv)
STUB(_ZN11CBulletInfo9AddBulletEP7CEntity11eWeaponType7CVectorS3_)
STUB(_ZN11CEventGroup3AddER6CEventb)
STUB(_ZN11CTheScripts18CurrentMissionNameEv)
STUB(_ZN11CWaterLevel20TestLineAgainstWaterE7CVectorS0_PS0_)
STUB(_ZN11CWeaponInfo10InitialiseEv)
STUB(_ZN11CWeaponInfo8ShutdownEv)
STUB(_ZN11FxManager_c14CreateFxSystemEPcP5RwV3dP11RwMatrixTagh)
STUB(_ZN11FxPrtMult_cC1Efffffff)
STUB(_ZN12CAnimManager12AddAnimationEP7RpClump12AssocGroupId11AnimationId)
STUB(_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf)
STUB(_ZN12CAudioEngine15ReportBulletHitEP7CEntityhR7CVectorf)
STUB(_ZN12CEventDamage16ComputeDeathAnimEP4CPedb)
STUB(_ZN12CEventDamage17ComputeDamageAnimEP4CPedb)
STUB(_ZN12CEventDamageC1EP7CEntityj11eWeaponType14ePedPieceTypeshbb)
STUB(_ZN12CEventDamageD1Ev)
STUB(_ZN12CPointLights8AddLightEh7CVectorS0_ffffhbP7CEntity)
STUB(_ZN13CBulletTraces8AddTraceEP7CVectorS1_iP7CEntity)
STUB(_ZN13CCreepingFire21TryToStartFireAtCoorsE7CVectorabbf)
STUB(_ZN13CEventGunShotC1EP7CEntity7CVectorS2_b)
STUB(_ZN13CEventGunShotD1Ev)
STUB(_ZN13CLocalisation15KickingWhenDownEv)
STUB(_ZN13CLocalisation5BloodEv)
STUB(_ZN13CPedModelInfo25AnimatePedColModelSkinnedEP7RpClump)
STUB(_ZN14CBaseModelInfo6AddRefEv)
STUB(_ZN14CBaseModelInfo9RemoveRefEv)
STUB(_ZN14CDamageManager19ProgressPanelDamageEh)
STUB(_ZN14CWeaponEffects10IsLockedOnEi)
STUB(_ZN14SurfaceInfos_c7IsGlassEj)
STUB(_ZN15CProjectileInfo10InitialiseEv)
STUB(_ZN15CProjectileInfo12RemoveNotAddEP7CEntity11eWeaponType7CVector)
STUB(_ZN15CProjectileInfo13AddProjectileEP7CEntity11eWeaponType7CVectorfPS3_S1_)
STUB(_ZN15CProjectileInfo6UpdateEv)
STUB(_ZN15CProjectileInfo8ShutdownEv)
STUB(_ZN18CInterestingEvents3AddENS_5ETypeEP7CEntity)
STUB(_ZN19CEventVehicleDamageC2EP8CVehicleP7CEntity11eWeaponType)
STUB(_ZN19CEventVehicleDamageD2Ev)
STUB(_ZN21CAnimBlendAssociation14SetCurrentTimeEf)
STUB(_ZN22CEventGunShotWhizzedByC1EP7CEntityRK7CVectorS4_b)
STUB(_ZN22CEventGunShotWhizzedByD1Ev)
STUB(_ZN23CAEPedWeaponAudioEntity13AddAudioEventEi)
STUB(_ZN28CPedDamageResponseCalculator21ComputeDamageResponseEP4CPedR18CPedDamageResponseb)
STUB(_ZN28CPedDamageResponseCalculatorC1EPK7CEntityf11eWeaponType14ePedPieceTypesb)
STUB(_ZN28CPedDamageResponseCalculatorD1Ev)
STUB(_ZN4CCam22Using3rdPersonMouseCamEv)
STUB(_ZN4CCam23Get_TwoPlayer_AimVectorER7CVector)
STUB(_ZN4CPad10StartShakeEshj)
STUB(_ZN4CPad19StartShake_DistanceEshfff)
STUB(_ZN4CPad5ClearEbb)
STUB(_ZN4CPad6GetPadEi)
STUB(_ZN4CPed10GiveWeaponE11eWeaponTypejb)
STUB(_ZN4CPed12CanSeeEntityEP7CEntityf)
STUB(_ZN4CPed13GetWeaponSlotE11eWeaponType)
STUB(_ZN4CPed15GetBonePositionER5RwV3djb)
STUB(_ZN4CPed16SetCurrentWeaponE11eWeaponType)
STUB(_ZN4CPed17GetLocalDirectionERK9CVector2D)
STUB(_ZN4CPed26GetTransformedBonePositionER5RwV3djb)
STUB(_ZN4CPed3SayEtjfhhh)
STUB(_ZN4Fx_c12AddTyreBurstER7CVectorS1_)
STUB(_ZN4Fx_c14TriggerGunshotEP7CEntityR7CVectorS3_b)
STUB(_ZN4Fx_c15AddBulletImpactER7CVectorS1_iif)
STUB(_ZN4Fx_c16CreateMatFromVecEP11RwMatrixTagP7CVectorS3_)
STUB(_ZN4Fx_c19TriggerBulletSplashER7CVector)
STUB(_ZN4Fx_c8AddBloodER7CVectorS1_if)
STUB(_ZN6CBirds13HandleGunShotEPK7CVectorS2_)
STUB(_ZN6CCrime11ReportCrimeE10eCrimeTypeP7CEntityP4CPed)
STUB(_ZN6CGlass19WasGlassHitByBulletEP7CEntity7CVector)
STUB(_ZN6CStats12GetStatValueEt)
STUB(_ZN6CStats13IncrementStatEtf)
STUB(_ZN6CStats21GetPercentageProgressEv)
STUB(_ZN6CStats24UpdateStatsWhenWeaponHitEi)
STUB(_ZN6CWorld12UseDetonatorEP7CEntity)
STUB(_ZN6CWorld20ResetLineTestOptionsEv)
STUB(_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb)
STUB(_ZN6CWorld22TestSphereAgainstWorldE7CVectorfP7CEntitybbbbbb)
STUB(_ZN7CCamera15IsSphereVisibleERK7CVectorf)
STUB(_ZN7CCamera28Find3rdPersonCamTargetVectorEf7CVectorRS0_S1_)
STUB(_ZN7CDarkel30ThisPedShouldBeKilledForFrenzyEPK4CPed)
STUB(_ZN7CDarkel34ThisVehicleShouldBeKilledForFrenzyEPK8CVehicle)
STUB(_ZN7CEntity11GetColModelEv)
STUB(_ZN7CEntity13GetIsOnScreenEv)
STUB(_ZN7CObject12ObjectDamageEfP7CVectorS1_P7CEntity11eWeaponType)
STUB(_ZN7CSprite15CalcScreenCoorsERK5RwV3dPS0_PfS4_bb)
STUB(_ZN8CColLineC1ERK7CVectorS2_)
STUB(_ZN8CCoronas14RegisterCoronaEyP7CEntityhhhhRK7CVectorffhhhhhfbfbfbb)
STUB(_ZN8CGeneral21GetAngleBetweenPointsEffff)
STUB(_ZN8CPickups12PictureTakenEv)
STUB(_ZN8CShadows20GunShotSetsOilOnFireEPK7CVectorS2_)
STUB(_ZN8CVehicle13InflictDamageEP7CEntity11eWeaponTypef7CVector)
STUB(_ZN8CVehicle18GetGasTankPositionEv)
STUB(_ZN8CVehicle24GetPlaneGunsAutoAimAngleEv)
STUB(_ZN9CColModel12AllocateDataEiiiiib)
STUB(_ZN9CColModel22RemoveCollisionVolumesEv)
STUB(_ZN9CPhysical10ApplyForceE7CVectorS0_b)
STUB(_ZN9CPhysical15AddToMovingListEv)
STUB(_ZN9CShotInfo10InitialiseEv)
STUB(_ZN9CShotInfo6UpdateEv)
STUB(_ZN9CShotInfo7AddShotEP7CEntity11eWeaponType7CVectorS3_)
STUB(_ZN9CShotInfo8ShutdownEv)
STUB(_ZNK12CEventDamage10AffectsPedEP4CPed)
STUB(_ZNK12CTaskManager13GetActiveTaskEv)
STUB(_ZNK12CTaskManager21GetSimplestActiveTaskEv)
STUB(_ZNK14CDamageManager14GetPanelStatusEi)
STUB(_ZNK16CPedIntelligence13GetTaskUseGunEv)
STUB(_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix)
STUB(_ZNK4CPed7IsAliveEv)

#undef STUB

// ---- external variables ----
#define VAR(type, name, mangled, init) \
    extern type name __asm__(mangled); type name = init
#define VARARR(name, mangled, size) \
    extern uint8 name[size] __asm__(mangled); \
    alignas(8) uint8 name[size] = {}
VARARR(AudioEngine, "AudioEngine", 64);
VARARR(var_TheCamera, "TheCamera", 0x1000);
VARARR(var_RsGlobal, "RsGlobal", 64);
VARARR(g_fx, "g_fx", 0x100);
VARARR(g_fxMan, "g_fxMan", 64);
VARARR(g_InterestingEvents, "g_InterestingEvents", 64);
VARARR(g_LoadMonitor, "g_LoadMonitor", 64);
VARARR(g_surfaceInfos, "g_surfaceInfos", 64);
VARARR(gCrossHair, "gCrossHair", 64);
VAR(float, var_SHOTGUN_SPREAD_RATE, "SHOTGUN_SPREAD_RATE", 0.05f);
VAR(int32, var_SHOTGUN_NUM_PELLETS, "SHOTGUN_NUM_PELLETS", 15);
VAR(int32, var_SPAS_NUM_PELLETS, "SPAS_NUM_PELLETS", 8);
VAR(float, var_PELLET, "PELLET_COL_SCALE_RATIO_MULT", 1.3f);
VAR(float, var_fPlayerAimScale, "fPlayerAimScale", 0.75f);
VAR(float, var_fPlayerAimScaleDist, "fPlayerAimScaleDist", 5.0f);
VAR(float, var_fPlayerAimRotRate, "fPlayerAimRotRate", 0.006283185f);
VAR(void*, var_modelInfoPtrs, "_ZN10CModelInfo16ms_modelInfoPtrsE", nullptr);
VAR(float, var_DNBalance, "_ZN25CCustomBuildingDNPipeline17m_fDNBalanceParamE", 0.5f);
VAR(int32, var_MoonSize, "_ZN8CCoronas8MoonSizeE", 0);
VAR(void*, var_tappedGasTank, "_ZN8CVehicle23m_pTappedGasTankVehicleE", nullptr);
VARARR(var_vtable, "_ZTV25CEventVehicleDamageWeapon", 0x40);
VARARR(var_cheats, "_ZN6CCheat15m_aCheatsActiveE", 0x100);
VARARR(var_aimOffsets, "_ZN11CWeaponInfo20ms_aWeaponAimOffsetsE", 0x18 * 21);
VAR(void*, var_pedPool, "_ZN6CPools11ms_pPedPoolE", nullptr);
VAR(void*, var_vehiclePool, "_ZN6CPools15ms_pVehiclePoolE", nullptr);
VAR(void*, var_objectPool, "_ZN6CPools14ms_pObjectPoolE", nullptr);

// CTimer / CWorld statics (reversed elsewhere; defined here
// only so the test links standalone).
uint32 CTimer::m_snTimeInMilliseconds = 0;
uint32 CTimer::m_snPreviousTimeInMilliseconds = 0;
float CTimer::ms_fTimeStep = 1.0f;
CPlayerInfo CWorld::Players[2];
uint8 CWorld::PlayerInFocus = 0;
uint8 CWorld::bIncludeDeadPeds = 0;
uint8 CWorld::bIncludeCarTyres = 0;
uint8 CWorld::bIncludeBikers = 0;
CEntity* CWorld::pIgnoreEntity = nullptr;
float CWorld::fWeaponSpreadRate = 0.0f;
CColPoint CWorld::m_aTempColPts[32];

// ---- meaningful stubs ----
static char g_weaponInfo[0x70] __attribute__((aligned(8)));
static void ResetWeaponInfo() {
    std::memset(g_weaponInfo, 0, sizeof(g_weaponInfo));
    auto& fireType = *reinterpret_cast<int32*>(g_weaponInfo);
    fireType = 1;
    *reinterpret_cast<float*>(g_weaponInfo + 0x04) = 40.0f;
    *reinterpret_cast<float*>(g_weaponInfo + 0x08) = 50.0f;
    *reinterpret_cast<int16*>(g_weaponInfo + 0x20) = 30;
    *reinterpret_cast<int16*>(g_weaponInfo + 0x22) = 10;
    *reinterpret_cast<float*>(g_weaponInfo + 0x38) = 100.0f;
    *reinterpret_cast<float*>(g_weaponInfo + 0x40) = 0.0f;
    *reinterpret_cast<float*>(g_weaponInfo + 0x44) = 0.5f;
}
extern "C" void* stub_GetWeaponInfo(int32, int8)
    __asm__("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
extern "C" void* stub_GetWeaponInfo(int32, int8) {
    return g_weaponInfo;
}
extern "C" int32 stub_GetWeaponReloadTime(void*)
    __asm__("_ZN11CWeaponInfo19GetWeaponReloadTimeEv");
extern "C" int32 stub_GetWeaponReloadTime(void*) { return 1000; }

static bool g_lineHit = false;
static bool g_lineBools[8] = {};
extern "C" bool stub_ProcessLineOfSight(
    const CVector&, const CVector&, CColPoint&, CEntity*&,
    bool, bool, bool, bool, bool, bool, bool, bool)
    __asm__("_ZN6CWorld18ProcessLineOfSightERK7CVectorS2_R9CColPointRP7CEntitybbbbbbbb");
extern "C" bool stub_ProcessLineOfSight(
    const CVector&, const CVector&, CColPoint&, CEntity*& entity,
    bool b1, bool b2, bool b3, bool b4, bool b5, bool b6, bool b7,
    bool b8) {
    g_lineBools[0] = b1; g_lineBools[1] = b2; g_lineBools[2] = b3;
    g_lineBools[3] = b4; g_lineBools[4] = b5; g_lineBools[5] = b6;
    g_lineBools[6] = b7; g_lineBools[7] = b8;
    if (!g_lineHit)
        entity = nullptr;
    return g_lineHit;
}
extern "C" void stub_FindObjectsInRange(
    const CVector&, float, bool, int16*, int16, CEntity**, bool,
    bool, bool, bool, bool)
    __asm__("_ZN6CWorld18FindObjectsInRangeERK7CVectorfbPssPP7CEntitybbbbb");
extern "C" void stub_FindObjectsInRange(
    const CVector&, float, bool, int16* num, int16, CEntity**,
    bool, bool, bool, bool, bool) {
    *num = 0;
}

// Weak stubs for symbols already reversed elsewhere.
__attribute__((weak)) void CVector::Normalise() {
    float len = std::sqrt(x * x + y * y + z * z);
    if (len > 0.0f) { x /= len; y /= len; z /= len; }
}
__attribute__((weak)) CVector CrossProduct(const CVector& a,
                                           const CVector& b) {
    return CVector(a.y * b.z - a.z * b.y,
                   a.z * b.x - a.x * b.z,
                   a.x * b.y - a.y * b.x);
}
__attribute__((weak)) CVector operator*(const CMatrix& m,
                                        const CVector& v) {
    return CVector(m.xx * v.x + m.xy * v.y + m.xz * v.z + m.tx,
                   m.yx * v.x + m.yy * v.y + m.yz * v.z + m.ty,
                   m.zx * v.x + m.zy * v.y + m.zz * v.z + m.tz);
}
__attribute__((weak)) CBoundingBox::CBoundingBox() {}
__attribute__((weak)) CColModel::CColModel() {
    std::memset(static_cast<void*>(this), 0, sizeof(*this));
}
__attribute__((weak)) CColModel::~CColModel() {}
__attribute__((weak)) CMatrix::CMatrix(const CMatrix& other) {
    std::memcpy(this, &other, sizeof(*this));
}
__attribute__((weak)) CMatrix::~CMatrix() {}
__attribute__((weak)) CColPoint& CColPoint::operator=(
    const CColPoint& other) {
    std::memcpy(static_cast<void*>(this), &other, sizeof(*this));
    return *this;
}
extern "C" __attribute__((weak)) float stub_DistToLine(
    const CVector* start, const CVector* end, const CVector* point)
    __asm__("_ZN10CCollision10DistToLineEPK7CVectorS2_S2_");
extern "C" __attribute__((weak)) float stub_DistToLine(
    const CVector* start, const CVector* end,
    const CVector* point) {
    CVector dir(end->x - start->x, end->y - start->y,
                end->z - start->z);
    CVector to(point->x - start->x, point->y - start->y,
               point->z - start->z);
    float len = std::sqrt(dir.x * dir.x + dir.y * dir.y +
                          dir.z * dir.z);
    if (len == 0.0f)
        return std::sqrt(to.x * to.x + to.y * to.y + to.z * to.z);
    CVector cross = CrossProduct(dir, to);
    return std::sqrt(cross.x * cross.x + cross.y * cross.y +
                     cross.z * cross.z) /
           len;
}

static int g_fxKills = 0;
extern "C" void stub_FxKill(void*)
    __asm__("_ZN10FxSystem_c4KillEv");
extern "C" void stub_FxKill(void*) { g_fxKills++; }

extern "C" int8 stub_GetWeaponSkill(void*, int32)
    __asm__("_ZN4CPed14GetWeaponSkillE11eWeaponType");
extern "C" int8 stub_GetWeaponSkill(void*, int32) { return 1; }
extern "C" int8 stub_GetWeaponSkill2(void*)
    __asm__("_ZN4CPed14GetWeaponSkillEv");
extern "C" int8 stub_GetWeaponSkill2(void*) { return 1; }
extern "C" bool stub_IsPlayer(const void*)
    __asm__("_ZNK4CPed8IsPlayerEv");
extern "C" bool stub_IsPlayer(const void*) { return false; }
extern "C" void* stub_FindPlayerPed(int32)
    __asm__("_Z13FindPlayerPedi");
extern "C" void* stub_FindPlayerPed(int32) { return nullptr; }

int main() {
    ResetWeaponInfo();

    // Ctor: ammo clamp above only, clip from total.
    CWeapon pistol(WEAPONTYPE_PISTOL, 100);
    CHECK(pistol.m_eWeaponType == WEAPONTYPE_PISTOL);
    CHECK(pistol.m_eState == WEAPONSTATE_READY);
    CHECK(pistol.m_nAmmoTotal == 100);
    CHECK(pistol.m_nAmmoInClip == 30);
    CWeapon huge(WEAPONTYPE_PISTOL, 200000);
    CHECK(huge.m_nAmmoTotal == 99999);
    CWeapon negative(WEAPONTYPE_PISTOL, -5);
    CHECK(negative.m_nAmmoTotal == -5); // quirk: no lower clamp
    CWeapon empty(WEAPONTYPE_PISTOL, 0);
    CHECK(empty.m_nAmmoInClip == 0);

    // Type masks (TERAMATI).
    CWeapon ak(WEAPONTYPE_AK47, 10);
    CHECK(ak.IsType2Handed());
    CHECK(!pistol.IsType2Handed());
    CWeapon grenade(WEAPONTYPE_GRENADE, 10);
    CHECK(grenade.IsTypeProjectile());
    CWeapon rocket(WEAPONTYPE_ROCKETLAUNCHER, 10);
    CHECK(!rocket.IsTypeProjectile()); // mask quirk
    CHECK(CWeapon::CanBeUsedFor2Player(WEAPONTYPE_PISTOL));
    CHECK(!CWeapon::CanBeUsedFor2Player(WEAPONTYPE_SNIPERRIFLE));
    CHECK(CWeapon::CanBeUsedFor2Player(WEAPONTYPE_UNARMED));
    CHECK(pistol.CanBeUsedFor2Player());
    CWeapon unarmed(WEAPONTYPE_UNARMED, 0);
    CHECK(unarmed.HasWeaponAmmoToBeUsed());
    CHECK(!empty.HasWeaponAmmoToBeUsed());
    CHECK(pistol.HasWeaponAmmoToBeUsed());

    // StaticUpdate: photograph frames count down via float.
    CWeapon::ms_bTakePhoto = true;
    CWeapon::m_nTakePhotoFrames = 2;
    CWeapon::StaticUpdate();
    CHECK(CWeapon::m_nTakePhotoFrames == 1);
    CHECK(CWeapon::ms_bTakePhoto);
    CWeapon::StaticUpdate();
    CHECK(CWeapon::m_nTakePhotoFrames == 0);
    CHECK(!CWeapon::ms_bTakePhoto);

    // StopWeaponEffect (0x707C18, TERAMATI disasm cmp w8,#0x12):
    // type 18's fx is never killed here. 18 is WEAPONTYPE_MOLOTOV
    // (teargas is 17), so molotov keeps its fx and teargas is
    // killed like any other type.
    CWeapon molotov(WEAPONTYPE_MOLOTOV, 10);
    molotov.m_pWeaponFxSys =
        reinterpret_cast<FxSystem_c*>(static_cast<uintptr_t>(0x1234));
    g_fxKills = 0;
    molotov.StopWeaponEffect();
    CHECK(g_fxKills == 0);
    CHECK(molotov.m_pWeaponFxSys != nullptr);
    CWeapon teargas(WEAPONTYPE_TEARGAS, 10);
    teargas.m_pWeaponFxSys = molotov.m_pWeaponFxSys;
    teargas.StopWeaponEffect();
    CHECK(g_fxKills == 1);
    CHECK(teargas.m_pWeaponFxSys == nullptr);
    pistol.m_pWeaponFxSys = molotov.m_pWeaponFxSys;
    pistol.StopWeaponEffect();
    CHECK(g_fxKills == 2);
    CHECK(pistol.m_pWeaponFxSys == nullptr);

    // Update: FIRING -> READY / OUT_OF_AMMO after timer.
    CTimer::m_snTimeInMilliseconds = 5000;
    CWeapon firing(WEAPONTYPE_PISTOL, 10);
    firing.m_eState = WEAPONSTATE_FIRING;
    firing.m_nTimer = 4000;
    firing.Update(nullptr);
    CHECK(firing.m_eState == WEAPONSTATE_READY);
    firing.m_eState = WEAPONSTATE_FIRING;
    firing.m_nAmmoTotal = 0;
    firing.m_nTimer = 4000;
    firing.Update(nullptr);
    CHECK(firing.m_eState == WEAPONSTATE_OUT_OF_AMMO);
    // RELOADING -> clip refilled, READY.
    CWeapon reloading(WEAPONTYPE_PISTOL, 100);
    reloading.m_eState = WEAPONSTATE_RELOADING;
    reloading.m_nAmmoInClip = 0;
    reloading.m_nTimer = 4000;
    reloading.Update(nullptr);
    CHECK(reloading.m_eState == WEAPONSTATE_READY);
    CHECK(reloading.m_nAmmoInClip == 30);
    // MELEE_MADECONTACT -> READY.
    CWeapon melee(WEAPONTYPE_KNIFE, 0);
    melee.m_eState = WEAPONSTATE_MELEE_MADECONTACT;
    melee.Update(nullptr);
    CHECK(melee.m_eState == WEAPONSTATE_READY);

    // Fire gates: state and ammo.
    static char ownerBuf[0x1000] __attribute__((aligned(8)));
    std::memset(ownerBuf, 0, sizeof(ownerBuf));
    CEntity* owner = reinterpret_cast<CEntity*>(ownerBuf);
    ownerBuf[0x5A] = 1; // building type: not ped/vehicle
    CVector origin(0, 0, 0), muzzle(0, 0, 0);
    CWeapon gated(WEAPONTYPE_PISTOL, 10);
    gated.m_eState = WEAPONSTATE_RELOADING;
    CHECK(!gated.Fire(owner, &origin, &muzzle, nullptr, nullptr,
                      nullptr));
    CWeapon noAmmo(WEAPONTYPE_PISTOL, 0);
    noAmmo.m_nAmmoInClip = 0;
    noAmmo.m_nAmmoTotal = 0;
    CHECK(!noAmmo.Fire(owner, &origin, &muzzle, nullptr, nullptr,
                       nullptr));

    // ProcessLineOfSight forwarding: weaponType/ignore/
    // seeThrough ignored, shootThrough forwarded into the
    // outgoing shootThrough slot, hard-coded false/true for
    // seeThrough/extra (TERAMATI disasm wave162: incoming
    // seeThrough slot never loaded, shootThrough&1 stored
    // outgoing). Both see/shoot combinations prove the swap.
    CColPoint colPoint;
    CEntity* hit = nullptr;
    g_lineHit = true;
    CHECK(CWeapon::ProcessLineOfSight(
        origin, muzzle, colPoint, hit, WEAPONTYPE_PISTOL, owner,
        true, false, true, false, true, false, true));
    CHECK(g_lineBools[0] && !g_lineBools[1] && g_lineBools[2] &&
          !g_lineBools[3] && g_lineBools[4] && !g_lineBools[5] &&
          g_lineBools[6] && g_lineBools[7]);
    CHECK(CWeapon::ProcessLineOfSight(
        origin, muzzle, colPoint, hit, WEAPONTYPE_PISTOL, nullptr,
        false, true, false, true, false, true, false));
    CHECK(!g_lineBools[0] && g_lineBools[1] && !g_lineBools[2] &&
          g_lineBools[3] && !g_lineBools[4] && !g_lineBools[5] &&
          !g_lineBools[6] && g_lineBools[7]);
    g_lineHit = false;

    // TargetWeaponRangeMultiplier null cases.
    CHECK_F(CWeapon::TargetWeaponRangeMultiplier(nullptr, owner),
            1.0f);
    CHECK_F(CWeapon::TargetWeaponRangeMultiplier(owner, nullptr),
            1.0f);

    // EvaluateTargetForHeatSeekingMissile scoring.
    static char targetBuf[0x1000] __attribute__((aligned(8)));
    std::memset(targetBuf, 0, sizeof(targetBuf));
    CEntity* target = reinterpret_cast<CEntity*>(targetBuf);
    *reinterpret_cast<CVector*>(targetBuf + 8) =
        CVector(100.0f, 0.0f, 0.0f);
    CVector pos(0, 0, 0), dir(1, 0, 0);
    float score = CWeapon::EvaluateTargetForHeatSeekingMissile(
        target, pos, dir, 1.2f, false, nullptr);
    CHECK_F(score, 1.0f); // 0/100 + 0.1*sqrt(100)
    float ignored = CWeapon::EvaluateTargetForHeatSeekingMissile(
        target, pos, dir, 1.2f, false, target);
    CHECK_F(ignored, 0.25f);
    *reinterpret_cast<CVector*>(targetBuf + 8) =
        CVector(0.0f, 100.0f, 0.0f);
    float rejected = CWeapon::EvaluateTargetForHeatSeekingMissile(
        target, pos, dir, 1.2f, false, nullptr);
    CHECK_F(rejected, -1.0f);

    if (failures == 0)
        std::printf("test_weapon: all checks passed\n");
    return failures ? 1 : 0;
}
