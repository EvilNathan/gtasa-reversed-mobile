// Host tests for CRoadBlocks (reversed, NOT verified on
// device). Externals stubbed here; stubs for symbols already
// reversed/defined in other repo files are weak (attribute in
// front of the out-of-line definition), the rest are strong
// test doubles (FindPlayer*/CGangs/OS_FileRead/MI globals are
// not yet reversed; several have only weak inert stubs in
// collision_stubs.cpp, which a strong stub overrides).
#include "../source/game/Control/RoadBlocks.h"
#include "../source/game/Core/FileMgr.h"
#include "../source/game/Core/FireManager.h"
#include "../source/game/Core/GangWars.h"
#include "../source/game/Core/PathFind.h"
#include "../source/game/Core/Streaming.h"
#include "../source/game/Core/Timer.h"
#include "../source/game/Core/Wanted.h"
#include "../source/game/Core/World.h"
#include "../source/game/Maths/Maths.h"
#include "../source/game/Maths/Matrix.h"
#include "../source/game/Peds/PopCycle.h"
#include "../source/game/Peds/Population.h"
#include "../source/game/Vehicles/DamageMgr.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)
#define WEAK __attribute__((weak))

static std::vector<std::string> g_log;
static void Log(const char* name) { g_log.emplace_back(name); }
static int CountLog(const char* name) {
    int n = 0;
    for (auto& s : g_log)
        if (s == name)
            n++;
    return n;
}
template <typename T>
static T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + off);
}
static bool Near(float a, float b) { return std::fabs(a - b) < 0.001f; }

// ---- configurable state ----
static CVector g_playerCoors;
static void* g_playerVehicle;
static void* g_playerPed;
alignas(16) static uint8 g_wanted[0x40];
static bool g_army, g_fbi, g_swat;
static int32 g_copCarModel = 596;
static int32 g_riotCar = -1;
static bool g_losBlocked;
static CEntity* g_cubeEntities[2];
static int16 g_cubeCount;
static bool g_groundFound = true;
static float g_groundZ = 10.0f;
static bool g_vehicleCanDelete = true, g_pedCanDelete = true,
            g_objectCanDelete = true, g_usesSiren;
static int32 g_chooseGangModel = -1;
static int32 g_lastGangArg = -99;
static float g_heightAboveRoad = 1.0f;
static int32 g_weaponInfoSlot = 7;

// ---- fake entity storage ----
alignas(16) static uint8 g_storage[64][0x1000];
static int g_storageNext;
alignas(16) static uint8 g_matrices[64][0x50];
static int g_matrixNext;
static void* g_vtable[67];
static int g_deleteCount, g_setStaticCount, g_openDoorCount,
    g_blowUpCount;
static int32 g_openDoorDoor[4];
static void FakeDeletingDtor(void*) {
    g_deleteCount++;
    Log("deletingDtor");
}
static void FakeSetIsStatic(void*, bool) { g_setStaticCount++; }
static void FakeOpenDoor(void*, void*, int32, int32 door, float, bool) {
    g_openDoorDoor[g_openDoorCount++] = door;
}
static void FakeBlowUp(void*, bool, bool, bool, bool) { g_blowUpCount++; }
static float FakeHeight(void*) { return g_heightAboveRoad; }
static void InitVtable() {
    for (auto& slot : g_vtable)
        slot = reinterpret_cast<void*>(&FakeDeletingDtor);
    g_vtable[5] = reinterpret_cast<void*>(&FakeSetIsStatic);
    g_vtable[28] = reinterpret_cast<void*>(&FakeOpenDoor);
    g_vtable[43] = reinterpret_cast<void*>(&FakeBlowUp);
    g_vtable[54] = reinterpret_cast<void*>(&FakeHeight);
}
static void* NewStorage(std::size_t size) {
    void* p = g_storage[g_storageNext++ % 64];
    std::memset(p, 0, size < 0x1000 ? size : 0x1000);
    return p;
}
static CMatrix* NewMatrix() {
    void* p = g_matrices[g_matrixNext++ % 64];
    std::memset(p, 0, 0x50);
    CMatrix* m = reinterpret_cast<CMatrix*>(p);
    m->xx = m->yy = m->zz = 1.0f;
    return m;
}
static void InitEntity(void* p, int32 type) {
    At<void*>(p, 0) = g_vtable;
    At<CMatrix*>(p, 0x18) = NewMatrix();
    alignas(16) static uint8 rwObject[0x40];
    alignas(16) static uint8 rwFrame[0x60];
    At<void*>(rwObject, 0x08) = rwFrame;
    At<void*>(p, 0x20) = rwObject;
    At<uint8>(p, 0x5A) = static_cast<uint8>(type);
}

// ---- strong stubs: not yet reversed ----
CWanted* FindPlayerWanted(int32) asm("_Z16FindPlayerWantedi");
CWanted* FindPlayerWanted(int32) {
    return reinterpret_cast<CWanted*>(g_wanted);
}
CVector FindPlayerCoors(int32) asm("_Z15FindPlayerCoorsi");
CVector FindPlayerCoors(int32) { return g_playerCoors; }
CVehicle* FindPlayerVehicle(int32, bool)
    asm("_Z17FindPlayerVehicleib");
CVehicle* FindPlayerVehicle(int32, bool) {
    Log("FindPlayerVehicle");
    return reinterpret_cast<CVehicle*>(g_playerVehicle);
}
class CPed;
CPed* FindPlayerPed(int32) asm("_Z13FindPlayerPedi");
CPed* FindPlayerPed(int32) { return reinterpret_cast<CPed*>(g_playerPed); }
static const uint8* g_fileData;
static int32 g_filePos;
static int32 g_readSizes[4];
static int g_readCount;
int32 OS_FileRead(void*, void*, int32) asm("_Z11OS_FileReadPvS_i");
int32 OS_FileRead(void*, void* data, int32 size) {
    g_readSizes[g_readCount++] = size;
    std::memcpy(data, g_fileData + g_filePos, size);
    g_filePos += size;
    return size;
}
int32 ChooseGangPedModel(int16) asm("_ZN6CGangs18ChooseGangPedModelEs");
int32 ChooseGangPedModel(int16 gang) {
    g_lastGangArg = gang;
    return g_chooseGangModel;
}
char GangInfo[160] asm("_ZN6CGangs4GangE");
uint16 MI_ROADBLOCKFUCKEDCAR1 = 19998;
uint16 MI_ROADWORKBARRIER1 = 19999;

