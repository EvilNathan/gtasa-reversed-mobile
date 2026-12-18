// Host tests for CTheScripts (reversed, not verified on device).
// All external symbols TheScripts.cpp needs are stubbed here only.
// CVector::Normalise/NormaliseAndMag are already reversed in the repo,
// so their stubs are weak.
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "../source/game/Scripts/TheScripts.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}

// ---- recording state ------------------------------------------------
static std::vector<uint8> g_saveBuf;
static std::size_t g_loadPos = 0;
static int g_shadowCalls = 0;
static float g_shadowZ = 0;
static int g_lineCalls = 0;
static int g_markerCalls = 0;
static int g_placeMarkerCalls = 0;
static int g_deleteCpCalls = 0;
static int g_coneCalls = 0;
static int g_scriptProcessCalls = 0;
static int g_registerCalls = 0;
static int g_cleanRefCalls = 0;
static int g_replaceCalls = 0;
static int32 g_replaceModel = 0;

// ---- minimal external declarations (mirror TheScripts.cpp) ----------
class RwOpenGLVertex;
class RwMatrixTag;
class RwTexture;
class RpClump;
class CColModel;
class CColPoint;
class CStoredCollPoly;
class CEvent;
class CMatrix;
class CRGBA {
public:
    uint8 r, g, b, a;
};
class CRect {
public:
    float left, bottom, right, top;
};
class CSprite2d {
public:
    __attribute__((used)) void Delete() {}
    __attribute__((used)) static void DrawRect(const CRect&, const CRGBA&) {}
    __attribute__((used)) void Draw(const CRect&, const CRGBA&) {}
    __attribute__((used)) void Draw(float, float, float, float, float, float, float, float,
              const CRGBA&) {}
};
class CTxdStore {
public:
    static int32 FindTxdSlot(const char*);
    __attribute__((used)) static void RemoveTxd(int32) {}
    static void* ms_pTxdPool;
};
void* CTxdStore::ms_pTxdPool = nullptr;
class CMenuManager {
public:
    __attribute__((used)) void DrawWindowedText(float, float, float, char*, char*, uint8) {}
    __attribute__((used)) void DrawWindow(const CRect&, char*, uint8, CRGBA, uint8, uint8) {}
    bool CheckMissionPackValidMenu();
};
CMenuManager FrontEndMenuManager;
class CFileMgr {
public:
    __attribute__((used)) static void SetDir(const char*) {}
    __attribute__((used)) static void SetDirMyDocuments() {}
    __attribute__((used)) static void* OpenFile(const char*, const char*) {
        return reinterpret_cast<void*>(1);
    }
    static int32 ReadBytes(unsigned long long, char*, int32);
    static int32 CloseFile(unsigned long long);
};
char gString[256];
class CText {
public:
    __attribute__((used)) void Load(uint8) {}
    __attribute__((used)) void GetNameOfLoadedMissionText(char* out) {
        std::memset(out, 0, 8);
        std::memcpy(out, "TEST", 4);
    }
};
CText TheText;
uint8 RsGlobal[64];
class CGame {
public:
    static bool bMissionPackGame;
};
bool CGame::bMissionPackGame = false;
class CScriptsForBrains {
public:
    __attribute__((used)) void Init() {}
    __attribute__((used)) void StartNewStreamedScriptBrain(uint8, CEntity*, uint8) {}
};
class CScriptResourceManager {
public:
    __attribute__((used)) void Initialise() {}
    __attribute__((used)) void Save() {}
    __attribute__((used)) void Load() {}
};
class CStreamedScripts {
public:
    __attribute__((used)) void ReadStreamedScriptData() {}
    int32 GetStreamedScriptWithThisStartAddress(uint8*);
    CRunningScript* StartNewStreamedScript(int32);
};
class CScripted2dEffects {
public:
    __attribute__((used)) static void Init() {}
    static uint16 ScriptReferenceIndex[64];
    static uint8 ms_activated[64];
};
uint16 CScripted2dEffects::ScriptReferenceIndex[64];
uint8 CScripted2dEffects::ms_activated[64];
class CTaskSequences {
public:
    __attribute__((used)) static void Init() {}
};
class CPedGroups {
public:
    __attribute__((used)) static void Init() {}
    static void* GetPedsGroup(const CPed*);
    static uint16 ScriptReferenceIndex[8];
    static uint8 ms_activeGroups[8];
};
uint16 CPedGroups::ScriptReferenceIndex[8];
uint8 CPedGroups::ms_activeGroups[8];
class CInformFriendsEventQueue {
public:
    __attribute__((used)) static void Init() {}
};
class CInformGroupEventQueue {
public:
    __attribute__((used)) static void Init() {}
};
class CDecisionMakerTypes {
public:
    CDecisionMakerTypes();
    static CDecisionMakerTypes* m_pPedDecisionTypes;
    static uint16 ScriptReferenceIndex[16];
    uint8 m_bIsActive[16];
};
CDecisionMakerTypes* CDecisionMakerTypes::m_pPedDecisionTypes = nullptr;
uint16 CDecisionMakerTypes::ScriptReferenceIndex[16];
class CTimer {
public:
    static float ms_fTimeStep;
    static float ms_fOldTimeStep;
    static float ms_fTimeStepNonClipped;
    static uint32 m_snTimeInMilliseconds;
};
float CTimer::ms_fTimeStep = 1.0f;
float CTimer::ms_fOldTimeStep = 1.0f;
float CTimer::ms_fTimeStepNonClipped = 50.0f;
uint32 CTimer::m_snTimeInMilliseconds = 100000;
class CUpsideDownCarCheck {
public:
    __attribute__((used)) void UpdateTimers() {}
};
class CStuckCarCheck {
public:
    __attribute__((used)) void Process() {}
};
class CMissionCleanup {
public:
    __attribute__((used)) void CheckIfCollisionHasLoadedForMissionObjects() {}
};
class CLoadingScreen {
public:
    __attribute__((used)) static void NewChunkLoaded() {}
};
alignas(16) static uint8 g_pedPoolObj[0x20];
alignas(16) static uint8 g_objPoolObj[0x20];
alignas(16) static uint8 g_bldPoolObj[0x20];
alignas(16) static uint8 g_dumPoolObj[0x20];
alignas(16) static uint8 g_poolBase[0x10000];
static int8 g_poolFlags[256];
class CPools {
public:
    static void* ms_pPedPool;
    static void* ms_pObjectPool;
    static void* ms_pBuildingPool;
    static void* ms_pDummyPool;
    static int32 GetPedRef(CPed*);
    static int32 GetVehicleRef(CVehicle*);
    static int32 GetObjectRef(CObject*);
    static CPed* GetPed(int32);
    static CVehicle* GetVehicle(int32);
    static CObject* GetObject(int32);
};
void* CPools::ms_pPedPool = g_pedPoolObj;
void* CPools::ms_pObjectPool = g_objPoolObj;
void* CPools::ms_pBuildingPool = g_bldPoolObj;
void* CPools::ms_pDummyPool = g_dumPoolObj;
class CEntity {
public:
    void RegisterReference(CEntity**);
    void CleanUpOldReference(CEntity**);
    void* GetColModel();
    __attribute__((used)) void SetupBigBuilding() {}
    __attribute__((used)) void UpdateRwFrame() {}
};
class CBuilding : public CEntity {
public:
    __attribute__((used)) void ReplaceWithNewModel(int32 model) {
        ++g_replaceCalls;
        g_replaceModel = model;
    }
};
class CObject : public CEntity {
public:
    static int32 nNoTempObjects;
};
int32 CObject::nNoTempObjects = 0;
class CPed : public CEntity {
public:
    bool IsPlayer() const;
    bool CanBeDeleted();
    __attribute__((used)) void SetCharCreatedBy(uint8) {}
};
class CVehicle : public CEntity {
public:
    bool CanBeDeleted() const;
    __attribute__((used)) void RemovePassenger(CPed*) {}
    __attribute__((used)) void RemoveDriver(bool) {}
    bool IsLawEnforcementVehicle() const;
    __attribute__((used)) void ChangeLawEnforcerState(uint8) {}
    __attribute__((used)) void SetVehicleCreatedBy(int32, bool) {}
};
class CPlaceable {
public:
    __attribute__((used)) void AllocateMatrix() {}
};
class CSimpleTransform {
public:
    __attribute__((used)) void UpdateMatrix(CMatrix*) const {}
    __attribute__((used)) void UpdateRwMatrix(RwMatrixTag*) const {}
};
class CMatrix {
public:
    __attribute__((used)) void SetRotateX(float) {}
    __attribute__((used)) void RotateZ(float) {}
    __attribute__((used)) void UpdateRwMatrix(RwMatrixTag*) const {}
};
alignas(16) static uint8 g_players[0x4B8 * 2];
class CWorld {
public:
    static int32 PlayerInFocus;
    static uint8 Players[];
    __attribute__((used)) static void Remove(CEntity*) {}
    __attribute__((used)) static void Add(CEntity*) {}
    __attribute__((used)) static void RemoveReferencesToDeletedObject(CEntity*) {}
    static float FindGroundZForCoord(float, float);
    __attribute__((used)) static bool ProcessVerticalLine(const CVector&, float, CColPoint&,
                                    CEntity*&, bool, bool, bool, bool,
                                    bool, bool, CStoredCollPoly*) {
        return false;
    }
    __attribute__((used)) static void FindObjectsKindaColliding(const CVector&, float, bool,
                                          int16* count, int16, CEntity**,
                                          bool, bool, bool, bool, bool) {
        *count = 0;
    }
};
int32 CWorld::PlayerInFocus = 0;
uint8 CWorld::Players[sizeof(g_players)];
class CCollision {
public:
    __attribute__((used)) static int32 ProcessColModels(const CMatrix&, CColModel&,
                                  const CMatrix&, CColModel&, CColPoint*,
                                  CColPoint*, float*, bool) {
        return 0;
    }
};
class CPopulation {
public:
    __attribute__((used)) static void RemovePed(CPed*) {}
    static int32 ms_nTotalMissionPeds;
};
int32 CPopulation::ms_nTotalMissionPeds = 0;
class CCarCtrl {
public:
    __attribute__((used)) static void RemoveFromInterestingVehicleList(CVehicle*) {}
    __attribute__((used)) static void JoinCarWithRoadSystem(CVehicle*) {}
};
class CVehicleRecording {
public:
    __attribute__((used)) static void StopPlaybackRecordedCar(CVehicle*) {}
};
class CModelInfo {
public:
    static void* ms_modelInfoPtrs[];
    __attribute__((used)) static void* GetModelInfo(const char*, int32* index) {
        *index = 42;
        return nullptr;
    }
};
void* CModelInfo::ms_modelInfoPtrs[20000];
class CAnimManager {
public:
    static int32 GetAnimationBlockIndex(const char*);
};
static uint8 g_streamInfo[20000 * 20];
class CStreaming {
public:
    static uint8 ms_aInfoForModel[];
    __attribute__((used)) static void RequestModel(int32, int32) {}
};
uint8 CStreaming::ms_aInfoForModel[sizeof(g_streamInfo)];
class C3dMarkers {
public:
    __attribute__((used)) static void PlaceMarkerSet(unsigned long long, uint16, CVector&,
                               float, uint8, uint8, uint8, uint8, uint16,
                               float, int16) {
        ++g_markerCalls;
    }
};
class CShadows {
public:
    __attribute__((used)) static void RenderIndicatorShadow(unsigned long long, uint8,
                                      RwTexture*, CVector* pos, float,
                                      float, float, float, int16) {
        ++g_shadowCalls;
        g_shadowZ = pos->z;
    }
};
class CHeli {
public:
    __attribute__((used)) static void SearchLightCone(int32, CVector, CVector, float, float,
                                uint8, uint8, CVector* spot, CVector* axis1,
                                CVector* axis2, bool, float, float, float,
                                float) {
        ++g_coneCalls;
        *spot = CVector(0.0f, 0.0f, 0.0f);
        *axis1 = CVector(2.0f, 0.0f, 0.0f);
        *axis2 = CVector(0.0f, 2.0f, 0.0f);
    }
};
alignas(16) static uint8 g_checkpointObj[16];
class CCheckpoints {
public:
    __attribute__((used)) static void* PlaceMarker(uint32, uint16, CVector&, CVector&,
                             float, uint8, uint8, uint8, uint8, uint16,
                             float, int16) {
        ++g_placeMarkerCalls;
        return g_checkpointObj;
    }
    static void DeleteCP(uint32, uint16);
};
class CGenericGameStorage {
public:
    __attribute__((used)) static void _SaveDataToWorkBuffer(void* data, int32 size) {
        const uint8* p = static_cast<const uint8*>(data);
        g_saveBuf.insert(g_saveBuf.end(), p, p + size);
    }
    __attribute__((used)) static void _LoadDataFromWorkBuffer(void* data, int32 size) {
        std::memcpy(data, g_saveBuf.data() + g_loadPos,
                    static_cast<std::size_t>(size));
        g_loadPos += static_cast<std::size_t>(size);
    }
};
class CEventGroup {
public:
    void* GetEventOfType(int32) const;
    __attribute__((used)) void Add(CEvent&, bool) {}
};
class CPedGroupMembership {
public:
    bool IsFollower(const CPed*) const;
    __attribute__((used)) void RemoveMember(CPed*) {}
};
class CTask {
public:
    __attribute__((used)) static void* operator new(std::size_t size) {
        return std::malloc(size);
    }
};
class CTaskComplex {
public:
    __attribute__((used)) CTaskComplex() {}
};
class CTaskComplexSequence {
public:
    __attribute__((used)) CTaskComplexSequence() {}
    __attribute__((used)) void AddTask(CTask*) {}
};
class CTaskComplexWander {
public:
    static void* GetWanderTaskByPedType(const CPed&);
};
class CEventScriptCommand {
public:
    __attribute__((used)) CEventScriptCommand(int32, CTask*, bool) {}
    __attribute__((used)) ~CEventScriptCommand() {}
};

