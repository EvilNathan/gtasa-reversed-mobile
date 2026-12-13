#include "Pickups.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <strings.h>

// CPickups reimplementation from the arm64 disassembly of the
// locked target build (see Pickups.h). Status: reversed, NOT
// verified on device.
//
// Externals whose classes are not reversed yet (or whose repo
// headers carry conflicting stand-ins) are reached through
// asm-label declarations carrying the original mangled names, and
// foreign struct fields through raw offsets copied from the
// disassembly (TERAMATI). Dedupe when those classes land:
// CWeaponInfo, CModelInfo, CWorld/CPlayerInfo, CPed/CPlayerPed,
// CPedIntelligence, CPad, CAudioEngine, CStats, CTask/
// CTaskSimpleJetPack, CEventScriptCommand/CEventGroup, CGarages,
// CShadows, CCoronas, CCamera, CPostEffects, CClock, CSprite,
// CFont/CRGBA, CMessages, CText, CHID, CRadar,
// CGenericGameStorage, CPlaceable/CSimpleTransform.

namespace pickupext {

// --- variables (original symbols) ---
extern uint32 TimerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE"); // 0xBDC558
extern uint32 FrameCounter asm("_ZN6CTimer14m_FrameCounterE");    // 0xBDC590
extern uint8 Players[] asm("_ZN6CWorld7PlayersE");                // 0xBDC738
extern uint8 PlayerInFocus asm("_ZN6CWorld13PlayerInFocusE");     // 0xBDCAE8
extern void* ModelInfoPtrs[] asm("_ZN10CModelInfo16ms_modelInfoPtrsE"); // 0xB666E0
extern uint8 GameClockHours asm("_ZN6CClock18ms_nGameClockHoursE");    // 0xBBBC1A
extern uint8 TheCamera[] asm("TheCamera");        // 0xBBA8D0
extern uint8 TheText[] asm("TheText");            // 0xCA0888
extern uint8 AudioEngine[] asm("AudioEngine");    // 0xBB65F8
extern int32 CollectPickupBuffer asm("CollectPickupBuffer"); // 0x9974DC
extern void* ShadowExplosionTex asm("gpShadowExplosionTex"); // 0xCEB1E8
extern char gString[] asm("gString");             // 0xBC0CE8
extern uint16 gGxtString[] asm("gGxtString");     // 0xCA1338
extern uint8 RsGlobal[] asm("RsGlobal");          // 0xC9B320

extern uint16 MI_PICKUP_ADRENALINE asm("MI_PICKUP_ADRENALINE"); // 0x886224
extern uint16 MI_PICKUP_BODYARMOUR asm("MI_PICKUP_BODYARMOUR"); // 0x886226
extern uint16 MI_PICKUP_INFO asm("MI_PICKUP_INFO");             // 0x886228
extern uint16 MI_PICKUP_HEALTH asm("MI_PICKUP_HEALTH");         // 0x88622A
extern uint16 MI_PICKUP_BONUS asm("MI_PICKUP_BONUS");           // 0x88622C
extern uint16 MI_PICKUP_BRIBE asm("MI_PICKUP_BRIBE");           // 0x88622E
extern uint16 MI_PICKUP_KILLFRENZY asm("MI_PICKUP_KILLFRENZY"); // 0x886230
extern uint16 MI_PICKUP_CAMERA asm("MI_PICKUP_CAMERA");         // 0x886232
extern uint16 MI_PICKUP_REVENUE asm("MI_PICKUP_REVENUE");       // 0x886236
extern uint16 MI_PICKUP_SAVEGAME asm("MI_PICKUP_SAVEGAME");     // 0x886238
extern uint16 MI_PICKUP_PROPERTY asm("MI_PICKUP_PROPERTY");     // 0x88623A
extern uint16 MI_PICKUP_PROPERTY_FORSALE
    asm("MI_PICKUP_PROPERTY_FORSALE");                          // 0x88623C
extern uint16 MI_PICKUP_CLOTHES asm("MI_PICKUP_CLOTHES");       // 0x88623E
extern uint16 MI_MONEY asm("MI_MONEY");                         // 0x886214
extern uint16 MI_OYSTER asm("MI_OYSTER");                       // 0x886300
extern uint16 MI_HORSESHOE asm("MI_HORSESHOE");                 // 0x886302

// --- functions (original symbols) ---
void WorldAdd(void*) asm("_ZN6CWorld3AddEP7CEntity");
void WorldRemove(void*) asm("_ZN6CWorld6RemoveEP7CEntity");
void ClearBlipForEntity(int32, int32)
    asm("_ZN6CRadar18ClearBlipForEntityE9eBlipTypei");
void* GetWeaponInfo(eWeaponType, int8)
    asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
void* FindPlayerPed(int32) asm("_Z13FindPlayerPedi");
void* FindPlayerVehicle(int32, bool) asm("_Z17FindPlayerVehicleib");
CVector FindPlayerCoors(int32) asm("_Z15FindPlayerCoorsi");
void* FindTaskByType(const void*, int32)
    asm("_ZNK16CPedIntelligence14FindTaskByTypeEi");
void* GetTaskJetPack(const void*)
    asm("_ZNK16CPedIntelligence14GetTaskJetPackEv");
void* GetPad(int32) asm("_ZN4CPad6GetPadEi");
bool CollectPickupJustDown(void*) asm("_ZN4CPad21CollectPickupJustDownEv");
bool GetTarget(void*, bool) asm("_ZN4CPad9GetTargetEb");
void ReportFrontendAudioEvent(void*, int32, float, float)
    asm("_ZN12CAudioEngine24ReportFrontendAudioEventEiff");
void ResetSprintEnergy(void*) asm("_ZN10CPlayerPed17ResetSprintEnergyEv");
void SetWantedLevel(void*, int32) asm("_ZN10CPlayerPed14SetWantedLevelEi");
void IncrementStat(uint16, float) asm("_ZN6CStats13IncrementStatEtf");
float GetStatValue(uint16) asm("_ZN6CStats12GetStatValueEt");
void UpdateStatsAddToHealth(uint32)
    asm("_ZN6CStats22UpdateStatsAddToHealthEj");
void* TaskOperatorNew(std::size_t) asm("_ZN5CTasknwEm");
void JetPackCtor(void*, const CVector*, float, int32, void*)
    asm("_ZN18CTaskSimpleJetPackC1EPK7CVectorfiP7CEntity");
void EventScriptCommandCtor(void*, int32, void*, bool)
    asm("_ZN19CEventScriptCommandC1EiP5CTaskb");
void EventScriptCommandDtor(void*) asm("_ZN19CEventScriptCommandD1Ev");
void EventGroupAdd(void*, void*, bool) asm("_ZN11CEventGroup3AddER6CEventb");
void TriggerMessage(char*, int16, int32, int16)
    asm("_ZN8CGarages14TriggerMessageEPcsts");
void StoreStaticShadow(uint64, uint8, void*, CVector*, float, float,
                       float, float, int16, uint8, uint8, uint8, float,
                       float, float, bool, float)
    asm("_ZN8CShadows17StoreStaticShadowEyhP9RwTextureP7CVectorffffshhhfffbf");
void RegisterCorona(uint64, void*, uint8, uint8, uint8, uint8,
                    const CVector&, float, float, uint8, uint8, uint8,
                    uint8, uint8, float, bool, float, bool, float, bool,
                    bool)
    asm("_ZN8CCoronas14RegisterCoronaEyP7CEntityhhhhRK7CVectorffhhhhhfbfbfbb");
void AllocateMatrix(void*) asm("_ZN10CPlaceable14AllocateMatrixEv");
void UpdateMatrix(const void*, void*)
    asm("_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix");
float FindCamFOV(void*) asm("_ZN7CCamera10FindCamFOVEv");
bool IsSphereVisible(void*, const CVector&, float)
    asm("_ZN7CCamera15IsSphereVisibleERK7CVectorf");
bool IsVisionFXActive() asm("_ZN12CPostEffects16IsVisionFXActiveEv");
bool CalcScreenCoors(const CVector&, CVector*, float*, float*, bool, bool)
    asm("_ZN7CSprite15CalcScreenCoorsERK5RwV3dPS0_PfS4_bb");
void FontSetProportional(uint8) asm("_ZN5CFont15SetProportionalEh");
void FontSetBackground(uint8, uint8) asm("_ZN5CFont13SetBackgroundEhh");
void FontSetScale(float) asm("_ZN5CFont8SetScaleEf");
void FontSetOrientation(uint8) asm("_ZN5CFont14SetOrientationEh");
void FontSetCentreSize(float) asm("_ZN5CFont13SetCentreSizeEf");
void FontSetColor(uint32) asm("_ZN5CFont8SetColorE5CRGBA");
void FontSetFontStyle(uint8) asm("_ZN5CFont12SetFontStyleEh");
void FontPrintString(float, float, uint16*)
    asm("_ZN5CFont11PrintStringEffPt");
void RGBACtor(void*, uint8, uint8, uint8, uint8)
    asm("_ZN5CRGBAC1Ehhhh");
void InsertNumberInString(uint16*, int32, int32, int32, int32, int32,
                          int32, uint16*)
    asm("_ZN9CMessages20InsertNumberInStringEPtiiiiiiS0_");
void AsciiToGxtChar(const char*, uint16*) asm("_Z14AsciiToGxtCharPKcPt");
uint16* TextGet(void*, const char*) asm("_ZN5CText3GetEPKc");
int32 GetInputType() asm("_ZN4CHID12GetInputTypeEv");
float FindGroundZFor3DCoord(float, float, float, bool*, void**)
    asm("_ZN6CWorld21FindGroundZFor3DCoordEfffPbPP7CEntity");
bool GetIsLineOfSightClear(const CVector&, const CVector&, bool, bool,
                           bool, bool, bool, bool, bool)
    asm("_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb");
void* TestSphereAgainstWorld(CVector, float, void*, bool, bool, bool,
                             bool, bool, bool)
    asm("_ZN6CWorld22TestSphereAgainstWorldE7CVectorfP7CEntitybbbbbb");
void SaveToWorkBuffer(void*, int32)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void LoadFromWorkBuffer(void*, int32)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");

} // namespace pickupext
using namespace pickupext;

