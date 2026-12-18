#include "GameLogic.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>

#include "../Weapons/Weapon.h"  // CWeapon (SavedWeaponSlots stride)

// CGameLogic — reimplemented from the arm64 disassembly of the
// locked target build (SHA-256 12527bfd...), 0x3CCF54..0x3CFB38
// plus Save/Load at 0x57EFFC..0x57F1F8. Status: reversed, NOT yet
// verified on device. Claims are TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI. Quirks are kept as-is and noted.
//
// External classes are declared minimally below with their
// original mangled names (same practice as GangWars.cpp); raw
// offsets are TERAMATI from the disassembly / DWARF layouts in
// the already-reversed headers (Ped.h, Entity.h, World.h,
// Camera.h, Wanted.h, Vehicle.h, Pad.h). Including this TU next
// to the real headers for those classes will need dedupe by the
// coordinator. Data globals are reached through asm-labelled
// aliases with the original mangled names.

enum eWeaponType : int32;  // full enum in Weapons/Weapon.h

class CEntity {
public:
    void RegisterReference(CEntity** ref);
    void CleanUpOldReference(CEntity** ref);
    bool GetIsOnScreen();
};
struct RwV3d {
    float x, y, z;
};
class CPed : public CEntity {
public:
    void ClearWeapons();
    void GiveWeapon(eWeaponType weapon, uint32 ammo, bool arg);
    void RestartNonPartialAnims();
    void RestoreHeadingRate();
    void Say(uint16 sound, uint32 arg, float volume, uint8 a, uint8 b,
             uint8 c);
    void GetTransformedBonePosition(RwV3d& pos, uint32 bone, bool arg);
};
class CPlayerPed : public CPed {
public:
    void ClearAdrenaline();
    void ResetSprintEnergy();
    void ClearWeaponTarget();
    void SetInitialState(bool groupCreated);
    void SetWantedLevel(int32 level);
    void PickWeaponAllowedFor2Player();
    class CPlayerInfo* GetPlayerInfoForThisPlayerPed();
};
class CVehicle : public CEntity {
public:
    void RemovePassenger(CPed* ped);
};
class CBike : public CVehicle {
public:
    void PlaceOnRoadProperly();
};
class CAutomobile : public CVehicle {
public:
    void PlaceOnRoadProperly();
};
class CMatrix {
public:
    void SetRotateZOnly(float angle);
};
class CWanted {
public:
    void Reset();
};
CPlayerPed* FindPlayerPed(int32 player);
CVector FindPlayerCoors(int32 player);
CVehicle* FindPlayerVehicle(int32 player, bool arg);
CWanted* FindPlayerWanted(int32 player);

class CPlayerInfo {
public:
    CVector GetPos();
    void KillPlayer();
    void ArrestPlayer();
    void MakePlayerSafe(bool arg, float time);
};
class CWorld {
public:
    static void ClearExcitingStuffFromArea(const CVector& pos, float radius,
                                           uint8 arg);
    static void Remove(CEntity* entity);
    static void Add(CEntity* entity);
    static bool GetIsLineOfSightClear(const CVector& start,
                                      const CVector& end, bool buildings,
                                      bool vehicles, bool peds, bool objects,
                                      bool dummies, bool seeThrough,
                                      bool shootThrough);
    static float FindGroundZForCoord(float x, float y);
};
extern char ext_Players[] asm("_ZN6CWorld7PlayersE");  // 0xBDC738, stride 0x1D8
extern uint8 ext_PlayerInFocus asm("_ZN6CWorld13PlayerInFocusE");  // 0xBDCAE8

class CCamera {
public:
    // Padded to the canonical size (Core/Camera.h VALIDATE_SIZE
    // 0xDB0, TERAMATI); extern-only here, defined in
    // Camera.cpp (batch18 stub consistency).
    char m_pad0[0xDB0];
    void SetFadeColour(uint8 r, uint8 g, uint8 b);
    void Fade(float duration, int16 direction);
    void SetMotionBlur(int32 a, int32 b, int32 c, int32 d, int32 e);
    void SetCameraDirectlyBehindForFollowPed_CamOnAString();
    void RestoreWithJumpCut();
    CVector GetGameCamPosition();
};
VALIDATE_SIZE(CCamera, 0xDB0);
extern char ext_TheCamera[] asm("TheCamera");  // 0xBBA8D0
class CPad {
public:
    static CPad* GetPad(int32 pad);
    void StopShaking(int16 duration);
};
class CMessages {
public:
    static void ClearMessages(uint8 arg);
    static void AddBigMessage(uint16* text, uint32 time, uint16 style);
};
class CCarCtrl {
public:
    static void ClearInterestingVehicleList();
};
extern uint8 ext_CountDownToCarsAtStart
    asm("_ZN8CCarCtrl22CountDownToCarsAtStartE");  // 0x97684C
class CReferences {
public:
    static void RemoveReferencesToPlayer();
};
extern uint8 ext_CountDownToPedsAtStart
    asm("_ZN11CPopulation24m_CountDownToPedsAtStartE");  // 0xC90AB0
extern bool ext_bInPoliceStation
    asm("_ZN11CPopulation16bInPoliceStationE");  // 0xC90ADD
extern bool ext_bIsHospital asm("_ZN11CPopulation13m_bIsHospitalE");  // 0xC90AB1
class CClock {
public:
    static void SetGameClock(uint8 hours, uint8 minutes, uint8 day);
};
extern uint8 ext_GameClockHours asm("_ZN6CClock18ms_nGameClockHoursE");
extern uint8 ext_GameClockMinutes asm("_ZN6CClock20ms_nGameClockMinutesE");
extern uint8 ext_CurrentDay asm("_ZN6CClock10CurrentDayE");
class CStats {
public:
    static void IncrementStat(uint16 stat, float value);
    static void SetStatValue(uint16 stat, float value);
    static float GetStatValue(uint16 stat);
    static void UpdateStatsOnRespawn();
    static void UpdateRespectStat(uint8 arg);
    static void UpdateSexAppealStat();
};
class CPickups {
public:
    static void PassTime(uint32 time);
};
class CTimer {
public:
    static void Stop();
    static void Update();
    static void Suspend();
    static void Resume();
};
extern uint32 ext_TimeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");  // 0xBDC558
extern uint32 ext_PreviousTimeInMilliseconds
    asm("_ZN6CTimer30m_snPreviousTimeInMillisecondsE");  // 0xBDC564
extern uint32 ext_FrameCounter asm("_ZN6CTimer14m_FrameCounterE");  // 0xBDC590
class CStreaming {
public:
    static void LoadSceneCollision(const CVector& pos);
    static void LoadScene(const CVector& pos);
    static void FlushRequestList();
    static void DeleteRwObjectsAfterDeath(const CVector& pos);
    static void RemoveUnusedModelsInLoadedList();
    static void StreamZoneModels(const CVector& pos);
    static void RemoveBuildingsNotInArea(int32 area);
};
extern char ext_InfoForModel[]
    asm("_ZN10CStreaming16ms_aInfoForModelE");  // stride 0x14, state +0x10
