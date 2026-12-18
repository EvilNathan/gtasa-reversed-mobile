#include "CarGenerator.h"

#include <cmath>
#include <cstddef>
#include <cstdlib>

#include "../Core/Camera.h"    // CCamera/TheCamera, CEntity, CMatrix
#include "../Core/Clock.h"     // CClock::ms_nGameClockHours
#include "../Core/PathFind.h"  // CPathFind/ThePaths, CNodeAddress
#include "../Core/Pools.h"     // CPools::ms_pVehiclePool
#include "../Core/Streaming.h" // CStreaming, CLoadedCarGroup
#include "../Core/Timer.h"     // CTimer::m_snTimeInMilliseconds
#include "../Core/Zones.h"     // CTheZones::GetZoneInfo
#include "../Peds/Population.h" // CPopulation::AddPed
#include "ScriptsForBrains.h"  // CScriptsForBrains

// Reimplemented from arm64 disassembly of the locked target
// build: SwitchOff 0x68F524, SwitchOn 0x68F52C, CalcNextGen
// 0x68F54C, DoInternalProcessing 0x68F560, CheckForBlockage
// 0x68FF24, Process 0x690100, CheckIfWithinRangeOfAnyPlayers
// 0x69021C, Setup 0x690458. Claims TERAMATI unless marked.
//
// Integration conflicts (do not edit those files from here):
// Core/World.h, ModelInfo/ModelInfo.h, ModelInfo/
// VehicleModelInfo.h, Vehicles/Vehicle.h and Renderer/
// VisibilityPlugins.h cannot be included next to Core/Pools.h
// (placeholder CColModelPool/CPools redefinitions via Collision/
// ColModel.h), so CWorld/CModelInfo/CVehicleModelInfo/CVehicle
// ctor+method/CVisibilityPlugins/CPed/COcclusion/FindPlayer*
// externals are reached by asm label with canonical signatures
// and CVehicle/CVehicleModelInfo/CColModel fields by raw offset
// (canonical offsets in Vehicles/Vehicle.h, ModelInfo/
// VehicleModelInfo.h, Collision/ColPrimitives.h). Dedupe when
// those headers can coexist. CarCtrl.cpp declares
// FindPlayerSpeed/FindPlayerCentreOfWorld returning CVector by
// value; the call sites here dereference a returned pointer,
// so the real return is const CVector& (TERAMATI ABI).
//
// Quirks kept (TERAMATI):
// - MinDelay/MaxDelay are stored but never read: CalcNextGen,
//   SwitchOn and a successful spawn all set NextGen = timer+4
//   ms; a blocked spawn does NextGen += 4 (not timer+4).
// - SwitchOff only zeroes GenerateCount; bActive is never
//   touched by any of the 8 functions.
// - Setup clears bWaitUntilFarFromPlayer and
//   bPlayerHasAlreadyOwnedCar, preserves bActive and the
//   unnamed flag bits 5..7, and wraps the heading twice
//   (degrees to [0,360), then radians only from below).
// - Process: a dead/removed LatestCarID is forgotten; a live
//   one whose m_info byte is > 7 (nStatus != 0) is left alone;
//   otherwise NextGen += 60000, bWaitUntilFarFromPlayer is set,
//   ExtendedRemovalRange is zeroed and a negative VisibleModel
//   collapses to -1.
// - CheckIfWithinRangeOfAnyPlayers returns 0 both when far
//   (clearing bWaitUntilFarFromPlayer) and when too close; it
//   returns 1 only in the annulus / moving-away cases below.
//   Boat models (m_vehicleType == 5) get the extended 240x
//   visibility test; a visible, unoccluded spawn point counts
//   as "close" even beyond 160x.
// - DoInternalProcessing population gate uses
//   (uint8)(hour - 7): NumParkedCars > 4 blocks at hours
//   7..21, > 9 blocks at other hours, unless
//   bIgnorePopulationLimit.
// - Random-model pick caches VisibleModel = -model and stomps
//   both remap bytes to 0xFF; after spawning, remaps are read
//   back from the vehicle when VisibleModel <= -2.
// - Models 417/447/460 and boats spawn through the
//   FindGroundZForCoord path; any other vehicle type there
//   leaves the vehicle pointer null and dereferences it.
//   The generic path instead ground-checks with
//   ProcessVerticalLine, applies the special plate, clears
//   bLightsOn/OverrideLights and sets collision lighting.
// - Model 588 also requests model 168 and, when both are the
//   visible model and loaded, spawns a ped attached to the
//   vehicle (m_pMat dereferenced unchecked there).
// - Train/tram models 531/532 at hours 7..21 (same uint8
//   window, <= 14) may become mission trains on the nearest
//   path node instead of plain parked cars.
// - Alarm/locked rolls are (rand() & 0xFFFF) scaled to
//   percent; GenerateCount decrements only after a spawn and
//   never below the 0xFFFF infinite sentinel.

