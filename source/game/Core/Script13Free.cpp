// Script13Free — see Script13Free.h for scope/status. Bodies
// follow the arm64 disassembly of the locked target build
// (SHA-256 12527bfd...c6af11) case by case; addresses/line
// numbers in comments are the original entry points and DWARF
// script13.cpp lines. Status: reversed, NOT verified on
// device. Claims are TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Canonical headers: RunningScript.h (CRunningScript layout +
// the two handler declarations), Vector.h (CVector). Other
// external classes are minimal declarations with exact
// signatures (mangling TERAMATI from PLT relocations); entity
// fields are reached by raw offset, noted where the meaning
// is known and left as offsets where it is not (BELUM
// TERBUKTI). Data globals use asm-labelled aliases with the
// original mangled names (GOT relocations TERAMATI).
#include "Script13Free.h"

#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <new>
#include <strings.h>

class CEntity;
class CObject;
class CPhysical;
class CVehicle;
class CVector2D;
enum eSaveTypes : int32;
enum HIDMapping : int32;
struct WidgetPosition {
    float x, y, w, h; // +0x00..+0x0C (TERAMATI case 2665)
};
VALIDATE_SIZE(WidgetPosition, 0x10);
VALIDATE_OFFSET(WidgetPosition, x, 0x00);
VALIDATE_OFFSET(WidgetPosition, h, 0x0C);

class CTask {
public:
    static void* operator new(std::size_t size);
    static void* operator new(std::size_t, void* p) { return p; }
    static void operator delete(void* p);
};
class CTaskComplexUseGoggles : public CTask {
public:
    CTaskComplexUseGoggles();
};
class CTaskComplexSignalAtPed : public CTask {
public:
    CTaskComplexSignalAtPed(CPed* ped, int32 a, uint8 b);
};
class CTaskComplexFollowNodeRoute : public CTask {
public:
    CTaskComplexFollowNodeRoute(int32 a, const CVector& pos,
                                float b, float c, float d, bool e,
                                int32 f, bool g);
};
class CTaskSimpleCarSetPedOut : public CTask {
public:
    CTaskSimpleCarSetPedOut(CVehicle* vehicle, int32 door, bool a);
    ~CTaskSimpleCarSetPedOut();
    bool ProcessPed(CPed* ped);
};
class CTaskManager {
public:
    CTask* FindActiveTaskByType(int32 type) const;
    void SetTask(CTask* task, int32 slot, bool a);
};
class CPedIntelligence {
public:
    class CTaskSimpleSwim* GetTaskSwim() const;
    class CTaskSimpleClimb* GetTaskClimb() const;
    class CTaskSimpleJetPack* GetTaskJetPack() const;
};
class CPed {
public:
    int32 Say(uint16 a, uint32 b, float c, uint8 d, uint8 e,
              uint8 f);
    void SayScript(int32 a, uint8 b, uint8 c, uint8 d);
    bool OurPedCanSeeThisEntity(CEntity* entity, bool a);
    void DisablePedSpeechForScriptSpeech(int16 a);
    void EnablePedSpeechForScriptSpeech();
    void TakeOffGoggles();
    void SetWeaponLockOnTarget(CEntity* entity);
};
class CPlayerPed : public CPed {
public:
    void ForceGroupToAlwaysFollow(bool a);
    void ForceGroupToNeverFollow(bool a);
};
class CAutomobile {
public:
    void NitrousControl(int8 a);
};
class CTrain {
public:
    static bool IsNextStationAllowed(CTrain* train);
    static void SkipToNextAllowedStation(CTrain* train);
};
class CPhysical {
public:
    bool GetHasCollidedWith(CEntity* entity);
};
class CCam {
public:
    void Process_FollowPed_SA(const CVector& pos, float a, float b,
                              float c, bool d);
    void Process_FollowCar_SA(const CVector& pos, float a, float b,
                              float c, bool d);
};
class CCarEnterExit {
public:
    static int32 ComputeTargetDoorToExit(const CVehicle& vehicle,
                                         const CPed& ped);
};
class CPedAttractorManager {
public:
    bool IsPedRegisteredWithEffect(CPed* ped) const;
};
class CPedGroupMembership {
public:
    int32 CountMembersExcludingLeader() const;
    void RemoveNFollowers(int32 count);
};
class CPedGroup;
class CPedGroups {
public:
    static CPedGroup* GetPedsGroup(const CPed* ped);
};
class CDecisionMakerTypes;
// Only the C2 (base-object) ctor exists in the target and
// case 2546 calls it directly (TERAMATI GOT relocation).
// Declared as a free function because an asm label on a ctor
// declaration is not honoured for the C1 symbol by every
// compiler; this pins the exact C2 symbol on host and arm64.
void CDecisionMakerTypesCtor(CDecisionMakerTypes* self)
    asm("_ZN19CDecisionMakerTypesC2Ev");
class CAudioEngine {
public:
    void ReportMissionAudioEvent(uint16 a, CPed* ped);
    void ReportMissionAudioEvent(uint16 a, CVehicle* vehicle);
    void AttachMissionAudioToPhysical(uint8 a, CPhysical* physical);
    void RetuneRadio(int8 station);
};
class CAEVehicleAudioEntity {
public:
    void EnableHelicoptor();
    void DisableHelicoptor();
};
class CMenuManager {
public:
    bool HasLanguageChanged();
};
class CMenuSystem {
public:
    static void SetColumnWidth(uint8 menu, uint8 column,
                               uint16 width);
    static void HighlightOneItem(uint8 menu, uint8 column,
                                 uint8 item);
    static uint8 GetCarColourFromGrid(uint8 a, uint8 b);
    static bool IsCarColourInGrid(uint8 a, uint8 b);
    static int8 FindCarColourFromGrid(uint8 a, uint8 b);
    static void SetActiveMenuItem(uint8 menu, int8 item);
};
class CText {
public:
    uint16* Get(const char* label);
};
class CFont {
public:
    static void SetFontStyle(uint8 style);
    static void SetScale(float scale);
    static float GetHeight(bool a);
    static float GetStringWidth(uint16* text, uint8 a, uint8 b);
};
class CMessages {
public:
    static void ClearThisBigPrintNow(uint32 a);
    static void GxtStringCopy(uint16* dst, uint16* src, uint16 max);
    static void InsertNumberInString(uint16* text, int32 a, int32 b,
                                     int32 c, int32 d, int32 e,
                                     int32 f, uint16* out);
    static void AddToPreviousBriefArray(const char* label,
                                        uint16* text, int32 a,
                                        int32 b, int32 c, int32 d,
                                        int32 e, int32 f,
                                        uint16* g);
};
class CHud {
public:
    static void SetZoneName(uint16* text, uint8 a);
    static void SetHelpMessage(const char* label, uint16* text,
                               bool a, bool b, bool c, uint32 d);
};
class CPad {
public:
    static CPad* GetPad(int32 pad);
};
class CTheScripts {
public:
    static int32 GetActualScriptThingIndex(int32 ref, uint8 type);
    static bool IsPlayerOnAMission();
};
class CScriptsForBrains {
public:
    void SwitchAllObjectBrainsWithThisID(int8 id, bool a);
};
class CConversations {
public:
    static void SetUpConversationNode(char* a, char* b, char* c,
                                      int32 d, int32 e, int32 f);
    static void DoneSettingUpConversation(bool a);
};
class CEntryExitManager {
public:
    static void EnableBurglaryHouses(bool a);
};
class CAEPedSpeechAudioEntity {
public:
    static void DisableAllPedSpeech();
    static void EnableAllPedSpeech();
};
class CWanted {
public:
    void ClearWantedLevelAndGoOnParole();
};
class CWorld {
public:
    static void UseDetonator(CEntity* entity);
};
class CPickups {
public:
    static int32 GetActualPickupIndex(int32 ref);
};
class CModelInfo {
public:
    static bool IsCarModel(int32 model);
};
class CStats {
public:
    static void IncrementStat(uint16 stat, float value);
    static int8 FindMostFavoriteRadioStation();
};
class CGangWars {
public:
    static bool GangWarFightingGoingOn();
};
class CGarages {
public:
    static void AllRespraysCloseOrOpen(bool a);
};
class CPopulation {
public:
    static void ManageAllPopulation();
};
class CTimer {
public:
    static void Stop();
    static void Update();
};
class CRenderer {
public:
    static void RequestObjectsInDirection(const CVector& pos,
                                          float angle, int32 a);
};
class CStreaming {
public:
    static void LoadScene(const CVector& pos);
    static void LoadAllRequestedModels(bool a);
};
class CRestart {
public:
    static void SetRespawnPointForDurationOfMission(CVector pos);
};
class CPointLights {
public:
    static void AddLight(uint8 type, CVector pos, CVector dir,
                         float radius, float r, float g, float b,
                         uint8 a, bool c, CEntity* entity);
};
class CTheCarGenerators {
public:
    static int32 CreateCarGenerator(float x, float y, float z,
                                    float heading, int32 model,
                                    int16 a, int16 b, uint8 c,
                                    uint8 d, uint8 e, uint16 f,
                                    uint16 g, uint8 h, uint8 i);
};
class CSpecialPlateHandler {
public:
    void Add(int32 generator, char* plate);
};
class CGameLogic {
public:
    static void DoWeaponStuffAtStartOf2PlayerGame(bool a);
    static void SetUpSkip(CVector pos, float heading, bool a,
                          CVehicle* vehicle, bool b);
    static bool IsSkipWaitingForScriptToFadeIn();
};
class C3dMarkers {
public:
    static int32 User3dMarkerSet(float x, float y, float z,
                                 int32 a);
    static void User3dMarkerDelete(int32 marker);
};
class CTaskComplexProstituteSolicit {
public:
    static void GetRidOfPlayerProstitute();
};
class CWeaponEffects {
public:
    static void ClearAllCrosshairs();
};
class CWidgetHelpText {
public:
    bool IsStringQueued(uint16* text);
};
class CHID {
public:
    static int32 GetInputType();
    static bool Implements(HIDMapping mapping);
    static bool IsPressed(HIDMapping mapping, float* a);
    static bool IsReleased(HIDMapping mapping);
};
class CTouchInterface {
public:
    enum WidgetIDs : int32;
    static bool IsTouched(WidgetIDs id, CVector2D* pos, int32 a);
    static bool IsReleased(WidgetIDs id, CVector2D* pos, int32 a);
    static bool IsDoubleTapped(WidgetIDs id, bool a, int32 b);
    static bool IsSwipedLeft(WidgetIDs id, int32 a);
    static bool IsSwipedRight(WidgetIDs id, int32 a);
    static float GetWidgetValue(WidgetIDs id);
    static void GetWidgetValue2(WidgetIDs id, float* a, float* b);
    static bool GetWidgetPosition(WidgetIDs id, float& a, float& b,
                                  float& c, float& d);
    static void SetWidgetValue(WidgetIDs id, float value);
    static void SetWidgetValue2(WidgetIDs id, float a, float b);
    static void SetWidgetValue3(WidgetIDs id, float a, float b,
                                float c);
    static void SetSliderRange(WidgetIDs id, float a, float b);
    static void AddWidgetFlag(WidgetIDs id, int32 flag);
    static void RemoveWidgetFlag(WidgetIDs id, int32 flag);
    static void AddButtonFlag(WidgetIDs id, int32 flag);
    static void RemoveButtonFlag(WidgetIDs id, int32 flag);
    static void SetEquippedItem(WidgetIDs id, int32 item);
    static void DeleteWidget(WidgetIDs id);
    static void SetWidgetTexture(WidgetIDs id, char* texture);
    static void SetWidgetInfo(WidgetIDs id, char* text, float a,
                              bool b, bool c, bool d, bool e,
                              int32 f);
    static void SetWidgetInfo2(WidgetIDs id, int32 a, int32 b,
                               int32 c, int32 d, char* e, char* f);
    static void CreateShopWidget(const char* name,
                                 const char** a, int32 b,
                                 WidgetPosition& pos, bool c);
};
CPed* FindPlayerPed(int32 player);
CVehicle* FindPlayerVehicle(int32 player, bool a);
CWanted* FindPlayerWanted(int32 player);
CPedAttractorManager* GetPedAttractorManager();
void CorrectAspect(float& a, float& b, float& c, float& d);
bool IsGameResuming(bool a);
void SaveGameForPause(eSaveTypes type, char* name);

