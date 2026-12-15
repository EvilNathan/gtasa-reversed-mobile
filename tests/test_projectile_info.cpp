// Host tests for CProjectileInfo (reversed, NOT verified on
// device). Externals already reversed in other repo files are
// weak stubs (attribute in front); not-yet-reversed externals
// (CWeaponInfo::GetWeaponInfo, CProjectile ctor) are strong.
// No libc/libm/std or global new/delete stubs; fake projectiles
// carry a hand-made vtable whose deleting-destructor slot counts
// deletions without freeing the pool buffer.
#include "../source/game/Weapons/ProjectileInfo.h"
#include "../source/game/Core/General.h"
#include "../source/game/Core/MemoryMgr.h"
#include "../source/game/Core/Streaming.h"
#include "../source/game/Core/Timer.h"
#include "../source/game/Maths/Maths.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { \
    std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); \
    failures++; } } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 1e-4f)

// ---- fake object pool (stride 0x220) ----
alignas(16) static char g_poolStorage[64 * 0x220];
static uint8 g_poolFlags[64];
static int g_poolNext = 0;
struct PoolLayout { char* storage; uint8* flags; };
static PoolLayout g_pool{g_poolStorage, g_poolFlags};
static int g_deletes = 0;
static void FakeDeletingDtor(void*) { g_deletes++; }
static void* g_fakeVtable[4] = {nullptr,
                                reinterpret_cast<void*>(
                                    &FakeDeletingDtor),
                                nullptr, nullptr};

// ---- counters / recorded args ----
static int g_fxKills = 0, g_fxDestroys = 0, g_fxPlays = 0;
static int g_fxCreates = 0, g_fxParticles = 0;
static int g_explosions = 0, g_lastExplosionType = -1;
static CEntity* g_lastExplosionCulprit = nullptr;
static CVector g_lastExplosionPos;
static int g_worldAdds = 0, g_worldRemoves = 0;
static int g_registerRefs = 0;
static bool g_losClear = true;
static int g_choking = 0;
static int g_blips = 0, g_blipClears = 0;
static uint32 g_blipColour = 0;
static int g_weaponEvents = 0, g_objectDestructions = 0;
static int g_frontendEvents = 0;
static int g_requestModel = -1;
static int g_attachCalls = 0;
static CEntity* g_playerPed = nullptr;
static CEntity* g_playerVehicle = nullptr;
static bool g_isPlayer = false;
static bool g_pointerValid = true;
static int32 g_weaponSlot = 0;
static float g_evalScore = 1.0f;
static float g_sphereRadius = 0.0f;
static int g_sphereSets = 0;
static void* g_fxToReturn = nullptr;

// ---- external variables ----
#define VARARR(name, mangled, size) \
    extern uint8 name[size] __asm__(mangled); \
    alignas(16) uint8 name[size] = {}
VARARR(var_g_fx, "g_fx", 0x100);
VARARR(var_g_fxMan, "g_fxMan", 64);
VARARR(var_AudioEngine, "AudioEngine", 64);
VARARR(var_TheCamera, "TheCamera", 0x2000);
VARARR(var_ms_aObjectInfo, "_ZN11CObjectData14ms_aObjectInfoE",
       0x400);
extern uint16 var_MI_FLARE __asm__("MI_FLARE");
uint16 var_MI_FLARE = 777;
extern CEntity* var_pIgnoreEntity
    __asm__("_ZN6CWorld13pIgnoreEntityE");
CEntity* var_pIgnoreEntity = nullptr;
extern PoolLayout* var_ms_pObjectPool
    __asm__("_ZN6CPools14ms_pObjectPoolE");
PoolLayout* var_ms_pObjectPool = &g_pool;
extern void* var_ms_modelInfoPtrs[20000]
    __asm__("_ZN10CModelInfo16ms_modelInfoPtrsE");
void* var_ms_modelInfoPtrs[20000] = {};