// CWorld (Core/World.h).
void FindObjectsKindaColliding(const CVector& pos, float radius,
                               bool dist2D, int16* count,
                               int16 maxCount, CEntity** entities,
                               bool buildings, bool vehicles,
                               bool peds, bool objects, bool dummies)
    asm("_ZN6CWorld25FindObjectsKindaCollidingERK7CVectorfbPssPP7CEntitybbbbb");
void WorldAdd(CEntity* entity) asm("_ZN6CWorld3AddEP7CEntity");
float FindGroundZForCoord(float x, float y)
    asm("_ZN6CWorld19FindGroundZForCoordEff");
class CColPoint;
class CStoredCollPoly;
bool ProcessVerticalLine(const CVector& start, float endZ,
                         CColPoint& colPoint, CEntity*& entity,
                         bool buildings, bool vehicles, bool peds,
                         bool objects, bool dummies, bool unk,
                         CStoredCollPoly* poly)
    asm("_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPointRP7CEntitybbbbbbP15CStoredCollPoly");
extern uint8 PlayerInFocus asm("_ZN6CWorld13PlayerInFocusE");
// CModelInfo (ModelInfo/ModelInfo.h).
uint8 IsBoatModel(int32 model) asm("_ZN10CModelInfo11IsBoatModelEi");
extern void* ModelInfoPtrs[20000]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
// CVehicleModelInfo (ModelInfo/VehicleModelInfo.h).
void SetCustomCarPlateText(void* modelInfo, char* text)
    asm("_ZN17CVehicleModelInfo21SetCustomCarPlateTextEPc");
// CVisibilityPlugins (Renderer/VisibilityPlugins.h).
void SetClumpAlpha(void* clump, int32 alpha)
    asm("_ZN18CVisibilityPlugins13SetClumpAlphaEP7RpClumpi");
// COcclusion (Renderer/occlusion.cpp, unmapped).
bool IsPositionOccluded(CVector pos, float radius)
    asm("_ZN10COcclusion18IsPositionOccludedE7CVectorf");
// Core/player.cpp (unmapped). Centre/Speed return a reference
// (pointer dereferenced at both call sites, TERAMATI);
// Coors returns by value in s0..s2 (TERAMATI).
const CVector& FindPlayerCentreOfWorld(int32 player)
    asm("_Z23FindPlayerCentreOfWorldi");
const CVector& FindPlayerSpeed(int32 player)
    asm("_Z15FindPlayerSpeedi");
CVector FindPlayerCoors(int32 player) asm("_Z15FindPlayerCoorsi");
// CGame (Core/Game.h).
extern int32 CurrArea asm("_ZN5CGame8currAreaE");
// CTheCarGenerators / CSpecialPlateHandler data (Vehicles/
// cargen.cpp, unmapped; only the data is reached here).
extern uint8 GenerateEvenIfPlayerIsCloseCounter
    asm("_ZN17CTheCarGenerators34GenerateEvenIfPlayerIsCloseCounterE");
