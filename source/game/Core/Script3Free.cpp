// Script3Free — see Script3Free.h for scope/status. Bodies
// follow the arm64 disassembly of the locked target build
// (SHA-256 12527bfd...c6af11) case by case; addresses/line
// numbers in comments are the original entry points and DWARF
// script3.cpp lines. Status: reversed, NOT verified on
// device. Claims are TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Canonical headers: RunningScript.h (CRunningScript layout +
// the three handler declarations), Vector.h (CVector).
// CTheScripts statics/functions used here are declared
// minimally below with their original mangled names — same
// practice as Scripts/RunningScript.cpp; coordinator dedupe.
// Other external classes are likewise minimal declarations
// with exact signatures (mangling TERAMATI from PLT
// relocations); entity fields are reached by raw offset.
// Data globals use asm-labelled aliases or static-member
// declarations with the original mangled names (GOT
// relocations TERAMATI).
#include "Script3Free.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <new>
#include <strings.h>

class CEntity;
class CObject;
class CVehicle;
class CAutomobile;
class CPedGroup;
enum eWeaponType : int32;
enum AssocGroupId : int32;
enum AnimationId : int32;
enum eExplosionType : int32;
enum eBlipType : int32;
enum eBlipDisplay : int32;
enum eZoneType : int32;

class CTask {
public:
    static void* operator new(std::size_t size);
    static void* operator new(std::size_t, void* p) { return p; }
    static void operator delete(void* p);
};
class CTaskComplexDie : public CTask {
public:
    CTaskComplexDie(eWeaponType, AssocGroupId, AnimationId, float,
                    float, bool, bool, int32, bool);
};
class CEvent {};
class CEventScriptCommand : public CEvent {
public:
    CEventScriptCommand(int32, CTask*, bool);
    ~CEventScriptCommand();
};
class CEventGroup {
public:
    CEvent* Add(CEvent& event, bool a);
};

class CMissionCleanup {
public:
    void AddEntityToList(int32 handle, uint8 type);
};
class CScriptResourceManager {
public:
    void AddToResourceManager(int32 ref, uint32 type,
                              CRunningScript* script);
    bool RemoveFromResourceManager(int32 ref, uint32 type,
                                   CRunningScript* script);
};

class CTheScripts {
public:
    static uint8 DbgFlag; // 0x7414F0
    static char UsedObjectArray[]; // 0x9F8404, stride 0x1C
    static CMissionCleanup MissionCleanUp; // 0x9F5C70
    static CScriptResourceManager ScriptResourceManager; // 0x9F66B8
    static uint8 bAddNextMessageToPreviousBriefs; // 0x9FF3C0
    static int32 LastRandomPedId; // 0x9F8400
    static uint32 LastMissionPassedTime; // 0x9F83FC
    static int32 GetActualScriptThingIndex(int32 ref, uint8 type);
    static bool IsPedStopped(CPed* ped);
    static void ClearSpaceForMissionEntity(const CVector& pos,
                                           CEntity* entity);
    static void DrawDebugSquare(float, float, float, float);
    static void DrawDebugCube(float, float, float, float, float,
                              float);
    static void HighlightImportantArea(unsigned long long, float,
                                       float, float,
                                       float, float);
};
class CAnimManager {
public:
    static int32 ms_numAnimAssocDefinitions; // 0xBA8918
    static const char* GetAnimGroupName(AssocGroupId group);
};
class CAutomobile {
public:
    void SetTaxiLight(bool on);
};
class CCamera {
public:
    // Padded to the canonical size (Core/Camera.h VALIDATE_SIZE
    // 0xDB0, TERAMATI); extern-only here, defined in
    // Camera.cpp (batch18 stub consistency).
    char m_pad0[0xDB0];
    void SetWideScreenOn();
    void SetWideScreenOff();
    void RestoreWithJumpCut();
    bool IsSphereVisible(const CVector& centre, float radius);
};
VALIDATE_SIZE(CCamera, 0xDB0);
class CCarCtrl {
public:
    static bool JoinCarWithRoadSystemGotoCoors(CVehicle* vehicle,
                                               const CVector& pos,
                                               bool a, bool b);
    static CVehicle* CreateCarForScript(int32 model, CVector pos,
                                        uint8 a);
};
class CClock {
public:
    static void StoreClock();
    static void RestoreClock();
};
class CCoronas {
public:
    static void RegisterCorona(unsigned long long id,
                               CEntity* entity, uint8 r,
                               uint8 g, uint8 b, uint8 a,
                               const CVector& pos, float size,
                               float range, uint8 c, uint8 d,
                               uint8 e, uint8 f, uint8 g2,
                               float h, bool i, float j, bool k,
                               float l, bool m, bool n);
};
class CCutsceneMgr {
public:
    static CVector ms_cutsceneOffset; // 0xC436B0
    static void LoadCutsceneData(const char* name);
    static void StartCutscene();
    static int32 GetCutsceneTimeInMilleseconds();
    static bool HasCutsceneFinished();
    static void DeleteCutsceneData();
};
class CDarkel {
public:
    static void StartFrenzy(eWeaponType weapon, int32 a, uint16 b,
                            int32 c, uint16* text, int32 d, int32 e,
                            int32 f, bool g, bool h);
    static uint16 ReadStatus();
    static void ResetModelsKilledByPlayer(int32 model);
    static int16 QueryModelsKilledByPlayer(int32 a, int32 b);
    static bool CheckDamagedWeaponType(int32 weapon, int32 type);
};
class CEntity {
public:
    void UpdateRwFrame();
    void SetupBigBuilding();
    CVector GetBoundCentre() const;
    float GetDistanceFromCentreOfMassToBaseOfModel();
};
class CExplosion {
public:
    static void AddExplosion(CEntity* a, CEntity* b,
                             eExplosionType type, CVector pos,
                             uint32 c, uint8 d, float e, uint8 f);
};
class CFireManager {
public:
    int16 StartScriptFire(const CVector& pos, CEntity* entity,
                          float size, uint8 a, int8 b, int32 c);
    bool IsScriptFireExtinguished(int16 fire);
    void RemoveScriptFire(int16 fire);
    void RemoveAllScriptFires();
};
class CGangs {
public:
    static void SetGangWeapons(int16 gang, int32 a, int32 b, int32 c);
};
class CGarages {
public:
    static int16 FindGarageIndex(char* name);
    static void ActivateGarage(int16 garage);
    static void DeActivateGarage(int16 garage);
    static void ChangeGarageType(int16 garage, uint8 type,
                                 uint32 a);
    static void SetTargetCarForMissionGarage(int16 garage,
                                             CAutomobile* vehicle);
};
struct RwMatrixTag;
class CMatrix {
public:
    void SetRotate(float x, float y, float z);
    void UpdateRwMatrix(RwMatrixTag* rwMatrix) const;
};
class CMessages {
public:
    static void AddBigMessageQ(uint16* text, uint32 time,
                               uint16 style);
    static void AddMessageJumpQWithNumber(uint16* text, uint32 time,
                                          uint16 style, int32 a,
                                          int32 b, int32 c, int32 d,
                                          int32 e, int32 f, bool brief);
    static void AddMessageWithNumber(const char* label, uint16* text,
                                     uint32 time, uint16 style,
                                     int32 a, int32 b, int32 c,
                                     int32 d, int32 e, int32 f,
                                     bool brief);
};
class CModelInfo {
public:
    static void* ms_modelInfoPtrs[]; // 0xB666E0
};
class CObject {
public:
    static CObject* Create(int32 model, bool a);
};
class CPad {
public:
    static CPad* GetPad(int32 pad);
};
struct CNodeAddress {
    uint32 value;
};
class CPathFind {
public:
    void SwitchPedRoadsOffInArea(float x1, float x2, float y1,
                                 float y2, float z1, float z2,
                                 bool a, bool b);
    CNodeAddress FindNodeClosestToCoors(CVector pos, uint8 type,
                                        float radius, bool a, bool b,
                                        bool c, bool d, bool e);
    CVector FindNodeCoorsForScript(CNodeAddress node, bool* found);
};
class CPed {
public:
    bool IsPlayer() const;
    void SetCharCreatedBy(uint8 createdBy);
};
class CPedGroups {
public:
    static CPedGroup* GetPedsGroup(const CPed* ped);
};
class CPhysical {
public:
    bool GetHasCollidedWith(CEntity* entity);
};
class CPickups {
public:
    static int32 GetActualPickupIndex(int32 index);
    static int32 GenerateNewOne(CVector pos, uint32 model, uint8 type,
                                uint32 a, uint32 b, bool c, char* d);
    static bool IsPickUpPickedUp(int32 pickup);
    static void RemovePickUp(int32 pickup);
};
class CPlaceable {
public:
    bool IsWithinArea(float x1, float y1, float x2, float y2) const;
};
class CPlayerInfo {
public:
    bool IsPlayerInRemoteMode();
};
class CPopulation {
public:
    static int32 ms_nTotalMissionPeds; // 0xC90AAC
};
class CProjectileInfo {
public:
    static bool IsProjectileInRange(float x1, float x2, float y1,
                                    float y2, float z1, float z2,
                                    bool a);
};
class CRadar {
public:
    static int32 GetActualBlipArrayIndex(int32 index);
    static int32 SetCoordBlip(eBlipType type, CVector pos, uint32 a,
                              eBlipDisplay display, char* name);
    static void SetBlipSprite(int32 blip, int32 sprite);
};
class CRestart {
public:
    static void CancelOverrideRestart();
};
class CSimpleTransform {
public:
    void UpdateRwMatrix(RwMatrixTag* rwMatrix) const;
};
class CStats {
public:
    static char LastMissionPassedName[]; // 0xBD630F
    static void IncrementStat(uint16 stat, float value);
    static void SetStatValue(uint16 stat, float value);
    static float GetStatValue(uint16 stat);
};
class CStreaming {
public:
    static char ms_aInfoForModel[]; // 0x8F2184, stride 0x14
    static void RequestModel(int32 model, int32 flags);
    static void RequestVehicleUpgrade(int32 model, int32 flags);
    static void LoadAllRequestedModels(bool a);
    static void SetMissionDoesntRequireModel(int32 model);
    static void RequestSpecialChar(int32 slot, const char* name,
                                   int32 flags);
    static bool HasSpecialCharLoaded(int32 slot);
    static void SetMissionDoesntRequireSpecialChar(int32 slot);
};
class SurfaceInfos_c {
public:
    bool IsShallowWater(uint32 surface);
};
class CText {
public:
    uint16* Get(const char* key);
};
class CTimer {
public:
    static uint32 m_snTimeInMilliseconds; // 0xBDC558
};
class CWaterLevel {
public:
    static bool GetWaterLevel(float x, float y, float z, float* level,
                              bool a, CVector* b);
};
class CWeapon {
public:
    bool IsTypeMelee() const;
};
class CWorld {
public:
    static char Players[]; // 0xBDC738, stride 0x1D8
    static uint8 PlayerInFocus; // 0xBDCAE8
    static void Add(CEntity* entity);
    static float FindGroundZForCoord(float x, float y);
    static float FindGroundZFor3DCoord(float x, float y, float z,
                                       bool* found, CEntity** entity);
    static float FindRoofZFor3DCoord(float x, float y, float z,
                                     bool* found);
    static void StopAllLawEnforcersInTheirTracks();
    static int32 FindPlayerSlotWithPedPointer(void* ped);
};
class CTheZones {
public:
    static bool DoesPointLieWithinZoneWithGivenName(const CVector* pos,
                                                    unsigned long long name,
                                                    eZoneType type);
};
CPed* FindPlayerPed(int32 player);
CVector FindPlayerCoors(int32 player);
void Menu_ShowNag();

