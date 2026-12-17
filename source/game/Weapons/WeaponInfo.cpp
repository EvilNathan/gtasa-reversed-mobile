// CWeaponInfo reimplementation from the arm64 disassembly of
// the locked target build. Status: reversed, NOT verified on
// device. Claims TERAMATI unless marked INFERENSI / BELUM
// TERBUKTI. Externals already reversed elsewhere but whose
// headers cannot be included here (Animation/AnimManager.h,
// ModelInfo/ModelInfo.h, Task/TaskAttack.h pull in conflicting
// stand-ins) are asm-label declarations carrying the original
// mangled name.

#include "WeaponInfo.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <strings.h>

#include "../Core/FileLoader.h" // CFileLoader::LoadLine
#include "../Core/FileMgr.h"    // CFileMgr::OpenFile/CloseFile

#define EXT(ret, name, mangled, args) \
    extern ret name args __asm__(mangled)

EXT(const char*, ext_GetAnimGroupName,
    "_ZN12CAnimManager16GetAnimGroupNameE12AssocGroupId",
    (AssocGroupId)); // 0x466AF0
extern int32 ext_ms_numAnimAssocDefinitions
    __asm__("_ZN12CAnimManager26ms_numAnimAssocDefinitionsE");
// DWARF return type eMeleeCombo (Task/TaskAttack.h); int32 here
// is the same ABI (INFERENSI).
EXT(int32, ext_GetComboType, "_ZN16CTaskSimpleFight12GetComboTypeEPc",
    (char*)); // 0x5DCDD4
// DWARF type CBaseModelInfo*[20000] (ModelInfo/ModelInfo.h);
// only the int32 at +0x50 of the pointed-to object is written.
extern void* ext_ms_modelInfoPtrs[]
    __asm__("_ZN10CModelInfo16ms_modelInfoPtrsE");

CWeaponInfo aWeaponInfo[80];
tAnimAimOffsets CWeaponInfo::ms_aWeaponAimOffsets[21];

const char* CWeaponInfo::ms_aWeaponNames[49] = {
    "UNARMED",       "BRASSKNUCKLE", "GOLFCLUB",   "NIGHTSTICK",
    "KNIFE",         "BASEBALLBAT",  "SHOVEL",     "POOLCUE",
    "KATANA",        "CHAINSAW",     "DILDO1",     "DILDO2",
    "VIBE1",         "VIBE2",        "FLOWERS",    "CANE",
    "GRENADE",       "TEARGAS",      "MOLOTOV",    "ROCKET",
    "ROCKET_HS",     "FREEFALL_BOMB", "PISTOL",    "PISTOL_SILENCED",
    "DESERT_EAGLE",  "SHOTGUN",      "SAWNOFF",    "SPAS12",
    "MICRO_UZI",     "MP5",          "AK47",       "M4",
    "TEC9",          "COUNTRYRIFLE", "SNIPERRIFLE", "RLAUNCHER",
    "RLAUNCHER_HS",  "FTHROWER",     "MINIGUN",    "SATCHEL_CHARGE",
    "DETONATOR",     "SPRAYCAN",     "EXTINGUISHER", "CAMERA",
    "NIGHTVISION",   "INFRARED",     "PARACHUTE",  "",
    "ARMOUR",
};

