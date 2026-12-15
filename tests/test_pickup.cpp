// Host tests for CPickup (reversed, NOT verified on device).
// Externals stubbed here; meaningful stubs only where a test
// exercises the path. Stubs for symbols already reversed in
// other repo files are weak (attribute in front, out-of-line);
// CWeaponInfo::GetWeaponInfo and FindPlayer* are strong, as in
// test_pickups.cpp (not yet reversed as definitions).
#include "../source/game/Objects/Pickup.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { \
    std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); failures++; } } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 1e-4f)

// ---- stub state ----
static int worldAddCount, worldRemoveCount, clearBlipCount;
static int32 lastBlipIndex;
static int deleteObjectCount, audioEvent = -1, audioCount;
static int explosionCount, grantAmmoCount, giveWeaponCount;
static int32 lastGrantType, lastGiveType;
static uint32 lastGrantAmmo, lastGiveAmmo;
static int helpCount, shakeCount, sayCount, reloadCount;
static char lastHelpKey[32];
static bool giveGoodiesResult, wantWeapon = true, alive = true;
static bool canStartMission = true, onMission, frenzy, killFrenzy = true;
static bool german, coop, canUse2P = true, jetPackTask;
static bool sphereTouching, lineSphereHit, waterOk = true;
static float waterLevel = 5.0f;
static int32 inputType;
static int32 weaponInfoSlot = 4;
static uint8 weaponInfoFlags;
static bool touchReleased = true;
static int createObjectCount, objectCtorCount, makeSlotCount;
static int32 lastCreateModel;

alignas(8) static uint8 fakeObject[0x200];
alignas(8) static uint8 fakeMatrix[0x100];
alignas(8) static uint8 fakeRwObject[0x100];
alignas(8) static uint8 fakeFrame[0x100];
static void* fakeVtable[4];
static void FakeDelete(void*) { deleteObjectCount++; }

alignas(8) static uint8 fakePed[0x900];
alignas(8) static uint8 fakeVehicle[0x100];
alignas(8) static uint8 fakeIntelligence[0x100];
alignas(8) static uint8 fakePlayerData[0x100];
alignas(8) static uint8 fakeWanted[0x100];
alignas(8) static uint8 fakePad[0x200];
alignas(8) static uint8 fakeModelInfo[0x80];
static void* fakeModelVtable[8];
static uint8 fakeModelType = 4;
static uint8 FakeModelType(void*) { return fakeModelType; }
alignas(8) static uint8 fakePool[0x100];
alignas(8) static uint8 fakePoolObjects[0xC68 * 2];
static uint8 fakePoolFlags[4];

template <typename T>
static T& At(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + offset);
}

// ---- variables (weak: defined in reversed files / game data) ----
#define WEAK_VAR(type, name, mangled) \
    __attribute__((weak)) type name asm(mangled)
WEAK_VAR(uint32, stubTimerMs, "_ZN6CTimer22m_snTimeInMillisecondsE");
WEAK_VAR(float, stubTimeStep, "_ZN6CTimer12ms_fTimeStepE");
WEAK_VAR(uint8, stubPlayers[0x1D8 * 2], "_ZN6CWorld7PlayersE");
WEAK_VAR(uint8, stubPlayerInFocus, "_ZN6CWorld13PlayerInFocusE");
WEAK_VAR(void*, stubModelInfoPtrs[1024],
         "_ZN10CModelInfo16ms_modelInfoPtrsE");
WEAK_VAR(uint8, stubTheCamera[0x2000], "TheCamera");
WEAK_VAR(uint8, stubTheText[0x100], "TheText");
WEAK_VAR(uint8, stubAudioEngine[0x100], "AudioEngine");
WEAK_VAR(int32, stubCollectBuffer, "CollectPickupBuffer");
WEAK_VAR(uint16, stubGxtString[256], "gGxtString");
WEAK_VAR(uint16, stubAmmoStreet[64], "AmmoForWeapon_OnStreet");
WEAK_VAR(int32, stubCutsceneStatus,
         "_ZN12CCutsceneMgr21ms_cutsceneLoadStatusE");
WEAK_VAR(uint8, stubCutsceneRunning, "_ZN12CCutsceneMgr10ms_runningE");
WEAK_VAR(void*, stubVehiclePool, "_ZN6CPools15ms_pVehiclePoolE");
WEAK_VAR(uint8, stubStreamingInfo[1024 * 0x14],
         "_ZN10CStreaming16ms_aInfoForModelE");
WEAK_VAR(CVector, stubVec2Start,
         "_ZN10CGameLogic23vec2PlayerStartLocationE");
