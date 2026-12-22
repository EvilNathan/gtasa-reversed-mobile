// MiscFree7 — see MiscFree7.h for scope/status. Bodies
// follow the arm64 disassembly of the locked target build
// function by function; addresses in comments are the
// original entry points. Status: reversed, NOT verified.
#include "MiscFree7.h"

#include "../Maths/Matrix.h"          // CMatrix tx/ty (+0x30)
#include "../Renderer/BulletTraces.h" // CBulletTraces::AddTrace
#include "../Weapons/Weapon.h"        // CWeapon, eWeaponType
#include "World.h"                    // CWorld, CEntity, CColPoint

#include <math.h> // asinf

// CDraw::ms_fFarClipZ (0xCC7EF8) / ms_fNearClipZ (0xCC7EF4)
// are protected in the canonical Renderer/Draw.h, so they
// are reached by asm label like other TUs do (TERAMATI GOT
// relocations at 0x84D378 / 0x84A370).
extern float ext_ms_fFarClipZ asm("_ZN5CDraw12ms_fFarClipZE");
extern float ext_ms_fNearClipZ asm("_ZN5CDraw13ms_fNearClipZE");

// Callees whose canonical headers collide in one TU
// (PointLights.h/WaterLevel.h/AudioEngine.h/AnimManager.h/
// Vehicle.h/Ped.h pull duplicate CRect/CVector2D/CRGBA/
// CWeapon copies; TERAMATI compile probe). Declared by
// their original mangled names, signatures TERAMATI from
// the call sites + those headers.
extern void ext_AddLight(uint8 type, CVector pos, CVector dir,
                         float range, float red, float green,
                         float blue, uint8 fogEffect,
                         bool castsShadow, CEntity* entity)
    asm("_ZN12CPointLights8AddLightEh7CVectorS0_ffffhbP7CEntity");
extern bool ext_GetWaterLevel(float x, float y, float z,
                              float* level, bool touchingWater,
                              CVector* normal)
    asm("_ZN11CWaterLevel13GetWaterLevelEfffPfbP7CVector");
extern void ext_ReportBulletHit(void* self, CEntity* entity,
                                uint8 surface, CVector& pos,
                                float angle)
    asm("_ZN12CAudioEngine15ReportBulletHitEP7CEntityhR7CVectorf");
extern uint8 ext_AudioEngine[] asm("AudioEngine"); // 0xBB65F8
extern void ext_InflictDamage(void* self, CEntity* entity,
                              eWeaponType weapon, float damage,
                              CVector dir)
    asm("_ZN8CVehicle13InflictDamageEP7CEntity11eWeaponTypef7CVector");
extern int32 ext_GetLocalDirection(void* self,
                                   const CVector2D& dir)
    asm("_ZN4CPed17GetLocalDirectionERK9CVector2D");
extern void* ext_AddAnimation(void* clump, int32 group,
                              int32 anim)
    asm("_ZN12CAnimManager12AddAnimationEP7RpClump12AssocGroupId"
        "11AnimationId");

// 0x6E9DA0: see header for the formula. Evaluation order
// mirrors the original: (far+near)/(far-near) and
// (far+far)*near/(far-near) first, then the fmadd/fmsub
// numerator over the fnmadd denominator.
float GetZVal(float z) {
    const float farZ = ext_ms_fFarClipZ;
    const float nearZ = ext_ms_fNearClipZ;
    const float denom = farZ - nearZ;
    const float a = (farZ + nearZ) / denom;
    const float b = (farZ + farZ) * nearZ / denom;
    return ((0.95f * z - 1.0f) * a - b) / (-0.95f * z - 1.0f);
}

// 0x6F31C0: slope dx/dy; only an infinite result folds to
// 0 (fcmp fabs vs +inf, fcsel ne — NaN passes through).
float CalcNewDeltaVal(RwV2d* a, RwV2d* b) {
    const float d = (b->x - a->x) / (b->y - a->y);
    return __builtin_fabsf(d) != __builtin_inff() ? d : 0.0f;
}