class CTimeCycle {
public:
    static float FindFarClipForCoors(CVector pos);
    static void StopExtraColour(bool arg);
};
class CRenderer {
public:
    static void RequestObjectsInDirection(const CVector& pos, float angle,
                                          int32 arg);
};
class CGame {
public:
    static void DrasticTidyUpMemory(bool arg);
};
extern int32 ext_currArea asm("_ZN5CGame8currAreaE");  // 0xBC2418
struct RwCamera;
void RwCameraSetFarClipPlane(RwCamera* camera, float farClip);
class CMBlur {
public:
    static void ClearDrunkBlur();
};
class CFire {
public:
    void Extinguish();
};
class CAEPedAudioEntity {
public:
    void TurnOffJetPack();
};
struct CAcquaintance {
    uint32 m_nAcquaintances[5];
};
class CPedType {
public:
    static CAcquaintance* GetPedTypeAcquaintances(int32 type);
};
class CTheScripts {
public:
    static void ClearSpaceForMissionEntity(const CVector& pos,
                                           CEntity* entity);
    static bool IsPlayerOnAMission();
};
class CGarages {
public:
    static void PlayerArrestedOrDied();
    static void CloseHideOutGaragesBeforeSave();
};
class CShopping {
public:
    static void RemoveLoadedShop();
};
class CHud {
public:
    static void ResetWastedText();
    static void SetHelpMessage(const char* key, uint16* text, bool a, bool b,
                               bool c, uint32 d);
    static void SetMessage(uint16* text);
};
extern char ext_BigMessage[] asm("_ZN4CHud12m_BigMessageE");  // 0xC1FD80
extern bool ext_waterEnable asm("_ZN12CPostEffects13m_waterEnableE");
class CPostEffects {
public:
    static void ScriptResetForEffects();
};
class CPedClothesDesc {
public:
    void SetTextureAndModel(uint32 a, uint32 b, int32 c);
};
class CClothes {
public:
    static void RebuildPlayer(CPlayerPed* ped, bool arg);
    static void RebuildPlayerIfNeeded(CPlayerPed* ped);
};
class CAudioZones {
public:
    static void Update(bool arg, CVector pos);
};
class CAudioEngine {
public:
    void StopPoliceScanner(uint8 arg);
};
extern char ext_AudioEngine[] asm("AudioEngine");  // 0xBB65F8
class CWaterLevel {
public:
    static void FindNearestWaterAndItsFlow();
};
extern int32 ext_entryExitStackPosn
    asm("_ZN17CEntryExitManager21ms_entryExitStackPosnE");  // 0x9820B8
class CEntryExit {
public:
    void GetPositionRelativeToOutsideWorld(CVector& pos);
};
extern uint8 ext_cutsceneProcessing
    asm("_ZN12CCutsceneMgr21ms_cutsceneProcessingE");  // 0xBA8926
class CTask;
class CTaskManager {
public:
    CTask* GetSimplestActiveTask() const;
};
class CTaskSimpleSwim;
class CTaskComplexJetPack;
class CPedIntelligence {
public:
    CTaskSimpleSwim* GetTaskSwim() const;
    CTaskComplexJetPack* GetTaskJetPack() const;
};
class CWeaponEffects {
public:
    static void ClearCrossHairs();
};
class CText {
public:
    uint16* Get(const char* key);
};
extern char ext_TheText[] asm("TheText");  // 0xCA0888
class CRestart {
public:
    static void FindClosestPoliceRestartPoint(CVector pos, CVector* out,
                                              float* heading);
    static void FindClosestHospitalRestartPoint(CVector pos, CVector* out,
                                                float* heading);
};
extern bool ext_bFadeInAfterNextDeath
    asm("_ZN8CRestart21bFadeInAfterNextDeathE");  // 0x99A5A4
extern bool ext_bFadeInAfterNextArrest
    asm("_ZN8CRestart22bFadeInAfterNextArrestE");  // 0x99A5A5
class CCollision {
public:
    static bool Test2DLineAgainst2DLine(float x1, float y1, float x2,
                                        float y2, float x3, float y3,
                                        float x4, float y4);
};
extern uint8 ext_CheatsActive[] asm("_ZN6CCheat15m_aCheatsActiveE");  // 0x9768E0
extern bool ext_gbLARiots asm("gbLARiots");                           // 0xBC24A8
class CWeaponInfo {
public:
    static CWeaponInfo* GetWeaponInfo(eWeaponType weapon, int8 skill);
};
class CGenericGameStorage {
public:
    static void _SaveDataToWorkBuffer(void* data, int32 size);
    static void _LoadDataFromWorkBuffer(void* data, int32 size);
};

// ---- CGameLogic statics (addresses in GameLogic.h) -------------------
uint8 CGameLogic::ActivePlayers = 0;
uint8 CGameLogic::GameState = 0;
uint32 CGameLogic::TimeOfLastEvent = 0;
bool CGameLogic::bScriptCoopGameGoingOn = false;
CVector CGameLogic::SkipDestination;
float CGameLogic::SkipDestinationOrientation = 0.0f;
int32 CGameLogic::SkipState = 0;
uint32 CGameLogic::SkipTimer = 0;
CVehicle* CGameLogic::SkipVehicle = nullptr;
bool CGameLogic::SkipToBeFinishedByScript = false;
bool CGameLogic::bPenaltyForDeathApplies = true;
bool CGameLogic::bPenaltyForArrestApplies = true;
int32 CGameLogic::NumAfterDeathStartPoints = 0;
CVector CGameLogic::AfterDeathStartPoints[16];
float CGameLogic::AfterDeathStartPointOrientations[16] = {};
CVector CGameLogic::ShortCutDropOffForMission;
float CGameLogic::ShortCutDropOffOrientationForMission = 0.0f;
bool CGameLogic::MissionDropOffReadyToBeUsed = false;
bool CGameLogic::bLimitPlayerDistance = true;
float CGameLogic::MaxPlayerDistance = 20.0f;
bool CGameLogic::bPlayersCannotTargetEachother = false;
bool CGameLogic::bPlayersCanBeInSeparateCars = false;
CVector CGameLogic::vec2PlayerStartLocation;
float CGameLogic::f2PlayerStartHeading = 0.0f;
uint32 CGameLogic::n2PlayerPedInFocus = 2;
uint32 CGameLogic::nPrintFocusHelpTimer = 0;
uint32 CGameLogic::nPrintFocusHelpCounter = 0;
// CWeapon has no default ctor in Weapons/Weapon.h (the original
// slots are BSS, zeroed by the static initializer only at
// +0x14/+0x18 per slot), so the array storage is defined through
// an asm-labelled buffer with the original mangled name.
alignas(8) char SavedWeaponSlotsStorage[sizeof(CWeapon) * 13]
    asm("_ZN10CGameLogic16SavedWeaponSlotsE");

namespace {

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + off);
}
template <typename T>
const T& At(const void* base, std::size_t off) {
    return *reinterpret_cast<const T*>(static_cast<const char*>(base) + off);
}

constexpr float kPi = 3.1415927410125732f;  // 0x40490FDB, TERAMATI

// CWorld::Players[i], stride 0x1D8 (DWARF CPlayerInfo size).
char* PlayerInfo(int32 i) { return ext_Players + i * 0x1D8; }
CPlayerPed* PlayerPed(int32 i) { return At<CPlayerPed*>(PlayerInfo(i), 0x0); }

// CPlaceable position: m_pMat->t (+0x30) or m_transform.m_translate
// (+0x8). The original inlines this everywhere.
CVector* PosPtr(void* entity) {
    void* mat = At<void*>(entity, 0x18);
    return mat ? &At<CVector>(mat, 0x30) : &At<CVector>(entity, 0x8);
}
float HeadingOf(void* entity) {
    void* mat = At<void*>(entity, 0x18);
    if (mat)
        return std::atan2(-At<float>(mat, 0x10), At<float>(mat, 0x14));
    return At<float>(entity, 0x14);
}