WEAK_VAR(float, stubHeading, "_ZN10CGameLogic20f2PlayerStartHeadingE");
WEAK_VAR(uint8, stubWantsHud, "_ZN4CHud19m_Wants_To_Draw_HudE");
WEAK_VAR(uint16, stubMiAdrenaline, "MI_PICKUP_ADRENALINE");
WEAK_VAR(uint16, stubMiBodyArmour, "MI_PICKUP_BODYARMOUR");
WEAK_VAR(uint16, stubMiHealth, "MI_PICKUP_HEALTH");
WEAK_VAR(uint16, stubMiBonus, "MI_PICKUP_BONUS");
WEAK_VAR(uint16, stubMiBribe, "MI_PICKUP_BRIBE");
WEAK_VAR(uint16, stubMiKillFrenzy, "MI_PICKUP_KILLFRENZY");
WEAK_VAR(uint16, stubMiCamera, "MI_PICKUP_CAMERA");
WEAK_VAR(uint16, stubMiSaveGame, "MI_PICKUP_SAVEGAME");
WEAK_VAR(uint16, stubMiProperty, "MI_PICKUP_PROPERTY");
WEAK_VAR(uint16, stubMiPropertyForSale, "MI_PICKUP_PROPERTY_FORSALE");
WEAK_VAR(uint16, stubMiClothes, "MI_PICKUP_CLOTHES");
WEAK_VAR(uint16, stubMiOyster, "MI_OYSTER");
WEAK_VAR(uint16, stubMi2pKillFrenzy, "MI_PICKUP_2P_KILLFRENZY");
WEAK_VAR(uint16, stubMi2pCoop, "MI_PICKUP_2P_COOP");

// CPickups statics (reversed in Pickups.cpp): weak definitions.
__attribute__((weak)) CPickup CPickups::aPickUps[620];
__attribute__((weak)) CPickupMessage CPickups::aMessages[16];
__attribute__((weak)) uint16 CPickups::NumMessages;
__attribute__((weak)) int32 CPickups::aPickUpsCollected[20];
__attribute__((weak)) uint16 CPickups::CollectedPickUpIndex;
__attribute__((weak)) bool CPickups::bPickUpcamActivated;
__attribute__((weak)) CEntity* CPickups::pPlayerVehicle;
__attribute__((weak)) CVector CPickups::StaticCamCoors;
__attribute__((weak)) uint32 CPickups::StaticCamStartTime;
__attribute__((weak)) int32 CPickups::PlayerOnWeaponPickup;
__attribute__((weak)) uint8 CPickups::DisplayHelpMessage = 10;
__attribute__((weak)) bool CPickups::GivePlayerGoodiesWithPickUpMI(
    uint16, int32) {
    return giveGoodiesResult;
}

// ---- strong stubs (not yet reversed as definitions) ----
extern "C" void* stubGetWeaponInfo(int32, int8)
    asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
extern "C" void* stubGetWeaponInfo(int32, int8) {
    static uint8 info[0x40];
    std::memset(info, 0, sizeof(info));
    *reinterpret_cast<int32*>(info + 0x14) = weaponInfoSlot;
    info[0x18] = weaponInfoFlags;
    return info;
}
extern "C" void* stubFindPlayerPed(int32) asm("_Z13FindPlayerPedi");
extern "C" void* stubFindPlayerPed(int32) { return fakePed; }
extern "C" void* stubFindPlayerVehicle(int32, bool)
    asm("_Z17FindPlayerVehicleib");
extern "C" void* stubFindPlayerVehicle(int32, bool) {
    return fakeVehicle;
}
CVector stubFindPlayerCoors(int32) asm("_Z15FindPlayerCoorsi");
CVector stubFindPlayerCoors(int32) {
    return At<CVector>(fakePed, 0x08);
}

// ---- weak stubs for symbols already reversed elsewhere ----
#define WEAK __attribute__((weak))
WEAK void stubWorldAdd(void*) asm("_ZN6CWorld3AddEP7CEntity");
WEAK void stubWorldAdd(void*) { worldAddCount++; }
WEAK void stubWorldRemove(void*) asm("_ZN6CWorld6RemoveEP7CEntity");
WEAK void stubWorldRemove(void*) { worldRemoveCount++; }
WEAK void stubClearBlip(int32, int32)
    asm("_ZN6CRadar18ClearBlipForEntityE9eBlipTypei");
WEAK void stubClearBlip(int32, int32 index) {
    clearBlipCount++;
    lastBlipIndex = index;
}
WEAK void* stubGetTaskJetPack(const void*)
    asm("_ZNK16CPedIntelligence14GetTaskJetPackEv");