CPickup CPickups::aPickUps[620];
CPickupMessage CPickups::aMessages[16];
uint16 CPickups::NumMessages;
int32 CPickups::aPickUpsCollected[20];
uint16 CPickups::CollectedPickUpIndex;
bool CPickups::bPickUpcamActivated;
CEntity* CPickups::pPlayerVehicle;
CVector CPickups::StaticCamCoors;
uint32 CPickups::StaticCamStartTime;
int32 CPickups::PlayerOnWeaponPickup;
uint8 CPickups::DisplayHelpMessage = 10;

namespace {

constexpr int32 MAX_PICKUPS = 620;

// Foreign-field access by raw offset (TERAMATI from disassembly).
template <typename T>
T& At(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + offset);
}
template <typename T>
T& At(const void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(const_cast<uint8*>(
                                     static_cast<const uint8*>(base)) +
                                 offset);
}

// CPlaceable position: matrix (+0x18) pos at +0x30 when a matrix
// exists, else the CSimpleTransform pos at +0x08.
CVector& PlaceablePos(void* placeable) {
    void* matrix = At<void*>(placeable, 0x18);
    return matrix ? At<CVector>(matrix, 0x30)
                  : At<CVector>(placeable, 0x08);
}

// CPlaceable::GetMatrix() inline in the original: allocate on
// first use, then the caller writes basis vectors directly.
float* EnsureMatrix(void* placeable) {
    if (!At<void*>(placeable, 0x18)) {
        AllocateMatrix(placeable);
        UpdateMatrix(static_cast<uint8*>(placeable) + 0x08,
                     At<void*>(placeable, 0x18));
    }
    return static_cast<float*>(At<void*>(placeable, 0x18));
}

// Spinning pickup basis: right/up rotated about z, at = (0,0,scale).
void SetSpinMatrix(void* entity, float cosA, float sinA, float scale) {
    float* m = EnsureMatrix(entity);
    m[0] = cosA * scale;  // right.x
    m[1] = sinA * scale;  // right.y
    m[2] = 0.0f;          // right.z
    m[4] = -sinA * scale; // up.x
    m[5] = cosA * scale;  // up.y
    m[6] = 0.0f;          // up.z
    m[8] = 0.0f;          // at.x
    m[9] = 0.0f;          // at.y
    m[10] = scale;        // at.z
}

// Remove + scalar-deleting-destructor (vtable slot 1) the pickup
// object, exactly as the original open-codes it everywhere.
void DeletePickUpObject(CPickup& pickup) {
    if (pickup.pObject) {
        WorldRemove(pickup.pObject);
        if (pickup.pObject) {
            void** vtable = At<void**>(pickup.pObject, 0);
            reinterpret_cast<void (*)(void*)>(vtable[1])(pickup.pObject);
        }
        pickup.pObject = nullptr;
    }
}

// The full slot teardown used by ReInit/RemovePickUp/area/mission
// removal: clear radar blip, delete object, Type = 0, State = 1.
void RemovePickUpSlot(int32 index) {
    CPickup& pickup = CPickups::aPickUps[index];
    ClearBlipForEntity(7, index | (pickup.ReferenceIndex << 16));
    DeletePickUpObject(pickup);
    pickup.Type = PICKUP_NONE;
    pickup.State = 1;
}

float Dist3D(const CVector& a, float bx, float by, float bz) {
    float dx = a.x - bx;
    float dy = a.y - by;
    float dz = a.z - bz;
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}

float PickupDist3D(const CPickup& pickup, const CVector& pos) {
    return Dist3D(pos, pickup.CoorsX * 0.125f, pickup.CoorsY * 0.125f,
                  pickup.CoorsZ * 0.125f);
}

// CPlayerInfo (stride 0x1D8): m_pPed +0x00, money +0xF0,
// max health/armour bytes +0x18B/+0x18C (TERAMATI).
uint8* PlayerInfo(int32 index) {
    return Players + index * 0x1D8;
}
void* PlayerPed(int32 index) {
    return At<void*>(PlayerInfo(index), 0x00);
}

void FrontendAudio(int32 event) {
    ReportFrontendAudioEvent(AudioEngine, event, 0.0f, 1.0f);
}

} // namespace

// 0x3E4114
void CPickups::Init() {
    NumMessages = 0;
    for (int32 i = 0; i < MAX_PICKUPS; i++) {
        aPickUps[i].Type = PICKUP_NONE;
        aPickUps[i].ReferenceIndex = 1;
        aPickUps[i].pObject = nullptr;
    }
    std::memset(aPickUpsCollected, 0, sizeof(aPickUpsCollected));
    CollectedPickUpIndex = 0;
    DisplayHelpMessage = 10;
}