// 0x6F45A4: four edge cross products, early-out, >= 0.
bool IsPointWithinArbitraryArea(float x, float y, float x1,
                                float y1, float x2, float y2,
                                float x3, float y3, float x4,
                                float y4) {
    // fnmsub per edge (TERAMATI 0x6F45A4): fnmsub s16,s16,s17,s18
    // = s16*s17 - s18 (FNMSUB Sd,Sn,Sm,Sa = Sn*Sm - Sa;
    // batch67: the old reading s18 - s16*s17 is FMSUB,
    // sign-flipped -- A/B batch66 world2
    // sprite_gxt_geometry_4 failed 53/275, matching
    // IsPointInsideLine flipped on ~40/40 samples plus
    // this area test flipped on ~25% inside-square
    // samples). Per edge: (x-xi)*(y_next-yi) -
    // (y-yi)*(x_next-xi) >= 0 (CW winding inside).
    if (!((x - x1) * (y2 - y1) - (y - y1) * (x2 - x1) >= 0.0f))
        return false;
    if (!((x - x2) * (y3 - y2) - (y - y2) * (x3 - x2) >= 0.0f))
        return false;
    if (!((x - x3) * (y4 - y3) - (y - y3) * (x4 - x3) >= 0.0f))
        return false;
    return (x - x4) * (y1 - y4) - (y - y4) * (x1 - x4) >= 0.0f;
}