// ---- data globals (asm aliases, original mangled names) ----
extern int32 ScriptParams[] asm("ScriptParams"); // 0xA001AC
extern char ext_RsGlobal[] asm("RsGlobal");      // width +8, height +0xC
extern char ext_TheCamera[] asm("TheCamera");
extern char ext_TheText[] asm("TheText");
extern char ext_AudioEngine[] asm("AudioEngine");
extern char ext_FrontEndMenuManager[] asm("FrontEndMenuManager");
extern char ext_MousePointerStateHelper[]
    asm("MousePointerStateHelper");
extern char ext_g_LoadMonitor[] asm("g_LoadMonitor"); // flag +0x1C
extern uint8 ext_gAllowScriptedFixedCameraCollision
    asm("gAllowScriptedFixedCameraCollision");
extern int32 ext_missionReplaySetting asm("missionReplaySetting");
extern int32 ext_IsOddJob asm("IsOddJob");
extern uint8 ext_SkipIntroCutscene asm("SkipIntroCutscene");
extern uint8 ext_DoMissionSkip asm("DoMissionSkip");
extern int32 ext_SkipToMissionNumber asm("SkipToMissionNumber");
extern int32 ext_SkipToMissionPage asm("SkipToMissionPage");
extern int32 ext_currentMissionPage asm("currentMissionPage");
extern int32 ext_currentSkipToMissionNumber
    asm("currentSkipToMissionNumber");
extern int32 ext_numMissions[] asm("numMissions");
extern char ext_missionLabel[] asm("missionLabel"); // slot stride 0x1000, label stride 0x10
extern char ext_mod_HandlingManager[] asm("mod_HandlingManager");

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

extern char ext_players[] asm("_ZN6CWorld7PlayersE"); // stride 0x1D8, ped +0x00
extern uint8 ext_playerInFocus asm("_ZN6CWorld13PlayerInFocusE");
extern char ext_pedGroups[] asm("_ZN10CPedGroups9ms_groupsE"); // 0x4A0
extern char ext_usedObjectArray[]
    asm("_ZN11CTheScripts15UsedObjectArrayE"); // stride 0x1C, model +0x18
extern void* ext_modelInfoPtrs[]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
extern char ext_scriptSearchLightArray[]
    asm("_ZN11CTheScripts22ScriptSearchLightArrayE"); // stride 0x98
extern char ext_introTextLines[]
    asm("_ZN11CTheScripts14IntroTextLinesE"); // stride 0x44
extern uint16 ext_numberOfIntroTextLines
    asm("_ZN11CTheScripts31NumberOfIntroTextLinesThisFrameE");
extern uint8 ext_bDisplayNonMiniGameHelpMessages
    asm("_ZN11CTheScripts31bDisplayNonMiniGameHelpMessagesE");
extern uint8 ext_bAddNextMessageToPreviousBriefs
    asm("_ZN11CTheScripts31bAddNextMessageToPreviousBriefsE");
extern uint8 ext_bMiniGameInProgress
    asm("_ZN11CTheScripts19bMiniGameInProgressE");
extern uint8 ext_bDrawSubtitlesBeforeFade
    asm("_ZN11CTheScripts24bDrawSubtitlesBeforeFadeE");
extern uint8 ext_bDrawOddJobTitleBeforeFade
    asm("_ZN11CTheScripts26bDrawOddJobTitleBeforeFadeE");
extern int32 ext_bDrawCrossHair asm("_ZN11CTheScripts14bDrawCrossHairE");
extern char ext_scriptsForBrains[]
    asm("_ZN11CTheScripts16ScriptsForBrainsE");
extern char ext_carGeneratorArray[]
    asm("_ZN17CTheCarGenerators17CarGeneratorArrayE"); // stride 0x20
extern char ext_specialPlateHandler[]
    asm("_ZN17CTheCarGenerators21m_SpecialPlateHandlerE");
extern char ext_aPickUps[] asm("_ZN8CPickups8aPickUpsE"); // stride 0x24, count 620
extern void* ext_widgets[] asm("_ZN15CTouchInterface10m_pWidgetsE");
extern char ext_settings[] asm("_ZN14MobileSettings8settingsE");
extern char ext_newMouseControllerState[]
    asm("_ZN4CPad23NewMouseControllerStateE");
extern uint8 ext_bScriptForceDisplayWithCounters
    asm("_ZN4CHud31bScriptForceDisplayWithCountersE");
extern uint8 ext_bAircraftCarrierSamSiteDisabled
    asm("_ZN7CObject31bAircraftCarrierSamSiteDisabledE");
extern uint8 ext_bMilitaryZonesDisabled
    asm("_ZN10CCullZones22bMilitaryZonesDisabledE");
extern uint8 ext_noResprays asm("_ZN8CGarages10NoRespraysE");
extern uint8 ext_bScriptCoopGameGoingOn
    asm("_ZN10CGameLogic22bScriptCoopGameGoingOnE");
extern uint8 ext_ms_bTakePhoto asm("_ZN7CWeapon13ms_bTakePhotoE");
extern int32 ext_m_nTakePhotoFrames
    asm("_ZN7CWeapon18m_nTakePhotoFramesE");
extern uint8 ext_m_bSavePhotoFromScript
    asm("_ZN12CPostEffects22m_bSavePhotoFromScriptE");
extern uint8 ext_ms_forceVehicleLightsOff
    asm("_ZN8CVehicle24ms_forceVehicleLightsOffE");
extern float ext_ms_fRailTrackResistance
    asm("_ZN8CVehicle23ms_fRailTrackResistanceE");
extern float ext_ms_fRailTrackResistanceDefault
    asm("_ZN8CVehicle30ms_fRailTrackResistanceDefaultE");
extern void* ext_m_pPedDecisionTypes
    asm("_ZN19CDecisionMakerTypes19m_pPedDecisionTypesE");
extern uint8 ext_m_bIsActive[]
    asm("_ZN19CDecisionMakerTypes11m_bIsActiveE");
extern void* ext_m_aCheatFunctions[]
    asm("_ZN6CCheat17m_aCheatFunctionsE");
extern uint8 ext_m_aCheatsActive[] asm("_ZN6CCheat15m_aCheatsActiveE");
extern int32 ext_ms_iDefaultTime
    asm("_ZN27CTaskComplexFollowNodeRoute15ms_iDefaultTimeE");
extern float ext_ms_fSlowDownDistance
    asm("_ZN27CTaskComplexFollowNodeRoute20ms_fSlowDownDistanceE");
extern float ext_ms_fFollowNodeThresholdHeightChange
    asm("_ZN27CTaskComplexFollowNodeRoute35ms_fFollowNodeThresholdHeightChangeE");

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
void SetPos(void* entity, const CVector& pos) {
    void* mat = Field<void*>(entity, 0x18);
    if (mat)
        Field<CVector>(mat, 0x30) = pos;
    else
        Field<CVector>(entity, 0x08) = pos;
}