// 0x3E418C. Quirk TERAMATI: NumMessages is zeroed twice and the
// slot reset loop of Init runs again after the teardown loop.
void CPickups::ReInit() {
    NumMessages = 0;
    for (int32 i = 0; i < MAX_PICKUPS; i++) {
        if (aPickUps[i].Type != PICKUP_NONE) {
            ClearBlipForEntity(
                7, i | (aPickUps[i].ReferenceIndex << 16));
            DeletePickUpObject(aPickUps[i]);
            aPickUps[i].Type = PICKUP_NONE;
            aPickUps[i].State = 1;
        }
    }
    NumMessages = 0;
    for (int32 i = 0; i < MAX_PICKUPS; i++) {
        aPickUps[i].Type = PICKUP_NONE;
        aPickUps[i].ReferenceIndex = 1;
        aPickUps[i].pObject = nullptr;
    }
    std::memset(aPickUpsCollected, 0, sizeof(aPickUpsCollected));
    CollectedPickUpIndex = 0;
    DisplayHelpMessage = 10;
}

// 0x3E6440
void CPickups::AddToCollectedPickupsArray(int32 index) {
    aPickUpsCollected[CollectedPickUpIndex] =
        index | (aPickUps[index].ReferenceIndex << 16);
    CollectedPickUpIndex =
        CollectedPickUpIndex + 1 > 19 ? 0 : CollectedPickUpIndex + 1;
}

// 0x3E6860. Quirk TERAMATI: the reference index wraps to 2, not 1
// (csinc on the constant 1).
int32 CPickups::GetNewUniquePickupIndex(int32 index) {
    uint16 ref = aPickUps[index].ReferenceIndex;
    ref = ref >= 0xFFFE ? 2 : ref + 1;
    aPickUps[index].ReferenceIndex = ref;
    return index | (ref << 16);
}

// 0x3E73C8
int32 CPickups::GetUniquePickupIndex(int32 index) {
    return index | (aPickUps[index].ReferenceIndex << 16);
}

// 0x3E6CAC
int32 CPickups::GetActualPickupIndex(int32 index) {
    if (index == -1)
        return -1;
    int32 actual = index & 0xFFFF;
    return (index >> 16) == aPickUps[actual].ReferenceIndex ? actual : -1;
}

// 0x3E6CDC
void CPickups::UpdateMoneyPerDay(int32 index, uint16 moneyPerDay) {
    int32 actual = GetActualPickupIndex(index);
    if (actual != -1)
        aPickUps[actual].MoneyPerDay = moneyPerDay;
}

// 0x3E6908. CWeaponInfo::m_nModelId at +0x0C (TERAMATI).
int32 CPickups::ModelForWeapon(eWeaponType weaponType) {
    return At<int32>(GetWeaponInfo(weaponType, 1), 0x0C);
}

// 0x3E6A0C
eWeaponType CPickups::WeaponForModel(int32 modelId) {
    if (modelId == MI_PICKUP_BODYARMOUR)
        return static_cast<eWeaponType>(48);
    if (modelId == MI_PICKUP_HEALTH)
        return static_cast<eWeaponType>(47);
    if (modelId == MI_PICKUP_ADRENALINE)
        return static_cast<eWeaponType>(48);
    if (modelId == -1)
        return static_cast<eWeaponType>(0);
    if (modelId == 370)
        return static_cast<eWeaponType>(47);
    void* modelInfo = ModelInfoPtrs[modelId];
    void** vtable = At<void**>(modelInfo, 0);
    // CBaseModelInfo virtual slot 5: model type (TERAMATI).
    uint8 modelType = reinterpret_cast<uint8 (*)(void*)>(vtable[5])(
        modelInfo);
    if (modelType == 4)
        return static_cast<eWeaponType>(At<int32>(modelInfo, 0x50));
    return static_cast<eWeaponType>(0);
}

// 0x3E6AB4. Quirk TERAMATI: a matched entry is consumed (zeroed).
bool CPickups::IsPickUpPickedUp(int32 index) {
    for (int32 i = 0; i < 20; i++) {
        if (aPickUpsCollected[i] == index) {
            aPickUpsCollected[i] = 0;
            return true;
        }
    }
    return false;
}

// 0x3E6C0C
void CPickups::RemovePickUp(int32 index) {
    int32 actual = GetActualPickupIndex(index);
    if (actual != -1)
        RemovePickUpSlot(actual);
}

// 0x3E6D18. Only nautical mines (type 12) react to gunshots.
void CPickups::DetonateMinesHitByGunShot(CVector* start, CVector* end) {
    for (int32 i = 0; i < MAX_PICKUPS; i++) {
        if (aPickUps[i].Type == PICKUP_NAUTICAL_MINE_ACTIVE)
            aPickUps[i].ProcessGunShot(start, end);
    }
}

// 0x3E936C. Types 0 and 16 (asset revenue) never count down
// (the original tests (Type | 0x10) != 0x10).
void CPickups::PassTime(uint32 time) {
    for (int32 i = 0; i < MAX_PICKUPS; i++) {
        uint8 type = aPickUps[i].Type;
        if (type == PICKUP_NONE || type == PICKUP_ASSET_REVENUE)
            continue;
        uint32 regen = aPickUps[i].RegenerationTime;
        aPickUps[i].RegenerationTime = regen > time ? regen - time : 0;
    }
}

// 0x3E7F20. Quirk TERAMATI: returns &aPickUps[0] when not found,
// never nullptr.
CPickup* CPickups::FindPickUpForThisObject(CObject* object) {
    for (int32 i = 0; i < MAX_PICKUPS; i++) {
        if (aPickUps[i].Type != PICKUP_NONE &&
            aPickUps[i].pObject == object)
            return &aPickUps[i];
    }
    return &aPickUps[0];
}

// 0x3E911C. Quirk TERAMATI: empty slots are tested too, so a
// bubble around the origin matches a cleared pickup.
bool CPickups::TestForPickupsInBubble(CVector pos, float radius) {
    for (int32 i = 0; i < MAX_PICKUPS; i++) {
        if (PickupDist3D(aPickUps[i], pos) < radius)
            return true;
    }
    return false;
}

// 0x3E6EEC. WeaponInfo flag byte +0x18 bit 1 (TERAMATI) allows
// pickup even on a jetpack.
bool CPickups::PlayerCanPickUpThisWeaponTypeAtThisMoment(
    eWeaponType weaponType) {
    void* info = GetWeaponInfo(weaponType, 1);
    if (At<uint8>(info, 0x18) & 0x02)
        return true;
    void* ped = FindPlayerPed(-1);
    return GetTaskJetPack(At<void*>(ped, 0x538)) == nullptr;
}

