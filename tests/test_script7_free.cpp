// Host tests for Script7Free (Control/script7.cpp, 2
// functions: the 1200/1300 opcode handlers; reversed, NOT
// device-verified). Stub practice follows
// tests/test_script6_free.cpp: strong typed stubs where the
// test drives behaviour, data symbols defined here with
// their original mangled names. No libc/libm/std::/new/
// delete/vtable/typeinfo stubs: sqrt/memcpy/memset and
// ::operator new are the real ones.

#undef NDEBUG
#include "../source/game/Core/Script7Free.h"

#include <cmath>
#include <cstddef>
#include <cstdio>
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
static char buf_[256];
#define LOGF(...)                                                  \
    do {                                                           \
        std::snprintf(buf_, sizeof(buf_), __VA_ARGS__);            \
        Log(buf_);                                                 \
    } while (0)

// ---- controllable stub state ----
static std::vector<int32> ctlParams;
static std::size_t ctlParamCursor;
static std::vector<int32> stored;
static int32 compareResult;
static std::vector<std::string> ctlLabels;
static std::size_t ctlLabelCursor;
static int32 varSlot;
static int32 ctlPeek;
static bool ctlBool;
static int32 ctlInt;
static float ctlFloat;
static int16 ctlNodeAreaA, ctlNodeAreaB;
static bool ctlNodeOk;
static int32 ctlAppearance;
static bool ctlCanDelete, ctlWithinArea, ctlLaw, ctlCollided;
static int32 cheatCalls;
static CVector ctlFirePos;
static char ctlText[64];

class CEntity;
class CObject;
class CPed;
class CVehicle;
class CMatrix;
class CTask;
enum eWeaponType : int32;
enum ePedType : int32;
enum eBlipType : int32;
enum eBlipDisplay : int32;
enum eExplosionType : int32;

class CVector2D {
public:
    float x, y;
};
VALIDATE_SIZE(CVector2D, 0x8);
VALIDATE_OFFSET(CVector2D, x, 0x0);
VALIDATE_OFFSET(CVector2D, y, 0x4);

// pathfind.h CNodeAddress: 4 bytes, passed/returned by value
// in one register; only the first int16 is preset to -1 by
// the default ctor inlined at the 1200 handler entry
// (pathfind.h:124, TERAMATI). Member names INFERENSI.
struct CNodeAddress {
    int16 area;
    int16 node;
};
VALIDATE_SIZE(CNodeAddress, 0x4);
VALIDATE_OFFSET(CNodeAddress, area, 0x0);
VALIDATE_OFFSET(CNodeAddress, node, 0x2);

CVector Multiply3x3(const CMatrix& mat, const CVector& vec);
CVector operator*(const CMatrix& mat, const CVector& vec);

class CTask {
public:
    static void* operator new(std::size_t size);
};
class CTaskSimpleDuckToggle {
public:
    explicit CTaskSimpleDuckToggle(int32 arg);
};
class CTaskComplexUseSwatRope {
public:
    explicit CTaskComplexUseSwatRope(int32 rope);
};
class CTaskSimpleStandStill {
public:
    CTaskSimpleStandStill(int32 time, bool a, bool b, float c);
};
class CTaskManager {
public:
    void SetTask(CTask* task, int32 slot, bool arg);
};
class CWeapon {
public:
    CWeapon(eWeaponType type, int32 ammo);
    bool FireInstantHit(CEntity* shooter, CVector* from,
                        CVector* to, CEntity* target,
                        CVector* a, CVector* b, bool c, bool d);
    void AddGunshell(CEntity* entity, const CVector& pos,
                     const CVector2D& dir, float size);
};
class CPed {
public:
    void SetCharCreatedBy(uint8 createdBy);
    void AttachPedToEntity(CEntity* entity, CVector offset,
                           uint16 heading, float angle,
                           eWeaponType weapon);
    void GiveWeapon(eWeaponType weapon, uint32 ammo, bool arg);
    void ClearWeapon(eWeaponType weapon);
    void SetAmmo(eWeaponType weapon, uint32 ammo);
    void SetCurrentWeapon(eWeaponType weapon);
};
class CVehicle {
public:
    int32 GetVehicleAppearance() const;
    bool CanBeDeleted() const;
    bool IsLawEnforcementVehicle() const;
};
class CAutomobile {
public:
    void SetHeliOrientation(float angle);
    void ClearHeliOrientation();
    void TellPlaneToGoToCoors(float x, float y, float z,
                              float a, float b);
    void PopBoot();
    void CloseAllDoors();
};
class CPhysical {
public:
    void SkipPhysics();
    bool GetHasCollidedWith(CEntity* entity);
};
class CPlaceable {
public:
    bool IsWithinArea(float x1, float y1, float x2,
                      float y2) const;
};
class CPlayerInfo {
public:
    void BlowUpRCBuggy(bool arg);
};
class CWorld {
public:
    static float FindGroundZForCoord(float x, float y);
};
class CPathFind {
public:
    void FindNodePairClosestToCoors(CVector pos, uint8 type,
                                    CNodeAddress* outA,
                                    CNodeAddress* outB,
                                    float* outDist, float a,
                                    float b, bool c, bool d,
                                    bool e);
    CVector FindNodeCoorsForScript(CNodeAddress node,
                                   bool* outOk);
    CNodeAddress FindNthNodeClosestToCoors(
        CVector pos, uint8 type, float radius, bool a, bool b,
        int32 nth, bool c, bool d, CNodeAddress* out);
};
class CRadar {
public:
    static int32 GetActualBlipArrayIndex(int32 index);
    static int32 SetShortRangeCoordBlip(eBlipType type,
                                        CVector pos,
                                        uint32 arg,
                                        eBlipDisplay display,
                                        char* name);
    static void SetBlipSprite(int32 blip, int32 sprite);
};
class CPickups {
public:
    static int32 ModelForWeapon(eWeaponType weapon);
    static int32 GetActualPickupIndex(int32 index);
    static int32 GenerateNewOne(CVector pos, uint32 model,
                                uint8 type, uint32 a, uint32 b,
                                bool c, char* text);
};
class CPopulation {
public:
    static CPed* AddPed(ePedType type, uint32 model,
                        const CVector& pos, bool arg);
    static CPed* AddPedInCar(CVehicle* vehicle, bool driver,
                             int32 a, int32 b, bool c, bool d);
};
class CStreaming {
public:
    static void RemoveBuildingsNotInArea(int32 area);
    static void RequestModel(int32 model, int32 flags);
    static void SetMissionDoesntRequireModel(int32 model);
};
class CAnimManager {
public:
    static int32 GetAnimationBlockIndex(const char* name);
    static void* GetAnimationBlock(const char* name);
};
class CScriptResourceManager {
public:
    void AddToResourceManager(int32 index, uint32 type,
                              CRunningScript* script);
    bool RemoveFromResourceManager(int32 index, uint32 type,
                                   CRunningScript* script);
};
class CRoadBlocks {
public:
    static void RegisterScriptRoadBlock(CVector a, CVector b,
                                        bool arg);
    static void ClearScriptRoadBlocks();
};
class CColStore {
public:
    static void RequestCollision(const CVector& pos, int32 area);
};
class CTimeCycle {
public:
    static void StartExtraColour(int32 colour, bool arg);
    static void StopExtraColour(bool arg);
};
class CSetPieces {
public:
    static void AddOne(uint8 type, CVector2D a, CVector2D b,
                       CVector2D c, CVector2D d, CVector2D e,
                       CVector2D f);
};
class COnscreenTimer {
public:
    void AddCounter(uint32 var, uint16 index, char* text,
                    uint16 arg);
};
class CAEPedSpeechAudioEntity {
public:
    static void SetCJMood(int16 mood, uint32 arg, int16 a,
                          int16 b, int16 c);
};
class CCoronas {
public:
    static void RegisterCorona(
        unsigned long long id, CEntity* entity, uint8 r, uint8 g,
        uint8 b,
        uint8 a, const CVector& pos, float size, float range,
        uint8 c, uint8 d, uint8 e, uint8 f, uint8 g2,
        float h, bool i, float j, bool k, float l, bool m,
        bool n);
};
class CRopes {
public:
    static int32 CreateRopeForSwatPed(const CVector& pos);
};
class CTheScripts {
public:
    static void ClearSpaceForMissionEntity(const CVector& pos,
                                           CEntity* entity);
};
class CMissionCleanup {
public:
    void AddEntityToList(int32 handle, uint8 type);
};
class CPedScriptedTaskRecord {
public:
    static int32 GetVacantSlot();
};
class CPedScriptedTaskRecordData {
public:
    void Set(CPed* ped, int32 type, const CTask* task);
};
class CText {
public:
    char* Get(const char* key);
    void LoadMissionText(char* name);
};
class CHud {
public:
    static void SetHelpMessage(const char* key,
                               uint16* text, bool a, bool b,
                               bool c, uint32 d);
};
class CMessages {
public:
    static void AddToPreviousBriefArray(const char* key,
                                        uint16* text, int32 a,
                                        int32 b, int32 c,
                                        int32 d, int32 e,
                                        int32 f, uint16* g);
};
class CKeyGen {
public:
    static uint32 GetUppercaseKey(const char* text);
};
class CAudioEngine {
public:
    int8 GetCurrentRadioStationID();
    void ReportWeaponEvent(int32 event, eWeaponType weapon,
                           CPhysical* physical);
};
class CMBlur {
public:
    static void ClearDrunkBlur();
};
class CExplosion {
public:
    static void AddExplosion(CEntity* a, CEntity* b,
                             eExplosionType type, CVector pos,
                             uint32 c, uint8 d, float e,
                             uint8 f);
};


