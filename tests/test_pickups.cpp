// Host tests for CPickups (reversed, NOT verified on device).
// Externals stubbed here; meaningful stubs only where a test
// exercises the path. Stubs for symbols already reversed in
// other repo files are weak (attribute in front).
#include "../source/game/Objects/Pickups.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { \
    std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); failures++; } } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 1e-4f)

// ---- stub state ----
static int worldAddCount, worldRemoveCount, clearBlipCount;
static int deleteObjectCount, giveObjectCount, pickupUpdateCount;
static int processGunShotCount, audioEvent = -1, triggerCount;
static char triggerKey[32];
static int32 triggerArg1, triggerArg3;
static bool pickupUpdateResult;
static bool jetPackTask;
static float statValues[300];
static std::vector<uint8> saveBuffer;
static std::size_t loadCursor;
static int printStringCount;
static float lastFontScale;
static int wantedLevelSet = -1;
static uint32 healthStatAdded;

alignas(8) static uint8 fakeObject[0x200];
static void* fakeVtable[4];
static void FakeDelete(void*) { deleteObjectCount++; }

alignas(8) static uint8 fakePed[2][0x800];
alignas(8) static uint8 fakeIntelligence[0x200];
alignas(8) static uint8 fakePlayerData[0x100];
alignas(8) static uint8 fakeWanted[0x100];
alignas(8) static uint8 fakeMatrix[0x100];

// ---- variables (weak: several are defined in reversed files) ----
#define WEAK_VAR(type, name, mangled) \
    __attribute__((weak)) type name asm(mangled)
WEAK_VAR(uint32, stubTimerMs, "_ZN6CTimer22m_snTimeInMillisecondsE");
WEAK_VAR(uint32, stubFrameCounter, "_ZN6CTimer14m_FrameCounterE");
WEAK_VAR(uint8, stubPlayers[0x1D8 * 2], "_ZN6CWorld7PlayersE");
WEAK_VAR(uint8, stubPlayerInFocus, "_ZN6CWorld13PlayerInFocusE");
WEAK_VAR(void*, stubModelInfoPtrs[1024],
         "_ZN10CModelInfo16ms_modelInfoPtrsE");
WEAK_VAR(uint8, stubGameClockHours, "_ZN6CClock18ms_nGameClockHoursE");
WEAK_VAR(uint8, stubTheCamera[0x2000], "TheCamera");
WEAK_VAR(uint8, stubTheText[0x100], "TheText");
WEAK_VAR(uint8, stubAudioEngine[0x100], "AudioEngine");
WEAK_VAR(int32, stubCollectPickupBuffer, "CollectPickupBuffer");
WEAK_VAR(void*, stubShadowTex, "gpShadowExplosionTex");
WEAK_VAR(char, stubGString[256], "gString");
WEAK_VAR(uint16, stubGxtString[256], "gGxtString");
WEAK_VAR(uint8, stubRsGlobal[0x100], "RsGlobal");
WEAK_VAR(uint16, stubMiAdrenaline, "MI_PICKUP_ADRENALINE");
WEAK_VAR(uint16, stubMiBodyArmour, "MI_PICKUP_BODYARMOUR");
WEAK_VAR(uint16, stubMiInfo, "MI_PICKUP_INFO");
WEAK_VAR(uint16, stubMiHealth, "MI_PICKUP_HEALTH");
WEAK_VAR(uint16, stubMiBonus, "MI_PICKUP_BONUS");
WEAK_VAR(uint16, stubMiBribe, "MI_PICKUP_BRIBE");
WEAK_VAR(uint16, stubMiKillFrenzy, "MI_PICKUP_KILLFRENZY");
WEAK_VAR(uint16, stubMiCamera, "MI_PICKUP_CAMERA");
WEAK_VAR(uint16, stubMiRevenue, "MI_PICKUP_REVENUE");
WEAK_VAR(uint16, stubMiSaveGame, "MI_PICKUP_SAVEGAME");
WEAK_VAR(uint16, stubMiProperty, "MI_PICKUP_PROPERTY");
WEAK_VAR(uint16, stubMiPropertyForSale, "MI_PICKUP_PROPERTY_FORSALE");
WEAK_VAR(uint16, stubMiClothes, "MI_PICKUP_CLOTHES");
WEAK_VAR(uint16, stubMiMoney, "MI_MONEY");
WEAK_VAR(uint16, stubMiOyster, "MI_OYSTER");
WEAK_VAR(uint16, stubMiHorseShoe, "MI_HORSESHOE");

