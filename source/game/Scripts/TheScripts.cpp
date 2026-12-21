// CTheScripts — reversed from libGTASA.so arm64 disassembly.
// Status: reversed, NOT verified on device. Quirks of the original are
// preserved and marked "quirk". External classes not yet reversed are
// declared minimally below with their original mangled names; the
// coordinator dedupes these against the real headers as they land.
#include "TheScripts.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>

// ------------------------------------------------------------------
// Minimal external declarations (not yet reversed classes).
// ------------------------------------------------------------------
class RwOpenGLVertex;
class RwMatrixTag;
class RwTexture;
class CMatrix;
class RpClump;
class CColModel;
class CColPoint;
class CStoredCollPoly;
class CEvent;
class CRGBA {
public:
    uint8 r, g, b, a;
    CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_) : r(r_), g(g_), b(b_), a(a_) {}
};
class CRect {
public:
    float left, bottom, right, top;
};
class CSprite2d {
public:
    void Delete();
    static void DrawRect(const CRect& rect, const CRGBA& color);
    void Draw(const CRect& rect, const CRGBA& color);
    void Draw(float, float, float, float, float, float, float, float,
              const CRGBA& color);
};
class CTxdStore {
public:
    static int32 FindTxdSlot(const char* name);
    static void RemoveTxd(int32 slot);
    static void* ms_pTxdPool;
};
class CMenuManager {
public:
    void DrawWindowedText(float, float, float, char*, char*, uint8);
    void DrawWindow(const CRect&, char*, uint8, CRGBA, uint8, uint8);
    bool CheckMissionPackValidMenu();
};
class CFileMgr {
public:
    static void SetDir(const char* dir);
    static void SetDirMyDocuments();
    static void* OpenFile(const char* name, const char* mode);
    static int32 ReadBytes(unsigned long long file, char* buf, int32 size);
    static int32 CloseFile(unsigned long long file); // _ZN8CFileMgr9CloseFileEy
};
class CText {
public:
    void Load(uint8);
    void GetNameOfLoadedMissionText(char* out);
};
class CGame {
public:
    static bool bMissionPackGame;
};
class CScriptsForBrains {
public:
    void Init();
    void StartNewStreamedScriptBrain(uint8 index, CEntity* entity, uint8);
};
class CScriptResourceManager {
public:
    void Initialise();
    void Save();
    void Load();
};
class CStreamedScripts {
public:
    void ReadStreamedScriptData();
    int32 GetStreamedScriptWithThisStartAddress(uint8* addr);
    CRunningScript* StartNewStreamedScript(int32 index);
};
class CScripted2dEffects {
public:
    static void Init();
    static uint16 ScriptReferenceIndex[64];
    static uint8 ms_activated[64];
};
class CTaskSequences {
public:
    static void Init();
};
class CPedGroups {
public:
    static void Init();
    static void* GetPedsGroup(const CPed* ped);
    static uint16 ScriptReferenceIndex[8];
    static uint8 ms_activeGroups[8];
};
class CInformFriendsEventQueue {
public:
    static void Init();
};
class CInformGroupEventQueue {
public:
    static void Init();
};
class CDecisionMakerTypes {
public:
    CDecisionMakerTypes();
    static CDecisionMakerTypes* m_pPedDecisionTypes;
    static uint16 ScriptReferenceIndex[16];
    uint8 m_bIsActive[16];
};
class CTimer {
public:
    static float ms_fTimeStep;
    static float ms_fOldTimeStep;
    static float ms_fTimeStepNonClipped;
    static uint32 m_snTimeInMilliseconds;
};
class CUpsideDownCarCheck {
public:
    void UpdateTimers();
};
class CStuckCarCheck {
public:
    void Process();
};
class CMissionCleanup {
public:
    void CheckIfCollisionHasLoadedForMissionObjects();
};
class CLoadingScreen {
public:
    static void NewChunkLoaded();
};
class CPools {
public:
    static void* ms_pPedPool;
    static void* ms_pObjectPool;
    static void* ms_pBuildingPool;
    static void* ms_pDummyPool;
    static int32 GetPedRef(CPed*);
    static int32 GetVehicleRef(CVehicle*);
    static int32 GetObjectRef(CObject*);
    static CPed* GetPed(int32 ref);
    static CVehicle* GetVehicle(int32 ref);
    static CObject* GetObject(int32 ref);
};
class CEntity {
public:
    void RegisterReference(CEntity** ref);
    void CleanUpOldReference(CEntity** ref);
    void* GetColModel();
    void SetupBigBuilding();
    void UpdateRwFrame();
};
class CBuilding : public CEntity {
public:
    void ReplaceWithNewModel(int32 model);
};
class CObject : public CEntity {
public:
    static int32 nNoTempObjects;
};
class CPed : public CEntity {
public:
    bool IsPlayer() const;
    bool CanBeDeleted();
    void SetCharCreatedBy(uint8 by);
};
class CVehicle : public CEntity {
public:
    bool CanBeDeleted() const;
    void RemovePassenger(CPed* ped);
    void RemoveDriver(bool);
    bool IsLawEnforcementVehicle() const;
    void ChangeLawEnforcerState(uint8 state);
    void SetVehicleCreatedBy(int32 by, bool);
};
class CPlaceable {
public:
    void AllocateMatrix();
};
class CSimpleTransform {
public:
    void UpdateMatrix(CMatrix* matrix) const;
    void UpdateRwMatrix(RwMatrixTag* rwMatrix) const;
};
class CMatrix {
public:
    void SetRotateX(float angle);
    void RotateZ(float angle);
    void UpdateRwMatrix(RwMatrixTag* rwMatrix) const;
};
class CWorld {
public:
    static int32 PlayerInFocus;
    static uint8 Players[]; // stride 0x4B8, ped ptr at +0 (TERAMATI)
    static void Remove(CEntity* entity);
    static void Add(CEntity* entity);
    static void RemoveReferencesToDeletedObject(CEntity* entity);
    static float FindGroundZForCoord(float x, float y);
    static bool ProcessVerticalLine(const CVector& origin, float distance,
                                    CColPoint& colPoint, CEntity*& entity,
                                    bool, bool, bool, bool, bool, bool,
                                    CStoredCollPoly*);
    static void FindObjectsKindaColliding(const CVector& pos, float radius,
                                          bool, int16* count, int16 max,
                                          CEntity** entities, bool, bool,
                                          bool, bool, bool);
};
class CCollision {
public:
    static int32 ProcessColModels(const CMatrix& matA, CColModel& colA,
                                  const CMatrix& matB, CColModel& colB,
                                  CColPoint* colPoints, CColPoint*,
                                  float*, bool);
};
class CPopulation {
public:
    static void RemovePed(CPed* ped);
    static int32 ms_nTotalMissionPeds;
};
class CCarCtrl {
public:
    static void RemoveFromInterestingVehicleList(CVehicle* vehicle);
    static void JoinCarWithRoadSystem(CVehicle* vehicle);
};
class CVehicleRecording {
public:
    static void StopPlaybackRecordedCar(CVehicle* vehicle);
};
class CModelInfo {
public:
    static void* ms_modelInfoPtrs[];
    static void* GetModelInfo(const char* name, int32* index);
};
class CAnimManager {
public:
    static int32 GetAnimationBlockIndex(const char* name);
};
class CStreaming {
public:
    static uint8 ms_aInfoForModel[]; // stride 20, state byte at +0x10
    static void RequestModel(int32 model, int32 flags);
};
class C3dMarkers {
public:
    static void PlaceMarkerSet(unsigned long long id, uint16 type,
                               CVector& pos, float radius, uint8 r, uint8 g,
                               uint8 b, uint8 a, uint16, float, int16);
};
class CShadows {
public:
    static void RenderIndicatorShadow(unsigned long long id, uint8 type,
                                      RwTexture* texture, CVector* pos,
                                      float, float, float, float, int16);
};
class CHeli {
public:
    static void SearchLightCone(int32 id, CVector origin, CVector target,
                                float targetRadius, float, uint8 clip,
                                uint8 shadow, CVector* spot, CVector* axis1,
                                CVector* axis2, bool, float baseRadius,
                                float, float, float);
};
class CCheckpoints {
public:
    static void* PlaceMarker(uint32 id, uint16 type, CVector& at,
                             CVector& pointTo, float radius, uint8 r,
                             uint8 g, uint8 b, uint8 a, uint16, float,
                             int16);
    static void DeleteCP(uint32 id, uint16 type);
};
class CGenericGameStorage {
public:
    static void _SaveDataToWorkBuffer(void* data, int32 size);
    static void _LoadDataFromWorkBuffer(void* data, int32 size);
};
class CEventGroup {
public:
    void* GetEventOfType(int32 type) const;
    void Add(CEvent& event, bool);
};
class CPedGroupMembership {
public:
    bool IsFollower(const CPed* ped) const;
    void RemoveMember(CPed* ped);
};
class CTask {
public:
    static void* operator new(std::size_t size);
};
class CTaskComplex {
public:
    CTaskComplex();
};
class CTaskComplexSequence {
public:
    CTaskComplexSequence();
    void AddTask(CTask* task);
};
class CTaskComplexWander {
public:
    static void* GetWanderTaskByPedType(const CPed& ped);
};
class CEventScriptCommand {
public:
    CEventScriptCommand(int32 type, CTask* task, bool);
    ~CEventScriptCommand();
};

// Free globals / functions of the original binary.
extern CMenuManager FrontEndMenuManager;
extern char gString[];
extern CText TheText;
extern uint8 RsGlobal[]; // screen width int at +8 (TERAMATI)
extern int32 AllowMissionReplay;
extern int32 skipMissionStartCount;
extern uint8 DoingCheckpointLoad;
extern uint8 gAllowScriptedFixedCameraCollision;
extern uint8 gFireManager[]; // stride 0x38, id +2, flags +0 (TERAMATI)
extern uint8 UseDataFence;
extern uint16 DataFence;
extern int32 currentSaveFenceCount;
extern uint8 SaveStreamedScripts;
extern int32 SaveGameStateType;
extern uint8 IsMissionSave;
extern uint8 IsMissionLoad;
extern char CurrentScriptName[];
extern int32 IsOddJob;
extern int32 missionReplaySetting;
extern CRunningScript* missionScript;
extern char anytimeMissionScript[];
extern const uint8 COLMISSIONMARKER[4];
extern const uint8 COLMISSIONTORUS[4];
extern const uint8 COLMISSIONTUBE[4];
void Menu_ShowMissionRetry();
CPed* FindPlayerPed(int32 player);
CVector* FindPlayerCentreOfWorld(int32 player);
void RwRenderStateSet(int32 state, void* value)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");
void RwIm2DRenderLine_BUGFIX(RwOpenGLVertex* verts, int32 count, int32, int32);
CVector Multiply3x3(const CMatrix& matrix, const CVector& vec);
void* RpAnimBlendClumpGetAssociation(RpClump* clump, uint32 id);
void RunningScriptProcess(CRunningScript* script)
    asm("_ZN14CRunningScript7ProcessEv");
extern char _ZTV23CTaskComplexLeaveAnyCar[]; // vtable, +0x10 used

// ------------------------------------------------------------------
// Statics owned by this TU.
// ------------------------------------------------------------------
uint8 CTheScripts::DbgFlag;
uint8 CTheScripts::m_nMenuIndex;
CRunningScript CTheScripts::ScriptsArray[96];
CRunningScript* CTheScripts::pActiveScripts;
CRunningScript* CTheScripts::pIdleScripts;
uint8 CTheScripts::ScriptSpace[339000];
uint8 CTheScripts::LocalVariablesForCurrentMission[4096];
uint8 CTheScripts::MissionCleanUp[604];
uint8 CTheScripts::UpsideDownCars[48];
uint8 CTheScripts::StuckCars[576];
uint8 CTheScripts::ScriptsForBrains[1400];
uint8 CTheScripts::ScriptResourceManager[1800];
uint8 CTheScripts::StreamedScripts[3288];
CTheScripts::tWaitingBrain CTheScripts::EntitiesWaitingForScriptBrain[150];
int32 CTheScripts::OnAMissionFlag;
int32 CTheScripts::LastMissionPassedTime;
int32 CTheScripts::LastRandomPedId;
CTheScripts::tUsedObject CTheScripts::UsedObjectArray[395];
uint16 CTheScripts::NumberOfUsedObjects;
CTheScripts::tScriptSphere CTheScripts::ScriptSphereArray[16];
CTheScripts::tScriptText CTheScripts::IntroTextLines[96];
uint16 CTheScripts::NumberOfIntroTextLinesThisFrame;
uint8 CTheScripts::UseTextCommands;
uint8 CTheScripts::bUseMessageFormatting;
uint16 CTheScripts::MessageCentre;
uint16 CTheScripts::MessageWidth;
CTheScripts::tScriptRectangle CTheScripts::IntroRectangles[128];
uint16 CTheScripts::NumberOfIntroRectanglesThisFrame;
uint8 CTheScripts::ScriptSprites[1024];
CTheScripts::tBuildingSwap CTheScripts::BuildingSwapArray[25];
CEntity* CTheScripts::InvisibilitySettingArray[20];
int32 CTheScripts::SuppressedVehicleModels[40];
int32 CTheScripts::VehicleModelsBlockedByScript[20];
CTheScripts::tScriptAttachedAnimGroup CTheScripts::ScriptAttachedAnimGroups[8];
CTheScripts::tConnectLod CTheScripts::ScriptConnectLodsObjects[10];
uint16 CTheScripts::ScriptsUpdated;
uint16 CTheScripts::CommandsExecuted;
uint8 CTheScripts::StoreVehicleWasRandom;
int32 CTheScripts::StoreVehicleIndex;
uint8 CTheScripts::bUsingAMultiScriptFile;
int32 CTheScripts::MultiScriptArray[200];
int32 CTheScripts::MainScriptSize;
int32 CTheScripts::LargestMissionScriptSize;
uint16 CTheScripts::NumberOfMissionScripts;
uint16 CTheScripts::NumberOfExclusiveMissionScripts;
int32 CTheScripts::LargestNumberOfMissionScriptLocalVariables;
uint8 CTheScripts::bAlreadyRunningAMissionScript;
uint8 CTheScripts::FailCurrentMission;
int32 CTheScripts::ScriptPickupCycleIndex;
uint8 CTheScripts::bMiniGameInProgress;
uint8 CTheScripts::bDisplayNonMiniGameHelpMessages;
uint8 CTheScripts::bPlayerHasMetDebbieHarry;
uint8 CTheScripts::RiotIntensity;
uint8 CTheScripts::bPlayerIsOffTheMap;
uint8 CTheScripts::RadarZoomValue;
uint8 CTheScripts::RadarShowBlipOnAllLevels;
uint8 CTheScripts::HideAllFrontEndMapBlips;
uint8 CTheScripts::bDisplayHud;
float CTheScripts::fCameraHeadingWhenPlayerIsAttached;
float CTheScripts::fCameraHeadingStepWhenPlayerIsAttached;
uint8 CTheScripts::bEnableCraneRaise;
uint8 CTheScripts::bEnableCraneLower;
uint8 CTheScripts::bEnableCraneRelease;
int32 CTheScripts::bDrawCrossHair;
int32 CTheScripts::ForceRandomCarModel;
uint8 CTheScripts::bAddNextMessageToPreviousBriefs;
uint8 CTheScripts::bScriptHasFadedOut;
uint8 CTheScripts::bDrawOddJobTitleBeforeFade;
uint8 CTheScripts::bDrawSubtitlesBeforeFade;
uint8 CTheScripts::CardStack[624];
uint16 CTheScripts::CardStackPosition;
CTheScripts::tScriptEffectSystem CTheScripts::ScriptEffectSystemArray[32];
CTheScripts::tScriptSearchlight CTheScripts::ScriptSearchLightArray[8];
uint16 CTheScripts::NumberOfScriptSearchLights;
CTheScripts::tScriptCheckpoint CTheScripts::ScriptCheckpointArray[20];
uint16 CTheScripts::NumberOfScriptCheckpoints;
CTheScripts::tScriptSequence CTheScripts::ScriptSequenceTaskArray[64];
uint16 CTheScripts::NumberOfEntriesStillToReadForSwitch;
int32 CTheScripts::ValueToCheckInSwitchStatement;
uint8 CTheScripts::SwitchDefaultExists;
int32 CTheScripts::SwitchDefaultAddress;
uint16 CTheScripts::NumberOfEntriesInSwitchTable;
CTheScripts::tSwitchCase CTheScripts::SwitchJumpTable[75];