// CTimer statics (reversed elsewhere; weak here).
__attribute__((weak)) uint32 CTimer::m_snTimeInMilliseconds = 0;
__attribute__((weak)) float CTimer::ms_fTimeStep = 1.0f;

// ---- weak stubs: reversed elsewhere ----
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
__attribute__((weak)) CVector Multiply3x3(const CMatrix& m,
                                          const CVector& v) {
    return CVector(m.xx * v.x + m.xy * v.y + m.xz * v.z,
                   m.yx * v.x + m.yy * v.y + m.yz * v.z,
                   m.zx * v.x + m.zy * v.y + m.zz * v.z);
}
__attribute__((weak)) CMatrix& CMatrix::operator=(
    const CMatrix& other) {
    std::memcpy(this, &other, sizeof(*this));
    return *this;
}
__attribute__((weak)) CMatrix::~CMatrix() {}
__attribute__((weak)) void CMatrix::SetTranslate(float x, float y,
                                                 float z) {
    std::memset(this, 0, sizeof(*this));
    xx = yy = zz = 1.0f;
    tx = x; ty = y; tz = z;
}
__attribute__((weak)) void CMatrix::RotateZ(float angle) {
    float c = std::cos(angle), s = std::sin(angle);
    xx = c; yx = s; xy = -s; yy = c;
}
static CMatrix g_matrixPool[128];
static int g_matrixNext = 0;
__attribute__((weak)) void CPlaceable::AllocateMatrix() {
    m_pMat = &g_matrixPool[g_matrixNext++ % 128];
    std::memset(static_cast<void*>(m_pMat), 0, sizeof(CMatrix));
    m_pMat->xx = m_pMat->yy = m_pMat->zz = 1.0f;
}
__attribute__((weak)) void CSimpleTransform::UpdateMatrix(
    CMatrix* matrix) const {
    matrix->tx = m_translate.x;
    matrix->ty = m_translate.y;
    matrix->tz = m_translate.z;
}
__attribute__((weak)) void CPlaceable::SetMatrix(
    const CMatrix& matrix) {
    AllocateMatrix();
    *m_pMat = matrix;
}
__attribute__((weak)) void CEntity::RegisterReference(CEntity**) {
    g_registerRefs++;
}
__attribute__((weak)) float CGeneral::LimitRadianAngle(float a) {
    while (a > 3.1415927f) a -= 6.2831855f;
    while (a < -3.1415927f) a += 6.2831855f;
    return a;
}
__attribute__((weak)) void* CMemoryMgr::Malloc(unsigned long size) {
    return std::malloc(size);
}
__attribute__((weak)) void CStreaming::RequestModel(int32 model,
                                                    int32) {
    g_requestModel = model;
}
__attribute__((weak)) float
CWeapon::EvaluateTargetForHeatSeekingMissile(CEntity*, CVector&,
                                             CVector&, float, bool,
                                             CEntity*) {
    return g_evalScore;
}
alignas(16) static char g_colData[0x58];
alignas(16) static char g_sphereArray[0x14];
__attribute__((weak)) void CColModel::AllocateData(int32, int32,
                                                    int32, int32,
                                                    int32, bool) {
    std::memset(g_colData, 0, sizeof(g_colData));
    std::memset(g_sphereArray, 0, sizeof(g_sphereArray));
    *reinterpret_cast<void**>(g_colData + 0x08) = g_sphereArray;
    m_pColData = reinterpret_cast<CCollisionData*>(g_colData);
}
__attribute__((weak)) void CColSphere::Set(float radius,
                                           const CVector&,
                                           uint8, uint8, uint8) {
    g_sphereRadius = radius;
    g_sphereSets++;
}
__attribute__((weak)) void CPhysical::AttachEntityToEntity(
    CEntity*, CVector*, RtQuat*) {
    g_attachCalls++;
}
__attribute__((weak)) void* CObject::operator new(
    std::size_t) throw() {
    void* slot = g_poolStorage + (g_poolNext++ % 64) * 0x220;
    std::memset(slot, 0, 0x220);
    return slot;
}
__attribute__((weak)) void CObject::operator delete(void*) {}

