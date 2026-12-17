// Host tests for Script4Free (Control/script4.cpp, 2
// functions: the 800/900 opcode handlers; reversed, NOT
// device-verified). Stub practice follows
// tests/test_script3_free.cpp: strong typed stubs where the
// test drives behaviour, data symbols defined here with their
// original mangled names. No libc/libm/std::/new/delete/
// vtable/typeinfo stubs: strcmp/strcasecmp/strncpy/strlen/
// atan2f/fminf/fmaxf are the real ones. CollectParameters is a
// no-op stub: tests preset ScriptParams directly.

#undef NDEBUG
#include "../source/game/Core/Script4Free.h"

#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

class CBox;
class CEntity;
class CObject;
class CPed;
class CVehicle;
class CTaskUtilityLineUpPedWithCar;
struct RpClump;
enum eBlipDisplay : int32;
enum eBlipType : int32;
enum ePedPieceTypes : int32;
enum ePedType : int32;
enum eSaveTypes : int32;
enum eWeaponType : int32;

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
static int LogCount(const char* sub) {
    int n = 0;
    for (auto& s : log_)
        if (s.find(sub) != std::string::npos)
            n++;
    return n;
}

// ---- controllable stub state ----
static int32 ctlCollectN, ctlStoreN, ctlCompare, ctlPeek;
static std::string ctlLabel;
static bool ctlBool;
static int32 ctlInt, ctlModel, ctlGarage;
static float ctlFloat, ctlGround;
static CVector ctlVec;
static CVector ctlNodeVec;
static void* ctlPtr;
static uint16 ctlText16[64];
static int16 ctlCount;
static CEntity* ctlEntities[16];
static float ctlFArgs[16];
static int32 ctlIArgs[16];
static char ctlStr[128];
alignas(16) static uint8 ctlAlloc[65536];
static std::size_t ctlAllocOff;
static void* ctlAllocSizes[16];
static int ctlAllocCount;

template <typename T>
static T& Field(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}

// ---- data globals (original mangled names) ----
int32 g_params[64] asm("ScriptParams");
alignas(16) char g_theCamera[0x228 * 20] asm("TheCamera");
alignas(16) char g_theText[256] asm("TheText");
alignas(16) char g_audioEngine[256] asm("AudioEngine");
alignas(16) char g_thePaths[256] asm("ThePaths");
alignas(16) char g_rsGlobal[64] asm("RsGlobal");
alignas(16) char g_fireManager[256] asm("gFireManager");
alignas(16) char g_mobileMenu[256] asm("gMobileMenu");
uint8 g_playerPedVisible asm("gPlayerPedVisible");
int32 g_isOddJob asm("IsOddJob");
int32 g_missionReplaySetting asm("missionReplaySetting");

struct PoolView {
    uint8* objects;
    uint8* flags;
    int32 size;
};
static PoolView g_pedPool, g_vehiclePool, g_objectPool;
PoolView* g_pedPoolPtr asm("_ZN6CPools11ms_pPedPoolE") = &g_pedPool;
PoolView* g_vehiclePoolPtr asm("_ZN6CPools15ms_pVehiclePoolE") =
    &g_vehiclePool;
PoolView* g_objectPoolPtr asm("_ZN6CPools14ms_pObjectPoolE") =
    &g_objectPool;

alignas(16) char g_players[0x1D8 * 4] asm("_ZN6CWorld7PlayersE");
uint8 g_playerInFocus asm("_ZN6CWorld13PlayerInFocusE");
uint8 g_processCutsceneOnly asm("_ZN6CWorld20bProcessCutsceneOnlyE");
void* g_modelInfoPtrs[512] asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
alignas(16) char g_onscnTimer[512]
    asm("_ZN12CUserDisplay10OnscnTimerE");
alignas(16) char g_garages[0xF4 * 4] asm("_ZN8CGarages8aGaragesE");
uint8 g_respraysAreFree asm("_ZN8CGarages15RespraysAreFreeE");
uint8 g_introTextIsActiveHack
    asm("_ZN12CCutsceneMgr21IntroTextIsActiveHackE");
int32 g_totalMissionPeds asm("_ZN11CPopulation20ms_nTotalMissionPedsE");
float g_pedDensityMultiplier
    asm("_ZN11CPopulation20PedDensityMultiplierE");
alignas(16) char g_appropriateLoadedCars[256]
    asm("_ZN11CPopulation23m_AppropriateLoadedCarsE");
int32 g_numRandomCars asm("_ZN8CCarCtrl13NumRandomCarsE");
uint8 g_disableStreaming asm("_ZN10CStreaming19ms_disableStreamingE");
uint16 g_itemToFlash asm("_ZN4CHud13m_ItemToFlashE");
void* g_widgets[200] asm("_ZN15CTouchInterface10m_pWidgetsE");
uint32 g_timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
uint16 g_numIntroTextLines
    asm("_ZN11CTheScripts31NumberOfIntroTextLinesThisFrameE");
alignas(16) char g_introTextLines[0x44 * 100]
    asm("_ZN11CTheScripts14IntroTextLinesE");
uint16 g_numIntroRectangles
    asm("_ZN11CTheScripts32NumberOfIntroRectanglesThisFrameE");
alignas(16) char g_introRectangles[0x3C * 100]
    asm("_ZN11CTheScripts15IntroRectanglesE");
alignas(16) char g_missionCleanUp[256]
    asm("_ZN11CTheScripts14MissionCleanUpE");
alignas(16) char g_usedObjectArray[0x1C * 16]
    asm("_ZN11CTheScripts15UsedObjectArrayE");
alignas(16) char g_stuckCars[256] asm("_ZN11CTheScripts9StuckCarsE");
uint8 g_addNextBriefs
    asm("_ZN11CTheScripts31bAddNextMessageToPreviousBriefsE");
alignas(16) char g_scriptSphereArray[0x18 * 20]
    asm("_ZN11CTheScripts17ScriptSphereArrayE");
void* g_invisibilityArray[20]
    asm("_ZN11CTheScripts24InvisibilitySettingArrayE");
alignas(16) char g_buildingSwapArray[0x10 * 30]
    asm("_ZN11CTheScripts17BuildingSwapArrayE");
alignas(16) char g_scriptSprites[8 * 16]
    asm("_ZN11CTheScripts13ScriptSpritesE");
CRunningScript* g_pActiveScripts
    asm("_ZN11CTheScripts14pActiveScriptsE");
uint8 g_miniGameInProgress
    asm("_ZN11CTheScripts19bMiniGameInProgressE");
uint8 g_displayHelp
    asm("_ZN11CTheScripts31bDisplayNonMiniGameHelpMessagesE");

// ---- stub classes (signatures mirror Script4Free.cpp) ----
class CEntity {
    void UpdateRwFrame();
    float GetDistanceFromCentreOfMassToBaseOfModel();
};
void CEntity::UpdateRwFrame() { Log("UpdateRwFrame"); }
float CEntity::GetDistanceFromCentreOfMassToBaseOfModel() {
        Log("GetDistanceFromCentreOfMassToBaseOfModel");
        return ctlFloat;
    }

static void* AllocStub(std::size_t size) {
    ctlAllocSizes[ctlAllocCount++] =
        reinterpret_cast<void*>(size);
    void* p = ctlAlloc + ctlAllocOff;
    ctlAllocOff += (size + 15) & ~std::size_t(15);
    return p;
}
class CPed {
    static void* operator new(std::size_t size);
    void SetCharCreatedBy(uint8 a);
    bool IsPlayer() const;
    bool OurPedCanSeeThisEntity(CEntity* e, bool a);
    void SetWeaponLockOnTarget(CEntity* e);
};
void* CPed::operator new(std::size_t size) {
        Log("CPed::operator new");
        return AllocStub(size);
    }
void CPed::SetCharCreatedBy(uint8 a) {
        Log("SetCharCreatedBy");
        ctlIArgs[0] = a;
    }
bool CPed::IsPlayer() const {
        Log("IsPlayer");
        return ctlBool;
    }
bool CPed::OurPedCanSeeThisEntity(CEntity* e, bool a) {
        Log("OurPedCanSeeThisEntity");
        ctlPtr = e;
        ctlIArgs[0] = a;
        return ctlBool;
    }
void CPed::SetWeaponLockOnTarget(CEntity* e) {
        Log("SetWeaponLockOnTarget");
        ctlPtr = e;
    }

class CVehicle {
    static void* operator new(std::size_t size);
    int32 GetVehicleAppearance() const;
    bool CanBeDeleted() const;
    void SetVehicleCreatedBy(int32 a, bool b);
};
void* CVehicle::operator new(std::size_t size) {
        Log("CVehicle::operator new");
        return AllocStub(size);
    }
int32 CVehicle::GetVehicleAppearance() const {
        Log("GetVehicleAppearance");
        return Field<int32>(const_cast<CVehicle*>(this), 0x700);
    }
bool CVehicle::CanBeDeleted() const {
        Log("CanBeDeleted");
        return Field<uint8>(const_cast<CVehicle*>(this), 0x704) != 0;
    }
void CVehicle::SetVehicleCreatedBy(int32 a, bool b) {
        Log("SetVehicleCreatedBy");
        ctlIArgs[0] = a;
        ctlIArgs[1] = b;
    }

class CObject {
    void SetObjectTargettable(uint8 a);
};
void CObject::SetObjectTargettable(uint8 a) {
        Log("SetObjectTargettable");
        ctlIArgs[0] = a;
    }

class CBuilding {
    void ReplaceWithNewModel(int32 model);
};
void CBuilding::ReplaceWithNewModel(int32 model) {
        Log("ReplaceWithNewModel");
        ctlIArgs[0] = model;
    }

class CCivilianPed {
    CCivilianPed(ePedType type, uint32 model);
};
CCivilianPed::CCivilianPed(ePedType type, uint32 model) {
        Log("CCivilianPed");
        ctlIArgs[0] = type;
        ctlIArgs[1] = static_cast<int32>(model);
    }

class CMonsterTruck {
public:
    CMonsterTruck(int32 model, uint8 createdBy);
};
CMonsterTruck::CMonsterTruck(int32 model, uint8 createdBy) {
    Log("CMonsterTruck");
    ctlIArgs[0] = model;
    ctlIArgs[1] = createdBy;
}
class CQuadBike {
public:
    CQuadBike(int32 model, uint8 createdBy);
};
CQuadBike::CQuadBike(int32 model, uint8 createdBy) {
    Log("CQuadBike");
    ctlIArgs[0] = model;
    ctlIArgs[1] = createdBy;
}
class CHeli {
public:
    CHeli(int32 model, uint8 createdBy);
};
CHeli::CHeli(int32 model, uint8 createdBy) {
    Log("CHeli");
    ctlIArgs[0] = model;
    ctlIArgs[1] = createdBy;
}
class CPlane {
public:
    CPlane(int32 model, uint8 createdBy);
};
CPlane::CPlane(int32 model, uint8 createdBy) {
    Log("CPlane");
    ctlIArgs[0] = model;
    ctlIArgs[1] = createdBy;
}
class CBike {
public:
    CBike(int32 model, uint8 createdBy);
};
CBike::CBike(int32 model, uint8 createdBy) {
    Log("CBike");
    ctlIArgs[0] = model;
    ctlIArgs[1] = createdBy;
}
class CBmx {
public:
    CBmx(int32 model, uint8 createdBy);
};
CBmx::CBmx(int32 model, uint8 createdBy) {
    Log("CBmx");
    ctlIArgs[0] = model;
    ctlIArgs[1] = createdBy;
}
class CTrailer {
public:
    CTrailer(int32 model, uint8 createdBy);
};
CTrailer::CTrailer(int32 model, uint8 createdBy) {
    Log("CTrailer");
    ctlIArgs[0] = model;
    ctlIArgs[1] = createdBy;
}
class CAutomobile {
    CAutomobile(int32 model, uint8 a, uint8 b);
};
CAutomobile::CAutomobile(int32 model, uint8 a, uint8 b) {
        Log("CAutomobile");
        ctlIArgs[0] = model;
        ctlIArgs[1] = a;
        ctlIArgs[2] = b;
    }

class CTask {
    static void* operator new(std::size_t size);
};
void* CTask::operator new(std::size_t size) {
        Log("CTask::operator new");
        return AllocStub(size);
    }