CCamera* Camera() { return reinterpret_cast<CCamera*>(ext_TheCamera); }
void FadeBlack(float duration, int16 direction) {
    Camera()->SetFadeColour(0, 0, 0);
    Camera()->Fade(duration, direction);
}
// CPad::GetPad(0)->DisablePlayerControls &= ~0x100 (bit name
// BELUM TERBUKTI; offset/mask TERAMATI).
void ClearPadDisableBit() {
    At<uint16>(CPad::GetPad(0), 0x110) &= static_cast<uint16>(~0x100);
}

// Shared respawn tail (ResetStuffUponResurrection + the three
// Update respawn variants, inlined copies in the original).
// `hospital` is the death variant's extra m_bIsHospital store.
void RespawnTail(void* ped, bool hospital) {
    CGameLogic::SortOutStreamingAndMemory(*PosPtr(ped), HeadingOf(ped));
    At<int32>(ext_TheCamera, 0x130) = 0;  // m_fCamShakeForce
    Camera()->SetMotionBlur(0, 0, 0, 0, 0);
    CPad::GetPad(0)->StopShaking(0);
    CReferences::RemoveReferencesToPlayer();
    ext_CountDownToCarsAtStart = 10;
    ext_CountDownToPedsAtStart = 10;
    if (hospital)
        ext_bIsHospital = true;
    At<uint16>(CPad::GetPad(ext_PlayerInFocus), 0x110) = 0;
}

// Inlined vehicle-removal block (three copies in Update).
// No null check on ped, as in the original.
void RemovePedFromVehicle(void* ped) {
    // CPedFlags word 0 bit 8 (bInVehicle), byte at +0x585.
    if (!(At<uint8>(ped, 0x585) & 0x1))
        return;
    CVehicle* vehicle = At<CVehicle*>(ped, 0x708);  // m_pMyVehicle
    if (!vehicle)
        return;
    if (At<void*>(vehicle, 0x5A0) == ped) {  // pDriver
        reinterpret_cast<CEntity*>(ped)->CleanUpOldReference(
            &At<CEntity*>(vehicle, 0x5A0));
        At<void*>(At<void*>(ped, 0x708), 0x5A0) = nullptr;
        void* veh = At<void*>(ped, 0x708);
        // CEntityInfo at +0x5A: status (high 5 bits) forced to 4
        // unless already 5 (0x28), type bits kept.
        if ((At<uint8>(veh, 0x5A) & 0xF8) != 0x28)
            At<uint8>(veh, 0x5A) =
                static_cast<uint8>(0x20 | (At<uint8>(veh, 0x5A) & 0x7));
    } else {
        vehicle->RemovePassenger(reinterpret_cast<CPed*>(ped));
    }
}

// Coop weapon restore + 2nd-player removal shared by the three
// Update respawn variants. Overwrites the restart point with the
// 2-player start location when both peds are present.
void CoopRestoreAndRemove2nd(CVector& restartPos, float& restartHeading) {
    if (PlayerPed(0) && PlayerPed(1)) {
        restartPos = CGameLogic::vec2PlayerStartLocation;
        restartHeading = CGameLogic::f2PlayerStartHeading * 180.0f / kPi;
        CGameLogic::RestorePedsWeapons(FindPlayerPed(0));
    }
    if (PlayerPed(1)) {
        CWorld::Remove(PlayerPed(1));
        if (PlayerPed(1)) {
            // Deleting destructor, vtable slot 1.
            void** vtbl = At<void**>(PlayerPed(1), 0x0);
            reinterpret_cast<void (*)(void*)>(vtbl[1])(PlayerPed(1));
        }
        At<CPlayerPed*>(PlayerInfo(1), 0x0) = nullptr;
        CClothes::RebuildPlayer(PlayerPed(0), false);
        // CPedFlags +0x58C qword &= ~0x18000000 (TERAMATI mask).
        At<uint32>(PlayerPed(0), 0x58C) &= ~uint32(0x18000000);
    }
}

// Velocity-projection block shared by StopPlayerMovingFromDirection
// and the Update distance limiter (inlined copies). `dir` is not
// normalised by the caller in StopPlayerMovingFromDirection.
void StopEntityMoving(void* ped, CVector dir) {
    void* entity = ped;
    if ((At<uint8>(ped, 0x585) & 0x1) && At<void*>(ped, 0x708)) {
        entity = At<void*>(ped, 0x708);  // m_pMyVehicle
    } else if (!(At<uint8>(ped, 0x584) & 0x1)) {  // !bIsStanding
        if (!At<CPedIntelligence*>(ped, 0x538)->GetTaskJetPack())
            return;
    }
    CVector& vel = At<CVector>(entity, 0x68);  // m_vecMoveSpeed
    const float dirZ = std::fmax(dir.z, 0.0f);
    const float dot = dir.x * vel.x + dir.y * vel.y + dirZ * vel.z;
    if (dot < 0.0f) {
        vel.x -= dir.x * dot;
        vel.y -= dir.y * dot;
        vel.z -= dirZ * dot;
    }
}

}  // namespace

// 0x3CCF54
void CGameLogic::InitAtStartOfGame() {
    ActivePlayers = 1;
    SkipState = 0;
    NumAfterDeathStartPoints = 0;
    GameState = GAMESTATE_PLAYING;
    TimeOfLastEvent = 0;
    nPrintFocusHelpTimer = 0;
    nPrintFocusHelpCounter = 0;
    bScriptCoopGameGoingOn = false;
}

// 0x3CCFBC
void CGameLogic::ResetStuffUponResurrection() {
    char* info = PlayerInfo(ext_PlayerInFocus);
    CMessages::ClearMessages(0);
    CCarCtrl::ClearInterestingVehicleList();
    CVector pos = reinterpret_cast<CPlayerInfo*>(info)->GetPos();
    CWorld::ClearExcitingStuffFromArea(pos, 4000.0f, 1);
    PassTime(720);
    CPlayerPed* ped = At<CPlayerPed*>(info, 0x0);
    RestorePlayerStuffDuringResurrection(
        ped, *PosPtr(ped),
        At<float>(ped, 0x6C4) * 180.0f / kPi);  // m_fCurrentHeading
    RespawnTail(ped, false);
    GameState = GAMESTATE_PLAYING;
    TimeOfLastEvent = 0;
}

// 0x3CD124. Quirks: the minute total is a signed 32-bit sum, so a
// huge `time` wrapping it negative skips the hour carry entirely;
// hours/minutes/day are truncated to uint8 by SetGameClock.
void CGameLogic::PassTime(uint32 time) {
    int32 minutes = static_cast<int32>(ext_GameClockMinutes + time);
    int32 hours = ext_GameClockHours;
    int32 day = ext_CurrentDay;
    if (minutes >= 60) {
        hours += minutes / 60;
        minutes %= 60;
    }
    while (hours >= 24) {
        day = day > 6 ? 1 : day + 1;
        CStats::IncrementStat(134, 1.0f);
        hours -= 24;
    }
    CClock::SetGameClock(static_cast<uint8>(hours),
                         static_cast<uint8>(minutes),
                         static_cast<uint8>(day));
    CPickups::PassTime(time * 1000);
}