// 0x707C9C. TERAMATI sequence:
// 1. CPointLights::AddLight(0, *start, (0,0,0), 3.0f,
//    0.25f, 0.22f, 0.0f, 0, false, nullptr) — muzzle light.
// 2. CWorld::ProcessLineOfSight(*start, *end, colPoint,
//    entity, true, true, true, true, true, true, false,
//    false).
// 3. CBulletTraces::AddTrace(start, entity ?
//    &colPoint.m_vecPosition : end, 0.02f, 750, 150).
// 4. No entity: if CWaterLevel::GetWaterLevel(end.x,
//    end.y, end.z + 10.0f, &level, true, nullptr), report
//    a bullet hit on surface 39 at (end.x, end.y, level)
//    with angle 0; either way return (no angle report).
// 5. Vehicle (m_info.nType == 2): CVehicle::InflictDamage
//    (entity, nullptr, WEAPONTYPE_MICRO_UZI, (float)damage,
//    (0,0,0)).
// 6. Ped (nType == 3) unless m_nPedState (+0x54C) is
//    PED_DIE/PED_DEAD — tested as (state | 1) == 55, quirk
//    kept: localDir = CPed::GetLocalDirection(start.xy -
//    ped xy), ped xy from m_pMat->tx/ty when a matrix is
//    allocated else m_transform.m_translate; then
//    CAnimManager::AddAnimation(m_pRwObject, localDir + 28,
//    0) with m_fBlendAmount/m_fBlendDelta (+0x30/+0x34)
//    both set to 8.0f (one 8-byte store); then
//    CWeapon::GenerateDamageEvent(ped, nullptr,
//    WEAPONTYPE_UZI_DRIVEBY, damage,
//    colPoint.m_dataB.m_nPieceType, localDir).
// 7. Any entity (incl. other types and dead peds): dir =
//    *end - *start normalised; dot with
//    colPoint.m_vecNormal; only when dot < 0,
//    CAudioEngine::ReportBulletHit(entity,
//    colPoint.m_dataB.m_nSurfaceType, colPoint.m_vecPosition,
//    asinf(-dot) * 180.0f / 3.1415927f).
void FireOneInstantHitRound(CVector* start, CVector* end,
                            int32 damage) {
    CColPoint colPoint;
    CEntity* entity = nullptr;

    ext_AddLight(0, *start, CVector(0.0f, 0.0f, 0.0f), 3.0f,
                 0.25f, 0.22f, 0.0f, 0, false, nullptr);
    CWorld::ProcessLineOfSight(*start, *end, colPoint, entity,
                               true, true, true, true, true,
                               true, false, false);
    CBulletTraces::AddTrace(
        start, entity ? &colPoint.m_vecPosition : end, 0.02f,
        750, 150);

    if (!entity) {
        float level;
        if (ext_GetWaterLevel(end->x, end->y, end->z + 10.0f,
                              &level, true, nullptr)) {
            CVector pos(end->x, end->y, level);
            ext_ReportBulletHit(ext_AudioEngine, nullptr, 39,
                                pos, 0.0f);
        }
        return;
    }

    if (entity->m_info.nType == 2) {
        ext_InflictDamage(entity, nullptr,
                          WEAPONTYPE_MICRO_UZI,
                          static_cast<float>(damage),
                          CVector(0.0f, 0.0f, 0.0f));
    } else if (entity->m_info.nType == 3) {
        const int32 pedState = *reinterpret_cast<int32*>(
            reinterpret_cast<char*>(entity) + 0x54C);
        if ((pedState | 1) != 55) {
            const float pedX = entity->m_pMat
                                   ? entity->m_pMat->tx
                                   : entity->m_transform
                                         .m_translate.x;
            const float pedY = entity->m_pMat
                                   ? entity->m_pMat->ty
                                   : entity->m_transform
                                         .m_translate.y;
            const CVector2D dir(start->x - pedX,
                                start->y - pedY);
            const int32 localDir =
                ext_GetLocalDirection(entity, dir);
            void* anim = ext_AddAnimation(
                entity->m_pRwObject, localDir + 28, 0);
            // m_fBlendAmount (+0x30), m_fBlendDelta (+0x34).
            reinterpret_cast<float*>(anim)[0x30 / 4] = 8.0f;
            reinterpret_cast<float*>(anim)[0x34 / 4] = 8.0f;
            CWeapon::GenerateDamageEvent(
                reinterpret_cast<CPed*>(entity), nullptr,
                WEAPONTYPE_UZI_DRIVEBY, damage,
                static_cast<ePedPieceTypes>(
                    colPoint.m_dataB.m_nPieceType),
                localDir);
        }
    }

    CVector dir(end->x - start->x, end->y - start->y,
                end->z - start->z);
    dir.Normalise();
    const float dot = dir.x * colPoint.m_vecNormal.x +
                      dir.y * colPoint.m_vecNormal.y +
                      dir.z * colPoint.m_vecNormal.z;
    if (!(dot >= 0.0f)) { // b.ge ret: NaN also reports
        ext_ReportBulletHit(
            ext_AudioEngine, entity,
            colPoint.m_dataB.m_nSurfaceType,
            colPoint.m_vecPosition,
            asinf(-dot) * 180.0f / 3.1415927f);
    }
}