// ---- data globals (asm aliases, original mangled names) ----
extern int32 ScriptParams[] asm("ScriptParams"); // 0xA001AC
extern CText ext_TheText asm("TheText");         // 0xCA0888
extern CCamera ext_TheCamera asm("TheCamera");   // 0xBBA8D0
extern CFireManager ext_gFireManager asm("gFireManager"); // 0xBC12D8
extern CPathFind ext_ThePaths asm("ThePaths");            // 0x9869C0
extern SurfaceInfos_c ext_g_surfaceInfos
    asm("g_surfaceInfos"); // 0xBD6B6C
extern uint16 ext_MI_MONEY asm("MI_MONEY"); // 0x886214

struct PoolView {
    uint8* objects; // +0x00
    uint8* flags;   // +0x08 generation bytes, sign = free
    int32 size;     // +0x10
    int32 _pad14;
};
VALIDATE_OFFSET(PoolView, objects, 0x00);
VALIDATE_OFFSET(PoolView, flags, 0x08);
VALIDATE_OFFSET(PoolView, size, 0x10);
extern PoolView* ext_pedPool asm("_ZN6CPools11ms_pPedPoolE");
extern PoolView* ext_vehiclePool asm("_ZN6CPools15ms_pVehiclePoolE");
extern PoolView* ext_objectPool asm("_ZN6CPools14ms_pObjectPoolE");

namespace {

int32& P(int32 i) { return ScriptParams[i]; }
float F(int32 i) {
    float f;
    std::memcpy(&f, &ScriptParams[i], 4);
    return f;
}
void SetF(int32 i, float f) { std::memcpy(&ScriptParams[i], &f, 4); }

template <typename T>
T& Field(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}
template <typename T>
const T& Field(const void* base, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + off);
}

// Position reference: matrix translation (+0x30) when m_pMat
// (+0x18) exists, else transform translation (+0x08). No null
// check, as in the original.
CVector& PosRef(void* entity) {
    void* mat = Field<void*>(entity, 0x18);
    return mat ? Field<CVector>(mat, 0x30)
               : Field<CVector>(entity, 0x08);
}

// Checked pool lookup exactly as inlined in the original:
// negative handle or generation mismatch -> nullptr (no bounds
// check on the index — quirk kept).
template <typename T>
T* PoolGet(PoolView* pool, int32 handle, int32 stride) {
    if (handle < 0)
        return nullptr;
    uint32 index = static_cast<uint32>(handle) >> 8;
    if (pool->flags[index] != (handle & 0xFF))
        return nullptr;
    return reinterpret_cast<T*>(pool->objects + index * stride);
}
// Unchecked pool lookup as inlined in the original: index only.
template <typename T>
T* PoolAt(PoolView* pool, int32 handle, int32 stride) {
    uint32 index = static_cast<uint32>(handle) >> 8;
    return reinterpret_cast<T*>(pool->objects +
                                static_cast<std::size_t>(index) *
                                    stride);
}
CPed* GetPed(int32 handle) {
    return PoolGet<CPed>(ext_pedPool, handle, 0x9C8);
}
CVehicle* GetVehicle(int32 handle) {
    return PoolGet<CVehicle>(ext_vehiclePool, handle, 0xC68);
}
CObject* GetObject(int32 handle) {
    return PoolGet<CObject>(ext_objectPool, handle, 0x220);
}
CPed* PedAt(int32 handle) {
    return PoolAt<CPed>(ext_pedPool, handle, 0x9C8);
}
CVehicle* VehicleAt(int32 handle) {
    return PoolAt<CVehicle>(ext_vehiclePool, handle, 0xC68);
}
// Handle for a pool element: generation byte | index << 8.
int32 PoolHandle(PoolView* pool, const void* element, int32 stride) {
    int32 index = static_cast<int32>(
        (static_cast<const uint8*>(element) - pool->objects) / stride);
    return pool->flags[index] | (index << 8);
}
// CWorld::Players element (stride 0x1D8), unchecked.
void* PlayerAt(int32 index) {
    return CWorld::Players + static_cast<std::size_t>(index) * 0x1D8;
}
// Model index from a script model parameter: negative means
// UsedObjectArray[-model].modelIndex (stride 0x1C, +0x18).
int32 UsedObjectModel(int32 model) {
    if (model >= 0)
        return model;
    return Field<int32>(CTheScripts::UsedObjectArray,
                        static_cast<std::size_t>(-model) * 0x1C + 0x18);
}
// Ground-Z fixup shared by the coordinate cases: only when
// z <= -100.0f (NaN z is kept — fcmp/b.gt quirk).
float GroundZ(float x, float y, float z, float add) {
    if (z > -100.0f)
        return z;
    return CWorld::FindGroundZForCoord(x, y) + add;
}
// Virtual call through the vtable byte offset the original
// loads (TERAMATI per call site).
template <typename Fn, typename... Args>
auto VCall(void* obj, std::size_t vtableOff, Args... args) {
    void* vtable = Field<void*>(obj, 0);
    Fn fn = reinterpret_cast<Fn>(Field<void*>(vtable, vtableOff));
    return fn(obj, args...);
}

} // namespace

