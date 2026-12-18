// Host tests for CWeaponInfo (reversed, NOT verified on
// device). Externals already reversed in other repo files
// (CFileMgr, CFileLoader, CAnimManager, CTaskSimpleFight,
// CModelInfo) are weak stubs (attribute in front). No
// libc/libm/std or global new/delete stubs.
#include "../source/game/Weapons/WeaponInfo.h"
#include "../source/game/Core/FileLoader.h"
#include "../source/game/Core/FileMgr.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { \
    std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); \
    failures++; } } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 1e-4f)

// ---- fake WEAPON.DAT ----
static std::vector<std::string> g_lines;
static std::size_t g_linePos = 0;
static bool g_openFails = false;
static int g_closeCalls = 0;
static unsigned long long g_closedFile = 0;
static char g_openedName[64] = {};

__attribute__((weak)) unsigned long long CFileMgr::OpenFile(
    const char* name, const char* mode) {
    std::snprintf(g_openedName, sizeof(g_openedName), "%s|%s",
                  name, mode);
    return g_openFails ? 0 : 1;
}
__attribute__((weak)) int32 CFileMgr::CloseFile(
    unsigned long long file) {
    g_closeCalls++;
    g_closedFile = file;
    return 0;
}
__attribute__((weak)) char* CFileLoader::LoadLine(
    unsigned long long file) {
    if (file == 0 || g_linePos >= g_lines.size())
        return nullptr;
    return const_cast<char*>(g_lines[g_linePos++].c_str());
}

// ---- fake anim groups ----
static std::vector<std::string> g_animNames;
extern int32 g_numAnimAssocDefinitions
    __asm__("_ZN12CAnimManager26ms_numAnimAssocDefinitionsE");
__attribute__((weak)) int32 g_numAnimAssocDefinitions = 0;
__attribute__((weak)) const char* FakeGetAnimGroupName(
    AssocGroupId group) __asm__(
    "_ZN12CAnimManager16GetAnimGroupNameE12AssocGroupId");
__attribute__((weak)) const char* FakeGetAnimGroupName(
    AssocGroupId group) {
    int32 i = static_cast<int32>(group);
    if (i < 0 || i >= static_cast<int32>(g_animNames.size()))
        return "?";
    return g_animNames[i].c_str();
}

// ---- fake combo / model info ----
static char g_lastCombo[32] = {};
__attribute__((weak)) int32 FakeGetComboType(char* name) __asm__(
    "_ZN16CTaskSimpleFight12GetComboTypeEPc");
__attribute__((weak)) int32 FakeGetComboType(char* name) {
    std::snprintf(g_lastCombo, sizeof(g_lastCombo), "%s", name);
    return 9;
}
extern void* g_modelInfoPtrs[20000]
    __asm__("_ZN10CModelInfo16ms_modelInfoPtrsE");
__attribute__((weak)) void* g_modelInfoPtrs[20000] = {};
static char g_modelBuf[0x100];
static int32 ModelWeaponType() {
    int32 v;
    std::memcpy(&v, g_modelBuf + 0x50, sizeof(v));
    return v;
}

static void SetLines(std::vector<std::string> lines) {
    g_lines = lines;
    g_linePos = 0;
    g_openFails = false;
}