#define WSTUB(ret, name, mangled, args, body) \
    extern "C" __attribute__((weak)) ret name args \
        __asm__(mangled); \
    extern "C" __attribute__((weak)) ret name args body
WSTUB(void, stub_FxKill, "_ZN10FxSystem_c4KillEv", (void*),
      { g_fxKills++; })
WSTUB(void, stub_FxPlay, "_ZN10FxSystem_c4PlayEv", (void*),
      { g_fxPlays++; })
WSTUB(void, stub_DestroyFx,
      "_ZN11FxManager_c15DestroyFxSystemEP10FxSystem_c",
      (void*, void*), { g_fxDestroys++; })
WSTUB(void*, stub_CreateFx,
      "_ZN11FxManager_c14CreateFxSystemEPcP5RwV3dP11RwMatrixTagh",
      (void*, const char*, void*, void*, uint8),
      { g_fxCreates++; return g_fxToReturn; })
WSTUB(void, stub_AddParticle,
      "_ZN10FxSystem_c11AddParticleEP5RwV3dS1_fP11FxPrtMult_cfffh",
      (void*, void*, void*, float, void*, float, float, float,
       uint8),
      { g_fxParticles++; })
WSTUB(void, stub_PrtMultCtor, "_ZN11FxPrtMult_cC1Efffffff",
      (void*, float, float, float, float, float, float, float),
      {})
WSTUB(void, stub_AddExplosion,
      "_ZN10CExplosion12AddExplosionEP7CEntityS1_14eExplosionType"
      "7CVectorjhfh",
      (void*, CEntity* culprit, int32 type, CVector pos, uint32,
       uint8, float, uint8),
      {
          g_explosions++;
          g_lastExplosionType = type;
          g_lastExplosionCulprit = culprit;
          g_lastExplosionPos = pos;
      })
WSTUB(void, stub_WorldAdd, "_ZN6CWorld3AddEP7CEntity", (void*),
      { g_worldAdds++; })
WSTUB(void, stub_WorldRemove, "_ZN6CWorld6RemoveEP7CEntity",
      (void*), { g_worldRemoves++; })
WSTUB(bool, stub_LOS,
      "_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb",
      (const CVector&, const CVector&, bool, bool, bool, bool,
       bool, bool, bool),
      { return g_losClear; })
WSTUB(void, stub_Choking, "_ZN6CWorld14SetPedsChokingEffffP7CEntity",
      (float, float, float, float, void*), { g_choking++; })
WSTUB(int32, stub_SetBlip,
      "_ZN6CRadar13SetEntityBlipE9eBlipTypeij12eBlipDisplayPc",
      (int32, int32, uint32, int32, const char*),
      { g_blips++; return 42; })
WSTUB(void, stub_BlipScale, "_ZN6CRadar15ChangeBlipScaleEii",
      (int32, int32), {})
WSTUB(void, stub_BlipColour, "_ZN6CRadar16ChangeBlipColourEij",
      (int32, uint32 colour), { g_blipColour = colour; })
WSTUB(void, stub_ClearBlip, "_ZN6CRadar18ClearBlipForEntityE9eBlipTypei",
      (int32, int32), { g_blipClears++; })
WSTUB(CEntity*, stub_FindPlayerPed, "_Z13FindPlayerPedi", (int32),
      { return g_playerPed; })
WSTUB(CEntity*, stub_FindPlayerVehicle, "_Z17FindPlayerVehicleib",
      (int32, bool), { return g_playerVehicle; })
WSTUB(bool, stub_IsPlayer, "_ZNK4CPed8IsPlayerEv", (const void*),
      { return g_isPlayer; })
WSTUB(bool, stub_IsPointerValid, "_ZN4CPed14IsPointerValidEv",
      (void*), { return g_pointerValid; })
WSTUB(int32, stub_GetWeaponSlot,
      "_ZN4CPed13GetWeaponSlotE11eWeaponType", (void*, int32),
      { return g_weaponSlot; })
