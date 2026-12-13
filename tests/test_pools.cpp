// Host tests for CPools. No device, no game process.
// Weak stubs for the already-reversed/external symbols Pools.cpp
// calls come first; they record calls and drive the save/load
// work buffer so the tests can parse/produce the byte stream.
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "../source/game/Core/Pools.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- external storage (original mangled names) ----
uint8 g_IsMissionSave asm("IsMissionSave");
uint8 g_UseDataFence asm("UseDataFence");
int32 g_currentSaveFenceCount asm("currentSaveFenceCount");
uint16 g_DataFence asm("DataFence");
uint8 g_DoingCheckpointLoad asm("DoingCheckpointLoad");
void* g_loadingPed asm("loadingPed");
void* g_missionScript asm("missionScript");
uint8 g_TheCamera[0x1000] asm("TheCamera");
uint8 g_Players[0x1000] asm("_ZN6CWorld7PlayersE");
uint8 g_ms_bFailed asm("_ZN19CGenericGameStorage10ms_bFailedE");
static void* g_modelInfoPtrs[4000];
void** g_ms_modelInfoPtrs asm("_ZN10CModelInfo16ms_modelInfoPtrsE") =
    g_modelInfoPtrs;
uint8 g_ScriptResourceManager[0x100]
    asm("_ZN11CTheScripts21ScriptResourceManagerE");
uint8 g_MissionCleanUp asm("_ZN11CTheScripts14MissionCleanUpE");
uint8 g_m_bIsActive[0x20] asm("_ZN19CDecisionMakerTypes11m_bIsActiveE");
uint8 g_ScriptReferenceIndex[0x40]
    asm("_ZN19CDecisionMakerTypes20ScriptReferenceIndexE");
uint8 g_m_types[0x20] asm("_ZN19CDecisionMakerTypes7m_typesE");
static uint8 g_pedDecisionTypes[0xF1C0];
void* g_m_pPedDecisionTypes
    asm("_ZN19CDecisionMakerTypes19m_pPedDecisionTypesE") =
        g_pedDecisionTypes;
uint8 g_OnscnTimer[0x200] asm("_ZN12CUserDisplay10OnscnTimerE");
float g_CarDensityMultiplier asm("_ZN8CCarCtrl20CarDensityMultiplierE");
uint8 g_bAllowEmergency asm("_ZN8CCarCtrl34bAllowEmergencyServicesToBeCreatedE");
int32 g_NumRandomCars asm("_ZN8CCarCtrl13NumRandomCarsE");
float g_PedDensityMultiplier asm("_ZN11CPopulation20PedDensityMultiplierE");
uint8 g_dontGang asm("_ZN11CPopulation30m_bDontCreateRandomGangMembersE");
uint8 g_onlyGang asm("_ZN11CPopulation30m_bOnlyCreateRandomGangMembersE");
uint8 g_bDisableRandomTrains asm("_ZN6CTrain20bDisableRandomTrainsE");

// ---- recording state ----
static std::vector<uint8> g_out;
static std::vector<uint8> g_in;
static std::size_t g_inPos = 0;
static std::vector<void*> g_worldAdd;
static std::vector<void*> g_worldRemove;
static std::vector<void*> g_virtualSave;
static std::vector<void*> g_virtualLoad;
static std::vector<void*> g_deletingDtor;
static bool g_isProjectile = false;
static int g_requestModelCalls = 0;
static int g_requestSpecialCharCalls = 0;
static int g_taskSequencesSave = 0;
static int g_taskSequencesLoad = 0;
static std::vector<void*> g_intelligenceSave;
static std::vector<void*> g_intelligenceLoad;
static std::vector<void*> g_convertDummy;
static void* g_findPlayerVehicle = nullptr;
static int g_addEntityToListCalls = 0;
static int g_driverTaskProcess = 0;
static int g_passengerTaskProcess = 0;

static bool FakeSave(void* self) {
    g_virtualSave.push_back(self);
    return true;
}
static bool FakeLoad(void* self) {
    g_virtualLoad.push_back(self);
    return true;
}
static void FakeDeletingDtor(void* self) { g_deletingDtor.push_back(self); }
static void FakeTaskProcess(void*, void*) { ++g_passengerTaskProcess; }