// 0x3CD21C. headingDeg is in degrees (converted back to radians
// below); most ped fields are reached by raw offset (Ped.h).
void CGameLogic::RestorePlayerStuffDuringResurrection(CPlayerPed* ped,
                                                      CVector pos,
                                                      float headingDeg) {
    if (SkipState == 2)
        FadeBlack(0.5f, 1);
    SkipState = 0;
    ClearPadDisableBit();
    if (!(At<float>(ped, 0x6AC) > 0.0f))  // m_nHealth, NaN included
        CStats::UpdateStatsOnRespawn();
    CPlayerInfo* info = ped->GetPlayerInfoForThisPlayerPed();
    At<int32>(ped, 0x6B4) = 0;   // m_nArmour
    At<int32>(ped, 0x92C) = 0;   // m_nTimeOfDeath
    At<float>(ped, 0x6AC) =
        static_cast<float>(At<uint8>(info, 0x18B));  // MaxHealth
    At<uint64>(ped, 0x28) |= 0x80;                   // bIsVisible
    At<uint32>(ped, 0x584) &= ~uint32(0x10000000);   // CPedFlags mask
    At<uint32>(ped, 0x64) &= ~uint32(0x20000000);    // bRenderScorched
    void* playerData = At<void*>(ped, 0x540);        // m_pPlayerData
    At<uint8>(playerData, 0x54) = 0;                 // m_nDrunkenness
    At<uint8>(playerData, 0x55) = 0;                 // m_bFadeDrunkenness
    CMBlur::ClearDrunkBlur();
    At<uint8>(At<void*>(ped, 0x540), 0x56) = 0;  // m_nDrugLevel
    ped->ClearAdrenaline();
    ped->ResetSprintEnergy();
    if (void* fire = At<void*>(ped, 0x900)) {  // m_pFire
        At<uint8>(fire, 0x0) &= static_cast<uint8>(~0x2);
        reinterpret_cast<CFire*>(fire)->Extinguish();
        At<void*>(ped, 0x900) = nullptr;
    }
    reinterpret_cast<CAEPedAudioEntity*>(
        static_cast<char*>(static_cast<void*>(ped)) + 0x198)
        ->TurnOffJetPack();
    At<uint32>(ped, 0x58C) &= ~uint32(0x100);  // CPedFlags mask
    if (At<void*>(ped, 0x708))                 // m_pMyVehicle
        At<CEntity*>(ped, 0x708)->CleanUpOldReference(
            &At<CEntity*>(ped, 0x708));
    At<void*>(ped, 0x708) = nullptr;
    // Quirk: CWanted::Reset is called on nullptr when the ped has
    // no player data.
    void* wanted = At<void*>(ped, 0x540)
                       ? At<void*>(At<void*>(ped, 0x540), 0x0)
                       : nullptr;
    reinterpret_cast<CWanted*>(wanted)->Reset();
    ped->RestartNonPartialAnims();
    info->MakePlayerSafe(false, 10000.0f);
    At<uint64>(ped, 0x28) &= ~uint64(0x800);  // bRemoveFromWorld
    ped->ClearWeaponTarget();
    ped->SetInitialState(false);
    At<CAcquaintance>(ped, 0x63C) =
        *CPedType::GetPedTypeAcquaintances(At<int32>(ped, 0x720));
    CCarCtrl::ClearInterestingVehicleList();
    // Teleport, vtable slot 15; z is raised by 1 (TERAMATI).
    void** vtbl = At<void**>(ped, 0x0);
    reinterpret_cast<void (*)(void*, CVector, uint8)>(vtbl[15])(
        ped, CVector(pos.x, pos.y, pos.z + 1.0f), 0);
    const float heading = headingDeg * kPi / 180.0f;
    At<int32>(ped, 0x68) = 0;  // m_vecMoveSpeed
    At<int32>(ped, 0x6C) = 0;
    At<int32>(ped, 0x70) = 0;
    At<float>(ped, 0x6C4) = heading;  // m_fCurrentHeading
    At<float>(ped, 0x6C8) = heading;  // m_fDesiredHeading
    if (void* mat = At<void*>(ped, 0x18))
        reinterpret_cast<CMatrix*>(mat)->SetRotateZOnly(heading);
    else
        At<float>(ped, 0x14) = heading;
    CTheScripts::ClearSpaceForMissionEntity(pos, ped);
    CWorld::ClearExcitingStuffFromArea(pos, 4000.0f, 1);
    ped->RestoreHeadingRate();
    At<uint8>(ped, 0x4B) = 0;      // m_areaCode
    At<void*>(ped, 0x970) = nullptr;  // m_pLastEntryExit
    ext_entryExitStackPosn = 0;
    ext_currArea = 0;
    ext_bInPoliceStation = false;
    CStreaming::RemoveBuildingsNotInArea(0);
    Camera()->SetCameraDirectlyBehindForFollowPed_CamOnAString();
    Camera()->RestoreWithJumpCut();
    CReferences::RemoveReferencesToPlayer();
    CGarages::PlayerArrestedOrDied();
    CStats::SetStatValue(176, 0.0f);
    CShopping::RemoveLoadedShop();
    CWorld::Remove(ped);
    CWorld::Add(ped);
    CHud::ResetWastedText();
    CStreaming::StreamZoneModels(pos);
    ext_waterEnable = false;
    CTimeCycle::StopExtraColour(false);
    CPostEffects::ScriptResetForEffects();
    void* clothes = At<void*>(At<void*>(ped, 0x540), 0x8);  // m_pClothes
    if (At<int32>(clothes, 0x24) != 0) {
        reinterpret_cast<CPedClothesDesc*>(clothes)->SetTextureAndModel(
            0, 0, 0x11);
        CClothes::RebuildPlayer(ped, false);
    } else {
        CClothes::RebuildPlayerIfNeeded(ped);
    }
    CAudioZones::Update(true, pos);
    reinterpret_cast<CAudioEngine*>(ext_AudioEngine)->StopPoliceScanner(1);
    CWaterLevel::FindNearestWaterAndItsFlow();
    At<float>(ext_TheCamera, 0xE8) = 99999.8984375f;  // DistanceToWater
}

// 0x3CD5B0
void CGameLogic::SortOutStreamingAndMemory(const CVector& pos, float angle) {
    CTimer::Stop();
    const float farClip = CTimeCycle::FindFarClipForCoors(pos);
    RwCameraSetFarClipPlane(At<RwCamera*>(ext_TheCamera, 0x930), farClip);
    CStreaming::FlushRequestList();
    CStreaming::DeleteRwObjectsAfterDeath(pos);
    CStreaming::RemoveUnusedModelsInLoadedList();
    CGame::DrasticTidyUpMemory(true);
    CStreaming::LoadSceneCollision(pos);
    CRenderer::RequestObjectsInDirection(pos, angle, 0x20);
    CStreaming::LoadScene(pos);
    CTimer::Update();
}

