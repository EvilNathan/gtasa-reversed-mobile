#include "TaskComplexMedicTreatInjuredPed.h"

#include <cmath>
#include <cstddef>
#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw field offsets:
// entity +0x08 position (when no matrix), +0x18 matrix ptr
// (position at matrix+0x30); ped +0x538 intelligence ptr (task
// manager +0x08, vehicle-scanner entity array +0x190, 16
// entries), +0x585 byte bit0 = in vehicle (INFERENSI, same
// flag the other task classes read). The colleague's active
// task is read at the same offsets as this class (accident
// +0x30, target +0x38) after a type-100 check. The 903
// subtask (CTaskComplexGoToPointAndStandStill, layout read
// from the inlined SetTarget here): +0x18 move state, +0x1C
// target, +0x28 target radius, +0x2C slow-down distance,
// +0x30 flags byte (bit2 set on retarget).
//
// Literal floats in the original where the class statics
// would fit: 0.125 target radius, 1.0 treatment radius and
// 100.0 (= ms_fDriveDist squared) are immediates, not loads
// of ms_f* (TERAMATI); the statics are still defined below
// with their original values/symbols.

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void ExtGetBonePosition(void* ped, float* pos, uint32 bone,
                        bool flag)
    asm("_ZN4CPed15GetBonePositionER5RwV3djb");
void ExtPedSay(void* ped, uint16 phrase, uint32 delay,
               float volume, uint8 a, uint8 b, uint8 c)
    asm("_ZN4CPed3SayEtjfhhh");
bool ExtIsPassenger(const void* vehicle, const void* ped)
    asm("_ZNK8CVehicle11IsPassengerEPK4CPed");
bool ExtIsEntityBlockingTarget(void* entity, const CVector& pos,
                               float radius)
    asm("_ZN20CPedGeometryAnalyser22IsEntityBlockingTargetEP7CEntity"
        "RK7CVectorf");
void* ExtGetActiveTask(const void* taskManager)
    asm("_ZNK12CTaskManager13GetActiveTaskEv");
void* ExtGetAccidentManager() asm("_Z18GetAccidentManagerv");
void* ExtGetNearestFreeAccident(void* manager, const CVector& pos,
                                bool flag)
    asm("_ZN16CAccidentManager22GetNearestFreeAccidentERK7CVectorb");
void* ExtGetNearestFreeAccidentExceptThisOne(void* manager,
                                             const CVector& pos,
                                             void* accident,
                                             bool flag)
    asm("_ZN16CAccidentManager35GetNearestFreeAccidentExceptThisOne"
        "ERK7CVectorP9CAccidentb");
void ExtInterestingEventsAdd(void* events, int32 type, void* entity)
    asm("_ZN18CInterestingEvents3AddENS_5ETypeEP7CEntity");

void ExtGoToCtor(void* self, int32 moveState, const CVector& target,
                 float targetRadius, float slowDownDistance,
                 bool a, bool b)
    asm("_ZN34CTaskComplexGoToPointAndStandStillC1EiRK7CVectorffbb");
void ExtWanderCtor(void* self, int32 moveState, uint8 dir, bool flag,
                   float targetRadius)
    asm("_ZN18CTaskComplexWanderC2Eihbf");
void ExtEnterCarAsDriverCtor(void* self, void* vehicle)
    asm("_ZN28CTaskComplexEnterCarAsDriverC1EP8CVehicle");
void ExtEnterCarAsPassengerCtor(void* self, void* vehicle,
                                int32 seat, bool flag)
    asm("_ZN31CTaskComplexEnterCarAsPassengerC1EP8CVehicleib");
