// Host tests for CShotInfo (reversed, NOT verified on
// device). Externals already reversed in other repo files
// (CWeaponInfo, CWeapon, CVector, CTimer, CPed, CWorld,
// CFireManager, CAudioEngine) are weak stubs (attribute in
// front, out-of-line). No libc/libm/std or global
// new/delete/vtable/typeinfo stubs; rand/powf are the real
// libc ones.
#undef NDEBUG
#include "../source/game/Weapons/ShotInfo.h"
#include "../source/game/Core/Range.h"
#include "../source/game/Core/Timer.h"
#include "../source/game/Weapons/WeaponInfo.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { \
    std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); \
    failures++; } } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 1e-4f)

// ---- fake weapon info / timer ----
static CWeaponInfo g_info;
static int g_getInfoCalls = 0;
__attribute__((weak)) CWeaponInfo* CWeaponInfo::GetWeaponInfo(
    eWeaponType, int8 skill) {
    g_getInfoCalls++;
    CHECK(skill == 1);
    return &g_info;
}
__attribute__((weak)) uint32 CTimer::m_snTimeInMilliseconds = 0;
__attribute__((weak)) float CTimer::ms_fTimeStep = 0.0f;
__attribute__((weak)) uint32 CTimer::m_FrameCounter = 0;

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

// ---- fake damage event ----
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

// ---- asm-label externals ----
extern char g_fireManagerBuf[] __asm__("gFireManager");
__attribute__((weak)) char g_fireManagerBuf[64] = {};
extern char g_audioEngineBuf[] __asm__("AudioEngine");
__attribute__((weak)) char g_audioEngineBuf[64] = {};

static void* g_invalidPed = nullptr;
static int g_isValidCalls = 0;
__attribute__((weak)) bool FakeIsPointerValid(CEntity* ped) __asm__(
    "_ZN4CPed14IsPointerValidEv");
__attribute__((weak)) bool FakeIsPointerValid(CEntity* ped) {
    g_isValidCalls++;
    return ped != g_invalidPed;
}
static bool g_pedInControl = true;
__attribute__((weak)) bool FakeIsPedInControl(CEntity*) __asm__(
    "_ZN4CPed14IsPedInControlEv");
__attribute__((weak)) bool FakeIsPedInControl(CEntity*) {
    return g_pedInControl;
}
static CVector2D g_localDirArg;
__attribute__((weak)) int32 FakeGetLocalDirection(
    CEntity*, const CVector2D& dir) __asm__(
    "_ZN4CPed17GetLocalDirectionERK9CVector2D");
__attribute__((weak)) int32 FakeGetLocalDirection(
    CEntity*, const CVector2D& dir) {
    g_localDirArg = dir;
    return 7;
}
static CEntity* g_playerPed = nullptr;
__attribute__((weak)) CEntity* FakeFindPlayerPed(int32) __asm__(
    "_Z13FindPlayerPedi");
__attribute__((weak)) CEntity* FakeFindPlayerPed(int32) {
    return g_playerPed;
}
static int g_startFireCalls = 0;
static float g_startFireStrength = 0.0f;
static uint32 g_startFireTime = 0;
__attribute__((weak)) void* FakeStartFire(void*, CEntity*, CEntity*,
                                          float strength, uint8,
                                          uint32 time, int8) __asm__(
    "_ZN12CFireManager9StartFireEP7CEntityS1_fhja");
__attribute__((weak)) void* FakeStartFire(void*, CEntity*, CEntity*,
                                          float strength, uint8,
                                          uint32 time, int8) {
    g_startFireCalls++;
    g_startFireStrength = strength;
    g_startFireTime = time;
    return nullptr;
}
static bool g_extinguishResult = false;
static float g_extinguishRadius = 0.0f;
__attribute__((weak)) bool FakeExtinguish(void*, CVector, float radius,
                                          float) __asm__(
    "_ZN12CFireManager24ExtinguishPointWithWaterE7CVectorff");
__attribute__((weak)) bool FakeExtinguish(void*, CVector, float radius,
                                          float) {
    g_extinguishRadius = radius;
    return g_extinguishResult;
}
static int32 g_sprayResult = 0;
static float g_sprayRadius = 0.0f;
__attribute__((weak)) int32 FakeSprayPaintWorld(CVector&, CVector& up,
                                                float radius,
                                                bool) __asm__(
    "_ZN6CWorld15SprayPaintWorldER7CVectorS1_fb");