class CTaskSimpleStandStill : public CTask {
    CTaskSimpleStandStill(int32 time, bool a, bool b, float c);
};
CTaskSimpleStandStill::CTaskSimpleStandStill(int32 time, bool a, bool b, float c) {
        Log("CTaskSimpleStandStill");
        ctlIArgs[0] = time;
        ctlIArgs[1] = a;
        ctlIArgs[2] = b;
        ctlFArgs[0] = c;
    }

class CTaskManager {
    void SetTask(CTask* task, int32 priority, bool a);
};
void CTaskManager::SetTask(CTask* task, int32 priority, bool a) {
        Log("SetTask");
        ctlPtr = task;
        ctlIArgs[0] = priority;
        ctlIArgs[1] = a;
    }

class CTaskSimpleCarSetPedInAsDriver {
    char _raw[0x38];
    CTaskSimpleCarSetPedInAsDriver(CVehicle* vehicle,
                                   CTaskUtilityLineUpPedWithCar*);
    ~CTaskSimpleCarSetPedInAsDriver();
    bool ProcessPed(CPed* ped);
};
CTaskSimpleCarSetPedInAsDriver::CTaskSimpleCarSetPedInAsDriver(CVehicle* vehicle,
                                   CTaskUtilityLineUpPedWithCar*) {
        Log("CTaskSimpleCarSetPedInAsDriver");
        ctlPtr = vehicle;
    }
CTaskSimpleCarSetPedInAsDriver::~CTaskSimpleCarSetPedInAsDriver() {
        Log("~CTaskSimpleCarSetPedInAsDriver");
    }
bool CTaskSimpleCarSetPedInAsDriver::ProcessPed(CPed* ped) {
        Log("ProcessPed");
        ctlIArgs[0] = Field<uint8>(this, 0x30);
        ctlPtr = ped;
        return true;
    }

class CEvent {
};

class CEventDamage : public CEvent {
    char _raw[0x50];
    CEventDamage(CEntity* e, uint32 time, eWeaponType w,
                 ePedPieceTypes p, uint8 a, bool b, bool c);
    ~CEventDamage();
    bool AffectsPed(CPed*) const;
};
CEventDamage::CEventDamage(CEntity* e, uint32 time, eWeaponType w,
                 ePedPieceTypes p, uint8 a, bool b, bool c) {
        Log("CEventDamage");
        ctlPtr = e;
        ctlIArgs[0] = static_cast<int32>(time);
        ctlIArgs[1] = w;
        ctlIArgs[2] = p;
        ctlIArgs[3] = a;
        ctlIArgs[4] = b;
        ctlIArgs[5] = c;
    }
CEventDamage::~CEventDamage() { Log("~CEventDamage"); }
bool CEventDamage::AffectsPed(CPed*) const {
        Log("AffectsPed");
        return ctlBool;
    }

class CEventGroup {
    CEvent* Add(CEvent& event, bool a);
};
CEvent* CEventGroup::Add(CEvent& event, bool a) {
        Log("CEventGroup::Add");
        ctlIArgs[0] = a;
        ctlIArgs[1] = Field<uint8>(&event, 0x4A);
        return &event;
    }

class CPedDamageResponse {
};

class CPedDamageResponseCalculator {
    CPedDamageResponseCalculator(const CEntity* e, float damage,
                                 eWeaponType w, ePedPieceTypes p,
                                 bool a);
    ~CPedDamageResponseCalculator();
    void ComputeDamageResponse(CPed*, CPedDamageResponse&, bool a);
};
CPedDamageResponseCalculator::CPedDamageResponseCalculator(const CEntity* e, float damage,
                                 eWeaponType w, ePedPieceTypes p,
                                 bool a) {
        Log("CPedDamageResponseCalculator");
        ctlPtr = const_cast<CEntity*>(e);
        ctlFArgs[0] = damage;
        ctlIArgs[0] = w;
        ctlIArgs[1] = p;
        ctlIArgs[2] = a;
    }
CPedDamageResponseCalculator::~CPedDamageResponseCalculator() {
        Log("~CPedDamageResponseCalculator");
    }
void CPedDamageResponseCalculator::ComputeDamageResponse(CPed*, CPedDamageResponse&, bool a) {
        Log("ComputeDamageResponse");
        ctlIArgs[0] = a;
    }

class CPedIntelligence {
    void FlushImmediately(bool a);
};
void CPedIntelligence::FlushImmediately(bool a) {
        Log("FlushImmediately");
        ctlIArgs[0] = a;
    }

class CPedGroup {
};

class CPedGroups {
    static CPedGroup* GetPedsGroup(const CPed*);
};
CPedGroup* CPedGroups::GetPedsGroup(const CPed*) {
        Log("GetPedsGroup");
        return static_cast<CPedGroup*>(ctlPtr);
    }

class CPedGroupMembership {
    bool IsFollower(const CPed*) const;
    void RemoveMember(CPed*);
};
bool CPedGroupMembership::IsFollower(const CPed*) const {
        Log("IsFollower");
        return ctlBool;
    }
void CPedGroupMembership::RemoveMember(CPed*) { Log("RemoveMember"); }

class CMissionCleanup {
    void AddEntityToList(int32 handle, uint8 type);
    void RemoveEntityFromList(int32 handle, uint8 type);
};
void CMissionCleanup::AddEntityToList(int32 handle, uint8 type) {
        Log("AddEntityToList");
        ctlIArgs[0] = handle;
        ctlIArgs[1] = type;
    }
void CMissionCleanup::RemoveEntityFromList(int32 handle, uint8 type) {
        Log("RemoveEntityFromList");
        ctlIArgs[0] = handle;
        ctlIArgs[1] = type;
    }

class CTheScripts {
    static void ClearSpaceForMissionEntity(const CVector& pos,
                                           CEntity* e);
    static void RemoveThisPed(CPed*);
    static void RemoveScriptTextureDictionary();
    static bool IsPlayerOnAMission();
};
void CTheScripts::ClearSpaceForMissionEntity(const CVector& pos,
                                           CEntity* e) {
        Log("ClearSpaceForMissionEntity");
        ctlVec = pos;
        ctlPtr = e;
    }
void CTheScripts::RemoveThisPed(CPed*) { Log("RemoveThisPed"); }
void CTheScripts::RemoveScriptTextureDictionary() {
        Log("RemoveScriptTextureDictionary");
    }
bool CTheScripts::IsPlayerOnAMission() {
        Log("IsPlayerOnAMission");
        return ctlBool;
    }

class CWorld {
    static float FindGroundZForCoord(float x, float y);
    static void Add(CEntity* e);
    static void RemoveReferencesToDeletedObject(CEntity*);
    static int32 FindPlayerSlotWithPedPointer(void*);
    static void StopAllLawEnforcersInTheirTracks();
    static void ClearCarsFromArea(float a, float b, float c,
                                  float d, float e, float f);
    static void ClearExcitingStuffFromArea(const CVector& pos,
                                           float radius, uint8 a);
    static void FindObjectsIntersectingCube(
        const CVector& min, const CVector& max, int16* count,
        int16, CEntity**, bool a, bool b, bool c, bool d, bool e);
    static void FindMissionEntitiesIntersectingCube(
        const CVector& min, const CVector& max, int16* count,
        int16, CEntity**, bool a, bool b, bool c);
    static void FindObjectsOfTypeInRange(
        uint32 model, const CVector& pos, float radius, bool a,
        int16* count, int16, CEntity** entities, bool b, bool c,
        bool d, bool e, bool f);
    static void FindLodOfTypeInRange(uint32 model,
                                     const CVector& pos,
                                     float radius, bool,
                                     int16* count, int16,
                                     CEntity** entities);
    static void FindObjectsIntersectingAngledCollisionBox(
        const CBox&, const CMatrix&, const CVector& pos, float minX,
        float minY, float maxX, float maxY, int16* count, int16,
        CEntity**, bool a, bool b, bool c, bool d, bool e);
};
float CWorld::FindGroundZForCoord(float x, float y) {
        Log("FindGroundZForCoord");
        ctlFArgs[0] = x;
        ctlFArgs[1] = y;
        return ctlGround;
    }
void CWorld::Add(CEntity* e) {
        Log("CWorld::Add");
        ctlPtr = e;
    }
void CWorld::RemoveReferencesToDeletedObject(CEntity*) {
        Log("RemoveReferencesToDeletedObject");
    }
int32 CWorld::FindPlayerSlotWithPedPointer(void*) {
        Log("FindPlayerSlotWithPedPointer");
        return ctlInt;
    }
void CWorld::StopAllLawEnforcersInTheirTracks() {
        Log("StopAllLawEnforcersInTheirTracks");
    }
void CWorld::ClearCarsFromArea(float a, float b, float c,
                                  float d, float e, float f) {
        Log("ClearCarsFromArea");
        ctlFArgs[0] = a; ctlFArgs[1] = b; ctlFArgs[2] = c;
        ctlFArgs[3] = d; ctlFArgs[4] = e; ctlFArgs[5] = f;
    }
void CWorld::ClearExcitingStuffFromArea(const CVector& pos,
                                           float radius, uint8 a) {
        Log("ClearExcitingStuffFromArea");
        ctlVec = pos;
        ctlFArgs[0] = radius;
        ctlIArgs[0] = a;
    }
void CWorld::FindObjectsIntersectingCube(
        const CVector& min, const CVector& max, int16* count,
        int16, CEntity**, bool a, bool b, bool c, bool d, bool e) {
        Log("FindObjectsIntersectingCube");
        ctlFArgs[0] = min.x; ctlFArgs[1] = min.y;
        ctlFArgs[2] = min.z; ctlFArgs[3] = max.x;
        ctlFArgs[4] = max.y; ctlFArgs[5] = max.z;
        ctlIArgs[0] = a; ctlIArgs[1] = b; ctlIArgs[2] = c;
        ctlIArgs[3] = d; ctlIArgs[4] = e;
        *count = ctlCount;
    }
void CWorld::FindMissionEntitiesIntersectingCube(
        const CVector& min, const CVector& max, int16* count,
        int16, CEntity**, bool a, bool b, bool c) {
        Log("FindMissionEntitiesIntersectingCube");
        ctlFArgs[0] = min.x; ctlFArgs[1] = min.y;
        ctlFArgs[2] = min.z; ctlFArgs[3] = max.x;
        ctlFArgs[4] = max.y; ctlFArgs[5] = max.z;
        ctlIArgs[0] = a; ctlIArgs[1] = b; ctlIArgs[2] = c;
        *count = ctlCount;
    }
void CWorld::FindObjectsOfTypeInRange(
        uint32 model, const CVector& pos, float radius, bool a,
        int16* count, int16, CEntity** entities, bool b, bool c,
        bool d, bool e, bool f) {
        Log("FindObjectsOfTypeInRange");
        ctlIArgs[0] = static_cast<int32>(model);
        ctlVec = pos;
        ctlFArgs[0] = radius;
        ctlIArgs[1] = a; ctlIArgs[2] = b; ctlIArgs[3] = c;
        ctlIArgs[4] = d; ctlIArgs[5] = e; ctlIArgs[6] = f;
        *count = ctlCount;
        for (int i = 0; i < ctlCount && i < 16; i++)
            entities[i] = ctlEntities[i];
    }
void CWorld::FindLodOfTypeInRange(uint32 model,
                                     const CVector& pos,
                                     float radius, bool,
                                     int16* count, int16,
                                     CEntity** entities) {
        Log("FindLodOfTypeInRange");
        ctlIArgs[0] = static_cast<int32>(model);
        ctlVec = pos;
        ctlFArgs[0] = radius;
        *count = ctlCount;
        for (int i = 0; i < ctlCount && i < 16; i++)
            entities[i] = ctlEntities[i];
    }
void CWorld::FindObjectsIntersectingAngledCollisionBox(
        const CBox&, const CMatrix&, const CVector& pos, float minX,
        float minY, float maxX, float maxY, int16* count, int16,
        CEntity**, bool a, bool b, bool c, bool d, bool e) {
        Log("FindObjectsIntersectingAngledCollisionBox");
        ctlVec = pos;
        ctlFArgs[0] = minX; ctlFArgs[1] = minY;
        ctlFArgs[2] = maxX; ctlFArgs[3] = maxY;
        ctlIArgs[0] = a; ctlIArgs[1] = b; ctlIArgs[2] = c;
        ctlIArgs[3] = d; ctlIArgs[4] = e;
        *count = ctlCount;
    }