WEAK void* stubGetTaskJetPack(const void*) {
    return jetPackTask ? fakeIntelligence : nullptr;
}
WEAK void* stubGetPad(int32) asm("_ZN4CPad6GetPadEi");
WEAK void* stubGetPad(int32) { return fakePad; }
WEAK bool stubGetTarget(void*, bool) asm("_ZN4CPad9GetTargetEb");
WEAK bool stubGetTarget(void*, bool) { return false; }
WEAK void stubStartShake(void*, int16, uint8, uint32)
    asm("_ZN4CPad10StartShakeEshj");
WEAK void stubStartShake(void*, int16, uint8, uint32) { shakeCount++; }
WEAK void stubAudio(void*, int32 event, float, float)
    asm("_ZN12CAudioEngine24ReportFrontendAudioEventEiff");
WEAK void stubAudio(void*, int32 event, float, float) {
    audioEvent = event;
    audioCount++;
}
WEAK void stubMakeSlot(int32)
    asm("_ZN6CPools31MakeSureSlotInObjectPoolIsEmptyEi");
WEAK void stubMakeSlot(int32) { makeSlotCount++; }
WEAK void* stubObjectNew(std::size_t, int32) asm("_ZN7CObjectnwEmi");
WEAK void* stubObjectNew(std::size_t, int32) { return fakeObject; }
WEAK void stubObjectCtor(void*, int32 model, bool)
    asm("_ZN7CObjectC1Eib");
WEAK void stubObjectCtor(void* self, int32 model, bool) {
    objectCtorCount++;
    At<int16>(self, 0x32) = static_cast<int16>(model);
}
WEAK void* stubObjectCreate(int32 model, bool)
    asm("_ZN7CObject6CreateEib");
WEAK void* stubObjectCreate(int32 model, bool) {
    createObjectCount++;
    lastCreateModel = model;
    At<int16>(fakeObject, 0x32) = static_cast<int16>(model);
    return fakeObject;
}
WEAK void stubSetRotate(void* matrix, float, float, float)
    asm("_ZN7CMatrix9SetRotateEfff");
WEAK void stubSetRotate(void* matrix, float, float, float) {
    At<CVector>(matrix, 0x30) = CVector(0, 0, 0); // resets pos
}
WEAK void stubMatrixUpdateRw(const void*, void*)
    asm("_ZNK7CMatrix14UpdateRwMatrixEP11RwMatrixTag");
WEAK void stubMatrixUpdateRw(const void*, void*) {}
WEAK void stubSimpleUpdateRw(const void*, void*)
    asm("_ZNK16CSimpleTransform14UpdateRwMatrixEP11RwMatrixTag");
WEAK void stubSimpleUpdateRw(const void*, void*) {}
WEAK void stubUpdateRwFrame(void*) asm("_ZN7CEntity13UpdateRwFrameEv");
WEAK void stubUpdateRwFrame(void*) {}
WEAK void stubRegisterRef(void*, void**)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
WEAK void stubRegisterRef(void*, void**) {}
WEAK bool stubTouching(void*, float, float, float, float)
    asm("_ZN8CVehicle23IsSphereTouchingVehicleEffff");
WEAK bool stubTouching(void*, float, float, float, float) {
    return sphereTouching;
}
WEAK bool stubWater(float, float, float, float* level, bool, CVector*)
    asm("_ZN11CWaterLevel13GetWaterLevelEfffPfbP7CVector");
WEAK bool stubWater(float, float, float, float* level, bool, CVector*) {
    *level = waterLevel;
    return waterOk;
}
WEAK bool stubExplosion(void*, void*, int32, CVector, uint32, uint8,
                        float, uint8)
    asm("_ZN10CExplosion12AddExplosionEP7CEntityS1_14eExplosionType7CVectorjhfh");
WEAK bool stubExplosion(void*, void*, int32, CVector, uint32, uint8,
                        float, uint8) {
    explosionCount++;
    return true;
}
WEAK void stubColLine(void*, const CVector&, const CVector&)
    asm("_ZN8CColLineC1ERK7CVectorS2_");
WEAK void stubColLine(void*, const CVector&, const CVector&) {}
WEAK bool stubLineSphere(const void*, const void*)
    asm("_ZN10CCollision14TestLineSphereERK8CColLineRK10CColSphere");
WEAK bool stubLineSphere(const void*, const void*) {
    return lineSphereHit;
}
WEAK void stubGrantAmmo(void*, int32 type, uint32 ammo)
    asm("_ZN4CPed9GrantAmmoE11eWeaponTypej");
WEAK void stubGrantAmmo(void*, int32 type, uint32 ammo) {
    grantAmmoCount++;
    lastGrantType = type;
    lastGrantAmmo = ammo;
}
WEAK void stubGiveWeapon(void*, int32 type, uint32 ammo)
    asm("_ZN4CPed17GiveDelayedWeaponE11eWeaponTypej");
