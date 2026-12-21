#include "PlayerInfo.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
#include <new>

// CPlayerInfo — reimplemented from the arm64 disassembly of the
// locked target build (SHA-256 12527bfd...), 0x4ED54C..0x4F0CB8
// plus Save/Load at 0x580504..0x58071C. Status: reversed, NOT
// yet verified on device. Claims are TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI. Quirks are kept as-is and noted.
//
// External classes are declared minimally below with their
// original mangled names (same practice as GameLogic.cpp); raw
// offsets are TERAMATI from the disassembly (names for those
// offsets cross-checked against the already-reversed Ped.h /
// Vehicle.h layouts where noted, INFERENSI). Including this TU
// next to the real headers for those classes will need dedupe
// by the coordinator. Data globals are reached through
// asm-labelled aliases with the original mangled names.

enum eWeaponType : int32;
enum eStatModAbilities : int32;
enum eSprintType : int32;
struct RwMatrixTag;
class CMatrix;
class CTask;
class CEvent {};
class CBike;

class CEntity {
public:
    void RegisterReference(CEntity** ref);
    void CleanUpOldReference(CEntity** ref);
    CVector GetBoundCentre() const;
};
class CPlaceable {
public:
    void AllocateMatrix();
};
class CSimpleTransform {
public:
    void UpdateMatrix(CMatrix* matrix) const;
};
class CPed : public CEntity {
public:
    void GiveWeapon(eWeaponType weapon, uint32 ammo, bool arg);
    void Say(uint16 sound, uint32 arg, float volume, uint8 a, uint8 b,
             uint8 c);
    bool IsAlive() const;
};
class CPlayerPed : public CPed {
public:
    CPad* GetPadFromPlayer();
    void ClearAdrenaline();
    void ClearWeaponTarget();
    float ControlButtonSprint(eSprintType type);
};
class CVehicle : public CEntity {
public:
    bool IsPassenger(const CPed* ped) const;
    bool CanBeDriven() const;
    int32 GetVehicleAppearance() const;
};
class CPad {
public:
    static CPad* GetPad(int32 pad);
    static void StopPadsShaking();
    void StartShake(int16 duration, uint8 arg, uint32 arg2);
    int32 GetPedWalkLeftRight();
    bool GetExitVehicle();
    bool ExitVehicleJustDown(bool arg, CVehicle* vehicle, bool arg2,
                             const CVector& pos);
};
class CCamera {
public:
    // Padded to the canonical size (Core/Camera.h VALIDATE_SIZE
    // 0xDB0, TERAMATI); extern-only here, defined in
    // Camera.cpp (batch18 stub consistency).
    char m_pad0[0xDB0];
    float CalculateGroundHeight(uint32 arg);
    bool IsTargetingActive(CPlayerPed* ped);
    void SetFadeColour(uint8 r, uint8 g, uint8 b);
    void Fade(float duration, int16 direction);
    void RestoreWithJumpCut();
    void Process();
};
VALIDATE_SIZE(CCamera, 0xDB0);
extern char ext_TheCamera[] asm("TheCamera"); // 0xBBA8D0
class CStats {
public:
    static float GetFatAndMuscleModifier(eStatModAbilities ability);
    static float GetStatValue(uint16 stat);
    static void DecrementStat(uint16 stat, float value);
    static void IncrementStat(uint16 stat, float value);
    static void DisplayScriptStatUpdateMessage(uint8 arg, uint32 stat,
                                               float value);
    static void SetNewRecordStat(uint16 stat, float value);
    static void UpdateStatsWhenDriving(CVehicle* vehicle);
    static void UpdateStatsWhenFlying(CVehicle* vehicle);
    static void UpdateStatsWhenOnMotorBike(CBike* bike);
};
class CStreaming {
public:
    static void RequestModel(int32 model, int32 flags);
    static void SetModelIsDeletable(int32 model);
    static void LoadAllRequestedModels(bool arg);
};
extern char ext_InfoForModel[]
    asm("_ZN10CStreaming16ms_aInfoForModelE"); // stride 0x14, state +0x10
class CGameLogic {
public:
    static bool IsCoopGameGoingOn();
};
extern uint8 ext_GameState asm("_ZN10CGameLogic9GameStateE");
extern uint32 ext_TimeOfLastEvent
    asm("_ZN10CGameLogic15TimeOfLastEventE");
extern bool ext_bPlayersCanBeInSeparateCars
    asm("_ZN10CGameLogic27bPlayersCanBeInSeparateCarsE");
class CWorld {
public:
    static void StopAllLawEnforcersInTheirTracks();
    static void SetAllCarsCanBeDamaged(bool arg);
    static void ExtinguishAllCarFiresInArea(CVector pos, float radius);
    static void ClearScanCodes();
};
extern CPlayerInfo ext_Players[2] asm("_ZN6CWorld7PlayersE"); // 0xBDC738
extern uint8 ext_PlayerInFocus asm("_ZN6CWorld13PlayerInFocusE");
struct RepeatSector {
    CPtrList lists[3]; // [0] vehicles, [1] peds, [2] objects
};
extern RepeatSector ext_RepeatSectors[]
    asm("_ZN6CWorld17ms_aRepeatSectorsE");
extern uint16 ext_ScanCode asm("_ZN6CWorld19ms_nCurrentScanCodeE");
class CTimer {
public:
    static void Stop();
    static void Update();
};
extern uint32 ext_TimeMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern uint32 ext_PrevTimeMs
    asm("_ZN6CTimer30m_snPreviousTimeInMillisecondsE");
extern uint32 ext_FrameCounter asm("_ZN6CTimer14m_FrameCounterE");
extern float ext_TimeStep asm("_ZN6CTimer12ms_fTimeStepE");
extern uint8 ext_ClockHours asm("_ZN6CClock18ms_nGameClockHoursE");
extern uint8 ext_CheatsActive[] asm("_ZN6CCheat15m_aCheatsActiveE");
extern uint8 ext_NumMenusInUse
    asm("_ZN11CMenuSystem16num_menus_in_useE");
extern uint8 ext_CutsceneRunning asm("_ZN12CCutsceneMgr10ms_runningE");
extern int32 ext_HIDInstance asm("_ZN4CHID20currentInstanceIndexE");
extern int32 ext_CurrArea asm("_ZN5CGame8currAreaE");
extern void* ext_Widgets[] asm("_ZN15CTouchInterface10m_pWidgetsE");
extern int32 ext_PutDownTimer
    asm("_ZN21CTaskSimpleHoldEntity15m_nPutDownTimerE");
class CText {
public:
    uint16* Get(const char* key);
};
extern char ext_TheText[] asm("TheText"); // 0xCA0888
class CHud {
public:
    static void SetHelpMessage(const char* key, uint16* text, bool a,
                               bool b, bool c, uint32 d);
};
class CMessages {
public:
    static void AddBigMessage(uint16* text, uint32 time, uint16 style);
};
class CDarkel {
public:
    static void ResetOnPlayerDeath();
};
class CGangWars {
public:
    static void EndGangWar(bool arg);
};
class CRemote {
public:
    static void TakeRemoteControlledCarFromPlayer(bool arg);
};
class CFireManager {
public:
    void ExtinguishPoint(CVector pos, float radius);
};
extern char ext_FireManager[] asm("gFireManager");
class CExplosion {
public:
    static void RemoveAllExplosionsInArea(CVector pos, float radius);
};
class CProjectileInfo {
public:
    static void RemoveAllProjectiles();
};
class CPlayerSkin {
public:
    static RwTexture* GetSkinTexture(const char* name);
};
RwTexture* RwTextureDestroy(RwTexture* texture);
class CGenericGameStorage {
public:
    static void _SaveDataToWorkBuffer(void* data, int32 size);
    static void _LoadDataFromWorkBuffer(void* data, int32 size);
};
class CGeneral {
public:
    static float GetATanOfXY(float x, float y);
};
class CCarEnterExit {
public:
    static bool GetNearestCarDoor(const CPed& ped,
                                  const CVehicle& vehicle,
                                  CVector& doorPos, int32& doorIndex);
};
class CPedGeometryAnalyser {
public:
    static bool LiesInsideBoundingBox(const CPed& ped,
                                      const CVector& pos,
                                      CEntity& entity);
};
class CCranes {
public:
    static bool IsThisCarBeingCarriedByAnyCrane(CVehicle* vehicle);
};
class CRenderer {
public:
    static void RequestObjectsInFrustum(RwMatrixTag* matrix, int32 arg);
};
class CPathFind {
public:
    float CalcRoadDensity(float x, float y);
    int32 FindNodeClosestToCoors(CVector pos, uint8 arg, float radius,
                                 bool a, bool b, bool c, bool d, bool e);
};
extern char ext_ThePaths[] asm("ThePaths"); // 0x9869C0
class CCullZones {
public:
    static bool NoPolice();
    static bool PoliceAbandonCars();
};
class CTheScripts {
public:
    static bool IsPlayerOnAMission();
};
class CBridge {
public:
    static bool ThisIsABridgeObjectMovingUp(uint32 model);
};
class CDamageManager {
public:
    void SetEngineStatus(uint32 status);
};
class CTaskManager {
public:
    CTask* GetActiveTask() const;
    CTask* GetSimplestActiveTask() const;
    CTask* GetTaskSecondary(int32 index) const;
    void SetTask(CTask* task, int32 index, bool arg);
};
class CEventGroup {
public:
    void Add(CEvent& event, bool arg);
};
class CPedIntelligence {
public:
    CTask* GetTaskSwim() const;
    CTask* GetTaskJetPack() const;
    CTask* GetTaskHold(bool arg) const;
    CTask* GetTaskFighting() const;
    void ClearTasks(bool a, bool b);
};
class CTask {
public:
    static void* operator new(std::size_t size);
};
class CTaskComplexGoPickUpEntity : public CTask {
public:
    CTaskComplexGoPickUpEntity(CEntity* entity, AssocGroupId group);
};
class CTaskComplexLeaveCar : public CTask {
public:
    CTaskComplexLeaveCar(CVehicle* vehicle, int32 a, int32 b, bool c,
                         bool d);
};
class CTaskComplexEnterCarAsDriver : public CTask {
public:
    explicit CTaskComplexEnterCarAsDriver(CVehicle* vehicle);
};
class CTaskComplexEnterCarAsPassenger : public CTask {
public:
    CTaskComplexEnterCarAsPassenger(CVehicle* vehicle, int32 a, bool b);
};
class CTaskSimpleJetPack : public CTask {
public:
    void DropJetPack(CPed* ped);
};
class CEventScriptCommand : public CEvent {
public:
    CEventScriptCommand(int32 arg, CTask* task, bool arg2);
    ~CEventScriptCommand();
};
class CWidgetButtonEnterCar {
public:
    void SetEnterCarVehicleType(int32 a, int32 b, bool c,
                                const CVector& pos, int32 d);
};
class CTouchInterface {
public:
    enum WidgetIDs : int32;
    static bool IsReleased(WidgetIDs id, CVector2D* pos, int32 arg);
};