class CCamera {
    void SetZoomValueFollowPedScript(int16 z);
    void SetZoomValueCamStringScript(int16 z);
    void SetCameraDirectlyBehindForFollowPed_CamOnAString();
    void SetCameraDirectlyInFrontForFollowPed_CamOnAString();
};
void CCamera::SetZoomValueFollowPedScript(int16 z) {
        Log("SetZoomValueFollowPedScript");
        ctlIArgs[0] = z;
    }
void CCamera::SetZoomValueCamStringScript(int16 z) {
        Log("SetZoomValueCamStringScript");
        ctlIArgs[0] = z;
    }
void CCamera::SetCameraDirectlyBehindForFollowPed_CamOnAString() {
        Log("SetCameraDirectlyBehind");
    }
void CCamera::SetCameraDirectlyInFrontForFollowPed_CamOnAString() {
        Log("SetCameraDirectlyInFront");
    }

class CCarCtrl {
    static void SwitchVehicleToRealPhysics(CVehicle*);
    static void JoinCarWithRoadSystem(CVehicle*);
};
void CCarCtrl::SwitchVehicleToRealPhysics(CVehicle*) {
        Log("SwitchVehicleToRealPhysics");
    }
void CCarCtrl::JoinCarWithRoadSystem(CVehicle*) {
        Log("JoinCarWithRoadSystem");
    }

class CGarage {
    void OpenThisGarage();
    void CloseThisGarage();
};
void CGarage::OpenThisGarage() { Log("OpenThisGarage"); }
void CGarage::CloseThisGarage() { Log("CloseThisGarage"); }

class CGarages {
    static int16 FindGarageIndex(char* name);
    static bool IsGarageOpen(int16 g);
    static bool IsGarageClosed(int16 g);
};
int16 CGarages::FindGarageIndex(char* name) {
        Log("FindGarageIndex");
        std::strncpy(ctlStr, name, sizeof(ctlStr) - 1);
        return static_cast<int16>(ctlGarage);
    }
bool CGarages::IsGarageOpen(int16 g) {
        Log("IsGarageOpen");
        ctlIArgs[0] = g;
        return ctlBool;
    }
bool CGarages::IsGarageClosed(int16 g) {
        Log("IsGarageClosed");
        ctlIArgs[0] = g;
        return ctlBool;
    }

class CGeneral {
    static float GetATanOfXY(float x, float y);
};
float CGeneral::GetATanOfXY(float x, float y) {
        Log("GetATanOfXY");
        ctlFArgs[0] = x;
        ctlFArgs[1] = y;
        return ctlFloat;
    }

class CHud {
    static void SetHelpMessage(const char* label, uint16* text,
                               bool a, bool b, bool c, uint32 d);
};
void CHud::SetHelpMessage(const char* label, uint16* text,
                               bool a, bool b, bool c, uint32 d) {
        Log("SetHelpMessage");
        std::strncpy(ctlStr, label ? label : "(null)",
                     sizeof(ctlStr) - 1);
        ctlPtr = text;
        ctlIArgs[0] = a; ctlIArgs[1] = b; ctlIArgs[2] = c;
        ctlIArgs[3] = static_cast<int32>(d);
    }

class CMessages {
    static void AddMessageJumpQWithString(uint16* text, uint32 time,
                                          uint16 style,
                                          uint16* string,
                                          bool brief);
    static void AddBigMessageWithNumber(uint16*, uint32 time,
                                        uint16 style, int32 a,
                                        int32 b, int32 c, int32 d,
                                        int32 e, int32 f);
    static void AddToPreviousBriefArray(const char* label, uint16*,
                                        int32 a, int32 b, int32 c,
                                        int32 d, int32 e, int32 f,
                                        uint16* string);
    static void ClearThisPrint(uint16*);
    static void ClearThisBigPrint(uint16*);
};
void CMessages::AddMessageJumpQWithString(uint16* text, uint32 time,
                                          uint16 style,
                                          uint16* string,
                                          bool brief) {
        Log("AddMessageJumpQWithString");
        ctlPtr = text;
        ctlIArgs[0] = static_cast<int32>(time);
        ctlIArgs[1] = style;
        ctlIArgs[2] = brief;
        CHECK(string == ctlText16);
    }
void CMessages::AddBigMessageWithNumber(uint16*, uint32 time,
                                        uint16 style, int32 a,
                                        int32 b, int32 c, int32 d,
                                        int32 e, int32 f) {
        Log("AddBigMessageWithNumber");
        ctlIArgs[0] = static_cast<int32>(time);
        ctlIArgs[1] = style;
        ctlIArgs[2] = a; ctlIArgs[3] = b; ctlIArgs[4] = c;
        ctlIArgs[5] = d; ctlIArgs[6] = e; ctlIArgs[7] = f;
    }
void CMessages::AddToPreviousBriefArray(const char* label, uint16*,
                                        int32 a, int32 b, int32 c,
                                        int32 d, int32 e, int32 f,
                                        uint16* string) {
        Log("AddToPreviousBriefArray");
        std::strncpy(ctlStr, label, sizeof(ctlStr) - 1);
        ctlIArgs[0] = a; ctlIArgs[1] = b; ctlIArgs[2] = c;
        ctlIArgs[3] = d; ctlIArgs[4] = e; ctlIArgs[5] = f;
        ctlPtr = string;
    }
void CMessages::ClearThisPrint(uint16*) { Log("ClearThisPrint"); }
void CMessages::ClearThisBigPrint(uint16*) {
        Log("ClearThisBigPrint");
    }

class COnscreenTimer {
    void AddClock(uint32 var, char* label, bool a);
    void AddCounter(uint32 var, uint16 a, char* label,
                    uint16 style);
};
void COnscreenTimer::AddClock(uint32 var, char* label, bool a) {
        Log("AddClock");
        ctlIArgs[0] = static_cast<int32>(var);
        std::strncpy(ctlStr, label, sizeof(ctlStr) - 1);
        ctlIArgs[1] = a;
    }
void COnscreenTimer::AddCounter(uint32 var, uint16 a, char* label,
                    uint16 style) {
        Log("AddCounter");
        ctlIArgs[0] = static_cast<int32>(var);
        ctlIArgs[1] = a;
        std::strncpy(ctlStr, label, sizeof(ctlStr) - 1);
        ctlIArgs[2] = style;
    }

alignas(16) static uint8 g_pad[512];
class CPad {
    static CPad* GetPad(int32 pad);
};
CPad* CPad::GetPad(int32 pad) {
        Log("GetPad");
        ctlIArgs[0] = pad;
        return reinterpret_cast<CPad*>(g_pad);
    }

class CPickups {
    static int32 GetActualPickupIndex(int32 pickup);
    static int32 GenerateNewOne(CVector pos, uint32 model,
                                uint8 type, uint32 a, uint32 b,
                                bool c, char* d);
};
int32 CPickups::GetActualPickupIndex(int32 pickup) {
        Log("GetActualPickupIndex");
        ctlIArgs[0] = pickup;
        return ctlInt;
    }
int32 CPickups::GenerateNewOne(CVector pos, uint32 model,
                                uint8 type, uint32 a, uint32 b,
                                bool c, char* d) {
        Log("GenerateNewOne");
        ctlVec = pos;
        ctlIArgs[0] = static_cast<int32>(model);
        ctlIArgs[1] = type;
        ctlIArgs[2] = static_cast<int32>(a);
        ctlIArgs[3] = static_cast<int32>(b);
        ctlIArgs[4] = c;
        ctlPtr = d;
        return ctlInt;
    }

class CPopulation {
    static int32 ChooseCivilianOccupation(bool, bool, int32, int32,
                                          int32, bool, bool, bool,
                                          char*);
};
int32 CPopulation::ChooseCivilianOccupation(bool, bool, int32, int32,
                                          int32, bool, bool, bool,
                                          char*) {
        Log("ChooseCivilianOccupation");
        return ctlModel;
    }

class CPhysical {
    void AddToMovingList();
    void RemoveFromMovingList();
    static void PlacePhysicalRelativeToOtherPhysical(
        CPhysical* a, CPhysical* b, CVector offset);
};
void CPhysical::AddToMovingList() { Log("AddToMovingList"); }
void CPhysical::RemoveFromMovingList() { Log("RemoveFromMovingList"); }
void CPhysical::PlacePhysicalRelativeToOtherPhysical(
        CPhysical* a, CPhysical* b, CVector offset) {
        Log("PlacePhysicalRelativeToOtherPhysical");
        ctlPtr = a;
        ctlIArgs[0] = b != nullptr;
        ctlVec = offset;
    }

class CRadar {
    static int32 GetActualBlipArrayIndex(int32 blip);
    static int32 SetEntityBlip(eBlipType type, int32 entity,
                               uint32 a, eBlipDisplay display,
                               char* label);
    static void ChangeBlipScale(int32 blip, int32 scale);
};
int32 CRadar::GetActualBlipArrayIndex(int32 blip) {
        Log("GetActualBlipArrayIndex");
        ctlIArgs[0] = blip;
        return ctlInt;
    }
int32 CRadar::SetEntityBlip(eBlipType type, int32 entity,
                               uint32 a, eBlipDisplay display,
                               char* label) {
        Log("SetEntityBlip");
        ctlIArgs[0] = type;
        ctlIArgs[1] = entity;
        ctlIArgs[2] = static_cast<int32>(a);
        ctlIArgs[3] = display;
        std::strncpy(ctlStr, label, 8);
        ctlStr[8] = '\0';
        return ctlInt;
    }
void CRadar::ChangeBlipScale(int32 blip, int32 scale) {
        Log("ChangeBlipScale");
        ctlIArgs[0] = blip;
        ctlIArgs[1] = scale;
    }

class CRGBA {
    uint8 r, g, b, a;
    CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_);
};
CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_) : r(r_), g(g_), b(b_), a(a_) {
        Log("CRGBA");
    }

class CRubbish {
    static void SetVisibility(bool visible);
};
void CRubbish::SetVisibility(bool visible) {
        Log("SetVisibility");
        ctlIArgs[0] = visible;
    }

class CSprite2d {
    void SetTexture(char* name);
};
void CSprite2d::SetTexture(char* name) {
        Log("SetTexture");
        std::strncpy(ctlStr, name, sizeof(ctlStr) - 1);
        ctlPtr = this;
    }

class CStuckCarCheck {
    void AddCarToCheck(int32 car, float radius, uint32 time,
                       uint8, uint8, uint8, uint8, int8);
    void RemoveCarFromCheck(int32 car);
    bool HasCarBeenStuckForAWhile(int32 car);
};
void CStuckCarCheck::AddCarToCheck(int32 car, float radius, uint32 time,
                       uint8, uint8, uint8, uint8, int8) {
        Log("AddCarToCheck");
        ctlIArgs[0] = car;
        ctlFArgs[0] = radius;
        ctlIArgs[1] = static_cast<int32>(time);
    }
void CStuckCarCheck::RemoveCarFromCheck(int32 car) {
        Log("RemoveCarFromCheck");
        ctlIArgs[0] = car;
    }
bool CStuckCarCheck::HasCarBeenStuckForAWhile(int32 car) {
        Log("HasCarBeenStuckForAWhile");
        ctlIArgs[0] = car;
        return ctlBool;
    }

class CStreaming {
    static void LoadScene(const CVector& pos);
    static void LoadAllRequestedModels(bool a);
};
void CStreaming::LoadScene(const CVector& pos) {
        Log("LoadScene");
        ctlVec = pos;
    }
void CStreaming::LoadAllRequestedModels(bool a) {
        Log("LoadAllRequestedModels");
        ctlIArgs[0] = a;
    }

class CText {
    uint16* Get(const char* key);
};
uint16* CText::Get(const char* key) {
        Log("CText::Get");
        std::strncpy(ctlStr, key, sizeof(ctlStr) - 1);
        return ctlText16;
    }

class CTimer {
    static void Suspend();
    static void Resume();
    static void Stop();
    static void Update();
};
void CTimer::Suspend() { Log("CTimer::Suspend"); }
void CTimer::Resume() { Log("CTimer::Resume"); }
void CTimer::Stop() { Log("CTimer::Stop"); }
void CTimer::Update() { Log("CTimer::Update"); }