// ---- data symbols (original mangled names) ----
int32 g_scriptParams[64] asm("ScriptParams");
alignas(16) char g_thePaths[256] asm("ThePaths");
alignas(16) char g_theText[256] asm("TheText");
alignas(16) char g_audioEngine[256] asm("AudioEngine");
uint16 g_miProperty asm("MI_PICKUP_PROPERTY") = 111;
uint16 g_miForSale asm("MI_PICKUP_PROPERTY_FORSALE") = 222;

struct PoolView {
    uint8* objects;
    uint8* flags;
    int32 size;
};
alignas(16) static char pedObjects[4 * 0x9C8];
alignas(16) static char vehicleObjects[4 * 0xC68];
alignas(16) static char objectObjects[4 * 0x220];
static uint8 pedFlags[4], vehicleFlags[4], objectFlags[4];
static PoolView pedPool{reinterpret_cast<uint8*>(pedObjects),
                        pedFlags, 4};
static PoolView vehiclePool{
    reinterpret_cast<uint8*>(vehicleObjects), vehicleFlags, 4};
static PoolView objectPool{
    reinterpret_cast<uint8*>(objectObjects), objectFlags, 4};
void* g_pedPoolPtr asm("_ZN6CPools11ms_pPedPoolE") = &pedPool;
void* g_vehiclePoolPtr asm("_ZN6CPools15ms_pVehiclePoolE") =
    &vehiclePool;
void* g_objectPoolPtr asm("_ZN6CPools14ms_pObjectPoolE") =
    &objectPool;

alignas(16) char g_players[4 * 0x1D8] asm("_ZN6CWorld7PlayersE");
uint8 g_playerInFocus asm("_ZN6CWorld13PlayerInFocusE");
int32 g_currArea asm("_ZN5CGame8currAreaE");
uint8 g_disableRemote
    asm("_ZN8CVehicle33bDisableRemoteDetonationOnContactE");
alignas(16) char g_resourceMgr[256]
    asm("_ZN11CTheScripts21ScriptResourceManagerE");
alignas(16) char g_missionCleanUp[256]
    asm("_ZN11CTheScripts14MissionCleanUpE");
uint8 g_displayHelp
    asm("_ZN11CTheScripts31bDisplayNonMiniGameHelpMessagesE");
uint8 g_miniGameInProgress
    asm("_ZN11CTheScripts19bMiniGameInProgressE");
uint8 g_addBriefs
    asm("_ZN11CTheScripts31bAddNextMessageToPreviousBriefsE");
int32 g_totalMissionPeds asm("_ZN11CPopulation20ms_nTotalMissionPedsE");
uint8 g_compsToUse[8] asm("_ZN17CVehicleModelInfo13ms_compsToUseE");
int32 g_maxWanted asm("_ZN7CWanted18MaximumWantedLevelE");
alignas(16) char g_onscnTimer[256]
    asm("_ZN12CUserDisplay10OnscnTimerE");
alignas(16) char g_scriptedTasks[8 * 0x28]
    asm("_ZN22CPedScriptedTaskRecord16ms_scriptedTasksE");
uint8 g_cutsceneSkipped
    asm("_ZN12CCutsceneMgr21ms_wasCutsceneSkippedE");
uint32 g_timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
float g_timeStep asm("_ZN6CTimer12ms_fTimeStepE");
CVector g_hunterGunPos asm("_ZN11CAutomobile15vecHunterGunPosE");
void (*g_cheatFunctions[128])()
    asm("_ZN6CCheat17m_aCheatFunctionsE");
uint8 g_cheatsActive[128] asm("_ZN6CCheat15m_aCheatsActiveE");

template <typename T>
static T& Field(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}
static char* PedBuf(int i) { return pedObjects + i * 0x9C8; }
static char* VehicleBuf(int i) {
    return vehicleObjects + i * 0xC68;
}
static char* ObjectBuf(int i) { return objectObjects + i * 0x220; }
static int32 PedHandle(int i) { return (i << 8) | pedFlags[i]; }
static int32 VehicleHandle(int i) {
    return (i << 8) | vehicleFlags[i];
}
static int32 ObjectHandle(int i) {
    return (i << 8) | objectFlags[i];
}
alignas(16) static char intelBuf[256];
alignas(16) static char matBuf[256];
alignas(16) static char blockBuf[256];
alignas(16) static char clothesBuf[256];
static void CheatFn() { cheatCalls++; }

// ---- CRunningScript stubs ----
void CRunningScript::CollectParameters(int16 count) {
    LOGF("Collect %d", count);
    for (int i = 0; i < count; i++)
        g_scriptParams[i] = ctlParams[ctlParamCursor++];
}
void CRunningScript::StoreParameters(int16 count) {
    LOGF("Store %d", count);
    stored.assign(g_scriptParams, g_scriptParams + count);
}
void CRunningScript::UpdateCompareFlag(uint8 result) {
    compareResult = result;
    LOGF("Compare %d", result);
}
int32* CRunningScript::GetPointerToScriptVariable(uint8 arg) {
    LOGF("GetVar %d", arg);
    return &varSlot;
}
int32 CRunningScript::CollectNextParameterWithoutIncreasingPC() {
    Log("CollectNext");
    return ctlPeek;
}
void CRunningScript::ReadTextLabelFromScript(char* out,
                                             uint8 length) {
    LOGF("ReadLabel %d", length);
    std::strncpy(out, ctlLabels[ctlLabelCursor++].c_str(),
                 length);
}
uint16 CRunningScript::GetIndexOfGlobalVariable() {
    Log("GetIndex");
    return static_cast<uint16>(ctlInt);
}
void CRunningScript::LocateObjectCommand(int32 commandId) {
    LOGF("LocateObject %d", commandId);
}
void CRunningScript::ObjectInAreaCheckCommand(int32 commandId) {
    LOGF("ObjectInArea %d", commandId);
}
void CRunningScript::GivePedScriptedTask(int32 handle, CTask*,
                                         int32 priority) {
    LOGF("GiveTask %d %d", handle, priority);
}