namespace {

template <typename T>
T& Field(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
template <typename T>
T& Field(const void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(
        const_cast<char*>(static_cast<const char*>(base)) + offset);
}

// Entity position: matrix+0x30 when a matrix exists, else the
// CSimpleTransform position at +0x08 (TERAMATI everywhere).
CVector& PosOf(void* entity) {
    void* matrix = Field<void*>(entity, 0x18);
    return matrix ? Field<CVector>(matrix, 0x30)
                  : Field<CVector>(entity, 0x8);
}
// CPed flag byte +0x585 bit 0: in vehicle (Ped.h m_nPedFlags).
bool InVehicle(const void* ped) {
    return (Field<uint8>(ped, 0x585) & 1) != 0;
}
CVehicle* MyVehicle(const void* ped) {
    return Field<CVehicle*>(ped, 0x708); // Ped.h m_pMyVehicle
}
// Ped-or-its-vehicle entity used by GetPos/GetSpeed and inlined
// copies of the same pattern in Process/MakePlayerSafe.
void* PlayerEntity(void* ped) {
    if (InVehicle(ped)) {
        void* vehicle = MyVehicle(ped);
        if (vehicle) return vehicle;
    }
    return ped;
}
// FindPlayerPed(-1) inlined (TERAMATI): player 1 when the HID
// instance index is 1, else the player in focus.
CPlayerPed* FocusPed() {
    return ext_HIDInstance == 1 ? ext_Players[1].pPed
                                : ext_Players[ext_PlayerInFocus].pPed;
}
// Virtual call through the vtable slot at byte offset `slot`.
template <typename Ret, typename... Args>
Ret VCall(void* obj, std::size_t slot, Args... args) {
    void** vtbl = *reinterpret_cast<void***>(obj);
    auto fn = reinterpret_cast<Ret (*)(void*, Args...)>(vtbl[slot / 8]);
    return fn(obj, args...);
}
// (uint32)(ms_fTimeStep / 50.0f * 1000.0f), fcvtzu (TERAMATI).
uint32 TimeStepMs() {
    return static_cast<uint32>(ext_TimeStep / 50.0f * 1000.0f);
}
void BumpScanCode() {
    if (ext_ScanCode == 0xFFFF) {
        CWorld::ClearScanCodes();
        ext_ScanCode = 1;
    } else {
        ++ext_ScanCode;
    }
}

} // namespace

// 0x4ED54C. Only PlayerPedData + skin/parachute fields are
// initialised; pPed, Score and most CPlayerInfo fields are left
// untouched (quirk, TERAMATI). The PlayerPedData flag bits the
// ctor does not assign (5, 8, 9, 10 and the upper half) keep
// their previous garbage — reproduced with raw halfword masks
// exactly as the original (ldrh/and/orr/strh at +0x50).
CPlayerInfo::CPlayerInfo() {
    CPlayerPedData& data = PlayerPedData;
    uint16& flags = Field<uint16>(&data, 0x48);
    data.m_nScriptLimitToGangSize = 99;
    data.m_playersGangActive = 1;
    flags = static_cast<uint16>((flags & 0xE7A0) | 0x1010);
    data.m_MeleeWeaponAnimReferenced = 0;
    data.m_MeleeWeaponAnimReferencedExtra = 0;
    Field<uint16>(&data, 0x2C) = 0; // chosen weapon + car danger
    data.m_nStandStillTimer = 0;
    data.m_moveBlendRatio = 0.0f;
    data.m_pDangerCar = nullptr;
    Field<uint64>(&data, 0x34) = 0; // hit anim delay + attack counter
    data.m_AdrenalineEndTime = 0;
    Field<uint16>(&data, 0x54) = 0; // drunkenness + fade
    data.m_nDrugLevel = 0;
    Field<uint64>(&data, 0x64) = 0; // FPS move heading + look pitch
    data.m_fSkateBoardSpeed = 0.0f; // lean at 0x70 left untouched
    Field<uint32>(&data, 0xA4) = 0; // DPad down/up timers
    data.m_bForceInteriorLighting = false;
    Field<uint16>(&data, 0xA0) = 0; // sprint disabled + weapon change
    Field<uint64>(&data, 0x0) = 0;  // m_Wanted
    Field<uint64>(&data, 0x8) = 0;  // m_pClothes
    Field<uint64>(&data, 0x10) = 0; // m_ArrestingOfficer
    Field<uint64>(&data, 0x18) = 0; // m_vecFightMovement
    Field<uint64>(&data, 0x90) = 0; // target bone offset xy
    Field<uint64>(&data, 0x98) = 0; // target bone offset z + bus fares
    Field<uint64>(&data, 0x80) = 0; // gun spin speed/angle
    Field<uint64>(&data, 0x88) = 0; // last firing + target bone
    data.m_wetness = 0;
    data.m_fSprintEnergy =
        CStats::GetFatAndMuscleModifier(static_cast<eStatModAbilities>(7));
    data.m_fSprintControlCounter = 0.0f;
    data.m_fBreath =
        CStats::GetFatAndMuscleModifier(static_cast<eStatModAbilities>(8));
    data.m_nModelIndexOfLastBuildingShot = -1;
    Field<uint32>(&data, 0xC4) = 0x80000000; // LOS flag set, time 0
    flags = static_cast<uint16>(flags & 0xFF7F);
    data.m_pCurrentProstitutePed = nullptr;
    data.m_pLastProstituteShagged = nullptr;
    data.m_pSpecialAtomic = nullptr;
    data.m_FireHSMissilePressedTime = 0;
    data.m_LastHSMissileTarget = nullptr;
    m_pSkinTexture = nullptr;
    m_bParachuteReferenced = false;
    m_nRequireParachuteTimer = 0;
}

// 0x4ED634.
void CPlayerInfo::Clear() {
    CVehicle* specCar = pSpecCar;
    pPed = nullptr;
    pRemoteVehicle = nullptr;
    if (specCar) {
        // Entity flags word +0x64, bit 26 cleared (TERAMATI).
        Field<uint32>(specCar, 0x64) &= ~0x04000000u;
        pSpecCar = nullptr;
    }
    Field<uint32>(this, 0x118) = 0; // PlayerState + explosion flags
    CarDensityForCurrentZone = 0;
    Field<uint16>(this, 0x10C) = 0; // bTaxiTimerScore + trying-to-exit
    TaxiTimer = 0;
    RoadDensityAroundPlayer = 1.0f;
    Score = 0;
    DisplayScore = 0;
    CollectablesPickedUp = 0;
    TotalNumCollectables = 3;
    vehicle_time_counter = ext_TimeMs;
    std::memset(&LastTimeEnergyLost, 0, 0x4C);
    MaxHealth = 100;
    MaxArmour = 100;
    DoesNotGetTired = false;
    FastReload = false;
    FireProof = false;
    bGetOutOfJailFree = false;
    bFreeHealthCare = false;
    bCanDoDriveBy = true;
    TimeOfLastCarExplosionCaused = 0;
    ExplosionMultiplier = 0;
    HavocCaused = 0;
    // Quirk: TimeLastEaten of the player in focus is cleared,
    // not necessarily this one's (TERAMATI).
    ext_Players[ext_PlayerInFocus].TimeLastEaten = 0;
    CurrentChaseValue = 0.0f;
    m_nLastBustMessageNumber = 1;
    m_nBustedAudioStatus = 0;
    bGetOject = false;
    CrossHair.m_bytes[0] = 0;
    m_nRequireParachuteTimer = 0;
    if (m_bParachuteReferenced) {
        CGameLogic::IsCoopGameGoingOn(); // result ignored (quirk)
        if (m_bParachuteReferenced) {
            CStreaming::SetModelIsDeletable(0x173);
            m_bParachuteReferenced = false;
            m_nRequireParachuteTimer = 0;
        }
    }
}

// 0x4ED738. Model 0x173 is the parachute weapon model
// (INFERENSI); vehicle types 3/4 at +0x738 (Vehicle.h
// m_vehicleType) gate the altitude timer.
void CPlayerInfo::StreamParachuteWeapon(bool arg) {
    if (CGameLogic::IsCoopGameGoingOn() && arg) return;
    if (arg) {
        CVehicle* vehicle = nullptr;
        if (pPed && InVehicle(pPed)) vehicle = MyVehicle(pPed);
        if (vehicle && (Field<int32>(vehicle, 0x738) == 4 ||
                        Field<int32>(vehicle, 0x738) == 3)) {
            uint32 dec = TimeStepMs();
            if (m_nRequireParachuteTimer > dec) {
                m_nRequireParachuteTimer -= dec;
                if (m_nRequireParachuteTimer == 0) goto unreference;
                goto request;
            }
            float height = PosOf(vehicle).z -
                           reinterpret_cast<CCamera*>(ext_TheCamera)
                               ->CalculateGroundHeight(0);
            m_nRequireParachuteTimer = height > 50.0f ? 5000 : 0;
        }
        if (m_nRequireParachuteTimer == 0) goto unreference;
    request:
        CStreaming::RequestModel(0x173, 4);
        m_bParachuteReferenced = true;
        return;
    }
unreference:
    if (m_bParachuteReferenced) {
        CStreaming::SetModelIsDeletable(0x173);
        m_bParachuteReferenced = false;
        m_nRequireParachuteTimer = 0;
    }
}

// 0x4ED860.
void CPlayerInfo::SetLastTargetVehicle(CVehicle* vehicle) {
    if (pLastTargetVehicle)
        pLastTargetVehicle->CleanUpOldReference(
            reinterpret_cast<CEntity**>(&pLastTargetVehicle));
    pLastTargetVehicle = vehicle;
    if (vehicle)
        vehicle->RegisterReference(
            reinterpret_cast<CEntity**>(&pLastTargetVehicle));
}

// 0x4EF5AC. Function-local statics (TERAMATI from guard
// variables): lastGameClockHours initialised to the current
// clock hour on first call, message_displayed, and
// time_start_muscle_dec (uint8, wraps).
void CPlayerInfo::WorkOutEnergyFromHunger() {
    if (ext_CheatsActive[0x4C]) return;
    static uint8 lastGameClockHours = ext_ClockHours;
    static bool messageDisplayed = false;
    static uint8 timeStartMuscleDec = 0;
    if (Field<uint16>(CPad::GetPad(0), 0x110) != 0) return;
    if ((ext_NumMenusInUse | Field<uint8>(ext_TheCamera, 0x43) |
         ext_CutsceneRunning) != 0)
        return;
    if (CGameLogic::IsCoopGameGoingOn()) return;
    if (pRemoteVehicle) return;
    if (!pPed) return;
    if (Field<void*>(pPed, 0x150)) return; // m_pAttachToEntity
    uint8 hours = ext_ClockHours;
    if (hours != lastGameClockHours) {
        if (TimeLastEaten == 0) timeStartMuscleDec = 0;
        TimeLastEaten = static_cast<int16>(
            static_cast<uint16>(TimeLastEaten) + 1);
    }
    bool fatDecremented = false;
    if (TimeLastEaten >= 49 && hours != lastGameClockHours) {
        pPed->Say(0x151, 0, 1.0f, 0, 0, 0);
        CPad::GetPad(0)->StartShake(400, 110, 0);
        if (!messageDisplayed) {
            CHud::SetHelpMessage(
                "NOTEAT",
                reinterpret_cast<CText*>(ext_TheText)->Get("NOTEAT"),
                true, false, true, 0);
            messageDisplayed = true;
            goto updateHour;
        }
        if (CStats::GetStatValue(21) > 0.0f) {
            CStats::DecrementStat(21, 25.0f);
            CStats::DisplayScriptStatUpdateMessage(0, 21, 25.0f);
            if (timeStartMuscleDec == 0)
                timeStartMuscleDec =
                    static_cast<uint8>(TimeLastEaten + 0x18);
            fatDecremented = true;
        }
        if (CStats::GetStatValue(23) > 0.0f && timeStartMuscleDec != 0 &&
            TimeLastEaten > timeStartMuscleDec) {
            CStats::DecrementStat(23, 20.0f);
            CStats::DisplayScriptStatUpdateMessage(0, 23, 20.0f);
        } else if (!fatDecremented) {
            // Health at ped+0x6AC, double constant -1.6 (TERAMATI).
            float& health = Field<float>(pPed, 0x6AC);
            health = static_cast<float>(health + -1.6);
        }
    } else if (TimeLastEaten < 49) {
        messageDisplayed = false;
    }
updateHour:
    if (ext_ClockHours != lastGameClockHours)
        lastGameClockHours = ext_ClockHours;
}

// 0x4EF840. Streaming info state byte for model 0x173 must be
// 1 (loaded); weapon type 46 stored as current+stored weapon.
void CPlayerInfo::GivePlayerParachute() {
    if (m_nRequireParachuteTimer == 0) return;
    if (static_cast<uint8>(ext_InfoForModel[0x173 * 0x14 + 0x10]) != 1)
        return;
    pPed->GiveWeapon(static_cast<eWeaponType>(46), 1, true);
    Field<int32>(pPed, 0x8D0) = 46; // m_eStoredWeapon
}

// 0x4EF89C. Sector scan around a point 0.75 * ped matrix up
// vector ahead of the ped (TERAMATI offsets; the matrix is
// dereferenced for the up vector even when null — quirk).
// Quirk: the best-score threshold (1000) is never updated, so
// the last matching object wins, not the best one. The scan
// code is compared but never written to entities here.
CObject* CPlayerInfo::FindObjectToSteal(CPed* ped) {
    void* matrix = Field<void*>(ped, 0x18);
    float upX = Field<float>(matrix, 0x10);
    float upY = Field<float>(matrix, 0x14);
    float upZ = Field<float>(matrix, 0x18);
    CVector& pos = PosOf(ped);
    float targetX = pos.x + upX * 0.5f * 1.5f;
    float targetY = pos.y + upY * 0.5f * 1.5f;
    float targetZ = pos.z + upZ * 0.5f * 1.5f;
    auto sectorMax = [](float v) {
        int32 s = static_cast<int32>(std::floor((v + 1.5f) / 50.0f + 60.0f));
        return s < 119 ? s : 119;
    };
    auto sectorMin = [](float v) {
        int32 s = static_cast<int32>(std::floor((v - 1.5f) / 50.0f + 60.0f));
        return s > 0 ? s : 0;
    };
    int32 xMax = sectorMax(targetX);
    int32 yMax = sectorMax(targetY);
    int32 yMin = sectorMin(targetY);
    BumpScanCode();
    CObject* result = nullptr;
    if (yMin > yMax) return result;
    int32 xMin = sectorMin(targetX);
    if (xMin > xMax) return result;
    for (int32 y = yMin; y <= yMax; ++y) {
        for (int32 x = xMin; x <= xMax; ++x) {
            CPtrList& list =
                ext_RepeatSectors[(x & 15) | ((y & 15) << 4)].lists[2];
            for (CPtrNode* node = list.m_pHead; node;
                 node = node->m_pNext) {
                void* entity = node->m_pVoid;
                CVector& objPos = PosOf(entity);
                if ((Field<uint8>(entity, 0x1A5) & 0x20) == 0) continue;
                if (Field<uint16>(entity, 0x48) == ext_ScanCode)
                    continue;
                float dx = objPos.x - targetX;
                float dy = objPos.y - targetY;
                float dz = objPos.z - targetZ;
                float distSq = dx * dx + dy * dy + dz * dz;
                if (distSq >= 2.25f) continue;
                void* pedMatrix = Field<void*>(ped, 0x18);
                float dotRight = dx * Field<float>(pedMatrix, 0x0) +
                                 dy * Field<float>(pedMatrix, 0x4) +
                                 dz * Field<float>(pedMatrix, 0x8);
                float dotUp = dx * Field<float>(pedMatrix, 0x10) +
                              dy * Field<float>(pedMatrix, 0x14) +
                              dz * Field<float>(pedMatrix, 0x18);
                float score = std::fabs(dotRight) * 3.0f +
                              (dotUp < 0.0f ? 10.0f - dotUp : dotUp);
                if (score < 1000.0f)
                    result = static_cast<CObject*>(entity);
            }
        }
    }
    return result;
}

// 0x4EFB2C. Float args unused in the original (TERAMATI).
void CPlayerInfo::FindClosestCarSectorList(CPtrList& list, CPed* ped,
                                           float, float, float, float,
                                           float* bestScore,
                                           CVehicle** bestVehicle) {
    for (CPtrNode* node = list.m_pHead; node; node = node->m_pNext) {
        void* vehicle = node->m_pVoid;
        if (Field<uint16>(vehicle, 0x48) == ext_ScanCode) continue;
        if ((Field<uint8>(vehicle, 0x28) & 1) == 0) continue;
        uint8 typeByte = Field<uint8>(vehicle, 0x5A);
        if ((typeByte & 7) != 2) continue;
        if (static_cast<uint32>((typeByte >> 3) - 5) < 2) continue;
        Field<uint16>(vehicle, 0x48) = ext_ScanCode;
        if (!Field<void*>(vehicle, 0x18)) {
            reinterpret_cast<CPlaceable*>(vehicle)->AllocateMatrix();
            reinterpret_cast<const CSimpleTransform*>(
                static_cast<char*>(vehicle) + 0x8)
                ->UpdateMatrix(Field<CMatrix*>(vehicle, 0x18));
        }
        void* matrix = Field<void*>(vehicle, 0x18);
        if (Field<float>(matrix, 0x28) <= 0.3f &&
            (Field<uint8>(vehicle, 0x5A) & 7) == 2 &&
            Field<int32>(vehicle, 0x734) == 9)
            continue;
        reinterpret_cast<CEntity*>(vehicle)->GetBoundCentre();
        CVector& vehPos = PosOf(vehicle);
        // Virtual slot 0x1B0 returns a float (bound radius,
        // INFERENSI); bound top = pos.z - radius + 1.
        float boundTop =
            vehPos.z - VCall<float>(vehicle, 0x1B0) + 1.0f;
        CVector& pedPos = PosOf(ped);
        float dz = pedPos.z - boundTop;
        bool heightOk = false;
        if (Field<uint16>(vehicle, 0x32) == 0x241) {
            CVector doorPos;
            int32 doorIndex = 0;
            if (CCarEnterExit::GetNearestCarDoor(
                    *ped, *static_cast<CVehicle*>(vehicle), doorPos,
                    doorIndex)) {
                dz = std::fabs(pedPos.z - doorPos.z);
                if (dz < 1.0f) heightOk = true;
            }
        }
        if (!heightOk && std::fabs(dz) >= 2.0f) {
            if (Field<int32>(vehicle, 0x734) != 5) continue;
            if (!(boundTop < pedPos.z && boundTop > pedPos.z - 4.0f) &&
                Field<void*>(ped, 0x6F8) != vehicle)
                continue;
        }
        if ((Field<uint8>(vehicle, 0x56E) & 0x20) == 0) continue;
        float dx = pedPos.x - vehPos.x;
        float dy = pedPos.y - vehPos.y;
        float dist = std::sqrt(dx * dx + dy * dy);
        float scoreDist = dist;
        if (dist > 10.0f) {
            if (CPedGeometryAnalyser::LiesInsideBoundingBox(
                    *ped, pedPos, *static_cast<CEntity*>(vehicle)))
                scoreDist = 10.0f;
            else
                continue;
        }
        if (CCranes::IsThisCarBeingCarriedByAnyCrane(
                static_cast<CVehicle*>(vehicle)))
            continue;
        EvaluateCarPosition(static_cast<CEntity*>(vehicle), ped,
                            scoreDist, bestScore, bestVehicle);
    }
}

// 0x4F01D4.
bool CPlayerInfo::IsPlayerInRemoteMode() {
    if (pRemoteVehicle) return true;
    return bAfterRemoteVehicleExplosion;
}

// 0x4F01F4. Score = (10-dist) * (1 + |angleDiff| / -2pi)
// (TERAMATI constants; note the negative divisor).
void CPlayerInfo::EvaluateCarPosition(CEntity* entity, CPed* ped,
                                      float distance, float* bestScore,
                                      CVehicle** bestVehicle) {
    void* pedMatrix = Field<void*>(ped, 0x18);
    float angle1 = CGeneral::GetATanOfXY(Field<float>(pedMatrix, 0x10),
                                         Field<float>(pedMatrix, 0x14));
    CVector& entityPos = PosOf(entity);
    CVector& pedPos = PosOf(ped);
    float angle2 = CGeneral::GetATanOfXY(entityPos.x - pedPos.x,
                                         entityPos.y - pedPos.y);
    float diff = angle1 - angle2;
    while (diff > 3.1415927f) diff += -6.2831855f;
    while (diff < -3.1415927f) diff += 6.2831855f;
    float score = std::fabs(diff) / -6.2831855f * (10.0f - distance) +
                  (10.0f - distance);
    // batch47 disasm 0x4F02D8: fcmp score,best; b.lt ret
    // — pintu dicari bila score >= best (skor lebih
    // besar lebih baik), rev lama terbalik (batch46
    // playercam: orig score tetap 1000, rev jadi 0).
    if (score >= *bestScore) {
        CVector doorPos;
        int32 doorIndex = 0;
        if (CCarEnterExit::GetNearestCarDoor(
                *ped, *static_cast<CVehicle*>(entity), doorPos,
                doorIndex)) {
            *bestScore = score;
            *bestVehicle = static_cast<CVehicle*>(entity);
        }
    }
}

// 0x4F031C. Move speed at entity+0x68 (TERAMATI).
CVector CPlayerInfo::GetSpeed() {
    return Field<CVector>(PlayerEntity(pPed), 0x68);
}

// 0x4F0340.
CVector CPlayerInfo::GetPos() {
    return PosOf(PlayerEntity(pPed));
}

// 0x4F0770 / 0x4F0780 / 0x4F0790.
uint8 CPlayerInfo::IsRestartingAfterDeath() {
    return PlayerState == 1;
}
uint8 CPlayerInfo::IsRestartingAfterArrest() {
    return PlayerState == 2;
}
uint8 CPlayerInfo::IsRestartingAfterMissionFailed() {
    return PlayerState == 3;
}

// 0x4F07A0.
void CPlayerInfo::KillPlayer() {
    if (PlayerState != 0) return;
    PlayerState = 1;
    CDarkel::ResetOnPlayerDeath();
    CMessages::AddBigMessage(
        reinterpret_cast<CText*>(ext_TheText)->Get("DEAD"), 4000, 2);
    CStats::IncrementStat(0x87, 1.0f);
    CGangWars::EndGangWar(false);
}

// 0x4F07F8.
void CPlayerInfo::ArrestPlayer() {
    if (PlayerState != 0) return;
    PlayerState = 2;
    m_nBustedAudioStatus = 0;
    CDarkel::ResetOnPlayerDeath();
    CStats::IncrementStat(0x85, 1.0f);
    CGangWars::EndGangWar(false);
}

// 0x4F0834.
void CPlayerInfo::PlayerFailedCriticalMission() {
    if (PlayerState != 0) return;
    PlayerState = 3;
    ext_GameState = 3;
    ext_TimeOfLastEvent = ext_TimeMs;
    CDarkel::ResetOnPlayerDeath();
}

// 0x4F0870. Empty in the original (single ret).
void CPlayerInfo::CancelPlayerEnteringCars(CVehicle*) {}

// 0x4F0874. Wanted byte +0x1E bit 2, pad halfword +0x110
// bit 5, ped entity-flag bits, player-data flag bits 3/4
// (TERAMATI offsets; names INFERENSI).
void CPlayerInfo::MakePlayerSafe(bool safe, float radius) {
    CPad* pad = pPed->GetPadFromPlayer();
    void* wanted = PlayerPedData.m_Wanted;
    if (safe) {
        Field<uint8>(wanted, 0x1E) |= 4;
        CWorld::StopAllLawEnforcersInTheirTracks();
        Field<uint16>(pad, 0x110) |= 0x20;
        CPad::StopPadsShaking();
        for (uint32 bit : {0x400000u, 0x40000u, 0x80000u, 0x800000u,
                           0x100000u, 0x200000u})
            Field<uint32>(pPed, 0x64) |= bit;
        void* playerData = Field<void*>(pPed, 0x540);
        Field<uint16>(playerData, 0x48) &=
            static_cast<uint16>(~0x10);
        pPed->ClearAdrenaline();
        if (PlayerPedData.m_fSprintEnergy < 0.0f)
            PlayerPedData.m_fSprintEnergy = 0.0f;
        reinterpret_cast<CPedIntelligence*>(Field<void*>(pPed, 0x538))
            ->ClearTasks(true, false);
        reinterpret_cast<CFireManager*>(ext_FireManager)
            ->ExtinguishPoint(GetPos(), radius);
        CExplosion::RemoveAllExplosionsInArea(GetPos(), 4000.0f);
        CProjectileInfo::RemoveAllProjectiles();
        CWorld::SetAllCarsCanBeDamaged(false);
        CWorld::ExtinguishAllCarFiresInArea(GetPos(), radius);
        pPed->ClearWeaponTarget();
        void* focusData = Field<void*>(FocusPed(), 0x540);
        Field<uint16>(focusData, 0x48) &= static_cast<uint16>(~8);
    } else {
        Field<uint8>(wanted, 0x1E) &= static_cast<uint8>(~4);
        Field<uint16>(pad, 0x110) &= static_cast<uint16>(~0x20);
        for (uint32 bit : {0x400000u, 0x40000u, 0x80000u, 0x800000u,
                           0x100000u, 0x200000u})
            Field<uint32>(pPed, 0x64) &= ~bit;
        void* playerData = Field<void*>(pPed, 0x540);
        Field<uint16>(playerData, 0x48) |= 0x10;
        CWorld::SetAllCarsCanBeDamaged(true);
    }
}

// 0x4F0B50. Virtual slot 0x150 (blow-up, name BELUM TERBUKTI)
// called with the focus ped and 0.
void CPlayerInfo::BlowUpRCBuggy(bool blowUp) {
    if (!pRemoteVehicle) return;
    if (Field<uint8>(pRemoteVehicle, 0x29) & 8) return;
    CRemote::TakeRemoteControlledCarFromPlayer(blowUp);
    if (blowUp)
        VCall<void>(pRemoteVehicle, 0x150,
                    static_cast<void*>(FocusPed()), 0);
}

// 0x4F0BE8. strncpy with 0x20 (TERAMATI).
void CPlayerInfo::SetPlayerSkin(const char* name) {
    // strncpy(m_skinName, name, 0x20) spelled out (same bytes,
    // including NUL padding; avoids -Wstringop-truncation).
    std::size_t i = 0;
    for (; i < 0x20 && name[i] != '\0'; ++i) m_skinName[i] = name[i];
    for (; i < 0x20; ++i) m_skinName[i] = '\0';
    DeletePlayerSkin();
    m_pSkinTexture = CPlayerSkin::GetSkinTexture(m_skinName);
}

// 0x4F0C30.
void CPlayerInfo::LoadPlayerSkin() {
    DeletePlayerSkin();
    m_pSkinTexture = CPlayerSkin::GetSkinTexture(m_skinName);
}

// 0x4F0C68.
void CPlayerInfo::DeletePlayerSkin() {
    if (m_pSkinTexture) {
        RwTextureDestroy(m_pSkinTexture);
        m_pSkinTexture = nullptr;
    }
}

// 0x4F0C94. health = max(health, min(health+amount, MaxHealth))
// with fminnm/fmaxnm NaN semantics (std::fmin/fmax match).
void CPlayerInfo::AddHealth(int32 amount) {
    float& health = Field<float>(pPed, 0x6AC);
    float capped = std::fmin(health + static_cast<float>(amount),
                             static_cast<float>(MaxHealth));
    health = std::fmax(health, capped);
}

// CPlayerInfoSaveStructure (player.h:373, size 0x28, DWARF),
// inlined into Save/Load (Construct/Extract are separate
// ledger symbols of that class, not reimplemented here).
// Quirk: TimeLastEaten (int16) is saved as one byte and loaded
// zero-extended.
namespace {
struct PlayerInfoSave {
    int32 m_Score;                    // 0x00
    uint16 m_CarDensityForCurrentZone; // 0x04
    uint8 m_PlayerState;              // 0x06
    // 0x07 padding
    float m_RoadDensityAroundPlayer;  // 0x08
    int32 m_DisplayScore;             // 0x0C
    uint8 m_TimeLastEaten;            // 0x10
    // 0x11..0x13 padding
    int32 m_CollectablesPickedUp;     // 0x14
    int32 m_TotalNumCollectables;     // 0x18
    bool m_DoesNotGetTired;           // 0x1C
    bool m_FastReload;                // 0x1D
    bool m_FireProof;                 // 0x1E
    uint8 m_MaxHealth;                // 0x1F
    uint8 m_MaxArmour;                // 0x20
    bool m_bGetOutOfJailFree;         // 0x21
    bool m_bFreeHealthCare;           // 0x22
    bool m_bCanDoDriveBy;             // 0x23
    uint8 m_nBustedAudioStatus;       // 0x24
    // 0x25 padding
    uint16 m_nLastBustMessageNumber;  // 0x26
};
static_assert(sizeof(PlayerInfoSave) == 0x28, "save struct size");
} // namespace

// 0x580504. Original mallocs both buffers (TERAMATI).
// Triage r19: the padding byte at save+0x07 is written from
// the malloc'd buffer's previous contents in the original
// (orig=0x31 vs rev stack 0x00, save_w15_31_7), so the
// buffers are malloc'd here too instead of stack, matching
// the original allocation shape; field writes unchanged.
bool CPlayerInfo::Save() {
    int32* size = static_cast<int32*>(std::malloc(4));
    *size = 0x28;
    CGenericGameStorage::_SaveDataToWorkBuffer(size, 4);
    std::free(size);
    PlayerInfoSave* savePtr =
        static_cast<PlayerInfoSave*>(std::malloc(0x28));
    PlayerInfoSave& save = *savePtr;
    save.m_Score = Score;
    save.m_CarDensityForCurrentZone = CarDensityForCurrentZone;
    save.m_PlayerState = PlayerState;
    save.m_RoadDensityAroundPlayer = RoadDensityAroundPlayer;
    save.m_DisplayScore = DisplayScore;
    save.m_TimeLastEaten = static_cast<uint8>(TimeLastEaten);
    save.m_CollectablesPickedUp = CollectablesPickedUp;
    save.m_TotalNumCollectables = TotalNumCollectables;
    save.m_DoesNotGetTired = DoesNotGetTired;
    save.m_FastReload = FastReload;
    save.m_FireProof = FireProof;
    save.m_MaxHealth = MaxHealth;
    save.m_MaxArmour = MaxArmour;
    save.m_bGetOutOfJailFree = bGetOutOfJailFree;
    save.m_bFreeHealthCare = bFreeHealthCare;
    save.m_bCanDoDriveBy = bCanDoDriveBy;
    save.m_nBustedAudioStatus = m_nBustedAudioStatus;
    save.m_nLastBustMessageNumber = m_nLastBustMessageNumber;
    CGenericGameStorage::_SaveDataToWorkBuffer(savePtr, 0x28);
    std::free(savePtr);
    return true;
}

// 0x580650. The leading size word is read and ignored.
bool CPlayerInfo::Load() {
    int32 size = 0;
    CGenericGameStorage::_LoadDataFromWorkBuffer(&size, 4);
    PlayerInfoSave save;
    CGenericGameStorage::_LoadDataFromWorkBuffer(&save, 0x28);
    Score = save.m_Score;
    PlayerState = save.m_PlayerState;
    CarDensityForCurrentZone = save.m_CarDensityForCurrentZone;
    RoadDensityAroundPlayer = save.m_RoadDensityAroundPlayer;
    DisplayScore = save.m_DisplayScore;
    TimeLastEaten = save.m_TimeLastEaten;
    CollectablesPickedUp = save.m_CollectablesPickedUp;
    TotalNumCollectables = save.m_TotalNumCollectables;
    DoesNotGetTired = save.m_DoesNotGetTired;
    FastReload = save.m_FastReload;
    FireProof = save.m_FireProof;
    MaxHealth = save.m_MaxHealth;
    MaxArmour = save.m_MaxArmour;
    bGetOutOfJailFree = save.m_bGetOutOfJailFree;
    bFreeHealthCare = save.m_bFreeHealthCare;
    bCanDoDriveBy = save.m_bCanDoDriveBy;
    m_nBustedAudioStatus = save.m_nBustedAudioStatus;
    m_nLastBustMessageNumber = save.m_nLastBustMessageNumber;
    return true;
}

// 0x4ED8B0. Long function; block order and goto targets follow
// the disassembly. Raw offsets TERAMATI; field names for other
// classes INFERENSI from Ped.h/Vehicle.h where noted.
void CPlayerInfo::Process(int32 playerIndex) {
    CPad* pad = CPad::GetPad(playerIndex);
    void* ped = pPed;
    CVehicle* vehicle = nullptr;
    auto recordStunt = [](uint32 counter, float dist,
                              uint32& bestTime, float& bestDist,
                              uint16 statTime, uint16 statDist) {
        bestTime = counter;
        bestDist = dist;
        CStats::SetNewRecordStat(
            statTime, static_cast<float>(counter / 1000));
        CStats::SetNewRecordStat(statDist, dist);
    };

    // Taxi fare timer (models 0x1B6/0x1A4, driver at veh+0x5A0).
    if (bTaxiTimerScore && InVehicle(ped)) {
        vehicle = MyVehicle(ped);
        int16 model = Field<int16>(vehicle, 0x32);
        if ((model == 0x1B6 || model == 0x1A4) &&
            Field<void*>(vehicle, 0x5A0) == ped &&
            Field<uint8>(vehicle, 0x5E8) != 0) {
            uint32 elapsed = ext_TimeMs - TaxiTimer;
            if (elapsed >= 1000) {
                uint32 secs = (elapsed - 1000) / 1000;
                Score += static_cast<int32>(secs) + 1;
                TaxiTimer += secs * 1000 + 1000;
            }
            goto stuntCounters;
        }
    }
    TaxiTimer = ext_TimeMs;

stuntCounters:
    if (InVehicle(ped) && (vehicle = MyVehicle(ped)) != nullptr) {
        int32 vehicleType = Field<int32>(vehicle, 0x734);
        if (vehicleType == 9) { // bike wheelie/stoppie
            if (Field<float>(vehicle, 0x910) == 1.0f &&
                Field<float>(vehicle, 0x914) == 1.0f &&
                nBikeFrontWheelCounter == 0) {
                // Rear wheel down only: wheelie accumulating?
                if ((Field<float>(vehicle, 0x918) < 1.0f ||
                     Field<float>(vehicle, 0x91C) < 1.0f) &&
                    Field<float>(vehicle, 0x124) == 0.0f) {
                    uint32 dt = TimeStepMs();
                    nBikeRearWheelCounter += dt;
                    fBikeRearWheelDist += Field<float>(vehicle, 0x120);
                    float temp = static_cast<float>(nTempBufferCounter) +
                                 static_cast<float>(dt) * -0.2f;
                    nTempBufferCounter = static_cast<uint32>(
                        std::fmax(temp, 0.0f));
                    goto clearCarCounters;
                }
                // Wheelie ended.
                if (nBikeRearWheelCounter != 0 &&
                    nTempBufferCounter > 0x1F3 &&
                    (nBikeRearWheelCounter >> 3) >= 0x271)
                    recordStunt(nBikeRearWheelCounter,
                                fBikeRearWheelDist,
                                nBestBikeWheelieTimeMs,
                                fBestBikeWheelieDistM, 0x11, 0xA);
                else if (nBikeRearWheelCounter != 0 &&
                         nTempBufferCounter <= 0x1F3) {
                    nTempBufferCounter += TimeStepMs();
                    goto clearCarCounters;
                }
                nBikeRearWheelCounter = 0;
                fBikeRearWheelDist = 0.0f;
                goto clearTempAndCar;
            }
            if (nBikeRearWheelCounter != 0) {
                if ((nBikeRearWheelCounter >> 3) > 0x270)
                    recordStunt(nBikeRearWheelCounter,
                                fBikeRearWheelDist,
                                nBestBikeWheelieTimeMs,
                                fBestBikeWheelieDistM, 0x11, 0xA);
                nBikeRearWheelCounter = 0;
                fBikeRearWheelDist = 0.0f;
                goto clearTempAndCar;
            }
            // Stoppie accumulating?
            if (Field<float>(vehicle, 0x918) == 1.0f &&
                Field<float>(vehicle, 0x91C) == 1.0f &&
                (Field<float>(vehicle, 0x910) < 1.0f ||
                 Field<float>(vehicle, 0x914) < 1.0f) &&
                Field<float>(vehicle, 0x124) == 0.0f) {
                uint32 dt = TimeStepMs();
                nBikeFrontWheelCounter += dt;
                fBikeFrontWheelDist += Field<float>(vehicle, 0x120);
                float temp = static_cast<float>(nTempBufferCounter) +
                             static_cast<float>(dt) * -0.2f;
                nTempBufferCounter =
                    static_cast<uint32>(std::fmax(temp, 0.0f));
                goto clearCarCounters;
            }
            // Stoppie ended.
            if (nBikeFrontWheelCounter != 0 &&
                nTempBufferCounter > 0x1F3 &&
                nBikeFrontWheelCounter >= 0x7D0)
                recordStunt(nBikeFrontWheelCounter,
                            fBikeFrontWheelDist,
                            nBestBikeStoppieTimeMs,
                            fBestBikeStoppieDistM, 0x12, 0xB);
            else if (nBikeFrontWheelCounter != 0 &&
                     nTempBufferCounter <= 0x1F3) {
                nTempBufferCounter += TimeStepMs();
                goto clearCarCounters;
            }
            nBikeFrontWheelCounter = 0;
            fBikeFrontWheelDist = 0.0f;
        clearTempAndCar:
            nTempBufferCounter = 0;
        clearCarCounters:
            nCarTwoWheelCounter = 0;
            nCarLess3WheelCounter = 0;
            goto hunger;
        }
        if (vehicleType == 0) { // car two-wheel
            if (Field<uint8>(vehicle, 0xB94) > 2)
                nCarLess3WheelCounter = 0;
            else
                nCarLess3WheelCounter += TimeStepMs();
            float w0 = Field<float>(vehicle, 0xA00);
            float w1 = Field<float>(vehicle, 0xA04);
            float w2 = Field<float>(vehicle, 0xA08);
            float w3 = Field<float>(vehicle, 0xA0C);
            bool twoWheel;
            if (w2 == 1.0f && w3 == 1.0f)
                twoWheel = w0 < 1.0f || w1 < 1.0f;
            else if (w0 != 1.0f || w1 != 1.0f) {
                // All/other wheels: stunt ended outright.
                if (nCarTwoWheelCounter > 0x7CF)
                    recordStunt(nCarTwoWheelCounter, fCarTwoWheelDist,
                                nBestCarTwoWheelsTimeMs,
                                fBestCarTwoWheelsDistM, 0x13, 0xC);
                nCarTwoWheelCounter = 0;
                fCarTwoWheelDist = 0.0f;
                nTempBufferCounter = 0;
                goto clearBikeCounters;
            } else
                twoWheel = w2 < 1.0f && w3 < 1.0f;
            if (twoWheel && Field<float>(vehicle, 0x124) == 0.0f) {
                uint32 dt = TimeStepMs();
                nCarTwoWheelCounter += dt;
                fCarTwoWheelDist += Field<float>(vehicle, 0x120);
                float temp = static_cast<float>(nTempBufferCounter) +
                             static_cast<float>(dt) * -0.5f;
                nTempBufferCounter =
                    static_cast<uint32>(std::fmax(temp, 0.0f));
                goto clearBikeCounters;
            }
            if (nCarTwoWheelCounter != 0 &&
                nTempBufferCounter > 0x1F3 &&
                nCarTwoWheelCounter >= 0x7D0)
                recordStunt(nCarTwoWheelCounter, fCarTwoWheelDist,
                            nBestCarTwoWheelsTimeMs,
                            fBestCarTwoWheelsDistM, 0x13, 0xC);
            else if (nCarTwoWheelCounter != 0 &&
                     nTempBufferCounter <= 0x1F3) {
                nTempBufferCounter += TimeStepMs();
                goto clearBikeCounters;
            }
            nCarTwoWheelCounter = 0;
            fCarTwoWheelDist = 0.0f;
            nTempBufferCounter = 0;
        clearBikeCounters:
            nBikeRearWheelCounter = 0;
            nBikeFrontWheelCounter = 0;
            goto hunger;
        }
    }
    nCarTwoWheelCounter = 0;
    nCarLess3WheelCounter = 0;
    nBikeRearWheelCounter = 0;
    nBikeFrontWheelCounter = 0;
    nTempBufferCounter = 0;

hunger:
    WorkOutEnergyFromHunger();
    {
        int32 diff = Score - DisplayScore;
        if (diff != 0) {
            int32 ad = diff < 0 ? -diff : diff;
            int32 step = ad > 100000 ? 12345
                         : ad > 10000 ? 1234
                         : ad > 1000  ? 123
                         : ad > 50    ? 43
                                      : 1;
            DisplayScore += diff < 0 ? -step : step;
        }
    }
    Field<float>(ped, 0x6B0) =
        CStats::GetFatAndMuscleModifier(static_cast<eStatModAbilities>(9));
    MaxHealth = static_cast<uint8>(
        static_cast<int32>(Field<float>(ped, 0x6B0)));
    if (InVehicle(ped) && CStats::GetStatValue(0xDF) >= 400.0f) {
        StreamParachuteWeapon(true);
    } else if (m_bParachuteReferenced) {
        CGameLogic::IsCoopGameGoingOn(); // result ignored (quirk)
        if (m_bParachuteReferenced) {
            CStreaming::SetModelIsDeletable(0x173);
            m_bParachuteReferenced = false;
            m_nRequireParachuteTimer = 0;
        }
    }
    if ((ext_FrameCounter & 0xF) == 0) {
        void* entity = InVehicle(ped)
                           ? static_cast<void*>(MyVehicle(ped))
                           : ped;
        CVector& pos = PosOf(entity);
        RoadDensityAroundPlayer =
            reinterpret_cast<CPathFind*>(ext_ThePaths)
                ->CalcRoadDensity(pos.x, pos.y);
    }
    RoadDensityAroundPlayer = std::fmin(
        std::fmax((RoadDensityAroundPlayer - 1.0f) * 0.6f + 1.0f, 0.5f),
        1.45f);

    {
        bool passenger = false;
        if (InVehicle(ped) && MyVehicle(ped)) {
            passenger = MyVehicle(ped)->IsPassenger(
                static_cast<CPed*>(ped));
        }
        bool targeting = reinterpret_cast<CCamera*>(ext_TheCamera)
                             ->IsTargetingActive(
                                 static_cast<CPlayerPed*>(ped));
        if (!passenger && !targeting) {
            uint64 flags = Field<uint64>(ped, 0x58C);
            if ((flags & 0x204000000ULL) == 0x4000000ULL) {
                m_bTryingToExitCar = 0;
                if (InVehicle(ped) && !pRemoteVehicle)
                    goto exitVehicle;
                goto stealObject;
            }
        }
    }
    m_bTryingToExitCar = 0;
    goto remoteExplosion;

exitVehicle:
    {
        CVehicle* myVehicle = MyVehicle(ped);
        if (!pad->ExitVehicleJustDown(true, myVehicle, false,
                                      PosOf(myVehicle))) {
            if (m_bTryingToExitCar && pad->GetExitVehicle() &&
                InVehicle(ped))
                goto doExitVehicle;
            goto stealObject;
        }
    }
doExitVehicle:
    {
        CVehicle* myVehicle = MyVehicle(ped);
        void* attached = Field<void*>(myVehicle, 0x5F0);
        if (attached &&
            CBridge::ThisIsABridgeObjectMovingUp(
                static_cast<uint32>(Field<int16>(attached, 0x32))))
            goto remoteExplosion;
        if (static_cast<uint32>(
                (Field<uint8>(myVehicle, 0x5A) >> 3) - 5) < 2)
            goto remoteExplosion;
        if (Field<int32>(myVehicle, 0x684) == 4)
            goto remoteExplosion;
        void* intelligence = Field<void*>(ped, 0x538);
        CTask* active = reinterpret_cast<CTaskManager*>(
                            static_cast<char*>(intelligence) + 8)
                            ->GetActiveTask();
        if (active &&
            !VCall<bool>(active, 0x38, ped, 1,
                         static_cast<void*>(nullptr))) {
            m_bTryingToExitCar = 1;
            goto remoteExplosion;
        }
        if (Field<int32>(myVehicle, 0x734) == 5) { // boat
            auto* task = ::new (CTask::operator new(0x50))
                CTaskComplexLeaveCar(myVehicle, 0, 0, true, false);
            reinterpret_cast<CTaskManager*>(
                static_cast<char*>(intelligence) + 8)
                ->SetTask(task, 3, false);
            Field<uint64>(ped, 0x584) |= 0x8000000000ULL;
            goto remoteExplosion;
        }
        // Virtual slots 0x1D0/0x1D8 gate leaving (names BELUM
        // TERBUKTI).
        if (!VCall<bool>(myVehicle, 0x1D0, 0) &&
            !VCall<bool>(myVehicle, 0x1D8)) {
            if (Field<uint8>(myVehicle, 0x5A) <= 7)
                m_bTryingToExitCar = 1;
            goto remoteExplosion;
        }
        auto* task = ::new (CTask::operator new(0x50))
            CTaskComplexLeaveCar(myVehicle, 0, 0, true, false);
        reinterpret_cast<CTaskManager*>(
            static_cast<char*>(intelligence) + 8)
            ->SetTask(task, 3, false);
        m_bTryingToExitCar = 1;
        GivePlayerParachute();
        void* playerData = Field<void*>(ped, 0x540);
        Field<uint16>(playerData, 0x48) &= static_cast<uint16>(~8);
        goto remoteExplosion;
    }

stealObject:
    if (Field<void*>(ped, 0x150)) goto remoteExplosion;
    {
        CObject* object = FindObjectToSteal(static_cast<CPed*>(ped));
        void* intelligence = Field<void*>(ped, 0x538);
        CTask* simplest = reinterpret_cast<CTaskManager*>(
                              static_cast<char*>(intelligence) + 8)
                              ->GetSimplestActiveTask();
        CTask* hold = reinterpret_cast<CPedIntelligence*>(intelligence)
                          ->GetTaskHold(false);
        int32 putDown = ext_PutDownTimer -
                        static_cast<int32>(TimeStepMs());
        ext_PutDownTimer = putDown > 0 ? putDown : 0;
        if (VCall<int32>(simplest, 0x28) == 0xFE)
            goto remoteExplosion;
        if (reinterpret_cast<CPedIntelligence*>(intelligence)
                ->GetTaskFighting())
            goto remoteExplosion;
        if (hold && Field<void*>(hold, 0x10)) goto remoteExplosion;
        if (!object) goto enterCarSearch;
        CTask* active = reinterpret_cast<CTaskManager*>(
                            static_cast<char*>(intelligence) + 8)
                            ->GetActiveTask();
        if (active) {
            if (VCall<int32>(active, 0x28) == 0x136)
                goto remoteExplosion;
            if (!VCall<bool>(active, 0x38, ped, 1,
                             static_cast<void*>(nullptr)))
                goto remoteExplosion;
        }
        if (ext_PutDownTimer != 0) goto remoteExplosion;
        auto* task = ::new (CTask::operator new(0x48))
            CTaskComplexGoPickUpEntity(
                reinterpret_cast<CEntity*>(object),
                static_cast<AssocGroupId>(0x51));
        alignas(8) char eventStorage[0x40];
        auto* event = new (eventStorage)
            CEventScriptCommand(3, task, false);
        void* focusIntelligence = Field<void*>(FocusPed(), 0x538);
        reinterpret_cast<CEventGroup*>(
            static_cast<char*>(focusIntelligence) + 0xC8)
            ->Add(*event, false);
        bGetOject = true;
        event->~CEventScriptCommand();
        goto remoteExplosion;
    }

enterCarSearch:
    {
        float bestScore = 0.0f;
        CVehicle* bestVehicle = nullptr;
        CVector& pos = PosOf(ped);
        auto sectorRange = [](float v, int32& lo, int32& hi) {
            lo = static_cast<int32>(
                std::floor((v - 10.0f) / 50.0f + 60.0f));
            hi = static_cast<int32>(
                std::floor((v + 10.0f) / 50.0f + 60.0f));
        };
        int32 yMin, yMax, xMin, xMax;
        sectorRange(pos.y, yMin, yMax);
        BumpScanCode();
        if (yMin <= yMax) {
            sectorRange(pos.x, xMin, xMax);
            for (int32 y = yMin; y <= yMax; ++y)
                for (int32 x = xMin; x <= xMax; ++x)
                    FindClosestCarSectorList(
                        ext_RepeatSectors[(x & 15) | ((y & 15) << 4)]
                            .lists[0],
                        static_cast<CPed*>(ped), 0.0f, 0.0f, 0.0f,
                        0.0f, &bestScore, &bestVehicle);
        }
        void* intelligence = Field<void*>(ped, 0x538);
        CTask* jetPack =
            reinterpret_cast<CPedIntelligence*>(intelligence)
                ->GetTaskJetPack();
        if (jetPack) {
            void* widget = ext_Widgets[0];
            if (widget)
                reinterpret_cast<CWidgetButtonEnterCar*>(widget)
                    ->SetEnterCarVehicleType(-1, 0, false, CVector(),
                                             0x172);
            if (CTouchInterface::IsReleased(
                    static_cast<CTouchInterface::WidgetIDs>(0), nullptr,
                    1)) {
                CTask* task =
                    reinterpret_cast<CPedIntelligence*>(intelligence)
                        ->GetTaskJetPack();
                reinterpret_cast<CTaskSimpleJetPack*>(task)
                    ->DropJetPack(static_cast<CPed*>(ped));
            }
        }
        CVehicle* target = bestVehicle;
        if (!target) goto remoteExplosion;
        if (Field<int32>(target, 0x738) == 0xB &&
            Field<void*>(target, 0x638))
            target = Field<CVehicle*>(target, 0x638);
        if (!target->CanBeDriven()) goto remoteExplosion;
        auto enterAsDriver = [&]() {
            auto* task = ::new (CTask::operator new(0x70))
                CTaskComplexEnterCarAsDriver(target);
            reinterpret_cast<CTaskManager*>(
                static_cast<char*>(intelligence) + 8)
                ->SetTask(task, 3, false);
        };
        if (Field<int32>(target, 0x734) == 5) { // boat
            if (Field<void*>(target, 0x5A0)) goto remoteExplosion;
            CTask* active = reinterpret_cast<CTaskManager*>(
                                static_cast<char*>(intelligence) + 8)
                                ->GetActiveTask();
            if (active &&
                !VCall<bool>(active, 0x38, ped, 1,
                             static_cast<void*>(nullptr)))
                goto remoteExplosion;
            bool flagBit8 =
                (Field<uint64>(ped, 0x584) & 0x100) != 0;
            if (!pad->ExitVehicleJustDown(!flagBit8, target, true,
                                          PosOf(target)))
                goto remoteExplosion;
            enterAsDriver();
            goto remoteExplosion;
        }
        {
            CTask* active = reinterpret_cast<CTaskManager*>(
                                static_cast<char*>(intelligence) + 8)
                                ->GetActiveTask();
            // Swimming next to certain boat models: swim to door.
            if (active && VCall<int32>(active, 0x28) == 0x10C &&
                reinterpret_cast<CPedIntelligence*>(intelligence)
                    ->GetTaskSwim()) {
                int16 model = Field<int16>(target, 0x32);
                int32 rel = model - 0x1A1;
                bool modelOk = model == 0x21B;
                if (rel >= 0 && rel <= 0x2B) {
                    uint64 bits = 0x800400000001ULL;
                    if ((bits >> rel) & 1) modelOk = true;
                }
                if (modelOk &&
                    CPad::GetPad(0)->ExitVehicleJustDown(
                        true, target, true, PosOf(target))) {
                    CVector doorPos;
                    int32 doorIndex = 0;
                    if (CCarEnterExit::GetNearestCarDoor(
                            *static_cast<CPed*>(ped), *target, doorPos,
                            doorIndex)) {
                        CTask* swim =
                            reinterpret_cast<CPedIntelligence*>(
                                intelligence)
                                ->GetTaskSwim();
                        Field<float>(swim, 0x24) = doorPos.z;
                        Field<int32>(swim, 0x6C) = 5000;
                        Field<float>(swim, 0x1C) = doorPos.x;
                        Field<float>(swim, 0x20) = doorPos.y;
                        active = nullptr;
                    }
                }
            }
            int8 slot = Field<int8>(ped, 0x8DC);
            int32 weaponType = Field<int32>(
                static_cast<char*>(ped) + slot * 32, 0x730);
            bool secondary25 =
                weaponType == 0x25 &&
                reinterpret_cast<CTaskManager*>(
                    static_cast<char*>(intelligence) + 8)
                        ->GetTaskSecondary(0) != nullptr;
            weaponType = Field<int32>(
                static_cast<char*>(ped) + slot * 32, 0x730);
            bool secondary26 =
                weaponType == 0x26 &&
                reinterpret_cast<CTaskManager*>(
                    static_cast<char*>(intelligence) + 8)
                        ->GetTaskSecondary(0) != nullptr;
            bool hasJetPack =
                reinterpret_cast<CPedIntelligence*>(intelligence)
                    ->GetTaskJetPack() != nullptr;
            if (active) {
                if (Field<uint8>(ext_TheCamera, 0x43))
                    goto remoteExplosion;
                if (ext_CutsceneRunning || hasJetPack || secondary25 ||
                    secondary26)
                    goto remoteExplosion;
                int32 type = VCall<int32>(active, 0x28);
                if (type == 0x3FE || type == 0x517 || type == 0x1F8 ||
                    type == 0x191)
                    goto remoteExplosion;
                if (!VCall<bool>(active, 0x38, ped, 1,
                                 static_cast<void*>(nullptr)))
                    goto remoteExplosion;
            }
            if (ext_Players[1].pPed &&
                !ext_bPlayersCanBeInSeparateCars) {
                int32 otherIndex = (playerIndex + 1) % 2;
                CPlayerInfo& other = ext_Players[otherIndex];
                void* otherIntelligence =
                    Field<void*>(other.pPed, 0x538);
                CTask* taskA = Field<CTask*>(otherIntelligence, 0x20);
                CTask* taskB = Field<CTask*>(otherIntelligence, 0x28);
                int32 typeB = taskB ? VCall<int32>(taskB, 0x28) : 0;
                int32 typeA = taskA ? VCall<int32>(taskA, 0x28) : 0;
                void* entityA = nullptr;
                void* entityB = nullptr;
                if (typeA == 0x2BD || typeA == 0x2BE ||
                    typeA == 0x2BF || typeA == 0x2CB)
                    entityA = Field<void*>(taskA, 0x18);
                bool shared = typeA == 0x2C5 || typeB == 0x2C5 ||
                              typeB == 1 || typeA == 1;
                if (shared) {
                    CVehicle* otherVehicle = MyVehicle(other.pPed);
                    if (Field<void*>(otherVehicle, 0x5A0) ==
                        other.pPed) {
                        entityA = otherVehicle;
                        entityB = nullptr;
                    } else {
                        entityB = otherVehicle;
                    }
                }
                if (typeA == 0x2BC)
                    entityB = Field<void*>(taskA, 0x18);
                if (entityA == target) {
                    if (!pad->ExitVehicleJustDown(true, nullptr, true,
                                                  PosOf(target)))
                        goto remoteExplosion;
                    auto* task = ::new (CTask::operator new(0x70))
                        CTaskComplexEnterCarAsPassenger(target, 0,
                                                        false);
                    reinterpret_cast<CTaskManager*>(
                        static_cast<char*>(intelligence) + 8)
                        ->SetTask(task, 3, false);
                    goto remoteExplosion;
                }
                if (entityB != target && (entityA || entityB))
                    goto remoteExplosion;
                if (!pad->ExitVehicleJustDown(true, nullptr, true,
                                              PosOf(target)))
                    goto remoteExplosion;
                enterAsDriver();
                goto remoteExplosion;
            }
            bool alive;
            alive = InVehicle(ped)
                             ? false
                             : static_cast<CPed*>(ped)->IsAlive();
            if (!pad->ExitVehicleJustDown(alive, target, true,
                                          PosOf(target)))
                goto remoteExplosion;
            enterAsDriver();
            goto remoteExplosion;
        }
    }

remoteExplosion:
    if (bAfterRemoteVehicleExplosion) {
        uint32 elapsedPrev =
            ext_PrevTimeMs - TimeOfRemoteVehicleExplosion;
        uint32 elapsed = ext_TimeMs - TimeOfRemoteVehicleExplosion;
        if (elapsedPrev <= 0x3E7 && elapsed >= 1000 &&
            PlayerState == 0 && bFadeAfterRemoteVehicleExplosion) {
            auto* camera = reinterpret_cast<CCamera*>(ext_TheCamera);
            camera->SetFadeColour(0, 0, 0);
            camera->Fade(1.0f, 0);
        }
        if (elapsed >= 0x7D1) {
            if (PlayerState == 0 &&
                bFadeAfterRemoteVehicleExplosion) {
                auto* camera =
                    reinterpret_cast<CCamera*>(ext_TheCamera);
                camera->RestoreWithJumpCut();
                camera->SetFadeColour(0, 0, 0);
                camera->Fade(1.0f, 1);
                camera->Process();
                CTimer::Stop();
                CRenderer::RequestObjectsInFrustum(nullptr, 0);
                CStreaming::LoadAllRequestedModels(false);
                CTimer::Update();
            }
            bAfterRemoteVehicleExplosion = false;
            CPlayerInfo& focus = ext_Players[ext_PlayerInFocus];
            if (focus.pRemoteVehicle)
                Field<uint64>(focus.pRemoteVehicle, 0x28) |= 0x800;
            focus.pRemoteVehicle = nullptr;
            void* focusPed = focus.pPed;
            if (focusPed && InVehicle(focusPed) &&
                MyVehicle(focusPed))
                Field<uint8>(MyVehicle(focusPed), 0x5A) &= 7;
        }
    }

    // Upside-down timer, every 32 frames.
    if ((ext_FrameCounter & 0x1F) == 0) {
        CPlayerInfo& focus = ext_Players[ext_PlayerInFocus];
        void* focusPed = focus.pPed;
        bool counted = false;
        if (focusPed && InVehicle(focusPed) && MyVehicle(focusPed) &&
            InVehicle(ped)) {
            CVehicle* focusVehicle = MyVehicle(focusPed);
            void* matrix = Field<void*>(focusVehicle, 0x18);
            float upZ = Field<float>(matrix, 0x28);
            if (upZ < 0.0f) {
                CVector& speed = Field<CVector>(focusVehicle, 0x68);
                float speedMag = std::sqrt(speed.x * speed.x +
                                           speed.y * speed.y +
                                           speed.z * speed.z);
                int32 type = Field<int32>(focusVehicle, 0x734);
                if (speedMag < 0.05f && (type == 5 || type == 0) &&
                    (Field<uint8>(focusVehicle, 0x65) & 1) == 0) {
                    TimesUpsideDownInARow += upZ < -0.5f ? 3 : 2;
                    counted = true;
                    if (TimesUpsideDownInARow >= 7) {
                        if (Field<uint8>(focusVehicle, 0x56A) & 0x20) {
                            float& value =
                                Field<float>(focusVehicle, 0x634);
                            value = std::fmin(value, 249.0f);
                        }
                        if (type == 0) {
                            reinterpret_cast<CDamageManager*>(
                                static_cast<char*>(
                                    static_cast<void*>(
                                        focusVehicle)) +
                                0x758)
                                ->SetEngineStatus(0xE1);
                            Field<uint64>(focusVehicle, 0xB58) = 0;
                        }
                    }
                }
            }
        }
        if (!counted) TimesUpsideDownInARow = 0;
    }

    // Driving/flying/swimming stats + chase value.
    {
        CPlayerInfo& focus = ext_Players[ext_PlayerInFocus];
        void* focusPed = focus.pPed;
        if (focusPed && InVehicle(focusPed) && MyVehicle(focusPed)) {
            CVehicle* focusVehicle = MyVehicle(focusPed);
            if (Field<uint16>(focusVehicle, 0x32) == 0x1C9) {
                CStats::IncrementStat(
                    7, Field<float>(focusVehicle, 0x120));
                goto chaseValue;
            }
            if (Field<int32>(focusVehicle, 0x734) == 0xA) {
                CStats::IncrementStat(
                    0x1B, Field<float>(focusVehicle, 0x120));
                goto chaseValue;
            }
            auto appearanceStat = [&focus](int32 appearance,
                                           uint16 stat) {
                void* ped2 = focus.pPed;
                CVehicle* vehicle =
                    (ped2 && InVehicle(ped2)) ? MyVehicle(ped2)
                                              : nullptr;
                if (vehicle->GetVehicleAppearance() == appearance)
                    CStats::IncrementStat(
                        stat, Field<float>(MyVehicle(ped2), 0x120));
            };
            appearanceStat(3, 8);
            appearanceStat(5, 9);
            appearanceStat(1, 4);
            appearanceStat(2, 5);
            appearanceStat(4, 6);
            {
                CVehicle* vehicle =
                    (focusPed && InVehicle(focusPed))
                        ? MyVehicle(focusPed)
                        : nullptr;
                int32 appearance = vehicle->GetVehicleAppearance();
                if (appearance == 5 || appearance == 3) {
                    CVector& speed =
                        Field<CVector>(MyVehicle(focusPed), 0x68);
                    float speedMag = std::sqrt(speed.x * speed.x +
                                               speed.y * speed.y +
                                               speed.z * speed.z);
                    if (speedMag > 0.2f)
                        CStats::IncrementStat(0xA9,
                                              ext_TimeStep * 16.0f);
                }
            }
            if (focusPed && InVehicle(focusPed) &&
                MyVehicle(focusPed) &&
                Field<int32>(MyVehicle(focusPed), 0x734) == 6)
                goto chaseValue;
            {
                CVehicle* vehicle = MyVehicle(focusPed);
                CVector& speed = Field<CVector>(vehicle, 0x68);
                float speedSq = speed.x * speed.x + speed.y * speed.y +
                                speed.z * speed.z;
                if (speedSq <= 0.0f) goto chaseValue;
                bool flagBit8 =
                    (Field<uint64>(focusPed, 0x584) & 0x100) != 0;
                CVehicle* appearanceVehicle =
                    flagBit8 ? vehicle : nullptr;
                int32 appearance =
                    appearanceVehicle->GetVehicleAppearance();
                CVehicle* statVehicle =
                    (focusPed && InVehicle(focusPed))
                        ? MyVehicle(focusPed)
                        : nullptr;
                switch (appearance) {
                case 2:
                    if (Field<int32>(vehicle, 0x738) == 0xA)
                        goto chaseValue;
                    CStats::UpdateStatsWhenOnMotorBike(
                        reinterpret_cast<CBike*>(statVehicle));
                    break;
                case 3:
                case 5:
                    CStats::UpdateStatsWhenFlying(statVehicle);
                    break;
                case 4:
                    break;
                default:
                    CStats::UpdateStatsWhenDriving(statVehicle);
                    break;
                }
            }
            goto chaseValue;
        }
        void* statPed = FocusPed();
        if (Field<float>(statPed, 0x120) > 0.0f) {
            void* intelligence = Field<void*>(ped, 0x538);
            if (reinterpret_cast<CPedIntelligence*>(intelligence)
                    ->GetTaskSwim()) {
                if ((CPad::GetPad(0)->GetPedWalkLeftRight() & 0xFFFF) !=
                        0 ||
                    static_cast<CPlayerPed*>(statPed)
                            ->ControlButtonSprint(
                                static_cast<eSprintType>(2)) >= 1.0f) {
                    CStats::IncrementStat(
                        0x1A, Field<float>(FocusPed(), 0x120));
                } else if (Field<float>(
                               Field<void*>(statPed, 0x540), 0x20) <=
                           0.5f) {
                    CStats::IncrementStat(
                        0x1A, Field<float>(FocusPed(), 0x120));
                }
            } else if (reinterpret_cast<CPedIntelligence*>(intelligence)
                           ->GetTaskJetPack()) {
                CStats::IncrementStat(0xAD, ext_TimeStep * 16.0f);
            } else {
                CStats::IncrementStat(
                    3, Field<float>(statPed, 0x120));
            }
        }
    }

chaseValue:
    {
        void* wanted = PlayerPedData.m_Wanted;
        int32 wantedLevel = Field<int32>(wanted, 0x2C);
        if (wantedLevel == 0 || CTheScripts::IsPlayerOnAMission()) {
            CurrentChaseValue = 0.0f;
        } else {
            static CVector oldCoors;
            static bool playerHasMoved = false;
            static bool playerNearCarNodes = false;
            if (ext_TimeMs / 1000 != ext_PrevTimeMs / 1000) {
                void* focusPed = ext_Players[ext_PlayerInFocus].pPed;
                CVector pos(0.0f, 0.0f, 0.0f);
                if (focusPed) pos = PosOf(PlayerEntity(focusPed));
                float dx = oldCoors.x - pos.x;
                float dy = oldCoors.y - pos.y;
                float dz = oldCoors.z - pos.z;
                playerHasMoved =
                    std::sqrt(dx * dx + dy * dy + dz * dz) >= 10.0f;
                oldCoors = pos;
                int32 node =
                    reinterpret_cast<CPathFind*>(ext_ThePaths)
                        ->FindNodeClosestToCoors(pos, 0, 60.0f, false,
                                                 false, false, false,
                                                 false);
                playerNearCarNodes = (node & ~0xFFFF) != 0;
            }
            static const float chaseTargets[6] = {31.0f,  62.0f,
                                                  125.0f, 250.0f,
                                                  500.0f, 1000.0f};
            float target = (wantedLevel >= 1 && wantedLevel <= 6)
                               ? chaseTargets[wantedLevel - 1]
                               : 0.0f;
            float delta = (target - CurrentChaseValue) *
                          (ext_TimeStep / 10000.0f);
            if (delta < 0.0f) {
                CurrentChaseValue += delta;
            } else if (playerHasMoved && playerNearCarNodes &&
                       !CCullZones::NoPolice() && ext_CurrArea == 0 &&
                       !CCullZones::PoliceAbandonCars()) {
                CurrentChaseValue += delta;
            }
        }
    }
    CrossHair.Update(playerIndex, pad);
    if (Score > 999999999) Score = 999999999;
    if (DisplayScore > 999999999) DisplayScore = 999999999;
}