int32 AllowMissionReplay = 0;
int32 skipMissionStartCount = 0;
uint8 DoingCheckpointLoad = 0;
uint8 gAllowScriptedFixedCameraCollision = 0;
uint8 gFireManager[0x38 * 64];
uint8 UseDataFence = 0;
uint16 DataFence = 0x1234;
int32 currentSaveFenceCount = 0;
uint8 SaveStreamedScripts = 0;
int32 SaveGameStateType = 0;
uint8 IsMissionSave = 0;
uint8 IsMissionLoad = 0;
char CurrentScriptName[16];
int32 IsOddJob = 0;
int32 missionReplaySetting = 0;
CRunningScript* missionScript = nullptr;
char anytimeMissionScript[16];
extern const uint8 COLMISSIONMARKER[4] = {255, 0, 0, 255};
extern const uint8 COLMISSIONTORUS[4] = {0, 255, 0, 255};
extern const uint8 COLMISSIONTUBE[4] = {0, 0, 255, 128};
void Menu_ShowMissionRetry() {}
CPed* FindPlayerPed(int32) { return nullptr; }
static CVector g_centre(0.0f, 0.0f, 0.0f);
CVector* FindPlayerCentreOfWorld(int32) { return &g_centre; }
void RwRenderStateSet(int32, void*)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");
void RwRenderStateSet(int32, void*) {}
void RwIm2DRenderLine_BUGFIX(RwOpenGLVertex*, int32, int32, int32) {
    ++g_lineCalls;
}
CVector Multiply3x3(const CMatrix&, const CVector& vec) { return vec; }
void* RpAnimBlendClumpGetAssociation(RpClump*, uint32) { return nullptr; }
extern "C" void _ZN14CRunningScript7ProcessEv(CRunningScript*) {
    ++g_scriptProcessCalls;
}
extern "C" void _ZN16CPedIntelligence20RecordEventForScriptEii(void*, int32,
                                                                 int32) {}