void ExtStandStillCtor(void* self, int32 time, bool a, bool b,
                       float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void ExtCarDriveCtor(void* self, void* vehicle, void* lineUp,
                     bool flag)
    asm("_ZN19CTaskSimpleCarDriveC1EP8CVehicle"
        "P28CTaskUtilityLineUpPedWithCarb");
void ExtLeaveCarCtor(void* self, void* vehicle, int32 a, int32 b,
                     bool c, bool d)
    asm("_ZN20CTaskComplexLeaveCarC1EP8CVehicleiibb");
void ExtDriveToPointCtor(void* self, void* vehicle,
                         const CVector& target, float a, int32 b,
                         int32 c, float d, int32 e)
    asm("_ZN24CTaskComplexDriveToPointC1EP8CVehicleRK7CVectorfiifi");
void ExtCarDriveWanderCtor(void* self, void* vehicle, int32 mode,
                           float speed)
    asm("_ZN26CTaskComplexCarDriveWanderC1EP8CVehicleif");

void* ExtGetVehicle(int32 ref) asm("_ZN6CPools10GetVehicleEi");
void* ExtGetPed(int32 ref) asm("_ZN6CPools6GetPedEi");
int32 ExtGetVehicleRef(void* vehicle)
    asm("_Z18GettPoolVehicleRefP8CVehicle");
int32 ExtGetPedRef(void* ped) asm("_Z14GettPoolPedRefP4CPed");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
extern uint8 useDataFence asm("UseDataFence");
extern char interestingEvents[] asm("g_InterestingEvents");
extern float goToSlowDownDistance
    asm("_ZN34CTaskComplexGoToPointAndStandStill"
        "20ms_fSlowDownDistanceE");
extern float goToTargetRadius
    asm("_ZN34CTaskComplexGoToPointAndStandStill"
        "16ms_fTargetRadiusE");
extern float wanderTargetRadius
    asm("_ZN18CTaskComplexWander16ms_fTargetRadiusE");
// Weak: resolved from the original binary at integration; host
// tests link with these null instead of stubbing vtables.
extern char vtTreatAccident[] asm("_ZTV25CTaskComplexTreatAccident")
    __attribute__((weak));
extern char vtWanderMedic[] asm("_ZTV23CTaskComplexWanderMedic")
    __attribute__((weak));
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

using Self = CTaskComplexMedicTreatInjuredPed;

const CVector& EntityPos(const void* entity) {
    void* matrix = At<void*>(entity, 0x18);
    const uint8* base = matrix
        ? static_cast<const uint8*>(matrix) + 0x30
        : reinterpret_cast<const uint8*>(entity) + 0x8;
    return *reinterpret_cast<const CVector*>(base);
}

bool PedInVehicle(const void* ped) {
    return At<uint8>(ped, 0x585) & 1;
}

float DistSq(const CVector& a, const CVector& b) {
    const float dx = a.x - b.x;
    const float dy = a.y - b.y;
    const float dz = a.z - b.z;
    return dx * dx + dy * dy + dz * dz;
}

// Midpoint of bones 0x29/0x33 (inlined CalcTargetPosWithOffset
// body at every call site, TERAMATI).
void CalcTarget(Self* self, CPed* injuredPed) {
    float a[3], b[3];
    ExtGetBonePosition(injuredPed, a, 0x29, false);
    ExtGetBonePosition(injuredPed, b, 0x33, false);
    self->m_vTarget.x = (a[0] + b[0]) * 0.5f;
    self->m_vTarget.y = (a[1] + b[1]) * 0.5f;
    self->m_vTarget.z = (a[2] + b[2]) * 0.5f;
}

void SetVTable(void* obj, char* vtable) {
    At<void*>(obj, 0) =
        vtable ? static_cast<void*>(vtable + 0x10) : nullptr;
}

CTask* MakeGoTo(Self* self) {
    void* task = ExtTaskNew(0x38);
    ExtGoToCtor(task, 6, self->m_vTarget, 0.125f,
                goToSlowDownDistance, false, false);
    return static_cast<CTask*>(task);
}
CTask* MakeTreat(CAccident* accident) {
    void* task = ExtTaskNew(0x20);
    ExtTaskComplexCtor(task);
    At<CAccident*>(task, 0x18) = accident;
    SetVTable(task, vtTreatAccident);
    return static_cast<CTask*>(task);
}
CTask* MakeWanderMedic() {
    void* task = ExtTaskNew(0x38);
    // (rand() & 0xFFFF) * 2^-16 * 8 truncated, TERAMATI.
    const float dir = static_cast<float>(std::rand() & 0xFFFF) *
                      (1.0f / 65536.0f) * 8.0f;
    ExtWanderCtor(task, 4, static_cast<uint8>(static_cast<int32>(dir)),
                  true, wanderTargetRadius);
    SetVTable(task, vtWanderMedic);
    return static_cast<CTask*>(task);
}
CTask* MakeEnterCar(Self* self, bool driver) {
    void* task = ExtTaskNew(0x70);
    if (driver)
        ExtEnterCarAsDriverCtor(task, self->m_pAmbulance);
    else
        ExtEnterCarAsPassengerCtor(task, self->m_pAmbulance, 11,
                                   false);
    return static_cast<CTask*>(task);
}
CTask* MakeStandStill() {
    void* task = ExtTaskNew(0x28);
    ExtStandStillCtor(task, 10000, false, false, 8.0f);
    return static_cast<CTask*>(task);
}
CTask* MakeCarDrive(Self* self) {
    void* task = ExtTaskNew(0x78);
    ExtCarDriveCtor(task, self->m_pAmbulance, nullptr, false);
    return static_cast<CTask*>(task);
}
CTask* MakeLeaveCar(Self* self) {
    self->m_bLeftAmbulance = true;
    void* task = ExtTaskNew(0x50);
    ExtLeaveCarCtor(task, self->m_pAmbulance, 0, 0, true, false);
    return static_cast<CTask*>(task);
}
CTask* MakeDriveToPoint(Self* self) {
    void* task = ExtTaskNew(0x50);
    ExtDriveToPointCtor(task, self->m_pAmbulance, self->m_vTarget,
                        30.0f, 0, -1, -1.0f, 2);
    return static_cast<CTask*>(task);
}
CTask* MakeCarDriveWander(Self* self) {
    void* task = ExtTaskNew(0x38);
    ExtCarDriveWanderCtor(task, self->m_pAmbulance, 2, 30.0f);
    return static_cast<CTask*>(task);
}

// Inlined GetNearestAccident / ...ExceptThisOne bodies.
void FindNearest(Self* self, const CVector& pos) {
    self->m_pAccident = nullptr;
    self->m_pAccident = static_cast<CAccident*>(
        ExtGetNearestFreeAccident(ExtGetAccidentManager(), pos,
                                  true));
}
void FindNearestExcept(Self* self, const CVector& pos,
                       CAccident* accident) {
    self->m_pAccident = nullptr;
    self->m_pAccident = static_cast<CAccident*>(
        ExtGetNearestFreeAccidentExceptThisOne(
            ExtGetAccidentManager(), pos, accident, true));
}

// Mark the accident, aim at the injured ped, walk there.
CTask* DealWithAccident(Self* self) {
    self->m_pAccident->m_bBeingDealtWith = true;
    CalcTarget(self, self->m_pAccident->m_pInjuredPed);
    return MakeGoTo(self);
}

// Inlined CTaskComplexGoToPointAndStandStill::SetTarget
// (name INFERENSI): no-op when target and slow-down distance
// already match exactly; NaN counts as different (fcmp/b.ne).
void SetGoToTarget(Self* self, CTask* subTask) {
    const CVector& cur = At<CVector>(subTask, 0x1C);
    if (cur.x == self->m_vTarget.x && cur.y == self->m_vTarget.y &&
        cur.z == self->m_vTarget.z &&
        At<float>(subTask, 0x2C) == goToSlowDownDistance)
        return;
    At<float>(subTask, 0x24) = self->m_vTarget.z;
    At<float>(subTask, 0x28) = goToTargetRadius;
    At<float>(subTask, 0x2C) = goToSlowDownDistance;
    At<float>(subTask, 0x1C) = self->m_vTarget.x;
    At<float>(subTask, 0x20) = self->m_vTarget.y;
    At<uint8>(subTask, 0x30) |= 4;
}

// Shared tail of ControlSubTask 709/710: close enough to the
// target (squared distance < 100, NaN included via the
// original b.ge) means say phrase 231 and leave the car.
CTask* LeaveIfClose(Self* self, CPed* ped, CTask* subTask) {
    if (DistSq(EntityPos(self->m_pAmbulance), self->m_vTarget) >=
        100.0f)
        return subTask;
    ExtPedSay(ped, 231, 0, 1.0f, 0, 0, 0);
    return MakeLeaveCar(self);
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
void SaveByte(const void* ptr) {
    if (useDataFence)
        ExtAddDataFence();
    ExtSaveData(const_cast<void*>(ptr), 1);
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

const float Self::ms_fDriveDist = 10.0f;
const float Self::ms_fInjuredPedTargetRadius = 0.125f;
const float Self::ms_fMaxTreatmentRadius = 1.0f;

Self::CTaskComplexMedicTreatInjuredPed(CVehicle* ambulance,
                                       CPed* colleague,
                                       bool isDriver)
    : m_pAmbulance(ambulance),
      m_pColleague(colleague),
      m_bIsDriver(isDriver),
      m_pAccident(nullptr),
      m_bLeftAmbulance(false) {
    if (m_pAmbulance)
        ExtRegisterReference(
            m_pAmbulance,
            reinterpret_cast<void**>(&m_pAmbulance));
    if (m_pColleague)
        ExtRegisterReference(
            m_pColleague,
            reinterpret_cast<void**>(&m_pColleague));
}

Self::~CTaskComplexMedicTreatInjuredPed() {
    if (m_pAccident && m_pAccident->m_pInjuredPed &&
        !m_pAccident->m_bHealed)
        m_pAccident->m_bBeingDealtWith = false;
    if (m_pAmbulance)
        ExtCleanUpOldReference(
            m_pAmbulance,
            reinterpret_cast<void**>(&m_pAmbulance));
    if (m_pColleague)
        ExtCleanUpOldReference(
            m_pColleague,
            reinterpret_cast<void**>(&m_pColleague));
}

CTask* Self::Clone() const {
    return new Self(m_pAmbulance, m_pColleague, m_bIsDriver);
}

int32 Self::GetTaskType() const { return 100; }

CTask* Self::CreateTask() {
    const int32 vehicleRef = LoadValue<int32>();
    CVehicle* ambulance =
        vehicleRef == -1
            ? nullptr
            : static_cast<CVehicle*>(ExtGetVehicle(vehicleRef));
    const int32 pedRef = LoadValue<int32>();
    CPed* colleague =
        pedRef == -1 ? nullptr
                     : static_cast<CPed*>(ExtGetPed(pedRef));
    // The ctor masks the loaded byte with & 1 (TERAMATI).
    const bool isDriver = (LoadValue<uint8>() & 1) != 0;
    return new Self(ambulance, colleague, isDriver);
}

void Self::Serialize() {
    SaveValue(GetTaskType());
    if (GetTaskType() != 100) {
        ExtClassSerializeError(100, GetTaskType());
        return;
    }
    SaveValue(m_pAmbulance ? ExtGetVehicleRef(m_pAmbulance) : -1);
    SaveValue(m_pColleague ? ExtGetPedRef(m_pColleague) : -1);
    SaveByte(&m_bIsDriver);
}

CTask* Self::CreateFirstSubTask(CPed*) {
    if (!m_pAmbulance)
        return CreateSubTask(912);
    return CreateSubTask(m_bIsDriver ? 711 : 709);
}

CTask* Self::CreateSubTask(int32 type) {
    switch (type) {
    case 101:
        return MakeTreat(m_pAccident);
    case 203:
        return MakeStandStill();
    case 700:
        return MakeEnterCar(this, false);
    case 701:
        return MakeEnterCar(this, true);
    case 704:
        return MakeLeaveCar(this);
    case 709:
        return MakeCarDrive(this);
    case 710:
        return MakeDriveToPoint(this);
    case 711:
        return MakeCarDriveWander(this);
    case 903:
        return MakeGoTo(this);
    case 912:
        return MakeWanderMedic();
    default:
        return nullptr;
    }
}

void Self::GetNearestAccident(const CVector& pos) {
    FindNearest(this, pos);
}

void Self::GetNearestAccidentExceptThisOne(const CVector& pos,
                                           CAccident* accident) {
    FindNearestExcept(this, pos, accident);
}

void Self::CalcTargetPosWithOffset(CPed*, CPed* injuredPed) {
    CalcTarget(this, injuredPed);
}

CTask* Self::CreateDealWithNextAccidentTask(CPed* ped,
                                            CAccident* accident) {
    FindNearestExcept(this, EntityPos(ped), accident);
    if (!m_pAccident || !m_pAccident->m_pInjuredPed)
        return MakeEnterCar(this, m_bIsDriver);
    m_pAccident->m_bBeingDealtWith = true;
    CalcTarget(this, m_pAccident->m_pInjuredPed);
    CTask* subTask = m_pSubTask;
    if (subTask && subTask->GetTaskType() == 903) {
        SetGoToTarget(this, subTask);
        At<int32>(subTask, 0x18) = 6;
        return subTask;
    }
    MakeGoTo(this); // constructed but not returned (quirk)
    return nullptr;
}

CTask* Self::CreateNextSubTask(CPed* ped) {
    // m_pSubTask is dereferenced unchecked (quirk, TERAMATI).
    switch (m_pSubTask->GetTaskType()) {
    case 101:
        FindNearest(this, EntityPos(ped));
        if (m_pAccident)
            return DealWithAccident(this);
        return MakeEnterCar(this, m_bIsDriver);
    case 203:
        return MakeEnterCar(this, m_bIsDriver);
    case 700:
    case 701:
        if (PedInVehicle(ped))
            return MakeCarDrive(this);
        return MakeWanderMedic();
    case 704: {
        ExtInterestingEventsAdd(interestingEvents, 12, ped);
        if (m_bIsDriver && m_pAccident &&
            m_pAccident->m_pInjuredPed &&
            m_pAccident->m_bBeingDealtWith) {
            CalcTarget(this, m_pAccident->m_pInjuredPed);
            return MakeGoTo(this);
        }
        FindNearest(this, EntityPos(ped));
        if (m_pAccident)
            return DealWithAccident(this);
        return m_bIsDriver ? MakeEnterCar(this, true)
                           : MakeStandStill();
    }
    case 903: {
        const CVector& pos = EntityPos(ped);
        const float dx = pos.x - m_vTarget.x;
        const float dy = pos.y - m_vTarget.y;
        if (std::sqrt(dx * dx + dy * dy) > 1.0f ||
            std::fabs(pos.z - m_vTarget.z) > 2.0f)
            return CreateDealWithNextAccidentTask(ped, m_pAccident);
        return MakeTreat(m_pAccident);
    }
    default:
        return nullptr;
    }
}

CTask* Self::ControlSubTask(CPed* ped) {
    CTask* subTask = m_pSubTask;
    switch (subTask->GetTaskType()) {
    case 709: {
        if (!PedInVehicle(ped))
            return subTask;
        if (m_bIsDriver) {
            if (ExtIsPassenger(m_pAmbulance, m_pColleague))
                return MakeCarDriveWander(this);
            return subTask;
        }
        if (m_bLeftAmbulance || !m_pColleague)
            return subTask;
        void* intelligence = At<void*>(m_pColleague, 0x538);
        CTask* active = static_cast<CTask*>(ExtGetActiveTask(
            static_cast<uint8*>(intelligence) + 0x8));
        if (!active || active->GetTaskType() != 100)
            return subTask;
        CAccident* accident = At<CAccident*>(active, 0x30);
        if (!accident || !accident->m_pInjuredPed)
            return subTask;
        m_vTarget = At<CVector>(active, 0x38);
        return LeaveIfClose(this, ped, subTask);
    }
    case 710:
        if (!PedInVehicle(ped))
            return subTask;
        if (!m_pAccident || !m_pAccident->m_pInjuredPed) {
            m_pAccident = nullptr;
            return MakeCarDriveWander(this);
        }
        return LeaveIfClose(this, ped, subTask);
    case 711:
        if (!PedInVehicle(ped))
            return subTask;
        FindNearest(this, EntityPos(ped));
        if (!m_pAccident)
            return subTask;
        m_pAccident->m_bBeingDealtWith = true;
        CalcTarget(this, m_pAccident->m_pInjuredPed);
        return MakeDriveToPoint(this);
    case 903: {
        if (!m_pAccident || !m_pAccident->m_pInjuredPed)
            return CreateDealWithNextAccidentTask(ped, nullptr);
        if (At<int32>(subTask, 0x18) == 4)
            return subTask;
        if (DistSq(EntityPos(ped), m_vTarget) >= 25.0f)
            return subTask;
        void* intelligence = At<void*>(ped, 0x538);
        for (int32 i = 0; i < 16; ++i) {
            void* entity = At<void*>(intelligence, 0x190 + i * 8);
            if (entity &&
                ExtIsEntityBlockingTarget(entity, m_vTarget,
                                          0.125f))
                return CreateDealWithNextAccidentTask(ped,
                                                      nullptr);
        }
        CalcTarget(this, m_pAccident->m_pInjuredPed);
        At<int32>(subTask, 0x18) = 4;
        SetGoToTarget(this, subTask);
        return subTask;
    }
    default:
        return subTask;
    }
}