WEAK void stubGiveWeapon(void*, int32 type, uint32 ammo) {
    giveWeaponCount++;
    lastGiveType = type;
    lastGiveAmmo = ammo;
}
WEAK int32 stubWeaponSlot(void*, int32 type)
    asm("_ZN4CPed13GetWeaponSlotE11eWeaponType");
WEAK int32 stubWeaponSlot(void*, int32 type) { return type == 0 ? 4 : 5; }
WEAK int16 stubSay(void*, uint16, uint32, float, uint8, uint8, uint8)
    asm("_ZN4CPed3SayEtjfhhh");
WEAK int16 stubSay(void*, uint16, uint32, float, uint8, uint8, uint8) {
    sayCount++;
    return 0;
}
WEAK bool stubIsAlive(const void*) asm("_ZNK4CPed7IsAliveEv");
WEAK bool stubIsAlive(const void*) { return alive; }
WEAK uint8 stubCanStart(void*)
    asm("_ZN10CPlayerPed21CanPlayerStartMissionEv");
WEAK uint8 stubCanStart(void*) { return canStartMission ? 1 : 0; }
WEAK bool stubWantWeapon(void*, int32, bool)
    asm("_ZN10CPlayerPed23DoesPlayerWantNewWeaponE11eWeaponTypeb");
WEAK bool stubWantWeapon(void*, int32, bool) { return wantWeapon; }
WEAK void* stubPadFromPlayer(void*)
    asm("_ZN10CPlayerPed16GetPadFromPlayerEv");
WEAK void* stubPadFromPlayer(void*) { return fakePad; }
WEAK bool stubOnMission() asm("_ZN11CTheScripts18IsPlayerOnAMissionEv");
WEAK bool stubOnMission() { return onMission; }
WEAK bool stubFrenzy() asm("_ZN7CDarkel13FrenzyOnGoingEv");
WEAK bool stubFrenzy() { return frenzy; }
WEAK uint8 stubLocKill() asm("_ZN13CLocalisation10KillFrenzyEv");
WEAK uint8 stubLocKill() { return killFrenzy ? 1 : 0; }
WEAK uint8 stubLocGerman() asm("_ZN13CLocalisation10GermanGameEv");
WEAK uint8 stubLocGerman() { return german ? 1 : 0; }
WEAK int32 stubInputType() asm("_ZN4CHID12GetInputTypeEv");
WEAK int32 stubInputType() { return inputType; }
WEAK uint16* stubTextGet(void*, const char*) asm("_ZN5CText3GetEPKc");
WEAK uint16* stubTextGet(void*, const char*) { return stubGxtString; }
WEAK void stubHelp(const char* key, uint16*, bool, bool, bool, uint32)
    asm("_ZN4CHud14SetHelpMessageEPKcPtbbbj");
WEAK void stubHelp(const char* key, uint16*, bool, bool, bool, uint32) {
    helpCount++;
    std::strncpy(lastHelpKey, key ? key : "(null)",
                 sizeof(lastHelpKey) - 1);
}
WEAK void stubInsertNumber(uint16*, int32, int32, int32, int32, int32,
                           int32, uint16* out)
    asm("_ZN9CMessages20InsertNumberInStringEPtiiiiiiS0_");
WEAK void stubInsertNumber(uint16*, int32, int32, int32, int32, int32,
                           int32, uint16* out) {
    out[0] = 'X';
    out[1] = 0;
}
WEAK bool stubTouchReleased(int32, void*, int32)
    asm("_ZN15CTouchInterface10IsReleasedENS_9WidgetIDsEP9CVector2Di");
WEAK bool stubTouchReleased(int32, void*, int32) {
    return touchReleased;
}
WEAK bool stubCanUse2P(int32)
    asm("_ZN7CWeapon19CanBeUsedFor2PlayerE11eWeaponType");
WEAK bool stubCanUse2P(int32) { return canUse2P; }
WEAK void stubReload(void*, void*) asm("_ZN7CWeapon6ReloadEP4CPed");
WEAK void stubReload(void*, void*) { reloadCount++; }
WEAK bool stubCoop() asm("_ZN10CGameLogic17IsCoopGameGoingOnEv");
WEAK bool stubCoop() { return coop; }

// ---- setup ----
static CPickup& P() { return CPickups::aPickUps[0]; }

