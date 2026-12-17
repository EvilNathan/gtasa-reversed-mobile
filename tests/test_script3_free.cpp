// Host tests for Script3Free (Control/script3.cpp, 3 opcode
// handlers 500/600/700; reversed, NOT device-verified). Stub
// practice follows tests/test_script12_free.cpp: data symbols
// defined here with their original mangled names, typed stubs
// for external symbols driven by controllable state, real
// libc/libm. No libc/libm/std::/new/delete/vtable stubs.

#undef NDEBUG
#include "../source/game/Core/Script3Free.h"

#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 0.001f)

static std::vector<std::string> log_;
static void Log(const std::string& name) { log_.push_back(name); }
static bool LogHas(const char* sub) {
    for (auto& s : log_)
        if (s.find(sub) != std::string::npos)
            return true;
    return false;
}

// ---- controllable stub state ----
static int32 ctlCollectN, ctlStoreN, ctlCompare, ctlPeek;
static std::string ctlLabel = "TEST";
static float ctlGroundZ = 10.0f, ctlGround3Z = 7.0f, ctlRoofZ;
static bool ctlRoofFound, ctlBool, ctlDead, ctlValid, ctlZone;
static int32 ctlInt = 42;
static void* ctlPtr;
static CVector ctlVec, ctlNodePos;
static uint16 ctlText[4] = {65, 0, 0, 0};
static std::string ctlLastLabel;
static int32 ctlArgs[16];
static float ctlFloats[16];
static unsigned long long ctlId;

template <typename T>
static T& Field(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}
static float ParamF(int i) {
    extern int32 g_params[];
    float f;
    std::memcpy(&f, &g_params[i], 4);
    return f;
}
static void SetParamF(int i, float f) {
    extern int32 g_params[];
    std::memcpy(&g_params[i], &f, 4);
}

// ---- external class declarations (same minimal set as the
// .cpp; coordinator dedupe) ----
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
    void SetWideScreenOn();
    void SetWideScreenOff();
    void RestoreWithJumpCut();
    bool IsSphereVisible(const CVector& centre, float radius);
};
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

// ---- data-symbol storage ----
int32 g_params[64] asm("ScriptParams");
alignas(16) char g_theText[256] asm("TheText");
alignas(16) char g_theCamera[256] asm("TheCamera");
alignas(16) char g_fireManager[256] asm("gFireManager");
alignas(16) char g_thePaths[262144] asm("ThePaths");
alignas(16) char g_surfaceInfos[256] asm("g_surfaceInfos");
uint16 g_miMoney asm("MI_MONEY");
uint8 CTheScripts::DbgFlag;
char CTheScripts::UsedObjectArray[65536];
CMissionCleanup CTheScripts::MissionCleanUp;
CScriptResourceManager CTheScripts::ScriptResourceManager;
uint8 CTheScripts::bAddNextMessageToPreviousBriefs;
int32 CTheScripts::LastRandomPedId;
uint32 CTheScripts::LastMissionPassedTime;
int32 CAnimManager::ms_numAnimAssocDefinitions;
CVector CCutsceneMgr::ms_cutsceneOffset;
void* CModelInfo::ms_modelInfoPtrs[4096];
int32 CPopulation::ms_nTotalMissionPeds;
char CStats::LastMissionPassedName[64];
char CStreaming::ms_aInfoForModel[131072];
uint32 CTimer::m_snTimeInMilliseconds;
char CWorld::Players[8192];
uint8 CWorld::PlayerInFocus;

struct PoolView {
    uint8* objects;
    uint8* flags;
    int32 size;
    int32 pad;
};
static PoolView g_pedPool, g_vehiclePool, g_objectPool;
PoolView* g_pedPoolPtr asm("_ZN6CPools11ms_pPedPoolE") = &g_pedPool;
PoolView* g_vehiclePoolPtr asm("_ZN6CPools15ms_pVehiclePoolE") =
    &g_vehiclePool;
PoolView* g_objectPoolPtr asm("_ZN6CPools14ms_pObjectPoolE") =
    &g_objectPool;