namespace {

// The three Update respawn variants (failed/passed mission,
// arrest, death) are near-identical inlined copies in the
// original; the flags below are exactly where they differ
// (TERAMATI): the failed variant clears no help message, does
// not PassTime and fades unconditionally, the death variant
// uses the hospital point, zeroes TimeLastEaten and sets
// m_bIsHospital, arrest/death fade only when their
// bFadeInAfterNext* flag was already set (otherwise they set it).
void RespawnVariant(bool hospital, bool clearHelp, bool passTime,
                    bool* fadeFlag) {
    CMessages::ClearMessages(0);
    if (clearHelp)
        CHud::SetHelpMessage(nullptr, nullptr, true, false, false, 0);
    CCarCtrl::ClearInterestingVehicleList();
    CGarages::CloseHideOutGaragesBeforeSave();
    CVector pos = reinterpret_cast<CPlayerInfo*>(PlayerInfo(0))->GetPos();
    CWorld::ClearExcitingStuffFromArea(pos, 4000.0f, 1);
    pos = *PosPtr(PlayerPed(0));
    if (void* entryExit = At<void*>(PlayerPed(0), 0x970))
        reinterpret_cast<CEntryExit*>(entryExit)
            ->GetPositionRelativeToOutsideWorld(pos);
    CVector restartPos;
    float restartHeading = 0.0f;
    if (hospital)
        CRestart::FindClosestHospitalRestartPoint(pos, &restartPos,
                                                  &restartHeading);
    else
        CRestart::FindClosestPoliceRestartPoint(pos, &restartPos,
                                                &restartHeading);
    CoopRestoreAndRemove2nd(restartPos, restartHeading);
    CGameLogic::n2PlayerPedInFocus = 2;
    if (passTime)
        CGameLogic::PassTime(720);
    if (hospital)
        At<int16>(PlayerInfo(ext_PlayerInFocus), 0x180) = 0;  // TimeLastEaten
    CGameLogic::RestorePlayerStuffDuringResurrection(PlayerPed(0), restartPos,
                                                     restartHeading);
    RespawnTail(PlayerPed(0), hospital);
    if (!fadeFlag || *fadeFlag)
        FadeBlack(3.0f, 1);
    else
        *fadeFlag = true;
}

// Fade out once when the elapsed time crosses 3000 ms
// (previous frame <= 3000, this frame >= 3001, unsigned).
void FadeOnCrossing(uint32 elapsed) {
    if (ext_PreviousTimeInMilliseconds - CGameLogic::TimeOfLastEvent <=
            3000 &&
        elapsed >= 3001)
        FadeBlack(2.0f, 0);
}

bool CameraFading() { return At<uint8>(ext_TheCamera, 0x57) != 0; }

void ApplyScorePenalty(int32 penalty) {
    int32& score = At<int32>(PlayerInfo(0), 0xF0);  // Score
    if (score >= 1)
        score = score - penalty < 0 ? 0 : score - penalty;
}

}  // namespace

// 0x3CD630
void CGameLogic::Update() {
    static float OldDistBetweenPlayers;  // 0x982418
    CStats::UpdateRespectStat(0);
    CStats::UpdateSexAppealStat();
    SetPlayerWantedLevelForForbiddenTerritories(false);
    if (ext_cutsceneProcessing)
        return;

    if (PlayerPed(0) && PlayerPed(1)) {
        const CVector* p0 = PosPtr(PlayerPed(0));
        const CVector* p1 = PosPtr(PlayerPed(1));
        const float dx = p0->x - p1->x;
        const float dy = p0->y - p1->y;
        const float dist = std::sqrt(dx * dx + dy * dy);
        if (!(dist <= 100.0f)) {
            if (GameState != GAMESTATE_FAILEDMISSION) {
                GameState = GAMESTATE_FAILEDMISSION;
                TimeOfLastEvent = ext_TimeInMilliseconds;
            }
        } else if (dist > 85.0f && !(OldDistBetweenPlayers > 85.0f)) {
            CHud::SetHelpMessage(
                "WRN_2P",
                reinterpret_cast<CText*>(ext_TheText)->Get("WRN_2P"), false,
                false, false, 0);
        } else if (dist > MaxPlayerDistance &&
                   nPrintFocusHelpCounter <= 4) {
            const char* key = nullptr;
            uint32 delay = 0;
            if (!(OldDistBetweenPlayers > MaxPlayerDistance) &&
                ext_TimeInMilliseconds > nPrintFocusHelpTimer) {
                key = "WRN1_2P";
                delay = 15000;
            } else if (ext_TimeInMilliseconds > nPrintFocusHelpTimer) {
                key = "WRN2_2P";
                delay = 60000;
            }
            if (key) {
                CHud::SetHelpMessage(
                    key, reinterpret_cast<CText*>(ext_TheText)->Get(key),
                    false, false, false, 0);
                nPrintFocusHelpTimer = ext_TimeInMilliseconds + delay;
                nPrintFocusHelpCounter += 1;
            }
        }
        if (n2PlayerPedInFocus != 2 && nPrintFocusHelpTimer != 0)
            nPrintFocusHelpTimer = ext_TimeInMilliseconds + 30000;
        OldDistBetweenPlayers = dist;
    } else {
        UpdateSkip();
    }

    // Death/arrest detection for both players. The
    // GetSimplestActiveTask result is discarded in the original.
    for (int32 i = 0; i < 2; ++i) {
        CPlayerPed* ped = PlayerPed(i);
        if (!ped || At<uint8>(PlayerInfo(i), 0x118) != 0)  // PlayerState
            continue;
        reinterpret_cast<CTaskManager*>(
            static_cast<char*>(static_cast<void*>(
                At<void*>(ped, 0x538))) +
            0x8)
            ->GetSimplestActiveTask();
        int32 state = At<int32>(ped, 0x54C);  // m_nPedState
        if (state == 55 ||
            (state == 54 && (At<uint8>(ped, 0x590) & 0x20))) {
            ped->ClearAdrenaline();
            reinterpret_cast<CPlayerInfo*>(PlayerInfo(i))->KillPlayer();
            GameState = GAMESTATE_DEATH;
            TimeOfLastEvent = ext_TimeInMilliseconds;
            state = At<int32>(ped, 0x54C);
        }
        if (state == 63) {
            ped->ClearAdrenaline();
            reinterpret_cast<CPlayerInfo*>(PlayerInfo(i))->ArrestPlayer();
            ped->Say(15, 0x8FC, 1.0f, 1, 1, 1);
            GameState = GAMESTATE_ARREST;
            TimeOfLastEvent = ext_TimeInMilliseconds;
            // Quirk: the BUSTED big message is only shown for
            // player 2's arrest, and only if none is showing.
            if (i == 1 && At<uint16>(ext_BigMessage, 0x200) == 0)
                CMessages::AddBigMessage(
                    reinterpret_cast<CText*>(ext_TheText)->Get("BUSTED"),
                    5000, 2);
        }
    }

    const uint32 elapsed = ext_TimeInMilliseconds - TimeOfLastEvent;
    if (GameState == GAMESTATE_FAILEDMISSION ||
        GameState == GAMESTATE_PASSEDMISSION) {
        FadeOnCrossing(elapsed);
        if (elapsed >= 3001 && !CameraFading()) {
            At<uint8>(PlayerInfo(0), 0x118) = 0;  // PlayerState
            GameState = GAMESTATE_PLAYING;
            RemovePedFromVehicle(PlayerPed(0));
            RespawnVariant(false, false, false, nullptr);
        }
    } else if (GameState == GAMESTATE_DEATH) {
        CWeaponEffects::ClearCrossHairs();
        FadeOnCrossing(elapsed);
        if (elapsed >= 3001 && !CameraFading()) {
            if (!(PlayerPed(0) && PlayerPed(1)) && bPenaltyForDeathApplies) {
                if (At<bool>(PlayerInfo(0), 0x18E))  // bFreeHealthCare
                    At<bool>(PlayerInfo(0), 0x18E) = false;
                else
                    ApplyScorePenalty(100);
            }
            At<uint8>(PlayerInfo(0), 0x118) = 0;
            GameState = GAMESTATE_PLAYING;
            RemovePedFromVehicle(PlayerPed(0));
            RespawnVariant(true, true, true, &ext_bFadeInAfterNextDeath);
        }
    } else if (GameState == GAMESTATE_ARREST) {
        CWeaponEffects::ClearCrossHairs();
        FadeOnCrossing(elapsed);
        bool respawn;
        if (CTheScripts::IsPlayerOnAMission() ||
            At<uint8>(PlayerInfo(0), 0x190) != 0) {  // m_nBustedAudioStatus
            respawn = elapsed >= 4000;
        } else {
            // (rand() & 0xFFFF) / 65536, fixed-point x4 trunc:
            // 0 one time in four (TERAMATI fcvtzs #2).
            const float r = static_cast<float>(std::rand() & 0xFFFF) *
                            1.52587890625e-05f;
            if (static_cast<int32>(r * 4.0f) != 0) {
                At<uint8>(PlayerInfo(0), 0x190) = 2;
            } else {
                At<uint8>(PlayerInfo(0), 0x190) = 1;
                uint16& msg = At<uint16>(PlayerInfo(0), 0x192);
                msg = static_cast<uint16>(msg % 28 + 1);
            }
            respawn = elapsed >= 4000;
        }
        if (respawn && !CameraFading()) {
            At<uint8>(PlayerInfo(0), 0x118) = 0;
            GameState = GAMESTATE_PLAYING;
            if (!(PlayerPed(0) && PlayerPed(1))) {
                static const int32 kPenalties[5] = {200, 400, 600, 900,
                                                    1500};
                void* wanted = At<void*>(PlayerInfo(0), 0x8);
                const int32 level = At<int32>(wanted, 0x2C);  // m_WantedLevel
                const int32 penalty =
                    (level - 2 >= 0 && level - 2 <= 4)
                        ? kPenalties[level - 2]
                        : 100;
                if (bPenaltyForArrestApplies) {
                    if (At<bool>(PlayerInfo(0), 0x18D)) {  // bGetOutOfJailFree
                        At<bool>(PlayerInfo(0), 0x18D) = false;
                    } else {
                        ApplyScorePenalty(penalty);
                        PlayerPed(0)->ClearWeapons();
                    }
                }
            }
            RemovePedFromVehicle(PlayerPed(0));
            RespawnVariant(false, true, true, &ext_bFadeInAfterNextArrest);
        }
    }

    // Distance limiter between the two players.
    if (bLimitPlayerDistance && PlayerPed(0) && PlayerPed(1)) {
        const CVector* p0 = PosPtr(PlayerPed(0));
        const CVector* p1 = PosPtr(PlayerPed(1));
        const float dx = p0->x - p1->x;
        const float dy = p0->y - p1->y;
        const float dist = std::sqrt(dx * dx + dy * dy);
        if (!(dist <= MaxPlayerDistance)) {
            CVector dir(p1->x - p0->x, p1->y - p0->y, p1->z - p0->z);
            dir.Normalise();
            StopEntityMoving(PlayerPed(0), dir);
            StopEntityMoving(PlayerPed(1),
                             CVector(-dir.x, -dir.y, -dir.z));
        }
    }
}

