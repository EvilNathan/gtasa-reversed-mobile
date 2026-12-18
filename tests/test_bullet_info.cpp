// Host tests for CBulletInfo (reversed, NOT verified on
// device). Externals already reversed in other repo files
// are weak stubs (attribute in front, out-of-line); the
// not-yet-reversed bases reached via asm labels are faked
// the same way. No libc/libm/std or global
// new/delete/vtable/typeinfo stubs; asinf is the real libm
// one. Fake entities carry a hand-made vtable only so the
// BurstTyre/SetIsStatic virtual calls land in recorders;
// the vptr itself is never asserted.
#undef NDEBUG
#include "../source/game/Weapons/BulletInfo.h"
#include "../source/game/Animation/AnimManager.h"
#include "../source/game/Animation/RpAnimBlend.h"
#include "../source/game/Audio/AudioEngine.h"
#include "../source/game/Core/Camera.h"
#include "../source/game/Core/FireManager.h"
#include "../source/game/Core/Localisation.h"
#include "../source/game/Core/Range.h"
#include "../source/game/Core/Timer.h"
#include "../source/game/Core/World.h"
#include "../source/game/Fx/Fx.h"
#include "../source/game/Renderer/CustomBuildingDNPipeline.h"
#include "../source/game/Weapons/WeaponInfo.h"

#include <cmath>
#include <cstdio>
#include <cstring>

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { \
    std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); \
    failures++; } } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 1e-4f)

// ---- fake weapon info / timer / world statics ----
static CWeaponInfo g_info;
__attribute__((weak)) CWeaponInfo* CWeaponInfo::GetWeaponInfo(
    eWeaponType, int8 skill) {
    CHECK(skill == 1);
    return &g_info;
}
__attribute__((weak)) uint32 CTimer::m_snTimeInMilliseconds = 0;
__attribute__((weak)) float CTimer::ms_fTimeStep = 0.0f;
__attribute__((weak)) uint8 CWorld::bIncludeDeadPeds = 0;
__attribute__((weak)) uint8 CWorld::bIncludeCarTyres = 0;
__attribute__((weak)) uint8 CWorld::bIncludeBikers = 0;
__attribute__((weak)) CEntity* CWorld::pIgnoreEntity = nullptr;
__attribute__((weak)) float
    CCustomBuildingDNPipeline::m_fDNBalanceParam = 0.0f;

__attribute__((weak)) CColPoint& CColPoint::operator=(
    const CColPoint& other) {
    std::memcpy(static_cast<void*>(this), &other, sizeof(*this));
    return *this;
}
__attribute__((weak)) void CVector::Normalise() {
    const float mag = std::sqrt(x * x + y * y + z * z);
    if (mag > 0.0f) {
        x /= mag;
        y /= mag;
        z /= mag;
    } else {
        x = 1.0f;
    }
}

// ---- global objects as plain buffers (asm label) ----
extern char g_audioBuf[] __asm__("AudioEngine");
__attribute__((weak)) char g_audioBuf[64] = {};
extern char g_cameraBuf[] __asm__("TheCamera");
__attribute__((weak)) char g_cameraBuf[64] = {};
extern char g_fxBuf[] __asm__("g_fx");
__attribute__((weak)) char g_fxBuf[64] = {};
extern char g_fireBuf[] __asm__("gFireManager");
__attribute__((weak)) char g_fireBuf[64] = {};
extern CVector g_sniperStart __asm__("PlayerSniperBulletStart");
__attribute__((weak)) CVector g_sniperStart;
extern CVector g_sniperEnd __asm__("PlayerSniperBulletEnd");
__attribute__((weak)) CVector g_sniperEnd;