WSTUB(void, stub_ReportWeapon,
      "_ZN12CAudioEngine17ReportWeaponEventEi11eWeaponTypeP9CPhysical",
      (void*, int32, int32, void*), { g_weaponEvents++; })
WSTUB(void, stub_ReportDestruction,
      "_ZN12CAudioEngine23ReportObjectDestructionEP7CEntity",
      (void*, void*), { g_objectDestructions++; })
WSTUB(void, stub_ReportFrontend,
      "_ZN12CAudioEngine24ReportFrontendAudioEventEiff",
      (void*, int32, float, float), { g_frontendEvents++; })
#undef WSTUB

// ---- strong stubs: not yet reversed ----
alignas(16) static char g_weaponInfo[0x70];
extern "C" void* stub_GetWeaponInfo(int32 type, int8)
    __asm__("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
extern "C" void* stub_GetWeaponInfo(int32 type, int8) {
    std::memset(g_weaponInfo, 0, sizeof(g_weaponInfo));
    *reinterpret_cast<int32*>(g_weaponInfo + 0x0C) = 100 + type;
    return g_weaponInfo;
}
extern "C" void stub_ProjectileCtor(void* self, int32 model)
    __asm__("_ZN11CProjectileC1Ei");
extern "C" void stub_ProjectileCtor(void* self, int32 model) {
    std::memset(self, 0, 0x1F8);
    *reinterpret_cast<void**>(self) = g_fakeVtable;
    auto* proj = static_cast<CProjectile*>(self);
    proj->m_nModelIndex = static_cast<int16>(model);
    proj->m_pMat = nullptr;
}

// Fake model info + col model for the grenade sphere fixup.
alignas(16) static char g_modelInfo[0x48];
alignas(16) static char g_colModel[0x38];

// ---- fake entities ----
alignas(16) static char g_entityBufs[8][0x900];
static int g_entityNext = 0;
static CEntity* FakeEntity(int32 type, CVector pos) {
    char* buf = g_entityBufs[g_entityNext++ % 8];
    std::memset(buf, 0, 0x900);
    auto* entity = reinterpret_cast<CEntity*>(buf);
    *reinterpret_cast<void**>(buf) = g_fakeVtable;
    entity->m_info.nType = static_cast<uint8>(type);
    entity->m_transform.m_translate = pos;
    entity->m_pMat = nullptr;
    return entity;
}

static void Reset() {
    g_entityNext = 0;
    g_poolNext = 0;
    g_matrixNext = 0;
    g_deletes = g_fxKills = g_fxDestroys = g_fxPlays = 0;
    g_fxCreates = g_fxParticles = g_explosions = 0;
    g_worldAdds = g_worldRemoves = g_registerRefs = 0;
    g_choking = g_blips = g_blipClears = 0;
    g_weaponEvents = g_objectDestructions = g_frontendEvents = 0;
    g_attachCalls = g_sphereSets = 0;
    g_losClear = true;
    g_isPlayer = false;
    g_pointerValid = true;
    g_playerPed = g_playerVehicle = nullptr;
    g_fxToReturn = nullptr;
    g_requestModel = -1;
    CTimer::m_snTimeInMilliseconds = 100000;
    CTimer::ms_fTimeStep = 1.0f;
    std::memset(g_poolFlags, 0, sizeof(g_poolFlags));
    // Model info: col model with bound radius 2, no col data.
    std::memset(g_modelInfo, 0, sizeof(g_modelInfo));
    std::memset(g_colModel, 0, sizeof(g_colModel));
    *reinterpret_cast<void**>(g_modelInfo + 0x30) = g_colModel;
    *reinterpret_cast<float*>(g_colModel + 0x24) = 2.0f;
    for (int i = 0; i < 20000; i++)
        var_ms_modelInfoPtrs[i] = g_modelInfo;
    // g_fx smoke system pointer at +0x40.
    *reinterpret_cast<void**>(var_g_fx + 0x40) =
        reinterpret_cast<void*>(0x1234);
    CProjectileInfo::Initialise();
}

int main() {
    // Initialise quirks: target/OldCoors preserved.
    gaProjectileInfo[3].m_pTargetEntity =
        reinterpret_cast<CEntity*>(0x99);
    gaProjectileInfo[3].OldCoors = CVector(1, 2, 3);
    Reset();
    // Reset called Initialise; set again and re-initialise.
    gaProjectileInfo[3].m_pTargetEntity =
        reinterpret_cast<CEntity*>(0x99);
    gaProjectileInfo[3].OldCoors = CVector(1, 2, 3);
    CProjectileInfo::Initialise();
    CHECK(gaProjectileInfo[3].m_eProjectileType ==
          WEAPONTYPE_GRENADE);
    CHECK(gaProjectileInfo[3].m_pEntProjectileOwner == nullptr);
    CHECK(gaProjectileInfo[3].m_pTargetEntity ==
          reinterpret_cast<CEntity*>(0x99));
    CHECK_F(gaProjectileInfo[3].OldCoors.y, 2.0f);
    CHECK(!gaProjectileInfo[3].m_bProjectileActive);
    CHECK(CProjectileInfo::ms_apProjectile[3] == nullptr);
    CHECK(CProjectileInfo::GetProjectileInfo(5) ==
          &gaProjectileInfo[5]);

    // RemoveFXSystem kill vs destroy.
    Reset();
    gaProjectileInfo[0].m_fxSystem =
        reinterpret_cast<FxSystem_c*>(0x55);
    gaProjectileInfo[0].RemoveFXSystem(0);
    CHECK(g_fxKills == 1 && g_fxDestroys == 0);
    CHECK(gaProjectileInfo[0].m_fxSystem == nullptr);
    gaProjectileInfo[0].m_fxSystem =
        reinterpret_cast<FxSystem_c*>(0x55);
    gaProjectileInfo[0].RemoveFXSystem(1);
    CHECK(g_fxDestroys == 1);
    gaProjectileInfo[1].m_fxSystem =
        reinterpret_cast<FxSystem_c*>(0x55);
    CProjectileInfo::Shutdown();
    CHECK(g_fxDestroys == 2);
    CHECK(gaProjectileInfo[1].m_fxSystem == nullptr);

    // AddProjectile grenade.
    Reset();
    CEntity* creator = FakeEntity(3, CVector(0, 0, 0));
    CHECK(CProjectileInfo::AddProjectile(
        creator, WEAPONTYPE_GRENADE, CVector(10, 20, 30), 1.0f,
        nullptr, nullptr));
    CProjectileInfo* info = &gaProjectileInfo[0];
    CProjectile* proj = CProjectileInfo::ms_apProjectile[0];
    CHECK(info->m_bProjectileActive);
    CHECK(info->m_pEntProjectileOwner == creator);
    CHECK(info->m_fTimeExpires == 102000);
    CHECK(proj != nullptr);
    CHECK(proj->m_nModelIndex == 116);
    CHECK_F(proj->m_vecMoveSpeed.y, 0.37f);
    CHECK_F(proj->m_vecMoveSpeed.z, 0.296f);
    CHECK_F(proj->m_fElasticity, 0.5f);
    CHECK(proj->m_nPhysicalFlags.bDoGravity);
    CHECK(proj->m_nPhysicalFlags.bUsesCollisionRecords);
    CHECK(reinterpret_cast<char*>(proj->m_pObjectInfo) ==
          reinterpret_cast<char*>(var_ms_aObjectInfo) + 0x160);
    CHECK_F(info->OldCoors.x, 10.0f);
    CHECK(g_sphereSets == 1);
    CHECK_F(g_sphereRadius, 1.5f);
    CHECK(g_worldAdds == 1 && g_weaponEvents == 1);
    CHECK(static_cast<CPhysical*>(creator)
              ->m_pNOCollisionVehicle == creator);

    // Default weapon type: no projectile, false.
    Reset();
    creator = FakeEntity(3, CVector(0, 0, 0));
    CHECK(!CProjectileInfo::AddProjectile(
        creator, WEAPONTYPE_PISTOL, CVector(0, 0, 0), 1.0f,
        nullptr, nullptr));
    CHECK(!gaProjectileInfo[0].m_bProjectileActive);

    // Rocket HS with direction, blip colour for player creator.
    Reset();
    creator = FakeEntity(4, CVector(0, 0, 0));
    g_playerPed = creator;
    CVector dir(0, 1, 0);
    CEntity* target = FakeEntity(4, CVector(0, 100, 0));
    CHECK(CProjectileInfo::AddProjectile(
        creator, WEAPONTYPE_ROCKET_HS, CVector(1, 2, 3), 0.0f,
        &dir, target));
    proj = CProjectileInfo::ms_apProjectile[0];
    CHECK_F(proj->m_vecMoveSpeed.y, 0.2f);
    CHECK(!proj->m_nPhysicalFlags.bDoGravity);
    CHECK(gaProjectileInfo[0].m_fTimeExpires == 110000);
    CHECK(gaProjectileInfo[0].m_pTargetEntity == target);
    CHECK(g_blips == 1);
    CHECK(g_blipColour == 0xFFFFFFFFu);

    // Flare: model requested, air resistance, creator velocity.
    Reset();
    creator = FakeEntity(2, CVector(0, 0, 0));
    static_cast<CPhysical*>(creator)->m_vecMoveSpeed =
        CVector(1, 2, 3);
    CHECK(CProjectileInfo::AddProjectile(
        creator, WEAPONTYPE_FLARE, CVector(5, 5, 5), 0.0f,
        nullptr, nullptr));
    proj = CProjectileInfo::ms_apProjectile[0];
    CHECK(g_requestModel == 777);
    CHECK(proj->m_nModelIndex == 777);
    CHECK_F(proj->m_fAirResistance, 0.9f);
    CHECK_F(proj->m_vecMoveSpeed.z, 3.0f);
    CHECK(gaProjectileInfo[0].m_fTimeExpires == 110000);

    // Full table.
    Reset();
    for (auto& slot : gaProjectileInfo)
        slot.m_bProjectileActive = true;
    creator = FakeEntity(3, CVector(0, 0, 0));
    CHECK(!CProjectileInfo::AddProjectile(
        creator, WEAPONTYPE_GRENADE, CVector(0, 0, 0), 1.0f,
        nullptr, nullptr));

    // RemoveNotAdd explosion types.
    Reset();
    creator = FakeEntity(3, CVector(0, 0, 0));
    CProjectileInfo::RemoveNotAdd(creator, WEAPONTYPE_MOLOTOV,
                                  CVector(1, 1, 1));
    CHECK(g_explosions == 1 && g_lastExplosionType == 1);
    CProjectileInfo::RemoveNotAdd(creator, WEAPONTYPE_PISTOL,
                                  CVector(1, 1, 1));
    CHECK(g_explosions == 1);
    CProjectileInfo::RemoveNotAdd(creator, WEAPONTYPE_ROCKET_HS,
                                  CVector(1, 1, 1));
    CHECK(g_explosions == 2 && g_lastExplosionType == 2);

    // RemoveProjectile molotov + rocket vehicle driver culprit.
    Reset();
    creator = FakeEntity(3, CVector(0, 0, 0));
    CHECK(CProjectileInfo::AddProjectile(
        creator, WEAPONTYPE_MOLOTOV, CVector(7, 8, 9), 1.0f,
        nullptr, nullptr));
    proj = CProjectileInfo::ms_apProjectile[0];
    CProjectileInfo::RemoveProjectile(&gaProjectileInfo[0], proj);
    CHECK(g_explosions == 1 && g_lastExplosionType == 1);
    CHECK(g_objectDestructions == 1);
    CHECK(g_deletes == 1 && g_blipClears == 1);
    CHECK(!gaProjectileInfo[0].m_bProjectileActive);
    // ms_apProjectile slot not cleared (quirk).
    CHECK(CProjectileInfo::ms_apProjectile[0] == proj);

    // RemoveDetonatorProjectiles: no delete, flag set.
    Reset();
    creator = FakeEntity(3, CVector(0, 0, 0));
    CHECK(CProjectileInfo::AddProjectile(
        creator, WEAPONTYPE_REMOTE_SATCHEL_CHARGE,
        CVector(0, 0, 0), 1.0f, nullptr, nullptr));
    proj = CProjectileInfo::ms_apProjectile[0];
    CProjectileInfo::RemoveDetonatorProjectiles();
    CHECK(g_explosions == 1 && g_lastExplosionType == 0);
    CHECK(g_deletes == 0);
    CHECK(!gaProjectileInfo[0].m_bProjectileActive);
    CHECK(proj->m_nFlags.bRemoveFromWorld);

    // IsProjectileInRange report vs remove.
    Reset();
    creator = FakeEntity(3, CVector(0, 0, 0));
    CHECK(CProjectileInfo::AddProjectile(
        creator, WEAPONTYPE_GRENADE, CVector(5, 5, 5), 1.0f,
        nullptr, nullptr));
    CHECK(CProjectileInfo::IsProjectileInRange(0, 10, 0, 10, 0,
                                               10, false));
    CHECK(g_deletes == 0);
    CHECK(!CProjectileInfo::IsProjectileInRange(20, 30, 0, 10, 0,
                                                10, false));
    CHECK(CProjectileInfo::IsProjectileInRange(0, 10, 0, 10, 0,
                                               10, true));
    CHECK(g_deletes == 1);
    CHECK(!gaProjectileInfo[0].m_bProjectileActive);

    // RemoveAllProjectiles + RemoveIfThisIsAProjectile.
    Reset();
    creator = FakeEntity(3, CVector(0, 0, 0));
    CHECK(CProjectileInfo::AddProjectile(
        creator, WEAPONTYPE_GRENADE, CVector(0, 0, 0), 1.0f,
        nullptr, nullptr));
    proj = CProjectileInfo::ms_apProjectile[0];
    CHECK(!CProjectileInfo::RemoveIfThisIsAProjectile(
        reinterpret_cast<CObject*>(0x1234)));
    CHECK(CProjectileInfo::RemoveIfThisIsAProjectile(proj));
    CHECK(CProjectileInfo::ms_apProjectile[0] == nullptr);
    CHECK(g_deletes == 1);
    CHECK(CProjectileInfo::AddProjectile(
        creator, WEAPONTYPE_GRENADE, CVector(0, 0, 0), 1.0f,
        nullptr, nullptr));
    gaProjectileInfo[0].m_fxSystem =
        reinterpret_cast<FxSystem_c*>(0x55);
    CProjectileInfo::RemoveAllProjectiles();
    CHECK(g_fxDestroys == 1 && g_deletes == 2);
    CHECK(!gaProjectileInfo[0].m_bProjectileActive);

    // Update: elasticity damp + expiry removal.
    Reset();
    creator = FakeEntity(3, CVector(0, 0, 0));
    CHECK(CProjectileInfo::AddProjectile(
        creator, WEAPONTYPE_GRENADE, CVector(3, 4, 5), 0.0f,
        nullptr, nullptr));
    proj = CProjectileInfo::ms_apProjectile[0];
    proj->m_vecMoveSpeed = CVector(0.01f, 0.01f, 0.01f);
    CProjectileInfo::Update();
    CHECK_F(proj->m_fElasticity, 0.03f);
    CHECK(g_deletes == 0);
    CTimer::m_snTimeInMilliseconds = 200000;
    CProjectileInfo::Update();
    CHECK(g_explosions == 1 && g_deletes == 1);
    CHECK_F(gaProjectileInfo[0].OldCoors.x, 3.0f);

    // Update: rocket thrust, trail particles, LOS clear.
    Reset();
    creator = FakeEntity(4, CVector(0, 0, 0));
    dir = CVector(0, 1, 0);
    CHECK(CProjectileInfo::AddProjectile(
        creator, WEAPONTYPE_ROCKET, CVector(0, 0, 0), 0.0f, &dir,
        nullptr));
    proj = CProjectileInfo::ms_apProjectile[0];
    float vyBefore = proj->m_vecMoveSpeed.y;
    CProjectileInfo::Update();
    CHECK(proj->m_vecMoveSpeed.y > vyBefore);
    CHECK(g_fxParticles >= 1);
    CHECK(g_deletes == 0);
    CHECK(proj->m_pNOCollisionVehicle == creator);

    // Update: HS steering keeps speed bounded, matrix up set.
    Reset();
    creator = FakeEntity(4, CVector(0, 0, 0));
    target = FakeEntity(4, CVector(0, 100, 0));
    dir = CVector(0, 1, 0);
    CHECK(CProjectileInfo::AddProjectile(
        creator, WEAPONTYPE_ROCKET_HS, CVector(0, 0, 0), 0.0f,
        &dir, target));
    proj = CProjectileInfo::ms_apProjectile[0];
    CProjectileInfo::Update();
    CHECK(g_deletes == 0);
    CHECK_F(proj->m_pMat->yy, 1.0f);

    // Update: flare blocked LOS stops and resets position.
    Reset();
    creator = FakeEntity(2, CVector(0, 0, 0));
    static_cast<CPhysical*>(creator)->m_vecMoveSpeed =
        CVector(1, 0, 0);
    CHECK(CProjectileInfo::AddProjectile(
        creator, WEAPONTYPE_FLARE, CVector(5, 5, 5), 0.0f,
        nullptr, nullptr));
    proj = CProjectileInfo::ms_apProjectile[0];
    proj->m_pMat->tx = 6.0f;
    g_losClear = false;
    CProjectileInfo::Update();
    CHECK_F(proj->m_vecMoveSpeed.x, 0.0f);
    CHECK_F(proj->m_pMat->tx, 5.0f);

    // Update: satchel expiry with/without detonator ammo.
    Reset();
    creator = FakeEntity(3, CVector(0, 0, 0));
    g_isPlayer = true;
    g_weaponSlot = 2;
    CWeapon* weapon = reinterpret_cast<CWeapon*>(
        reinterpret_cast<char*>(creator) + 0x730 + 2 * 0x20);
    weapon->m_eWeaponType = WEAPONTYPE_DETONATOR;
    weapon->m_nAmmoTotal = 3;
    CHECK(CProjectileInfo::AddProjectile(
        creator, WEAPONTYPE_REMOTE_SATCHEL_CHARGE,
        CVector(0, 0, 0), 1.0f, nullptr, nullptr));
    uint32 expiry = gaProjectileInfo[0].m_fTimeExpires;
    CTimer::m_snTimeInMilliseconds = expiry + 1;
    CProjectileInfo::Update();
    CHECK(gaProjectileInfo[0].m_fTimeExpires == expiry);
    CHECK(g_deletes == 0);
    weapon->m_nAmmoTotal = 0;
    CProjectileInfo::Update();
    CHECK(gaProjectileInfo[0].m_fTimeExpires == 0);

    // Update: teargas choking eventually fires (rand gate).
    Reset();
    creator = FakeEntity(3, CVector(0, 0, 0));
    CHECK(CProjectileInfo::AddProjectile(
        creator, WEAPONTYPE_TEARGAS, CVector(0, 0, 0), 1.0f,
        nullptr, nullptr));
    CTimer::m_snTimeInMilliseconds += 10000;
    std::srand(12345);
    for (int i = 0; i < 300 && g_choking == 0; i++)
        CProjectileInfo::Update();
    CHECK(g_choking >= 1);

    if (failures == 0)
        std::printf("all projectile info tests passed\n");
    return failures ? 1 : 0;
}