// ---- other stubs ----
CVector Multiply3x3(const CMatrix&, const CVector& vec) {
    Log("Multiply3x3");
    return CVector(vec.x + 1, vec.y + 2, vec.z + 3);
}
CVector operator*(const CMatrix&, const CVector& vec) {
    Log("MatMul");
    return CVector(vec.x * 2, vec.y * 2, vec.z * 2);
}
void* CTask::operator new(std::size_t size) {
    LOGF("TaskNew %zu", size);
    return ::operator new(size);
}
CTaskSimpleDuckToggle::CTaskSimpleDuckToggle(int32 arg) {
    LOGF("DuckToggle %d", arg);
}
CTaskComplexUseSwatRope::CTaskComplexUseSwatRope(int32 rope) {
    LOGF("SwatRope %d", rope);
}
CTaskSimpleStandStill::CTaskSimpleStandStill(int32 time, bool a,
                                             bool b, float c) {
    LOGF("StandStill %d %d %d %.1f", time, a, b, c);
}
void CTaskManager::SetTask(CTask* task, int32 slot, bool arg) {
    LOGF("SetTask %p %d %d", static_cast<void*>(task), slot, arg);
}
CWeapon::CWeapon(eWeaponType type, int32 ammo) {
    LOGF("Weapon %d %d", type, ammo);
}
bool CWeapon::FireInstantHit(CEntity*, CVector* from, CVector*,
                             CEntity*, CVector*, CVector*, bool c,
                             bool d) {
    ctlFirePos = *from;
    LOGF("Fire %d %d", c, d);
    return true;
}
void CWeapon::AddGunshell(CEntity*, const CVector&,
                          const CVector2D& dir, float size) {
    LOGF("Gunshell %.2f %.2f %.3f", dir.x, dir.y, size);
}
void CPed::SetCharCreatedBy(uint8 v) { LOGF("CreatedBy %d", v); }
void CPed::AttachPedToEntity(CEntity* e, CVector off, uint16 h,
                             float angle, eWeaponType w) {
    LOGF("Attach %p %.1f %.1f %.1f %d %.3f %d",
         static_cast<void*>(e), off.x, off.y, off.z, h, angle, w);
}
void CPed::GiveWeapon(eWeaponType w, uint32 ammo, bool a) {
    LOGF("GiveWeapon %d %u %d", w, ammo, a);
}
void CPed::ClearWeapon(eWeaponType w) {
    LOGF("ClearWeapon %d", w);
}
void CPed::SetAmmo(eWeaponType w, uint32 ammo) {
    LOGF("SetAmmo %d %u", w, ammo);
}
void CPed::SetCurrentWeapon(eWeaponType w) {
    LOGF("SetCurrentWeapon %d", w);
}
int32 CVehicle::GetVehicleAppearance() const {
    Log("Appearance");
    return ctlAppearance;
}
bool CVehicle::CanBeDeleted() const { return ctlCanDelete; }
bool CVehicle::IsLawEnforcementVehicle() const { return ctlLaw; }
void CAutomobile::SetHeliOrientation(float a) {
    LOGF("SetHeli %.4f", a);
}
void CAutomobile::ClearHeliOrientation() { Log("ClearHeli"); }
void CAutomobile::TellPlaneToGoToCoors(float a, float b, float c,
                                       float d, float e) {
    LOGF("TellPlane %.1f %.1f %.1f %.1f %.1f", a, b, c, d, e);
}
void CAutomobile::PopBoot() { Log("PopBoot"); }
void CAutomobile::CloseAllDoors() { Log("CloseAllDoors"); }
void CPhysical::SkipPhysics() { Log("SkipPhysics"); }
bool CPhysical::GetHasCollidedWith(CEntity* e) {
    LOGF("Collided %p", static_cast<void*>(e));
    return ctlCollided;
}
bool CPlaceable::IsWithinArea(float a, float b, float c,
                              float d) const {
    LOGF("WithinArea %.1f %.1f %.1f %.1f", a, b, c, d);
    return ctlWithinArea;
}
void CPlayerInfo::BlowUpRCBuggy(bool a) {
    LOGF("BlowUpRC %d", a);
}
float CWorld::FindGroundZForCoord(float x, float y) {
    LOGF("GroundZ %.1f %.1f", x, y);
    return ctlFloat;
}
void CPathFind::FindNodePairClosestToCoors(
    CVector pos, uint8 type, CNodeAddress* a, CNodeAddress* b,
    float* dist, float f1, float f2, bool c, bool d, bool e) {
    LOGF("NodePair %.1f %.1f %.1f %d %.1f %.1f %d %d %d", pos.x,
         pos.y, pos.z, type, f1, f2, c, d, e);
    a->area = ctlNodeAreaA;
    b->area = ctlNodeAreaB;
    *dist = 7.5f;
}
CVector CPathFind::FindNodeCoorsForScript(CNodeAddress node,
                                          bool* ok) {
    LOGF("NodeCoors %d %p", node.area, static_cast<void*>(ok));
    if (ok)
        *ok = ctlNodeOk;
    return CVector(node.area, 20, 30);
}
CNodeAddress CPathFind::FindNthNodeClosestToCoors(
    CVector pos, uint8 type, float radius, bool a, bool b,
    int32 nth, bool c, bool d, CNodeAddress* out) {
    LOGF("NthNode %.1f %.1f %.1f %d %.3f %d %d %d %d %d %p",
         pos.x, pos.y, pos.z, type, radius, a, b, nth, c, d,
         static_cast<void*>(out));
    return CNodeAddress{5, 6};
}
int32 CRadar::GetActualBlipArrayIndex(int32 i) {
    LOGF("ActualBlip %d", i);
    return 99;
}
int32 CRadar::SetShortRangeCoordBlip(eBlipType type, CVector pos,
                                     uint32 arg,
                                     eBlipDisplay display,
                                     char* name) {
    LOGF("CoordBlip %d %.1f %.1f %.1f %u %d %s", type, pos.x,
         pos.y, pos.z, arg, display, name);
    return 4242;
}
void CRadar::SetBlipSprite(int32 blip, int32 sprite) {
    LOGF("BlipSprite %d %d", blip, sprite);
}
int32 CPickups::ModelForWeapon(eWeaponType w) {
    LOGF("ModelForWeapon %d", w);
    return w + 1000;
}
int32 CPickups::GetActualPickupIndex(int32 i) {
    LOGF("ActualPickup %d", i);
    return 77;
}
int32 CPickups::GenerateNewOne(CVector pos, uint32 model,
                               uint8 type, uint32 a, uint32 b,
                               bool c, char* text) {
    LOGF("GeneratePickup %.1f %.1f %.1f %u %d %u %u %d %s", pos.x,
         pos.y, pos.z, model, type, a, b, c, text);
    return 555;
}
CPed* CPopulation::AddPed(ePedType type, uint32 model,
                          const CVector& pos, bool a) {
    LOGF("AddPed %d %u %.1f %.1f %.1f %d", type, model, pos.x,
         pos.y, pos.z, a);
    return reinterpret_cast<CPed*>(PedBuf(1));
}
CPed* CPopulation::AddPedInCar(CVehicle* v, bool driver, int32 a,
                               int32 b, bool c, bool d) {
    LOGF("AddPedInCar %p %d %d %d %d %d",
         static_cast<void*>(v), driver, a, b, c, d);
    return reinterpret_cast<CPed*>(PedBuf(2));
}
void CStreaming::RemoveBuildingsNotInArea(int32 area) {
    LOGF("RemoveBuildings %d", area);
}
void CStreaming::RequestModel(int32 model, int32 flags) {
    LOGF("RequestModel %d %d", model, flags);
}
void CStreaming::SetMissionDoesntRequireModel(int32 model) {
    LOGF("DoesntRequire %d", model);
}
int32 CAnimManager::GetAnimationBlockIndex(const char* name) {
    LOGF("AnimIndex %s", name);
    return ctlInt;
}
void* CAnimManager::GetAnimationBlock(const char* name) {
    LOGF("AnimBlock %s", name);
    return blockBuf;
}
void CScriptResourceManager::AddToResourceManager(
    int32 index, uint32 type, CRunningScript*) {
    LOGF("AddResource %d %u", index, type);
}
bool CScriptResourceManager::RemoveFromResourceManager(
    int32 index, uint32 type, CRunningScript*) {
    LOGF("RemoveResource %d %u", index, type);
    return ctlBool;
}
void CRoadBlocks::RegisterScriptRoadBlock(CVector a, CVector b,
                                          bool arg) {
    LOGF("RoadBlock %.1f %.1f %.1f %.1f %.1f %.1f %d", a.x, a.y,
         a.z, b.x, b.y, b.z, arg);
}
void CRoadBlocks::ClearScriptRoadBlocks() { Log("ClearRoadBlocks"); }
void CColStore::RequestCollision(const CVector& pos, int32 area) {
    LOGF("RequestCollision %.1f %.1f %.1f %d", pos.x, pos.y,
         pos.z, area);
}
void CTimeCycle::StartExtraColour(int32 c, bool a) {
    LOGF("StartExtra %d %d", c, a);
}
void CTimeCycle::StopExtraColour(bool a) {
    LOGF("StopExtra %d", a);
}
void CSetPieces::AddOne(uint8 type, CVector2D a, CVector2D b,
                        CVector2D c, CVector2D d, CVector2D e,
                        CVector2D f) {
    LOGF("SetPiece %d %.1f %.1f %.1f %.1f %.1f %.1f %.1f %.1f "
         "%.1f %.1f %.1f %.1f",
         type, a.x, a.y, b.x, b.y, c.x, c.y, d.x, d.y, e.x, e.y,
         f.x, f.y);
}
void COnscreenTimer::AddCounter(uint32 var, uint16 index,
                                char* text, uint16 arg) {
    LOGF("AddCounter %u %d %s %d", var, index, text, arg);
}
void CAEPedSpeechAudioEntity::SetCJMood(int16 mood, uint32 arg,
                                        int16 a, int16 b,
                                        int16 c) {
    LOGF("CJMood %d %u %d %d %d", mood, arg, a, b, c);
}
void CCoronas::RegisterCorona(unsigned long long id, CEntity* e,
                              uint8 r, uint8 g, uint8 b, uint8 a,
                              const CVector& pos, float size,
                              float range, uint8 c, uint8 d,
                              uint8 e2, uint8 f, uint8 g2,
                              float h, bool i, float j, bool k,
                              float l, bool m, bool n) {
    LOGF("Corona %llu %p %d %d %d %d %.1f %.1f %.1f %.1f %.1f "
         "%d %d %d %d %d %.2f %d %.2f %d %.1f %d %d",
         id, static_cast<void*>(e), r, g, b, a, pos.x, pos.y,
         pos.z, size, range, c, d, e2, f, g2, h, i, j, k, l, m,
         n);
}
int32 CRopes::CreateRopeForSwatPed(const CVector& pos) {
    LOGF("CreateRope %.1f %.1f %.1f", pos.x, pos.y, pos.z);
    return 31;
}
void CTheScripts::ClearSpaceForMissionEntity(const CVector& pos,
                                             CEntity* e) {
    LOGF("ClearSpace %.1f %.1f %.1f %p", pos.x, pos.y, pos.z,
         static_cast<void*>(e));
}
void CMissionCleanup::AddEntityToList(int32 handle, uint8 type) {
    LOGF("CleanupAdd %d %d", handle, type);
}
int32 CPedScriptedTaskRecord::GetVacantSlot() {
    Log("VacantSlot");
    return 3;
}
void CPedScriptedTaskRecordData::Set(CPed* ped, int32 type,
                                     const CTask* task) {
    LOGF("ScriptedTaskSet %p %d %p", static_cast<void*>(ped),
         type, static_cast<const void*>(task));
}
char* CText::Get(const char* key) {
    LOGF("TextGet %s", key);
    return ctlText;
}
void CText::LoadMissionText(char* name) {
    LOGF("LoadMissionText %s", name);
}
void CHud::SetHelpMessage(const char* key, uint16* text, bool a,
                          bool b, bool c, uint32 d) {
    LOGF("HelpMessage %s %p %d %d %d %u", key,
         static_cast<void*>(text), a, b, c, d);
}
void CMessages::AddToPreviousBriefArray(const char* key,
                                        uint16* text, int32 a,
                                        int32 b, int32 c,
                                        int32 d, int32 e,
                                        int32 f, uint16* g) {
    LOGF("BriefArray %s %p %d %d %d %d %d %d %p", key,
         static_cast<void*>(text), a, b, c, d, e, f,
         static_cast<void*>(g));
}
uint32 CKeyGen::GetUppercaseKey(const char* text) {
    LOGF("UppercaseKey %s", text);
    return 0xABCD;
}
int8 CAudioEngine::GetCurrentRadioStationID() {
    Log("RadioStation");
    return static_cast<int8>(ctlInt);
}
void CAudioEngine::ReportWeaponEvent(int32 event,
                                     eWeaponType weapon,
                                     CPhysical* physical) {
    LOGF("WeaponEvent %d %d %p", event, weapon,
         static_cast<void*>(physical));
}
void CMBlur::ClearDrunkBlur() { Log("ClearDrunkBlur"); }
void CExplosion::AddExplosion(CEntity* a, CEntity* b,
                              eExplosionType type, CVector pos,
                              uint32 c, uint8 d, float e,
                              uint8 f) {
    LOGF("Explosion %p %p %d %.1f %.1f %.1f %u %d %.1f %d",
         static_cast<void*>(a), static_cast<void*>(b), type,
         pos.x, pos.y, pos.z, c, d, e, f);
}

