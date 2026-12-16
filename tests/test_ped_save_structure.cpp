// Host tests for CPedSaveStructure (reversed, NOT verified
// on device). Externals already reversed elsewhere
// (CPed/CWeaponInfo/CStreaming/CEntryExitManager) are weak
// stubs so the real definitions win in the full suite;
// IsMissionSave's owning TU is not reversed yet and
// collision_stubs.cpp only carries a weak inert stub for
// it, so this test defines it strong to control it. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs; the
// fake CPed is a raw zeroed buffer (no ctor, vptr never
// asserted or used).
#undef NDEBUG
#include "../source/game/Peds/PedSaveStructure.h"

#include <cmath>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <string>

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { \
    std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); \
    failures++; } } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 1e-5f)

// ---- weak stubs for reversed externals ----
#define WSTUB(ret, name, mangled, args) \
    extern "C" __attribute__((weak)) ret name args __asm__(mangled); \
    extern "C" __attribute__((weak)) ret name args

static std::string g_log;
static int g_createdBy = -1;
WSTUB(void, stub_SetCharCreatedBy,
      "_ZN4CPed16SetCharCreatedByEh", (void*, uint8 v)) {
    g_createdBy = v;
    g_log += "createdBy;";
}
static int g_currentWeapon = -999;
WSTUB(void, stub_SetCurrentWeapon,
      "_ZN4CPed16SetCurrentWeaponEi", (void*, int v)) {
    g_currentWeapon = v;
    g_log += "setCurrent;";
}
struct GiveCall { int type; uint32 ammo; bool flag; };
static GiveCall g_give[13];
static int g_giveCalls = 0;
WSTUB(int32, stub_GiveWeapon, "_ZN4CPed10GiveWeaponE11eWeaponTypejb",
      (void*, int type, uint32 ammo, bool flag)) {
    g_give[g_giveCalls++] = {type, ammo, flag};
    g_log += "give;";
    return 7; // ignored by Extract (quirk)
}
static uint8 g_weaponInfo[0x70];
static int g_infoCalls = 0;
static int g_infoSkill = -1;
static int32 g_modelId = -1, g_modelId2 = -1;
WSTUB(void*, stub_GetWeaponInfo,
      "_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea",
      (int, int8 skill)) {
    g_infoCalls++;
    g_infoSkill = skill;
    g_log += "info;";
    std::memcpy(g_weaponInfo + 0xC, &g_modelId, 4);
    std::memcpy(g_weaponInfo + 0x10, &g_modelId2, 4);
    return g_weaponInfo;
}
static int g_requested[8], g_requestFlags[8], g_requestCalls = 0;
WSTUB(void, stub_RequestModel, "_ZN10CStreaming12RequestModelEii",
      (int model, int flags)) {
    g_requested[g_requestCalls] = model;
    g_requestFlags[g_requestCalls++] = flags;
    g_log += "request;";
}
static int g_loadCalls = 0;
static bool g_loadArg = true;
WSTUB(void, stub_LoadAll,
      "_ZN10CStreaming22LoadAllRequestedModelsEb", (bool v)) {
    g_loadCalls++;
    g_loadArg = v;
    g_log += "load;";
}
extern "C" __attribute__((weak)) void* stub_pool
    __asm__("_ZN17CEntryExitManager17mp_poolEntryExitsE");
__attribute__((weak)) void* stub_pool = nullptr;

// Strong: owning TU not reversed yet (see header note).
uint8 stub_IsMissionSave __asm__("IsMissionSave") = 0;

// ---- fixtures ----
alignas(16) static uint8 g_pedBuf[0x988];
static CPed* ped() { return reinterpret_cast<CPed*>(g_pedBuf); }
alignas(16) static uint8 g_poolObjects[0x40 * 8];
static int8 g_poolFlagsBuf[16];
static void* g_pool[2]; // m_pObjects, m_aFlags

