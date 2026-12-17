// Host tests for Script0Free (Control/script.cpp, 3 opcode
// handlers 0/100/200; reversed, NOT device-verified). Stub
// practice follows tests/test_script2_free.cpp: data symbols
// defined here strong with their original mangled names,
// typed weak stubs for external/reversed-elsewhere symbols
// driven by controllable state, real libc (rand/strcmp).
// No libc/libm/std::/vtable/typeinfo stubs; vtable slots are
// filled with plain functions and vptr is never asserted.

#undef NDEBUG
#include "../source/game/Core/Script0Free.h"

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
static int32 ctlCollectN, ctlStoreN, ctlCompare;
static std::string ctlLabel = "TEST";
static float ctlGroundZ = 10.0f;
static float ctlDist = 0.5f;
static bool ctlBool;
static int32 ctlInt;
static void* ctlPtr;
static uint16 ctlText[8] = {65, 0, 0, 0, 0, 0, 0, 0};
static int32 ctlArgs[24];
static float ctlFloats[24];
static unsigned long long ctlId;
static int32 g_vars[8];
static int g_varIndex;

template <typename T>
static T& Field(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}
static float VarF(int i) {
    float f;
    std::memcpy(&f, &g_vars[i], 4);
    return f;
}
static void SetVarF(int i, float f) {
    std::memcpy(&g_vars[i], &f, 4);
}

// ---- external class declarations (same minimal set as the
// .cpp; coordinator dedupe) ----
class CEntity;
class CObject;
class CPed;
class CVehicle;
enum eCopType : int32;
enum ePedType : int32;
enum eSaveTypes : int32;
enum eWeaponType : int32;

class CCarCtrl {
public:
    static CVehicle* CreateCarForScript(int32 model, CVector pos,
                                        uint8 mission);
    static bool JoinCarWithRoadSystemGotoCoors(CVehicle* vehicle,
                                               const CVector& pos,
                                               bool a, bool b);
    static void JoinCarWithRoadSystem(CVehicle* vehicle);
    static void SetCoordsOfScriptCar(CVehicle* vehicle, float x,
                                     float y, float z, uint8 a,
                                     uint8 b);
    static void RemoveFromInterestingVehicleList(CVehicle* vehicle);
};
class CCamera {
public:
    bool IsSphereVisible(const CVector& pos, float radius);
};
class CClock {
public:
    static uint8 ms_nGameClockHours;
    static uint8 ms_nGameClockMinutes;
    static void SetGameClock(uint8 hours, uint8 minutes,
                             uint8 seconds);
    static int32 GetGameClockMinutesUntil(uint8 hours,
                                          uint8 minutes);
};
class CEntity {
public:
    void UpdateRwFrame();
    void SetupBigBuilding();
    float GetDistanceFromCentreOfMassToBaseOfModel();
};
struct RwMatrixTag;
class CMatrix {
public:
    void SetRotate(float x, float y, float z);
    void UpdateRwMatrix(RwMatrixTag* rwMatrix) const;
};
class CMessages {
public:
    static void AddBigMessage(uint16* text, uint32 time,
                              uint16 style);
    static void AddMessage(const char* label, uint16* text,
                           uint32 time, uint16 style, bool brief);
    static void AddMessageJumpQ(const char* label, uint16* text,
                                uint32 time, uint16 style,
                                bool brief);
    static void ClearMessages(uint8 a);
};
class CMissionCleanup {
public:
    void Process();
};
class CModelInfo {
public:
    static void* ms_modelInfoPtrs[];
};
class MobileSettings {
public:
    static char settings[];
};
class CObject {
public:
    static CObject* Create(int32 model, bool a);
};
class CPad {
public:
    static CPad* GetPad(int32 pad);
    bool GetHorn(bool a);
};
class CPed {
public:
    static void* operator new(std::size_t size);
    static void* operator new(std::size_t, void* p) { return p; }
    void SetCharCreatedBy(uint8 createdBy);
    void GrantAmmo(eWeaponType weapon, uint32 ammo);
};
class CCopPed : public CPed {
public:
    explicit CCopPed(eCopType type);
};
class CEmergencyPed : public CPed {
public:
    CEmergencyPed(uint32 type, uint32 model);
};
class CCivilianPed : public CPed {
public:
    CCivilianPed(ePedType type, uint32 model);
};
class CPhysical {
public:
    void AddToMovingList();
};
class CPlaceable {
public:
    bool IsWithinArea(float x1, float y1, float x2, float y2) const;
    bool IsWithinArea(float x1, float y1, float z1, float x2,
                      float y2, float z2) const;
};
class CPlayerPed : public CPed {
public:
    static void SetupPlayerPed(int32 player);
    static void DeactivatePlayerPed(int32 player);
    static void ReactivatePlayerPed(int32 player);
    void SetWantedLevel(int32 level);
    void SetWantedLevelNoDrop(int32 level);
};
class CPopulation {
public:
    static int32 ms_nTotalMissionPeds;
};
class CSimpleTransform {
public:
    void UpdateRwMatrix(RwMatrixTag* rwMatrix) const;
};
class CStreaming {
public:
    static char ms_aInfoForModel[];
    static void RequestModel(int32 model, int32 flags);
    static void RequestSpecialModel(int32 slot, const char* name,
                                    int32 flags);
    static void LoadAllRequestedModels(bool a);
};
class CTask {
public:
    static void* operator new(std::size_t size);
    static void* operator new(std::size_t, void* p) { return p; }
};
class CTaskManager {
public:
    void SetTask(CTask* task, int32 slot, bool a);
};
class CTaskSimplePlayerOnFoot : public CTask {
public:
    CTaskSimplePlayerOnFoot();
};
class CTaskSimpleStandStill : public CTask {
public:
    CTaskSimpleStandStill(int32 time, bool a, bool b, float c);
};
class CTaskUtilityLineUpPedWithCar;
class CTaskSimpleCarSetPedInAsDriver {
public:
    CTaskSimpleCarSetPedInAsDriver(
        CVehicle* vehicle, CTaskUtilityLineUpPedWithCar* lineUp);
    ~CTaskSimpleCarSetPedInAsDriver();
    bool ProcessPed(CPed* ped);

private:
    char _raw[0x40];
};
class CText {
public:
    uint16* Get(const char* key);
};
class CTheScripts {
public:
    static CRunningScript* pActiveScripts;
    static CRunningScript* pIdleScripts;
    static uint8* ScriptSpace;
    static char UsedObjectArray[];
    static uint8 bAlreadyRunningAMissionScript;
    static uint8 bAddNextMessageToPreviousBriefs;
    static int32 StoreVehicleIndex;
    static uint8 StoreVehicleWasRandom;
    static void ClearSpaceForMissionEntity(const CVector& pos,
                                           CEntity* entity);
    static void RemoveThisPed(CPed* ped);
    static void HighlightImportantArea(unsigned long long key,
                                       float x1, float y1, float x2,
                                       float y2, float z);
};
class CTimer {
public:
    static uint32 m_snTimeInMilliseconds;
    static float ms_fTimeStep;
};
class CVehicle {
public:
    void SetVehicleCreatedBy(int32 createdBy, bool a);
};
class CWorld {
public:
    static char Players[];
    static uint8 PlayerInFocus;
    static void Add(CEntity* entity);
    static void Remove(CEntity* entity);
    static void RemoveReferencesToDeletedObject(CEntity* entity);
    static float FindGroundZForCoord(float x, float y);
};
void CamShakeNoPos(CCamera* camera, float strength);
void SaveGameForPause(eSaveTypes type, char* name);
class CWanted;
CWanted* FindPlayerWanted(int32 player);

// ---- data storage (strong, original mangled names) ----
int32 g_params[64] asm("ScriptParams");
alignas(16) char g_theText[256] asm("TheText");
alignas(16) char g_theCamera[256] asm("TheCamera");
int32 g_allowMissionReplay asm("AllowMissionReplay");
int32 g_missionReplaySetting asm("missionReplaySetting");
uint8 g_doMissionCleanup asm("DoMissionCleanup");
int32 g_isOddJob asm("IsOddJob");
int32 g_saveGameStateType asm("SaveGameStateType");
alignas(16) char g_missionCleanUp[0x260]
    asm("_ZN11CTheScripts14MissionCleanUpE");