namespace {
// Raw-offset access into not-yet-reversed objects (offsets TERAMATI).
template <typename T>
T& At(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + offset);
}
template <typename T>
T& At(const void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(const_cast<uint8*>(
        static_cast<const uint8*>(base)) + offset);
}

// Entity position: matrix at +0x18 (pos +0x30), else transform at +0x08.
CVector EntityPos(const void* entity) {
    void* matrix = At<void*>(entity, 0x18);
    if (matrix)
        return At<CVector>(matrix, 0x30);
    return At<CVector>(entity, 0x08);
}

void SetEntityRef(CEntity** slot, CEntity* entity) {
    if (*slot)
        (*slot)->CleanUpOldReference(slot);
    *slot = entity;
    if (entity)
        entity->RegisterReference(slot);
}
void ClearEntityRef(CEntity** slot) {
    if (*slot)
        (*slot)->CleanUpOldReference(slot);
    *slot = nullptr;
}

// Generation bump shared by the script-thing arrays (quirk: wraps
// 0xFFFE -> 1, never 0xFFFF).
uint16 NextGeneration(uint16 id) {
    return id >= 0xFFFE ? 1 : static_cast<uint16>(id + 1);
}

// Save/load helpers reproducing the overlay codegen: optional data
// fence (uint16 = DataFence + currentSaveFenceCount++ on save) and a
// malloc'd staging buffer per field on save.
void SaveFence() {
    if (!UseDataFence)
        return;
    uint8 saved = UseDataFence;
    UseDataFence = 0;
    uint16 fence = static_cast<uint16>(DataFence + currentSaveFenceCount);
    ++currentSaveFenceCount;
    void* buf = std::malloc(2);
    *static_cast<uint16*>(buf) = fence;
    CGenericGameStorage::_SaveDataToWorkBuffer(buf, 2);
    std::free(buf);
    UseDataFence = saved;
}
void SaveField(const void* data, int32 size) {
    void* buf = std::malloc(static_cast<std::size_t>(size));
    std::memcpy(buf, data, static_cast<std::size_t>(size));
    CGenericGameStorage::_SaveDataToWorkBuffer(buf, size);
    std::free(buf);
}
template <typename T>
void SaveValue(T value) {
    SaveField(&value, static_cast<int32>(sizeof(T)));
}
void LoadFence() {
    if (!UseDataFence)
        return;
    uint8 saved = UseDataFence;
    UseDataFence = 0;
    uint16 fence;
    CGenericGameStorage::_LoadDataFromWorkBuffer(&fence, 2);
    UseDataFence = saved;
}
void LoadField(void* data, int32 size) {
    CGenericGameStorage::_LoadDataFromWorkBuffer(data, size);
}
template <typename T>
T LoadValue() {
    T value;
    LoadField(&value, static_cast<int32>(sizeof(T)));
    return value;
}

// Reset a script slot exactly as StartNewScript/StartTestScript do.
void ResetScript(CRunningScript* script, uint8* ip) {
    At<CRunningScript*>(script, 0x00) = nullptr;
    At<CRunningScript*>(script, 0x08) = nullptr;
    std::memcpy(static_cast<uint8*>(static_cast<void*>(script)) + 0x10,
                "noname\0\0", 8);
    std::memset(static_cast<uint8*>(static_cast<void*>(script)) + 0x18, 0,
                0x52);
    At<uint8*>(script, 0x20) = ip;
    std::memset(static_cast<uint8*>(static_cast<void*>(script)) + 0x6C, 0,
                0xA8);
    At<uint8>(script, 0x114) = 1;
    At<uint8>(script, 0x116) = 0;
    At<uint8>(script, 0x118) = 0;
    At<uint8>(script, 0x119) = 0xFF;
    At<int32>(script, 0x11C) = 0;
    At<int32>(script, 0x120) = 0x1000000;
    At<uint8>(script, 0x124) = 0;
    At<int32>(script, 0x128) = 0;
    At<uint8>(script, 0x12C) = 0;
}
void PushActive(CRunningScript* script) {
    At<CRunningScript*>(script, 0x00) = CTheScripts::pActiveScripts;
    if (CTheScripts::pActiveScripts)
        At<CRunningScript*>(CTheScripts::pActiveScripts, 0x08) = script;
    CTheScripts::pActiveScripts = script;
}
} // namespace

// ------------------------------------------------------------------
void CTheScripts::RemoveScriptTextureDictionary() { // 0x3F0994
    for (int32 i = 0; i < 128; ++i)
        reinterpret_cast<CSprite2d*>(ScriptSprites)[i].Delete();
    int32 slot = CTxdStore::FindTxdSlot("script");
    if (slot != -1) {
        // ms_pTxdPool: pool object whose first word is the entry array,
        // stride 64 (TERAMATI).
        void* entries = *static_cast<void**>(CTxdStore::ms_pTxdPool);
        if (At<void*>(entries, static_cast<std::size_t>(slot) * 64))
            CTxdStore::RemoveTxd(slot);
    }
}

void CTheScripts::PrintListSizes() { // 0x3F25A0 (debug output stripped)
    for (CRunningScript* s = pActiveScripts; s;
         s = At<CRunningScript*>(s, 0x00)) {
    }
    for (CRunningScript* s = pIdleScripts; s;
         s = At<CRunningScript*>(s, 0x00)) {
    }
}

void CTheScripts::DrawScriptSpritesAndRectangles(uint8 beforeFade) { // 0x3F2898
    for (int32 i = 0; i < 128; ++i) {
        tScriptRectangle& rect = IntroRectangles[i];
        if (rect.drawBeforeFade != beforeFade)
            continue;
        if (static_cast<uint32>(rect.type - 1) > 4)
            continue;
        CRGBA color(rect.color[0], rect.color[1], rect.color[2],
                    rect.color[3]);
        CRect area{rect.cornerA[0], rect.cornerB[1], rect.cornerB[0],
                   rect.cornerA[1]};
        switch (rect.type) {
        case 1:
            FrontEndMenuManager.DrawWindowedText(
                rect.cornerA[0], rect.cornerA[1], rect.cornerB[0],
                rect.gxt1, rect.gxt2, rect.alignment);
            break;
        case 2:
            FrontEndMenuManager.DrawWindow(area, rect.gxt1, 0,
                                           CRGBA(0, 0, 0, 190),
                                           rect.textboxStyle, true);
            break;
        case 3:
            CSprite2d::DrawRect(area, color);
            break;
        case 4:
            reinterpret_cast<CSprite2d*>(ScriptSprites)[rect.textureId]
                .Draw(area, color);
            break;
        case 5: {
            float cx = (rect.cornerA[0] + rect.cornerB[0]) * 0.5f;
            float cy = (rect.cornerA[1] + rect.cornerB[1]) * 0.5f;
            float dx = cx - rect.cornerA[0];
            float dy = cy - rect.cornerA[1];
            float sinA = std::sin(rect.angle);
            float cosA = std::cos(rect.angle);
            auto rot = [&](float px, float py, float& ox, float& oy) {
                ox = cx + px * cosA - py * sinA;
                oy = cy + px * sinA + py * cosA;
            };
            float x1, y1, x2, y2, x3, y3, x4, y4;
            rot(-dx, -dy, x1, y1);
            rot(dx, -dy, x2, y2);
            rot(-dx, dy, x3, y3);
            rot(dx, dy, x4, y4);
            reinterpret_cast<CSprite2d*>(ScriptSprites)[rect.textureId]
                .Draw(x1, y1, x2, y2, x3, y3, x4, y4, color);
            break;
        }
        }
    }
}

void CTheScripts::WipeLocalVariableMemoryForMissionScript() { // 0x3F36EC
    std::memset(LocalVariablesForCurrentMission, 0, 4096);
}

bool CTheScripts::CheckScriptVersion(unsigned long long, char*) { // 0x3F372C stub
    return true;
}

bool CTheScripts::CheckStreamedScriptVersion(RwStream*, char*) { // 0x3F748C
    return true;
}

CRunningScript* CTheScripts::StartNewScript(uint8* ip) { // 0x3F38D8
    CRunningScript* script = pIdleScripts;
    if (!script)
        return nullptr;
    pIdleScripts = At<CRunningScript*>(script, 0x00);
    if (pIdleScripts)
        At<CRunningScript*>(pIdleScripts, 0x08) = nullptr;
    ResetScript(script, ip);
    PushActive(script);
    return script;
}

CRunningScript* CTheScripts::StartNewScript(uint8* ip, uint16 index) { // 0x3F39B4
    CRunningScript* wanted = &ScriptsArray[index];
    for (CRunningScript* s = pIdleScripts; s;
         s = At<CRunningScript*>(s, 0x00)) {
        if (s != wanted)
            continue;
        CRunningScript* next = At<CRunningScript*>(s, 0x00);
        CRunningScript* prev = At<CRunningScript*>(s, 0x08);
        if (prev)
            At<CRunningScript*>(prev, 0x00) = next;
        else
            pIdleScripts = next;
        if (next)
            At<CRunningScript*>(next, 0x08) = prev;
        ResetScript(s, ip);
        PushActive(s);
        return s;
    }
    return nullptr;
}

int32 CTheScripts::GetScriptIndexFromPointer(CRunningScript* script) { // 0x3F3AB8
    return static_cast<int32>(script - ScriptsArray);
}

void CTheScripts::StartTestScript() { // 0x3F407C
    CRunningScript* script = pIdleScripts;
    if (!script)
        return;
    pIdleScripts = At<CRunningScript*>(script, 0x00);
    if (pIdleScripts)
        At<CRunningScript*>(pIdleScripts, 0x08) = nullptr;
    ResetScript(script, ScriptSpace);
    PushActive(script);
}

bool CTheScripts::IsPlayerOnAMission() { // 0x3F4158
    return OnAMissionFlag != 0 &&
           At<int32>(ScriptSpace, static_cast<std::size_t>(OnAMissionFlag)) == 1;
}

char* CTheScripts::CurrentMissionName() { // 0x3F7494
    for (CRunningScript* s = pActiveScripts; s;
         s = At<CRunningScript*>(s, 0x00)) {
        char* name = reinterpret_cast<char*>(s) + 0x10;
        if (At<uint8>(s, 0x116) && std::strcmp(name, "noname") != 0)
            return name;
    }
    return const_cast<char*>("");
}