// ---- typed stubs ----
void* CTask::operator new(std::size_t size) {
    Log("CTask::operator new");
    return std::malloc(size);
}
void CTask::operator delete(void* p) { std::free(p); }
CTaskComplexDie::CTaskComplexDie(eWeaponType, AssocGroupId,
                                 AnimationId anim, float a, float,
                                 bool, bool, int32, bool) {
    Log("CTaskComplexDie");
    ctlArgs[0] = static_cast<int32>(anim);
    ctlFloats[0] = a;
}
CEventScriptCommand::CEventScriptCommand(int32 a, CTask*, bool) {
    Log("CEventScriptCommand");
    ctlArgs[1] = a;
}
CEventScriptCommand::~CEventScriptCommand() {
    Log("~CEventScriptCommand");
}
CEvent* CEventGroup::Add(CEvent&, bool) {
    Log("CEventGroup::Add");
    return nullptr;
}
void CMissionCleanup::AddEntityToList(int32 handle, uint8 type) {
    Log("MissionCleanUp::AddEntityToList");
    ctlArgs[2] = handle;
    ctlArgs[3] = type;
}
void CScriptResourceManager::AddToResourceManager(int32 ref,
                                                  uint32 type,
                                                  CRunningScript*) {
    Log("AddToResourceManager");
    ctlArgs[4] = ref;
    ctlArgs[5] = static_cast<int32>(type);
}
bool CScriptResourceManager::RemoveFromResourceManager(
    int32 ref, uint32 type, CRunningScript*) {
    Log("RemoveFromResourceManager");
    ctlArgs[4] = ref;
    ctlArgs[5] = static_cast<int32>(type);
    return ctlBool;
}
int32 CTheScripts::GetActualScriptThingIndex(int32 ref, uint8 type) {
    Log("GetActualScriptThingIndex");
    ctlArgs[6] = ref;
    ctlArgs[7] = type;
    return ctlInt;
}
bool CTheScripts::IsPedStopped(CPed*) {
    Log("IsPedStopped");
    return ctlBool;
}
void CTheScripts::ClearSpaceForMissionEntity(const CVector& pos,
                                             CEntity*) {
    Log("ClearSpaceForMissionEntity");
    ctlVec = pos;
}
void CTheScripts::DrawDebugSquare(float a, float b, float c, float d) {
    Log("DrawDebugSquare");
    ctlFloats[1] = a; ctlFloats[2] = b;
    ctlFloats[3] = c; ctlFloats[4] = d;
}
void CTheScripts::DrawDebugCube(float a, float b, float c, float d,
                                float e, float f) {
    Log("DrawDebugCube");
    ctlFloats[1] = a; ctlFloats[2] = b; ctlFloats[3] = c;
    ctlFloats[4] = d; ctlFloats[5] = e; ctlFloats[6] = f;
}
void CTheScripts::HighlightImportantArea(unsigned long long id,
                                         float a, float b, float c,
                                         float d, float e) {
    Log("HighlightImportantArea");
    ctlId = id;
    ctlFloats[1] = a; ctlFloats[2] = b; ctlFloats[3] = c;
    ctlFloats[4] = d; ctlFloats[5] = e;
}
const char* CAnimManager::GetAnimGroupName(AssocGroupId group) {
    Log("GetAnimGroupName");
    static const char* names[] = {"alpha", "beta", "gamma"};
    int32 i = static_cast<int32>(group);
    return names[i >= 0 && i < 3 ? i : 0];
}
void CAutomobile::SetTaxiLight(bool on) {
    Log("SetTaxiLight");
    ctlArgs[8] = on;
    ctlPtr = this;
}
void CCamera::SetWideScreenOn() { Log("SetWideScreenOn"); }
void CCamera::SetWideScreenOff() { Log("SetWideScreenOff"); }
void CCamera::RestoreWithJumpCut() { Log("RestoreWithJumpCut"); }
bool CCamera::IsSphereVisible(const CVector& centre, float radius) {
    Log("IsSphereVisible");
    ctlVec = centre;
    ctlFloats[7] = radius;
    return ctlBool;
}
bool CCarCtrl::JoinCarWithRoadSystemGotoCoors(CVehicle*,
                                              const CVector& pos,
                                              bool, bool) {
    Log("JoinCarWithRoadSystemGotoCoors");
    ctlVec = pos;
    return ctlBool;
}
CVehicle* CCarCtrl::CreateCarForScript(int32 model, CVector pos,
                                       uint8) {
    Log("CreateCarForScript");
    ctlArgs[9] = model;
    ctlVec = pos;
    return static_cast<CVehicle*>(ctlPtr);
}
void CClock::StoreClock() { Log("StoreClock"); }
void CClock::RestoreClock() { Log("RestoreClock"); }
void CCoronas::RegisterCorona(unsigned long long id, CEntity*, uint8 r,
                              uint8 g, uint8 b, uint8 a,
                              const CVector& pos, float size,
                              float range, uint8 c, uint8 d, uint8 e,
                              uint8 f, uint8 g2, float h, bool i,
                              float j, bool k, float l, bool m,
                              bool n) {
    Log("RegisterCorona");
    ctlId = id;
    ctlArgs[0] = r; ctlArgs[1] = g; ctlArgs[2] = b; ctlArgs[3] = a;
    ctlArgs[4] = c; ctlArgs[5] = d; ctlArgs[6] = e; ctlArgs[7] = f;
    ctlArgs[8] = g2; ctlArgs[9] = i; ctlArgs[10] = k;
    ctlArgs[11] = m; ctlArgs[12] = n;
    ctlVec = pos;
    ctlFloats[0] = size; ctlFloats[1] = range; ctlFloats[2] = h;
    ctlFloats[3] = j; ctlFloats[4] = l;
}
void CCutsceneMgr::LoadCutsceneData(const char* name) {
    Log("LoadCutsceneData");
    ctlLastLabel = name;
}
void CCutsceneMgr::StartCutscene() { Log("StartCutscene"); }
int32 CCutsceneMgr::GetCutsceneTimeInMilleseconds() {
    Log("GetCutsceneTime");
    return ctlInt;
}
bool CCutsceneMgr::HasCutsceneFinished() {
    Log("HasCutsceneFinished");
    return ctlBool;
}
void CCutsceneMgr::DeleteCutsceneData() { Log("DeleteCutsceneData"); }
void CDarkel::StartFrenzy(eWeaponType weapon, int32 a, uint16 b,
                          int32 c, uint16* text, int32 d, int32 e,
                          int32 f, bool g, bool h) {
    Log("StartFrenzy");
    ctlArgs[0] = static_cast<int32>(weapon);
    ctlArgs[1] = a; ctlArgs[2] = b; ctlArgs[3] = c;
    ctlArgs[4] = d; ctlArgs[5] = e; ctlArgs[6] = f;
    ctlArgs[7] = g; ctlArgs[8] = h;
    ctlPtr = text;
}
uint16 CDarkel::ReadStatus() {
    Log("Darkel::ReadStatus");
    return static_cast<uint16>(ctlInt);
}
void CDarkel::ResetModelsKilledByPlayer(int32 model) {
    Log("ResetModelsKilledByPlayer");
    ctlArgs[0] = model;
}
int16 CDarkel::QueryModelsKilledByPlayer(int32 a, int32 b) {
    Log("QueryModelsKilledByPlayer");
    ctlArgs[0] = a; ctlArgs[1] = b;
    return static_cast<int16>(ctlInt);
}
bool CDarkel::CheckDamagedWeaponType(int32 weapon, int32 type) {
    Log("CheckDamagedWeaponType");
    ctlArgs[0] = weapon; ctlArgs[1] = type;
    return ctlBool;
}
void CEntity::UpdateRwFrame() { Log("UpdateRwFrame"); }
void CEntity::SetupBigBuilding() { Log("SetupBigBuilding"); }
CVector CEntity::GetBoundCentre() const {
    Log("GetBoundCentre");
    return ctlVec;
}
float CEntity::GetDistanceFromCentreOfMassToBaseOfModel() {
    Log("GetDistanceFromCentreOfMassToBaseOfModel");
    return ctlFloats[8];
}
void CExplosion::AddExplosion(CEntity*, CEntity*, eExplosionType type,
                              CVector pos, uint32 c, uint8 d, float e,
                              uint8 f) {
    Log("AddExplosion");
    ctlArgs[0] = static_cast<int32>(type);
    ctlArgs[1] = static_cast<int32>(c);
    ctlArgs[2] = d; ctlArgs[3] = f;
    ctlVec = pos;
    ctlFloats[0] = e;
}
int16 CFireManager::StartScriptFire(const CVector& pos, CEntity*,
                                    float size, uint8 a, int8 b,
                                    int32 c) {
    Log("StartScriptFire");
    ctlVec = pos;
    ctlFloats[0] = size;
    ctlArgs[0] = a; ctlArgs[1] = b; ctlArgs[2] = c;
    return static_cast<int16>(ctlInt);
}
bool CFireManager::IsScriptFireExtinguished(int16 fire) {
    Log("IsScriptFireExtinguished");
    ctlArgs[0] = fire;
    return ctlBool;
}
void CFireManager::RemoveScriptFire(int16 fire) {
    Log("RemoveScriptFire");
    ctlArgs[0] = fire;
}
void CFireManager::RemoveAllScriptFires() {
    Log("RemoveAllScriptFires");
}
void CGangs::SetGangWeapons(int16 gang, int32 a, int32 b, int32 c) {
    Log("SetGangWeapons");
    ctlArgs[0] = gang; ctlArgs[1] = a;
    ctlArgs[2] = b; ctlArgs[3] = c;
}
int16 CGarages::FindGarageIndex(char* name) {
    Log("FindGarageIndex");
    ctlLastLabel = name;
    return static_cast<int16>(ctlInt);
}
void CGarages::ActivateGarage(int16 garage) {
    Log("ActivateGarage");
    ctlArgs[0] = garage;
}
void CGarages::DeActivateGarage(int16 garage) {
    Log("DeActivateGarage");
    ctlArgs[0] = garage;
}
void CGarages::ChangeGarageType(int16 garage, uint8 type, uint32 a) {
    Log("ChangeGarageType");
    ctlArgs[0] = garage; ctlArgs[1] = type;
    ctlArgs[2] = static_cast<int32>(a);
}
void CGarages::SetTargetCarForMissionGarage(int16 garage,
                                            CAutomobile* vehicle) {
    Log("SetTargetCarForMissionGarage");
    ctlArgs[0] = garage;
    ctlPtr = vehicle;
}
void CMatrix::SetRotate(float, float, float) { Log("SetRotate"); }
void CMatrix::UpdateRwMatrix(RwMatrixTag*) const {
    Log("CMatrix::UpdateRwMatrix");
}
void CMessages::AddBigMessageQ(uint16* text, uint32 time,
                               uint16 style) {
    Log("AddBigMessageQ");
    ctlPtr = text;
    ctlArgs[0] = static_cast<int32>(time);
    ctlArgs[1] = style;
}
void CMessages::AddMessageJumpQWithNumber(uint16* text, uint32 time,
                                          uint16 style, int32 a,
                                          int32 b, int32 c, int32 d,
                                          int32 e, int32 f, bool brief) {
    Log("AddMessageJumpQWithNumber");
    ctlPtr = text;
    ctlArgs[0] = static_cast<int32>(time);
    ctlArgs[1] = style; ctlArgs[2] = a; ctlArgs[3] = b;
    ctlArgs[4] = c; ctlArgs[5] = d; ctlArgs[6] = e;
    ctlArgs[7] = f; ctlArgs[8] = brief;
}
void CMessages::AddMessageWithNumber(const char* label, uint16* text,
                                     uint32 time, uint16 style,
                                     int32 a, int32 b, int32 c,
                                     int32 d, int32 e, int32 f,
                                     bool brief) {
    Log("AddMessageWithNumber");
    ctlLastLabel = label;
    ctlPtr = text;
    ctlArgs[0] = static_cast<int32>(time);
    ctlArgs[1] = style; ctlArgs[2] = a; ctlArgs[3] = b;
    ctlArgs[4] = c; ctlArgs[5] = d; ctlArgs[6] = e;
    ctlArgs[7] = f; ctlArgs[8] = brief;
}
CObject* CObject::Create(int32 model, bool a) {
    Log("CObject::Create");
    ctlArgs[0] = model; ctlArgs[1] = a;
    return static_cast<CObject*>(ctlPtr);
}
CPad* CPad::GetPad(int32 pad) {
    Log("GetPad");
    ctlArgs[0] = pad;
    return static_cast<CPad*>(ctlPtr);
}
void CPathFind::SwitchPedRoadsOffInArea(float x1, float x2, float y1,
                                        float y2, float z1, float z2,
                                        bool a, bool b) {
    Log("SwitchPedRoadsOffInArea");
    ctlFloats[0] = x1; ctlFloats[1] = x2; ctlFloats[2] = y1;
    ctlFloats[3] = y2; ctlFloats[4] = z1; ctlFloats[5] = z2;
    ctlArgs[0] = a; ctlArgs[1] = b;
}
CNodeAddress CPathFind::FindNodeClosestToCoors(CVector pos, uint8 type,
                                               float radius, bool a,
                                               bool b, bool c, bool d,
                                               bool e) {
    Log("FindNodeClosestToCoors");
    ctlVec = pos;
    ctlFloats[0] = radius;
    ctlArgs[0] = type; ctlArgs[1] = a; ctlArgs[2] = b;
    ctlArgs[3] = c; ctlArgs[4] = d; ctlArgs[5] = e;
    return CNodeAddress{static_cast<uint32>(ctlInt)};
}
CVector CPathFind::FindNodeCoorsForScript(CNodeAddress node,
                                          bool* found) {
    Log("FindNodeCoorsForScript");
    ctlArgs[6] = static_cast<int32>(node.value);
    *found = ctlBool;
    return ctlNodePos;
}
bool CPed::IsPlayer() const {
    Log("CPed::IsPlayer");
    return ctlBool;
}
void CPed::SetCharCreatedBy(uint8 createdBy) {
    Log("SetCharCreatedBy");
    ctlArgs[9] = createdBy;
    ctlPtr = const_cast<CPed*>(this);
}
CPedGroup* CPedGroups::GetPedsGroup(const CPed*) {
    Log("GetPedsGroup");
    return static_cast<CPedGroup*>(ctlPtr);
}
bool CPhysical::GetHasCollidedWith(CEntity* entity) {
    Log("GetHasCollidedWith");
    ctlPtr = entity;
    return ctlBool;
}
int32 CPickups::GetActualPickupIndex(int32 index) {
    Log("GetActualPickupIndex");
    ctlArgs[10] = index;
    return ctlInt;
}
int32 CPickups::GenerateNewOne(CVector pos, uint32 model, uint8 type,
                               uint32 a, uint32 b, bool c, char* d) {
    Log("GenerateNewOne");
    ctlVec = pos;
    ctlArgs[0] = static_cast<int32>(model);
    ctlArgs[1] = type;
    ctlArgs[2] = static_cast<int32>(a);
    ctlArgs[3] = static_cast<int32>(b);
    ctlArgs[4] = c;
    ctlPtr = d;
    return ctlInt;
}
bool CPickups::IsPickUpPickedUp(int32 pickup) {
    Log("IsPickUpPickedUp");
    ctlArgs[0] = pickup;
    return ctlBool;
}
void CPickups::RemovePickUp(int32 pickup) {
    Log("RemovePickUp");
    ctlArgs[0] = pickup;
}
bool CPlaceable::IsWithinArea(float a, float b, float c, float d)
    const {
    Log("IsWithinArea");
    ctlFloats[0] = a; ctlFloats[1] = b;
    ctlFloats[2] = c; ctlFloats[3] = d;
    return ctlBool;
}
bool CPlayerInfo::IsPlayerInRemoteMode() {
    Log("IsPlayerInRemoteMode");
    return ctlBool;
}
bool CProjectileInfo::IsProjectileInRange(float x1, float x2, float y1,
                                          float y2, float z1, float z2,
                                          bool a) {
    Log("IsProjectileInRange");
    ctlFloats[0] = x1; ctlFloats[1] = x2; ctlFloats[2] = y1;
    ctlFloats[3] = y2; ctlFloats[4] = z1; ctlFloats[5] = z2;
    ctlArgs[0] = a;
    return ctlBool;
}
int32 CRadar::GetActualBlipArrayIndex(int32 index) {
    Log("GetActualBlipArrayIndex");
    ctlArgs[10] = index;
    return ctlInt;
}
int32 CRadar::SetCoordBlip(eBlipType type, CVector pos, uint32 a,
                           eBlipDisplay display, char* name) {
    Log("SetCoordBlip");
    ctlArgs[0] = static_cast<int32>(type);
    ctlArgs[1] = static_cast<int32>(a);
    ctlArgs[2] = static_cast<int32>(display);
    ctlLastLabel = name;
    ctlVec = pos;
    return ctlInt;
}
void CRadar::SetBlipSprite(int32 blip, int32 sprite) {
    Log("SetBlipSprite");
    ctlArgs[3] = blip; ctlArgs[4] = sprite;
}
void CRestart::CancelOverrideRestart() {
    Log("CancelOverrideRestart");
}
void CSimpleTransform::UpdateRwMatrix(RwMatrixTag*) const {
    Log("CSimpleTransform::UpdateRwMatrix");
}
void CStats::IncrementStat(uint16 stat, float value) {
    Log("IncrementStat");
    ctlArgs[13] = stat;
    ctlFloats[13] = value;
}
void CStats::SetStatValue(uint16 stat, float value) {
    Log("SetStatValue");
    ctlArgs[13] = stat;
    ctlFloats[13] = value;
}
float CStats::GetStatValue(uint16 stat) {
    Log("GetStatValue");
    ctlArgs[13] = stat;
    return ctlFloats[14];
}
void CStreaming::RequestModel(int32 model, int32 flags) {
    Log("RequestModel");
    ctlArgs[0] = model; ctlArgs[1] = flags;
}
void CStreaming::RequestVehicleUpgrade(int32 model, int32 flags) {
    Log("RequestVehicleUpgrade");
    ctlArgs[0] = model; ctlArgs[1] = flags;
}
void CStreaming::LoadAllRequestedModels(bool a) {
    Log("LoadAllRequestedModels");
    ctlArgs[2] = a;
}
void CStreaming::SetMissionDoesntRequireModel(int32 model) {
    Log("SetMissionDoesntRequireModel");
    ctlArgs[0] = model;
}
void CStreaming::RequestSpecialChar(int32 slot, const char* name,
                                    int32 flags) {
    Log("RequestSpecialChar");
    ctlArgs[0] = slot; ctlArgs[1] = flags;
    ctlLastLabel = name;
}
bool CStreaming::HasSpecialCharLoaded(int32 slot) {
    Log("HasSpecialCharLoaded");
    ctlArgs[0] = slot;
    return ctlBool;
}
void CStreaming::SetMissionDoesntRequireSpecialChar(int32 slot) {
    Log("SetMissionDoesntRequireSpecialChar");
    ctlArgs[0] = slot;
}
bool SurfaceInfos_c::IsShallowWater(uint32 surface) {
    Log("IsShallowWater");
    ctlArgs[0] = static_cast<int32>(surface);
    return ctlBool;
}
uint16* CText::Get(const char* key) {
    Log("CText::Get");
    ctlLastLabel = key;
    return ctlText;
}
bool CWaterLevel::GetWaterLevel(float x, float y, float z,
                                float* level, bool a, CVector* b) {
    Log("GetWaterLevel");
    ctlFloats[0] = x; ctlFloats[1] = y; ctlFloats[2] = z;
    ctlArgs[0] = a;
    ctlPtr = b;
    *level = ctlFloats[9];
    return ctlBool;
}
bool CWeapon::IsTypeMelee() const {
    Log("IsTypeMelee");
    return ctlBool;
}
void CWorld::Add(CEntity*) { Log("CWorld::Add"); }
float CWorld::FindGroundZForCoord(float x, float y) {
    Log("FindGroundZForCoord");
    ctlFloats[10] = x; ctlFloats[11] = y;
    return ctlGroundZ;
}
float CWorld::FindGroundZFor3DCoord(float, float, float, bool* found,
                                    CEntity**) {
    Log("FindGroundZFor3DCoord");
    *found = ctlBool;
    return ctlGround3Z;
}
float CWorld::FindRoofZFor3DCoord(float, float, float, bool* found) {
    Log("FindRoofZFor3DCoord");
    *found = ctlRoofFound;
    return ctlRoofZ;
}
void CWorld::StopAllLawEnforcersInTheirTracks() {
    Log("StopAllLawEnforcers");
}
int32 CWorld::FindPlayerSlotWithPedPointer(void*) {
    Log("FindPlayerSlotWithPedPointer");
    return ctlInt;
}
bool CTheZones::DoesPointLieWithinZoneWithGivenName(
    const CVector* pos, unsigned long long name, eZoneType type) {
    Log("DoesPointLieWithinZone");
    ctlVec = *pos;
    ctlId = name;
    ctlArgs[0] = static_cast<int32>(type);
    return ctlZone;
}
CPed* FindPlayerPed(int32 player) {
    Log("FindPlayerPed");
    ctlArgs[0] = player;
    return static_cast<CPed*>(ctlPtr);
}
CVector FindPlayerCoors(int32 player) {
    Log("FindPlayerCoors");
    ctlArgs[0] = player;
    return ctlVec;
}
void Menu_ShowNag() { Log("Menu_ShowNag"); }