// 0x3E6488
int32 CPickups::GenerateNewOne(CVector pos, uint32 modelId, uint8 type,
                               uint32 value, uint32 moneyPerDay,
                               bool isEmpty, char* message) {
    int32 index = -1;
    if (type == PICKUP_NAUTICAL_MINE_INACTIVE ||
        type == PICKUP_FLOATINGPACKAGE || isEmpty) {
        // Mines/packages/empty weapons take slots from the end.
        for (int32 i = MAX_PICKUPS - 1; i >= 0; i--) {
            if (aPickUps[i].Type == PICKUP_NONE) {
                index = i;
                break;
            }
        }
    }
    if (index == -1) {
        for (int32 i = 0; i < MAX_PICKUPS; i++) {
            if (aPickUps[i].Type == PICKUP_NONE) {
                index = i;
                break;
            }
        }
    }
    if (index == -1) {
        // Steal a money pickup, then a once/once-timeout pickup.
        // Quirk TERAMATI: the stolen slot's radar blip is not
        // cleared here.
        for (int32 i = 0; i < MAX_PICKUPS && index == -1; i++) {
            if (aPickUps[i].Type == PICKUP_MONEY)
                index = i;
        }
        for (int32 i = 0; i < MAX_PICKUPS && index == -1; i++) {
            if ((aPickUps[i].Type & ~1) == PICKUP_ONCE_TIMEOUT)
                index = i;
        }
        if (index == -1)
            return -1;
        DeletePickUpObject(aPickUps[index]);
    }

    CPickup& pickup = aPickUps[index];
    pickup.Type = type;
    pickup.MonetaryValue = static_cast<int32>(value);
    pickup.RegenerationTime = TimerMs;
    pickup.MoneyPerDay = static_cast<uint16>(moneyPerDay);
    pickup.CurrentValue = 0.0f;
    pickup.State = 0;
    pickup.bNoAmmo = isEmpty ? 1 : 0;
    pickup.bHelpMessageDisplayed = 0;

    switch (type) {
    case PICKUP_ONCE_TIMEOUT:
        pickup.RegenerationTime = TimerMs + 20000;
        break;
    case PICKUP_ONCE_TIMEOUT_SLOW:
        pickup.RegenerationTime = TimerMs + 120000;
        break;
    case PICKUP_MONEY:
        pickup.RegenerationTime = TimerMs + 30000;
        break;
    case PICKUP_MINE_INACTIVE:
    case PICKUP_MINE_ACTIVE:
        pickup.Type = PICKUP_MINE_INACTIVE;
        pickup.RegenerationTime = TimerMs + 1500;
        break;
    case PICKUP_NAUTICAL_MINE_INACTIVE:
    case PICKUP_NAUTICAL_MINE_ACTIVE:
        pickup.Type = PICKUP_NAUTICAL_MINE_INACTIVE;
        pickup.RegenerationTime = TimerMs + 1500;
        break;
    default:
        break;
    }

    pickup.MI = static_cast<uint16>(modelId);

    // Property text index from the message key (TERAMATI strings).
    uint8 textIndex = 0;
    if (message) {
        if (strcasecmp("PROP_3", message) == 0 ||
            strcasecmp("PROP_3X", message) == 0)
            textIndex = 1;
        else if (strcasecmp("PROP_4", message) == 0)
            textIndex = 2;
    }
    pickup.TextIndex = textIndex;

    pickup.CoorsX = static_cast<int16>(pos.x * 8.0f);
    pickup.CoorsY = static_cast<int16>(pos.y * 8.0f);
    pickup.CoorsZ = static_cast<int16>(pos.z * 8.0f);

    CVector& camPos = PlaceablePos(TheCamera);
    float dx = camPos.x - pickup.CoorsX * 0.125f;
    float dy = camPos.y - pickup.CoorsY * 0.125f;
    bool nearby = std::sqrt(dx * dx + dy * dy) < 100.0f;
    pickup.bIsPickupNearby = nearby ? 1 : 0;

    pickup.pObject = nullptr;
    if (nearby) {
        // &pObject is unaligned in the original layout; go through
        // a byte offset so the compiler does not assume alignment.
        pickup.GiveUsAPickUpObject(
            reinterpret_cast<CObject**>(
                reinterpret_cast<uint8*>(&pickup) + 0x04),
            -1);
        if (pickup.pObject)
            WorldAdd(pickup.pObject);
    }
    return GetNewUniquePickupIndex(index);
}

// 0x3E6890
int32 CPickups::GenerateNewOne_WeaponType(CVector pos,
                                          eWeaponType weaponType,
                                          uint8 type, uint32 ammo,
                                          bool isEmpty, char* message) {
    return GenerateNewOne(pos, ModelForWeapon(weaponType), type, ammo, 0,
                          isEmpty, message);
}

// 0x3E6924. The isEmpty argument is unused in the original.
bool CPickups::TryToMerge_WeaponType(CVector pos,
                                     eWeaponType weaponType, uint8 type,
                                     uint32 ammo, bool /*isEmpty*/) {
    int32 modelId = ModelForWeapon(weaponType);
    for (int32 i = 0; i < MAX_PICKUPS; i++) {
        CPickup& pickup = aPickUps[i];
        if (pickup.Type == type && pickup.MI == modelId &&
            PickupDist3D(pickup, pos) < 5.5f) {
            pickup.MonetaryValue += static_cast<int32>(ammo);
            return true;
        }
    }
    return false;
}

// 0x3E4308
void CPickups::Update() {
    // Stream pickup objects in/out around the camera, a 1/32
    // slice of the array per frame.
    uint32 frame = FrameCounter;
    int32 start = static_cast<int32>(((frame & 31) * MAX_PICKUPS) >> 5);
    int32 end = static_cast<int32>((((frame & 31) * MAX_PICKUPS) +
                                    MAX_PICKUPS) >>
                                   5);
    for (int32 i = start; i < end; i++) {
        CPickup& pickup = aPickUps[i];
        if (pickup.Type == PICKUP_NONE)
            continue;
        CVector& camPos = PlaceablePos(TheCamera);
        float dx = camPos.x - pickup.CoorsX * 0.125f;
        float dy = camPos.y - pickup.CoorsY * 0.125f;
        if (std::sqrt(dx * dx + dy * dy) < 100.0f) {
            pickup.bIsPickupNearby = 1;
            if (!pickup.State && !pickup.pObject) {
                pickup.GiveUsAPickUpObject(
                    reinterpret_cast<CObject**>(
                        reinterpret_cast<uint8*>(&pickup) + 0x04),
                    -1);
                if (pickup.pObject)
                    WorldAdd(pickup.pObject);
            }
        } else {
            pickup.bIsPickupNearby = 0;
            DeletePickUpObject(pickup);
        }
    }

    if (CollectPickupJustDown(GetPad(0)))
        CollectPickupBuffer = 6;
    else
        CollectPickupBuffer =
            CollectPickupBuffer > 0 ? CollectPickupBuffer - 1 : 0;
    if (PlayerOnWeaponPickup != 0)
        PlayerOnWeaponPickup =
            PlayerOnWeaponPickup > 0 ? PlayerOnWeaponPickup - 1 : 0;
    if (GetTarget(GetPad(0), false))
        CollectPickupBuffer = 0;

    // A player whose ped is in a jetpack-ish task (701) or the
    // enter/exit task (1600) does not collect pickups. Quirk
    // TERAMATI: the second player's flag is computed from the
    // FIRST player's ped tasks; only the existence of player 2's
    // ped gates it. Task ids are raw numbers, names BELUM
    // TERBUKTI from this batch.
    void* intelligence = At<void*>(PlayerPed(0), 0x538);
    bool player1CanCollect =
        !FindTaskByType(intelligence, 701) &&
        !FindTaskByType(intelligence, 1600);
    bool player2CanCollect = PlayerPed(1) && player1CanCollect;

    // Collect nearby pickups, a 1/6 slice of the array per frame.
    int32 slice = static_cast<int32>(frame % 6);
    start = slice * MAX_PICKUPS / 6;
    end = (slice * MAX_PICKUPS + MAX_PICKUPS) / 6;
    for (int32 i = start; i < end; i++) {
        CPickup& pickup = aPickUps[i];
        if (pickup.Type == PICKUP_NONE || !pickup.bIsPickupNearby)
            continue;
        bool collected = false;
        if (player1CanCollect) {
            collected = pickup.Update(
                static_cast<CPlayerPed*>(FindPlayerPed(-1)),
                static_cast<CVehicle*>(FindPlayerVehicle(-1, false)),
                PlayerInFocus);
        } else if (player2CanCollect) {
            collected = pickup.Update(
                static_cast<CPlayerPed*>(FindPlayerPed(1)),
                static_cast<CVehicle*>(FindPlayerVehicle(1, false)), 1);
        }
        if (collected)
            AddToCollectedPickupsArray(i);
    }
}

