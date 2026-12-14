#include "TaskComplexDriveToPoint.h"

#include <cmath>
#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Field offsets reached
// by raw access: entity +0x08 position when the matrix ptr
// at +0x18 is null, else matrix+0x30; entity +0x32 model
// index (int16) into CModelInfo::ms_modelInfoPtrs, whose
// +0x30 pointer's +0x24 float is the bounding radius
// (names INFERENSI); ped +0x538 intelligence (entity arrays
// at +0x190 and +0x228, 16 entries each), ped +0x708
// vehicle ptr; vehicle +0x4DC last-setup time (int32),
// +0x4E9 driving mode byte, +0x4EA mission byte, +0x500
// cruise speed byte (names INFERENSI from the m_orig*
// fields and CCarAI usage).

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void ExtGoToPointAnyMeansCtor(void* self, int32 moveState,
                              const CVector& target,
                              float targetRadius,
                              int32 desiredCarModel)
    asm("_ZN29CTaskComplexGoToPointAnyMeansC1EiRK7CVectorfi");
float ExtGetCarToGoToCoors(void* vehicle, CVector* target,
                           int32 drivingStyle, bool setSpeed)
    asm("_ZN6CCarAI17GetCarToGoToCoorsEP8CVehicleP7CVectorib");
float ExtGetCarToGoToCoorsAccurate(void* vehicle,
                                   CVector* target,
                                   int32 drivingStyle,
                                   bool setSpeed)
    asm("_ZN6CCarAI25GetCarToGoToCoorsAccurateEP8CVehicleP7CVectorib");
float ExtGetCarToGoToCoorsStraightLine(void* vehicle,
                                       CVector* target,
                                       int32 drivingStyle,
                                       bool setSpeed)
    asm("_ZN6CCarAI29GetCarToGoToCoorsStraightLineEP8CVehicleP7CVectorib");
float ExtGetCarToGoToCoorsRacing(void* vehicle, CVector* target,
                                 int32 drivingStyle,
                                 bool setSpeed)
    asm("_ZN6CCarAI23GetCarToGoToCoorsRacingEP8CVehicleP7CVectorib");
// Delegating overrides (see header): the original vtable
// slots 10-12 are these CTaskComplexCarDrive bodies.
void* ExtCarDriveCreateNextSubTask(void* self, void* ped)
    asm("_ZN20CTaskComplexCarDrive17CreateNextSubTaskEP4CPed");
void* ExtCarDriveCreateFirstSubTask(void* self, void* ped)
    asm("_ZN20CTaskComplexCarDrive18CreateFirstSubTaskEP4CPed");
void* ExtCarDriveControlSubTask(void* self, void* ped)
    asm("_ZN20CTaskComplexCarDrive14ControlSubTaskEP4CPed");
void* ExtGetVehicle(int32 ref) asm("_ZN6CPools10GetVehicleEi");
int32 ExtGetPoolVehicleRef(void* vehicle)
    asm("_Z18GettPoolVehicleRefP8CVehicle");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
extern const float goToPointAnyMeansTargetRadius
    asm("_ZN29CTaskComplexGoToPointAnyMeans16ms_fTargetRadiusE");
extern int32 timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern void* modelInfoPtrs[]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}
template <typename T>
const T& At(const void* base, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + off);
}

const CVector& EntityPos(const void* entity) {
    void* matrix = At<void*>(entity, 0x18);
    const uint8* base = matrix
        ? static_cast<const uint8*>(matrix) + 0x30
        : reinterpret_cast<const uint8*>(entity) + 0x8;
    return *reinterpret_cast<const CVector*>(base);
}

// Squared distance with the original's fmadd rounding:
// dx*dx + dy*dy fused, then dz*dz fused into that.
float DistSq(const CVector& a, const CVector& b) {
    const float dx = a.x - b.x;
    const float dy = a.y - b.y;
    const float dz = a.z - b.z;
    return std::fma(dz, dz, std::fma(dx, dx, dy * dy));
}

float ModelRadius(const void* entity) {
    const void* modelInfo =
        modelInfoPtrs[At<int16>(entity, 0x32)];
    const void* colModel = At<void*>(modelInfo, 0x30);
    return At<float>(colModel, 0x24);
}

template <typename T>
void SaveValue(T value) {
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(T));
    *static_cast<T*>(buf) = value;
    ExtSaveData(buf, static_cast<int32>(sizeof(T)));
    std::free(buf);
}
template <typename T>
T LoadValue() {
    if (useDataFence) {
        const uint8 use = useDataFence;
        uint16 fence;
        useDataFence = 0;
        ExtLoadData(&fence, 2);
        useDataFence = use;
    }
    T value;
    ExtLoadData(&value, static_cast<int32>(sizeof(T)));
    return value;
}

} // namespace

const float CTaskComplexDriveToPoint::ms_fSlowDownDistance =
    3.0f;