// CRunningScript stubs (canonical declarations).
void CRunningScript::CollectParameters(int16 count) {
    Log("CollectParameters");
    ctlCollectN = count;
}
void CRunningScript::StoreParameters(int16 count) {
    Log("StoreParameters");
    ctlStoreN = count;
}
void CRunningScript::ReadTextLabelFromScript(char* out, uint8 length) {
    Log("ReadTextLabelFromScript");
    std::strncpy(out, ctlLabel.c_str(), length);
    out[length] = '\0';
}
int32 CRunningScript::CollectNextParameterWithoutIncreasingPC() {
    Log("CollectNextParameter");
    return ctlPeek;
}
void CRunningScript::UpdateCompareFlag(uint8 result) {
    Log("UpdateCompareFlag");
    ctlCompare = result;
}
void CRunningScript::LocateCharCarCommand(int32 commandId) {
    Log("LocateCharCarCommand");
    ctlArgs[0] = commandId;
}
bool CRunningScript::IsPedDead(CPed*) {
    Log("IsPedDead");
    return ctlDead;
}
bool CRunningScript::ThisIsAValidRandomPed(uint32 pedType, int32 a,
                                           int32 b, int32 c) {
    Log("ThisIsAValidRandomPed");
    ctlArgs[0] = static_cast<int32>(pedType);
    ctlArgs[1] = a; ctlArgs[2] = b; ctlArgs[3] = c;
    return ctlValid;
}

