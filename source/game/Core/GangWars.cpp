#include "GangWars.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <strings.h>

// CGangWars — reimplemented from the arm64 disassembly of the
// locked target build (SHA-256 12527bfd...), 0x3CFB38..0x3D3E0C
// plus Save/Load at 0x580FB4..0x581440. Status: reversed, NOT yet
// verified on device. Claims are TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI. Quirks are kept as-is and noted.
//
// External classes not yet reversed (or reversed elsewhere) are
// declared minimally below with their original mangled names (same
// practice as Cheat.cpp); raw offsets are TERAMATI from the
// disassembly. Including this TU next to the real headers for those
// classes will need dedupe by the coordinator.

enum eWeaponType : int32;
enum ePedType : int32;
enum eBlipType : int32;
enum eBlipDisplay : int32;

class CEntity {
public:
    void RegisterReference(CEntity** ref);
};
class CPed : public CEntity {
public:
    static void* operator new(std::size_t size);
    static void operator delete(void* p);
    bool IsPlayer() const;
    void SetCharCreatedBy(uint8 createdBy);
    void GiveWeapon(eWeaponType weapon, uint32 ammo, bool a);
    void GiveDelayedWeapon(eWeaponType weapon, uint32 ammo);
    void SetCurrentWeapon(eWeaponType weapon);
    void Say(uint16 sound, uint32 a, float b, uint8 c, uint8 d, uint8 e);
};
class CCivilianPed : public CPed {
public:
    CCivilianPed(ePedType pedType, uint32 model);

private:
    // Allocation size in the original is 0x988 (TERAMATI at the
    // operator new call sites); layout itself is CPed's business.
    char m_pad[0x988];
};
VALIDATE_SIZE(CCivilianPed, 0x988);
class CVehicle : public CEntity {
public:
    bool IsDriver(const CPed* ped) const;
    void SetVehicleCreatedBy(int32 createdBy, bool a);
};
class CAutomobile : public CVehicle {
public:
    void PlaceOnRoadProperly();
};
CPed* FindPlayerPed(int32 player);
CVector FindPlayerCoors(int32 player);
CVehicle* FindPlayerVehicle(int32 player, bool a);

class CTheZones {
public:
    static CZone* NavigationZoneArray;          // 0xC19010
    static CZoneInfo* ZoneInfoArray;            // 0xC1BFFC
    static uint16 TotalNumberOfNavigationZones; // 0xC1BF90
    static uint16 TotalNumberOfZoneInfos;       // 0xC1D938
    static void FillZonesWithGangColours(bool a);
    static CZoneInfo* GetZoneInfo(const CVector* pos, CZone** zone);
    static float Calc2DDistanceBetween2Zones(CZone* a, CZone* b);
};
class CPopulation {
public:
    static int32 m_TranslationArray[33][3];  // 0x88C46C
    static uint16 m_PedGroups[57][21];       // 0xC90AE8
    static int16 m_nNumPedsInGroup[57];      // 0xC91A5E
    static int32 PickGangCar(int32 gang);
};
class CStreaming {
public:
    static char ms_aInfoForModel[];  // 0x8F2184, stride 0x14, state +0x10
    static void RequestModel(int32 model, int32 flags);
    static void StreamZoneModels_Gangs(const CVector& pos);
};
class CTimer {
public:
    static uint32 m_snTimeInMilliseconds;           // 0xBDC558
    static uint32 m_snPreviousTimeInMilliseconds;   // 0xBDC564
    static float ms_fTimeStep;                      // 0xBDC580
    static uint32 m_FrameCounter;                   // 0xBDC590
};
class CStats {
public:
    static void SetStatValue(uint16 stat, float value);
    static float GetStatValue(uint16 stat);
    static void IncrementStat(uint16 stat, float value);
    static void DecrementStat(uint16 stat, float value);
};
class CText {
public:
    uint16* Get(const char* key);
};
extern CText TheText;  // 0xCA0888
class CMessages {
public:
    static void AddMessage(const char* key, uint16* text, uint32 time,
                           uint16 a, bool b);
    static void AddToPreviousBriefArray(const char* key, uint16* text,
                                        int32 a, int32 b, int32 c, int32 d,
                                        int32 e, int32 f, uint16* g);
};
class CHud {
public:
    static void SetHelpMessage(const char* key, uint16* text, bool a,
                               bool b, bool c, uint32 d);
};
class CRadar {
public:
    static int32 SetCoordBlip(eBlipType type, CVector pos, uint32 colour,
                              eBlipDisplay display, char* name);
    static int32 SetEntityBlip(eBlipType type, int32 handle, uint32 colour,
                               eBlipDisplay display, char* name);
    static void ClearBlip(int32 blip);
    static void ClearBlipForEntity(eBlipType type, int32 handle);
    static void ChangeBlipDisplay(int32 blip, eBlipDisplay display);
    static void ChangeBlipScale(int32 blip, int32 scale);
    static void ChangeBlipColour(int32 blip, uint32 colour);
    static void SetBlipSprite(int32 blip, int32 sprite);
};
class CTheScripts {
public:
    static bool IsPlayerOnAMission();
};
class CGameLogic {
public:
    static bool IsCoopGameGoingOn();
};
class CCutsceneMgr {
public:
    static uint8 ms_cutsceneProcessing;  // 0xBA8926
};
class CGame {
public:
    static int32 currArea;  // 0xBC2418
};
class CWeather {
public:
    static int16 WeatherRegion;  // 0xD216F6
};

class CTask {
public:
    static void* operator new(std::size_t size);
    static void operator delete(void* p);
    virtual ~CTask();
};
class CTaskUtilityLineUpPedWithCar;
class CTaskComplexKillPedOnFoot : public CTask {
public:
    CTaskComplexKillPedOnFoot(CPed* ped, int32 a, uint32 b, uint32 c,
                              uint32 d, int32 e);
};
class CTaskSimpleCarDrive : public CTask {
public:
    CTaskSimpleCarDrive(CVehicle* vehicle,
                        CTaskUtilityLineUpPedWithCar* task, bool a);
};
class CTaskComplexCarDriveWander : public CTask {
public:
    CTaskComplexCarDriveWander(CVehicle* vehicle, int32 a, float b);
};
class CTaskComplexWanderGang : public CTask {
public:
    CTaskComplexWanderGang(int32 a, uint8 b, int32 c, bool d, float e);
};
class CTaskComplexWander : public CTask {
public:
    static float ms_fTargetRadius;  // 0x760A48
    static CTask* GetWanderTaskByPedType(const CPed& ped);
};
class CTaskSimpleGangDriveBy : public CTask {
public:
    CTaskSimpleGangDriveBy(CEntity* entity, const CVector* pos, float a,
                           int8 b, int8 c, bool d);
};
class CTaskManager {
public:
    CTask* FindActiveTaskByType(int32 type) const;
};
class CEvent {
public:
    void* m_vptr;
};
class CEventScriptCommand : public CEvent {
public:
    CEventScriptCommand(int32 a, CTask* task, bool b);
    ~CEventScriptCommand();

private:
    char m_pad[0x28];  // stack size INFERENSI
};
class CEventGroup {
public:
    void Add(CEvent& event, bool a);
};
class CPedIntelligence {
public:
    void SetPedDecisionMakerType(int32 type);
};
class CAcquaintance {
public:
    void SetAsAcquaintance(int32 type, uint32 flags);
};
class CPedType {
public:
    static CAcquaintance* GetPedTypeAcquaintances(int32 type);
    static uint32 GetPedFlag(int32 type);
};
class CPedGroup {
public:
    float FindDistanceToNearestMember(CPed** ped);
};
class CPedGroups {
public:
    static char ms_groups[];  // 0xC89C20, stride 0x4A0
};
class CWorld {
public:
    static void Add(CEntity* entity);
    static float FindGroundZFor3DCoord(float x, float y, float z, bool* hit,
                                       CEntity** entity);
};
class CNodeAddress {
public:
    uint32 m_value;
};
class CCarCtrl {
public:
    static void InitSequence(int32 size);
    static int32 FindSequenceElement(int32 index);
    static bool GenerateCarCreationCoors2(CVector pos, float a, float b,
                                          float c, bool d, float e, float f,
                                          CVector* outPos,
                                          CNodeAddress* node1,
                                          CNodeAddress* node2, float* angle,
                                          bool g, bool h);
    static CVehicle* GenerateOneEmergencyServicesCar(uint32 model,
                                                     CVector pos);
    static void JoinCarWithRoadSystemGotoCoors(CVehicle* vehicle,
                                               const CVector& pos, bool a,
                                               bool b);
    static void SetUpDriverAndPassengersForVehicle(CVehicle* vehicle,
                                                   int32 a, int32 b, bool c,
                                                   bool d, int32 e);
    static CAutomobile* CreateCarForScript(int32 model, CVector pos,
                                           uint8 a);
};
class CPathFind {
public:
    bool AreNodesLoadedForArea(float minX, float maxX, float minY,
                               float maxY);
    uint32 FindNodeClosestToCoors(CVector pos, uint8 type, float radius,
                                  bool a, bool b, bool c, bool d, bool e);
    uint32 FindNthNodeClosestToCoors(CVector pos, uint8 type, float radius,
                                     bool a, bool b, int32 nth, bool c,
                                     bool d, CNodeAddress* node);
};
extern CPathFind ThePaths;  // 0x9869C0
class CCamera {
public:
    // Padded to the canonical size (Core/Camera.h VALIDATE_SIZE
    // 0xDB0, TERAMATI); extern-only here, defined in
    // Camera.cpp (batch18 stub consistency).
    char m_pad0[0xDB0];
    bool IsSphereVisible(const CVector& centre, float radius);
};
VALIDATE_SIZE(CCamera, 0xDB0);
extern CCamera TheCamera;  // 0xBBA8D0
class CMatrix {
public:
    void SetRotateZOnly(float angle);
};
class CPickups {
public:
    static int32 GenerateNewOne(CVector pos, uint32 model, uint8 type,
                                uint32 a, uint32 b, bool c, char* name);
};
class CGenericGameStorage {
public:
    static void _SaveDataToWorkBuffer(void* data, int32 size);
    static void _LoadDataFromWorkBuffer(void* data, int32 size);
};