// 0x560E20. Defaults for all 80 slots (TERAMATI), then the aim
// offsets are zeroed and LoadWeaponData is tail-called.
void CWeaponInfo::Initialise() {
    for (int32 i = 0; i < 80; i++) {
        CWeaponInfo& info = aWeaponInfo[i];
        info.m_eFireType = FIRETYPE_MELEE;
        info.m_fTargetRange = 0.0f;
        info.m_fWeaponRange = 0.0f;
        info.m_modelId = -1;
        info.m_modelId2 = -1;
        info.m_nWeaponSlot = -1;
        info.m_nFlags = 0;
        info.m_animGroup = static_cast<AssocGroupId>(0);
        info.m_nAmmo = 0;
        info.m_nDamage = 0;
        info.m_vecFireOffset = CVector(0.0f, 0.0f, 0.0f);
        info.m_SkillLevel = WEAPONSKILL_STD;
        info.m_nReqStatLevel = 0;
        info.m_fAccuracy = 1.0f;
        info.m_fMoveSpeed = 1.0f;
        info.m_animLoopStart = 0.0f;
        info.m_animLoopEnd = 0.0f;
        info.m_animFireTime = 0.0f;
        info.m_anim2LoopStart = 0.0f;
        info.m_anim2LoopEnd = 0.0f;
        info.m_anim2FireTime = 0.0f;
        info.m_animBreakoutTime = 0.0f;
        info.m_fSpeed = 0.0f;
        info.m_fRadius = 0.0f;
        info.m_fLifeSpan = 0.0f;
        info.m_fSpread = 0.0f;
        info.m_nAimOffsetIndex = 0;
        info.m_defaultCombo = 4;
        info.m_nCombosAvailable = 1;
    }
    std::memset(ms_aWeaponAimOffsets, 0,
                sizeof(ms_aWeaponAimOffsets));
    LoadWeaponData();
}

// 0x709BA4: a bare ret (TERAMATI).
void CWeaponInfo::Shutdown() {}

// 0x709C24.
eWeaponType CWeaponInfo::FindWeaponType(const char* name) {
    for (int32 i = 0; i <= 48; i++) {
        if (strcasecmp(name, ms_aWeaponNames[i]) == 0)
            return static_cast<eWeaponType>(i);
    }
    return WEAPONTYPE_UNARMED;
}

// 0x5615BC. "USE" returns 5 (FIRETYPE_USE); an unknown name
// returns 1 (FIRETYPE_INSTANT_HIT), not 0: csinc w0, #5, wzr,
// eq yields 5 on match and 0 + 1 otherwise (TERAMATI
// 0x561640).
eFireType CWeaponInfo::FindWeaponFireType(const char* name) {
    if (std::strcmp(name, "MELEE") == 0)
        return FIRETYPE_MELEE;
    if (std::strcmp(name, "INSTANT_HIT") == 0)
        return FIRETYPE_INSTANT_HIT;
    if (std::strcmp(name, "PROJECTILE") == 0)
        return FIRETYPE_PROJECTILE;
    if (std::strcmp(name, "AREA_EFFECT") == 0)
        return FIRETYPE_AREA_EFFECT;
    if (std::strcmp(name, "CAMERA") == 0)
        return FIRETYPE_CAMERA;
    if (std::strcmp(name, "USE") == 0)
        return FIRETYPE_USE;
    return FIRETYPE_INSTANT_HIT;
}

// 0x709BA8.
CWeaponInfo* CWeaponInfo::GetWeaponInfo(eWeaponType type,
                                        int8 skill) {
    int32 index;
    switch (static_cast<uint8>(skill)) {
    case WEAPONSKILL_POOR: index = type + 25; break;
    case WEAPONSKILL_STD: index = type; break;
    case WEAPONSKILL_PRO: index = type + 36; break;
    case WEAPONSKILL_SPECIAL: index = type + 47; break;
    default: index = 47; break;
    }
    return &aWeaponInfo[static_cast<int16>(index)];
}

// 0x709BFC. Quirk: type 32 (TEC9) returns 75, the same index
// as type 28 (TERAMATI csel).
int32 CWeaponInfo::GetSkillStatIndex(eWeaponType type) {
    if (static_cast<uint32>(type - WEAPONTYPE_PISTOL) > 10)
        return -1;
    return type > WEAPONTYPE_M4 ? 75 : type + 47;
}

// 0x709C78.
float CWeaponInfo::GetTargetHeadRange() {
    return m_fWeaponRange * 0.04f *
           static_cast<float>(m_SkillLevel + 2);
}

