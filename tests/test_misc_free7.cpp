// Host tests for MiscFree7 (reversed, not device-verified):
// GetZVal, CalcNewDeltaVal, IsPointWithinArbitraryArea,
// FireOneInstantHitRound, RsKeyToOSWKey and the TaskBasic
// __cxx_global_array_dtor.16 (asm suffix .MiscFree7).
// Weak stubs for the already-reversed external callees;
// CDraw clip statics and AudioEngine storage are defined
// here under their original names. No libc/libm/std::/
// vtable/typeinfo stubs; no vptr is asserted (fake entities
// are raw buffers with fields poked at TERAMATI offsets).
#include "../source/game/Core/MiscFree7.h"
#include "../source/game/Core/World.h" // CEntity/CColPoint layout
#include "../source/game/Weapons/Weapon.h" // eWeaponType

#include <cmath>
#include <cstdio>
#include <cstring>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)
static bool Near(float a, float b) {
    return std::fabs(a - b) < 1e-5f;
}

// ---- external storage ----
float g_farClipZ asm("_ZN5CDraw12ms_fFarClipZE");
float g_nearClipZ asm("_ZN5CDraw13ms_fNearClipZE");
alignas(16) char g_audioEngine[16] asm("AudioEngine");

// ---- recording state ----
static int g_lightCalls;
static float g_lightArgs[4];
static int g_losCalls;
static bool g_losBools[8];
static CEntity* g_hitEntity;   // what ProcessLineOfSight sets
static CColPoint g_hitCol;
static int g_traceCalls;
static CVector* g_traceEnd;
static float g_traceSize;
static uint32 g_traceLife;
static uint8 g_traceOpaque;
static bool g_waterResult;
static float g_waterLevel;
static float g_waterZ;
static int g_reportCalls;
static CEntity* g_reportEntity;
static uint8 g_reportSurface;
static CVector g_reportPos;
static float g_reportAngle;
static int g_inflictCalls;
static int32 g_inflictWeapon;
static float g_inflictDamage;
static int g_localDirCalls;
static CVector2D g_localDirArg;
static int32 g_localDirResult;
static int g_animCalls;
static void* g_animClump;
static int32 g_animGroup;
static int32 g_animId;
static float g_animBuf[16];
static int g_damageCalls;
static int32 g_damageWeapon;
static int32 g_damageAmount;
static int32 g_damagePiece;
static int32 g_damageDir;

static void Reset() {
    g_lightCalls = g_losCalls = g_traceCalls = 0;
    g_reportCalls = g_inflictCalls = g_localDirCalls = 0;
    g_animCalls = g_damageCalls = 0;
    g_hitEntity = nullptr;
    g_waterResult = false;
    std::memset(g_animBuf, 0, sizeof(g_animBuf));
}

// ---- weak stubs: reversed externals ----
__attribute__((weak)) void stubAddLight(
    uint8, CVector, CVector, float range, float red,
    float green, float blue, uint8, bool, CEntity*)
    asm("_ZN12CPointLights8AddLightEh7CVectorS0_ffffhbP7CEntity");
__attribute__((weak)) void stubAddLight(
    uint8 type, CVector pos, CVector dir, float range,
    float red, float green, float blue, uint8 fog, bool shadow,
    CEntity* entity) {
    g_lightCalls++;
    g_lightArgs[0] = range;
    g_lightArgs[1] = red;
    g_lightArgs[2] = green;
    g_lightArgs[3] = blue;
    CHECK(type == 0 && fog == 0 && !shadow && !entity);
    CHECK(pos.x == 1.0f && pos.y == 2.0f && pos.z == 3.0f);
    CHECK(dir.x == 0.0f && dir.y == 0.0f && dir.z == 0.0f);
}

__attribute__((weak)) bool stubProcessLineOfSight(
    const CVector&, const CVector&, CColPoint&, CEntity*&,
    bool, bool, bool, bool, bool, bool, bool, bool)
    asm("_ZN6CWorld18ProcessLineOfSightERK7CVectorS2_R9CColPoint"
        "RP7CEntitybbbbbbbb");