// ---- test harness ----
alignas(16) static char scriptBuf[sizeof(CRunningScript)];
static CRunningScript* script;
static int32 FB(float f) {
    int32 i;
    std::memcpy(&i, &f, 4);
    return i;
}
static float StoredF(int i) {
    float f;
    std::memcpy(&f, &stored[i], 4);
    return f;
}
static void Reset() {
    std::memset(scriptBuf, 0, sizeof(scriptBuf));
    script = reinterpret_cast<CRunningScript*>(scriptBuf);
    std::memcpy(script->ScriptName, "TEST\0\0\0\0", 8);
    std::memset(pedObjects, 0, sizeof(pedObjects));
    std::memset(vehicleObjects, 0, sizeof(vehicleObjects));
    std::memset(objectObjects, 0, sizeof(objectObjects));
    std::memset(g_players, 0, sizeof(g_players));
    std::memset(g_scriptParams, 0, sizeof(g_scriptParams));
    std::memset(intelBuf, 0, sizeof(intelBuf));
    std::memset(matBuf, 0, sizeof(matBuf));
    std::memset(blockBuf, 0, sizeof(blockBuf));
    std::memset(clothesBuf, 0, sizeof(clothesBuf));
    for (int i = 0; i < 4; i++)
        pedFlags[i] = vehicleFlags[i] = objectFlags[i] =
            static_cast<uint8>(i + 1);
    pedPool.size = vehiclePool.size = objectPool.size = 4;
    log_.clear();
    ctlParams.clear();
    ctlParamCursor = 0;
    ctlLabels.clear();
    ctlLabelCursor = 0;
    stored.clear();
    compareResult = -1;
    varSlot = 0;
    ctlPeek = 0;
    ctlBool = false;
    ctlInt = 0;
    ctlFloat = 10.0f;
    ctlNodeAreaA = ctlNodeAreaB = 0;
    ctlNodeOk = true;
    ctlAppearance = 0;
    ctlCanDelete = ctlWithinArea = ctlLaw = ctlCollided = false;
    cheatCalls = 0;
    g_playerInFocus = 0;
    g_currArea = 0;
    g_disableRemote = 0;
    g_displayHelp = g_miniGameInProgress = g_addBriefs = 0;
    g_totalMissionPeds = 0;
    g_maxWanted = 6;
    g_cutsceneSkipped = 0;
    g_timerMs = 0;
    g_timeStep = 0.5f;
    g_hunterGunPos = CVector(1, 2, 3);
    std::memset(g_cheatsActive, 0, sizeof(g_cheatsActive));
    std::memset(g_cheatFunctions, 0, sizeof(g_cheatFunctions));
    std::strcpy(ctlText, "TEXT");
}
static int8 Run1200(int32 op) {
    return script->ProcessCommands1200To1299(op);
}
static int8 Run1300(int32 op) {
    return script->ProcessCommands1300To1399(op);
}