// 0x709C9C. The sample order (A, crouched A, B, crouched B)
// and the first-over-400 early return are TERAMATI; only the
// last sample is capped at 400.
int32 CWeaponInfo::GetWeaponReloadTime() {
    if (m_nFlags & 0x1000)
        return (m_nFlags & 0x800) ? 2000 : 1000;
    if (m_nFlags & 0x8000)
        return 1000;
    const tAnimAimOffsets& offsets =
        ms_aWeaponAimOffsets[m_nAimOffsetIndex];
    int32 time = offsets.nReloadSampleA + 100;
    if (static_cast<uint32>(time) > 400)
        return time;
    time = offsets.nReloadSampleCrouchedA + 100;
    if (static_cast<uint32>(time) > 400)
        return time;
    time = offsets.nReloadSampleB + 100;
    if (static_cast<uint32>(time) > 400)
        return time;
    time = offsets.nReloadSampleCrouchedB + 100;
    return static_cast<uint32>(time) > 400 ? 400 : time;
}

namespace {

// Anim-group search shared by the three LoadWeaponData
// sections (TERAMATI, three inlined copies): linear strcmp
// over GetAnimGroupName(0..count-1), count re-read each step.
// On failure `index` is 0 when count < 1, else count.
bool FindAnimGroup(const char* name, int32& index) {
    if (ext_ms_numAnimAssocDefinitions < 1) {
        index = 0;
        return false;
    }
    index = 0;
    for (;;) {
        if (std::strcmp(name, ext_GetAnimGroupName(
                                  static_cast<AssocGroupId>(
                                      index))) == 0)
            return true;
        index++;
        if (index >= ext_ms_numAnimAssocDefinitions)
            return false;
    }
}

} // namespace