__attribute__((weak)) bool stubProcessLineOfSight(
    const CVector& start, const CVector& end, CColPoint& col,
    CEntity*& entity, bool b0, bool b1, bool b2, bool b3,
    bool b4, bool b5, bool b6, bool b7) {
    g_losCalls++;
    g_losBools[0] = b0; g_losBools[1] = b1;
    g_losBools[2] = b2; g_losBools[3] = b3;
    g_losBools[4] = b4; g_losBools[5] = b5;
    g_losBools[6] = b6; g_losBools[7] = b7;
    CHECK(start.x == 1.0f && end.x == 4.0f);
    col.m_vecPosition = g_hitCol.m_vecPosition;
    col.m_vecNormal = g_hitCol.m_vecNormal;
    col.m_dataB = g_hitCol.m_dataB;
    entity = g_hitEntity;
    return entity != nullptr;
}

__attribute__((weak)) void stubAddTrace(CVector*, CVector*,
                                        float, uint32, uint8)
    asm("_ZN13CBulletTraces8AddTraceEP7CVectorS1_fjh");
__attribute__((weak)) void stubAddTrace(CVector* start,
                                        CVector* end, float size,
                                        uint32 life,
                                        uint8 opaque) {
    g_traceCalls++;
    g_traceEnd = end;
    g_traceSize = size;
    g_traceLife = life;
    g_traceOpaque = opaque;
    CHECK(start->x == 1.0f);
}

__attribute__((weak)) bool stubGetWaterLevel(float, float,
                                             float, float*, bool,
                                             CVector*)
    asm("_ZN11CWaterLevel13GetWaterLevelEfffPfbP7CVector");
__attribute__((weak)) bool stubGetWaterLevel(
    float x, float y, float z, float* level, bool touching,
    CVector* normal) {
    CHECK(x == 4.0f && y == 5.0f && touching && !normal);
    g_waterZ = z;
    *level = g_waterLevel;
    return g_waterResult;
}

__attribute__((weak)) void stubReportBulletHit(void*, CEntity*,
                                               uint8, CVector&,
                                               float)
    asm("_ZN12CAudioEngine15ReportBulletHitEP7CEntityhR7CVectorf");
__attribute__((weak)) void stubReportBulletHit(
    void* self, CEntity* entity, uint8 surface, CVector& pos,
    float angle) {
    g_reportCalls++;
    g_reportEntity = entity;
    g_reportSurface = surface;
    g_reportPos = pos;
    g_reportAngle = angle;
    CHECK(self == g_audioEngine);
}

__attribute__((weak)) void stubInflictDamage(void*, CEntity*,
                                             int32, float, CVector)
    asm("_ZN8CVehicle13InflictDamageEP7CEntity11eWeaponTypef"
        "7CVector");
__attribute__((weak)) void stubInflictDamage(
    void* self, CEntity* entity, int32 weapon, float damage,
    CVector dir) {
    g_inflictCalls++;
    g_inflictWeapon = weapon;
    g_inflictDamage = damage;
    CHECK(self == g_hitEntity && !entity);
    CHECK(dir.x == 0.0f && dir.y == 0.0f && dir.z == 0.0f);
}

__attribute__((weak)) int32 stubGetLocalDirection(
    void*, const CVector2D&)
    asm("_ZN4CPed17GetLocalDirectionERK9CVector2D");
__attribute__((weak)) int32 stubGetLocalDirection(
    void* self, const CVector2D& dir) {
    g_localDirCalls++;
    g_localDirArg = dir;
    CHECK(self == g_hitEntity);
    return g_localDirResult;
}

__attribute__((weak)) void* stubAddAnimation(void*, int32, int32)
    asm("_ZN12CAnimManager12AddAnimationEP7RpClump12AssocGroupId"
        "11AnimationId");
__attribute__((weak)) void* stubAddAnimation(void* clump,
                                             int32 group,
                                             int32 anim) {
    g_animCalls++;
    g_animClump = clump;
    g_animGroup = group;
    g_animId = anim;
    return g_animBuf;
}