extern char CarGeneratorArray[]
    asm("_ZN17CTheCarGenerators17CarGeneratorArrayE");
extern char SpecialPlateHandler[]
    asm("_ZN17CTheCarGenerators21m_SpecialPlateHandlerE");
void SpecialPlateFind(void* handler, int32 index, char* out)
    asm("_ZN20CSpecialPlateHandler4FindEiPc");
// CTheScripts::ScriptsForBrains (Scripts/TheScripts.h).
extern CScriptsForBrains ScriptsForBrainsObj
    asm("_ZN11CTheScripts16ScriptsForBrainsE");
// CCarCtrl (Vehicles/CarCtrl.h; conflicts with PathFind.h).
extern int32 NumParkedCars asm("_ZN8CCarCtrl13NumParkedCarsE");
void SetUpDriverAndPassengersForVehicle(void* vehicle,
                                        int32 carRating,
                                        int32 minPassengers,
                                        bool mustBeMale, bool criminal,
                                        int32 maxPassengers)
    asm("_ZN8CCarCtrl34SetUpDriverAndPassengersForVehicleEP8CVehicleiibbi");
// CVehicle allocation + methods (Vehicles/Vehicle.h).
void* VehicleOperatorNew(std::size_t size) asm("_ZN8CVehiclenwEm");
void SetVehicleCreatedBy(void* vehicle, int32 createdBy, bool unk)
    asm("_ZN8CVehicle19SetVehicleCreatedByEib");
void SetCollisionLighting(void* vehicle, uint8 lighting)
    asm("_ZN8CVehicle20SetCollisionLightingEh");
// CPed::AttachPedToEntity (Peds/Ped.h); weapon enum by value.
void AttachPedToEntity(void* ped, CEntity* entity, CVector offset,
                       uint16 heading, float unk, int32 weapon)
    asm("_ZN4CPed17AttachPedToEntityEP7CEntity7CVectortf11eWeaponType");
// Vehicle constructors (Vehicles/*.h), createdBy = 3.
void AutomobileCtor(void* self, int32 model, uint8 createdBy,
                    uint8 unk)
    asm("_ZN11CAutomobileC1Eihh");
void BoatCtor(void* self, int32 model, uint8 createdBy)
    asm("_ZN5CBoatC1Eih");
void HeliCtor(void* self, int32 model, uint8 createdBy)
    asm("_ZN5CHeliC1Eih");
void PlaneCtor(void* self, int32 model, uint8 createdBy)
    asm("_ZN6CPlaneC1Eih");
void BikeCtor(void* self, int32 model, uint8 createdBy)
    asm("_ZN5CBikeC1Eih");
void BmxCtor(void* self, int32 model, uint8 createdBy)
    asm("_ZN4CBmxC1Eih");
void QuadBikeCtor(void* self, int32 model, uint8 createdBy)
    asm("_ZN9CQuadBikeC1Eih");
void MonsterTruckCtor(void* self, int32 model, uint8 createdBy)
    asm("_ZN13CMonsterTruckC1Eih");
void TrailerCtor(void* self, int32 model, uint8 createdBy)
    asm("_ZN8CTrailerC1Eih");
void TrainCtor(void* self, int32 model, uint8 createdBy)
    asm("_ZN6CTrainC1Eih");

namespace {

template <typename T>
T& At(void* p, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<char*>(p) + off);
}
template <typename T>
const T& At(const void* p, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(p) + off);
}

// fcvtzs with fixed-point shift 3, then strh: saturating
// trunc(coord * 8) kept to the low 16 bits.
int16 Fixed8(float coord) {
    float v = coord * 8.0f;
    if (std::isnan(v))
        return 0;
    if (v >= 2147483648.0f)
        return static_cast<int16>(0xFFFF);
    if (v < -2147483648.0f)
        return 0;
    return static_cast<int16>(static_cast<int32>(v));
}