class CTxdStore {
    static int32 FindTxdSlot(const char* name);
    static int32 AddTxdSlot(const char* name, const char* type,
                            bool a);
    static void LoadTxd(int32 slot, const char* path);
    static void AddRef(int32 slot);
    static void PushCurrentTxd();
    static void PopCurrentTxd();
    static void SetCurrentTxd(int32 slot, const char* name);
};
int32 CTxdStore::FindTxdSlot(const char* name) {
        Log("FindTxdSlot");
        std::strncpy(ctlStr, name, sizeof(ctlStr) - 1);
        return ctlInt;
    }
int32 CTxdStore::AddTxdSlot(const char* name, const char* type,
                            bool a) {
        Log("AddTxdSlot");
        std::strncpy(ctlStr, name, sizeof(ctlStr) - 1);
        ctlIArgs[0] = a;
        CHECK(std::strcmp(type, "txd") == 0);
        return ctlModel;
    }
void CTxdStore::LoadTxd(int32 slot, const char* path) {
        Log("LoadTxd");
        ctlIArgs[0] = slot;
        std::strncpy(ctlStr, path, sizeof(ctlStr) - 1);
    }
void CTxdStore::AddRef(int32 slot) {
        Log("CTxdStore::AddRef");
        ctlIArgs[0] = slot;
    }
void CTxdStore::PushCurrentTxd() { Log("PushCurrentTxd"); }
void CTxdStore::PopCurrentTxd() { Log("PopCurrentTxd"); }
void CTxdStore::SetCurrentTxd(int32 slot, const char* name) {
        Log("SetCurrentTxd");
        ctlIArgs[0] = slot;
        ctlPtr = const_cast<char*>(name);
    }

class C3dMarkers {
    static void PlaceMarkerSet(unsigned long long id, uint16 type,
                               CVector& pos, float size, uint8 r,
                               uint8 g, uint8 b, uint8 a, uint16 c,
                               float d, int16 e);
};
void C3dMarkers::PlaceMarkerSet(unsigned long long id, uint16 type,
                               CVector& pos, float size, uint8 r,
                               uint8 g, uint8 b, uint8 a, uint16 c,
                               float d, int16 e) {
        Log("PlaceMarkerSet");
        ctlIArgs[0] = static_cast<int32>(id >> 32);
        ctlIArgs[1] = type;
        ctlVec = pos;
        ctlFArgs[0] = size;
        ctlIArgs[2] = r; ctlIArgs[3] = g; ctlIArgs[4] = b;
        ctlIArgs[5] = a; ctlIArgs[6] = c;
        ctlFArgs[1] = d;
        ctlIArgs[7] = e;
    }

class CAudioEngine {
    void PreloadBeatTrack(int16 track);
    void PlayPreloadedBeatTrack(uint8 a);
    void PreloadMissionAudio(uint8 slot, int32 sample);
    uint8 GetMissionAudioLoadingStatus(uint8 slot);
    void PlayLoadedMissionAudio(uint8 slot);
    bool IsMissionAudioSampleFinished(uint8 slot);
    void SetMissionAudioPosition(uint8 slot, CVector& pos);
};
void CAudioEngine::PreloadBeatTrack(int16 track) {
        Log("PreloadBeatTrack");
        ctlIArgs[0] = track;
    }
void CAudioEngine::PlayPreloadedBeatTrack(uint8 a) {
        Log("PlayPreloadedBeatTrack");
        ctlIArgs[0] = a;
    }
void CAudioEngine::PreloadMissionAudio(uint8 slot, int32 sample) {
        Log("PreloadMissionAudio");
        ctlIArgs[0] = slot;
        ctlIArgs[1] = sample;
    }
uint8 CAudioEngine::GetMissionAudioLoadingStatus(uint8 slot) {
        Log("GetMissionAudioLoadingStatus");
        ctlIArgs[0] = slot;
        return static_cast<uint8>(ctlInt);
    }
void CAudioEngine::PlayLoadedMissionAudio(uint8 slot) {
        Log("PlayLoadedMissionAudio");
        ctlIArgs[0] = slot;
    }
bool CAudioEngine::IsMissionAudioSampleFinished(uint8 slot) {
        Log("IsMissionAudioSampleFinished");
        ctlIArgs[0] = slot;
        return ctlBool;
    }
void CAudioEngine::SetMissionAudioPosition(uint8 slot, CVector& pos) {
        Log("SetMissionAudioPosition");
        ctlIArgs[0] = slot;
        ctlVec = pos;
    }

class CExplosion {
    static bool TestForExplosionInArea(int32 type, float a, float b,
                                       float c, float d, float e,
                                       float f);
};
bool CExplosion::TestForExplosionInArea(int32 type, float a, float b,
                                       float c, float d, float e,
                                       float f) {
        Log("TestForExplosionInArea");
        ctlIArgs[0] = type;
        ctlFArgs[0] = a; ctlFArgs[1] = b; ctlFArgs[2] = c;
        ctlFArgs[3] = d; ctlFArgs[4] = e; ctlFArgs[5] = f;
        return ctlBool;
    }

class CFireManager {
    int16 StartScriptFire(const CVector& pos, CEntity* e, float size,
                          uint8 a, int8 b, int32 c);
};
int16 CFireManager::StartScriptFire(const CVector& pos, CEntity* e, float size,
                          uint8 a, int8 b, int32 c) {
        Log("StartScriptFire");
        ctlVec = pos;
        ctlPtr = e;
        ctlFArgs[0] = size;
        ctlIArgs[0] = a; ctlIArgs[1] = b; ctlIArgs[2] = c;
        return static_cast<int16>(ctlInt);
    }

class CLoadedCarGroup {
    int32 PickRandomCar(bool a, bool b);
};
int32 CLoadedCarGroup::PickRandomCar(bool a, bool b) {
        Log("PickRandomCar");
        ctlIArgs[0] = a;
        ctlIArgs[1] = b;
        return ctlModel;
    }

struct CNodeAddress {
    uint32 value;
};
class CPathFind {
    CNodeAddress FindNodeClosestToCoors(CVector pos, uint8 type,
                                        float radius, bool a, bool b,
                                        bool c, bool d, bool e);
    CVector FindNodeCoorsForScript(CNodeAddress node, bool* ok);
    float FindNodeOrientationForCarPlacement(CNodeAddress node);
};
CNodeAddress CPathFind::FindNodeClosestToCoors(CVector pos, uint8 type,
                                        float radius, bool a, bool b,
                                        bool c, bool d, bool e) {
        Log("FindNodeClosestToCoors");
        ctlVec = pos;
        ctlIArgs[0] = type;
        ctlFArgs[0] = radius;
        ctlIArgs[1] = a; ctlIArgs[2] = b; ctlIArgs[3] = c;
        ctlIArgs[4] = d; ctlIArgs[5] = e;
        return {static_cast<uint32>(ctlInt)};
    }
CVector CPathFind::FindNodeCoorsForScript(CNodeAddress node, bool* ok) {
        Log("FindNodeCoorsForScript");
        ctlIArgs[0] = static_cast<int32>(node.value);
        *ok = ctlBool;
        return ctlNodeVec;
    }
float CPathFind::FindNodeOrientationForCarPlacement(CNodeAddress node) {
        Log("FindNodeOrientationForCarPlacement");
        ctlIArgs[0] = static_cast<int32>(node.value);
        return ctlFloat;
    }

class CPlaceable {
    bool IsWithinArea(float a, float b, float c, float d) const;
};
bool CPlaceable::IsWithinArea(float a, float b, float c, float d) const {
        Log("IsWithinArea");
        ctlFArgs[0] = a; ctlFArgs[1] = b;
        ctlFArgs[2] = c; ctlFArgs[3] = d;
        return Field<uint8>(const_cast<CPlaceable*>(this), 0x708) !=
               0;
    }

// CMatrix stub bodies (canonical declaration via Matrix.h).
CMatrix::~CMatrix() { Log("~CMatrix"); }
CMatrix& CMatrix::operator=(const CMatrix& other) {
    Log("CMatrix::operator=");
    std::memcpy(this, &other, sizeof(CMatrix));
    return *this;
}
void CMatrix::SetRotate(float, float, float) {
    Log("SetRotate");
    tx = ty = tz = 0.0f;
}
void CMatrix::SetRotateZ(float angle) {
    Log("SetRotateZ");
    ctlFArgs[0] = angle;
    tx = ty = tz = 0.0f;
}
void CMatrix::SetRotateZOnly(float angle) {
    Log("SetRotateZOnly");
    ctlFArgs[0] = angle;
}
void CMatrix::UpdateRwMatrix(RwMatrixTag* rw) const {
    Log("CMatrix::UpdateRwMatrix");
    ctlPtr = rw;
}
CVector operator*(const CMatrix& matrix, const CVector& vec) {
    Log("operator*");
    return CVector(vec.x + matrix.tx, vec.y + matrix.ty,
                   vec.z + matrix.tz);
}
class CSimpleTransform {
    void UpdateRwMatrix(RwMatrixTag* rw) const;
};
void CSimpleTransform::UpdateRwMatrix(RwMatrixTag* rw) const {
        Log("CSimpleTransform::UpdateRwMatrix");
        ctlPtr = rw;
    }

class MobileMenu {
    void InitForSave();
};
void MobileMenu::InitForSave() { Log("InitForSave"); }

class CWidgetHelpText {
    bool IsStringQueued(uint16*);
};
bool CWidgetHelpText::IsStringQueued(uint16*) {
        Log("IsStringQueued");
        return ctlBool;
    }


static CPed* ctlPlayerPed;
CPed* FindPlayerPed(int32 player) {
    Log("FindPlayerPed");
    ctlIArgs[0] = player;
    return ctlPlayerPed;
}
alignas(16) static uint8 g_wanted[256];
char* FindPlayerWanted(int32 player) {
    Log("FindPlayerWanted");
    ctlIArgs[0] = player;
    return reinterpret_cast<char*>(g_wanted);
}
void CorrectAspect(float&, float&, float&, float&) {
    Log("CorrectAspect");
}
void SaveGameForPause(eSaveTypes type, char* name) {
    Log("SaveGameForPause");
    ctlIArgs[0] = type;
    std::strncpy(ctlStr, name, 8);
    ctlStr[8] = '\0';
}
static void* ctlAssoc;
void* RpAnimBlendClumpGetAssociation(RpClump* clump,
                                     const char* name) {
    Log("RpAnimBlendClumpGetAssociation");
    ctlPtr = clump;
    std::strncpy(ctlStr, name, sizeof(ctlStr) - 1);
    return ctlAssoc;
}