namespace {

// Forbidden-territory polygons (gamelogic.cpp:2019/2032, values
// TERAMATI from the static initializer at 0x233334).
const CVector AreaSanFran[9] = {
    {28.0f, -3000.0f, 0.0f},   {-30.0f, -1280.0f, 0.0f},
    {-148.0f, -911.0f, 0.0f},  {-487.0f, -372.0f, 0.0f},
    {-1028.0f, -424.0f, 0.0f}, {-1145.0f, 479.0f, 0.0f},
    {-1461.0f, 1488.0f, 0.0f}, {-3000.0f, 1668.0f, 0.0f},
    {-3000.0f, -3000.0f, 0.0f},
};
const CVector AreaLasVegas[10] = {
    {3000.0f, 535.0f, 0.0f},   {1759.0f, 576.0f, 0.0f},
    {989.0f, 693.0f, 0.0f},    {-128.0f, 490.0f, 0.0f},
    {-845.0f, 707.0f, 0.0f},   {-1477.0f, 1677.0f, 0.0f},
    {-2154.0f, 2497.0f, 0.0f}, {-2971.0f, 2180.0f, 0.0f},
    {-3000.0f, 3000.0f, 0.0f}, {3000.0f, 3000.0f, 0.0f},
};

bool InsidePolygon(const CVector* points, int32 num, CVector point) {
    int32 crossings = 0;
    for (int32 i = 1; i <= num; ++i) {
        const CVector& prev = points[i - 1];
        const CVector& cur = points[i % num];
        crossings += CCollision::Test2DLineAgainst2DLine(
                         point.x, point.y, 1000000.0f, 0.0f, prev.x, prev.y,
                         cur.x - prev.x, cur.y - prev.y)
                         ? 1
                         : 0;
    }
    return (crossings & 1) != 0;
}

}  // namespace

// 0x3CE724
void CGameLogic::SetPlayerWantedLevelForForbiddenTerritories(bool arg) {
    if (!arg && (ext_FrameCounter & 0x1F) != 0x12)
        return;
    if (FindPlayerCoors(-1).z > 950.0f)
        return;
    if (At<CPedIntelligence*>(FindPlayerPed(-1), 0x538)->GetTaskSwim())
        return;
    void* wanted = At<void*>(At<void*>(FindPlayerPed(-1), 0x540), 0x0);
    if (At<int32>(wanted, 0x2C) > 3)  // m_WantedLevel
        return;
    if (!(CStats::GetStatValue(181) > 1.0f) &&
        InsidePolygon(AreaLasVegas, 10, FindPlayerCoors(-1))) {
        FindPlayerPed(-1)->SetWantedLevel(4);
        if (arg)
            At<int32>(FindPlayerWanted(-1), 0xC) = 0;
    }
    if (!(CStats::GetStatValue(181) > 0.0f) &&
        InsidePolygon(AreaSanFran, 9, FindPlayerCoors(-1))) {
        FindPlayerPed(-1)->SetWantedLevel(4);
        if (arg)
            At<int32>(FindPlayerWanted(-1), 0xC) = 0;
    }
}

// 0x3CE920
bool CGameLogic::IsCoopGameGoingOn() {
    return PlayerPed(0) != nullptr && PlayerPed(1) != nullptr;
}

// 0x3CE948
void CGameLogic::UpdateSkip() {
    if (SkipState == 1) {
        const CVector pos = FindPlayerCoors(-1);
        const float dx = pos.x - SkipDestination.x;
        const float dy = pos.y - SkipDestination.y;
        if (std::sqrt(dx * dx + dy * dy) < 25.0f) {
            SkipState = 0;
            return;
        }
    }
    switch (SkipState) {
    case 1:
    case 4:
        if (ext_TimeInMilliseconds <= SkipTimer + 35000) {
            // State 1/4 tail-calls SkipCanBeActivated and
            // discards the result (TERAMATI).
            SkipCanBeActivated();
        } else {
            SkipState = 0;
        }
        return;
    case 3:
        if (ext_TimeInMilliseconds > SkipTimer) {
            SkipState = 0;
            ClearPadDisableBit();
        }
        return;
    case 2:
        break;
    default:
        return;
    }
    if (ext_TimeInMilliseconds <= SkipTimer)
        return;
    CTimer::Suspend();
    CStreaming::LoadSceneCollision(SkipDestination);
    CStreaming::LoadScene(SkipDestination);
    const CVector pos = FindPlayerCoors(-1);
    const float dx = SkipDestination.x - pos.x;
    const float dy = SkipDestination.y - pos.y;
    const float dist = std::sqrt(dx * dx + dy * dy);
    if (FindPlayerVehicle(-1, false)) {
        CTheScripts::ClearSpaceForMissionEntity(
            SkipDestination, FindPlayerVehicle(-1, false));
        CVehicle* vehicle = FindPlayerVehicle(-1, false);
        void** vtbl = At<void**>(vehicle, 0x0);
        reinterpret_cast<void (*)(void*, CVector, uint8)>(vtbl[15])(
            vehicle, SkipDestination, 0);  // Teleport
        vehicle = FindPlayerVehicle(-1, false);
        const float heading = SkipDestinationOrientation * kPi / 180.0f;
        if (void* mat = At<void*>(vehicle, 0x18))
            reinterpret_cast<CMatrix*>(mat)->SetRotateZOnly(heading);
        else
            At<float>(vehicle, 0x14) = heading;
        const int32 baseType =
            At<int32>(FindPlayerVehicle(-1, false), 0x734);
        if (baseType == 9)
            reinterpret_cast<CBike*>(FindPlayerVehicle(-1, false))
                ->PlaceOnRoadProperly();
        else if (At<int32>(FindPlayerVehicle(-1, false), 0x734) == 0)
            reinterpret_cast<CAutomobile*>(FindPlayerVehicle(-1, false))
                ->PlaceOnRoadProperly();
        CVehicle* velVehicle = FindPlayerVehicle(-1, false);
        void* mat = At<void*>(FindPlayerVehicle(-1, false), 0x18);
        // Move speed = matrix xy column * 0.4; no null check on
        // the matrix in the original (quirk).
        At<CVector>(velVehicle, 0x68) =
            CVector(At<float>(mat, 0x10) * 0.4f, At<float>(mat, 0x14) * 0.4f,
                    At<float>(mat, 0x18) * 0.4f);
        const float camHeading = HeadingOf(FindPlayerVehicle(-1, false));
        const uint8 activeCam = At<uint8>(ext_TheCamera, 0x5F);
        At<float>(ext_TheCamera + activeCam * 0x228, 0x20C) =
            camHeading - 1.5707963705062866f;
    } else {
        CTheScripts::ClearSpaceForMissionEntity(SkipDestination,
                                                FindPlayerPed(-1));
        CPlayerPed* ped = FindPlayerPed(-1);
        void** vtbl = At<void**>(ped, 0x0);
        reinterpret_cast<void (*)(void*, CVector, uint8)>(vtbl[15])(
            ped, SkipDestination, 0);  // Teleport
        const float groundZ = CWorld::FindGroundZForCoord(
            SkipDestination.x, SkipDestination.y);
        PosPtr(FindPlayerPed(-1))->z = groundZ + 1.0f;
    }
    SkipTimer = ext_TimeInMilliseconds + 1500;
    CHud::SetMessage(nullptr);
    CTimer::Resume();
    PassTime(static_cast<uint32>(dist / 20.0f + 23.0f));
    if (SkipToBeFinishedByScript) {
        SkipState = 5;
        ClearPadDisableBit();
    } else {
        FadeBlack(1.5f, 1);
        SkipState = 3;
    }
}