// Inlined CPools::GetVehicle: nullptr on flag mismatch. The
// caller guarantees the handle's sign bit is clear.
void* VehicleFromHandle(int32 handle) {
    CVehiclePool* pool = CPools::ms_pVehiclePool;
    const uint32 index = static_cast<uint32>(handle) >> 8;
    if (pool->m_aFlags[index] != (handle & 0xFF))
        return nullptr;
    return reinterpret_cast<char*>(pool->m_aStorage) +
           index * 0xC68;
}

void* ModelInfo(int32 model) { return ModelInfoPtrs[model]; }
// CBaseModelInfo::m_pColModel (ModelInfo/BaseModelInfo.h).
void* ColModelOf(void* modelInfo) { return At<void*>(modelInfo, 0x30); }
// CVehicleModelInfo::m_vehicleType / m_inList.
int32 VehicleTypeOf(void* modelInfo) {
    return At<int32>(modelInfo, 0x6C);
}

} // namespace

// 0x68F524.
void CCarGenerator::SwitchOff() { GenerateCount = 0; }

// 0x68F52C.
void CCarGenerator::SwitchOn() {
    GenerateCount = 0xFFFF;
    NextGen = CTimer::m_snTimeInMilliseconds + 4;
}

// 0x68F54C. Does not store; Min/MaxDelay ignored.
uint32 CCarGenerator::CalcNextGen() {
    return CTimer::m_snTimeInMilliseconds + 4;
}

// 0x690458.
void CCarGenerator::Setup(const float x, const float y,
                          const float z, const float heading,
                          const int32 model, const int16 remap1,
                          const int16 remap2,
                          const uint8 highPriority,
                          const uint8 chanceOfAlarm,
                          const uint8 chanceOfLocked,
                          const uint16 minDelay,
                          const uint16 maxDelay, const uint8 level,
                          const uint8 ignorePopulationLimit) {
    nX = Fixed8(x);
    nY = Fixed8(y);
    nZ = Fixed8(z);
    float degrees = heading;
    while (!(degrees >= 0.0f))
        degrees += 360.0f;
    while (!(degrees < 360.0f))
        degrees -= 360.0f;
    float radians = degrees * 0.0174532924f;
    while (!(radians >= 0.0f))
        radians += 6.2831855f;
    rot = static_cast<uint8>(
        static_cast<int32>(radians * 40.743664f));
    VisibleModel = static_cast<int16>(model);
    car_remap1 = static_cast<uint8>(remap1);
    car_remap2 = static_cast<uint8>(remap2);
    ChanceOfCarAlarm = chanceOfAlarm;
    ChanceOfCarLocked = chanceOfLocked;
    MinDelay = minDelay;
    MaxDelay = maxDelay;
    LatestCarID = -1;
    bWaitUntilFarFromPlayer = 0;
    bHighPriority = highPriority & 1;
    bPlayerHasAlreadyOwnedCar = 0;
    bIgnorePopulationLimit = ignorePopulationLimit & 1;
    m_level = level;
    GenerateCount = 0;
    NextGen = CTimer::m_snTimeInMilliseconds + 1;
    m_used = 1;
}

// 0x68FF24. Blocked only by the Z overlap test; sets
// bWaitUntilFarFromPlayer when blocked.
uint8 CCarGenerator::CheckForBlockage(int32 model) {
    void* colModel = ColModelOf(ModelInfo(model));
    // CColModel::m_sphereBound.m_fRadius (+0x24).
    float radius = colModel ? At<float>(colModel, 0x24) : 2.0f;
    CVector pos(nX * 0.125f, nY * 0.125f, nZ * 0.125f);
    int16 count = 0;
    CEntity* entities[8];
    FindObjectsKindaColliding(pos, radius, true, &count, 8,
                              entities, false, true, true, false,
                              false);
    if (count < 1)
        return 0;
    const float genZ = nZ * 0.125f;
    for (int32 i = 0; i < count; i++) {
        CEntity* entity = entities[i];
        void* otherCol =
            ColModelOf(ModelInfo(entity->m_nModelIndex));
        // No null check on otherCol (TERAMATI).
        const float entityZ = entity->m_pMat
                                  ? entity->m_pMat->tz
                                  : entity->m_transform.m_translate.z;
        float low, high;
        if (colModel) {
            // m_boxBound.m_vecMin.z / m_vecMax.z.
            low = genZ + At<float>(colModel, 0x08);
            high = genZ + At<float>(colModel, 0x14);
        } else {
            low = genZ - 1.0f;
            high = genZ + 1.0f;
        }
        if (low >= entityZ + At<float>(otherCol, 0x14) + 1.0f)
            continue;
        if (high > entityZ + At<float>(otherCol, 0x08) - 1.0f) {
            bWaitUntilFarFromPlayer = 1;
            return 1;
        }
    }
    return 0;
}