// 0x40F46C, script3.cpp:99. Opcodes 500..598; 540/561/592 are
// no-ops returning 0, the rest of the unimplemented ones and
// every out-of-range id return 0xFF.
int8 CRunningScript::ProcessCommands500To599(int32 commandId) {
    switch (commandId) {
    case 500: { // :156 vehicle matrix z-component <= 0.3f
        CollectParameters(1);
        CVehicle* vehicle = VehicleAt(P(0));
        void* mat = Field<void*>(vehicle, 0x18);
        UpdateCompareFlag(Field<float>(mat, 0x28) <= 0.3f);
        return 0;
    }
    case 501: { // :190 store the player's ped handle
        CollectParameters(1);
        void* ped = Field<void*>(PlayerAt(P(0)), 0);
        P(0) = PoolHandle(ext_pedPool, ped, 0x9C8);
        StoreParameters(1);
        return 0;
    }
    case 502: // :208
        CRestart::CancelOverrideRestart();
        return 0;
    case 503: { // :215 wanted-level flag on the player ped
        CollectParameters(2);
        void* ped = Field<void*>(PlayerAt(P(0)), 0);
        void* wanted = Field<void*>(ped, 0x540);
        if (wanted)
            wanted = Field<void*>(wanted, 0);
        // Null wanted dereferences at +0x1E (quirk kept).
        uint8& flags = Field<uint8>(wanted, 0x1E);
        if (P(1) != 0) {
            flags |= 1;
            CWorld::StopAllLawEnforcersInTheirTracks();
        } else {
            flags &= 0xFE;
        }
        return 0;
    }
    case 505: { // :270 start frenzy; "DUMMY" label = no text
        char label[16];
        ReadTextLabelFromScript(label, 8);
        uint16* text = nullptr;
        if (strcasecmp(label, "DUMMY") != 0)
            text = ext_TheText.Get(label);
        CollectParameters(8);
        CDarkel::StartFrenzy(static_cast<eWeaponType>(P(0)), P(1),
                             static_cast<uint16>(P(2)), P(3), text,
                             P(4), P(5), P(6), P(7) != 0, false);
        return 0;
    }
    case 506: // :300
        P(0) = CDarkel::ReadStatus() & 0xFFFF;
        StoreParameters(1);
        return 0;
    case 507: // :309
        CollectParameters(1);
        SetF(0, std::sqrt(F(0)));
        StoreParameters(1);
        return 0;
    case 514: // :347 locate char/car family
    case 515:
    case 516:
    case 517:
    case 518:
    case 519:
        LocateCharCarCommand(commandId);
        return 0;
    case 520: { // :353 random float in [P0, P1]
        CollectParameters(2);
        float lo = F(0), hi = F(1);
        // CGeneral::GetRandomNumberInRange inlined: rand() *
        // 4.656612873e-10f (1/2^31), fmadd (TERAMATI).
        SetF(0, std::fmaf(hi - lo,
                          static_cast<float>(std::rand()) *
                              4.656612873077393e-10f,
                          lo));
        StoreParameters(1);
        return 0;
    }
    case 521: { // :369 random int in [P0, P1]
        CollectParameters(2);
        // (rand() & 0xFFFF) * 1.52587890625e-05f (1/65536).
        float t = static_cast<float>(std::rand() & 0xFFFF) *
                  1.52587890625e-05f;
        P(0) = P(0) + static_cast<int32>(t * static_cast<float>(
                                                 P(1) - P(0)));
        StoreParameters(1);
        return 0;
    }
    case 522: { // :384
        CollectParameters(2);
        CVehicle* vehicle = GetVehicle(P(0));
        if (vehicle)
            Field<int32>(vehicle, 0x684) = P(1);
        return 0;
    }
    case 523: { // :403 virtual call vtable+0x150(vehicle, 0, 0)
        CollectParameters(1);
        CVehicle* vehicle = VehicleAt(P(0));
        VCall<void (*)(void*, void*, int32)>(vehicle, 0x150, nullptr,
                                             0);
        return 0;
    }
    case 524: // :418
        CollectParameters(4);
        CExplosion::AddExplosion(nullptr, nullptr,
                                 static_cast<eExplosionType>(P(3)),
                                 CVector(F(0), F(1), F(2)), 0, 1,
                                 -1.0f, 0);
        return 0;
    case 525: { // :434 vehicle matrix z-component >= 0
        CollectParameters(1);
        CVehicle* vehicle = VehicleAt(P(0));
        void* mat = Field<void*>(vehicle, 0x18);
        UpdateCompareFlag(Field<float>(mat, 0x28) >= 0.0f);
        return 0;
    }
    case 531: { // :688 create pickup
        CollectParameters(5);
        int32 model = UsedObjectModel(P(0));
        float z = GroundZ(F(2), F(3), F(4), 0.5f);
        // Result discarded (quirk kept).
        CPickups::GetActualPickupIndex(
            CollectNextParameterWithoutIncreasingPC());
        P(0) = CPickups::GenerateNewOne(CVector(F(2), F(3), z),
                                        static_cast<uint32>(model),
                                        static_cast<uint8>(P(1)), 0, 0,
                                        false, nullptr);
        StoreParameters(1);
        return 0;
    }
    case 532: // :736
        CollectParameters(1);
        UpdateCompareFlag(CPickups::IsPickUpPickedUp(P(0)) & 1);
        return 0;
    case 533: // :755
        CollectParameters(1);
        CPickups::RemovePickUp(P(0));
        return 0;
    case 534: { // :766 taxi light; null vehicle still called
        CollectParameters(2);
        CAutomobile* vehicle =
            reinterpret_cast<CAutomobile*>(GetVehicle(P(0)));
        vehicle->SetTaxiLight(P(1) != 0);
        return 0;
    }
    case 535: { // :795 big message, style = P1 - 1
        char label[16];
        ReadTextLabelFromScript(label, 8);
        uint16* text = ext_TheText.Get(label);
        CollectParameters(2);
        CMessages::AddBigMessageQ(text, static_cast<uint32>(P(0)),
                                  static_cast<uint16>(P(1) - 1));
        return 0;
    }
    case 539: { // :899 garage target car
        char label[16];
        ReadTextLabelFromScript(label, 8);
        int16 garage = CGarages::FindGarageIndex(label);
        CollectParameters(1);
        if (garage < 0)
            return 0;
        CGarages::SetTargetCarForMissionGarage(
            garage, reinterpret_cast<CAutomobile*>(GetVehicle(P(0))));
        return 0;
    }
    case 545: { // :1053 pad flag byte +0x12C
        CollectParameters(2);
        CPad* pad = CPad::GetPad(P(0));
        Field<uint8>(pad, 0x12C) = P(1) != 0;
        return 0;
    }
    case 547: { // :1100 kill ped / set ped health
        CollectParameters(2);
        CPed* ped = GetPed(P(0));
        if (P(1) == 0) {
            void* mem = CTask::operator new(0x38);
            CTask* task = new (mem) CTaskComplexDie(
                static_cast<eWeaponType>(0),
                static_cast<AssocGroupId>(0),
                static_cast<AnimationId>(15), 4.0f, 0.0f, false,
                false, 0, false);
            CEventScriptCommand event(3, task, false);
            // Null ped dereferences at +0x538 (quirk kept).
            void* intelligence = Field<void*>(ped, 0x538);
            reinterpret_cast<CEventGroup*>(
                static_cast<uint8*>(intelligence) + 0xC8)
                ->Add(event, false);
        } else if (ped->IsPlayer()) {
            int32 slot = CWorld::FindPlayerSlotWithPedPointer(ped);
            uint8 cap = Field<uint8>(PlayerAt(slot), 0x18B);
            int32 health = P(1) > cap ? cap : P(1);
            Field<float>(ped, 0x6AC) = static_cast<float>(health);
        } else {
            float health = static_cast<float>(P(1));
            float oldMax = Field<float>(ped, 0x6B0);
            Field<float>(ped, 0x6AC) = health;
            if (oldMax == 100.0f)
                Field<float>(ped, 0x6B0) = health;
        }
        return 0;
    }
    case 548: { // :1143 vehicle float +0x634 = (float)P1
        CollectParameters(2);
        CVehicle* vehicle = VehicleAt(P(0));
        Field<float>(vehicle, 0x634) = static_cast<float>(P(1));
        return 0;
    }
    case 550: // :1189 ped health as int
        CollectParameters(1);
        P(0) = static_cast<int32>(
            Field<float>(PedAt(P(0)), 0x6AC));
        StoreParameters(1);
        return 0;
    case 551: // :1209 vehicle float +0x634 as int
        CollectParameters(1);
        P(0) = static_cast<int32>(
            Field<float>(VehicleAt(P(0)), 0x634));
        StoreParameters(1);
        return 0;
    case 553: { // :1250 vehicle bytes +0x574/+0x575
        CollectParameters(3);
        CVehicle* vehicle = VehicleAt(P(0));
        Field<uint8>(vehicle, 0x574) = static_cast<uint8>(P(1));
        Field<uint8>(vehicle, 0x575) = static_cast<uint8>(P(2));
        return 0;
    }
    case 554: // :1277 ped roads off in area
    case 555: { // :1322 ped roads on in area
        CollectParameters(6);
        float x1 = std::fmin(F(0), F(3)), x2 = std::fmax(F(0), F(3));
        float y1 = std::fmin(F(1), F(4)), y2 = std::fmax(F(1), F(4));
        float z1 = std::fmin(F(2), F(5)), z2 = std::fmax(F(2), F(5));
        ext_ThePaths.SwitchPedRoadsOffInArea(x1, x2, y1, y2, z1, z2,
                                             commandId == 555, false);
        return 0;
    }
    case 565: // :1601 collect only
        CollectParameters(3);
        return 0;
    case 566: // :1616 collect only
        CollectParameters(2);
        return 0;
    case 567: // :1630
        CollectParameters(4);
        CGangs::SetGangWeapons(static_cast<int16>(P(0)), P(1), P(2),
                               P(3));
        return 0;
    case 571: { // :1755 ped has collided with object
        CollectParameters(2);
        CPed* ped = GetPed(P(0));
        CObject* object = GetObject(P(1));
        // Null ped dereferences at +0x585 (quirk kept).
        if ((Field<uint8>(ped, 0x585) & 1) &&
            Field<void*>(ped, 0x708) != nullptr) {
            UpdateCompareFlag(0);
            return 0;
        }
        UpdateCompareFlag(
            reinterpret_cast<CPhysical*>(ped)->GetHasCollidedWith(
                reinterpret_cast<CEntity*>(object)) &
            1);
        return 0;
    }
    case 572: { // :1798 request special char
        CollectParameters(1);
        P(0) = P(0) - 1;
        char label[16];
        ReadTextLabelFromScript(label, 8);
        for (int i = 0; i < 8; i++)
            if (label[i] >= 'A' && label[i] <= 'Z')
                label[i] = static_cast<char>(label[i] + 0x20);
        CStreaming::RequestSpecialChar(P(0), label, 12);
        CTheScripts::ScriptResourceManager.AddToResourceManager(
            P(0) + 0x122, 2, this);
        return 0;
    }
    case 573: // :1829
        CollectParameters(1);
        P(0) = P(0) - 1;
        UpdateCompareFlag(CStreaming::HasSpecialCharLoaded(P(0)) & 1);
        return 0;
    case 577: { // :1923 player in remote mode
        CollectParameters(1);
        CPlayerInfo* player =
            reinterpret_cast<CPlayerInfo*>(PlayerAt(P(0)));
        UpdateCompareFlag(player->IsPlayerInRemoteMode() & 1);
        return 0;
    }
    case 578: { // :1946 vehicle flags + driver ped
        CollectParameters(2);
        CVehicle* vehicle = VehicleAt(P(0));
        uint8& flags = Field<uint8>(vehicle, 0x61A);
        flags = static_cast<uint8>((flags & 0xF8) | (P(1) & 7));
        Field<void*>(vehicle, 0x650) = FindPlayerPed(-1);
        return 0;
    }
    case 580: // :1985 cutscene offset
        CollectParameters(3);
        CCutsceneMgr::ms_cutsceneOffset = CVector(F(0), F(1), F(2));
        return 0;
    case 581: { // :2002 ped anim group by name
        CollectParameters(1);
        CPed* ped = GetPed(P(0));
        char label[16];
        ReadTextLabelFromScript(label, 16);
        int32 num = CAnimManager::ms_numAnimAssocDefinitions;
        int32 index = 0;
        if (num >= 1) {
            int32 count = 0;
            for (;;) {
                bool match =
                    strcasecmp(label, CAnimManager::GetAnimGroupName(
                                          static_cast<AssocGroupId>(
                                              count & 0xFFFF))) == 0;
                if (!match)
                    count++;
                index = count & 0xFFFF;
                if (num <= index || match)
                    break;
            }
        }
        // Null ped dereferences at +0x630 (quirk kept).
        Field<int32>(ped, 0x630) = index;
        return 0;
    }
    case 583: { // :2054 request model
        CollectParameters(1);
        int32 model = UsedObjectModel(P(0));
        CStreaming::RequestModel(model, 12);
        CTheScripts::ScriptResourceManager.AddToResourceManager(
            model, 2, this);
        return 0;
    }
    case 584: { // :2078 model loaded?
        CollectParameters(1);
        int32 model = UsedObjectModel(P(0));
        uint8 state = Field<uint8>(
            CStreaming::ms_aInfoForModel,
            static_cast<std::size_t>(model) * 0x14 + 0x10);
        UpdateCompareFlag(state == 1);
        return 0;
    }
    case 585: { // :2107 release model
        CollectParameters(1);
        int32 model = UsedObjectModel(P(0));
        bool removed =
            CTheScripts::ScriptResourceManager
                .RemoveFromResourceManager(model, 2, this);
        if (static_cast<uint8>(removed) != 0)
            CStreaming::SetMissionDoesntRequireModel(model);
        return 0;
    }
    case 591: { // :2219 corona at a position
        CollectParameters(9);
        float z = GroundZ(F(0), F(1), F(2), 0.0f);
        // Id mixes truncated this/PCPointer values (quirk kept).
        uint32 id = static_cast<uint32>(
            F(0) + 3000.0f +
            static_cast<float>(static_cast<uint32>(
                (F(1) + 3000.0f) * 12001.0f)));
        id += static_cast<uint32>(
            reinterpret_cast<std::uintptr_t>(this));
        id += static_cast<uint32>(
            reinterpret_cast<std::uintptr_t>(PCPointer));
        CCoronas::RegisterCorona(
            id, nullptr, static_cast<uint8>(P(6)),
            static_cast<uint8>(P(7)), static_cast<uint8>(P(8)), 255,
            CVector(F(0), F(1), z), F(3), 450.0f,
            static_cast<uint8>(P(4)), static_cast<uint8>(P(5)), 1, 0,
            0, 0.0f, false, 1.5f, false, 15.0f, false, false);
        return 0;
    }
    case 595: // :2292
        CClock::StoreClock();
        return 0;
    case 596: // :2299
        CClock::RestoreClock();
        return 0;
    case 598: { // :2338 player byte +0x118 == 0
        CollectParameters(1);
        UpdateCompareFlag(Field<uint8>(PlayerAt(P(0)), 0x118) == 0);
        return 0;
    }
    case 540:
    case 561:
    case 592:
        return 0;
    default:
        return static_cast<int8>(0xFF);
    }
}