static void* g_vtable[80];
static void SetVtable(void* object) {
    for (int i = 0; i < 80; ++i)
        g_vtable[i] = reinterpret_cast<void*>(&FakeSave);
    g_vtable[1] = reinterpret_cast<void*>(&FakeDeletingDtor);
    g_vtable[9] = reinterpret_cast<void*>(&FakeTaskProcess);
    g_vtable[25] = reinterpret_cast<void*>(&FakeSave);
    g_vtable[26] = reinterpret_cast<void*>(&FakeLoad);
    g_vtable[65] = reinterpret_cast<void*>(&FakeSave);
    g_vtable[66] = reinterpret_cast<void*>(&FakeLoad);
    *static_cast<void**>(object) = g_vtable;
}

template <typename T>
static T& Field(void* base, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + offset);
}

// ---- weak external function stubs ----
#define WEAK __attribute__((weak))

WEAK void StubSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
WEAK void StubSaveData(void* data, int32 size) {
    const uint8* bytes = static_cast<const uint8*>(data);
    g_out.insert(g_out.end(), bytes, bytes + size);
}
WEAK void StubLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
WEAK void StubLoadData(void* data, int32 size) {
    std::memcpy(data, g_in.data() + g_inPos, static_cast<std::size_t>(size));
    g_inPos += static_cast<std::size_t>(size);
}
WEAK void StubWorldAdd(void* entity) asm("_ZN6CWorld3AddEP7CEntity");
WEAK void StubWorldAdd(void* entity) { g_worldAdd.push_back(entity); }
WEAK void StubWorldRemove(void* entity) asm("_ZN6CWorld6RemoveEP7CEntity");
WEAK void StubWorldRemove(void* entity) { g_worldRemove.push_back(entity); }
WEAK bool StubRemoveProjectile(void*)
    asm("_ZN15CProjectileInfo25RemoveIfThisIsAProjectileEP7CObject");
WEAK bool StubRemoveProjectile(void*) { return g_isProjectile; }

static void* PoolSlot(void* pool, int32 stride, int32 handle) {
    auto* raw = static_cast<CPool<void, void>*>(pool);
    int32 index = handle >> 8;
    raw->m_aFlags[index] = static_cast<uint8>(handle);
    void* slot = static_cast<uint8*>(raw->m_aStorage) + index * stride;
    std::memset(slot, 0, static_cast<std::size_t>(stride));
    SetVtable(slot);
    return slot;
}
WEAK void* StubObjectNew(std::size_t) asm("_ZN7CObjectnwEm");
WEAK void* StubObjectNew(std::size_t) {
    void* object = std::calloc(1, 0x220);
    SetVtable(object);
    return object;
}
WEAK void* StubObjectNewHandle(std::size_t, int32 handle)
    asm("_ZN7CObjectnwEmi");
WEAK void* StubObjectNewHandle(std::size_t, int32 handle) {
    return PoolSlot(CPools::ms_pObjectPool, 0x220, handle);
}
WEAK void StubObjectCtor(void* object, int32 model, bool)
    asm("_ZN7CObjectC1Eib");
WEAK void StubObjectCtor(void* object, int32 model, bool) {
    SetVtable(object);
    Field<int16>(object, 0x32) = static_cast<int16>(model);
    Field<uint8>(object, 0x1A0) = 2;
}
WEAK void StubObjectSaveConstruct(void* structure, void* object)
    asm("_ZN20CObjectSaveStructure9ConstructEP7CObject");
WEAK void StubObjectSaveConstruct(void* structure, void* object) {
    std::memset(structure, 0, 0x34);
    std::memcpy(structure, static_cast<uint8*>(object) + 0x8, 12);
}
WEAK void StubObjectSaveExtract(void* structure, void* object)
    asm("_ZN20CObjectSaveStructure7ExtractEP7CObject");
WEAK void StubObjectSaveExtract(void* structure, void* object) {
    std::memcpy(static_cast<uint8*>(object) + 0x8, structure, 12);
}
WEAK void StubConvertDummy(void* object)
    asm("_ZN11CPopulation20ConvertToDummyObjectEP7CObject");