// ---- line of sight ----
static bool g_losHit = false;
static int g_losHitOnce = -1; // >=0: hit only on that call index
static bool g_losClearEntity = true;
static CEntity* g_losEntity = nullptr;
static CColPoint g_losCol;
static int g_losCalls = 0;
static uint8 g_losFlags = 0;
static CEntity* g_losIgnore = nullptr;
static int g_losBools = 0;
__attribute__((weak)) bool CWorld::ProcessLineOfSight(
    const CVector&, const CVector&, CColPoint& colPoint,
    CEntity*& entity, bool b1, bool b2, bool b3, bool b4, bool b5,
    bool b6, bool b7, bool b8) {
    g_losCalls++;
    g_losFlags = static_cast<uint8>(
        (CWorld::bIncludeDeadPeds ? 1 : 0) |
        (CWorld::bIncludeCarTyres ? 2 : 0) |
        (CWorld::bIncludeBikers ? 4 : 0));
    g_losIgnore = CWorld::pIgnoreEntity;
    g_losBools = (b1 ? 1 : 0) | (b2 ? 2 : 0) | (b3 ? 4 : 0) |
                 (b4 ? 8 : 0) | (b5 ? 16 : 0) | (b6 ? 32 : 0) |
                 (b7 ? 64 : 0) | (b8 ? 128 : 0);
    const bool hitNow =
        g_losHitOnce >= 0 ? (g_losCalls - 1 == g_losHitOnce) : g_losHit;
    if (hitNow) {
        colPoint = g_losCol;
        entity = g_losEntity;
    } else if (g_losClearEntity) {
        entity = nullptr;
    }
    return hitNow;
}
static int g_occupantCalls = 0;
__attribute__((weak)) void CWeapon::CheckForShootingVehicleOccupant(
    CEntity**, CColPoint*, eWeaponType, const CVector&,
    const CVector&) {
    g_occupantCalls++;
}

// ---- damage / crime / fx recorders ----
static int g_damageCalls = 0;
static int32 g_damageAmount = 0;
static int32 g_damagePiece = -1;
static int32 g_damageDir = -1;
__attribute__((weak)) bool CWeapon::GenerateDamageEvent(
    CPed*, CEntity*, eWeaponType, int32 damage,
    ePedPieceTypes piece, int32 localDir) {
    g_damageCalls++;
    g_damageAmount = damage;
    g_damagePiece = static_cast<int32>(piece);
    g_damageDir = localDir;
    return true;
}
static int g_crimeCalls = 0;
static int32 g_crimeType = -1;
__attribute__((weak)) void FakeReportCrime(int32, CEntity*, CEntity*)
    __asm__("_ZN6CCrime11ReportCrimeE10eCrimeTypeP7CEntityP4CPed");
__attribute__((weak)) void FakeReportCrime(int32 type, CEntity*,
                                           CEntity*) {
    g_crimeCalls++;
    g_crimeType = type;
}
static int g_bloodCalls = 0;
static float g_bloodBrightness = 0.0f;
__attribute__((weak)) void Fx_c::AddBlood(CVector&, CVector&,
                                          int32 count,
                                          float brightness) {
    g_bloodCalls++;
    CHECK(count == 8);
    g_bloodBrightness = brightness;
}
static bool g_bloodEnabled = true;
__attribute__((weak)) uint8 CLocalisation::Blood() {
    return g_bloodEnabled ? 1 : 0;
}
static int g_tyreBurstFx = 0;
__attribute__((weak)) void Fx_c::AddTyreBurst(CVector&, CVector&) {
    g_tyreBurstFx++;
}
static int g_impactCalls = 0;
static int32 g_impactSurface = -1;
static float g_impactBlend = 0.0f;
__attribute__((weak)) void Fx_c::AddBulletImpact(CVector&, CVector&,
                                                 int32 surface,
                                                 int32 count,
                                                 float blend) {
    g_impactCalls++;
    CHECK(count == 8);
    g_impactSurface = surface;
    g_impactBlend = blend;
}
static bool g_sphereVisible = true;
__attribute__((weak)) bool CCamera::IsSphereVisible(const CVector&,
                                                    float radius) {
    CHECK_F(radius, 1.0f);
    return g_sphereVisible;
}
static int g_startFireCalls = 0;
__attribute__((weak)) CFire* CFireManager::StartFire(
    CEntity*, CEntity*, float strength, uint8, uint32 time, int8) {
    g_startFireCalls++;
    CHECK_F(strength, 0.8f);
    CHECK(time == 7000);
    return nullptr;
}
static int g_bulletHitCalls = 0;
static float g_bulletHitAngle = 0.0f;
__attribute__((weak)) void CAudioEngine::ReportBulletHit(
    CEntity*, uint8, CVector&, float angle) {
    g_bulletHitCalls++;
    g_bulletHitAngle = angle;
}
static int g_glassCalls = 0;
__attribute__((weak)) void FakeWasGlass(CEntity*, CVector) __asm__(
    "_ZN6CGlass19WasGlassHitByBulletEP7CEntity7CVector");