// ---- weak stubs: reversed elsewhere ----
WEAK CPathFind ThePaths;
WEAK CStreamingInfo CStreaming::ms_aInfoForModel[26316];
WEAK uint32 CTimer::m_FrameCounter;
WEAK uint32 CTimer::m_snTimeInMilliseconds;
WEAK CZoneInfo* CPopCycle::m_pCurrZoneInfo;
WEAK void* ModelInfoPtrs[20000]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
WEAK alignas(16) char gFireManager[0x100] asm("gFireManager");
WEAK uint16 nNoTempObjects asm("_ZN7CObject14nNoTempObjectsE");
WEAK extern const float WanderTargetRadius
    asm("_ZN18CTaskComplexWander16ms_fTargetRadiusE");
WEAK extern const float WanderTargetRadius = 0.5f;
WEAK void* WanderCopVtable[32] asm("_ZTV21CTaskComplexWanderCop");

WEAK void CVector::Normalise() {
    float mag = std::sqrt(x * x + y * y + z * z);
    if (mag > 0.0f) {
        x /= mag;
        y /= mag;
        z /= mag;
    } else {
        x = 1.0f;
    }
}
WEAK CMatrix::~CMatrix() {}
WEAK CMatrix& CMatrix::operator=(const CMatrix& other) {
    std::memcpy(this, &other, sizeof(CMatrix));
    return *this;
}
WEAK void CMatrix::SetUnity() {
    float tx_ = tx, ty_ = ty, tz_ = tz;
    std::memset(this, 0, 0x40);
    xx = yy = zz = 1.0f;
    tx = tx_;
    ty = ty_;
    tz = tz_;
}
WEAK void CMatrix::SetTranslate(float x, float y, float z) {
    SetUnity();
    tx = x;
    ty = y;
    tz = z;
}
WEAK void CMatrix::SetTranslateOnly(float x, float y, float z) {
    tx = x;
    ty = y;
    tz = z;
}
WEAK void CMatrix::SetRotate(float, float, float z) {
    float c = std::cos(z), s = std::sin(z);
    xx = c;
    yx = s;
    zx = 0;
    xy = -s;
    yy = c;
    zy = 0;
    xz = 0;
    yz = 0;
    zz = 1;
    tx = ty = tz = 0;
}
WEAK void CMatrix::RotateZ(float angle) {
    float c = std::cos(angle), s = std::sin(angle);
    float nxx = xx * c - xy * s, nyx = yx * c - yy * s,
          nzx = zx * c - zy * s;
    float nxy = xx * s + xy * c, nyy = yx * s + yy * c,
          nzy = zx * s + zy * c;
    xx = nxx;
    yx = nyx;
    zx = nzx;
    xy = nxy;
    yy = nyy;
    zy = nzy;
}
WEAK void CMatrix::RotateY(float angle) {
    float c = std::cos(angle), s = std::sin(angle);
    float nxx = xx * c + xz * s, nyx = yx * c + yz * s,
          nzx = zx * c + zz * s;
    float nxz = -xx * s + xz * c, nyz = -yx * s + yz * c,
          nzz = -zx * s + zz * c;
    xx = nxx;
    yx = nyx;
    zx = nzx;
    xz = nxz;
    yz = nyz;
    zz = nzz;
}
WEAK void CMatrix::UpdateRwMatrix(RwMatrixTag*) const { Log("UpdateRw"); }
WEAK void CSimpleTransform::UpdateRwMatrix(RwMatrixTag*) const {
    Log("UpdateRwSimple");
}
WEAK CVector Multiply3x3(const CVector& vec, const CMatrix& m) {
    return CVector(m.xx * vec.x + m.xy * vec.y + m.xz * vec.z,
                   m.yx * vec.x + m.yy * vec.y + m.yz * vec.z,
                   m.zx * vec.x + m.zy * vec.y + m.zz * vec.z);
}
WEAK CVector operator*(const CMatrix& m, const CVector& vec) {
    CVector r = Multiply3x3(vec, m);
    return CVector(r.x + m.tx, r.y + m.ty, r.z + m.tz);
}
WEAK bool CWanted::AreArmyRequired() { return g_army; }
WEAK bool CWanted::AreFbiRequired() { return g_fbi; }
WEAK bool CWanted::AreSwatRequired() { return g_swat; }
WEAK int32 CStreaming::GetDefaultCopCarModel(uint32) {
    Log("GetDefaultCopCarModel");
    return g_copCarModel;
}
WEAK int32 CPopulation::PickRiotRoadBlockCar() { return g_riotCar; }
WEAK int32 CDamageManager::GetCarNodeIndexFromDoor(eDoors door) {
    return door + 10;
}
static std::string g_openPath, g_openMode;
WEAK unsigned long long CFileMgr::OpenFile(const char* name,
                                           const char* mode) {
    g_openPath = name;
    g_openMode = mode;
    return 0x1234;
}
WEAK int32 CFileMgr::CloseFile(unsigned long long) {
    Log("CloseFile");
    return 0;
}
WEAK void CWorld::Add(CEntity*) { Log("WorldAdd"); }
WEAK void CWorld::Remove(CEntity*) { Log("WorldRemove"); }
WEAK bool CWorld::ProcessLineOfSight(const CVector&, const CVector&,
                                     CColPoint&, CEntity*&, bool, bool,
                                     bool, bool, bool, bool, bool, bool) {
    Log("LOS");
    return g_losBlocked;
}
WEAK void CWorld::FindObjectsIntersectingCube(const CVector&,
                                              const CVector&, int16* count,
                                              int16, CEntity** entities,
                                              bool, bool, bool, bool,
                                              bool) {
    *count = g_cubeCount;
    entities[0] = g_cubeEntities[0];
    entities[1] = g_cubeEntities[1];
}
WEAK float CWorld::FindGroundZFor3DCoord(float, float, float, bool* found,
                                         CEntity**) {
    *found = g_groundFound;
    return g_groundZ;
}
alignas(16) static uint8 g_colModel[0x38];
WEAK CColModel& CEntity::GetColModel() {
    Log("GetColModel");
    return *reinterpret_cast<CColModel*>(g_colModel);
}
WEAK void CEntity::RegisterReference(CEntity**) { Log("RegisterRef"); }
WEAK CFire* CFireManager::StartFire(CEntity*, CEntity*, float, uint8,
                                    uint32, int8) {
    Log("StartFire");
    return nullptr;
}