__attribute__((weak)) int32 FakeSprayPaintWorld(CVector&, CVector& up,
                                                float radius, bool) {
    g_sprayRadius = radius;
    up = CVector(0.0f, 0.0f, 1.0f);
    return g_sprayResult;
}
static int g_carsOnFireCalls = 0;
static int g_worldOnFireCalls = 0;
static float g_worldFireRadius = 0.0f;
__attribute__((weak)) void FakeSetCarsOnFire(float, float, float, float,
                                              CEntity*) __asm__(
    "_ZN6CWorld13SetCarsOnFireEffffP7CEntity");
__attribute__((weak)) void FakeSetCarsOnFire(float, float, float, float,
                                              CEntity*) {
    g_carsOnFireCalls++;
}
__attribute__((weak)) void FakeSetWorldOnFire(float, float, float,
                                               float radius,
                                               CEntity*) __asm__(
    "_ZN6CWorld14SetWorldOnFireEffffP7CEntity");
__attribute__((weak)) void FakeSetWorldOnFire(float, float, float,
                                               float radius,
                                               CEntity*) {
    g_worldOnFireCalls++;
    g_worldFireRadius = radius;
}
static int g_frontendCalls = 0;
__attribute__((weak)) void FakeReportFrontend(void*, int32, float,
                                               float) __asm__(
    "_ZN12CAudioEngine24ReportFrontendAudioEventEiff");
__attribute__((weak)) void FakeReportFrontend(void*, int32, float,
                                               float) {
    g_frontendCalls++;
}

// ---- fake entity (raw offsets TERAMATI in ShotInfo.cpp) ----
struct FakeEntity {
    alignas(8) char buf[0x600];
    CEntity* nearPeds[86];
    FakeEntity(uint8 type, CVector pos) {
        std::memset(buf, 0, sizeof(buf));
        std::memset(nearPeds, 0, sizeof(nearPeds));
        buf[0x5A] = static_cast<char>(type);
        std::memcpy(buf + 0x08, &pos, sizeof(pos));
        void* intelligence = nearPeds;
        std::memcpy(buf + 0x538, &intelligence, sizeof(intelligence));
    }
    CEntity* ptr() { return reinterpret_cast<CEntity*>(buf); }
};

static void Reset() {
    CShotInfo::Initialise();
    g_info = CWeaponInfo();
    g_info.m_fSpeed = 10.0f;
    g_info.m_fRadius = 2.0f;
    g_info.m_fLifeSpan = 500.5f;
    g_info.m_nDamage = 33;
    CTimer::m_snTimeInMilliseconds = 1000;
    CTimer::ms_fTimeStep = 0.0f;
    CTimer::m_FrameCounter = 0;
    g_invalidPed = nullptr;
    g_isValidCalls = 0;
    g_pedInControl = true;
    g_playerPed = nullptr;
    g_damageCalls = 0;
    g_startFireCalls = 0;
    g_extinguishResult = false;
    g_sprayResult = 0;
    g_carsOnFireCalls = 0;
    g_worldOnFireCalls = 0;
    g_frontendCalls = 0;
    g_getInfoCalls = 0;
}