extern uint8 gaGangColoursR[];   // 0x88BDD0
extern uint8 gaGangColoursG[];   // 0x88BDDA
extern uint8 gaGangColoursB[];   // 0x88BDE4
extern uint16 MI_PICKUP_HEALTH;      // 0x88622A
extern uint16 MI_PICKUP_BODYARMOUR;  // 0x886226
extern CVehicle* pDriveByCar;        // 0x9825A8

// Pool header layout TERAMATI (same as Cheat.cpp): objects,
// per-slot flag bytes (sign bit = free), slot count.
struct CPoolBase {
    void* m_objects;   // 0x00
    int8* m_flags;     // 0x08
    int32 m_size;      // 0x10
};
VALIDATE_SIZE(CPoolBase, 0x18);
VALIDATE_OFFSET(CPoolBase, m_flags, 0x8);
VALIDATE_OFFSET(CPoolBase, m_size, 0x10);
extern CPoolBase* g_pPedPool asm("_ZN6CPools11ms_pPedPoolE");
extern CPoolBase* g_pVehiclePool asm("_ZN6CPools15ms_pVehiclePoolE");

namespace {

template <typename T>
T& At(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
template <typename T>
const T& At(const void* base, std::size_t offset) {
    return *reinterpret_cast<const T*>(static_cast<const char*>(base) +
                                       offset);
}

// Reverse pool iteration, as inlined in the original.
template <typename F>
void ForEachPedReverse(F&& fn) {
    CPoolBase* pool = g_pPedPool;
    for (int32 i = pool->m_size - 1; i >= 0; i--) {
        if (pool->m_flags[i] < 0)
            continue;
        CPed* ped = reinterpret_cast<CPed*>(static_cast<char*>(pool->m_objects) +
                                            i * 0x9C8);
        if (ped)
            fn(ped);
    }
}
template <typename F>
void ForEachVehicleReverse(F&& fn) {
    CPoolBase* pool = g_pVehiclePool;
    for (int32 i = pool->m_size - 1; i >= 0; i--) {
        if (pool->m_flags[i] < 0)
            continue;
        CVehicle* vehicle = reinterpret_cast<CVehicle*>(
            static_cast<char*>(pool->m_objects) + i * 0xC68);
        if (vehicle)
            fn(vehicle);
    }
}
int32 PoolHandle(CPoolBase* pool, const void* object, int32 stride) {
    int32 index = static_cast<int32>(
        (static_cast<const char*>(object) -
         static_cast<const char*>(pool->m_objects)) /
        stride);
    return (index << 8) | static_cast<uint8>(pool->m_flags[index]);
}

// CPlaceable position: matrix at +0x18 (pos at matrix+0x30), else
// the inline vector at +0x08 (TERAMATI at every call site here).
void SetEntityPos(void* entity, const CVector& pos) {
    void* matrix = At<void*>(entity, 0x18);
    if (matrix) {
        At<CVector>(matrix, 0x30) = pos;
    } else {
        At<CVector>(entity, 0x8) = pos;
    }
}
CVector GetEntityPos(const void* entity) {
    const void* matrix = At<const void*>(entity, 0x18);
    if (matrix)
        return At<CVector>(matrix, 0x30);
    return At<CVector>(entity, 0x8);
}

float Dist2D(float x1, float y1, float x2, float y2) {
    float dx = x1 - x2;
    float dy = y1 - y2;
    return std::sqrt(dx * dx + dy * dy);
}

uint32 GangColour(int32 gang) {
    return (static_cast<uint32>(gaGangColoursR[gang]) << 24) |
           (static_cast<uint32>(gaGangColoursG[gang]) << 16) |
           (static_cast<uint32>(gaGangColoursB[gang]) << 8) | 0xFF;
}

void BriefMessage(const char* key) {
    CMessages::AddMessage(key, TheText.Get(key), 0x1194, 1, true);
    CMessages::AddToPreviousBriefArray(key, TheText.Get(key), -1, -1, -1, -1,
                                       -1, -1, nullptr);
}

// CalculateTimeTillNextAttack, inlined at most call sites.
float CalcTimeTillNextAttack() {
    return static_cast<float>(static_cast<uint32>(
        (static_cast<float>(std::rand()) * 4.656612873077393e-10f * 0.9f +
         0.6f) *
        1080000.0f));
}

bool ModelLoaded(int32 model) {
    return static_cast<uint8>(CStreaming::ms_aInfoForModel[model * 0x14 + 0x10]) ==
           1;
}

void AddScriptTaskEvent(CPed* ped, CTask* task) {
    CEventScriptCommand event(3, task, false);
    CEventGroup* group =
        reinterpret_cast<CEventGroup*>(At<char*>(ped, 0x538) + 0xC8);
    group->Add(event, false);
}

void ReleaseCarsInline() {
    ForEachVehicleReverse([](CVehicle* vehicle) {
        uint64& flags = At<uint64>(vehicle, 0x568);
        if (flags & (1ULL << 43)) {
            flags &= ~(1ULL << 43);
            vehicle->SetVehicleCreatedBy(1, false);
        }
    });
}

void SetZoneRadarRed(CZoneInfo* info) {
    info->RadarRed = 0xFF;
    info->RadarGreen = 0;
    info->RadarBlue = 0;
    info->RadarAlpha = 0xA0;
    info->RadarMode = 2;
}

}  // namespace

// ---- CGangWars statics (addresses in GangWars.h) ----
bool CGangWars::bGangWarsActive = false;
bool CGangWars::bTrainingMission = false;
// .data init -1 (TERAMATI batch64 A/B: Construct self+0x5C
// orig=ff rev=00; sentinel indeks zona training).
int32 CGangWars::ZoneInfoForTraining = -1;
int32 CGangWars::State = 0;
uint32 CGangWars::TimeStarted = 0;
float CGangWars::Provocation = 0.0f;
CZoneInfo* CGangWars::pZoneInfoToFightOver = nullptr;
CZone* CGangWars::pZoneToFightOver = nullptr;
CVector CGangWars::CoorsOfPlayerAtStartOfWar;
int32 CGangWars::Gang1 = 0;
int32 CGangWars::Gang2 = 0;
int32 CGangWars::WarFerocity = 0;
uint32 CGangWars::LastTimeInArea = 0;
int32 CGangWars::State2 = 0;
float CGangWars::TimeTillNextAttack = 0.0f;
CVector CGangWars::PointOfAttack;
int32 CGangWars::FightTimer = 0;
int32 CGangWars::RadarBlip = 0;
bool CGangWars::bPlayerIsCloseby = false;
bool CGangWars::bCanTriggerGangWarWhenOnAMission = false;
float CGangWars::TerritoryUnderControlPercentage = 0.0f;
float CGangWars::Difficulty = 0.0f;
int32 CGangWars::NumSpecificZones = 0;
int32 CGangWars::aSpecificZones[6] = {};
int32 CGangWars::GangRatings[3] = {};
int32 CGangWars::GangRatingStrength[3] = {};
bool CGangWars::bIsPlayerOnAMission = false;

void CGangWars::InitAtStartOfGame() {  // 0x3CFB38
    bGangWarsActive = false;
    State = GW_INACTIVE;
    State2 = GW2_INACTIVE;
    Provocation = 0.0f;
    NumSpecificZones = 0;
    bIsPlayerOnAMission = false;
}

bool CGangWars::DontCreateCivilians() {  // 0x3D3A50
    return State != GW_INACTIVE;
}

bool CGangWars::GangWarGoingOn() {  // 0x3D3CC8
    return State != GW_INACTIVE || State2 != GW2_INACTIVE;
}

bool CGangWars::GangWarFightingGoingOn() {  // 0x3D3CF0
    return State != GW_INACTIVE || State2 == GW2_FIGHT;
}

bool CGangWars::DoesPlayerControlThisZone(CZoneInfo* info) {  // 0x3D3D20
    return info->aGangStrengths[1] != 0 &&
           info->aGangStrengths[0] + info->aGangStrengths[2] <=
               info->aGangStrengths[1];
}

uint32 CGangWars::CalculateTimeTillNextAttack() {  // 0x3D096C
    return static_cast<uint32>(
        (static_cast<float>(std::rand()) * 4.656612873077393e-10f * 0.9f +
         0.6f) *
        1080000.0f);
}

void CGangWars::ClearSpecificZonesToTriggerGangWar() {  // 0x3D3DD0
    NumSpecificZones = 0;
    CTheZones::FillZonesWithGangColours(false);
}

void CGangWars::SetSpecificZoneToTriggerGangWar(int32 zone) {  // 0x3D3DE4
    aSpecificZones[NumSpecificZones++] = zone;
    CTheZones::FillZonesWithGangColours(false);
}

bool CGangWars::CanPlayerStartAGangWarHere(CZoneInfo* info) {  // 0x3D01E8
    if (bTrainingMission)
        return &CTheZones::ZoneInfoArray[ZoneInfoForTraining] == info;
    if (NumSpecificZones == 0)
        return true;
    for (int32 i = 0; i < NumSpecificZones; i++) {
        CZone* zone = &CTheZones::NavigationZoneArray[aSpecificZones[i]];
        if (&CTheZones::ZoneInfoArray[zone->ZoneInfoIndex] == info)
            return true;
    }
    return false;
}

void CGangWars::TellStreamingWhichGangsAreNeeded(int32* gangs) {  // 0x3D3D4C
    if (State2 == GW2_INACTIVE)
        return;
    CVector player = FindPlayerCoors(-1);
    if (Dist2D(player.x, player.y, PointOfAttack.x, PointOfAttack.y) < 150.0f)
        *gangs |= 1 << Gang1;
}

bool CGangWars::PedStreamedInForThisGang(int32 gang) {  // 0x3D3A68
    int32 group = CPopulation::m_TranslationArray[gang + 18][0];
    int32 numModels = CPopulation::m_nNumPedsInGroup[group];
    for (int32 i = 0; i < numModels; i++) {
        if (ModelLoaded(CPopulation::m_PedGroups[group][i]))
            return true;
    }
    return false;
}

bool CGangWars::PickStreamedInPedForThisGang(int32 gang,
                                             int32* model) {  // 0x3D3AEC
    // Function-local static in the original (0x9825B0).
    static int32 ModelToTry = 0;
    int32 group = CPopulation::m_TranslationArray[gang + 18][0];
    int32 numModels = CPopulation::m_nNumPedsInGroup[group];
    for (int32 i = 0; i < numModels; i++) {
        ModelToTry = (ModelToTry + 1) % numModels;
        *model = CPopulation::m_PedGroups[group][ModelToTry];
        if (ModelLoaded(*model))
            return true;
    }
    return false;
}

void CGangWars::ClearTheStreets() {  // 0x3D0294
    ForEachPedReverse([](CPed* ped) {
        if (ped->IsPlayer())
            return;
        // (pedType & ~1) == 4: PED_TYPE_CIVMALE/CIVFEMALE.
        if ((At<int32>(ped, 0x720) & ~1) != 4)
            return;
        CTaskManager* taskManager =
            reinterpret_cast<CTaskManager*>(At<char*>(ped, 0x538) + 0x8);
        CTask* task = taskManager->FindActiveTaskByType(0x390);
        if (task)
            At<int32>(task, 0x18) = 7;
    });
}

void CGangWars::TellGangMembersTo(int32 command) {  // 0x3D0348
    ForEachPedReverse([command](CPed* ped) {
        if (ped->IsPlayer())
            return;
        int32 pedType = At<int32>(ped, 0x720);
        // Gang ped types 7..16, except 8 (player gang, TERAMATI).
        if (pedType == 8 ||
            static_cast<uint32>(pedType - 7) > 9)
            return;
        CTask* task = nullptr;
        if (command == 0) {
            task = new CTaskComplexKillPedOnFoot(FindPlayerPed(-1), -1, 0, 0,
                                                 0, 2);
        } else if (command == 1) {
            bool inVehicle = (At<uint32>(ped, 0x584) >> 8) & 1;
            CVehicle* vehicle = At<CVehicle*>(ped, 0x708);
            if (inVehicle && vehicle->IsDriver(ped)) {
                task = new CTaskComplexCarDriveWander(vehicle, 0, 10.0f);
            } else if (inVehicle) {
                task = new CTaskSimpleCarDrive(vehicle, nullptr, false);
            } else {
                // (rand & 0xFFFF) * 2^-16, fixed-point >>3 (TERAMATI).
                uint8 dir = static_cast<uint8>(
                    static_cast<int32>(
                        static_cast<float>(std::rand() & 0xFFFF) *
                        1.52587890625e-05f * 8.0f) >>
                    3);
                task = new CTaskComplexWanderGang(
                    4, dir, 5000, true, CTaskComplexWander::ms_fTargetRadius);
            }
        } else {
            return;
        }
        AddScriptTaskEvent(ped, task);
    });
}

int32 CGangWars::ReleasePedsInAttackWave(bool clearBlips,
                                         bool wander) {  // 0x3D0B20
    int32 count = 0;
    ForEachPedReverse([&](CPed* ped) {
        uint32& flags = At<uint32>(ped, 0x58C);
        if (flags & (1u << 12)) {  // bPartOfAttackWave
            flags &= ~(1u << 12);
            ped->SetCharCreatedBy(1);
            count++;
            CRadar::ClearBlipForEntity(static_cast<eBlipType>(2),
                                       PoolHandle(g_pPedPool, ped, 0x9C8));
            flags &= ~(1u << 13);  // bClearRadarBlipOnDeath
            if (wander) {
                AddScriptTaskEvent(
                    ped, CTaskComplexWander::GetWanderTaskByPedType(*ped));
                std::memcpy(&At<char>(ped, 0x63C),
                            CPedType::GetPedTypeAcquaintances(
                                At<int32>(ped, 0x720)),
                            20);
            }
        } else if (clearBlips && (flags & (1u << 13))) {
            CRadar::ClearBlipForEntity(static_cast<eBlipType>(2),
                                       PoolHandle(g_pPedPool, ped, 0x9C8));
            flags &= ~(1u << 13);
        }
    });
    return count;
}

void CGangWars::ReleaseCarsInAttackWave() {  // 0x3D0D1C
    ReleaseCarsInline();
}

void CGangWars::CheerVictory() {  // 0x3D0DA8
    CPed* player = FindPlayerPed(-1);
    int32 groupId = At<int32>(At<char*>(player, 0x540), 0x4C);
    CPedGroup* group = reinterpret_cast<CPedGroup*>(
        CPedGroups::ms_groups + groupId * 0x4A0);
    CPed* ped = nullptr;
    group->FindDistanceToNearestMember(&ped);
    if (!ped)
        return;
    // Zone InfoLabel compared as a C string (TERAMATI).
    const char* label = reinterpret_cast<const char*>(&pZoneToFightOver->InfoLabel);
    static const struct {
        const char* label;
        uint16 sound;
    } kCheers[] = {
        {"CHC", 208}, {"LFL", 209}, {"EBE", 210}, {"ELS", 211},
        {"JEF", 212}, {"GLN", 213}, {"IWD", 214}, {"GAN", 215},
        {"LMEX", 216}, {"LIND", 217}, {"PLS", 218}, {"SUN", 219},
    };
    for (const auto& cheer : kCheers) {
        if (strcasecmp(label, cheer.label) == 0) {
            ped->Say(cheer.sound, 0, 1.0f, 0, 0, 0);
            return;
        }
    }
}

void CGangWars::DoStuffWhenPlayerVictorious() {  // 0x3D09B4
    ReleasePedsInAttackWave(true, false);
    ReleaseCarsInline();
    CheerVictory();
    State = GW_INACTIVE;
    BriefMessage("GW_YRS");
    Provocation = 0.0f;
    TellGangMembersTo(1);
    CStats::IncrementStat(68, 45.0f);
    CTheZones::FillZonesWithGangColours(false);
    float time = TimeTillNextAttack - 240000.0f;
    TimeTillNextAttack = time > 30000.0f ? time : 30000.0f;
}

void CGangWars::EndGangWar(bool arg) {  // 0x3D1DBC
    State = GW_INACTIVE;
    if (State2 != GW2_INACTIVE) {
        State2 = GW2_INACTIVE;
        TimeTillNextAttack = CalcTimeTillNextAttack();
        int32 released = ReleasePedsInAttackWave(true, false);
        // MakeEnemyGainInfluenceInZone(Gang1, 3 * released), inlined.
        if (pZoneInfoToFightOver) {
            bool wasControlled = DoesPlayerControlThisZone(pZoneInfoToFightOver);
            CZoneInfo* info = pZoneInfoToFightOver;
            if (info->aGangStrengths[0] + info->aGangStrengths[2] +
                    info->aGangStrengths[1] !=
                0) {
                info->aGangStrengths[Gang1] = static_cast<uint8>(
                    info->aGangStrengths[Gang1] + 3 * released);
                if (wasControlled && !DoesPlayerControlThisZone(info))
                    CStats::IncrementStat(235, 1.0f);
            }
        }
    }
    Provocation = 0.0f;
    CTheZones::FillZonesWithGangColours(false);
    ReleasePedsInAttackWave(true, arg);
    ReleaseCarsInline();
}

bool CGangWars::MakePlayerGainInfluenceInZone(float amount) {  // 0x3D2F84
    CZoneInfo* info = pZoneInfoToFightOver;
    bool wasControlled = DoesPlayerControlThisZone(info);
    int32 total = 0;
    for (int32 i = 0; i < 10; i++) {
        if (i == 1)
            continue;
        uint8 oldStrength = info->aGangStrengths[i];
        int32 newStrength =
            static_cast<int32>((1.0f - amount) * oldStrength);
        if (newStrength < 4)
            newStrength = 0;
        info->aGangStrengths[i] = static_cast<uint8>(newStrength);
        info->aGangStrengths[1] = static_cast<uint8>(
            info->aGangStrengths[1] + (oldStrength - newStrength));
        total += info->aGangStrengths[i];
    }
    if (!wasControlled && DoesPlayerControlThisZone(info))
        CStats::IncrementStat(234, 1.0f);
    return total == 0;
}

void CGangWars::MakeEnemyGainInfluenceInZone(int32 gang,
                                             int32 amount) {  // 0x3D386C
    CZoneInfo* info = pZoneInfoToFightOver;
    bool wasControlled = DoesPlayerControlThisZone(info);
    if (info->aGangStrengths[0] + info->aGangStrengths[2] +
            info->aGangStrengths[1] ==
        0)
        return;
    info->aGangStrengths[gang] =
        static_cast<uint8>(info->aGangStrengths[gang] + amount);
    if (wasControlled && !DoesPlayerControlThisZone(info))
        CStats::IncrementStat(235, 1.0f);
}

void CGangWars::StrengthenPlayerInfluenceInZone(int32 amount) {  // 0x3D38F8
    CZoneInfo* info = pZoneInfoToFightOver;
    bool wasControlled = DoesPlayerControlThisZone(info);
    if (info->aGangStrengths[1] <= 54) {
        int32 strength = info->aGangStrengths[1] + amount;
        info->aGangStrengths[1] =
            static_cast<uint8>(strength < 55 ? strength : 55);
    }
    if (!wasControlled && DoesPlayerControlThisZone(info))
        CStats::IncrementStat(234, 1.0f);
}

void CGangWars::AddKillToProvocation(int32 pedType) {  // 0x3D3984
    if (!bCanTriggerGangWarWhenOnAMission &&
        CTheScripts::IsPlayerOnAMission())
        return;
    if (pedType != 9 && pedType != 7)
        return;
    if (NumSpecificZones != 0) {
        bool found = false;
        for (int32 i = 0; i < NumSpecificZones; i++) {
            CZone* zone =
                &CTheZones::NavigationZoneArray[aSpecificZones[i]];
            CZoneInfo* info = &CTheZones::ZoneInfoArray[zone->ZoneInfoIndex];
            if (info->aGangStrengths[pedType - 7] != 0) {
                found = true;
                break;
            }
        }
        if (!found)
            return;
    }
    Provocation += 1.0f;
}

void CGangWars::SetGangWarsActive(bool active) {  // 0x3D3B98
    if (active == bGangWarsActive)
        return;
    CTheZones::FillZonesWithGangColours(!active);
    TimeTillNextAttack = CalcTimeTillNextAttack();
    if (!active)
        EndGangWar(false);
    bGangWarsActive = active;
}

void CGangWars::SwitchGangWarsActive() {  // 0x3D3C38
    bool wasActive = bGangWarsActive;
    CTheZones::FillZonesWithGangColours(wasActive);
    TimeTillNextAttack = CalcTimeTillNextAttack();
    if (wasActive)
        EndGangWar(false);
    bGangWarsActive = !wasActive;
}

void CGangWars::UpdateTerritoryUnderControlPercentage() {  // 0x3D1F78
    int32 playerZones = 0;
    int32 gang0Zones = 0;
    int32 gang2Zones = 0;
    for (int32 i = 0; i < CTheZones::TotalNumberOfNavigationZones; i++) {
        CZone* zone = &CTheZones::NavigationZoneArray[i];
        if (zone->ZoneInfoIndex == 0)
            continue;
        CZoneInfo* info = &CTheZones::ZoneInfoArray[zone->ZoneInfoIndex];
        int32 enemy = info->aGangStrengths[0] + info->aGangStrengths[2];
        if (info->aGangStrengths[1] == 0 && enemy == 0)
            continue;
        if (enemy <= info->aGangStrengths[1])
            playerZones++;
        else if (info->aGangStrengths[0] > info->aGangStrengths[2])
            gang0Zones++;
        else
            gang2Zones++;
    }
    CStats::SetStatValue(236, static_cast<float>(playerZones));
    if (CStats::GetStatValue(237) < static_cast<float>(playerZones))
        CStats::SetStatValue(237, static_cast<float>(playerZones));
    int32 total = playerZones + gang0Zones + gang2Zones;
    if (total == 0) {
        TerritoryUnderControlPercentage = 0.0f;
        return;
    }
    TerritoryUnderControlPercentage =
        static_cast<float>(playerZones) / static_cast<float>(total);
    GangRatings[0] = 1;
    GangRatings[1] = 0;
    GangRatings[2] = 2;
    GangRatingStrength[0] = playerZones;
    GangRatingStrength[1] = gang0Zones;
    GangRatingStrength[2] = gang2Zones;
    // Bubble sort ratings by strength, descending (TERAMATI).
    bool swapped;
    do {
        swapped = false;
        for (int32 i = 0; i < 2; i++) {
            if (GangRatingStrength[i] < GangRatingStrength[i + 1]) {
                int32 tmp = GangRatingStrength[i];
                GangRatingStrength[i] = GangRatingStrength[i + 1];
                GangRatingStrength[i + 1] = tmp;
                tmp = GangRatings[i];
                GangRatings[i] = GangRatings[i + 1];
                GangRatings[i + 1] = tmp;
                swapped = true;
            }
        }
    } while (swapped);
}

bool CGangWars::PickZoneToAttack() {  // 0x3D0770
    CCarCtrl::InitSequence(CTheZones::TotalNumberOfNavigationZones);
    for (int32 i = 0; i < CTheZones::TotalNumberOfNavigationZones; i++) {
        CZone* zone = &CTheZones::NavigationZoneArray[
            CCarCtrl::FindSequenceElement(i)];
        if (zone->ZoneInfoIndex == 0)
            continue;
        CZoneInfo* info = &CTheZones::ZoneInfoArray[zone->ZoneInfoIndex];
        if (info->aGangStrengths[0] + info->aGangStrengths[2] < 20)
            continue;
        for (int32 j = 0; j < CTheZones::TotalNumberOfNavigationZones; j++) {
            CZone* zone2 = &CTheZones::NavigationZoneArray[j];
            if (zone2->ZoneInfoIndex == 0)
                continue;
            // Quirk: zone2 must not straddle (2500, -1666) (TERAMATI).
            if (!(zone2->x1 > 2500 || zone2->x2 < 2500 || zone2->y1 > -1666 ||
                  zone2->y2 <= -1667))
                continue;
            CZoneInfo* info2 =
                &CTheZones::ZoneInfoArray[zone2->ZoneInfoIndex];
            if (info2->aGangStrengths[1] < 16)
                continue;
            if (CTheZones::Calc2DDistanceBetween2Zones(zone, zone2) >= 10.0f)
                continue;
            pZoneInfoToFightOver = info2;
            pZoneToFightOver = zone2;
            Gang1 = info->aGangStrengths[0] > info->aGangStrengths[2] ? 0 : 2;
            PointOfAttack = CVector((zone2->x1 + zone2->x2) * 0.5f,
                                    (zone2->y1 + zone2->y2) * 0.5f, 10.0f);
            CVector player = FindPlayerCoors(-1);
            if (Dist2D(player.x, player.y, PointOfAttack.x,
                       PointOfAttack.y) > 60.0f)
                return true;
        }
    }
    return false;
}

void CGangWars::StartDefensiveGangWar() {  // 0x3D056C
    if (CTheScripts::IsPlayerOnAMission() || !PickZoneToAttack()) {
        TimeTillNextAttack = CalcTimeTillNextAttack();
        return;
    }
    Difficulty = TerritoryUnderControlPercentage;
    CHud::SetHelpMessage("GW_ATK", TheText.Get("GW_ATK"), true, false, true,
                         0);
    State2 = GW2_WAITINGFORPLAYER;
    CVector player = FindPlayerCoors(-1);
    float dist = Dist2D(player.x, player.y, PointOfAttack.x, PointOfAttack.y);
    FightTimer = static_cast<int32>(240000.0f + 200.0f * dist);
    RadarBlip = CRadar::SetCoordBlip(static_cast<eBlipType>(4), PointOfAttack,
                                     GangColour(Gang1),
                                     static_cast<eBlipDisplay>(2),
                                     const_cast<char*>("CODEGW1"));
    // Sprite by attacking gang (jump table TERAMATI; default 19).
    static const int32 kSprites[] = {59, 19, 60, 58, 60};
    int32 sprite = (Gang1 >= 0 && Gang1 <= 4) ? kSprites[Gang1] : 19;
    CRadar::SetBlipSprite(RadarBlip, sprite);
    bPlayerIsCloseby = false;
    SetZoneRadarRed(pZoneInfoToFightOver);
}

void CGangWars::StartOffensiveGangWar() {  // 0x3CFB84
    CoorsOfPlayerAtStartOfWar = FindPlayerCoors(-1);
    CZoneInfo* info =
        CTheZones::GetZoneInfo(&CoorsOfPlayerAtStartOfWar, &pZoneToFightOver);
    pZoneInfoToFightOver = info;
    Difficulty = TerritoryUnderControlPercentage;
    if (!CanPlayerStartAGangWarHere(info)) {
        Provocation = 0.0f;
        return;
    }
    // Rank the two strongest enemy gangs (skip gang 1 = player).
    // Quirk (TERAMATI): gangs 4..9 can only ever become Gang2; when
    // one of them is the new maximum, Gang1 keeps its old value and
    // the previous Gang1 is overwritten in Gang2.
    int32 maxStrength = 0;
    int32 secondStrength = 0;
    int32 total = 0;
    if (info->aGangStrengths[0] != 0) {
        Gang2 = Gang1;
        Gang1 = 0;
        maxStrength = info->aGangStrengths[0];
    }
    total += info->aGangStrengths[0];
    for (int32 gang = 2; gang < 10; gang++) {
        int32 strength = info->aGangStrengths[gang];
        total += strength;
        if (strength > maxStrength) {
            secondStrength = maxStrength;
            maxStrength = strength;
            if (gang <= 3) {
                Gang2 = Gang1;
                Gang1 = gang;
            } else {
                Gang2 = gang;
            }
        } else if (strength > secondStrength) {
            secondStrength = strength;
            Gang2 = gang;
        }
    }
    Provocation = 0.0f;
    if (total <= 0)
        return;
    if ((Gang1 | 2) != 2)  // Gang1 must be 0 or 2
        return;
    if (State2 != GW2_INACTIVE)
        return;
    BriefMessage("GW_PROV");
    TimeStarted = CTimer::m_snTimeInMilliseconds;
    State = GW_CLEARINGSTREETS;
    ClearTheStreets();
    // total > 44 ? 2 : (total - 1) / 5 (magic division TERAMATI).
    WarFerocity = total > 44 ? 2 : (total - 1) / 5;
    if (CStats::GetStatValue(181) < 0.0f) {
        if (TerritoryUnderControlPercentage <= 0.4f)
            WarFerocity = 0;
        else if (TerritoryUnderControlPercentage >= 0.5f)
            WarFerocity = 5;
    }
    if (bTrainingMission)
        WarFerocity = 0;
    if (maxStrength > secondStrength / 3)
        Gang2 = Gang1;
    TellGangMembersTo(0);
    SetZoneRadarRed(info);
    pDriveByCar = nullptr;
}

void CGangWars::Update() {  // 0x3D0FA0
    if (CTheScripts::IsPlayerOnAMission() && !bIsPlayerOnAMission &&
        NumSpecificZones == 0)
        EndGangWar(true);
    bIsPlayerOnAMission = CTheScripts::IsPlayerOnAMission();
    if (CCutsceneMgr::ms_cutsceneProcessing)
        return;
    if (static_cast<uint8>(CTimer::m_FrameCounter) == 0x38)
        UpdateTerritoryUnderControlPercentage();
    if (!bGangWarsActive)
        return;
    if (CGameLogic::IsCoopGameGoingOn())
        return;
    Provocation -= 0.0005f * CTimer::ms_fTimeStep;
    if (Provocation < 0.0f)
        Provocation = 0.0f;

    // Offensive war state machine.
    switch (State) {
    case GW_INACTIVE:
        if (Provocation > 2.1f)
            StartOffensiveGangWar();
        break;
    case GW_CLEARINGSTREETS:
    case GW_WAIT_FOR_WAVE2:
    case GW_WAIT_FOR_WAVE3: {
        int32 wave = State == GW_CLEARINGSTREETS ? 0
                     : State == GW_WAIT_FOR_WAVE2 ? 1
                                                   : 2;
        if (CTimer::m_snTimeInMilliseconds > TimeStarted + 10000) {
            int32 ferocity = WarFerocity + wave;
            if (ferocity < 0)
                ferocity = 0;
            if (CreateAttackWave(ferocity, wave)) {
                State = wave == 0 ? GW_WAVE1
                        : wave == 1 ? GW_WAVE2
                                    : GW_WAVE3;
                TimeStarted = CTimer::m_snTimeInMilliseconds;
            }
        }
        break;
    }
    case GW_WAVE1:
    case GW_WAVE2:
        if (AttackWaveOvercome()) {
            ReleasePedsInAttackWave(false, false);
            ReleaseCarsInline();
            if (MakePlayerGainInfluenceInZone(0.3f)) {
                DoStuffWhenPlayerVictorious();
            } else {
                BriefMessage(State == GW_WAVE1 ? "GW_CLR1" : "GW_CLR2");
                State = State == GW_WAVE1 ? GW_WAIT_FOR_WAVE2
                                          : GW_WAIT_FOR_WAVE3;
                TimeStarted = CTimer::m_snTimeInMilliseconds;
            }
        }
        break;
    case GW_WAVE3:
        if (AttackWaveOvercome()) {
            MakePlayerGainInfluenceInZone(1.0f);
            DoStuffWhenPlayerVictorious();
        }
        break;
    default:
        break;
    }

    if (State != GW_INACTIVE) {
        // Player must stay near the zone (bounds expanded by 50).
        CVector player = FindPlayerCoors(-1);
        bool inArea = player.x >= pZoneToFightOver->x1 - 50.0f &&
                      player.x <= pZoneToFightOver->x2 + 50.0f &&
                      player.y >= pZoneToFightOver->y1 - 50.0f &&
                      player.y <= pZoneToFightOver->y2 + 50.0f;
        uint32 now = CTimer::m_snTimeInMilliseconds;
        if (inArea || CGame::currArea != 0) {
            LastTimeInArea = now;
        } else {
            uint32 elapsed = now - LastTimeInArea;
            if (elapsed >= 30001) {
                State = GW_INACTIVE;
                Provocation = 0.0f;
                ReleasePedsInAttackWave(true, false);
                ReleaseCarsInline();
                CTheZones::FillZonesWithGangColours(false);
                BriefMessage("GW_FLEE");
            } else if (elapsed >= 10001 &&
                       CTimer::m_snPreviousTimeInMilliseconds -
                               LastTimeInArea <=
                           10000) {
                BriefMessage("GW_WARN");
            }
        }
    }

    {
        // Defensive war scheduling.
        if (State != GW_INACTIVE || CTheScripts::IsPlayerOnAMission() ||
            FindPlayerCoors(-1).z > 950.0f) {
            if (TimeTillNextAttack < 30000.0f)
                TimeTillNextAttack = 30000.0f;
        }
        switch (State2) {
        case GW2_FIGHT:
            if (AttackWaveOvercome()) {
                State2 = GW2_INACTIVE;
                TimeTillNextAttack = CalcTimeTillNextAttack();
                BriefMessage("GW_WON");
                StrengthenPlayerInfluenceInZone(10);
                CTheZones::FillZonesWithGangColours(false);
                ReleasePedsInAttackWave(true, false);
            } else {
                FightTimer -= static_cast<int32>(CTimer::ms_fTimeStep /
                                                 50.0f * 1000.0f);
                if (FightTimer < 0) {
                    State2 = GW2_INACTIVE;
                    TimeTillNextAttack = CalcTimeTillNextAttack();
                    BriefMessage("GW_SLOW");
                    int32 released = ReleasePedsInAttackWave(true, false);
                    MakeEnemyGainInfluenceInZone(Gang1, 3 * released);
                    CTheZones::FillZonesWithGangColours(false);
                    CStats::DecrementStat(68, 30.0f);
                }
            }
            break;
        case GW2_WAITINGFORPLAYER: {
            CVector player = FindPlayerCoors(-1);
            if (Dist2D(player.x, player.y, PointOfAttack.x,
                       PointOfAttack.y) < 70.0f) {
                // Quirk: argument is the leftover -1 (TERAMATI).
                if (CreateDefendingGroup(-1)) {
                    State2 = GW2_FIGHT;
                    FightTimer += 30000;
                }
            } else {
                FightTimer -= static_cast<int32>(CTimer::ms_fTimeStep /
                                                 50.0f * 1000.0f);
                if (FightTimer < 0) {
                    BriefMessage("GW_NOSH");
                    State2 = GW2_INACTIVE;
                    MakeEnemyGainInfluenceInZone(Gang1, 30);
                    CTheZones::FillZonesWithGangColours(false);
                    TimeTillNextAttack = CalcTimeTillNextAttack();
                    CStats::DecrementStat(68, 30.0f);
                }
            }
            break;
        }
        case GW2_INACTIVE: {
            if (CTheScripts::IsPlayerOnAMission() || bTrainingMission)
                break;
            CVehicle* vehicle = FindPlayerVehicle(-1, false);
            if (vehicle) {
                int32 vehicleType = At<int32>(vehicle, 0x738);
                if (vehicleType == 3 || vehicleType == 4)
                    break;
            }
            if (State != GW_INACTIVE) {
                if (TimeTillNextAttack < 0.0f)
                    StartDefensiveGangWar();
                break;
            }
            float dt = static_cast<float>(static_cast<uint32>(
                CTimer::ms_fTimeStep / 50.0f * 1000.0f));
            // In Los Santos (WeatherRegion 1) the timer runs at 6%.
            TimeTillNextAttack -=
                CWeather::WeatherRegion == 1 ? dt * 0.06f : dt;
            if (TimeTillNextAttack < 0.0f)
                StartDefensiveGangWar();
            break;
        }
        default:
            break;
        }
    }

    // Defensive blip handling.
    if (RadarBlip != 0) {
        if ((State2 | 2) == 2) {  // State2 0 or 2
            CRadar::ClearBlip(RadarBlip);
            RadarBlip = 0;
            if (State2 == GW2_INACTIVE)
                return;
        } else {
            int32 shift = FightTimer > 120000 ? 10
                          : FightTimer > 60000 ? 9
                          : FightTimer > 30000 ? 8
                                               : 7;
            CRadar::ChangeBlipDisplay(
                RadarBlip,
                static_cast<eBlipDisplay>(
                    (CTimer::m_snTimeInMilliseconds >> shift) & 1 ? 0 : 2));
        }
    }
    if (State2 != GW2_INACTIVE) {
        CVector player = FindPlayerCoors(-1);
        if (Dist2D(player.x, player.y, PointOfAttack.x, PointOfAttack.y) <
            150.0f) {
            if (!bPlayerIsCloseby) {
                CStreaming::StreamZoneModels_Gangs(player);
                bPlayerIsCloseby = true;
            }
        } else {
            bPlayerIsCloseby = false;
        }
    }
}

bool CGangWars::CreateAttackWave(int32 ferocity, int32 wave) {  // 0x3D212C
    CVector player = FindPlayerCoors(-1);
    CPed* playerPed = FindPlayerPed(-1);
    if (CGame::currArea != 0 || player.z > 950.0f)
        return false;
    if (!ThePaths.AreNodesLoadedForArea(player.x - 20.0f, player.x + 20.0f,
                                        player.y - 20.0f, player.y + 20.0f))
        return false;
    // Request a gang ped model if none is streamed in.
    auto requestGangPed = [](int32 gang) {
        if (!PedStreamedInForThisGang(gang)) {
            int32 group = CPopulation::m_TranslationArray[gang + 18][0];
            CStreaming::RequestModel(CPopulation::m_PedGroups[group][0], 8);
        }
    };
    requestGangPed(Gang1);
    if (Gang2 != Gang1)
        requestGangPed(Gang2);

    // Weapon/model tables by ferocity 1..5 (TERAMATI .rodata).
    static const int32 kWeapon2[] = {28, 29, 30, 30, 30};
    static const int32 kModel2[] = {352, 353, 355, 355, 355};
    static const int32 kWeapon1[] = {22, 28, 29, 30, 24};
    static const int32 kModel1[] = {346, 352, 353, 355, 348};
    int32 weapon1, weapon2, model1, model2;
    if (ferocity >= 1 && ferocity <= 5) {
        weapon2 = kWeapon2[ferocity - 1];
        model2 = kModel2[ferocity - 1];
        weapon1 = kWeapon1[ferocity - 1];
        model1 = kModel1[ferocity - 1];
    } else {
        model1 = 336;
        weapon1 = 5;
        model2 = 346;
        weapon2 = 22;
    }
    if (bTrainingMission) {
        if (ferocity == 0) {
            model1 = model2 = 336;
            weapon1 = weapon2 = 5;
        } else if (ferocity == 1) {
            model1 = model2 = 346;
            weapon1 = weapon2 = 22;
        } else {
            model1 = model2 = 372;
            weapon1 = weapon2 = 32;
        }
    }
    if (!ModelLoaded(model1) || !ModelLoaded(model2)) {
        CStreaming::RequestModel(model1, 0);
        CStreaming::RequestModel(model2, 0);
        return false;
    }
    if (!PedStreamedInForThisGang(Gang1) ||
        !PedStreamedInForThisGang(Gang2))
        return false;

    bool createdAny = false;
    CVector bestPos(999999.875f, 999999.875f, 999999.875f);
    for (int32 group = 0; group < 2; group++) {
        int32 gang = group == 0 ? Gang1 : Gang2;
        // Find a spawn point: up to 20 car-node tries.
        bool found = false;
        CVector spawnPos = bestPos;
        for (int32 tries = 0; tries < 20; tries++) {
            CVector pos;
            CNodeAddress node1, node2;
            float angle;
            node1.m_value = node2.m_value = 0xFFFF;
            if (!CCarCtrl::GenerateCarCreationCoors2(
                    player, 1.0f, 0.0f, -1.0f, true, 50.0f, 50.0f, &pos,
                    &node1, &node2, &angle, false, true))
                continue;
            if (TheCamera.IsSphereVisible(pos, 7.0f)) {
                if (!found)
                    spawnPos = pos;
                found = true;
            } else {
                spawnPos = pos;
                float dx = bestPos.x - pos.x;
                float dy = bestPos.y - pos.y;
                float dz = bestPos.z - pos.z;
                if (std::sqrt(dx * dx + dy * dy + dz * dz) > 15.0f) {
                    found = true;
                    break;
                }
                found = true;
            }
        }
        if (found) {
            // Perpendicular direction, scaled by 1.2.
            CVector dir(player.y - spawnPos.y, spawnPos.x - player.x, 0.0f);
            dir.Normalise();
            dir.x *= 1.2f;
            dir.y *= 1.2f;
            dir.z *= 1.2f;
            int32 numPeds;
            if (bTrainingMission)
                numPeds = 2;
            else if (ferocity == 5)
                numPeds = 10;
            else
                numPeds = static_cast<int32>(
                    (0.3f + Difficulty * 0.7f) * (ferocity + 3) * 1.2f);
            for (int32 i = 0; i < numPeds; i++) {
                int32 model;
                if (!PickStreamedInPedForThisGang(gang, &model))
                    continue;
                float offset = static_cast<float>((i - numPeds / 2) * 2);
                CVector pos(
                    spawnPos.x + dir.x * offset +
                        (static_cast<float>(std::rand()) *
                             4.656612873077393e-10f * 3.0f -
                         1.5f),
                    spawnPos.y + dir.y * offset +
                        (static_cast<float>(std::rand()) *
                             4.656612873077393e-10f * 3.0f -
                         1.5f),
                    spawnPos.z + dir.z * offset);
                pos.z = CWorld::FindGroundZFor3DCoord(pos.x, pos.y, pos.z + 2.0f,
                                                      nullptr, nullptr) +
                        1.3f;
                // Quirk: ped type always Gang1 + 7, even for group 2.
                CPed* ped = new CCivilianPed(static_cast<ePedType>(Gang1 + 7), model);
                SetEntityPos(ped, pos);
                ped->SetCharCreatedBy(2);
                CWorld::Add(ped);
                AddScriptTaskEvent(ped, new CTaskComplexKillPedOnFoot(
                                            playerPed, -1, 0, 0, 0, 2));
                float weaponRoll =
                    static_cast<float>(std::rand()) *
                        4.656612873077393e-10f * 1.6f -
                    0.3f;
                int32 weapon = weaponRoll > Difficulty ? weapon1 : weapon2;
                ped->GiveWeapon(static_cast<eWeaponType>(weapon), 5000, false);
                ped->SetCurrentWeapon(static_cast<eWeaponType>(weapon));
                At<uint8>(ped, 0x8DE) = static_cast<uint8>(
                    static_cast<int32>(70.0f + Difficulty * 25.0f));
                At<uint32>(ped, 0x58C) |= 0x3000;
                At<float>(ped, 0x6AC) = 120.0f;  // health
                At<float>(ped, 0x6B0) = 120.0f;  // max health
                uint32 colour = GangColour(gang);
                int32 blip = CRadar::SetEntityBlip(
                    static_cast<eBlipType>(2),
                    PoolHandle(g_pPedPool, ped, 0x9C8), colour,
                    static_cast<eBlipDisplay>(2),
                    const_cast<char*>("CODEGW2"));
                CRadar::ChangeBlipScale(blip, 2);
                CRadar::ChangeBlipColour(blip, colour);
                createdAny = true;
            }
            bestPos = spawnPos;
        }
        if (!found)
            continue;
        // Pickup near the spawn point.
        CVector pickupPos(
            spawnPos.x + static_cast<float>(std::rand()) *
                                 4.656612873077393e-10f * 4.0f -
                             2.0f,
            spawnPos.y + static_cast<float>(std::rand()) *
                                 4.656612873077393e-10f * 4.0f -
                             2.0f,
            spawnPos.z);
        pickupPos.z = CWorld::FindGroundZFor3DCoord(
                          pickupPos.x, pickupPos.y, pickupPos.z + 1.0f,
                          nullptr, nullptr) +
                      0.75f;
        int32 pickupModel = -1;
        if (wave == 0 && group == 0)
            pickupModel = MI_PICKUP_HEALTH;
        else if (wave == 1 && group == 0)
            pickupModel = MI_PICKUP_BODYARMOUR;
        else if (wave == 2)
            pickupModel = group == 0 ? MI_PICKUP_HEALTH : MI_PICKUP_BODYARMOUR;
        if (pickupModel >= 0) {
            CPickups::GenerateNewOne(pickupPos, pickupModel, 5, 0, 0, false,
                                     nullptr);
        }
    }
    if (!createdAny)
        return false;

    // Drive-by car.
    if (!bTrainingMission && pDriveByCar == nullptr) {
        int32 carModel = CPopulation::PickGangCar(Gang1);
        if (carModel >= 0 && ModelLoaded(carModel)) {
            CVehicle* car = CCarCtrl::GenerateOneEmergencyServicesCar(
                carModel, FindPlayerCoors(-1));
            pDriveByCar = car;
            if (car) {
                car->RegisterReference(
                    reinterpret_cast<CEntity**>(&pDriveByCar));
                CVector coors = FindPlayerCoors(-1);
                CCarCtrl::JoinCarWithRoadSystemGotoCoors(car, coors, false,
                                                         false);
                At<uint8>(car, 0x4EA) = 61;
                At<uint8>(car, 0x500) = 10;
                At<uint64>(car, 0x568) |= 1ULL << 43;
                At<uint8>(car, 0x4E9) = 2;
                At<CPed*>(car, 0x550) = FindPlayerPed(-1);
                At<uint8>(car, 0x5A) =
                    static_cast<uint8>((At<uint8>(car, 0x5A) & 7) | 0x18);
                At<uint64>(car, 0x568) |= 1ULL << 38;
                At<uint8>(car, 0x50D) = 30;
                CCarCtrl::SetUpDriverAndPassengersForVehicle(
                    car, Gang1 + 14, 1, false, false, 1);
                CPed* driver = At<CPed*>(car, 0x5A0);
                if (driver) {
                    At<CPedIntelligence*>(driver, 0x538)
                        ->SetPedDecisionMakerType(-1);
                }
                for (int32 seat = 0; seat < 8; seat++) {
                    CPed* passenger = At<CPed*>(car, 0x5A0 + seat * 8);
                    if (!passenger)
                        continue;
                    passenger->GiveDelayedWeapon(
                        static_cast<eWeaponType>(28), 1500);
                    passenger->SetCurrentWeapon(static_cast<eWeaponType>(28));
                    AddScriptTaskEvent(
                        passenger,
                        new CTaskSimpleGangDriveBy(FindPlayerPed(-1), nullptr,
                                                   100.0f, 50, 8,
                                                   seat % 2 == 0));
                }
                uint32 colour = GangColour(Gang1);
                int32 blip = CRadar::SetEntityBlip(
                    static_cast<eBlipType>(2),
                    PoolHandle(g_pPedPool, driver, 0x9C8), colour,
                    static_cast<eBlipDisplay>(2),
                    const_cast<char*>("CODEGW3"));
                CRadar::ChangeBlipScale(blip, 3);
                CRadar::ChangeBlipColour(blip, colour);
                At<uint32>(driver, 0x58C) |= 0x2000;
            }
        }
    }
    return true;
}

bool CGangWars::CreateDefendingGroup(int32 /*arg*/) {  // 0x3D3078
    if (!PedStreamedInForThisGang(Gang1)) {
        int32 group = CPopulation::m_TranslationArray[Gang1 + 18][0];
        CStreaming::RequestModel(CPopulation::m_PedGroups[group][0], 8);
        return false;
    }
    // Quirk: same x/y for min and max (TERAMATI).
    if (!ThePaths.AreNodesLoadedForArea(PointOfAttack.x, PointOfAttack.x,
                                        PointOfAttack.y, PointOfAttack.y))
        return false;
    uint32 node = ThePaths.FindNodeClosestToCoors(PointOfAttack, 0, 400.0f,
                                                  false, false, false, false,
                                                  true);
    if (static_cast<uint16>(~node) == 0)
        return false;
    auto nodePos = [](uint32 address) {
        // Node arrays at ThePaths+0x1008, stride 0x28, coords int16/8.
        void* array = *reinterpret_cast<void**>(
            reinterpret_cast<std::uintptr_t>(&ThePaths) + 0x1008 +
            (address & 0xFFFF) * 8);
        char* entry = static_cast<char*>(array) + (address >> 16) * 0x28;
        return CVector(At<int16>(entry, 0x10) * 0.125f,
                       At<int16>(entry, 0x12) * 0.125f,
                       At<int16>(entry, 0x14) * 0.125f);
    };
    CVector centre = nodePos(node);
    CVector player = FindPlayerCoors(-1);
    if (Dist2D(centre.x, centre.y, player.x, player.y) <= 40.0f)
        return false;

    int32 numPeds = static_cast<int32>((0.6f + Difficulty * 0.4f) * 10.0f);
    static const int32 kWeapons[] = {22, 28, 25, 29};
    for (int32 i = 0; i < numPeds; i++) {
        int32 model;
        if (!PickStreamedInPedForThisGang(Gang1, &model))
            continue;
        float angle = static_cast<float>(i) * 6.2831854820251465f /
                      static_cast<float>(numPeds);
        float radiusX = static_cast<float>(std::rand()) *
                            4.656612873077393e-10f * 3.0f +
                        2.0f;
        float radiusY = static_cast<float>(std::rand()) *
                            4.656612873077393e-10f * 3.0f +
                        2.0f;
        CVector pos(centre.x + std::sin(angle) * radiusX,
                    centre.y + std::cos(angle) * radiusY, centre.z + 2.0f);
        pos.z = CWorld::FindGroundZFor3DCoord(pos.x, pos.y, pos.z, nullptr,
                                              nullptr) +
                1.0f;
        CPed* ped = new CCivilianPed(static_cast<ePedType>(Gang1 + 7), model);
        SetEntityPos(ped, pos);
        At<float>(ped, 0x6C4) = angle;  // current heading
        At<float>(ped, 0x6C8) = angle;  // desired heading
        void* matrix = At<void*>(ped, 0x18);
        if (matrix)
            reinterpret_cast<CMatrix*>(matrix)->SetRotateZOnly(angle);
        else
            At<float>(ped, 0x14) = angle;
        ped->SetCharCreatedBy(2);
        CWorld::Add(ped);
        AddScriptTaskEvent(ped, new CTaskComplexKillPedOnFoot(
                                    FindPlayerPed(-1), -1, 0, 0, 0, 2));
        At<uint8>(ped, 0x8DE) = static_cast<uint8>(
            static_cast<int32>(90.0f - Difficulty * 60.0f));
        reinterpret_cast<CAcquaintance*>(&At<char>(ped, 0x63C))
            ->SetAsAcquaintance(4, CPedType::GetPedFlag(0));
        int32 weapon = kWeapons[i % 4];
        ped->GiveDelayedWeapon(static_cast<eWeaponType>(weapon), 5000);
        ped->SetCurrentWeapon(static_cast<eWeaponType>(weapon));
        At<uint32>(ped, 0x58C) |= 0x3000;
        uint32 colour = GangColour(Gang1);
        int32 blip = CRadar::SetEntityBlip(
            static_cast<eBlipType>(2), PoolHandle(g_pPedPool, ped, 0x9C8),
            colour, static_cast<eBlipDisplay>(2),
            const_cast<char*>("CODEGW2"));
        CRadar::ChangeBlipScale(blip, 2);
        CRadar::ChangeBlipColour(blip, colour);
    }

    // Parked gang cars near the point of attack.
    for (int32 nth = 1; nth < 4; nth++) {
        uint32 carNode = ThePaths.FindNthNodeClosestToCoors(
            PointOfAttack, 0, 100.0f, false, true, nth, false, true, nullptr);
        CVector pos = nodePos(carNode);
        CVector playerCoors = FindPlayerCoors(-1);
        if (Dist2D(pos.x, pos.y, playerCoors.x, playerCoors.y) <= 25.0f)
            continue;
        int32 carModel = CPopulation::PickGangCar(Gang1);
        if (carModel < 0 || !ModelLoaded(carModel))
            continue;
        CVector dir(pos.y - centre.y, centre.x - pos.x, 0.0f);
        dir.Normalise();
        CAutomobile* car = CCarCtrl::CreateCarForScript(carModel, pos, 0);
        void* matrix = At<void*>(car, 0x18);
        At<CVector>(matrix, 0x10) = dir;              // forward
        At<float>(matrix, 0x0) = dir.y;               // right
        At<float>(matrix, 0x4) = -dir.x;
        At<float>(matrix, 0x8) = 0.0f;
        car->PlaceOnRoadProperly();
        At<uint64>(car, 0x568) &= ~8ULL;
        car->SetVehicleCreatedBy(2, false);
        At<uint64>(car, 0x568) |= 1ULL << 43;
    }

    // Pickup at the centre.
    CVector pickupPos(centre.x + static_cast<float>(std::rand()) *
                                         4.656612873077393e-10f * 4.0f -
                                     2.0f,
                      centre.y + static_cast<float>(std::rand()) *
                                         4.656612873077393e-10f * 4.0f -
                                     2.0f,
                      centre.z + 1.0f);
    pickupPos.z = CWorld::FindGroundZFor3DCoord(pickupPos.x, pickupPos.y,
                                                pickupPos.z, nullptr,
                                                nullptr) +
                  0.75f;
    int32 pickupModel =
        (std::rand() & 1) ? MI_PICKUP_HEALTH : MI_PICKUP_BODYARMOUR;
    CPickups::GenerateNewOne(pickupPos, pickupModel, 5, 0, 0, false, nullptr);
    return true;
}

bool CGangWars::AttackWaveOvercome() {  // 0x3D2E2C
    int32 alive = 0;
    int32 close = 0;
    ForEachPedReverse([&](CPed* ped) {
        uint32& flags = At<uint32>(ped, 0x58C);
        if (!(flags & (1u << 12)))
            return;
        // (pedState & ~1) == 54: dead/dying.
        if ((At<int32>(ped, 0x54C) & ~1) == 54) {
            flags &= ~(1u << 12);
            ped->SetCharCreatedBy(1);
            return;
        }
        alive++;
        CVector pos = GetEntityPos(ped);
        CVector player = FindPlayerCoors(-1);
        if (Dist2D(pos.x, pos.y, player.x, player.y) < 45.0f)
            close++;
    });
    return alive < 2 && close == 0;
}

namespace {
// Save block, 0x60 bytes (TERAMATI field offsets in Save/Load).
// Padding bytes are uninitialised in the original (quirk).
struct GangWarsSaveBlock {
    uint8 bGangWarsActive;        // 0x00
    uint8 m_pad01[3];             // 0x01
    int32 State;                  // 0x04
    uint32 TimeStarted;           // 0x08
    int32 zoneInfoIndex;          // 0x0C
    int32 zoneIndex;              // 0x10
    CVector CoorsOfPlayerAtStartOfWar;  // 0x14
    int32 Gang1;                  // 0x20
    int32 Gang2;                  // 0x24
    int32 WarFerocity;            // 0x28
    uint32 LastTimeInArea;        // 0x2C
    int32 State2;                 // 0x30
    float TimeTillNextAttack;     // 0x34
    CVector PointOfAttack;        // 0x38
    int32 FightTimer;             // 0x44
    int32 RadarBlip;              // 0x48
    uint8 bPlayerIsCloseby;       // 0x4C
    uint8 m_pad4D[3];             // 0x4D
    float TerritoryUnderControlPercentage;  // 0x50
    float Difficulty;             // 0x54
    uint8 bCanTriggerGangWarWhenOnAMission;  // 0x58
    uint8 bTrainingMission;       // 0x59
    uint8 m_pad5A[2];             // 0x5A
    int32 ZoneInfoForTraining;    // 0x5C
};
VALIDATE_SIZE(GangWarsSaveBlock, 0x60);
VALIDATE_OFFSET(GangWarsSaveBlock, State, 0x4);
VALIDATE_OFFSET(GangWarsSaveBlock, CoorsOfPlayerAtStartOfWar, 0x14);
VALIDATE_OFFSET(GangWarsSaveBlock, Gang1, 0x20);
VALIDATE_OFFSET(GangWarsSaveBlock, PointOfAttack, 0x38);
VALIDATE_OFFSET(GangWarsSaveBlock, TerritoryUnderControlPercentage, 0x50);
VALIDATE_OFFSET(GangWarsSaveBlock, ZoneInfoForTraining, 0x5C);

template <typename T>
int32 IndexOf(const T* array, const T* element, int32 count) {
    if (!element)
        return -1;
    for (int32 i = 0; i < count; i++) {
        if (&array[i] == element)
            return i;
    }
    return -1;
}
}  // namespace

bool CGangWars::Save() {  // 0x580FB4
    GangWarsSaveBlock block;
    block.bGangWarsActive = bGangWarsActive;
    block.State = State;
    block.TimeStarted = TimeStarted;
    block.zoneInfoIndex = IndexOf(CTheZones::ZoneInfoArray,
                                  pZoneInfoToFightOver,
                                  CTheZones::TotalNumberOfZoneInfos);
    block.zoneIndex = IndexOf(CTheZones::NavigationZoneArray, pZoneToFightOver,
                              CTheZones::TotalNumberOfNavigationZones);
    block.CoorsOfPlayerAtStartOfWar = CoorsOfPlayerAtStartOfWar;
    block.Gang1 = Gang1;
    block.Gang2 = Gang2;
    block.WarFerocity = WarFerocity;
    block.LastTimeInArea = LastTimeInArea;
    block.State2 = State2;
    block.TimeTillNextAttack = TimeTillNextAttack;
    block.PointOfAttack = PointOfAttack;
    block.FightTimer = FightTimer;
    block.RadarBlip = RadarBlip;
    block.bPlayerIsCloseby = bPlayerIsCloseby;
    block.TerritoryUnderControlPercentage = TerritoryUnderControlPercentage;
    block.Difficulty = Difficulty;
    block.bCanTriggerGangWarWhenOnAMission =
        bCanTriggerGangWarWhenOnAMission;
    block.bTrainingMission = bTrainingMission;
    block.ZoneInfoForTraining = ZoneInfoForTraining;
    int32 size = static_cast<int32>(sizeof(block));
    CGenericGameStorage::_SaveDataToWorkBuffer(&size, 4);
    CGenericGameStorage::_SaveDataToWorkBuffer(&block, size);
    return true;
}

bool CGangWars::Load() {  // 0x581298
    int32 size;
    CGenericGameStorage::_LoadDataFromWorkBuffer(&size, 4);
    GangWarsSaveBlock block;
    CGenericGameStorage::_LoadDataFromWorkBuffer(
        &block, static_cast<int32>(sizeof(block)));
    bGangWarsActive = block.bGangWarsActive;
    State = block.State;
    TimeStarted = block.TimeStarted;
    CoorsOfPlayerAtStartOfWar = block.CoorsOfPlayerAtStartOfWar;
    Gang1 = block.Gang1;
    Gang2 = block.Gang2;
    WarFerocity = block.WarFerocity;
    LastTimeInArea = block.LastTimeInArea;
    State2 = block.State2;
    TimeTillNextAttack = block.TimeTillNextAttack;
    PointOfAttack = block.PointOfAttack;
    FightTimer = block.FightTimer;
    RadarBlip = block.RadarBlip;
    bPlayerIsCloseby = block.bPlayerIsCloseby;
    TerritoryUnderControlPercentage = block.TerritoryUnderControlPercentage;
    Difficulty = block.Difficulty;
    bCanTriggerGangWarWhenOnAMission =
        block.bCanTriggerGangWarWhenOnAMission;
    bTrainingMission = block.bTrainingMission;
    pZoneInfoToFightOver =
        block.zoneInfoIndex == -1
            ? nullptr
            : &CTheZones::ZoneInfoArray[block.zoneInfoIndex];
    pZoneToFightOver =
        block.zoneIndex == -1
            ? nullptr
            : &CTheZones::NavigationZoneArray[block.zoneIndex];
    ZoneInfoForTraining = block.ZoneInfoForTraining;
    return true;
}