__attribute__((weak)) void FakeWasGlass(CEntity*, CVector) {
    g_glassCalls++;
}
static int g_sniperCollCalls = 0;
__attribute__((weak)) bool FakeTestSniper(CVector*, CVector*) __asm__(
    "_ZN5CHeli19TestSniperCollisionEP7CVectorS1_");
__attribute__((weak)) bool FakeTestSniper(CVector*, CVector*) {
    g_sniperCollCalls++;
    return false;
}

// ---- asm-label entity methods ----
static void* g_invalidPed = nullptr;
__attribute__((weak)) bool FakeIsPointerValid(CEntity* ped) __asm__(
    "_ZN4CPed14IsPointerValidEv");
__attribute__((weak)) bool FakeIsPointerValid(CEntity* ped) {
    return ped != g_invalidPed;
}
__attribute__((weak)) int32 FakeGetLocalDirection(
    CEntity*, const CVector2D&) __asm__(
    "_ZN4CPed17GetLocalDirectionERK9CVector2D");
__attribute__((weak)) int32 FakeGetLocalDirection(CEntity*,
                                                  const CVector2D&) {
    return 0x123; // must be masked to 0x23 by the caller
}
static int g_inflictCalls = 0;
static float g_inflictDamage = 0.0f;
__attribute__((weak)) void FakeInflictDamage(CEntity*, eWeaponType,
                                             float damage, CVector)
    __asm__("_ZN8CVehicle13InflictDamageEP7CEntity11eWeaponTypef7CVector");
__attribute__((weak)) void FakeInflictDamage(CEntity*, eWeaponType,
                                             float damage, CVector) {
    g_inflictCalls++;
    g_inflictDamage = damage;
}
static int g_objectDamageCalls = 0;
static float g_objectDamage[4] = {};
__attribute__((weak)) void FakeObjectDamage(CEntity*, float, CVector*,
                                            CVector*, CEntity*,
                                            eWeaponType) __asm__(
    "_ZN7CObject12ObjectDamageEfP7CVectorS1_P7CEntity11eWeaponType");
__attribute__((weak)) void FakeObjectDamage(CEntity*, float damage,
                                            CVector*, CVector*,
                                            CEntity*, eWeaponType) {
    if (g_objectDamageCalls < 4)
        g_objectDamage[g_objectDamageCalls] = damage;
    g_objectDamageCalls++;
}
static int g_movingListCalls = 0;
__attribute__((weak)) void FakeAddToMovingList(CEntity*) __asm__(
    "_ZN9CPhysical15AddToMovingListEv");
__attribute__((weak)) void FakeAddToMovingList(CEntity*) {
    g_movingListCalls++;
}
static int g_moveForceCalls = 0;
static CVector g_moveForce;
__attribute__((weak)) void FakeApplyMoveForce(CEntity*, CVector force)
    __asm__("_ZN9CPhysical14ApplyMoveForceE7CVector");
__attribute__((weak)) void FakeApplyMoveForce(CEntity*, CVector force) {
    g_moveForceCalls++;
    g_moveForce = force;
}