WEAK void StubConvertDummy(void* object) { g_convertDummy.push_back(object); }
WEAK bool StubIsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
WEAK bool StubIsPlayer(const void* ped) {
    return *reinterpret_cast<const int32*>(static_cast<const uint8*>(ped) +
                                           0x720) == 0;
}
WEAK void* StubPedNewHandle(std::size_t, int32 handle) asm("_ZN4CPednwEmi");
WEAK void* StubPedNewHandle(std::size_t, int32 handle) {
    return PoolSlot(CPools::ms_pPedPool, 0x9C8, handle);
}
WEAK void StubPlayerPedCtor(void* ped, int32, bool) asm("_ZN10CPlayerPedC1Eib");
WEAK void StubPlayerPedCtor(void* ped, int32, bool) {
    SetVtable(ped);
    Field<int32>(ped, 0x720) = 0;
}
WEAK void StubEmergencyPedCtor(void* ped, uint32 type, uint32 model)
    asm("_ZN13CEmergencyPedC1Ejj");
WEAK void StubEmergencyPedCtor(void* ped, uint32 type, uint32 model) {
    SetVtable(ped);
    Field<int32>(ped, 0x720) = static_cast<int32>(type);
    Field<int16>(ped, 0x32) = static_cast<int16>(model);
}
WEAK void StubCopPedCtor(void* ped, int32) asm("_ZN7CCopPedC1E8eCopType");
WEAK void StubCopPedCtor(void* ped, int32) {
    SetVtable(ped);
    Field<int32>(ped, 0x720) = 6;
}
WEAK void StubCivilianPedCtor(void* ped, int32 type, uint32 model)
    asm("_ZN12CCivilianPedC1E8ePedTypej");
WEAK void StubCivilianPedCtor(void* ped, int32 type, uint32 model) {
    SetVtable(ped);
    Field<int32>(ped, 0x720) = type;
    Field<int16>(ped, 0x32) = static_cast<int16>(model);
}
WEAK void StubRequestSpecialChar(int32, const char*, int32)
    asm("_ZN10CStreaming18RequestSpecialCharEiPKci");
WEAK void StubRequestSpecialChar(int32, const char*, int32) {
    ++g_requestSpecialCharCalls;
}
WEAK void StubRequestModel(int32, int32) asm("_ZN10CStreaming12RequestModelEii");
WEAK void StubRequestModel(int32, int32) { ++g_requestModelCalls; }
WEAK void StubLoadAllRequestedModels(bool)
    asm("_ZN10CStreaming22LoadAllRequestedModelsEb");
WEAK void StubLoadAllRequestedModels(bool) {}
WEAK void StubAddToResourceManager(void*, int32, uint32, void*)
    asm("_ZN22CScriptResourceManager20AddToResourceManagerEijP14CRunningScript");
WEAK void StubAddToResourceManager(void*, int32, uint32, void*) {}
WEAK void StubPedGroupsSave() asm("_ZN10CPedGroups4SaveEv");
WEAK void StubPedGroupsSave() {}
WEAK void StubPedGroupsLoad() asm("_ZN10CPedGroups4LoadEv");
WEAK void StubPedGroupsLoad() {}
WEAK void StubDecisionMakerTypesLoad() asm("_ZN19CDecisionMakerTypes4LoadEv");
WEAK void StubDecisionMakerTypesLoad() {}
WEAK void StubPedScriptedTaskRecordSave()
    asm("_ZN22CPedScriptedTaskRecord4SaveEv");
WEAK void StubPedScriptedTaskRecordSave() {}
WEAK void StubPedScriptedTaskRecordLoad()
    asm("_ZN22CPedScriptedTaskRecord4LoadEv");
WEAK void StubPedScriptedTaskRecordLoad() {}
WEAK void StubAudioEngineSave() asm("_ZN12CAudioEngine4SaveEv");
WEAK void StubAudioEngineSave() {}
WEAK void StubAudioEngineLoad() asm("_ZN12CAudioEngine4LoadEv");
WEAK void StubAudioEngineLoad() {}
WEAK void StubSaveAfter() asm("_ZN11CTheScripts9SaveAfterEv");
WEAK void StubSaveAfter() {}
WEAK void StubLoadAfter() asm("_ZN11CTheScripts9LoadAfterEv");
WEAK void StubLoadAfter() {}
WEAK void StubTaskSequencesSave() asm("_ZN14CTaskSequences4SaveEv");
WEAK void StubTaskSequencesSave() { ++g_taskSequencesSave; }
WEAK void StubTaskSequencesLoad() asm("_ZN14CTaskSequences4LoadEv");
WEAK void StubTaskSequencesLoad() { ++g_taskSequencesLoad; }
WEAK void StubPedIntelligenceSave(void* intelligence)
    asm("_ZN16CPedIntelligence4SaveEv");