static void Reset() {
    worldAddCount = worldRemoveCount = clearBlipCount = 0;
    deleteObjectCount = audioCount = explosionCount = 0;
    grantAmmoCount = giveWeaponCount = helpCount = shakeCount = 0;
    sayCount = reloadCount = createObjectCount = objectCtorCount = 0;
    makeSlotCount = 0;
    audioEvent = -1;
    giveGoodiesResult = false;
    wantWeapon = alive = canStartMission = killFrenzy = true;
    onMission = frenzy = german = coop = jetPackTask = false;
    canUse2P = waterOk = touchReleased = true;
    sphereTouching = lineSphereHit = false;
    waterLevel = 5.0f;
    inputType = 0;
    weaponInfoSlot = 4;
    weaponInfoFlags = 0;
    fakeModelType = 4;

    std::memset(fakeObject, 0, sizeof(fakeObject));
    std::memset(fakeMatrix, 0, sizeof(fakeMatrix));
    std::memset(fakeRwObject, 0, sizeof(fakeRwObject));
    std::memset(fakeFrame, 0, sizeof(fakeFrame));
    fakeVtable[1] = reinterpret_cast<void*>(&FakeDelete);
    *reinterpret_cast<void**>(fakeObject) = fakeVtable;
    At<void*>(fakeObject, 0x18) = fakeMatrix;
    At<void*>(fakeObject, 0x20) = fakeRwObject;
    At<void*>(fakeRwObject, 0x08) = fakeFrame;
    At<int16>(fakeObject, 0x32) = 555;

    std::memset(fakePed, 0, sizeof(fakePed));
    std::memset(fakePlayerData, 0, sizeof(fakePlayerData));
    std::memset(fakeWanted, 0, sizeof(fakeWanted));
    std::memset(fakePad, 0, sizeof(fakePad));
    At<CVector>(fakePed, 0x08) = CVector(1, 2, 10);
    At<void*>(fakePed, 0x538) = fakeIntelligence;
    At<void*>(fakePed, 0x540) = fakePlayerData;
    At<void*>(fakePlayerData, 0) = fakeWanted;
    At<int32>(fakeWanted, 0x2C) = 3;
    At<float>(fakePed, 0x6AC) = 50.0f;
    At<float>(fakePed, 0x6B4) = 0.0f;
    At<int8>(fakePlayerData, 0x2C) = 4;

    std::memset(stubPlayers, 0, sizeof(stubPlayers));
    At<void*>(stubPlayers, 0) = fakePed;
    At<uint8>(stubPlayers, 0x18B) = 150;
    At<uint8>(stubPlayers, 0x18C) = 100;
    stubPlayerInFocus = 0;

    std::memset(stubTheCamera, 0, sizeof(stubTheCamera));
    At<CVector>(stubTheCamera, 0x08) = CVector(0, 0, 10);

    std::memset(fakeModelInfo, 0, sizeof(fakeModelInfo));
    fakeModelVtable[5] = reinterpret_cast<void*>(&FakeModelType);
    *reinterpret_cast<void**>(fakeModelInfo) = fakeModelVtable;
    At<int32>(fakeModelInfo, 0x50) = 31;
    for (int i = 0; i < 1024; i++)
        stubModelInfoPtrs[i] = fakeModelInfo;
    std::memset(stubStreamingInfo, 0, sizeof(stubStreamingInfo));
    for (int i = 0; i < 1024; i++)
        stubStreamingInfo[i * 0x14 + 0x10] = 1;

    std::memset(fakePool, 0, sizeof(fakePool));
    std::memset(fakePoolFlags, 0, sizeof(fakePoolFlags));
    At<void*>(fakePool, 0x00) = fakePoolObjects;
    At<void*>(fakePool, 0x08) = fakePoolFlags;
    At<int32>(fakePool, 0x10) = 0;
    stubVehiclePool = fakePool;

    stubMiAdrenaline = 400; stubMiBodyArmour = 401;
    stubMiHealth = 403; stubMiBonus = 404; stubMiBribe = 405;
    stubMiKillFrenzy = 406; stubMiCamera = 407; stubMiSaveGame = 409;
    stubMiProperty = 410; stubMiPropertyForSale = 411;
    stubMiClothes = 412; stubMiOyster = 414;
    stubMi2pKillFrenzy = 416; stubMi2pCoop = 417;
    stubAmmoStreet[31] = 77;
    stubTimerMs = 100000;
    stubTimeStep = 1.0f;
    stubCollectBuffer = 0;
    stubCutsceneStatus = 0;
    stubCutsceneRunning = 0;
    CPickups::DisplayHelpMessage = 10;
    CPickups::PlayerOnWeaponPickup = 0;
    CPickups::bPickUpcamActivated = false;

    std::memset(&P(), 0, sizeof(CPickup));
    P().ReferenceIndex = 3;
    P().Type = PICKUP_ON_STREET;
    P().MI = 555;
    P().CoorsX = 8;   // 1.0
    P().CoorsY = 16;  // 2.0
    P().CoorsZ = 80;  // 10.0
    P().pObject = reinterpret_cast<CObject*>(fakeObject);
}