// ---- animation ----
static bool g_hasAssoc = false;
__attribute__((weak)) CAnimBlendAssociation*
RpAnimBlendClumpGetFirstAssociation(RpClump*, uint32 flags) {
    CHECK(flags == 0x800);
    return g_hasAssoc
               ? reinterpret_cast<CAnimBlendAssociation*>(g_fxBuf)
               : nullptr;
}
alignas(8) static char g_assocBuf[0x60] = {};
static int g_blendCalls = 0;
static int32 g_blendAnim = -1;
__attribute__((weak)) CAnimBlendAssociation*
CAnimManager::BlendAnimation(RpClump*, AssocGroupId group,
                             AnimationId anim, float delta) {
    g_blendCalls++;
    CHECK(group == ANIM_STD_PED);
    CHECK_F(delta, 8.0f);
    g_blendAnim = anim;
    return reinterpret_cast<CAnimBlendAssociation*>(g_assocBuf);
}
static int g_setTimeCalls = 0;
__attribute__((weak)) void CAnimBlendAssociation::SetCurrentTime(
    float time) {
    g_setTimeCalls++;
    CHECK_F(time, 0.0f);
}

// ---- fake entity with hand-made vtable ----
static int g_burstTyreCalls = 0;
static uint8 g_burstPiece = 0;
static bool FakeBurstTyre(CEntity*, uint8 piece, bool a) {
    g_burstTyreCalls++;
    g_burstPiece = piece;
    CHECK(a);
    return true;
}
static int g_setStaticCalls = 0;
static void FakeSetIsStatic(CEntity* entity, bool isStatic) {
    g_setStaticCalls++;
    CHECK(!isStatic);
    // Emulate the real flag clear so the follow-up branch in
    // Update sees bits 2+18 gone.
    uint64 flags;
    std::memcpy(&flags, reinterpret_cast<char*>(entity) + 0x28, 8);
    flags &= ~static_cast<uint64>(0x40004);
    std::memcpy(reinterpret_cast<char*>(entity) + 0x28, &flags, 8);
}
static void* g_vtable[46] = {};

struct FakeEntity {
    alignas(8) char buf[0x800];
    FakeEntity(uint8 type, CVector pos) {
        std::memset(buf, 0, sizeof(buf));
        void* vtable = g_vtable;
        std::memcpy(buf, &vtable, sizeof(vtable));
        buf[0x5A] = static_cast<char>(type);
        std::memcpy(buf + 0x08, &pos, sizeof(pos));
    }
    template <typename T>
    void Set(std::size_t off, T value) {
        std::memcpy(buf + off, &value, sizeof(value));
    }
    template <typename T>
    T Get(std::size_t off) const {
        T value;
        std::memcpy(&value, buf + off, sizeof(value));
        return value;
    }
    CEntity* ptr() { return reinterpret_cast<CEntity*>(buf); }
};

static void Reset() {
    CBulletInfo::Initialise();
    g_info = CWeaponInfo();
    g_info.m_nDamage = 25;
    CTimer::m_snTimeInMilliseconds = 1000;
    CTimer::ms_fTimeStep = 2.0f; // step factor 1.0
    CWorld::bIncludeDeadPeds = 0;
    CWorld::bIncludeCarTyres = 0;
    CWorld::bIncludeBikers = 0;
    CWorld::pIgnoreEntity = nullptr;
    CCustomBuildingDNPipeline::m_fDNBalanceParam = 0.0f;
    g_losHit = false;
    g_losHitOnce = -1;
    g_losClearEntity = true;
    g_losEntity = nullptr;
    g_losCol = CColPoint();
    g_losCalls = 0;
    g_occupantCalls = 0;
    g_damageCalls = 0;
    g_crimeCalls = 0;
    g_bloodCalls = 0;
    g_bloodEnabled = true;
    g_tyreBurstFx = 0;
    g_impactCalls = 0;
    g_sphereVisible = true;
    g_startFireCalls = 0;
    g_bulletHitCalls = 0;
    g_glassCalls = 0;
    g_sniperCollCalls = 0;
    g_invalidPed = nullptr;
    g_inflictCalls = 0;
    g_objectDamageCalls = 0;
    g_movingListCalls = 0;
    g_moveForceCalls = 0;
    g_hasAssoc = false;
    g_blendCalls = 0;
    g_setTimeCalls = 0;
    g_burstTyreCalls = 0;
    g_setStaticCalls = 0;
    std::memset(g_assocBuf, 0, sizeof(g_assocBuf));
    g_sniperStart = CVector(-1, -1, -1);
    g_sniperEnd = CVector(-1, -1, -1);
}