void CTheScripts::Init() { // 0x3F2AB0
    std::memset(ScriptSpace, 0, sizeof(ScriptSpace));
    std::memset(LocalVariablesForCurrentMission, 0, 4096);
    // All 96 scripts onto the idle list, head = ScriptsArray[95].
    pActiveScripts = nullptr;
    pIdleScripts = nullptr;
    for (int32 i = 0; i < 96; ++i) {
        CRunningScript* s = &ScriptsArray[i];
        // CRunningScript::Init per slot (batch62: orig Init
        // meninggalkan ScriptName "noname" di ScriptsArray[0]
        // sesudah tabel di-nol-kan fixture, rev nol -- fail
        // glob@27272 orig=6e rev=00 batch61; field Init lain
        // ScriptBrainType=-1/DeatharrestCheckEnabled=1 dari
        // RunningScript.cpp Init TERAMATI).
        uint8* raw = static_cast<uint8*>(static_cast<void*>(s));
        std::memcpy(raw + 0x10, "noname", 7); // byte 7 untouched
        std::memset(raw + 0x18, 0, 0x52);
        std::memset(raw + 0x6C, 0, 0xA8); // Locals[42]
        At<uint8>(s, 0x114) = 0; // bActive
        At<uint8>(s, 0x115) = 0; // CmpFlag
        At<uint8>(s, 0x116) = 0; // IsThisAMissionScript
        At<uint8>(s, 0x117) = 0; // bIsThisAStreamedScript
        At<uint8>(s, 0x118) = 0; // bIsThisAMiniGameScript
        At<uint8>(s, 0x119) = 0xFF; // ScriptBrainType = -1
        At<int32>(s, 0x11C) = 0; // ActivateTime
        At<uint16>(s, 0x120) = 0; // AndOrState
        At<uint8>(s, 0x122) = 0; // NotForLatestExpression
        At<uint8>(s, 0x123) = 1; // DeatharrestCheckEnabled
        At<uint8>(s, 0x124) = 0; // DoneDeatharrest
        At<int32>(s, 0x128) = 0; // EndOfScriptedCutscenePC
        At<uint8>(s, 0x12C) = 0; // ThisMustBeTheOnlyMissionRunning
        At<CRunningScript*>(s, 0x00) = pIdleScripts;
        At<CRunningScript*>(s, 0x08) = nullptr;
        if (pIdleScripts)
            At<CRunningScript*>(pIdleScripts, 0x08) = s;
        pIdleScripts = s;
    }
    // MissionCleanUp: 75 entries of 8 bytes + trailing byte.
    for (int32 i = 0; i < 75; ++i) {
        MissionCleanUp[i * 8] = 0;
        At<int32>(MissionCleanUp, static_cast<std::size_t>(i * 8 + 4)) = 0;
    }
    MissionCleanUp[600] = 0;
    for (int32 i = 0; i < 6; ++i) { // UpsideDownCars {-1, 0} pattern
        At<int32>(UpsideDownCars, static_cast<std::size_t>(i * 8)) = -1;
        At<int32>(UpsideDownCars, static_cast<std::size_t>(i * 8 + 4)) = 0;
    }
    for (int32 i = 0; i < 16; ++i) { // StuckCars 16 * 0x24
        uint8* e = StuckCars + i * 0x24;
        At<int32>(e, 0x00) = -1;
        At<CVector>(e, 0x04) = CVector(-5000.0f, -5000.0f, -5000.0f);
        At<int32>(e, 0x10) = -1;
        std::memset(e + 0x14, 0, 0x0E);
    }
    reinterpret_cast<CScriptsForBrains*>(ScriptsForBrains)->Init();
    reinterpret_cast<CScriptResourceManager*>(ScriptResourceManager)
        ->Initialise();
    for (auto& e : EntitiesWaitingForScriptBrain) {
        e.entity = nullptr;
        e.brainIndex = -1;
    }
    bool loadedMissionPack = false;
    if (CGame::bMissionPackGame) {
        while (!FrontEndMenuManager.CheckMissionPackValidMenu()) {
        }
        CFileMgr::SetDirMyDocuments();
        std::sprintf(gString, "MPACK//MPACK%d//SCR.SCM",
                     static_cast<int32>(m_nMenuIndex));
        void* file = CFileMgr::OpenFile(gString, "rb");
        int32 read = CFileMgr::ReadBytes(
            reinterpret_cast<unsigned long long>(file),
            reinterpret_cast<char*>(ScriptSpace), 270000);
        CFileMgr::CloseFile(reinterpret_cast<unsigned long long>(file));
        if (read >= 1) {
            TheText.Load(0);
            loadedMissionPack = true;
        }
        CFileMgr::SetDir("");
    }
    if (!loadedMissionPack) {
        CFileMgr::SetDir("data\\script");
        void* file = CFileMgr::OpenFile("mainV1.scm", "rb");
        // quirk: no null check on file in the original.
        CFileMgr::ReadBytes(reinterpret_cast<unsigned long long>(file),
                            reinterpret_cast<char*>(ScriptSpace), 270000);
        CFileMgr::CloseFile(reinterpret_cast<unsigned long long>(file));
        CFileMgr::SetDir("");
    }
    StoreVehicleIndex = -1;
    StoreVehicleWasRandom = 1;
    OnAMissionFlag = 0;
    LastMissionPassedTime = -1;
    LastRandomPedId = -1;
    std::memset(UsedObjectArray, 0, sizeof(UsedObjectArray));
    NumberOfUsedObjects = 0;
    ReadObjectNamesFromScript();
    UpdateObjectIndices();
    bAlreadyRunningAMissionScript = 0;
    bUsingAMultiScriptFile = 1;
    std::memset(MultiScriptArray, 0, sizeof(MultiScriptArray));
    MainScriptSize = 0;
    LargestMissionScriptSize = 0;
    NumberOfMissionScripts = 0;
    NumberOfExclusiveMissionScripts = 0;
    LargestNumberOfMissionScriptLocalVariables = 0;
    ReadMultiScriptFileOffsetsFromScript();
    if (!CGame::bMissionPackGame)
        reinterpret_cast<CStreamedScripts*>(StreamedScripts)
            ->ReadStreamedScriptData();
    FailCurrentMission = 0;
    ScriptPickupCycleIndex = 0;
    bMiniGameInProgress = 0;
    bDisplayNonMiniGameHelpMessages = 1;
    ForceRandomCarModel = -1;
    bPlayerHasMetDebbieHarry = 0;
    RiotIntensity = 0;
    bPlayerIsOffTheMap = 0;
    RadarZoomValue = 0;
    RadarShowBlipOnAllLevels = 0;
    HideAllFrontEndMapBlips = 0;
    bDisplayHud = 1;
    fCameraHeadingWhenPlayerIsAttached = 0.0f;
    fCameraHeadingStepWhenPlayerIsAttached = 0.0f;
    bEnableCraneRaise = 1;
    bEnableCraneLower = 1;
    bEnableCraneRelease = 1;
    bDrawCrossHair = 0;
    gAllowScriptedFixedCameraCollision = 0;
    bAddNextMessageToPreviousBriefs = 1;
    bScriptHasFadedOut = 0;
    bDrawOddJobTitleBeforeFade = 1;
    bDrawSubtitlesBeforeFade = 1;
    for (auto& s : ScriptSphereArray) {
        s.used = 0;
        s.id = 1;
        s.uniqueId = 0;
        s.pos = CVector(0.0f, 0.0f, 0.0f);
        s.radius = 0.0f;
    }
    float screenWidth = static_cast<float>(At<int32>(RsGlobal, 8));
    for (auto& t : IntroTextLines) {
        t.scale[0] = 0.48f;
        t.scale[1] = 1.12f;
        t.color[0] = t.color[1] = t.color[2] = 225;
        t.color[3] = 255;
        t.flags = 0;
        t.wrapX = screenWidth;
        t.centreSize = screenWidth;
        t.bgColor[0] = t.bgColor[1] = t.bgColor[2] = t.bgColor[3] = 128;
        t.proportional = 1;
        t.dropShadowColor[0] = t.dropShadowColor[1] =
            t.dropShadowColor[2] = 0;
        t.dropShadowColor[3] = 255;
        // unaligned int16 at +0x21 in the original
        std::memcpy(reinterpret_cast<uint8*>(&t) + 0x21, "\x02\x00", 2);
        t._b23 = 0;
        t._b24 = 0;
        t.fontStyle = 1;
        t.pos[0] = t.pos[1] = 0.0f;
        t.gxt[0] = 0;
        t.number1 = -1;
        t.number2 = -1;
    }
    NumberOfIntroTextLinesThisFrame = 0;
    UseTextCommands = 0;
    bUseMessageFormatting = 0;
    MessageCentre = 0;
    MessageWidth = 0;
    for (auto& r : IntroRectangles) {
        r.type = 0;
        r.drawBeforeFade = 0;
        r.textureId = -1;
        r.cornerA[0] = r.cornerA[1] = r.cornerB[0] = r.cornerB[1] = 0.0f;
        r.angle = 0.0f;
        r.color[0] = r.color[1] = r.color[2] = r.color[3] = 255;
        r.gxt1[0] = 0;
        r.textboxStyle = 3;
        // quirk: bytes +0x21..+0x37 left untouched by the original.
    }
    NumberOfIntroRectanglesThisFrame = 0;
    RemoveScriptTextureDictionary();
    for (auto& b : BuildingSwapArray) {
        b.building = nullptr;
        b.newModel = -1;
        b.oldModel = -1;
    }
    std::memset(InvisibilitySettingArray, 0,
                sizeof(InvisibilitySettingArray));
    ClearAllSuppressedCarModels();
    ClearAllVehicleModelsBlockedByScript();
    InitialiseAllConnectLodObjects();
    InitialiseSpecialAnimGroupsAttachedToCharModels();
    for (auto& e : ScriptEffectSystemArray) {
        e.used = 0;
        e.id = 1;
        e.fx = nullptr;
    }
    for (auto& l : ScriptSearchLightArray) {
        std::memset(static_cast<void*>(&l), 0, sizeof(l));
        l.shadow = 1;
        l.id = 1;
    }
    NumberOfScriptSearchLights = 0;
    for (auto& c : ScriptCheckpointArray) {
        c.used = 0;
        c.id = 1;
        c.checkpoint = nullptr;
    }
    NumberOfScriptCheckpoints = 0;
    for (auto& s : ScriptSequenceTaskArray) {
        s.used = 0;
        s.id = 1;
    }
    CScripted2dEffects::Init();
    CTaskSequences::Init();
    CPedGroups::Init();
    CInformFriendsEventQueue::Init();
    CInformGroupEventQueue::Init();
    if (!CDecisionMakerTypes::m_pPedDecisionTypes) {
        void* mem = operator new(0xF1C0);
        CDecisionMakerTypes::m_pPedDecisionTypes =
            new (mem) CDecisionMakerTypes();
    }
}

void CTheScripts::Process() { // 0x3F3AD8
    static int32 TimeToWaitTill;   // 0xA0022C
    static uint8 RestoredHealth;   // 0xA00230
    CommandsExecuted = 0;
    ScriptsUpdated = 0;
    reinterpret_cast<CUpsideDownCarCheck*>(UpsideDownCars)->UpdateTimers();
    reinterpret_cast<CStuckCarCheck*>(StuckCars)->Process();
    reinterpret_cast<CMissionCleanup*>(MissionCleanUp)
        ->CheckIfCollisionHasLoadedForMissionObjects();
    DrawScriptSpheres();
    ProcessAllSearchLights();
    ProcessWaitingForScriptBrainArray();
    if (FailCurrentMission > 0)
        --FailCurrentMission;
    if (UseTextCommands) {
        for (auto& t : IntroTextLines) {
            t.wrapX = 182.0f;
            t.centreSize = 640.0f;
        }
        NumberOfIntroTextLinesThisFrame = 0;
        for (auto& r : IntroRectangles) {
            r.type = 0;
            r.drawBeforeFade = 0;
        }
        NumberOfIntroRectanglesThisFrame = 0;
        if (UseTextCommands == 1)
            UseTextCommands = 0;
    }
    switch (AllowMissionReplay) {
    case 2:
        AllowMissionReplay = 3;
        TimeToWaitTill =
            static_cast<int32>(CTimer::m_snTimeInMilliseconds) + 4000;
        break;
    case 3:
        if (TimeToWaitTill <
            static_cast<int32>(CTimer::m_snTimeInMilliseconds))
            AllowMissionReplay = 4;
        break;
    case 4:
        AllowMissionReplay = 5;
        Menu_ShowMissionRetry();
        break;
    case 6:
        AllowMissionReplay = 7;
        RestoredHealth = 0;
        TimeToWaitTill =
            static_cast<int32>(CTimer::m_snTimeInMilliseconds) + 500;
        break;
    case 7:
        if (!RestoredHealth) {
            RestoredHealth = 1;
            CPed* ped = FindPlayerPed(-1);
            if (ped) {
                void* info = At<void*>(ped, 0x540);
                if (info)
                    At<float>(ped, 0x6AC) =
                        static_cast<float>(At<uint8>(info, 0x18B));
            }
        }
        AllowMissionReplay = 0;
        break;
    default:
        break;
    }
    uint32 delta = static_cast<uint32>(
        CTimer::ms_fTimeStepNonClipped / 50.0f * 1000.0f);
    At<int32>(LocalVariablesForCurrentMission, 32 * 4) +=
        static_cast<int32>(delta);
    At<int32>(LocalVariablesForCurrentMission, 33 * 4) +=
        static_cast<int32>(delta);
    CLoadingScreen::NewChunkLoaded();
    for (CRunningScript* s = pActiveScripts; s;) {
        ++ScriptsUpdated;
        At<int32>(s, 0x10C) += static_cast<int32>(delta);
        At<int32>(s, 0x110) += static_cast<int32>(delta);
        CRunningScript* next = At<CRunningScript*>(s, 0x00);
        bool skip = false;
        if (At<uint8>(s, 0x116)) {
            // quirk: pre-decrement, stored only when result >= 0.
            int32 left = skipMissionStartCount - 1;
            if (left >= 0) {
                skipMissionStartCount = left;
                skip = true;
            }
        }
        if (!skip)
            RunningScriptProcess(s);
        if (!next || !At<uint8>(next, 0x114))
            break;
        s = next;
    }
    DoingCheckpointLoad = 0;
    CLoadingScreen::NewChunkLoaded();
    // Ped pool: base +0, flags +8, count +0x10, stride 0x9C8 (TERAMATI).
    void* pool = CPools::ms_pPedPool;
    void* base = At<void*>(pool, 0);
    int8* flags = At<int8*>(pool, 8);
    int32 count = At<int32>(pool, 0x10);
    for (int32 i = count - 1; i >= 0; --i) {
        if (flags[i] < 0)
            continue;
        void* ped = static_cast<uint8*>(base) +
                    static_cast<std::size_t>(i) * 0x9C8;
        if (At<uint8>(ped, 0x548) == 2) {
            void* intelligence = At<void*>(ped, 0x538);
            // CEventGroup-ish RecordEventForScript(0, 0) via vtable-less
            // direct call in the original; declared here by asm label.
            extern void RecordEventForScript(void*, int32, int32)
                asm("_ZN16CPedIntelligence20RecordEventForScriptEii");
            RecordEventForScript(intelligence, 0, 0);
        }
    }
}