static void resetPed() {
    std::memset(g_pedBuf, 0, sizeof(g_pedBuf));
    std::memset(g_poolObjects, 0, sizeof(g_poolObjects));
    std::memset(g_poolFlagsBuf, 0, sizeof(g_poolFlagsBuf));
    g_pool[0] = g_poolObjects;
    g_pool[1] = g_poolFlagsBuf + 4; // headroom for index < -1
    stub_pool = g_pool;
    g_log.clear();
    g_createdBy = -1;
    g_currentWeapon = -999;
    g_giveCalls = g_infoCalls = g_requestCalls = g_loadCalls = 0;
    stub_IsMissionSave = 0;
}

static void* entryExit(int i) { return g_poolObjects + i * 0x40; }
static void setAreaCode(void* ee, uint8 v) {
    static_cast<uint8*>(ee)[0x32] = v;
}
static void setLink(void* ee, void* link) {
    std::memcpy(static_cast<uint8*>(ee) + 0x38, &link, sizeof(link));
}

int main() {
    // ---- Construct, simple transform, no entry exit ----
    resetPed();
    ped()->m_transform.m_translate = CVector(1.0f, 2.0f, 3.0f);
    ped()->m_transform.m_heading = 0.25f;
    ped()->m_nHealth = 87.5f;
    ped()->m_nArmour = 40.0f;
    ped()->CharCreatedBy = 2;
    ped()->m_nCurrentWeapon = 4;
    ped()->m_areaCode = 9;
    ped()->m_nExtraMeleeCombo = 3;
    ped()->m_nExtraMeleeComboFlags = 5;
    ped()->m_nPedFlags.bIsStanding = true;
    ped()->m_nPedFlags.bUsingMobilePhone = true;
    // Weapon slot 2 with raw padding/pointer bytes.
    uint8 weaponRaw[0x20];
    for (int i = 0; i < 0x20; i++)
        weaponRaw[i] = static_cast<uint8>(0xA0 + i);
    int32 type = 22, clip = 12, total = 100;
    std::memcpy(weaponRaw + 0x0, &type, 4);
    std::memcpy(weaponRaw + 0x8, &clip, 4);
    std::memcpy(weaponRaw + 0xC, &total, 4);
    std::memcpy(&ped()->m_WeaponSlots[2], weaponRaw, 0x20);

    CPedSaveStructure save;
    std::memset(static_cast<void*>(&save), 0x5A, sizeof(save)); // sentinel garbage
    save.Construct(ped());
    CHECK_F(save.m_vecPos.x, 1.0f);
    CHECK_F(save.m_vecPos.y, 2.0f);
    CHECK_F(save.m_vecPos.z, 3.0f);
    CHECK_F(save.m_fHeading, 0.25f);
    CHECK_F(save.m_fHealth, 87.5f);
    CHECK_F(save.m_fArmour, 40.0f);
    CHECK(save.m_nCharCreatedBy == 2);
    CHECK(save.m_nCurrentWeapon == 4);
    CHECK(save.m_nAreaCode == 9);
    CHECK(save.m_nExtraMeleeCombo == 3);
    CHECK(save.m_nExtraMeleeComboFlags == 5);
    CHECK(save.m_nLastEntryExitIndex == -1);
    CHECK(save.m_nPedFlags.bIsStanding);
    CHECK(save.m_nPedFlags.bUsingMobilePhone); // copied as-is
    // Raw 0x1C weapon copy: padding + low half of fx ptr.
    CHECK(std::memcmp(&save.m_aWeapons[2], weaponRaw, 0x1C) == 0);
    CHECK(save.m_aWeapons[2].m_nField18 ==
          static_cast<uint32>(weaponRaw[0x18] |
                              (weaponRaw[0x19] << 8) |
                              (weaponRaw[0x1A] << 16) |
                              (weaponRaw[0x1B] << 24)));
    // Untouched bytes keep the sentinel (quirk).
    CHECK(save.m_pad187 == 0x5A);
    CHECK(save.m_pad18E[0] == 0x5A && save.m_pad18E[1] == 0x5A);
    CHECK(save.m_nField1A0 == 0x5A5A5A5A);

    // ---- Construct, matrix heading/pos ----
    resetPed();
    alignas(16) static float matBuf[0x50 / 4] = {};
    matBuf[0x30 / 4] = 10.0f; // tx
    matBuf[0x34 / 4] = 20.0f; // ty
    matBuf[0x38 / 4] = 30.0f; // tz
    matBuf[0x10 / 4] = -1.0f; // xy; atan2f(1, 0) = pi/2
    matBuf[0x14 / 4] = 0.0f;  // yy
    ped()->m_pMat = reinterpret_cast<CMatrix*>(matBuf);
    ped()->m_transform.m_translate = CVector(1.0f, 2.0f, 3.0f);
    ped()->m_transform.m_heading = 0.25f;
    save.Construct(ped());
    CHECK_F(save.m_vecPos.x, 10.0f);
    CHECK_F(save.m_vecPos.z, 30.0f);
    CHECK_F(save.m_fHeading, atan2f(1.0f, 0.0f));

    // ---- Construct, entry-exit gating ----
    resetPed();
    ped()->m_pLastEntryExit =
        reinterpret_cast<CEntryExit*>(entryExit(3));
    setAreaCode(entryExit(3), 0);
    save.Construct(ped());
    CHECK(save.m_nLastEntryExitIndex == -1); // outdoors: dropped
    setAreaCode(entryExit(3), 5);
    save.Construct(ped());
    CHECK(save.m_nLastEntryExitIndex == 3);
    // Gate reads the link's area code, index stays its own.
    setLink(entryExit(3), entryExit(5));
    setAreaCode(entryExit(5), 0);
    save.Construct(ped());
    CHECK(save.m_nLastEntryExitIndex == -1);
    setAreaCode(entryExit(3), 0);
    setAreaCode(entryExit(5), 7);
    save.Construct(ped());
    CHECK(save.m_nLastEntryExitIndex == 3);

    // ---- Extract, mission save, weapons, entry exit ----
    resetPed();
    std::memset(static_cast<void*>(&save), 0, sizeof(save));
    save.m_vecPos = CVector(4.0f, 5.0f, 6.0f);
    save.m_fHeading = 1.5f;
    save.m_fHealth = 66.0f;
    save.m_fArmour = 11.0f;
    save.m_nCharCreatedBy = 1;
    save.m_nCurrentWeapon = -2; // sign-extended to int
    save.m_nAreaCode = 8;
    save.m_nExtraMeleeCombo = 2;
    save.m_nExtraMeleeComboFlags = 6;
    save.m_nPedFlags.bIsDucking = true;
    save.m_nPedFlags.bUsingMobilePhone = true;
    save.m_aWeapons[0].m_eWeaponType = WEAPONTYPE_UNARMED;
    save.m_aWeapons[0].m_nAmmoInClip = 99; // must not be written
    save.m_aWeapons[4].m_eWeaponType = WEAPONTYPE_PISTOL;
    save.m_aWeapons[4].m_nAmmoInClip = 7;
    save.m_aWeapons[4].m_nAmmoTotal = 50;
    save.m_nLastEntryExitIndex = 2;
    g_modelId = 346;
    g_modelId2 = -1; // second model skipped, info still asked
    ped()->m_WeaponSlots[0].m_nAmmoInClip = 3;
    ped()->m_nPedFlags.bIsStanding = true;
    stub_IsMissionSave = 1;
    save.Extract(ped());
    CHECK_F(ped()->m_transform.m_translate.x, 4.0f);
    CHECK_F(ped()->m_transform.m_translate.z, 6.0f);
    CHECK_F(ped()->m_fCurrentHeading, 1.5f);
    CHECK_F(ped()->m_fDesiredHeading, 1.5f);
    CHECK_F(ped()->m_nHealth, 66.0f);
    CHECK_F(ped()->m_nArmour, 11.0f);
    CHECK(ped()->m_nCurrentWeapon == -2);
    CHECK(g_createdBy == 1);
    CHECK(ped()->m_nExtraMeleeCombo == 2);
    CHECK(ped()->m_nExtraMeleeComboFlags == 6);
    CHECK(ped()->m_nPedFlags.bIsDucking);       // mission copy
    CHECK(!ped()->m_nPedFlags.bIsStanding);     // overwritten
    CHECK(!ped()->m_nPedFlags.bUsingMobilePhone); // cleared
    CHECK(g_infoCalls == 2); // one per model id (quirk)
    CHECK(g_infoSkill == 1);
    CHECK(g_requestCalls == 1 && g_requested[0] == 346);
    CHECK(g_requestFlags[0] == 8);
    CHECK(g_loadCalls == 1 && !g_loadArg);
    CHECK(g_giveCalls == 1 && g_give[0].type == 22);
    CHECK(g_give[0].ammo == 50 && !g_give[0].flag);
    CHECK(ped()->m_WeaponSlots[4].m_nAmmoInClip == 7);
    CHECK(ped()->m_WeaponSlots[0].m_nAmmoInClip == 3);
    CHECK(g_currentWeapon == -2);
    CHECK(ped()->m_areaCode == 8);
    CHECK(ped()->m_pLastEntryExit ==
          reinterpret_cast<CEntryExit*>(entryExit(2)));
    CHECK(g_log == "createdBy;info;request;load;info;give;"
                   "setCurrent;");

    // ---- Extract, non-mission: flags kept except phone ----
    resetPed();
    ped()->m_nPedFlags.bIsStanding = true;
    ped()->m_nPedFlags.bUsingMobilePhone = true;
    save.m_nLastEntryExitIndex = -1;
    save.m_aWeapons[4].m_eWeaponType = WEAPONTYPE_UNARMED;
    save.Extract(ped());
    CHECK(ped()->m_nPedFlags.bIsStanding);
    CHECK(!ped()->m_nPedFlags.bIsDucking);
    CHECK(!ped()->m_nPedFlags.bUsingMobilePhone);
    CHECK(ped()->m_pLastEntryExit == nullptr);
    CHECK(g_giveCalls == 0 && g_infoCalls == 0);

    // ---- Extract, both models + free slot / index < -1 ----
    resetPed();
    save.m_aWeapons[4].m_eWeaponType = WEAPONTYPE_AK47;
    save.m_aWeapons[4].m_nAmmoTotal = -5; // wraps to uint32
    g_modelId = 355;
    g_modelId2 = 356;
    save.m_nLastEntryExitIndex = 1;
    g_poolFlagsBuf[4 + 1] = -1; // free slot
    save.Extract(ped());
    CHECK(g_requestCalls == 2);
    CHECK(g_requested[0] == 355 && g_requested[1] == 356);
    CHECK(g_loadCalls == 2); // load after each request (quirk)
    CHECK(g_giveCalls == 1 && g_give[0].ammo == 0xFFFFFFFBu);
    CHECK(ped()->m_pLastEntryExit == nullptr);
    // Index -2 is not rejected: flags[-2] decides (quirk).
    resetPed();
    save.m_aWeapons[4].m_eWeaponType = WEAPONTYPE_UNARMED;
    save.m_nLastEntryExitIndex = -2;
    g_poolFlagsBuf[4 - 2] = 0;
    save.Extract(ped());
    CHECK(reinterpret_cast<std::uintptr_t>(ped()->m_pLastEntryExit) ==
          reinterpret_cast<std::uintptr_t>(g_poolObjects) - 0x80);
    g_poolFlagsBuf[4 - 2] = -3;
    save.Extract(ped());
    CHECK(ped()->m_pLastEntryExit == nullptr);

    // ---- Extract into matrix ----
    resetPed();
    alignas(16) static float mat2Buf[0x50 / 4] = {};
    ped()->m_pMat = reinterpret_cast<CMatrix*>(mat2Buf);
    save.m_vecPos = CVector(7.0f, 8.0f, 9.0f);
    save.m_nLastEntryExitIndex = -1;
    save.Extract(ped());
    CHECK_F(mat2Buf[0x30 / 4], 7.0f);
    CHECK_F(mat2Buf[0x34 / 4], 8.0f);
    CHECK_F(mat2Buf[0x38 / 4], 9.0f);
    CHECK_F(ped()->m_transform.m_translate.x, 0.0f);

    if (failures == 0)
        std::printf("test_ped_save_structure: all checks passed\n");
    return failures ? 1 : 0;
}