// 0x69021C.
uint8 CCarGenerator::CheckIfWithinRangeOfAnyPlayers() {
    const CVector& player = FindPlayerCentreOfWorld(PlayerInFocus);
    const float genX = nX * 0.125f;
    const float genY = nY * 0.125f;
    const float genZ = nZ * 0.125f;
    if (!(std::fabs(player.z - genZ) <= 50.0f))
        return 0;
    const float dx = player.x - genX;
    const float dy = player.y - genY;
    const float dist = std::sqrt(dx * dx + dy * dy);
    const float multiplier = TheCamera.GenerationDistMultiplier;
    bool close;
    if (VisibleModel >= 1 &&
        VehicleTypeOf(ModelInfo(VisibleModel)) == 5 &&
        dist < multiplier * 240.0f &&
        TheCamera.IsSphereVisible(CVector(genX, genY, genZ),
                                  0.0f) &&
        !IsPositionOccluded(CVector(genX, genY, genZ), 0.0f)) {
        close = true;
    } else if (dist >= multiplier * 160.0f) {
        // Far: clear the wait flag, still return 0 this call.
        bWaitUntilFarFromPlayer = 0;
        return 0;
    } else {
        close = true;
    }
    if (!close)
        return 0;
    if (GenerateEvenIfPlayerIsCloseCounter != 0)
        return 1;
    if (bWaitUntilFarFromPlayer)
        return 0;
    if (CurrArea == 0 ? genZ >= 950.0f : genZ < 950.0f)
        return 0;
    if (dist < multiplier * 160.0f - 20.0f && !bHighPriority)
        return 0;
    const CVector& speed = FindPlayerSpeed(-1);
    return dx * speed.x + dy * speed.y <= 0.0f ? 1 : 0;
}

// 0x690100.
void CCarGenerator::Process() {
    if (LatestCarID == -1 &&
        (GenerateEvenIfPlayerIsCloseCounter != 0 ||
         CTimer::m_snTimeInMilliseconds >= NextGen) &&
        GenerateCount != 0 &&
        CheckIfWithinRangeOfAnyPlayers() != 0)
        DoInternalProcessing();
    if (LatestCarID == -1)
        return;
    if (LatestCarID < 0) {
        LatestCarID = -1;
        return;
    }
    void* vehicle = VehicleFromHandle(LatestCarID);
    if (!vehicle) {
        LatestCarID = -1;
        return;
    }
    // CEntity::m_info whole byte; > 7 means nStatus != 0.
    if (At<uint8>(vehicle, 0x5A) > 7)
        return;
    NextGen += 60000;
    bWaitUntilFarFromPlayer = 1;
    LatestCarID = -1;
    At<int16>(vehicle, 0x618) = 0; // ExtendedRemovalRange
    if (VisibleModel < 0)
        VisibleModel = -1;
}

