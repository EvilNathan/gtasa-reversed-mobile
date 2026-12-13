#include "Pools.h"

#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <new>

// CPools — reimplemented from the arm64 disassembly of the locked
// target build (SHA-256 12527bfd...c6af11): Core/Pools.cpp part at
// 0x4F1364..0x4F2594, SaveLoad/savegame_overlay.cpp part at
// 0x579548..0x57C0EC. Status: reversed, NOT yet verified on
// device. Claims are TERAMATI unless marked INFERENSI / BELUM
// TERBUKTI. Quirks are kept as-is and noted.
//
// Element fields are reached by raw offset (names from the
// already-reversed headers for those classes); external methods
// and globals carry their original mangled names via asm labels,
// so this TU stays standalone until integration dedupes it.

extern uint8 ext_IsMissionSave asm("IsMissionSave");               // 0xC885F5
extern uint8 ext_UseDataFence asm("UseDataFence");                 // 0xC88608
extern int32 ext_currentSaveFenceCount asm("currentSaveFenceCount"); // 0xC88610
extern uint16 ext_DataFence asm("DataFence");                      // 0x88BDBE
extern uint8 ext_DoingCheckpointLoad asm("DoingCheckpointLoad");    // 0xC885D8
extern void* ext_loadingPed asm("loadingPed");                     // 0xC885F8
extern void* ext_missionScript asm("missionScript");               // 0xC88618
extern uint8 ext_TheCamera[] asm("TheCamera");                     // 0xBBA8D0
extern uint8 ext_Players[] asm("_ZN6CWorld7PlayersE");             // 0xBDC738
extern uint8 ext_ms_bFailed asm("_ZN19CGenericGameStorage10ms_bFailedE");
extern void** ext_ms_modelInfoPtrs asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
extern uint8 ext_ScriptResourceManager[]
    asm("_ZN11CTheScripts21ScriptResourceManagerE");
extern uint8 ext_MissionCleanUp asm("_ZN11CTheScripts14MissionCleanUpE");
extern uint8 ext_m_bIsActive asm("_ZN19CDecisionMakerTypes11m_bIsActiveE");
extern uint8 ext_ScriptReferenceIndex[]
    asm("_ZN19CDecisionMakerTypes20ScriptReferenceIndexE");
extern uint8 ext_m_types[] asm("_ZN19CDecisionMakerTypes7m_typesE");
extern void* ext_m_pPedDecisionTypes
    asm("_ZN19CDecisionMakerTypes19m_pPedDecisionTypesE");
extern uint8 ext_OnscnTimer[] asm("_ZN12CUserDisplay10OnscnTimerE");
extern float ext_CarDensityMultiplier
    asm("_ZN8CCarCtrl20CarDensityMultiplierE");
extern uint8 ext_bAllowEmergencyServicesToBeCreated
    asm("_ZN8CCarCtrl34bAllowEmergencyServicesToBeCreatedE");
extern int32 ext_NumRandomCars asm("_ZN8CCarCtrl13NumRandomCarsE");
extern float ext_PedDensityMultiplier
    asm("_ZN11CPopulation20PedDensityMultiplierE");
extern uint8 ext_m_bDontCreateRandomGangMembers
    asm("_ZN11CPopulation30m_bDontCreateRandomGangMembersE");
extern uint8 ext_m_bOnlyCreateRandomGangMembers
    asm("_ZN11CPopulation30m_bOnlyCreateRandomGangMembersE");
extern uint8 ext_bDisableRandomTrains
    asm("_ZN6CTrain20bDisableRandomTrainsE");