// Virtual call through the vtable slot at byte offset `slot`
// (TERAMATI blr sites; slot meaning BELUM TERBUKTI).
template <typename R, typename... A>
R VCall(void* obj, std::size_t slot, A... args) {
    auto fn = reinterpret_cast<R (*)(void*, A...)>(
        Field<void**>(obj, 0)[slot / 8]);
    return fn(obj, args...);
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
CObject* ObjectAt(int32 handle) {
    return PoolAt<CObject>(ext_objectPool, handle, 0x220);
}
// Handle for a pool element pointer (pool.h:386-388 inlined
// division by stride, generation byte in the low 8 bits).
int32 PoolHandle(PoolView* pool, const void* elem, int32 stride) {
    std::size_t index =
        (static_cast<const uint8*>(elem) - pool->objects) / stride;
    return static_cast<int32>((index << 8) | pool->flags[index]);
}

// Model index from a script model parameter: negative means
// UsedObjectArray[-model].modelIndex (stride 0x1C, +0x18).
int32 UsedObjectModel(int32 model) {
    if (model >= 0)
        return model;
    return Field<int32>(ext_usedObjectArray,
                        static_cast<std::size_t>(-model) * 0x1C +
                            0x18);
}

// CWorld::Players[index] (stride 0x1D8); ped pointer at +0x00.
char* PlayerInfo(int32 index) {
    return ext_players + static_cast<std::size_t>(index) * 0x1D8;
}
CPed* PlayerPedAt(int32 index) {
    return Field<CPed*>(PlayerInfo(index), 0);
}

// Single-bit insert (bfi) into a field, value taken & 1 or
// != 0 exactly as each case does it.
void SetBit64(void* base, std::size_t off, int bit, uint64 value) {
    uint64& field = Field<uint64>(base, off);
    field = (field & ~(uint64(1) << bit)) |
            ((value & 1) << bit);
}
void SetBit32(void* base, std::size_t off, int bit, uint32 value) {
    uint32& field = Field<uint32>(base, off);
    field = (field & ~(uint32(1) << bit)) |
            ((value & 1) << bit);
}
void SetBit16(void* base, std::size_t off, int bit, uint32 value) {
    uint16& field = Field<uint16>(base, off);
    field = static_cast<uint16>((field & ~(1u << bit)) |
                                ((value & 1) << bit));
}
void SetBit8(void* base, std::size_t off, int bit, uint32 value) {
    uint8& field = Field<uint8>(base, off);
    field = static_cast<uint8>((field & ~(1u << bit)) |
                               ((value & 1) << bit));
}

} // namespace

