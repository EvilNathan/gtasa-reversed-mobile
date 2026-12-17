#include "Pickup.h"

#include <cmath>
#include <cstring>
#include <strings.h>

// CPickup reimplementation from the arm64 disassembly of the
// locked target build (see Pickup.h). Status: reversed, NOT
// verified on device.
//
// Externals whose classes are not reversed yet (or whose repo
// headers carry conflicting stand-ins) are reached through
// asm-label declarations carrying the original mangled names, and
// foreign struct fields through raw offsets copied from the
// disassembly (TERAMATI). Dedupe when those classes land / when
// integrating: CObject, CEntity/CPlaceable/CMatrix/
// CSimpleTransform, CModelInfo, CWeaponInfo, CWorld/CPlayerInfo,
// CPed/CPlayerPed/CPedIntelligence, CVehicle, CPad, CAudioEngine,
// CCutsceneMgr, CTheScripts, CDarkel, CLocalisation, CHID, CHud,
// CText, CMessages, CTouchInterface, CWaterLevel, CExplosion,
// CCollision/CColLine/CColSphere, CPools, CStreaming, CGameLogic,
// CRadar, CTimer, CCamera.

namespace pickup1ext {

// --- variables (original symbols) ---
extern uint32 TimerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE"); // 0xBDC558
extern float TimeStep asm("_ZN6CTimer12ms_fTimeStepE");
extern uint8 Players[] asm("_ZN6CWorld7PlayersE");                // 0xBDC738
extern uint8 PlayerInFocus asm("_ZN6CWorld13PlayerInFocusE");     // 0xBDCAE8
extern void* ModelInfoPtrs[] asm("_ZN10CModelInfo16ms_modelInfoPtrsE"); // 0xB666E0
extern uint8 TheCamera[] asm("TheCamera");        // 0xBBA8D0
extern uint8 TheText[] asm("TheText");            // 0xCA0888
extern uint8 AudioEngine[] asm("AudioEngine");    // 0xBB65F8
extern int32 CollectPickupBuffer asm("CollectPickupBuffer"); // 0x9974DC
extern uint16 gGxtString[] asm("gGxtString");     // 0xCA1338
extern uint16 AmmoForWeaponOnStreet[] asm("AmmoForWeapon_OnStreet");
extern int32 CutsceneLoadStatus
    asm("_ZN12CCutsceneMgr21ms_cutsceneLoadStatusE");
extern uint8 CutsceneRunning asm("_ZN12CCutsceneMgr10ms_runningE");
extern void* VehiclePool asm("_ZN6CPools15ms_pVehiclePoolE");
extern uint8 StreamingInfoForModel[]
    asm("_ZN10CStreaming16ms_aInfoForModelE");
extern CVector Vec2PlayerStartLocation
    asm("_ZN10CGameLogic23vec2PlayerStartLocationE");
extern float F2PlayerStartHeading
    asm("_ZN10CGameLogic20f2PlayerStartHeadingE");
extern uint8 WantsToDrawHud asm("_ZN4CHud19m_Wants_To_Draw_HudE");

extern uint16 MI_PICKUP_ADRENALINE asm("MI_PICKUP_ADRENALINE");
extern uint16 MI_PICKUP_BODYARMOUR asm("MI_PICKUP_BODYARMOUR");
extern uint16 MI_PICKUP_HEALTH asm("MI_PICKUP_HEALTH");
extern uint16 MI_PICKUP_BONUS asm("MI_PICKUP_BONUS");
extern uint16 MI_PICKUP_BRIBE asm("MI_PICKUP_BRIBE");
extern uint16 MI_PICKUP_KILLFRENZY asm("MI_PICKUP_KILLFRENZY");
extern uint16 MI_PICKUP_CAMERA asm("MI_PICKUP_CAMERA");
extern uint16 MI_PICKUP_SAVEGAME asm("MI_PICKUP_SAVEGAME");
extern uint16 MI_PICKUP_PROPERTY asm("MI_PICKUP_PROPERTY");
extern uint16 MI_PICKUP_PROPERTY_FORSALE
    asm("MI_PICKUP_PROPERTY_FORSALE");
extern uint16 MI_PICKUP_CLOTHES asm("MI_PICKUP_CLOTHES");
extern uint16 MI_OYSTER asm("MI_OYSTER");
extern uint16 MI_PICKUP_2P_KILLFRENZY asm("MI_PICKUP_2P_KILLFRENZY");
extern uint16 MI_PICKUP_2P_COOP asm("MI_PICKUP_2P_COOP");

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
void* GetTaskJetPack(const void*)
    asm("_ZNK16CPedIntelligence14GetTaskJetPackEv");
void* GetPad(int32) asm("_ZN4CPad6GetPadEi");
bool GetTarget(void*, bool) asm("_ZN4CPad9GetTargetEb");
void StartShake(void*, int16, uint8, uint32)
    asm("_ZN4CPad10StartShakeEshj");
void ReportFrontendAudioEvent(void*, int32, float, float)
    asm("_ZN12CAudioEngine24ReportFrontendAudioEventEiff");
void MakeSureSlotInObjectPoolIsEmpty(int32)
    asm("_ZN6CPools31MakeSureSlotInObjectPoolIsEmptyEi");
void* ObjectOperatorNew(std::size_t, int32)
    asm("_ZN7CObjectnwEmi");
void ObjectCtor(void*, int32, bool) asm("_ZN7CObjectC1Eib");
void* ObjectCreate(int32, bool) asm("_ZN7CObject6CreateEib");
void MatrixSetRotate(void*, float, float, float)
    asm("_ZN7CMatrix9SetRotateEfff");
void MatrixUpdateRwMatrix(const void*, void*)
    asm("_ZNK7CMatrix14UpdateRwMatrixEP11RwMatrixTag");
void SimpleTransformUpdateRwMatrix(const void*, void*)
    asm("_ZNK16CSimpleTransform14UpdateRwMatrixEP11RwMatrixTag");
void UpdateRwFrame(void*) asm("_ZN7CEntity13UpdateRwFrameEv");
void RegisterReference(void*, void**)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
bool IsSphereTouchingVehicle(void*, float, float, float, float)
    asm("_ZN8CVehicle23IsSphereTouchingVehicleEffff");
bool GetWaterLevel(float, float, float, float*, bool, CVector*)
    asm("_ZN11CWaterLevel13GetWaterLevelEfffPfbP7CVector");
bool AddExplosion(void*, void*, int32, CVector, uint32, uint8, float,
                  uint8)
    asm("_ZN10CExplosion12AddExplosionEP7CEntityS1_14eExplosionType7CVectorjhfh");
void ColLineCtor(void*, const CVector&, const CVector&)
    asm("_ZN8CColLineC1ERK7CVectorS2_");
bool TestLineSphere(const void*, const void*)
    asm("_ZN10CCollision14TestLineSphereERK8CColLineRK10CColSphere");
void GrantAmmo(void*, eWeaponType, uint32)
    asm("_ZN4CPed9GrantAmmoE11eWeaponTypej");
void GiveDelayedWeapon(void*, eWeaponType, uint32)
    asm("_ZN4CPed17GiveDelayedWeaponE11eWeaponTypej");
int32 GetWeaponSlot(void*, eWeaponType)
    asm("_ZN4CPed13GetWeaponSlotE11eWeaponType");
int16 PedSay(void*, uint16, uint32, float, uint8, uint8, uint8)
    asm("_ZN4CPed3SayEtjfhhh");
bool IsAlive(const void*) asm("_ZNK4CPed7IsAliveEv");
uint8 CanPlayerStartMission(void*)
    asm("_ZN10CPlayerPed21CanPlayerStartMissionEv");
bool DoesPlayerWantNewWeapon(void*, eWeaponType, bool)
    asm("_ZN10CPlayerPed23DoesPlayerWantNewWeaponE11eWeaponTypeb");
void* GetPadFromPlayer(void*) asm("_ZN10CPlayerPed16GetPadFromPlayerEv");
bool IsPlayerOnAMission() asm("_ZN11CTheScripts18IsPlayerOnAMissionEv");
bool FrenzyOnGoing() asm("_ZN7CDarkel13FrenzyOnGoingEv");
uint8 LocalisationKillFrenzy() asm("_ZN13CLocalisation10KillFrenzyEv");
uint8 LocalisationGermanGame() asm("_ZN13CLocalisation10GermanGameEv");
int32 GetInputType() asm("_ZN4CHID12GetInputTypeEv");
uint16* TextGet(void*, const char*) asm("_ZN5CText3GetEPKc");
void SetHelpMessage(const char*, uint16*, bool, bool, bool, uint32)
    asm("_ZN4CHud14SetHelpMessageEPKcPtbbbj");
void InsertNumberInString(uint16*, int32, int32, int32, int32, int32,
                          int32, uint16*)
    asm("_ZN9CMessages20InsertNumberInStringEPtiiiiiiS0_");
bool TouchIsReleased(int32, void*, int32)
    asm("_ZN15CTouchInterface10IsReleasedENS_9WidgetIDsEP9CVector2Di");
bool CanBeUsedFor2Player(eWeaponType)
    asm("_ZN7CWeapon19CanBeUsedFor2PlayerE11eWeaponType");
void WeaponReload(void*, void*) asm("_ZN7CWeapon6ReloadEP4CPed");
bool IsCoopGameGoingOn() asm("_ZN10CGameLogic17IsCoopGameGoingOnEv");

} // namespace pickup1ext
using namespace pickup1ext;