WEAK bool VehicleUsesSiren(const void*) asm("_ZNK8CVehicle9UsesSirenEv");
WEAK bool VehicleUsesSiren(const void*) { return g_usesSiren; }
WEAK bool VehicleCanBeDeleted(const void*)
    asm("_ZNK8CVehicle12CanBeDeletedEv");
WEAK bool VehicleCanBeDeleted(const void*) { return g_vehicleCanDelete; }
WEAK uint8 ObjectCanBeDeleted(void*) asm("_ZN7CObject12CanBeDeletedEv");
WEAK uint8 ObjectCanBeDeleted(void*) {
    return g_objectCanDelete ? 1 : 0;
}
WEAK uint8 PedCanBeDeleted(void*) asm("_ZN4CPed12CanBeDeletedEv");
WEAK uint8 PedCanBeDeleted(void*) { return g_pedCanDelete ? 1 : 0; }
WEAK void JoinCarWithRoadSystem(void*)
    asm("_ZN8CCarCtrl21JoinCarWithRoadSystemEP8CVehicle");
WEAK void JoinCarWithRoadSystem(void*) { Log("JoinCar"); }
WEAK void SetClumpAlpha(void*, int32)
    asm("_ZN18CVisibilityPlugins13SetClumpAlphaEP7RpClumpi");
WEAK void SetClumpAlpha(void*, int32) { Log("SetClumpAlpha"); }
WEAK void DeleteAllTempObjectsInArea(CVector, float)
    asm("_ZN7CObject26DeleteAllTempObjectsInAreaE7CVectorf");
WEAK void DeleteAllTempObjectsInArea(CVector, float) {
    Log("DeleteTemp");
}
WEAK void FindZCoorForPed(CVector*)
    asm("_ZN13CPedPlacement15FindZCoorForPedEP7CVector");
WEAK void FindZCoorForPed(CVector*) { Log("FindZ"); }
static int32 g_lastWeaponType, g_lastWeaponSlot, g_giveWeaponType;
static uint32 g_giveWeaponAmmo;
WEAK void PedGiveDelayedWeapon(void*, int32, uint32)
    asm("_ZN4CPed17GiveDelayedWeaponE11eWeaponTypej");
WEAK void PedGiveDelayedWeapon(void*, int32 type, uint32 ammo) {
    g_giveWeaponType = type;
    g_giveWeaponAmmo = ammo;
    Log("GiveDelayedWeapon");
}
WEAK void PedSetCurrentWeaponByType(void*, int32)
    asm("_ZN4CPed16SetCurrentWeaponE11eWeaponType");
WEAK void PedSetCurrentWeaponByType(void*, int32 type) {
    g_lastWeaponType = type;
    Log("SetWeaponType");
}
WEAK void PedSetCurrentWeaponBySlot(void*, int32)
    asm("_ZN4CPed16SetCurrentWeaponEi");
WEAK void PedSetCurrentWeaponBySlot(void*, int32 slot) {
    g_lastWeaponSlot = slot;
    Log("SetWeaponSlot");
}
alignas(16) static uint8 g_weaponInfo[0x40];
WEAK void* GetWeaponInfo(int32, int8)
    asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
WEAK void* GetWeaponInfo(int32, int8) {
    At<int32>(g_weaponInfo, 0x14) = g_weaponInfoSlot;
    return g_weaponInfo;
}

static int32 g_objectModel, g_carModel, g_copPedType, g_civilianModel;
static int32 g_civilianPedType;
WEAK void* ObjectNew(std::size_t) asm("_ZN7CObjectnwEm");
WEAK void* ObjectNew(std::size_t size) { return NewStorage(size); }
WEAK void ObjectCtor(void*, int32, bool) asm("_ZN7CObjectC1Eib");
WEAK void ObjectCtor(void* p, int32 model, bool) {
    g_objectModel = model;
    InitEntity(p, 4);
    Log("ObjectCtor");
}
WEAK void* VehicleNew(std::size_t) asm("_ZN8CVehiclenwEm");
WEAK void* VehicleNew(std::size_t size) { return NewStorage(size); }
WEAK void AutomobileCtor(void*, int32, uint8, uint8)
    asm("_ZN11CAutomobileC1Eihh");
WEAK void AutomobileCtor(void* p, int32 model, uint8, uint8) {
    g_carModel = model;
    InitEntity(p, 2);
    At<void*>(p, 0x800 + 12 * 8) = p; // m_aCarNodes[door2 node]
    At<void*>(p, 0x800 + 13 * 8) = p; // m_aCarNodes[door3 node]
    Log("AutomobileCtor");
}
WEAK void AutomobilePlaceOnRoadProperly(void*)
    asm("_ZN11CAutomobile19PlaceOnRoadProperlyEv");
WEAK void AutomobilePlaceOnRoadProperly(void*) { Log("PlaceOnRoad"); }
WEAK void AutomobileSetTotalDamage(void*, bool)
    asm("_ZN11CAutomobile14SetTotalDamageEb");
WEAK void AutomobileSetTotalDamage(void*, bool) { Log("TotalDamage"); }
WEAK void* PedNew(std::size_t) asm("_ZN4CPednwEm");
WEAK void* PedNew(std::size_t size) { return NewStorage(size); }
WEAK void CopPedCtor(void*, int32) asm("_ZN7CCopPedC1E8eCopType");
WEAK void CopPedCtor(void* p, int32 copType) {
    g_copPedType = copType;
    InitEntity(p, 3);
    alignas(16) static uint8 intelligence[0x100];
    At<void*>(p, 0x538) = intelligence;
    Log("CopPedCtor");
}
WEAK void CivilianPedCtor(void*, int32, uint32)
    asm("_ZN12CCivilianPedC1E8ePedTypej");