// 0x3E7098
bool CPickups::GivePlayerGoodiesWithPickUpMI(uint16 modelId,
                                             int32 playerIndex) {
    // Quirk TERAMATI: the ped is resolved through PlayerInFocus
    // when playerIndex <= 0, but the max health/armour bytes are
    // read from Players[playerIndex] unresolved.
    int32 index = playerIndex > 0 ? playerIndex : PlayerInFocus;
    void* ped = PlayerPed(index);

    if (modelId == MI_PICKUP_ADRENALINE) {
        void* playerData = At<void*>(ped, 0x540);
        At<uint16>(playerData, 0x48) |= 0x02;
        At<uint32>(playerData, 0x50) = TimerMs + 20000;
        ResetSprintEnergy(ped);
        FrontendAudio(9);
        return true;
    }
    if (modelId == MI_PICKUP_BODYARMOUR) {
        At<float>(ped, 0x6B4) =
            static_cast<float>(At<uint8>(PlayerInfo(playerIndex), 0x18C));
        FrontendAudio(10);
        return true;
    }
    if (modelId == MI_PICKUP_INFO) {
        FrontendAudio(11);
        return true;
    }
    if (modelId == MI_PICKUP_HEALTH) {
        float maxHealth =
            static_cast<float>(At<uint8>(PlayerInfo(playerIndex), 0x18B));
        UpdateStatsAddToHealth(
            static_cast<uint32>(maxHealth - At<float>(ped, 0x6AC)));
        At<float>(ped, 0x6AC) = maxHealth;
        FrontendAudio(8);
        return true;
    }
    if (modelId == MI_PICKUP_BONUS) {
        FrontendAudio(11);
        return true;
    }
    if (modelId == MI_PICKUP_BRIBE) {
        void* player = FindPlayerPed(0);
        void* wanted = At<void*>(At<void*>(FindPlayerPed(-1), 0x540), 0);
        int32 level = At<int32>(wanted, 0x2C);
        SetWantedLevel(player, level < 1 ? 0 : level - 1);
        IncrementStat(182, 1.0f);
        FrontendAudio(11);
        return true;
    }
    if (modelId == MI_PICKUP_KILLFRENZY) {
        FrontendAudio(11);
        return true;
    }
    if (modelId == 370) { // jetpack
        void* task = TaskOperatorNew(0x90);
        JetPackCtor(task, nullptr, 10.0f, 0, nullptr);
        // CEventScriptCommand on the stack; exact size BELUM
        // TERBUKTI from this batch, buffer is oversized.
        alignas(8) uint8 event[0x80];
        EventScriptCommandCtor(event, 3, task, false);
        EventGroupAdd(static_cast<uint8*>(At<void*>(ped, 0x538)) + 0xC8,
                      event, false);
        FrontendAudio(11);
        EventScriptCommandDtor(event);
        return true;
    }
    if (modelId == MI_OYSTER) {
        PickedUpOyster();
        return true;
    }
    if (modelId == MI_HORSESHOE) {
        PickedUpHorseShoe();
        return true;
    }
    return false;
}

namespace {

// Shared collectable tail: audio, stat, +100 money, completion
// message and +100000 on the last one (oyster; horseshoe and
// snapshot open-code variants with different ordering).
void CollectableCollected(uint16 statCollected, uint16 statTotal,
                          char* allKey, char* oneKey) {
    IncrementStat(statCollected, 1.0f);
    At<int32>(PlayerInfo(0), 0xF0) += 100;
    if (GetStatValue(statCollected) == GetStatValue(statTotal)) {
        TriggerMessage(allKey, -1, 5000, -1);
        At<int32>(PlayerInfo(0), 0xF0) += 100000;
    } else {
        TriggerMessage(oneKey,
                       static_cast<int16>(GetStatValue(statCollected)),
                       5000,
                       static_cast<int16>(GetStatValue(statTotal)));
    }
}

} // namespace

// 0x3E9198
void CPickups::PickedUpOyster() {
    FrontendAudio(13);
    CollectableCollected(243, 244, const_cast<char*>("OY_ALL"),
                         const_cast<char*>("OY_ONE"));
}

// 0x3E9274. Quirk TERAMATI: also adds 1000/total to the luck stat
// (233) before the shared tail.
void CPickups::PickedUpHorseShoe() {
    FrontendAudio(13);
    IncrementStat(241, 1.0f);
    IncrementStat(233, 1000.0f / GetStatValue(242));
    At<int32>(PlayerInfo(0), 0xF0) += 100;
    if (GetStatValue(241) == GetStatValue(242)) {
        TriggerMessage(const_cast<char*>("HO_ALL"), -1, 5000, -1);
        At<int32>(PlayerInfo(0), 0xF0) += 100000;
    } else {
        TriggerMessage(const_cast<char*>("HO_ONE"),
                       static_cast<int16>(GetStatValue(241)), 5000,
                       static_cast<int16>(GetStatValue(242)));
    }
}

// 0x3E93BC
void CPickups::PictureTaken() {
    int32 best = -1;
    float bestDist = 999999.875f; // .rodata TERAMATI
    CVector& camPos = PlaceablePos(TheCamera);
    for (int32 i = 0; i < MAX_PICKUPS; i++) {
        CPickup& pickup = aPickUps[i];
        if (pickup.Type != PICKUP_SNAPSHOT)
            continue;
        CVector pos(pickup.CoorsX * 0.125f, pickup.CoorsY * 0.125f,
                    pickup.CoorsZ * 0.125f);
        float dist = Dist3D(camPos, pos.x, pos.y, pos.z);
        if (dist >= (90.0f / FindCamFOV(TheCamera)) * 20.0f)
            continue;
        if (IsSphereVisible(TheCamera, pos, 0.2f) && dist < bestDist) {
            best = i;
            bestDist = dist;
        }
    }
    if (best < 0)
        return;
    RemovePickUpSlot(best);
    // Order TERAMATI: money, audio, stat (differs from oyster).
    At<int32>(PlayerInfo(0), 0xF0) += 100;
    FrontendAudio(13);
    IncrementStat(231, 1.0f);
    if (GetStatValue(231) == GetStatValue(232)) {
        TriggerMessage(const_cast<char*>("SN_ALL"), -1, 5000, -1);
        At<int32>(PlayerInfo(PlayerInFocus), 0xF0) += 100000;
    } else {
        TriggerMessage(const_cast<char*>("SN_ONE"),
                       static_cast<int16>(GetStatValue(231)), 5000,
                       static_cast<int16>(GetStatValue(232)));
    }
}