// 0x409FA8, script13.cpp:53. Switch at line 65.
int8 CRunningScript::ProcessCommands2500To2599(int32 commandId) {
    auto cmp = [this](uint32 result) {
        UpdateCompareFlag(static_cast<uint8>(result));
    };
    switch (commandId) {
    case 2500: { // :69
        CollectParameters(2);
        // Unchecked vehicle; bit 54 of +0x568 = P1 & 1.
        SetBit64(VehicleAt(P(0)), 0x568, 54,
                 static_cast<uint32>(P(1)));
        return 0;
    }
    case 2501: { // :84
        CollectParameters(1);
        cmp(GetPedAttractorManager()->IsPedRegisteredWithEffect(
                GetPed(P(0))) &
            1);
        return 0;
    }
    // 2502: no case, returns 0 (default epilogue).
    case 2503: { // :135
        CollectParameters(2);
        CPed* ped = PlayerPedAt(P(0));
        int32 saved = Field<int32>(ped, 0x630);
        VCall<void>(ped, 0x48);
        Field<uint16>(ped, 0x32) = 0xFFFF;
        VCall<void>(ped, 0x30, P(1));
        Field<int32>(ped, 0x630) = saved;
        return 0;
    }
    case 2504: // MobileSettings.h:149
        cmp(static_cast<uint32>(Field<int32>(ext_settings, 0x3D0)));
        return 0;
    case 2505: { // :168
        CollectParameters(2);
        CPed* ped = GetPed(P(0));
        CVehicle* vehicle = GetVehicle(P(1));
        CVector pos = PosRef(ped); // derefs ped even if nullptr
        int32 door =
            CCarEnterExit::ComputeTargetDoorToExit(*vehicle, *ped);
        alignas(16) char taskBuf[0x40];
        auto* task = new (taskBuf)
            CTaskSimpleCarSetPedOut(vehicle, door, false);
        task->ProcessPed(ped);
        SetPos(ped, pos);
        task->~CTaskSimpleCarSetPedOut();
        return 0;
    }
    case 2506: { // :190
        CollectParameters(6);
        // Unchecked object; bits of +0x64 from P1..P5 (& 1 each):
        // 18,19,23,20,21; other bits of the mask preserved.
        CObject* object = ObjectAt(P(0));
        uint32& field = Field<uint32>(object, 0x64);
        field &= ~0xBC0000u;
        SetBit32(object, 0x64, 18, static_cast<uint32>(P(1)));
        SetBit32(object, 0x64, 19, static_cast<uint32>(P(2)));
        SetBit32(object, 0x64, 23, static_cast<uint32>(P(3)));
        SetBit32(object, 0x64, 20, static_cast<uint32>(P(4)));
        SetBit32(object, 0x64, 21, static_cast<uint32>(P(5)));
        return 0;
    }
    case 2507: { // :209
        CollectParameters(2);
        cmp(reinterpret_cast<CPhysical*>(GetVehicle(P(0)))
                ->GetHasCollidedWith(
                    reinterpret_cast<CEntity*>(GetVehicle(P(1)))) &
            1);
        return 0;
    }
    case 2508: { // :229
        CollectParameters(2);
        CObject* object = GetObject(P(0));
        // Model index int16 at +0x32; nullptr dereferenced.
        cmp(UsedObjectModel(P(1)) == Field<int16>(object, 0x32));
        return 0;
    }
    case 2509: // no case body: returns -1 like out of range
    case 2510:
        return -1;
    case 2511: { // :268
        CollectParameters(2);
        SetBit16(VehicleAt(P(0)), 0x770, 9, P(1) != 0);
        return 0;
    }
    case 2512: { // :283
        CollectParameters(1);
        CVehicle* vehicle = GetVehicle(P(0)); // dereferenced below
        int32 field = Field<int32>(vehicle, 0x734);
        if (field == 0)
            cmp(Field<uint8>(vehicle, 0xB94) == 4);
        else if (field != 9)
            cmp(0);
        else
            cmp(Field<uint8>(vehicle, 0xA08) == 4);
        return 0;
    }
    case 2513: // :312
        CollectParameters(1);
        cmp(CPickups::GetActualPickupIndex(P(0)) != -1);
        return 0;
    case 2514: // :323
        CollectParameters(1);
        Field<uint8>(ext_g_LoadMonitor, 0x1C) = P(0) != 0;
        return 0;
    // 2515: no case.
    case 2516: // :350
        FindPlayerWanted(-1)->ClearWantedLevelAndGoOnParole();
        return 0;
    case 2517: { // :358
        CollectParameters(5);
        CPed* ped = GetPed(P(0));
        int32 said = ped->Say(static_cast<uint16>(P(1)), 0, 1.0f,
                              static_cast<uint8>(P(2)),
                              static_cast<uint8>(P(3)),
                              static_cast<uint8>(P(4)));
        P(0) = static_cast<int16>(said);
        StoreParameters(1);
        return 0;
    }
    case 2518: { // :378
        CollectParameters(5);
        GetPed(P(0))->SayScript(P(1), static_cast<uint8>(P(2)),
                                static_cast<uint8>(P(3)),
                                static_cast<uint8>(P(4)));
        return 0;
    }
    case 2519: { // :392
        CollectParameters(2);
        void* info = Field<void*>(PlayerPedAt(P(0)), 0x540);
        Field<uint8>(info, 0xA2) = P(1) != 0;
        return 0;
    }
    case 2520: // :407 collect only, no other effect (quirk)
        CollectParameters(1);
        return 0;
    case 2521: // :416
        CWorld::UseDetonator(
            reinterpret_cast<CEntity*>(FindPlayerPed(-1)));
        return 0;
    case 2522: { // :422
        CollectParameters(3);
        // Scan 620 pickups (stride 0x24); type byte at +0x20
        // must be 8; compressed int16 coords at +0x14 scaled by
        // 0.125; compare 1 when within 0.5 of (F0,F1,F2).
        for (int32 i = 0; i < 620; i++) {
            char* pickup = ext_aPickUps + i * 0x24;
            if (Field<uint8>(pickup, 0x20) != 8)
                continue;
            float dx = -F(1) +
                       0.125f * Field<int16>(pickup, 0x16);
            float dy = -F(2) +
                       0.125f * Field<int16>(pickup, 0x18);
            float dz = F(0) -
                       0.125f * Field<int16>(pickup, 0x14);
            float dist = std::sqrt(dx * dx + dy * dy + dz * dz);
            if (dist < 0.5f) {
                cmp(1);
                return 0;
            }
        }
        cmp(0);
        return 0;
    }
    case 2523: { // :454
        CollectParameters(3);
        float width = static_cast<float>(Field<int32>(ext_RsGlobal, 8)) /
                      640.0f *
                      static_cast<float>(
                          static_cast<uint16>(P(2)));
        CMenuSystem::SetColumnWidth(
            static_cast<uint8>(P(0)), static_cast<uint8>(P(1)),
            static_cast<uint16>(static_cast<int32>(width)));
        return 0;
    }
    // 2524: no case.
    case 2525: { // :489
        CollectParameters(1);
        CPed* player = FindPlayerPed(-1);
        void* info = Field<void*>(player, 0x540);
        int32 groupIndex = Field<int32>(info, 0x4C);
        auto* membership = reinterpret_cast<CPedGroupMembership*>(
            ext_pedGroups + groupIndex * 0x4A0 + 0x10);
        int32 count = membership->CountMembersExcludingLeader();
        player = FindPlayerPed(-1);
        info = Field<void*>(player, 0x540);
        int32 remove = count - Field<uint8>(info, 0x57) - P(0);
        if (remove >= 1)
            membership->RemoveNFollowers(remove);
        return 0;
    }
    case 2526: { // :505
        CollectParameters(1);
        CPed* ped = GetPed(P(0)); // dereferenced below
        void* intelligence = Field<void*>(ped, 0x538);
        auto* taskManager = reinterpret_cast<CTaskManager*>(
            static_cast<uint8*>(intelligence) + 8);
        if (!taskManager->FindActiveTaskByType(0x2BD) &&
            !taskManager->FindActiveTaskByType(0x2BC)) {
            cmp(0);
            return 0;
        }
        cmp(taskManager->FindActiveTaskByType(0x320) == nullptr);
        return 0;
    }
    case 2527: // returns -1 like out of range
        return -1;
    case 2528: { // :536
        CollectParameters(5);
        CGameLogic::SetUpSkip(CVector(F(0), F(1), F(2)), F(3),
                              false, GetVehicle(P(4)), false);
        return 0;
    }
    case 2529: { // :558
        CollectParameters(1);
        void* modelInfo = ext_modelInfoPtrs[P(0)];
        uint8 handlingIndex = Field<uint8>(modelInfo, 0x7A);
        P(0) = Field<int32>(ext_mod_HandlingManager,
                            handlingIndex * 0xE0 + 0xEC);
        StoreParameters(1);
        return 0;
    }
    case 2530: { // :574
        CollectParameters(12);
        float z = F(2) > -100.0f ? F(2) + 0.015f : F(2);
        int32 generator = CTheCarGenerators::CreateCarGenerator(
            F(0), F(1), z, F(3), P(4), static_cast<int16>(P(5)),
            static_cast<int16>(P(6)), static_cast<uint8>(P(7)),
            static_cast<uint8>(P(8)), static_cast<uint8>(P(9)),
            static_cast<uint16>(P(10)),
            static_cast<uint16>(P(11)), 0, 1);
        char plate[16];
        ReadTextLabelFromScript(plate, 9);
        for (int i = 0; i < 8; i++)
            if (plate[i] == '_' || plate[i] == '\0')
                plate[i] = ' ';
        plate[8] = '\0';
        reinterpret_cast<CSpecialPlateHandler*>(
            ext_specialPlateHandler)
            ->Add(generator, plate);
        P(0) = generator;
        StoreParameters(1);
        return 0;
    }
    case 2531: { // :632
        CollectParameters(1);
        cmp((Field<uint16>(VehicleAt(P(0)), 0x770) >> 6) & 1);
        return 0;
    }
    case 2532: // :648
        CollectParameters(1);
        ext_bAircraftCarrierSamSiteDisabled = P(0) == 0;
        return 0;
    case 2533: { // :663
        CollectParameters(7);
        // Colour params P3..P5 are ints scaled by 1/255 (scvtf).
        CPointLights::AddLight(
            0, CVector(F(0), F(1), F(2)), CVector(0, 0, 0), F(6),
            static_cast<float>(P(3)) / 255.0f,
            static_cast<float>(P(4)) / 255.0f,
            static_cast<float>(P(5)) / 255.0f, 0, true, nullptr);
        return 0;
    }
    case 2534: // :688
        CollectParameters(1);
        CEntryExitManager::EnableBurglaryHouses(P(0) != 0);
        return 0;
    case 2535: { // :698
        CollectParameters(1);
        CPad* pad = CPad::GetPad(P(0));
        cmp(1 & ~(Field<uint16>(pad, 0x110) >> 5));
        return 0;
    }
    case 2536: { // :722
        CollectParameters(1);
        P(0) = Field<uint8>(PedAt(P(0)), 0x4B);
        StoreParameters(1);
        return 0;
    }
    case 2537: // :737
        CollectParameters(1);
        reinterpret_cast<CAutomobile*>(GetVehicle(P(0)))
            ->NitrousControl(1);
        return 0;
    // 2538: no case.
    case 2539: { // :768
        CollectParameters(2);
        CPed* ped = PlayerPedAt(P(0));
        if (P(1) == 0) {
            ped->TakeOffGoggles();
            return 0;
        }
        if (!Field<void*>(ped, 0x660))
            return 0;
        void* intelligence = Field<void*>(ped, 0x538);
        if (Field<void*>(intelligence, 0x20))
            return 0;
        void* mem = CTask::operator new(0x18);
        auto* task = new (mem) CTaskComplexUseGoggles();
        reinterpret_cast<CTaskManager*>(
            static_cast<uint8*>(intelligence) + 8)
            ->SetTask(task, 3, false);
        void* info = Field<void*>(ped, 0x540);
        if (info)
            Field<uint8>(info, 0xA1) = 1;
        return 0;
    }
    case 2540: // :799
        CollectParameters(1);
        ext_gAllowScriptedFixedCameraCollision = P(0) != 0;
        return 0;
    case 2541: { // :810
        CollectParameters(2);
        cmp(GetPed(P(0))->OurPedCanSeeThisEntity(
                reinterpret_cast<CEntity*>(GetPed(P(1))), false) &
            1);
        return 0;
    }
    case 2542: // :830 raw byte store
        CollectParameters(1);
        ext_bScriptForceDisplayWithCounters =
            static_cast<uint8>(P(0));
        return 0;
    case 2543: // :840
        CollectParameters(4);
        Field<int32>(ext_TheCamera, 0xD68) = P(0);
        Field<int32>(ext_TheCamera, 0xD6C) = P(1);
        Field<int32>(ext_TheCamera, 0xD70) = P(2);
        Field<int32>(ext_TheCamera, 0xD74) = P(3);
        return 0;
    case 2544: // camera.h:1043
        Field<int32>(ext_TheCamera, 0xD68) = -1;
        Field<float>(ext_TheCamera, 0xD6C) = 1.0f;
        Field<float>(ext_TheCamera, 0xD70) = 1.0f;
        Field<int32>(ext_TheCamera, 0xD74) = 0;
        return 0;
    case 2545: { // :865
        CollectParameters(2);
        CPed* ped = GetPed(P(0));
        reinterpret_cast<CAudioEngine*>(ext_AudioEngine)
            ->ReportMissionAudioEvent(static_cast<uint16>(P(1)),
                                      ped);
        return 0;
    }
    case 2546: { // :881
        CollectParameters(1);
        int32 index =
            CTheScripts::GetActualScriptThingIndex(P(0), 7);
        if (static_cast<uint32>(index) > 0x13) {
            cmp(0);
            return 0;
        }
        if (!ext_m_pPedDecisionTypes) {
            void* mem = operator new(0xF1C0);
            auto* types =
                static_cast<CDecisionMakerTypes*>(mem);
            CDecisionMakerTypesCtor(types);
            ext_m_pPedDecisionTypes = types;
        }
        cmp(ext_m_bIsActive[index]);
        return 0;
    }
    // 2547: no case.
    case 2548: // :963
        CollectParameters(2);
        SetBit64(PedAt(P(0)), 0x58C, 47, P(1) != 0);
        return 0;
    case 2549: // :977
        CollectParameters(1);
        if (P(0) != 0)
            CAEPedSpeechAudioEntity::DisableAllPedSpeech();
        else
            CAEPedSpeechAudioEntity::EnableAllPedSpeech();
        return 0;
    case 2550: // :994
        CollectParameters(2);
        SetBit64(PedAt(P(0)), 0x58C, 49, P(1) != 0);
        return 0;
    case 2551: { // :1009
        CollectParameters(2);
        CVehicle* vehicle = GetVehicle(P(0));
        reinterpret_cast<CAudioEngine*>(ext_AudioEngine)
            ->ReportMissionAudioEvent(static_cast<uint16>(P(1)),
                                      vehicle);
        return 0;
    }
    case 2552: // :1024
        CGameLogic::DoWeaponStuffAtStartOf2PlayerGame(true);
        return 0;
    // 2553: no case.
    case 2554: // :1051
        cmp(Field<uint8>(CPad::GetPad(0), 0x113) == 1);
        return 0;
    case 2555: { // :1068
        int8 value = Field<int8>(ext_FrontEndMenuManager, 0x48);
        P(0) = value > 4 ? 0 : value;
        StoreParameters(1);
        return 0;
    }
    case 2556: { // :1079
        CollectParameters(1);
        CObject* object = GetObject(P(0));
        cmp(VCall<int32>(object, 0x70, 0) & 1);
        return 0;
    }
    case 2557: { // :1092
        char label[16];
        ReadTextLabelFromScript(label, 8);
        uint16* text =
            reinterpret_cast<CText*>(ext_TheText)->Get(label);
        P(0) = static_cast<int32>(
            CFont::GetStringWidth(text, 1, 1));
        StoreParameters(1);
        return 0;
    }
    case 2558: { // :1105
        CollectParameters(1);
        CVehicle* vehicle = VehicleAt(P(0));
        if (!(Field<uint8>(vehicle, 0x4BA) & 2))
            return 0;
        if (Field<int32>(vehicle, 0x734) != 0)
            return 0;
        Field<uint16>(vehicle, 0xA88) = 0;
        return 0;
    }
    case 2559: // :1121
        CollectParameters(3);
        CRestart::SetRespawnPointForDurationOfMission(
            CVector(F(0), F(1), F(2)));
        return 0;
    // 2560: no case.
    case 2561: // :1156
        CollectParameters(1);
        cmp(CModelInfo::IsCarModel(P(0)) & 0xFF ? 1 : 0);
        return 0;
    case 2562: { // :1174
        CollectParameters(2);
        int32 index =
            CTheScripts::GetActualScriptThingIndex(P(0), 2);
        if (index < 0)
            return 0;
        Field<uint8>(ext_scriptSearchLightArray,
                     index * 0x98 + 2) =
            static_cast<uint8>(P(1));
        return 0;
    }
    case 2563: // :1192
        cmp(CGangWars::GangWarFightingGoingOn() & 1);
        return 0;
    // 2564, 2565: no case.
    case 2566: // :1245
        CollectParameters(1);
        cmp(CTrain::IsNextStationAllowed(
                reinterpret_cast<CTrain*>(GetVehicle(P(0)))) &
            1);
        return 0;
    case 2567: // :1261
        CollectParameters(1);
        CTrain::SkipToNextAllowedStation(
            reinterpret_cast<CTrain*>(GetVehicle(P(0))));
        return 0;
    case 2568: { // :1277
        char label[16];
        ReadTextLabelFromScript(label, 8);
        uint16* text =
            reinterpret_cast<CText*>(ext_TheText)->Get(label);
        CollectParameters(1);
        uint16 buf[512];
        CMessages::InsertNumberInString(text, P(0), -1, -1, -1,
                                        -1, -1, buf);
        char* line = ext_introTextLines +
                     ext_numberOfIntroTextLines * 0x44;
        CFont::SetFontStyle(
            static_cast<uint8>(Field<int32>(line, 0x28)));
        float height =
            static_cast<float>(Field<int32>(ext_RsGlobal, 0xC));
        CFont::SetScale(Field<float>(line, 4) * (height / 448.0f) *
                        0.5f);
        P(0) = static_cast<int32>(
            CFont::GetStringWidth(buf, 1, 1));
        StoreParameters(1);
        return 0;
    }
    case 2569: { // :1300
        CollectParameters(2);
        CPed* ped = GetPed(P(0));
        if (P(1) != 0) {
            if (ped)
                ped->DisablePedSpeechForScriptSpeech(0);
        } else if (ped) {
            ped->EnablePedSpeechForScriptSpeech();
        }
        return 0;
    }
    case 2570: // :1331
        CollectParameters(2);
        SetBit32(ObjectAt(P(0)), 0x1A4, 24,
                 static_cast<uint32>(P(1)));
        return 0;
    case 2571: { // :1346
        CollectParameters(4);
        CVector pos(F(0), F(1), F(2));
        CTimer::Stop();
        CRenderer::RequestObjectsInDirection(
            pos, F(3) * 3.1415927f / 180.0f, 32);
        CStreaming::LoadScene(pos);
        CTimer::Update();
        return 0;
    }
    case 2572: { // :1365
        CollectParameters(1);
        void* intelligence =
            Field<void*>(PlayerPedAt(P(0)), 0x538);
        cmp(reinterpret_cast<CPedIntelligence*>(intelligence)
                ->GetTaskJetPack() != nullptr);
        return 0;
    }
    // 2573: no case.
    case 2574: // :1402
        CollectParameters(1);
        CMessages::ClearThisBigPrintNow(
            static_cast<uint32>(P(0) - 1));
        return 0;
    case 2575: // :1414
        cmp(static_cast<uint32>(
            reinterpret_cast<CMenuManager*>(ext_FrontEndMenuManager)
                ->HasLanguageChanged()));
        return 0;
    case 2576: // :1422 int param converted with scvtf
        CollectParameters(2);
        CStats::IncrementStat(static_cast<uint16>(P(0)),
                              static_cast<float>(P(1)));
        return 0;
    case 2577: // :1433
        CollectParameters(3);
        Field<uint8>(VehicleAt(P(0)), 0x576) =
            static_cast<uint8>(P(1));
        Field<uint8>(VehicleAt(P(0)), 0x577) =
            static_cast<uint8>(P(2));
        return 0;
    case 2578: { // :1451
        CollectParameters(1);
        CVehicle* vehicle = VehicleAt(P(0));
        P(0) = Field<uint8>(vehicle, 0x576);
        P(1) = Field<uint8>(vehicle, 0x577);
        StoreParameters(2);
        return 0;
    }
    case 2579: // :1467
        CPopulation::ManageAllPopulation();
        return 0;
    case 2580: // :1474
        CollectParameters(1);
        ext_noResprays = P(0) != 0;
        CGarages::AllRespraysCloseOrOpen(P(0) == 0);
        return 0;
    case 2581: { // :1484
        CollectParameters(1);
        CVehicle* vehicle = GetVehicle(P(0)); // dereferenced
        uint64& field = Field<uint64>(vehicle, 0x568);
        if (field & (uint64(1) << 56)) {
            field &= ~(uint64(1) << 56);
            cmp(1);
        } else {
            cmp(0);
        }
        return 0;
    }
    case 2582: { // :1504
        CollectParameters(2);
        CVehicle* vehicle = GetVehicle(P(1));
        reinterpret_cast<CAudioEngine*>(ext_AudioEngine)
            ->AttachMissionAudioToPhysical(
                static_cast<uint8>(P(0) + 255),
                reinterpret_cast<CPhysical*>(vehicle));
        return 0;
    }
    case 2583: { // :1520
        CollectParameters(2);
        char* generator = ext_carGeneratorArray +
                          static_cast<uint16>(P(0)) * 0x20;
        SetBit8(generator, 0xD, 3, P(1) != 0);
        return 0;
    }
    case 2584: { // :1536
        char label1[16], label2[16], label3[16];
        ReadTextLabelFromScript(label1, 8);
        ReadTextLabelFromScript(label2, 8);
        ReadTextLabelFromScript(label3, 8);
        CollectParameters(3);
        CConversations::SetUpConversationNode(label1, label2,
                                              label3, -P(0), -P(1),
                                              -P(2));
        return 0;
    }
    case 2585: { // :1551
        char label[16];
        ReadTextLabelFromScript(label, 8);
        uint16* text =
            reinterpret_cast<CText*>(ext_TheText)->Get(label);
        CHud::SetZoneName(text, 1);
        return 0;
    }
    case 2586: // :1562
        PlayAnimScriptCommand(2586);
        return 0;
    case 2587: { // :1569
        CollectParameters(2);
        CPed* pedA = GetPed(P(0)); // dereferenced below
        CPed* pedB = GetPed(P(1));
        void* physA = (Field<uint8>(pedA, 0x585) & 1)
                          ? Field<void*>(pedA, 0x708)
                          : nullptr;
        void* physB = (Field<uint8>(pedB, 0x585) & 1)
                          ? Field<void*>(pedB, 0x708)
                          : nullptr;
        auto collided = [](void* a, void* b) {
            return reinterpret_cast<CPhysical*>(a)
                       ->GetHasCollidedWith(
                           reinterpret_cast<CEntity*>(b)) &
                   1;
        };
        if (physA && physB) {
            if (collided(physA, physB))
                cmp(1);
            else
                cmp(collided(physB, physA));
        } else if (physA) {
            cmp(collided(pedB, physA));
        } else if (physB) {
            cmp(collided(pedA, physB));
        } else {
            cmp(collided(pedA, pedB));
        }
        return 0;
    }
    case 2588: { // :1629
        CollectParameters(2);
        CVehicle* vehicle = GetVehicle(P(0));
        auto* audio = reinterpret_cast<CAEVehicleAudioEntity*>(
            static_cast<uint8*>(static_cast<void*>(vehicle)) +
            0x198);
        if (P(1) != 0)
            audio->EnableHelicoptor();
        else
            audio->DisableHelicoptor();
        return 0;
    }
    case 2589: { // :1650
        CollectParameters(2);
        void* mem = CTask::operator new(0x28);
        auto* task = new (mem)
            CTaskComplexSignalAtPed(GetPed(P(1)), -1, 0);
        GivePedScriptedTask(P(0), task, 2589);
        return 0;
    }
    case 2590: // :1667
        CollectParameters(1);
        ext_ms_bTakePhoto = 1;
        ext_m_nTakePhotoFrames = 2;
        ext_m_bSavePhotoFromScript = P(0) != 0;
        return 0;
    case 2591: // :1678
        CollectParameters(2);
        CStats::IncrementStat(static_cast<uint16>(P(0)), F(1));
        return 0;
    case 2592: { // :1691
        CollectParameters(2);
        auto* player =
            reinterpret_cast<CPlayerPed*>(FindPlayerPed(P(0)));
        player->ForceGroupToAlwaysFollow(P(1) != 0);
        return 0;
    }
    case 2593: // :1704
        CollectParameters(2);
        SetBit64(VehicleAt(P(0)), 0x568, 57,
                 static_cast<uint32>(P(1)));
        return 0;
    case 2594: { // :1722
        CollectParameters(4);
        CVehicle* vehicle = GetVehicle(P(1)); // dereferenced
        uint8 colour = CMenuSystem::GetCarColourFromGrid(
            static_cast<uint8>(P(0)), static_cast<uint8>(P(3)));
        Field<uint8>(vehicle, P(2) == 1 ? 0x574 : 0x575) = colour;
        return 0;
    }
    case 2595: // :1753
        CollectParameters(3);
        CMenuSystem::HighlightOneItem(static_cast<uint8>(P(0)),
                                      static_cast<uint8>(P(1)),
                                      static_cast<uint8>(P(2)));
        return 0;
    case 2596: // :1766
        CollectParameters(1);
        ext_bMilitaryZonesDisabled = P(0) != 0;
        return 0;
    case 2597: { // :1775
        CollectParameters(2);
        uint8 camIndex = Field<uint8>(ext_TheCamera, 0x5F);
        char* cam = ext_TheCamera + camIndex * 0x228;
        uint16 mode = Field<uint16>(cam, 0x186);
        Field<int32>(cam, 0x1FC) = P(0);
        Field<int32>(cam, 0x20C) = P(1);
        auto* camObj = reinterpret_cast<CCam*>(cam + 0x178);
        if (mode == 4) {
            camObj->Process_FollowPed_SA(
                PosRef(FindPlayerPed(-1)), 0, 0, 0, true);
            return 0;
        }
        if (!FindPlayerVehicle(-1, false))
            return 0;
        camIndex = Field<uint8>(ext_TheCamera, 0x5F);
        cam = ext_TheCamera + camIndex * 0x228;
        mode = Field<uint16>(cam, 0x186);
        if (mode > 22 || !((1u << mode) & 0x440008u))
            return 0;
        reinterpret_cast<CCam*>(cam + 0x178)
            ->Process_FollowCar_SA(
                PosRef(FindPlayerVehicle(-1, false)), 0, 0, 0,
                true);
        return 0;
    }
    case 2598: // :1797
        reinterpret_cast<CAudioEngine*>(ext_AudioEngine)
            ->RetuneRadio(CStats::FindMostFavoriteRadioStation());
        return 0;
    case 2599: // :1808
        CollectParameters(2);
        SetBit64(PedAt(P(0)), 0x58C, 51, P(1) != 0);
        return 0;
    default:
        if (commandId >= 2500 && commandId <= 2599)
            return 0; // in-range opcode with no case
        return -1;
    }
}