WEAK void CivilianPedCtor(void* p, int32 pedType, uint32 model) {
    g_civilianPedType = pedType;
    g_civilianModel = static_cast<int32>(model);
    InitEntity(p, 3);
    alignas(16) static uint8 intelligence[0x100];
    At<void*>(p, 0x538) = intelligence;
    Log("CivilianPedCtor");
}
WEAK void* TaskNew(std::size_t) asm("_ZN5CTasknwEm");
WEAK void* TaskNew(std::size_t size) { return NewStorage(size); }
static int32 g_wanderDir;
WEAK void TaskComplexWanderCtor(void*, int32, uint8, bool, float)
    asm("_ZN18CTaskComplexWanderC2Eihbf");
WEAK void TaskComplexWanderCtor(void* p, int32, uint8 dir, bool,
                                float) {
    g_wanderDir = dir;
    std::memset(static_cast<char*>(p) + 8, 0xAA, 0x68);
    Log("WanderCtor");
}
WEAK void TaskSimpleStandStillCtor(void*, int32, bool, bool, float)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
WEAK void TaskSimpleStandStillCtor(void*, int32, bool, bool, float) {
    Log("StandStillCtor");
}
WEAK void TaskComplexKillPedOnFootCtor(void*, void*, int32, uint32,
                                       uint32, uint32, int32)
    asm("_ZN25CTaskComplexKillPedOnFootC1EP4CPedijjji");
WEAK void TaskComplexKillPedOnFootCtor(void*, void*, int32, uint32,
                                       uint32, uint32, int32) {
    Log("KillCtor");
}
static int32 g_setTaskSlots[8];
static int g_setTaskCount;
WEAK void TaskManagerSetTask(void*, void*, int32, bool)
    asm("_ZN12CTaskManager7SetTaskEP5CTaskib");
WEAK void TaskManagerSetTask(void*, void*, int32 slot, bool) {
    g_setTaskSlots[g_setTaskCount++] = slot;
    Log("SetTask");
}
WEAK void EventScriptCommandCtor(void*, int32, void*, bool)
    asm("_ZN19CEventScriptCommandC1EiP5CTaskb");
WEAK void EventScriptCommandCtor(void*, int32, void*, bool) {
    Log("EventCtor");
}
WEAK void EventScriptCommandDtor(void*)
    asm("_ZN19CEventScriptCommandD1Ev");
WEAK void EventScriptCommandDtor(void*) { Log("EventDtor"); }
WEAK void EventGroupAdd(void*, void*, bool)
    asm("_ZN11CEventGroup3AddER6CEventb");
WEAK void EventGroupAdd(void*, void*, bool) { Log("EventAdd"); }

// ---- helpers ----
alignas(16) static uint8 g_modelInfo[20000][0x40];
alignas(16) static uint8 g_colModels[20000][0x38];
static void SetBoundBox(int32 model, CVector mn, CVector mx,
                        float radius) {
    void* info = g_modelInfo[model];
    void* col = g_colModels[model];
    std::memset(info, 0, 0x40);
    std::memset(col, 0, 0x38);
    At<void*>(info, 0x30) = col;
    At<CVector>(col, 0x00) = mn;
    At<CVector>(col, 0x0C) = mx;
    At<float>(col, 0x24) = radius;
    ModelInfoPtrs[model] = info;
}
static void Reset() {
    g_log.clear();
    g_storageNext = 0;
    g_matrixNext = 0;
    g_deleteCount = g_setStaticCount = g_openDoorCount = 0;
    g_blowUpCount = 0;
    g_setTaskCount = 0;
    g_cubeCount = 0;
    g_cubeEntities[0] = g_cubeEntities[1] = nullptr;
    g_groundFound = true;
    g_groundZ = 10.0f;
    g_vehicleCanDelete = g_pedCanDelete = g_objectCanDelete = true;
    g_usesSiren = false;
    g_army = g_fbi = g_swat = false;
    g_copCarModel = 596;
    g_riotCar = -1;
    g_losBlocked = false;
    g_playerCoors = CVector(0, 0, 0);
    g_playerVehicle = nullptr;
    g_heightAboveRoad = 1.0f;
    nNoTempObjects = 0;
    CTimer::m_snTimeInMilliseconds = 1000;
    CTimer::m_FrameCounter = 0;
    std::memset(g_wanted, 0, sizeof(g_wanted));
    for (int i = 0; i < 20000; i++)
        CStreaming::ms_aInfoForModel[i].m_status = 0;
    CRoadBlocks::ClearScriptRoadBlocks();
    CRoadBlocks::NumRoadBlocks = 0;
    CRoadBlocks::bGenerateDynamicRoadBlocks = false;
    std::memset(CRoadBlocks::InOrOut, 0, 325);
}
static CEntity* MakeEntity(int32 type) {
    void* p = NewStorage(0x1000);
    InitEntity(p, type);
    return static_cast<CEntity*>(p);
}