WEAK void StubPedIntelligenceSave(void* intelligence) {
    g_intelligenceSave.push_back(intelligence);
}
WEAK void StubPedIntelligenceLoad(void* intelligence)
    asm("_ZN16CPedIntelligence4LoadEv");
WEAK void StubPedIntelligenceLoad(void* intelligence) {
    g_intelligenceLoad.push_back(intelligence);
}
WEAK void StubFlushImmediately(void*, bool)
    asm("_ZN16CPedIntelligence16FlushImmediatelyEb");
WEAK void StubFlushImmediately(void*, bool) {}
WEAK void* StubVehicleNewHandle(std::size_t, int32 handle)
    asm("_ZN8CVehiclenwEmi");
WEAK void* StubVehicleNewHandle(std::size_t, int32 handle) {
    return PoolSlot(CPools::ms_pVehiclePool, 0xC68, handle);
}
static void VehicleCtor(void* vehicle, int32 model, uint8 createdBy) {
    SetVtable(vehicle);
    Field<int16>(vehicle, 0x32) = static_cast<int16>(model);
    Field<uint8>(vehicle, 0x610) = createdBy;
    if (model >= 0 && model < 4000 && g_modelInfoPtrs[model])
        Field<int32>(vehicle, 0x738) =
            Field<int32>(g_modelInfoPtrs[model], 0x6C);
}
#define VEHICLE_CTOR(name, symbol)                                     \
    WEAK void name(void* vehicle, int32 model, uint8 createdBy)        \
        asm(symbol);                                                   \
    WEAK void name(void* vehicle, int32 model, uint8 createdBy) {      \
        VehicleCtor(vehicle, model, createdBy);                        \
    }
VEHICLE_CTOR(StubMonsterTruckCtor, "_ZN13CMonsterTruckC1Eih")
VEHICLE_CTOR(StubQuadBikeCtor, "_ZN9CQuadBikeC1Eih")
VEHICLE_CTOR(StubHeliCtor, "_ZN5CHeliC1Eih")
VEHICLE_CTOR(StubPlaneCtor, "_ZN6CPlaneC1Eih")
VEHICLE_CTOR(StubBoatCtor, "_ZN5CBoatC1Eih")
VEHICLE_CTOR(StubTrainCtor, "_ZN6CTrainC1Eih")
VEHICLE_CTOR(StubBikeCtor, "_ZN5CBikeC1Eih")
VEHICLE_CTOR(StubBmxCtor, "_ZN4CBmxC1Eih")
VEHICLE_CTOR(StubTrailerCtor, "_ZN8CTrailerC1Eih")
WEAK void StubAutomobileCtor(void* vehicle, int32 model, uint8 createdBy,
                             uint8)
    asm("_ZN11CAutomobileC1Eihh");
WEAK void StubAutomobileCtor(void* vehicle, int32 model, uint8 createdBy,
                             uint8) {
    VehicleCtor(vehicle, model, createdBy);
}
WEAK void StubUpdateCarCount(void*, uint8)
    asm("_ZN8CCarCtrl14UpdateCarCountEP8CVehicleh");
WEAK void StubUpdateCarCount(void*, uint8) {}
WEAK void StubDriverTaskCtor(void* task, void*, void*)
    asm("_ZN30CTaskSimpleCarSetPedInAsDriverC1EP8CVehicleP28CTaskUtilityLineUpPedWithCar");
WEAK void StubDriverTaskCtor(void* task, void*, void*) {
    std::memset(task, 0, 0x40);
    SetVtable(task);
}
WEAK void StubDriverTaskProcess(void*, void*)
    asm("_ZN30CTaskSimpleCarSetPedInAsDriver10ProcessPedEP4CPed");
WEAK void StubDriverTaskProcess(void*, void*) { ++g_driverTaskProcess; }
WEAK void StubDriverTaskDtor(void*)
    asm("_ZN30CTaskSimpleCarSetPedInAsDriverD1Ev");
WEAK void StubDriverTaskDtor(void*) {}
WEAK void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
WEAK void* StubTaskNew(std::size_t size) {
    void* task = std::calloc(1, size);
    SetVtable(task);
    return task;
}
WEAK int32 StubComputeDoor(const void*, int32 seat)
    asm("_ZN13CCarEnterExit35ComputeTargetDoorToEnterAsPassengerERK8CVehiclei");