char _ZTV23CTaskComplexLeaveAnyCar[0x40];

// Weak stubs for already-reversed CVector functions.
__attribute__((weak)) void CVector::Normalise() {
    float mag = std::sqrt(x * x + y * y + z * z);
    if (mag > 0.0f) {
        x /= mag;
        y /= mag;
        z /= mag;
    } else {
        x = 1.0f;
    }
}
__attribute__((weak)) float CVector::NormaliseAndMag() {
    float mag = std::sqrt(x * x + y * y + z * z);
    if (mag > 0.0f) {
        x /= mag;
        y /= mag;
        z /= mag;
    } else {
        x = 1.0f;
    }
    return mag;
}


int32 CTxdStore::FindTxdSlot(const char*) { return -1; }
bool CMenuManager::CheckMissionPackValidMenu() { return true; }
int32 CFileMgr::ReadBytes(unsigned long long, char*, int32) { return 0; }
int32 CFileMgr::CloseFile(unsigned long long) { return 0; }
int32 CStreamedScripts::GetStreamedScriptWithThisStartAddress(uint8*) { return -1; }
CRunningScript* CStreamedScripts::StartNewStreamedScript(int32) { return nullptr; }
void* CPedGroups::GetPedsGroup(const CPed*) { return nullptr; }
CDecisionMakerTypes::CDecisionMakerTypes() { std::memset(m_bIsActive, 0, sizeof(m_bIsActive)); }
int32 CPools::GetPedRef(CPed*) { return 7; }
int32 CPools::GetVehicleRef(CVehicle*) { return 8; }
int32 CPools::GetObjectRef(CObject*) { return 9; }
CPed* CPools::GetPed(int32) { return nullptr; }
CVehicle* CPools::GetVehicle(int32) { return nullptr; }
CObject* CPools::GetObject(int32) { return nullptr; }
void CEntity::RegisterReference(CEntity**) { ++g_registerCalls; }
void CEntity::CleanUpOldReference(CEntity**) { ++g_cleanRefCalls; }
void* CEntity::GetColModel() { return nullptr; }
bool CPed::IsPlayer() const { return false; }
bool CPed::CanBeDeleted() { return true; }
bool CVehicle::CanBeDeleted() const { return true; }
bool CVehicle::IsLawEnforcementVehicle() const { return false; }
float CWorld::FindGroundZForCoord(float, float) { return 10.0f; }
int32 CAnimManager::GetAnimationBlockIndex(const char*) { return 3; }
void CCheckpoints::DeleteCP(uint32, uint16) { ++g_deleteCpCalls; }
void* CEventGroup::GetEventOfType(int32) const { return nullptr; }
bool CPedGroupMembership::IsFollower(const CPed*) const { return false; }
void* CTaskComplexWander::GetWanderTaskByPedType(const CPed&) {
    return nullptr;
}