extern void ext_SaveDataToWorkBuffer(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi"); // 0x575490
extern void ext_LoadDataFromWorkBuffer(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi"); // 0x575588
extern void ext_CWorld_Add(void* entity) asm("_ZN6CWorld3AddEP7CEntity");
extern void ext_CWorld_Remove(void* entity)
    asm("_ZN6CWorld6RemoveEP7CEntity");
extern bool ext_RemoveIfThisIsAProjectile(void* object)
    asm("_ZN15CProjectileInfo25RemoveIfThisIsAProjectileEP7CObject");
extern void* ext_CObject_operator_new(std::size_t size)
    asm("_ZN7CObjectnwEm");
extern void* ext_CObject_operator_new_handle(std::size_t size, int32 handle)
    asm("_ZN7CObjectnwEmi");
extern void ext_CObject_ctor(void* object, int32 modelIndex, bool createRw)
    asm("_ZN7CObjectC1Eib");
extern void ext_CObjectSaveStructure_Construct(void* structure, void* object)
    asm("_ZN20CObjectSaveStructure9ConstructEP7CObject"); // 0x576540
extern void ext_CObjectSaveStructure_Extract(void* structure, void* object)
    asm("_ZN20CObjectSaveStructure7ExtractEP7CObject"); // 0x57663C
extern void ext_ConvertToDummyObject(void* object)
    asm("_ZN11CPopulation20ConvertToDummyObjectEP7CObject");
extern bool ext_CPed_IsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
extern void* ext_CPed_operator_new_handle(std::size_t size, int32 handle)
    asm("_ZN4CPednwEmi");
extern void ext_CPlayerPed_ctor(void* ped, int32 modelIndex, bool createRw)
    asm("_ZN10CPlayerPedC1Eib");
extern void ext_CEmergencyPed_ctor(void* ped, uint32 pedType, uint32 model)
    asm("_ZN13CEmergencyPedC1Ejj");
extern void ext_CCopPed_ctor(void* ped, int32 copType)
    asm("_ZN7CCopPedC1E8eCopType");
extern void ext_CCivilianPed_ctor(void* ped, int32 pedType, uint32 model)
    asm("_ZN12CCivilianPedC1E8ePedTypej");
extern void ext_RequestSpecialChar(int32 slot, const char* name, int32 flags)
    asm("_ZN10CStreaming18RequestSpecialCharEiPKci");
extern void ext_RequestModel(int32 model, int32 flags)
    asm("_ZN10CStreaming12RequestModelEii");
extern void ext_LoadAllRequestedModels(bool onlyPriority)
    asm("_ZN10CStreaming22LoadAllRequestedModelsEb");
extern void ext_AddToResourceManager(void* manager, int32 model,
                                     uint32 type, void* script)
    asm("_ZN22CScriptResourceManager20AddToResourceManagerEijP14CRunningScript");
extern void ext_CPedGroups_Save() asm("_ZN10CPedGroups4SaveEv");
extern void ext_CPedGroups_Load() asm("_ZN10CPedGroups4LoadEv");
extern void ext_CDecisionMakerTypes_Load()
    asm("_ZN19CDecisionMakerTypes4LoadEv");
extern void ext_CPedScriptedTaskRecord_Save()
    asm("_ZN22CPedScriptedTaskRecord4SaveEv");
extern void ext_CPedScriptedTaskRecord_Load()
    asm("_ZN22CPedScriptedTaskRecord4LoadEv");
extern void ext_CAudioEngine_Save() asm("_ZN12CAudioEngine4SaveEv");
extern void ext_CAudioEngine_Load() asm("_ZN12CAudioEngine4LoadEv");
extern void ext_CTheScripts_SaveAfter() asm("_ZN11CTheScripts9SaveAfterEv");
extern void ext_CTheScripts_LoadAfter() asm("_ZN11CTheScripts9LoadAfterEv");
extern void ext_CTaskSequences_Save() asm("_ZN14CTaskSequences4SaveEv");
extern void ext_CTaskSequences_Load() asm("_ZN14CTaskSequences4LoadEv");
extern void ext_CPedIntelligence_Save(void* intelligence)
    asm("_ZN16CPedIntelligence4SaveEv"); // 0x577574
extern void ext_CPedIntelligence_Load(void* intelligence)
    asm("_ZN16CPedIntelligence4LoadEv"); // 0x5778B0
extern void ext_CPedIntelligence_FlushImmediately(void* intelligence,
                                                  bool flush)
    asm("_ZN16CPedIntelligence16FlushImmediatelyEb");
extern void* ext_CVehicle_operator_new_handle(std::size_t size, int32 handle)
    asm("_ZN8CVehiclenwEmi");
extern void ext_CMonsterTruck_ctor(void* vehicle, int32 model, uint8 createdBy)
    asm("_ZN13CMonsterTruckC1Eih");
extern void ext_CQuadBike_ctor(void* vehicle, int32 model, uint8 createdBy)
    asm("_ZN9CQuadBikeC1Eih");
extern void ext_CHeli_ctor(void* vehicle, int32 model, uint8 createdBy)
    asm("_ZN5CHeliC1Eih");
extern void ext_CPlane_ctor(void* vehicle, int32 model, uint8 createdBy)
    asm("_ZN6CPlaneC1Eih");
extern void ext_CBoat_ctor(void* vehicle, int32 model, uint8 createdBy)
    asm("_ZN5CBoatC1Eih");
extern void ext_CTrain_ctor(void* vehicle, int32 model, uint8 createdBy)
    asm("_ZN6CTrainC1Eih");
extern void ext_CAutomobile_ctor(void* vehicle, int32 model, uint8 createdBy,
                                 uint8 setupSuspension)
    asm("_ZN11CAutomobileC1Eihh");
extern void ext_CBike_ctor(void* vehicle, int32 model, uint8 createdBy)
    asm("_ZN5CBikeC1Eih");
extern void ext_CBmx_ctor(void* vehicle, int32 model, uint8 createdBy)
    asm("_ZN4CBmxC1Eih");
extern void ext_CTrailer_ctor(void* vehicle, int32 model, uint8 createdBy)
    asm("_ZN8CTrailerC1Eih");
extern void ext_UpdateCarCount(void* vehicle, uint8 createdBy)
    asm("_ZN8CCarCtrl14UpdateCarCountEP8CVehicleh");
extern void ext_CTaskSimpleCarSetPedInAsDriver_ctor(void* task, void* vehicle,
                                                    void* lineUpTask)
    asm("_ZN30CTaskSimpleCarSetPedInAsDriverC1EP8CVehicleP28CTaskUtilityLineUpPedWithCar");
extern void ext_CTaskSimpleCarSetPedInAsDriver_ProcessPed(void* task, void* ped)
    asm("_ZN30CTaskSimpleCarSetPedInAsDriver10ProcessPedEP4CPed");
extern void ext_CTaskSimpleCarSetPedInAsDriver_dtor(void* task)
    asm("_ZN30CTaskSimpleCarSetPedInAsDriverD1Ev");
extern void* ext_CTask_operator_new(std::size_t size) asm("_ZN5CTasknwEm");
extern int32 ext_ComputeTargetDoorToEnterAsPassenger(const void* vehicle,
                                                     int32 seat)
    asm("_ZN13CCarEnterExit35ComputeTargetDoorToEnterAsPassengerERK8CVehiclei");
extern void ext_CTaskSimpleCarSetPedInAsPassenger_ctor(void* task,
                                                       void* vehicle,
                                                       int32 door,
                                                       void* lineUpTask)
    asm("_ZN33CTaskSimpleCarSetPedInAsPassengerC1EP8CVehicleiP28CTaskUtilityLineUpPedWithCar");
extern void ext_AddEntityToList(void* cleanup, int32 ref, uint8 type)
    asm("_ZN15CMissionCleanup15AddEntityToListEih");
extern void* ext_FindPlayerVehicle(int32 player, bool remote)
    asm("_Z17FindPlayerVehicleib");

CPtrNodeSingleLinkPool* CPools::ms_pPtrNodeSingleLinkPool;
CPtrNodeDoubleLinkPool* CPools::ms_pPtrNodeDoubleLinkPool;
CEntryInfoNodePool* CPools::ms_pEntryInfoNodePool;
CPedPool* CPools::ms_pPedPool;
CVehiclePool* CPools::ms_pVehiclePool;
CBuildingPool* CPools::ms_pBuildingPool;
CObjectPool* CPools::ms_pObjectPool;
CDummyPool* CPools::ms_pDummyPool;
CColModelPool* CPools::ms_pColModelPool;
CTaskPool* CPools::ms_pTaskPool;
CEventPool* CPools::ms_pEventPool;
CPointRoutePool* CPools::ms_pPointRoutePool;
CPatrolRoutePool* CPools::ms_pPatrolRoutePool;
CNodeRoutePool* CPools::ms_pNodeRoutePool;
CTaskAllocatorPool* CPools::ms_pTaskAllocatorPool;
CPedIntelligencePool* CPools::ms_pPedIntelligencePool;
CPedAttractorPool* CPools::ms_pPedAttractorPool;

namespace {

using PoolRaw = CPool<void, void>;

// Storage strides = sizeof(U) for each pool (TERAMATI from the
// Initialise allocation sizes and the Get*Ref/Get* arithmetic).
constexpr int32 kPedStride = 0x9C8;     // sizeof(CCopPed)
constexpr int32 kVehicleStride = 0xC68; // sizeof(CPlane)
constexpr int32 kObjectStride = 0x220;  // sizeof(CCutsceneObject)

// File-local in the original savegame_overlay.cpp (dupPos @
// 0xC88630, 23 positions). Who fills it is BELUM TERBUKTI from
// this batch; no writer was found in the 21 functions.
float dupPos[23][3];

template <typename T>
T& Field(void* base, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + offset);
}
template <typename T>
const T& Field(const void* base, int32 offset) {
    return *reinterpret_cast<const T*>(static_cast<const uint8*>(base) +
                                       offset);
}

// Virtual call by vtable slot (slots TERAMATI at each call site).
template <typename Fn>
Fn VSlot(void* object, int32 slot) {
    return reinterpret_cast<Fn*>(Field<void*>(object, 0))[slot];
}

// Most saves copy through malloc/free first (TERAMATI); the few
// direct writes call ext_SaveDataToWorkBuffer themselves.
void SaveBlock(const void* data, int32 size) {
    void* copy = std::malloc(static_cast<std::size_t>(size));
    std::memcpy(copy, data, static_cast<std::size_t>(size));
    ext_SaveDataToWorkBuffer(copy, size);
    std::free(copy);
}

template <typename T>
void SaveValue(T value) {
    SaveBlock(&value, static_cast<int32>(sizeof(T)));
}

template <typename T>
T LoadValue() {
    T value;
    ext_LoadDataFromWorkBuffer(&value, static_cast<int32>(sizeof(T)));
    return value;
}

// Data fence (inlined AddDataFence/ReadDataFence, TERAMATI):
// writes (uint16)(currentSaveFenceCount + DataFence), increments
// the counter, and suppresses fence handling inside the write.
void SaveFence() {
    uint8 useFence = ext_UseDataFence;
    if (!useFence)
        return;
    uint16 value = static_cast<uint16>(ext_currentSaveFenceCount +
                                       ext_DataFence);
    ext_currentSaveFenceCount += 1;
    ext_UseDataFence = 0;
    SaveBlock(&value, 2);
    ext_UseDataFence = useFence;
}

void LoadFence() {
    uint8 useFence = ext_UseDataFence;
    if (!useFence)
        return;
    uint16 value;
    ext_UseDataFence = 0;
    ext_LoadDataFromWorkBuffer(&value, 2);
    ext_UseDataFence = useFence;
}

// Occupied-slot walk shared by the save functions. The original
// reloads storage/flags/size from the pool each iteration and
// only skips a null slot pointer (storage null + slot 0); both
// are kept. A negative pool size walks ~2^32 slots in the
// original (zero-extended count); here it walks none — deviation
// in a state Initialise never produces, noted as BELUM TERBUKTI
// whether any caller relies on it.
template <typename Fn>
void ForEachOccupied(PoolRaw* pool, int32 stride, Fn&& fn) {
    for (int32 i = 0; i < pool->m_nSize; ++i) {
        if (static_cast<int8>(pool->m_aFlags[i]) < 0)
            continue;
        void* slot = static_cast<uint8*>(pool->m_aStorage) +
                     static_cast<std::ptrdiff_t>(i) * stride;
        if (!slot)
            continue;
        fn(slot);
    }
}

int32 GetRef(PoolRaw* pool, int32 stride, const void* object) {
    int32 index = static_cast<int32>(
        (static_cast<const uint8*>(object) -
         static_cast<const uint8*>(pool->m_aStorage)) /
        stride);
    return (index << 8) | pool->m_aFlags[index];
}

void* GetByRef(PoolRaw* pool, int32 stride, int32 ref) {
    if (ref < 0)
        return nullptr;
    int32 index = ref >> 8;
    if (pool->m_aFlags[index] != static_cast<uint8>(ref))
        return nullptr;
    return static_cast<uint8*>(pool->m_aStorage) +
           static_cast<std::ptrdiff_t>(index) * stride;
}

struct PoolSpec {
    void** slot;
    int32 count;
    int32 elemSize;
};

// Declaration/allocation order and sizes (TERAMATI, Initialise):
// count x storage stride per pool.
int32 PoolSpecs(PoolSpec* specs) {
    specs[0] = {reinterpret_cast<void**>(&CPools::ms_pPtrNodeSingleLinkPool),
                75000, 0x10};
    specs[1] = {reinterpret_cast<void**>(&CPools::ms_pPtrNodeDoubleLinkPool),
                6000, 0x18};
    specs[2] = {reinterpret_cast<void**>(&CPools::ms_pEntryInfoNodePool),
                500, 0x28};
    specs[3] = {reinterpret_cast<void**>(&CPools::ms_pPedPool), 140,
                kPedStride};
    specs[4] = {reinterpret_cast<void**>(&CPools::ms_pVehiclePool), 110,
                kVehicleStride};
    specs[5] = {reinterpret_cast<void**>(&CPools::ms_pBuildingPool), 14000,
                0x60};
    specs[6] = {reinterpret_cast<void**>(&CPools::ms_pObjectPool), 350,
                kObjectStride};
    specs[7] = {reinterpret_cast<void**>(&CPools::ms_pDummyPool), 3500, 0x60};
    specs[8] = {reinterpret_cast<void**>(&CPools::ms_pColModelPool), 10150,
                0x38};
    specs[9] = {reinterpret_cast<void**>(&CPools::ms_pTaskPool), 500, 0xA8};
    specs[10] = {reinterpret_cast<void**>(&CPools::ms_pEventPool), 200, 0x58};
    specs[11] = {reinterpret_cast<void**>(&CPools::ms_pPointRoutePool), 64,
                 0x64};
    specs[12] = {reinterpret_cast<void**>(&CPools::ms_pPatrolRoutePool), 32,
                 0x1A4};
    specs[13] = {reinterpret_cast<void**>(&CPools::ms_pNodeRoutePool), 64,
                 0x24};
    specs[14] = {reinterpret_cast<void**>(&CPools::ms_pTaskAllocatorPool), 16,
                 0x30};
    specs[15] = {reinterpret_cast<void**>(&CPools::ms_pPedIntelligencePool),
                 140, 0x440};
    specs[16] = {reinterpret_cast<void**>(&CPools::ms_pPedAttractorPool), 64,
                 0xEC};
    return 17;
}

} // namespace

void CPools::Initialise() { // 0x4F1364
    PoolSpec specs[17];
    int32 count = PoolSpecs(specs);
    for (int32 i = 0; i < count; ++i) {
        // CPool ctor inlined: raw allocation, storage/flags arrays,
        // every flag byte 0x80 (free, generation 0), owns arrays.
        // m_bDealWithNoMemory (0x19) is never written here and
        // keeps whatever operator new returned (quirk TERAMATI).
        auto* pool = static_cast<PoolRaw*>(::operator new(sizeof(PoolRaw)));
        pool->m_aStorage = ::operator new[](
            static_cast<std::size_t>(specs[i].count) * specs[i].elemSize);
        pool->m_aFlags = static_cast<uint8*>(
            ::operator new[](static_cast<std::size_t>(specs[i].count)));
        pool->m_nSize = specs[i].count;
        pool->m_nFreeIndex = 0;
        pool->m_bOwnsArrays = true;
        for (int32 j = 0; j < specs[i].count; ++j)
            pool->m_aFlags[j] = 0x80;
        *specs[i].slot = pool;
    }
}

void CPools::ShutDown() { // 0x4F1D44
    PoolSpec specs[17];
    int32 count = PoolSpecs(specs);
    for (int32 i = 0; i < count; ++i) {
        auto* pool = static_cast<PoolRaw*>(*specs[i].slot);
        if (!pool)
            continue;
        // CPool dtor inlined. Arrays are only freed (and nulled)
        // when m_nSize >= 1; the static pool pointer itself is
        // never nulled (quirk TERAMATI).
        if (pool->m_nSize >= 1) {
            if (pool->m_bOwnsArrays) {
                if (pool->m_aStorage)
                    ::operator delete[](pool->m_aStorage);
                if (pool->m_aFlags)
                    ::operator delete[](pool->m_aFlags);
            }
            pool->m_aStorage = nullptr;
            pool->m_aFlags = nullptr;
        }
        ::operator delete(pool);
    }
}

void CPools::CheckPoolsEmpty() { // 0x4F233C, empty body
}

int32 CPools::CheckBuildingAtomics() { // 0x4F258C
    return -1;
}

int32 CPools::GetPedRef(CPed* ped) { // 0x4F2340
    return GetRef(reinterpret_cast<PoolRaw*>(ms_pPedPool), kPedStride, ped);
}

CPed* CPools::GetPed(int32 ref) { // 0x4F2378
    return static_cast<CPed*>(
        GetByRef(reinterpret_cast<PoolRaw*>(ms_pPedPool), kPedStride, ref));
}

int32 CPools::GetVehicleRef(CVehicle* vehicle) { // 0x4F23BC
    return GetRef(reinterpret_cast<PoolRaw*>(ms_pVehiclePool), kVehicleStride,
                  vehicle);
}

CVehicle* CPools::GetVehicle(int32 ref) { // 0x4F23F4
    return static_cast<CVehicle*>(GetByRef(
        reinterpret_cast<PoolRaw*>(ms_pVehiclePool), kVehicleStride, ref));
}

int32 CPools::GetObjectRef(CObject* object) { // 0x4F2438
    return GetRef(reinterpret_cast<PoolRaw*>(ms_pObjectPool), kObjectStride,
                  object);
}

CObject* CPools::GetObject(int32 ref) { // 0x4F2468
    return static_cast<CObject*>(GetByRef(
        reinterpret_cast<PoolRaw*>(ms_pObjectPool), kObjectStride, ref));
}

void CPools::MakeSureSlotInObjectPoolIsEmpty(int32 slot) { // 0x4F24AC
    auto* pool = reinterpret_cast<PoolRaw*>(ms_pObjectPool);
    if (static_cast<int8>(pool->m_aFlags[slot]) < 0)
        return;
    void* object = static_cast<uint8*>(pool->m_aStorage) +
                   static_cast<std::ptrdiff_t>(slot) * kObjectStride;
    // ObjectCreatedBy (0x1A0) == 3: just remove and delete.
    if (Field<uint8>(object, 0x1A0) == 3) {
        ext_CWorld_Remove(object);
        if (object)
            VSlot<void (*)(void*)>(object, 1)(object); // deleting dtor
        return;
    }
    if (ext_RemoveIfThisIsAProjectile(object))
        return;
    // Clone into a fresh pool slot, then delete the original.
    // The memcpy copies the full 0x220 stride, past
    // sizeof(CObject) 0x1F8 (quirk TERAMATI).
    void* clone = ext_CObject_operator_new(0x1F8);
    ext_CObject_ctor(clone, Field<int16>(object, 0x32), false);
    ext_CWorld_Remove(object);
    std::memcpy(clone, object, kObjectStride);
    ext_CWorld_Add(clone);
    Field<void*>(object, 0x20) = nullptr; // m_pRwObject
    if (object)
        VSlot<void (*)(void*)>(object, 1)(object);
    Field<void*>(clone, 0x38) = nullptr; // pReferences
}

namespace {

// A ped is saved when it is the player (m_nPedType 0x720 == 0)
// or this is a mission save. The original also tests
// bInVehicle (CPedFlags 0x584 bit 8), but that test is dead:
// both the count and the save loop reduce to this predicate
// (TERAMATI from the branch structure).
bool ShouldSavePed(void* ped) {
    return Field<int32>(ped, 0x720) == 0 || ext_IsMissionSave != 0;
}

} // namespace

bool CPools::SavePedPool() { // 0x57AC84
    auto* pool = reinterpret_cast<PoolRaw*>(ms_pPedPool);
    int32 count = 0;
    ForEachOccupied(pool, kPedStride, [&](void* ped) {
        if (ShouldSavePed(ped))
            ++count;
    });
    SaveValue(count);
    ForEachOccupied(pool, kPedStride, [&](void* ped) {
        if (!ShouldSavePed(ped))
            return;
        SaveValue(GetPedRef(static_cast<CPed*>(ped)));
        int32 modelIndex = Field<int16>(ped, 0x32); // m_nModelIndex
        SaveValue(modelIndex);
        SaveValue(Field<int32>(ped, 0x720)); // m_nPedType
        if (static_cast<uint32>(modelIndex - 290) <= 9) {
            // Special character: save its 9-byte model name
            // (direct write, no malloc copy).
            char name[9];
            void* modelInfo = ext_ms_modelInfoPtrs[modelIndex];
            // strncpy(name, modelInfo + 0xC, 9) in the original.
            const char* src = static_cast<char*>(modelInfo) + 0xC;
            bool ended = false;
            for (int32 i = 0; i < 9; ++i) {
                if (!ended && src[i])
                    name[i] = src[i];
                else {
                    ended = true;
                    name[i] = '\0';
                }
            }
            ext_SaveDataToWorkBuffer(name, 9);
        }
        VSlot<bool (*)(void*)>(ped, 25)(ped); // CPed::Save
    });
    return true;
}

bool CPools::LoadPedPool() { // 0x57BE6C
    int32 count = LoadValue<int32>();
    for (int32 i = 0; i < count; ++i) {
        int32 ref = LoadValue<int32>();
        int32 modelIndex = LoadValue<int32>();
        int32 pedType = LoadValue<int32>();
        if (static_cast<uint32>(modelIndex - 290) <= 9) {
            char name[9];
            ext_LoadDataFromWorkBuffer(name, 9);
            ext_RequestSpecialChar(modelIndex - 290, name, 12);
            ext_AddToResourceManager(ext_ScriptResourceManager, modelIndex, 2,
                                     ext_missionScript);
        }
        if (modelIndex != 0) {
            ext_RequestModel(modelIndex, 16);
            ext_LoadAllRequestedModels(true);
        }
        void* ped;
        if (static_cast<uint32>(pedType - 18) < 3) {
            ped = ext_CPed_operator_new_handle(0x988, ref);
            ext_CEmergencyPed_ctor(ped, static_cast<uint32>(pedType),
                                   static_cast<uint32>(modelIndex));
        } else if (pedType == 6) {
            ped = ext_CPed_operator_new_handle(kPedStride, ref);
            ext_CCopPed_ctor(ped, 0);
        } else if (pedType == 0) {
            ped = ext_CPed_operator_new_handle(0x998, ref);
            ext_CPlayerPed_ctor(ped, 0, false);
            Field<uint8>(ped, 0x8DE) = 100; // m_nShootingAccuracy
            Field<void*>(ext_Players, 0) = ped; // Players[0].pPed
        } else {
            ped = ext_CPed_operator_new_handle(0x988, ref);
            ext_CCivilianPed_ctor(ped, pedType,
                                  static_cast<uint32>(modelIndex));
        }
        VSlot<bool (*)(void*)>(ped, 26)(ped); // CPed::Load
        ext_CWorld_Add(ped);
    }
    return true;
}

bool CPools::SavePedTasks() { // 0x57AEDC
    ext_CTaskSequences_Save();
    auto* pool = reinterpret_cast<PoolRaw*>(ms_pPedPool);
    int32 count = 0;
    ForEachOccupied(pool, kPedStride, [&](void* ped) {
        if (ShouldSavePed(ped))
            ++count;
    });
    SaveFence();
    SaveValue(count);
    ForEachOccupied(pool, kPedStride, [&](void* ped) {
        if (!ShouldSavePed(ped))
            return;
        int32 ref = GetPedRef(static_cast<CPed*>(ped));
        // Only mission-created peds (CharCreatedBy 0x548 == 2)
        // keep their ref and intelligence; others save -1.
        bool missionPed = Field<uint8>(ped, 0x548) == 2;
        SaveValue(missionPed ? ref : -1);
        if (Field<uint8>(ped, 0x548) == 2 &&
            Field<void*>(ped, 0x538) != nullptr) // m_pPedIntelligence
            ext_CPedIntelligence_Save(Field<void*>(ped, 0x538));
    });
    return true;
}

bool CPools::LoadPedTasks() { // 0x57C03C
    ext_CTaskSequences_Load();
    LoadFence();
    int32 count = LoadValue<int32>();
    for (int32 i = 0; i < count; ++i) {
        int32 ref = LoadValue<int32>();
        if (ref < 0)
            continue;
        // No null check on GetPed's result (quirk TERAMATI).
        void* ped = GetPed(ref);
        if (Field<uint8>(ped, 0x548) == 2) { // CharCreatedBy
            ext_loadingPed = ped;
            ext_CPedIntelligence_Load(Field<void*>(ped, 0x538));
            ext_loadingPed = nullptr;
        }
    }
    return true;
}

namespace {

// Vehicle save predicate (TERAMATI, duplicated in the original
// count and save loops): a mission-created vehicle
// (VehicleCreatedBy 0x610 == 2) with nobody in it always saves;
// otherwise the driver must be the player or this must be a
// mission save. IsPlayer is called in the same places as the
// original (up to twice).
bool ShouldSaveVehicle(void* vehicle) {
    void* driver = Field<void*>(vehicle, 0x5A0); // pDriver
    if (Field<uint8>(vehicle, 0x610) != 2) {
        if (driver) {
            bool isPlayer = ext_CPed_IsPlayer(driver);
            if (!ext_IsMissionSave && !isPlayer)
                return false;
        } else if (!ext_IsMissionSave) {
            return false;
        }
    }
    bool anyOccupant = driver != nullptr;
    for (int32 i = 0; i < 8 && !anyOccupant; ++i)
        anyOccupant = Field<void*>(vehicle, 0x5A8 + i * 8) != nullptr;
    if (!anyOccupant)
        return true;
    if (driver) {
        bool isPlayer = ext_CPed_IsPlayer(driver);
        return ext_IsMissionSave != 0 || isPlayer;
    }
    return ext_IsMissionSave != 0;
}

int32 PedRefOrMinusOne(void* ped) {
    return ped ? CPools::GetPedRef(static_cast<CPed*>(ped)) : -1;
}

int32 VehicleRefOrMinusOne(void* vehicle) {
    return vehicle ? CPools::GetVehicleRef(static_cast<CVehicle*>(vehicle))
                   : -1;
}

} // namespace

bool CPools::SaveVehiclePool() { // 0x579548
    auto* pool = reinterpret_cast<PoolRaw*>(ms_pVehiclePool);
    int32 count = 0;
    ForEachOccupied(pool, kVehicleStride, [&](void* vehicle) {
        if (ShouldSaveVehicle(vehicle))
            ++count;
    });
    SaveValue(count);
    ForEachOccupied(pool, kVehicleStride, [&](void* vehicle) {
        if (!ShouldSaveVehicle(vehicle))
            return;
        SaveValue(GetVehicleRef(static_cast<CVehicle*>(vehicle)));
        SaveValue<int32>(Field<int16>(vehicle, 0x32)); // m_nModelIndex
        VSlot<bool (*)(void*)>(vehicle, 65)(vehicle);  // CVehicle::Save
        if (Field<int32>(vehicle, 0x738) == 6) {       // m_vehicleType train
            SaveValue(Field<uint16>(vehicle, 0x770));  // m_nTrainFlags
            if (Field<uint8>(vehicle, 0x610) == 2)
                ext_SaveDataToWorkBuffer(&ext_bDisableRandomTrains, 1);
        }
        // Driver + 8 passenger refs, -1 when empty.
        for (int32 i = 0; i < 9; ++i)
            SaveValue(PedRefOrMinusOne(Field<void*>(vehicle, 0x5A0 + i * 8)));
    });
    // Players[0].pRemoteVehicle (0xE0).
    SaveFence();
    SaveValue(VehicleRefOrMinusOne(Field<void*>(ext_Players, 0xE0)));
    // Camera target entity (TheCamera + 0x938, pTargetEntity):
    // save its entity type (CEntityInfo 0x5A low 3 bits), then
    // its ref when it is a vehicle (2) or a ped (3). When the
    // target is null nothing is written, but LoadVehiclePool
    // always reads a type (asymmetry quirk TERAMATI).
    void* target = Field<void*>(ext_TheCamera, 0x938);
    if (target) {
        int32 type = Field<uint8>(target, 0x5A) & 7;
        SaveFence();
        SaveValue(type);
        if (type == 2 || type == 3) {
            SaveFence();
            SaveValue(type == 2 ? VehicleRefOrMinusOne(target)
                                : PedRefOrMinusOne(target));
        }
    }
    // Vehicle being towed by the player's vehicle, or -1.
    int32 towedRef = -1;
    void* playerPed = Field<void*>(ext_Players, 0);
    if (playerPed) {
        void* playerVehicle = Field<void*>(playerPed, 0x708); // m_pMyVehicle
        if (playerVehicle)
            towedRef = VehicleRefOrMinusOne(
                Field<void*>(playerVehicle, 0x640)); // m_pVehicleBeingTowed
    }
    SaveFence();
    SaveValue(towedRef);
    return true;
}

bool CPools::LoadVehiclePool() { // 0x579D9C
    int32 count = LoadValue<int32>();
    for (int32 i = 0; i < count; ++i) {
        int32 ref = LoadValue<int32>();
        int32 modelIndex = LoadValue<int32>();
        ext_RequestModel(modelIndex, 8);
        ext_LoadAllRequestedModels(false);
        // Clear the player ped's bInVehicle (CPedFlags 0x584
        // bit 8) while the vehicle is created, restore it after
        // (TERAMATI; Players[0].pPed dereferenced unchecked).
        void* playerPed = Field<void*>(ext_Players, 0);
        uint64 savedFlags = Field<uint64>(playerPed, 0x584);
        Field<uint64>(playerPed, 0x584) = savedFlags & ~uint64(0x100);
        // VehicleType from CVehicleModelInfo (0x6C).
        int32 vehicleType =
            Field<int32>(ext_ms_modelInfoPtrs[modelIndex], 0x6C);
        void* vehicle;
        switch (vehicleType) {
        case 1:
            vehicle = ext_CVehicle_operator_new_handle(0xBE0, ref);
            ext_CMonsterTruck_ctor(vehicle, modelIndex, 1);
            break;
        case 2:
            vehicle = ext_CVehicle_operator_new_handle(0xC00, ref);
            ext_CQuadBike_ctor(vehicle, modelIndex, 1);
            break;
        case 3:
            vehicle = ext_CVehicle_operator_new_handle(0xC60, ref);
            ext_CHeli_ctor(vehicle, modelIndex, 1);
            break;
        case 4:
            vehicle = ext_CVehicle_operator_new_handle(kVehicleStride, ref);
            ext_CPlane_ctor(vehicle, modelIndex, 1);
            break;
        case 5:
            vehicle = ext_CVehicle_operator_new_handle(0x9E0, ref);
            ext_CBoat_ctor(vehicle, modelIndex, 1);
            break;
        case 6:
            vehicle = ext_CVehicle_operator_new_handle(0x8B8, ref);
            ext_CTrain_ctor(vehicle, modelIndex, 1);
            break;
        case 9:
            vehicle = ext_CVehicle_operator_new_handle(0xA18, ref);
            ext_CBike_ctor(vehicle, modelIndex, 1);
            Field<uint8>(vehicle, 0x800) |= 0x10;
            break;
        case 10:
            vehicle = ext_CVehicle_operator_new_handle(0xA40, ref);
            ext_CBmx_ctor(vehicle, modelIndex, 1);
            Field<uint8>(vehicle, 0x800) |= 0x10;
            break;
        case 11:
            vehicle = ext_CVehicle_operator_new_handle(0xC38, ref);
            ext_CTrailer_ctor(vehicle, modelIndex, 1);
            break;
        default: // car, not-used, fake plane, anything else
            vehicle = ext_CVehicle_operator_new_handle(0xBC8, ref);
            ext_CAutomobile_ctor(vehicle, modelIndex, 1, 1);
            break;
        }
        // Restore bInVehicle (only that bit; the neighbouring
        // flag qword at 0x58C is rewritten unchanged).
        void* pedNow = Field<void*>(ext_Players, 0);
        uint64 flags = Field<uint64>(pedNow, 0x584);
        Field<uint64>(pedNow, 0x584) =
            (flags & ~uint64(0x100)) | (savedFlags & 0x100);
        VSlot<bool (*)(void*)>(vehicle, 66)(vehicle); // CVehicle::Load
        if (Field<int32>(vehicle, 0x738) == 6) {      // train
            ext_LoadDataFromWorkBuffer(
                static_cast<uint8*>(vehicle) + 0x770, 2);
            if (Field<uint8>(vehicle, 0x610) == 2)
                ext_LoadDataFromWorkBuffer(&ext_bDisableRandomTrains, 1);
        }
        ext_NumRandomCars -= 1;
        ext_UpdateCarCount(vehicle, 0);
        ext_CWorld_Add(vehicle);
        // Driver.
        int32 driverRef = -1;
        ext_LoadDataFromWorkBuffer(&driverRef, 4);
        if (driverRef != -1) {
            void* driver = GetPed(driverRef);
            if (driver) {
                ext_CPedIntelligence_FlushImmediately(
                    Field<void*>(driver, 0x538), false);
                alignas(8) uint8 task[0x40];
                ext_CTaskSimpleCarSetPedInAsDriver_ctor(task, vehicle,
                                                        nullptr);
                task[0x38] = 1;
                ext_CTaskSimpleCarSetPedInAsDriver_ProcessPed(task, driver);
                ext_CTaskSimpleCarSetPedInAsDriver_dtor(task);
            }
        }
        // Passengers; the heap task is never deleted (quirk
        // TERAMATI).
        for (int32 seat = 0; seat < 8; ++seat) {
            int32 passengerRef = LoadValue<int32>();
            if (passengerRef == -1)
                continue;
            void* passenger = GetPed(passengerRef);
            if (!passenger)
                continue;
            Field<uint64>(passenger, 0x584) &= ~uint64(0x100); // bInVehicle
            int32 door = ext_ComputeTargetDoorToEnterAsPassenger(vehicle,
                                                                 seat);
            void* task = ext_CTask_operator_new(0x40);
            ext_CTaskSimpleCarSetPedInAsPassenger_ctor(task, vehicle, door,
                                                       nullptr);
            static_cast<uint8*>(task)[0x38] = 1;
            VSlot<void (*)(void*, void*)>(task, 9)(task, passenger);
        }
        if (Field<uint8>(vehicle, 0x610) == 2)
            ext_AddEntityToList(&ext_MissionCleanUp,
                                GetVehicleRef(static_cast<CVehicle*>(vehicle)),
                                1);
    }
    // Players[0].pRemoteVehicle.
    LoadFence();
    int32 remoteRef = LoadValue<int32>();
    if (remoteRef != -1) {
        void* remote = GetVehicle(remoteRef);
        if (remote) {
            Field<void*>(ext_Players, 0xE0) = remote;
            if (ext_FindPlayerVehicle(-1, false)) {
                void* playerVehicle = ext_FindPlayerVehicle(-1, false);
                // Entity status (0x5A high 5 bits) = 9.
                Field<uint8>(playerVehicle, 0x5A) =
                    static_cast<uint8>((Field<uint8>(playerVehicle, 0x5A) &
                                        7) |
                                       0x48);
            }
        }
    }
    // Camera target. Note the asymmetry: Save reads
    // TheCamera+0x938, Load writes TheCamera+0x370 (field name
    // BELUM TERBUKTI).
    LoadFence();
    int32 targetType = LoadValue<int32>();
    if (targetType == 2 || targetType == 3) {
        LoadFence();
        int32 targetRef = LoadValue<int32>();
        if (targetRef != -1) {
            void* target = targetType == 2
                               ? static_cast<void*>(GetVehicle(targetRef))
                               : static_cast<void*>(GetPed(targetRef));
            if (target)
                Field<void*>(ext_TheCamera, 0x370) = target;
        }
    }
    if (!Field<void*>(ext_TheCamera, 0x370))
        Field<void*>(ext_TheCamera, 0x370) = Field<void*>(ext_Players, 0);
    // Towed vehicle: status = 10, towing vehicle = player's.
    LoadFence();
    int32 towedRef = LoadValue<int32>();
    if (towedRef >= 0) {
        void* towed = GetVehicle(towedRef);
        if (towed) {
            Field<uint8>(towed, 0x5A) =
                static_cast<uint8>((Field<uint8>(towed, 0x5A) & 7) | 0x50);
            void* playerPed = Field<void*>(ext_Players, 0);
            Field<void*>(towed, 0x638) =
                Field<void*>(playerPed, 0x708); // m_pTowingVehicle
        }
    }
    return true;
}

bool CPools::SaveObjectPool() { // 0x57A35C
    auto* pool = reinterpret_cast<PoolRaw*>(ms_pObjectPool);
    int32 count = 0;
    ForEachOccupied(pool, kObjectStride, [&](void* object) {
        if (Field<uint8>(object, 0x1A0) == 2) // ObjectCreatedBy
            ++count;
    });
    SaveFence();
    SaveValue(count);
    if (count == 0) {
        // Quirk TERAMATI: an empty object pool fails the save.
        ext_ms_bFailed = 1;
        return false;
    }
    ForEachOccupied(pool, kObjectStride, [&](void* object) {
        if (Field<uint8>(object, 0x1A0) != 2)
            return;
        SaveFence();
        SaveValue(GetObjectRef(static_cast<CObject*>(object)));
        SaveFence();
        SaveValue<int32>(Field<int16>(object, 0x32)); // m_nModelIndex
        alignas(8) uint8 structure[0x34]; // CObjectSaveStructure
        ext_CObjectSaveStructure_Construct(structure, object);
        SaveValue<int32>(0x34);
        SaveBlock(structure, 0x34);
    });
    return true;
}

namespace {

// CPlaceable position: matrix (0x18) + 0x30, else the inline
// transform at 0x8 (TERAMATI).
const float* EntityPos(const void* entity) {
    const void* matrix = Field<const void*>(entity, 0x18);
    const uint8* base = static_cast<const uint8*>(entity);
    return reinterpret_cast<const float*>(matrix
                                              ? static_cast<const uint8*>(
                                                    matrix) +
                                                    0x30
                                              : base + 0x8);
}

} // namespace

bool CPools::LoadObjectPool() { // 0x57A650
    LoadFence();
    int32 count = 0;
    ext_LoadDataFromWorkBuffer(&count, 4);
    if (count == 0) {
        ext_ms_bFailed = 1;
        return false;
    }
    // Dedupe bookkeeping, 300 entries each on the stack in the
    // original; a larger count overflows them (quirk TERAMATI).
    int32 removeIndices[300];
    void* objects[300];
    std::memset(removeIndices, 0xFF, sizeof(removeIndices));
    std::memset(objects, 0, sizeof(objects));
    int32 objectCount = 0;
    int32 removeCount = 0;
    auto* pool = reinterpret_cast<PoolRaw*>(ms_pObjectPool);
    for (int32 n = 0; n < count; ++n) {
        LoadFence();
        int32 ref = LoadValue<int32>();
        LoadFence();
        int32 modelIndex = LoadValue<int32>();
        // Convert whatever already occupies the slot to a dummy.
        int32 index = (ref >> 8) & 0xFFFFFF; // sbfx ref, 8, 24
        if (index & 0x800000)
            index -= 0x1000000;
        if (static_cast<int8>(pool->m_aFlags[index]) >= 0) {
            void* existing = static_cast<uint8*>(pool->m_aStorage) +
                             static_cast<std::ptrdiff_t>(index) *
                                 kObjectStride;
            if (existing)
                ext_ConvertToDummyObject(existing);
        }
        void* object = ext_CObject_operator_new_handle(0x1F8, ref);
        ext_CObject_ctor(object, modelIndex, false);
        LoadValue<int32>(); // structure size, discarded
        alignas(8) uint8 structure[0x34];
        ext_LoadDataFromWorkBuffer(structure, 0x34);
        ext_CObjectSaveStructure_Extract(structure, object);
        const float* pos = EntityPos(object);
        bool nearDupPos = false;
        for (int32 i = 0; i < 23 && !nearDupPos; ++i) {
            float dx = pos[0] - dupPos[i][0];
            float dy = pos[1] - dupPos[i][1];
            float dz = pos[2] - dupPos[i][2];
            nearDupPos =
                std::sqrt(dx * dx + dy * dy + dz * dz) < 0.01f;
        }
        if (n == 0 || !nearDupPos) {
            bool duplicate = false;
            if (n != 0 && objectCount > 0) {
                int32 model = Field<int16>(object, 0x32);
                // Models 3077/3085 never dedupe (TERAMATI).
                if ((model | 8) != 0xC0D) {
                    for (int32 j = 0; j < objectCount; ++j) {
                        const float* otherPos = EntityPos(objects[j]);
                        if (otherPos[0] == pos[0] &&
                            otherPos[1] == pos[1] &&
                            otherPos[2] == pos[2]) {
                            removeIndices[removeCount++] = j;
                            duplicate = true;
                            break;
                        }
                    }
                }
            }
            if (!duplicate)
                objects[objectCount++] = object;
        }
        ext_CWorld_Add(object);
    }
    for (int32 i = 0; i < removeCount; ++i)
        ext_CWorld_Remove(objects[removeIndices[i]]);
    return true;
}

bool CPools::Save() { // 0x57A9F8
    SavePedPool();
    SaveVehiclePool();
    if (ext_IsMissionSave) {
        SavePedTasks();
        ext_CPedGroups_Save();
        ext_SaveDataToWorkBuffer(&ext_m_bIsActive, 0x14);
        SaveBlock(ext_ScriptReferenceIndex, 0x28);
        ext_SaveDataToWorkBuffer(ext_m_types, 0x14);
        SaveBlock(ext_m_pPedDecisionTypes, 0xF1C0);
        SaveBlock(ext_OnscnTimer, 0x40);
        SaveBlock(ext_OnscnTimer + 0x40, 0x110);
        ext_CPedScriptedTaskRecord_Save();
        ext_CAudioEngine_Save();
        SaveBlock(&ext_CarDensityMultiplier, 4);
        ext_SaveDataToWorkBuffer(&ext_bAllowEmergencyServicesToBeCreated, 1);
        SaveBlock(&ext_PedDensityMultiplier, 4);
    }
    bool result = SaveObjectPool();
    if (ext_IsMissionSave) {
        SaveFence();
        ext_SaveDataToWorkBuffer(&ext_m_bDontCreateRandomGangMembers, 1);
        SaveFence();
        ext_SaveDataToWorkBuffer(&ext_m_bOnlyCreateRandomGangMembers, 1);
        ext_CTheScripts_SaveAfter();
    }
    return result;
}

bool CPools::Load() { // 0x57BD48
    LoadPedPool();
    LoadVehiclePool();
    if (ext_IsMissionSave) {
        ext_DoingCheckpointLoad = 1;
        LoadPedTasks();
        ext_CPedGroups_Load();
        ext_CDecisionMakerTypes_Load();
        ext_LoadDataFromWorkBuffer(ext_OnscnTimer, 0x40);
        ext_LoadDataFromWorkBuffer(ext_OnscnTimer + 0x40, 0x110);
        ext_CPedScriptedTaskRecord_Load();
        ext_CAudioEngine_Load();
        ext_LoadDataFromWorkBuffer(&ext_CarDensityMultiplier, 4);
        ext_LoadDataFromWorkBuffer(&ext_bAllowEmergencyServicesToBeCreated, 1);
        ext_LoadDataFromWorkBuffer(&ext_PedDensityMultiplier, 4);
    }
    bool result = LoadObjectPool();
    if (ext_IsMissionSave) {
        LoadFence();
        ext_LoadDataFromWorkBuffer(&ext_m_bDontCreateRandomGangMembers, 1);
        LoadFence();
        ext_LoadDataFromWorkBuffer(&ext_m_bOnlyCreateRandomGangMembers, 1);
        ext_CTheScripts_LoadAfter();
    }
    return result;
}