// 0x40BD74, script13.cpp:1826. Switch at line 1847; range
// check allows 2600..2704 (quirk, see header).
int8 CRunningScript::ProcessCommands2600To2699(int32 commandId) {
    static int32 nDebugInt32;       // 0xA0026C, case 2640
    static int32 currentMissionSlot; // 0xA00270, case 2652
    auto cmp = [this](uint32 result) {
        UpdateCompareFlag(static_cast<uint8>(result));
    };
    switch (commandId) {
    case 2600: { // :1851
        CollectParameters(2);
        CPed* ped = GetPed(P(0));
        if (!ped)
            return 0;
        auto* intelligence = reinterpret_cast<CPedIntelligence*>(
            Field<void*>(ped, 0x538));
        if (!intelligence->GetTaskSwim())
            return 0;
        void* swim = intelligence->GetTaskSwim(); // called twice
        Field<int32>(swim, 0x18) = P(1);
        return 0;
    }
    case 2601: { // :1871
        CollectParameters(1);
        void* intelligence =
            Field<void*>(PlayerPedAt(P(0)), 0x538);
        cmp(reinterpret_cast<CPedIntelligence*>(intelligence)
                ->GetTaskClimb() != nullptr);
        return 0;
    }
    case 2602: { // :1892
        char label[16];
        ReadTextLabelFromScript(label, 8);
        uint16* text =
            reinterpret_cast<CText*>(ext_TheText)->Get(label);
        void* widget = ext_widgets[162];
        if (!widget) {
            cmp(0);
            return 0;
        }
        uint16 buf[512];
        CMessages::GxtStringCopy(buf, text, 0x190);
        cmp(reinterpret_cast<CWidgetHelpText*>(widget)
                ->IsStringQueued(buf) &
            1);
        return 0;
    }
    case 2603: // :1918
        cmp(Field<uint8>(ext_FrontEndMenuManager, 0x2E));
        return 0;
    case 2604: // :1927 raw byte store
        CollectParameters(1);
        ext_bDrawSubtitlesBeforeFade = static_cast<uint8>(P(0));
        return 0;
    case 2605: // :1936 raw byte store
        CollectParameters(1);
        ext_bDrawOddJobTitleBeforeFade = static_cast<uint8>(P(0));
        return 0;
    case 2606: { // :1950
        CollectParameters(7);
        int32 time = P(5);
        if (time == -2)
            time = -1;
        else if (time == -1)
            time = ext_ms_iDefaultTime;
        void* mem = CTask::operator new(0x78);
        auto* task = new (mem) CTaskComplexFollowNodeRoute(
            P(4), CVector(F(1), F(2), F(3)), F(6),
            ext_ms_fSlowDownDistance,
            ext_ms_fFollowNodeThresholdHeightChange, true, time,
            true);
        GivePedScriptedTask(P(0), task, 2606);
        return 0;
    }
    case 2607: // :1986
        CollectParameters(1);
        ext_bDrawCrossHair = (P(0) != 0) * 2;
        return 0;
    case 2608: { // :2003
        CollectParameters(1);
        CVehicle* vehicle = VehicleAt(P(0));
        VCall<void>(vehicle, 0x198);
        Field<float>(vehicle, 0x634) = 1000.0f;
        return 0;
    }
    case 2609: { // :2017
        CollectParameters(2);
        auto* player =
            reinterpret_cast<CPlayerPed*>(FindPlayerPed(P(0)));
        player->ForceGroupToNeverFollow(P(1) != 0);
        return 0;
    }
    case 2610: { // :2029
        CollectParameters(1);
        void* entity = Field<void*>(PedAt(P(0)), 0x150);
        if (!entity) {
            cmp(0);
            return 0;
        }
        cmp((Field<uint8>(entity, 0x5A) & 7) == 2);
        return 0;
    }
    case 2611: { // :2047
        CollectParameters(1);
        void* entity = Field<void*>(PedAt(P(0)), 0x150);
        if (!entity || (Field<uint8>(entity, 0x5A) & 7) != 2)
            P(0) = -1;
        else
            P(0) = PoolHandle(ext_vehiclePool, entity, 0xC68);
        StoreParameters(1);
        return 0;
    }
    // 2612: no case.
    case 2613: { // :2091
        CollectParameters(5);
        CGameLogic::SetUpSkip(CVector(F(0), F(1), F(2)), F(3),
                              false, GetVehicle(P(4)), true);
        return 0;
    }
    case 2614: // :2113
        cmp(CGameLogic::IsSkipWaitingForScriptToFadeIn() & 1);
        return 0;
    case 2615: // :2121 raw byte store
        CollectParameters(1);
        ext_ms_forceVehicleLightsOff = static_cast<uint8>(P(0));
        return 0;
    // 2616: no case.
    case 2617: // :2158
        P(0) = Field<int32>(ext_TheCamera, 0xB8);
        StoreParameters(1);
        return 0;
    case 2618: { // :2167
        CollectParameters(2);
        cmp(Field<int32>(PlayerInfo(P(0)), 0xC8) ==
            UsedObjectModel(P(1)));
        return 0;
    }
    case 2619: // :2199
        CollectParameters(1);
        Field<int32>(PlayerInfo(P(0)), 0xC8) = -1;
        return 0;
    case 2620: { // :2216
        char label[16];
        ReadTextLabelFromScript(label, 8);
        CollectParameters(1);
        CConversations::SetUpConversationNode(label, nullptr,
                                              nullptr, -P(0), 0,
                                              0);
        return 0;
    }
    case 2621: { // :2226
        CollectParameters(1);
        if (P(0) == 0) {
            ext_m_aCheatsActive[0x62] = 0;
            return 0;
        }
        auto fn = reinterpret_cast<void (*)()>(
            ext_m_aCheatFunctions[0x62]);
        if (fn)
            fn();
        else
            ext_m_aCheatsActive[0x62] =
                ext_m_aCheatsActive[0x62] == 0;
        return 0;
    }
    case 2622: { // :2244
        CollectParameters(6);
        // Reverse scan of the ped pool for the first ped in the
        // box centre (F0,F1,F2) +/- radii (F3,F4,F5) passing
        // the flag/dead/group filters; store its handle or -1.
        float minX = F(0) - F(3), minY = F(1) - F(4),
              minZ = F(2) - F(5);
        float maxX = F(0) + F(3), maxY = F(1) + F(4),
              maxZ = F(2) + F(5);
        for (int32 i = ext_pedPool->size - 1; i >= 0; i--) {
            if (static_cast<int8>(ext_pedPool->flags[i]) < 0)
                continue;
            CPed* ped = reinterpret_cast<CPed*>(
                ext_pedPool->objects + i * 0x9C8);
            if (!ped || Field<uint8>(ped, 0x548) != 1 ||
                (Field<uint8>(ped, 0x29) & 8) ||
                (Field<uint8>(ped, 0x588) & 8) || IsPedDead(ped) ||
                (Field<uint8>(ped, 0x585) & 1) ||
                CPedGroups::GetPedsGroup(ped))
                continue;
            CVector& pos = PosRef(ped);
            if (pos.x < minX || pos.x > maxX || pos.y < minY ||
                pos.y > maxY || pos.z < minZ || pos.z > maxZ)
                continue;
            P(0) = PoolHandle(ext_pedPool, ped, 0x9C8);
            StoreParameters(1);
            return 0;
        }
        P(0) = -1;
        StoreParameters(1);
        return 0;
    }
    case 2623: // :2316
        CollectParameters(1);
        ext_bScriptCoopGameGoingOn = P(0) != 0;
        return 0;
    case 2624: // :2334
        CollectParameters(4);
        P(0) = C3dMarkers::User3dMarkerSet(F(0), F(1), F(2), P(3));
        StoreParameters(1);
        return 0;
    case 2625: // :2354
        CollectParameters(1);
        C3dMarkers::User3dMarkerDelete(P(0));
        return 0;
    // 2626: no case.
    case 2627: // :2374
        CTaskComplexProstituteSolicit::GetRidOfPlayerProstitute();
        return 0;
    case 2628: // :2382
        CollectParameters(1);
        ext_bDisplayNonMiniGameHelpMessages = P(0) != 0;
        return 0;
    case 2629: // :2400
        CollectParameters(1);
        ext_ms_fRailTrackResistance =
            F(0) > 0.0f
                ? F(0) * ext_ms_fRailTrackResistanceDefault
                : ext_ms_fRailTrackResistanceDefault;
        return 0;
    case 2630: { // :2418
        CollectParameters(2);
        reinterpret_cast<CScriptsForBrains*>(ext_scriptsForBrains)
            ->SwitchAllObjectBrainsWithThisID(
                static_cast<int8>(P(0)), P(1) != 0);
        return 0;
    }
    case 2631: // :2437
        CConversations::DoneSettingUpConversation(true);
        return 0;
    case 2632: // :2444
        CollectParameters(1);
        Field<uint8>(ext_FrontEndMenuManager, 0x21) = P(0) != 0;
        return 0;
    case 2633: // compare 0, no parameters collected
    case 2637:
    case 2638:
    case 2639:
        cmp(0);
        return 0;
    case 2634: { // :2473
        CPad::GetPad(0); // result discarded (twice, quirk)
        P(0) = Field<int32>(ext_newMouseControllerState, 0xC);
        CPad::GetPad(0);
        P(1) = Field<int32>(ext_newMouseControllerState, 0x10);
        StoreParameters(2);
        return 0;
    }
    case 2635: // :2490
        cmp(CHID::GetInputType() == 1);
        return 0;
    case 2636: // :2501
        cmp(Field<uint8>(ext_MousePointerStateHelper, 1));
        return 0;
    case 2640: // :2536
        nDebugInt32++;
        return 0;
    case 2641: // :2543
        CollectParameters(1);
        cmp(CTouchInterface::IsTouched(
                static_cast<CTouchInterface::WidgetIDs>(P(0)),
                nullptr, 2) &
            1);
        return 0;
    case 2642: { // :2560
        CollectParameters(1);
        bool released = CTouchInterface::IsReleased(
            static_cast<CTouchInterface::WidgetIDs>(P(0)), nullptr,
            2);
        if (released && P(0) == 102)
            Field<uint8>(CPad::GetPad(0), 0x122) = 1;
        cmp(P(0) == 105 ? 0 : (released ? 1 : 0));
        return 0;
    }
    case 2643: // :2600
        CollectParameters(1);
        cmp(CTouchInterface::IsDoubleTapped(
                static_cast<CTouchInterface::WidgetIDs>(P(0)),
                false, 1) &
            1);
        return 0;
    case 2644: { // :2617
        CollectParameters(1);
        auto id = static_cast<CTouchInterface::WidgetIDs>(P(0));
        cmp(CTouchInterface::IsSwipedLeft(id, 1) ||
            CTouchInterface::IsSwipedRight(id, 1));
        return 0;
    }
    case 2645: // :2634
        CollectParameters(1);
        cmp(CTouchInterface::IsSwipedLeft(
                static_cast<CTouchInterface::WidgetIDs>(P(0)), 1) &
            1);
        return 0;
    case 2646: // :2651
        CollectParameters(1);
        cmp(CTouchInterface::IsSwipedRight(
                static_cast<CTouchInterface::WidgetIDs>(P(0)), 1) &
            1);
        return 0;
    case 2647: { // :2669
        uint32 result = 0;
        if (ext_DoMissionSkip) {
            ext_DoMissionSkip = 0;
            P(0) = ext_currentMissionPage;
            P(1) = ext_currentSkipToMissionNumber;
            result = 1;
        } else {
            P(0) = 0;
            P(1) = 0;
        }
        StoreParameters(2);
        cmp(result);
        return 0;
    }
    case 2648: { // :2692
        uint32 result = 0;
        if (ext_SkipToMissionNumber == -1) {
            P(0) = -1;
        } else {
            P(0) = ext_SkipToMissionNumber;
            ext_SkipToMissionNumber = -1;
            ext_DoMissionSkip = 1;
            result = 1;
        }
        StoreParameters(1);
        cmp(result);
        return 0;
    }
    case 2649: { // :2708
        uint32 result = 0;
        if (ext_SkipToMissionPage == 0) {
            P(0) = 0;
        } else {
            P(0) = ext_SkipToMissionPage;
            if (ext_SkipToMissionPage != -2)
                ext_SkipToMissionPage = 0;
            result = 1;
        }
        StoreParameters(1);
        cmp(result);
        return 0;
    }
    case 2650: { // :2726
        CollectParameters(1);
        float value = CTouchInterface::GetWidgetValue(
            static_cast<CTouchInterface::WidgetIDs>(P(0)));
        cmp(value > 0.0f);
        SetF(0, value);
        StoreParameters(1);
        return 0;
    }
    case 2651: { // :2746
        CollectParameters(1);
        float a = 0, b = 0;
        CTouchInterface::GetWidgetValue2(
            static_cast<CTouchInterface::WidgetIDs>(P(0)), &a, &b);
        cmp(0);
        SetF(0, a);
        SetF(1, b);
        StoreParameters(2);
        return 0;
    }
    case 2652: { // :2768
        CollectParameters(2);
        char label[16];
        ReadTextLabelFromScript(label, 8);
        if (F(0) != 0.0f) {
            char* dst = ext_missionLabel +
                        currentMissionSlot * 0x1000 +
                        ext_numMissions[currentMissionSlot] * 0x10;
            std::strncpy(dst, label, 8);
            ext_numMissions[currentMissionSlot]++;
        } else {
            currentMissionSlot = static_cast<int32>(F(1)) - 1;
            ext_numMissions[currentMissionSlot] = 0;
        }
        return 0;
    }
    case 2653: { // :2794
        CollectParameters(1);
        float a, b, c, d;
        bool ok = CTouchInterface::GetWidgetPosition(
            static_cast<CTouchInterface::WidgetIDs>(P(0)), a, b, c,
            d);
        if (ok) {
            SetF(0, a);
            SetF(1, b);
            SetF(2, c);
            SetF(3, d);
            StoreParameters(4);
        }
        cmp(ok & 1);
        return 0;
    }
    case 2654: // :2822
    case 2668: {
        CollectParameters(2);
        if (commandId == 2654)
            CTouchInterface::SetWidgetValue(
                static_cast<CTouchInterface::WidgetIDs>(P(0)),
                F(1));
        else
            CTouchInterface::SetEquippedItem(
                static_cast<CTouchInterface::WidgetIDs>(P(0)),
                P(1));
        return 0;
    }
    case 2655: // :2846
        CollectParameters(3);
        CTouchInterface::SetSliderRange(
            static_cast<CTouchInterface::WidgetIDs>(P(0)), F(1),
            F(2));
        return 0;
    case 2656: // :2863
        CollectParameters(2);
        CTouchInterface::AddWidgetFlag(
            static_cast<CTouchInterface::WidgetIDs>(P(0)), P(1));
        return 0;
    case 2657: // :2879
        CollectParameters(2);
        CTouchInterface::RemoveWidgetFlag(
            static_cast<CTouchInterface::WidgetIDs>(P(0)), P(1));
        return 0;
    case 2658: // :2895
        CollectParameters(2);
        CTouchInterface::AddButtonFlag(
            static_cast<CTouchInterface::WidgetIDs>(P(0)), P(1));
        return 0;
    case 2659: // :2911
        CollectParameters(2);
        CTouchInterface::RemoveButtonFlag(
            static_cast<CTouchInterface::WidgetIDs>(P(0)), P(1));
        return 0;
    case 2660: // :2925
        cmp(CHID::GetInputType() == 0);
        return 0;
    case 2661: // :2948
        cmp(ext_SkipIntroCutscene ^ 1);
        return 0;
    case 2662: // :2935 (line order quirk in DWARF)
    case 2663: // :2960
    case 2664: { // :2972
        if (commandId != 2662)
            CollectParameters(3);
        // 128 bytes copied from the PC into a stack buffer that
        // is never used; only the PC advance is observable.
        char buf[128];
        for (int i = 0; i < 128; i++)
            buf[i] = static_cast<char>(*PCPointer++);
        (void)buf;
        return 0;
    }
    case 2665: { // :2989
        char label[16];
        ReadTextLabelFromScript(label, 8);
        WidgetPosition pos{100.0f, 250.0f, 100.0f, 150.0f};
        if (strcasecmp(label, "IE09") == 0) {
            pos.y = 244.0f;
            pos.h = 150.0f;
        }
        CTouchInterface::CreateShopWidget(label, nullptr, 0, pos,
                                          false);
        return 0;
    }
    case 2666: { // :3013
        char label[16];
        ReadTextLabelFromScript(label, 8);
        CollectParameters(1);
        void* widget = ext_widgets[156];
        if (!widget)
            return 0;
        char buf[64];
        std::sprintf(buf, "%d", P(0));
        VCall<void>(widget, 0x118, label, buf);
        return 0;
    }
    case 2667: // :3033
        CollectParameters(1);
        CTouchInterface::DeleteWidget(
            static_cast<CTouchInterface::WidgetIDs>(P(0)));
        return 0;
    case 2669: // :3061 help message, input-type gated below
    case 2680:
    case 2681:
    case 2682:
    case 2683:
    case 2684:
    case 2685:
    case 2686:
    case 2687:
    case 2688: {
        char label[16];
        ReadTextLabelFromScript(label, 8);
        uint16* text =
            reinterpret_cast<CText*>(ext_TheText)->Get(label);
        CollectParameters(1);
        bool show;
        switch (commandId) {
        case 2680: show = CHID::GetInputType() == 0; break;
        case 2681:
            show = CHID::GetInputType() == 1 ||
                   CHID::GetInputType() == 2;
            break;
        case 2682:
            show = (Field<int32>(ext_settings, 0x178) |
                    CHID::GetInputType()) == 0;
            break;
        case 2683:
            show = CHID::GetInputType() == 0 &&
                   Field<int32>(ext_settings, 0x178) == 1;
            break;
        case 2684: show = CHID::GetInputType() == 1; break;
        case 2685: show = CHID::GetInputType() == 2; break;
        case 2686:
            show = (Field<int32>(ext_settings, 0x88) |
                    CHID::GetInputType()) == 0;
            break;
        case 2687:
            show = CHID::GetInputType() == 0 &&
                   Field<int32>(ext_settings, 0x88) == 1;
            break;
        case 2688:
            show = CHID::GetInputType() == 0 &&
                   Field<int32>(ext_settings, 0x88) == 2;
            break;
        default: show = true; break; // 2669
        }
        if (!show)
            return 0;
        if (ext_bDisplayNonMiniGameHelpMessages ||
            bIsThisAMiniGameScript || !ext_bMiniGameInProgress) {
            CHud::SetHelpMessage(label, text, false, true, false,
                                 static_cast<uint32>(P(0)));
            if (ext_bAddNextMessageToPreviousBriefs)
                CMessages::AddToPreviousBriefArray(
                    label, text, -1, -1, -1, -1, -1, -1, nullptr);
        }
        ext_bAddNextMessageToPreviousBriefs = 1;
        return 0;
    }
    case 2670: { // :3209
        CollectParameters(1);
        char buf[128];
        for (int i = 0; i < 128; i++)
            buf[i] = static_cast<char>(*PCPointer++);
        CTouchInterface::SetWidgetTexture(
            static_cast<CTouchInterface::WidgetIDs>(P(0)), buf);
        return 0;
    }
    case 2671: // :3225
        CollectParameters(1);
        if (P(0) == 99)
            return 0;
        ext_missionReplaySetting = 1;
        SaveGameForPause(static_cast<eSaveTypes>(0), ScriptName);
        return 0;
    case 2672: { // :3242
        if (ext_numberOfIntroTextLines > 95)
            return 0; // before collecting parameters (quirk)
        CollectParameters(2);
        char label[16];
        ReadTextLabelFromScript(label, 8);
        reinterpret_cast<CText*>(ext_TheText)->Get(label);
        float a = F(0), b = F(1);
        CollectParameters(1);
        float c = F(0), d = 1.0f;
        CorrectAspect(a, b, c, d);
        char* line = ext_introTextLines +
                     ext_numberOfIntroTextLines * 0x44;
        float screenW =
            static_cast<float>(Field<int32>(ext_RsGlobal, 8));
        float screenH =
            static_cast<float>(Field<int32>(ext_RsGlobal, 0xC));
        Field<float>(line, 0x2C) = a / (screenW / 640.0f);
        Field<float>(line, 0x30) = b / (screenH / 448.0f);
        CFont::SetFontStyle(
            static_cast<uint8>(Field<int32>(line, 0x28)));
        CFont::SetScale(Field<float>(line, 4) *
                        (screenH / 448.0f) * 0.5f);
        float height = CFont::GetHeight(false);
        uint16* text =
            reinterpret_cast<CText*>(ext_TheText)->Get(label);
        float width = CFont::GetStringWidth(text, 1, 0);
        if (width > c) {
            float scale = c / width;
            Field<float>(line, 0) *= scale;
            Field<float>(line, 4) *= scale;
        }
        CFont::SetScale(Field<float>(line, 4) *
                        (screenH / 448.0f) * 0.5f);
        float height2 = CFont::GetHeight(false);
        Field<float>(line, 0x30) += (height - height2) * 0.5f;
        std::strncpy(line + 0x34, label, 8);
        Field<int32>(line, 0x3C) = -1;
        Field<int32>(line, 0x40) = -1;
        ext_numberOfIntroTextLines++;
        return 0;
    }
    case 2673: { // :3302
        if (ext_numberOfIntroTextLines > 95)
            return 0;
        CollectParameters(2);
        char label[16];
        ReadTextLabelFromScript(label, 8);
        uint16* text =
            reinterpret_cast<CText*>(ext_TheText)->Get(label);
        float a = F(0), b = F(1);
        CollectParameters(2);
        float c = F(1), d = 1.0f;
        CorrectAspect(a, b, c, d);
        char* line = ext_introTextLines +
                     ext_numberOfIntroTextLines * 0x44;
        float screenW =
            static_cast<float>(Field<int32>(ext_RsGlobal, 8));
        float screenH =
            static_cast<float>(Field<int32>(ext_RsGlobal, 0xC));
        Field<float>(line, 0x2C) = a / (screenW / 640.0f);
        Field<float>(line, 0x30) = b / (screenH / 448.0f);
        std::strncpy(line + 0x34, label, 8);
        Field<int32>(line, 0x3C) = P(0);
        Field<int32>(line, 0x40) = -1;
        CFont::SetFontStyle(
            static_cast<uint8>(Field<int32>(line, 0x28)));
        CFont::SetScale(Field<float>(line, 4) *
                        (screenH / 448.0f) * 0.5f);
        float height = CFont::GetHeight(false);
        uint16 buf[512];
        CMessages::InsertNumberInString(text, P(0), -1, -1, -1,
                                        -1, -1, buf);
        float width = CFont::GetStringWidth(buf, 1, 0);
        if (width > c) {
            float scale = c / width;
            Field<float>(line, 0) *= scale;
            Field<float>(line, 4) *= scale;
        }
        CFont::SetScale(Field<float>(line, 4) *
                        (screenH / 448.0f) * 0.5f);
        float height2 = CFont::GetHeight(false);
        Field<float>(line, 0x30) += (height - height2) * 0.5f;
        ext_numberOfIntroTextLines++;
        return 0;
    }
    case 2674: // :3364
        SaveGameForPause(static_cast<eSaveTypes>(1), nullptr);
        return 0;
    case 2675: // :3374
        CollectParameters(4);
        CTouchInterface::SetWidgetValue3(
            static_cast<CTouchInterface::WidgetIDs>(P(0)), F(1),
            F(2), F(3));
        return 0;
    case 2676: // :3391
        CollectParameters(1);
        cmp(IsGameResuming(P(0) != 0) & 1);
        return 0;
    case 2677: { // :3402
        CollectParameters(2);
        cmp(CMenuSystem::IsCarColourInGrid(
                static_cast<uint8>(P(0)),
                static_cast<uint8>(P(1))) &
            1);
        int8 item = CMenuSystem::FindCarColourFromGrid(
            static_cast<uint8>(P(0)), static_cast<uint8>(P(1)));
        CMenuSystem::SetActiveMenuItem(
            static_cast<uint8>(P(0)), item);
        return 0;
    }
    case 2678: // :3422
        CollectParameters(1);
        cmp(CHID::Implements(static_cast<HIDMapping>(P(0))) & 1);
        return 0;
    case 2679: { // :3432
        CollectParameters(1);
        if (std::strcmp(ScriptName, "crane2") == 0 &&
            CTheScripts::IsPlayerOnAMission())
            return 0;
        ext_missionReplaySetting = 0;
        ext_IsOddJob = P(0);
        SaveGameForPause(static_cast<eSaveTypes>(4), ScriptName);
        return 0;
    }
    case 2689: // :3149 help message, input-type gated below
    case 2690:
    case 2691:
    case 2692:
    case 2693:
    case 2694:
    case 2695:
    case 2696: {
        char label[16];
        ReadTextLabelFromScript(label, 8);
        uint16* text =
            reinterpret_cast<CText*>(ext_TheText)->Get(label);
        CollectParameters(1);
        bool show;
        switch (commandId) {
        case 2689: show = CHID::GetInputType() == 0; break;
        case 2690:
            show = CHID::GetInputType() == 1 ||
                   CHID::GetInputType() == 2;
            break;
        case 2691:
            show = (Field<int32>(ext_settings, 0x178) |
                    CHID::GetInputType()) == 0;
            break;
        case 2692:
            show = CHID::GetInputType() == 0 &&
                   Field<int32>(ext_settings, 0x178) == 1;
            break;
        case 2693: show = CHID::GetInputType() == 1; break;
        case 2694: show = CHID::GetInputType() == 2; break;
        case 2695:
            show = (Field<int32>(ext_settings, 0x88) |
                    CHID::GetInputType()) == 0;
            break;
        default: show = true; break; // 2696
        }
        if (!show)
            return 0;
        if (ext_bDisplayNonMiniGameHelpMessages ||
            bIsThisAMiniGameScript || !ext_bMiniGameInProgress) {
            CHud::SetHelpMessage(label, text, false, false,
                                 false, 0);
            if (ext_bAddNextMessageToPreviousBriefs)
                CMessages::AddToPreviousBriefArray(
                    label, text, -1, -1, -1, -1, -1, -1, nullptr);
        }
        ext_bAddNextMessageToPreviousBriefs = 1;
        return 0;
    }
    case 2697: // :3455
        CollectParameters(3);
        CTouchInterface::SetWidgetValue2(
            static_cast<CTouchInterface::WidgetIDs>(P(0)), F(1),
            F(2));
        return 0;
    case 2698: { // :3482
        CollectParameters(7);
        char label[16];
        ReadTextLabelFromScript(label, 8);
        CTouchInterface::SetWidgetInfo(
            static_cast<CTouchInterface::WidgetIDs>(P(0)), label,
            F(6), P(1) != 0, P(2) != 0, P(3) != 0, P(4) != 0,
            P(5));
        return 0;
    }
    case 2699: { // :3497
        CollectParameters(5);
        char label1[16], label2[16];
        ReadTextLabelFromScript(label1, 8);
        ReadTextLabelFromScript(label2, 8);
        CTouchInterface::SetWidgetInfo2(
            static_cast<CTouchInterface::WidgetIDs>(P(0)), P(1),
            P(2), P(3), P(4), label1, label2);
        return 0;
    }
    case 2700: // :3512 (beyond the named range, quirk)
        CStreaming::LoadAllRequestedModels(false);
        return 0;
    case 2701: // :3526
        CollectParameters(1);
        cmp(CHID::IsReleased(static_cast<HIDMapping>(P(0))) & 1);
        return 0;
    case 2702: // :3537 collect only, no other effect (quirk)
        CollectParameters(1);
        return 0;
    case 2703: { // :3549
        CWeaponEffects::ClearAllCrosshairs();
        CPed* ped = PlayerPedAt(ext_playerInFocus);
        ped->SetWeaponLockOnTarget(nullptr);
        return 0;
    }
    case 2704: // :3560
        CollectParameters(1);
        cmp(CHID::IsPressed(static_cast<HIDMapping>(P(0)),
                            nullptr) &
            1);
        return 0;
    default:
        if (commandId >= 2600 && commandId <= 2704)
            return 0; // in-range opcode with no case
        return -1;
    }
}

// Anchor: pulls this TU into its host test despite weak
// ProcessCommands stubs in collision_stubs.cpp.
extern "C" { int wave_br_script13free_anchor = 1; }