// CRunningScript stubs (canonical declarations).
void CRunningScript::CollectParameters(int16 count) {
    Log("CollectParameters");
    ctlCollectN = count;
}
void CRunningScript::StoreParameters(int16 count) {
    Log("StoreParameters");
    ctlStoreN = count;
}
void CRunningScript::ReadTextLabelFromScript(char* out,
                                             uint8 length) {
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
uint16 CRunningScript::GetIndexOfGlobalVariable() {
    Log("GetIndexOfGlobalVariable");
    return static_cast<uint16>(ctlInt);
}

// ---- fixtures ----
alignas(16) static uint8 g_pedObjects[0x9C8 * 4];
alignas(16) static uint8 g_vehicleObjects[0xC68 * 4];
alignas(16) static uint8 g_objectObjects[0x220 * 4];
static uint8 g_pedFlags[16], g_vehicleFlags[16], g_objectFlags[16];
alignas(16) static uint8 g_mat[256];
alignas(16) static uint8 g_modelInfo[256];
alignas(16) static uint8 g_colBox[256];
alignas(16) static uint8 g_misc[8192];
static void* g_vtable[64];
static CRunningScript g_script;
static CRunningScript g_activeScript;

static void* Ped(int i) { return g_pedObjects + i * 0x9C8; }
static void* Veh(int i) { return g_vehicleObjects + i * 0xC68; }
static void* Obj(int i) { return g_objectObjects + i * 0x220; }
static int32 PedHandle(int i) {
    return (i << 8) | g_pedFlags[i];
}
static int32 VehHandle(int i) {
    return (i << 8) | g_vehicleFlags[i];
}
static int32 ObjHandle(int i) {
    return (i << 8) | g_objectFlags[i];
}
static void SetParamF(int i, float f) {
    std::memcpy(&g_params[i], &f, 4);
}
static float ParamF(int i) {
    float f;
    std::memcpy(&f, &g_params[i], 4);
    return f;
}
static void FakeSetPosn(void* entity, float x, float y, float z,
                        bool a) {
    Log("FakeSetPosn");
    ctlPtr = entity;
    ctlFArgs[0] = x; ctlFArgs[1] = y; ctlFArgs[2] = z;
    ctlIArgs[0] = a;
}
static void FakeVCall(void* entity, bool a) {
    Log("FakeVCall");
    ctlPtr = entity;
    ctlIArgs[0] = a;
}
static float FakeGetter(void*) {
    Log("FakeGetter");
    return ctlFloat;
}

static void Reset() {
    log_.clear();
    ctlCollectN = ctlStoreN = ctlCompare = ctlPeek = 0;
    ctlLabel = "LABEL";
    ctlBool = false;
    ctlInt = ctlModel = ctlGarage = 0;
    ctlFloat = 0.0f;
    ctlGround = 10.0f;
    ctlVec = CVector(0, 0, 0);
    ctlNodeVec = CVector(0, 0, 0);
    ctlPtr = nullptr;
    ctlCount = 0;
    std::memset(ctlEntities, 0, sizeof(ctlEntities));
    std::memset(ctlFArgs, 0, sizeof(ctlFArgs));
    std::memset(ctlIArgs, 0, sizeof(ctlIArgs));
    ctlStr[0] = '\0';
    ctlAllocOff = 0;
    ctlAllocCount = 0;
    std::memset(ctlAlloc, 0, sizeof(ctlAlloc));
    ctlPlayerPed = nullptr;
    ctlAssoc = nullptr;
    std::memset(g_params, 0, sizeof(g_params));
    std::memset(g_pedObjects, 0, sizeof(g_pedObjects));
    std::memset(g_vehicleObjects, 0, sizeof(g_vehicleObjects));
    std::memset(g_objectObjects, 0, sizeof(g_objectObjects));
    std::memset(g_pedFlags, 0, sizeof(g_pedFlags));
    std::memset(g_vehicleFlags, 0, sizeof(g_vehicleFlags));
    std::memset(g_objectFlags, 0, sizeof(g_objectFlags));
    for (int i = 0; i < 4; i++) {
        g_pedFlags[i] = static_cast<uint8>(0x10 + i);
        g_vehicleFlags[i] = static_cast<uint8>(0x20 + i);
        g_objectFlags[i] = static_cast<uint8>(0x30 + i);
    }
    g_pedPool = {g_pedObjects, g_pedFlags, 4};
    g_vehiclePool = {g_vehicleObjects, g_vehicleFlags, 4};
    g_objectPool = {g_objectObjects, g_objectFlags, 4};
    std::memset(g_mat, 0, sizeof(g_mat));
    std::memset(g_modelInfo, 0, sizeof(g_modelInfo));
    std::memset(g_colBox, 0, sizeof(g_colBox));
    std::memset(g_misc, 0, sizeof(g_misc));
    std::memset(g_vtable, 0, sizeof(g_vtable));
    g_vtable[0x78 / 8] = reinterpret_cast<void*>(&FakeSetPosn);
    g_vtable[0x28 / 8] = reinterpret_cast<void*>(&FakeVCall);
    g_vtable[0x1B0 / 8] = reinterpret_cast<void*>(&FakeGetter);
    std::memset(g_theCamera, 0, sizeof(g_theCamera));
    std::memset(g_rsGlobal, 0, sizeof(g_rsGlobal));
    Field<int32>(g_rsGlobal, 8) = 1280;
    Field<int32>(g_rsGlobal, 0xC) = 896;
    std::memset(g_mobileMenu, 0, sizeof(g_mobileMenu));
    std::memset(g_pad, 0, sizeof(g_pad));
    std::memset(g_wanted, 0, sizeof(g_wanted));
    g_playerPedVisible = 0;
    g_isOddJob = 0;
    g_missionReplaySetting = 0;
    std::memset(g_players, 0, sizeof(g_players));
    g_playerInFocus = 0;
    g_processCutsceneOnly = 0;
    std::memset(g_modelInfoPtrs, 0, sizeof(g_modelInfoPtrs));
    for (int i = 0; i < 512; i++)
        g_modelInfoPtrs[i] = g_modelInfo;
    std::memset(g_onscnTimer, 0, sizeof(g_onscnTimer));
    std::memset(g_garages, 0, sizeof(g_garages));
    g_respraysAreFree = 0;
    g_introTextIsActiveHack = 0;
    g_totalMissionPeds = 0;
    g_pedDensityMultiplier = 0.0f;
    g_numRandomCars = 0;
    g_disableStreaming = 0;
    g_itemToFlash = 0;
    std::memset(g_widgets, 0, sizeof(g_widgets));
    g_timerMs = 12345;
    g_numIntroTextLines = 0;
    std::memset(g_introTextLines, 0, sizeof(g_introTextLines));
    g_numIntroRectangles = 0;
    std::memset(g_introRectangles, 0, sizeof(g_introRectangles));
    std::memset(g_usedObjectArray, 0, sizeof(g_usedObjectArray));
    g_addNextBriefs = 0;
    std::memset(g_scriptSphereArray, 0, sizeof(g_scriptSphereArray));
    std::memset(g_invisibilityArray, 0, sizeof(g_invisibilityArray));
    std::memset(g_buildingSwapArray, 0, sizeof(g_buildingSwapArray));
    std::memset(g_scriptSprites, 0, sizeof(g_scriptSprites));
    g_pActiveScripts = nullptr;
    g_miniGameInProgress = 0;
    g_displayHelp = 0;
    std::memset(&g_script, 0, sizeof(g_script));
    std::memset(&g_activeScript, 0, sizeof(g_activeScript));
    std::strncpy(g_script.ScriptName, "testscr", 8);
    g_script.PCPointer = reinterpret_cast<uint8*>(g_misc);
}

extern "C" int wave_br_script4free_anchor;
int main() {
    if (wave_br_script4free_anchor != 1) return 99;
    // Dispatch ranges / no-ops / default.
    Reset();
    CHECK(g_script.ProcessCommands800To899(800) == -1);
    CHECK(g_script.ProcessCommands800To899(900) == -1);
    CHECK(g_script.ProcessCommands800To899(802) == -1);
    CHECK(g_script.ProcessCommands800To899(809) == 0);
    CHECK(g_script.ProcessCommands800To899(812) == 0);
    CHECK(g_script.ProcessCommands800To899(894) == 0);
    CHECK(g_script.ProcessCommands800To899(899) == 0);
    CHECK(g_script.ProcessCommands900To999(899) == -1);
    CHECK(g_script.ProcessCommands900To999(1000) == -1);
    CHECK(g_script.ProcessCommands900To999(901) == -1);
    CHECK(g_script.ProcessCommands900To999(937) == 0);
    CHECK(g_script.ProcessCommands900To999(980) == 0);
    CHECK(g_script.ProcessCommands900To999(986) == 0);
    CHECK(g_script.ProcessCommands900To999(991) == 0);
    CHECK(g_script.ProcessCommands900To999(993) == 0);
    CHECK(LogHas("~CMatrix")); // 800 handler stack matrix

    // 801 damage event, affects / not.
    Reset();
    g_params[0] = PedHandle(1);
    Field<void*>(Ped(1), 0x538) = g_misc;
    Field<uint64>(Ped(1), 0x584) = 0x100;
    ctlBool = true;
    CHECK(g_script.ProcessCommands800To899(801) == 0);
    CHECK(LogHas("ComputeDamageResponse"));
    CHECK(ctlIArgs[0] == 0); // Add arg (overwritten last)
    Reset();
    g_params[0] = PedHandle(1);
    Field<void*>(Ped(1), 0x538) = g_misc;
    ctlBool = false;
    g_script.ProcessCommands800To899(801);
    CHECK(!LogHas("ComputeDamageResponse"));
    CHECK(ctlIArgs[1] == 1); // event byte +0x4A set

    // 803/816/817/818/821/824/898 flag bytes/words.
    Reset();
    g_params[0] = VehHandle(1); g_params[1] = 1;
    g_script.ProcessCommands800To899(803);
    CHECK(Field<uint8>(Veh(1), 0x764) == 0x04);
    g_params[1] = 0;
    g_script.ProcessCommands800To899(803);
    CHECK(Field<uint8>(Veh(1), 0x764) == 0);
    g_params[0] = 1; g_params[1] = 5;
    g_script.ProcessCommands800To899(816);
    CHECK(Field<uint8>(g_players + 0x1D8, 0x188) == 1);
    g_script.ProcessCommands800To899(817);
    CHECK(Field<uint8>(g_players + 0x1D8, 0x189) == 1);
    g_params[0] = PedHandle(2); g_params[1] = 1;
    g_script.ProcessCommands800To899(818);
    CHECK(Field<uint64>(Ped(2), 0x584) == 0x40000);
    g_params[0] = 3;
    g_script.ProcessCommands800To899(821);
    CHECK(g_respraysAreFree == 1);
    g_params[0] = VehHandle(1); g_params[1] = 1;
    g_script.ProcessCommands800To899(824);
    CHECK(Field<uint64>(Veh(1), 0x28) == 0x80);
    g_params[0] = ObjHandle(1);
    g_script.ProcessCommands800To899(898);
    CHECK(Field<uint64>(Obj(1), 0x28) == 0x01);

    // 805/806 script fire.
    Reset();
    g_params[0] = VehHandle(1);
    Field<CVector>(Veh(1), 0x08) = CVector(1, 2, 3);
    ctlInt = 77;
    g_script.ProcessCommands800To899(805);
    CHECK(LogHas("StartScriptFire"));
    CHECK_F(ctlVec.x, 1.0f);
    CHECK_F(ctlFArgs[0], 0.8f);
    CHECK(g_params[0] == 77 && ctlStoreN == 1);
    Reset();
    g_params[0] = PedHandle(1);
    Field<void*>(Ped(1), 0x18) = g_mat;
    Field<CVector>(g_mat, 0x30) = CVector(4, 5, 6);
    g_script.ProcessCommands800To899(806);
    CHECK_F(ctlVec.z, 6.0f);

    // 807 find random car: only vehicle 2 qualifies.
    Reset();
    g_script.IsThisAMissionScript = 1;
    SetParamF(0, -10); SetParamF(1, -10);
    SetParamF(2, 10); SetParamF(3, 10);
    g_params[4] = -1;
    for (int i = 0; i < 4; i++) {
        Field<int32>(Veh(i), 0x700) = 1;
        Field<uint8>(Veh(i), 0x704) = 1;
        Field<uint8>(Veh(i), 0x708) = 1;
    }
    g_vehicleFlags[3] = 0x80; // free slot, skipped
    Field<uint8>(Veh(2), 0x568) = 0;
    Field<uint8>(Veh(1), 0x568) = 1; // excluded
    Field<uint8>(Veh(0), 0x568) = 1;
    g_script.ProcessCommands800To899(807);
    CHECK(g_params[0] == VehHandle(2));
    CHECK(LogHas("SetVehicleCreatedBy"));
    CHECK(LogHas("AddEntityToList"));
    Reset();
    g_vehiclePool.size = 0;
    g_script.ProcessCommands800To899(807);
    CHECK(g_params[0] == -1);

    // 810 camera zoom modes.
    Reset();
    g_params[0] = 42;
    Field<uint8>(g_theCamera, 0x5F) = 2;
    Field<uint16>(g_theCamera + 2 * 0x228, 0x186) = 0x12;
    g_script.ProcessCommands800To899(810);
    CHECK(LogHas("SetZoomValueCamStringScript"));
    CHECK(ctlIArgs[0] == 42);
    Field<uint16>(g_theCamera + 2 * 0x228, 0x186) = 4;
    g_script.ProcessCommands800To899(810);
    CHECK(LogHas("SetZoomValueFollowPedScript"));
    Field<uint16>(g_theCamera + 2 * 0x228, 0x186) = 7;
    log_.clear();
    g_script.ProcessCommands800To899(810);
    CHECK(!LogHas("SetZoomValue"));

    // 811 pickup with used-object model + ground z.
    Reset();
    g_params[0] = -2;
    Field<int32>(g_usedObjectArray + 2 * 0x1C, 0x18) = 321;
    g_params[1] = 3; g_params[2] = 4;
    SetParamF(3, 1); SetParamF(4, 2); SetParamF(5, -200);
    ctlPeek = 55;
    ctlInt = 99;
    g_script.ProcessCommands800To899(811);
    CHECK(ctlIArgs[0] == 321);
    CHECK_F(ctlVec.z, 10.5f);
    CHECK(g_params[0] == 99);

    // 823 ped visibility + player ped global.
    Reset();
    g_params[0] = PedHandle(1); g_params[1] = 1;
    ctlPlayerPed = reinterpret_cast<CPed*>(Ped(1));
    g_script.ProcessCommands800To899(823);
    CHECK(g_playerPedVisible == 1);
    CHECK(Field<uint64>(Ped(1), 0x28) == 0x80);

    // 825 cube query.
    Reset();
    SetParamF(0, 5); SetParamF(1, 0); SetParamF(2, 0);
    SetParamF(3, -5); SetParamF(4, 2); SetParamF(5, 3);
    g_params[6] = 1; g_params[10] = 1;
    ctlCount = 2;
    g_script.ProcessCommands800To899(825);
    CHECK_F(ctlFArgs[0], -5.0f);
    CHECK_F(ctlFArgs[3], 5.0f);
    CHECK(ctlIArgs[0] == 1 && ctlIArgs[4] == 1);
    CHECK(ctlCompare == 1);

    // 830 intro line + 831..841 fields.
    Reset();
    SetParamF(0, 320); SetParamF(1, 224);
    ctlLabel = "HELLO";
    g_script.ProcessCommands800To899(830);
    CHECK(g_numIntroTextLines == 1);
    CHECK_F(Field<float>(g_introTextLines, 0x2C), 160.0f);
    CHECK_F(Field<float>(g_introTextLines, 0x30), 112.0f);
    CHECK(std::strncmp(g_introTextLines + 0x34, "HELLO", 5) == 0);
    CHECK(Field<int64>(g_introTextLines, 0x3C) == -1);
    ctlLabel = "SH_BCK";
    g_script.ProcessCommands800To899(830);
    CHECK(g_numIntroTextLines == 1);
    ctlLabel = "LOAD_01";
    g_script.ProcessCommands800To899(830);
    CHECK(g_introTextIsActiveHack == 1);
    CHECK(g_numIntroTextLines == 2);
    g_numIntroTextLines = 0x60;
    log_.clear();
    g_script.ProcessCommands800To899(830);
    CHECK(!LogHas("CollectParameters"));
    Reset();
    g_params[0] = 11; g_params[1] = 22;
    g_script.ProcessCommands800To899(831);
    CHECK(Field<int32>(g_introTextLines, 0) == 11);
    g_params[0] = 1; g_params[1] = 2;
    g_params[2] = 3; g_params[3] = 4;
    g_script.ProcessCommands800To899(832);
    CHECK(g_introTextLines[8] == 1 && g_introTextLines[11] == 4);
    g_params[0] = 1;
    g_script.ProcessCommands800To899(833);
    g_script.ProcessCommands800To899(834);
    g_script.ProcessCommands800To899(837);
    g_script.ProcessCommands800To899(840);
    CHECK(g_introTextLines[0x0C] == 1);
    CHECK(g_introTextLines[0x0D] == 1);
    CHECK(g_introTextLines[0x0E] == 1);
    CHECK(g_introTextLines[0x1C] == 1);
    g_params[0] = 123;
    g_script.ProcessCommands800To899(835);
    g_script.ProcessCommands800To899(836);
    g_script.ProcessCommands800To899(841);
    CHECK(Field<int32>(g_introTextLines, 0x10) == 123);
    CHECK(Field<int32>(g_introTextLines, 0x14) == 123);
    CHECK(Field<int32>(g_introTextLines, 0x28) == 123);

    // 845 rotate object: step towards target, no box test.
    Reset();
    g_params[0] = ObjHandle(1);
    SetParamF(1, 90); SetParamF(2, 30); g_params[3] = 0;
    Field<float>(Obj(1), 0x14) = 0.0f;
    g_script.ProcessCommands800To899(845);
    CHECK_F(Field<float>(Obj(1), 0x14),
            30.0f * 3.1415927410125732f / 180.0f);
    CHECK(ctlCompare == 0);
    CHECK(LogHas("UpdateRwFrame"));
    // Already at target.
    Field<float>(Obj(1), 0x14) =
        90.0f * 3.1415927410125732f / 180.0f;
    g_script.ProcessCommands800To899(845);
    CHECK(ctlCompare == 1);
    // With box test hitting: no rotation applied.
    Reset();
    g_params[0] = ObjHandle(1);
    SetParamF(1, 90); SetParamF(2, 30); g_params[3] = 1;
    Field<int16>(Obj(1), 0x32) = 5;
    Field<void*>(g_modelInfo, 0x30) = g_colBox;
    float box[6] = {-1, -2, -3, 4, 5, 6};
    std::memcpy(g_colBox, box, sizeof(box));
    ctlCount = 1;
    g_script.ProcessCommands800To899(845);
    CHECK(LogHas("FindObjectsIntersectingAngledCollisionBox"));
    CHECK_F(ctlFArgs[0], -1.0f);
    CHECK_F(ctlFArgs[2], 4.0f);
    CHECK(ctlCompare == 1);
    CHECK_F(Field<float>(Obj(1), 0x14), 0.0f);

    // 846 move object towards point.
    Reset();
    g_params[0] = ObjHandle(1);
    Field<void*>(Obj(1), 0) = g_vtable;
    Field<CVector>(Obj(1), 0x08) = CVector(0, 0, 0);
    SetParamF(1, 10); SetParamF(2, -10); SetParamF(3, 5);
    SetParamF(4, 3); SetParamF(5, 20); SetParamF(6, 5);
    g_params[7] = 0;
    g_script.ProcessCommands800To899(846);
    CHECK(LogHas("FakeSetPosn"));
    CHECK_F(ctlFArgs[0], 3.0f);
    CHECK_F(ctlFArgs[1], -10.0f);
    CHECK_F(ctlFArgs[2], 5.0f);
    CHECK(ctlCompare == 0);
    Field<CVector>(Obj(1), 0x08) = CVector(10, -10, 5);
    g_script.ProcessCommands800To899(846);
    CHECK(ctlCompare == 1);

    // 847 remove ped: vehicle path, group path, invalid.
    Reset();
    g_script.IsThisAMissionScript = 1;
    g_params[0] = PedHandle(1);
    Field<uint8>(Ped(1), 0x548) = 2;
    Field<uint8>(Ped(1), 0x585) = 1;
    Field<void*>(Ped(1), 0x708) = Veh(1);
    g_script.ProcessCommands800To899(847);
    CHECK(LogHas("RemoveThisPed"));
    CHECK(LogHas("RemoveEntityFromList"));
    Reset();
    g_params[0] = PedHandle(1);
    Field<uint8>(Ped(1), 0x548) = 2;
    ctlPtr = g_misc;
    ctlBool = true;
    g_totalMissionPeds = 3;
    g_script.ProcessCommands800To899(847);
    CHECK(LogHas("SetCharCreatedBy"));
    CHECK(LogHas("RemoveMember"));
    CHECK(g_totalMissionPeds == 2);
    CHECK(Field<uint64>(Ped(1), 0x584) == 0x800000000ULL);
    Reset();
    g_script.IsThisAMissionScript = 1;
    g_params[0] = -5;
    g_script.ProcessCommands800To899(847);
    CHECK(LogHas("RemoveEntityFromList")); // quirk

    // 848/854/860/861/863.
    Reset();
    g_params[0] = PedHandle(1); g_params[1] = 1;
    g_script.ProcessCommands800To899(848);
    CHECK(Field<uint64>(Ped(1), 0x584) == 0x200000);
    SetParamF(1, 5); SetParamF(4, -5);
    ctlBool = true;
    g_script.ProcessCommands800To899(854);
    CHECK_F(ctlFArgs[0], -5.0f);
    CHECK(ctlCompare == 1);
    Reset();
    g_params[0] = ObjHandle(1); g_params[1] = VehHandle(2);
    SetParamF(2, 1); SetParamF(3, 2); SetParamF(4, 3);
    g_script.ProcessCommands800To899(860);
    CHECK(LogHas("PlacePhysicalRelativeToOtherPhysical"));
    CHECK(ctlPtr == Veh(2));
    Reset();
    g_params[0] = ObjHandle(1); g_params[1] = 0;
    Field<void*>(g_players, 0) = Ped(1);
    Field<void*>(Ped(1), 0x8E0) = Obj(1);
    g_script.ProcessCommands800To899(861);
    CHECK(ctlIArgs[0] == 0);
    CHECK(LogHas("SetWeaponLockOnTarget"));
    g_params[1] = 1;
    g_script.ProcessCommands800To899(861);
    CHECK(ctlIArgs[0] == 1);
    Reset();
    g_params[0] = PedHandle(1); g_params[1] = 30;
    Field<float>(Ped(1), 0x6B4) = 90.0f;
    ctlBool = false;
    g_script.ProcessCommands800To899(863);
    CHECK_F(Field<float>(Ped(1), 0x6B4), 100.0f);
    ctlBool = true;
    ctlInt = 0;
    Field<uint8>(g_players, 0x18C) = 50;
    g_params[1] = 0;
    g_script.ProcessCommands800To899(863);
    CHECK_F(Field<float>(Ped(1), 0x6B4), 50.0f);

    // 864/865 garages.
    Reset();
    ctlLabel = "GARAGE1";
    ctlGarage = 2;
    g_script.ProcessCommands800To899(864);
    CHECK(LogHas("OpenThisGarage"));
    g_script.ProcessCommands800To899(865);
    CHECK(LogHas("CloseThisGarage"));
    ctlGarage = -1;
    log_.clear();
    g_script.ProcessCommands800To899(864);
    CHECK(!LogHas("OpenThisGarage"));

    // 866 warp ped.
    Reset();
    g_params[0] = PedHandle(1);
    Field<void*>(Ped(1), 0) = g_vtable;
    Field<void*>(Ped(1), 0x538) = g_misc;
    SetParamF(1, 1); SetParamF(2, 2); SetParamF(3, -200);
    ctlFloat = 0.5f;
    g_script.ProcessCommands800To899(866);
    CHECK(LogHas("FlushImmediately"));
    CHECK_F(ctlFArgs[2], 10.5f);
    CHECK(LogHas("ClearSpaceForMissionEntity"));

    // 867 building visibility + invisibility array.
    Reset();
    SetParamF(0, 0); SetParamF(1, 0); SetParamF(2, 0);
    SetParamF(3, 10);
    g_params[4] = 100; g_params[5] = 1;
    ctlCount = 2;
    ctlEntities[0] = reinterpret_cast<CEntity*>(Obj(1));
    ctlEntities[1] = reinterpret_cast<CEntity*>(Obj(2));
    Field<CVector>(Obj(1), 0x08) = CVector(3, 0, 0);
    Field<CVector>(Obj(2), 0x08) = CVector(1, 0, 0);
    g_invisibilityArray[0] = Obj(2);
    g_script.ProcessCommands800To899(867);
    CHECK(Field<uint64>(Obj(2), 0x28) == 0x81);
    CHECK(g_invisibilityArray[0] == nullptr);
    g_params[5] = 0;
    g_script.ProcessCommands800To899(867);
    CHECK(Field<uint64>(Obj(2), 0x28) == 0);
    CHECK(g_invisibilityArray[0] == Obj(2));

    // 868/870 compare flags.
    Reset();
    g_params[0] = PedHandle(1); g_params[1] = PedHandle(2);
    ctlBool = true;
    g_script.ProcessCommands800To899(868);
    CHECK(ctlCompare == 1);
    g_params[0] = ObjHandle(1);
    Field<uint64>(Obj(1), 0x28) = 0x80;
    g_script.ProcessCommands800To899(870);
    CHECK(ctlCompare == 0);
    Field<uint64>(Obj(1), 0x28) = 0x200;
    g_script.ProcessCommands800To899(870);
    CHECK(ctlCompare == 1);

    // 874 put ped in car.
    Reset();
    g_params[0] = PedHandle(1); g_params[1] = VehHandle(1);
    Field<void*>(Ped(1), 0x538) = g_misc;
    g_script.ProcessCommands800To899(874);
    CHECK(LogHas("ProcessPed"));
    CHECK(ctlIArgs[0] == 1); // task byte +0x30
    CHECK(LogHas("~CTaskSimpleCarSetPedInAsDriver"));

    // 877/883.
    Reset();
    ctlLabel = "MSG";
    g_params[0] = 1; g_params[1] = 2;
    g_params[2] = 3000; g_params[3] = 5;
    g_script.ProcessCommands800To899(877);
    CHECK(ctlIArgs[0] == 3000);
    CHECK(ctlIArgs[1] == 4); // (u16)(5 + 0xFFFF)
    CHECK(ctlIArgs[4] == -1);
    g_script.ProcessCommands800To899(883);
    CHECK(LogHas("SetCameraDirectlyBehind"));

    // 886 create civilian ped.
    Reset();
    g_script.IsThisAMissionScript = 1;
    SetParamF(0, 1); SetParamF(1, 2); SetParamF(2, 3);
    ctlModel = 42;
    Field<void*>(g_modelInfo, 0x40) = g_misc;
    Field<int32>(g_modelInfo, 0x54) = 4;
    g_script.ProcessCommands800To899(886);
    CHECK(LogHas("CCivilianPed"));
    CHECK(LogHas("CTaskSimpleStandStill"));
    CHECK(g_totalMissionPeds == 1);
    CHECK(ctlStoreN == 1);
    CHECK(LogHas("AddEntityToList"));
    // Fallback model 7 when model field is null.
    Reset();
    ctlModel = 42;
    Field<void*>(g_modelInfo, 0x40) = nullptr;
    Field<int32>(g_modelInfo, 0x54) = 6;
    g_script.ProcessCommands800To899(886);
    CHECK(LogCount("ChooseCivilianOccupation") == 5);

    // 897 velocity set.
    Reset();
    g_params[0] = ObjHandle(1);
    SetParamF(1, 50); SetParamF(2, 100); SetParamF(3, -50);
    g_script.ProcessCommands800To899(897);
    CHECK_F(Field<float>(Obj(1), 0x68), 1.0f);
    CHECK_F(Field<float>(Obj(1), 0x6C), 2.0f);
    CHECK_F(Field<float>(Obj(1), 0x70), -1.0f);

    // 900 message with string.
    Reset();
    ctlLabel = "MSG1";
    g_params[0] = 2000; g_params[1] = 3;
    g_script.ProcessCommands900To999(900);
    CHECK(LogHas("AddMessageJumpQWithString"));
    CHECK(ctlIArgs[0] == 2000);
    CHECK(g_addNextBriefs == 1);

    // 906/907/908.
    Reset();
    SetParamF(0, 0); SetParamF(1, 0); SetParamF(2, 0);
    SetParamF(3, 5); SetParamF(4, 6); SetParamF(5, 7);
    ctlCount = 1;
    g_script.ProcessCommands900To999(906);
    CHECK_F(ctlFArgs[0], -5.0f);
    CHECK_F(ctlFArgs[5], 7.0f);
    CHECK(ctlCompare == 1);
    g_script.ProcessCommands900To999(907);
    CHECK(LogHas("LoadAllRequestedModels"));
    Reset();
    g_params[0] = ObjHandle(1);
    Field<float>(Obj(1), 0x68) = 1.0f;
    SetParamF(1, 50); SetParamF(2, 0); SetParamF(3, 0);
    g_script.ProcessCommands900To999(908);
    CHECK_F(Field<float>(Obj(1), 0x68), 2.0f);

    // 909/910 intro rectangles.
    Reset();
    g_params[0] = 2;
    SetParamF(1, 100); SetParamF(2, 100);
    SetParamF(3, 20); SetParamF(4, 40);
    g_params[5] = 1; g_params[6] = 2;
    g_params[7] = 3; g_params[8] = 4;
    g_script.ProcessCommands900To999(909);
    CHECK(g_numIntroRectangles == 1);
    CHECK(Field<int32>(g_introRectangles, 0) == 4);
    CHECK(Field<uint16>(g_introRectangles, 6) == 1);
    CHECK_F(Field<float>(g_introRectangles, 8), 80.0f);
    CHECK_F(Field<float>(g_introRectangles, 0xC), 90.0f);
    CHECK(g_introRectangles[0x1C] == 1);
    CHECK(g_introRectangles[0x1F] == 4);
    Field<uint8>(g_pad, 0x122) = 1;
    g_script.ProcessCommands900To999(909);
    CHECK(g_numIntroRectangles == 1); // pad gate
    Reset();
    SetParamF(0, 100); SetParamF(1, 100);
    SetParamF(2, 20); SetParamF(3, 40);
    g_params[4] = 9; g_params[5] = 8;
    g_params[6] = 7; g_params[7] = 6;
    g_script.ProcessCommands900To999(910);
    CHECK(Field<int32>(g_introRectangles, 0) == 3);
    CHECK(Field<uint16>(g_introRectangles, 6) == 0xFFFF);
    CHECK(g_introRectangles[0x1C] == 9);

    // 911/912/913 txd + sprite.
    Reset();
    g_params[0] = 3;
    ctlLabel = "SPRITE";
    ctlInt = 7;
    g_script.ProcessCommands900To999(911);
    CHECK(std::strcmp(ctlStr, "sprite") == 0);
    CHECK(ctlPtr == g_scriptSprites + 2 * 8);
    Reset();
    g_script.IsThisAMissionScript = 1;
    ctlLabel = "MYTXD";
    ctlInt = -1;
    ctlModel = 9;
    g_script.ProcessCommands900To999(912);
    CHECK(LogHas("AddTxdSlot"));
    CHECK(std::strcmp(ctlStr, "models\\txd\\MYTXD.txd") == 0);
    CHECK(LogHas("CTxdStore::AddRef"));
    CHECK(ctlIArgs[1] == 13); // mission list type
    CHECK(LogHas("AddEntityToList"));
    g_script.ProcessCommands900To999(913);
    CHECK(LogHas("RemoveScriptTextureDictionary"));
    CHECK(LogHas("RemoveEntityFromList"));

    // 914 moving list toggle.
    Reset();
    g_params[0] = ObjHandle(1); g_params[1] = 1;
    Field<void*>(Obj(1), 0) = g_vtable;
    Field<uint64>(Obj(1), 0x28) = 4;
    g_script.ProcessCommands900To999(914);
    CHECK(LogHas("FakeVCall"));
    CHECK(ctlIArgs[0] == 0);
    CHECK(LogHas("AddToMovingList"));
    g_params[1] = 0;
    Field<uint64>(Obj(1), 0x28) = 0;
    g_script.ProcessCommands900To999(914);
    CHECK(ctlIArgs[0] == 1);
    CHECK(LogHas("RemoveFromMovingList"));

    // 915 anim association.
    Reset();
    g_params[0] = PedHandle(1);
    Field<void*>(Ped(1), 0x20) = g_misc;
    ctlLabel = "ANIM";
    ctlAssoc = g_misc + 0x100;
    g_script.ProcessCommands900To999(915);
    // Second CollectParameters preset: P(0) still the handle.
    CHECK(Field<int32>(g_misc + 0x100, 0x3C) == PedHandle(1));

    // 916/917/918/919.
    Reset();
    g_params[0] = 2;
    g_script.ProcessCommands900To999(916);
    CHECK(LogHas("PreloadBeatTrack"));
    g_params[0] = 5;
    log_.clear();
    g_script.ProcessCommands900To999(916);
    CHECK(!LogHas("PreloadBeatTrack"));
    SetParamF(0, 1); SetParamF(1, 2); SetParamF(2, -200);
    SetParamF(3, 30); g_params[4] = 7;
    g_script.ProcessCommands900To999(917);
    CHECK_F(ctlVec.z, 10.0f);
    CHECK_F(ctlFArgs[0], 30.0f);
    g_params[0] = 1;
    g_script.ProcessCommands900To999(918);
    CHECK(Field<uint8>(g_onscnTimer, 0x151) == 1);
    g_params[0] = VehHandle(1); g_params[1] = 1;
    g_script.ProcessCommands900To999(919);
    CHECK(Field<uint64>(Veh(1), 0x568) == 0x800000000000ULL);

    // 924/926/927.
    Reset();
    g_params[0] = VehHandle(1); g_params[1] = 1;
    Field<int32>(Veh(1), 0x734) = 9;
    g_script.ProcessCommands900To999(924);
    CHECK(Field<uint8>(Veh(1), 0x800) == 0x04);
    Field<int32>(Veh(1), 0x734) = 0;
    g_script.ProcessCommands900To999(924);
    CHECK(Field<uint8>(Veh(1), 0xA84) == 0x04);
    Field<int32>(Veh(1), 0x734) = 3;
    Field<uint8>(Veh(1), 0xA84) = 0;
    g_script.ProcessCommands900To999(924);
    CHECK(Field<uint8>(Veh(1), 0xA84) == 0);
    g_params[0] = PedHandle(1);
    g_script.ProcessCommands900To999(926);
    CHECK(Field<uint64>(Ped(1), 0x584) == 0x20000000);
    Reset();
    g_params[0] = VehHandle(1);
    Field<CVector>(Veh(1), 0x08) = CVector(10, 20, 0);
    SetParamF(1, 0); SetParamF(2, 0);
    ctlFloat = 0.0f;
    g_script.ProcessCommands900To999(927);
    CHECK_F(ctlFArgs[0], 10.0f);
    CHECK_F(Field<float>(Veh(1), 0x14), 1.5707963705062866f);

    // 929 marker (COLMISSIONMARKER = 255,0,0).
    Reset();
    SetParamF(0, 1); SetParamF(1, 2); SetParamF(2, 3);
    SetParamF(3, 2.5f);
    g_script.ProcessCommands900To999(929);
    CHECK(LogHas("PlaceMarkerSet"));
    CHECK(ctlIArgs[2] == 255 && ctlIArgs[3] == 0);
    CHECK(ctlIArgs[5] == 0xE4 && ctlIArgs[6] == 0x800);

    // 930/931.
    Reset();
    g_params[0] = VehHandle(1); g_params[1] = 3;
    Field<uint8>(Veh(1), 0x5A) = 0x12;
    g_script.ProcessCommands900To999(930);
    CHECK(LogHas("SwitchVehicleToRealPhysics"));
    CHECK(Field<uint8>(Veh(1), 0x5A) == ((0x12 & 7) | (3 << 3)));
    g_params[0] = PedHandle(1);
    Field<int32>(Ped(1), 0x720) = 5;
    g_script.ProcessCommands900To999(931);
    CHECK(ctlCompare == 0);
    Field<int32>(Ped(1), 0x720) = 7;
    g_script.ProcessCommands900To999(931);
    CHECK(ctlCompare == 1);

    // 932 script name / odd job / save.
    Reset();
    g_script.IsThisAMissionScript = 1;
    ctlLabel = "COPCAR";
    ctlBool = true;
    g_script.ProcessCommands900To999(932);
    CHECK(std::strncmp(g_script.ScriptName, "copcar", 6) == 0);
    CHECK(g_isOddJob == 1);
    CHECK(!LogHas("SaveGameForPause")); // odd job blocks save
    Reset();
    g_script.IsThisAMissionScript = 1;
    ctlLabel = "MISSION";
    ctlBool = true;
    g_script.ProcessCommands900To999(932);
    CHECK(LogHas("SaveGameForPause"));
    CHECK(g_missionReplaySetting == 1);

    // 935/936/938 collect only, 939/941/943.
    Reset();
    g_script.ProcessCommands900To999(935);
    CHECK(ctlCollectN == 1);
    g_script.ProcessCommands900To999(938);
    CHECK(ctlCollectN == 3);
    g_params[0] = VehHandle(1); g_params[1] = 1;
    g_script.ProcessCommands900To999(939);
    CHECK(Field<uint64>(Veh(1), 0x568) == 0x8000);
    g_params[0] = 1;
    g_script.ProcessCommands900To999(941);
    CHECK(ctlIArgs[0] == 1);
    g_params[0] = 0;
    g_script.ProcessCommands900To999(943);
    CHECK(g_disableStreaming == 1);
    g_params[0] = 1;
    g_script.ProcessCommands900To999(943);
    CHECK(g_disableStreaming == 0);

    // 944/945 garages.
    Reset();
    ctlLabel = "G1";
    ctlGarage = 1;
    ctlBool = true;
    g_script.ProcessCommands900To999(944);
    CHECK(ctlCompare == 1);
    ctlBool = false;
    g_script.ProcessCommands900To999(945);
    CHECK(ctlCompare == 0);
    ctlGarage = -1;
    g_script.ProcessCommands900To999(944);
    CHECK(ctlCompare == 0);

    // 950 building swap: add, then swap back.
    Reset();
    SetParamF(0, 0); SetParamF(1, 0); SetParamF(2, 0);
    SetParamF(3, 10);
    g_params[4] = 100; g_params[5] = 200;
    ctlCount = 1;
    ctlEntities[0] = reinterpret_cast<CEntity*>(Obj(1));
    Field<CVector>(Obj(1), 0x08) = CVector(1, 0, 0);
    g_script.ProcessCommands900To999(950);
    CHECK(LogHas("ReplaceWithNewModel"));
    CHECK(Field<void*>(g_buildingSwapArray, 0) == Obj(1));
    CHECK(Field<int32>(g_buildingSwapArray, 8) == 200);
    CHECK(Field<int32>(g_buildingSwapArray, 0xC) == 100);
    // Swap back to old model clears the entry.
    g_params[4] = 200; g_params[5] = 100;
    g_script.ProcessCommands900To999(950);
    CHECK(Field<void*>(g_buildingSwapArray, 0) == nullptr);
    CHECK(Field<int32>(g_buildingSwapArray, 8) == -1);

    // 951/954.
    Reset();
    g_params[0] = 0;
    g_script.ProcessCommands900To999(951);
    CHECK(g_processCutsceneOnly == 1);
    SetParamF(0, 5); SetParamF(1, 0); SetParamF(2, 0);
    SetParamF(3, -5); SetParamF(4, 2); SetParamF(5, 3);
    g_script.ProcessCommands900To999(954);
    CHECK_F(ctlFArgs[0], -5.0f);
    CHECK_F(ctlFArgs[3], 5.0f);

    // 956/957 script sphere.
    Reset();
    SetParamF(0, 1); SetParamF(1, 2); SetParamF(2, 3);
    SetParamF(3, 4.5f);
    ctlPeek = 123;
    g_script.ProcessCommands900To999(956);
    CHECK(g_params[0] == (1 << 16));
    CHECK(Field<uint8>(g_scriptSphereArray, 0) == 1);
    CHECK(Field<uint16>(g_scriptSphereArray, 2) == 1);
    CHECK_F(Field<float>(g_scriptSphereArray, 8), 1.0f);
    CHECK_F(Field<float>(g_scriptSphereArray, 0x14), 4.5f);
    g_script.ProcessCommands900To999(957);
    CHECK(Field<uint8>(g_scriptSphereArray, 0) == 0);

    // 959/960.
    Reset();
    Field<void*>(g_players, 0) = Ped(1);
    Field<void*>(Ped(1), 0x540) = g_misc;
    Field<void*>(g_misc, 0) = g_wanted;
    g_params[0] = 0; g_params[1] = 1;
    g_script.ProcessCommands900To999(959);
    CHECK(Field<uint8>(g_wanted, 0x1E) == 0x04);
    CHECK(LogHas("StopAllLawEnforcers"));
    log_.clear();
    g_params[1] = 0;
    g_script.ProcessCommands900To999(959);
    CHECK(Field<uint8>(g_wanted, 0x1E) == 0);
    CHECK(!LogHas("StopAllLawEnforcers"));
    Reset();
    g_params[0] = PedHandle(1);
    Field<uint8>(Ped(1), 0x585) = 1;
    Field<void*>(Ped(1), 0x708) = Veh(2);
    g_script.ProcessCommands900To999(960);
    CHECK(g_params[0] == VehHandle(2));

    // 963/964 onscreen timer (global index via ctlInt).
    Reset();
    ctlInt = 42;
    ctlLabel = "TIME";
    g_params[0] = 1;
    g_script.ProcessCommands900To999(963);
    CHECK(ctlIArgs[0] == 42);
    CHECK(std::strcmp(ctlStr, "TIME") == 0);
    Reset();
    ctlInt = 43;
    ctlLabel = "COUNT";
    g_params[0] = 1; g_params[1] = 7;
    g_script.ProcessCommands900To999(964);
    CHECK(ctlIArgs[0] == 43);
    CHECK(ctlIArgs[1] == 1); // P(0) arg, style 0

    // 965 random car: automobile + bike paths, cap.
    Reset();
    SetParamF(0, 1); SetParamF(1, 2); SetParamF(2, 3);
    SetParamF(3, 90);
    ctlModel = 400;
    Field<void*>(ctlAlloc, 0) = g_vtable;
    Field<int32>(g_modelInfo, 0x6C) = 5;
    g_script.ProcessCommands900To999(965);
    CHECK(LogHas("CAutomobile"));
    CHECK(ctlAllocCount == 1);
    CHECK(reinterpret_cast<std::size_t>(ctlAllocSizes[0]) == 0xBC8);
    CHECK(LogHas("JoinCarWithRoadSystem"));
    CHECK(Field<uint8>(ctlAlloc, 0x5A) == 0x20);
    Reset();
    ctlModel = 481;
    Field<int32>(g_modelInfo, 0x6C) = 9;
    Field<void*>(ctlAlloc, 0) = g_vtable;
    ctlFloat = 0.25f;
    g_script.ProcessCommands900To999(965);
    CHECK(LogHas("CBike"));
    CHECK(reinterpret_cast<std::size_t>(ctlAllocSizes[0]) == 0xA18);
    Reset();
    g_numRandomCars = 0x2D;
    g_script.ProcessCommands900To999(965);
    CHECK(!LogHas("PickRandomCar"));

    // 967/968/969/970/971.
    Reset();
    g_params[0] = 2;
    g_script.ProcessCommands900To999(967);
    CHECK(Field<uint8>(g_wanted, 0x14) == 2);
    g_script.ProcessCommands900To999(968);
    CHECK(LogHas("SetCameraDirectlyInFront"));
    g_params[0] = VehHandle(1);
    Field<uint16>(Veh(1), 0x56A) = 1;
    g_script.ProcessCommands900To999(969);
    CHECK(ctlCompare == 1);
    g_params[0] = ObjHandle(1);
    g_script.ProcessCommands900To999(970);
    CHECK(ctlCompare == 1);
    g_params[0] = -1;
    g_script.ProcessCommands900To999(970);
    CHECK(ctlCompare == 0);
    SetParamF(0, 1); SetParamF(1, 2); SetParamF(2, 3);
    g_script.ProcessCommands900To999(971);
    CHECK(LogHas("LoadScene"));
    CHECK(LogHas("CTimer::Update"));

    // 972..978 stuck car + mission audio.
    Reset();
    g_params[0] = VehHandle(1);
    SetParamF(1, 5.0f); g_params[2] = 1000;
    g_script.ProcessCommands900To999(972);
    CHECK(ctlIArgs[0] == VehHandle(1));
    g_script.ProcessCommands900To999(973);
    CHECK(LogHas("RemoveCarFromCheck"));
    ctlBool = true;
    g_script.ProcessCommands900To999(974);
    CHECK(ctlCompare == 1);
    g_params[0] = 2; g_params[1] = 1234;
    g_script.ProcessCommands900To999(975);
    CHECK(ctlIArgs[0] == 1 && ctlIArgs[1] == 1234);
    ctlInt = 1;
    g_script.ProcessCommands900To999(976);
    CHECK(ctlCompare == 1);
    g_script.ProcessCommands900To999(977);
    CHECK(LogHas("PlayLoadedMissionAudio"));
    ctlBool = true;
    g_script.ProcessCommands900To999(978);
    CHECK(ctlCompare == 1);

    // 979 path node success / failure.
    Reset();
    SetParamF(0, 1); SetParamF(1, 2); SetParamF(2, 3);
    ctlInt = 777;
    ctlBool = true;
    ctlNodeVec = CVector(4, 5, 6);
    ctlFloat = 1.25f;
    g_script.ProcessCommands900To999(979);
    CHECK_F(ParamF(0), 4.0f);
    CHECK_F(ParamF(3), 1.25f);
    CHECK(ctlCompare == 1);
    CHECK(ctlStoreN == 4);
    ctlBool = false;
    g_script.ProcessCommands900To999(979);
    CHECK(g_params[0] == 0 && g_params[3] == 0);
    CHECK(ctlCompare == 0);

    // 981/982/983.
    Reset();
    ctlLabel = "PRINT";
    g_script.ProcessCommands900To999(981);
    CHECK(LogHas("ClearThisPrint"));
    g_script.ProcessCommands900To999(982);
    CHECK(LogHas("ClearThisBigPrint"));
    g_params[0] = 1;
    SetParamF(1, 1); SetParamF(2, 2); SetParamF(3, 3);
    g_script.ProcessCommands900To999(983);
    CHECK(LogHas("SetMissionAudioPosition"));
    CHECK_F(ctlVec.z, 3.0f);

    // 984/985 mobile menu.
    Reset();
    ctlPlayerPed = reinterpret_cast<CPed*>(Ped(1));
    Field<uint8>(Ped(1), 0x585) = 0;
    g_script.ProcessCommands900To999(984);
    CHECK(LogHas("InitForSave"));
    g_script.ProcessCommands900To999(985);
    CHECK(ctlCompare == 1);
    Field<int32>(g_mobileMenu, 0x24) = 1;
    g_script.ProcessCommands900To999(985);
    CHECK(ctlCompare == 0);

    // 988 blip for pickup.
    Reset();
    std::strncpy(g_script.ScriptName, "testscr", 8);
    g_params[0] = 55;
    ctlInt = 66;
    g_script.ProcessCommands900To999(988);
    CHECK(LogHas("SetEntityBlip"));
    CHECK(std::strcmp(ctlStr, "testscr") == 0);
    CHECK(g_params[0] == 66);

    // 990/992/995/996/999.
    Reset();
    SetParamF(0, 0.75f);
    g_script.ProcessCommands900To999(990);
    CHECK_F(g_pedDensityMultiplier, 0.75f);
    g_params[0] = 1;
    g_script.ProcessCommands900To999(992);
    CHECK(g_introTextLines[0x23] == 1);
    g_params[0] = 5;
    g_script.ProcessCommands900To999(995);
    CHECK(g_introRectangles[4] == 1);
    g_params[0] = 1;
    g_script.ProcessCommands900To999(996);
    CHECK(g_introTextLines[0x24] == 1);
    g_params[0] = 123;
    g_script.ProcessCommands900To999(999);
    CHECK(g_itemToFlash == 123);

    // 997 help message: plain + HELP_42 quirk + mini-game gate.
    Reset();
    ctlLabel = "HELP1";
    g_displayHelp = 1;
    g_script.ProcessCommands900To999(997);
    CHECK(LogHas("SetHelpMessage"));
    CHECK(std::strcmp(ctlStr, "HELP1") == 0);
    CHECK(g_addNextBriefs == 1);
    Reset();
    ctlLabel = "HELP_42";
    g_displayHelp = 1;
    g_script.ProcessCommands900To999(997);
    CHECK(Field<uint8>(g_pad, 0x149) == 1);
    Reset();
    ctlLabel = "HELP1";
    g_miniGameInProgress = 1;
    g_script.ProcessCommands900To999(997);
    CHECK(!LogHas("SetHelpMessage"));
    CHECK(g_addNextBriefs == 1);

    // 998 clear help message branches.
    Reset();
    g_pActiveScripts = &g_activeScript;
    std::strncpy(g_activeScript.ScriptName, "strap3", 8);
    g_script.ProcessCommands900To999(998);
    CHECK(!LogHas("SetHelpMessage"));
    Reset();
    g_script.ProcessCommands900To999(998);
    CHECK(LogHas("SetHelpMessage"));
    CHECK(std::strcmp(ctlStr, "(null)") == 0);
    Reset();
    g_pActiveScripts = &g_activeScript;
    std::strncpy(g_activeScript.ScriptName, "heist9", 8);
    g_widgets[162] = g_misc;
    ctlBool = true;
    g_script.ProcessCommands900To999(998);
    CHECK(!LogHas("SetHelpMessage"));

    std::printf("%s (%d failures)\n",
                failures ? "FAIL" : "PASS", failures);
    return failures != 0;
}