// 0x70B7B0: switch transcribed from the jump table at
// 0x7656FC (input 34..1052) + the preset w0 = 42 for
// 'A'/'a' (jump straight to ret) and the out-of-range /
// unmapped default 100. See header for quirks.
OSKeyboardKey RsKeyToOSWKey(RsKeyCodes key) {
    switch (static_cast<int32>(key)) {
    case 1000: return OSKeyboardKey(0);
    case 96: case 126: return OSKeyboardKey(13);
    case 48: return OSKeyboardKey(14);
    case 49: return OSKeyboardKey(15);
    case 50: return OSKeyboardKey(16);
    case 51: return OSKeyboardKey(17);
    case 52: return OSKeyboardKey(18);
    case 53: return OSKeyboardKey(19);
    case 54: return OSKeyboardKey(20);
    case 55: return OSKeyboardKey(21);
    case 56: return OSKeyboardKey(22);
    case 57: return OSKeyboardKey(23);
    case 45: case 95: return OSKeyboardKey(24);
    case 43: case 61: return OSKeyboardKey(25);
    case 1042: return OSKeyboardKey(26);
    case 1043: return OSKeyboardKey(27);
    case 81: case 113: return OSKeyboardKey(28);
    case 87: case 119: return OSKeyboardKey(29);
    case 69: case 101: return OSKeyboardKey(30);
    case 82: case 114: return OSKeyboardKey(31);
    case 84: case 116: return OSKeyboardKey(32);
    case 89: case 121: return OSKeyboardKey(33);
    case 85: case 117: return OSKeyboardKey(34);
    case 73: case 105: return OSKeyboardKey(35);
    case 79: case 111: return OSKeyboardKey(36);
    case 80: case 112: return OSKeyboardKey(37);
    case 91: case 123: return OSKeyboardKey(38);
    case 93: case 125: return OSKeyboardKey(39);
    case 47: case 63: return OSKeyboardKey(40);
    case 1044: return OSKeyboardKey(41);
    case 65: case 97: return OSKeyboardKey(42);
    case 83: case 115: return OSKeyboardKey(43);
    case 68: case 100: return OSKeyboardKey(44);
    case 70: case 102: return OSKeyboardKey(45);
    case 71: case 103: return OSKeyboardKey(46);
    case 72: case 104: return OSKeyboardKey(47);
    case 74: case 106: return OSKeyboardKey(48);
    case 75: case 107: return OSKeyboardKey(49);
    case 76: case 108: return OSKeyboardKey(50);
    case 58: case 59: return OSKeyboardKey(51);
    case 34: case 39: return OSKeyboardKey(52);
    case 1039: case 1045: return OSKeyboardKey(53);
    case 1046: case 1048: return OSKeyboardKey(54);
    case 90: case 122: return OSKeyboardKey(55);
    case 88: case 120: return OSKeyboardKey(56);
    case 67: case 99: return OSKeyboardKey(57);
    case 86: case 118: return OSKeyboardKey(58);
    case 66: case 98: return OSKeyboardKey(59);
    case 78: case 110: return OSKeyboardKey(60);
    case 77: case 109: return OSKeyboardKey(61);
    case 44: case 60: return OSKeyboardKey(62);
    case 46: case 62: return OSKeyboardKey(63);
    case 92: case 124: return OSKeyboardKey(64);
    case 1047: return OSKeyboardKey(65);
    case 1049: return OSKeyboardKey(66);
    case 1051: return OSKeyboardKey(67);
    case 1052: return OSKeyboardKey(69);
    case 1050: return OSKeyboardKey(70);
    case 1013: return OSKeyboardKey(73);
    case 1014: return OSKeyboardKey(74);
    case 1015: return OSKeyboardKey(75);
    case 1016: return OSKeyboardKey(76);
    case 1017: return OSKeyboardKey(77);
    case 1018: return OSKeyboardKey(78);
    case 1019: return OSKeyboardKey(79);
    case 1020: return OSKeyboardKey(80);
    case 1021: return OSKeyboardKey(81);
    case 1022: return OSKeyboardKey(82);
    case 1023: case 1033: case 1040: case 1041: return OSKeyboardKey(83);
    case 1024: return OSKeyboardKey(84);
    case 1026: return OSKeyboardKey(85);
    case 1035: return OSKeyboardKey(86);
    case 1036: return OSKeyboardKey(87);
    case 1037: return OSKeyboardKey(88);
    case 1025: return OSKeyboardKey(89);
    case 1031: return OSKeyboardKey(90);
    case 1032: return OSKeyboardKey(91);
    case 1034: return OSKeyboardKey(92);
    case 1028: return OSKeyboardKey(93);
    case 1029: return OSKeyboardKey(94);
    case 1030: return OSKeyboardKey(95);
    case 1038: return OSKeyboardKey(96);
    case 1027: return OSKeyboardKey(97);
    default: return OSKeyboardKey(100); // KK_MAX
    }
}

// 0x2375C0: bare ret in the original.
extern "C" void MiscFree7GlobalArrayDtor() {}