const float CTaskComplexDriveToPoint::ms_fBlockedTargetDistance =
    6.0f;

CTaskComplexDriveToPoint::CTaskComplexDriveToPoint(
    CVehicle* vehicle, const CVector& target, float cruiseSpeed,
    int32 mode, int32 desiredCarModel, float targetRadius,
    int32 drivingStyle)
    : m_pVehicle(vehicle),
      m_fCruiseSpeed(cruiseSpeed),
      m_iDesiredCarModel(desiredCarModel),
      m_iDrivingStyle(drivingStyle),
      m_bAsDriver(true),
      m_bIsCarSetUp(false),
      m_vTarget(target),
      m_iMode(mode),
      m_fTargetRadius(targetRadius),
      m_bAchievedTarget(false) {
    if (m_pVehicle)
        ExtRegisterReference(m_pVehicle,
                             reinterpret_cast<void**>(
                                 &m_pVehicle));
}

CTaskComplexDriveToPoint::~CTaskComplexDriveToPoint() {
    // Identical to the CTaskComplexCarDrive dtor (the two
    // share one body at 0x6066BC in the original, TERAMATI).
    if (m_pVehicle) {
        if (m_bIsCarSetUp) {
            At<int8>(m_pVehicle, 0x4E9) = m_origDrivingMode;
            At<int8>(m_pVehicle, 0x4EA) = m_origMission;
            At<uint8>(m_pVehicle, 0x500) = m_origCruiseSpeed;
        }
        // The original reloads m_pVehicle and re-tests it
        // before cleaning up (quirk, no observable change).
        if (m_pVehicle)
            ExtCleanUpOldReference(
                m_pVehicle,
                reinterpret_cast<void**>(&m_pVehicle));
    }
}

CTask* CTaskComplexDriveToPoint::Clone() const {
    // m_bAsDriver/m_bIsCarSetUp/m_bAchievedTarget reset by
    // the ctor, not copied (quirk, TERAMATI).
    return new CTaskComplexDriveToPoint(
        m_pVehicle, m_vTarget, m_fCruiseSpeed, m_iMode,
        m_iDesiredCarModel, m_fTargetRadius, m_iDrivingStyle);
}

int32 CTaskComplexDriveToPoint::GetTaskType() const {
    return 710;
}

CTask* CTaskComplexDriveToPoint::CreateNextSubTask(CPed* ped) {
    return static_cast<CTask*>(
        ExtCarDriveCreateNextSubTask(this, ped));
}

CTask* CTaskComplexDriveToPoint::CreateFirstSubTask(CPed* ped) {
    return static_cast<CTask*>(
        ExtCarDriveCreateFirstSubTask(this, ped));
}

CTask* CTaskComplexDriveToPoint::ControlSubTask(CPed* ped) {
    return static_cast<CTask*>(
        ExtCarDriveControlSubTask(this, ped));
}

void CTaskComplexDriveToPoint::SetUpCar() const {
    // No null check on m_pVehicle in the original.
    auto* self = const_cast<CTaskComplexDriveToPoint*>(this);
    self->m_origDrivingMode = At<int8>(m_pVehicle, 0x4E9);
    self->m_origMission = At<int8>(m_pVehicle, 0x4EA);
    self->m_origCruiseSpeed = At<uint8>(m_pVehicle, 0x500);
    self->m_bIsCarSetUp = true;
    if (m_fCruiseSpeed > 0.0f)
        At<uint8>(m_pVehicle, 0x500) =
            static_cast<uint8>(static_cast<int32>(m_fCruiseSpeed));
    At<uint8>(m_pVehicle, 0x4E9) =
        static_cast<uint8>(m_iDrivingStyle);
    At<int32>(m_pVehicle, 0x4DC) = timerMs;
}

CTask* CTaskComplexDriveToPoint::CreateSubTaskCannotGetInCar(
    CPed*) const {
    void* task = ExtTaskNew(0x48);
    ExtGoToPointAnyMeansCtor(task, 6, m_vTarget,
                             goToPointAnyMeansTargetRadius,
                             m_iDesiredCarModel);
    return static_cast<CTask*>(task);
}