// ------------------------------------------------------------------
// Suppressed / blocked vehicle models. Quirk (both Add functions):
// when the array is full the model is written one past the end,
// overwriting the following global.
void CTheScripts::ClearAllSuppressedCarModels() { // 0x3F8CB0
    std::memset(SuppressedVehicleModels, 0xFF,
                sizeof(SuppressedVehicleModels));
}
void CTheScripts::AddToSuppressedCarModelArray(int32 model) { // 0x3F8CD4
    // Two passes (TERAMATI disasm + device A/B): the whole
    // table is scanned for a duplicate first, so a hole before
    // an existing entry does not create a second copy.
    for (uint8 i = 0; i < 40; ++i)
        if (SuppressedVehicleModels[i] == model)
            return;
    uint8 i = 0;
    while (i < 40 && SuppressedVehicleModels[i] != -1)
        i = static_cast<uint8>(i + 1);
    SuppressedVehicleModels[i] = model; // i == 40: quirk OOB
}
bool CTheScripts::HasCarModelBeenSuppressed(int32 model) { // 0x3F8D2C
    for (uint8 i = 0; i < 40; ++i)
        if (SuppressedVehicleModels[i] == model)
            return true;
    return false;
}
void CTheScripts::RemoveFromSuppressedCarModelArray(int32 model) { // 0x3F8D68
    for (uint8 i = 0; i < 40; ++i)
        if (SuppressedVehicleModels[i] == model)
            SuppressedVehicleModels[i] = -1;
}
void CTheScripts::ClearAllVehicleModelsBlockedByScript() { // 0x3F8DB0
    std::memset(VehicleModelsBlockedByScript, 0xFF,
                sizeof(VehicleModelsBlockedByScript));
}
void CTheScripts::AddToVehicleModelsBlockedByScript(int32 model) { // 0x3F8DD4
    // Two passes like AddToSuppressedCarModelArray (TERAMATI).
    for (uint8 i = 0; i < 20; ++i)
        if (VehicleModelsBlockedByScript[i] == model)
            return;
    uint8 i = 0;
    while (i < 20 && VehicleModelsBlockedByScript[i] != -1)
        i = static_cast<uint8>(i + 1);
    VehicleModelsBlockedByScript[i] = model; // i == 20: quirk OOB
}
bool CTheScripts::HasVehicleModelBeenBlockedByScript(int32 model) { // 0x3F8F08
    for (uint8 i = 0; i < 20; ++i)
        if (VehicleModelsBlockedByScript[i] == model)
            return true;
    return false;
}
void CTheScripts::RemoveFromVehicleModelsBlockedByScript(int32 model) { // 0x3F902C
    for (uint8 i = 0; i < 20; ++i)
        if (VehicleModelsBlockedByScript[i] == model)
            VehicleModelsBlockedByScript[i] = -1;
}

// ------------------------------------------------------------------
void CTheScripts::AddToWaitingForScriptBrainArray(CEntity* entity,
                                                  int16 brainIndex) { // 0x3F96A4
    // quirk: remembers the LAST empty slot, not the first.
    int32 slot = -1;
    for (int32 i = 0; i < 150; ++i) {
        if (EntitiesWaitingForScriptBrain[i].entity == entity)
            return;
        if (!EntitiesWaitingForScriptBrain[i].entity)
            slot = i;
    }
    if (slot < 0)
        return;
    EntitiesWaitingForScriptBrain[slot].entity = entity;
    entity->RegisterReference(&EntitiesWaitingForScriptBrain[slot].entity);
    EntitiesWaitingForScriptBrain[slot].brainIndex = brainIndex;
}

void CTheScripts::RemoveFromWaitingForScriptBrainArray(CEntity* entity,
                                                       int16 brainIndex) { // 0x3F98B8
    for (auto& e : EntitiesWaitingForScriptBrain) {
        if (e.entity != entity)
            continue;
        if (!IsMissionLoad &&
            e.brainIndex != static_cast<int16>(static_cast<uint16>(brainIndex)))
            continue;
        if (e.entity)
            e.entity->CleanUpOldReference(&e.entity);
        e.entity = nullptr;
        e.brainIndex = -1;
    }
}

void CTheScripts::ProcessWaitingForScriptBrainArray() { // 0x3F9D20
    void* player = CWorld::Players +
                   static_cast<std::size_t>(CWorld::PlayerInFocus) * 0x4B8;
    if (!At<void*>(player, 0))
        return;
    CVector centre = *FindPlayerCentreOfWorld(CWorld::PlayerInFocus);
    for (auto& e : EntitiesWaitingForScriptBrain) {
        if (!e.entity)
            continue;
        uint8* brain = ScriptsForBrains +
                       static_cast<std::size_t>(e.brainIndex) * 20;
        int8 type = At<int8>(brain, 2);
        if (type > 4 || type < 0)
            continue;
        int32 brainIdx = -1;
        if (type == 0 || type == 3) {
            brainIdx = At<uint8>(e.entity, 0x97C);
        } else if (type == 1 || type == 4) {
            uint32 flags = (At<uint64>(e.entity, 0x1A4) >> 20) & 3;
            if (flags == 2) {
                brainIdx = At<uint8>(e.entity, 0x1D4);
            } else if (flags == 1) {
                int16 other = At<int16>(e.entity, 0x1D4);
                uint8* otherBrain = ScriptsForBrains +
                                    static_cast<std::size_t>(other) * 20;
                if (At<int8>(otherBrain, 2) != 1)
                    continue;
                CVector pos = EntityPos(e.entity);
                CVector d(pos.x - centre.x, pos.y - centre.y,
                          pos.z - centre.z);
                float dist = std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
                if (!(dist < At<float>(brain, 8)))
                    continue;
                brainIdx = other;
            } else {
                continue;
            }
        } else {
            continue; // type 2
        }
        if (type == 1) {
            uint64& flags = At<uint64>(e.entity, 0x1A4);
            flags = (flags & ~(uint64(3) << 20)) | (uint64(2) << 20);
        }
        uint8* chosen = ScriptsForBrains +
                        static_cast<std::size_t>(brainIdx) * 20;
        int32 model = At<int16>(chosen, 0) + 0x6676;
        uint8 state = CStreaming::ms_aInfoForModel[model * 20 + 0x10];
        if (state == 1)
            reinterpret_cast<CScriptsForBrains*>(ScriptsForBrains)
                ->StartNewStreamedScriptBrain(
                    static_cast<uint8>(brainIdx), e.entity, 0);
        else
            CStreaming::RequestModel(model, 4);
    }
}

// ------------------------------------------------------------------
void CTheScripts::ReinitialiseSwitchStatementData() { // 0x3FF450
    NumberOfEntriesStillToReadForSwitch = 0;
    ValueToCheckInSwitchStatement = 0;
    SwitchDefaultExists = 0;
    SwitchDefaultAddress = 0;
    NumberOfEntriesInSwitchTable = 0;
}

void CTheScripts::AddToSwitchJumpTable(int32 value, int32 label) { // 0x3FF490
    // quirk: no bounds check against the 75-entry table.
    SwitchJumpTable[NumberOfEntriesInSwitchTable].value = value;
    SwitchJumpTable[NumberOfEntriesInSwitchTable].label = label;
    ++NumberOfEntriesInSwitchTable;
}

void CTheScripts::UseSwitchJumpTable(int32* outLabel) { // 0x3FF4B8
    *outLabel = 0;
    int32 value = ValueToCheckInSwitchStatement;
    uint8 count = static_cast<uint8>(NumberOfEntriesInSwitchTable);
    uint8 lo = 0;
    uint8 hi = static_cast<uint8>(count - 1);
    if (hi >= 2) {
        while (hi - lo > 1) {
            uint8 mid = static_cast<uint8>((lo + hi) >> 1);
            // Original exits on mid equality (TERAMATI disasm),
            // so duplicate values yield the mid label, not the
            // hi/lo label a continued search would pick.
            if (SwitchJumpTable[mid].value == value) {
                *outLabel = SwitchJumpTable[mid].label;
                ReinitialiseSwitchStatementData();
                return;
            }
            if (value > SwitchJumpTable[mid].value)
                lo = mid;
            else
                hi = mid;
        }
    }
    // quirk: table[hi]/table[lo] read even when count == 0, and the
    // default address is used even if SwitchDefaultExists is false.
    if (SwitchJumpTable[hi].value == value)
        *outLabel = SwitchJumpTable[hi].label;
    else if (SwitchJumpTable[lo].value == value)
        *outLabel = SwitchJumpTable[lo].label;
    else
        *outLabel = SwitchDefaultAddress;
    ReinitialiseSwitchStatementData();
}

// ------------------------------------------------------------------
void CTheScripts::InitialiseConnectLodObjects(uint16 index) { // 0x3FFB48
    ScriptConnectLodsObjects[index].handleA = -1;
    ScriptConnectLodsObjects[index].handleB = -1;
}
void CTheScripts::InitialiseAllConnectLodObjects() { // 0x3FFB60
    std::memset(ScriptConnectLodsObjects, 0xFF,
                sizeof(ScriptConnectLodsObjects));
}

namespace {
// Object pool handle: index << 8 | flags[index], stride 0x220.
int32 ObjectHandle(CObject* object) {
    void* pool = CPools::ms_pObjectPool;
    void* base = At<void*>(pool, 0);
    int8* flags = At<int8*>(pool, 8);
    int32 index = static_cast<int32>(
        (static_cast<uint8*>(static_cast<void*>(object)) -
         static_cast<uint8*>(base)) /
        0x220);
    return (index << 8) | static_cast<uint8>(flags[index]);
}
CObject* ObjectFromHandle(int32 handle) {
    if (handle < 0)
        return nullptr;
    void* pool = CPools::ms_pObjectPool;
    void* base = At<void*>(pool, 0);
    int8* flags = At<int8*>(pool, 8);
    int32 index = handle >> 8;
    if (static_cast<uint8>(flags[index]) != static_cast<uint8>(handle))
        return nullptr;
    return reinterpret_cast<CObject*>(static_cast<uint8*>(base) +
                                      static_cast<std::size_t>(index) *
                                          0x220);
}
} // namespace

void CTheScripts::AddToListOfConnectedLodObjects(CObject* a,
                                                 CObject* b) { // 0x3FFB84
    int32 handleA = ObjectHandle(a);
    int32 handleB = ObjectHandle(b);
    for (auto& e : ScriptConnectLodsObjects) {
        if (e.handleA == handleA && e.handleB == handleB)
            return;
        if (e.handleA == -1) {
            e.handleA = handleA;
            e.handleB = handleB;
            return;
        }
    }
}

bool CTheScripts::ScriptConnectLodsFunction(int32 handleA,
                                            int32 handleB) { // 0x3FFD40
    CObject* a = ObjectFromHandle(handleA);
    CObject* b = ObjectFromHandle(handleB);
    if (!a || !b)
        return false;
    At<CObject*>(a, 0x50) = b;
    At<uint8>(b, 0x58) = static_cast<uint8>(At<uint8>(b, 0x58) + 1);
    CWorld::Remove(b);
    b->SetupBigBuilding();
    CWorld::Add(b);
    return true;
}

// ------------------------------------------------------------------
void CTheScripts::InitialiseSpecialAnimGroup(uint16 index) { // 0x404844
    ScriptAttachedAnimGroups[index].model = -1;
    ScriptAttachedAnimGroups[index].name[0] = 0;
}
void CTheScripts::InitialiseSpecialAnimGroupsAttachedToCharModels() { // 0x404868
    for (uint16 i = 0; i < 8; ++i)
        InitialiseSpecialAnimGroup(i);
}
void CTheScripts::AddToListOfSpecialAnimGroupsAttachedToCharModels(
    int32 model, char* name) { // 0x4048B8
    // Literal translation (TERAMATI disasm + device A/B): the
    // scan remembers the LAST empty slot (entries 0/1 have
    // their own slot arithmetic), and a full table overwrites
    // slot 0 instead of dropping the entry.
    int32 slot = -1;
    for (int32 i = 0; i < 8; ++i) {
        auto& e = ScriptAttachedAnimGroups[i];
        if (e.model == model && std::strcmp(e.name, name) == 0)
            return;
        if (i == 0)
            slot = (e.model != model && e.model == -1) ? 0 : -1;
        else if (i == 1) {
            // csinc slot, slot, wzr, ne: occupied leaves slot
            // unchanged, empty sets slot = 1 (TERAMATI @0x404928).
            if (e.model != model && e.model == -1)
                slot = 1;
        } else if (e.model != model && e.model == -1)
            slot = i;
    }
    if (ScriptAttachedAnimGroups[7].model == -1)
        slot = 7;
    if (slot == -1)
        return;
    ScriptAttachedAnimGroups[slot].model = model;
    // quirk: unbounded, 16-byte field
    std::strcpy(ScriptAttachedAnimGroups[slot].name, name);
}
bool CTheScripts::ScriptAttachAnimGroupToCharModel(int32 model,
                                                   char* name) { // 0x404A6C
    void* modelInfo = CModelInfo::ms_modelInfoPtrs[model];
    void** vtable = At<void**>(modelInfo, 0);
    using GetAnimBlock = int32 (*)(void*);
    using SetAnimBlock = void (*)(void*, const char*);
    using Setup = void (*)(void*);
    auto getBlock = reinterpret_cast<GetAnimBlock>(vtable[0x78 / 8]);
    if (getBlock(modelInfo) == CAnimManager::GetAnimationBlockIndex(name))
        return false;
    reinterpret_cast<SetAnimBlock>(vtable[0x68 / 8])(modelInfo, name);
    reinterpret_cast<Setup>(vtable[0x70 / 8])(modelInfo);
    return true;
}

// ------------------------------------------------------------------
void CTheScripts::AddToInvisibilitySwapArray(CEntity* entity,
                                             bool visible) { // 0x413E6C
    if (At<uint8>(entity, 0x4A))
        return;
    for (auto& e : InvisibilitySettingArray) {
        if (e == entity) {
            if (visible)
                e = nullptr;
            return;
        }
    }
    if (visible)
        return;
    for (auto& e : InvisibilitySettingArray) {
        if (!e) {
            e = entity;
            return;
        }
    }
}