// ---- fixtures ----
alignas(16) static uint8 g_pedObjects[0x9C8 * 4];
alignas(16) static uint8 g_vehicleObjects[0xC68 * 4];
alignas(16) static uint8 g_objectObjects[0x220 * 4];
static uint8 g_pedFlags[16], g_vehicleFlags[16], g_objectFlags[16];
alignas(16) static uint8 g_mat[256];
alignas(16) static uint8 g_modelInfo[256];
alignas(16) static uint8 g_colModel[256];
alignas(16) static uint8 g_misc[8192];
static CRunningScript g_script;

static void Reset() {
    log_.clear();
    std::memset(g_params, 0, sizeof(g_params));
    std::memset(g_pedObjects, 0, sizeof(g_pedObjects));
    std::memset(g_vehicleObjects, 0, sizeof(g_vehicleObjects));
    std::memset(g_objectObjects, 0, sizeof(g_objectObjects));
    std::memset(g_pedFlags, 0, sizeof(g_pedFlags));
    std::memset(g_vehicleFlags, 0, sizeof(g_vehicleFlags));
    std::memset(g_objectFlags, 0, sizeof(g_objectFlags));
    std::memset(g_mat, 0, sizeof(g_mat));
    std::memset(g_modelInfo, 0, sizeof(g_modelInfo));
    std::memset(g_colModel, 0, sizeof(g_colModel));
    std::memset(g_misc, 0, sizeof(g_misc));
    std::memset(CWorld::Players, 0, 8192);
    std::memset(CTheScripts::UsedObjectArray, 0, 65536);
    std::memset(CStreaming::ms_aInfoForModel, 0, 131072);
    std::memset(&g_script, 0, sizeof(g_script));
    std::strcpy(g_script.ScriptName, "TESTSCR");
    g_pedPool = {g_pedObjects, g_pedFlags, 4, 0};
    g_vehiclePool = {g_vehicleObjects, g_vehicleFlags, 4, 0};
    g_objectPool = {g_objectObjects, g_objectFlags, 4, 0};
    g_pedFlags[1] = 7;
    g_vehicleFlags[1] = 9;
    g_objectFlags[1] = 11;
    ctlCollectN = ctlStoreN = ctlCompare = -1;
    ctlPeek = 77;
    ctlLabel = "TEST";
    ctlGroundZ = 10.0f;
    ctlBool = false;
    ctlDead = false; ctlValid = false; ctlZone = false;
    ctlRoofFound = false;
    ctlInt = 42;
    ctlPtr = nullptr;
    ctlVec = CVector(1.0f, 2.0f, 3.0f);
    ctlNodePos = ctlVec;
    std::memset(ctlArgs, 0, sizeof(ctlArgs));
    std::memset(ctlFloats, 0, sizeof(ctlFloats));
    CTheScripts::DbgFlag = 0;
    CTheScripts::bAddNextMessageToPreviousBriefs = 0;
    CTheScripts::LastRandomPedId = -999;
    CPopulation::ms_nTotalMissionPeds = 0;
    CTimer::m_snTimeInMilliseconds = 123456;
    g_miMoney = 1212;
    std::srand(12345);
}
static uint8* Ped(int i) { return g_pedObjects + i * 0x9C8; }
static uint8* Veh(int i) { return g_vehicleObjects + i * 0xC68; }
static uint8* Obj(int i) { return g_objectObjects + i * 0x220; }
static int32 PedHandle(int i) { return g_pedFlags[i] | (i << 8); }
static int32 VehHandle(int i) { return g_vehicleFlags[i] | (i << 8); }
static int32 ObjHandle(int i) { return g_objectFlags[i] | (i << 8); }