static void AddOne(CEntity* owner, eWeaponType type, CVector pos,
                   CVector vel) {
    CHECK(CBulletInfo::AddBullet(owner, type, pos, vel));
}

int main() {
    g_vtable[5] = reinterpret_cast<void*>(&FakeSetIsStatic);
    g_vtable[45] = reinterpret_cast<void*>(&FakeBurstTyre);

    // Initialise resets type/owner/expiry/active only.
    gaBulletInfo[3].m_vecBulletPosition = CVector(7, 8, 9);
    gaBulletInfo[3].m_nBulletDamage = 99;
    gaBulletInfo[3].m_bBulletActive = true;
    Reset();
    for (const auto& b : gaBulletInfo) {
        CHECK(b.m_eBulletType == WEAPONTYPE_PISTOL);
        CHECK(b.m_pEntBulletOwner == nullptr);
        CHECK_F(b.m_fBulletTimeExpires, 0.0f);
        CHECK(!b.m_bBulletActive);
    }
    CHECK_F(gaBulletInfo[3].m_vecBulletPosition.x, 7.0f);
    CHECK(gaBulletInfo[3].m_nBulletDamage == 99);
    CBulletInfo::Shutdown(); // no-op, must not crash

    // AddBullet fills slot, damage + expiry from info/timer.
    FakeEntity owner(3, CVector(0, 0, 0));
    AddOne(owner.ptr(), WEAPONTYPE_AK47, CVector(1, 2, 3),
           CVector(4, 5, 6));
    CHECK(gaBulletInfo[0].m_bBulletActive);
    CHECK(gaBulletInfo[0].m_eBulletType == WEAPONTYPE_AK47);
    CHECK(gaBulletInfo[0].m_pEntBulletOwner == owner.ptr());
    CHECK_F(gaBulletInfo[0].m_vecBulletPosition.y, 2.0f);
    CHECK_F(gaBulletInfo[0].m_vecBulletVelocity.z, 6.0f);
    CHECK(gaBulletInfo[0].m_nBulletDamage == 25);
    CHECK_F(gaBulletInfo[0].m_fBulletTimeExpires, 2000.0f);

    // All 8 slots usable: the 0x1F8 check fires only
    // after slot 7 was also active (TERAMATI 0x6FC5C0).
    for (int i = 0; i < 6; i++)
        AddOne(nullptr, WEAPONTYPE_PISTOL, CVector(), CVector());
    CHECK(CBulletInfo::AddBullet(nullptr, WEAPONTYPE_PISTOL,
                                 CVector(), CVector()));
    CHECK(gaBulletInfo[7].m_bBulletActive);
    CHECK(!CBulletInfo::AddBullet(nullptr, WEAPONTYPE_PISTOL,
                                  CVector(), CVector()));
    gaBulletInfo[3].m_bBulletActive = false;
    AddOne(nullptr, WEAPONTYPE_M4, CVector(), CVector());
    CHECK(gaBulletInfo[3].m_eBulletType == WEAPONTYPE_M4);

    // Update, no hit: advance, LOS flags/bools, cleanup.
    Reset();
    AddOne(owner.ptr(), WEAPONTYPE_PISTOL, CVector(10, 20, 30),
           CVector(1, 2, 3));
    CBulletInfo::Update();
    CHECK(g_losCalls == 1);
    CHECK(g_losFlags == 7);
    CHECK(g_losIgnore == owner.ptr());
    CHECK(g_losBools == (1 | 2 | 4 | 8 | 16 | 128));
    CHECK(CWorld::bIncludeDeadPeds == 0);
    CHECK(CWorld::bIncludeCarTyres == 0);
    CHECK(CWorld::bIncludeBikers == 0);
    CHECK(CWorld::pIgnoreEntity == nullptr);
    CHECK_F(gaBulletInfo[0].m_vecBulletPosition.x, 11.0f);
    CHECK_F(gaBulletInfo[0].m_vecBulletPosition.y, 22.0f);
    CHECK_F(gaBulletInfo[0].m_vecBulletPosition.z, 33.0f);
    CHECK(gaBulletInfo[0].m_bBulletActive);
    CHECK(g_glassCalls == 0);
    CHECK(g_occupantCalls == 0);

    // Bounds: deactivate, no LOS, position untouched.
    Reset();
    AddOne(nullptr, WEAPONTYPE_PISTOL, CVector(2999, 0, 0),
           CVector(2, 0, 0));
    CBulletInfo::Update();
    CHECK(g_losCalls == 0);
    CHECK(!gaBulletInfo[0].m_bBulletActive);
    CHECK_F(gaBulletInfo[0].m_vecBulletPosition.x, 2999.0f);

    // Expired bullet still moves this frame, then inactive.
    Reset();
    AddOne(nullptr, WEAPONTYPE_PISTOL, CVector(0, 0, 0),
           CVector(5, 0, 0));
    gaBulletInfo[0].m_fBulletTimeExpires = 500.0f; // < timer 1000
    CBulletInfo::Update();
    CHECK(g_losCalls == 1);
    CHECK_F(gaBulletInfo[0].m_vecBulletPosition.x, 5.0f);
    CHECK(!gaBulletInfo[0].m_bBulletActive);

    // Invalid ped owner is dropped before the update.
    Reset();
    AddOne(owner.ptr(), WEAPONTYPE_PISTOL, CVector(), CVector(1, 0, 0));
    g_invalidPed = owner.ptr();
    CBulletInfo::Update();
    CHECK(gaBulletInfo[0].m_pEntBulletOwner == nullptr);
    CHECK(g_losIgnore == nullptr);

    // Sniper miss: globals + heli collision test.
    Reset();
    AddOne(nullptr, WEAPONTYPE_SNIPERRIFLE, CVector(1, 1, 1),
           CVector(2, 0, 0));
    CBulletInfo::Update();
    CHECK(g_sniperCollCalls == 1);
    CHECK_F(g_sniperStart.x, 1.0f);
    CHECK_F(g_sniperEnd.x, 3.0f);

    // Ped hit: damage, crime, blood, snap to col point.
    Reset();
    FakeEntity ped(3, CVector(50, 50, 0));
    ped.Set<float>(0x188, 0.75f);
    g_losHit = true;
    g_losEntity = ped.ptr();
    g_losCol.m_vecPosition = CVector(40, 40, 1);
    g_losCol.m_vecNormal = CVector(0, 0, 1);
    g_losCol.m_dataB.m_nPieceType = 9;
    AddOne(owner.ptr(), WEAPONTYPE_AK47, CVector(0, 0, 0),
           CVector(100, 0, 0));
    CBulletInfo::Update();
    CHECK(g_occupantCalls == 1);
    CHECK(g_damageCalls == 1);
    CHECK(g_damageAmount == 25);
    CHECK(g_damagePiece == 9);
    CHECK(g_damageDir == 0x23);
    CHECK(g_crimeCalls == 1 && g_crimeType == 4);
    CHECK(g_bloodCalls == 1);
    CHECK_F(g_bloodBrightness, 0.75f);
    CHECK_F(gaBulletInfo[0].m_vecBulletPosition.x, 40.0f);
    CHECK(!gaBulletInfo[0].m_bBulletActive);
    CHECK(g_glassCalls == 1);

    // Cop ped type reports CRIME_SHOOT_COP.
    Reset();
    ped.Set<int32>(0x720, 6);
    g_losHit = true;
    g_losEntity = ped.ptr();
    g_losCol.m_vecPosition = CVector(1, 0, 0);
    AddOne(owner.ptr(), WEAPONTYPE_AK47, CVector(), CVector(10, 0, 0));
    CBulletInfo::Update();
    CHECK(g_crimeType == 5);
    ped.Set<int32>(0x720, 0);

    // Dead ped: no damage/crime, blood + floor anim blend.
    Reset();
    ped.Set<int32>(0x54C, 55);
    uint16 assocFlags = 0xFFFF;
    std::memcpy(g_assocBuf + 0x46, &assocFlags, 2);
    g_losHit = true;
    g_losEntity = ped.ptr();
    g_losCol.m_vecPosition = CVector(1, 0, 0);
    AddOne(owner.ptr(), WEAPONTYPE_AK47, CVector(), CVector(10, 0, 0));
    CBulletInfo::Update();
    CHECK(g_damageCalls == 0);
    CHECK(g_crimeCalls == 0);
    CHECK(g_bloodCalls == 1);
    CHECK(g_blendCalls == 1);
    CHECK(g_blendAnim == ANIM_STD_HIT_FLOOR);
    CHECK(g_setTimeCalls == 1);
    std::memcpy(&assocFlags, g_assocBuf + 0x46, 2);
    CHECK(assocFlags == 0xFFF7);
    ped.Set<int32>(0x54C, 0);

    // Vehicle tyre piece: burst vcall + FX, no inflict.
    Reset();
    FakeEntity vehicle(2, CVector(50, 0, 0));
    g_losHit = true;
    g_losEntity = vehicle.ptr();
    g_losCol.m_vecPosition = CVector(10, 0, 0);
    g_losCol.m_dataB.m_nPieceType = 14;
    AddOne(owner.ptr(), WEAPONTYPE_AK47, CVector(), CVector(20, 0, 0));
    CBulletInfo::Update();
    CHECK(g_burstTyreCalls == 1 && g_burstPiece == 14);
    CHECK(g_tyreBurstFx == 1);
    CHECK(g_inflictCalls == 0);
    CHECK(!gaBulletInfo[0].m_bBulletActive);

    // Vehicle body + flamethrower: inflict + start fire.
    Reset();
    g_losHit = true;
    g_losEntity = vehicle.ptr();
    g_losCol.m_vecPosition = CVector(10, 0, 0);
    g_losCol.m_dataB.m_nPieceType = 1;
    AddOne(owner.ptr(), WEAPONTYPE_FLAMETHROWER, CVector(),
           CVector(20, 0, 0));
    CBulletInfo::Update();
    CHECK(g_inflictCalls == 1);
    CHECK_F(g_inflictDamage, 25.0f);
    CHECK(g_startFireCalls == 1);
    CHECK(g_impactCalls == 0);

    // Vehicle body + pistol: impact FX with lighting blend.
    Reset();
    CCustomBuildingDNPipeline::m_fDNBalanceParam = 1.0f;
    g_losHit = true;
    g_losEntity = vehicle.ptr();
    g_losCol.m_vecPosition = CVector(10, 0, 0);
    g_losCol.m_dataB.m_nPieceType = 1;
    g_losCol.m_dataB.m_nSurfaceType = 42;
    g_losCol.m_dataB.m_lighting = 0xF0; // high nibble 15
    AddOne(owner.ptr(), WEAPONTYPE_PISTOL, CVector(),
           CVector(20, 0, 0));
    CBulletInfo::Update();
    CHECK(g_impactCalls == 1);
    CHECK(g_impactSurface == 42);
    CHECK_F(g_impactBlend, 0.5f);

    // Object, damage effect >= 200, info field 1:
    // ObjectDamage(151) then ObjectDamage(50).
    Reset();
    FakeEntity object(4, CVector(50, 0, 0));
    alignas(8) char objectInfo[0x60] = {};
    int32 infoField = 1;
    std::memcpy(objectInfo + 0x4C, &infoField, 4);
    void* infoPtr = objectInfo;
    object.Set<void*>(0x1C4, infoPtr);
    object.buf[0x1A8] = static_cast<char>(200);
    g_losHit = true;
    g_losEntity = object.ptr();
    g_losCol.m_vecPosition = CVector(10, 0, 0);
    AddOne(owner.ptr(), WEAPONTYPE_AK47, CVector(), CVector(20, 0, 0));
    CBulletInfo::Update();
    CHECK(g_objectDamageCalls == 2);
    CHECK_F(g_objectDamage[0], 151.0f);
    CHECK_F(g_objectDamage[1], 50.0f);

    // Object, effect < 200, static flags set: SetIsStatic,
    // moving list, move force, ObjectDamage(50).
    Reset();
    object.buf[0x1A8] = 0;
    object.buf[0x64] = 0;
    float mult = 50.0f;
    std::memcpy(objectInfo + 0x18, &mult, 4);
    float field14 = 0.0f;
    std::memcpy(objectInfo + 0x14, &field14, 4);
    object.Set<uint64>(0x28, 0x40004);
    g_losHit = true;
    g_losEntity = object.ptr();
    g_losCol.m_vecPosition = CVector(10, 0, 0);
    g_losCol.m_vecNormal = CVector(0, 0, 1);
    AddOne(owner.ptr(), WEAPONTYPE_AK47, CVector(), CVector(20, 0, 0));
    CBulletInfo::Update();
    CHECK(g_setStaticCalls == 1);
    CHECK(g_movingListCalls == 1);
    CHECK(g_moveForceCalls == 1);
    CHECK_F(g_moveForce.z, -7.5f);
    CHECK(g_objectDamageCalls == 1);
    CHECK_F(g_objectDamage[0], 50.0f);

    // Building hit: model index recorded in player data.
    Reset();
    FakeEntity building(1, CVector(50, 0, 0));
    building.Set<int16>(0x32, 1234);
    alignas(8) char playerData[0xD0] = {};
    owner.Set<void*>(0x540, static_cast<void*>(playerData));
    g_losHit = true;
    g_losEntity = building.ptr();
    g_losCol.m_vecPosition = CVector(10, 0, 0);
    AddOne(owner.ptr(), WEAPONTYPE_AK47, CVector(), CVector(20, 0, 0));
    CBulletInfo::Update();
    int32 recorded = 0;
    std::memcpy(&recorded, playerData + 0xC0, 4);
    CHECK(recorded == 1234);
    owner.Set<void*>(0x540, nullptr);

    // Sniper hit facing the normal: bullet-hit audio angle.
    Reset();
    g_losHit = true;
    g_losEntity = building.ptr();
    g_losCol.m_vecPosition = CVector(10, 0, 0);
    g_losCol.m_vecNormal = CVector(-1, 0, 0);
    AddOne(nullptr, WEAPONTYPE_SNIPERRIFLE, CVector(),
           CVector(20, 0, 0));
    CBulletInfo::Update();
    CHECK(g_bulletHitCalls == 1);
    CHECK_F(g_bulletHitAngle, 90.0f);
    CHECK(g_sniperCollCalls == 1);
    CHECK_F(g_sniperEnd.x, 20.0f);

    // Stale-entity quirk: slot 0 hits, slot 1 misses but the
    // LOS stub does not clear entity, so slot 1 deactivates.
    Reset();
    AddOne(nullptr, WEAPONTYPE_PISTOL, CVector(), CVector(20, 0, 0));
    AddOne(nullptr, WEAPONTYPE_PISTOL, CVector(), CVector(20, 0, 0));
    g_losHitOnce = 0;
    g_losClearEntity = false;
    g_losEntity = building.ptr();
    g_losCol.m_vecPosition = CVector(10, 0, 0);
    CBulletInfo::Update();
    CHECK(!gaBulletInfo[0].m_bBulletActive);
    CHECK(!gaBulletInfo[1].m_bBulletActive);
    CHECK_F(gaBulletInfo[1].m_vecBulletPosition.x, 20.0f);

    if (failures == 0)
        std::printf("test_bullet_info: all checks passed\n");
    return failures ? 1 : 0;
}