int main() {
    // Layout (also static_asserted in the header).
    CHECK(sizeof(CShotInfo) == 0x30);

    // Initialise defaults + rand table.
    Reset();
    for (const auto& shot : gaShotInfo) {
        CHECK(shot.m_eShotType == WEAPONTYPE_PISTOL);
        CHECK(!shot.m_bShotActive && !shot.m_bSprayPaintDone);
        CHECK_F(shot.m_fShotRadius, 1.0f);
        CHECK(shot.m_pEntShotOwner == nullptr);
        CHECK_F(shot.m_fTimeExpires, 0.0f);
    }
    CHECK_F(CShotInfo::ms_afRandTable[0], -0.05f);
    CHECK_F(CShotInfo::ms_afRandTable[10], 0.0f);
    CHECK_F(CShotInfo::ms_afRandTable[19], 0.045f);
    CShotInfo::Shutdown(); // empty, must not crash

    // AddShot basic: vel = Normalise(3,4,0) * 10, expiry
    // truncates 500.5 + 1000 to 1500.
    FakeEntity owner(3, CVector(0.0f, 0.0f, 0.0f));
    CHECK(CShotInfo::AddShot(owner.ptr(), WEAPONTYPE_FLAMETHROWER,
                             CVector(0.0f, 0.0f, 0.0f),
                             CVector(3.0f, 4.0f, 0.0f)));
    const CShotInfo& s0 = gaShotInfo[0];
    CHECK(s0.m_bShotActive && !s0.m_bSprayPaintDone);
    CHECK(s0.m_pEntShotOwner == owner.ptr());
    CHECK_F(s0.m_vecShotVelocity.x, 6.0f);
    CHECK_F(s0.m_vecShotVelocity.y, 8.0f);
    CHECK_F(s0.m_fShotRadius, 2.0f);
    CHECK_F(s0.m_fTimeExpires, 1500.0f);

    // GetPositionOfPossibleFlame.
    CVector out(9.0f, 9.0f, 9.0f);
    CHECK(CShotInfo::GetPositionOfPossibleFlame(0, out) == 1);
    CHECK_F(out.x, 0.0f);
    gaShotInfo[0].m_vecShotPosition = CVector(1.0f, 2.0f, 3.0f);
    CHECK(CShotInfo::GetPositionOfPossibleFlame(0, out) == 1);
    CHECK_F(out.y, 2.0f);
    CHECK(CShotInfo::GetPositionOfPossibleFlame(1, out) == 0);
    CHECK_F(out.x, 0.0f); // zeroed even on failure
    gaShotInfo[0].m_eShotType = WEAPONTYPE_PISTOL;
    CHECK(CShotInfo::GetPositionOfPossibleFlame(0, out) == 0);

    // AddShot with all slots active fails (info still read).
    for (auto& shot : gaShotInfo)
        shot.m_bShotActive = true;
    const int callsBefore = g_getInfoCalls;
    CHECK(!CShotInfo::AddShot(owner.ptr(), WEAPONTYPE_PISTOL,
                              CVector(), CVector(1.0f, 0.0f, 0.0f)));
    CHECK(g_getInfoCalls == callsBefore + 1);

    // AddShot spread quirk: z jitter unscaled, speed jitter
    // from flag bit 17. Replay rand() to predict indices.
    Reset();
    g_info.m_fSpread = 2.0f;
    g_info.m_fSpeed = 1.0f;
    g_info.m_nFlags = 0x20000;
    std::srand(123);
    const int ix = std::rand() % 20;
    const int iy = std::rand() % 20;
    const int iz = std::rand() % 20;
    const int is = std::rand() % 20;
    std::srand(123);
    CHECK(CShotInfo::AddShot(nullptr, WEAPONTYPE_PISTOL,
                             CVector(0.0f, 0.0f, 0.0f),
                             CVector(1.0f, 0.0f, 0.0f)));
    {
        CVector expect(1.0f + CShotInfo::ms_afRandTable[ix] * 2.0f,
                       CShotInfo::ms_afRandTable[iy] * 2.0f,
                       CShotInfo::ms_afRandTable[iz]); // unscaled
        expect.Normalise();
        const float speed = 1.0f + CShotInfo::ms_afRandTable[is];
        CHECK_F(gaShotInfo[0].m_vecShotVelocity.x, expect.x * speed);
        CHECK_F(gaShotInfo[0].m_vecShotVelocity.y, expect.y * speed);
        CHECK_F(gaShotInfo[0].m_vecShotVelocity.z, expect.z * speed);
    }

    // Update: expiry clears active but the frame still runs
    // (move + SetWorldOnFire/SetCarsOnFire for slot 0).
    Reset();
    CShotInfo& shot = gaShotInfo[0];
    shot.m_bShotActive = true;
    shot.m_eShotType = WEAPONTYPE_PISTOL;
    shot.m_fTimeExpires = 999.0f; // < timer 1000
    shot.m_vecShotVelocity = CVector(1.0f, 0.0f, 0.0f);
    CTimer::ms_fTimeStep = 2.0f;
    CShotInfo::Update();
    CHECK(!shot.m_bShotActive);
    CHECK_F(shot.m_vecShotPosition.x, 2.0f);
    CHECK(g_worldOnFireCalls == 1);
    CHECK_F(g_worldFireRadius, 0.1f);
    CHECK(g_carsOnFireCalls == 1); // (frame 0 + slot 0) & 3 == 0

    // Update flag bits 16/19: decay + radius growth.
    Reset();
    g_info.m_nFlags = 0x10000 | 0x80000;
    shot.m_bShotActive = true;
    shot.m_fTimeExpires = 2000.0f;
    shot.m_fShotRadius = 1.0f;
    shot.m_vecShotVelocity = CVector(1.0f, 0.0f, 0.0f);
    CTimer::ms_fTimeStep = 1.0f;
    CShotInfo::Update();
    CHECK_F(shot.m_vecShotVelocity.x, 0.96f);
    CHECK_F(shot.m_fShotRadius, 1.075f);
    CHECK_F(shot.m_vecShotPosition.x, 0.96f);

    // Owner sanity: invalid ped owner dropped even when the
    // slot is inactive; non-ped owner never checked.
    Reset();
    FakeEntity badOwner(3, CVector());
    FakeEntity carOwner(2, CVector());
    gaShotInfo[0].m_pEntShotOwner = badOwner.ptr();
    gaShotInfo[1].m_pEntShotOwner = carOwner.ptr();
    g_invalidPed = badOwner.ptr();
    CShotInfo::Update();
    CHECK(gaShotInfo[0].m_pEntShotOwner == nullptr);
    CHECK(gaShotInfo[1].m_pEntShotOwner == carOwner.ptr());
    CHECK(g_isValidCalls == 1);

    // Ped scan, spraycan: squared distance 0.81 < max(0.5,1)
    // hits (radius not squared), damage event once.
    Reset();
    FakeEntity pedOwner(3, CVector(10.0f, 0.0f, 0.0f));
    FakeEntity victim(3, CVector(0.9f, 0.0f, 0.0f));
    pedOwner.nearPeds[85] = victim.ptr();
    shot.m_bShotActive = true;
    shot.m_eShotType = WEAPONTYPE_SPRAYCAN;
    shot.m_fTimeExpires = 2000.0f;
    shot.m_fShotRadius = 0.5f;
    shot.m_pEntShotOwner = pedOwner.ptr();
    CShotInfo::Update();
    CHECK(g_damageCalls == 1);
    CHECK(g_damageAmount == 33);
    CHECK(g_damagePiece == 3);
    CHECK(g_damageDir == 7);
    CHECK_F(g_localDirArg.x, 9.1f);
    CHECK(shot.m_bSprayPaintDone);
    CHECK(g_startFireCalls == 0);

    // Ped scan, flamethrower: StartFire instead of damage.
    Reset();
    pedOwner.nearPeds[85] = nullptr;
    pedOwner.nearPeds[70] = victim.ptr(); // low end of range
    shot.m_bShotActive = true;
    shot.m_eShotType = WEAPONTYPE_FLAMETHROWER;
    shot.m_fTimeExpires = 2000.0f;
    shot.m_fShotRadius = 2.0f;
    shot.m_pEntShotOwner = pedOwner.ptr();
    CShotInfo::Update();
    CHECK(g_startFireCalls == 1);
    CHECK_F(g_startFireStrength, 0.8f);
    CHECK(g_startFireTime == 7000);
    CHECK(g_damageCalls == 0);
    CHECK(g_worldOnFireCalls == 1); // else-branch still runs

    // Extinguisher branch.
    Reset();
    g_extinguishResult = true;
    shot.m_bShotActive = true;
    shot.m_eShotType = WEAPONTYPE_EXTINGUISHER;
    shot.m_fTimeExpires = 2000.0f;
    shot.m_fShotRadius = 3.0f;
    CShotInfo::Update();
    CHECK(shot.m_bSprayPaintDone);
    CHECK_F(g_extinguishRadius, 3.0f);
    CHECK(g_worldOnFireCalls == 0);

    // Spray branch reflect quirk: 2*(vel - up*(vel.up)).
    Reset();
    g_sprayResult = 1;
    shot.m_bShotActive = true;
    shot.m_eShotType = WEAPONTYPE_SPRAYCAN;
    shot.m_fTimeExpires = 2000.0f;
    shot.m_fShotRadius = 2.0f;
    shot.m_vecShotVelocity = CVector(1.0f, 0.0f, 1.0f);
    CShotInfo::Update();
    CHECK(shot.m_bSprayPaintDone);
    CHECK_F(g_sprayRadius, 3.0f); // radius * 1.5
    CHECK_F(shot.m_vecShotVelocity.x, 2.0f);
    CHECK_F(shot.m_vecShotVelocity.z, 0.0f);
    CHECK(g_frontendCalls == 0);

    // Spray result 2 with player owner: frontend event.
    Reset();
    g_sprayResult = 2;
    FakeEntity player(2, CVector()); // non-ped: scan still runs
    g_playerPed = player.ptr();
    shot.m_bShotActive = true;
    shot.m_eShotType = WEAPONTYPE_SPRAYCAN;
    shot.m_fTimeExpires = 2000.0f;
    shot.m_pEntShotOwner = player.ptr();
    CShotInfo::Update();
    CHECK(g_frontendCalls == 1);

    if (failures == 0)
        std::printf("test_shot_info: all checks passed\n");
    return failures ? 1 : 0;
}