// ---- fake objects ---------------------------------------------------
alignas(16) static uint8 g_entity[0x1000];
alignas(16) static uint8 g_entity2[0x1000];
alignas(16) static uint8 g_building[0x100];

static void ResetArrays() {
    CTheScripts::ClearAllSuppressedCarModels();
    CTheScripts::ClearAllVehicleModelsBlockedByScript();
    std::memset(static_cast<void*>(CTheScripts::ScriptSphereArray), 0,
                sizeof(CTheScripts::ScriptSphereArray));
    for (auto& s : CTheScripts::ScriptSphereArray)
        s.id = 1;
    std::memset(CTheScripts::ScriptEffectSystemArray, 0,
                sizeof(CTheScripts::ScriptEffectSystemArray));
    for (auto& e : CTheScripts::ScriptEffectSystemArray)
        e.id = 1;
    std::memset(static_cast<void*>(CTheScripts::ScriptSearchLightArray), 0,
                sizeof(CTheScripts::ScriptSearchLightArray));
    for (auto& l : CTheScripts::ScriptSearchLightArray) {
        l.id = 1;
        l.shadow = 1;
    }
    CTheScripts::NumberOfScriptSearchLights = 0;
    std::memset(CTheScripts::ScriptCheckpointArray, 0,
                sizeof(CTheScripts::ScriptCheckpointArray));
    for (auto& c : CTheScripts::ScriptCheckpointArray)
        c.id = 1;
    CTheScripts::NumberOfScriptCheckpoints = 0;
    for (auto& e : CTheScripts::EntitiesWaitingForScriptBrain) {
        e.entity = nullptr;
        e.brainIndex = -1;
    }
    for (auto& b : CTheScripts::BuildingSwapArray) {
        b.building = nullptr;
        b.newModel = -1;
        b.oldModel = -1;
    }
    std::memset(CTheScripts::InvisibilitySettingArray, 0,
                sizeof(CTheScripts::InvisibilitySettingArray));
    for (auto& e : CTheScripts::ScriptAttachedAnimGroups) {
        e.model = -1;
        e.name[0] = 0;
    }
    CTheScripts::InitialiseAllConnectLodObjects();
    std::memset(g_entity, 0, sizeof(g_entity));
    std::memset(g_entity2, 0, sizeof(g_entity2));
    std::memset(g_building, 0, sizeof(g_building));
}