void CTheScripts::AddToBuildingSwapArray(CBuilding* building,
                                         int32 oldModel,
                                         int32 newModel) { // 0x415DE0
    if (At<uint8>(building, 0x4A))
        return;
    for (auto& e : BuildingSwapArray) {
        if (e.building == building) {
            if (e.oldModel == newModel) {
                e.building = nullptr;
                e.newModel = -1;
                e.oldModel = -1;
            } else {
                e.newModel = newModel;
            }
            return;
        }
    }
    for (auto& e : BuildingSwapArray) {
        if (!e.building) {
            e.building = building;
            e.newModel = newModel;
            e.oldModel = oldModel;
            return;
        }
    }
}

void CTheScripts::UndoBuildingSwaps() { // 0x4163DC
    for (auto& e : BuildingSwapArray) {
        if (e.building)
            e.building->ReplaceWithNewModel(e.oldModel);
        e.building = nullptr;
        e.newModel = 0; // INFERENSI r17 diff orig=00 rev=ff
        e.oldModel = 0;
    }
}

void CTheScripts::UndoEntityInvisibilitySettings() { // 0x416430
    for (auto& e : InvisibilitySettingArray) {
        if (e) {
            At<uint64>(e, 0x28) |= 0x80;
            At<uint64>(e, 0x28) |= 1;
        }
        e = nullptr;
    }
}

// ------------------------------------------------------------------
// Script-thing references: index | generation << 16.
// Types: 0 sphere, 1 effect, 2 searchlight, 3 checkpoint, 4 sequence,
// 5 fire, 6 2d effect, 7 decision maker, 8 ped group.
namespace {
void EnsureDecisionMakerTypes() {
    if (!CDecisionMakerTypes::m_pPedDecisionTypes) {
        void* mem = operator new(0xF1C0);
        CDecisionMakerTypes::m_pPedDecisionTypes =
            new (mem) CDecisionMakerTypes();
    }
}
// id/active lookup per type; returns false for unknown type.
bool ScriptThingState(int32 index, uint8 type, uint16& id, bool& active) {
    switch (type) {
    case 0:
        id = CTheScripts::ScriptSphereArray[index].id;
        active = CTheScripts::ScriptSphereArray[index].used != 0;
        return true;
    case 1:
        id = CTheScripts::ScriptEffectSystemArray[index].id;
        active = CTheScripts::ScriptEffectSystemArray[index].used != 0;
        return true;
    case 2:
        id = CTheScripts::ScriptSearchLightArray[index].id;
        active = CTheScripts::ScriptSearchLightArray[index].used != 0;
        return true;
    case 3:
        id = CTheScripts::ScriptCheckpointArray[index].id;
        active = CTheScripts::ScriptCheckpointArray[index].used != 0;
        return true;
    case 4:
        id = CTheScripts::ScriptSequenceTaskArray[index].id;
        active = CTheScripts::ScriptSequenceTaskArray[index].used != 0;
        return true;
    case 5: {
        uint8* fire = gFireManager + static_cast<std::size_t>(index) * 0x38;
        id = At<uint16>(fire, 2);
        active = (At<uint8>(fire, 0) & 2) != 0;
        return true;
    }
    case 6:
        id = CScripted2dEffects::ScriptReferenceIndex[index];
        active = CScripted2dEffects::ms_activated[index] != 0;
        return true;
    case 7:
        EnsureDecisionMakerTypes();
        id = CDecisionMakerTypes::ScriptReferenceIndex[index];
        active = CDecisionMakerTypes::m_pPedDecisionTypes
                     ->m_bIsActive[index] != 0;
        return true;
    case 8:
        id = CPedGroups::ScriptReferenceIndex[index];
        active = CPedGroups::ms_activeGroups[index] != 0;
        return true;
    default:
        return false;
    }
}
void SetScriptThingId(int32 index, uint8 type, uint16 id) {
    switch (type) {
    case 0: CTheScripts::ScriptSphereArray[index].id = id; break;
    case 1: CTheScripts::ScriptEffectSystemArray[index].id = id; break;
    case 2: CTheScripts::ScriptSearchLightArray[index].id = id; break;
    case 3: CTheScripts::ScriptCheckpointArray[index].id = id; break;
    case 4:
        CTheScripts::ScriptSequenceTaskArray[index].id = id;
        CTheScripts::ScriptSequenceTaskArray[index].used = 1;
        break;
    case 5:
        At<uint16>(gFireManager + static_cast<std::size_t>(index) * 0x38,
                   2) = id;
        break;
    case 6: CScripted2dEffects::ScriptReferenceIndex[index] = id; break;
    case 7:
        EnsureDecisionMakerTypes(); // quirk: checked twice in original
        CDecisionMakerTypes::ScriptReferenceIndex[index] = id;
        break;
    case 8: CPedGroups::ScriptReferenceIndex[index] = id; break;
    default: break;
    }
}
} // namespace

int32 CTheScripts::GetActualScriptThingIndex(int32 ref, uint8 type) { // 0x415E9C
    if (ref == -1 || type > 8)
        return -1;
    int32 index = ref & 0xFFFF;
    uint16 generation = static_cast<uint16>(ref >> 16);
    uint16 id;
    bool active;
    if (!ScriptThingState(index, type, id, active))
        return -1;
    if (id != generation || !active)
        return -1;
    return index;
}

int32 CTheScripts::GetUniqueScriptThingIndex(int32 index, uint8 type) { // 0x41611C
    if (type != 7 && type != 8)
        return -1;
    uint16 id;
    bool active;
    ScriptThingState(index, type, id, active);
    return index | (static_cast<int32>(id) << 16);
}

int32 CTheScripts::GetNewUniqueScriptThingIndex(int32 index,
                                                uint8 type) { // 0x4161A0
    uint16 id;
    bool active;
    if (!ScriptThingState(index, type, id, active))
        return -1;
    id = NextGeneration(id);
    SetScriptThingId(index, type, id);
    return index | (static_cast<int32>(id) << 16);
}

uint32 CTheScripts::AddScriptSphere(uint32 id, CVector pos,
                                    float radius) { // 0x41606C
    int32 index = 0;
    while (index < 16 && ScriptSphereArray[index].used)
        ++index;
    // quirk: full array writes index 16, one past the end.
    tScriptSphere& sphere = ScriptSphereArray[index];
    sphere.id = NextGeneration(sphere.id);
    sphere.uniqueId = id + static_cast<uint32>(index);
    sphere.pos = pos;
    sphere.radius = radius;
    sphere.used = 1;
    return static_cast<uint32>(index) |
           (static_cast<uint32>(sphere.id) << 16);
}

void CTheScripts::RemoveScriptSphere(int32 ref) { // 0x4160CC
    int32 index = GetActualScriptThingIndex(ref, 0);
    if (index < 0)
        return;
    ScriptSphereArray[index].used = 0;
    ScriptSphereArray[index].uniqueId = 0;
}

void CTheScripts::DrawScriptSpheres() { // 0x416348
    for (auto& s : ScriptSphereArray) {
        if (!s.used)
            continue;
        C3dMarkers::PlaceMarkerSet(s.uniqueId, 1, s.pos, s.radius,
                                   COLMISSIONMARKER[0], COLMISSIONMARKER[1],
                                   COLMISSIONMARKER[2], 228, 0x800, 0.1f, 0);
    }
}

// ------------------------------------------------------------------
bool CTheScripts::IsVehicleStopped(CVehicle* vehicle) { // 0x417B5C
    float step = CTimer::ms_fTimeStep < CTimer::ms_fOldTimeStep
                     ? CTimer::ms_fTimeStep
                     : CTimer::ms_fOldTimeStep;
    return At<float>(vehicle, 0x120) <= step * 0.01f;
}

bool CTheScripts::IsPedStopped(CPed* ped) { // 0x416974
    if ((At<uint8>(ped, 0x585) & 1) && At<void*>(ped, 0x708)) {
        void* vehicle = At<void*>(ped, 0x708);
        return At<float>(vehicle, 0x120) <= CTimer::ms_fTimeStep * 0.01f;
    }
    if (ped->IsPlayer()) {
        void* clump = At<void*>(ped, 0x20);
        if (RpAnimBlendClumpGetAssociation(
                reinterpret_cast<RpClump*>(clump), 6) ||
            RpAnimBlendClumpGetAssociation(
                reinterpret_cast<RpClump*>(clump), 7) ||
            RpAnimBlendClumpGetAssociation(
                reinterpret_cast<RpClump*>(clump), 0x74) ||
            RpAnimBlendClumpGetAssociation(
                reinterpret_cast<RpClump*>(clump), 0x76))
            return false;
    }
    if (At<int32>(ped, 0x550) > 3)
        return false;
    if ((At<uint64>(ped, 0x584) & 0x601) != 1)
        return false;
    return At<float>(ped, 0x634) == 0.0f && At<float>(ped, 0x638) == 0.0f;
}

void CTheScripts::HighlightImportantArea(unsigned long long id, float x1, float y1,
                                         float x2, float y2,
                                         float height) { // 0x416A58
    float minX = x1 < x2 ? x1 : x2;
    float maxX = x1 < x2 ? x2 : x1;
    float minY = y1 < y2 ? y1 : y2;
    float maxY = y1 < y2 ? y2 : y1;
    CVector centre((minX + maxX) * 0.5f, (minY + maxY) * 0.5f, 0.0f);
    centre.z = height > -100.0f
                   ? height
                   : CWorld::FindGroundZForCoord(centre.x, centre.y) + 2.0f;
    CShadows::RenderIndicatorShadow(id, 2, nullptr, &centre,
                                    maxX - centre.x, 0.0f, 0.0f,
                                    centre.y - maxY, 0);
}

void CTheScripts::HighlightImportantAngledArea(
    unsigned long long id, float x1, float y1, float x2, float y2, float x3, float y3,
    float x4, float y4, float height) { // 0x418300
    float mx1 = (x1 + x2) * 0.5f, my1 = (y1 + y2) * 0.5f;
    float mx2 = (x2 + x3) * 0.5f, my2 = (y2 + y3) * 0.5f;
    float mx3 = (x3 + x4) * 0.5f, my3 = (y3 + y4) * 0.5f;
    float mx4 = (x4 + x1) * 0.5f, my4 = (y4 + y1) * 0.5f;
    float minX = mx1, maxX = mx1, minY = my1, maxY = my1;
    const float xs[3] = {mx2, mx3, mx4};
    const float ys[3] = {my2, my3, my4};
    for (int32 i = 0; i < 3; ++i) {
        if (xs[i] < minX) minX = xs[i];
        if (xs[i] > maxX) maxX = xs[i];
        if (ys[i] < minY) minY = ys[i];
        if (ys[i] > maxY) maxY = ys[i];
    }
    CVector centre((minX + maxX) * 0.5f, (minY + maxY) * 0.5f, 0.0f);
    // quirk: no +2 here, unlike HighlightImportantArea.
    centre.z = height > -100.0f
                   ? height
                   : CWorld::FindGroundZForCoord(centre.x, centre.y);
    CShadows::RenderIndicatorShadow(id, 2, nullptr, &centre,
                                    maxX - centre.x, 0.0f, 0.0f,
                                    centre.y - maxY, 0);
}

void CTheScripts::DrawDebugCube(float, float, float, float, float,
                                float) { // 0x416B04 stripped
}
void CTheScripts::DrawDebugAngledCube(float, float, float, float, float,
                                      float, float, float, float,
                                      float) { // 0x4184A4 stripped
}
void CTheScripts::ScriptDebugLine3D(float, float, float, float, float,
                                    float, uint32, uint32) { // 0x4199E0
}
void CTheScripts::RenderTheScriptDebugLines() { // 0x419BDC stripped
}

namespace {
// Debug squares only probe the ground; nothing is drawn (TERAMATI).
void ProbeGround(float x, float y) {
    uint8 colPoint[0x30];
    CEntity* entity = nullptr;
    CVector origin(x, y, -1000.0f);
    CWorld::ProcessVerticalLine(
        origin, 1000.0f, *reinterpret_cast<CColPoint*>(colPoint), entity,
        true, false, false, false, true, false, nullptr);
}
} // namespace

void CTheScripts::DrawDebugSquare(float x1, float y1, float x2,
                                  float y2) { // 0x416B08
    ProbeGround(x1, y1);
    ProbeGround(x2, y1);
    ProbeGround(x2, y2);
    ProbeGround(x1, y2);
}

void CTheScripts::DrawDebugAngledSquare(float x1, float y1, float x2,
                                        float y2, float x3, float y3,
                                        float x4, float y4) { // 0x4184A8
    ProbeGround(x1, y1);
    ProbeGround(x2, y2);
    ProbeGround(x3, y3);
    ProbeGround(x4, y4);
}

void CTheScripts::ScriptDebugCircle2D(float x, float y, float width,
                                      float height, int32 rgba) { // 0x4199E4
    RwRenderStateSet(8, reinterpret_cast<void*>(1));
    RwRenderStateSet(6, reinterpret_cast<void*>(0));
    RwRenderStateSet(12, reinterpret_cast<void*>(1));
    RwRenderStateSet(10, reinterpret_cast<void*>(5));
    RwRenderStateSet(11, reinterpret_cast<void*>(6));
    RwRenderStateSet(9, reinterpret_cast<void*>(2));
    RwRenderStateSet(1, reinterpret_cast<void*>(0));
    uint8 base[4] = {static_cast<uint8>(rgba >> 24),
                     static_cast<uint8>(rgba >> 16),
                     static_cast<uint8>(rgba >> 8),
                     static_cast<uint8>(rgba)};
    struct Vertex {
        float pos[3];
        uint8 color[4];
        uint8 _pad[0xC];
    };
    static_assert(sizeof(Vertex) == 0x1C, "debug vertex stride");
    for (int32 i = 0; i < 16; ++i) {
        float a1 = static_cast<float>(i) * 0.39269909f;
        float a2 = static_cast<float>(i + 1) * 0.39269909f;
        Vertex verts[2] = {};
        verts[0].pos[0] = x + std::sin(a1) * width;
        verts[0].pos[1] = y + std::cos(a1) * height;
        verts[1].pos[0] = x + std::sin(a2) * width;
        verts[1].pos[1] = y + std::cos(a2) * height;
        bool dim = i == static_cast<int32>(
                            (CTimer::m_snTimeInMilliseconds >> 6) & 0xF);
        for (int32 v = 0; v < 2; ++v)
            for (int32 c = 0; c < 4; ++c)
                verts[v].color[c] = dim
                    ? static_cast<uint8>(3 * base[c] >> 2)
                    : base[c];
        RwIm2DRenderLine_BUGFIX(
            reinterpret_cast<RwOpenGLVertex*>(verts), 2, 0, 1);
    }
    RwRenderStateSet(12, reinterpret_cast<void*>(0));
    RwRenderStateSet(6, reinterpret_cast<void*>(1));
    RwRenderStateSet(8, reinterpret_cast<void*>(1));
}