namespace {

// Glow shadow + corona pair shared by collectable/mine effects.
// Alpha is computed by the caller; colour channels differ.
void GlowEffects(void* entity, const CVector& pos, int32 alpha,
                 bool redOnly, float coronaFarClip) {
    uint64 id = static_cast<uint32>(reinterpret_cast<uintptr_t>(entity));
    CVector posCopy = pos;
    StoreStaticShadow(id, 2, ShadowExplosionTex, &posCopy, 2.0f, 0.0f,
                      0.0f, -2.0f, 0, static_cast<uint8>(alpha),
                      redOnly ? 0 : static_cast<uint8>(alpha),
                      redOnly ? 0 : static_cast<uint8>(alpha), 4.0f,
                      1.0f, 40.0f, false, 0.0f);
    RegisterCorona(id, nullptr, static_cast<uint8>(alpha),
                   redOnly ? 0 : static_cast<uint8>(alpha),
                   redOnly ? 0 : static_cast<uint8>(alpha), 255, pos,
                   0.6f, coronaFarClip, 9, 0, 0, 0, 0, 0.0f, false,
                   1.5f, false, 15.0f, false, false);
}

} // namespace

// 0x3E7F60
void CPickups::DoCollectableEffects(CEntity* entity) {
    CVector pos = PlaceablePos(entity);
    CVector& camPos = PlaceablePos(TheCamera);
    float dist = Dist3D(camPos, pos.x, pos.y, pos.z);
    if (dist < 14.0f) {
        float pulse = std::sin(static_cast<float>(
                                   (TimerMs + static_cast<uint32>(
                                                  reinterpret_cast<
                                                      uintptr_t>(entity))) &
                                   0x7FF) *
                               (6.28f / 2048.0f)) *
                          0.5f +
                      0.5f;
        int32 alpha =
            static_cast<int32>((14.0f - dist) * pulse / 14.0f * 255.0f);
        GlowEffects(entity, pos, alpha, false, 40.0f);
    }
    float angle = static_cast<float>(TimerMs & 0xFFF) * (3.13f / 2048.0f);
    SetSpinMatrix(entity, std::cos(angle), std::sin(angle), 1.0f);
}

// 0x3E8294
void CPickups::DoMoneyEffects(CEntity* entity) {
    float angle = static_cast<float>(TimerMs & 0x7FF) * (6.26f / 2048.0f);
    SetSpinMatrix(entity, std::cos(angle), std::sin(angle), 1.0f);
}

// 0x3E843C
void CPickups::DoMineEffects(CEntity* entity) {
    CVector pos = PlaceablePos(entity);
    CVector& camPos = PlaceablePos(TheCamera);
    float dist = Dist3D(camPos, pos.x, pos.y, pos.z);
    if (dist < 20.0f) {
        float pulse = std::sin(static_cast<float>(
                                   (TimerMs + static_cast<uint32>(
                                                  reinterpret_cast<
                                                      uintptr_t>(entity))) &
                                   0x1FF) *
                               (6.28f / 512.0f)) *
                          0.5f +
                      0.5f;
        // fcvtzs with #6 shift: alpha scaled by 64, not 255.
        int32 alpha = static_cast<int32>((20.0f - dist) * pulse / 20.0f *
                                         64.0f);
        GlowEffects(entity, pos, alpha, true, 60.0f);
    }
    float angle = static_cast<float>(TimerMs & 0x3FF) * (6.26f / 1024.0f);
    SetSpinMatrix(entity, std::cos(angle), std::sin(angle), 1.0f);
}

namespace {

// aWeaponDisplay (.rodata 0x740BF0, TERAMATI): message colour per
// weapon type; the float is 1.0 in every entry and unused here.
struct WeaponDisplay {
    uint8 r, g, b, pad;
    float scale;
};
const WeaponDisplay kWeaponDisplay[54] = {
    {128, 128, 128, 0, 1.0f}, {128, 128, 128, 0, 1.0f},
    {97, 194, 247, 0, 1.0f}, {97, 194, 247, 0, 1.0f},
    {97, 194, 247, 0, 1.0f}, {97, 194, 247, 0, 1.0f},
    {97, 194, 247, 0, 1.0f}, {97, 194, 247, 0, 1.0f},
    {97, 194, 247, 0, 1.0f}, {97, 194, 247, 0, 1.0f},
    {97, 97, 97, 0, 1.0f}, {97, 97, 97, 0, 1.0f},
    {97, 97, 97, 0, 1.0f}, {97, 97, 97, 0, 1.0f},
    {97, 97, 97, 0, 1.0f}, {97, 97, 97, 0, 1.0f},
    {27, 89, 130, 0, 1.0f}, {27, 89, 130, 0, 1.0f},
    {27, 89, 130, 0, 1.0f}, {27, 89, 130, 0, 1.0f},
    {27, 89, 130, 0, 1.0f}, {27, 89, 130, 0, 1.0f},
    {149, 194, 24, 0, 1.0f}, {149, 194, 24, 0, 1.0f},
    {149, 194, 24, 0, 1.0f}, {45, 155, 90, 0, 1.0f},
    {45, 155, 90, 0, 1.0f}, {45, 155, 90, 0, 1.0f},
    {255, 227, 79, 0, 1.0f}, {255, 227, 79, 0, 1.0f},
    {254, 137, 0, 0, 1.0f}, {254, 137, 0, 0, 1.0f},
    {255, 227, 79, 0, 1.0f}, {249, 131, 215, 0, 1.0f},
    {249, 131, 215, 0, 1.0f}, {164, 40, 178, 0, 1.0f},
    {164, 40, 178, 0, 1.0f}, {164, 40, 178, 0, 1.0f},
    {164, 40, 178, 0, 1.0f}, {164, 40, 178, 0, 1.0f},
    {164, 40, 178, 0, 1.0f}, {97, 194, 247, 0, 1.0f},
    {69, 69, 69, 0, 1.0f}, {69, 69, 69, 0, 1.0f},
    {69, 69, 69, 0, 1.0f}, {69, 69, 69, 0, 1.0f},
    {69, 69, 69, 0, 1.0f}, {255, 100, 100, 0, 1.0f},
    {128, 255, 128, 0, 1.0f}, {100, 100, 255, 0, 1.0f},
    {255, 255, 100, 0, 1.0f}, {255, 100, 100, 0, 1.0f},
    {54, 104, 44, 0, 1.0f}, {54, 104, 44, 0, 1.0f},
};

} // namespace