WEAK int32 StubComputeDoor(const void*, int32 seat) { return seat + 10; }
WEAK void StubPassengerTaskCtor(void* task, void*, int32, void*)
    asm("_ZN33CTaskSimpleCarSetPedInAsPassengerC1EP8CVehicleiP28CTaskUtilityLineUpPedWithCar");
WEAK void StubPassengerTaskCtor(void* task, void*, int32, void*) {
    SetVtable(task);
}
WEAK void StubAddEntityToList(void*, int32, uint8)
    asm("_ZN15CMissionCleanup15AddEntityToListEih");
WEAK void StubAddEntityToList(void*, int32, uint8) {
    ++g_addEntityToListCalls;
}
WEAK void* StubFindPlayerVehicle(int32, bool) asm("_Z17FindPlayerVehicleib");
WEAK void* StubFindPlayerVehicle(int32, bool) { return g_findPlayerVehicle; }

// ---- test helpers ----
static void ResetState() {
    g_out.clear();
    g_in.clear();
    g_inPos = 0;
    g_worldAdd.clear();
    g_worldRemove.clear();
    g_virtualSave.clear();
    g_virtualLoad.clear();
    g_deletingDtor.clear();
    g_intelligenceSave.clear();
    g_intelligenceLoad.clear();
    g_convertDummy.clear();
    g_isProjectile = false;
    g_requestModelCalls = 0;
    g_requestSpecialCharCalls = 0;
    g_IsMissionSave = 0;
    g_UseDataFence = 0;
    g_currentSaveFenceCount = 0;
    g_DataFence = 0;
    g_ms_bFailed = 0;
    g_loadingPed = nullptr;
    g_findPlayerVehicle = nullptr;
    std::memset(g_Players, 0, sizeof(g_Players));
    std::memset(g_TheCamera, 0, sizeof(g_TheCamera));
    auto resetPool = [](void* pool, int32 stride) {
        auto* raw = static_cast<CPool<void, void>*>(pool);
        std::memset(raw->m_aFlags, 0x80,
                    static_cast<std::size_t>(raw->m_nSize));
        std::memset(raw->m_aStorage, 0,
                    static_cast<std::size_t>(raw->m_nSize) * stride);
    };
    resetPool(CPools::ms_pPedPool, 0x9C8);
    resetPool(CPools::ms_pVehiclePool, 0xC68);
    resetPool(CPools::ms_pObjectPool, 0x220);
}

static void* Slot(void* pool, int32 stride, int32 index, uint8 flag) {
    auto* raw = static_cast<CPool<void, void>*>(pool);
    raw->m_aFlags[index] = flag;
    void* slot = static_cast<uint8*>(raw->m_aStorage) + index * stride;
    std::memset(slot, 0, static_cast<std::size_t>(stride));
    SetVtable(slot);
    return slot;
}

static int32 OutInt(std::size_t offset) {
    int32 value;
    std::memcpy(&value, g_out.data() + offset, 4);
    return value;
}
static void PushInt(int32 value) {
    const uint8* bytes = reinterpret_cast<const uint8*>(&value);
    g_in.insert(g_in.end(), bytes, bytes + 4);
}
static void PushFloat(float value) {
    const uint8* bytes = reinterpret_cast<const uint8*>(&value);
    g_in.insert(g_in.end(), bytes, bytes + 4);
}

static uint8 g_modelInfo[4000][0x80];
static void SetModelInfo(int32 model, int32 vehicleType, const char* name) {
    std::memset(g_modelInfo[model], 0, 0x80);
    Field<int32>(g_modelInfo[model], 0x6C) = vehicleType;
    if (name)
        std::strncpy(reinterpret_cast<char*>(g_modelInfo[model]) + 0xC, name,
                     0x20);
    g_modelInfoPtrs[model] = g_modelInfo[model];
}