// ------------------------------------------------------------------
void CTheScripts::ClearSpaceForMissionEntity(const CVector& pos,
                                             CEntity* entity) { // 0x419BE0
    static uint8 aTempColPoints[1408]; // 0xA00288
    int16 modelIndex = At<int16>(entity, 0x32);
    void* modelInfo = CModelInfo::ms_modelInfoPtrs[modelIndex];
    void* colModel = At<void*>(modelInfo, 0x30);
    float radius = At<float>(colModel, 0x24);
    int16 count = 0;
    CEntity* found[16];
    CWorld::FindObjectsKindaColliding(pos, radius, false, &count, 16, found,
                                      false, true, true, false, false);
    for (int32 i = 0; i < count; ++i) {
        CEntity* other = found[i];
        if (other && (At<uint8>(other, 0x5A) & 7) == 3 &&
            (At<uint8>(other, 0x585) & 1))
            found[i] = nullptr;
    }
    void* ourCol = entity->GetColModel();
    for (int32 i = 0; i < count; ++i) {
        CEntity* other = found[i];
        if (!other || other == entity)
            continue;
        void* otherCol = other->GetColModel();
        void* bounds = At<void*>(otherCol, 0x30);
        if (!bounds)
            continue;
        int8 savedFlag = At<int8>(bounds, 6);
        if (savedFlag >= 1)
            At<int8>(bounds, 6) = 0;
        auto matrixOf = [](CEntity* e) -> void* {
            void* matrix = At<void*>(e, 0x18);
            if (!matrix) {
                reinterpret_cast<CPlaceable*>(e)->AllocateMatrix();
                matrix = At<void*>(e, 0x18);
                reinterpret_cast<CSimpleTransform*>(
                    static_cast<uint8*>(static_cast<void*>(e)) + 8)
                    ->UpdateMatrix(reinterpret_cast<CMatrix*>(matrix));
            }
            return matrix;
        };
        int32 hits = CCollision::ProcessColModels(
            *reinterpret_cast<const CMatrix*>(matrixOf(entity)),
            *reinterpret_cast<CColModel*>(ourCol),
            *reinterpret_cast<const CMatrix*>(matrixOf(other)),
            *reinterpret_cast<CColModel*>(otherCol),
            reinterpret_cast<CColPoint*>(aTempColPoints), nullptr, nullptr,
            false);
        if (savedFlag >= 1)
            At<int8>(bounds, 6) = savedFlag;
        if (hits < 1)
            continue;
        uint8 type = At<uint8>(other, 0x5A) & 7;
        if (type == 3) {
            CPed* ped = static_cast<CPed*>(other);
            if (!ped->IsPlayer() && ped->CanBeDeleted())
                CPopulation::RemovePed(ped);
        } else if (type == 2) {
            CVehicle* vehicle = static_cast<CVehicle*>(other);
            if (At<uint8>(vehicle, 0x568) & 8)
                continue;
            if (!vehicle->CanBeDeleted())
                continue;
            CPed* driver = At<CPed*>(vehicle, 0x5A0);
            if (driver) {
                CPopulation::RemovePed(driver);
                driver->CleanUpOldReference(
                    &At<CEntity*>(vehicle, 0x5A0));
            }
            while (At<uint8>(vehicle, 0x5EC) > 0) {
                uint8 n = At<uint8>(vehicle, 0x5EC);
                CPed* passenger =
                    At<CPed*>(vehicle, 0x5A8 + (n - 1) * 8);
                if (!passenger)
                    break;
                vehicle->RemovePassenger(passenger);
                CPopulation::RemovePed(passenger);
                if (At<uint8>(vehicle, 0x5EC) == n)
                    break; // safety; original re-reads the count
            }
            CCarCtrl::RemoveFromInterestingVehicleList(vehicle);
            CWorld::Remove(vehicle);
            void** vtable = At<void**>(vehicle, 0);
            reinterpret_cast<void (*)(void*)>(vtable[1])(vehicle);
        }
    }
}

void CTheScripts::RemoveThisPed(CPed* ped) { // 0x419EB8
    if (!ped)
        return;
    uint8 createdBy = At<uint8>(ped, 0x548);
    if ((At<uint8>(ped, 0x585) & 1) && At<CVehicle*>(ped, 0x708)) {
        CVehicle* vehicle = At<CVehicle*>(ped, 0x708);
        if (At<CPed*>(vehicle, 0x5A0) == ped) {
            vehicle->RemoveDriver(false);
            At<uint8>(vehicle, 0x5A) =
                static_cast<uint8>((At<uint8>(vehicle, 0x5A) & 7) | 0x20);
            if (At<int32>(vehicle, 0x684) == 5)
                At<int32>(vehicle, 0x684) = 1;
            if (At<int32>(ped, 0x720) == 6 &&
                vehicle->IsLawEnforcementVehicle())
                vehicle->ChangeLawEnforcerState(0);
        } else {
            vehicle->RemovePassenger(ped);
        }
    }
    for (auto& e : ScriptEffectSystemArray) {
        if (e.used && e.fx && At<CPed*>(e.fx, 0x20) == ped)
            At<void*>(e.fx, 0x18) = nullptr;
    }
    CWorld::RemoveReferencesToDeletedObject(ped);
    void** vtable = At<void**>(ped, 0);
    reinterpret_cast<void (*)(void*)>(vtable[1])(ped);
    if (createdBy == 2)
        --CPopulation::ms_nTotalMissionPeds;
}

void CTheScripts::CleanUpThisPed(CPed* ped) { // 0x419FCC
    if (!ped || At<uint8>(ped, 0x548) != 2)
        return;
    ped->SetCharCreatedBy(1);
    if (At<uint64>(ped, 0x58C) & (uint64(1) << 36)) {
        --CPopulation::ms_nTotalMissionPeds;
        return;
    }
    bool wander = true;
    CVehicle* vehicle = At<CVehicle*>(ped, 0x708);
    if ((At<uint64>(ped, 0x584) & 0x100) && vehicle &&
        At<CPed*>(vehicle, 0x5A0) == ped) {
        int32 mission = At<int32>(vehicle, 0x738);
        uint8& autoPilot = At<uint8>(vehicle, 0x4EA);
        if (mission == 4) {
            if (autoPilot < 0x39 || autoPilot > 0x3A)
                autoPilot = 0x16;
            At<float>(vehicle, 0x51C) = 10000.0f;
            At<float>(vehicle, 0x520) = 10000.0f;
            At<float>(vehicle, 0x524) = 1000.0f;
            At<float>(vehicle, 0xBE8) = 1000.0f;
            At<float>(vehicle, 0xBF0) = 1000.0f;
            wander = false;
        } else if (mission == 3) {
            if (autoPilot < 0x39 || autoPilot > 0x3A)
                autoPilot = 0x14;
            At<float>(vehicle, 0x51C) = 10000.0f;
            At<float>(vehicle, 0x520) = -10000.0f;
            At<float>(vehicle, 0x524) = 1000.0f;
            At<float>(vehicle, 0xBE8) = 1000.0f;
            At<float>(vehicle, 0xBF0) = 1000.0f;
            wander = false;
        } else {
            int32 state = At<int32>(vehicle, 0x734);
            if (state == 9 || state == 0)
                CCarCtrl::JoinCarWithRoadSystem(vehicle);
            if (autoPilot >= 0x39 && autoPilot <= 0x3A) {
                wander = false;
            } else {
                autoPilot = 1;
                wander = false;
            }
        }
    }
    At<uint64>(ped, 0x584) &= ~uint64(0x200000);
    void* group = CPedGroups::GetPedsGroup(ped);
    if (group) {
        auto* membership = reinterpret_cast<CPedGroupMembership*>(
            static_cast<uint8*>(group) + 0x10);
        if (membership->IsFollower(ped))
            membership->RemoveMember(ped);
    }
    if (wander) {
        void* intelligence = At<void*>(ped, 0x538);
        void* eventGroup = static_cast<uint8*>(intelligence) + 0xC8;
        bool inVehicle = (At<uint8>(ped, 0x585) & 1) && vehicle;
        int32 taskCode = inVehicle ? 0xF4 : 0x390;
        void* event = reinterpret_cast<CEventGroup*>(eventGroup)
                          ->GetEventOfType(0x20);
        bool hasScriptTask = false;
        if (event) {
            void* task = At<void*>(event, 0x18);
            void** vt = At<void**>(task, 0);
            hasScriptTask =
                reinterpret_cast<int32 (*)(void*)>(vt[0x28 / 8])(task) ==
                taskCode;
        }
        if (!hasScriptTask) {
            void* task = At<void*>(intelligence, 0x20);
            if (task) {
                void** vt = At<void**>(task, 0);
                hasScriptTask =
                    reinterpret_cast<int32 (*)(void*)>(vt[0x28 / 8])(task) ==
                    taskCode;
            }
        }
        if (!hasScriptTask) {
            void* wanderTask =
                CTaskComplexWander::GetWanderTaskByPedType(*ped);
            void* taskToRun = wanderTask;
            if (inVehicle) {
                void* seqMem = CTask::operator new(0x70);
                auto* sequence = new (seqMem) CTaskComplexSequence();
                void* leaveMem = CTask::operator new(0x20);
                auto* leave = new (leaveMem) CTaskComplex();
                // manual vtable + fields (TERAMATI)
                At<void*>(leave, 0) = _ZTV23CTaskComplexLeaveAnyCar + 0x10;
                At<int32>(leave, 0x18) = 0;
                At<int16>(leave, 0x1C) = 1;
                sequence->AddTask(reinterpret_cast<CTask*>(leave));
                sequence->AddTask(reinterpret_cast<CTask*>(wanderTask));
                taskToRun = sequence;
            }
            alignas(16) uint8 eventMem[0x40];
            auto* scriptEvent =
                new (eventMem) CEventScriptCommand(
                    3, reinterpret_cast<CTask*>(taskToRun), false);
            reinterpret_cast<CEventGroup*>(eventGroup)->Add(
                *reinterpret_cast<CEvent*>(scriptEvent), false);
            scriptEvent->~CEventScriptCommand();
        }
    }
    --CPopulation::ms_nTotalMissionPeds;
}

void CTheScripts::CleanUpThisVehicle(CVehicle* vehicle) { // 0x41A2B0
    if (!vehicle || At<uint8>(vehicle, 0x610) != 2)
        return;
    At<uint64>(vehicle, 0x568) &= ~uint64(8);
    At<int32>(vehicle, 0x64) &= ~0x2004;
    CCarCtrl::RemoveFromInterestingVehicleList(vehicle);
    CVehicleRecording::StopPlaybackRecordedCar(vehicle);
    vehicle->SetVehicleCreatedBy(1, false);
}

void CTheScripts::CleanUpThisObject(CObject* object) { // 0x41A320
    if (!object)
        return;
    if ((At<uint8>(object, 0x1A0) | 4) != 6)
        return;
    At<uint8>(object, 0x1A0) = 3;
    At<int16>(object, 0x1AE) = -1;
    At<int32>(object, 0x1A4) &= ~0x80;
    At<int32>(object, 0x1B4) =
        static_cast<int32>(CTimer::m_snTimeInMilliseconds) + 0x1312D00;
    ++CObject::nNoTempObjects;
}

// ------------------------------------------------------------------
void CTheScripts::ReadObjectNamesFromScript() { // 0x41A384
    uint8* chunk = ScriptSpace + At<int32>(ScriptSpace, 3);
    NumberOfUsedObjects = At<uint16>(chunk, 8);
    for (int32 i = 0; i < NumberOfUsedObjects; ++i) {
        std::memcpy(UsedObjectArray[i].name, chunk + 12 + i * 24, 24);
        UsedObjectArray[i].modelIndex = 0;
    }
}

void CTheScripts::UpdateObjectIndices() { // 0x41A4A8
    // quirk: starts at index 1, object 0 keeps modelIndex 0.
    for (int32 i = 1; i < NumberOfUsedObjects; ++i) {
        UsedObjectArray[i].modelIndex = -1;
        CModelInfo::GetModelInfo(UsedObjectArray[i].name,
                                 &UsedObjectArray[i].modelIndex);
    }
}

void CTheScripts::ReadMultiScriptFileOffsetsFromScript() { // 0x41A520
    uint8* chunk1 = ScriptSpace + At<int32>(ScriptSpace, 3);
    uint8* chunk2 = ScriptSpace + At<int32>(chunk1, 3);
    MainScriptSize = At<int32>(chunk2, 8);
    LargestMissionScriptSize = At<int32>(chunk2, 0xC);
    NumberOfExclusiveMissionScripts = At<uint16>(chunk2, 0x12);
    NumberOfMissionScripts =
        static_cast<uint16>(At<int16>(chunk2, 0x10));
    LargestNumberOfMissionScriptLocalVariables = At<int32>(chunk2, 0x14);
    for (int32 i = 0; i < NumberOfMissionScripts; ++i)
        MultiScriptArray[i] = At<int32>(chunk2, 0x18 + i * 4);
}

// ------------------------------------------------------------------
uint32 CTheScripts::AddScriptEffectSystem(FxSystem_c* fx) { // 0x4252EC
    int32 index = 0;
    while (index < 32 && ScriptEffectSystemArray[index].used)
        ++index;
    // quirk: full array writes index 32, one past the end.
    ScriptEffectSystemArray[index].used = 1;
    ScriptEffectSystemArray[index].fx = fx;
    return static_cast<uint32>(GetNewUniqueScriptThingIndex(index, 1));
}

void CTheScripts::RemoveScriptEffectSystem(int32 ref) { // 0x425324
    int32 index = GetActualScriptThingIndex(ref, 1);
    if (index < 0)
        return;
    ScriptEffectSystemArray[index].used = 0;
    ScriptEffectSystemArray[index].fx = nullptr;
}