uint8 CClock::ms_nGameClockHours;
uint8 CClock::ms_nGameClockMinutes;
void* CModelInfo::ms_modelInfoPtrs[4096];
char MobileSettings::settings[0x800];
int32 CPopulation::ms_nTotalMissionPeds;
char CStreaming::ms_aInfoForModel[0x14 * 512];
CRunningScript* CTheScripts::pActiveScripts;
CRunningScript* CTheScripts::pIdleScripts;
uint8* CTheScripts::ScriptSpace;
char CTheScripts::UsedObjectArray[0x1C * 64];
uint8 CTheScripts::bAlreadyRunningAMissionScript;
uint8 CTheScripts::bAddNextMessageToPreviousBriefs;
int32 CTheScripts::StoreVehicleIndex;
uint8 CTheScripts::StoreVehicleWasRandom;
uint32 CTimer::m_snTimeInMilliseconds;
float CTimer::ms_fTimeStep;
char CWorld::Players[0x1D8 * 4];
uint8 CWorld::PlayerInFocus;

struct PoolView {
    uint8* objects;
    uint8* flags;
    int32 size;
    int32 _pad14;
};
alignas(16) static uint8 g_pedObjects[0x9C8 * 4];
alignas(16) static uint8 g_vehicleObjects[0xC68 * 4];
alignas(16) static uint8 g_objectObjects[0x220 * 4];
static uint8 g_pedFlags[4], g_vehicleFlags[4], g_objectFlags[4];
static PoolView g_pedPool, g_vehiclePool, g_objectPool;
PoolView* g_pedPoolPtr asm("_ZN6CPools11ms_pPedPoolE") = &g_pedPool;
PoolView* g_vehiclePoolPtr asm("_ZN6CPools15ms_pVehiclePoolE") =
    &g_vehiclePool;
PoolView* g_objectPoolPtr asm("_ZN6CPools14ms_pObjectPoolE") =
    &g_objectPool;

alignas(16) static uint8 g_mat[256];
alignas(16) static uint8 g_misc[8192];
alignas(16) static uint8 g_pad[512];
alignas(16) static uint8 g_wanted[256];
static uint8 g_scriptSpace[4096];
static CRunningScript g_script;
static CRunningScript g_idle[3];
static int g_pedAlloc, g_taskAlloc;
alignas(16) static uint8 g_taskMem[0x100 * 4];

static uint8* Ped(int i) { return g_pedObjects + i * 0x9C8; }
static uint8* Veh(int i) { return g_vehicleObjects + i * 0xC68; }
static uint8* Obj(int i) { return g_objectObjects + i * 0x220; }
static int32 PedHandle(int i) { return g_pedFlags[i] | (i << 8); }
static int32 VehHandle(int i) {
    return g_vehicleFlags[i] | (i << 8);
}
static int32 ObjHandle(int i) {
    return g_objectFlags[i] | (i << 8);
}
static float ParamF(int i) {
    float f;
    std::memcpy(&f, &g_params[i], 4);
    return f;
}
static void SetParamF(int i, float f) {
    std::memcpy(&g_params[i], &f, 4);
}
static void* CleanupEntry(int i) {
    return g_missionCleanUp + i * 8;
}

// ---- weak typed stubs ----
#define WEAK __attribute__((weak))