int main() {
    // Layout (also static_asserted in the header).
    CHECK(sizeof(CWeaponInfo) == 0x70);
    CHECK(sizeof(tAnimAimOffsets) == 0x18);

    // FindWeaponType: strcasecmp, 0..48, not found -> 0.
    CHECK(CWeaponInfo::FindWeaponType("PISTOL") ==
          WEAPONTYPE_PISTOL);
    CHECK(CWeaponInfo::FindWeaponType("pistol") ==
          WEAPONTYPE_PISTOL);
    CHECK(CWeaponInfo::FindWeaponType("POOLCUE") ==
          WEAPONTYPE_POOL_CUE);
    CHECK(CWeaponInfo::FindWeaponType("ARMOUR") ==
          WEAPONTYPE_ARMOUR);
    CHECK(CWeaponInfo::FindWeaponType("") ==
          WEAPONTYPE_LAST_WEAPONTYPE); // empty name at 47
    CHECK(CWeaponInfo::FindWeaponType("NOPE") ==
          WEAPONTYPE_UNARMED);

    // FindWeaponFireType: strcmp; USE -> 5, unknown -> 1
    // (csinc w0,w8,wzr,eq, TERAMATI 0x561644).
    CHECK(CWeaponInfo::FindWeaponFireType("MELEE") ==
          FIRETYPE_MELEE);
    CHECK(CWeaponInfo::FindWeaponFireType("INSTANT_HIT") ==
          FIRETYPE_INSTANT_HIT);
    CHECK(CWeaponInfo::FindWeaponFireType("PROJECTILE") ==
          FIRETYPE_PROJECTILE);
    CHECK(CWeaponInfo::FindWeaponFireType("AREA_EFFECT") ==
          FIRETYPE_AREA_EFFECT);
    CHECK(CWeaponInfo::FindWeaponFireType("CAMERA") ==
          FIRETYPE_CAMERA);
    CHECK(CWeaponInfo::FindWeaponFireType("USE") ==
          FIRETYPE_USE);
    CHECK(CWeaponInfo::FindWeaponFireType("instant_hit") ==
          FIRETYPE_INSTANT_HIT);
    CHECK(CWeaponInfo::FindWeaponFireType("NOPE") ==
          FIRETYPE_INSTANT_HIT);

    // GetWeaponInfo blocks + quirks.
    CHECK(CWeaponInfo::GetWeaponInfo(WEAPONTYPE_PISTOL,
                                     WEAPONSKILL_POOR) ==
          &aWeaponInfo[47]);
    CHECK(CWeaponInfo::GetWeaponInfo(WEAPONTYPE_PISTOL,
                                     WEAPONSKILL_STD) ==
          &aWeaponInfo[22]);
    CHECK(CWeaponInfo::GetWeaponInfo(WEAPONTYPE_PISTOL,
                                     WEAPONSKILL_PRO) ==
          &aWeaponInfo[58]);
    CHECK(CWeaponInfo::GetWeaponInfo(WEAPONTYPE_PISTOL,
                                     WEAPONSKILL_SPECIAL) ==
          &aWeaponInfo[69]);
    CHECK(CWeaponInfo::GetWeaponInfo(WEAPONTYPE_TEC9,
                                     WEAPONSKILL_SPECIAL) ==
          &aWeaponInfo[79]);
    CHECK(CWeaponInfo::GetWeaponInfo(WEAPONTYPE_UNARMED,
                                     WEAPONSKILL_STD) ==
          &aWeaponInfo[0]);
    CHECK(CWeaponInfo::GetWeaponInfo(WEAPONTYPE_PISTOL, 4) ==
          &aWeaponInfo[47]);
    CHECK(CWeaponInfo::GetWeaponInfo(WEAPONTYPE_PISTOL, -1) ==
          &aWeaponInfo[47]);
    // Index truncated to int16.
    CHECK(CWeaponInfo::GetWeaponInfo(
              static_cast<eWeaponType>(65536 + 5),
              WEAPONSKILL_STD) == &aWeaponInfo[5]);

    // GetSkillStatIndex incl. TEC9 -> 75 quirk.
    CHECK(CWeaponInfo::GetSkillStatIndex(
              WEAPONTYPE_FREEFALL_BOMB) == -1);
    CHECK(CWeaponInfo::GetSkillStatIndex(WEAPONTYPE_PISTOL) ==
          69);
    CHECK(CWeaponInfo::GetSkillStatIndex(WEAPONTYPE_M4) == 78);
    CHECK(CWeaponInfo::GetSkillStatIndex(WEAPONTYPE_TEC9) == 75);
    CHECK(CWeaponInfo::GetSkillStatIndex(
              WEAPONTYPE_COUNTRYRIFLE) == -1);

    // GetTargetHeadRange.
    CWeaponInfo info = {};
    info.m_fWeaponRange = 50.0f;
    info.m_SkillLevel = WEAPONSKILL_STD;
    CHECK_F(info.GetTargetHeadRange(), 6.0f);
    info.m_SkillLevel = WEAPONSKILL_POOR;
    CHECK_F(info.GetTargetHeadRange(), 4.0f);
    info.m_SkillLevel = WEAPONSKILL_SPECIAL;
    CHECK_F(info.GetTargetHeadRange(), 10.0f);

    // GetWeaponReloadTime flag paths.
    info.m_nFlags = 0x1000 | 0x800;
    CHECK(info.GetWeaponReloadTime() == 2000);
    info.m_nFlags = 0x1000;
    CHECK(info.GetWeaponReloadTime() == 1000);
    info.m_nFlags = 0x8000;
    CHECK(info.GetWeaponReloadTime() == 1000);
    info.m_nFlags = 0x1000 | 0x8000;
    CHECK(info.GetWeaponReloadTime() == 1000);
    // Sample order A, crouched A, B, crouched B; only the
    // last is capped.
    info.m_nFlags = 0;
    info.m_nAimOffsetIndex = 3;
    tAnimAimOffsets& off = CWeaponInfo::ms_aWeaponAimOffsets[3];
    off = {0, 0, 0, 0, 350, 0, 0, 0};
    CHECK(info.GetWeaponReloadTime() == 450);
    off = {0, 0, 0, 0, 100, 0, 400, 0};
    CHECK(info.GetWeaponReloadTime() == 500);
    off = {0, 0, 0, 0, 100, 301, 100, 0};
    CHECK(info.GetWeaponReloadTime() == 401);
    off = {0, 0, 0, 0, 100, 100, 100, 50};
    CHECK(info.GetWeaponReloadTime() == 150);
    off = {0, 0, 0, 0, 100, 100, 100, 500};
    CHECK(info.GetWeaponReloadTime() == 400);

    CWeaponInfo::Shutdown(); // no-op, must not crash

    // Initialise + LoadWeaponData over a fake WEAPON.DAT.
    g_animNames.assign(32, "ANIM_OTHER");
    g_animNames[11] = "ANIM_PISTOL";
    g_animNames[12] = "ANIM_KNIFE";
    g_numAnimAssocDefinitions = 32;
    std::memset(g_modelBuf, 0, sizeof(g_modelBuf));
    g_modelInfoPtrs[346] = g_modelBuf;
    g_modelInfoPtrs[335] = g_modelBuf;
    SetLines({
        "# comment",
        "",
        "% ANIM_PISTOL 0.1 0.2 0.3 0.4 10 20 30 40",
        "$ PISTOL INSTANT_HIT 30 35 346 -1 2 ANIM_PISTOL "
        "17 25 0.25 0.0 0.07 1 0 1.0 1.0 0 30 10 0 30 10 5 "
        "1a 0 0 0 0",
        "\xA3 KNIFE MELEE 1.6 1.6 335 -1 1 KNIFE_COMBO 3 "
        "200 ANIM_KNIFE",
        "ENDWEAPONDATA",
        "$ PISTOL INSTANT_HIT 99 99 346 -1 2 ANIM_PISTOL "
        "1 1 0 0 0 1 0 1 1 0 30 10 0 30 10 5 0 0 0 0 0",
    });
    g_closeCalls = 0;
    CWeaponInfo::Initialise();
    CHECK(std::strcmp(g_openedName, "DATA\\WEAPON.DAT|rb") ==
          0);
    CHECK(g_closeCalls == 1 && g_closedFile == 1);

    const tAnimAimOffsets& aim =
        CWeaponInfo::ms_aWeaponAimOffsets[0];
    CHECK_F(aim.fAimFromX, 0.1f);
    CHECK_F(aim.fAimFromZ, 0.2f);
    CHECK_F(aim.fDuckAimX, 0.3f);
    CHECK_F(aim.fDuckAimZ, 0.4f);
    CHECK(aim.nReloadSampleA == 10 && aim.nReloadSampleB == 20);
    CHECK(aim.nReloadSampleCrouchedA == 30);
    CHECK(aim.nReloadSampleCrouchedB == 40);

    const CWeaponInfo& pistol = aWeaponInfo[22];
    CHECK(pistol.m_eFireType == FIRETYPE_INSTANT_HIT);
    CHECK_F(pistol.m_fTargetRange, 30.0f); // not the 99 line
    CHECK_F(pistol.m_fWeaponRange, 35.0f);
    CHECK(pistol.m_modelId == 346 && pistol.m_modelId2 == -1);
    CHECK(pistol.m_nWeaponSlot == 2);
    CHECK(pistol.m_nFlags == 0x1a);
    CHECK(static_cast<int32>(pistol.m_animGroup) == 11);
    CHECK(pistol.m_nAmmo == 17 && pistol.m_nDamage == 25);
    CHECK_F(pistol.m_vecFireOffset.x, 0.25f);
    CHECK_F(pistol.m_vecFireOffset.z, 0.07f);
    CHECK(pistol.m_SkillLevel == WEAPONSKILL_STD);
    CHECK_F(pistol.m_animLoopStart, 0.0f);
    CHECK_F(pistol.m_animLoopEnd, 0.994f); // snapped
    CHECK_F(pistol.m_animFireTime, 10.0f / 30.0f);
    CHECK_F(pistol.m_anim2LoopEnd, 0.994f);
    CHECK_F(pistol.m_animBreakoutTime, 5.0f / 30.0f);
    CHECK(pistol.m_nAimOffsetIndex == 0);
    CHECK(ModelWeaponType() == WEAPONTYPE_KNIFE); // last store

    const CWeaponInfo& knife = aWeaponInfo[4];
    CHECK(knife.m_eFireType == FIRETYPE_MELEE);
    CHECK_F(knife.m_fTargetRange, 1.6f);
    CHECK(knife.m_modelId == 335 && knife.m_nWeaponSlot == 1);
    CHECK(knife.m_nFlags == 0x200);
    CHECK(static_cast<int32>(knife.m_animGroup) == 12);
    CHECK(knife.m_defaultCombo == 9);
    CHECK(knife.m_nCombosAvailable == 3);
    CHECK(std::strcmp(g_lastCombo, "KNIFE_COMBO") == 0);
    // Untouched-by-melee fields keep Initialise defaults.
    CHECK(knife.m_nAmmo == 0);
    CHECK(knife.m_SkillLevel == WEAPONSKILL_STD);

    const CWeaponInfo& unarmed = aWeaponInfo[0];
    CHECK(unarmed.m_modelId == -1 && unarmed.m_modelId2 == -1);
    CHECK(unarmed.m_nWeaponSlot == -1);
    CHECK_F(unarmed.m_fAccuracy, 1.0f);
    CHECK_F(unarmed.m_fMoveSpeed, 1.0f);
    CHECK(unarmed.m_defaultCombo == 4);
    CHECK(unarmed.m_nCombosAvailable == 1);

    // Skill blocks, non-skill forcing, stale-index quirk,
    // and the model-store conditions.
    std::memset(g_modelBuf, 0, sizeof(g_modelBuf));
    SetLines({
        "$ PISTOL INSTANT_HIT 10 10 346 -1 2 null "
        "1 1 0 0 0 0 0 1 1 0 30 10 0 30 10 5 0 0 0 0 0",
        "$ PISTOL INSTANT_HIT 20 20 346 -1 2 null "
        "1 1 0 0 0 2 0 1 1 0 30 10 0 30 10 5 0 0 0 0 0",
        "$ PISTOL INSTANT_HIT 30 30 346 -1 2 null "
        "1 1 0 0 0 3 0 1 1 0 30 10 0 30 10 5 0 0 0 0 0",
        // Non-skill weapon: skill field 2 forced to STD.
        "$ KNIFE MELEE 40 40 335 -1 1 null "
        "1 1 0 0 0 2 0 1 1 0 30 10 0 30 10 5 0 0 0 0 0",
        // Skill > 3: previous index (4) reused.
        "$ M4 INSTANT_HIT 50 50 346 -1 5 null "
        "1 1 0 0 0 9 0 1 1 0 30 10 0 30 10 5 0 0 0 0 0",
        // DETONATOR: no model store.
        "$ DETONATOR USE 60 60 346 -1 12 null "
        "1 1 0 0 0 1 0 1 1 0 30 10 0 30 10 5 0 0 0 0 0",
    });
    CWeaponInfo::Initialise();
    CHECK_F(aWeaponInfo[47].m_fTargetRange, 10.0f);
    CHECK(aWeaponInfo[47].m_SkillLevel == WEAPONSKILL_POOR);
    CHECK_F(aWeaponInfo[58].m_fTargetRange, 20.0f);
    CHECK(aWeaponInfo[58].m_SkillLevel == WEAPONSKILL_PRO);
    CHECK_F(aWeaponInfo[69].m_fTargetRange, 30.0f);
    CHECK(aWeaponInfo[69].m_SkillLevel ==
          WEAPONSKILL_SPECIAL);
    CHECK_F(aWeaponInfo[4].m_fTargetRange, 50.0f); // overwritten
    CHECK(aWeaponInfo[4].m_SkillLevel ==
          static_cast<eWeaponSkill>(9));
    CHECK(aWeaponInfo[40].m_eFireType ==
          FIRETYPE_USE); // USE via data
    // Only the forced-STD KNIFE line stored; skill 0/2/3/9
    // and DETONATOR lines did not.
    CHECK(ModelWeaponType() == WEAPONTYPE_KNIFE);

    // '%' with unknown group stores at count-11 anyway.
    g_numAnimAssocDefinitions = 12;
    SetLines({"% ANIM_UNKNOWN 1 2 3 4 5 6 7 8"});
    CWeaponInfo::Initialise();
    CHECK_F(CWeaponInfo::ms_aWeaponAimOffsets[1].fAimFromX,
            1.0f);
    CHECK(CWeaponInfo::ms_aWeaponAimOffsets[1]
              .nReloadSampleCrouchedB == 8);
    g_numAnimAssocDefinitions = 32;

    // Open failure: LoadLine(0) -> null, CloseFile(0) still
    // called; defaults remain.
    SetLines({});
    g_openFails = true;
    g_closeCalls = 0;
    CWeaponInfo::Initialise();
    CHECK(g_closeCalls == 1 && g_closedFile == 0);
    CHECK(aWeaponInfo[22].m_modelId == -1);

    if (failures == 0)
        std::printf("all weapon_info tests passed\n");
    return failures ? 1 : 0;
}