uint32 CTheScripts::AddScriptSearchLight(float ox, float oy, float oz,
                                         CEntity* entity, float tx, float ty,
                                         float tz, float targetRadius,
                                         float baseRadius) { // 0x425358
    int32 index = 0;
    while (index < 8 && ScriptSearchLightArray[index].used)
        ++index;
    // quirk: full array writes index 8, one past the end.
    tScriptSearchlight& light = ScriptSearchLightArray[index];
    At<uint32>(&light, 0) = 0x80010001;
    light.origin = CVector(ox, oy, oz);
    light.target = CVector(tx, ty, tz);
    light.targetRadius = targetRadius;
    light.baseRadius = baseRadius;
    light.path1 = CVector(0.0f, 0.0f, 0.0f);
    light.path2 = CVector(0.0f, 0.0f, 0.0f);
    light.pathSpeed = 0.0f;
    SetEntityRef(&light.attached, entity);
    ClearEntityRef(&light.following);
    ClearEntityRef(reinterpret_cast<CEntity**>(&light.tower));
    ClearEntityRef(reinterpret_cast<CEntity**>(&light.housing));
    ClearEntityRef(reinterpret_cast<CEntity**>(&light.bulb));
    ++NumberOfScriptSearchLights;
    return static_cast<uint32>(GetNewUniqueScriptThingIndex(index, 2));
}

void CTheScripts::RemoveScriptSearchLight(int32 ref) { // 0x425464
    int32 index = GetActualScriptThingIndex(ref, 2);
    if (index < 0)
        return;
    tScriptSearchlight& light = ScriptSearchLightArray[index];
    At<uint32>(&light, 0) = 0x10000;
    std::memset(reinterpret_cast<uint8*>(&light) + 8, 0, 0x3C);
    ClearEntityRef(&light.attached);
    ClearEntityRef(&light.following);
    ClearEntityRef(reinterpret_cast<CEntity**>(&light.tower));
    ClearEntityRef(reinterpret_cast<CEntity**>(&light.housing));
    ClearEntityRef(reinterpret_cast<CEntity**>(&light.bulb));
    --NumberOfScriptSearchLights;
    // quirk: id and targetSpot/axis fields are left as-is.
}

namespace {
bool PointInLight(const CTheScripts::tScriptSearchlight& light,
                  const CVector& point) {
    CVector axis1 = light.axis1;
    CVector axis2 = light.axis2;
    float mag1 = axis1.NormaliseAndMag();
    float mag2 = axis2.NormaliseAndMag();
    CVector d(point.x - light.targetSpot.x, point.y - light.targetSpot.y,
              point.z - light.targetSpot.z);
    float u = (d.x * axis1.x + d.y * axis1.y + d.z * axis1.z) / mag1;
    float v = (d.x * axis2.x + d.y * axis2.y + d.z * axis2.z) / mag2;
    return u * u + v * v <= 1.0f;
}
} // namespace

bool CTheScripts::IsPointWithinSearchLight(CVector& point,
                                           int32 index) { // 0x425574
    // quirk: raw index, no GetActualScriptThingIndex validation.
    return PointInLight(ScriptSearchLightArray[index], point);
}

bool CTheScripts::IsEntityWithinSearchLight(int32 ref,
                                            CEntity* entity) { // 0x425648
    int32 index = GetActualScriptThingIndex(ref, 2);
    if (index < 0)
        return false;
    return PointInLight(ScriptSearchLightArray[index], EntityPos(entity));
}

bool CTheScripts::IsEntityWithinAnySearchLight(CEntity* entity,
                                               int32* outRef) { // 0x425750
    *outRef = -1;
    CVector pos = EntityPos(entity);
    for (int32 i = 0; i < 8; ++i) {
        if (!ScriptSearchLightArray[i].used)
            continue;
        if (PointInLight(ScriptSearchLightArray[i], pos)) {
            *outRef = i | (static_cast<int32>(ScriptSearchLightArray[i].id)
                           << 16);
            return true;
        }
    }
    return false;
}

void CTheScripts::MoveSearchLightBetweenTwoPoints(
    int32 ref, float x1, float y1, float z1, float x2, float y2, float z2,
    float speed) { // 0x42587C
    int32 index = GetActualScriptThingIndex(ref, 2);
    if (index < 0)
        return;
    tScriptSearchlight& light = ScriptSearchLightArray[index];
    CVector p1(x1, y1, z1), p2(x2, y2, z2);
    auto dist2 = [](const CVector& a, const CVector& b) {
        float dx = a.x - b.x, dy = a.y - b.y, dz = a.z - b.z;
        return dx * dx + dy * dy + dz * dz;
    };
    light.state = dist2(light.target, p1) <= dist2(light.target, p2)
                      ? 0x81
                      : 0x82;
    light.path1 = p1;
    light.path2 = p2;
    light.pathSpeed = speed;
    ClearEntityRef(&light.following);
}

void CTheScripts::MoveSearchLightToEntity(int32 ref, CEntity* entity,
                                          float speed) { // 0x425948
    int32 index = GetActualScriptThingIndex(ref, 2);
    if (index < 0)
        return;
    tScriptSearchlight& light = ScriptSearchLightArray[index];
    light.state = 0x83;
    light.path1 = CVector(0.0f, 0.0f, 0.0f);
    light.path2 = CVector(0.0f, 0.0f, 0.0f);
    light.pathSpeed = speed;
    SetEntityRef(&light.following, entity);
}

void CTheScripts::MoveSearchLightToPointAndStop(int32 ref, float x, float y,
                                                float z, float speed) { // 0x4259CC
    int32 index = GetActualScriptThingIndex(ref, 2);
    if (index < 0)
        return;
    tScriptSearchlight& light = ScriptSearchLightArray[index];
    light.state = 0x84;
    light.path1 = CVector(x, y, z);
    light.path2 = CVector(0.0f, 0.0f, 0.0f);
    light.pathSpeed = speed;
    ClearEntityRef(&light.following);
}

void CTheScripts::AttachSearchlightToSearchlightObject(
    int32 ref, CObject* tower, CObject* housing, CObject* bulb, float x,
    float y, float z) { // 0x425A50
    int32 index = GetActualScriptThingIndex(ref, 2);
    if (index < 0)
        return;
    tScriptSearchlight& light = ScriptSearchLightArray[index];
    light.origin = CVector(x, y, z);
    ClearEntityRef(&light.attached);
    SetEntityRef(reinterpret_cast<CEntity**>(&light.tower), tower);
    SetEntityRef(reinterpret_cast<CEntity**>(&light.housing), housing);
    SetEntityRef(reinterpret_cast<CEntity**>(&light.bulb), bulb);
}

namespace {
void RotateSearchlightPart(CObject* object, float yaw, float pitch) {
    void* matrix = At<void*>(object, 0x18);
    CVector savedPos = At<CVector>(matrix, 0x30);
    auto* mat = reinterpret_cast<CMatrix*>(matrix);
    mat->SetRotateX(pitch);
    mat->RotateZ(yaw);
    At<CVector>(matrix, 0x30) = savedPos;
    void* rwObject = At<void*>(object, 0x20);
    if (rwObject) {
        void* frame = At<void*>(rwObject, 8);
        void* rwMatrix = frame ? At<void*>(frame, 0x20) : nullptr;
        if (rwMatrix)
            mat->UpdateRwMatrix(reinterpret_cast<RwMatrixTag*>(rwMatrix));
        else
            reinterpret_cast<CSimpleTransform*>(
                static_cast<uint8*>(static_cast<void*>(object)) + 8)
                ->UpdateRwMatrix(reinterpret_cast<RwMatrixTag*>(rwObject));
    }
    object->UpdateRwFrame();
}
} // namespace

void CTheScripts::ProcessAllSearchLights() { // 0x425B80
    for (auto& light : ScriptSearchLightArray) {
        if (!light.used || !(light.state & 0x80))
            continue;
        uint8 mode = static_cast<uint8>((light.state & 0x7F) - 1);
        if (mode <= 3) {
            CVector goal;
            switch (mode) {
            case 0: goal = light.path1; break;
            case 1: goal = light.path2; break;
            case 2: goal = EntityPos(light.following); break;
            default: goal = light.path1; break;
            }
            CVector dir(goal.x - light.target.x, goal.y - light.target.y,
                        goal.z - light.target.z);
            float dist = std::sqrt(dir.x * dir.x + dir.y * dir.y +
                                   dir.z * dir.z);
            if (dist <= light.pathSpeed) {
                light.target = goal;
                if (mode == 0)
                    light.state = 0x82;
                else if (mode == 1)
                    light.state = 0x81;
                else if (mode == 3) {
                    light.state = 0x80;
                    light.path1 = CVector(0.0f, 0.0f, 0.0f);
                    light.pathSpeed = 0.0f;
                }
            } else {
                dir.Normalise();
                light.target.x += dir.x * light.pathSpeed;
                light.target.y += dir.y * light.pathSpeed;
                light.target.z += dir.z * light.pathSpeed;
            }
        }
        if (light.bulb) {
            // quirk: housing assumed non-null when bulb is set, and
            // both matrices assumed present.
            CVector bulbPos = EntityPos(light.bulb);
            CVector dir(light.target.x - bulbPos.x,
                        light.target.y - bulbPos.y,
                        light.target.z - bulbPos.z);
            dir.Normalise();
            float yaw = std::atan2(-dir.x, dir.y);
            float pitch = std::atan2(
                dir.z, std::sqrt(dir.x * dir.x + dir.y * dir.y));
            RotateSearchlightPart(light.bulb, yaw, pitch);
            RotateSearchlightPart(light.housing, yaw, pitch);
        }
    }
}

void CTheScripts::RenderAllSearchLights() { // 0x425F78
    int32 id = 0x216;
    for (auto& light : ScriptSearchLightArray) {
        if (light.used) {
            CVector origin = light.origin;
            CEntity* anchor = light.attached
                                  ? light.attached
                                  : static_cast<CEntity*>(light.bulb);
            if (anchor) {
                void* matrix = At<void*>(anchor, 0x18);
                if (!matrix) {
                    reinterpret_cast<CPlaceable*>(anchor)->AllocateMatrix();
                    matrix = At<void*>(anchor, 0x18);
                    reinterpret_cast<CSimpleTransform*>(
                        static_cast<uint8*>(static_cast<void*>(anchor)) + 8)
                        ->UpdateMatrix(reinterpret_cast<CMatrix*>(matrix));
                }
                CVector rotated = Multiply3x3(
                    *reinterpret_cast<const CMatrix*>(matrix), light.origin);
                CVector pos = EntityPos(anchor);
                origin = CVector(pos.x + rotated.x, pos.y + rotated.y,
                                 pos.z + rotated.z);
            }
            CHeli::SearchLightCone(id, origin, light.target,
                                   light.targetRadius, 1.0f, light.clip,
                                   light.shadow, &light.targetSpot,
                                   &light.axis1, &light.axis2, true,
                                   light.baseRadius, 0.0f, 0.0f, 1.0f);
        }
        ++id;
    }
}

uint32 CTheScripts::AddScriptCheckpoint(float x, float y, float z, float px,
                                        float py, float pz, float radius,
                                        int32 type) { // 0x4260D4
    int32 index = 0;
    while (index < 20 && ScriptCheckpointArray[index].used)
        ++index;
    // quirk: full array writes index 20, one past the end.
    ScriptCheckpointArray[index].used = 1;
    int32 ref = GetNewUniqueScriptThingIndex(index, 3);
    uint8 r = 0, g = 0, b = 0, a = 0;
    if (static_cast<uint32>(type - 3) < 6) {
        r = COLMISSIONTORUS[0];
        g = COLMISSIONTORUS[1];
        b = COLMISSIONTORUS[2];
        a = 0x60;
    } else if (type <= 2) {
        r = COLMISSIONTUBE[0];
        g = COLMISSIONTUBE[1];
        b = COLMISSIONTUBE[2];
        a = COLMISSIONTUBE[3];
    }
    // quirk: other types pass uninitialised colour registers in the
    // original; zero here (BELUM TERBUKTI, unobservable by design).
    CVector at(x, y, z);
    CVector pointTo(px, py, pz);
    ScriptCheckpointArray[index].checkpoint = CCheckpoints::PlaceMarker(
        static_cast<uint32>(ref), static_cast<uint16>(type), at, pointTo,
        radius, r, g, b, a, 0x400, 0.075f, 0);
    ++NumberOfScriptCheckpoints;
    return static_cast<uint32>(ref);
}

void CTheScripts::RemoveScriptCheckpoint(int32 ref) { // 0x426214
    int32 index = GetActualScriptThingIndex(ref, 3);
    if (index < 0)
        return;
    ScriptCheckpointArray[index].used = 0;
    void* checkpoint = ScriptCheckpointArray[index].checkpoint;
    if (checkpoint)
        CCheckpoints::DeleteCP(At<uint32>(checkpoint, 4),
                               At<uint16>(checkpoint, 0));
    ScriptCheckpointArray[index].checkpoint = nullptr;
    --NumberOfScriptCheckpoints;
}

// ------------------------------------------------------------------
// Save/load overlay. Field order and sizes TERAMATI; the original
// stages every field through malloc/free (kept in SaveField).
void CTheScripts::SaveAfter() { // 0x57BADC
    for (auto& e : EntitiesWaitingForScriptBrain) {
        int32 type = e.entity ? (At<uint8>(e.entity, 0x5A) & 7) : 0;
        SaveFence();
        SaveValue<int32>(type);
        if (type == 2 || type == 3 || type == 4) {
            int32 ref = -1;
            if (e.entity) {
                if (type == 2)
                    ref = CPools::GetVehicleRef(
                        static_cast<CVehicle*>(e.entity));
                else if (type == 3)
                    ref = CPools::GetPedRef(static_cast<CPed*>(e.entity));
                else
                    ref = CPools::GetObjectRef(
                        static_cast<CObject*>(e.entity));
            }
            SaveFence();
            SaveValue<int32>(ref);
        }
        SaveFence();
        SaveValue<int16>(e.brainIndex);
    }
}