int main() {
    CPools::Initialise();
    CHECK(CPools::ms_pPtrNodeSingleLinkPool != nullptr);
    CHECK(CPools::ms_pPedPool->m_nSize == 140);
    CHECK(CPools::ms_pVehiclePool->m_nSize == 110);
    CHECK(CPools::ms_pObjectPool->m_nSize == 350);
    CHECK(CPools::ms_pBuildingPool->m_nSize == 14000);
    CHECK(CPools::ms_pPedAttractorPool->m_nSize == 64);
    CHECK(CPools::ms_pPedPool->m_nFreeIndex == 0);
    CHECK(CPools::ms_pPedPool->m_bOwnsArrays);
    CHECK(CPools::ms_pPedPool->m_aFlags[0] == 0x80);
    CHECK(CPools::ms_pPedPool->m_aFlags[139] == 0x80);
    CPools::CheckPoolsEmpty();
    CHECK(CPools::CheckBuildingAtomics() == -1);

    // Ref encode/decode, generation mismatch, negative ref.
    ResetState();
    void* ped3 = Slot(CPools::ms_pPedPool, 0x9C8, 3, 0x05);
    int32 pedRef = CPools::GetPedRef(static_cast<CPed*>(ped3));
    CHECK(pedRef == ((3 << 8) | 0x05));
    CHECK(CPools::GetPed(pedRef) == ped3);
    CHECK(CPools::GetPed(pedRef ^ 1) == nullptr);
    CHECK(CPools::GetPed(-1) == nullptr);
    void* veh2 = Slot(CPools::ms_pVehiclePool, 0xC68, 2, 0x07);
    CHECK(CPools::GetVehicle(CPools::GetVehicleRef(
              static_cast<CVehicle*>(veh2))) == veh2);
    void* obj4 = Slot(CPools::ms_pObjectPool, 0x220, 4, 0x09);
    CHECK(CPools::GetObject(CPools::GetObjectRef(
              static_cast<CObject*>(obj4))) == obj4);

    // MakeSureSlotInObjectPoolIsEmpty: free slot, created-by-3,
    // projectile, and the clone path.
    ResetState();
    CPools::MakeSureSlotInObjectPoolIsEmpty(0);
    CHECK(g_worldRemove.empty());
    void* obj3 = Slot(CPools::ms_pObjectPool, 0x220, 1, 0x01);
    Field<uint8>(obj3, 0x1A0) = 3;
    CPools::MakeSureSlotInObjectPoolIsEmpty(1);
    CHECK(g_worldRemove.size() == 1 && g_worldRemove[0] == obj3);
    CHECK(g_deletingDtor.size() == 1 && g_deletingDtor[0] == obj3);
    void* objClone = Slot(CPools::ms_pObjectPool, 0x220, 2, 0x02);
    Field<uint8>(objClone, 0x1A0) = 2;
    Field<int16>(objClone, 0x32) = 123;
    Field<void*>(objClone, 0x20) = objClone;
    g_isProjectile = true;
    CPools::MakeSureSlotInObjectPoolIsEmpty(2);
    CHECK(g_worldAdd.empty());
    g_isProjectile = false;
    CPools::MakeSureSlotInObjectPoolIsEmpty(2);
    CHECK(g_worldAdd.size() == 1);
    void* clone = g_worldAdd[0];
    CHECK(clone != objClone);
    CHECK(Field<int16>(clone, 0x32) == 123);
    CHECK(Field<void*>(objClone, 0x20) == nullptr);
    CHECK(Field<void*>(clone, 0x38) == nullptr);
    CHECK(g_deletingDtor.back() == objClone);

    // SavePedPool: only the player without a mission save;
    // special-character name is written.
    ResetState();
    SetModelInfo(290, 0, "SPECIAL");
    void* player = Slot(CPools::ms_pPedPool, 0x9C8, 0, 0x01);
    Field<int32>(player, 0x720) = 0;
    Field<int16>(player, 0x32) = 290;
    void* civilian = Slot(CPools::ms_pPedPool, 0x9C8, 1, 0x02);
    Field<int32>(civilian, 0x720) = 4;
    Field<int16>(civilian, 0x32) = 100;
    CHECK(CPools::SavePedPool());
    CHECK(OutInt(0) == 1);
    CHECK(OutInt(4) == CPools::GetPedRef(static_cast<CPed*>(player)));
    CHECK(OutInt(8) == 290);
    CHECK(OutInt(12) == 0);
    CHECK(std::memcmp(g_out.data() + 16, "SPECIAL\0\0", 9) == 0);
    CHECK(g_virtualSave.size() == 1 && g_virtualSave[0] == player);
    g_IsMissionSave = 1;
    g_out.clear();
    g_virtualSave.clear();
    CHECK(CPools::SavePedPool());
    CHECK(OutInt(0) == 2);
    CHECK(g_virtualSave.size() == 2);

    // LoadPedPool: player + cop.
    ResetState();
    PushInt(2);
    PushInt((5 << 8) | 1); PushInt(0); PushInt(0);
    PushInt((6 << 8) | 2); PushInt(280); PushInt(6);
    CHECK(CPools::LoadPedPool());
    void* loadedPlayer = Field<void*>(g_Players, 0);
    CHECK(loadedPlayer != nullptr);
    CHECK(Field<uint8>(loadedPlayer, 0x8DE) == 100);
    CHECK(g_worldAdd.size() == 2);
    CHECK(g_virtualLoad.size() == 2);
    CHECK(g_requestModelCalls == 1); // cop model only

    // SavePedTasks with fence + LoadPedTasks.
    ResetState();
    void* missionPed = Slot(CPools::ms_pPedPool, 0x9C8, 0, 0x03);
    Field<int32>(missionPed, 0x720) = 0;
    Field<uint8>(missionPed, 0x548) = 2;
    static uint8 intelligence[0x100];
    Field<void*>(missionPed, 0x538) = intelligence;
    g_UseDataFence = 1;
    g_currentSaveFenceCount = 10;
    g_DataFence = 5;
    CHECK(CPools::SavePedTasks());
    uint16 fenceValue;
    std::memcpy(&fenceValue, g_out.data(), 2);
    CHECK(fenceValue == 15);
    CHECK(g_currentSaveFenceCount == 11);
    CHECK(g_UseDataFence == 1);
    CHECK(OutInt(2) == 1);
    CHECK(OutInt(6) == CPools::GetPedRef(static_cast<CPed*>(missionPed)));
    CHECK(g_intelligenceSave.size() == 1);
    g_in = g_out;
    g_inPos = 0;
    g_intelligenceLoad.clear();
    CHECK(CPools::LoadPedTasks());
    CHECK(g_intelligenceLoad.size() == 1);
    CHECK(g_loadingPed == nullptr);

    // SaveVehiclePool predicate + tail.
    ResetState();
    void* civDriver = Slot(CPools::ms_pPedPool, 0x9C8, 0, 0x01);
    Field<int32>(civDriver, 0x720) = 4;
    void* playerDriver = Slot(CPools::ms_pPedPool, 0x9C8, 1, 0x02);
    Field<int32>(playerDriver, 0x720) = 0;
    void* vehA = Slot(CPools::ms_pVehiclePool, 0xC68, 0, 0x01);
    Field<uint8>(vehA, 0x610) = 2;
    Field<int16>(vehA, 0x32) = 400;
    void* vehB = Slot(CPools::ms_pVehiclePool, 0xC68, 1, 0x02);
    Field<uint8>(vehB, 0x610) = 1;
    Field<void*>(vehB, 0x5A0) = civDriver;
    void* vehC = Slot(CPools::ms_pVehiclePool, 0xC68, 2, 0x03);
    Field<uint8>(vehC, 0x610) = 1;
    Field<void*>(vehC, 0x5A0) = playerDriver;
    Field<int16>(vehC, 0x32) = 401;
    void* vehD = Slot(CPools::ms_pVehiclePool, 0xC68, 3, 0x04);
    Field<uint8>(vehD, 0x610) = 2;
    Field<void*>(vehD, 0x5A8) = civDriver;
    CHECK(CPools::SaveVehiclePool());
    CHECK(OutInt(0) == 2);
    CHECK(OutInt(4) == CPools::GetVehicleRef(static_cast<CVehicle*>(vehA)));
    CHECK(OutInt(8) == 400);
    // 9 occupant refs for vehA, then vehC ref/model.
    CHECK(OutInt(12) == -1);
    std::size_t vehCOffset = 4 + 4 + 4 + 9 * 4;
    CHECK(OutInt(vehCOffset) ==
          CPools::GetVehicleRef(static_cast<CVehicle*>(vehC)));
    CHECK(OutInt(vehCOffset + 4) == 401);
    CHECK(OutInt(vehCOffset + 8) ==
          CPools::GetPedRef(static_cast<CPed*>(playerDriver)));
    // Tail: remote -1, towed -1 (no camera target written).
    CHECK(OutInt(g_out.size() - 8) == -1);
    CHECK(OutInt(g_out.size() - 4) == -1);
    CHECK(g_virtualSave.size() == 2);

    // LoadVehiclePool: one automobile, no occupants.
    ResetState();
    SetModelInfo(400, 0, nullptr);
    void* playerPed = Slot(CPools::ms_pPedPool, 0x9C8, 0, 0x01);
    Field<int32>(playerPed, 0x720) = 0;
    Field<void*>(g_Players, 0) = playerPed;
    g_NumRandomCars = 5;
    PushInt(1);
    PushInt((2 << 8) | 1); PushInt(400);
    for (int i = 0; i < 9; ++i)
        PushInt(-1);
    PushInt(-1); // remote
    PushInt(0);  // camera target type
    PushInt(-1); // towed
    CHECK(CPools::LoadVehiclePool());
    CHECK(g_worldAdd.size() == 1);
    CHECK(Field<uint8>(g_worldAdd[0], 0x610) == 1);
    CHECK(g_NumRandomCars == 4);
    CHECK(Field<void*>(g_TheCamera, 0x370) == playerPed);

    // SaveObjectPool empty fails; with a mission object works.
    ResetState();
    CHECK(!CPools::SaveObjectPool());
    CHECK(g_ms_bFailed == 1);
    CHECK(OutInt(0) == 0);
    ResetState();
    void* missionObj = Slot(CPools::ms_pObjectPool, 0x220, 0, 0x01);
    Field<uint8>(missionObj, 0x1A0) = 2;
    Field<int16>(missionObj, 0x32) = 100;
    Field<float>(missionObj, 0x8) = 1.0f;
    CHECK(CPools::SaveObjectPool());
    CHECK(OutInt(0) == 1);
    CHECK(OutInt(8) == 100);
    CHECK(OutInt(12) == 0x34);

    // LoadObjectPool dedupe: same position twice removes first.
    ResetState();
    PushInt(2);
    for (int i = 0; i < 2; ++i) {
        PushInt(((10 + i) << 8) | 1);
        PushInt(100);
        PushInt(0x34);
        PushFloat(1.0f); PushFloat(2.0f); PushFloat(3.0f);
        for (int j = 0; j < 0x34 - 12; ++j)
            g_in.push_back(0);
    }
    CHECK(CPools::LoadObjectPool());
    CHECK(g_worldAdd.size() == 2);
    CHECK(g_worldRemove.size() == 1 && g_worldRemove[0] == g_worldAdd[0]);
    ResetState();
    PushInt(0);
    CHECK(!CPools::LoadObjectPool());
    CHECK(g_ms_bFailed == 1);

    // Top-level Save/Load round trip without a mission save.
    ResetState();
    SetModelInfo(400, 0, nullptr);
    void* rtPlayer = Slot(CPools::ms_pPedPool, 0x9C8, 0, 0x01);
    Field<int32>(rtPlayer, 0x720) = 0;
    Field<void*>(g_Players, 0) = rtPlayer;
    void* rtVehicle = Slot(CPools::ms_pVehiclePool, 0xC68, 0, 0x01);
    Field<uint8>(rtVehicle, 0x610) = 2;
    Field<int16>(rtVehicle, 0x32) = 400;
    void* rtObject = Slot(CPools::ms_pObjectPool, 0x220, 0, 0x01);
    Field<uint8>(rtObject, 0x1A0) = 2;
    Field<int16>(rtObject, 0x32) = 100;
    Field<float>(rtObject, 0x8) = 7.0f;
    // Camera target must be set: Save skips the type/ref when it
    // is null but Load always reads them (quirk TERAMATI).
    Field<uint8>(rtVehicle, 0x5A) = 2;
    Field<void*>(g_TheCamera, 0x938) = rtVehicle;
    CHECK(CPools::Save());
    std::vector<uint8> saved = g_out;
    ResetState();
    g_in = saved;
    CHECK(CPools::Load());
    CHECK(g_inPos == g_in.size());
    CHECK(Field<void*>(g_Players, 0) != nullptr);

    // ShutDown frees pools but does not null the statics.
    CPools::ShutDown();
    CHECK(CPools::ms_pPedPool != nullptr);

    if (failures == 0)
        std::printf("test_pools: all checks passed\n");
    return failures ? 1 : 0;
}