// ---- generic strong stubs ----
#define STUB(mangled) \
    extern "C" void stub_##mangled() __asm__(#mangled); \
    extern "C" void stub_##mangled() {}
STUB(_ZN11CEventGroup3AddER6CEventb)
STUB(_ZN18CTaskSimpleJetPackC1EPK7CVectorfiP7CEntity)
STUB(_ZN19CEventScriptCommandC1EiP5CTaskb)
STUB(_ZN19CEventScriptCommandD1Ev)

extern "C" void* stubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
extern "C" void* stubTaskNew(std::size_t size) {
    return std::malloc(size);
}

extern "C" void* stubGetWeaponInfo(int32 type, int8)
    asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
extern "C" void* stubGetWeaponInfo(int32 type, int8) {
    static uint8 info[0x40];
    std::memset(info, 0, sizeof(info));
    *reinterpret_cast<int32*>(info + 0x0C) = 1000 + type;
    if (type == 30)
        info[0x18] = 0x02; // can pick up on jetpack
    return info;
}

extern "C" void* stubFindPlayerPed(int32 index) asm("_Z13FindPlayerPedi");
extern "C" void* stubFindPlayerPed(int32 index) {
    return fakePed[index == 1 ? 1 : 0];
}
extern "C" void* stubFindPlayerVehicle(int32, bool)
    asm("_Z17FindPlayerVehicleib");
extern "C" void* stubFindPlayerVehicle(int32, bool) { return nullptr; }
CVector stubFindPlayerCoors(int32) asm("_Z15FindPlayerCoorsi");
CVector stubFindPlayerCoors(int32) {
    return CVector(100.0f, 100.0f, 10.0f);
}

extern "C" void stubTriggerMessage(char* key, int16 a, int32, int16 b)
    asm("_ZN8CGarages14TriggerMessageEPcsts");
extern "C" void stubTriggerMessage(char* key, int16 a, int32, int16 b) {
    triggerCount++;
    std::strncpy(triggerKey, key, sizeof(triggerKey) - 1);
    triggerArg1 = a;
    triggerArg3 = b;
}