int main() {
    InitVtable();

    // Init: reads count + 325 nodes, InOrOut all 1, script cleared.
    Reset();
    static uint8 fileData[4 + 325 * 4];
    std::memset(fileData, 0, sizeof(fileData));
    At<int32>(fileData, 0) = 3;
    At<CNodeAddress>(fileData, 4) = CNodeAddress(1, 2);
    g_fileData = fileData;
    g_filePos = 0;
    g_readCount = 0;
    CRoadBlocks::aScriptRoadBlocks[0].bActive = 1;
    CRoadBlocks::bGenerateDynamicRoadBlocks = true;
    CRoadBlocks::Init();
    CHECK(g_openPath == "data\\paths\\roadblox.dat");
    CHECK(g_openMode == "rb");
    CHECK(g_readCount == 2 && g_readSizes[0] == 4 &&
          g_readSizes[1] == 325 * 4);
    CHECK(CRoadBlocks::NumRoadBlocks == 3);
    CHECK(CRoadBlocks::RoadBlockNodes[0].Region == 1);
    CHECK(CRoadBlocks::RoadBlockNodes[0].Index == 2);
    CHECK(!CRoadBlocks::bGenerateDynamicRoadBlocks);
    CHECK(CRoadBlocks::aScriptRoadBlocks[0].bActive == 0);
    for (int i = 0; i < 325; i++)
        CHECK(CRoadBlocks::InOrOut[i] == 1);
    CHECK(CountLog("CloseFile") == 1);

    // Register: first free slot, gang flag, full table ignored.
    Reset();
    CRoadBlocks::RegisterScriptRoadBlock(CVector(1, 2, 3),
                                         CVector(4, 5, 6), true);
    CHECK(CRoadBlocks::aScriptRoadBlocks[0].bActive == 1);
    CHECK(CRoadBlocks::aScriptRoadBlocks[0].bSafeToCreate == 1);
    CHECK(CRoadBlocks::aScriptRoadBlocks[0].bGangRoadBlock == 1);
    CHECK(Near(CRoadBlocks::aScriptRoadBlocks[0].Coors2.x, 4.0f));
    for (int i = 0; i < 15; i++)
        CRoadBlocks::RegisterScriptRoadBlock(CVector(0, 0, 0),
                                             CVector(0, 0, 0), false);
    CHECK(CRoadBlocks::aScriptRoadBlocks[15].bActive == 1);
    CHECK(CRoadBlocks::aScriptRoadBlocks[15].bGangRoadBlock == 0);
    CRoadBlocks::RegisterScriptRoadBlock(CVector(9, 9, 9),
                                         CVector(9, 9, 9), true);
    CHECK(Near(CRoadBlocks::aScriptRoadBlocks[15].Coors1.x, 0.0f));
    CRoadBlocks::ClearScriptRoadBlocks();
    CHECK(CRoadBlocks::aScriptRoadBlocks[0].bActive == 0);
    // Clear only touches bActive.
    CHECK(CRoadBlocks::aScriptRoadBlocks[0].bGangRoadBlock == 1);

    // GetRoadBlockNodeInfo.
    Reset();
    static CPathNode nodes[4];
    static CCarPathLink links[4];
    static CLinkAddress adj[4];
    std::memset(nodes, 0, sizeof(nodes));
    std::memset(links, 0, sizeof(links));
    ThePaths.pNodes[0] = nodes;
    ThePaths.pLinks[0] = links;
    ThePaths.pAdjacentLinks[0] = adj;
    nodes[0].IndexAdjacentNodes = 0;
    adj[0].Set(0, 0);
    adj[1].Set(0, 1);
    links[0].CoorsX = 0;
    links[0].CoorsY = 0;
    links[0].LanesTo = 1;
    links[0].LanesFro = 1;
    links[1].CoorsX = 80;
    links[1].CoorsY = 0;
    links[1].LanesTo = 2;
    links[1].LanesFro = 1;
    float width = -1.0f;
    CVector vec(9, 9, 9);
    CHECK(CRoadBlocks::GetRoadBlockNodeInfo(CNodeAddress(0, 0), width,
                                            vec));
    CHECK(Near(width, 5.0f + 5.0f * 3.0f));
    // (dy, -dx) normalised = (0,-1,0)
    CHECK(Near(vec.x, 0.0f) && Near(vec.y, -1.0f) && Near(vec.z, 0.0f));
    // Tie in lanes: width from link2 (same value), still succeeds.
    links[1].LanesTo = 1;
    CHECK(CRoadBlocks::GetRoadBlockNodeInfo(CNodeAddress(0, 0), width,
                                            vec));
    CHECK(Near(width, 15.0f));
    // Unloaded link region: false, outputs untouched.
    adj[1].Set(5, 0);
    ThePaths.pNodes[5] = nullptr;
    width = -7.0f;
    vec = CVector(9, 9, 9);
    CHECK(!CRoadBlocks::GetRoadBlockNodeInfo(CNodeAddress(0, 0), width,
                                             vec));
    CHECK(Near(width, -7.0f) && Near(vec.x, 9.0f));
    ThePaths.pNodes[0] = nullptr;

    // ClearSpaceForRoadBlockObject.
    Reset();
    g_cubeCount = 3;
    CHECK(!CRoadBlocks::ClearSpaceForRoadBlockObject(CVector(0, 0, 0),
                                                      CVector(1, 1, 1)));
    g_cubeCount = 0;
    CHECK(CRoadBlocks::ClearSpaceForRoadBlockObject(CVector(0, 0, 0),
                                                    CVector(1, 1, 1)));
    // Deletable ped: removed + deleted.
    CEntity* ped = MakeEntity(3);
    g_cubeEntities[0] = ped;
    g_cubeCount = 1;
    CHECK(CRoadBlocks::ClearSpaceForRoadBlockObject(CVector(0, 0, 0),
                                                    CVector(1, 1, 1)));
    CHECK(CountLog("WorldRemove") == 1 && g_deleteCount == 1);
    // Ped that cannot be deleted blocks.
    Reset();
    ped = MakeEntity(3);
    g_pedCanDelete = false;
    g_cubeEntities[0] = ped;
    g_cubeCount = 1;
    CHECK(!CRoadBlocks::ClearSpaceForRoadBlockObject(CVector(0, 0, 0),
                                                     CVector(1, 1, 1)));
    CHECK(g_deleteCount == 0);
    // Vehicle with bCreateRoadBlockPeds (flags bit20) kept.
    Reset();
    CEntity* veh = MakeEntity(2);
    At<uint64>(veh, 0x568) = uint64(1) << 20;
    g_cubeEntities[0] = veh;
    g_cubeCount = 1;
    CHECK(CRoadBlocks::ClearSpaceForRoadBlockObject(CVector(0, 0, 0),
                                                    CVector(1, 1, 1)));
    CHECK(g_deleteCount == 0);
    // Vehicle that cannot be deleted blocks.
    Reset();
    veh = MakeEntity(2);
    g_vehicleCanDelete = false;
    g_cubeEntities[0] = veh;
    g_cubeCount = 1;
    CHECK(!CRoadBlocks::ClearSpaceForRoadBlockObject(CVector(0, 0, 0),
                                                     CVector(1, 1, 1)));
    // Object created by mission (ObjectCreatedBy == 1) blocks.
    Reset();
    CEntity* obj = MakeEntity(4);
    At<uint8>(obj, 0x1A0) = 1;
    g_cubeEntities[0] = obj;
    g_cubeCount = 1;
    CHECK(!CRoadBlocks::ClearSpaceForRoadBlockObject(CVector(0, 0, 0),
                                                     CVector(1, 1, 1)));
    // Unknown type blocks.
    Reset();
    obj = MakeEntity(1);
    g_cubeEntities[0] = obj;
    g_cubeCount = 1;
    CHECK(!CRoadBlocks::ClearSpaceForRoadBlockObject(CVector(0, 0, 0),
                                                     CVector(1, 1, 1)));

    // GenerateRoadBlocks: gate off -> dynamic flag cleared,
    // script slot far away re-arms bSafeToCreate.
    Reset();
    CRoadBlocks::RegisterScriptRoadBlock(CVector(200, 0, 0),
                                         CVector(210, 0, 0), true);
    CRoadBlocks::aScriptRoadBlocks[0].bSafeToCreate = 0;
    CRoadBlocks::bGenerateDynamicRoadBlocks = true;
    CRoadBlocks::GenerateRoadBlocks();
    CHECK(!CRoadBlocks::bGenerateDynamicRoadBlocks);
    CHECK(CRoadBlocks::aScriptRoadBlocks[0].bSafeToCreate == 1);
    // Script slot near + safe: gang create with no riot car
    // returns early, bSafeToCreate cleared.
    Reset();
    g_riotCar = -1;
    CRoadBlocks::RegisterScriptRoadBlock(CVector(0, 0, 0),
                                         CVector(10, 0, 0), true);
    CRoadBlocks::GenerateRoadBlocks();
    CHECK(CRoadBlocks::aScriptRoadBlocks[0].bSafeToCreate == 0);
    // Near but not safe: nothing happens.
    Reset();
    CRoadBlocks::RegisterScriptRoadBlock(CVector(0, 0, 0),
                                         CVector(10, 0, 0), true);
    CRoadBlocks::aScriptRoadBlocks[0].bSafeToCreate = 0;
    CRoadBlocks::GenerateRoadBlocks();
    CHECK(CRoadBlocks::aScriptRoadBlocks[0].bSafeToCreate == 0);
    CHECK(CountLog("WorldAdd") == 0);

    // Dynamic: far node clears InOrOut, flag set, memset on
    // transition.
    Reset();
    static CPathNode dynNodes[4];
    static CCarPathLink dynLinks[4];
    static CLinkAddress dynAdj[4];
    std::memset(dynNodes, 0, sizeof(dynNodes));
    std::memset(dynLinks, 0, sizeof(dynLinks));
    ThePaths.pNodes[0] = dynNodes;
    ThePaths.pLinks[0] = dynLinks;
    ThePaths.pAdjacentLinks[0] = dynAdj;
    dynNodes[0].CoorsX = 8000; // 1000 units away
    dynNodes[0].IndexAdjacentNodes = 0;
    dynAdj[0].Set(0, 0);
    dynAdj[1].Set(0, 1);
    At<uint16>(g_wanted, 0x1C) = 100; // m_nChanceOnRoadBlock
    g_playerVehicle = MakeEntity(2);
    CRoadBlocks::NumRoadBlocks = 1;
    CRoadBlocks::RoadBlockNodes[0] = CNodeAddress(0, 0);
    std::memset(CRoadBlocks::InOrOut, 0, 325);
    CRoadBlocks::GenerateRoadBlocks();
    CHECK(CRoadBlocks::bGenerateDynamicRoadBlocks);
    CHECK(CRoadBlocks::InOrOut[0] == 0); // far: cleared again
    CHECK(CRoadBlocks::InOrOut[1] == 1); // memset on transition
    // Near node, Width byte 0, no partner: fallback create
    // reaches barrier handling (huge barrier -> no objects).
    Reset();
    ThePaths.pNodes[0] = dynNodes;
    ThePaths.pLinks[0] = dynLinks;
    ThePaths.pAdjacentLinks[0] = dynAdj;
    dynNodes[0].CoorsX = 0;
    dynNodes[0].CoorsY = 0;
    dynNodes[0].Width = 0;
    dynLinks[0].CoorsX = 0;
    dynLinks[0].CoorsY = 0;
    dynLinks[0].LanesTo = 1;
    dynLinks[1].CoorsX = 80;
    dynLinks[1].CoorsY = 0;
    dynLinks[1].LanesTo = 1;
    At<uint16>(g_wanted, 0x1C) = 128; // rand&127 always below
    g_playerVehicle = MakeEntity(2);
    CRoadBlocks::NumRoadBlocks = 1;
    CRoadBlocks::RoadBlockNodes[0] = CNodeAddress(0, 0);
    SetBoundBox(596, CVector(-50, -50, -1), CVector(50, 50, 1), 5);
    SetBoundBox(19999, CVector(-50, -1, -1), CVector(50, 1, 1), 5);
    CStreaming::ms_aInfoForModel[596].m_status = 1;
    CRoadBlocks::bGenerateDynamicRoadBlocks = true; // no memset
    CRoadBlocks::GenerateRoadBlocks();
    CHECK(CRoadBlocks::InOrOut[0] == 1);
    CHECK(CountLog("DeleteTemp") == 1); // fallback create ran
    ThePaths.pNodes[0] = nullptr;

    // Create: gang with no riot car returns.
    Reset();
    g_riotCar = -1;
    CRoadBlocks::CreateRoadBlockBetween2Points(CVector(0, 0, 0),
                                               CVector(20, 0, 0), 1);
    CHECK(CountLog("WorldAdd") == 0);
    // Cop model 523 returns.
    Reset();
    g_copCarModel = 523;
    CStreaming::ms_aInfoForModel[523].m_status = 1;
    CRoadBlocks::CreateRoadBlockBetween2Points(CVector(0, 0, 0),
                                               CVector(20, 0, 0), 0);
    CHECK(CountLog("WorldAdd") == 0);
    // Narrow non-gang: barriers only.
    Reset();
    SetBoundBox(596, CVector(-3, -1, -1), CVector(3, 1, 1), 5);
    SetBoundBox(19999, CVector(-1, -0.5f, -0.5f),
                CVector(1, 0.5f, 0.5f), 2);
    CStreaming::ms_aInfoForModel[596].m_status = 1;
    std::srand(1);
    CRoadBlocks::CreateRoadBlockBetween2Points(CVector(0, 0, 0),
                                               CVector(1.5f, 0, 0), 0);
    // CarWidth 2.2 > Width 1.5 (facing needs CarLength 8):
    // barrier length 2.5, NumObjects 0 -> delete-temp only.
    CHECK(CountLog("DeleteTemp") == 1);
    CHECK(CountLog("ObjectCtor") == 0);
    // Wider: barrier objects created.
    Reset();
    SetBoundBox(596, CVector(-3, -1, -1), CVector(3, 1, 1), 5);
    SetBoundBox(19999, CVector(-1, -0.5f, -0.5f),
                CVector(1, 0.5f, 0.5f), 2);
    CStreaming::ms_aInfoForModel[596].m_status = 1;
    // Width 2.1 < CarWidth 2.2 but barrier length 2.5 -> 0.
    // Use Width 2.19 with shorter barrier instead:
    SetBoundBox(19999, CVector(-0.25f, -0.5f, -0.5f),
                CVector(0.25f, 0.5f, 0.5f), 2);
    std::srand(1);
    CRoadBlocks::CreateRoadBlockBetween2Points(CVector(0, 0, 0),
                                               CVector(2.19f, 0, 0), 0);
    CHECK(CountLog("ObjectCtor") >= 1);
    CHECK(g_objectModel == 19999);
    CHECK(nNoTempObjects == CountLog("ObjectCtor"));

    // Army rhino: one car, not facing, flags/fields set.
    Reset();
    g_army = true;
    SetBoundBox(433, CVector(-3, -1, -1), CVector(3, 1, 1), 5);
    SetBoundBox(19999, CVector(-50, -1, -1), CVector(50, 1, 1), 5);
    CStreaming::ms_aInfoForModel[433].m_status = 1;
    CRoadBlocks::CreateRoadBlockBetween2Points(CVector(0, 0, 0),
                                               CVector(3, 0, 0), 0);
    CHECK(g_carModel == 433);
    CHECK(CountLog("AutomobileCtor") == 1);
    CHECK(CountLog("WorldAdd") == 1);
    CHECK(CountLog("JoinCar") == 1);
    CHECK(CountLog("PlaceOnRoad") == 1);
    CHECK(g_setStaticCount == 1);
    // Gang wreck object (seed 3: bPlaceOnSide).
    Reset();
    g_riotCar = 500;
    SetBoundBox(500, CVector(-3, -1, -1), CVector(3, 1, 1), 5);
    std::srand(3);
    CRoadBlocks::CreateRoadBlockBetween2Points(CVector(0, 0, 0),
                                               CVector(3, 0, 0), 1);
    CHECK(CountLog("ObjectCtor") == 1);
    CHECK(g_objectModel == 19998);
    CHECK(CountLog("StartFire") == 1);
    CHECK(CountLog("AutomobileCtor") == 0);
    CHECK(nNoTempObjects == 1);
    // Gang car, roll 0 (seed 7): total damage, no fire.
    Reset();
    g_riotCar = 500;
    SetBoundBox(500, CVector(-3, -1, -1), CVector(3, 1, 1), 5);
    std::srand(7);
    CRoadBlocks::CreateRoadBlockBetween2Points(CVector(0, 0, 0),
                                               CVector(3, 0, 0), 1);
    CHECK(CountLog("AutomobileCtor") == 1);
    CHECK(CountLog("TotalDamage") == 1);
    CHECK(g_blowUpCount == 0);
    // Gang car, roll 3 (seed 1): blow up + fire.
    Reset();
    g_riotCar = 500;
    SetBoundBox(500, CVector(-3, -1, -1), CVector(3, 1, 1), 5);
    std::srand(1);
    CRoadBlocks::CreateRoadBlockBetween2Points(CVector(0, 0, 0),
                                               CVector(3, 0, 0), 1);
    CHECK(CountLog("AutomobileCtor") == 1);
    CHECK(g_blowUpCount == 1);
    CHECK(CountLog("StartFire") == 1);
    // Facing cop car (seed 1 first rand odd): doors opened.
    Reset();
    SetBoundBox(596, CVector(-3, -1, -1), CVector(3, 1, 1), 5);
    SetBoundBox(19999, CVector(-50, -1, -1), CVector(50, 1, 1), 5);
    CStreaming::ms_aInfoForModel[596].m_status = 1;
    std::srand(1);
    // Width 8 = CarLength; second car needs >=2.2 more.
    CRoadBlocks::CreateRoadBlockBetween2Points(CVector(0, 0, 0),
                                               CVector(8, 0, 0), 0);
    CHECK(CountLog("AutomobileCtor") == 1);
    CHECK(CountLog("WorldAdd") == 1);
    CHECK(g_openDoorCount == 2);
    CHECK(g_openDoorDoor[0] == 2 && g_openDoorDoor[1] == 3);

    // GenerateRoadBlockPedsForCar: cop enforcer (SWAT, van).
    Reset();
    alignas(16) static uint8 zoneInfo[0x40];
    std::memset(zoneInfo, 0, sizeof(zoneInfo));
    CPopCycle::m_pCurrZoneInfo =
        reinterpret_cast<CZoneInfo*>(zoneInfo);
    CEntity* car = MakeEntity(2);
    At<int16>(car, 0x32) = 427;
    At<uint8>(car, 0x620) = 2; // NumPedsForRoadBlock
    At<float>(g_colModel, 0x24) = 4.0f; // vehicle col radius
    SetBoundBox(596, CVector(-3, -1, -1), CVector(3, 1, 1), 2.0f);
    CStreaming::ms_aInfoForModel[285].m_status = 1;
    g_playerVehicle = car; // discarded twice (quirk)
    std::srand(1);
    CHECK(CRoadBlocks::GenerateRoadBlockPedsForCar(
        reinterpret_cast<CVehicle*>(car), 0, PEDTYPE_COP));
    CHECK(CountLog("FindPlayerVehicle") == 2);
    CHECK(CountLog("CopPedCtor") == 2);
    CHECK(g_copPedType == 2);
    CHECK(CountLog("SetWeaponType") == 0); // loaded SWAT
    CHECK(CountLog("WanderCtor") == 2);
    CHECK(g_setTaskCount == 4);
    CHECK(g_setTaskSlots[0] == 3 && g_setTaskSlots[1] == 4);
    CHECK(CountLog("WorldAdd") == 2);
    CHECK(CountLog("EventAdd") == 2);
    CHECK(CountLog("RegisterRef") == 2);
    // Cop car regular: copType 0, weapon 22 set.
    Reset();
    CPopCycle::m_pCurrZoneInfo =
        reinterpret_cast<CZoneInfo*>(zoneInfo);
    car = MakeEntity(2);
    At<int16>(car, 0x32) = 596;
    At<uint8>(car, 0x620) = 1;
    At<float>(g_colModel, 0x24) = 2.0f;
    SetBoundBox(596, CVector(-3, -1, -1), CVector(3, 1, 1), 2.0f);
    std::srand(1);
    CHECK(CRoadBlocks::GenerateRoadBlockPedsForCar(
        reinterpret_cast<CVehicle*>(car), 2, PEDTYPE_COP));
    CHECK(g_copPedType == 0);
    CHECK(g_lastWeaponType == 22);
    // NumPeds 0: returns true, no peds, col/cop-car still read.
    Reset();
    CPopCycle::m_pCurrZoneInfo =
        reinterpret_cast<CZoneInfo*>(zoneInfo);
    car = MakeEntity(2);
    At<int16>(car, 0x32) = 427;
    At<uint8>(car, 0x620) = 0;
    At<float>(g_colModel, 0x24) = 2.0f;
    SetBoundBox(596, CVector(-3, -1, -1), CVector(3, 1, 1), 2.0f);
    CHECK(CRoadBlocks::GenerateRoadBlockPedsForCar(
        reinterpret_cast<CVehicle*>(car), 0, PEDTYPE_COP));
    CHECK(CountLog("CopPedCtor") == 0);
    CHECK(CountLog("GetColModel") == 1);
    CHECK(CountLog("GetDefaultCopCarModel") == 1);
    // Gang: strength on gang 2, model chosen, weapon1 (seed 1
    // RandomInt 27 < 33).
    Reset();
    std::memset(zoneInfo, 0, sizeof(zoneInfo));
    zoneInfo[2] = 5;
    CPopCycle::m_pCurrZoneInfo =
        reinterpret_cast<CZoneInfo*>(zoneInfo);
    g_chooseGangModel = 102;
    std::memset(GangInfo, 0, sizeof(GangInfo));
    At<int32>(GangInfo, 0x04) = 22;
    At<int32>(GangInfo, 0x08) = 23;
    At<int32>(GangInfo, 0x0C) = 24;
    car = MakeEntity(2);
    At<uint8>(car, 0x620) = 1;
    At<float>(g_colModel, 0x24) = 2.0f;
    SetBoundBox(596, CVector(-3, -1, -1), CVector(3, 1, 1), 2.0f);
    std::srand(1);
    CHECK(CRoadBlocks::GenerateRoadBlockPedsForCar(
        reinterpret_cast<CVehicle*>(car), 0, PEDTYPE_GANG1));
    CHECK(g_lastGangArg == 2);
    CHECK(CountLog("CivilianPedCtor") == 1);
    CHECK(g_civilianModel == 102);
    CHECK(g_giveWeaponType == 22);
    CHECK(g_giveWeaponAmmo == 25001);
    CHECK(g_lastWeaponSlot == g_weaponInfoSlot);
    CHECK(CountLog("WanderCtor") == 0);
    // Gang model search fails: return false.
    Reset();
    std::memset(zoneInfo, 0, sizeof(zoneInfo));
    zoneInfo[0] = 5;
    CPopCycle::m_pCurrZoneInfo =
        reinterpret_cast<CZoneInfo*>(zoneInfo);
    g_chooseGangModel = -1;
    car = MakeEntity(2);
    At<uint8>(car, 0x620) = 1;
    CHECK(!CRoadBlocks::GenerateRoadBlockPedsForCar(
        reinterpret_cast<CVehicle*>(car), 0, PEDTYPE_GANG1));
    CHECK(CountLog("CivilianPedCtor") == 0);
    // All gang strengths 0: quirk, proceeds with modelId 0.
    Reset();
    std::memset(zoneInfo, 0, sizeof(zoneInfo));
    CPopCycle::m_pCurrZoneInfo =
        reinterpret_cast<CZoneInfo*>(zoneInfo);
    g_chooseGangModel = -1;
    std::memset(GangInfo, 0, sizeof(GangInfo));
    car = MakeEntity(2);
    At<uint8>(car, 0x620) = 1;
    At<float>(g_colModel, 0x24) = 2.0f;
    SetBoundBox(596, CVector(-3, -1, -1), CVector(3, 1, 1), 2.0f);
    std::srand(1);
    CHECK(CRoadBlocks::GenerateRoadBlockPedsForCar(
        reinterpret_cast<CVehicle*>(car), 1, PEDTYPE_GANG3));
    CHECK(CountLog("CivilianPedCtor") == 1);
    CHECK(g_civilianModel == 0);
    CHECK(CountLog("GiveDelayedWeapon") == 0); // weapon fields 0

    if (failures) {
        std::printf("%d failures\n", failures);
        return 1;
    }
    std::printf("all road block tests passed\n");
    return 0;
}