// 0x3CED28. Quirk: the second model check indexes the streaming
// array with the first model id again (TERAMATI 0x3CED9C).
void CGameLogic::RestorePedsWeapons(CPed* ped) {
    ped->ClearWeapons();
    for (int32 i = 0; i < 13; ++i) {
        const CWeapon& slot = SavedWeaponSlots[i];
        const int32 model1 =
            At<int32>(CWeaponInfo::GetWeaponInfo(slot.m_eWeaponType, 1), 0xC);
        const int32 model2 =
            At<int32>(CWeaponInfo::GetWeaponInfo(slot.m_eWeaponType, 1), 0x10);
        if (model1 != -1 &&
            At<uint8>(ext_InfoForModel + model1 * 0x14, 0x10) != 1)
            continue;
        if (model2 != -1 &&
            At<uint8>(ext_InfoForModel + model1 * 0x14, 0x10) != 1)
            continue;
        ped->GiveWeapon(slot.m_eWeaponType,
                        static_cast<uint32>(slot.m_nAmmoTotal), true);
    }
}

// 0x3CEDE4
void CGameLogic::Remove2ndPlayerIfPresent() {
    if (PlayerPed(1)) {
        CWorld::Remove(PlayerPed(1));
        if (PlayerPed(1)) {
            void** vtbl = At<void**>(PlayerPed(1), 0x0);
            reinterpret_cast<void (*)(void*)>(vtbl[1])(PlayerPed(1));
        }
        At<CPlayerPed*>(PlayerInfo(1), 0x0) = nullptr;
        CClothes::RebuildPlayer(PlayerPed(0), false);
        At<uint32>(PlayerPed(0), 0x58C) &= ~uint32(0x18000000);
    }
    n2PlayerPedInFocus = 2;
}

// 0x3CEE64
void CGameLogic::StopPlayerMovingFromDirection(int32 player, CVector dir) {
    StopEntityMoving(PlayerPed(player), dir);
}

// 0x3CEF10
void CGameLogic::ForceDeathRestart() {
    GameState = GAMESTATE_DEATH;
    At<uint8>(PlayerInfo(ext_PlayerInFocus), 0x118) = 1;  // PlayerState
    TimeOfLastEvent = ext_TimeInMilliseconds - 3001;
    FadeBlack(4.0f, 0);
}

// 0x3CEF9C
bool CGameLogic::IsPlayerAllowedToGoInThisDirection(CPlayerPed* ped,
                                                    CVector dir, float arg) {
    if (!PlayerPed(0) || !PlayerPed(1) || !bLimitPlayerDistance)
        return true;
    if (n2PlayerPedInFocus <= 1) {
        if (PlayerPed(static_cast<int32>(n2PlayerPedInFocus)) == ped)
            return true;
        RwV3d bonePos = {0.0f, 0.0f, 0.2f};
        ped->GetTransformedBonePosition(bonePos, 5, false);
        if (!ped->GetIsOnScreen())
            return false;
        const CVector camPos = Camera()->GetGameCamPosition();
        if (!CWorld::GetIsLineOfSightClear(
                camPos, CVector(bonePos.x, bonePos.y, bonePos.z), true, false,
                false, false, false, true, false))
            return false;
    }
    const CVector* p0 = PosPtr(PlayerPed(0));
    const CVector* p1 = PosPtr(PlayerPed(1));
    const float dx = p0->x - p1->x;
    const float dy = p0->y - p1->y;
    const float dist = std::sqrt(dx * dx + dy * dy);
    if (!(dist >= MaxPlayerDistance + arg))
        return true;
    const float dot = dir.x * dx + dir.y * dy + dir.z * (p0->z - p1->z);
    return PlayerPed(0) == ped ? dot < 0.0f : dot > 0.0f;
}

// 0x3CF138. Quirk: an out-of-range n2PlayerPedInFocus indexes
// past Players[2] in the original.
bool CGameLogic::IsPlayerUse2PlayerControls(CPlayerPed* ped) {
    if (!PlayerPed(0) || !PlayerPed(1))
        return false;
    if (n2PlayerPedInFocus == 2)
        return true;
    return PlayerPed(static_cast<int32>(n2PlayerPedInFocus)) != ped;
}

// 0x3CF190
bool CGameLogic::IsScriptCoopGameGoingOn() { return bScriptCoopGameGoingOn; }

// 0x3CF1A0
bool CGameLogic::Disable2ndControllerForDebug() { return true; }

// 0x3CF1A8
void CGameLogic::ClearSkip(bool arg) {
    if (SkipState == 4 && arg)
        return;
    if (SkipState == 2)
        FadeBlack(0.5f, 1);
    SkipState = 0;
    ClearPadDisableBit();
}

// 0x3CF228
void CGameLogic::SetUpSkip(CVector dest, float orientation, bool arg,
                           CVehicle* vehicle, bool finishByScript) {
    if (SkipState == 2)
        FadeBlack(0.5f, 1);
    SkipState = 0;
    ClearPadDisableBit();
    SkipState = arg ? 4 : 1;
    SkipDestination = dest;
    SkipDestinationOrientation = orientation;
    SkipTimer = ext_TimeInMilliseconds;
    SkipVehicle = vehicle;
    if (vehicle)
        vehicle->RegisterReference(
            reinterpret_cast<CEntity**>(&SkipVehicle));
    SkipToBeFinishedByScript = finishByScript;
}