// 0x3E75F4
void CPickups::DoPickUpEffects(CEntity* entity) {
    CPickup* pickup = FindPickUpForThisObject(
        reinterpret_cast<CObject*>(entity));
    int16 modelId = At<int16>(entity, 0x32);
    // CObject fields (TERAMATI offsets): ObjectMessage +0x1A1,
    // ObjectMessageAmount +0x1A2, m_nObjectFlags +0x1A4
    // (bit 2 bPickUpCostsMoney, bit 3 bPickUpOutOfStock,
    // bit 25 bDoPreRenderButDontRender).
    uint32& objectFlags = At<uint32>(entity, 0x1A4);

    if (modelId == MI_PICKUP_CAMERA) {
        uint8 activeCam = At<uint8>(TheCamera, 0x5F);
        uint16 camMode =
            At<uint16>(TheCamera + activeCam * 0x228, 0x186);
        if (camMode == 46) {
            objectFlags &= ~(1u << 25);
        } else {
            objectFlags |= (1u << 25);
            if (GameClockHours < 5 || IsVisionFXActive()) {
                int32 alpha = static_cast<int32>(
                                  static_cast<float>(std::rand() & 0xFFFF) *
                                  (1.0f / 65536.0f) * 50.0f) +
                              100;
                float size =
                    (std::sin(static_cast<float>(TimerMs & 0x1FFF) *
                              (6.28f / 8192.0f)) +
                     1.7f) *
                    3.7f;
                // Quirk TERAMATI: the corona id is derived from
                // the address of the local pickup pointer
                // ((uint32)&pickup + 0x1D) & ~3, not the entity.
                uint64 id =
                    (static_cast<uint32>(reinterpret_cast<uintptr_t>(
                                             &pickup)) +
                     0x1D) &
                    ~3u;
                RegisterCorona(
                    id, nullptr, static_cast<uint8>(alpha),
                    static_cast<uint8>(static_cast<int32>(
                        static_cast<float>(alpha) * 0.7f)),
                    static_cast<uint8>(static_cast<int32>(
                        static_cast<float>(alpha) * 0.7f)),
                    255, PlaceablePos(entity), size, 100.0f, 1, 0, 0, 0,
                    0, 0.0f, false, 1.5f, false, 15.0f, false, false);
            }
            return;
        }
    } else {
        if (pickup->PickUpShouldBeInvisible())
            objectFlags |= (1u << 25);
        else
            objectFlags &= ~(1u << 25);
        if (objectFlags & (1u << 25))
            return;
    }

    // Colour-table index for the floating message (TERAMATI; not
    // always WeaponForModel: adrenaline/health/bonus/clothes/
    // property-forsale map to 47 here).
    int32 displayIndex;
    if (modelId == MI_PICKUP_ADRENALINE ||
        modelId == MI_PICKUP_HEALTH || modelId == MI_PICKUP_BONUS ||
        modelId == MI_PICKUP_PROPERTY_FORSALE ||
        modelId == MI_PICKUP_CLOTHES)
        displayIndex = 47;
    else if (modelId == MI_PICKUP_BODYARMOUR)
        displayIndex = 48;
    else if (modelId == MI_PICKUP_BRIBE || modelId == MI_PICKUP_INFO ||
             modelId == MI_PICKUP_KILLFRENZY ||
             modelId == MI_PICKUP_PROPERTY ||
             modelId == MI_PICKUP_SAVEGAME)
        displayIndex = 0;
    else if (modelId == MI_PICKUP_REVENUE)
        displayIndex = 53;
    else
        displayIndex = WeaponForModel(modelId);

    bool showMessage = (objectFlags & 0x0C) != 0 ||
                       At<uint8>(entity, 0x1A1) != 0 ||
                       At<uint16>(entity, 0x1A2) != 0;
    if (showMessage && NumMessages <= 15) {
        CVector pos = PlaceablePos(entity);
        CVector& camPos = PlaceablePos(TheCamera);
        float dx = camPos.x - pos.x;
        float dy = camPos.y - pos.y;
        float dist = std::sqrt(dx * dx + dy * dy);
        if (dist < 14.0f) {
            CVector screenPos(pos.x, pos.y, pos.z + 0.7f);
            CVector screen;
            float scaleX, scaleY;
            if (CalcScreenCoors(screenPos, &screen, &scaleX, &scaleY,
                                true, true)) {
                CPickupMessage& message = aMessages[NumMessages];
                message.ScreenX = screen.x;
                message.ScreenY = screen.y;
                message.WeaponType = WeaponForModel(modelId);
                message.ScaleX = scaleX;
                message.ScaleY = scaleY;
                const WeaponDisplay& colour =
                    kWeaponDisplay[displayIndex];
                message.R = colour.r;
                message.G = colour.g;
                message.B = colour.b;
                message.A = static_cast<uint8>(static_cast<int32>(
                    dist / -14.0f * 255.0f + 255.0f));
                message.bOutOfStock =
                    (objectFlags & 0x08) != 0 ? 1 : 0;
                message.MessageNumber = At<uint8>(entity, 0x1A1);
                message.Amount = At<uint16>(entity, 0x1A2) * 5;
                if (modelId == MI_PICKUP_PROPERTY ||
                    modelId == MI_PICKUP_PROPERTY_FORSALE) {
                    const char* key;
                    if (pickup->TextIndex == 2)
                        key = "PROP_4";
                    else if (pickup->TextIndex == 1)
                        key = GetInputType() == 0 ? "PROP_3" : "PROP_3X";
                    else
                        key = "FESZ_CA";
                    message.pGxtString = TextGet(TheText, key);
                    message.bInsertAmountInString =
                        modelId == MI_PICKUP_PROPERTY_FORSALE ? 1 : 0;
                } else {
                    message.pGxtString = nullptr;
                    message.bInsertAmountInString = 0;
                }
                NumMessages++;
            }
        }
    }

    // Spin, scaled so small models stay readable: scale from the
    // collision bounds' largest dimension (TERAMATI).
    void* colModel = At<void*>(ModelInfoPtrs[modelId], 0x30);
    float dimX = At<float>(colModel, 0x0C) - At<float>(colModel, 0x00);
    float dimY = At<float>(colModel, 0x10) - At<float>(colModel, 0x04);
    float dimZ = At<float>(colModel, 0x14) - At<float>(colModel, 0x08);
    float maxDim = std::fmax(dimX, std::fmax(dimY, dimZ));
    float scale = 1.2f / maxDim;
    if (scale >= 1.0f)
        scale = (scale - 1.0f) * 0.6f + 1.0f;
    else
        scale = 1.0f;
    if (modelId == 362)
        scale = 1.2f;
    float angle = static_cast<float>(TimerMs & 0x7FF) * (6.26f / 2048.0f);
    SetSpinMatrix(entity, std::cos(angle), std::sin(angle), scale);
}

// 0x3E8764
void CPickups::RenderPickUpText() {
    for (int32 i = 0; i < NumMessages; i++) {
        CPickupMessage& message = aMessages[i];
        uint16* text;
        if (message.Amount != 0) {
            std::sprintf(gString, "$%d", message.Amount);
            AsciiToGxtChar(gString, gGxtString);
            text = gGxtString;
        } else {
            if (!message.pGxtString)
                continue;
            text = message.pGxtString;
            if (message.bInsertAmountInString) {
                InsertNumberInString(text, 0, 0, 0, 0, 0, 0, gGxtString);
                text = gGxtString;
            }
        }
        FontSetProportional(1);
        FontSetBackground(0, 0);
        float scale = message.ScaleY / 30.0f;
        float maxScale = static_cast<float>(At<int32>(RsGlobal, 0x08)) /
                         640.0f;
        FontSetScale(scale < maxScale ? scale : maxScale);
        FontSetOrientation(0);
        FontSetCentreSize(
            static_cast<float>(At<int32>(RsGlobal, 0x08)));
        alignas(4) uint8 rgba[4];
        RGBACtor(rgba, message.R, message.G, message.B, message.A);
        FontSetColor(*reinterpret_cast<uint32*>(rgba));
        FontSetFontStyle(3);
        FontPrintString(message.ScreenX, message.ScreenY, text);
    }
    NumMessages = 0;
}

// 0x3E88F8
void CPickups::RemoveUnnecessaryPickups(const CVector& pos, float radius) {
    for (int32 i = 0; i < MAX_PICKUPS; i++) {
        uint8 type = aPickUps[i].Type;
        if ((type == PICKUP_MONEY || type == PICKUP_ONCE_TIMEOUT) &&
            PickupDist3D(aPickUps[i], pos) < radius)
            RemovePickUpSlot(i);
    }
}