WEAK void CamShakeNoPos(CCamera*, float strength) {
    Log("CamShakeNoPos");
    ctlFloats[0] = strength;
}
WEAK void SaveGameForPause(eSaveTypes type, char*) {
    Log("SaveGameForPause");
    ctlArgs[0] = type;
}
WEAK CWanted* FindPlayerWanted(int32 player) {
    Log("FindPlayerWanted");
    ctlArgs[0] = player;
    return reinterpret_cast<CWanted*>(g_wanted);
}
WEAK CVehicle* CCarCtrl::CreateCarForScript(int32 model,
                                            CVector pos,
                                            uint8 mission) {
    Log("CreateCarForScript");
    ctlArgs[0] = model;
    ctlArgs[1] = mission;
    ctlFloats[0] = pos.x;
    ctlFloats[1] = pos.y;
    ctlFloats[2] = pos.z;
    return reinterpret_cast<CVehicle*>(Veh(1));
}
WEAK bool CCarCtrl::JoinCarWithRoadSystemGotoCoors(
    CVehicle* vehicle, const CVector& pos, bool, bool) {
    Log("JoinCarGotoCoors");
    ctlPtr = vehicle;
    ctlFloats[0] = pos.x;
    ctlFloats[1] = pos.y;
    ctlFloats[2] = pos.z;
    return ctlBool;
}
WEAK void CCarCtrl::JoinCarWithRoadSystem(CVehicle* vehicle) {
    Log("JoinCarWithRoadSystem");
    ctlPtr = vehicle;
}
WEAK void CCarCtrl::SetCoordsOfScriptCar(CVehicle* vehicle,
                                         float x, float y, float z,
                                         uint8 a, uint8 b) {
    Log("SetCoordsOfScriptCar");
    ctlPtr = vehicle;
    ctlFloats[0] = x;
    ctlFloats[1] = y;
    ctlFloats[2] = z;
    ctlArgs[0] = a;
    ctlArgs[1] = b;
}
WEAK void CCarCtrl::RemoveFromInterestingVehicleList(
    CVehicle* vehicle) {
    Log("RemoveFromInterestingVehicleList");
    ctlPtr = vehicle;
}
WEAK bool CCamera::IsSphereVisible(const CVector& pos,
                                   float radius) {
    Log("IsSphereVisible");
    ctlFloats[0] = pos.x;
    ctlFloats[1] = pos.y;
    ctlFloats[2] = pos.z;
    ctlFloats[3] = radius;
    return ctlBool;
}
WEAK void CClock::SetGameClock(uint8 h, uint8 m, uint8 s) {
    Log("SetGameClock");
    ctlArgs[0] = h;
    ctlArgs[1] = m;
    ctlArgs[2] = s;
}
WEAK int32 CClock::GetGameClockMinutesUntil(uint8 h, uint8 m) {
    Log("GetGameClockMinutesUntil");
    ctlArgs[0] = h;
    ctlArgs[1] = m;
    return ctlInt;
}
WEAK void CEntity::UpdateRwFrame() { Log("UpdateRwFrame"); }
WEAK void CEntity::SetupBigBuilding() {
    Log("SetupBigBuilding");
}
WEAK float CEntity::GetDistanceFromCentreOfMassToBaseOfModel() {
    Log("GetDistance");
    return ctlDist;
}
WEAK void CMatrix::SetRotate(float x, float y, float z) {
    Log("SetRotate");
    ctlFloats[0] = x;
    ctlFloats[1] = y;
    ctlFloats[2] = z;
    // Simulate rotation zeroing the translation.
    Field<CVector>(this, 0x30) = CVector();
}
WEAK void CMatrix::UpdateRwMatrix(RwMatrixTag*) const {
    Log("MatrixUpdateRwMatrix");
}
WEAK void CMessages::AddBigMessage(uint16* text, uint32 time,
                                   uint16 style) {
    Log("AddBigMessage");
    ctlPtr = text;
    ctlArgs[0] = static_cast<int32>(time);
    ctlArgs[1] = style;
}
WEAK void CMessages::AddMessage(const char* label, uint16* text,
                                uint32 time, uint16 style,
                                bool brief) {
    Log("AddMessage");
    ctlPtr = text;
    ctlArgs[0] = static_cast<int32>(time);
    ctlArgs[1] = style;
    ctlArgs[2] = brief;
    std::strncpy(reinterpret_cast<char*>(g_misc), label, 63);
}
WEAK void CMessages::AddMessageJumpQ(const char* label,
                                     uint16* text, uint32 time,
                                     uint16 style, bool brief) {
    Log("AddMessageJumpQ");
    ctlPtr = text;
    ctlArgs[0] = static_cast<int32>(time);
    ctlArgs[1] = style;
    ctlArgs[2] = brief;
    std::strncpy(reinterpret_cast<char*>(g_misc), label, 63);
}
WEAK void CMessages::ClearMessages(uint8 a) {
    Log("ClearMessages");
    ctlArgs[0] = a;
}
WEAK void CMissionCleanup::Process() {
    Log("MissionCleanupProcess");
}
WEAK CObject* CObject::Create(int32 model, bool a) {
    Log("ObjectCreate");
    ctlArgs[0] = model;
    ctlArgs[1] = a;
    return reinterpret_cast<CObject*>(Obj(1));
}
WEAK CPad* CPad::GetPad(int32 pad) {
    Log("GetPad");
    ctlArgs[3] = pad;
    return reinterpret_cast<CPad*>(g_pad);
}
WEAK bool CPad::GetHorn(bool a) {
    Log("GetHorn");
    ctlArgs[0] = a;
    return ctlBool;
}
WEAK void* CPed::operator new(std::size_t size) {
    Log("PedNew");
    ctlArgs[4] = static_cast<int32>(size);
    return Ped(g_pedAlloc++);
}
WEAK void CPed::SetCharCreatedBy(uint8 createdBy) {
    Log("SetCharCreatedBy");
    ctlArgs[5] = createdBy;
    ctlPtr = this;
}
WEAK void CPed::GrantAmmo(eWeaponType weapon, uint32 ammo) {
    Log("GrantAmmo");
    ctlArgs[0] = weapon;
    ctlArgs[1] = static_cast<int32>(ammo);
    ctlPtr = this;
}
WEAK CCopPed::CCopPed(eCopType type) {
    Log("CopPed");
    ctlArgs[6] = type;
}
WEAK CEmergencyPed::CEmergencyPed(uint32 type, uint32 model) {
    Log("EmergencyPed");
    ctlArgs[6] = static_cast<int32>(type);
    ctlArgs[7] = static_cast<int32>(model);
}
WEAK CCivilianPed::CCivilianPed(ePedType type, uint32 model) {
    Log("CivilianPed");
    ctlArgs[6] = type;
    ctlArgs[7] = static_cast<int32>(model);
}
WEAK void CPhysical::AddToMovingList() {
    Log("AddToMovingList");
    ctlPtr = this;
}
WEAK bool CPlaceable::IsWithinArea(float, float, float,
                                   float) const {
    Log("IsWithinArea4");
    return ctlBool;
}
WEAK bool CPlaceable::IsWithinArea(float, float, float, float,
                                   float, float) const {
    Log("IsWithinArea6");
    return ctlBool;
}
WEAK void CPlayerPed::SetupPlayerPed(int32 player) {
    Log("SetupPlayerPed");
    ctlArgs[0] = player;
}
WEAK void CPlayerPed::DeactivatePlayerPed(int32 player) {
    Log("DeactivatePlayerPed");
    ctlArgs[1] = player;
}
WEAK void CPlayerPed::ReactivatePlayerPed(int32 player) {
    Log("ReactivatePlayerPed");
    ctlArgs[2] = player;
}
WEAK void CPlayerPed::SetWantedLevel(int32 level) {
    Log("SetWantedLevel");
    ctlArgs[0] = level;
    ctlPtr = this;
}
WEAK void CPlayerPed::SetWantedLevelNoDrop(int32 level) {
    Log("SetWantedLevelNoDrop");
    ctlArgs[0] = level;
    ctlPtr = this;
}
WEAK void CSimpleTransform::UpdateRwMatrix(RwMatrixTag*) const {
    Log("TransformUpdateRwMatrix");
}
WEAK void CStreaming::RequestModel(int32 model, int32 flags) {
    Log("RequestModel");
    ctlArgs[0] = model;
    ctlArgs[1] = flags;
}
WEAK void CStreaming::RequestSpecialModel(int32 slot,
                                          const char* name,
                                          int32 flags) {
    Log("RequestSpecialModel");
    ctlArgs[0] = slot;
    ctlArgs[1] = flags;
    std::strncpy(reinterpret_cast<char*>(g_misc), name, 63);
}
WEAK void CStreaming::LoadAllRequestedModels(bool a) {
    Log("LoadAllRequestedModels");
    ctlArgs[2] = a;
}
WEAK void* CTask::operator new(std::size_t size) {
    Log("TaskNew");
    ctlArgs[8] = static_cast<int32>(size);
    return g_taskMem + (g_taskAlloc++) * 0x100;
}
WEAK void CTaskManager::SetTask(CTask* task, int32 slot, bool a) {
    Log("SetTask");
    ctlPtr = task;
    ctlArgs[9] = slot;
    ctlArgs[10] = a;
}
WEAK CTaskSimplePlayerOnFoot::CTaskSimplePlayerOnFoot() {
    Log("TaskPlayerOnFoot");
}
WEAK CTaskSimpleStandStill::CTaskSimpleStandStill(int32 time,
                                                  bool a, bool b,
                                                  float c) {
    Log("TaskStandStill");
    ctlArgs[11] = time;
    ctlArgs[12] = a;
    ctlArgs[13] = b;
    ctlFloats[4] = c;
}
WEAK CTaskSimpleCarSetPedInAsDriver::
    CTaskSimpleCarSetPedInAsDriver(
        CVehicle* vehicle, CTaskUtilityLineUpPedWithCar*) {
    Log("TaskSetPedInAsDriver");
    ctlPtr = vehicle;
}
WEAK CTaskSimpleCarSetPedInAsDriver::
    ~CTaskSimpleCarSetPedInAsDriver() {
    Log("TaskSetPedInAsDriverDtor");
}
WEAK bool CTaskSimpleCarSetPedInAsDriver::ProcessPed(CPed* ped) {
    Log("TaskProcessPed");
    ctlArgs[14] = Field<uint8>(this, 0x30);
    ctlPtr = ped;
    return true;
}
WEAK uint16* CText::Get(const char* key) {
    Log("TextGet");
    std::strncpy(reinterpret_cast<char*>(g_misc) + 64, key, 63);
    return ctlText;
}
WEAK void CTheScripts::ClearSpaceForMissionEntity(
    const CVector& pos, CEntity* entity) {
    Log("ClearSpace");
    ctlFloats[5] = pos.x;
    ctlFloats[6] = pos.y;
    ctlFloats[7] = pos.z;
    ctlPtr = entity;
}
WEAK void CTheScripts::RemoveThisPed(CPed* ped) {
    Log("RemoveThisPed");
    ctlPtr = ped;
}
WEAK void CTheScripts::HighlightImportantArea(
    unsigned long long key, float x1, float y1, float x2,
    float y2, float z) {
    Log("HighlightImportantArea");
    ctlId = key;
    ctlFloats[0] = x1;
    ctlFloats[1] = y1;
    ctlFloats[2] = x2;
    ctlFloats[3] = y2;
    ctlFloats[4] = z;
}
WEAK void CVehicle::SetVehicleCreatedBy(int32 createdBy, bool a) {
    Log("SetVehicleCreatedBy");
    ctlArgs[0] = createdBy;
    ctlArgs[1] = a;
    ctlPtr = this;
}
WEAK void CWorld::Add(CEntity* entity) {
    Log("WorldAdd");
    ctlPtr = entity;
}
WEAK void CWorld::Remove(CEntity* entity) {
    Log("WorldRemove");
    ctlPtr = entity;
}
WEAK void CWorld::RemoveReferencesToDeletedObject(
    CEntity* entity) {
    Log("RemoveReferences");
    ctlPtr = entity;
}
WEAK float CWorld::FindGroundZForCoord(float x, float y) {
    Log("FindGroundZ");
    ctlFloats[8] = x;
    ctlFloats[9] = y;
    return ctlGroundZ;
}

// ---- CRunningScript stubs (weak; reversed in base TU) ----
WEAK void CRunningScript::CollectParameters(int16 count) {
    Log("CollectParameters");
    ctlCollectN = count;
}
WEAK void CRunningScript::StoreParameters(int16 count) {
    Log("StoreParameters");
    ctlStoreN = count;
}
WEAK int32* CRunningScript::GetPointerToScriptVariable(uint8) {
    Log("GetPointerToScriptVariable");
    return &g_vars[g_varIndex++];
}
WEAK void CRunningScript::UpdateCompareFlag(uint8 result) {
    Log("UpdateCompareFlag");
    ctlCompare = result;
    CmpFlag = result;
}
WEAK void CRunningScript::ReadTextLabelFromScript(char* out,
                                                  uint8 length) {
    Log("ReadTextLabel");
    ctlArgs[15] = length;
    std::strncpy(out, ctlLabel.c_str(), length);
    out[length] = '\0';
}
WEAK void CRunningScript::ShutdownThisScript() {
    Log("ShutdownThisScript");
}
WEAK void CRunningScript::ReadParametersForNewlyStartedScript(
    CRunningScript* script) {
    Log("ReadParametersForNewlyStartedScript");
    ctlPtr = script;
}
WEAK void CRunningScript::SetCharCoordinates(CPed* ped, float x,
                                             float y, float z,
                                             bool a, bool b) {
    Log("SetCharCoordinates");
    ctlPtr = ped;
    ctlFloats[0] = x;
    ctlFloats[1] = y;
    ctlFloats[2] = z;
    ctlArgs[0] = a;
    ctlArgs[1] = b;
}
WEAK void CRunningScript::LocateCharCommand(int32 commandId) {
    Log("LocateCharCommand");
    ctlArgs[0] = commandId;
}
WEAK void CRunningScript::LocateCharCharCommand(int32 commandId) {
    Log("LocateCharCharCommand");
    ctlArgs[0] = commandId;
}
WEAK int16 CRunningScript::GetPadState(uint16 pad, uint16 button) {
    Log("GetPadState");
    ctlArgs[0] = pad;
    ctlArgs[1] = button;
    return static_cast<int16>(ctlInt);
}

