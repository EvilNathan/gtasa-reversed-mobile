// CTrain + CTrainNode — see Train.h for scope/status. Bodies
// from the arm64 disassembly of the locked target build;
// addresses in the header. gta-reversed PC Train.cpp was the
// logic reference; where mobile differs (empty announcement /
// passenger functions, constants, quirks) the disassembly wins
// and the difference is noted. Status: reversed, NOT verified.

#include "Train.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>

namespace {

// Raw-offset access for fields of stand-in classes (CPed,
// CCamera, RwFrame, task objects, ...) whose layouts are not
// reversed yet; offsets TERAMATI at each use site.
template <typename T>
T& At(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
template <typename T>
const T& At(const void* base, std::size_t offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

CVehicleModelInfo* ModelInfo(const CEntity* entity) {
    return reinterpret_cast<CVehicleModelInfo*>(
        CModelInfo::ms_modelInfoPtrs[entity->GetModelIndex()]);
}

// Position pointer exactly as the original computes it
// (m_pMat ? &m_pMat->tx : &m_transform.m_translate).
CVector& PosRef(CPlaceable* p) {
    return p->m_pMat ? *reinterpret_cast<CVector*>(&p->m_pMat->tx)
                     : p->m_transform.m_translate;
}
float DistXY(const CVector& a, const CVector& b) {
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    return std::sqrt(dx * dx + dy * dy);
}

// Node world position (stored coords * 0.125).
CVector NodePos(const CTrainNode& node) {
    return CVector(node.CoorX * 0.125f, node.CoorY * 0.125f,
                   node.CoorZ * 0.125f);
}

// Lighting byte decode shared by FindPositionOnTrackFromCoors
// and ProcessControl (TERAMATI inline in both): low/high
// nibbles scaled by 0.5/15, blended by the DN balance param.
float DecodeLighting(uint8 lighting);

} // namespace

// CAEVehicleAudioEntity methods: opaque member type from
// Vehicle.h, real symbols via asm labels (same as
// Automobile.cpp; dedupe note in Train.h).
void AudioInitialise(void* audio, CEntity* entity)
    asm("_ZN21CAEVehicleAudioEntity10InitialiseEP7CEntity");
void AudioTerminate(void* audio)
    asm("_ZN21CAEVehicleAudioEntity9TerminateEv");
void AudioService(void* audio)
    asm("_ZN21CAEVehicleAudioEntity7ServiceEv");
void AudioAddEvent(void* audio, int32 event, float volume)
    asm("_ZN21CAEVehicleAudioEntity13AddAudioEventEif");

// Extra members of classes already partially declared in
// Automobile.h (CGameLogic, CWeather) + CCustomBuildingDNPipeline
// + CTask::operator new, via asm labels.
float CalcDistanceToForbiddenTrainCrossing(CVector pos,
    CVector moveSpeed, bool a, CVector* out)
    asm("_ZN10CGameLogic36CalcDistanceToForbiddenTrainCrossingE7CVectorS0_bPS0_");
void GameLogicPassTime(uint32 minutes)
    asm("_ZN10CGameLogic8PassTimeEj");
extern uint16 WeatherRegion asm("_ZN8CWeather13WeatherRegionE");
extern float DNBalanceParam
    asm("_ZN25CCustomBuildingDNPipeline17m_fDNBalanceParamE");
void* TaskOperatorNew(std::size_t size) asm("_ZN5CTasknwEm");
extern char gString[] asm("gString"); // 0xBC0CE8
void PhysicalAddToMovingList(void* physical)
    asm("_ZN9CPhysical15AddToMovingListEv");
void PhysicalSkipPhysics(void* physical)
    asm("_ZN9CPhysical11SkipPhysicsEv");
void PhysicalApplyMoveSpeed(void* physical)
    asm("_ZN9CPhysical14ApplyMoveSpeedEv");
void PhysicalRemoveAndAdd(void* physical)
    asm("_ZN9CPhysical12RemoveAndAddEv");
void CamShake(void* camera, float duration, float x, float y,
              float z) asm("_ZN7CCamera8CamShakeEffff");
void TaskManagerSetTask(void* manager, void* task, int32 slot,
                        bool a) asm("_ZN12CTaskManager7SetTaskEP5CTaskib");
void TaskComplexCtor(void* task) asm("_ZN12CTaskComplexC2Ev");
extern char SeekEntityVtable[]
    asm("_ZTV22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorXYOffsetE");
extern char SeekCalcVtable[]
    asm("_ZTV32CEntitySeekPosCalculatorXYOffset");
extern char TheCameraStorage[] asm("TheCamera");
// CStreaming / CPopulation / CCullZones exist as partial
// classes in Automobile.h; the members Train.cpp needs are
// declared here with their original mangled names.
void StreamingLoadScene(const CVector& pos)
    asm("_ZN10CStreaming9LoadSceneERK7CVector");
void StreamingLoadAllRequestedModels(bool priorityOnly)
    asm("_ZN10CStreaming22LoadAllRequestedModelsEb");
void StreamingRequestModel(int32 model, int32 flags)
    asm("_ZN10CStreaming12RequestModelEii");
void StreamingSetModelIsDeletable(int32 model)
    asm("_ZN10CStreaming19SetModelIsDeletableEi");
void StreamingSetModelTxdIsDeletable(int32 model)
    asm("_ZN10CStreaming22SetModelTxdIsDeletableEi");
extern uint8 StreamingInfoForModel[]
    asm("_ZN10CStreaming16ms_aInfoForModelE"); // stride 0x14,
                                               // m_status @+0x10
CPed* PopulationAddPedInCar(CVehicle* vehicle, bool asDriver,
    int32 rating, int32 seat, bool mustBeMale, bool isCriminal)
    asm("_ZN11CPopulation11AddPedInCarEP8CVehiclebiibb");
void PopulationRemovePed(CPed* ped)
    asm("_ZN11CPopulation9RemovePedEP4CPed");
uint32 FindTunnelAttributesForCoors(CVector pos)
    asm("_ZN10CCullZones28FindTunnelAttributesForCoorsE7CVector");

namespace {

float DecodeLighting(uint8 lighting) {
    float low = (lighting & 0xF) * 0.5f / 15.0f;
    float high = (lighting >> 4) * 0.5f / 15.0f;
    return (1.0f - DNBalanceParam) * low + DNBalanceParam * high;
}

// CPool layout used by the pool scans (TERAMATI): objects @0,
// flag bytes @8 (sign bit = free), size @0x10. Vehicle stride
// 0xC68, ped stride 0x9C8; iteration is reverse.
} // namespace
struct TrainPoolHead {
    void* objects;
    int8* flags;
    int32 size;
};
extern TrainPoolHead* VehiclePool
    asm("_ZN6CPools15ms_pVehiclePoolE");
extern TrainPoolHead* PedPool asm("_ZN6CPools11ms_pPedPoolE");
namespace {
using PoolHead = TrainPoolHead;

template <typename T>
void ForEachPoolReverse(PoolHead* pool, std::size_t stride,
                        T&& fn) {
    if (!pool)
        return;
    for (int32 i = pool->size - 1; i >= 0; --i) {
        if (pool->flags[i] < 0)
            continue;
        void* obj = static_cast<char*>(pool->objects) +
                    static_cast<std::size_t>(i) * stride;
        if (!fn(obj))
            break;
    }
}

// Player-ped guard shared by RemoveRandomPassenger /
// AddNearbyPedAsRandomPassenger (TERAMATI inline in both):
// true when the player is driving/riding this train or has a
// leave/enter-car task targeting it.
bool PlayerBusyWithTrain(CTrain* train, CPed* player) {
    if (At<CVehicle*>(player, 0x708) == train)
        return true;
    void* intelligence = At<void*>(player, 0x538);
    void* task = intelligence ? At<void*>(intelligence, 0x20)
                              : nullptr;
    if (task) {
        // GetTaskType via vtable slot at +0x28 (TERAMATI).
        auto getTaskType = reinterpret_cast<int32 (*)(void*)>(
            At<void*>(At<void*>(task, 0), 0x28));
        int32 type = getTaskType(task);
        if ((type == 701 || type == 700) &&
            At<void*>(task, 0x18) == train)
            return true;
    }
    return false;
}

} // namespace

// TU globals (see Train.h). TotalLengthOfTrack / TrainConfigs
// are file-local in the original.
int32 NumTrackNodes[4];
CTrainNode* pTrackNodes[4];
float StationDist[6];
namespace {
float TotalLengthOfTrack[4]; // 0xCB3048
// 0x761EE8 rodata, TERAMATI values.
const int32 TrainConfigs[10][16] = {
    {537, 569, 569, 569, 569, 0},
    {538, 570, 570, 0},
    {538, 570, 570, 0},
    {537, 569, 569, 569, 0},
    {538, 570, 570, 0},
    {538, 570, 570, 570, 0},
    {537, 569, 569, 0},
    {538, 570, 570, 0},
    {449, 449, 0},
    {449, 0},
};
} // namespace

CVector CTrain::aStationCoors[6] = {
    {1741.0f, -1954.0f, 15.0f}, {1297.0f, -1898.0f, 3.0f},
    {-1945.0f, 128.0f, 29.0f},  {1434.0f, 2632.0f, 13.0f},
    {2783.0f, 1758.0f, 12.0f},  {2865.0f, 1281.0f, 12.0f},
};
bool CTrain::bHelpToSetStations;
bool CTrain::bDisableRandomTrains;
int32 CTrain::GenTrain_Status;
int32 CTrain::GenTrain_GenerationNode;
bool CTrain::GenTrain_Direction;
uint32 CTrain::GenTrain_TrainConfig;
int32 CTrain::GenTrain_Track;

// 0x69FD30. Cached in the node; a failed vertical line returns
// 0x48 and is NOT cached (quirk, TERAMATI).
uint8 CTrainNode::GetLightingFromCollision() {
    if (bLightingHasBeenCalculated)
        return lighting;
    CVector pos(CoorX * 0.125f, CoorY * 0.125f,
                CoorZ * 0.125f + 1.0f);
    CColPoint colPoint;
    CEntity* entity = nullptr;
    if (CWorld::ProcessVerticalLine(pos, -1000.0f, colPoint,
                                    entity, true, false, false,
                                    false, false, false,
                                    nullptr)) {
        lighting = colPoint.m_dataB.m_lighting;
        bLightingHasBeenCalculated = true;
        return lighting;
    }
    return 0x48;
}

// 0x69FDF8.
CTrain::CTrain(int32 modelIndex, uint8 createdBy)
    : CVehicle(createdBy) {
    std::memset(Door, 0, sizeof(Door));
    m_baseVehicleType = 6;
    m_vehicleType = 6;
    CVehicleModelInfo* modelInfo = reinterpret_cast<CVehicleModelInfo*>(
        CModelInfo::ms_modelInfoPtrs[modelIndex]);
    uint8 handlingId = static_cast<uint8>(modelInfo->m_handlingId);
    pHandling = reinterpret_cast<tHandlingData*>(
        reinterpret_cast<uintptr_t>(&mod_HandlingManager) + 0x14 +
        handlingId * sizeof(tHandlingData));
    hFlagsLocal = pHandling->hFlags;
    CVehicle::SetModelIndex(static_cast<uint32>(modelIndex));
    std::memset(m_aTrainNodes, 0, sizeof(m_aTrainNodes));
    CClumpModelInfo::FillFrameArray(
        reinterpret_cast<RpClump*>(m_pRwObject), m_aTrainNodes);
    // Doors 2/3 only; angles differ for the 570 carriage
    // (TERAMATI constants; CDoor::Init inlined).
    Door[2].m_fOpenAngle = modelIndex == 570 ? 1.25f : -1.2566371f;
    Door[2].m_fClosedAngle = modelIndex == 570 ? 0.25f : 0.0f;
    Door[2].m_nDirn = 20;
    Door[2].m_nAxis = 2;
    Door[3].m_fOpenAngle = modelIndex == 570 ? 1.25f : 1.2566371f;
    Door[3].m_fClosedAngle = modelIndex == 570 ? 0.25f : 0.0f;
    Door[3].m_nDirn = 20;
    Door[3].m_nAxis = 2;
    // (flags & 0xF858) | 0x281: bDoorsReady | bStopForStations |
    // bIsForcedToSlowDown, other bits carried (TERAMATI).
    uint16& flags = At<uint16>(this, 0x770);
    flags = static_cast<uint16>((flags & 0xF858) | 0x281);
    m_PassengersMode = EReadyToDisembark;
    m_NumPassengersOnTrain = std::rand() & 3;
    m_NumPassengersToBoard = (std::rand() & 3) + 1;
    m_pRandomPedForTrain = nullptr;
    m_nMaxPassengers = 5;
    DoorState = DOORS_CLOSED;
    TrainType = 0;
    m_nDoorTimer = CTimer::m_snTimeInMilliseconds;
    LinearSpeed = 0.0f;
    PositionOnTrack = 0.0f;
    At<uint64>(this, 0x28) |= 1; // bUsesCollision
    At<uint32>(this, 0x64) |= 0x20000; // bDontProcessCollisionOurSelves
    modelInfo->ChooseVehicleColour(m_colour1, m_colour2, m_colour3,
                                   m_colour4, 1);
    m_StopAtStationTimer = 0;
    m_fMass = pHandling->fMass;
    m_fTurnMass = pHandling->fTurnMass;
    m_vecCOM = pHandling->CentreOfMass;
    m_fElasticity = 0.05f;
    m_fBuoyancyConstant = pHandling->fBuoyancyConstant;
    float drag = pHandling->fDragCoeff;
    m_fAirResistance = drag > 0.01f ? drag * 0.5f / 1000.0f : drag;
    At<uint8>(this, 0x5A) =
        static_cast<uint8>((At<uint8>(this, 0x5A) & 7) | 0x30);
    At<uint64>(this, 0x28) |= 0x80000000ull; // bTunnelTransition
    AutoPilot.ActualSpeed = 0.0f; // orig str wzr [x19,#0x4f8]
    AutoPilot.CruiseSpeed = 0;
    uint32& physFlags = At<uint32>(this, 0x64);
    physFlags = (physFlags & ~0xCu) | 4; // bInfiniteMass
    pLinkedToForward = nullptr;
    pLinkedToBackward = nullptr;
    AudioInitialise(&m_VehicleAudioEntity, this);
}

// 0x6A0060 (D1/D2) / 0x6A0098 (D0 adds CVehicle::operator
// delete; both generated from this definition).
CTrain::~CTrain() {
    AudioTerminate(&m_VehicleAudioEntity);
}

// 0x6A00D8.
void CTrain::SetModelIndex(uint32 index) {
    CVehicle::SetModelIndex(index);
    std::memset(m_aTrainNodes, 0, sizeof(m_aTrainNodes));
    CClumpModelInfo::FillFrameArray(
        reinterpret_cast<RpClump*>(m_pRwObject), m_aTrainNodes);
}

// 0x6A0114. Passes the live position reference (TERAMATI).
bool CTrain::IsInTunnel() {
    CColPoint colPoint;
    CEntity* entity = nullptr;
    const CVector& pos = PosRef(this);
    return CWorld::ProcessVerticalLine(pos, pos.z + 100.0f,
                                       colPoint, entity, true,
                                       false, false, false, false,
                                       false, nullptr);
}

// 0x6A017C.
void CTrain::PreRender() {
    CVehicle::PreRender();
    if (m_nTrainFlags.bEngine)
        DoVehicleLights(*m_pMat, m_nModelIndex == 449 ? 5 : 0x25);
    else if (m_nTrainFlags.bCaboose)
        DoVehicleLights(*m_pMat, 0x15);
}

// 0x6A01E0. Not empty: tail-calls CVehicle::Render (TERAMATI).
void CTrain::Render() {
    CVehicle::Render();
}

// 0x6A01E4. If *nodes is already set the file is not re-read
// but lengths are still recomputed (quirk). Line reading has
// no NUL check (quirk, TERAMATI).
void CTrain::ReadAndInterpretTrackFile(char* name,
    CTrainNode** nodes, int32* numNodes, float* totalLength,
    int32 skipStations) {
    if (!*nodes) {
        char* buffer = new char[0xB530];
        CFileMgr::LoadFile(name, reinterpret_cast<uint8*>(buffer),
                           0xB530, "rb");
        const char* cursor = buffer;
        auto readLine = [&]() {
            char* out = gString;
            while (*cursor != '\n')
                *out++ = *cursor++;
            *out = '\0';
            ++cursor; // skip '\n'
        };
        readLine();
        if (std::strcmp(gString, "processed") == 0)
            readLine();
        int32 count = 0;
        std::sscanf(gString, "%d", &count);
        *numNodes = count;
        *nodes = new CTrainNode[count];
        int32 station = 0;
        for (int32 i = 0; i < count; ++i) {
            readLine();
            float x = 0, y = 0, z = 0;
            int32 flag = 0;
            std::sscanf(gString, "%f %f %f %d", &x, &y, &z, &flag);
            CTrainNode& node = (*nodes)[i];
            node.CoorX = static_cast<int16>(x * 8.0f);
            node.CoorY = static_cast<int16>(y * 8.0f);
            node.CoorZ = static_cast<int16>(z * 8.0f);
            if (skipStations == 0 && flag != 0)
                aStationCoors[station++] = CVector(x, y, z);
        }
        delete[] buffer;
    }
    float total = 0.0f;
    int32 count = *numNodes;
    for (int32 i = 0; i < count; ++i) {
        CTrainNode& node = (*nodes)[i];
        node.LengthFromStart = static_cast<uint16>(total * 3.0f);
        const CTrainNode& next = (*nodes)[(i + 1) % count];
        float dx = (next.CoorX - node.CoorX) * 0.125f;
        float dy = (next.CoorY - node.CoorY) * 0.125f;
        total += std::sqrt(dx * dx + dy * dy);
    }
    *totalLength = total;
}

// 0x6A0598. StationDist always comes from track 0 (quirk,
// TERAMATI inline FindClosestTrackNode per station).
void CTrain::InitTrains() {
    bDisableRandomTrains = false;
    GenTrain_Status = TGEN_NOTRAINPENDING;
    if (!pTrackNodes[0])
        ReadAndInterpretTrackFile(
            const_cast<char*>("data\\paths\\tracks.dat"),
            &pTrackNodes[0], &NumTrackNodes[0],
            &TotalLengthOfTrack[0], 0);
    if (!pTrackNodes[1])
        ReadAndInterpretTrackFile(
            const_cast<char*>("data\\paths\\tracks3.dat"),
            &pTrackNodes[1], &NumTrackNodes[1],
            &TotalLengthOfTrack[1], 1);
    if (!pTrackNodes[2])
        ReadAndInterpretTrackFile(
            const_cast<char*>("data\\paths\\tracks2.dat"),
            &pTrackNodes[2], &NumTrackNodes[2],
            &TotalLengthOfTrack[2], 2);
    if (!pTrackNodes[3])
        ReadAndInterpretTrackFile(
            const_cast<char*>("data\\paths\\tracks4.dat"),
            &pTrackNodes[3], &NumTrackNodes[3],
            &TotalLengthOfTrack[3], 3);
    for (int32 i = 0; i < 6; ++i) {
        int32 track = 0;
        int32 node = FindClosestTrackNode(aStationCoors[i], &track);
        StationDist[i] =
            pTrackNodes[0][node].LengthFromStart / 3.0f;
    }
}

// 0x6A08FC. Result is uninitialised in the original when no
// node exists; 0 here (BELUM TERBUKTI difference, unreachable
// with loaded tracks).
int32 CTrain::FindClosestTrackNode(CVector pos, int32* track) {
    float best = 99999.898f;
    int32 result = 0;
    for (int32 t = 0; t < 4; ++t) {
        for (int32 i = 0; i < NumTrackNodes[t]; ++i) {
            CVector nodePos = NodePos(pTrackNodes[t][i]);
            float dx = nodePos.x - pos.x;
            float dy = nodePos.y - pos.y;
            float dz = nodePos.z - pos.z;
            float dist = std::sqrt(dx * dx + dy * dy + dz * dz);
            if (dist < best) {
                best = dist;
                *track = t;
                result = i;
            }
        }
    }
    return result;
}

// 0x6A09B4.
void CTrain::Shutdown() {
    for (int32 i = 0; i < 4; ++i) {
        delete[] pTrackNodes[i];
        pTrackNodes[i] = nullptr;
    }
}

// 0x6A0A14 / 0x6A0A18 / 0x6A0A1C: bare ret on mobile.
void CTrain::UpdateTrains() {}
void ProcessTrainAnnouncements() {}
void PlayAnnouncement(uint8, uint8) {}

// 0x6A1F70.
int32 CTrain::FindNumCarriagesPulled() {
    int32 count = -1;
    for (CTrain* train = this; train;
         train = train->pLinkedToBackward)
        ++count;
    return count;
}

// 0x6A1F88. Returns true when a station is within 5 units
// ahead (in travel direction).
bool CTrain::FindMaximumSpeedToStopAtStations(float* speed) {
    *speed = 50.0f;
    if (TrainType != 0)
        return false;
    float offset = m_nTrainFlags.bDirection ? 40.0f : -40.0f;
    float total = TotalLengthOfTrack[0];
    float closest = 10000.0f;
    for (int32 i = 0; i < 6; ++i) {
        float d = StationDist[i] - PositionOnTrack + offset;
        while (d > total * 0.5f)
            d -= total;
        while (d < -total * 0.5f)
            d += total;
        if (m_nTrainFlags.bDirection) {
            if (d > 0.0f && d < closest)
                closest = d;
        } else {
            if (d < 0.0f && -d < closest)
                closest = -d;
        }
    }
    if (closest < 500.0f)
        *speed = 50.0f - ((500.0f - closest) / 500.0f) * 50.0f;
    else
        *speed = 100000.0f;
    return closest < 5.0f;
}

// 0x6A2A28. Component -> door mapping (jump table TERAMATI);
// forwards to the virtual eDoors overload.
float CTrain::GetDooorAngleOpenRatio(uint32 door) const {
    switch (door) {
    case 8: return GetDooorAngleOpenRatio(FRONT_RIGHT_DOOR);
    case 9: return GetDooorAngleOpenRatio(REAR_RIGHT_DOOR);
    case 10: return GetDooorAngleOpenRatio(FRONT_LEFT_DOOR);
    case 11: return GetDooorAngleOpenRatio(REAR_LEFT_DOOR);
    default: return 0.0f;
    }
}

// 0x6A2A90. No bounds check (quirk).
float CTrain::GetDooorAngleOpenRatio(eDoors door) const {
    return Door[door].GetAngleOpenRatio();
}

namespace {

// CEventSoundQuiet built inline (same pattern as
// Automobile.cpp AddSoundQuietEvent; dedupe note in Train.h).
struct EventSoundQuiet {
    alignas(8) uint8 m_pad[0x38];
};
} // namespace
void EventEditableResponseCtor(void* event)
    asm("_ZN22CEventEditableResponseC2Ev");
void EventEditableResponseDtor(void* event)
    asm("_ZN22CEventEditableResponseD2Ev");
extern char EventSoundQuietVtable[] asm("_ZTV16CEventSoundQuiet");
namespace {

void AddSoundQuietEvent(CPed* ped, float volume) {
    EventSoundQuiet event;
    EventEditableResponseCtor(&event);
    At<void*>(&event, 0x00) = EventSoundQuietVtable + 0x10;
    At<CPed*>(&event, 0x18) = ped;
    At<float>(&event, 0x20) = volume;
    At<int32>(&event, 0x24) = -1;
    At<uint32>(&event, 0x28) = 0;
    At<uint64>(&event, 0x2C) = 0;
    ped->RegisterReference(
        reinterpret_cast<CEntity**>(&At<CPed*>(&event, 0x18)));
    if (At<int32>(&event, 0x24) == -1) {
        At<uint32>(&event, 0x24) = CTimer::m_snTimeInMilliseconds;
        At<CVector>(&event, 0x28) = ped->GetPosition();
    }
    GetEventGlobalGroup()->Add(
        *reinterpret_cast<CEvent*>(&event), false);
    if (At<CPed*>(&event, 0x18))
        At<CPed*>(&event, 0x18)->CleanUpOldReference(
            reinterpret_cast<CEntity**>(&At<CPed*>(&event, 0x18)));
    At<void*>(&event, 0x00) = EventSoundQuietVtable + 0x10;
    EventEditableResponseDtor(&event);
}

} // namespace

// 0x6A2AA0. Only doors 2/3 (frames 1/2); the 570 carriage
// slides its door frame along Y instead of rotating.
void CTrain::OpenDoor(CPed* ped, int32, eDoors door, float ratio,
                      bool) {
    if (door != FRONT_LEFT_DOOR && door != FRONT_RIGHT_DOOR)
        return;
    RwFrame* frame = m_aTrainNodes[door == FRONT_LEFT_DOOR ? 1 : 2];
    if (!frame)
        return;
    CMatrix matrix(&frame->modelling, false);
    CVector translation(matrix.tx, matrix.ty, matrix.tz);
    if (Door[door].IsClosed()) {
        RwFrameForAllObjects(frame,
                             CVehicleModelInfo::ClearAtomicFlagCB,
                             reinterpret_cast<void*>(0x400));
        Door[door].Open(ratio);
        if (Door[door].m_fAngle != Door[door].m_fClosedAngle) {
            RwFrameForAllObjects(
                frame, CVehicleModelInfo::SetAtomicFlagCB,
                reinterpret_cast<void*>(0x400));
            if (ped)
                AddSoundQuietEvent(ped, 60.0f);
        }
    } else {
        Door[door].Open(ratio);
        if (ped && ratio == 0.0f)
            AddSoundQuietEvent(ped, 120.0f);
    }
    if (m_nModelIndex == 570) {
        float y = Door[door].m_fClosedAngle +
                  (Door[door].m_fOpenAngle -
                   Door[door].m_fClosedAngle) * ratio;
        matrix.SetTranslate(translation.x, y, translation.z);
    } else {
        CVector rotation(0.0f, 0.0f, 0.0f);
        (&rotation.x)[Door[door].m_nAxis] = Door[door].m_fAngle;
        matrix.SetRotate(rotation.x, rotation.y, rotation.z);
        matrix.tx += translation.x;
        matrix.ty += translation.y;
        matrix.tz += translation.z;
    }
    matrix.UpdateRW();
}

// 0x6A2D88. *out untouched when no segment matches (quirk).
void CTrain::FindCoorsFromPositionOnTrack(float pos, int32 track,
                                          CVector* out) {
    int32 count = NumTrackNodes[track];
    for (int32 i = 1; i <= count; ++i) {
        const CTrainNode& prev = pTrackNodes[track][i - 1];
        const CTrainNode& next = pTrackNodes[track][i % count];
        float s1 = pos - prev.LengthFromStart / 3.0f;
        if (s1 < 0.0f)
            continue;
        float s2 = next.LengthFromStart / 3.0f - pos;
        if (s2 < 0.0f)
            continue;
        CVector a = NodePos(prev);
        CVector b = NodePos(next);
        float denom = s1 + s2;
        out->x = (a.x * s2 + b.x * s1) / denom;
        out->y = (a.y * s2 + b.y * s1) / denom;
        out->z = (a.z * s2 + b.z * s1) / denom;
        return;
    }
}

namespace {

// Shared body of TrainHitStuff / MarkSurrounding... (inlined
// in the latter, TERAMATI): flag every listed entity with
// bTrainForceCol — stored even on non-physicals (quirk) — and
// wake magnocrane objects.
void TrainHitList(void* head, CEntity* entity) {
    struct Node {
        CEntity* item;
        Node* next;
    };
    for (Node* node = static_cast<Node*>(head); node;
         node = node->next) {
        CEntity* item = node->item;
        if (item == entity)
            continue;
        At<uint32>(item, 0x64) |= 0x800; // bTrainForceCol
        if ((At<uint8>(item, 0x5A) & 7) != 4)
            continue;
        if (!(At<uint64>(item, 0x28) & 0x40004))
            continue;
        int16 model = At<int16>(item, 0x32);
        if (model != static_cast<int16>(MI_OBJECTFORMAGNOCRANE1) &&
            model != static_cast<int16>(MI_OBJECTFORMAGNOCRANE2) &&
            model != static_cast<int16>(MI_OBJECTFORMAGNOCRANE3))
            continue;
        item->SetIsStatic(false);
        PhysicalAddToMovingList(item);
        At<uint8>(item, 0xE8) = 0; // m_nNoOfStaticFrames
    }
}

} // namespace

// 0x6A2EB0.
void TrainHitStuff(CPtrList& list, CEntity* entity) {
    TrainHitList(list.m_pHead, entity);
}

// 0x6A26DC. Sector scan over the repeat sectors (stride 0x18,
// three lists each; onlyVehicles restricts to the first).
void MarkSurroundingEntitiesForCollisionWithTrain(CVector pos,
    float radius, CEntity* entity, bool onlyVehicles) {
    auto sectorIndex = [](float v) {
        return static_cast<int32>(std::floor(v / 50.0f + 60.0f));
    };
    int32 xMin = sectorIndex(pos.x - radius);
    int32 xMax = sectorIndex(pos.x + radius);
    int32 yMin = sectorIndex(pos.y - radius);
    int32 yMax = sectorIndex(pos.y + radius);
    if (xMin < 0) xMin = 0;
    if (yMin < 0) yMin = 0;
    if (xMax > 119) xMax = 119;
    if (yMax > 119) yMax = 119;
    if (CWorld::ms_nCurrentScanCode == 0xFFFF) {
        CWorld::ClearScanCodes();
        CWorld::ms_nCurrentScanCode = 1;
    } else {
        ++CWorld::ms_nCurrentScanCode;
    }
    for (int32 y = yMin; y <= yMax; ++y) {
        for (int32 x = xMin; x <= xMax; ++x) {
            int32 repeat = ((y & 0xF) << 4) | (x & 0xF);
            uint8* sector = CWorld::ms_aRepeatSectors +
                            repeat * 0x18;
            TrainHitList(At<void*>(sector, 0), entity);
            if (!onlyVehicles) {
                TrainHitList(At<void*>(sector, 8), entity);
                TrainHitList(At<void*>(sector, 0x10), entity);
            }
        }
    }
}

// 0x6A2F7C / 0x6A2F80 / 0x6A2F84: bare ret on mobile.
void CTrain::OpenTrainDoor(float) {}
void CTrain::AddPassenger(CPed*) {}
void CTrain::RemovePassenger(CPed*) {}

// 0x6A2F88.
bool CTrain::FindSideStationIsOn() {
    return m_nTrainFlags.bDirection;
}

// 0x6A2F94.
void CTrain::DisableRandomTrains(bool disable) {
    bDisableRandomTrains = disable;
}

// 0x6A208C.
void CTrain::RemoveRandomPassenger() {
    CPed* player = FindPlayerPed(-1);
    if (PlayerBusyWithTrain(this, player))
        return;
    if ((At<uint8>(player, 0x585) & 1) &&
        At<CVehicle*>(player, 0x708) == this) {
        bool direction = m_nTrainFlags.bDirection;
        if (!((direction && pDriver != player) ||
              (!direction && pDriver == player)))
            return;
    }
    if (m_NumPassengersOnTrain == 0)
        return;
    if (m_pRandomPedForTrain) {
        if (At<uint8>(m_pRandomPedForTrain, 0x585) & 1)
            return;
        m_pRandomPedForTrain->CleanUpOldReference(
            reinterpret_cast<CEntity**>(&m_pRandomPedForTrain));
        m_pRandomPedForTrain = nullptr;
    }
    bool side = !m_nTrainFlags.bDirection;
    int32 seat = static_cast<int32>(
        (std::rand() & 0xFFFF) / 65536.0f * 12.0f);
    if (seat > 11)
        seat = 11;
    int32 arg = (std::rand() & 0xFFFC) < 100 ? 25 : seat;
    CPed* ped = PopulationAddPedInCar(this, side, arg, 0,
                                         false, false);
    if (!ped)
        return;
    At<uint64>(ped, 0x58C) |= 1ull << 62;
    m_pRandomPedForTrain = ped;
    m_NumPassengersOnTrain = m_NumPassengersOnTrain - 1;
    ped->RegisterReference(
        reinterpret_cast<CEntity**>(&m_pRandomPedForTrain));
    void* task = TaskOperatorNew(0x30);
    new (task) CTaskComplexLeaveCarAndWander(this, 0, 0, true);
    void* taskManager = static_cast<char*>(At<void*>(ped, 0x538)) + 8;
    TaskManagerSetTask(taskManager, task, 3, false);
}

// 0x6A2250.
void CTrain::AddNearbyPedAsRandomPassenger() {
    CPed* player = FindPlayerPed(-1);
    if (PlayerBusyWithTrain(this, player))
        return;
    if (m_NumPassengersOnTrain == m_NumPassengersToBoard)
        return;
    if (m_pRandomPedForTrain) {
        CPed* ped = m_pRandomPedForTrain;
        bool flagA = At<uint64>(ped, 0x584) & 0x100;
        bool flagB = At<uint64>(ped, 0x58C) & (1ull << 62);
        if (flagA && flagB)
            return;
        if (!flagA)
            return;
        void* intelligence = At<void*>(ped, 0x538);
        if (reinterpret_cast<CPedIntelligence*>(intelligence)
                ->FindTaskByType(707))
            return;
        ped->CleanUpOldReference(
            reinterpret_cast<CEntity**>(&m_pRandomPedForTrain));
        if (At<CVehicle*>(ped, 0x708) == this)
            PopulationRemovePed(ped);
        m_pRandomPedForTrain = nullptr;
    }
    // Nearest eligible ped on the boarding side (pool scan
    // reverse, filters TERAMATI; offsets into CPed stand-in).
    const CVector& trainPos = PosRef(this);
    CVector right(m_pMat->xx, m_pMat->yx, m_pMat->zx);
    float trainSide = trainPos.x * right.x + trainPos.y * right.y +
                      trainPos.z * right.z;
    CPed* bestPed = nullptr;
    float bestDist = 999999.0f;
    ForEachPoolReverse(PedPool, 0x9C8, [&](void* obj) {
        CPed* ped = static_cast<CPed*>(obj);
        if (At<uint8>(ped, 0x548) != 1)
            return true;
        if (CPedGroups::GetPedsGroup(ped))
            return true;
        if (At<void*>(ped, 0x540))
            return true;
        if (At<int32>(ped, 0x720) == 6)
            return true;
        if ((At<uint64>(ped, 0x584) & 0x100) ||
            (At<uint64>(ped, 0x58C) & (1ull << 62)))
            return true;
        if (static_cast<uint32>(At<int32>(ped, 0x54C) - 54) < 4)
            return true;
        void* intelligence = At<void*>(ped, 0x538);
        if (reinterpret_cast<CPedIntelligence*>(intelligence)
                ->FindTaskByType(700))
            return true;
        const CVector& pedPos = PosRef(ped);
        float dx = pedPos.x - trainPos.x;
        float dy = pedPos.y - trainPos.y;
        float dist2 = dx * dx + dy * dy;
        if (dist2 > 625.0f)
            return true;
        float side = pedPos.x * right.x + pedPos.y * right.y +
                     pedPos.z * right.z - trainSide;
        if (m_nTrainFlags.bDirection ? side < 0.0f : side > 0.0f)
            return true;
        if (dist2 < bestDist) {
            bestDist = dist2;
            bestPed = ped;
        }
        return true;
    });
    if (!bestPed)
        return;
    CVector doorPos;
    int32 doorIndex = 0;
    CCarEnterExit::GetNearestCarDoor(*bestPed, *this, doorPos,
                                     doorIndex);
    CMatrix inverse;
    Invert(*m_pMat, inverse);
    CVector local = inverse * doorPos;
    CVector offset = local;
    if (m_nTrainFlags.bDirection) {
        offset.x += right.x;
        offset.y += right.y;
        offset.z += right.z;
    } else {
        offset.x -= right.x;
        offset.y -= right.y;
        offset.z -= right.z;
    }
    // CTaskComplexSeekEntity<...> built inline (0x70 bytes,
    // field values TERAMATI).
    void* seek = TaskOperatorNew(0x70);
    std::memset(seek, 0, 0x70);
    TaskComplexCtor(seek);
    At<void*>(seek, 0x00) = SeekEntityVtable + 0x10;
    At<CTrain*>(seek, 0x18) = this;
    At<int32>(seek, 0x20) = 50000;
    At<float>(seek, 0x24) = 0.25f;
    At<float>(seek, 0x28) = 1.0f;
    At<float>(seek, 0x2C) = 2.0f;
    At<float>(seek, 0x30) = 0.0f;
    At<float>(seek, 0x34) = 2.0f;
    At<void*>(seek, 0x50) = SeekCalcVtable + 0x10;
    At<float>(seek, 0x58) = offset.x;
    At<float>(seek, 0x5C) = offset.y;
    At<float>(seek, 0x60) = offset.z;
    At<int32>(seek, 0x68) = 7;
    At<uint8>(seek, 0x6C) =
        static_cast<uint8>((At<uint8>(seek, 0x6C) & 0xF0) | 3);
    RegisterReference(reinterpret_cast<CEntity**>(
        &At<CTrain*>(seek, 0x18)));
    void* sequence = TaskOperatorNew(0x70);
    new (sequence) CTaskComplexSequence();
    reinterpret_cast<CTaskComplexSequence*>(sequence)
        ->AddTask(reinterpret_cast<CTask*>(seek));
    void* enter = TaskOperatorNew(0x70);
    if (m_nTrainFlags.bDirection)
        new (enter) CTaskComplexEnterCarAsPassenger(this, 0, false);
    else
        new (enter) CTaskComplexEnterCarAsDriver(this);
    reinterpret_cast<CTaskComplexSequence*>(sequence)
        ->AddTask(reinterpret_cast<CTask*>(enter));
    void* taskManager =
        static_cast<char*>(At<void*>(bestPed, 0x538)) + 8;
    TaskManagerSetTask(taskManager, sequence, 3, false);
    m_pRandomPedForTrain = bestPed;
    m_NumPassengersOnTrain = m_NumPassengersOnTrain + 1;
    bestPed->RegisterReference(
        reinterpret_cast<CEntity**>(&m_pRandomPedForTrain));
}

// 0x6A2FA8. *outFirst is dereferenced without a null check at
// the end (quirk, TERAMATI).
void CTrain::CreateMissionTrain(CVector pos, bool direction,
    uint32 trainType, CTrain** outFirst, CTrain** outLast,
    int32 node, int32 track, bool isMission) {
    if (node < 0)
        node = FindClosestTrackNode(pos, &track);
    float posOnTrack =
        pTrackNodes[track][node].LengthFromStart / 3.0f;
    const int32* config = TrainConfigs[trainType];
    CTrain* trains[16];
    int32 count = 0;
    CTrain* prev = nullptr;
    for (int32 i = 0; config[i] != 0; ++i) {
        int32 model = config[i];
        void* memory = CVehicle::operator new(sizeof(CTrain));
        CTrain* train = ::new (memory) CTrain(model, 4);
        train->m_pMat->SetTranslate(0.0f, 0.0f, 0.0f);
        At<uint8>(train, 0x5A) = static_cast<uint8>(
            (At<uint8>(train, 0x5A) & 7) | 0x20);
        At<uint64>(train, 0x568) |= 8; // bIsLocked
        uint16& flags = At<uint16>(train, 0x770);
        flags = static_cast<uint16>(
            (flags & ~0x60) | (direction ? 0x40 : 0) |
            (isMission ? 0x20 : 0));
        train->CurrentNode = static_cast<uint16>(node);
        train->PositionOnTrack = posOnTrack;
        train->TrainType = static_cast<uint8>(track);
        if (isMission)
            flags = static_cast<uint16>(flags & ~0x80);
        if (!prev) {
            if (isMission) {
                PosRef(train) = pos;
                train->FindPositionOnTrackFromCoors();
                posOnTrack = train->PositionOnTrack;
            }
            train->OffsetFromLeader = 0.0f;
            trains[count++] = train;
            flags = static_cast<uint16>(flags | 0x8); // bEngine
            if (outFirst)
                *outFirst = train;
        } else {
            CTrain* ref = direction ? train : prev;
            CColModel* col = ModelInfo(ref)->m_pColModel;
            float length = col->m_boxBound.m_vecMax.y -
                           col->m_boxBound.m_vecMin.y;
            if (direction) {
                train->OffsetFromLeader = -length;
                posOnTrack -= length;
            } else {
                train->OffsetFromLeader = length;
                posOnTrack += length;
            }
            train->PositionOnTrack = posOnTrack;
            trains[count++] = train;
            flags = static_cast<uint16>(flags & ~0x8);
            At<uint64>(train, 0x568) |= 0x20000;
            At<uint16>(prev, 0x770) = static_cast<uint16>(
                At<uint16>(prev, 0x770) & ~0x10); // ~bCaboose
        }
        flags = static_cast<uint16>(flags | 0x10); // bCaboose
        if (outLast)
            *outLast = train;
        train->pLinkedToForward = prev;
        if (prev) {
            prev->RegisterReference(reinterpret_cast<CEntity**>(
                &train->pLinkedToForward));
            train->RegisterReference(reinterpret_cast<CEntity**>(
                &prev->pLinkedToBackward));
            prev->pLinkedToBackward = train;
        }
        train->pLinkedToBackward = nullptr;
        train->ProcessControl();
        prev = train;
    }
    for (int32 i = count - 1; i >= 0; --i) {
        CWorld::Remove(trains[i]);
        CWorld::Add(trains[i]);
    }
    CTrain* first = *outFirst; // no null check (quirk)
    if (first->m_nModelIndex != 449) {
        PopulationAddPedInCar(first, true, -1, 0, false, false);
        if (first->pDriver) {
            void* intelligence = At<void*>(first->pDriver, 0x538);
            reinterpret_cast<CPedIntelligence*>(intelligence)
                ->SetPedDecisionMakerType(6);
        }
    }
    bool hasPassengerCarriage = false;
    for (int32 i = 0; i < count; ++i)
        if (trains[i]->m_nModelIndex == 538)
            hasPassengerCarriage = true;
    for (int32 i = 0; i < count; ++i)
        trains[i]->m_nTrainFlags.bHasPassengerCarriages =
            hasPassengerCarriage;
}

// 0x6A3400. Lighting is interpolated for every scanned segment
// (inlined GetLightingFromCollision, TERAMATI); the z term of
// the distance is zero (quirk). PositionOnTrack is untouched
// when no segment is close enough.
void CTrain::FindPositionOnTrackFromCoors() {
    int32 track = TrainType;
    int32 count = NumTrackNodes[track];
    const CVector& pos = PosRef(this);
    for (int32 i = 0; i < count; ++i) {
        const CTrainNode& nodeA = pTrackNodes[track][i];
        const CTrainNode& nodeB =
            pTrackNodes[track][(i + 1) % count];
        CVector a = NodePos(nodeA);
        CVector b = NodePos(nodeB);
        float abx = b.x - a.x;
        float aby = b.y - a.y;
        float denom = abx * abx + aby * aby;
        float t = ((pos.x - a.x) * abx + (pos.y - a.y) * aby) /
                  denom;
        if (t <= 0.001f || t >= 1.001f) {
            // still updates lighting below in the original only
            // for in-range t; skip otherwise
            if (t <= 0.001f || t >= 1.001f)
                continue;
        }
        float closestX = a.x + t * abx;
        float closestY = a.y + t * aby;
        float dx = pos.x - closestX;
        float dy = pos.y - closestY;
        float dist = std::sqrt(dx * dx + dy * dy);
        float lightA = DecodeLighting(
            const_cast<CTrainNode&>(nodeA)
                .GetLightingFromCollision());
        float lightB = DecodeLighting(
            const_cast<CTrainNode&>(nodeB)
                .GetLightingFromCollision());
        m_lightingFromCollision = lightA + t * (lightB - lightA);
        if (dist >= 3.0f)
            continue;
        float lenA = nodeA.LengthFromStart / 3.0f;
        float lenB = nodeB.LengthFromStart / 3.0f;
        CColModel* col = ModelInfo(this)->m_pColModel;
        float modelLength = col->m_boxBound.m_vecMax.y -
                            col->m_boxBound.m_vecMin.y;
        PositionOnTrack =
            lenA + t * (lenB - lenA) - 0.5f * modelLength;
        if (PositionOnTrack < 0.0f)
            PositionOnTrack += TotalLengthOfTrack[track];
        float speed = std::sqrt(m_vecMoveSpeed.x * m_vecMoveSpeed.x +
                                m_vecMoveSpeed.y * m_vecMoveSpeed.y +
                                m_vecMoveSpeed.z * m_vecMoveSpeed.z);
        float dot = m_vecMoveSpeed.x * abx + m_vecMoveSpeed.y * aby;
        if (static_cast<bool>(m_nTrainFlags.bDirection) ==
            (dot > 0.0f))
            speed = -speed;
        LinearSpeed = speed;
        return;
    }
}

namespace {

// Vehicle-pool scan shared by the remove/release/nearest
// functions: reverse order, trains only (m_vehicleType == 6
// at 0x738; RemoveMissionTrains checks m_baseVehicleType at
// 0x734 — same value, TERAMATI per function).
template <typename T>
void ForEachTrain(int32 typeOffset, T&& fn) {
    ForEachPoolReverse(VehiclePool, 0xC68, [&](void* obj) {
        if (At<int32>(obj, typeOffset) != 6)
            return true;
        return fn(static_cast<CTrain*>(obj));
    });
}

void RemoveAndDelete(CTrain* train) {
    CWorld::Remove(train);
    delete train;
}

} // namespace

// 0x6A3860.
void CTrain::RemoveMissionTrains() {
    CVehicle* playerVehicle = FindPlayerVehicle(-1, false);
    ForEachTrain(0x734, [&](CTrain* train) {
        if (train != playerVehicle &&
            train->m_nTrainFlags.bMissionTrain)
            RemoveAndDelete(train);
        return true;
    });
}

// 0x6A391C.
void CTrain::RemoveOneMissionTrain(CTrain* train) {
    while (train) {
        CTrain* next = train->pLinkedToBackward;
        RemoveAndDelete(train);
        train = next;
    }
}

// 0x6A3960. A train whose whole chain contains the player
// vehicle is kept; otherwise only the train itself is deleted
// (chain mates are reached by the pool scan).
void CTrain::RemoveAllTrains() {
    CVehicle* playerVehicle = FindPlayerVehicle(-1, false);
    ForEachTrain(0x738, [&](CTrain* train) {
        bool keep = false;
        for (CTrain* t = FindEngine(train); t;
             t = t->pLinkedToBackward)
            if (t == playerVehicle)
                keep = true;
        if (!keep)
            RemoveAndDelete(train);
        return true;
    });
}

// 0x6A3A3C.
void CTrain::ReleaseMissionTrains() {
    CVehicle* playerVehicle = FindPlayerVehicle(-1, false);
    ForEachTrain(0x738, [&](CTrain* train) {
        if (train != playerVehicle)
            train->m_nTrainFlags.bMissionTrain = false;
        return true;
    });
}

// 0x6A3AF4.
void CTrain::ReleaseOneMissionTrain(CTrain* train) {
    for (; train; train = train->pLinkedToBackward)
        train->m_nTrainFlags.bMissionTrain = false;
}

// 0x6A3B14.
void CTrain::SetTrainSpeed(CTrain* train, float speed) {
    train->LinearSpeed = speed / 50.0f;
    if (!train->m_nTrainFlags.bDirection)
        train->LinearSpeed = -train->LinearSpeed;
}

// 0x6A3B38.
void CTrain::SetTrainCruiseSpeed(CTrain* train, float speed) {
    train->AutoPilot.CruiseSpeed =
        static_cast<uint8>(static_cast<int32>(speed));
}

// 0x6A3B44.
CTrain* CTrain::FindCaboose(CTrain* train) {
    while (train->pLinkedToBackward)
        train = train->pLinkedToBackward;
    return train;
}

// 0x6A3B58.
CTrain* CTrain::FindEngine(CTrain* train) {
    while (train->pLinkedToForward)
        train = train->pLinkedToForward;
    return train;
}

// 0x6A3B6C. Counter is uint8 and wraps (quirk).
CTrain* CTrain::FindCarriage(CTrain* train, uint8 carriage) {
    uint8 count = 0;
    while (train && count != carriage) {
        train = train->pLinkedToBackward;
        ++count;
    }
    return train;
}

// 0x6A4580.
bool CTrain::IsRoomForPedToLeaveCar(uint32, CVector*) {
    return true;
}

// 0x6A4588. mustBeMain is tested after the distance, so a
// nearer non-engine does not update the best distance
// (TERAMATI order).
CTrain* CTrain::FindNearestTrain(CVector pos,
                                 bool mustBeMain) {
    CTrain* best = nullptr;
    float bestDist = 10000000.0f;
    ForEachTrain(0x738, [&](CTrain* train) {
        float dist = DistXY(PosRef(train), pos);
        if (dist < bestDist) {
            if (!mustBeMain || train->m_nTrainFlags.bEngine) {
                bestDist = dist;
                best = train;
            }
        }
        return true;
    });
    return best;
}

// 0x6A466C.
void CTrain::SetNewTrainPosition(CTrain* train,
                                 CVector pos) {
    PosRef(train) = pos;
    train->FindPositionOnTrackFromCoors();
}

// 0x6A4698.
void CTrain::Teleport(CVector pos, uint8 resetRotation) {
    CWorld::Remove(this);
    if (m_pMat) {
        CVector old(m_pMat->tx, m_pMat->ty, m_pMat->tz);
        if (resetRotation) {
            m_pMat->SetRotate(0.0f, 0.0f, 0.0f);
            m_pMat->tx += old.x;
            m_pMat->ty += old.y;
            m_pMat->tz += old.z;
        }
        m_pMat->tx = pos.x;
        m_pMat->ty = pos.y;
        m_pMat->tz = pos.z;
    } else {
        m_transform.m_translate = pos;
        if (resetRotation)
            m_transform.m_heading = 0.0f;
    }
    m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
    m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
    CWorld::Add(this);
}

namespace {

// Next station in travel direction (inlined in the three
// station functions, TERAMATI): first StationDist ahead,
// stepped back when travelling backwards, and skipped when
// within 100 units.
int32 NextStation(bool direction, float pos) {
    int32 station = 0;
    while (station < 6 && StationDist[station] <= pos)
        ++station;
    if (station == 6)
        station = 0;
    if (!direction)
        station = station == 0 ? 5 : station - 1;
    float diff = pos - StationDist[station];
    if (diff < 0.0f)
        diff = -diff;
    if (diff < 100.0f) {
        station += direction ? 1 : -1;
        if (station > 5)
            station = 0;
        if (station < 0)
            station = 5;
    }
    return station;
}

} // namespace

// 0x6A48A0.
void CTrain::FindNextStationPositionInDirection(bool direction,
    float pos, float* dist, int32* station) {
    int32 next = NextStation(direction, pos);
    *station = next;
    *dist = StationDist[next];
}

// 0x6A4764.
bool CTrain::IsNextStationAllowed(CTrain* train) {
    CTrain* engine = FindEngine(train);
    int32 station = NextStation(engine->m_nTrainFlags.bDirection,
                                engine->PositionOnTrack);
    return CStats::GetStatValue(181) + 1.0f >=
           CTheZones::GetLevelFromPosition(&aStationCoors[station]);
}

// 0x6A4990.
void CTrain::SkipToNextAllowedStation(CTrain* train) {
    CTrain* engine = FindEngine(train);
    bool direction = engine->m_nTrainFlags.bDirection;
    float pos = engine->PositionOnTrack;
    int32 station;
    do {
        station = NextStation(direction, pos);
        pos = StationDist[station];
    } while (CStats::GetStatValue(181) + 1.0f <
             CTheZones::GetLevelFromPosition(
                 &aStationCoors[station]));
    engine->PositionOnTrack =
        StationDist[station] + (direction ? -20.0f : 20.0f);
    engine->LinearSpeed = direction ? 0.1f : -0.1f;
    StreamingLoadScene(aStationCoors[station]);
    StreamingLoadAllRequestedModels(false);
    float dist = DistXY(PosRef(engine), aStationCoors[station]);
    GameLogicPassTime(
        static_cast<uint32>(dist / 20.0f + 23.0f));
}

// 0x6A0A20.
void CTrain::ProcessControl() {
    At<uint64>(this, 0x568) &= ~0x2000ull; // vehicle flag bit 13
    AudioService(&m_VehicleAudioEntity);
    if (gbModelViewer)
        return;
    CVector oldPos = PosRef(this);
    float oldHeading = m_pMat ? std::atan2(-m_pMat->xy, m_pMat->yy)
                              : m_transform.m_heading;
    float timeStep = CTimer::ms_fTimeStep;

    if (m_nTrainFlags.bDerailed) {
        // Derailed: plain physical control + buoyancy, with a
        // static-frame sleep check (threshold tables TERAMATI;
        // index 1 when m_info byte < 8).
        if (!(At<uint8>(this, 0x28) & 0x10)) { // !bIsStatic
            m_vecAverageMoveSpeed.x =
                (m_vecAverageMoveSpeed.x + m_vecMoveSpeed.x) * 0.5f;
            m_vecAverageMoveSpeed.y =
                (m_vecAverageMoveSpeed.y + m_vecMoveSpeed.y) * 0.5f;
            m_vecAverageMoveSpeed.z =
                (m_vecAverageMoveSpeed.z + m_vecMoveSpeed.z) * 0.5f;
            m_vecAverageTurnSpeed.x =
                (m_vecAverageTurnSpeed.x + m_vecTurnSpeed.x) * 0.5f;
            m_vecAverageTurnSpeed.y =
                (m_vecAverageTurnSpeed.y + m_vecTurnSpeed.y) * 0.5f;
            m_vecAverageTurnSpeed.z =
                (m_vecAverageTurnSpeed.z + m_vecTurnSpeed.z) * 0.5f;
            int32 idx = At<uint8>(this, 0x5A) < 8 ? 1 : 0;
            static const float kMove[2] = {0.006f, 0.003f};
            static const float kTurn[2] = {0.0015f, 0.0009f};
            static const float kDist[2] = {0.015f, 0.005f};
            float avgMove2 =
                m_vecAverageMoveSpeed.x * m_vecAverageMoveSpeed.x +
                m_vecAverageMoveSpeed.y * m_vecAverageMoveSpeed.y +
                m_vecAverageMoveSpeed.z * m_vecAverageMoveSpeed.z;
            float avgTurn2 =
                m_vecAverageTurnSpeed.x * m_vecAverageTurnSpeed.x +
                m_vecAverageTurnSpeed.y * m_vecAverageTurnSpeed.y +
                m_vecAverageTurnSpeed.z * m_vecAverageTurnSpeed.z;
            float moveLimit = kMove[idx] * timeStep;
            float turnLimit = kTurn[idx] * timeStep;
            bool still = avgMove2 <= moveLimit * moveLimit &&
                         avgTurn2 <= turnLimit * turnLimit &&
                         m_fTrueDistanceTravelled < kDist[idx] &&
                         !(m_fDamageImpulseMagnitude > 0.0f &&
                           m_pDamageEntity &&
                           (At<uint8>(m_pDamageEntity, 0x5A) & 7) ==
                               3);
            if (still) {
                m_nNoOfStaticFrames =
                    static_cast<uint8>(m_nNoOfStaticFrames + 1);
                if (m_nNoOfStaticFrames >= 11 &&
                    !CCarCtrl::MapCouldMoveInThisArea(oldPos.x,
                                                      oldPos.y)) {
                    if (m_nNoOfStaticFrames >= 11)
                        m_nNoOfStaticFrames = 10;
                    m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
                    m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
                    PhysicalSkipPhysics(this);
                    return;
                }
            } else {
                m_nNoOfStaticFrames = 0;
            }
        }
        CPhysical::ProcessControl();
        CVector point, force;
        if (!mod_Buoyancy.ProcessBuoyancy(this, m_fBuoyancyConstant,
                                          &point, &force))
            return;
        At<uint32>(this, 0x64) |= 0x8000000; // bForceFullWaterCheck
        float factor = std::pow(
            1.0f + 0.05f * force.z /
                       (m_fMass * -0.008f *
                        (timeStep > 0.01f ? timeStep : 0.01f)),
            1.0f);
        m_vecMoveSpeed.x *= factor;
        m_vecMoveSpeed.y *= factor;
        m_vecMoveSpeed.z *= factor;
        m_vecTurnSpeed.x *= factor;
        m_vecTurnSpeed.y *= factor;
        m_vecTurnSpeed.z *= factor;
        ApplyMoveForce(force);
        ApplyTurnForce(force, point);
        return;
    }

    CTrainNode* nodes = pTrackNodes[TrainType];
    float totalLength = TotalLengthOfTrack[TrainType];
    int32 numNodes = NumTrackNodes[TrainType];

    if (!m_nTrainFlags.bEngine) {
        if (pLinkedToForward) {
            LinearSpeed = pLinkedToForward->LinearSpeed;
            PositionOnTrack = pLinkedToForward->PositionOnTrack +
                              OffsetFromLeader;
        } else {
            LinearSpeed *= std::pow(0.99f, timeStep);
            PositionOnTrack += timeStep * LinearSpeed;
        }
        // Passenger boarding state machine, only on a stopped
        // non-mission 570 carriage (flags & 0xB == 3).
        if ((At<uint16>(this, 0x770) & 0xB) == 3 &&
            !m_nTrainFlags.bMissionTrain && m_nModelIndex == 570) {
            switch (m_PassengersMode) {
            case EReadyToDisembark: {
                CPed* player = FindPlayerPed(-1);
                m_NumPassengersOnTrain =
                    At<CVehicle*>(player, 0x708) == this
                        ? 0
                        : (std::rand() & 3) + 1;
                m_PassengersMode = EDisembarking;
                [[fallthrough]];
            }
            case EDisembarking:
                RemoveRandomPassenger();
                if (m_NumPassengersOnTrain == 0)
                    m_PassengersMode = EReadyToBoard;
                else
                    break;
                [[fallthrough]];
            case EReadyToBoard: {
                CPed* player = FindPlayerPed(-1);
                m_NumPassengersToBoard =
                    At<CVehicle*>(player, 0x708) == this
                        ? 0
                        : (std::rand() & 3) + 1;
                m_PassengersMode = EBoarding;
                [[fallthrough]];
            }
            case EBoarding:
                if (m_nTrainFlags.bPassengersCanBoard) {
                    AddNearbyPedAsRandomPassenger();
                    if (m_NumPassengersOnTrain ==
                        m_NumPassengersToBoard)
                        m_PassengersMode = EFinishedBoarding;
                }
                break;
            default:
                break;
            }
        }
    } else {
        CPad* pad = CPad::GetPad(0);
        if (pDriver && pDriver->IsPlayer())
            pad = reinterpret_cast<CPlayerPed*>(pDriver)
                      ->GetPadFromPlayer();
        int32 numCarriages = 2;
        for (CTrain* t = pLinkedToBackward; t;
             t = t->pLinkedToBackward)
            ++numCarriages;
        if (!m_nTrainFlags.bDirection)
            LinearSpeed = -LinearSpeed;
        if (At<uint8>(this, 0x5A) <= 7) {
            // Player control.
            if (std::fabs(LinearSpeed) < 0.001f) {
                Brake = 0.0f;
                Gas = static_cast<float>(pad->GetAccelerate() -
                                         pad->GetBrake());
            } else if (LinearSpeed > 0.0f) {
                Brake = static_cast<float>(pad->GetBrake());
                Gas = static_cast<float>(pad->GetAccelerate());
            } else {
                Gas = -static_cast<float>(pad->GetBrake());
                Brake = static_cast<float>(pad->GetAccelerate());
            }
        } else {
            // AI: station stop phases by elapsed time.
            uint32 now = CTimer::m_snTimeInMilliseconds;
            uint32 elapsed = now - m_StopAtStationTimer;
            uint32 limit =
                m_nTrainFlags.bHasPassengerCarriages ? 20000 : 10000;
            float targetSpeed;
            auto propagate = [&](auto&& apply) {
                apply(this);
                for (CTrain* t = pLinkedToBackward; t;
                     t = t->pLinkedToBackward)
                    apply(t);
            };
            if (elapsed < limit) {
                targetSpeed = 0.0f;
                if (!m_nTrainFlags.bAtStation)
                    propagate([](CTrain* t) {
                        t->m_nTrainFlags.bAtStation = true;
                        t->m_nTrainFlags.bPassengersCanBoard = true;
                        t->m_PassengersMode = EReadyToDisembark;
                    });
            } else if (elapsed < limit + 8000) {
                targetSpeed = 0.0f;
                if (m_nTrainFlags.bAtStation)
                    propagate([](CTrain* t) {
                        t->m_nTrainFlags.bAtStation = false;
                        t->m_PassengersMode = EFinishedBoarding;
                    });
            } else if (elapsed < limit + 12000) {
                targetSpeed = AutoPilot.CruiseSpeed;
                if (m_nTrainFlags.bPassengersCanBoard)
                    propagate([](CTrain* t) {
                        t->m_nTrainFlags.bPassengersCanBoard = false;
                        t->m_PassengersMode = EFinishedBoarding;
                    });
            } else if (!m_nTrainFlags.bStopForStations) {
                targetSpeed = AutoPilot.CruiseSpeed;
            } else if (TrainType != 0) {
                targetSpeed = 50.0f;
                if (targetSpeed > AutoPilot.CruiseSpeed)
                    targetSpeed = AutoPilot.CruiseSpeed;
            } else {
                float maxSpeed;
                bool atStation =
                    FindMaximumSpeedToStopAtStations(&maxSpeed);
                if (atStation) {
                    targetSpeed = 0.0f;
                    m_StopAtStationTimer = now;
                } else {
                    targetSpeed = maxSpeed < AutoPilot.CruiseSpeed
                                      ? maxSpeed
                                      : AutoPilot.CruiseSpeed;
                }
            }
            float diff = targetSpeed / 50.0f - LinearSpeed;
            if (diff > 0.0f) {
                float v = diff * 30.0f;
                Gas = (v < 1.0f ? v : 1.0f) * 255.0f;
                Brake = 0.0f;
            } else {
                float v = -diff * 30.0f;
                Gas = 0.0f;
                Brake = (v < 1.0f ? v : 1.0f) * 255.0f;
            }
        }
        if (m_nTrainFlags.bIsForcedToSlowDown) {
            CVector crossing;
            float dist = CalcDistanceToForbiddenTrainCrossing(
                PosRef(this), m_vecMoveSpeed, true, &crossing);
            if (dist < 230.0f) {
                CVector forward;
                if (m_pMat)
                    forward = CVector(m_pMat->xy, m_pMat->yy,
                                      m_pMat->zy);
                else
                    forward = CVector(
                        -std::sin(m_transform.m_heading),
                        std::cos(m_transform.m_heading), 0.0f);
                float dot = forward.x * crossing.x +
                            forward.y * crossing.y +
                            forward.z * crossing.z;
                if ((Gas < 0.0f && dot <= 0.0f) ||
                    (Gas > 0.0f && dot > 0.0f))
                    Gas = 0.0f;
                dist = CalcDistanceToForbiddenTrainCrossing(
                    PosRef(this), m_vecMoveSpeed, false, &crossing);
                if (dist < 230.0f)
                    Brake = 512.0f;
            }
        }
        LinearSpeed += Gas * 0.00390625f * timeStep * 0.002f /
                       numCarriages;
        if (Brake != 0.0f) {
            float decel = Brake * 0.00390625f * timeStep * 0.006f /
                          numCarriages;
            if (std::fabs(LinearSpeed) < decel)
                LinearSpeed = 0.0f;
            else
                LinearSpeed -= LinearSpeed < 0.0f ? -decel : decel;
        }
        LinearSpeed *= std::pow(0.99975f, timeStep);
        if (!m_nTrainFlags.bDirection)
            LinearSpeed = -LinearSpeed;
        PositionOnTrack += LinearSpeed * timeStep;
        if (At<uint8>(this, 0x5A) <= 7) {
            if (std::fabs(LinearSpeed) > 0.95f) {
                CPad::GetPad(0)->StartShake(300, 70, 0);
                const CVector& pos = PosRef(this);
                CamShake(TheCameraStorage, 0.1f, pos.x, pos.y,
                         pos.z);
            }
            if (std::fabs(LinearSpeed) > 1.0f) {
                // Derail on a sharp enough bend, unless any
                // carriage is in a tunnel.
                int32 cur = CurrentNode;
                int32 prev = cur == 0 ? numNodes - 1 : cur - 1;
                int32 prev2 = prev == 0 ? numNodes - 1 : prev - 1;
                CVector dirA = NodePos(nodes[cur]);
                CVector p1 = NodePos(nodes[prev]);
                CVector p2 = NodePos(nodes[prev2]);
                dirA.x -= p1.x; dirA.y -= p1.y; dirA.z -= p1.z;
                CVector dirB(p1.x - p2.x, p1.y - p2.y,
                             p1.z - p2.z);
                dirA.Normalise();
                dirB.Normalise();
                float dot = dirA.x * dirB.x + dirA.y * dirB.y +
                            dirA.z * dirB.z;
                if (dot < 0.996f) {
                    bool inTunnel = false;
                    for (CTrain* t = this; t && !inTunnel;
                         t = t->pLinkedToBackward)
                        inTunnel = t->IsInTunnel();
                    if (!inTunnel) {
                        for (CTrain* t = this; t;
                             t = t->pLinkedToBackward) {
                            t->m_nTrainFlags.bDerailed = true;
                            At<uint32>(t, 0x64) &= 0xFFFDFFFBu;
                            t->SetIsStatic(false);
                        }
                        CPhysical::ProcessControl();
                    }
                }
            }
        }
    }

    // Place on track.
    while (PositionOnTrack < 0.0f)
        PositionOnTrack += totalLength;
    while (PositionOnTrack >= totalLength)
        PositionOnTrack -= totalLength;
    auto nodeLength = [&](int32 i) {
        return nodes[i].LengthFromStart / 3.0f;
    };
    for (;;) {
        int32 cur = CurrentNode;
        int32 next = cur + 1;
        float lenA = nodeLength(cur);
        float lenB = next < numNodes ? nodeLength(next)
                                     : totalLength;
        if (PositionOnTrack >= lenA && PositionOnTrack <= lenB)
            break;
        if (PositionOnTrack < lenA)
            CurrentNode = static_cast<uint16>(
                (cur - 1 + numNodes) % numNodes);
        else
            CurrentNode = static_cast<uint16>(
                (cur + 1) % numNodes);
        AudioAddEvent(&m_VehicleAudioEntity, 100, 0.0f);
    }
    int32 cur = CurrentNode;
    int32 next = (cur + 1) % numNodes;
    float lenA = nodeLength(cur);
    float lenB = cur + 1 < numNodes ? nodeLength(next)
                                    : totalLength;
    float segLen = lenB - lenA;
    if (segLen < 0.0f)
        segLen += totalLength;
    float tRear = (PositionOnTrack - lenA) / segLen;
    CVector rearA = NodePos(nodes[cur]);
    CVector rearB = NodePos(nodes[next]);
    CVector rear(rearA.x + tRear * (rearB.x - rearA.x),
                 rearA.y + tRear * (rearB.y - rearA.y),
                 rearA.z + tRear * (rearB.z - rearA.z));
    CColModel* col = ModelInfo(this)->m_pColModel;
    float modelLength = col->m_boxBound.m_vecMax.y -
                        col->m_boxBound.m_vecMin.y;
    float frontPos = PositionOnTrack + modelLength;
    if (frontPos > totalLength)
        frontPos -= totalLength;
    int32 frontNode = cur;
    for (;;) {
        int32 fNext = frontNode + 1;
        float fLenA = nodeLength(frontNode);
        float fLenB = fNext < numNodes ? nodeLength(fNext)
                                       : totalLength;
        if (frontPos >= fLenA && frontPos <= fLenB)
            break;
        frontNode = (frontNode + 1) % numNodes;
    }
    int32 frontNext = (frontNode + 1) % numNodes;
    float fLenA = nodeLength(frontNode);
    float fLenB = frontNode + 1 < numNodes
                      ? nodeLength(frontNext)
                      : totalLength;
    float fSegLen = fLenB - fLenA;
    if (fSegLen < 0.0f)
        fSegLen += totalLength;
    float tFront = (frontPos - fLenA) / fSegLen;
    CVector frontA = NodePos(nodes[frontNode]);
    CVector frontB = NodePos(nodes[frontNext]);
    CVector front(frontA.x + tFront * (frontB.x - frontA.x),
                  frontA.y + tFront * (frontB.y - frontA.y),
                  frontA.z + tFront * (frontB.z - frontA.z));
    m_pMat->tx = (rear.x + front.x) * 0.5f;
    m_pMat->ty = (rear.y + front.y) * 0.5f;
    m_pMat->tz = (rear.z + front.z) * 0.5f;
    m_pMat->tz += pHandling->fSuspensionLowerLimit -
                  col->m_boxBound.m_vecMin.z;
    CVector forward(front.x - rear.x, front.y - rear.y,
                    front.z - rear.z);
    forward.Normalise();
    if (!m_nTrainFlags.bDirection) {
        forward.x = -forward.x;
        forward.y = -forward.y;
        forward.z = -forward.z;
    }
    CVector right = CrossProduct(forward, CVector(0.0f, 0.0f, 1.0f));
    right.Normalise();
    CVector up = CrossProduct(right, forward);
    m_pMat->xx = right.x; m_pMat->yx = right.y; m_pMat->zx = right.z;
    m_pMat->xz = up.x;    m_pMat->yz = up.y;    m_pMat->zz = up.z;
    m_pMat->xy = forward.x; m_pMat->yy = forward.y;
    m_pMat->zy = forward.z;
    float lightA = DecodeLighting(
        nodes[cur].GetLightingFromCollision());
    float lightB = DecodeLighting(
        nodes[next].GetLightingFromCollision());
    m_lightingFromCollision =
        lightA + tFront * (lightB - lightA);
    CVector newPos = PosRef(this);
    m_vecMoveSpeed = CVector((newPos.x - oldPos.x) / timeStep,
                             (newPos.y - oldPos.y) / timeStep,
                             (newPos.z - oldPos.z) / timeStep);
    float newHeading = m_pMat
                           ? std::atan2(-m_pMat->xy, m_pMat->yy)
                           : m_transform.m_heading;
    float headingDiff = newHeading - oldHeading;
    if (headingDiff > 3.1415927f)
        headingDiff -= 6.2831855f;
    else if (headingDiff < -3.1415927f)
        headingDiff += 6.2831855f;
    m_vecTurnSpeed = CVector(0.0f, 0.0f, headingDiff / timeStep);
    if (!m_nTrainFlags.bDerailed) {
        auto clamp = [](float v, float limit) {
            return v < -limit ? -limit : (v > limit ? limit : v);
        };
        m_vecMoveSpeed.x = clamp(m_vecMoveSpeed.x, 2.0f);
        m_vecMoveSpeed.y = clamp(m_vecMoveSpeed.y, 2.0f);
        m_vecMoveSpeed.z = clamp(m_vecMoveSpeed.z, 2.0f);
        m_vecTurnSpeed.z = clamp(m_vecTurnSpeed.z, 0.1f);
    } else {
        m_vecMoveSpeed.x = -m_vecMoveSpeed.x;
        m_vecMoveSpeed.y = -m_vecMoveSpeed.y;
        m_vecMoveSpeed.z = -m_vecMoveSpeed.z;
        m_vecTurnSpeed.z = -m_vecTurnSpeed.z;
        PhysicalApplyMoveSpeed(this);
        m_vecMoveSpeed.x = -m_vecMoveSpeed.x;
        m_vecMoveSpeed.y = -m_vecMoveSpeed.y;
        m_vecMoveSpeed.z = -m_vecMoveSpeed.z;
        m_vecTurnSpeed.z = -m_vecTurnSpeed.z;
        CPhysical::ProcessControl();
    }
    if (m_pRwObject) {
        RwMatrixTag* rwMatrix = At<RwMatrixTag*>(
            At<void*>(m_pRwObject, 8), 0x20);
        if (m_pMat)
            m_pMat->UpdateRwMatrix(rwMatrix);
        else
            m_transform.UpdateRwMatrix(rwMatrix);
    }
    UpdateRwFrame();
    PhysicalRemoveAndAdd(this);
    At<uint64>(this, 0x28) =
        (At<uint64>(this, 0x28) & ~0x70ull) | 0x20;
    m_fTrueDistanceTravelled = std::sqrt(
        (oldPos.x - newPos.x) * (oldPos.x - newPos.x) +
        (oldPos.y - newPos.y) * (oldPos.y - newPos.y) +
        (oldPos.z - newPos.z) * (oldPos.z - newPos.z));
    if (m_nTrainFlags.bEngine || m_nTrainFlags.bCaboose) {
        CVector markPos(
            newPos.x + col->m_boxBound.m_vecMax.y * m_pMat->xy +
                timeStep * m_vecMoveSpeed.x,
            newPos.y + col->m_boxBound.m_vecMax.y * m_pMat->yy +
                timeStep * m_vecMoveSpeed.y,
            newPos.z + col->m_boxBound.m_vecMax.y * m_pMat->zy +
                timeStep * m_vecMoveSpeed.z);
        MarkSurroundingEntitiesForCollisionWithTrain(markPos, 3.0f,
                                                     this, false);
    }
    if (!(At<uint8>(this, 0x569) & 0x20))
        CCarCtrl::ScanForPedDanger(this);
}

// 0x6A3B94.
void CTrain::DoTrainGenerationAndRemoval() {
    static bool bPlayerNearStation;       // 0xCB3058
    static int32 DeterministicTrainConfig; // 0xCB305C
    uint32 now = CTimer::m_snTimeInMilliseconds;
    uint32 prev = CTimer::m_snPreviousTimeInMilliseconds;
    if (now / 1000 != prev / 1000) {
        bPlayerNearStation = false;
        for (int32 i = 0; i < 6; ++i)
            if (DistXY(FindPlayerCoors(-1), aStationCoors[i]) <
                60.0f)
                bPlayerNearStation = true;
    }
    // Interval/radius pairs TERAMATI (near station: check every
    // call, radius 100; far: 950 ms, radius 70).
    uint32 interval = bPlayerNearStation ? 1 : 950;
    float radius = bPlayerNearStation ? 100.0f : 70.0f;
    if (now / interval == prev / interval)
        return;
    CVector cameraPos = PosRef(
        reinterpret_cast<CPlaceable*>(TheCameraStorage));
    bool trainExists = false;
    ForEachTrain(0x738, [&](CTrain* train) {
        uint16 flags = At<uint16>(train, 0x770);
        if ((flags & 0x28) != 0x8) // engine, not mission
            return true;
        trainExists = true;
        CVehicle* playerVehicle = FindPlayerVehicle(-1, false);
        bool remove = true;
        for (CTrain* t = train; t; t = t->pLinkedToBackward) {
            if (t == playerVehicle ||
                DistXY(PosRef(t), cameraPos) < 220.0f)
                remove = false;
        }
        if (remove)
            RemoveOneMissionTrain(train);
        return true;
    });
    if (bDisableRandomTrains)
        return;
    if (GenTrain_Status == TGEN_TRAINPENDING) {
        const int32* config = TrainConfigs[GenTrain_TrainConfig];
        bool allLoaded = true;
        for (int32 i = 0; config[i] != 0; ++i) {
            if (StreamingInfoForModel[config[i] * 0x14 + 0x10] !=
                1) {
                StreamingRequestModel(config[i], 8);
                allLoaded = false;
            }
        }
        if (!allLoaded)
            return;
        CVector nodePos =
            NodePos(pTrackNodes[GenTrain_Track]
                               [GenTrain_GenerationNode]);
        if (DistXY(cameraPos, nodePos) > 60.0f) {
            CTrain* first = nullptr;
            CreateMissionTrain(CVector(0.0f, 0.0f, 0.0f),
                               GenTrain_Direction,
                               GenTrain_TrainConfig, &first, nullptr,
                               GenTrain_GenerationNode,
                               GenTrain_Track, false);
            int32 cruiseSpeed;
            if (GenTrain_Track != 0) {
                cruiseSpeed = 7 + std::rand() % 7;
            } else {
                cruiseSpeed = 15 + std::rand() % 30;
                float dx = nodePos.x - 2222.0f;
                float dy = nodePos.y - 2222.0f;
                if (std::sqrt(dx * dx + dy * dy) < 300.0f)
                    cruiseSpeed /= 2;
            }
            float maxSpeed = 50.0f;
            if (first->TrainType == 0)
                first->FindMaximumSpeedToStopAtStations(&maxSpeed);
            float speed = maxSpeed < cruiseSpeed
                              ? maxSpeed
                              : static_cast<float>(cruiseSpeed);
            first->LinearSpeed = speed / 50.0f;
            if (!first->m_nTrainFlags.bDirection)
                first->LinearSpeed = -first->LinearSpeed;
            first->AutoPilot.CruiseSpeed =
                static_cast<uint8>(cruiseSpeed);
        }
        for (int32 i = 0; config[i] != 0; ++i) {
            StreamingSetModelIsDeletable(config[i]);
            StreamingSetModelTxdIsDeletable(config[i]);
        }
        GenTrain_Status = TGEN_NOTRAINPENDING;
        return;
    }
    if (GenTrain_Status != TGEN_NOTRAINPENDING || trainExists)
        return;
    // Track 0 attempt.
    GenTrain_Track = 0;
    int32 node = std::rand() % NumTrackNodes[0];
    GenTrain_GenerationNode = node;
    CVector nodePos = NodePos(pTrackNodes[0][node]);
    float dist = DistXY(cameraPos, nodePos);
    bool proceed = dist < radius;
    if (proceed) {
        CVector playerPos = FindPlayerCoors(-1);
        if (playerPos.z >= nodePos.z + 6.0f &&
            (FindTunnelAttributesForCoors(playerPos) &
             0x880) == 0 &&
            (FindTunnelAttributesForCoors(nodePos) &
             0x800))
            proceed = false;
    }
    if (proceed) {
        GenTrain_Direction = std::rand() & 1;
        int32 previousNode = node;
        while (dist < 170.0f) {
            previousNode = GenTrain_GenerationNode;
            if (GenTrain_Direction)
                GenTrain_GenerationNode =
                    (GenTrain_GenerationNode - 1 + NumTrackNodes[0]) %
                    NumTrackNodes[0];
            else
                GenTrain_GenerationNode =
                    (GenTrain_GenerationNode + 1) %
                    NumTrackNodes[0];
            nodePos = NodePos(
                pTrackNodes[0][GenTrain_GenerationNode]);
            dist = DistXY(cameraPos, nodePos);
        }
        GenTrain_Status = TGEN_TRAINPENDING;
        DeterministicTrainConfig =
            (DeterministicTrainConfig + 1) % 8;
        GenTrain_TrainConfig =
            static_cast<uint32>(DeterministicTrainConfig);
        if (dist > 220.0f)
            GenTrain_GenerationNode = previousNode;
        return;
    }
    // Track 1 attempt (SF trams, weather region 2 only).
    if (GenTrain_Status != TGEN_NOTRAINPENDING)
        return;
    if (WeatherRegion != 2)
        return;
    GenTrain_Track = 1;
    node = std::rand() % NumTrackNodes[1];
    GenTrain_GenerationNode = node;
    nodePos = NodePos(pTrackNodes[1][node]);
    dist = DistXY(cameraPos, nodePos);
    if (dist >= radius)
        return;
    GenTrain_Direction = std::rand() & 1;
    while (dist < 170.0f) {
        if (GenTrain_Direction)
            GenTrain_GenerationNode =
                (GenTrain_GenerationNode - 1 + NumTrackNodes[1]) %
                NumTrackNodes[1];
        else
            GenTrain_GenerationNode =
                (GenTrain_GenerationNode + 1) % NumTrackNodes[1];
        nodePos = NodePos(pTrackNodes[1][GenTrain_GenerationNode]);
        dist = DistXY(cameraPos, nodePos);
    }
    if (dist >= 220.0f)
        return;
    GenTrain_Status = TGEN_TRAINPENDING;
    GenTrain_TrainConfig = 8 + (std::rand() & 1);
}