extern "C" int wave_br_script3free_anchor;
int main() {
    if (wave_br_script3free_anchor != 1) return 99;
    // Dispatch ranges / no-ops / default.
    Reset();
    CHECK(g_script.ProcessCommands500To599(499) == -1);
    CHECK(g_script.ProcessCommands500To599(599) == -1);
    CHECK(g_script.ProcessCommands500To599(504) == -1);
    CHECK(g_script.ProcessCommands500To599(540) == 0);
    CHECK(g_script.ProcessCommands500To599(561) == 0);
    CHECK(g_script.ProcessCommands500To599(592) == 0);
    CHECK(g_script.ProcessCommands600To699(600) == -1);
    CHECK(g_script.ProcessCommands600To699(658) == -1);
    CHECK(g_script.ProcessCommands600To699(698) == -1);
    CHECK(g_script.ProcessCommands600To699(666) == -1);
    CHECK(g_script.ProcessCommands600To699(676) == 0);
    CHECK(g_script.ProcessCommands600To699(677) == 0);
    CHECK(g_script.ProcessCommands700To799(700) == -1);
    CHECK(g_script.ProcessCommands700To799(702) == -1);
    CHECK(g_script.ProcessCommands700To799(799) == -1);
    CHECK(g_script.ProcessCommands700To799(707) == -1);
    CHECK(g_script.ProcessCommands700To799(741) == 0);
    CHECK(g_script.ProcessCommands700To799(755) == 0);
    CHECK(g_script.ProcessCommands700To799(793) == 0);

    // 500/525 matrix z compare (unchecked vehicle).
    Reset();
    g_params[0] = VehHandle(1);
    Field<void*>(Veh(1), 0x18) = g_mat;
    Field<float>(g_mat, 0x28) = 0.3f;
    CHECK(g_script.ProcessCommands500To599(500) == 0);
    CHECK(ctlCollectN == 1 && ctlCompare == 1);
    Field<float>(g_mat, 0x28) = 0.31f;
    g_script.ProcessCommands500To599(500);
    CHECK(ctlCompare == 0);
    g_script.ProcessCommands500To599(525);
    CHECK(ctlCompare == 1);
    Field<float>(g_mat, 0x28) = -0.1f;
    g_script.ProcessCommands500To599(525);
    CHECK(ctlCompare == 0);

    // 501 player ped handle.
    Reset();
    Field<void*>(CWorld::Players, 0) = Ped(1);
    g_params[0] = 0;
    g_script.ProcessCommands500To599(501);
    CHECK(g_params[0] == PedHandle(1) && ctlStoreN == 1);

    // 503 wanted flag set/clear + law stop only on set.
    Reset();
    Field<void*>(CWorld::Players, 0) = Ped(1);
    Field<void*>(Ped(1), 0x540) = g_misc;
    Field<void*>(g_misc, 0) = g_misc + 0x100;
    g_params[0] = 0; g_params[1] = 1;
    g_script.ProcessCommands500To599(503);
    CHECK((g_misc[0x100 + 0x1E] & 1) == 1);
    CHECK(LogHas("StopAllLawEnforcers"));
    log_.clear();
    g_params[1] = 0;
    g_script.ProcessCommands500To599(503);
    CHECK((g_misc[0x100 + 0x1E] & 1) == 0);
    CHECK(!LogHas("StopAllLawEnforcers"));

    // 505 frenzy, DUMMY vs named.
    Reset();
    ctlLabel = "dummy";
    g_params[0] = 3; g_params[1] = 4; g_params[2] = 5;
    g_params[3] = 6; g_params[4] = 7; g_params[5] = 8;
    g_params[6] = 9; g_params[7] = 1;
    g_script.ProcessCommands500To599(505);
    CHECK(ctlCollectN == 8 && ctlPtr == nullptr);
    CHECK(ctlArgs[0] == 3 && ctlArgs[6] == 9 && ctlArgs[7] == 1);
    ctlLabel = "FRENZY";
    g_script.ProcessCommands500To599(505);
    CHECK(ctlPtr == ctlText);

    // 506/507/520/521.
    Reset();
    ctlInt = 0x1234;
    g_script.ProcessCommands500To599(506);
    CHECK(g_params[0] == 0x1234 && ctlStoreN == 1);
    SetParamF(0, 9.0f);
    g_script.ProcessCommands500To599(507);
    CHECK_F(ParamF(0), 3.0f);
    SetParamF(0, 2.0f); SetParamF(1, 4.0f);
    g_script.ProcessCommands500To599(520);
    CHECK(ParamF(0) >= 2.0f && ParamF(0) < 4.0f);
    g_params[0] = 10; g_params[1] = 20;
    g_script.ProcessCommands500To599(521);
    CHECK(g_params[0] >= 10 && g_params[0] < 20);

    // 514 locate family passes command id.
    Reset();
    g_script.ProcessCommands500To599(517);
    CHECK(ctlArgs[0] == 517);

    // 522 checked vehicle (mismatch = no write), 523 vcall,
    // 524 explosion.
    Reset();
    g_params[0] = VehHandle(1) ^ 1; g_params[1] = 55;
    g_script.ProcessCommands500To599(522);
    CHECK(Field<int32>(Veh(1), 0x684) == 0);
    g_params[0] = VehHandle(1);
    g_script.ProcessCommands500To599(522);
    CHECK(Field<int32>(Veh(1), 0x684) == 55);
    static void* vtable[64];
    static int vcallArgs;
    vtable[0x150 / 8] = reinterpret_cast<void*>(
        +[](void*, void* a, int32 b) {
            vcallArgs = (a == nullptr) + b;
        });
    Field<void*>(Veh(1), 0) = vtable;
    g_params[0] = VehHandle(1);
    g_script.ProcessCommands500To599(523);
    CHECK(vcallArgs == 1);
    SetParamF(0, 1.0f); SetParamF(1, 2.0f); SetParamF(2, 3.0f);
    g_params[3] = 9;
    g_script.ProcessCommands500To599(524);
    CHECK(ctlArgs[0] == 9 && ctlArgs[2] == 1);
    CHECK_F(ctlFloats[0], -1.0f);
    CHECK_F(ctlVec.z, 3.0f);

    // 531 pickup with used-object model + ground z.
    Reset();
    Field<int32>(CTheScripts::UsedObjectArray, 2 * 0x1C + 0x18) =
        4242;
    g_params[0] = -2; g_params[1] = 6;
    SetParamF(2, 1.0f); SetParamF(3, 2.0f); SetParamF(4, -200.0f);
    ctlInt = 99;
    g_script.ProcessCommands500To599(531);
    CHECK(ctlCollectN == 5 && ctlArgs[10] == 77);
    CHECK(ctlArgs[0] == 4242 && ctlArgs[1] == 6);
    CHECK_F(ctlVec.z, 10.5f);
    CHECK(g_params[0] == 99 && ctlStoreN == 1);

    // 532/533/534/535/539/545.
    Reset();
    ctlBool = true;
    g_params[0] = 12;
    g_script.ProcessCommands500To599(532);
    CHECK(ctlCompare == 1);
    g_script.ProcessCommands500To599(533);
    CHECK(LogHas("RemovePickUp"));
    g_params[0] = VehHandle(1); g_params[1] = 1;
    g_script.ProcessCommands500To599(534);
    CHECK(ctlPtr == Veh(1) && ctlArgs[8] == 1);
    ctlLabel = "BIG";
    g_params[0] = 5000; g_params[1] = 3;
    g_script.ProcessCommands500To599(535);
    CHECK(ctlArgs[0] == 5000 && ctlArgs[1] == 2);
    ctlInt = 4;
    g_params[0] = VehHandle(1);
    g_script.ProcessCommands500To599(539);
    CHECK(ctlArgs[0] == 4 && ctlPtr == Veh(1));
    ctlPtr = g_misc;
    g_params[0] = 2; g_params[1] = 1;
    g_script.ProcessCommands500To599(545);
    CHECK(g_misc[0x12C] == 1);

    // 547 kill / player health cap / ped health.
    Reset();
    g_params[0] = PedHandle(1); g_params[1] = 0;
    Field<void*>(Ped(1), 0x538) = g_misc;
    g_script.ProcessCommands500To599(547);
    CHECK(LogHas("CTaskComplexDie") && ctlArgs[0] == 15);
    CHECK(LogHas("CEventGroup::Add"));
    ctlBool = true;
    ctlInt = 1;
    Field<uint8>(CWorld::Players + 0x1D8, 0x18B) = 80;
    g_params[1] = 100;
    g_script.ProcessCommands500To599(547);
    CHECK_F(Field<float>(Ped(1), 0x6AC), 80.0f);
    ctlBool = false;
    Field<float>(Ped(1), 0x6B0) = 100.0f;
    g_params[1] = 60;
    g_script.ProcessCommands500To599(547);
    CHECK_F(Field<float>(Ped(1), 0x6AC), 60.0f);
    CHECK_F(Field<float>(Ped(1), 0x6B0), 60.0f);

    // 548/550/551/553/554/565/566/567.
    Reset();
    g_params[0] = VehHandle(1); g_params[1] = 7;
    g_script.ProcessCommands500To599(548);
    CHECK_F(Field<float>(Veh(1), 0x634), 7.0f);
    g_params[0] = VehHandle(1);
    g_script.ProcessCommands500To599(551);
    CHECK(g_params[0] == 7);
    Field<float>(Ped(1), 0x6AC) = 33.9f;
    g_params[0] = PedHandle(1);
    g_script.ProcessCommands500To599(550);
    CHECK(g_params[0] == 33);
    g_params[0] = VehHandle(1); g_params[1] = 3; g_params[2] = 4;
    g_script.ProcessCommands500To599(553);
    CHECK(Veh(1)[0x574] == 3 && Veh(1)[0x575] == 4);
    SetParamF(0, 5.0f); SetParamF(1, 6.0f); SetParamF(2, 7.0f);
    SetParamF(3, 1.0f); SetParamF(4, 2.0f); SetParamF(5, 3.0f);
    g_script.ProcessCommands500To599(554);
    CHECK_F(ctlFloats[0], 1.0f); CHECK_F(ctlFloats[1], 5.0f);
    CHECK_F(ctlFloats[2], 2.0f); CHECK_F(ctlFloats[3], 6.0f);
    CHECK(ctlArgs[0] == 0);
    g_script.ProcessCommands500To599(555);
    CHECK(ctlArgs[0] == 1);
    g_script.ProcessCommands500To599(565);
    CHECK(ctlCollectN == 3);
    g_script.ProcessCommands500To599(566);
    CHECK(ctlCollectN == 2);
    g_params[0] = 1; g_params[1] = 2; g_params[2] = 3;
    g_params[3] = 4;
    g_script.ProcessCommands500To599(567);
    CHECK(ctlArgs[0] == 1 && ctlArgs[3] == 4);

    // 571 collision gates.
    Reset();
    g_params[0] = PedHandle(1); g_params[1] = ObjHandle(1);
    ctlBool = true;
    g_script.ProcessCommands500To599(571);
    CHECK(ctlCompare == 1 && ctlPtr == Obj(1));
    Ped(1)[0x585] = 1;
    Field<void*>(Ped(1), 0x708) = g_misc;
    g_script.ProcessCommands500To599(571);
    CHECK(ctlCompare == 0);

    // 572/573/577/578/580.
    Reset();
    ctlLabel = "AbC";
    g_params[0] = 3;
    g_script.ProcessCommands500To599(572);
    CHECK(g_params[0] == 2 && ctlLastLabel == "abc");
    CHECK(ctlArgs[4] == 2 + 0x122 && ctlArgs[5] == 2);
    ctlBool = true;
    g_params[0] = 3;
    g_script.ProcessCommands500To599(573);
    CHECK(g_params[0] == 2 && ctlCompare == 1);
    g_params[0] = 0;
    g_script.ProcessCommands500To599(577);
    CHECK(ctlCompare == 1);
    ctlPtr = Ped(1);
    g_params[0] = VehHandle(1); g_params[1] = 0xFF;
    Veh(1)[0x61A] = 0xF0;
    g_script.ProcessCommands500To599(578);
    CHECK(Veh(1)[0x61A] == 0xF7);
    CHECK(Field<void*>(Veh(1), 0x650) == Ped(1));
    SetParamF(0, 1.0f); SetParamF(1, 2.0f); SetParamF(2, 3.0f);
    g_script.ProcessCommands500To599(580);
    CHECK_F(CCutsceneMgr::ms_cutsceneOffset.z, 3.0f);

    // 581 anim group search.
    Reset();
    CAnimManager::ms_numAnimAssocDefinitions = 3;
    ctlLabel = "BETA";
    g_params[0] = PedHandle(1);
    g_script.ProcessCommands500To599(581);
    CHECK(Field<int32>(Ped(1), 0x630) == 1);
    ctlLabel = "nope";
    g_params[0] = PedHandle(1);
    g_script.ProcessCommands500To599(581);
    CHECK(Field<int32>(Ped(1), 0x630) == 3);

    // 583/584/585.
    Reset();
    g_params[0] = 100;
    g_script.ProcessCommands500To599(583);
    CHECK(LogHas("RequestModel") && ctlArgs[4] == 100);
    CStreaming::ms_aInfoForModel[100 * 0x14 + 0x10] = 1;
    g_params[0] = 100;
    g_script.ProcessCommands500To599(584);
    CHECK(ctlCompare == 1);
    ctlBool = true;
    g_params[0] = 100;
    g_script.ProcessCommands500To599(585);
    CHECK(LogHas("SetMissionDoesntRequireModel"));

    // 591 corona argument order.
    Reset();
    SetParamF(0, 10.0f); SetParamF(1, 20.0f); SetParamF(2, 30.0f);
    SetParamF(3, 2.5f);
    g_params[4] = 11; g_params[5] = 12; g_params[6] = 13;
    g_params[7] = 14; g_params[8] = 15;
    g_script.ProcessCommands500To599(591);
    CHECK(ctlCollectN == 9);
    CHECK(ctlArgs[0] == 13 && ctlArgs[1] == 14 && ctlArgs[2] == 15);
    CHECK(ctlArgs[3] == 255 && ctlArgs[4] == 11 && ctlArgs[5] == 12);
    CHECK(ctlArgs[6] == 1 && ctlArgs[7] == 0 && ctlArgs[8] == 0);
    CHECK_F(ctlFloats[0], 2.5f); CHECK_F(ctlFloats[1], 450.0f);
    CHECK_F(ctlFloats[3], 1.5f); CHECK_F(ctlFloats[4], 15.0f);
    CHECK_F(ctlVec.z, 30.0f);

    // 595/596/598.
    Reset();
    g_script.ProcessCommands500To599(595);
    CHECK(LogHas("StoreClock"));
    g_script.ProcessCommands500To599(596);
    CHECK(LogHas("RestoreClock"));
    g_params[0] = 0;
    g_script.ProcessCommands500To599(598);
    CHECK(ctlCompare == 1);
    CWorld::Players[0x118] = 1;
    g_script.ProcessCommands500To599(598);
    CHECK(ctlCompare == 0);

    // 659/660/661/662/663/664/697.
    Reset();
    g_params[0] = 123;
    g_script.ProcessCommands600To699(659);
    CHECK(g_params[0] == 0 && ctlStoreN == 1);
    g_params[0] = VehHandle(1); g_params[1] = 0;
    Veh(1)[0xA84] = 0xFF;
    g_script.ProcessCommands600To699(660);
    CHECK(Veh(1)[0xA84] == 0xFF);
    g_params[1] = 1;
    g_script.ProcessCommands600To699(660);
    CHECK(Veh(1)[0xA84] == 0xFD);
    ctlBool = true;
    g_params[0] = 3;
    g_script.ProcessCommands600To699(661);
    CHECK(g_params[0] == 2 && ctlArgs[4] == 2 + 0x122);
    CHECK(LogHas("SetMissionDoesntRequireSpecialChar"));
    g_params[0] = 44;
    g_script.ProcessCommands600To699(662);
    CHECK(ctlArgs[0] == 44);
    ctlInt = -5;
    g_params[0] = 1; g_params[1] = 2;
    g_script.ProcessCommands600To699(663);
    CHECK(ctlArgs[0] == 2 && ctlArgs[1] == 1);
    CHECK(g_params[0] == -5);
    ctlInt = 6;
    g_script.ProcessCommands600To699(664);
    CHECK(LogHas("ActivateGarage") && ctlArgs[0] == 6);
    g_script.ProcessCommands600To699(697);
    CHECK(LogHas("DeActivateGarage"));

    // 667 create object (no matrix path + mission cleanup).
    Reset();
    CModelInfo::ms_modelInfoPtrs[100] = g_modelInfo;
    static void* infoVtable[16];
    infoVtable[0x20 / 8] = reinterpret_cast<void*>(
        +[](void*) { return 1; });
    Field<void*>(g_modelInfo, 0) = infoVtable;
    ctlPtr = Obj(1);
    g_script.IsThisAMissionScript = 1;
    g_params[0] = 100;
    SetParamF(1, 1.0f); SetParamF(2, 2.0f); SetParamF(3, -200.0f);
    g_script.ProcessCommands600To699(667);
    CHECK(g_modelInfo[0x26] == 0xFF);
    CHECK(Obj(1)[0x1A0] == 6);
    CHECK_F(Field<float>(Obj(1), 0x10), 10.0f);
    CHECK(LogHas("SetupBigBuilding"));
    CHECK(LogHas("ClearSpaceForMissionEntity"));
    CHECK(g_params[0] == ObjHandle(1) && ctlStoreN == 1);
    CHECK(ctlArgs[2] == ObjHandle(1) && ctlArgs[3] == 3);

    // 672/675/679/680/681/683.
    Reset();
    ctlBool = true;
    g_params[0] = PedHandle(1);
    g_script.ProcessCommands600To699(672);
    CHECK(ctlCompare == 1);
    g_params[0] = 1;
    g_script.ProcessCommands600To699(675);
    CHECK(LogHas("SetWideScreenOn"));
    g_params[0] = 0;
    g_script.ProcessCommands600To699(675);
    CHECK(LogHas("SetWideScreenOff"));
    ctlInt = 55;
    SetParamF(0, 1.0f); SetParamF(1, 2.0f); SetParamF(2, 3.0f);
    g_params[3] = 8;
    g_script.ProcessCommands600To699(679);
    CHECK(ctlArgs[0] == 5 && ctlArgs[1] == 2 && ctlArgs[2] == 3);
    CHECK(ctlLastLabel == "TESTSCR");
    CHECK(ctlArgs[3] == 55 && ctlArgs[4] == 8);
    CHECK(g_params[0] == 55);
    g_script.ProcessCommands600To699(680);
    CHECK(ctlArgs[0] == 4 && ctlArgs[1] == 5);
    g_params[0] = PedHandle(1); g_params[1] = 1;
    g_script.ProcessCommands600To699(681);
    CHECK((Field<uint32>(Ped(1), 0x64) & 0x400000u) != 0);
    g_params[0] = VehHandle(1);
    g_params[1] = 1; g_params[2] = 0; g_params[3] = 1;
    g_params[4] = 0; g_params[5] = 1;
    Field<uint32>(Veh(1), 0x64) = 0xFFFFFFFFu;
    g_script.ProcessCommands600To699(684);
    CHECK(Field<uint32>(Veh(1), 0x64) ==
          (0xFFFFFFFFu & ~0x80000u & ~0x100000u));

    // 703 shallow water gates.
    Reset();
    g_params[0] = VehHandle(1) ^ 1;
    g_script.ProcessCommands700To799(703);
    CHECK(ctlCompare == 0);
    g_params[0] = VehHandle(1);
    Veh(1)[0x65] = 1;
    g_script.ProcessCommands700To799(703);
    CHECK(ctlCompare == 1);
    Veh(1)[0x65] = 0;
    Field<uint16>(Veh(1), 0x32) = 539;
    Field<float>(Veh(1), 0x9F0) = 0.5f;
    Veh(1)[0x963] = 21;
    ctlBool = true;
    g_script.ProcessCommands700To799(703);
    CHECK(ctlCompare == 1 && ctlArgs[0] == 21);
    Field<float>(Veh(1), 0x9F0) = 1.0f;
    g_script.ProcessCommands700To799(703);
    CHECK(ctlCompare == 0);

    // 704/705 node coordinates.
    Reset();
    SetParamF(0, 1.0f); SetParamF(1, 2.0f); SetParamF(2, 3.0f);
    ctlInt = static_cast<int32>((2u << 16) | 1u);
    static uint8 nodes[0x28 * 4];
    std::memset(nodes, 0, sizeof(nodes));
    Field<int16>(nodes + 2 * 0x28, 0x10) = 16;
    Field<int16>(nodes + 2 * 0x28, 0x12) = -8;
    Field<int16>(nodes + 2 * 0x28, 0x14) = 40;
    Field<void*>(g_thePaths, 0x1008 + 8) = nodes;
    g_script.ProcessCommands700To799(704);
    CHECK(ctlArgs[0] == 1 && ctlArgs[1] == 1 && ctlArgs[2] == 0);
    CHECK_F(ParamF(0), 2.0f); CHECK_F(ParamF(1), -1.0f);
    CHECK_F(ParamF(2), 5.0f);
    CHECK(ctlStoreN == 3 && ctlCompare == 1);
    ctlInt = 0xFFFF;
    g_script.ProcessCommands700To799(704);
    CHECK_F(ParamF(0), 0.0f);
    CHECK(ctlCompare == 0);
    ctlBool = true;
    ctlInt = 5;
    ctlNodePos = CVector(7.0f, 8.0f, 9.0f);
    SetParamF(0, 1.0f); SetParamF(1, 2.0f); SetParamF(2, 3.0f);
    g_script.ProcessCommands700To799(705);
    CHECK(ctlArgs[0] == 0 && ctlArgs[2] == 1);
    CHECK_F(ParamF(0), 7.0f); CHECK_F(ParamF(2), 3.0f);
    CHECK(ctlCompare == 1);

    // 706 goto + autopilot/flags/counter/timer.
    Reset();
    ctlBool = true;
    ctlFloats[8] = 1.5f;
    g_params[0] = VehHandle(1);
    SetParamF(1, 1.0f); SetParamF(2, 2.0f); SetParamF(3, 3.0f);
    Veh(1)[0x4EA] = 0;
    Veh(1)[0x5A] = 0xFF;
    Field<uint64>(Veh(1), 0x568) = 0x20000000010ull;
    Veh(1)[0x500] = 5;
    g_script.ProcessCommands700To799(706);
    CHECK_F(ctlVec.z, 4.5f);
    CHECK(Veh(1)[0x4EA] == 13);
    CHECK(Veh(1)[0x5A] == 0x1F);
    CHECK(Field<uint64>(Veh(1), 0x568) == 0x20000000000ull);
    CHECK(Veh(1)[0x500] == 6);
    CHECK(Field<uint32>(Veh(1), 0x4DC) == 123456);

    // 714 sphere visible, 718/719/720/721.
    Reset();
    CModelInfo::ms_modelInfoPtrs[10] = g_modelInfo;
    Field<void*>(g_modelInfo, 0x30) = g_colModel;
    Field<float>(g_colModel, 0x24) = 4.5f;
    Field<int16>(Veh(1), 0x32) = 10;
    ctlBool = true;
    g_params[0] = VehHandle(1);
    g_script.ProcessCommands700To799(714);
    CHECK(ctlCompare == 1);
    CHECK_F(ctlFloats[7], 4.5f);
    SetParamF(0, 1.0f); SetParamF(1, 2.0f); SetParamF(2, 3.0f);
    g_script.ProcessCommands700To799(718);
    CHECK_F(ParamF(0), 7.0f);
    ctlInt = 31;
    SetParamF(0, 1.0f); SetParamF(1, 2.0f); SetParamF(2, -200.0f);
    g_params[3] = -2; g_params[4] = 9;
    g_script.ProcessCommands700To799(719);
    CHECK_F(ctlVec.z, 10.0f);
    CHECK_F(ctlFloats[0], 0.8f);
    CHECK(ctlArgs[0] == 1 && ctlArgs[1] == -2 && ctlArgs[2] == 9);
    CHECK(g_params[0] == 31);
    ctlInt = 20;
    ctlBool = true;
    g_params[0] = 5;
    g_script.ProcessCommands700To799(720);
    CHECK(ctlCompare == 1 && ctlArgs[0] == 20);
    ctlInt = 100;
    g_script.ProcessCommands700To799(720);
    CHECK(ctlCompare == 0);
    ctlInt = 20;
    g_script.ProcessCommands700To799(721);
    CHECK(LogHas("RemoveScriptFire"));

    // 723 water goto / 724 stop.
    Reset();
    ctlFloats[9] = 6.5f;
    g_params[0] = VehHandle(1);
    SetParamF(1, 1.0f); SetParamF(2, 2.0f); SetParamF(3, -200.0f);
    Veh(1)[0x500] = 0;
    g_script.ProcessCommands700To799(723);
    CHECK_F(Field<float>(Veh(1), 0x524), 6.5f);
    CHECK(Veh(1)[0x4EA] == 14);
    CHECK_F(Field<float>(Veh(1), 0x51C), 1.0f);
    CHECK(Veh(1)[0x500] == 1);
    g_params[0] = VehHandle(1);
    Field<uint64>(Veh(1), 0x568) = 0x10;
    g_script.ProcessCommands700To799(724);
    CHECK(Veh(1)[0x4EA] == 0);
    CHECK(Field<uint64>(Veh(1), 0x568) == 0);
    CHECK(Veh(1)[0x500] == 0);

    // 726 ped in area + highlight + debug square.
    Reset();
    Ped(1)[0x586] = 1;
    ctlBool = true;
    CTheScripts::DbgFlag = 1;
    g_params[0] = PedHandle(1);
    SetParamF(1, 1.0f); SetParamF(2, 2.0f);
    SetParamF(3, 3.0f); SetParamF(4, 4.0f);
    g_params[5] = 1;
    g_script.ProcessCommands700To799(726);
    CHECK(ctlCompare == 1);
    CHECK(LogHas("HighlightImportantArea"));
    CHECK(LogHas("DrawDebugSquare"));
    CHECK_F(ctlFloats[5], -100.0f);

    // 728 weapon type / melee.
    Reset();
    Ped(1)[0x8DC] = 1;
    Field<int32>(Ped(1), 0x730 + 0x20) = 38;
    ctlBool = true;
    g_params[0] = PedHandle(1); g_params[1] = 38;
    g_script.ProcessCommands700To799(728);
    CHECK(ctlCompare == 1);
    ctlBool = false;
    g_params[1] = 37;
    g_script.ProcessCommands700To799(728);
    CHECK(ctlCompare == 0);

    // 731/736/737/738/739.
    Reset();
    g_params[0] = VehHandle(1);
    SetParamF(1, 12.9f);
    g_script.ProcessCommands700To799(731);
    CHECK(Veh(1)[0x500] == 12);
    Ped(1)[0x586] = 1;
    g_params[0] = PedHandle(1);
    g_script.ProcessCommands700To799(736);
    CHECK(ctlCompare == 1);
    ctlInt = 88;
    SetParamF(0, 1.0f); SetParamF(1, 2.0f); SetParamF(2, 3.0f);
    g_params[3] = 500; g_params[4] = 0;
    g_script.ProcessCommands700To799(737);
    CHECK(ctlArgs[0] == 1212 && ctlArgs[1] == 8);
    CHECK(ctlArgs[2] == 500);
    CHECK(g_params[0] == 88);
    g_params[0] = PedHandle(1); g_params[1] = 9;
    g_script.ProcessCommands700To799(738);
    CHECK(Ped(1)[0x8DE] == 9);
    Field<CVector>(Veh(1), 0x68) = CVector(3.0f, 4.0f, 0.0f);
    g_params[0] = VehHandle(1);
    g_script.ProcessCommands700To799(739);
    CHECK_F(ParamF(0), 250.0f);

    // 733 random ped in zone: pool walked back to front, so
    // ped 2 wins over ped 1.
    Reset();
    ctlLabel = "ZONE";
    ctlVec = CVector(0.0f, 0.0f, 10.0f);
    ctlValid = true;
    ctlZone = true;
    g_pedFlags[2] = 3;
    for (int i = 1; i <= 2; i++) {
        Ped(i)[0x548] = 1;
        Field<void*>(Ped(i), 0x18) = nullptr;
        Field<CVector>(Ped(i), 0x08) = CVector(1.0f, 2.0f, 11.0f);
        Field<uint32>(Ped(i), 0x720) = 5;
    }
    g_script.IsThisAMissionScript = 1;
    g_params[0] = 1; g_params[1] = 2; g_params[2] = 3;
    g_script.ProcessCommands700To799(733);
    CHECK(g_params[0] == PedHandle(2) && ctlStoreN == 1);
    CHECK(CTheScripts::LastRandomPedId == PedHandle(2));
    CHECK(CPopulation::ms_nTotalMissionPeds == 1);
    CHECK(ctlArgs[9] == 2);
    // No candidate in zone -> -1.
    ctlZone = false;
    g_script.ProcessCommands700To799(733);
    CHECK(g_params[0] == -1);

    // 740-750 cutscene/camera/collect/player/projectile.
    Reset();
    ctlLabel = "CUT";
    g_script.ProcessCommands700To799(740);
    CHECK(ctlLastLabel == "CUT");
    g_script.ProcessCommands700To799(743);
    CHECK(LogHas("StartCutscene"));
    ctlInt = 777;
    g_script.ProcessCommands700To799(744);
    CHECK(g_params[0] == 777);
    ctlBool = true;
    g_script.ProcessCommands700To799(745);
    CHECK(ctlCompare == 1);
    g_script.ProcessCommands700To799(746);
    CHECK(LogHas("DeleteCutsceneData"));
    g_script.ProcessCommands700To799(747);
    CHECK(LogHas("RestoreWithJumpCut"));
    g_script.ProcessCommands700To799(748);
    CHECK(ctlCollectN == 3);
    CWorld::PlayerInFocus = 1;
    g_params[0] = 1234;
    g_script.ProcessCommands700To799(749);
    CHECK(Field<int32>(CWorld::Players + 0x1D8, 0xFC) == 1234);
    CTheScripts::DbgFlag = 1;
    SetParamF(0, 5.0f); SetParamF(1, 6.0f); SetParamF(2, 7.0f);
    SetParamF(3, 1.0f); SetParamF(4, 2.0f); SetParamF(5, 3.0f);
    g_script.ProcessCommands700To799(750);
    CHECK(ctlCompare == 1);
    // DrawDebugCube(x1,y1,z1,x2,y2,z2) overwrites the
    // IsProjectileInRange capture with the same bounds.
    CHECK_F(ctlFloats[1], 1.0f); CHECK_F(ctlFloats[4], 5.0f);
    CHECK(LogHas("DrawDebugCube"));

    // 754/758/759/760/761/762.
    Reset();
    Field<int16>(Ped(1), 0x32) = 42;
    g_params[0] = PedHandle(1); g_params[1] = 42;
    g_script.ProcessCommands700To799(754);
    CHECK(ctlCompare == 1);
    SetParamF(0, 90.0f);
    g_script.ProcessCommands700To799(758);
    CHECK_F(ParamF(0), 1.0f);
    SetParamF(0, 0.0f);
    g_script.ProcessCommands700To799(759);
    CHECK_F(ParamF(0), 1.0f);
    Field<void*>(Veh(1), 0x18) = g_mat;
    Field<float>(g_mat, 0x10) = 3.0f;
    Field<float>(g_mat, 0x14) = 4.0f;
    g_params[0] = VehHandle(1);
    g_script.ProcessCommands700To799(760);
    CHECK_F(ParamF(0), 0.6f);
    g_params[0] = VehHandle(1);
    g_script.ProcessCommands700To799(761);
    CHECK_F(ParamF(0), 0.8f);
    ctlInt = 5;
    ctlLabel = "GAR";
    g_params[0] = 9;
    g_script.ProcessCommands700To799(762);
    CHECK(ctlArgs[0] == 5 && ctlArgs[1] == 9 && ctlArgs[2] == 0);

    // 765/767/770/771/776 messages + brief flag set.
    Reset();
    ctlLabel = "MSG";
    g_params[0] = 1; g_params[1] = 2; g_params[2] = 3000;
    g_params[3] = 4;
    g_script.ProcessCommands700To799(765);
    CHECK(LogHas("AddMessageJumpQWithNumber"));
    CHECK(ctlArgs[0] == 3000 && ctlArgs[1] == 4);
    CHECK(ctlArgs[2] == 1 && ctlArgs[3] == 2);
    CHECK(ctlArgs[4] == -1 && ctlArgs[8] == 0);
    CHECK(CTheScripts::bAddNextMessageToPreviousBriefs == 1);
    Reset();
    ctlLabel = "MSG";
    g_params[0] = 1; g_params[1] = 2; g_params[2] = 3;
    g_params[3] = 3000; g_params[4] = 5;
    g_script.ProcessCommands700To799(767);
    CHECK(LogHas("AddMessageWithNumber"));
    CHECK(ctlArgs[0] == 3000 && ctlArgs[1] == 5);
    CHECK(ctlArgs[2] == 1 && ctlArgs[4] == 3);
    CHECK(ctlArgs[5] == -1);
    Reset();
    ctlLabel = "MSG";
    for (int i = 0; i < 6; i++) g_params[i] = i + 1;
    g_params[4] = 3000;
    g_script.ProcessCommands700To799(770);
    CHECK(ctlArgs[0] == 3000 && ctlArgs[5] == 4);
    CHECK(ctlArgs[6] == -1);
    Reset();
    ctlLabel = "MSG";
    for (int i = 0; i < 6; i++) g_params[i] = i + 1;
    g_params[4] = 3000;
    g_script.ProcessCommands700To799(771);
    CHECK(LogHas("AddMessageJumpQWithNumber"));
    CHECK(ctlArgs[0] == 3000 && ctlArgs[5] == 4);
    CHECK(ctlArgs[6] == -1);
    Reset();
    ctlLabel = "MSG";
    for (int i = 0; i < 8; i++) g_params[i] = i + 1;
    g_params[6] = 3000;
    g_script.ProcessCommands700To799(776);
    CHECK(ctlArgs[0] == 3000 && ctlArgs[7] == 6);

    // 780/781/791/792/794/797/798.
    Reset();
    g_params[0] = 5;
    g_script.ProcessCommands700To799(780);
    CHECK(ctlArgs[13] == 0);
    CHECK_F(ctlFloats[13], 5.0f);
    g_script.ProcessCommands700To799(781);
    CHECK(ctlArgs[13] == 1);
    g_script.ProcessCommands700To799(791);
    CHECK(ctlArgs[13] == 0x92);
    ctlLabel = "SWEET_1";
    ctlFloats[14] = 2.5f;
    g_script.ProcessCommands700To799(792);
    CHECK(std::strncmp(CStats::LastMissionPassedName, "SWEET_1",
                       8) == 0);
    CHECK(LogHas("Menu_ShowNag"));
    CHECK(CTheScripts::LastMissionPassedTime == 123456);
    ctlLabel = "BCESAR4";
    ctlPtr = Veh(1);
    g_script.ProcessCommands700To799(792);
    CHECK(LogHas("CreateCarForScript"));
    CHECK(ctlArgs[9] == 0x1DD);
    CHECK_F(ctlVec.x, -538.0f);
    CHECK(Field<int32>(Veh(1), 0x574) == 0);
    g_script.ProcessCommands700To799(794);
    CHECK(LogHas("RemoveAllScriptFires"));
    Ped(1)[0x93C] = 30;
    g_params[0] = PedHandle(1); g_params[1] = 30;
    g_script.ProcessCommands700To799(797);
    CHECK(ctlCompare == 1);
    ctlBool = true;
    g_params[1] = 56;
    g_script.ProcessCommands700To799(797);
    CHECK(LogHas("CheckDamagedWeaponType"));
    CHECK(ctlCompare == 1 && ctlArgs[0] == 30 && ctlArgs[1] == 56);
    Veh(1)[0x694] = 31;
    g_params[0] = VehHandle(1); g_params[1] = 31;
    g_script.ProcessCommands700To799(798);
    CHECK(ctlCompare == 1);
    g_params[0] = VehHandle(1) ^ 1;
    g_script.ProcessCommands700To799(798);
    CHECK(ctlCompare == 0);

    if (failures == 0)
        std::printf("test_script3_free: all checks passed\n");
    return failures != 0;
}