// 0x68F560.
void CCarGenerator::DoInternalProcessing() {
    const uint8 hourWindow = static_cast<uint8>(
        CClock::ms_nGameClockHours - 7);
    if (!bIgnorePopulationLimit) {
        if (hourWindow < 0xF) {
            if (NumParkedCars > 4)
                return;
        } else if (NumParkedCars > 9) {
            return;
        }
    }
    int32 model;
    if (VisibleModel >= 0) {
        if (CheckForBlockage(VisibleModel)) {
            NextGen += 4;
            return;
        }
        CStreaming::RequestModel(VisibleModel, 8);
        model = VisibleModel;
        if (model == 588)
            CStreaming::RequestModel(168, 8);
    } else {
        if (VisibleModel != -1 &&
            CStreaming::ms_aInfoForModel[-VisibleModel].m_status ==
                1) {
            model = -VisibleModel;
        } else {
            CVector playerPos = FindPlayerCoors(-1);
            CTheZones::GetZoneInfo(&playerPos, nullptr);
            model = CPopulation::m_AppropriateLoadedCars
                        .PickRandomCar(true, true);
            if (model < 0)
                return;
            void* modelInfo = ModelInfo(model);
            if (At<uint8>(modelInfo, 0x7D) == 5) // m_inList
                return;
            void* colModel = ColModelOf(modelInfo);
            // m_boxBound.m_vecMax.y - m_vecMin.y > 8: too wide.
            if (colModel &&
                At<float>(colModel, 0x10) -
                        At<float>(colModel, 0x04) >
                    8.0f)
                return;
            VisibleModel = static_cast<int16>(-model);
            car_remap1 = 0xFF;
            car_remap2 = 0xFF;
        }
        if (CheckForBlockage(model)) {
            NextGen += 4;
            return;
        }
    }
    if (CStreaming::ms_aInfoForModel[model].m_status != 1)
        return;
    const bool special588 =
        model == 588 && VisibleModel == 588 &&
        CStreaming::ms_aInfoForModel[168].m_status == 1;
    if (model == 588 && VisibleModel == 588 && !special588)
        return;

    const float genX = nX * 0.125f;
    const float genY = nY * 0.125f;
    const float genZ = nZ * 0.125f;
    void* vehicle = nullptr;
    float spawnZ;
    const bool groundPath = IsBoatModel(model) != 0 ||
                            model == 417 || model == 447 ||
                            model == 460;
    if (groundPath) {
        switch (VehicleTypeOf(ModelInfo(model))) {
        case 5:
            vehicle = VehicleOperatorNew(0x9E0);
            BoatCtor(vehicle, model, 3);
            break;
        case 4:
            vehicle = VehicleOperatorNew(0xC68);
            PlaneCtor(vehicle, model, 3);
            break;
        case 3:
            vehicle = VehicleOperatorNew(0xC60);
            HeliCtor(vehicle, model, 3);
            break;
        default:
            vehicle = nullptr; // dereferenced below (quirk)
            break;
        }
        spawnZ = genZ <= -100.0f
                     ? FindGroundZForCoord(genX, genY)
                     : genZ;
    } else {
        CVector pos(genX, genY,
                    genZ <= -100.0f ? 1000.0f : genZ + 2.0f);
        // CColPoint is 0x2C bytes; only position.z (+0x08) and
        // m_dataB.m_lighting (+0x25) are read here.
        alignas(8) char colPoint[0x2C] = {};
        CEntity* hitEntity = nullptr;
        if (!ProcessVerticalLine(
                pos, -1000.0f,
                *reinterpret_cast<CColPoint*>(colPoint), hitEntity,
                true, false, false, false, false, false, nullptr))
            return;
        spawnZ = At<float>(colPoint, 0x08);
        char plate[16] = {};
        SpecialPlateFind(
            SpecialPlateHandler,
            static_cast<int32>(
                (reinterpret_cast<char*>(this) -
                 CarGeneratorArray) >>
                5),
            plate);
        void* modelInfo = ModelInfo(model);
        // pCustomPlateMaterial (+0x50) gates the plate text.
        if (plate[0] != '\0' && At<void*>(modelInfo, 0x50))
            SetCustomCarPlateText(modelInfo, plate);
        switch (VehicleTypeOf(modelInfo)) {
        case 1:
            vehicle = VehicleOperatorNew(0xBE0);
            MonsterTruckCtor(vehicle, model, 3);
            break;
        case 2:
            vehicle = VehicleOperatorNew(0xC00);
            QuadBikeCtor(vehicle, model, 3);
            break;
        case 3:
            vehicle = VehicleOperatorNew(0xC60);
            HeliCtor(vehicle, model, 3);
            break;
        case 4:
            vehicle = VehicleOperatorNew(0xC68);
            PlaneCtor(vehicle, model, 3);
            break;
        case 6:
            vehicle = VehicleOperatorNew(0x8B8);
            TrainCtor(vehicle, model, 3);
            break;
        case 9:
            vehicle = VehicleOperatorNew(0xA18);
            BikeCtor(vehicle, model, 3);
            At<uint8>(vehicle, 0x800) |= 0x10; // CBike flags
            break;
        case 10:
            vehicle = VehicleOperatorNew(0xA40);
            BmxCtor(vehicle, model, 3);
            At<uint8>(vehicle, 0x800) |= 0x10;
            break;
        case 11:
            vehicle = VehicleOperatorNew(0xC38);
            TrailerCtor(vehicle, model, 3);
            break;
        default: // 0, 5, 7, 8 and anything else
            vehicle = VehicleOperatorNew(0xBC8);
            AutomobileCtor(vehicle, model, 3, 1);
            break;
        }
        reinterpret_cast<CEntity*>(vehicle)
            ->GetDistanceFromCentreOfMassToBaseOfModel();
        At<uint8>(vehicle, 0x61A) &= 0xE7; // OverrideLights = 0
        At<uint64>(vehicle, 0x568) &= ~uint64(0x40); // bLightsOn
        SetCollisionLighting(vehicle, At<uint8>(colPoint, 0x25));
    }

    At<int16>(vehicle, 0x618) = 0xFF; // ExtendedRemovalRange
    reinterpret_cast<CEntity*>(vehicle)->SetIsStatic(false);
    At<uint64>(vehicle, 0x568) &= ~uint64(0x10); // bEngineOn
    const float baseOffset =
        reinterpret_cast<CEntity*>(vehicle)
            ->GetDistanceFromCentreOfMassToBaseOfModel();
    CEntity* entity = reinterpret_cast<CEntity*>(vehicle);
    const float heading = rot * 0.024543693f;
    if (entity->m_pMat) {
        entity->m_pMat->tx = genX;
        entity->m_pMat->ty = genY;
        entity->m_pMat->tz = spawnZ + baseOffset;
        const float savedX = entity->m_pMat->tx;
        const float savedY = entity->m_pMat->ty;
        const float savedZ = entity->m_pMat->tz;
        entity->m_pMat->SetRotate(0.0f, 0.0f, heading);
        entity->m_pMat->tx += savedX;
        entity->m_pMat->ty += savedY;
        entity->m_pMat->tz += savedZ;
    } else {
        entity->m_transform.m_translate =
            CVector(genX, genY, spawnZ + baseOffset);
        entity->m_transform.m_heading = heading;
    }
    // m_info: nStatus = 1, nType preserved.
    At<uint8>(vehicle, 0x5A) =
        static_cast<uint8>(0x20 | (At<uint8>(vehicle, 0x5A) & 7));
    At<int32>(vehicle, 0x684) = 1; // m_eDoorLockState
    uint64& vehicleFlags = At<uint64>(vehicle, 0x568);
    vehicleFlags = (vehicleFlags & ~(uint64(1) << 17)) |
                   (uint64(bPlayerHasAlreadyOwnedCar) << 17);

    bool missionTrain = false;
    if (hourWindow <= 14 &&
        static_cast<uint32>(entity->m_nModelIndex - 531) <= 1) {
        CVector vehPos = entity->m_pMat
                             ? CVector(entity->m_pMat->tx,
                                       entity->m_pMat->ty,
                                       entity->m_pMat->tz)
                             : entity->m_transform.m_translate;
        CNodeAddress node = ThePaths.FindNodeClosestToCoors(
            vehPos, 0, 20.0f, false, false, false, false, true);
        if (node.Region != 0xFFFF) {
            CPathNode* nodes = ThePaths.pNodes[node.Region];
            if ((At<uint8>(&nodes[node.Index], 0x20) & 0xF) != 0) {
                const int16 linkIndex =
                    nodes[node.Index].IndexAdjacentNodes;
                CNodeAddress adjacent =
                    ThePaths.pAdjacentNodes[node.Region][linkIndex];
                if (ThePaths.pNodes[adjacent.Region]) {
                    missionTrain = true;
                    SetVehicleCreatedBy(vehicle, 1, false);
                    At<uint8>(vehicle, 0x500) = 7; // CruiseSpeed
                    At<uint8>(vehicle, 0x4EA) = 1; // Mission
                    At<CNodeAddress>(vehicle, 0x4C0) = node;
                    At<CNodeAddress>(vehicle, 0x4C4) = adjacent;
                    At<uint8>(vehicle, 0x5A) = static_cast<uint8>(
                        0x18 | (At<uint8>(vehicle, 0x5A) & 7));
                    vehicleFlags |= uint64(1) << 38;
                    At<int16>(vehicle, 0x618) = 0xFF;
                    bWaitUntilFarFromPlayer = 1;
                    WorldAdd(entity);
                    SetUpDriverAndPassengersForVehicle(
                        vehicle, 4, 0, false, false, 99);
                }
            }
        }
    }
    if (!missionTrain)
        WorldAdd(entity);

    if (special588) {
        // m_pMat dereferenced unchecked (TERAMATI).
        CMatrix* mat = entity->m_pMat;
        CVector pedPos(mat->tx - mat->xx * 3.0f,
                       mat->ty - mat->yx * 3.0f,
                       mat->tz - mat->zx * 3.0f);
        CPed* ped = CPopulation::AddPed(
            static_cast<ePedType>(4), 168, pedPos, false);
        if (ped) {
            // Function-local static CVector(0, 0, 0.6f).
            static const CVector attachOffset(0.0f, 0.0f, 0.6f);
            AttachPedToEntity(ped, entity, attachOffset, 3, 0.0f,
                              0);
            ScriptsForBrainsObj.CheckIfNewEntityNeedsScript(
                reinterpret_cast<CEntity*>(ped), 0, nullptr);
        }
    }

    const auto rollPercent = [] {
        return static_cast<int32>(
            (std::rand() & 0xFFFF) * 1.52587890625e-05f * 100.0f);
    };
    if (rollPercent() < ChanceOfCarAlarm)
        At<uint16>(vehicle, 0x59C) = 0xFFFF; // CarAlarmState
    if (rollPercent() < ChanceOfCarLocked)
        At<int32>(vehicle, 0x684) = 2; // m_eDoorLockState
    if (car_remap1 != 0xFF && car_remap2 != 0xFF) {
        At<uint8>(vehicle, 0x574) = car_remap1; // m_colour1
        At<uint8>(vehicle, 0x575) = car_remap2; // m_colour2
    } else if (VisibleModel <= -2) {
        car_remap1 = At<uint8>(vehicle, 0x574);
        car_remap2 = At<uint8>(vehicle, 0x575);
    }
    SetClumpAlpha(entity->m_pRwObject, 0);

    CVehiclePool* pool = CPools::ms_pVehiclePool;
    const uint32 index = static_cast<uint32>(
        (static_cast<char*>(vehicle) -
         reinterpret_cast<char*>(pool->m_aStorage)) /
        0xC68);
    LatestCarID = static_cast<int16>(pool->m_aFlags[index] |
                                     (index << 8));
    if (GenerateCount != 0xFFFF)
        GenerateCount--;
    NextGen = CTimer::m_snTimeInMilliseconds + 4;
}