void CTheScripts::LoadAfter() { // 0x57C7BC
    for (auto& e : EntitiesWaitingForScriptBrain) {
        LoadFence();
        int32 type = LoadValue<int32>();
        CEntity* entity = nullptr;
        if (type == 2 || type == 3 || type == 4) {
            LoadFence();
            int32 ref = LoadValue<int32>();
            if (ref != -1) {
                if (type == 2)
                    entity = CPools::GetVehicle(ref);
                else if (type == 3)
                    entity = CPools::GetPed(ref);
                else
                    entity = CPools::GetObject(ref);
            }
        }
        e.entity = entity;
        LoadFence();
        LoadField(&e.brainIndex, 2);
    }
}

namespace {
void SaveScriptSpaceChunks(int32 size) {
    uint8* ptr = CTheScripts::ScriptSpace;
    int32 remaining = size;
    if (remaining >= 0xFDE9) {
        while (true) {
            CGenericGameStorage::_SaveDataToWorkBuffer(ptr, 0xFDE8);
            int32 old = remaining;
            remaining -= 0xFDE8;
            ptr += 0xFDE8;
            if (old <= 0x1FBD0)
                break;
        }
    }
    CGenericGameStorage::_SaveDataToWorkBuffer(ptr, remaining);
}
void LoadScriptSpaceChunks(int32 size) {
    uint8* ptr = CTheScripts::ScriptSpace;
    int32 remaining = size;
    if (remaining >= 0xFDE9) {
        while (true) {
            CGenericGameStorage::_LoadDataFromWorkBuffer(ptr, 0xFDE8);
            int32 old = remaining;
            remaining -= 0xFDE8;
            ptr += 0xFDE8;
            if (old <= 0x1FBD0)
                break;
        }
    }
    CGenericGameStorage::_LoadDataFromWorkBuffer(ptr, remaining);
}
bool IsStreamedScript(CRunningScript* s) {
    return At<uint8>(s, 0x117) != 0 || At<uint8>(s, 0x119) != 0xFF;
}
} // namespace

void CTheScripts::Save() { // 0x57D88C
    int32 varSpaceSize = At<int32>(ScriptSpace, 3);
    SaveValue<int32>(varSpaceSize);
    SaveScriptSpaceChunks(varSpaceSize);
    for (int32 i = 0; i < 70; ++i)
        SaveField(ScriptsForBrains + i * 20, 20);
    SaveValue<int32>(OnAMissionFlag);
    SaveValue<int32>(LastMissionPassedTime);
    void* buildingBase = At<void*>(CPools::ms_pBuildingPool, 0);
    buildingBase = *static_cast<void**>(buildingBase);
    for (auto& e : BuildingSwapArray) {
        int32 type = e.building ? 2 : 0;
        int32 index = e.building
            ? static_cast<int32>(
                  (reinterpret_cast<uint8*>(e.building) -
                   static_cast<uint8*>(buildingBase)) /
                  0x60) +
                  1
            : 0;
        SaveValue<int32>(type);
        SaveValue<int32>(index);
        SaveValue<int32>(e.newModel);
        SaveValue<int32>(e.oldModel);
    }
    for (auto& e : InvisibilitySettingArray) {
        int32 type = 0;
        int32 index = 0;
        if (e) {
            uint8 entityType = At<uint8>(e, 0x5A) & 7;
            void* pool = nullptr;
            int32 stride = 0;
            if (entityType == 1) {
                type = 2;
                pool = CPools::ms_pBuildingPool;
                stride = 0x60;
            } else if (entityType == 4) {
                type = 3;
                pool = CPools::ms_pObjectPool;
                stride = 0x220;
            } else if (entityType == 5) {
                type = 4;
                pool = CPools::ms_pDummyPool;
                stride = 0x60;
            }
            if (pool) {
                void* base = *static_cast<void**>(At<void*>(pool, 0));
                index = static_cast<int32>(
                            (reinterpret_cast<uint8*>(e) -
                             static_cast<uint8*>(base)) /
                            stride) +
                        1;
            }
            // quirk: other entity types save stale type/index registers
            // in the original; 0/0 here.
        }
        SaveValue<int32>(type);
        SaveValue<int32>(index);
    }
    for (int32 v : VehicleModelsBlockedByScript)
        SaveValue<int32>(v);
    for (auto& e : ScriptConnectLodsObjects)
        SaveField(&e, 8);
    for (auto& e : ScriptAttachedAnimGroups)
        SaveField(&e, 20);
    CGenericGameStorage::_SaveDataToWorkBuffer(&bUsingAMultiScriptFile, 1);
    CGenericGameStorage::_SaveDataToWorkBuffer(&bPlayerHasMetDebbieHarry, 1);
    SaveValue<int32>(MainScriptSize);
    SaveValue<int32>(LargestMissionScriptSize);
    SaveValue<uint16>(NumberOfMissionScripts);
    SaveValue<uint16>(NumberOfExclusiveMissionScripts);
    SaveValue<int32>(LargestNumberOfMissionScriptLocalVariables);
    int32 count = 0;
    for (CRunningScript* s = pActiveScripts; s;
         s = At<CRunningScript*>(s, 0x00)) {
        if (!IsStreamedScript(s) || SaveStreamedScripts)
            ++count;
    }
    SaveValue<int32>(count);
    CRunningScript* tail = pActiveScripts;
    while (tail && At<CRunningScript*>(tail, 0x08))
        tail = At<CRunningScript*>(tail, 0x08);
    SaveFence();
    SaveValue<int32>(SaveGameStateType);
    IsMissionSave = 0;
    IsMissionLoad = 0;
    bool savedMission = false;
    for (CRunningScript* s = tail; s; s = At<CRunningScript*>(s, 0x08)) {
        if (IsStreamedScript(s) && !SaveStreamedScripts)
            continue;
        int32 index = GetScriptIndexFromPointer(s);
        if (At<uint8>(s, 0x116)) {
            index |= static_cast<int32>(0xFFFF8000);
            if (SaveGameStateType == 0)
                IsMissionSave = 1;
            std::strncpy(CurrentScriptName,
                         reinterpret_cast<char*>(s) + 0x10, 8);
        }
        SaveValue<int16>(static_cast<int16>(index));
        int32 streamedIndex = -1;
        if (At<uint8>(s, 0x117))
            streamedIndex =
                reinterpret_cast<CStreamedScripts*>(StreamedScripts)
                    ->GetStreamedScriptWithThisStartAddress(
                        At<uint8*>(s, 0x18));
        SaveValue<int32>(streamedIndex);
        if (At<uint8>(s, 0x116)) {
            CGenericGameStorage::_SaveDataToWorkBuffer(
                ScriptSpace + 0x41EB0, 0x86C4);
            CGenericGameStorage::_SaveDataToWorkBuffer(
                ScriptSpace + 0x4A574, 0x86C4);
            SaveField(LocalVariablesForCurrentMission, 0x1000);
            savedMission = true;
        }
        // 0x100-byte block: name at +8, script fields +0x68.. at +0x38.
        // quirk: the remaining bytes are uninitialised stack/malloc
        // garbage in the original; zero here.
        uint8 block[0x100] = {};
        std::memcpy(block + 8, reinterpret_cast<uint8*>(s) + 0x10, 8);
        std::memcpy(block + 0x38, reinterpret_cast<uint8*>(s) + 0x68, 0xC8);
        SaveField(block, 0x100);
        SaveValue<int32>(static_cast<int32>(
            At<uint8*>(s, 0x20) - ScriptSpace));
        for (int32 i = 0; i < 8; ++i) {
            uint8* ptr = At<uint8*>(s, 0x28 + i * 8);
            SaveValue<int32>(ptr ? static_cast<int32>(ptr - ScriptSpace)
                                 : 0);
        }
    }
    reinterpret_cast<CScriptResourceManager*>(ScriptResourceManager)->Save();
    SaveValue<int32>(IsOddJob);
    if (IsOddJob == 1) {
        IsMissionSave = 1;
        IsMissionLoad = 1;
    }
    if (savedMission) {
        char name[8] = {};
        TheText.GetNameOfLoadedMissionText(name);
        CGenericGameStorage::_SaveDataToWorkBuffer(name, 8);
        SaveValue<int32>(missionReplaySetting);
    }
}

void CTheScripts::Load() { // 0x57E500
    Init();
    int32 varSpaceSize = LoadValue<int32>();
    LoadScriptSpaceChunks(varSpaceSize);
    int32& patch = At<int32>(ScriptSpace, 0x614);
    if (patch & 0x100002) {
        patch &= ~2;
        patch &= ~0x100000;
    }
    At<int32>(ScriptSpace, 0x3820) = 0;
    for (int32 i = 0; i < 70; ++i)
        LoadField(ScriptsForBrains + i * 20, 20);
    LoadField(&OnAMissionFlag, 4);
    LoadField(&LastMissionPassedTime, 4);
    for (auto& e : BuildingSwapArray) {
        int32 type = LoadValue<int32>();
        int32 index = LoadValue<int32>();
        LoadField(&e.newModel, 4);
        LoadField(&e.oldModel, 4);
        if (type == 2) {
            void* pool = CPools::ms_pBuildingPool;
            void* base = At<void*>(pool, 0);
            int8* flags = At<int8*>(pool, 8);
            int32 i = index - 1;
            e.building = flags[i] >= 0
                ? reinterpret_cast<CBuilding*>(
                      static_cast<uint8*>(base) +
                      static_cast<std::size_t>(i) * 0x60)
                : nullptr;
        } else if (type == 0) {
            e.building = nullptr;
        }
        // quirk: type 1 (and others) keep the existing building ptr.
        if (e.building) {
            CWorld::Remove(e.building);
            e.building->ReplaceWithNewModel(e.newModel);
            CWorld::Add(e.building);
        }
    }
    for (int32 i = 0; i < 20; ++i) {
        // quirk: invisibility pairs are read and discarded.
        (void)LoadValue<int32>();
        (void)LoadValue<int32>();
    }
    for (auto& v : VehicleModelsBlockedByScript)
        LoadField(&v, 4);
    for (auto& e : ScriptConnectLodsObjects)
        LoadField(&e, 8);
    for (auto& e : ScriptAttachedAnimGroups) {
        LoadField(&e, 20);
        if (e.model != -1)
            ScriptAttachAnimGroupToCharModel(e.model, e.name);
    }
    LoadField(&bUsingAMultiScriptFile, 1);
    LoadField(&bPlayerHasMetDebbieHarry, 1);
    // quirk: the five multi-script header values are read and discarded.
    (void)LoadValue<int32>();
    (void)LoadValue<int32>();
    (void)LoadValue<uint16>();
    (void)LoadValue<uint16>();
    (void)LoadValue<int32>();
    int32 count = 0;
    for (CRunningScript* s = pActiveScripts; s;
         s = At<CRunningScript*>(s, 0x00))
        ++count;
    LoadField(&count, 4);
    LoadFence();
    LoadField(&SaveGameStateType, 4);
    IsMissionSave = 0;
    IsMissionLoad = 0;
    bool loadedMission = false;
    for (int32 i = 0; i < count; ++i) {
        uint16 index = LoadValue<uint16>();
        int32 streamedIndex = LoadValue<int32>();
        streamedIndex = -1; // quirk: overwritten in the original
        CRunningScript* script;
        if (index & 0x8000) {
            index &= 0x7FFF;
            if (SaveGameStateType == 5) {
                skipMissionStartCount = 10;
            } else if (SaveGameStateType == 0) {
                IsMissionSave = 1;
                loadedMission = true;
                bAlreadyRunningAMissionScript = 1;
            }
            if (SaveGameStateType == 5)
                bAlreadyRunningAMissionScript = 1;
            LoadField(ScriptSpace + 0x41EB0, 0x86C4);
            LoadField(ScriptSpace + 0x4A574, 0x86C4);
            LoadField(LocalVariablesForCurrentMission, 0x1000);
            script = StartNewScript(ScriptSpace + 0x41EB0, index);
        } else if (streamedIndex >= 0) {
            script = reinterpret_cast<CStreamedScripts*>(StreamedScripts)
                         ->StartNewStreamedScript(streamedIndex);
        } else {
            script = StartNewScript(nullptr, index);
        }
        CRunningScript* next = At<CRunningScript*>(script, 0x00);
        CRunningScript* prev = At<CRunningScript*>(script, 0x08);
        uint8 block[0x100];
        LoadField(block, 0x100);
        std::memcpy(reinterpret_cast<uint8*>(script) + 0x10, block + 8, 8);
        std::memcpy(reinterpret_cast<uint8*>(script) + 0x68, block + 0x38,
                    0xC8);
        if (At<uint8>(script, 0x116)) {
            At<uint8*>(script, 0x18) = ScriptSpace + 0x4A574;
            missionScript = script;
            std::strncpy(CurrentScriptName,
                         reinterpret_cast<char*>(script) + 0x10, 8);
            loadedMission = true;
        }
        At<CRunningScript*>(script, 0x00) = next;
        At<CRunningScript*>(script, 0x08) = prev;
        At<uint8*>(script, 0x20) =
            ScriptSpace + LoadValue<int32>();
        for (int32 j = 0; j < 8; ++j) {
            int32 offset = LoadValue<int32>();
            At<uint8*>(script, 0x28 + j * 8) =
                offset ? ScriptSpace + offset : nullptr;
        }
    }
    reinterpret_cast<CScriptResourceManager*>(ScriptResourceManager)->Load();
    LoadField(&IsOddJob, 4);
    if (IsOddJob != 0) {
        if (IsOddJob == 1)
            IsMissionSave = 1;
        IsMissionLoad = 1;
    }
    anytimeMissionScript[0] = 0;
    if (loadedMission) {
        LoadField(anytimeMissionScript, 8);
        LoadField(&missionReplaySetting, 4);
    }
}

void CTheScripts::DoScriptSetupAfterPoolsHaveLoaded() { // 0x57EF94
    for (auto& e : ScriptConnectLodsObjects) {
        if (e.handleA == -1 || e.handleB == -1)
            continue;
        if (!ScriptConnectLodsFunction(e.handleA, e.handleB)) {
            e.handleA = -1;
            e.handleB = -1;
        }
    }
}