CTask* CTaskComplexDriveToPoint::Drive(CPed* ped) {
    // No null check on m_pVehicle in the original. The
    // negated comparisons keep the original's NaN behaviour
    // (b.ge/b.le on unordered operands, TERAMATI).
    const float dist =
        std::sqrt(DistSq(m_vTarget, EntityPos(m_pVehicle)));
    if (!(dist >= m_fTargetRadius)) {
        At<uint8>(m_pVehicle, 0x4EA) = 0;
        m_bAchievedTarget = true;
        return nullptr;
    }
    if (!(dist >= ms_fSlowDownDistance) &&
        At<uint8>(m_pVehicle, 0x4EA) == 0) {
        m_bAchievedTarget = true;
        return nullptr;
    }
    if (At<uint8>(m_pVehicle, 0x500) == 0)
        At<uint8>(m_pVehicle, 0x500) =
            static_cast<uint8>(static_cast<int32>(m_fCruiseSpeed));
    const float blockedDistSq =
        ms_fBlockedTargetDistance * ms_fBlockedTargetDistance;
    if (DistSq(EntityPos(ped), m_vTarget) <= blockedDistSq) {
        void* intelligence = At<void*>(ped, 0x538);
        auto* nearEntities = reinterpret_cast<CEntity**>(
            static_cast<uint8*>(intelligence) + 0x228);
        auto* farEntities = reinterpret_cast<CEntity**>(
            static_cast<uint8*>(intelligence) + 0x190);
        if (IsTargetBlocked(ped, nearEntities, 16) ||
            IsTargetBlocked(ped, farEntities, 16)) {
            m_bAchievedTarget = true;
            return nullptr;
        }
    }
    switch (m_iMode) {
    case 0:
        ExtGetCarToGoToCoors(m_pVehicle, &m_vTarget,
                             m_iDrivingStyle, false);
        break;
    case 1:
        ExtGetCarToGoToCoorsAccurate(m_pVehicle, &m_vTarget,
                                     m_iDrivingStyle, false);
        break;
    case 2:
        ExtGetCarToGoToCoorsStraightLine(m_pVehicle, &m_vTarget,
                                         m_iDrivingStyle, false);
        break;
    case 3:
        ExtGetCarToGoToCoorsRacing(m_pVehicle, &m_vTarget,
                                   m_iDrivingStyle, false);
        break;
    default:
        break;
    }
    return m_pSubTask;
}

bool CTaskComplexDriveToPoint::IsTargetBlocked(CPed* ped) const {
    const float blockedDistSq =
        ms_fBlockedTargetDistance * ms_fBlockedTargetDistance;
    if (!(DistSq(EntityPos(ped), m_vTarget) <= blockedDistSq))
        return false;
    void* intelligence = At<void*>(ped, 0x538);
    auto* nearEntities = reinterpret_cast<CEntity**>(
        static_cast<uint8*>(intelligence) + 0x228);
    auto* farEntities = reinterpret_cast<CEntity**>(
        static_cast<uint8*>(intelligence) + 0x190);
    return IsTargetBlocked(ped, nearEntities, 16) ||
           IsTargetBlocked(ped, farEntities, 16);
}

bool CTaskComplexDriveToPoint::IsTargetBlocked(
    CPed* ped, CEntity** entities, int32 count) const {
    void* vehicle = At<void*>(ped, 0x708);
    if (!vehicle)
        return false;
    const CVector vehiclePos = EntityPos(vehicle);
    if (count < 1)
        return false;
    const double vehicleDistSq =
        static_cast<double>(DistSq(vehiclePos, m_vTarget));
    const float vehicleRadius = ModelRadius(vehicle);
    for (int32 i = 0; i < count; ++i) {
        void* entity = entities[i];
        if (!entity || entity == vehicle)
            continue;
        const float entityRadius = ModelRadius(entity);
        const float entityDistSq =
            DistSq(EntityPos(entity), m_vTarget);
        // Negated form keeps the original's NaN behaviour.
        if (!(entityDistSq < entityRadius * entityRadius))
            continue;
        const float radiusSum = vehicleRadius + entityRadius;
        if (static_cast<double>(radiusSum * radiusSum) * 1.5 >
            vehicleDistSq)
            return true;
    }
    return false;
}

void CTaskComplexDriveToPoint::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 710) {
        ExtClassSerializeError(710, GetTaskType());
        return;
    }
    // Unconditional call: GettPoolVehicleRef returns -1 for
    // a null vehicle (TERAMATI at 0x575CD8).
    SaveValue<int32>(ExtGetPoolVehicleRef(m_pVehicle));
    SaveValue<CVector>(m_vTarget);
    SaveValue<float>(m_fCruiseSpeed);
    SaveValue<int32>(m_iMode);
    SaveValue<int32>(m_iDesiredCarModel);
    SaveValue<float>(m_fTargetRadius);
    SaveValue<int32>(m_iDrivingStyle);
}

CTask* CTaskComplexDriveToPoint::CreateTask() {
    const int32 ref = LoadValue<int32>();
    const CVector target = LoadValue<CVector>();
    const float cruiseSpeed = LoadValue<float>();
    const int32 mode = LoadValue<int32>();
    const int32 desiredCarModel = LoadValue<int32>();
    const float targetRadius = LoadValue<float>();
    const int32 drivingStyle = LoadValue<int32>();
    CVehicle* vehicle = ref == -1
        ? nullptr
        : static_cast<CVehicle*>(ExtGetVehicle(ref));
    return new CTaskComplexDriveToPoint(
        vehicle, target, cruiseSpeed, mode, desiredCarModel,
        targetRadius, drivingStyle);
}