// 0x4103BC, script3.cpp:2382. Opcodes 659..697; 676/677 are
// no-ops returning 0, the rest of the unimplemented ones and
// every out-of-range id return 0xFF.
int8 CRunningScript::ProcessCommands600To699(int32 commandId) {
    switch (commandId) {
    case 659: // :3362
        P(0) = 0;
        StoreParameters(1);
        return 0;
    case 660: { // :3369 vehicle byte +0xA84 bit1 = (P1 == 0)
        CollectParameters(2);
        CVehicle* vehicle = VehicleAt(P(0));
        uint8& flags = Field<uint8>(vehicle, 0xA84);
        flags = static_cast<uint8>(P(1) != 0 ? (flags & 0xFD)
                                             : (flags | 2));
        return 0;
    }
    case 661: { // :3417 release special char
        CollectParameters(1);
        int32 slot = P(0) - 1;
        P(0) = slot;
        bool removed =
            CTheScripts::ScriptResourceManager
                .RemoveFromResourceManager(slot + 0x122, 2, this);
        if (static_cast<uint8>(removed) != 0)
            CStreaming::SetMissionDoesntRequireSpecialChar(slot);
        return 0;
    }
    case 662: // :3434
        CollectParameters(1);
        CDarkel::ResetModelsKilledByPlayer(P(0));
        return 0;
    case 663: // :3445 arguments swapped (TERAMATI)
        CollectParameters(2);
        P(0) = CDarkel::QueryModelsKilledByPlayer(P(1), P(0));
        StoreParameters(1);
        return 0;
    case 664: { // :3463 activate garage
        char label[16];
        ReadTextLabelFromScript(label, 8);
        int16 garage = CGarages::FindGarageIndex(label);
        if (garage >= 0)
            CGarages::ActivateGarage(garage);
        return 0;
    }
    case 667: { // :3516 create object
        CollectParameters(4);
        int32 model = UsedObjectModel(P(0));
        void* info = CModelInfo::ms_modelInfoPtrs[model];
        Field<uint8>(info, 0x26) = 0xFF;
        CObject* object = CObject::Create(model, false);
        uint8 createdBy = 6;
        if (!bIsThisAStreamedScript &&
            static_cast<uint8>(ScriptBrainType) == 0xFF)
            createdBy = 2;
        Field<uint8>(object, 0x1A0) = createdBy;
        float x = F(1), y = F(2);
        float z = GroundZ(x, y, F(3), 0.0f);
        // CPlaceable::SetPosition + SetHeading(0) inlined
        // (Placeable.h:201/219): with a matrix the position is
        // saved, the matrix rotation reset, then the position
        // added back; without one the transform is written and
        // its heading (+0x14) zeroed.
        void* mat = Field<void*>(object, 0x18);
        if (mat) {
            Field<CVector>(mat, 0x30) = CVector(x, y, z);
            CVector saved = Field<CVector>(mat, 0x30);
            reinterpret_cast<CMatrix*>(mat)->SetRotate(0.0f, 0.0f,
                                                       0.0f);
            CVector& pos = Field<CVector>(mat, 0x30);
            pos.x += saved.x;
            pos.y += saved.y;
            pos.z += saved.z;
        } else {
            Field<CVector>(object, 0x08) = CVector(x, y, z);
            Field<float>(object, 0x14) = 0.0f;
        }
        // CEntity::UpdateRwMatrix inlined (Entity.h:540).
        void* rwObject = Field<void*>(object, 0x20);
        if (rwObject) {
            void* rwMatrix = static_cast<uint8*>(
                                 Field<void*>(rwObject, 0x08)) +
                             0x20;
            if (mat)
                reinterpret_cast<CMatrix*>(mat)->UpdateRwMatrix(
                    reinterpret_cast<RwMatrixTag*>(rwMatrix));
            else
                reinterpret_cast<CSimpleTransform*>(
                    static_cast<uint8*>(static_cast<void*>(object)) +
                    0x08)
                    ->UpdateRwMatrix(
                        reinterpret_cast<RwMatrixTag*>(rwMatrix));
        }
        reinterpret_cast<CEntity*>(object)->UpdateRwFrame();
        if (VCall<int32 (*)(void*)>(info, 0x20) != 0)
            reinterpret_cast<CEntity*>(object)->SetupBigBuilding();
        CTheScripts::ClearSpaceForMissionEntity(CVector(x, y, z),
                                                reinterpret_cast<
                                                    CEntity*>(object));
        CWorld::Add(reinterpret_cast<CEntity*>(object));
        P(0) = PoolHandle(ext_objectPool, object, 0x220);
        StoreParameters(1);
        if (IsThisAMissionScript)
            CTheScripts::MissionCleanUp.AddEntityToList(P(0), 3);
        return 0;
    }
    case 672: { // :3765 ped stopped
        CollectParameters(1);
        CPed* ped = GetPed(P(0));
        UpdateCompareFlag(
            static_cast<uint8>(CTheScripts::IsPedStopped(ped)) != 0);
        return 0;
    }
    case 675: // :3857 widescreen
        CollectParameters(1);
        if (P(0) != 0)
            ext_TheCamera.SetWideScreenOn();
        else
            ext_TheCamera.SetWideScreenOff();
        return 0;
    case 679: // :3981 coord blip, type 5 / colour 2
    case 680: { // :4022 coord blip, type 4 / colour 5
        CollectParameters(4);
        float z = GroundZ(F(0), F(1), F(2), 0.0f);
        // Result discarded (quirk kept).
        CRadar::GetActualBlipArrayIndex(
            CollectNextParameterWithoutIncreasingPC());
        int32 blip = CRadar::SetCoordBlip(
            static_cast<eBlipType>(commandId == 679 ? 5 : 4),
            CVector(F(0), F(1), z),
            static_cast<uint32>(commandId == 679 ? 2 : 5),
            static_cast<eBlipDisplay>(3), ScriptName);
        CRadar::SetBlipSprite(blip, P(3));
        P(0) = blip;
        StoreParameters(1);
        return 0;
    }
    case 681: // :4063 ped flags bit22
    case 682: { // :4085 vehicle flags bit22
        CollectParameters(2);
        void* entity = commandId == 681
                           ? static_cast<void*>(PedAt(P(0)))
                           : static_cast<void*>(VehicleAt(P(0)));
        uint32& flags = Field<uint32>(entity, 0x64);
        flags = P(1) != 0 ? (flags | 0x400000u)
                          : (flags & ~0x400000u);
        return 0;
    }
    case 683: // :4107 ped flags bits 18/19/23/20/21
    case 684: { // :4166 vehicle flags, same bits
        CollectParameters(6);
        void* entity = commandId == 683
                           ? static_cast<void*>(PedAt(P(0)))
                           : static_cast<void*>(VehicleAt(P(0)));
        uint32 flags = Field<uint32>(entity, 0x64);
        const uint32 bits[5] = {0x40000u, 0x80000u, 0x800000u,
                                0x100000u, 0x200000u};
        for (int i = 0; i < 5; i++)
            flags = P(1 + i) != 0 ? (flags | bits[i])
                                  : (flags & ~bits[i]);
        Field<uint32>(entity, 0x64) = flags;
        return 0;
    }
    case 697: { // :4248 deactivate garage
        char label[16];
        ReadTextLabelFromScript(label, 8);
        int16 garage = CGarages::FindGarageIndex(label);
        if (garage >= 0)
            CGarages::DeActivateGarage(garage);
        return 0;
    }
    case 676:
    case 677:
        return 0;
    default:
        return static_cast<int8>(0xFF);
    }
}