static void Reset() {
    log_.clear();
    ctlCollectN = ctlStoreN = ctlCompare = 0;
    ctlLabel = "TEST";
    ctlGroundZ = 10.0f;
    ctlDist = 0.5f;
    ctlBool = false;
    ctlInt = 42;
    ctlPtr = nullptr;
    ctlText[0] = 65;
    ctlText[1] = ctlText[2] = ctlText[3] = 0;
    std::memset(ctlArgs, 0, sizeof(ctlArgs));
    std::memset(ctlFloats, 0, sizeof(ctlFloats));
    ctlId = 0;
    std::memset(g_params, 0, sizeof(g_params));
    std::memset(g_vars, 0, sizeof(g_vars));
    g_varIndex = 0;
    std::memset(g_pedObjects, 0, sizeof(g_pedObjects));
    std::memset(g_vehicleObjects, 0, sizeof(g_vehicleObjects));
    std::memset(g_objectObjects, 0, sizeof(g_objectObjects));
    std::memset(g_mat, 0, sizeof(g_mat));
    std::memset(g_misc, 0, sizeof(g_misc));
    std::memset(g_pad, 0, sizeof(g_pad));
    std::memset(g_wanted, 0, sizeof(g_wanted));
    std::memset(g_missionCleanUp, 0, sizeof(g_missionCleanUp));
    std::memset(CWorld::Players, 0, sizeof(CWorld::Players));
    std::memset(CStreaming::ms_aInfoForModel, 0,
                sizeof(CStreaming::ms_aInfoForModel));
    std::memset(CModelInfo::ms_modelInfoPtrs, 0,
                sizeof(CModelInfo::ms_modelInfoPtrs));
    std::memset(MobileSettings::settings, 0,
                sizeof(MobileSettings::settings));
    std::memset(CTheScripts::UsedObjectArray, 0,
                sizeof(CTheScripts::UsedObjectArray));
    std::memset(&g_script, 0, sizeof(g_script));
    std::memset(g_idle, 0, sizeof(g_idle));
    std::strcpy(g_script.ScriptName, "TESTSCR");
    g_script.BaseAddressOfThisScript = g_scriptSpace + 1000;
    g_script.PCPointer = g_scriptSpace + 2000;
    for (int i = 0; i < 4; i++)
        g_pedFlags[i] = g_vehicleFlags[i] = g_objectFlags[i] =
            static_cast<uint8>(i + 1);
    g_pedPool = {g_pedObjects, g_pedFlags, 4, 0};
    g_vehiclePool = {g_vehicleObjects, g_vehicleFlags, 4, 0};
    g_objectPool = {g_objectObjects, g_objectFlags, 4, 0};
    CTheScripts::pActiveScripts = &g_script;
    CTheScripts::pIdleScripts = &g_idle[0];
    g_idle[0].pNext = &g_idle[1];
    g_idle[1].pPrevious = &g_idle[0];
    g_idle[1].pNext = &g_idle[2];
    g_idle[2].pPrevious = &g_idle[1];
    CTheScripts::ScriptSpace = g_scriptSpace;
    CTheScripts::bAlreadyRunningAMissionScript = 1;
    CTheScripts::bAddNextMessageToPreviousBriefs = 0;
    CTheScripts::StoreVehicleIndex = 0;
    CTheScripts::StoreVehicleWasRandom = 0;
    CTimer::m_snTimeInMilliseconds = 1000;
    CTimer::ms_fTimeStep = 2.0f;
    CClock::ms_nGameClockHours = 13;
    CClock::ms_nGameClockMinutes = 45;
    CPopulation::ms_nTotalMissionPeds = 0;
    CWorld::PlayerInFocus = 0;
    g_allowMissionReplay = 0;
    g_missionReplaySetting = 0;
    g_doMissionCleanup = 0;
    g_isOddJob = 7;
    g_saveGameStateType = 0;
    g_pedAlloc = 0;
    g_taskAlloc = 0;
}
static int8 Run0(int32 op) {
    return g_script.ProcessCommands0To99(op);
}
static int8 Run100(int32 op) {
    return g_script.ProcessCommands100To199(op);
}
static int8 Run200(int32 op) {
    return g_script.ProcessCommands200To299(op);
}