extern "C" void stubSaveToWorkBuffer(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
extern "C" void stubSaveToWorkBuffer(void* data, int32 size) {
    const uint8* bytes = static_cast<const uint8*>(data);
    saveBuffer.insert(saveBuffer.end(), bytes, bytes + size);
}
extern "C" void stubLoadFromWorkBuffer(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
extern "C" void stubLoadFromWorkBuffer(void* data, int32 size) {
    std::memcpy(data, saveBuffer.data() + loadCursor, size);
    loadCursor += size;
}

extern "C" int32 stubGetInputType() asm("_ZN4CHID12GetInputTypeEv");
extern "C" int32 stubGetInputType() { return 0; }

extern "C" uint16* stubTextGet(void*, const char*)
    asm("_ZN5CText3GetEPKc");
extern "C" uint16* stubTextGet(void*, const char*) { return stubGxtString; }

extern "C" void stubInsertNumber(uint16*, int32, int32, int32, int32,
                                 int32, int32, uint16* out)
    asm("_ZN9CMessages20InsertNumberInStringEPtiiiiiiS0_");
extern "C" void stubInsertNumber(uint16*, int32, int32, int32, int32,
                                 int32, int32, uint16* out) {
    out[0] = 'X';
    out[1] = 0;
}
extern "C" void stubAsciiToGxt(const char* in, uint16* out)
    asm("_Z14AsciiToGxtCharPKcPt");
extern "C" void stubAsciiToGxt(const char* in, uint16* out) {
    while (*in)
        *out++ = static_cast<uint8>(*in++);
    *out = 0;
}

extern "C" void stubRgbaCtor(void* self, uint8 r, uint8 g, uint8 b,
                             uint8 a)
    asm("_ZN5CRGBAC1Ehhhh");
extern "C" void stubRgbaCtor(void* self, uint8 r, uint8 g, uint8 b,
                             uint8 a) {
    uint8* bytes = static_cast<uint8*>(self);
    bytes[0] = r; bytes[1] = g; bytes[2] = b; bytes[3] = a;
}

extern "C" bool stubCalcScreenCoors(const CVector&, CVector* screen,
                                    float* w, float* h, bool, bool)
    asm("_ZN7CSprite15CalcScreenCoorsERK5RwV3dPS0_PfS4_bb");
extern "C" bool stubCalcScreenCoors(const CVector&, CVector* screen,
                                    float* w, float* h, bool, bool) {
    *screen = CVector(100.0f, 200.0f, 0.0f);
    *w = 2.0f;
    *h = 3.0f;
    return true;
}

// CPickup externals (not yet reversed).
bool CPickup::Update(CPlayerPed*, CVehicle*, int32) {
    pickupUpdateCount++;
    return pickupUpdateResult;
}
void CPickup::ProcessGunShot(CVector*, CVector*) {
    processGunShotCount++;
}
void CPickup::GiveUsAPickUpObject(CObject** object, int32) {
    giveObjectCount++;
    *object = reinterpret_cast<CObject*>(fakeObject);
}
bool CPickup::PickUpShouldBeInvisible() { return false; }

// ---- weak stubs for symbols already reversed elsewhere ----
__attribute__((weak)) void stubWorldAdd(void*)
    asm("_ZN6CWorld3AddEP7CEntity");
__attribute__((weak)) void stubWorldAdd(void*) { worldAddCount++; }
__attribute__((weak)) void stubWorldRemove(void*)
    asm("_ZN6CWorld6RemoveEP7CEntity");
__attribute__((weak)) void stubWorldRemove(void*) { worldRemoveCount++; }
__attribute__((weak)) void stubClearBlip(int32, int32)
    asm("_ZN6CRadar18ClearBlipForEntityE9eBlipTypei");
__attribute__((weak)) void stubClearBlip(int32, int32) {
    clearBlipCount++;
}
__attribute__((weak)) float stubFindGroundZ(float, float, float z,
                                            bool* found, void**)
    asm("_ZN6CWorld21FindGroundZFor3DCoordEfffPbPP7CEntity");
__attribute__((weak)) float stubFindGroundZ(float, float, float z, bool* found,
                                            void**) {
    *found = true;
    return z - 1.0f;
}
__attribute__((weak)) bool stubLineOfSight(const CVector&,
                                            const CVector&, bool, bool,
                                            bool, bool, bool, bool, bool)
    asm("_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb");
__attribute__((weak)) bool stubLineOfSight(const CVector&, const CVector&,
                                            bool, bool, bool, bool, bool,
                                            bool, bool) {
    return true;
}
__attribute__((weak)) void* stubTestSphere(CVector, float, void*, bool,
                                            bool, bool, bool, bool, bool)
    asm("_ZN6CWorld22TestSphereAgainstWorldE7CVectorfP7CEntitybbbbbb");
__attribute__((weak)) void* stubTestSphere(CVector, float, void*, bool,
                                            bool, bool, bool, bool, bool) {
    return nullptr;
}
__attribute__((weak)) void stubAllocateMatrix(void* placeable)
    asm("_ZN10CPlaceable14AllocateMatrixEv");
__attribute__((weak)) void stubAllocateMatrix(void* placeable) {
    std::memset(fakeMatrix, 0, sizeof(fakeMatrix));
    *reinterpret_cast<void**>(static_cast<uint8*>(placeable) + 0x18) =
        fakeMatrix;
}
__attribute__((weak)) void stubUpdateMatrix(const void*, void*)
    asm("_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix");
__attribute__((weak)) void stubUpdateMatrix(const void*, void*) {}
__attribute__((weak)) void* stubFindTask(const void*, int32)
    asm("_ZNK16CPedIntelligence14FindTaskByTypeEi");
__attribute__((weak)) void* stubFindTask(const void*, int32) {
    return nullptr;
}
__attribute__((weak)) void* stubGetTaskJetPack(const void*)
    asm("_ZNK16CPedIntelligence14GetTaskJetPackEv");
__attribute__((weak)) void* stubGetTaskJetPack(const void*) {
    return jetPackTask ? fakeIntelligence : nullptr;
}
__attribute__((weak)) void* stubGetPad(int32) asm("_ZN4CPad6GetPadEi");
__attribute__((weak)) void* stubGetPad(int32) { return fakePed[0]; }
__attribute__((weak)) bool stubCollectJustDown(void*)
    asm("_ZN4CPad21CollectPickupJustDownEv");
__attribute__((weak)) bool stubCollectJustDown(void*) { return false; }
__attribute__((weak)) bool stubGetTarget(void*, bool)
    asm("_ZN4CPad9GetTargetEb");
__attribute__((weak)) bool stubGetTarget(void*, bool) { return false; }
__attribute__((weak)) void stubAudio(void*, int32 event, float, float)
    asm("_ZN12CAudioEngine24ReportFrontendAudioEventEiff");
__attribute__((weak)) void stubAudio(void*, int32 event, float, float) {
    audioEvent = event;
}
__attribute__((weak)) void stubResetSprint(void*)
    asm("_ZN10CPlayerPed17ResetSprintEnergyEv");
__attribute__((weak)) void stubResetSprint(void*) {}
__attribute__((weak)) void stubSetWanted(void*, int32 level)
    asm("_ZN10CPlayerPed14SetWantedLevelEi");
__attribute__((weak)) void stubSetWanted(void*, int32 level) {
    wantedLevelSet = level;
}
__attribute__((weak)) void stubIncrementStat(uint16 stat, float value)
    asm("_ZN6CStats13IncrementStatEtf");
__attribute__((weak)) void stubIncrementStat(uint16 stat, float value) {
    statValues[stat] += value;
}
__attribute__((weak)) float stubGetStatValue(uint16 stat)
    asm("_ZN6CStats12GetStatValueEt");
__attribute__((weak)) float stubGetStatValue(uint16 stat) {
    return statValues[stat];
}
__attribute__((weak)) void stubAddToHealth(uint32 value)
    asm("_ZN6CStats22UpdateStatsAddToHealthEj");
__attribute__((weak)) void stubAddToHealth(uint32 value) {
    healthStatAdded = value;
}
__attribute__((weak)) bool stubVisionFx()
    asm("_ZN12CPostEffects16IsVisionFXActiveEv");
__attribute__((weak)) bool stubVisionFx() { return false; }
__attribute__((weak)) float stubFindCamFov(void*)
    asm("_ZN7CCamera10FindCamFOVEv");
__attribute__((weak)) float stubFindCamFov(void*) { return 70.0f; }
__attribute__((weak)) bool stubSphereVisible(void*, const CVector&, float)
    asm("_ZN7CCamera15IsSphereVisibleERK7CVectorf");
__attribute__((weak)) bool stubSphereVisible(void*, const CVector&,
                                              float) {
    return true;
}
#define WEAK_STUB(mangled) \
    extern "C" __attribute__((weak)) void wstub_##mangled() \
        __asm__(#mangled); \
    extern "C" __attribute__((weak)) void wstub_##mangled() {}
WEAK_STUB(_ZN5CFont15SetProportionalEh)
WEAK_STUB(_ZN5CFont13SetBackgroundEhh)
WEAK_STUB(_ZN5CFont14SetOrientationEh)
WEAK_STUB(_ZN5CFont13SetCentreSizeEf)
WEAK_STUB(_ZN5CFont8SetColorE5CRGBA)
WEAK_STUB(_ZN5CFont12SetFontStyleEh)
WEAK_STUB(_ZN8CCoronas14RegisterCoronaEyP7CEntityhhhhRK7CVectorffhhhhhfbfbfbb)
WEAK_STUB(_ZN8CShadows17StoreStaticShadowEyhP9RwTextureP7CVectorffffshhhfffbf)
__attribute__((weak)) void stubFontSetScale(float scale)
    asm("_ZN5CFont8SetScaleEf");
__attribute__((weak)) void stubFontSetScale(float scale) {
    lastFontScale = scale;
}
__attribute__((weak)) void stubPrintString(float, float, uint16*)
    asm("_ZN5CFont11PrintStringEffPt");
__attribute__((weak)) void stubPrintString(float, float, uint16*) {
    printStringCount++;
}

// ---- helpers ----
template <typename T>
static T& At(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + offset);
}

alignas(8) static uint8 fakeEntity[0x400];
alignas(8) static uint8 fakeColModel[0x40];
alignas(8) static uint8 fakeModelInfo[0x80];
static void* fakeModelVtable[8];
static uint8 FakeModelType(void*) { return 4; }

static void ResetWorld() {
    std::memset(fakeObject, 0, sizeof(fakeObject));
    fakeVtable[1] = reinterpret_cast<void*>(&FakeDelete);
    *reinterpret_cast<void**>(fakeObject) = fakeVtable;
    std::memset(fakePed, 0, sizeof(fakePed));
    std::memset(fakePlayerData, 0, sizeof(fakePlayerData));
    std::memset(fakeWanted, 0, sizeof(fakeWanted));
    for (int i = 0; i < 2; i++) {
        At<void*>(fakePed[i], 0x538) = fakeIntelligence;
        At<void*>(fakePed[i], 0x540) = fakePlayerData;
        At<void*>(stubPlayers + i * 0x1D8, 0) = fakePed[i];
    }
    At<void*>(fakePlayerData, 0) = fakeWanted;
    At<int32>(fakeWanted, 0x2C) = 3;
    std::memset(stubTheCamera, 0, sizeof(stubTheCamera));
    At<CVector>(stubTheCamera, 0x08) = CVector(0, 0, 10);
    std::memset(fakeEntity, 0, sizeof(fakeEntity));
    At<CVector>(fakeEntity, 0x08) = CVector(1, 2, 10);
    std::memset(fakeColModel, 0, sizeof(fakeColModel));
    At<float>(fakeColModel, 0x0C) = 0.6f; // bounds max x
    At<float>(fakeColModel, 0x10) = 0.6f;
    At<float>(fakeColModel, 0x14) = 0.6f;
    std::memset(fakeModelInfo, 0, sizeof(fakeModelInfo));
    fakeModelVtable[5] = reinterpret_cast<void*>(&FakeModelType);
    *reinterpret_cast<void**>(fakeModelInfo) = fakeModelVtable;
    At<void*>(fakeModelInfo, 0x30) = fakeColModel;
    At<int32>(fakeModelInfo, 0x50) = 31; // weapon type for model
    for (int i = 0; i < 1024; i++)
        stubModelInfoPtrs[i] = fakeModelInfo;
    stubMiAdrenaline = 400; stubMiBodyArmour = 401; stubMiInfo = 402;
    stubMiHealth = 403; stubMiBonus = 404; stubMiBribe = 405;
    stubMiKillFrenzy = 406; stubMiCamera = 407; stubMiRevenue = 408;
    stubMiSaveGame = 409; stubMiProperty = 410;
    stubMiPropertyForSale = 411; stubMiClothes = 412; stubMiMoney = 413;
    stubMiOyster = 414; stubMiHorseShoe = 415;
    stubTimerMs = 100000;
    stubFrameCounter = 0;
    stubPlayerInFocus = 0;
    stubGameClockHours = 12;
    At<int32>(stubRsGlobal, 0x08) = 1280;
    std::memset(statValues, 0, sizeof(statValues));
    CPickups::Init();
}

int main() {
    ResetWorld();

    // Init state
    CHECK(CPickups::NumMessages == 0);
    CHECK(CPickups::DisplayHelpMessage == 10);
    CHECK(CPickups::aPickUps[0].ReferenceIndex == 1);
    CHECK(CPickups::aPickUps[619].Type == 0);

    // GenerateNewOne: money pickup near camera gets an object
    int32 money = CPickups::GenerateNewOne(CVector(1, 2, 10), 413, 8,
                                           50, 0, false, nullptr);
    CHECK((money & 0xFFFF) == 0);
    CHECK(CPickups::aPickUps[0].Type == 8);
    CHECK(CPickups::aPickUps[0].MonetaryValue == 50);
    CHECK(CPickups::aPickUps[0].RegenerationTime == 100000 + 30000);
    CHECK(CPickups::aPickUps[0].CoorsX == 8);
    CHECK(CPickups::aPickUps[0].bIsPickupNearby == 1);
    CHECK(CPickups::aPickUps[0].pObject != nullptr);
    CHECK(worldAddCount == 1);
    CHECK(CPickups::GetActualPickupIndex(money) == 0);
    CHECK(CPickups::GetActualPickupIndex(money ^ (5 << 16)) == -1);
    CHECK(CPickups::GetActualPickupIndex(-1) == -1);

    // Nautical mine type 11 is taken from the end, +1500 regen
    int32 mine = CPickups::GenerateNewOne(CVector(500, 500, 10), 999, 11,
                                          0, 0, false, nullptr);
    CHECK((mine & 0xFFFF) == 619);
    CHECK(CPickups::aPickUps[619].Type == 11);
    CHECK(CPickups::aPickUps[619].RegenerationTime == 100000 + 1500);
    CHECK(CPickups::aPickUps[619].bIsPickupNearby == 0);
    CHECK(CPickups::aPickUps[619].pObject == nullptr);
    // Land mine type 10 collapses to 9, forward slot
    CPickups::GenerateNewOne(CVector(500, 500, 10), 999, 10, 0, 0, false,
                             nullptr);
    CHECK(CPickups::aPickUps[1].Type == 9);

    // Property text index
    CPickups::GenerateNewOne(CVector(1, 2, 10), 410, 17, 0, 0, false,
                             const_cast<char*>("prop_4"));
    CHECK(CPickups::aPickUps[2].TextIndex == 2);

    // Weapon type generation + merge
    int32 weapon = CPickups::GenerateNewOne_WeaponType(
        CVector(1, 2, 10), static_cast<eWeaponType>(31), 2, 100, false,
        nullptr);
    CHECK(CPickups::aPickUps[weapon & 0xFFFF].MI == 1031);
    CHECK(CPickups::aPickUps[weapon & 0xFFFF].MonetaryValue == 100);
    CHECK(CPickups::TryToMerge_WeaponType(
        CVector(1, 2, 10), static_cast<eWeaponType>(31), 2, 50, false));
    CHECK(CPickups::aPickUps[weapon & 0xFFFF].MonetaryValue == 150);
    CHECK(!CPickups::TryToMerge_WeaponType(
        CVector(100, 100, 10), static_cast<eWeaponType>(31), 2, 50,
        false));

    // Model/weapon mapping
    CHECK(CPickups::ModelForWeapon(static_cast<eWeaponType>(31)) == 1031);
    CHECK(CPickups::WeaponForModel(401) == 48);
    CHECK(CPickups::WeaponForModel(403) == 47);
    CHECK(CPickups::WeaponForModel(400) == 48);
    CHECK(CPickups::WeaponForModel(370) == 47);
    CHECK(CPickups::WeaponForModel(-1) == 0);
    CHECK(CPickups::WeaponForModel(555) == 31);

    // Collected array + consumption
    CPickups::AddToCollectedPickupsArray(0);
    CHECK(CPickups::CollectedPickUpIndex == 1);
    CHECK(CPickups::IsPickUpPickedUp(money));
    CHECK(!CPickups::IsPickUpPickedUp(money)); // consumed

    // Unique index wrap quirk: 0xFFFE -> 2
    CPickups::aPickUps[3].ReferenceIndex = 0xFFFE;
    int32 wrapped = CPickups::GetNewUniquePickupIndex(3);
    CHECK((wrapped >> 16) == 2);
    CHECK(CPickups::GetUniquePickupIndex(3) == wrapped);

    // UpdateMoneyPerDay respects the reference index
    CPickups::UpdateMoneyPerDay(money, 777);
    CHECK(CPickups::aPickUps[0].MoneyPerDay == 777);
    CPickups::UpdateMoneyPerDay(money ^ (9 << 16), 1);
    CHECK(CPickups::aPickUps[0].MoneyPerDay == 777);

    // PassTime skips type 0 and 16
    CPickups::aPickUps[0].RegenerationTime = 5000;
    CPickups::aPickUps[1].Type = 16;
    CPickups::aPickUps[1].RegenerationTime = 5000;
    CPickups::PassTime(2000);
    CHECK(CPickups::aPickUps[0].RegenerationTime == 3000);
    CHECK(CPickups::aPickUps[1].RegenerationTime == 5000);
    CPickups::PassTime(99999);
    CHECK(CPickups::aPickUps[0].RegenerationTime == 0);

    // Detonate only type 12
    CPickups::aPickUps[5].Type = 12;
    CPickups::aPickUps[6].Type = 10;
    CVector a(0, 0, 0), b(1, 1, 1);
    CPickups::DetonateMinesHitByGunShot(&a, &b);
    CHECK(processGunShotCount == 1);

    // FindPickUpForThisObject fallback
    CHECK(CPickups::FindPickUpForThisObject(
              reinterpret_cast<CObject*>(fakeEntity)) ==
          &CPickups::aPickUps[0]);
    CHECK(CPickups::FindPickUpForThisObject(
              CPickups::aPickUps[0].pObject) == &CPickups::aPickUps[0]);

    // Bubble test (empty slots at origin count too)
    CHECK(CPickups::TestForPickupsInBubble(CVector(1, 2, 10), 1.0f));
    CHECK(!CPickups::TestForPickupsInBubble(CVector(50, 60, 70), 1.0f));

    // Jetpack gate
    jetPackTask = true;
    CHECK(!CPickups::PlayerCanPickUpThisWeaponTypeAtThisMoment(
        static_cast<eWeaponType>(31)));
    CHECK(CPickups::PlayerCanPickUpThisWeaponTypeAtThisMoment(
        static_cast<eWeaponType>(30)));
    jetPackTask = false;

    // RemovePickUp teardown
    int blipsBefore = clearBlipCount;
    CPickups::RemovePickUp(money);
    CHECK(CPickups::aPickUps[0].Type == 0);
    CHECK(CPickups::aPickUps[0].State == 1);
    CHECK(CPickups::aPickUps[0].pObject == nullptr);
    CHECK(clearBlipCount == blipsBefore + 1);
    CHECK(deleteObjectCount >= 1);

    // GivePlayerGoodies
    At<uint8>(stubPlayers, 0x18B) = 150;
    At<uint8>(stubPlayers, 0x18C) = 100;
    At<float>(fakePed[0], 0x6AC) = 40.0f;
    CHECK(CPickups::GivePlayerGoodiesWithPickUpMI(403, 0));
    CHECK_F(At<float>(fakePed[0], 0x6AC), 150.0f);
    CHECK(healthStatAdded == 110);
    CHECK(audioEvent == 8);
    CHECK(CPickups::GivePlayerGoodiesWithPickUpMI(401, 0));
    CHECK_F(At<float>(fakePed[0], 0x6B4), 100.0f);
    CHECK(CPickups::GivePlayerGoodiesWithPickUpMI(400, 0));
    CHECK((At<uint16>(fakePlayerData, 0x48) & 2) != 0);
    CHECK(At<uint32>(fakePlayerData, 0x50) == 120000);
    CHECK(CPickups::GivePlayerGoodiesWithPickUpMI(405, 0));
    CHECK(wantedLevelSet == 2);
    CHECK(!CPickups::GivePlayerGoodiesWithPickUpMI(999, 0));

    // Oyster completion
    statValues[243] = 49;
    statValues[244] = 50;
    CPickups::PickedUpOyster();
    CHECK(triggerCount >= 1);
    CHECK(std::strcmp(triggerKey, "OY_ALL") == 0);
    CHECK(At<int32>(stubPlayers, 0xF0) == 100100);

    // Horseshoe luck stat
    statValues[241] = 0;
    statValues[242] = 50;
    CPickups::PickedUpHorseShoe();
    CHECK_F(statValues[233], 20.0f);
    CHECK(std::strcmp(triggerKey, "HO_ONE") == 0);
    CHECK(triggerArg1 == 1 && triggerArg3 == 50);

    // PictureTaken removes the snapshot pickup
    CPickups::Init();
    CPickups::GenerateNewOne(CVector(1, 2, 10), 999, 20, 0, 0, false,
                             nullptr);
    statValues[231] = 0;
    statValues[232] = 50;
    CPickups::PictureTaken();
    CHECK(CPickups::aPickUps[0].Type == 0);
    CHECK(std::strcmp(triggerKey, "SN_ONE") == 0);

    // Spin matrix (money effects)
    At<void*>(fakeEntity, 0x18) = nullptr;
    CPickups::DoMoneyEffects(reinterpret_cast<CEntity*>(fakeEntity));
    float* matrix = static_cast<float*>(At<void*>(fakeEntity, 0x18));
    CHECK(matrix != nullptr);
    CHECK_F(matrix[10], 1.0f);
    CHECK_F(matrix[0] * matrix[0] + matrix[1] * matrix[1], 1.0f);

    // DoPickUpEffects message for a weapon pickup
    CPickups::Init();
    At<int16>(fakeEntity, 0x32) = 555;
    At<uint32>(fakeEntity, 0x1A4) = 0x04; // costs money
    At<uint8>(fakeEntity, 0x1A1) = 7;
    At<uint16>(fakeEntity, 0x1A2) = 20;
    CPickups::DoPickUpEffects(reinterpret_cast<CEntity*>(fakeEntity));
    CHECK(CPickups::NumMessages == 1);
    CHECK(CPickups::aMessages[0].WeaponType == 31);
    CHECK(CPickups::aMessages[0].MessageNumber == 7);
    CHECK(CPickups::aMessages[0].Amount == 100);
    CHECK(CPickups::aMessages[0].R == 254);
    CHECK(CPickups::aMessages[0].pGxtString == nullptr);

    // RenderPickUpText: amount message + insert-amount message
    CPickups::aMessages[1].Amount = 0;
    CPickups::aMessages[1].pGxtString = stubGxtString;
    CPickups::aMessages[1].bInsertAmountInString = 1;
    CPickups::aMessages[1].ScaleY = 60.0f;
    CPickups::NumMessages = 2;
    CPickups::RenderPickUpText();
    CHECK(printStringCount == 2);
    CHECK(CPickups::NumMessages == 0);
    CHECK_F(lastFontScale, 2.0f); // min(60/30, 1280/640)

    // Removal helpers
    CPickups::Init();
    CPickups::GenerateNewOne(CVector(1, 2, 10), 413, 8, 10, 0, false,
                             nullptr);
    CPickups::GenerateNewOne(CVector(1, 2, 10), 413, 2, 10, 0, false,
                             nullptr);
    CPickups::RemoveUnnecessaryPickups(CVector(1, 2, 10), 5.0f);
    CHECK(CPickups::aPickUps[0].Type == 0);
    CHECK(CPickups::aPickUps[1].Type == 2);
    CPickups::RemovePickUpsInArea(0, 2, 0, 4, 0, 20);
    CHECK(CPickups::aPickUps[1].Type == 0);
    CPickups::aPickUps[9].Type = 22;
    CPickups::RemoveMissionPickUps();
    CHECK(CPickups::aPickUps[9].Type == 0);
    CPickups::GenerateNewOne(CVector(1, 2, 10), 413, 8, 10, 0, false,
                             nullptr);
    CHECK(CPickups::aPickUps[0].pObject != nullptr);
    CPickups::RemovePickupObjects();
    CHECK(CPickups::aPickUps[0].pObject == nullptr);
    CHECK(CPickups::aPickUps[0].Type == 8); // type kept

    // CreateSomeMoney: 65 -> 7 rounds up to 8 pickups
    CPickups::Init();
    std::srand(1234);
    CPickups::CreateSomeMoney(CVector(1, 2, 10), 65);
    int moneyCount = 0;
    for (int i = 0; i < 620; i++)
        if (CPickups::aPickUps[i].Type == 8)
            moneyCount++;
    CHECK(moneyCount == 8);

    // CreatePickupCoorsCloseToCoors accepts a candidate
    float outX = 0, outY = 0, outZ = 0;
    CPickups::CreatePickupCoorsCloseToCoors(1, 2, 10, &outX, &outY, &outZ);
    CHECK_F(outZ, 9.5f);

    // Update: streaming + collection slice
    CPickups::Init();
    CPickups::GenerateNewOne(CVector(1, 2, 10), 413, 8, 10, 0, false,
                             nullptr);
    CPickups::aPickUps[0].bIsPickupNearby = 1;
    pickupUpdateResult = true;
    stubFrameCounter = 0; // slices start at index 0
    CPickups::Update();
    CHECK(pickupUpdateCount >= 1);
    CHECK(CPickups::CollectedPickUpIndex == 1);

    // Save/Load roundtrip
    CPickups::Init();
    CPickups::GenerateNewOne(CVector(3, 4, 10), 413, 8, 42, 7, false,
                             nullptr);
    CPickups::CollectedPickUpIndex = 5;
    CPickups::aPickUpsCollected[3] = 12345;
    saveBuffer.clear();
    CHECK(CPickups::Save());
    CHECK(saveBuffer.size() == 620 * 32 + 2 + 1 + 20 * 4);
    CPickups::Init();
    loadCursor = 0;
    CHECK(CPickups::Load());
    CHECK(CPickups::aPickUps[0].Type == 8);
    CHECK(CPickups::aPickUps[0].MonetaryValue == 42);
    CHECK(CPickups::aPickUps[0].MoneyPerDay == 7);
    CHECK(CPickups::aPickUps[0].CoorsX == 24);
    CHECK(CPickups::aPickUps[0].pObject == nullptr);
    CHECK(CPickups::CollectedPickUpIndex == 5);
    CHECK(CPickups::aPickUpsCollected[3] == 12345);

    if (failures == 0)
        std::printf("test_pickups: all checks passed\n");
    return failures ? 1 : 0;
}