// 0x3E9660
void CPickups::RemovePickupObjects() {
    for (int32 i = 0; i < MAX_PICKUPS; i++) {
        CPickup& pickup = aPickUps[i];
        if (pickup.Type != PICKUP_NONE && pickup.pObject) {
            DeletePickUpObject(pickup);
            pickup.bIsPickupNearby = 0;
        }
    }
}

// 0x3E96D8
void CPickups::RemovePickUpsInArea(float x1, float x2, float y1, float y2,
                                   float z1, float z2) {
    for (int32 i = 0; i < MAX_PICKUPS; i++) {
        CPickup& pickup = aPickUps[i];
        if (pickup.Type == PICKUP_NONE)
            continue;
        float x = pickup.CoorsX * 0.125f;
        float y = pickup.CoorsY * 0.125f;
        float z = pickup.CoorsZ * 0.125f;
        if (x >= x1 && x <= x2 && y >= y1 && y <= y2 && z >= z1 &&
            z <= z2)
            RemovePickUpSlot(i);
    }
}

// 0x3E97F8
void CPickups::RemoveMissionPickUps() {
    for (int32 i = 0; i < MAX_PICKUPS; i++) {
        if (aPickUps[i].Type == PICKUP_2P_SLOW)
            RemovePickUpSlot(i);
    }
}

// 0x3E8AA8. Quirk TERAMATI: 7 pickups round up to 8, and the
// scatter position accumulates across iterations.
void CPickups::CreateSomeMoney(CVector pos, int32 amount) {
    int32 numPickups = amount / 10 + 1;
    if (numPickups >= 7)
        numPickups = 8;
    if (amount < -19)
        return;
    int32 perPickup = amount / numPickups;
    for (int32 i = 0; i < numPickups; i++) {
        float angleX = static_cast<float>(std::rand() & 0xFF) *
                       (6.2831855f / 256.0f);
        pos.x += std::sin(angleX) * 1.5f;
        float angleY = static_cast<float>(std::rand() & 0xFF) *
                       (6.2831855f / 256.0f);
        pos.y += std::cos(angleY) * 1.5f;
        bool foundGround;
        pos.z = FindGroundZFor3DCoord(pos.x, pos.y, pos.z, &foundGround,
                                      nullptr) +
                0.5f;
        if (foundGround) {
            GenerateNewOne(pos, MI_MONEY, PICKUP_MONEY,
                           perPickup + (std::rand() & 3), 0, false,
                           nullptr);
        }
    }
}

// 0x3E8E4C
void CPickups::CreatePickupCoorsCloseToCoors(float x, float y, float z,
                                             float* outX, float* outY,
                                             float* outZ) {
    int32 attempts = 0;
    for (;;) {
        float angle = static_cast<float>(std::rand() & 0xFF) *
                      (6.2831855f / 256.0f);
        float candidateX = x + std::sin(angle) * 1.5f;
        float candidateY = y + std::cos(angle) * 1.5f;
        bool foundGround;
        float candidateZ =
            FindGroundZFor3DCoord(candidateX, candidateY, z, &foundGround,
                                  nullptr) +
            0.5f;
        if (foundGround) {
            // Reject candidates too close to the player or to an
            // existing pickup while attempts are low. Quirk
            // TERAMATI: FindPlayerCoors is called four times and
            // the components are mixed, which only differs from a
            // plain distance if the player moves between calls.
            CVector player1 = FindPlayerCoors(-1);
            CVector player2 = FindPlayerCoors(-1);
            CVector player3 = FindPlayerCoors(-1);
            CVector player4 = FindPlayerCoors(-1);
            bool reject = false;
            if (attempts <= 16) {
                float distSq =
                    (candidateX - player1.x) * (candidateX - player2.x) +
                    (candidateY - player3.y) * (candidateY - player4.y);
                if (std::sqrt(distSq) <= 2.0f)
                    reject = true;
            }
            if (!reject && attempts <= 16) {
                CVector candidate(candidateX, candidateY, candidateZ);
                for (int32 i = 0; i < MAX_PICKUPS; i++) {
                    if (PickupDist3D(aPickUps[i], candidate) < 1.3f) {
                        reject = true;
                        break;
                    }
                }
            }
            if (!reject) {
                // Line of sight from an extended point beyond the
                // candidate back to above the origin.
                CVector origin(x, y, z + 0.3f);
                float dx = candidateX - origin.x;
                float dy = candidateY - origin.y;
                float dz = candidateZ - origin.z;
                float dist = std::sqrt(dx * dx + dy * dy + dz * dz);
                float extend = (dist + 0.4f) / dist;
                CVector extended(origin.x + dx * extend,
                                 origin.y + dy * extend,
                                 origin.z + dz * extend);
                if (GetIsLineOfSightClear(extended, origin, true,
                                          attempts < 16, false,
                                          attempts < 16, false, false,
                                          false)) {
                    if (attempts > 16 ||
                        !TestSphereAgainstWorld(
                            CVector(candidateX, candidateY, candidateZ),
                            1.2f, nullptr, false, true, false, false,
                            false, false)) {
                        *outX = candidateX;
                        *outY = candidateY;
                        *outZ = candidateZ;
                        return;
                    }
                }
            }
        }
        if (attempts > 30) {
            *outX = x;
            *outY = y;
            *outZ = z + 0.4f;
            return;
        }
        attempts++;
    }
}

// 0x57F314. Each pickup is stored as a 32-byte record: the
// 36-byte struct with the object pointer truncated to 32 bits
// (savegame overlay format, TERAMATI). The original mallocs a
// fresh buffer per field; a stack buffer is used here instead
// (deviation recorded: allocation pattern only, bytes identical).
bool CPickups::Save() {
    for (int32 i = 0; i < MAX_PICKUPS; i++) {
        const uint8* raw = reinterpret_cast<const uint8*>(&aPickUps[i]);
        uint8 record[32];
        std::memcpy(record, raw, 8);        // CurrentValue, pObject low
        std::memcpy(record + 8, raw + 0x0C, 16);
        std::memcpy(record + 24, raw + 0x1C, 8);
        SaveToWorkBuffer(record, 32);
    }
    SaveToWorkBuffer(&CollectedPickUpIndex, 2);
    SaveToWorkBuffer(&DisplayHelpMessage, 1);
    for (int32 i = 0; i < 20; i++)
        SaveToWorkBuffer(&aPickUpsCollected[i], 4);
    return true;
}

// 0x57F408. Inverse of Save; quirk TERAMATI: bytes +0x08..0x0C
// keep the loaded MonetaryValue copy (the shift only moves the
// tail), and a non-null reconstructed pObject is then nulled
// with bIsPickupNearby cleared.
bool CPickups::Load() {
    for (int32 i = 0; i < MAX_PICKUPS; i++) {
        uint8* raw = reinterpret_cast<uint8*>(&aPickUps[i]);
        LoadFromWorkBuffer(raw, 32);
        std::memmove(raw + 0x1C, raw + 0x18, 8);
        std::memmove(raw + 0x0C, raw + 0x08, 16);
        if (aPickUps[i].Type != PICKUP_NONE && aPickUps[i].pObject) {
            aPickUps[i].pObject = nullptr;
            aPickUps[i].bIsPickupNearby = 0;
        }
    }
    NumMessages = 0;
    LoadFromWorkBuffer(&CollectedPickUpIndex, 2);
    LoadFromWorkBuffer(&DisplayHelpMessage, 1);
    for (int32 i = 0; i < 20; i++)
        LoadFromWorkBuffer(&aPickUpsCollected[i], 4);
    return true;
}