// 0x410A38, script3.cpp:4316. Opcodes 703..798; 741/742/755/
// 793 are no-ops returning 0, the rest of the unimplemented
// ones and every out-of-range id return 0xFF.
int8 CRunningScript::ProcessCommands700To799(int32 commandId) {
    switch (commandId) {
    case 703: { // :4468 vehicle in shallow water
        CollectParameters(1);
        CVehicle* vehicle = GetVehicle(P(0));
        if (!vehicle) {
            UpdateCompareFlag(0);
            return 0;
        }
        if (Field<uint8>(vehicle, 0x65) & 1) {
            UpdateCompareFlag(1);
            return 0;
        }
        if (Field<uint16>(vehicle, 0x32) != 0x21B ||
            !(Field<float>(vehicle, 0x9F0) < 1.0f)) {
            UpdateCompareFlag(0);
            return 0;
        }
        UpdateCompareFlag(static_cast<uint8>(
                              ext_g_surfaceInfos.IsShallowWater(
                                  Field<uint8>(vehicle, 0x963))) !=
                          0);
        return 0;
    }
    case 704: // :4500 closest ped node coordinates
    case 705: { // :4542 closest vehicle node coordinates
        CollectParameters(3);
        float z = GroundZ(F(0), F(1), F(2), 0.0f);
        // Radius 999999.875f (TERAMATI constant).
        CNodeAddress node = ext_ThePaths.FindNodeClosestToCoors(
            CVector(F(0), F(1), z), commandId == 704 ? 1 : 0,
            999999.875f, commandId == 704, commandId == 705, false,
            false, false);
        uint8 found = 0;
        if (commandId == 704) {
            if ((~node.value & 0xFFFF) == 0) {
                SetF(0, 0.0f);
                SetF(1, 0.0f);
                SetF(2, 0.0f);
            } else {
                // Node array: ThePaths + (node & 0xFFFF) * 8 +
                // 0x1008, element stride 0x28, int16 coordinates
                // at +0x10 scaled by 0.125 (pathfind.h:630/307).
                void* nodes = *reinterpret_cast<void**>(
                    reinterpret_cast<uintptr_t>(&ext_ThePaths) +
                    0x1008 + (node.value & 0xFFFF) * 8);
                void* element = static_cast<uint8*>(nodes) +
                                ((node.value >> 16) & 0xFFFF) * 0x28;
                SetF(0, Field<int16>(element, 0x10) * 0.125f);
                SetF(1, Field<int16>(element, 0x12) * 0.125f);
                SetF(2, Field<int16>(element, 0x14) * 0.125f);
                found = 1;
            }
        } else {
            bool nodeFound = false;
            CVector pos =
                ext_ThePaths.FindNodeCoorsForScript(node, &nodeFound);
            if (!nodeFound) {
                SetF(0, 0.0f);
                SetF(1, 0.0f);
                SetF(2, z);
            } else {
                SetF(0, pos.x);
                SetF(1, pos.y);
                SetF(2, z);
                found = 1;
            }
        }
        StoreParameters(3);
        UpdateCompareFlag(found);
        return 0;
    }
    case 706: { // :4588 vehicle goto coordinates
        CollectParameters(4);
        CVehicle* vehicle = GetVehicle(P(0));
        float z = GroundZ(F(1), F(2), F(3), 0.0f);
        // Null vehicle dereferenced by both calls (quirk kept).
        z += reinterpret_cast<CEntity*>(vehicle)
                 ->GetDistanceFromCentreOfMassToBaseOfModel();
        bool joined = CCarCtrl::JoinCarWithRoadSystemGotoCoors(
            vehicle, CVector(F(1), F(2), z), false, false);
        uint8& autopilot = Field<uint8>(vehicle, 0x4EA);
        if (static_cast<uint8>(autopilot - 0x39) >= 2)
            autopilot = static_cast<uint8>(joined) != 0 ? 13 : 12;
        uint8& entityFlags = Field<uint8>(vehicle, 0x5A);
        entityFlags =
            static_cast<uint8>(0x18 | (entityFlags & 7));
        uint64& flags = Field<uint64>(vehicle, 0x568);
        flags = (flags & 0x20000000000ull) ? (flags & ~0x10ull)
                                           : (flags | 0x10ull);
        uint8& counter = Field<uint8>(vehicle, 0x500);
        counter = counter > 1 ? static_cast<uint8>(counter + 1) : 1;
        Field<uint32>(vehicle, 0x4DC) =
            CTimer::m_snTimeInMilliseconds;
        return 0;
    }
    case 714: // :4712 vehicle sphere visible
    case 715: // :4733 ped sphere visible
    case 716: { // :4754 object sphere visible
        CollectParameters(1);
        void* entity = commandId == 714
                           ? static_cast<void*>(GetVehicle(P(0)))
                           : commandId == 715
                                 ? static_cast<void*>(GetPed(P(0)))
                                 : static_cast<void*>(GetObject(P(0)));
        // Null entity dereferenced (quirk kept).
        CVector centre =
            reinterpret_cast<CEntity*>(entity)->GetBoundCentre();
        int16 model = Field<int16>(entity, 0x32);
        void* info = CModelInfo::ms_modelInfoPtrs[model];
        void* colModel = Field<void*>(info, 0x30);
        float radius = Field<float>(colModel, 0x24);
        UpdateCompareFlag(
            ext_TheCamera.IsSphereVisible(centre, radius) & 1);
        return 0;
    }
    case 718: { // :4798 ground z for 3d coord
        CollectParameters(3);
        bool found = false;
        SetF(0, CWorld::FindGroundZFor3DCoord(F(0), F(1), F(2),
                                              &found, nullptr));
        StoreParameters(1);
        return 0;
    }
    case 719: { // :4819 start script fire
        CollectParameters(5);
        float z = GroundZ(F(0), F(1), F(2), 0.0f);
        P(0) = ext_gFireManager.StartScriptFire(
            CVector(F(0), F(1), z), nullptr, 0.8f, 1,
            static_cast<int8>(P(3)), P(4));
        StoreParameters(1);
        return 0;
    }
    case 720: { // :4847 script fire extinguished
        CollectParameters(1);
        int32 fire =
            CTheScripts::GetActualScriptThingIndex(P(0), 5);
        if (static_cast<uint32>(fire) > 0x3B) {
            UpdateCompareFlag(0);
            return 0;
        }
        UpdateCompareFlag(static_cast<uint8>(
                              ext_gFireManager.IsScriptFireExtinguished(
                                  static_cast<int16>(fire))) != 0);
        return 0;
    }
    case 721: { // :4870 remove script fire
        CollectParameters(1);
        int32 fire =
            CTheScripts::GetActualScriptThingIndex(P(0), 5);
        if (static_cast<uint32>(fire) <= 0x3B)
            ext_gFireManager.RemoveScriptFire(
                static_cast<int16>(fire));
        return 0;
    }
    case 723: { // :4909 vehicle goto coordinates (water level)
        CollectParameters(4);
        CVehicle* vehicle = GetVehicle(P(0));
        float waterLevel = 0.0f;
        if (F(3) <= -100.0f)
            CWaterLevel::GetWaterLevel(F(1), F(2), F(3), &waterLevel,
                                       true, nullptr);
        // Null vehicle dereferenced below (quirk kept).
        uint8& autopilot = Field<uint8>(vehicle, 0x4EA);
        if (static_cast<uint8>(autopilot - 0x39) >= 2)
            autopilot = 14;
        Field<float>(vehicle, 0x524) = waterLevel;
        uint8& entityFlags = Field<uint8>(vehicle, 0x5A);
        entityFlags =
            static_cast<uint8>(0x18 | (entityFlags & 7));
        uint64& flags = Field<uint64>(vehicle, 0x568);
        flags = (flags & 0x20000000000ull) ? (flags & ~0x10ull)
                                           : (flags | 0x10ull);
        Field<float>(vehicle, 0x51C) = F(1);
        Field<float>(vehicle, 0x520) = F(2);
        uint8& counter = Field<uint8>(vehicle, 0x500);
        counter = counter > 1 ? static_cast<uint8>(counter + 1) : 1;
        Field<uint32>(vehicle, 0x4DC) =
            CTimer::m_snTimeInMilliseconds;
        return 0;
    }
    case 724: { // :4950 vehicle stop
        CollectParameters(1);
        CVehicle* vehicle = GetVehicle(P(0));
        // Null vehicle dereferenced below (quirk kept).
        uint8& autopilot = Field<uint8>(vehicle, 0x4EA);
        if (static_cast<uint8>(autopilot - 0x39) >= 2)
            autopilot = 0;
        uint8& entityFlags = Field<uint8>(vehicle, 0x5A);
        entityFlags =
            static_cast<uint8>(0x18 | (entityFlags & 7));
        Field<uint64>(vehicle, 0x568) &= ~0x10ull;
        Field<uint8>(vehicle, 0x500) = 0;
        return 0;
    }
    case 726: { // :5020 ped in area
        CollectParameters(6);
        CPed* ped = PedAt(P(0));
        if (Field<uint8>(ped, 0x586) & 1)
            UpdateCompareFlag(static_cast<uint8>(
                                  reinterpret_cast<CPlaceable*>(ped)
                                      ->IsWithinArea(F(1), F(2), F(3),
                                                     F(4))) != 0);
        else
            UpdateCompareFlag(0);
        if (P(5) != 0) {
            // Id mixes PCPointer with truncated this (quirk).
            unsigned long long id =
                reinterpret_cast<std::uintptr_t>(PCPointer) +
                        static_cast<uint32>(
                            reinterpret_cast<std::uintptr_t>(this));
            CTheScripts::HighlightImportantArea(id, F(1), F(2), F(3),
                                                F(4), -100.0f);
        }
        if (CTheScripts::DbgFlag)
            CTheScripts::DrawDebugSquare(F(1), F(2), F(3), F(4));
        return 0;
    }
    case 728: { // :5091 ped weapon type
        CollectParameters(2);
        CPed* ped = GetPed(P(0));
        // Null ped dereferenced below (quirk kept).
        void* weapon = static_cast<uint8*>(static_cast<void*>(ped)) +
                       static_cast<int32>(
                           Field<int8>(ped, 0x8DC)) *
                           0x20 +
                       0x730;
        if (P(1) == 0x38 &&
            reinterpret_cast<CWeapon*>(weapon)->IsTypeMelee()) {
            UpdateCompareFlag(1);
            return 0;
        }
        UpdateCompareFlag(Field<int32>(weapon, 0) == P(1));
        return 0;
    }
    case 731: { // :5147 vehicle byte +0x500 = (int)P1
        CollectParameters(2);
        CVehicle* vehicle = VehicleAt(P(0));
        Field<uint8>(vehicle, 0x500) =
            static_cast<uint8>(static_cast<int32>(F(1)));
        return 0;
    }
    case 733: { // :5249 random ped in zone
        char label[16];
        ReadTextLabelFromScript(label, 8);
        char zone[16] = {};
        std::strcpy(zone, label);
        CollectParameters(3);
        int32 result = -1;
        CVector player = FindPlayerCoors(-1);
        PoolView* pool = ext_pedPool;
        for (int32 i = pool->size - 1; i >= 0 && result == -1; i--) {
            if (static_cast<int8>(pool->flags[i]) < 0)
                continue;
            CPed* ped = reinterpret_cast<CPed*>(pool->objects +
                                                i * 0x9C8);
            if (!ped)
                continue;
            int32 handle = pool->flags[i] | (i << 8);
            if (handle == CTheScripts::LastRandomPedId)
                continue;
            if (Field<uint8>(ped, 0x548) != 1)
                continue;
            if (Field<uint8>(ped, 0x29) & 8)
                continue;
            if (Field<uint8>(ped, 0x588) & 8)
                continue;
            if (static_cast<uint8>(IsPedDead(ped)) != 0)
                continue;
            if (Field<void*>(ped, 0x708) != nullptr)
                continue;
            if (Field<uint8>(ped, 0x585) & 1)
                continue;
            if (!ThisIsAValidRandomPed(Field<uint32>(ped, 0x720),
                                       P(0), P(1), P(2)))
                continue;
            if (CPedGroups::GetPedsGroup(ped))
                continue;
            CVector pos = PosRef(ped);
            unsigned long long zoneName;
            std::memcpy(&zoneName, zone, 8);
            bool inZone =
                CTheZones::DoesPointLieWithinZoneWithGivenName(
                    &pos, zoneName, static_cast<eZoneType>(0));
            if (pos.z > player.z + 5.0f || pos.z < player.z - 5.0f)
                continue;
            if (static_cast<uint8>(inZone) == 0)
                continue;
            bool roofFound = false;
            CWorld::FindRoofZFor3DCoord(pos.x, pos.y, pos.z,
                                        &roofFound);
            if (roofFound)
                continue;
            result = handle;
            CTheScripts::LastRandomPedId = handle;
            ped->SetCharCreatedBy(2);
            CPopulation::ms_nTotalMissionPeds++;
            if (IsThisAMissionScript)
                CTheScripts::MissionCleanUp.AddEntityToList(handle,
                                                            2);
        }
        P(0) = result;
        StoreParameters(1);
        return 0;
    }
    case 736: // :5415 ped byte +0x586 bit0
        CollectParameters(1);
        UpdateCompareFlag(Field<uint8>(PedAt(P(0)), 0x586) & 1);
        return 0;
    case 737: { // :5437 money pickup
        CollectParameters(5);
        float z = GroundZ(F(0), F(1), F(2), 0.5f);
        // Result discarded (quirk kept).
        CPickups::GetActualPickupIndex(
            CollectNextParameterWithoutIncreasingPC());
        P(0) = CPickups::GenerateNewOne(
            CVector(F(0), F(1), z), ext_MI_MONEY,
            static_cast<uint8>(P(4) == 0 ? 8 : 0x13),
            static_cast<uint32>(P(3)), 0, false, nullptr);
        StoreParameters(1);
        return 0;
    }
    case 738: { // :5483 ped byte +0x8DE
        CollectParameters(2);
        Field<uint8>(PedAt(P(0)), 0x8DE) =
            static_cast<uint8>(P(1));
        return 0;
    }
    case 739: { // :5501 vehicle speed * 50
        CollectParameters(1);
        CVehicle* vehicle = VehicleAt(P(0));
        const CVector& vel = Field<CVector>(vehicle, 0x68);
        float speed = std::sqrt(std::fmaf(
            vel.z, vel.z, std::fmaf(vel.x, vel.x, vel.y * vel.y)));
        SetF(0, speed * 50.0f);
        StoreParameters(1);
        return 0;
    }
    case 740: { // :5523 load cutscene
        char label[16];
        ReadTextLabelFromScript(label, 8);
        CCutsceneMgr::LoadCutsceneData(label);
        return 0;
    }
    case 743: // :5570
        CCutsceneMgr::StartCutscene();
        return 0;
    case 744: // :5577
        P(0) = CCutsceneMgr::GetCutsceneTimeInMilleseconds();
        StoreParameters(1);
        return 0;
    case 745: // :5586
        UpdateCompareFlag(CCutsceneMgr::HasCutsceneFinished() & 1);
        return 0;
    case 746: // :5602
        CCutsceneMgr::DeleteCutsceneData();
        return 0;
    case 747: // :5609
        ext_TheCamera.RestoreWithJumpCut();
        return 0;
    case 748: // :5617 collect only
        CollectParameters(3);
        return 0;
    case 749: { // :5640 player in focus field +0xFC
        CollectParameters(1);
        Field<int32>(PlayerAt(CWorld::PlayerInFocus), 0xFC) = P(0);
        return 0;
    }
    case 750: { // :5651 projectile in range
        CollectParameters(6);
        float x1 = std::fmin(F(0), F(3)), x2 = std::fmax(F(0), F(3));
        float y1 = std::fmin(F(1), F(4)), y2 = std::fmax(F(1), F(4));
        float z1 = std::fmin(F(2), F(5)), z2 = std::fmax(F(2), F(5));
        UpdateCompareFlag(CProjectileInfo::IsProjectileInRange(
                              x1, x2, y1, y2, z1, z2, false) &
                          1);
        if (CTheScripts::DbgFlag)
            CTheScripts::DrawDebugCube(x1, y1, z1, x2, y2, z2);
        return 0;
    }
    case 754: { // :5803 ped model == P1
        CollectParameters(2);
        UpdateCompareFlag(Field<int16>(PedAt(P(0)), 0x32) == P(1));
        return 0;
    }
    case 758: // :5903 sin of degrees
    case 759: { // :5918 cos of degrees
        CollectParameters(1);
        float rad = F(0) * 3.1415927410125732f / 180.0f;
        SetF(0, commandId == 758 ? std::sin(rad) : std::cos(rad));
        StoreParameters(1);
        return 0;
    }
    case 760: // :5933 vehicle matrix +0x10 / length
    case 761: { // :5957 vehicle matrix +0x14 / length
        CollectParameters(1);
        CVehicle* vehicle = VehicleAt(P(0));
        void* mat = Field<void*>(vehicle, 0x18);
        float a = Field<float>(mat, 0x10);
        float b = Field<float>(mat, 0x14);
        float length = std::sqrt(std::fmaf(a, a, b * b));
        SetF(0, (commandId == 760 ? a : b) / length);
        StoreParameters(1);
        return 0;
    }
    case 762: { // :5982 change garage type
        char label[16];
        ReadTextLabelFromScript(label, 8);
        int16 garage = CGarages::FindGarageIndex(label);
        CollectParameters(1);
        if (garage >= 0)
            CGarages::ChangeGarageType(
                garage, static_cast<uint8>(P(0)), 0);
        return 0;
    }
    case 765: // :6070 message with 2 numbers
    case 771: { // :6189 message with 4 numbers
        char label[16];
        ReadTextLabelFromScript(label, 8);
        uint16* text = ext_TheText.Get(label);
        CollectParameters(commandId == 765 ? 4 : 6);
        bool brief = CTheScripts::bAddNextMessageToPreviousBriefs != 0;
        if (commandId == 765)
            CMessages::AddMessageJumpQWithNumber(
                text, static_cast<uint32>(P(2)),
                static_cast<uint16>(P(3)), P(0), P(1), -1, -1, -1,
                -1, brief);
        else
            CMessages::AddMessageJumpQWithNumber(
                text, static_cast<uint32>(P(4)),
                static_cast<uint16>(P(5)), P(0), P(1), P(2), P(3),
                -1, -1, brief);
        CTheScripts::bAddNextMessageToPreviousBriefs = 1;
        return 0;
    }
    case 767: // :6109 brief message with 3 numbers
    case 770: // :6172 brief message with 4 numbers
    case 776: { // :6301 brief message with 6 numbers
        char label[16];
        ReadTextLabelFromScript(label, 8);
        uint16* text = ext_TheText.Get(label);
        CollectParameters(commandId == 767 ? 5
                                           : commandId == 770 ? 6 : 8);
        bool brief = CTheScripts::bAddNextMessageToPreviousBriefs != 0;
        int32 n = commandId == 767 ? 3 : commandId == 770 ? 4 : 6;
        CMessages::AddMessageWithNumber(
            label, text, static_cast<uint32>(P(n)),
            static_cast<uint16>(P(n + 1)), P(0), P(1), P(2),
            n > 3 ? P(3) : -1, n > 4 ? P(4) : -1,
            n > 5 ? P(5) : -1, brief);
        CTheScripts::bAddNextMessageToPreviousBriefs = 1;
        return 0;
    }
    case 780: // :6388
        CollectParameters(1);
        CStats::IncrementStat(0, static_cast<float>(P(0)));
        return 0;
    case 781: // :6399
        CollectParameters(1);
        CStats::SetStatValue(1, static_cast<float>(P(0)));
        return 0;
    case 791: // :6519
        CStats::IncrementStat(0x92, 1.0f);
        return 0;
    case 792: { // :6528 mission passed
        char label[16];
        ReadTextLabelFromScript(label, 8);
        ext_TheText.Get(label); // result discarded (TERAMATI)
        std::strncpy(CStats::LastMissionPassedName, label, 8);
        CStats::IncrementStat(0x93, 1.0f);
        CStats::IncrementStat(0xB1, CStats::GetStatValue(0xB0));
        CStats::SetStatValue(0xB0, 0.0f);
        CTheScripts::LastMissionPassedTime =
            CTimer::m_snTimeInMilliseconds;
        if (std::strcmp(label, "SWEET_1") == 0)
            Menu_ShowNag();
        if (std::strcmp(label, "BCESAR4") == 0) {
            CStreaming::RequestModel(0x1DD, 8);
            CStreaming::RequestVehicleUpgrade(0x401, 8);
            CStreaming::LoadAllRequestedModels(false);
            CVehicle* vehicle = CCarCtrl::CreateCarForScript(
                0x1DD, CVector(-538.0f, -178.0f, 78.2f), 0);
            Field<int32>(vehicle, 0x574) = 0;
        }
        return 0;
    }
    case 794: // :6592
        ext_gFireManager.RemoveAllScriptFires();
        return 0;
    case 797: // :6648 ped damaged weapon type
    case 798: { // :6688 vehicle damaged weapon type
        CollectParameters(2);
        void* entity = commandId == 797
                           ? static_cast<void*>(GetPed(P(0)))
                           : static_cast<void*>(GetVehicle(P(0)));
        if (!entity) {
            UpdateCompareFlag(0);
            return 0;
        }
        int32 weapon = Field<int8>(
            entity, commandId == 797 ? 0x93C : 0x694);
        if ((P(1) | 1) == 0x39)
            UpdateCompareFlag(
                CDarkel::CheckDamagedWeaponType(weapon, P(1)) & 1);
        else
            UpdateCompareFlag(P(1) == weapon);
        return 0;
    }
    case 741:
    case 742:
    case 755:
    case 793:
        return 0;
    default:
        return static_cast<int8>(0xFF);
    }
}

// Anchor: pulls this TU into its host test despite weak
// ProcessCommands stubs in collision_stubs.cpp.
extern "C" { int wave_br_script3free_anchor = 1; }