namespace {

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

CVector PickupCoors(const CPickup& pickup) {
    return CVector(pickup.CoorsX * 0.125f, pickup.CoorsY * 0.125f,
                   pickup.CoorsZ * 0.125f);
}

void FrontendAudio(int32 event) {
    ReportFrontendAudioEvent(AudioEngine, event, 0.0f, 1.0f);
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

// CPickup::Remove() open-coded at every teardown site: clear the
// radar blip (index derived from this - aPickUps), delete the
// object, Type = 0, State = 1.
void RemoveSlot(CPickup& pickup) {
    int32 index = static_cast<int32>(&pickup - CPickups::aPickUps);
    ClearBlipForEntity(
        7, index | (CPickups::aPickUps[index].ReferenceIndex << 16));
    DeletePickUpObject(pickup);
    pickup.Type = PICKUP_NONE;
    pickup.State = 1;
}

// Model -> weapon type mapping shared by ExtractAmmoFromPickup,
// PickUpShouldBeInvisible and Update (TERAMATI, open-coded three
// times in the original): armour/adrenaline 48, health/jetpack
// (370) 47, -1 / non-weapon model 0, else the weapon model info's
// weapon type at +0x50 (model-info vtable slot 5 == 4).
int32 WeaponTypeForModel(int32 modelId) {
    if (modelId == MI_PICKUP_BODYARMOUR ||
        modelId == MI_PICKUP_ADRENALINE)
        return 48;
    if (modelId == MI_PICKUP_HEALTH || modelId == 370)
        return 47;
    if (modelId == -1)
        return 0;
    void* modelInfo = ModelInfoPtrs[modelId];
    void** vtable = At<void**>(modelInfo, 0);
    uint8 modelType =
        reinterpret_cast<uint8 (*)(void*)>(vtable[5])(modelInfo);
    if (modelType == 4)
        return At<int32>(modelInfo, 0x50);
    return 0;
}

// CEntity::UpdateRwMatrix open-coded: rwObject (+0x20) ->
// parent frame (+0x08) -> RwMatrix at +0x20.
void UpdateRwMatrixOf(void* entity) {
    void* rwObject = At<void*>(entity, 0x20);
    if (!rwObject)
        return;
    void* rwMatrix = static_cast<uint8*>(At<void*>(rwObject, 0x08)) + 0x20;
    void* matrix = At<void*>(entity, 0x18);
    if (matrix)
        MatrixUpdateRwMatrix(matrix, rwMatrix);
    else
        SimpleTransformUpdateRwMatrix(
            static_cast<uint8*>(entity) + 0x08, rwMatrix);
}

// Vehicle-pool sweep (types 10/11): reverse iteration over
// CPools::ms_pVehiclePool (objects +0x00, flags +0x08, size
// +0x10, stride 0xC68), skipping free slots (flag bit 7), OR-ing
// every touching result with NO early exit (quirk TERAMATI).
bool AnyVehicleTouching(const CVector& pos, float radius) {
    void* pool = VehiclePool;
    int32 size = At<int32>(pool, 0x10);
    uint8* flags = At<uint8*>(pool, 0x08);
    uint8* objects = At<uint8*>(pool, 0x00);
    bool touching = false;
    for (int32 i = size - 1; i >= 0; i--) {
        if (static_cast<int8>(flags[i]) < 0)
            continue;
        touching |= IsSphereTouchingVehicle(objects + i * 0xC68, pos.x,
                                            pos.y, pos.z, radius);
    }
    return touching;
}

uint8* PlayerInfo(int32 index) {
    return Players + index * 0x1D8;
}

} // namespace

// 0x3E427C
void CPickup::Remove() {
    RemoveSlot(*this);
}

// 0x3E4A20
void CPickup::GetRidOfObjects() {
    DeletePickUpObject(*this);
}

// 0x3E4678. 2D camera distance to the pickup coors < 100.
bool CPickup::IsPickUpCloseEnoughForObjects() {
    CVector& camPos = PlaceablePos(TheCamera);
    float dx = camPos.x - CoorsX * 0.125f;
    float dy = camPos.y - CoorsY * 0.125f;
    return std::sqrt(dx * dx + dy * dy) < 100.0f;
}

// 0x3E67F4. Quirk TERAMATI: PROP_3 and PROP_3X both map to 1.
int32 CPickup::FindTextIndexForString(char* text) {
    if (!text)
        return 0;
    if (strcasecmp("PROP_3", text) == 0 ||
        strcasecmp("PROP_3X", text) == 0)
        return 1;
    return strcasecmp("PROP_4", text) == 0 ? 2 : 0;
}

// 0x3E7374. Returns a writable char* into .rodata (quirk).
char* CPickup::FindStringForTextIndex(int32 index) {
    if (index == 2)
        return const_cast<char*>("PROP_4");
    if (index == 1)
        return const_cast<char*>(GetInputType() == 0 ? "PROP_3"
                                                     : "PROP_3X");
    return const_cast<char*>("FESZ_CA");
}

// 0x3E46D4. `object` may be unaligned (&pObject at +0x04); go
// through memcpy for the loads/stores like the original's
// unaligned ldr/str.
void CPickup::GiveUsAPickUpObject(CObject** object, int32 modelIndex) {
    auto loadObject = [&]() {
        CObject* value;
        std::memcpy(&value, object, sizeof(value));
        return value;
    };
    auto storeObject = [&](CObject* value) {
        std::memcpy(object, &value, sizeof(value));
    };

    storeObject(nullptr);
    if (CutsceneLoadStatus == 2)
        return;

    // Weapon models: preload the weapon info (result unused).
    void* modelInfo = ModelInfoPtrs[MI];
    void** vtable = At<void**>(modelInfo, 0);
    uint8 modelType =
        reinterpret_cast<uint8 (*)(void*)>(vtable[5])(modelInfo);
    if ((modelType & 0xFF) == 4)
        GetWeaponInfo(static_cast<eWeaponType>(
                          At<int32>(modelInfo, 0x50)),
                      1);

    CObject* obj;
    if (modelIndex >= 0) {
        MakeSureSlotInObjectPoolIsEmpty(modelIndex);
        obj = loadObject();
        if (!obj) {
            obj = static_cast<CObject*>(
                ObjectOperatorNew(0x1F8, modelIndex << 8));
            ObjectCtor(obj, MI, false);
            storeObject(obj);
            if (!obj)
                return;
        }
    } else {
        obj = static_cast<CObject*>(ObjectCreate(MI, false));
        storeObject(obj);
        if (!obj)
            return;
    }

    // CObject fields (TERAMATI offsets): ObjectCreatedBy +0x1A0,
    // ObjectMessage +0x1A1, ObjectMessageAmount +0x1A2,
    // m_nObjectFlags +0x1A4; CEntity model index +0x32, entity
    // flags qword +0x28, CPhysical flags +0x64.
    At<uint8>(obj, 0x1A0) = 5;
    PlaceablePos(obj) = PickupCoors(*this);

    obj = loadObject();
    if (At<int16>(obj, 0x32) == MI_OYSTER)
        At<uint64>(obj, 0x28) |= 0x100000;

    // Lay the object flat: rotate -90 degrees about z, restoring
    // the position SetRotate resets (quirk TERAMATI: saved pos is
    // ADDED back); without a matrix only the transform heading
    // is set.
    void* matrix = At<void*>(obj, 0x18);
    if (matrix) {
        CVector savedPos = At<CVector>(matrix, 0x30);
        MatrixSetRotate(matrix, 0.0f, 0.0f, -1.5707964f);
        CVector& pos = At<CVector>(At<void*>(obj, 0x18), 0x30);
        pos.x += savedPos.x;
        pos.y += savedPos.y;
        pos.z += savedPos.z;
    } else {
        At<float>(obj, 0x14) = -1.5707964f;
    }

    UpdateRwMatrixOf(loadObject());
    UpdateRwFrame(loadObject());

    obj = loadObject();
    At<uint32>(obj, 0x64) &= ~2u;
    At<uint32>(loadObject(), 0x64) |= 0x800000u;
    At<uint64>(loadObject(), 0x28) &= ~uint64(1);
    At<uint32>(loadObject(), 0x1A4) |= 1u;
    // Object flag bit 1 mirrors bNoAmmo.
    uint32& objectFlags = At<uint32>(loadObject(), 0x1A4);
    objectFlags = (objectFlags & ~2u) | (bNoAmmo ? 2u : 0u);
    At<uint64>(loadObject(), 0x28) |= 0x200000;
    bool invisible = PickUpShouldBeInvisible();
    uint32& flags25 = At<uint32>(loadObject(), 0x1A4);
    flags25 = (flags25 & ~(1u << 25)) | (invisible ? (1u << 25) : 0u);
    At<uint64>(loadObject(), 0x28) |= 0x80000000ull;
    RegisterReference(loadObject(),
                      reinterpret_cast<void**>(object));

    At<uint8>(loadObject(), 0x1A1) =
        (MI == MI_PICKUP_BONUS || MI == MI_PICKUP_CLOTHES)
            ? static_cast<uint8>(MonetaryValue)
            : 0;
    if (Type == PICKUP_PROPERTY_FORSALE) {
        At<uint32>(loadObject(), 0x1A4) |= 4u;
        At<uint16>(loadObject(), 0x1A2) =
            static_cast<uint16>(MonetaryValue / 5);
    } else if (Type == PICKUP_IN_SHOP_OUT_OF_STOCK) {
        At<uint32>(loadObject(), 0x1A4) |= 8u;
        At<uint32>(loadObject(), 0x64) |= 0x20000000u;
    }
}

// 0x3E6D74. The CColLine is constructed even when there is no
// object (quirk TERAMATI); sphere radius 4 around the object.
void CPickup::ProcessGunShot(CVector* start, CVector* end) {
    alignas(8) uint8 line[0x20]; // CColLine size 0x20 (m_vecEnd
                                 // at +0x10; 0x18 overflowed the
                                 // stack canary, r8 pickups_5)
    ColLineCtor(line, *start, *end);
    if (!pObject)
        return;
    struct {
        CVector center;
        float radius;
    } sphere{PlaceablePos(pObject), 4.0f};
    if (!TestLineSphere(line, &sphere))
        return;
    AddExplosion(nullptr, nullptr, 8, PlaceablePos(pObject), 0, 1,
                 -1.0f, 0);
    RemoveSlot(*this);
}

// 0x3E6F30. Quirk TERAMATI: pObject is dereferenced without a
// null check. Only weapon fire types 3..5 (WeaponInfo +0x14)
// and non-shop pickups extract ammo.
void CPickup::ExtractAmmoFromPickup(CPlayerPed* player) {
    int32 modelId = At<int16>(pObject, 0x32);
    int32 weaponType = WeaponTypeForModel(modelId);
    void* info = GetWeaponInfo(static_cast<eWeaponType>(weaponType), 1);
    if (Type == PICKUP_IN_SHOP)
        return;
    if (static_cast<uint32>(At<int32>(info, 0x14) - 3) > 2)
        return;
    if (MonetaryValue != 0) {
        GrantAmmo(player, static_cast<eWeaponType>(weaponType),
                  static_cast<uint32>(MonetaryValue));
        FrontendAudio(6);
    } else if (!bNoAmmo) {
        GrantAmmo(player, static_cast<eWeaponType>(weaponType),
                  AmmoForWeaponOnStreet[weaponType]);
        FrontendAudio(6);
    }
    MonetaryValue = 0;
    bNoAmmo = 1;
}

// 0x3E73E4
bool CPickup::PickUpShouldBeInvisible() {
    if (CutsceneRunning)
        return true;
    if (MI == MI_PICKUP_KILLFRENZY) {
        if (IsPlayerOnAMission() || FrenzyOnGoing() ||
            !LocalisationKillFrenzy())
            return true;
    }
    if (Type == PICKUP_2P && FindPlayerPed(1))
        return true;
    if (MI == MI_PICKUP_2P_KILLFRENZY && LocalisationGermanGame()) {
        // Two censored spots (TERAMATI centres/radius).
        float x = CoorsX * 0.125f;
        float y = CoorsY * 0.125f;
        float dx = x - 1479.0f;
        float dy = y + 1658.0f;
        if (std::sqrt(dx * dx + dy * dy) < 10.0f)
            return true;
        dx = x - 2511.0f;
        dy = y - 1208.0f;
        if (std::sqrt(dx * dx + dy * dy) < 10.0f)
            return true;
    }
    // Camera byte +0x43 (TERAMATI; name BELUM TERBUKTI): asset
    // revenue and model 366 stay visible through it.
    if (At<uint8>(TheCamera, 0x43) && Type != PICKUP_ASSET_REVENUE &&
        MI != 366)
        return true;
    if (IsCoopGameGoingOn() &&
        !CanBeUsedFor2Player(
            static_cast<eWeaponType>(WeaponTypeForModel(MI))))
        return true;
    return false;
}

// 0x3E4AB4. Returns true when the pickup was collected (the
// caller records it in the collected array).
bool CPickup::Update(CPlayerPed* player, CVehicle* vehicle,
                     int32 playerIndex) {
    bool result = false;
    int32 modelId = 0;
    int32 weaponType = 0;

    if (pObject)
        PlaceablePos(pObject) = PickupCoors(*this);

    // Asset revenue accrues while the player is away.
    if (Type == PICKUP_ASSET_REVENUE) {
        uint32 oldRegen = RegenerationTime;
        RegenerationTime = TimerMs;
        CVector playerCoors = FindPlayerCoors(-1);
        CVector coors = PickupCoors(*this);
        float dx = playerCoors.x - coors.x;
        float dy = playerCoors.y - coors.y;
        float dz = playerCoors.z - coors.z;
        if (std::sqrt(dx * dx + dy * dy + dz * dz) > 10.0f) {
            uint32 elapsed = (TimerMs - oldRegen) * MoneyPerDay;
            CurrentValue +=
                static_cast<float>(elapsed) / 1440000.0f;
        }
        CurrentValue = std::fmin(CurrentValue,
                                 static_cast<float>(MonetaryValue));
        if (pObject) {
            At<uint16>(pObject, 0x1A2) =
                CurrentValue < 10.0f
                    ? 0
                    : static_cast<uint16>(
                          static_cast<int32>(CurrentValue / 5.0f));
        }
    }

    if (State) {
        // Waiting to respawn: recreate the object once the timer
        // passed and the player is not standing on the spot.
        // Quirk TERAMATI: FindPlayerCoors is called four times
        // and the components are mixed (dx1*dx2 + dy1*dy2).
        if (TimerMs <= RegenerationTime)
            return false;
        float x = CoorsX * 0.125f;
        float y = CoorsY * 0.125f;
        float dx1 = FindPlayerCoors(-1).x - x;
        float dx2 = FindPlayerCoors(-1).x - x;
        float dy1 = FindPlayerCoors(-1).y - y;
        float dy2 = FindPlayerCoors(-1).y - y;
        float distSq = dx1 * dx2 + dy1 * dy2;
        if (distSq > 100.0f ||
            (distSq > 2.4f && Type != PICKUP_IN_SHOP)) {
            GiveUsAPickUpObject(
                reinterpret_cast<CObject**>(
                    reinterpret_cast<uint8*>(this) + 0x04),
                -1);
            if (pObject) {
                WorldAdd(pObject);
                State = 0;
            }
        }
        return false;
    }

    if (!pObject) {
        GiveUsAPickUpObject(
            reinterpret_cast<CObject**>(
                reinterpret_cast<uint8*>(this) + 0x04),
            -1);
        if (!pObject)
            return false;
        WorldAdd(pObject);
        if (!pObject)
            return false;
    }

    // Mines and floating packages update themselves and never
    // fall through to the collect logic.
    switch (Type) {
    case PICKUP_MINE_INACTIVE:
        if (vehicle &&
            IsSphereTouchingVehicle(vehicle, PlaceablePos(pObject).x,
                                    PlaceablePos(pObject).y,
                                    PlaceablePos(pObject).z, 2.0f)) {
            Type = PICKUP_MINE_ACTIVE;
            RegenerationTime = TimerMs + 10000;
        }
        goto tail;
    case PICKUP_MINE_ACTIVE: {
        bool explode = TimerMs > RegenerationTime;
        explode |= AnyVehicleTouching(PlaceablePos(pObject), 1.5f);
        if (explode) {
            AddExplosion(nullptr, nullptr, 8, PlaceablePos(pObject),
                         0, 1, -1.0f, 0);
            RemoveSlot(*this);
        }
        goto tail;
    }
    case PICKUP_NAUTICAL_MINE_INACTIVE:
    case PICKUP_NAUTICAL_MINE_ACTIVE:
    case PICKUP_FLOATINGPACKAGE_FLOATING: {
        // Bob on the water surface. The matrix is dereferenced
        // without a null check (quirk TERAMATI).
        CVector& matrixPos = At<CVector>(At<void*>(pObject, 0x18), 0x30);
        float level;
        if (GetWaterLevel(matrixPos.x, matrixPos.y, matrixPos.z + 5.0f,
                          &level, true, nullptr)) {
            matrixPos.z = Type == PICKUP_NAUTICAL_MINE_INACTIVE ||
                                  Type == PICKUP_NAUTICAL_MINE_ACTIVE
                              ? level + 0.6f
                              : level;
        }
        UpdateRwMatrixOf(pObject);
        UpdateRwFrame(pObject);
        if (Type == PICKUP_NAUTICAL_MINE_INACTIVE) {
            if (AnyVehicleTouching(PlaceablePos(pObject), 2.0f)) {
                Type = PICKUP_NAUTICAL_MINE_ACTIVE;
                RegenerationTime = TimerMs + 10000;
            }
        } else if (vehicle &&
                   IsSphereTouchingVehicle(
                       vehicle, PlaceablePos(pObject).x,
                       PlaceablePos(pObject).y, PlaceablePos(pObject).z,
                       2.0f)) {
            RemoveSlot(*this);
            FrontendAudio(12);
            result = true;
        }
        goto tail;
    }
    case PICKUP_FLOATINGPACKAGE: {
        // Sink under gravity (move speed at +0x68), integrate,
        // and become the floating variant at the water surface.
        At<float>(pObject, 0x70) += TimeStep * -0.01f;
        CVector& pos = PlaceablePos(pObject);
        pos.x += TimeStep * At<float>(pObject, 0x68);
        pos.y += TimeStep * At<float>(pObject, 0x6C);
        pos.z += TimeStep * At<float>(pObject, 0x70);
        UpdateRwMatrixOf(pObject);
        UpdateRwFrame(pObject);
        CVector& matrixPos = At<CVector>(At<void*>(pObject, 0x18), 0x30);
        float level;
        if (GetWaterLevel(matrixPos.x, matrixPos.y, matrixPos.z + 5.0f,
                          &level, true, nullptr) &&
            level >= matrixPos.z) {
            Type = PICKUP_FLOATINGPACKAGE_FLOATING;
        }
        goto tail;
    }
    default:
        break;
    }

    modelId = At<int16>(pObject, 0x32);
    {
        // Can the player collect it right now? Bribe pickups are
        // collected by vehicle, camera pickups never here,
        // savegame/2P pickups on foot when a mission may start,
        // everything else on foot.
        bool canCollect;
        auto pedClose = [&]() {
            CVector& pedPos = PlaceablePos(player);
            CVector& objPos = PlaceablePos(pObject);
            if (std::fabs(pedPos.z - objPos.z) >= 2.0f)
                return false;
            float dx = pedPos.x - objPos.x;
            float dy = pedPos.y - objPos.y;
            return dx * dx + dy * dy < 1.8f;
        };
        if (modelId == MI_PICKUP_BRIBE) {
            canCollect =
                vehicle ? IsSphereTouchingVehicle(
                              vehicle, PlaceablePos(pObject).x,
                              PlaceablePos(pObject).y,
                              PlaceablePos(pObject).z, 2.0f)
                        : pedClose();
        } else if (modelId == MI_PICKUP_CAMERA) {
            canCollect = false;
        } else if (modelId == MI_PICKUP_SAVEGAME ||
                   modelId == MI_PICKUP_2P_KILLFRENZY ||
                   modelId == MI_PICKUP_2P_COOP) {
            canCollect = CanPlayerStartMission(player) && !vehicle &&
                         IsAlive(player) && pedClose();
        } else {
            canCollect = !vehicle && IsAlive(player) && pedClose();
        }
        bool candidate =
            canCollect && !(At<uint32>(pObject, 0x1A4) & (1u << 25));
        void* pad = GetPadFromPlayer(player);
        if (pad) {
            // Quirk TERAMATI: GetPadFromPlayer is called twice.
            void* padAgain = GetPadFromPlayer(player);
            bool gate = At<uint16>(padAgain, 0x110) == 0 ||
                        modelId != 370;
            if (!(candidate && gate))
                goto tail;
        } else if (!candidate) {
            goto tail;
        }
    }

    // Types that give "goodies" (or special models) skip the
    // weapon-on-the-ground prompt logic.
    if (!((1u << Type) & 0xF6F40u) &&
        modelId != MI_PICKUP_BODYARMOUR &&
        modelId != MI_PICKUP_HEALTH &&
        modelId != MI_PICKUP_ADRENALINE && modelId != 370) {
        weaponType = WeaponTypeForModel(modelId);
        if (weaponType <= 46 && FrenzyOnGoing()) {
            bHelpMessageDisplayed = 0;
            State = 1;
            return false;
        }
        if (weaponType >= 1 && weaponType <= 46) {
            void* info = GetWeaponInfo(
                static_cast<eWeaponType>(weaponType), 1);
            int32 slot = At<int32>(info, 0x14);
            uint8* weaponInSlot = reinterpret_cast<uint8*>(player) +
                                  0x730 + slot * 0x20;
            int32 slotWeaponType = At<int32>(weaponInSlot, 0);
            if (slotWeaponType != weaponType) {
                // Streaming info byte +0x10, stride 0x14.
                if (StreamingInfoForModel[modelId * 0x14 + 0x10] != 1)
                    goto tail;
                bool promptPath =
                    slotWeaponType != 0 &&
                    (At<int32>(weaponInSlot, 0x0C) != 0 ||
                     (slot <= 5 && ((0x3Au >> slot) & 1u)));
                if (!promptPath) {
                    // No usable weapon in the slot: collect only
                    // after the post-weapon-change delay, unless
                    // a jetpack blocks it.
                    void* playerData = At<void*>(player, 0x540);
                    if (TimerMs - At<uint32>(playerData, 0x88) < 1500) {
                        CPickups::PlayerOnWeaponPickup = 6;
                        goto tail;
                    }
                    void* info2 = GetWeaponInfo(
                        static_cast<eWeaponType>(weaponType), 1);
                    if ((At<uint8>(info2, 0x18) & 0x02) ||
                        !GetTaskJetPack(
                            At<void*>(FindPlayerPed(-1), 0x538)))
                        goto goodies;
                    CPickups::PlayerOnWeaponPickup = 6;
                    goto tail;
                }
                CPickups::PlayerOnWeaponPickup = 6;
                if (slot >= 3 && slot <= 5 &&
                    (Type == PICKUP_ON_STREET || Type == PICKUP_ONCE ||
                     Type == PICKUP_ONCE_TIMEOUT)) {
                    ExtractAmmoFromPickup(player);
                    WeaponReload(weaponInSlot, nullptr);
                }
                void* info2 = GetWeaponInfo(
                    static_cast<eWeaponType>(weaponType), 1);
                bool canCollectWeapon;
                if ((At<uint8>(info2, 0x18) & 0x02) ||
                    !GetTaskJetPack(
                        At<void*>(FindPlayerPed(-1), 0x538))) {
                    bool target = GetTarget(GetPad(0), false);
                    canCollectWeapon = true;
                    if (CPickups::DisplayHelpMessage && !target &&
                        !bHelpMessageDisplayed) {
                        const char* key =
                            GetInputType() == 0 ? "PU_CF1" : "PU_HID";
                        SetHelpMessage(key, TextGet(TheText, key),
                                       false, false, false, 0);
                        if (CPickups::DisplayHelpMessage)
                            CPickups::DisplayHelpMessage--;
                        bHelpMessageDisplayed = 1;
                    }
                } else {
                    canCollectWeapon = false;
                }
                if (CollectPickupBuffer == 0) {
                    alignas(8) uint8 zeroVec2[8] = {};
                    canCollectWeapon =
                        canCollectWeapon &&
                        TouchIsReleased(29, zeroVec2, 6);
                }
                if (!canCollectWeapon)
                    goto tail;
                void* playerData = At<void*>(player, 0x540);
                if (TimerMs - At<uint32>(playerData, 0x88) < 1500)
                    goto tail;
                goto goodies;
            }
        }
    }

goodies:
    // Full armour/health, no wanted level for a bribe, kill
    // frenzy and jetpack gates, 2P mission gate, asset minimum.
    if (modelId == MI_PICKUP_BODYARMOUR &&
        At<float>(player, 0x6B4) >
            static_cast<float>(At<uint8>(PlayerInfo(playerIndex),
                                         0x18C)) -
                0.2f)
        goto tail;
    if (modelId == MI_PICKUP_HEALTH &&
        At<float>(player, 0x6AC) >
            static_cast<float>(At<uint8>(PlayerInfo(playerIndex),
                                         0x18B)) -
                0.2f)
        goto tail;
    if (modelId == MI_PICKUP_BRIBE) {
        void* wanted =
            At<void*>(At<void*>(FindPlayerPed(0), 0x540), 0);
        if (At<int32>(wanted, 0x2C) == 0)
            goto tail;
    }
    if (modelId == MI_PICKUP_KILLFRENZY &&
        (IsPlayerOnAMission() || FrenzyOnGoing() ||
         !LocalisationKillFrenzy()))
        goto tail;
    if (modelId == 370 &&
        GetTaskJetPack(At<void*>(player, 0x538)))
        goto tail;
    if (Type == PICKUP_2P && IsPlayerOnAMission())
        goto tail;
    if (Type == PICKUP_ASSET_REVENUE && CurrentValue < 10.0f)
        goto tail;

    if (modelId != MI_PICKUP_PROPERTY &&
        modelId != MI_PICKUP_PROPERTY_FORSALE && Type != PICKUP_2P)
        StartShake(GetPad(0), 120, 100, 0);

    weaponType = WeaponTypeForModel(modelId);

    switch (Type) {
    case PICKUP_ONCE:
    case PICKUP_ONCE_TIMEOUT:
    case PICKUP_ONCE_TIMEOUT_SLOW:
    case PICKUP_2P_SLOW:
        if (CPickups::GivePlayerGoodiesWithPickUpMI(
                At<uint16>(pObject, 0x32), playerIndex)) {
            RemoveSlot(*this);
            result = true;
            goto tail;
        }
        if (!DoesPlayerWantNewWeapon(
                player, static_cast<eWeaponType>(weaponType), false)) {
            ExtractAmmoFromPickup(player);
            goto tail;
        }
        if (weaponType != 0) {
            uint32 ammo =
                MonetaryValue != 0
                    ? static_cast<uint32>(MonetaryValue)
                    : (bNoAmmo ? 0
                               : AmmoForWeaponOnStreet[weaponType]);
            GiveDelayedWeapon(player,
                              static_cast<eWeaponType>(weaponType),
                              ammo);
            void* playerData = At<void*>(player, 0x540);
            int8 currentSlot = At<int8>(playerData, 0x2C);
            if (GetWeaponSlot(player, static_cast<eWeaponType>(0)) ==
                currentSlot) {
                At<int8>(At<void*>(player, 0x540), 0x2C) =
                    static_cast<int8>(GetWeaponSlot(
                        player,
                        static_cast<eWeaponType>(weaponType)));
            }
        }
        if (At<int16>(pObject, 0x32) != MI_PICKUP_SAVEGAME) {
            SetHelpMessage(nullptr, nullptr, true, false, false, 0);
            FrontendAudio(6);
        }
        RemoveSlot(*this);
        result = true;
        goto tail;

    case PICKUP_ON_STREET:
    case PICKUP_ON_STREET_SLOW:
        if (!CPickups::GivePlayerGoodiesWithPickUpMI(
                At<uint16>(pObject, 0x32), playerIndex)) {
            if (!DoesPlayerWantNewWeapon(
                    player, static_cast<eWeaponType>(weaponType),
                    false))
                goto tail;
            if (weaponType == 0) {
                if (vehicle &&
                    At<int16>(pObject, 0x32) == MI_PICKUP_CAMERA) {
                    FrontendAudio(11);
                    CPickups::bPickUpcamActivated = true;
                    CPickups::pPlayerVehicle = static_cast<CEntity*>(
                        FindPlayerVehicle(-1, false));
                    CPickups::StaticCamCoors = PlaceablePos(pObject);
                    CPickups::StaticCamStartTime = TimerMs;
                }
            } else {
                uint32 ammo =
                    MonetaryValue != 0
                        ? static_cast<uint32>(MonetaryValue)
                        : (bNoAmmo
                               ? 0
                               : AmmoForWeaponOnStreet[weaponType]);
                GiveDelayedWeapon(
                    player, static_cast<eWeaponType>(weaponType), ammo);
                void* playerData = At<void*>(player, 0x540);
                int8 currentSlot = At<int8>(playerData, 0x2C);
                if (GetWeaponSlot(player,
                                  static_cast<eWeaponType>(0)) ==
                    currentSlot) {
                    At<int8>(At<void*>(player, 0x540), 0x2C) =
                        static_cast<int8>(GetWeaponSlot(
                            player,
                            static_cast<eWeaponType>(weaponType)));
                }
                FrontendAudio(6);
            }
        }
        if (Type == PICKUP_ON_STREET_SLOW) {
            RegenerationTime =
                TimerMs +
                (At<int16>(pObject, 0x32) == MI_PICKUP_BRIBE ? 300000
                                                             : 360000);
        } else if (Type == PICKUP_ON_STREET) {
            RegenerationTime = TimerMs + 30000;
        }
        DeletePickUpObject(*this);
        State = 1;
        result = true;
        goto tail;

    case PICKUP_MONEY:
    case PICKUP_MONEY_DOESNTDISAPPEAR:
        // Quirk TERAMATI: always player 0's money.
        At<int32>(PlayerInfo(0), 0xF0) += MonetaryValue;
        RemoveSlot(*this);
        FrontendAudio(7);
        PedSay(player, 0xAC, 0, 1.0f, 0, 0, 0);
        result = true;
        goto tail;

    case PICKUP_ASSET_REVENUE: {
        int32& money = At<int32>(PlayerInfo(playerIndex), 0xF0);
        money = static_cast<int32>(CurrentValue +
                                   static_cast<float>(money));
        CurrentValue = 0.0f;
        FrontendAudio(7);
        goto tail;
    }

    case PICKUP_PROPERTY_LOCKED: {
        if (bHelpMessageDisplayed)
            goto tail;
        bHelpMessageDisplayed = 1;
        // Quirk TERAMATI: the key is resolved twice (GetInputType
        // called twice for TextIndex 1).
        char* firstKey = FindStringForTextIndex(TextIndex);
        char* secondKey = FindStringForTextIndex(TextIndex);
        SetHelpMessage(firstKey, TextGet(TheText, secondKey), false,
                       false, false, 0);
        goto tail;
    }

    case PICKUP_PROPERTY_FORSALE: {
        char key[16];
        std::strcpy(key, FindStringForTextIndex(TextIndex));
        std::size_t len = std::strlen(key);
        if (len >= 3 && key[len - 2] == '_')
            key[len - 1] = 'L';
        InsertNumberInString(TextGet(TheText, key), MonetaryValue, 0,
                             0, 0, 0, 0, gGxtString);
        SetHelpMessage(key, gGxtString, false, false, false, 0);
        if (CollectPickupBuffer == 0) {
            alignas(8) uint8 zeroVec2[8] = {};
            if (!TouchIsReleased(28, zeroVec2, 6))
                goto tail;
        }
        if (IsPlayerOnAMission()) {
            SetHelpMessage("PROP_2", TextGet(TheText, "PROP_2"), true,
                           false, false, 0);
            goto tail;
        }
        int32& money = At<int32>(PlayerInfo(PlayerInFocus), 0xF0);
        if (money - MonetaryValue < 0) {
            SetHelpMessage("PROP_1", TextGet(TheText, "PROP_1"), true,
                           false, false, 0);
            goto tail;
        }
        money -= MonetaryValue;
        SetHelpMessage(nullptr, nullptr, true, false, false, 0);
        RemoveSlot(*this);
        result = true;
        goto tail;
    }

    case PICKUP_2P: {
        void* pad = GetPad(1);
        if (TimerMs - At<uint32>(pad, 0x134) > 499) {
            if (bHelpMessageDisplayed)
                goto tail;
            bHelpMessageDisplayed = 1;
            SetHelpMessage("PU_2PLN", TextGet(TheText, "PU_2PLN"),
                           true, false, true, 0);
            goto tail;
        }
        WantsToDrawHud = 1;
        FrontendAudio(7);
        RemoveSlot(*this);
        SetHelpMessage(nullptr, nullptr, true, false, false, 0);
        Vec2PlayerStartLocation = FindPlayerCoors(-1);
        void* ped = FindPlayerPed(-1);
        void* matrix = At<void*>(ped, 0x18);
        F2PlayerStartHeading =
            matrix ? std::atan2(-At<float>(matrix, 0x10),
                                At<float>(matrix, 0x14))
                   : At<float>(ped, 0x14);
        result = true;
        goto tail;
    }

    default:
        goto tail;
    }

tail:
    // Expired once/money pickups remove themselves.
    if (!State &&
        (Type == PICKUP_ONCE_TIMEOUT ||
         Type == PICKUP_ONCE_TIMEOUT_SLOW || Type == PICKUP_MONEY) &&
        TimerMs > RegenerationTime) {
        RemoveSlot(*this);
    }
    return result;
}