__attribute__((weak)) bool stubGenerateDamageEvent(
    void*, void*, int32, int32, int32, int32)
    asm("_ZN7CWeapon19GenerateDamageEventEP4CPedP7CEntity"
        "11eWeaponTypei14ePedPieceTypesi");
__attribute__((weak)) bool stubGenerateDamageEvent(
    void* victim, void* attacker, int32 weapon, int32 damage,
    int32 piece, int32 dir) {
    g_damageCalls++;
    g_damageWeapon = weapon;
    g_damageAmount = damage;
    g_damagePiece = piece;
    g_damageDir = dir;
    CHECK(victim == g_hitEntity && !attacker);
    return true;
}

__attribute__((weak)) void stubNormalise(void*)
    asm("_ZN7CVector9NormaliseEv");
__attribute__((weak)) void stubNormalise(void* self) {
    CVector* v = static_cast<CVector*>(self);
    const float mag =
        std::sqrt(v->x * v->x + v->y * v->y + v->z * v->z);
    if (mag > 0.0f) {
        v->x /= mag;
        v->y /= mag;
        v->z /= mag;
    }
}

// Fake entity: raw buffer, fields at TERAMATI offsets
// (m_transform +0x08, m_pMat +0x18, m_pRwObject +0x20,
// m_info +0x5A, ped m_nPedState +0x54C).
alignas(16) static char g_entityBuf[0x600];
static CEntity* FakeEntity(uint8 type) {
    std::memset(g_entityBuf, 0, sizeof(g_entityBuf));
    g_entityBuf[0x5A] = static_cast<char>(type & 7);
    return reinterpret_cast<CEntity*>(g_entityBuf);
}