extern "C" int wave_br_script7free_anchor;
int main() {
    if (wave_br_script7free_anchor != 1) return 99;
    // Dispatch contract.
    Reset();
    CHECK(Run1200(1199) == -1);
    CHECK(Run1200(1300) == -1);
    for (int op : {1212, 1214, 1215, 1223, 1269, 1287, 1291,
                   1299})
        CHECK(Run1200(op) == 0);
    for (int op : {1218, 1219, 1222, 1225, 1226, 1227, 1228,
                   1229, 1231, 1236, 1244, 1246, 1256, 1260,
                   1266, 1267, 1270, 1275, 1277, 1279, 1282,
                   1284, 1285, 1292, 1293, 1296, 1297})
        CHECK(Run1200(op) == -1);
    CHECK(log_.empty());
    Reset();
    CHECK(Run1300(1300) == -1); // dispatch starts at 1301
    CHECK(Run1300(1398) == -1);
    for (int op : {1301, 1313, 1314, 1315, 1316, 1317, 1344,
                   1349, 1352, 1355, 1357, 1361, 1362, 1366,
                   1367, 1371, 1385})
        CHECK(Run1300(op) == 0);
    for (int op : {1302, 1311, 1312, 1319, 1320, 1321, 1322,
                   1323, 1325, 1330, 1341, 1346, 1347, 1348,
                   1350, 1353, 1363, 1364, 1368, 1369, 1370,
                   1372, 1378, 1383, 1387, 1391, 1393, 1395})
        CHECK(Run1300(op) == -1);
    CHECK(log_.empty());

    // 1200-1207 compare-variable family.
    Reset(); varSlot = 10; ctlParams = {5};
    CHECK(Run1200(1200) == 0 && compareResult == 1);
    CHECK(LogHas("GetVar 2"));
    Reset(); varSlot = 10; ctlParams = {10};
    Run1200(1201); CHECK(compareResult == 0);
    CHECK(LogHas("GetVar 1"));
    Reset(); varSlot = 10; ctlParams = {11};
    Run1200(1202); CHECK(compareResult == 1);
    Reset(); varSlot = 10; ctlParams = {10};
    Run1200(1203); CHECK(compareResult == 0);
    Reset(); varSlot = 10; ctlParams = {10};
    Run1200(1204); CHECK(compareResult == 1);
    Reset(); varSlot = 9; ctlParams = {10};
    Run1200(1205); CHECK(compareResult == 0);
    Reset(); varSlot = 10; ctlParams = {10};
    Run1200(1206); CHECK(compareResult == 1);
    Reset(); varSlot = 11; ctlParams = {10};
    Run1200(1207); CHECK(compareResult == 0);

    // 1208 weapon slot.
    Reset();
    Field<int32>(PedBuf(1), 0x710 + 2 * 0x20) = 30;
    Field<int32>(PedBuf(1), 0x710 + 2 * 0x20 + 0xC) = 99;
    ctlParams = {PedHandle(1), 2};
    Run1200(1208);
    CHECK(stored.size() == 3 && stored[0] == 30 &&
          stored[1] == 99 && stored[2] == 1030);

    // 1209 node pair success / failures.
    Reset(); ctlNodeAreaA = 11; ctlNodeAreaB = 22;
    ctlParams = {FB(1), FB(2), FB(3), FB(4), FB(5)};
    Run1200(1209);
    CHECK(compareResult == 1 && stored.size() == 7);
    CHECK_F(StoredF(0), 11); CHECK_F(StoredF(3), 22);
    CHECK_F(StoredF(6), 7.5f);
    CHECK(LogHas("NodePair 1.0 2.0 3.0 0 4.0 5.0 1 1 0"));
    Reset(); ctlNodeAreaA = -1;
    ctlParams = {FB(1), FB(2), FB(3), FB(4), FB(5)};
    Run1200(1209);
    CHECK(compareResult == 0 && stored[6] == 0);
    Reset(); ctlNodeAreaA = 11; ctlNodeOk = false;
    ctlParams = {FB(1), FB(2), FB(3), FB(4), FB(5)};
    Run1200(1209);
    CHECK(compareResult == 0 && stored[0] == 0);
    CHECK_F(StoredF(6), 7.5f); // distance kept on 2nd failure

    // 1210 velocity + 0.22 field.
    Reset();
    Field<void*>(VehicleBuf(1), 0x18) = matBuf;
    Field<float>(matBuf, 0x10) = 60;
    Field<float>(matBuf, 0x14) = 120;
    Field<float>(matBuf, 0x18) = 180;
    Field<void*>(VehicleBuf(1), 0x4A8) = blockBuf;
    Field<uint8>(blockBuf, 0xCF) = 2;
    ctlParams = {VehicleHandle(1), FB(30)};
    Run1200(1210);
    CHECK_F(Field<float>(VehicleBuf(1), 0x68), 30);
    CHECK_F(Field<float>(VehicleBuf(1), 0x70), 90);
    CHECK_F(Field<float>(VehicleBuf(1), 0xA68), 0.22f);
    Reset();
    Field<void*>(VehicleBuf(1), 0x18) = matBuf;
    Field<void*>(VehicleBuf(1), 0x4A8) = blockBuf;
    Field<uint8>(blockBuf, 0xCF) = 2;
    Field<int32>(VehicleBuf(1), 0x734) = 5;
    ctlParams = {VehicleHandle(1), FB(30)};
    Run1200(1210);
    CHECK_F(Field<float>(VehicleBuf(1), 0xA68), 0);

    // 1211, 1213, 1216, 1217.
    Reset(); ctlParams = {7};
    Run1200(1211);
    CHECK(g_currArea == 7 && LogHas("RemoveBuildings 7"));
    Reset(); ctlParams = {VehicleHandle(1), 1};
    Run1200(1213);
    CHECK(Field<uint64>(VehicleBuf(1), 0x568) == 0x8000000ull);
    ctlParams = {VehicleHandle(1), 0}; ctlParamCursor = 0;
    Run1200(1213);
    CHECK(Field<uint64>(VehicleBuf(1), 0x568) == 0);
    Reset();
    ctlParams = {FB(1), FB(2), FB(3), FB(4), FB(5), FB(6), 1};
    Run1200(1216);
    CHECK(LogHas("RoadBlock 1.0 2.0 3.0 4.0 5.0 6.0 1"));
    Reset(); Run1200(1217); CHECK(LogHas("ClearRoadBlocks"));

    // 1220 offset position.
    Reset();
    Field<void*>(PedBuf(1), 0x18) = matBuf;
    Field<CVector>(matBuf, 0x30) = CVector(10, 20, 30);
    ctlParams = {PedHandle(1), FB(1), FB(2), FB(3)};
    Run1200(1220);
    CHECK_F(StoredF(0), 12); CHECK_F(StoredF(1), 24);
    CHECK_F(StoredF(2), 36);

    // 1221 bit50 clear-and-report.
    Reset();
    Field<uint64>(PedBuf(1), 0x584) = 1ull << 50;
    ctlParams = {PedHandle(1)};
    Run1200(1221);
    CHECK(compareResult == 1);
    CHECK(Field<uint64>(PedBuf(1), 0x584) == 0);
    Reset(); ctlParams = {PedHandle(1)};
    Run1200(1221); CHECK(compareResult == 0);
    Reset(); ctlParams = {-1};
    Run1200(1221); CHECK(compareResult == 0);

    // 1224 appearance 5/3.
    Reset();
    Field<uint8>(PedBuf(1), 0x585) = 1;
    Field<void*>(PedBuf(1), 0x708) = VehicleBuf(1);
    ctlAppearance = 3; ctlParams = {PedHandle(1)};
    Run1200(1224); CHECK(compareResult == 1);
    Reset(); ctlAppearance = 5; ctlParams = {PedHandle(1)};
    Run1200(1224); CHECK(compareResult == 0); // not in vehicle

    // 1230 / 1392 blips (discarded peek, constant uint arg).
    Reset(); ctlPeek = 44;
    ctlParams = {FB(1), FB(2), FB(-200), 9};
    Run1200(1230);
    CHECK(LogHas("ActualBlip 44"));
    CHECK(LogHas("CoordBlip 4 1.0 2.0 10.0 5 3 TEST"));
    CHECK(LogHas("BlipSprite 4242 9"));
    CHECK(stored[0] == 4242);
    Reset(); ctlPeek = 45;
    ctlParams = {FB(1), FB(2), FB(3), 8};
    Run1300(1392);
    CHECK(LogHas("CoordBlip 5 1.0 2.0 3.0 2 3 TEST"));
    CHECK(stored[0] == 4242);

    // 1232 heli orientation wrap; 1233; 1234.
    Reset(); ctlParams = {VehicleHandle(1), FB(-90)};
    Run1200(1232); CHECK(LogHas("SetHeli 0.0000"));
    Reset(); ctlParams = {VehicleHandle(1), FB(270)};
    Run1200(1232); CHECK(LogHas("SetHeli 6.2832"));
    Reset(); ctlParams = {VehicleHandle(1), FB(-270)};
    Run1200(1232); CHECK(LogHas("SetHeli 3.1416"));
    Reset(); ctlParams = {VehicleHandle(1)};
    Run1200(1233); CHECK(LogHas("ClearHeli"));
    Reset();
    ctlParams = {VehicleHandle(1), FB(1), FB(2), FB(3), FB(4),
                 FB(5)};
    Run1200(1234);
    CHECK(LogHas("TellPlane 1.0 2.0 3.0 4.0 5.0"));

    // 1235 nth node.
    Reset();
    ctlParams = {FB(1), FB(2), FB(-200), 4};
    Run1200(1235);
    CHECK(LogHas("NthNode 1.0 2.0 10.0 0 999999.875 0 1 3 0 0"));
    CHECK(compareResult == 1);
    CHECK_F(StoredF(0), 5); CHECK_F(StoredF(2), 10);
    Reset(); ctlNodeOk = false;
    ctlParams = {FB(1), FB(2), FB(3), 1};
    Run1200(1235);
    CHECK(compareResult == 0 && stored[0] == 0);
    CHECK_F(StoredF(2), 3);

    // 1237 corona.
    Reset();
    script->PCPointer = reinterpret_cast<uint8*>(0x1000);
    ctlParams = {FB(1), FB(2), FB(3), FB(4), 5, 6, 7, 8, 9};
    Run1200(1237);
    CHECK(LogHas("Corona"));
    CHECK(LogHas("7 8 9 255 1.0 2.0 3.0 4.0 150.0 5 6 1 0 0 "
                 "0.00 0 0.20 0 15.0 0 0"));

    // 1238-1245, 1247-1252.
    Reset(); ctlParams = {0};
    Run1200(1238); CHECK(g_disableRemote == 1);
    Reset(); ctlParams = {PedHandle(1), 1};
    Run1200(1239);
    CHECK(Field<uint32>(PedBuf(1), 0x64) == 0x2000);
    Reset(); ctlParams = {PedHandle(1), 1};
    Run1200(1240);
    CHECK(Field<uint64>(PedBuf(1), 0x584) == (1ull << 52));
    Reset(); ctlParams = {ObjectHandle(1), 1};
    Run1200(1241);
    CHECK(Field<uint32>(ObjectBuf(1), 0x64) == 0x10000000);
    Reset(); Field<uint8>(ObjectBuf(1), 0xE9) = 3;
    ctlParams = {ObjectHandle(1)};
    Run1200(1242); CHECK(compareResult == 1);
    Reset(); g_playerInFocus = 1;
    Run1200(1243); CHECK(LogHas("BlowUpRC 0"));
    Reset(); Field<float>(PedBuf(1), 0x6B4) = 42.9f;
    ctlParams = {PedHandle(1)};
    Run1200(1245); CHECK(stored[0] == 42);
    Reset(); ctlParams = {VehicleHandle(1), 1};
    Run1200(1247);
    CHECK(Field<uint64>(VehicleBuf(1), 0x568) == 0x10000000ull);
    Reset(); ctlParams = {VehicleHandle(1), 0x123};
    Run1200(1248);
    CHECK(Field<uint8>(VehicleBuf(1), 0x50D) == 0x23);
    Reset(); ctlParams = {VehicleHandle(1)};
    Run1200(1249); CHECK(LogHas("PopBoot"));
    Reset(); ctlParams = {1, 2};
    CHECK(Run1200(1250) == 0 && LogHas("Collect 2"));
    Reset(); ctlParams = {9, 3, 4};
    Run1200(1251); CHECK(LogHas("CJMood 3 4 -1 -1 -1"));
    Reset(); g_currArea = 6;
    ctlParams = {FB(1), FB(2)};
    Run1200(1252);
    CHECK(LogHas("RequestCollision 1.0 2.0 0.0 6"));

    // 1253-1255, 1257-1265.
    Reset(); Run1200(1254); CHECK(LogHas("LocateObject 1254"));
    Reset(); Field<uint32>(ObjectBuf(1), 0x64) = 0x100;
    ctlParams = {ObjectHandle(1)};
    Run1200(1255); CHECK(compareResult == 1);
    Reset(); ctlParams = {-1};
    Run1200(1255); CHECK(compareResult == 0);
    Reset(); Run1200(1258); CHECK(LogHas("ObjectInArea 1258"));
    Reset(); ctlParams = {77, 5};
    Run1200(1259);
    CHECK(LogHas("TaskNew 24") && LogHas("DuckToggle 5"));
    CHECK(LogHas("GiveTask 77 1259"));
    Reset(); ctlInt = 12; ctlLabels = {"ANIM"};
    Run1200(1261);
    CHECK(LogHas("RequestModel 25587 4"));
    CHECK(LogHas("AddResource 12 1"));
    Reset(); Field<uint8>(blockBuf, 0x10) = 1;
    ctlLabels = {"ANIM"};
    Run1200(1262); CHECK(compareResult == 1);
    Reset(); ctlInt = -1; ctlLabels = {"ANIM"};
    Run1200(1263); CHECK(!LogHas("RemoveResource"));
    Reset(); ctlInt = 12; ctlBool = true; ctlLabels = {"ANIM"};
    Run1200(1263);
    CHECK(LogHas("RemoveResource 12 1"));
    CHECK(LogHas("DoesntRequire 25587"));
    Reset(); Field<uint32>(PedBuf(1), 0x28) = 1u << 18;
    ctlParams = {PedHandle(1)};
    Run1200(1264); CHECK(compareResult == 1);
    Reset(); ctlParams = {VehicleHandle(1)};
    Run1200(1265); CHECK(compareResult == 0);

    // 1268 attach, 1271 counter, 1272 set piece.
    Reset();
    ctlParams = {PedHandle(1), ObjectHandle(1), FB(1), FB(2),
                 FB(3), 90, FB(180), 30};
    Run1200(1268);
    CHECK(LogHas("Attach"));
    CHECK(LogHas("1.0 2.0 3.0 90 3.142 30"));
    Reset(); ctlInt = 0x12345; ctlLabels = {"KEY"};
    ctlParams = {55, 3};
    Run1200(1271);
    CHECK(LogHas("TextGet KEY"));
    CHECK(LogHas("AddCounter 55 9029 KEY 2"));
    Reset();
    ctlParams = {2, FB(1), FB(2), FB(3), FB(4), FB(5), FB(6),
                 FB(7), FB(8), FB(9), FB(10), FB(11), FB(12)};
    Run1200(1272);
    CHECK(LogHas("SetPiece 2 1.0 2.0 3.0 4.0 5.0 6.0 7.0 8.0 "
                 "9.0 10.0 11.0 12.0"));

    // 1273, 1274, 1276, 1278 (vtable), 1280, 1281.
    Reset(); ctlParams = {5, 1};
    Run1200(1273); CHECK(LogHas("StartExtra 4 1"));
    Reset(); ctlParams = {0};
    Run1200(1274); CHECK(LogHas("StopExtra 0"));
    Reset();
    for (int i = 0; i < 6; i++)
        Field<int32>(g_players + 0x1D8, 0x154 + i * 4) = 100 + i;
    ctlParams = {1};
    Run1200(1276);
    CHECK(stored.size() == 6 && stored[0] == 100 &&
          stored[5] == 105);
    CHECK(Field<int32>(g_players + 0x1D8, 0x154) == 0);
    Reset();
    static void* vtable[0x40];
    static int32 vtableValue;
    static bool vtableArg;
    vtable[0x168 / 8] = reinterpret_cast<void*>(
        +[](void*, int32 v, bool a) {
            vtableValue = v;
            vtableArg = a;
        });
    Field<void*>(VehicleBuf(1), 0) = vtable;
    Field<int32>(VehicleBuf(1), 0x734) = 9;
    ctlParams = {VehicleHandle(1), 3};
    Run1200(1278);
    CHECK(vtableValue == 1 && vtableArg);
    CHECK(g_scriptParams[1] == 1);
    Reset();
    Field<void*>(VehicleBuf(1), 0) = vtable;
    Field<int32>(VehicleBuf(1), 0x734) = 8;
    ctlParams = {VehicleHandle(1), 3};
    Run1200(1278);
    CHECK(vtableValue == 3 && g_scriptParams[1] == 3);
    Reset();
    Field<void*>(g_players, 0x10) = clothesBuf;
    Field<uint32>(clothesBuf, 2 * 4 + 0x28) = 0xABCD;
    ctlLabels = {"SHIRT"};
    ctlParams = {0, 2};
    Run1200(1280); CHECK(compareResult == 1);
    Reset(); ctlParams = {1, 5};
    Run1200(1281);
    CHECK(Field<uint8>(g_players + 0x1D8, 0x18F) == 1);

    // 1283 swat rope ped (mission script).
    Reset();
    script->IsThisAMissionScript = 1;
    Field<void*>(PedBuf(1), 0x538) = intelBuf;
    Field<CVector>(PedBuf(1), 0x08) = CVector(7, 8, 9);
    Field<uint64>(PedBuf(1), 0x584) = 0x80000000ull;
    ctlParams = {4, 100, FB(1), FB(2), FB(3)};
    Run1200(1283);
    CHECK(LogHas("CreateRope 1.0 2.0 3.0"));
    CHECK(LogHas("AddPed 4 100 1.0 2.0 3.0 1"));
    CHECK(LogHas("SwatRope 31"));
    CHECK(LogHas("ScriptedTaskSet"));
    CHECK(LogHas("StandStill 999999 1 0 8.0"));
    CHECK(LogHas("ClearSpace 7.0 8.0 9.0"));
    CHECK(Field<uint64>(PedBuf(1), 0x584) == 0);
    CHECK(Field<uint64>(PedBuf(1), 0x28) == 0x40000ull);
    CHECK(g_totalMissionPeds == 1);
    CHECK(stored[0] == PedHandle(1));
    CHECK(LogHas("CleanupAdd"));

    // 1286, 1288-1290, 1294, 1295, 1298.
    Reset(); ctlParams = {9, 0x123, 0x45};
    Run1200(1286);
    CHECK(g_compsToUse[0] == 0x23 && g_compsToUse[1] == 0x45);
    Reset(); ctlParams = {VehicleHandle(1)};
    Run1200(1288); CHECK(LogHas("CloseAllDoors"));
    Reset();
    ctlParams = {FB(0), FB(0), FB(3), FB(4)};
    Run1200(1289); CHECK_F(StoredF(0), 5);
    Reset();
    ctlParams = {FB(0), FB(0), FB(0), FB(2), FB(3), FB(6)};
    Run1200(1290); CHECK_F(StoredF(0), 7);
    Reset();
    ctlParams = {ObjectHandle(1), VehicleHandle(2)};
    Run1200(1294);
    CHECK(Field<void*>(ObjectBuf(1), 0x180) == VehicleBuf(2));
    Reset(); Run1200(1295); CHECK(stored[0] == 6);
    Reset(); g_displayHelp = 1; g_addBriefs = 1;
    ctlLabels = {"HELP"};
    Run1200(1298);
    CHECK(LogHas("HelpMessage HELP"));
    CHECK(LogHas("BriefArray HELP"));
    CHECK(g_addBriefs == 1);
    Reset(); g_miniGameInProgress = 1; ctlLabels = {"HELP"};
    Run1200(1298);
    CHECK(!LogHas("HelpMessage"));
    CHECK(g_addBriefs == 1); // set even when skipped
    Reset(); script->bIsThisAMiniGameScript = 1;
    g_miniGameInProgress = 1; ctlLabels = {"HELP"};
    Run1200(1298); CHECK(LogHas("HelpMessage HELP"));

    // 1303/1304 property pickups.
    Reset(); ctlPeek = 66; ctlLabels = {"PROP"};
    ctlParams = {FB(1), FB(2), FB(-200)};
    Run1300(1303);
    CHECK(LogHas("ActualPickup 66"));
    CHECK(LogHas("GeneratePickup 1.0 2.0 10.5 111 17 0 0 0 "
                 "PROP"));
    CHECK(stored[0] == 555);
    Reset(); ctlLabels = {"PROP"};
    ctlParams = {FB(1), FB(2), FB(3), 5000};
    Run1300(1304);
    CHECK(LogHas("GeneratePickup 1.0 2.0 3.0 222 18 5000 0 0 "
                 "PROP"));

    // 1305 freeze vehicle.
    Reset();
    Field<uint32>(VehicleBuf(1), 0x64) = 0xFFFF;
    Field<float>(VehicleBuf(1), 0x68) = 1;
    ctlParams = {VehicleHandle(1), 1};
    Run1300(1305);
    CHECK(LogHas("SkipPhysics"));
    CHECK_F(Field<float>(VehicleBuf(1), 0x68), 0);
    Reset(); Field<uint32>(VehicleBuf(1), 0x64) = 0xFFFF;
    ctlParams = {VehicleHandle(1), 0};
    Run1300(1305);
    CHECK(Field<uint32>(VehicleBuf(1), 0x64) ==
          (0xFFFF & ~0x200Cu));
    CHECK(!LogHas("SkipPhysics"));

    // 1306-1309 targeting comparisons.
    Reset();
    Field<void*>(PedBuf(1), 0x940) = PedBuf(2);
    ctlParams = {PedHandle(1), PedHandle(2)};
    Run1300(1306); CHECK(compareResult == 1);
    Reset();
    Field<void*>(PedBuf(1), 0x940) = VehicleBuf(1);
    Field<uint8>(PedBuf(2), 0x585) = 1;
    Field<void*>(PedBuf(2), 0x708) = VehicleBuf(1);
    ctlParams = {PedHandle(1), PedHandle(2)};
    Run1300(1306); CHECK(compareResult == 1);
    Reset(); ctlParams = {-1, PedHandle(2)};
    Run1300(1306); CHECK(compareResult == 0);
    Reset();
    Field<void*>(PedBuf(1), 0x940) = VehicleBuf(1);
    ctlParams = {PedHandle(1), VehicleHandle(1)};
    Run1300(1307); CHECK(compareResult == 1);
    Reset();
    Field<void*>(VehicleBuf(1), 0x698) = PedBuf(2);
    ctlParams = {VehicleHandle(1), PedHandle(2)};
    Run1300(1308); CHECK(compareResult == 1);
    Reset();
    Field<void*>(VehicleBuf(1), 0x698) = PedBuf(2);
    Field<uint8>(PedBuf(2), 0x5A) = 3;
    ctlParams = {VehicleHandle(1), -1};
    Run1300(1308); CHECK(compareResult == 1);
    Reset();
    Field<void*>(VehicleBuf(1), 0x698) = VehicleBuf(2);
    ctlParams = {VehicleHandle(1), VehicleHandle(2)};
    Run1300(1309); CHECK(compareResult == 1);
    Reset();
    Field<void*>(VehicleBuf(1), 0x698) = PedBuf(2);
    Field<uint8>(PedBuf(2), 0x5A) = 2;
    ctlParams = {VehicleHandle(1), -1};
    Run1300(1309); CHECK(compareResult == 1);

    // 1310 radio, 1318, 1324.
    Reset(); ctlInt = 5;
    Run1300(1310); CHECK(stored[0] == 4);
    Reset(); ctlParams = {PedHandle(1), 1};
    Run1300(1318);
    CHECK(Field<uint64>(PedBuf(1), 0x584) == (1ull << 55));
    Reset(); ctlParams = {1, 0x100};
    Run1300(1324);
    CHECK(Field<uint8>(g_players + 0x1D8, 0x5C) == 0);
    CHECK(Field<uint8>(g_players + 0x1D8, 0x5D) == 0);
    CHECK(LogHas("ClearDrunkBlur"));
    Reset(); ctlParams = {1, 5};
    Run1300(1324);
    CHECK(Field<uint8>(g_players + 0x1D8, 0x5C) == 5);
    CHECK(!LogHas("ClearDrunkBlur"));

    // 1342 find vehicle backwards.
    Reset();
    vehicleFlags[3] = 0x84; // free slot skipped
    ctlAppearance = 2;
    ctlCanDelete = true;
    ctlWithinArea = true;
    Field<int16>(VehicleBuf(2), 0x32) = 400;
    Field<int16>(VehicleBuf(1), 0x32) = 401;
    ctlParams = {FB(0), FB(0), FB(10), FB(10), 401};
    Run1300(1342);
    CHECK(stored[0] == VehicleHandle(1));
    CHECK(Field<uint64>(VehicleBuf(1), 0x568) == 0x20000ull);
    Reset(); ctlAppearance = 2; ctlCanDelete = true;
    ctlWithinArea = true;
    ctlParams = {FB(0), FB(0), FB(10), FB(10), -1};
    Run1300(1342);
    CHECK(stored[0] == VehicleHandle(3)); // any model, last
    Reset(); vehiclePool.size = 0;
    ctlParams = {FB(0), FB(0), FB(10), FB(10), -1};
    Run1300(1342); CHECK(stored[0] == -1);

    // 1343 inverted flag, 1360 inverted flags.
    Reset(); ctlParams = {VehicleHandle(1), 1};
    Run1300(1343);
    CHECK(Field<uint64>(VehicleBuf(1), 0x568) == 0);
    Reset(); ctlParams = {VehicleHandle(1), 0};
    Run1300(1343);
    CHECK(Field<uint64>(VehicleBuf(1), 0x568) == 0x80000000ull);
    Reset(); ctlParams = {ObjectHandle(1), 0};
    Run1300(1360);
    CHECK(Field<uint32>(ObjectBuf(1), 0x64) == 0x2004);
    Reset(); Field<uint32>(ObjectBuf(1), 0x64) = 0xFFFF;
    ctlParams = {ObjectHandle(1), 1};
    Run1300(1360);
    CHECK(Field<uint32>(ObjectBuf(1), 0x64) ==
          (0xFFFF & ~0x2004u));

    // 1345 hunter gun.
    Reset();
    g_timerMs = 1000;
    Field<uint32>(VehicleBuf(1), 0x65C) = 0;
    Field<void*>(VehicleBuf(1), 0x18) = matBuf;
    Field<float>(VehicleBuf(1), 0x68) = 2;
    Field<float>(VehicleBuf(1), 0x6C) = 4;
    Field<float>(VehicleBuf(1), 0x70) = 6;
    ctlParams = {VehicleHandle(1)};
    Run1300(1345);
    CHECK(LogHas("Weapon 38 5000"));
    CHECK(LogHas("Fire 0 1"));
    CHECK_F(ctlFirePos.x, 3); // 2*1 + 0.5*2
    CHECK_F(ctlFirePos.y, 6);
    CHECK_F(ctlFirePos.z, 9);
    CHECK(LogHas("Gunshell 0.00 0.10 0.025"));
    CHECK(LogHas("WeaponEvent 149 38"));
    CHECK(Field<uint32>(VehicleBuf(1), 0x65C) == 1000);
    Reset(); g_timerMs = 100;
    Field<uint32>(VehicleBuf(1), 0x65C) = 0;
    ctlParams = {VehicleHandle(1)};
    Run1300(1345); CHECK(!LogHas("Fire"));

    // 1351, 1354, 1356, 1358, 1359, 1365.
    Reset(); ctlCollided = true;
    ctlParams = {PedHandle(1), VehicleHandle(1)};
    Run1300(1351); CHECK(compareResult == 1);
    Reset();
    Field<uint8>(PedBuf(1), 0x585) = 1;
    Field<void*>(PedBuf(1), 0x708) = VehicleBuf(2);
    ctlCollided = true;
    ctlParams = {PedHandle(1), VehicleHandle(1)};
    Run1300(1351);
    CHECK(compareResult == 1);
    Reset(); ctlParams = {PedHandle(1), 1};
    Run1300(1354);
    CHECK(Field<uint64>(PedBuf(1), 0x584) == (1ull << 58));
    Reset(); ctlLabels = {"MISSION"};
    Run1300(1356); CHECK(LogHas("LoadMissionText MISSION"));
    Reset(); Field<void*>(PedBuf(1), 0x940) = PedBuf(2);
    ctlParams = {PedHandle(1)};
    Run1300(1358);
    CHECK(Field<void*>(PedBuf(1), 0x940) == nullptr);
    Reset(); Field<void*>(VehicleBuf(1), 0x698) = PedBuf(2);
    ctlParams = {VehicleHandle(1)};
    Run1300(1359);
    CHECK(Field<void*>(VehicleBuf(1), 0x698) == nullptr);
    Reset(); ctlParams = {PedHandle(1), 30};
    Run1300(1365); CHECK(LogHas("ClearWeapon 30"));

    // 1373-1377.
    Reset(); ctlParams = {1, 1};
    Run1300(1373);
    CHECK(Field<uint8>(g_players + 0x1D8, 0x18A) == 1);
    Reset();
    Field<void*>(g_players, 0) = PedBuf(1);
    Field<uint8>(g_players, 0x18B) = 200;
    ctlParams = {0, 100};
    Run1300(1374);
    CHECK(Field<uint8>(g_players, 0x18B) == 44); // uint8 wrap
    CHECK_F(Field<float>(PedBuf(1), 0x6AC), 44);
    Reset();
    Field<void*>(g_players, 0) = PedBuf(1);
    Field<uint8>(g_players, 0x18C) = 10;
    ctlParams = {0, 5};
    Run1300(1375);
    CHECK_F(Field<float>(PedBuf(1), 0x6B4), 15);
    Reset();
    script->IsThisAMissionScript = 1;
    Field<void*>(PedBuf(2), 0x538) = intelBuf;
    ctlParams = {VehicleHandle(1)};
    Run1300(1376);
    CHECK(LogHas("AddPedInCar"));
    CHECK(LogHas("SetTask"));
    CHECK(stored[0] == PedHandle(2));
    CHECK(g_totalMissionPeds == 1);
    CHECK(LogHas("CleanupAdd"));
    Reset(); ctlParams = {VehicleHandle(1), 2};
    Run1300(1377);
    CHECK(LogHas("AddPedInCar"));
    CHECK(stored[0] == PedHandle(2));
    CHECK(!LogHas("CleanupAdd"));

    // 1379 weapon give / ammo top-up.
    Reset();
    Field<void*>(g_players, 0) = PedBuf(1);
    Field<uint8>(PedBuf(1), 0x585) = 1;
    Field<int32>(PedBuf(1), 0x7B0) = 0;
    Field<int32>(PedBuf(1), 0x8D0) = 0x37;
    Field<int8>(PedBuf(1), 0x8DC) = 2;
    Field<int32>(PedBuf(1), 2 * 0x20 + 0x730) = 44;
    ctlParams = {0, 500};
    Run1300(1379);
    CHECK(LogHas("GiveWeapon 28 500 1"));
    CHECK(Field<int32>(PedBuf(1), 0x8D0) == 44);
    CHECK(LogHas("SetCurrentWeapon 28"));
    Reset();
    Field<void*>(g_players, 0) = PedBuf(1);
    Field<uint8>(PedBuf(1), 0x585) = 1;
    Field<int32>(PedBuf(1), 0x7B0) = 30;
    Field<int32>(PedBuf(1), 0x7BC) = 10;
    ctlParams = {0, 500};
    Run1300(1379); CHECK(LogHas("SetAmmo 30 500"));
    Reset();
    Field<void*>(g_players, 0) = PedBuf(1);
    Field<uint8>(PedBuf(1), 0x585) = 1;
    Field<int32>(PedBuf(1), 0x7B0) = 30;
    Field<int32>(PedBuf(1), 0x7BC) = 600;
    ctlParams = {0, 500};
    Run1300(1379); CHECK(!LogHas("SetAmmo"));

    // 1380-1382, 1384, 1386, 1388-1390.
    Reset(); Field<uint8>(VehicleBuf(1), 0x4EA) = 0x39;
    ctlParams = {VehicleHandle(1)};
    Run1300(1380);
    CHECK(Field<uint8>(VehicleBuf(1), 0x4EA) == 0x39);
    Reset(); Field<uint8>(VehicleBuf(1), 0x4EA) = 10;
    ctlParams = {VehicleHandle(1)};
    Run1300(1380);
    CHECK(Field<uint8>(VehicleBuf(1), 0x4EA) == 0x3A);
    Reset();
    ctlParams = {FB(1), FB(2), FB(3), 7};
    Run1300(1381);
    CHECK(LogHas("Explosion"));
    CHECK(LogHas("7 1.0 2.0 3.0 0 0 -1.0 0"));
    Reset(); ctlParams = {ObjectHandle(1), 0x123};
    Run1300(1382);
    CHECK(Field<uint8>(ObjectBuf(1), 0x4B) == 0x23);
    Reset(); ctlParams = {PedHandle(1), 1};
    Run1300(1384);
    CHECK(Field<uint64>(PedBuf(1), 0x584) == (1ull << 60));
    Reset(); g_cutsceneSkipped = 1;
    Run1300(1386); CHECK(compareResult == 1);
    Reset();
    Field<uint8>(PedBuf(1), 0x585) = 1;
    Field<void*>(PedBuf(1), 0x708) = VehicleBuf(1);
    Field<uint16>(VehicleBuf(1), 0x32) = 0x1AE;
    ctlLaw = true;
    ctlParams = {PedHandle(1)};
    Run1300(1388); CHECK(compareResult == 0);
    Reset();
    Field<uint8>(PedBuf(1), 0x585) = 1;
    Field<void*>(PedBuf(1), 0x708) = VehicleBuf(1);
    Field<uint16>(VehicleBuf(1), 0x32) = 400;
    ctlLaw = true;
    ctlParams = {PedHandle(1)};
    Run1300(1388); CHECK(compareResult == 1);
    Reset(); ctlParams = {PedHandle(1)};
    Run1300(1389); CHECK(compareResult == 1);
    Reset(); ctlParams = {-1};
    Run1300(1389); CHECK(compareResult == 0);
    Reset(); ctlParams = {VehicleHandle(1)};
    Run1300(1390); CHECK(compareResult == 1);

    // 1394 cheat, 1396, 1397.
    Reset(); g_cheatsActive[0x63] = 1; ctlParams = {0};
    Run1300(1394); CHECK(g_cheatsActive[0x63] == 0);
    Reset(); g_cheatFunctions[0x63] = &CheatFn;
    ctlParams = {1};
    Run1300(1394); CHECK(cheatCalls == 1);
    Reset(); ctlParams = {1};
    Run1300(1394); CHECK(g_cheatsActive[0x63] == 1);
    Reset();
    Field<uint32>(VehicleBuf(1), 0x64) = 0xFFFF;
    Field<uint8>(VehicleBuf(1), 0xE8) = 9;
    ctlParams = {VehicleHandle(1), 0};
    Run1300(1396);
    CHECK(Field<uint32>(VehicleBuf(1), 0x64) ==
          (0xFFFF & ~0x2004u));
    CHECK(Field<uint8>(VehicleBuf(1), 0xE8) == 0);
    Reset(); ctlParams = {VehicleHandle(1), 1};
    Run1300(1396);
    CHECK(Field<uint32>(VehicleBuf(1), 0x64) == 0x2004);
    Reset(); ctlParams = {PedHandle(1), 1};
    Run1300(1397);
    CHECK(Field<uint32>(PedBuf(1), 0x64) == 0x2000);

    if (failures == 0)
        std::printf("test_script7_free: all checks passed\n");
    return failures ? 1 : 0;
}