// 0x3CF348
bool CGameLogic::SkipCanBeActivated() {
    if (ext_currArea != 0 || CameraFading())
        return false;
    if (SkipState == 4 || SkipState == 1) {
        if (FindPlayerVehicle(-1, false) &&
            (!SkipVehicle || SkipVehicle == FindPlayerVehicle(-1, false))) {
            // Vehicle type at +0x738, re-fetched per check in the
            // original (no null check after the first).
            const int32 type =
                At<int32>(FindPlayerVehicle(-1, false), 0x738);
            if (type == 9 || type == 0 || type == 1 || type == 2 ||
                type == 10)
                return true;
        }
        if (SkipState == 4 &&
            At<CPedIntelligence*>(FindPlayerPed(-1), 0x538)->GetTaskSwim())
            return true;
    }
    return false;
}

// 0x3CF474
bool CGameLogic::IsSkipWaitingForScriptToFadeIn() {
    if (SkipState != 5)
        return false;
    SkipState = 0;
    return true;
}

// 0x3CF49C
bool CGameLogic::IsPointWithinLineArea(CVector* points, int32 num,
                                       CVector point) {
    if (num < 1)
        return false;
    return InsidePolygon(points, num, point);
}

// 0x3CF564. `out` is only written for a crossing that beats the
// current best distance (starting at 100000).
float CGameLogic::CalcDistanceToForbiddenTrainCrossing(CVector pos,
                                                       CVector dir, bool arg,
                                                       CVector* out) {
    float best = 100000.0f;
    // Stat 181 gates which crossings are still forbidden.
    const struct {
        float statValue;  // exact match required, except the last
        CVector crossing;
    } kCrossings[3] = {
        {0.0f, {82.0f, -1021.0f, 0.0f}},
        {1.0f, {-1568.0f, 537.0f, 0.0f}},
        {0.0f, {2770.0f, 277.0f, 0.0f}},
    };
    for (int32 i = 0; i < 3; ++i) {
        const float stat = CStats::GetStatValue(181);
        const bool applies =
            i < 2 ? stat == kCrossings[i].statValue : !(stat > 1.0f);
        if (!applies)
            continue;
        const CVector& c = kCrossings[i].crossing;
        const CVector d(c.x - pos.x, c.y - pos.y, -pos.z);
        const float dot = d.x * dir.x + d.y * dir.y + d.z * dir.z;
        if (!(dot > 0.0f) && !arg)
            continue;
        const float dx = pos.x - c.x;
        const float dy = pos.y - c.y;
        const float dist = std::sqrt(dx * dx + dy * dy);
        if (dist < best) {
            best = dist;
            *out = d;
        }
    }
    return best;
}

// 0x3CF750. City centres TERAMATI; ties go to the lower index
// except San Fierro, which must be strictly closest.
int32 CGameLogic::FindCityClosestToPoint(CVector point) {
    auto distTo = [&point](float cx, float cy) {
        const float dx = point.x - cx;
        const float dy = point.y - cy;
        return std::sqrt(dx * dx + dy * dy);
    };
    const float lasVenturas = distTo(2161.0f, 2140.0f);
    const float losSantos = distTo(1670.0f, -1137.0f);
    const float sanFierro = distTo(-1810.0f, 884.0f);
    const float bestOther = std::fmin(lasVenturas, losSantos);
    if (sanFierro < bestOther)
        return 2;
    return lasVenturas < losSantos ? 3 : 1;
}

// 0x3CF7C4
bool CGameLogic::LaRiotsActiveHere() {
    if (!(FindPlayerCoors(-1).z <= 950.0f))
        return false;
    if (ext_CheatsActive[0x4D])
        return true;
    if (!ext_gbLARiots)
        return false;
    const CVector pos = FindPlayerCoors(-1);
    if (pos.y < -1067.0f && pos.y > -2178.0f && pos.x > 1620.0f &&
        pos.x < 2824.0f)
        return true;
    return pos.x > 157.0f && pos.x < 1630.0f && pos.y > -1950.0f &&
           pos.y < -1192.0f;
}

// 0x3CF8D0
void CGameLogic::DoWeaponStuffAtStartOf2PlayerGame(bool arg) {
    StorePedsWeapons(FindPlayerPed(0));
    if (!arg)
        return;
    for (int32 i = 0; i < 13; ++i) {
        const char* slot =
            static_cast<char*>(static_cast<void*>(FindPlayerPed(0))) + 0x730 +
            i * 0x20;
        if (At<int32>(slot, 0x0) == 0)  // m_eWeaponType
            continue;
        CPlayerPed* ped2 = FindPlayerPed(1);
        const int32 type = At<int32>(
            static_cast<char*>(static_cast<void*>(FindPlayerPed(0))) + 0x730 +
                i * 0x20,
            0x0);
        const uint32 ammo = At<uint32>(
            static_cast<char*>(static_cast<void*>(FindPlayerPed(0))) + 0x730 +
                i * 0x20,
            0xC);  // m_nAmmoTotal
        ped2->GiveWeapon(static_cast<eWeaponType>(type), ammo, true);
    }
    FindPlayerPed(0)->PickWeaponAllowedFor2Player();
    const uint8 chosen =
        At<uint8>(At<void*>(FindPlayerPed(0), 0x540), 0x2C);
    At<uint8>(At<void*>(FindPlayerPed(1), 0x540), 0x2C) = chosen;
}

// 0x3CFA5C
void CGameLogic::StorePedsWeapons(CPed* ped) {
    std::memcpy(SavedWeaponSlots,
                static_cast<char*>(static_cast<void*>(ped)) + 0x730,
                sizeof(CWeapon) * 13);
}

// 0x57EFFC. The malloc-copy-then-save pattern (and its null
// dereference if malloc fails) is the original's (TERAMATI).
bool CGameLogic::Save() {
    auto saveCopy = [](const void* data, int32 size) {
        void* buf = std::malloc(static_cast<std::size_t>(size));
        std::memcpy(buf, data, static_cast<std::size_t>(size));
        CGenericGameStorage::_SaveDataToWorkBuffer(buf, size);
        std::free(buf);
    };
    saveCopy(&NumAfterDeathStartPoints, 4);
    CGenericGameStorage::_SaveDataToWorkBuffer(&bPenaltyForDeathApplies, 1);
    CGenericGameStorage::_SaveDataToWorkBuffer(&bPenaltyForArrestApplies, 1);
    CGenericGameStorage::_SaveDataToWorkBuffer(&GameState, 1);
    saveCopy(&TimeOfLastEvent, 4);
    for (int32 i = 0; i < NumAfterDeathStartPoints; ++i) {
        saveCopy(&AfterDeathStartPoints[i], 12);
        saveCopy(&AfterDeathStartPointOrientations[i], 4);
    }
    return true;
}

// 0x57F130
bool CGameLogic::Load() {
    CGenericGameStorage::_LoadDataFromWorkBuffer(&NumAfterDeathStartPoints,
                                                 4);
    CGenericGameStorage::_LoadDataFromWorkBuffer(&bPenaltyForDeathApplies, 1);
    CGenericGameStorage::_LoadDataFromWorkBuffer(&bPenaltyForArrestApplies,
                                                 1);
    CGenericGameStorage::_LoadDataFromWorkBuffer(&GameState, 1);
    CGenericGameStorage::_LoadDataFromWorkBuffer(&TimeOfLastEvent, 4);
    for (int32 i = 0; i < NumAfterDeathStartPoints; ++i) {
        CGenericGameStorage::_LoadDataFromWorkBuffer(
            &AfterDeathStartPoints[i], 12);
        CGenericGameStorage::_LoadDataFromWorkBuffer(
            &AfterDeathStartPointOrientations[i], 4);
    }
    return true;
}