int main() {
    // ---- 0..99 dispatch / no-op / default ----
    Reset();
    CHECK(Run0(0) == 0);
    CHECK(Run0(61) == -1);
    CHECK(Run0(84) == -1);
    CHECK(Run0(100) == -1);
    CHECK(Run0(-1) == -1);
    // wait
    Reset();
    g_params[0] = 1234;
    CHECK(Run0(1) == 0);
    CHECK(g_script.ActivateTime == 0);
    g_params[0] = 500;
    CHECK(Run0(1) == 1);
    CHECK(g_script.ActivateTime == 1500);
    // goto positive / negative
    Reset();
    g_params[0] = 300;
    CHECK(Run0(2) == 0);
    CHECK(g_script.PCPointer == g_scriptSpace + 300);
    g_params[0] = -40;
    CHECK(Run0(2) == 0);
    CHECK(g_script.PCPointer == g_scriptSpace + 1040);
    // shake
    Reset();
    g_params[0] = 250;
    CHECK(Run0(3) == 0);
    CHECK_F(ctlFloats[0], 0.25f);
    // var = parameter, arithmetic immediate
    Reset();
    g_params[0] = 77;
    CHECK(Run0(4) == 0 && g_vars[0] == 77);
    Reset();
    g_vars[0] = 10;
    g_params[0] = 5;
    CHECK(Run0(8) == 0 && g_vars[0] == 15);
    Reset();
    SetVarF(0, 1.5f);
    SetParamF(0, 2.25f);
    CHECK(Run0(9) == 0);
    CHECK_F(VarF(0), 3.75f);
    Reset();
    g_vars[0] = 10;
    g_params[0] = 3;
    CHECK(Run0(12) == 0 && g_vars[0] == 7);
    Reset();
    SetVarF(0, 5.0f);
    SetParamF(0, 1.5f);
    CHECK(Run0(13) == 0);
    CHECK_F(VarF(0), 3.5f);
    Reset();
    g_vars[0] = 6;
    g_params[0] = 7;
    CHECK(Run0(16) == 0 && g_vars[0] == 42);
    Reset();
    SetVarF(0, 2.0f);
    SetParamF(0, 3.5f);
    CHECK(Run0(17) == 0);
    CHECK_F(VarF(0), 7.0f);
    Reset();
    g_vars[0] = -7;
    g_params[0] = 2;
    CHECK(Run0(20) == 0 && g_vars[0] == -3);
    Reset();
    SetVarF(0, 7.0f);
    SetParamF(0, 2.0f);
    CHECK(Run0(21) == 0);
    CHECK_F(VarF(0), 3.5f);
    // compares immediate / var
    Reset();
    g_vars[0] = 9;
    g_params[0] = 4;
    CHECK(Run0(24) == 0 && ctlCompare == 1);
    Reset();
    g_vars[0] = 9;
    g_params[0] = 4;
    CHECK(Run0(26) == 0 && ctlCompare == 0);
    Reset();
    g_vars[0] = 3;
    g_vars[1] = 3;
    CHECK(Run0(28) == 0 && ctlCompare == 0);
    Reset();
    SetVarF(0, 2.5f);
    SetParamF(0, 2.5f);
    CHECK(Run0(32) == 0 && ctlCompare == 0);
    Reset();
    SetVarF(0, 2.5f);
    SetParamF(0, 3.5f);
    CHECK(Run0(34) == 0 && ctlCompare == 1);
    Reset();
    SetVarF(0, 1.0f);
    SetVarF(1, 2.0f);
    CHECK(Run0(36) == 0 && ctlCompare == 0);
    Reset();
    g_vars[0] = 4;
    g_params[0] = 4;
    CHECK(Run0(40) == 0 && ctlCompare == 1);
    Reset();
    g_vars[0] = 4;
    g_params[0] = 5;
    CHECK(Run0(42) == 0 && ctlCompare == 1);
    Reset();
    g_vars[0] = 4;
    g_vars[1] = 5;
    CHECK(Run0(44) == 0 && ctlCompare == 0);
    Reset();
    SetVarF(0, 4.0f);
    SetParamF(0, 4.0f);
    CHECK(Run0(48) == 0 && ctlCompare == 1);
    Reset();
    SetVarF(0, 4.0f);
    SetParamF(0, 3.0f);
    CHECK(Run0(50) == 0 && ctlCompare == 0);
    Reset();
    SetVarF(0, 4.0f);
    SetVarF(1, 4.0f);
    CHECK(Run0(52) == 0 && ctlCompare == 1);
    Reset();
    g_vars[0] = 4;
    g_params[0] = 4;
    CHECK(Run0(56) == 0 && ctlCompare == 1);
    Reset();
    g_vars[0] = 4;
    g_vars[1] = 4;
    CHECK(Run0(60) == 0 && ctlCompare == 1);
    Reset();
    SetVarF(0, 1.25f);
    SetParamF(0, 1.25f);
    CHECK(Run0(66) == 0 && ctlCompare == 1);
    Reset();
    SetVarF(0, 1.25f);
    SetVarF(1, 1.5f);
    CHECK(Run0(68) == 0 && ctlCompare == 0);
    // goto if false
    Reset();
    g_script.CmpFlag = 1;
    g_params[0] = 300;
    CHECK(Run0(77) == 0);
    CHECK(g_script.PCPointer == g_scriptSpace + 2000);
    g_script.CmpFlag = 0;
    CHECK(Run0(77) == 0);
    CHECK(g_script.PCPointer == g_scriptSpace + 300);
    // var-var arithmetic 88..99
    Reset();
    g_vars[0] = 10;
    g_vars[1] = 3;
    CHECK(Run0(88) == 0 && g_vars[0] == 13);
    Reset();
    SetVarF(0, 1.0f);
    SetVarF(1, 2.0f);
    CHECK(Run0(89) == 0);
    CHECK_F(VarF(0), 3.0f);
    Reset();
    g_vars[0] = 10;
    g_vars[1] = 3;
    CHECK(Run0(96) == 0 && g_vars[0] == 7);
    Reset();
    SetVarF(0, 5.0f);
    SetVarF(1, 2.0f);
    CHECK(Run0(97) == 0);
    CHECK_F(VarF(0), 3.0f);
    // gosub / return / collect-discard
    Reset();
    g_params[0] = 400;
    CHECK(Run0(80) == 0);
    CHECK(g_script.StackDepth == 1);
    CHECK(g_script.PCStack[0] == g_scriptSpace + 2000);
    CHECK(g_script.PCPointer == g_scriptSpace + 400);
    CHECK(Run0(81) == 0);
    CHECK(g_script.StackDepth == 0);
    CHECK(g_script.PCPointer == g_scriptSpace + 2000);
    CHECK(Run0(82) == 0 && ctlCollectN == 6);
    // start thread
    Reset();
    g_params[0] = 512;
    CHECK(Run0(79) == 0);
    CHECK(CTheScripts::pActiveScripts == &g_idle[0]);
    CHECK(CTheScripts::pIdleScripts == &g_idle[1]);
    CHECK(g_idle[0].PCPointer == g_scriptSpace + 512);
    CHECK(g_idle[0].bActive == 1);
    CHECK(std::strcmp(g_idle[0].ScriptName, "noname") == 0);
    CHECK(g_idle[0].ScriptBrainType == -1);
    CHECK(g_idle[0].DeatharrestCheckEnabled == 1);
    CHECK(LogHas("ReadParametersForNewlyStartedScript"));
    // end script: plain
    Reset();
    CHECK(Run0(78) == 1);
    CHECK(CTheScripts::pIdleScripts == &g_script);
    CHECK(LogHas("ShutdownThisScript"));
    // Non-mission end returns before the IsOddJob clear.
    CHECK(g_isOddJob == 7);
    // end script: mission + save + cleanup
    Reset();
    g_script.ThisMustBeTheOnlyMissionRunning = 1;
    Field<void*>(CWorld::Players, 0) = Ped(0);
    Field<int32>(Ped(0), 0x54C) = 10;
    g_missionReplaySetting = 1;
    g_doMissionCleanup = 1;
    CHECK(Run0(78) == 1);
    CHECK(CTheScripts::bAlreadyRunningAMissionScript == 0);
    CHECK(LogHas("SaveGameForPause") && ctlArgs[0] == 2);
    CHECK(LogHas("MissionCleanupProcess"));
    CHECK(g_doMissionCleanup == 0);
    // end script: catalin skips save/cleanup tail
    Reset();
    g_script.ThisMustBeTheOnlyMissionRunning = 1;
    std::strcpy(g_script.ScriptName, "catalin");
    g_doMissionCleanup = 1;
    CHECK(Run0(78) == 1);
    CHECK(!LogHas("MissionCleanupProcess"));
    CHECK(g_isOddJob == 7);
    // create player
    Reset();
    Field<void*>(CWorld::Players, 0) = Ped(0);
    Field<void*>(Ped(0), 0x538) = g_misc;
    g_params[0] = 0;
    SetParamF(1, 1.0f);
    SetParamF(2, 2.0f);
    SetParamF(3, -200.0f);
    CHECK(Run0(83) == 0);
    CHECK(LogHas("RequestSpecialModel"));
    CHECK(std::strcmp(reinterpret_cast<char*>(g_misc),
                      "player") == 0);
    CHECK(LogHas("SetupPlayerPed"));
    CHECK(ctlArgs[5] == 2);
    CHECK_F(Field<CVector>(Ped(0), 0x08).z, 10.5f);
    CHECK(ctlStoreN == 1 && g_params[0] == 0);
    CHECK(LogHas("SetTask") && ctlArgs[9] == 4);

    // ---- 100..196 ----
    Reset();
    CHECK(Run100(156) == -1);
    CHECK(Run100(197) == -1);
    CHECK(Run100(99) == -1);
    CHECK(Run100(195) == 0);
    CHECK(Run100(196) == 0);
    Reset();
    g_vars[0] = 10;
    g_vars[1] = 3;
    CHECK(Run100(100) == 0 && g_vars[0] == 7);
    Reset();
    SetVarF(0, 5.0f);
    SetVarF(1, 2.0f);
    CHECK(Run100(101) == 0);
    CHECK_F(VarF(0), 3.0f);
    Reset();
    g_vars[0] = 6;
    g_vars[1] = 7;
    CHECK(Run100(104) == 0 && g_vars[0] == 42);
    Reset();
    SetVarF(0, 2.0f);
    SetVarF(1, 3.0f);
    CHECK(Run100(105) == 0);
    CHECK_F(VarF(0), 6.0f);
    Reset();
    g_vars[0] = 7;
    g_vars[1] = 2;
    CHECK(Run100(112) == 0 && g_vars[0] == 3);
    Reset();
    SetVarF(0, 7.0f);
    SetVarF(1, 2.0f);
    CHECK(Run100(113) == 0);
    CHECK_F(VarF(0), 3.5f);
    Reset();
    g_vars[0] = 7;
    g_vars[1] = 0;
    CHECK(Run100(114) == 0 && g_vars[0] == 7);
    g_varIndex = 0;
    g_vars[1] = 2;
    CHECK(Run100(114) == 0 && g_vars[0] == 3);
    // timestep arithmetic
    Reset();
    SetVarF(0, 1.0f);
    SetParamF(0, 3.0f);
    CHECK(Run100(120) == 0);
    CHECK_F(VarF(0), 7.0f);
    Reset();
    SetVarF(0, 1.0f);
    SetVarF(1, 3.0f);
    CHECK(Run100(122) == 0);
    CHECK_F(VarF(0), 7.0f);
    Reset();
    SetVarF(0, 10.0f);
    SetParamF(0, 3.0f);
    CHECK(Run100(126) == 0);
    CHECK_F(VarF(0), 4.0f);
    Reset();
    SetVarF(0, 10.0f);
    SetVarF(1, 3.0f);
    CHECK(Run100(128) == 0);
    CHECK_F(VarF(0), 4.0f);
    // assign / convert / abs
    Reset();
    g_vars[1] = 55;
    CHECK(Run100(132) == 0 && g_vars[0] == 55);
    Reset();
    SetVarF(1, -2.75f);
    CHECK(Run100(140) == 0 && g_vars[0] == -2);
    Reset();
    g_vars[1] = -3;
    CHECK(Run100(141) == 0);
    CHECK_F(VarF(0), -3.0f);
    Reset();
    g_vars[0] = -9;
    CHECK(Run100(148) == 0 && g_vars[0] == 9);
    Reset();
    SetVarF(0, -1.5f);
    CHECK(Run100(150) == 0);
    CHECK_F(VarF(0), 1.5f);
    // rand: 152 consumes 4 calls, 153 one
    Reset();
    std::srand(12345);
    CHECK(Run100(152) == 0);
    std::srand(12345);
    std::rand();
    std::rand();
    std::rand();
    CHECK_F(VarF(0),
            static_cast<float>(std::rand()) * 1.52587890625e-05f);
    Reset();
    std::srand(999);
    CHECK(Run100(153) == 0);
    std::srand(999);
    CHECK(g_vars[0] == std::rand());
    // create char: cop remap 283 -> 7
    Reset();
    g_script.IsThisAMissionScript = 1;
    Field<void*>(Ped(0), 0x538) = g_misc;
    g_params[0] = 6;
    g_params[1] = 283;
    SetParamF(2, 1.0f);
    SetParamF(3, 2.0f);
    SetParamF(4, 3.0f);
    CHECK(Run100(154) == 0);
    CHECK(LogHas("CopPed") && ctlArgs[6] == 7);
    CHECK(ctlArgs[4] == 0x9C8);
    CHECK(LogHas("TaskStandStill") && ctlArgs[11] == 999999);
    CHECK_F(Field<CVector>(Ped(0), 0x08).z, 4.0f);
    CHECK(g_params[0] == PedHandle(0));
    CHECK(CPopulation::ms_nTotalMissionPeds == 1);
    CHECK(Field<uint8>(CleanupEntry(0), 0) == 2);
    CHECK(Field<int32>(CleanupEntry(0), 4) == PedHandle(0));
    CHECK(Field<uint8>(g_missionCleanUp, 0x258) == 1);
    // create char: civilian / emergency
    Reset();
    Field<void*>(Ped(0), 0x538) = g_misc;
    g_params[0] = 4;
    g_params[1] = 100;
    SetParamF(2, 0.0f);
    SetParamF(3, 0.0f);
    SetParamF(4, 0.0f);
    CHECK(Run100(154) == 0);
    CHECK(LogHas("CivilianPed") && ctlArgs[6] == 4 &&
          ctlArgs[7] == 100);
    CHECK(ctlArgs[4] == 0x988);
    Reset();
    Field<void*>(Ped(0), 0x538) = g_misc;
    g_params[0] = 18;
    g_params[1] = 274;
    CHECK(Run100(154) == 0);
    CHECK(LogHas("EmergencyPed"));
    // delete char + cleanup remove
    Reset();
    g_script.IsThisAMissionScript = 1;
    Field<uint8>(CleanupEntry(0), 0) = 2;
    Field<int32>(CleanupEntry(0), 4) = PedHandle(1);
    Field<uint8>(g_missionCleanUp, 0x258) = 1;
    Field<uint64>(Ped(1), 0x28) = 0x40000;
    g_params[0] = PedHandle(1);
    CHECK(Run100(155) == 0);
    CHECK(LogHas("RemoveThisPed"));
    CHECK(ctlPtr == Ped(1));
    CHECK(LogHas("AddToMovingList"));
    CHECK(Field<uint64>(Ped(1), 0x28) == 0);
    CHECK(Field<uint8>(CleanupEntry(0), 0) == 0);
    CHECK(Field<uint8>(g_missionCleanUp, 0x258) == 0);
    // get/set char coordinates
    Reset();
    Field<CVector>(Ped(1), 0x08) = CVector(1.0f, 2.0f, 3.0f);
    g_params[0] = PedHandle(1);
    CHECK(Run100(160) == 0);
    CHECK_F(ParamF(0), 1.0f);
    CHECK_F(ParamF(2), 3.0f);
    CHECK(ctlStoreN == 3);
    Reset();
    g_params[0] = PedHandle(1);
    SetParamF(1, 4.0f);
    SetParamF(2, 5.0f);
    SetParamF(3, 6.0f);
    CHECK(Run100(161) == 0);
    CHECK(LogHas("SetCharCoordinates"));
    CHECK(ctlPtr == Ped(1));
    CHECK_F(ctlFloats[2], 6.0f);
    CHECK(ctlArgs[0] == 1 && ctlArgs[1] == 1);
    // char in area + highlight
    Reset();
    ctlBool = true;
    g_params[0] = PedHandle(1);
    SetParamF(1, 0.0f);
    SetParamF(2, 0.0f);
    SetParamF(3, 10.0f);
    SetParamF(4, 10.0f);
    g_params[5] = 1;
    CHECK(Run100(163) == 0);
    CHECK(ctlCompare == 1);
    CHECK(LogHas("HighlightImportantArea"));
    CHECK_F(ctlFloats[4], -100.0f);
    Reset();
    g_params[0] = PedHandle(1);
    g_params[7] = 1;
    SetParamF(3, 2.0f);
    SetParamF(6, 6.0f);
    CHECK(Run100(164) == 0);
    CHECK_F(ctlFloats[4], 4.0f);
    // create car
    Reset();
    g_saveGameStateType = 5;
    g_params[0] = 400;
    SetParamF(1, 1.0f);
    SetParamF(2, 2.0f);
    SetParamF(3, 3.0f);
    CHECK(Run100(165) == 0);
    CHECK(LogHas("RequestModel") && ctlArgs[0] == 400);
    CHECK(LogHas("CreateCarForScript"));
    CHECK(g_params[0] == VehHandle(1));
    CHECK(ctlStoreN == 1);
    // delete car with vtable slot function
    Reset();
    static void* vtable[2];
    vtable[0] = nullptr;
    vtable[1] = reinterpret_cast<void*>(
        +[](void* self) { Log("VDtor"); ctlPtr = self; });
    Field<void*>(Veh(1), 0) = vtable;
    g_params[0] = VehHandle(1);
    CHECK(Run100(166) == 0);
    CHECK(LogHas("WorldRemove"));
    CHECK(LogHas("VDtor"));
    CHECK(ctlPtr == Veh(1));
    // car goto coords byte logic
    Reset();
    ctlBool = true;
    Field<uint8>(Veh(1), 0x4EA) = 0;
    Field<uint8>(Veh(1), 0x5A) = 0xFF;
    Field<uint8>(Veh(1), 0x500) = 0;
    g_params[0] = VehHandle(1);
    SetParamF(1, 1.0f);
    SetParamF(2, 2.0f);
    SetParamF(3, 3.0f);
    CHECK(Run100(167) == 0);
    CHECK_F(ctlFloats[2], 3.5f);
    CHECK(Field<uint8>(Veh(1), 0x4EA) == 9);
    CHECK(Field<uint8>(Veh(1), 0x5A) == 0x1F);
    CHECK(Field<uint8>(Veh(1), 0x500) == 1);
    CHECK(Field<uint32>(Veh(1), 0x4DC) == 1000);
    Reset();
    ctlBool = false;
    Field<uint8>(Veh(1), 0x4EA) = 57;
    g_params[0] = VehHandle(1);
    CHECK(Run100(167) == 0);
    CHECK(Field<uint8>(Veh(1), 0x4EA) == 57);
    // wander / byte cases
    Reset();
    Field<uint8>(Veh(1), 0x4EA) = 0;
    g_params[0] = VehHandle(1);
    CHECK(Run100(168) == 0);
    CHECK(Field<uint8>(Veh(1), 0x4EA) == 1);
    Reset();
    Field<uint8>(Veh(1), 0x4EA) = 58;
    g_params[0] = VehHandle(1);
    CHECK(Run100(169) == 0);
    CHECK(Field<uint8>(Veh(1), 0x4EA) == 58);
    Field<uint8>(Veh(1), 0x4EA) = 9;
    CHECK(Run100(169) == 0);
    CHECK(Field<uint8>(Veh(1), 0x4EA) == 0);
    // get/set car coordinates
    Reset();
    Field<CVector>(Veh(1), 0x08) = CVector(7.0f, 8.0f, 9.0f);
    g_params[0] = VehHandle(1);
    CHECK(Run100(170) == 0);
    CHECK_F(ParamF(1), 8.0f);
    Reset();
    g_params[0] = VehHandle(1);
    SetParamF(1, 1.0f);
    SetParamF(2, 2.0f);
    SetParamF(3, 3.0f);
    CHECK(Run100(171) == 0);
    CHECK(ctlArgs[0] == 0 && ctlArgs[1] == 1);
    // car speed byte
    Reset();
    Field<void*>(Veh(1), 0x4A8) = g_misc;
    Field<float>(g_misc, 0x88) = 1.0f;
    g_params[0] = VehHandle(1);
    SetParamF(1, 100.0f);
    CHECK(Run100(173) == 0);
    CHECK(Field<uint8>(Veh(1), 0x500) == 60);
    Reset();
    g_params[0] = VehHandle(1);
    g_params[1] = 0x123;
    CHECK(Run100(174) == 0);
    CHECK(Field<uint8>(Veh(1), 0x4E9) == 0x23);
    Reset();
    Field<uint8>(Veh(1), 0x4EA) = 0;
    g_params[0] = VehHandle(1);
    g_params[1] = 5;
    CHECK(Run100(175) == 0);
    CHECK(Field<uint8>(Veh(1), 0x4EA) == 5);
    CHECK(Field<uint64>(Veh(1), 0x568) & 0x10);
    // car in area
    Reset();
    ctlBool = true;
    g_params[0] = VehHandle(1);
    CHECK(Run100(176) == 0 && ctlCompare == 1);
    Reset();
    ctlBool = false;
    g_params[0] = VehHandle(1);
    CHECK(Run100(177) == 0 && ctlCompare == 0);
    // print big: M_FAIL arms replay unless desert5
    Reset();
    ctlLabel = "M_FAIL";
    g_missionReplaySetting = 1;
    g_params[0] = 1000;
    g_params[1] = 3;
    CHECK(Run100(186) == 0);
    CHECK(g_allowMissionReplay == 2);
    CHECK(LogHas("AddBigMessage"));
    CHECK(ctlArgs[0] == 1000 && ctlArgs[1] == 2);
    Reset();
    ctlLabel = "M_FAIL";
    std::strcpy(g_script.ScriptName, "desert5");
    g_missionReplaySetting = 1;
    CHECK(Run100(186) == 0);
    CHECK(g_allowMissionReplay == 0);
    Reset();
    ctlLabel = "RACES_8";
    std::strcpy(g_script.ScriptName, "mtbiker");
    CHECK(Run100(186) == 0);
    CHECK(g_allowMissionReplay == 2);
    // print: pad byte, ~z~ suppression
    Reset();
    ctlLabel = "WUZ1_DA";
    g_params[0] = 500;
    g_params[1] = 1;
    CHECK(Run100(187) == 0);
    CHECK(Field<uint8>(g_pad, 0x124) == 1);
    CHECK(LogHas("AddMessage"));
    CHECK(CTheScripts::bAddNextMessageToPreviousBriefs == 1);
    Reset();
    ctlLabel = "TEST";
    ctlText[0] = '~';
    ctlText[1] = 'z';
    ctlText[2] = '~';
    CHECK(Run100(187) == 0);
    CHECK(!LogHas("AddMessage"));
    Field<int32>(MobileSettings::settings, 0x3D0) = 1;
    CHECK(Run100(187) == 0);
    CHECK(LogHas("AddMessage"));
    Reset();
    ctlLabel = "DES9_42";
    g_missionReplaySetting = 1;
    CHECK(Run100(187) == 0);
    CHECK(g_allowMissionReplay == 2);
    Reset();
    ctlLabel = "TEST";
    CHECK(Run100(188) == 0);
    CHECK(LogHas("AddMessageJumpQ"));
    CHECK(Run100(190) == 0);
    CHECK(LogHas("ClearMessages"));
    // clock
    Reset();
    CHECK(Run100(191) == 0);
    CHECK(g_params[0] == 13 && g_params[1] == 45);
    CHECK(ctlStoreN == 2);
    g_params[0] = 23;
    g_params[1] = 59;
    CHECK(Run100(192) == 0);
    CHECK(ctlArgs[0] == 23 && ctlArgs[1] == 59 &&
          ctlArgs[2] == 0);
    ctlInt = 77;
    CHECK(Run100(193) == 0);
    CHECK(g_params[0] == 77 && ctlStoreN == 1);
    // sphere visible
    Reset();
    ctlBool = true;
    SetParamF(0, 1.0f);
    SetParamF(1, 2.0f);
    SetParamF(2, -200.0f);
    SetParamF(3, 5.0f);
    CHECK(Run100(194) == 0);
    CHECK(ctlCompare == 1);
    CHECK_F(ctlFloats[2], 10.0f);

    // ---- 200..297 ----
    Reset();
    CHECK(Run200(200) == -1);
    CHECK(Run200(218) == -1);
    CHECK(Run200(298) == -1);
    CHECK(Run200(268) == 0);
    // and/or
    Reset();
    g_params[0] = 0;
    CHECK(Run200(214) == 0);
    CHECK(g_script.AndOrState == 0 && g_script.CmpFlag == 0);
    g_params[0] = 3;
    CHECK(Run200(214) == 0);
    CHECK(g_script.AndOrState == 4 && g_script.CmpFlag == 1);
    g_params[0] = 25;
    CHECK(Run200(214) == 0);
    CHECK(g_script.AndOrState == 26 && g_script.CmpFlag == 0);
    g_script.CmpFlag = 1;
    g_params[0] = 15;
    CHECK(Run200(214) == 0);
    CHECK(g_script.AndOrState == 15 && g_script.CmpFlag == 1);
    // start new script
    Reset();
    g_params[0] = 640;
    CHECK(Run200(215) == 0);
    CHECK(CTheScripts::pActiveScripts == &g_idle[0]);
    CHECK(!LogHas("ReadParametersForNewlyStartedScript"));
    // mission cleanup gate
    Reset();
    CHECK(Run200(216) == 0);
    CHECK(!LogHas("MissionCleanupProcess"));
    g_script.IsThisAMissionScript = 1;
    CHECK(Run200(216) == 0);
    CHECK(LogHas("MissionCleanupProcess"));
    // store car: non-mission returns old index
    Reset();
    Field<uint8>(Ped(1), 0x585) = 1;
    Field<void*>(Ped(1), 0x708) = Veh(1);
    CTheScripts::StoreVehicleIndex = VehHandle(2);
    g_params[0] = PedHandle(1);
    CHECK(Run200(217) == 0);
    CHECK(g_params[0] == VehHandle(2));
    CHECK(ctlStoreN == 1);
    // store car: mission, createdBy 1
    Reset();
    g_script.IsThisAMissionScript = 1;
    Field<uint8>(Ped(1), 0x585) = 1;
    Field<void*>(Ped(1), 0x708) = Veh(1);
    Field<uint8>(Veh(1), 0x610) = 1;
    CTheScripts::StoreVehicleIndex = VehHandle(2);
    Field<uint8>(Veh(2), 0x610) = 2;
    CTheScripts::StoreVehicleWasRandom = 1;
    Field<uint64>(Veh(2), 0x568) = 0x8;
    g_params[0] = PedHandle(1);
    CHECK(Run200(217) == 0);
    CHECK(g_params[0] == VehHandle(1));
    CHECK(CTheScripts::StoreVehicleIndex == VehHandle(1));
    CHECK(LogHas("RemoveFromInterestingVehicleList"));
    CHECK(Field<uint64>(Veh(2), 0x568) == 0);
    CHECK(CTheScripts::StoreVehicleWasRandom == 1);
    CHECK(Field<uint8>(CleanupEntry(0), 0) == 1);
    CHECK(Field<int32>(CleanupEntry(0), 4) == VehHandle(1));
    // store car: same handle no-op
    Reset();
    g_script.IsThisAMissionScript = 1;
    Field<uint8>(Ped(1), 0x585) = 1;
    Field<void*>(Ped(1), 0x708) = Veh(1);
    CTheScripts::StoreVehicleIndex = VehHandle(1);
    g_params[0] = PedHandle(1);
    CHECK(Run200(217) == 0);
    CHECK(g_params[0] == VehHandle(1));
    CHECK(!LogHas("RemoveFromInterestingVehicleList"));
    // char in car / model / sub-entity
    Reset();
    Field<uint8>(Ped(1), 0x585) = 1;
    Field<void*>(Ped(1), 0x708) = Veh(1);
    g_params[0] = PedHandle(1);
    g_params[1] = VehHandle(1);
    CHECK(Run200(219) == 0 && ctlCompare == 1);
    g_params[1] = VehHandle(2);
    CHECK(Run200(219) == 0 && ctlCompare == 0);
    Reset();
    Field<uint8>(Ped(1), 0x585) = 1;
    Field<void*>(Ped(1), 0x708) = Veh(1);
    Field<int16>(Veh(1), 0x32) = 411;
    g_params[0] = PedHandle(1);
    g_params[1] = 411;
    CHECK(Run200(221) == 0 && ctlCompare == 1);
    Reset();
    g_params[0] = PedHandle(1);
    CHECK(Run200(223) == 0 && ctlCompare == 0);
    Field<uint8>(Ped(1), 0x585) = 1;
    Field<void*>(Ped(1), 0x708) = Veh(1);
    CHECK(Run200(223) == 0 && ctlCompare == 1);
    // pad
    Reset();
    ctlInt = 1;
    g_params[0] = 0;
    g_params[1] = 16;
    CHECK(Run200(225) == 0 && ctlCompare == 1);
    Field<uint8>(g_pad, 0x113) = 1;
    CHECK(Run200(225) == 0 && ctlCompare == 0);
    ctlInt = -5;
    CHECK(Run200(226) == 0);
    CHECK(g_params[0] == -5 && ctlStoreN == 1);
    // locate
    Reset();
    CHECK(Run200(236) == 0 && ctlArgs[0] == 236);
    CHECK(Run200(259) == 0 && ctlArgs[0] == 259);
    CHECK(Run200(242) == 0 && ctlArgs[0] == 242);
    CHECK(Run200(262) == 0 && ctlArgs[0] == 262);
    // create object, negative model via UsedObjectArray
    Reset();
    g_script.IsThisAMissionScript = 1;
    g_script.ScriptBrainType = -1;
    Field<int32>(CTheScripts::UsedObjectArray + 3 * 0x1C,
                 0x18) = 1234;
    CModelInfo::ms_modelInfoPtrs[1234] = g_misc;
    static void* modelVtable[5];
    modelVtable[4] = reinterpret_cast<void*>(
        +[](void*) -> void* { Log("ModelVCall"); return g_misc; });
    Field<void*>(g_misc, 0) = modelVtable;
    g_params[0] = -3;
    SetParamF(1, 1.0f);
    SetParamF(2, 2.0f);
    SetParamF(3, 3.0f);
    CHECK(Run200(263) == 0);
    CHECK(Field<uint8>(g_misc, 0x26) == 0xFF);
    CHECK(LogHas("ObjectCreate") && ctlArgs[0] == 1234);
    CHECK(Field<uint8>(Obj(1), 0x1A0) == 2);
    CHECK_F(Field<CVector>(Obj(1), 0x08).z, 3.5f);
    CHECK(LogHas("SetupBigBuilding"));
    CHECK(g_params[0] == ObjHandle(1));
    CHECK(Field<uint8>(CleanupEntry(0), 0) == 3);
    // delete object
    Reset();
    static void* objVtable[2];
    objVtable[1] = reinterpret_cast<void*>(
        +[](void* self) { Log("ObjVDtor"); ctlPtr = self; });
    Field<void*>(Obj(1), 0) = objVtable;
    g_params[0] = ObjHandle(1);
    CHECK(Run200(264) == 0);
    CHECK(LogHas("ObjVDtor"));
    // money
    Reset();
    Field<int32>(CWorld::Players, 0xF0) = 100;
    g_params[0] = 0;
    g_params[1] = 50;
    CHECK(Run200(265) == 0);
    CHECK(Field<int32>(CWorld::Players, 0xF0) == 150);
    g_params[1] = 200;
    CHECK(Run200(266) == 0 && ctlCompare == 0);
    g_params[1] = 100;
    CHECK(Run200(266) == 0 && ctlCompare == 1);
    CHECK(Run200(267) == 0);
    CHECK(g_params[0] == 150 && ctlStoreN == 1);
    // wanted
    Reset();
    Field<void*>(CWorld::Players, 0) = Ped(0);
    g_params[0] = 0;
    g_params[1] = 3;
    CHECK(Run200(269) == 0);
    CHECK(LogHas("SetWantedLevel") && ctlArgs[0] == 3);
    CHECK(Run200(270) == 0);
    CHECK(LogHas("SetWantedLevelNoDrop"));
    Field<int32>(g_wanted, 0x2C) = 4;
    CHECK(Run200(271) == 0 && ctlCompare == 1);
    CHECK(Run200(272) == 0);
    CHECK(ctlArgs[0] == 0);
    // death/arrest
    Reset();
    g_params[0] = 1;
    CHECK(Run200(273) == 0);
    CHECK(g_script.DeatharrestCheckEnabled == 1);
    g_params[0] = 2;
    CHECK(Run200(273) == 0);
    CHECK(g_script.DeatharrestCheckEnabled == 0);
    g_script.DoneDeatharrest = 1;
    CHECK(Run200(274) == 0 && ctlCompare == 1);
    // grant ammo
    Reset();
    g_params[0] = PedHandle(1);
    g_params[1] = 22;
    g_params[2] = 500;
    CHECK(Run200(276) == 0);
    CHECK(LogHas("GrantAmmo") && ctlArgs[0] == 22 &&
          ctlArgs[1] == 500);
    CHECK(ctlPtr == Ped(1));
    // player byte / ped state / vehicle flag / horn
    Reset();
    Field<uint8>(CWorld::Players, 0x118) = 1;
    g_params[0] = 0;
    CHECK(Run200(279) == 0 && ctlCompare == 1);
    Reset();
    Field<int32>(Ped(1), 0x54C) = 0x37;
    g_params[0] = PedHandle(1);
    CHECK(Run200(280) == 0 && ctlCompare == 1);
    Field<int32>(Ped(1), 0x54C) = 0x32;
    CHECK(Run200(280) == 0 && ctlCompare == 0);
    g_params[0] = -1;
    CHECK(Run200(280) == 0 && ctlCompare == 1);
    Reset();
    Field<uint8>(Veh(1), 0x5A) = 0x28;
    g_params[0] = VehHandle(1);
    CHECK(Run200(281) == 0 && ctlCompare == 1);
    Field<uint8>(Veh(1), 0x5A) = 0;
    Field<uint32>(Veh(1), 0x568) = 1u << 30;
    CHECK(Run200(281) == 0 && ctlCompare == 1);
    Field<uint32>(Veh(1), 0x568) = 0;
    CHECK(Run200(281) == 0 && ctlCompare == 0);
    Reset();
    Field<void*>(CWorld::Players, 0) = Ped(0);
    Field<int32>(Ped(0), 0x54C) = 0x32;
    ctlBool = true;
    g_params[0] = 0;
    CHECK(Run200(290) == 0 && ctlCompare == 1);
    Field<int32>(Ped(0), 0x54C) = 0x37;
    CHECK(Run200(290) == 0 && ctlCompare == 0);
    // create char in car
    Reset();
    g_script.IsThisAMissionScript = 1;
    g_params[0] = VehHandle(1);
    g_params[1] = 6;
    g_params[2] = 285;
    CHECK(Run200(297) == 0);
    CHECK(LogHas("CopPed") && ctlArgs[6] == 2);
    CHECK(LogHas("TaskProcessPed") && ctlArgs[14] == 1);
    CHECK(ctlPtr == Ped(0));
    CHECK(g_params[0] == PedHandle(0));
    CHECK(Field<uint8>(CleanupEntry(0), 0) == 2);

    if (failures == 0)
        std::printf("test_script0_free: all checks passed\n");
    else
        std::printf("test_script0_free: %d failures\n", failures);
    return failures ? 1 : 0;
}