static bool Update(bool inVehicle = false) {
    return P().Update(reinterpret_cast<CPlayerPed*>(fakePed),
                      inVehicle ? reinterpret_cast<CVehicle*>(fakeVehicle)
                                : nullptr,
                      0);
}

int main() {
    Reset();

    // FindTextIndexForString / FindStringForTextIndex
    CHECK(CPickup::FindTextIndexForString(nullptr) == 0);
    CHECK(CPickup::FindTextIndexForString(
              const_cast<char*>("prop_3")) == 1);
    CHECK(CPickup::FindTextIndexForString(
              const_cast<char*>("PROP_3X")) == 1);
    CHECK(CPickup::FindTextIndexForString(
              const_cast<char*>("PROP_4")) == 2);
    CHECK(CPickup::FindTextIndexForString(
              const_cast<char*>("OTHER")) == 0);
    CHECK(std::strcmp(CPickup::FindStringForTextIndex(2), "PROP_4") == 0);
    CHECK(std::strcmp(CPickup::FindStringForTextIndex(1), "PROP_3") == 0);
    inputType = 1;
    CHECK(std::strcmp(CPickup::FindStringForTextIndex(1), "PROP_3X") == 0);
    CHECK(std::strcmp(CPickup::FindStringForTextIndex(0), "FESZ_CA") == 0);
    inputType = 0;

    // IsPickUpCloseEnoughForObjects: 2D camera distance < 100
    CHECK(P().IsPickUpCloseEnoughForObjects());
    P().CoorsX = 8000; // x = 1000
    CHECK(!P().IsPickUpCloseEnoughForObjects());
    P().CoorsX = 8;

    // Remove: blip index, object deleted, Type/State
    P().Remove();
    CHECK(clearBlipCount == 1);
    CHECK(lastBlipIndex == (3 << 16));
    CHECK(deleteObjectCount == 1);
    CHECK(P().pObject == nullptr);
    CHECK(P().Type == 0 && P().State == 1);

    // GetRidOfObjects keeps Type
    Reset();
    P().GetRidOfObjects();
    CHECK(P().pObject == nullptr && P().Type == PICKUP_ON_STREET);
    CHECK(clearBlipCount == 0);

    // GiveUsAPickUpObject via Create (modelIndex -1), forsale
    Reset();
    P().Type = PICKUP_PROPERTY_FORSALE;
    P().MI = 411;
    P().MonetaryValue = 500;
    P().bNoAmmo = 1;
    CObject* obj = nullptr;
    P().GiveUsAPickUpObject(&obj, -1);
    CHECK(obj == reinterpret_cast<CObject*>(fakeObject));
    CHECK(createObjectCount == 1 && lastCreateModel == 411);
    CHECK(At<uint8>(fakeObject, 0x1A0) == 5);
    CHECK_F(At<CVector>(fakeMatrix, 0x30).x, 1.0f);
    CHECK_F(At<CVector>(fakeMatrix, 0x30).z, 10.0f);
    CHECK((At<uint32>(fakeObject, 0x1A4) & 1u) != 0);
    CHECK((At<uint32>(fakeObject, 0x1A4) & 2u) != 0); // bNoAmmo mirror
    CHECK((At<uint32>(fakeObject, 0x1A4) & 4u) != 0); // forsale
    CHECK(At<uint16>(fakeObject, 0x1A2) == 100);       // 500 / 5
    // Cutscene loading blocks creation
    stubCutsceneStatus = 2;
    obj = reinterpret_cast<CObject*>(fakeObject);
    P().GiveUsAPickUpObject(&obj, -1);
    CHECK(obj == nullptr);
    stubCutsceneStatus = 0;
    // Pool-slot path (modelIndex >= 0): operator new + ctor
    Reset();
    P().GiveUsAPickUpObject(&obj, 7);
    CHECK(makeSlotCount == 1 && objectCtorCount == 1);
    CHECK(obj == reinterpret_cast<CObject*>(fakeObject));

    // ProcessGunShot
    Reset();
    CVector a(0, 0, 0), b(1, 1, 1);
    P().ProcessGunShot(&a, &b); // miss
    CHECK(explosionCount == 0 && P().Type == PICKUP_ON_STREET);
    lineSphereHit = true;
    P().ProcessGunShot(&a, &b);
    CHECK(explosionCount == 1);
    CHECK(P().Type == 0 && P().State == 1 && P().pObject == nullptr);

    // ExtractAmmoFromPickup
    Reset();
    P().MonetaryValue = 50;
    P().ExtractAmmoFromPickup(reinterpret_cast<CPlayerPed*>(fakePed));
    CHECK(grantAmmoCount == 1 && lastGrantType == 31 &&
          lastGrantAmmo == 50);
    CHECK(P().MonetaryValue == 0 && P().bNoAmmo == 1);
    CHECK(audioEvent == 6);
    Reset();
    P().MonetaryValue = 0;
    P().ExtractAmmoFromPickup(reinterpret_cast<CPlayerPed*>(fakePed));
    CHECK(lastGrantAmmo == 77); // AmmoForWeapon_OnStreet[31]
    Reset();
    P().Type = PICKUP_IN_SHOP;
    P().MonetaryValue = 50;
    P().ExtractAmmoFromPickup(reinterpret_cast<CPlayerPed*>(fakePed));
    CHECK(grantAmmoCount == 0); // shop pickups never extract
    Reset();
    weaponInfoSlot = 1; // fire type outside 3..5
    P().MonetaryValue = 50;
    P().ExtractAmmoFromPickup(reinterpret_cast<CPlayerPed*>(fakePed));
    CHECK(grantAmmoCount == 0);

    // PickUpShouldBeInvisible
    Reset();
    CHECK(!P().PickUpShouldBeInvisible());
    stubCutsceneRunning = 1;
    CHECK(P().PickUpShouldBeInvisible());
    stubCutsceneRunning = 0;
    P().MI = 406; // kill frenzy
    onMission = true;
    CHECK(P().PickUpShouldBeInvisible());
    onMission = false;
    CHECK(!P().PickUpShouldBeInvisible());
    P().MI = 555;
    P().Type = PICKUP_2P;
    CHECK(P().PickUpShouldBeInvisible()); // player 2 exists (stub)
    P().Type = PICKUP_ON_STREET;
    P().MI = 416; // 2P kill frenzy, German censored spot
    german = true;
    P().CoorsX = static_cast<int16>(1479 * 8);
    P().CoorsY = static_cast<int16>(-1658 * 8);
    CHECK(P().PickUpShouldBeInvisible());
    P().CoorsX = 8;
    P().CoorsY = 16;
    CHECK(!P().PickUpShouldBeInvisible());
    german = false;
    P().MI = 555;
    At<uint8>(stubTheCamera, 0x43) = 1;
    CHECK(P().PickUpShouldBeInvisible());
    P().Type = PICKUP_ASSET_REVENUE;
    CHECK(!P().PickUpShouldBeInvisible());
    At<uint8>(stubTheCamera, 0x43) = 0;
    P().Type = PICKUP_ON_STREET;
    coop = true;
    canUse2P = false;
    CHECK(P().PickUpShouldBeInvisible());
    canUse2P = true;
    CHECK(!P().PickUpShouldBeInvisible());

    // Update: money collect (player 0 money, audio 7, Say)
    Reset();
    P().Type = PICKUP_MONEY;
    P().MonetaryValue = 250;
    CHECK(Update());
    CHECK(At<int32>(stubPlayers, 0xF0) == 250);
    CHECK(P().Type == 0 && audioEvent == 7 && sayCount == 1);

    // Update: asset revenue accrual far away + collect
    Reset();
    P().Type = PICKUP_ASSET_REVENUE;
    P().MonetaryValue = 1000;
    P().MoneyPerDay = 1440;
    P().RegenerationTime = stubTimerMs - 1000;
    At<CVector>(fakePed, 0x08) = CVector(100, 100, 10);
    CHECK(!Update()); // too far to collect, but accrues
    CHECK_F(P().CurrentValue, 1.0f); // 1000ms*1440/1440000
    CHECK(P().RegenerationTime == stubTimerMs);
    At<CVector>(fakePed, 0x08) = CVector(1, 2, 10);
    P().CurrentValue = 500.0f;
    CHECK(!Update()); // asset collect returns false
    CHECK(At<int32>(stubPlayers, 0xF0) == 500);
    CHECK_F(P().CurrentValue, 0.0f);

    // Update: respawn when State and timer passed, player away
    Reset();
    P().State = 1;
    P().pObject = nullptr;
    P().RegenerationTime = stubTimerMs - 1;
    At<CVector>(fakePed, 0x08) = CVector(100, 100, 10);
    CHECK(!Update());
    CHECK(P().pObject != nullptr && P().State == 0);
    CHECK(worldAddCount == 1);
    // ...but not while standing on the spot
    Reset();
    P().State = 1;
    P().pObject = nullptr;
    P().RegenerationTime = stubTimerMs - 1;
    CHECK(!Update());
    CHECK(P().pObject == nullptr && P().State == 1);

    // Update: mine inactive -> active on vehicle touch
    Reset();
    P().Type = PICKUP_MINE_INACTIVE;
    sphereTouching = true;
    CHECK(!Update(true));
    CHECK(P().Type == PICKUP_MINE_ACTIVE);
    CHECK(P().RegenerationTime == stubTimerMs + 10000);
    // Mine active explodes on timer
    Reset();
    P().Type = PICKUP_MINE_ACTIVE;
    P().RegenerationTime = stubTimerMs - 1;
    CHECK(!Update());
    CHECK(explosionCount == 1 && P().Type == 0);

    // Update: nautical mine bobs on water, arms via pool vehicle
    Reset();
    P().Type = PICKUP_NAUTICAL_MINE_INACTIVE;
    At<int32>(fakePool, 0x10) = 1;
    sphereTouching = true;
    CHECK(!Update());
    CHECK_F(At<CVector>(fakeMatrix, 0x30).z, 5.6f);
    CHECK(P().Type == PICKUP_NAUTICAL_MINE_ACTIVE);

    // Update: floating package sinks to the water surface
    Reset();
    P().Type = PICKUP_FLOATINGPACKAGE;
    At<CVector>(fakeMatrix, 0x30) = CVector(1, 2, 4.0f);
    // Update first snaps object pos to pickup coors (z=10), then
    // integrates move speed; water level 5 < 10 keeps type 13.
    CHECK(!Update());
    CHECK(P().Type == PICKUP_FLOATINGPACKAGE);
    CHECK_F(At<float>(fakeObject, 0x70), -0.01f);
    waterLevel = 20.0f;
    CHECK(!Update());
    CHECK(P().Type == PICKUP_FLOATINGPACKAGE_FLOATING);

    // Update: on-street weapon pickup gives weapon + respawn timer
    Reset();
    P().MonetaryValue = 30;
    CHECK(Update());
    CHECK(giveWeaponCount == 1 && lastGiveType == 31 &&
          lastGiveAmmo == 30);
    CHECK(P().State == 1 && P().pObject == nullptr);
    CHECK(P().RegenerationTime == stubTimerMs + 30000);
    CHECK(P().Type == PICKUP_ON_STREET); // type kept for respawn

    // Update: once pickup with goodies removes the slot
    Reset();
    P().Type = PICKUP_ONCE;
    giveGoodiesResult = true;
    CHECK(Update());
    CHECK(P().Type == 0 && P().State == 1);

    // Update: property locked shows help once
    Reset();
    P().Type = PICKUP_PROPERTY_LOCKED;
    P().MI = 410;
    At<int16>(fakeObject, 0x32) = 410;
    P().TextIndex = 2;
    CHECK(!Update());
    CHECK(helpCount == 1);
    CHECK(std::strcmp(lastHelpKey, "PROP_4") == 0);
    CHECK(P().bHelpMessageDisplayed == 1);
    CHECK(!Update());
    CHECK(helpCount == 1); // not shown twice

    // Update: property forsale purchase / insufficient funds
    Reset();
    P().Type = PICKUP_PROPERTY_FORSALE;
    P().MI = 411;
    At<int16>(fakeObject, 0x32) = 411;
    P().MonetaryValue = 500;
    At<int32>(stubPlayers, 0xF0) = 300;
    CHECK(!Update());
    CHECK(std::strcmp(lastHelpKey, "PROP_1") == 0);
    At<int32>(stubPlayers, 0xF0) = 800;
    CHECK(Update());
    CHECK(At<int32>(stubPlayers, 0xF0) == 300);
    CHECK(P().Type == 0);

    // Update: 2P pickup collect sets start location/heading
    Reset();
    P().Type = PICKUP_2P;
    At<uint32>(fakePad, 0x134) = stubTimerMs - 100;
    CHECK(Update());
    CHECK(stubWantsHud == 1);
    CHECK_F(stubVec2Start.x, 1.0f);
    CHECK(P().Type == 0);

    // Update: weapon-on-ground prompt path (slot weapon differs,
    // collect buffer held, delay passed) reaches goodies.
    Reset();
    At<int32>(fakePed, 0x730 + 4 * 0x20) = 30;      // slot weapon
    At<int32>(fakePed, 0x730 + 4 * 0x20 + 0x0C) = 5; // ammo in clip
    stubCollectBuffer = 1;
    P().MonetaryValue = 30;
    CHECK(Update());
    CHECK(CPickups::PlayerOnWeaponPickup == 6);
    CHECK(reloadCount == 1); // slot 4, type 2: extract + reload
    CHECK(giveWeaponCount == 1);

    // Update: expired money pickup removes itself (tail), even
    // when the player is too far to collect it.
    Reset();
    P().Type = PICKUP_MONEY;
    P().RegenerationTime = stubTimerMs - 1;
    At<CVector>(fakePed, 0x08) = CVector(100, 100, 10);
    CHECK(!Update());
    CHECK(P().Type == 0 && P().State == 1);

    if (failures == 0)
        std::printf("test_pickup: all checks passed\n");
    return failures ? 1 : 0;
}