// 0x560EA8. Parses DATA\WEAPON.DAT line by line. Section
// markers (TERAMATI): '%' aim offsets, '$' skill weapon,
// 0xA3 melee weapon; anything else ends the load only when
// its first token is ENDWEAPONDATA (13-char strncmp).
// sscanf results are never checked, and the destination
// locals persist across lines, so a short line reuses the
// previous line's values (TERAMATI; their initial values are
// uninitialised stack in the original, zero here — BELUM
// TERBUKTI). Buffer sizes are likewise BELUM TERBUKTI.
void CWeaponInfo::LoadWeaponData() {
    unsigned long long file =
        CFileMgr::OpenFile("DATA\\WEAPON.DAT", "rb");
    char* line = CFileLoader::LoadLine(file);

    char section[32];
    char weaponName[32];
    char fireTypeName[32];
    char comboName[32];
    char animName[32];
    float fTargetRange = 0.0f, fWeaponRange = 0.0f;
    int32 modelId = 0, modelId2 = 0, slot = 0;
    int32 ammo = 0, damage = 0, combosAvailable = 0;
    float fireOffset[3] = {0.0f, 0.0f, 0.0f};
    int32 skill = 0, reqStatLevel = 0;
    float accuracy = 0.0f, moveSpeed = 0.0f;
    int32 animFrames[4] = {0, 0, 0, 0};
    int32 anim2LoopEndFrames = 0, anim2FireFrames = 0;
    int32 animBreakoutFrames = 0, flags = 0;
    float speed = 0.0f, radius = 0.0f;
    float lifeSpan = 0.0f, spread = 0.0f;
    int32 sampleA = 0, sampleB = 0;
    int32 sampleCrouchedA = 0, sampleCrouchedB = 0;
    // aWeaponInfo index of the last '$' line; a '$' line with
    // skill > 3 reuses it (stale register in the original,
    // initial value BELUM TERBUKTI).
    int32 index = 0;

    while (line != nullptr) {
        const int32 savedIndex = index;
        if (line[0] != '#' && line[0] != '\0') {
            weaponName[0] = '\0';
            fireTypeName[0] = '\0';
            comboName[0] = '\0';
            animName[0] = '\0';
            if (line[0] == '%') {
                // Aim offsets; the float locals are shared
                // with the other sections (TERAMATI).
                std::sscanf(line, "%s %s %f %f %f %f %d %d %d %d",
                            section, animName, &fireOffset[0],
                            &fireOffset[2], &fTargetRange,
                            &fWeaponRange, &sampleA, &sampleB,
                            &sampleCrouchedA, &sampleCrouchedB);
                int32 group;
                FindAnimGroup(animName, group);
                // Stored even when the group was not found
                // (index count-11, or -11 when count < 1).
                tAnimAimOffsets& offsets =
                    ms_aWeaponAimOffsets[group - 11];
                offsets.fAimFromX = fireOffset[0];
                offsets.fAimFromZ = fireOffset[2];
                offsets.fDuckAimX = fTargetRange;
                offsets.fDuckAimZ = fWeaponRange;
                offsets.nReloadSampleA =
                    static_cast<uint16>(sampleA);
                offsets.nReloadSampleB =
                    static_cast<uint16>(sampleB);
                offsets.nReloadSampleCrouchedA =
                    static_cast<uint16>(sampleCrouchedA);
                offsets.nReloadSampleCrouchedB =
                    static_cast<uint16>(sampleCrouchedB);
                index = savedIndex;
            } else if (line[0] == '$') {
                speed = radius = lifeSpan = spread = 0.0f;
                std::sscanf(
                    line,
                    "%s %s %s %f %f %d %d %d %s %d %d %f %f %f "
                    "%d %d %f %f %d %d %d %d %d %d %d %x %f %f "
                    "%f %f",
                    section, weaponName, fireTypeName,
                    &fTargetRange, &fWeaponRange, &modelId,
                    &modelId2, &slot, animName, &ammo, &damage,
                    &fireOffset[0], &fireOffset[1],
                    &fireOffset[2], &skill, &reqStatLevel,
                    &accuracy, &moveSpeed, &animFrames[0],
                    &animFrames[1], &animFrames[2],
                    &animFrames[3], &anim2LoopEndFrames,
                    &anim2FireFrames, &animBreakoutFrames,
                    &flags, &speed, &radius, &lifeSpan, &spread);
                const eWeaponType type =
                    FindWeaponType(weaponName);
                int32 skillLevel;
                if (static_cast<uint32>(type - WEAPONTYPE_PISTOL) >
                    10) {
                    skill = WEAPONSKILL_STD;
                    skillLevel = WEAPONSKILL_STD;
                    index = type;
                } else if (static_cast<uint32>(skill) <= 3) {
                    static const int32 kSkillOffset[4] = {25, 0,
                                                          36, 47};
                    skillLevel = skill;
                    index = type + kSkillOffset[skill];
                } else {
                    // Skill out of range: the previous index
                    // is reused (quirk, TERAMATI).
                    skillLevel = skill;
                }
                CWeaponInfo& info =
                    aWeaponInfo[static_cast<int16>(index)];
                info.m_eFireType =
                    FindWeaponFireType(fireTypeName);
                info.m_fTargetRange = fTargetRange;
                info.m_fWeaponRange = fWeaponRange;
                info.m_modelId = modelId;
                info.m_modelId2 = modelId2;
                info.m_nWeaponSlot = slot;
                info.m_nFlags = flags;
                info.m_nAmmo = static_cast<int16>(ammo);
                info.m_nDamage = static_cast<int16>(damage);
                info.m_vecFireOffset = CVector(
                    fireOffset[0], fireOffset[1], fireOffset[2]);
                info.m_SkillLevel =
                    static_cast<eWeaponSkill>(skillLevel);
                info.m_nReqStatLevel = reqStatLevel;
                info.m_fAccuracy = accuracy;
                info.m_fMoveSpeed = moveSpeed;
                const float frameTime = 1.0f / 30.0f;
                info.m_animLoopStart =
                    animFrames[0] * frameTime;
                info.m_animLoopEnd = animFrames[1] * frameTime;
                info.m_animFireTime = animFrames[2] * frameTime;
                info.m_anim2LoopStart =
                    animFrames[3] * frameTime;
                info.m_anim2LoopEnd =
                    anim2LoopEndFrames * frameTime;
                info.m_anim2FireTime =
                    anim2FireFrames * frameTime;
                info.m_animBreakoutTime =
                    animBreakoutFrames * frameTime;
                info.m_fSpeed = speed;
                info.m_fRadius = radius;
                info.m_fLifeSpan = lifeSpan;
                info.m_fSpread = spread;
                if (std::strncmp(animName, "null", 4) != 0) {
                    int32 group;
                    if (FindAnimGroup(animName, group))
                        info.m_animGroup =
                            static_cast<AssocGroupId>(group);
                }
                const int32 animGroup =
                    static_cast<int32>(info.m_animGroup);
                if (static_cast<uint32>(animGroup - 11) <= 20)
                    info.m_nAimOffsetIndex =
                        static_cast<int16>(animGroup - 11);
                // Loop ends are snapped to a 0.02 grid
                // (TERAMATI constants 0.02/0.1/-0.006).
                info.m_animLoopEnd =
                    info.m_animLoopStart +
                    (std::floor((info.m_animLoopEnd -
                                 info.m_animLoopStart) /
                                    0.02f +
                                0.1f) *
                         0.02f -
                     0.006f);
                info.m_anim2LoopEnd =
                    info.m_anim2LoopStart +
                    (std::floor((info.m_anim2LoopEnd -
                                 info.m_anim2LoopStart) /
                                    0.02f +
                                0.1f) *
                         0.02f -
                     0.006f);
                if (skill == WEAPONSKILL_STD &&
                    type != WEAPONTYPE_DETONATOR && modelId >= 1)
                    *reinterpret_cast<int32*>(
                        static_cast<char*>(
                            ext_ms_modelInfoPtrs[modelId]) +
                        0x50) = type;
            } else if (static_cast<uint8>(line[0]) == 0xA3) {
                std::sscanf(line,
                            "%s %s %s %f %f %d %d %d %s %d %x %s",
                            section, weaponName, fireTypeName,
                            &fTargetRange, &fWeaponRange, &modelId,
                            &modelId2, &slot, comboName,
                            &combosAvailable, &flags, animName);
                const eWeaponType type =
                    FindWeaponType(weaponName);
                CWeaponInfo& info = aWeaponInfo[type];
                info.m_eFireType =
                    FindWeaponFireType(fireTypeName);
                info.m_fTargetRange = fTargetRange;
                info.m_fWeaponRange = fWeaponRange;
                info.m_modelId = modelId;
                info.m_modelId2 = modelId2;
                info.m_nWeaponSlot = slot;
                info.m_nCombosAvailable =
                    static_cast<int8>(combosAvailable);
                info.m_defaultCombo = static_cast<int8>(
                    ext_GetComboType(comboName));
                info.m_nFlags = flags;
                if (std::strncmp(animName, "null", 4) != 0) {
                    int32 group;
                    if (FindAnimGroup(animName, group))
                        info.m_animGroup =
                            static_cast<AssocGroupId>(group);
                }
                if (modelId >= 1)
                    *reinterpret_cast<int32*>(
                        static_cast<char*>(
                            ext_ms_modelInfoPtrs[modelId]) +
                        0x50) = type;
                index = savedIndex;
            } else {
                std::sscanf(line, "%s", weaponName);
                if (std::strncmp(weaponName, "ENDWEAPONDATA",
                                 13) == 0)
                    break;
            }
        }
        line = CFileLoader::LoadLine(file);
    }
    CFileMgr::CloseFile(file);
}