int main() {
    // pools: base ptr at +0 (points to array base), flags +8, count +0x10
    for (uint8* pool : {g_pedPoolObj, g_objPoolObj, g_bldPoolObj,
                        g_dumPoolObj}) {
        At<void*>(pool, 0) = g_poolBase;
        At<int8*>(pool, 8) = g_poolFlags;
        At<int32>(pool, 0x10) = 0;
    }
    std::memset(g_poolFlags, 0, sizeof(g_poolFlags));
    At<int32>(RsGlobal, 8) = 640;

    ResetArrays();

    // suppressed / blocked models
    CTheScripts::AddToSuppressedCarModelArray(411);
    CTheScripts::AddToSuppressedCarModelArray(411);
    CHECK(CTheScripts::HasCarModelBeenSuppressed(411));
    CHECK(!CTheScripts::HasCarModelBeenSuppressed(412));
    CTheScripts::RemoveFromSuppressedCarModelArray(411);
    CHECK(!CTheScripts::HasCarModelBeenSuppressed(411));
    CTheScripts::AddToVehicleModelsBlockedByScript(500);
    CHECK(CTheScripts::HasVehicleModelBeenBlockedByScript(500));
    CTheScripts::RemoveFromVehicleModelsBlockedByScript(500);
    CHECK(!CTheScripts::HasVehicleModelBeenBlockedByScript(500));

    // switch jump table (sorted values, binary search)
    CTheScripts::ReinitialiseSwitchStatementData();
    for (int32 i = 0; i < 10; ++i)
        CTheScripts::AddToSwitchJumpTable(i * 10, 1000 + i);
    CTheScripts::ValueToCheckInSwitchStatement = 30;
    CTheScripts::SwitchDefaultAddress = 999;
    int32 label = 0;
    CTheScripts::UseSwitchJumpTable(&label);
    CHECK(label == 1003);
    CHECK(CTheScripts::NumberOfEntriesInSwitchTable == 0);
    CTheScripts::ReinitialiseSwitchStatementData();
    for (int32 i = 0; i < 10; ++i)
        CTheScripts::AddToSwitchJumpTable(i * 10, 1000 + i);
    CTheScripts::ValueToCheckInSwitchStatement = 35;
    CTheScripts::SwitchDefaultAddress = 999;
    CTheScripts::UseSwitchJumpTable(&label);
    CHECK(label == 999);

    // script sphere add/remove + generation
    uint32 sphereRef = CTheScripts::AddScriptSphere(
        77, CVector(1.0f, 2.0f, 3.0f), 5.0f);
    CHECK(CTheScripts::GetActualScriptThingIndex(
              static_cast<int32>(sphereRef), 0) == 0);
    CHECK(CTheScripts::ScriptSphereArray[0].uniqueId == 77);
    g_markerCalls = 0;
    CTheScripts::DrawScriptSpheres();
    CHECK(g_markerCalls == 1);
    CTheScripts::RemoveScriptSphere(static_cast<int32>(sphereRef));
    CHECK(CTheScripts::GetActualScriptThingIndex(
              static_cast<int32>(sphereRef), 0) == -1);
    CHECK(CTheScripts::GetActualScriptThingIndex(-1, 0) == -1);
    CHECK(CTheScripts::GetActualScriptThingIndex(0, 9) == -1);

    // effect system + checkpoint
    uint32 fxRef = CTheScripts::AddScriptEffectSystem(nullptr);
    CHECK(CTheScripts::GetActualScriptThingIndex(
              static_cast<int32>(fxRef), 1) == 0);
    CTheScripts::RemoveScriptEffectSystem(static_cast<int32>(fxRef));
    CHECK(CTheScripts::GetActualScriptThingIndex(
              static_cast<int32>(fxRef), 1) == -1);
    uint32 cpRef = CTheScripts::AddScriptCheckpoint(
        0, 0, 0, 1, 1, 1, 2.0f, 3);
    CHECK(g_placeMarkerCalls == 1);
    CHECK(CTheScripts::NumberOfScriptCheckpoints == 1);
    CTheScripts::RemoveScriptCheckpoint(static_cast<int32>(cpRef));
    CHECK(g_deleteCpCalls == 1);
    CHECK(CTheScripts::NumberOfScriptCheckpoints == 0);

    // searchlight lifecycle + point test
    uint32 lightRef = CTheScripts::AddScriptSearchLight(
        0, 0, 10, nullptr, 0, 0, 0, 5.0f, 1.0f);
    CHECK(CTheScripts::NumberOfScriptSearchLights == 1);
    CTheScripts::RenderAllSearchLights();
    CHECK(g_coneCalls == 1);
    CVector inside(1.0f, 0.0f, 0.0f);
    CVector outside(3.0f, 0.0f, 0.0f);
    CHECK(CTheScripts::IsPointWithinSearchLight(inside, 0));
    CHECK(!CTheScripts::IsPointWithinSearchLight(outside, 0));
    CTheScripts::MoveSearchLightToPointAndStop(
        static_cast<int32>(lightRef), 10.0f, 0.0f, 0.0f, 100.0f);
    CTheScripts::ProcessAllSearchLights();
    CHECK(CTheScripts::ScriptSearchLightArray[0].state == 0x80);
    CHECK(CTheScripts::ScriptSearchLightArray[0].target.x == 10.0f);
    CTheScripts::RemoveScriptSearchLight(static_cast<int32>(lightRef));
    CHECK(CTheScripts::NumberOfScriptSearchLights == 0);
    CHECK(!CTheScripts::ScriptSearchLightArray[0].used);

    // waiting-for-brain: last empty slot quirk
    auto* entity = reinterpret_cast<CEntity*>(g_entity);
    CTheScripts::AddToWaitingForScriptBrainArray(entity, 5);
    CHECK(CTheScripts::EntitiesWaitingForScriptBrain[149].entity == entity);
    CHECK(CTheScripts::EntitiesWaitingForScriptBrain[149].brainIndex == 5);
    CTheScripts::RemoveFromWaitingForScriptBrainArray(entity, 5);
    CHECK(CTheScripts::EntitiesWaitingForScriptBrain[149].entity == nullptr);

    // building swap + invisibility
    auto* building = reinterpret_cast<CBuilding*>(g_building);
    CTheScripts::AddToBuildingSwapArray(building, 100, 200);
    CHECK(CTheScripts::BuildingSwapArray[0].newModel == 200);
    CTheScripts::AddToBuildingSwapArray(building, 100, 100);
    CHECK(CTheScripts::BuildingSwapArray[0].building == nullptr);
    CTheScripts::AddToBuildingSwapArray(building, 100, 200);
    g_replaceCalls = 0;
    CTheScripts::UndoBuildingSwaps();
    CHECK(g_replaceCalls == 1 && g_replaceModel == 100);
    CTheScripts::AddToInvisibilitySwapArray(entity, false);
    CHECK(CTheScripts::InvisibilitySettingArray[0] == entity);
    CTheScripts::UndoEntityInvisibilitySettings();
    CHECK(CTheScripts::InvisibilitySettingArray[0] == nullptr);
    CHECK((At<uint64>(g_entity, 0x28) & 0x81) == 0x81);

    // anim groups + connect lods init
    CTheScripts::InitialiseAllConnectLodObjects();
    CHECK(CTheScripts::ScriptConnectLodsObjects[0].handleA == -1);
    CTheScripts::InitialiseSpecialAnimGroupsAttachedToCharModels();
    char animName[] = "ped";
    CTheScripts::AddToListOfSpecialAnimGroupsAttachedToCharModels(7,
                                                                  animName);
    // Last-empty-slot quirk (TERAMATI 0x4048B8 csel chain):
    // an all-empty table takes slot 7, not slot 0.
    CHECK(CTheScripts::ScriptAttachedAnimGroups[7].model == 7);
    CHECK(std::strcmp(CTheScripts::ScriptAttachedAnimGroups[7].name,
                      "ped") == 0);
    CHECK(CTheScripts::ScriptAttachedAnimGroups[0].model == -1);

    // highlight + debug circle recording
    g_shadowCalls = 0;
    CTheScripts::HighlightImportantArea(1, 0, 0, 10, 10, -200.0f);
    CHECK(g_shadowCalls == 1);
    CHECK(g_shadowZ == 12.0f); // ground 10 + 2
    CTheScripts::HighlightImportantAngledArea(1, 0, 0, 10, 0, 10, 10, 0, 10,
                                              -200.0f);
    CHECK(g_shadowZ == 10.0f); // no +2 quirk
    g_lineCalls = 0;
    CTheScripts::ScriptDebugCircle2D(0, 0, 10, 10, 0x11223344);
    CHECK(g_lineCalls == 16);

    // script list: Init-free manual idle list
    std::memset(CTheScripts::ScriptsArray, 0,
                sizeof(CTheScripts::ScriptsArray));
    CTheScripts::pActiveScripts = nullptr;
    CTheScripts::pIdleScripts = &CTheScripts::ScriptsArray[0];
    At<CRunningScript*>(&CTheScripts::ScriptsArray[0], 0) =
        &CTheScripts::ScriptsArray[1];
    At<CRunningScript*>(&CTheScripts::ScriptsArray[1], 8) =
        &CTheScripts::ScriptsArray[0];
    CRunningScript* script =
        CTheScripts::StartNewScript(CTheScripts::ScriptSpace + 16);
    CHECK(script == &CTheScripts::ScriptsArray[0]);
    CHECK(CTheScripts::GetScriptIndexFromPointer(script) == 0);
    CHECK(std::strcmp(reinterpret_cast<char*>(script) + 0x10, "noname") ==
          0);
    CHECK(CTheScripts::pIdleScripts == &CTheScripts::ScriptsArray[1]);
    At<uint8>(script, 0x116) = 1;
    std::memcpy(reinterpret_cast<char*>(script) + 0x10, "mission", 8);
    CHECK(std::strcmp(CTheScripts::CurrentMissionName(), "mission") == 0);

    // IsPlayerOnAMission via ScriptSpace flag
    CTheScripts::OnAMissionFlag = 100;
    At<int32>(CTheScripts::ScriptSpace, 100) = 1;
    CHECK(CTheScripts::IsPlayerOnAMission());
    At<int32>(CTheScripts::ScriptSpace, 100) = 0;
    CHECK(!CTheScripts::IsPlayerOnAMission());
    CTheScripts::OnAMissionFlag = 0;

    // Process: timers advance, script Process called
    g_scriptProcessCalls = 0;
    skipMissionStartCount = 0;
    At<uint8>(script, 0x116) = 0;
    CTheScripts::Process();
    CHECK(g_scriptProcessCalls == 1);
    CHECK(At<int32>(script, 0x10C) == 1000);
    CHECK(CTheScripts::ScriptsUpdated == 1);

    // Save/Load round trip (small var space)
    ResetArrays();
    std::memset(CTheScripts::ScriptSpace, 0, 4096);
    At<int32>(CTheScripts::ScriptSpace, 3) = 64;
    CTheScripts::OnAMissionFlag = 1234;
    CTheScripts::LastMissionPassedTime = 5678;
    CTheScripts::AddToVehicleModelsBlockedByScript(999);
    CTheScripts::pActiveScripts = nullptr;
    g_saveBuf.clear();
    CTheScripts::Save();
    CHECK(!g_saveBuf.empty());
    g_loadPos = 0;
    CTheScripts::OnAMissionFlag = 0;
    CTheScripts::Load();
    CHECK(g_loadPos == g_saveBuf.size());
    CHECK(CTheScripts::OnAMissionFlag == 1234);
    CHECK(CTheScripts::LastMissionPassedTime == 5678);
    CHECK(CTheScripts::HasVehicleModelBeenBlockedByScript(999));

    if (failures == 0)
        std::printf("all tests passed\n");
    return failures ? 1 : 0;
}