int main() {
    // ---- GetZVal ----
    g_farClipZ = 100.0f;
    g_nearClipZ = 1.0f;
    // ((0.95z-1)*(101/99) - 200/99) / (-0.95z-1)
    CHECK(Near(GetZVal(1.0f),
               ((0.95f - 1.0f) * (101.0f / 99.0f) -
                200.0f / 99.0f) /
                   (-0.95f - 1.0f)));
    CHECK(Near(GetZVal(100.0f),
               ((95.0f - 1.0f) * (101.0f / 99.0f) -
                200.0f / 99.0f) /
                   (-95.0f - 1.0f)));
    g_farClipZ = 10.0f;
    g_nearClipZ = 10.0f; // far == near: denom 0, no guard
    CHECK(!std::isfinite(GetZVal(5.0f)));

    // ---- CalcNewDeltaVal ----
    RwV2d a{0.0f, 0.0f}, b{2.0f, 4.0f};
    CHECK(CalcNewDeltaVal(&a, &b) == 0.5f);
    RwV2d c{2.0f, 0.0f}; // dy == 0, dx != 0: inf -> 0
    CHECK(CalcNewDeltaVal(&a, &c) == 0.0f);
    RwV2d d{0.0f, 0.0f}; // 0/0: NaN passes through (quirk)
    CHECK(std::isnan(CalcNewDeltaVal(&a, &d)));
    RwV2d e{-2.0f, 4.0f};
    CHECK(CalcNewDeltaVal(&a, &e) == -0.5f);

    // ---- IsPointWithinArbitraryArea ----
    // Unit square, CCW winding (0,0)(1,0)(1,1)(0,1).
    CHECK(IsPointWithinArbitraryArea(0.5f, 0.5f, 0, 0, 1, 0, 1,
                                     1, 0, 1));
    CHECK(IsPointWithinArbitraryArea(0.0f, 0.5f, 0, 0, 1, 0, 1,
                                     1, 0, 1)); // boundary
    CHECK(!IsPointWithinArbitraryArea(1.5f, 0.5f, 0, 0, 1, 0, 1,
                                      1, 0, 1));
    CHECK(!IsPointWithinArbitraryArea(0.5f, -0.5f, 0, 0, 1, 0,
                                      1, 1, 0, 1));
    // Reverse winding: centre is outside (quirk).
    CHECK(!IsPointWithinArbitraryArea(0.5f, 0.5f, 0, 0, 0, 1, 1,
                                      1, 1, 0));
    CHECK(!IsPointWithinArbitraryArea(NAN, 0.5f, 0, 0, 1, 0, 1,
                                      1, 0, 1));

    // ---- RsKeyToOSWKey ----
    CHECK(RsKeyToOSWKey(RsKeyCodes('A')) == 42);
    CHECK(RsKeyToOSWKey(RsKeyCodes('a')) == 42);
    CHECK(RsKeyToOSWKey(RsKeyCodes('0')) == 14);
    CHECK(RsKeyToOSWKey(RsKeyCodes('9')) == 23);
    CHECK(RsKeyToOSWKey(RsKeyCodes('z')) == 55);
    CHECK(RsKeyToOSWKey(RsKeyCodes('/')) == 40);  // swapped
    CHECK(RsKeyToOSWKey(RsKeyCodes('\\')) == 64); // swapped
    CHECK(RsKeyToOSWKey(RsKeyCodes(' ')) == 100); // unmapped
    CHECK(RsKeyToOSWKey(rsESC) == 0);
    CHECK(RsKeyToOSWKey(rsF1) == 100);  // quirk
    CHECK(RsKeyToOSWKey(rsF12) == 100); // quirk
    CHECK(RsKeyToOSWKey(rsINS) == 73);
    CHECK(RsKeyToOSWKey(rsUP) == 79);
    CHECK(RsKeyToOSWKey(rsNUMPAD_FRW_SLASH) == 83);
    CHECK(RsKeyToOSWKey(rsNUMLOCK) == 83);      // quirk
    CHECK(RsKeyToOSWKey(rsPAUSE_BREAK) == 83);  // quirk
    CHECK(RsKeyToOSWKey(rsNUMPAD_ZERO) == 96);
    CHECK(RsKeyToOSWKey(rsENTER) == 53);
    CHECK(RsKeyToOSWKey(rsLSHIFT) == 54);
    CHECK(RsKeyToOSWKey(rsRSHIFT) == 65);
    CHECK(RsKeyToOSWKey(rsLCTRL) == 66);
    CHECK(RsKeyToOSWKey(rsNULL) == 100);
    CHECK(RsKeyToOSWKey(RsKeyCodes(-1)) == 100);

    // ---- dtor: bare ret, just call it ----
    MiscFree7GlobalArrayDtor();

    // ---- FireOneInstantHitRound ----
    CVector start(1.0f, 2.0f, 3.0f), end(4.0f, 5.0f, 6.0f);

    // No entity, no water: light + LOS + trace to end only.
    Reset();
    FireOneInstantHitRound(&start, &end, 20);
    CHECK(g_lightCalls == 1 && g_losCalls == 1);
    CHECK(g_lightArgs[0] == 3.0f && g_lightArgs[1] == 0.25f &&
          Near(g_lightArgs[2], 0.22f) && g_lightArgs[3] == 0.0f);
    CHECK(g_losBools[0] && g_losBools[1] && g_losBools[2] &&
          g_losBools[3] && g_losBools[4] && g_losBools[5] &&
          !g_losBools[6] && !g_losBools[7]);
    CHECK(g_traceCalls == 1 && g_traceEnd == &end);
    CHECK(Near(g_traceSize, 0.02f) && g_traceLife == 750 &&
          g_traceOpaque == 150);
    CHECK(g_reportCalls == 0);

    // No entity, water hit: surface 39 at water level.
    Reset();
    g_waterResult = true;
    g_waterLevel = 4.5f;
    FireOneInstantHitRound(&start, &end, 20);
    CHECK(g_waterZ == 16.0f); // end.z + 10
    CHECK(g_reportCalls == 1 && !g_reportEntity &&
          g_reportSurface == 39 && g_reportAngle == 0.0f);
    CHECK(g_reportPos.x == 4.0f && g_reportPos.y == 5.0f &&
          g_reportPos.z == 4.5f);

    // Vehicle hit, normal facing the shot (dot < 0): damage
    // + trace to colPoint + angle report.
    Reset();
    g_hitEntity = FakeEntity(2);
    g_hitCol.m_vecPosition = CVector(2.0f, 3.0f, 4.0f);
    g_hitCol.m_vecNormal = CVector(-1.0f, 0.0f, 0.0f);
    g_hitCol.m_dataB.m_nSurfaceType = 7;
    g_hitCol.m_dataB.m_nPieceType = 9;
    FireOneInstantHitRound(&start, &end, 20);
    CHECK(g_inflictCalls == 1 &&
          g_inflictWeapon == WEAPONTYPE_MICRO_UZI &&
          g_inflictDamage == 20.0f);
    CHECK(g_traceEnd != &end && g_traceEnd->x == 2.0f);
    CHECK(g_reportCalls == 1 &&
          g_reportEntity == g_hitEntity &&
          g_reportSurface == 7);
    // dir = (1,1,1)/sqrt(3); dot = -1/sqrt(3)
    CHECK(Near(g_reportAngle,
               std::asin(1.0f / std::sqrt(3.0f)) * 180.0f /
                   3.1415927f));

    // Vehicle hit, normal along the shot (dot >= 0): no
    // angle report.
    Reset();
    g_hitEntity = FakeEntity(2);
    g_hitCol.m_vecNormal = CVector(1.0f, 0.0f, 0.0f);
    FireOneInstantHitRound(&start, &end, 20);
    CHECK(g_inflictCalls == 1 && g_reportCalls == 0);

    // Ped hit (alive, no matrix): local dir from transform,
    // anim blend 8/8, damage event UZI_DRIVEBY.
    Reset();
    g_hitEntity = FakeEntity(3);
    *reinterpret_cast<float*>(g_entityBuf + 0x08) = 0.0f;
    *reinterpret_cast<float*>(g_entityBuf + 0x0C) = 1.0f;
    *reinterpret_cast<void**>(g_entityBuf + 0x20) =
        g_animBuf; // clump sentinel
    g_localDirResult = 2;
    g_hitCol.m_vecPosition = CVector(2.0f, 3.0f, 4.0f);
    g_hitCol.m_vecNormal = CVector(1.0f, 0.0f, 0.0f);
    g_hitCol.m_dataB.m_nPieceType = 5;
    FireOneInstantHitRound(&start, &end, 33);
    CHECK(g_localDirCalls == 1 && g_localDirArg.x == 1.0f &&
          g_localDirArg.y == 1.0f); // start.xy - ped xy
    CHECK(g_animCalls == 1 && g_animClump == g_animBuf &&
          g_animGroup == 30 && g_animId == 0);
    CHECK(g_animBuf[0x30 / 4] == 8.0f &&
          g_animBuf[0x34 / 4] == 8.0f);
    CHECK(g_damageCalls == 1 &&
          g_damageWeapon == WEAPONTYPE_UZI_DRIVEBY &&
          g_damageAmount == 33 && g_damagePiece == 5 &&
          g_damageDir == 2);
    CHECK(g_reportCalls == 0); // dot >= 0

    // Dead ped (state 54 = PED_DIE, |1 == 55): no damage
    // event, but the angle report still runs.
    Reset();
    g_hitEntity = FakeEntity(3);
    *reinterpret_cast<int32*>(g_entityBuf + 0x54C) = 54;
    g_hitCol.m_vecNormal = CVector(-1.0f, 0.0f, 0.0f);
    g_hitCol.m_dataB.m_nSurfaceType = 3;
    FireOneInstantHitRound(&start, &end, 33);
    CHECK(g_localDirCalls == 0 && g_damageCalls == 0 &&
          g_animCalls == 0);
    CHECK(g_reportCalls == 1 && g_reportSurface == 3);

    // Other entity type: no damage path, angle report only.
    Reset();
    g_hitEntity = FakeEntity(4);
    g_hitCol.m_vecNormal = CVector(-1.0f, 0.0f, 0.0f);
    FireOneInstantHitRound(&start, &end, 10);
    CHECK(g_inflictCalls == 0 && g_damageCalls == 0 &&
          g_reportCalls == 1);

    if (failures == 0)
        std::printf("test_misc_free7: all checks passed\n");
    return failures ? 1 : 0;
}
